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

    // Low band compressor
    constexpr float compThresholdDb = -12.0f;
    constexpr float compKneeDb      = 6.0f;

    // Harmonic "bite"
    constexpr float harmDrive  = 4.0f;
    constexpr float harmBias   = 0.3f;
    constexpr float harmAmount = 0.6f;

    // Sub generator output level at 100 %
    constexpr float subGain = 1.6f;

    void storeMax (std::atomic<float>& a, float v) noexcept
    {
        float prev = a.load (std::memory_order_relaxed);
        while (v > prev && ! a.compare_exchange_weak (prev, v, std::memory_order_relaxed)) {}
    }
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

    const auto osBlock = (juce::uint32) (maxBlock * factor);
    juce::dsp::ProcessSpec spec     { osRate, osBlock, (juce::uint32) numCh };
    juce::dsp::ProcessSpec monoSpec { osRate, osBlock, 1 };

    const float q = 1.0f / juce::MathConstants<float>::sqrt2;

    crossover.prepare (spec);

    auto setup = [&] (juce::dsp::StateVariableTPTFilter<float>& f, const juce::dsp::ProcessSpec& s,
                      juce::dsp::StateVariableTPTFilterType type, float hz)
    {
        f.prepare (s);
        f.setType (type);
        f.setResonance (q);
        f.setCutoffFrequency (hz);
    };

    using T = juce::dsp::StateVariableTPTFilterType;
    setup (harmHighPass, spec, T::highpass, 180.0f);
    setup (harmLowPass,  spec, T::lowpass, 3000.0f);
    setup (subDetect, monoSpec, T::lowpass, 150.0f);
    setup (subLP1,    monoSpec, T::lowpass, 70.0f);
    setup (subLP2,    monoSpec, T::lowpass, 70.0f);
    setup (subHP,     monoSpec, T::highpass, 25.0f);

    bassSm.reset (osRate, 0.05);
    satSm.reset (osRate, 0.05);
    subSm.reset (osRate, 0.05);
    monoSm.reset (osRate, 0.05);
    mixSm.reset (osRate, 0.05);
    outSm.reset (osRate, 0.05);
    enableSm.reset (osRate, 0.03);
    for (auto& t : typeSm)
        t.reset (osRate, 0.03);
    freqSm.reset (osRate, 0.08);

    attCoef    = onePoleCoef (0.005, osRate);
    relCoef    = onePoleCoef (0.150, osRate);
    subAtt     = onePoleCoef (0.002, osRate);
    subRel     = onePoleCoef (0.060, osRate);
    powCoef    = onePoleCoef (0.050, osRate);
    compSmCoef = onePoleCoef (0.020, osRate);
    dcR        = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * 5.0 / osRate);
    toneCoef   = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * 7000.0 / osRate);

    const auto n = (size_t) numCh;
    dcX1.assign (n, 0.0f);  dcY1.assign (n, 0.0f);  toneZ.assign (n, 0.0f);
    lowTmp.assign (n, 0.0f); highTmp.assign (n, 0.0f); dryTmp.assign (n, 0.0f);
    satTmp.assign (n, 0.0f); wetTmp.assign (n, 0.0f);

    reset();
}

void BassEngine::reset()
{
    if (oversampler != nullptr)
        oversampler->reset();

    crossover.reset();
    for (auto* f : { &harmHighPass, &harmLowPass, &subDetect, &subLP1, &subLP2, &subHP })
        f->reset();

    compEnv = 0.0f;
    subEnv = 0.0f; subFlip = 1.0f; subPositive = false;
    powIn = powOut = 0.0f;
    satComp = 1.0f;

    std::fill (dcX1.begin(), dcX1.end(), 0.0f);
    std::fill (dcY1.begin(), dcY1.end(), 0.0f);
    std::fill (toneZ.begin(), toneZ.end(), 0.0f);

    bassSm.setCurrentAndTargetValue (target.bass);
    satSm.setCurrentAndTargetValue (target.saturation);
    enableSm.setCurrentAndTargetValue (target.boostOn ? 1.0f : 0.0f);
    subSm.setCurrentAndTargetValue (target.sub);
    monoSm.setCurrentAndTargetValue (target.mono ? 1.0f : 0.0f);
    mixSm.setCurrentAndTargetValue (target.mix);
    outSm.setCurrentAndTargetValue (fastDbToGain (target.outputDb));
    for (int t = 0; t < 3; ++t)
        typeSm[(size_t) t].setCurrentAndTargetValue (target.satType == t ? 1.0f : 0.0f);
    freqSm.setCurrentAndTargetValue (juce::jlimit (40.0f, 400.0f, target.freqHz));
    updateFilterFrequencies (freqSm.getCurrentValue());
    freqCounter = 0;
}

