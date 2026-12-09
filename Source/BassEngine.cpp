#include "BassEngine.h"

#include <cmath>

namespace
{
    constexpr float dbToLin = 0.11512925464970229f; // ln(10) / 20

    inline float fastDbToGain (float db) noexcept { return std::exp (db * dbToLin); }

    inline float onePoleCoef (double seconds, double rate) noexcept
    {
        return (float) std::exp (-1.0 / (seconds * rate));
    }

    // Low band compressor settings
    constexpr float compThresholdDb = -12.0f;
    constexpr float compKneeDb      = 6.0f;

    // Harmonic "bite" settings
    constexpr float harmDrive  = 4.0f;
    constexpr float harmBias   = 0.3f;
    constexpr float harmAmount = 0.6f;
}

//==============================================================================
void BassEngine::prepare (double sampleRate, int maxBlockSize, int numChannels)
{
    hostRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    numCh    = juce::jmax (1, numChannels);
    maxBlock = juce::jmax (1, maxBlockSize);

    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) numCh, (size_t) oversamplingOrder,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
        true,   // max quality
        true);  // integer latency
    oversampler->initProcessing ((size_t) maxBlock);
    latencySamples = (int) std::lround (oversampler->getLatencyInSamples());

    const int factor = 1 << oversamplingOrder;
    osRate = hostRate * factor;

    juce::dsp::ProcessSpec spec { osRate, (juce::uint32) (maxBlock * factor), (juce::uint32) numCh };

    crossover.prepare (spec);
    crossover.setCutoffFrequency (crossoverHz);

    harmHighPass.prepare (spec);
    harmHighPass.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    harmHighPass.setCutoffFrequency (180.0f);
    harmHighPass.setResonance (1.0f / juce::MathConstants<float>::sqrt2);

    harmLowPass.prepare (spec);
    harmLowPass.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    harmLowPass.setCutoffFrequency (3000.0f);
    harmLowPass.setResonance (1.0f / juce::MathConstants<float>::sqrt2);

    bassSm.reset (osRate, 0.05);
    satSm.reset (osRate, 0.05);
    enableSm.reset (osRate, 0.03);

    attCoef    = onePoleCoef (0.005, osRate);
    relCoef    = onePoleCoef (0.150, osRate);
    powCoef    = onePoleCoef (0.050, osRate);
    compSmCoef = onePoleCoef (0.020, osRate);
    dcR        = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * 5.0 / osRate);

    dcX1.assign ((size_t) numCh, 0.0f);
    dcY1.assign ((size_t) numCh, 0.0f);
    lowTmp.assign ((size_t) numCh, 0.0f);
    highTmp.assign ((size_t) numCh, 0.0f);
    satTmp.assign ((size_t) numCh, 0.0f);

    reset();
}

void BassEngine::reset()
{
    if (oversampler != nullptr)
        oversampler->reset();

    crossover.reset();
    harmHighPass.reset();
    harmLowPass.reset();

    compEnv = 0.0f;
    powIn = powOut = 0.0f;
    satComp = 1.0f;

    std::fill (dcX1.begin(), dcX1.end(), 0.0f);
    std::fill (dcY1.begin(), dcY1.end(), 0.0f);

    bassSm.setCurrentAndTargetValue (targetBass);
    satSm.setCurrentAndTargetValue (targetSat);
    enableSm.setCurrentAndTargetValue (targetOn ? 1.0f : 0.0f);
}

void BassEngine::setParameters (float bass, bool boostOn, float saturation) noexcept
{
    targetBass = juce::jlimit (0.0f, 1.0f, bass);
    targetSat  = juce::jlimit (0.0f, 1.0f, saturation);
    targetOn   = boostOn;
}

//==============================================================================
float BassEngine::shapeAsym (float x, float bias) noexcept
{
    // Asymmetric tanh: adds even (warm) + odd (gritty) harmonics.
    return std::tanh (x + bias) - std::tanh (bias);
}

float BassEngine::safetyClip (float x) noexcept
{
    // Transparent below -1 dBFS, then rounds off smoothly towards 0 dBFS.
    constexpr float knee = 0.891251f;
    const float a = std::abs (x);
    if (a <= knee)
        return x;
    const float shaped = knee + (1.0f - knee) * std::tanh ((a - knee) / (1.0f - knee));
    return std::copysign (shaped, x);
}

//==============================================================================
void BassEngine::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (oversampler == nullptr)
        return;

    const int channels = juce::jmin (buffer.getNumChannels(), numCh);
    const int total    = buffer.getNumSamples();

    // Never let NaN / Inf from upstream poison the filters.
    for (int c = 0; c < channels; ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < total; ++i)
            if (! std::isfinite (d[i]))
                d[i] = 0.0f;
    }

    // Hosts may send blocks bigger than announced: split them up safely.
    for (int start = 0; start < total; start += maxBlock)
        processChunk (buffer, start, juce::jmin (maxBlock, total - start));
}

