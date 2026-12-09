#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <atomic>
#include <memory>
#include <vector>

/** All user controls, in plain units. */
struct BassParams
{
    float bass       = 0.5f;    // 0..1   GRAVE
    bool  boostOn    = true;    //        ON / OFF
    float saturation = 0.25f;   // 0..1   SATURACAO
    int   satType    = 0;       // 0 Valvula, 1 Fita, 2 Fuzz
    float sub        = 0.0f;    // 0..1   SUB (octave below)
    float freqHz     = 110.0f;  // 60..250 crossover
    bool  mono       = false;   //        MONO GRAVE
    float mix        = 1.0f;    // 0..1   MIX
    float outputDb   = 0.0f;    // -18..+12 SAIDA
    float harmonics  = 0.3f;    // 0..1   HARMONICOS (bass audible on small speakers)
    float harmColor  = 0.4f;    // 0..1   COR: 0 = redondo (pares) .. 1 = rasgado (impares)
    float punch      = 0.0f;    // -1..1  PUNCH (+ = harder attack, - = smoother)
    float duck       = 0.0f;    // 0..1   DUCK (bass ducks when the sidechain kick hits)
    bool  listen     = false;   //        OUVIR GRAVE (solo the processed low band)
};

/*
    SUBFORGE - DSP engine (made by Hazzard)

    Everything runs 4x oversampled so the distortion stays clean:

      in -> 4x up -> Linkwitz-Riley split @ FREQ ----------------- HIGH --.
                          |                                                |
                         LOW -> [MONO GRAVE]                               |
                          |                                                |
          [SUB] octave-down generator (flip-flop + filters)                |
                          |                                                |
          [GRAVE] boost + low-band compressor + harmonic bite              |
                          |     (whole stage crossfaded by ON / OFF)       |
          [SATURACAO] Valvula / Fita / Fuzz, RMS matched                   |
                          |                                                |
                          +------------------------------ sum <------------'
                                                           |
                               [MIX] with phase-matched dry signal
                                                           |
                               [SAIDA] gain -> safety soft-clip -> 4x down -> out

    The LR4 crossover sums back flat, and the dry path for MIX goes through the
    same crossover, so blending never causes phase cancellation.
*/
class BassEngine
{
public:
    BassEngine() = default;

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void setParameters (const BassParams& p) noexcept { target = p; }

    /** Processes the buffer in place. Any block size is accepted.
        sidechain (optional) drives DUCK; it must have the same number of samples. */
    void process (juce::AudioBuffer<float>& buffer, const juce::AudioBuffer<float>* sidechain = nullptr) noexcept;

    int getLatencySamples() const noexcept { return latencySamples; }

    // Meter values (peak since last read). Safe to call from the GUI thread.
    float readInputPeak() noexcept        { return inPeak.exchange (0.0f); }
    float readOutputPeak() noexcept       { return outPeak.exchange (0.0f); }
    float readGainReductionDb() noexcept  { return grMeter.exchange (0.0f); }

    // Analyzer feed: mono input / output samples at host rate (lock-free, GUI reads).
    int readAnalyzerInput (float* dest, int maxSamples) noexcept  { return readFifo (inFifo, inFifoData, dest, maxSamples); }
    int readAnalyzerOutput (float* dest, int maxSamples) noexcept { return readFifo (outFifo, outFifoData, dest, maxSamples); }
    double getSampleRate() const noexcept { return hostRate; }

    static constexpr float maxBoostDb        = 9.0f;
    static constexpr float maxDriveDb        = 30.0f;
    static constexpr int   oversamplingOrder = 2; // 2^2 = 4x

private:
    static constexpr int fifoSize = 16384;
    void pushFifo (juce::AbstractFifo&, std::vector<float>&, const juce::AudioBuffer<float>&, int channels) noexcept;
    static int readFifo (juce::AbstractFifo&, std::vector<float>&, float* dest, int maxSamples) noexcept;

    juce::AbstractFifo inFifo { fifoSize }, outFifo { fifoSize };
    std::vector<float> inFifoData = std::vector<float> ((size_t) fifoSize, 0.0f);
    std::vector<float> outFifoData = std::vector<float> ((size_t) fifoSize, 0.0f);

    void processChunk (juce::AudioBuffer<float>& buffer, int start, int num,
                       const juce::AudioBuffer<float>* sidechain) noexcept;
    void updateFilterFrequencies (float freq) noexcept;

    static float shapeValve (float x, float bias) noexcept;
    static float shapeTape  (float x) noexcept;
    static float shapeFuzz  (float x, float bias) noexcept;
    static float safetyClip (float x) noexcept;

    using Smooth = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    using SmoothMul = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>;

    double hostRate = 44100.0, osRate = 176400.0;
    int numCh = 0, maxBlock = 0, latencySamples = 0;

    BassParams target;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::dsp::LinkwitzRileyFilter<float>    crossover;
    juce::dsp::StateVariableTPTFilter<float> harmHighPass, harmLowPass;
    juce::dsp::StateVariableTPTFilter<float> subDetect, subLP1, subLP2, subHP; // mono

    Smooth bassSm, satSm, enableSm, subSm, monoSm, mixSm, outSm, harmSm, colorSm, punchSm, listenSm;
    Smooth duckSm; // runs at host rate
    std::array<Smooth, 3> typeSm;
    SmoothMul freqSm;
    int freqCounter = 0;
    float appliedFreq = 0.0f;

    // low band compressor (stereo linked)
    float compEnv = 0.0f, attCoef = 0.0f, relCoef = 0.0f;

    // punch (transient shaper, stereo linked)
    float punchFast = 0.0f, punchSlow = 0.0f;
    float pfAtt = 0.0f, pfRel = 0.0f, psAtt = 0.0f, psRel = 0.0f;

    // duck (sidechain envelope at host rate)
    float duckEnv = 0.0f, duckAtt = 0.0f, duckRel = 0.0f;
    float duckGrDb = 0.0f, duckGrAtt = 0.0f, duckGrRel = 0.0f;
    std::vector<float> duckGain;

    // sub generator
    float subEnv = 0.0f, subAtt = 0.0f, subRel = 0.0f, subFlip = 1.0f;
    bool  subPositive = false;

    // saturation RMS matching (stereo linked)
    float powIn = 0.0f, powOut = 0.0f, satComp = 1.0f, powCoef = 0.0f, compSmCoef = 0.0f;

    // per-channel state for saturation
    std::vector<float> dcX1, dcY1, toneZ;
    float dcR = 0.999f, toneCoefV = 0.0f, toneCoefT = 0.0f, toneCoefF = 0.0f;

    std::vector<float> lowTmp, highTmp, dryTmp, satTmp, wetTmp;

    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f }, grMeter { 0.0f };
};