void BassEngine::updateFilterFrequencies (float freq) noexcept
{
    appliedFreq = freq;
    crossover.setCutoffFrequency (freq);
    const float subCut = juce::jlimit (40.0f, 120.0f, freq * 0.6f);
    subLP1.setCutoffFrequency (subCut);
    subLP2.setCutoffFrequency (subCut);
    subDetect.setCutoffFrequency (juce::jlimit (80.0f, 300.0f, freq * 1.4f));
}

//==============================================================================
float BassEngine::shapeValve (float x, float bias) noexcept
{
    // asymmetric tanh: warm even harmonics + some odd ones
    return std::tanh (x + bias) - std::tanh (bias);
}

float BassEngine::shapeTape (float x) noexcept
{
    // gentle symmetric curve, rounder than tanh
    return x / std::sqrt (1.0f + x * x);
}

float BassEngine::shapeFuzz (float x, float bias) noexcept
{
    // near-hard clip with a small rounded knee, asymmetric: aggressive & buzzy
    auto f = [] (float v)
    {
        const float v2 = v * v;
        return v / std::pow (1.0f + v2 * v2 * v2, 1.0f / 6.0f);
    };
    return f (x + bias) - f (bias);
}

float BassEngine::safetyClip (float x) noexcept
{
    // transparent below -1 dBFS, then rounds off smoothly towards 0 dBFS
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

    // never let NaN / Inf from upstream poison the filters
    float pk = 0.0f;
    for (int c = 0; c < channels; ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < total; ++i)
        {
            if (! std::isfinite (d[i]))
                d[i] = 0.0f;
            pk = juce::jmax (pk, std::abs (d[i]));
        }
    }
    storeMax (inPeak, pk);

    // hosts may send blocks bigger than announced: split them up safely
    for (int start = 0; start < total; start += maxBlock)
        processChunk (buffer, start, juce::jmin (maxBlock, total - start));

    pk = 0.0f;
    for (int c = 0; c < channels; ++c)
        pk = juce::jmax (pk, buffer.getMagnitude (c, 0, total));
    storeMax (outPeak, pk);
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

    bassSm.setTargetValue (target.bass);
    satSm.setTargetValue (target.saturation);
    enableSm.setTargetValue (target.boostOn ? 1.0f : 0.0f);
    subSm.setTargetValue (target.sub);
    monoSm.setTargetValue (target.mono ? 1.0f : 0.0f);
    mixSm.setTargetValue (target.mix);
    outSm.setTargetValue (fastDbToGain (juce::jlimit (-24.0f, 24.0f, target.outputDb)));
    for (int t = 0; t < 3; ++t)
        typeSm[(size_t) t].setTargetValue (target.satType == t ? 1.0f : 0.0f);
    freqSm.setTargetValue (juce::jlimit (40.0f, 400.0f, target.freqHz));

    const float harmNorm = 1.0f / (harmDrive * (1.0f - std::tanh (harmBias) * std::tanh (harmBias)));
    const float invCh = 1.0f / (float) channels;
    float worstGr = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float b    = bassSm.getNextValue();
        const float s    = satSm.getNextValue();
        const float e    = enableSm.getNextValue();
        const float sub  = subSm.getNextValue();
        const float mono = monoSm.getNextValue();
        const float mix  = mixSm.getNextValue();
        const float outG = outSm.getNextValue();
        const float w0 = typeSm[0].getNextValue(), w1 = typeSm[1].getNextValue(), w2 = typeSm[2].getNextValue();
        const float freq = freqSm.getNextValue();

        // retune filters every 16 samples while FREQ moves, and once at the end
        if (std::abs (freq - appliedFreq) > 0.01f && ((++freqCounter & 15) == 0 || ! freqSm.isSmoothing()))
            updateFilterFrequencies (freq);

        // ---- 1. split ----------------------------------------------------
        for (int c = 0; c < channels; ++c)
        {
            float x = up.getSample (c, i);
            if (! std::isfinite (x))
                x = 0.0f;
            const auto ci = (size_t) c;
            crossover.processSample (c, x, lowTmp[ci], highTmp[ci]);
            dryTmp[ci] = lowTmp[ci] + highTmp[ci]; // phase-matched dry for MIX
        }

        // ---- 2. MONO GRAVE -------------------------------------------------
        float mid = 0.0f;
        for (int c = 0; c < channels; ++c)
            mid += lowTmp[(size_t) c];
        mid *= invCh;

        if (channels > 1 && mono > 0.0f)
            for (int c = 0; c < channels; ++c)
                lowTmp[(size_t) c] += mono * (mid - lowTmp[(size_t) c]);

        // ---- 3. SUB: octave-down generator (mono) ------------------------
        float subSig = 0.0f;
        {
            const float det = subDetect.processSample (0, mid);
            const float a = std::abs (det);
            subEnv = a > subEnv ? subAtt * subEnv + (1.0f - subAtt) * a
                                : subRel * subEnv + (1.0f - subRel) * a;

            const float hyst = 0.2f * subEnv;
            if (! subPositive && det > hyst)
            {
                subPositive = true;
                subFlip = -subFlip; // flip once per cycle -> half the frequency
            }
            else if (subPositive && det < -hyst)
            {
                subPositive = false;
            }

            const float raw = subEnv > 1.0e-4f ? subFlip * subEnv : 0.0f;
            subSig = subHP.processSample (0, subLP2.processSample (0, subLP1.processSample (0, raw)));
        }
        const float subAdd = subSig * sub * subGain;

        // ---- 4. GRAVE: boost + linked compressor + harmonic bite ----------
        const float boost = fastDbToGain (b * maxBoostDb);

        float peak = 0.0f;
        for (int c = 0; c < channels; ++c)
            peak = juce::jmax (peak, std::abs ((lowTmp[(size_t) c] + subAdd) * boost));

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
        worstGr = juce::jmin (worstGr, grDb * e);

        const float lowGain = boost * fastDbToGain (grDb);

        for (int c = 0; c < channels; ++c)
        {
            const auto ci = (size_t) c;
            const float low = lowTmp[ci];
            const float lb  = (low + subAdd) * lowGain;

            const float nl = shapeValve (harmDrive * lb, harmBias) * harmNorm - lb;
            const float h  = harmLowPass.processSample (c, harmHighPass.processSample (c, nl));

            const float boosted = lb + h * b * harmAmount;
            satTmp[ci] = low + e * (boosted - low); // ON / OFF crossfade
        }

        // ---- 5. SATURACAO --------------------------------------------------
        const float drive = fastDbToGain (s * maxDriveDb);
        const float vBias = 0.25f * s;
        const float fBias = 0.35f * s;
        const float wet   = juce::jlimit (0.0f, 1.0f, s * 4.0f);

        float pin = 0.0f, pout = 0.0f;
        for (int c = 0; c < channels; ++c)
        {
            const auto ci = (size_t) c;
            const float x = satTmp[ci];
            const float z = drive * x;

            float y = 0.0f;
            if (w0 > 0.0f) y += w0 * shapeValve (z, vBias);
            if (w1 > 0.0f) y += w1 * shapeTape (z);
            if (w2 > 0.0f) y += w2 * shapeFuzz (z * 1.5f, fBias);

            // DC blocker (asymmetric shaping creates an offset)
            const float yb = y - dcX1[ci] + dcR * dcY1[ci];
            dcX1[ci] = y;
            dcY1[ci] = yb;

            // gentle tone filter to keep the fuzz from getting fizzy
            toneZ[ci] = yb + toneCoef * (toneZ[ci] - yb);

            wetTmp[ci] = toneZ[ci];
            pin  += x * x;
            pout += toneZ[ci] * toneZ[ci];
        }

        powIn  = powCoef * powIn  + (1.0f - powCoef) * pin;
        powOut = powCoef * powOut + (1.0f - powCoef) * pout;

        float target2 = satComp;
        if (powIn > 1.0e-10f && powOut > 1.0e-12f)
            target2 = juce::jlimit (0.02f, 4.0f, std::sqrt (powIn / powOut));
        satComp = compSmCoef * satComp + (1.0f - compSmCoef) * target2;

        // ---- 6. sum, MIX, SAIDA, safety ------------------------------------
        for (int c = 0; c < channels; ++c)
        {
            const auto ci = (size_t) c;
            const float x      = satTmp[ci];
            const float lowSat = x + wet * (wetTmp[ci] * satComp - x);
            const float summed = lowSat + highTmp[ci];
            const float mixed  = dryTmp[ci] + mix * (summed - dryTmp[ci]);
            up.setSample (c, i, safetyClip (mixed * outG));
        }
    }

    // flush denormals in small state variables
    if (compEnv < 1.0e-15f) compEnv = 0.0f;
    if (subEnv  < 1.0e-15f) subEnv  = 0.0f;
    if (powIn   < 1.0e-20f) powIn   = 0.0f;
    if (powOut  < 1.0e-20f) powOut  = 0.0f;

    storeMax (grMeter, -worstGr);

    oversampler->processSamplesDown (block);
}