void BassEngine::processChunk (juce::AudioBuffer<float>& buffer, int start, int num) noexcept
{
    const int channels = juce::jmin (buffer.getNumChannels(), numCh);
    if (channels <= 0 || num <= 0)
        return;

    juce::dsp::AudioBlock<float> full (buffer);
    auto block = full.getSubBlock ((size_t) start, (size_t) num)
                     .getSubsetChannelBlock (0, (size_t) channels);

    auto up = oversampler->processSamplesUp (block);
    const int n = (int) up.getNumSamples();

    bassSm.setTargetValue (targetBass);
    satSm.setTargetValue (targetSat);
    enableSm.setTargetValue (targetOn ? 1.0f : 0.0f);

    const float harmNorm = 1.0f / (harmDrive * (1.0f - std::tanh (harmBias) * std::tanh (harmBias)));

    for (int i = 0; i < n; ++i)
    {
        const float b = bassSm.getNextValue();
        const float s = satSm.getNextValue();
        const float e = enableSm.getNextValue();

        // ---- 1. split into low / high bands -------------------------------
        for (int c = 0; c < channels; ++c)
        {
            float x = up.getSample (c, i);
            if (! std::isfinite (x))
                x = 0.0f;
            crossover.processSample (c, x, lowTmp[(size_t) c], highTmp[(size_t) c]);
        }

        // ---- 2. GRAVE: boost + linked compressor + harmonic bite ----------
        const float boost = fastDbToGain (b * maxBoostDb);

        float peak = 0.0f;
        for (int c = 0; c < channels; ++c)
            peak = juce::jmax (peak, std::abs (lowTmp[(size_t) c] * boost));

        compEnv = peak > compEnv ? attCoef * compEnv + (1.0f - attCoef) * peak
                                 : relCoef * compEnv + (1.0f - relCoef) * peak;

        const float envDb = juce::Decibels::gainToDecibels (compEnv, -120.0f);
        const float ratio = 1.0f + 3.0f * b;
        const float slope = 1.0f / ratio - 1.0f;
        const float over  = envDb - compThresholdDb;

        float grDb = 0.0f;
        if (2.0f * over > compKneeDb)
            grDb = slope * over;
        else if (2.0f * over > -compKneeDb)
        {
            const float k = over + 0.5f * compKneeDb;
            grDb = slope * k * k / (2.0f * compKneeDb);
        }

        const float lowGain = boost * fastDbToGain (grDb);

        for (int c = 0; c < channels; ++c)
        {
            const float low = lowTmp[(size_t) c];
            const float lb  = low * lowGain;

            // nonlinear part only (linear term removed), then band-limited
            const float nl = shapeAsym (harmDrive * lb, harmBias) * harmNorm - lb;
            const float h  = harmLowPass.processSample (c, harmHighPass.processSample (c, nl));

            const float boosted = lb + h * b * harmAmount;
            satTmp[(size_t) c]  = low + e * (boosted - low);  // ON / OFF crossfade
        }

        // ---- 3. SATURACAO: asymmetric drive, RMS matched ------------------
        const float drive = fastDbToGain (s * maxDriveDb);
        const float bias  = 0.25f * s;
        const float wet   = juce::jlimit (0.0f, 1.0f, s * 4.0f);

        float pin = 0.0f, pout = 0.0f;
        for (int c = 0; c < channels; ++c)
        {
            const auto ci = (size_t) c;
            const float x = satTmp[ci];
            const float y = shapeAsym (drive * x, bias);

            // DC blocker (asymmetric shaping creates a DC offset)
            const float yb = y - dcX1[ci] + dcR * dcY1[ci];
            dcX1[ci] = y;
            dcY1[ci] = yb;

            lowTmp[ci] = yb; // reuse as scratch for the saturated signal
            pin  += x * x;
            pout += yb * yb;
        }

        powIn  = powCoef * powIn  + (1.0f - powCoef) * pin;
        powOut = powCoef * powOut + (1.0f - powCoef) * pout;

        float target = satComp;
        if (powIn > 1.0e-10f && powOut > 1.0e-12f)
            target = juce::jlimit (0.02f, 4.0f, std::sqrt (powIn / powOut));
        satComp = compSmCoef * satComp + (1.0f - compSmCoef) * target;

        // ---- 4. sum + safety ---------------------------------------------
        for (int c = 0; c < channels; ++c)
        {
            const auto ci = (size_t) c;
            const float x      = satTmp[ci];
            const float lowSat = x + wet * (lowTmp[ci] * satComp - x);
            up.setSample (c, i, safetyClip (lowSat + highTmp[ci]));
        }
    }

    // flush denormals in the small state variables
    if (std::abs (compEnv) < 1.0e-15f) compEnv = 0.0f;
    if (powIn  < 1.0e-20f) powIn  = 0.0f;
    if (powOut < 1.0e-20f) powOut = 0.0f;

    oversampler->processSamplesDown (block);
}
