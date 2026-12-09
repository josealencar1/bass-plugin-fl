#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <memory>
#include <vector>

/*
    Hazzard Bass - DSP engine (made by Hazzard)

    Signal flow (everything runs 4x oversampled to keep the distortion clean):

        in --> 4x up --> Linkwitz-Riley split @ 110 Hz
                              |                 |
                            LOW               HIGH (untouched)
                              |
              [GRAVE] boost + low-band compressor + harmonic "bite"
                              |      (crossfaded by the ON / OFF switch)
              [SATURACAO] asymmetric tanh, RMS-matched (no level jump)
                              |
                         LOW + HIGH --> safety soft-clip --> 4x down --> out

    The LR4 crossover sums back to a flat magnitude response, so with
    GRAVE OFF and SATURACAO at 0 the plugin is level-neutral.
*/
class BassEngine
{
public:
    BassEngine() = default;

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    /** bass and saturation are 0..1, boostOn is the ON / OFF switch. */
    void setParameters (float bass, bool boostOn, float saturation) noexcept;

    /** Processes the buffer in place. Any block size is accepted. */
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    /** Latency introduced by the oversampling filters, in host samples. */
    int getLatencySamples() const noexcept { return latencySamples; }

    static constexpr float crossoverHz      = 110.0f;
    static constexpr float maxBoostDb       = 9.0f;
    static constexpr float maxDriveDb       = 24.0f;
    static constexpr int   oversamplingOrder = 2; // 2^2 = 4x

private:
    void processChunk (juce::AudioBuffer<float>& buffer, int start, int num) noexcept;

    static float shapeAsym (float x, float bias) noexcept;
    static float safetyClip (float x) noexcept;

    double hostRate = 44100.0, osRate = 176400.0;
    int numCh = 0, maxBlock = 0, latencySamples = 0;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::dsp::LinkwitzRileyFilter<float>     crossover;
    juce::dsp::StateVariableTPTFilter<float>  harmHighPass, harmLowPass;

    // smoothed controls
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bassSm, satSm, enableSm;
    float targetBass = 0.5f, targetSat = 0.25f;
    bool  targetOn   = true;

    // low band compressor (stereo linked)
    float compEnv = 0.0f, attCoef = 0.0f, relCoef = 0.0f;

    // saturation RMS matching (stereo linked)
    float powIn = 0.0f, powOut = 0.0f, satComp = 1.0f, powCoef = 0.0f, compSmCoef = 0.0f;

    // DC blocker on saturated signal
    std::vector<float> dcX1, dcY1;
    float dcR = 0.999f;

    std::vector<float> lowTmp, highTmp, satTmp;
};
