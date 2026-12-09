// Hazzard Bass - automatic DSP tests (made by Hazzard)
//
// We can't listen from here, so we measure: frequency response, level,
// clicks, NaN/Inf, peaks, sample-rate and block-size independence.

#include "BassEngine.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <random>
#include <vector>

namespace
{
int failures = 0, checks = 0;

void check (bool ok, const char* what, double value)
{
    ++checks;
    std::printf ("  [%s] %-58s %10.3f\n", ok ? " OK " : "FAIL", what, value);
    if (! ok)
        ++failures;
}

using Gen = std::function<float (int ch, int n)>;

struct Settings
{
    float bass = 0.5f;
    bool  on   = true;
    float sat  = 0.0f;
};

/** Runs the engine and returns the output (latency removed). */
juce::AudioBuffer<float> run (double sr, int seconds10ths, const Settings& st, Gen gen,
                              int block = 512, int channels = 2,
                              std::function<void (BassEngine&, int)> perBlock = {})
{
    BassEngine e;
    e.setParameters (st.bass, st.on, st.sat);
    e.prepare (sr, block, channels);
    const int lat = e.getLatencySamples();
    const int len = (int) (sr * seconds10ths / 10.0);

    juce::AudioBuffer<float> out (channels, len);
    juce::AudioBuffer<float> buf (channels, block);
    int written = 0, n = 0, blk = 0;

    while (written < len)
    {
        if (perBlock) perBlock (e, blk);
        ++blk;
        for (int c = 0; c < channels; ++c)
            for (int i = 0; i < block; ++i)
                buf.setSample (c, i, gen (c, n + i));
        e.process (buf);
        for (int i = 0; i < block; ++i)
        {
            const int idx = n + i - lat;
            if (idx >= 0 && idx < len)
            {
                for (int c = 0; c < channels; ++c)
                    out.setSample (c, idx, buf.getSample (c, i));
                ++written;
            }
        }
        n += block;
    }
    return out;
}

double rms (const juce::AudioBuffer<float>& b, int ch, int from, int to)
{
    double s = 0;
    for (int i = from; i < to; ++i)
        s += (double) b.getSample (ch, i) * b.getSample (ch, i);
    return std::sqrt (s / juce::jmax (1, to - from));
}

double toDb (double g) { return 20.0 * std::log10 (juce::jmax (1.0e-12, g)); }

Gen sine (double sr, double f, double amp)
{
    return [=] (int, int n) { return (float) (amp * std::sin (2.0 * juce::MathConstants<double>::pi * f * n / sr)); };
}

double gainDb (double sr, double f, const Settings& st)
{
    const double amp = std::pow (10.0, -18.0 / 20.0);
    auto out = run (sr, 15, st, sine (sr, f, amp));
    const int from = (int) (sr * 0.8), to = (int) (sr * 1.4);
    return toDb (rms (out, 0, from, to) / (amp / std::sqrt (2.0)));
}

bool allFinite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)))
                return false;
    return true;
}

float peakOf (const juce::AudioBuffer<float>& b, int from = 0)
{
    float p = 0;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = from; i < b.getNumSamples(); ++i)
            p = juce::jmax (p, std::abs (b.getSample (c, i)));
    return p;
}

float maxStep (const juce::AudioBuffer<float>& b, int ch, int from)
{
    float m = 0;
    for (int i = from + 1; i < b.getNumSamples(); ++i)
        m = juce::jmax (m, std::abs (b.getSample (ch, i) - b.getSample (ch, i - 1)));
    return m;
}

/** Harmonic energy above the fundamental, relative to total, in dB. */
double thdDb (const juce::AudioBuffer<float>& b, double sr, double f0, int from, int to)
{
    auto goertzel = [&] (double f)
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * f / sr;
        double re = 0, im = 0;
        for (int i = from; i < to; ++i)
        {
            const double win = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * (i - from) / (to - from));
            re += b.getSample (0, i) * win * std::cos (w * i);
            im += b.getSample (0, i) * win * std::sin (w * i);
        }
        return re * re + im * im;
    };
    const double fund = goertzel (f0);
    double harm = 0;
    for (int k = 2; k <= 10; ++k)
        if (f0 * k < sr * 0.45)
            harm += goertzel (f0 * k);
    return 10.0 * std::log10 ((harm + 1e-30) / (fund + 1e-30));
}
} // namespace

int main()
{
    const double sr = 48000.0;
    std::printf ("Hazzard Bass - DSP tests\n\n");

    //--------------------------------------------------------------------------
    std::printf ("1) Neutral settings must not change the sound\n");
    {
        Settings neutralOff { 1.0f, false, 0.0f };   // switch OFF -> bass knob ignored
        Settings neutralOn  { 0.0f, true,  0.0f };   // switch ON but knob at 0
        for (double f : { 30.0, 60.0, 110.0, 250.0, 1000.0, 5000.0, 12000.0 })
        {
            const double gOff = gainDb (sr, f, neutralOff);
            const double gOn  = gainDb (sr, f, neutralOn);
            char label[96];
            std::snprintf (label, sizeof label, "OFF, sat 0: gain at %6.0f Hz (dB, |x|<0.1)", f);
            check (std::abs (gOff) < 0.1, label, gOff);
            std::snprintf (label, sizeof label, "ON, grave 0, sat 0: gain at %6.0f Hz (dB, |x|<0.1)", f);
            check (std::abs (gOn) < 0.1, label, gOn);
        }
    }

    //--------------------------------------------------------------------------
    std::printf ("\n2) GRAVE knob boosts only the low end\n");
    {
        Settings full { 1.0f, true, 0.0f };
        Settings half { 0.5f, true, 0.0f };
        const double g40 = gainDb (sr, 40.0, full), g60 = gainDb (sr, 60.0, full),
                     g80 = gainDb (sr, 80.0, full), g1k = gainDb (sr, 1000.0, full),
                     g5k = gainDb (sr, 5000.0, full), h60 = gainDb (sr, 60.0, half);
        check (g40 > 5.0 && g40 < 10.0, "100%: boost at 40 Hz (dB, 5..10)", g40);
        check (g60 > 5.0 && g60 < 10.0, "100%: boost at 60 Hz (dB, 5..10)", g60);
        check (g80 > 4.0 && g80 < 10.0, "100%: boost at 80 Hz (dB, 4..10)", g80);
        check (std::abs (g1k) < 0.5,    "100%: 1 kHz stays untouched (dB, |x|<0.5)", g1k);
        check (std::abs (g5k) < 0.3,    "100%: 5 kHz stays untouched (dB, |x|<0.3)", g5k);
        check (h60 > 2.0 && h60 < g60,  "50%: boost at 60 Hz smaller than 100% (dB)", h60);
    }

    //--------------------------------------------------------------------------
    std::printf ("\n3) Aggressive but not loud: loud bass is held back by the compressor\n");
    {
        Settings full { 1.0f, true, 0.0f };
        const double ampLoud = std::pow (10.0, -6.0 / 20.0);
        auto out = run (sr, 15, full, sine (sr, 60.0, ampLoud));
        const double gLoud = toDb (rms (out, 0, (int) (sr * 0.8), (int) (sr * 1.4)) / (ampLoud / std::sqrt (2.0)));
        const double gQuiet = gainDb (sr, 60.0, full);
        check (gLoud < gQuiet - 2.0, "60 Hz @ -6 dBFS gets less boost than @ -18 (dB)", gLoud);
        check (peakOf (out, (int) (sr * 0.2)) <= 1.0f, "peak never above 0 dBFS (linear)", peakOf (out, (int) (sr * 0.2)));
        const double thd = thdDb (out, sr, 60.0, (int) (sr * 0.8), (int) (sr * 1.4));
        check (thd > -60.0, "harmonic bite is present at 100% (THD dB > -60)", thd);
    }

    //--------------------------------------------------------------------------
    std::printf ("\n4) SATURACAO adds harmonics without jumping in level\n");
    {
        const double amp = std::pow (10.0, -12.0 / 20.0);
        auto clean = run (sr, 15, { 0.0f, false, 0.0f }, sine (sr, 80.0, amp));
        auto dirty = run (sr, 15, { 0.0f, false, 1.0f }, sine (sr, 80.0, amp));
        auto mid   = run (sr, 15, { 0.0f, false, 0.5f }, sine (sr, 80.0, amp));
        const int from = (int) (sr * 0.8), to = (int) (sr * 1.4);
        const double dLevel = toDb (rms (dirty, 0, from, to) / rms (clean, 0, from, to));
        const double mLevel = toDb (rms (mid, 0, from, to) / rms (clean, 0, from, to));
        const double thdClean = thdDb (clean, sr, 80.0, from, to);
        const double thdMid   = thdDb (mid,   sr, 80.0, from, to);
        const double thdDirty = thdDb (dirty, sr, 80.0, from, to);
        check (std::abs (dLevel) < 1.5, "100%: level change vs clean (dB, |x|<1.5)", dLevel);
        check (std::abs (mLevel) < 1.5, "50%: level change vs clean (dB, |x|<1.5)", mLevel);
        check (thdClean < -80.0, "0%: clean signal THD (dB < -80)", thdClean);
        check (thdMid > -30.0, "50%: clear saturation THD (dB > -30)", thdMid);
        check (thdDirty > thdMid, "100%: more harmonics than 50% (THD dB)", thdDirty);

        auto hiClean = run (sr, 15, { 0.0f, false, 0.0f }, sine (sr, 3000.0, amp));
        auto hiDirty = run (sr, 15, { 0.0f, false, 1.0f }, sine (sr, 3000.0, amp));
        const double hiDiff = toDb (rms (hiDirty, 0, from, to) / rms (hiClean, 0, from, to));
        check (std::abs (hiDiff) < 0.3, "3 kHz not affected by bass saturation (dB, |x|<0.3)", hiDiff);
    }

    //--------------------------------------------------------------------------
    std::printf ("\n5) No clicks when pressing ON / OFF\n");
    {
        const double amp = std::pow (10.0, -12.0 / 20.0);
        auto steady = run (sr, 20, { 1.0f, true, 0.5f }, sine (sr, 60.0, amp));
        auto toggled = run (sr, 20, { 1.0f, true, 0.5f }, sine (sr, 60.0, amp), 256, 2,
                            [] (BassEngine& e, int blk) { e.setParameters (1.0f, (blk / 20) % 2 == 0, 0.5f); });
        const float sSteady = maxStep (steady, 0, (int) (sr * 0.3));
        const float sToggle = maxStep (toggled, 0, (int) (sr * 0.3));
        check (sToggle < sSteady * 1.6f, "max sample jump while toggling vs steady (ratio < 1.6)", sToggle / sSteady);

        // reference: the steepest of the two end states (saturation makes edges steeper by nature)
        auto endLo = run (sr, 20, { 0.0f, true, 0.0f }, sine (sr, 60.0, amp), 128);
        auto endHi = run (sr, 20, { 1.0f, true, 1.0f }, sine (sr, 60.0, amp), 128);
        const float sEnds = juce::jmax (maxStep (endLo, 0, (int) (sr * 0.3)), maxStep (endHi, 0, (int) (sr * 0.3)));
        auto knobs = run (sr, 20, { 0.0f, true, 0.0f }, sine (sr, 60.0, amp), 128, 2,
                          [] (BassEngine& e, int blk) { const float v = (blk / 15) % 2 ? 1.0f : 0.0f; e.setParameters (v, true, v); });
        const float sKnob = maxStep (knobs, 0, (int) (sr * 0.3));
        check (sKnob < sEnds * 1.25f, "max sample jump when knobs jump 0<->100% (ratio < 1.25)", sKnob / sEnds);
    }

    //--------------------------------------------------------------------------
    std::printf ("\n6) Torture: never NaN, never louder than 0 dBFS\n");
    {
        std::mt19937 rng (1234);
        std::uniform_real_distribution<float> uni (-1.0f, 1.0f);
        Settings maxed { 1.0f, true, 1.0f };

        // music-like full-scale signal: bass + mids + highs peaking at 0 dBFS
        auto mixGen = [=] (int, int n) {
            const double t = n / sr, tau = 2.0 * juce::MathConstants<double>::pi;
            return (float) (0.45 * std::sin (tau * 50.0 * t) + 0.25 * std::sin (tau * 130.0 * t)
                          + 0.18 * std::sin (tau * 440.0 * t) + 0.12 * std::sin (tau * 2500.0 * t)); };
        auto mix = run (sr, 20, maxed, mixGen);
        check (allFinite (mix), "full-scale mix: all samples finite", 1);
        check (peakOf (mix, 2000) <= 1.05f, "full-scale mix, all maxed: peak (<= 1.05)", peakOf (mix, 2000));
        auto bassHot = run (sr, 20, maxed, sine (sr, 50.0, 1.0));
        check (peakOf (bassHot, 2000) <= 1.02f, "50 Hz sine @ 0 dBFS, all maxed: peak (<= 1.02)", peakOf (bassHot, 2000));
        auto noise = run (sr, 20, maxed, [&] (int, int) { return 4.0f * uni (rng); });
        check (allFinite (noise), "white noise @ +12 dBFS: all samples finite", 1);
        check (peakOf (noise, 2000) <= 2.0f, "white noise @ +12 dBFS: stays bounded (<= 2)", peakOf (noise, 2000));

        auto dc = run (sr, 20, maxed, [] (int, int) { return 0.9f; });
        check (allFinite (dc), "DC input: all finite", 1);
        check (std::abs (dc.getSample (0, dc.getNumSamples() - 1)) < 0.05f, "DC input: removed by the end (abs)",
               std::abs (dc.getSample (0, dc.getNumSamples() - 1)));

        auto imp = run (sr, 10, maxed, [] (int, int n) { return n % 4800 == 0 ? 1.0f : 0.0f; });
        check (allFinite (imp) && peakOf (imp) <= 1.02f, "impulses: finite & peak <= 1.02", peakOf (imp));

        auto nan = run (sr, 10, maxed, [] (int, int n) {
            if (n == 1000) return std::numeric_limits<float>::quiet_NaN();
            if (n == 2000) return std::numeric_limits<float>::infinity();
            return 0.3f * std::sin (0.01f * (float) n); });
        check (allFinite (nan), "NaN / Inf in the input: output stays finite", 1);

        auto silence = run (sr, 20, maxed, [] (int, int) { return 0.0f; });
        check (peakOf (silence) < 1.0e-6f, "silence in -> silence out (peak)", peakOf (silence));
    }

    //--------------------------------------------------------------------------
    std::printf ("\n7) Works at every sample rate, block size and mono\n");
    {
        for (double rate : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        {
            const double g = gainDb (rate, 60.0, { 1.0f, true, 0.0f });
            const double h = gainDb (rate, 2000.0, { 1.0f, true, 0.0f });
            char label[96];
            std::snprintf (label, sizeof label, "%6.0f Hz SR: 60 Hz boost (dB, 5..10)", rate);
            check (g > 5.0 && g < 10.0, label, g);
            std::snprintf (label, sizeof label, "%6.0f Hz SR: 2 kHz untouched (dB, |x|<0.5)", rate);
            check (std::abs (h) < 0.5, label, h);
        }

        auto ref = run (sr, 10, { 0.7f, true, 0.6f }, sine (sr, 55.0, 0.3), 512);
        for (int blk : { 1, 7, 64, 333, 4096 })
        {
            auto other = run (sr, 10, { 0.7f, true, 0.6f }, sine (sr, 55.0, 0.3), blk);
            float diff = 0;
            for (int i = 0; i < ref.getNumSamples(); ++i)
                diff = juce::jmax (diff, std::abs (ref.getSample (0, i) - other.getSample (0, i)));
            char label[96];
            std::snprintf (label, sizeof label, "block size %4d gives same result as 512 (max diff)", blk);
            check (diff < 1.0e-3f, label, diff);
        }

        // host sends a bigger block than announced
        {
            BassEngine e;
            e.setParameters (1.0f, true, 1.0f);
            e.prepare (sr, 64, 2);
            juce::AudioBuffer<float> big (2, 3000);
            for (int i = 0; i < 3000; ++i)
                for (int c = 0; c < 2; ++c)
                    big.setSample (c, i, 0.5f * std::sin (0.01f * (float) i));
            e.process (big);
            check (allFinite (big), "block of 3000 when 64 announced: finite", 1);
        }

        auto mono = run (sr, 15, { 1.0f, true, 0.5f }, sine (sr, 60.0, 0.1), 512, 1);
        check (allFinite (mono) && rms (mono, 0, 30000, 60000) > 0.05, "mono: works (rms)", rms (mono, 0, 30000, 60000));
    }

    //--------------------------------------------------------------------------
    std::printf ("\n8) Performance\n");
    {
        BassEngine e;
        e.setParameters (1.0f, true, 1.0f);
        e.prepare (sr, 512, 2);
        juce::AudioBuffer<float> buf (2, 512);
        const int blocks = (int) (sr * 10 / 512); // 10 s of audio
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int b = 0; b < blocks; ++b)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    buf.setSample (c, i, 0.3f * std::sin (0.005f * (float) (b * 512 + i)));
            e.process (buf);
        }
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        const double cpu = ms / 10000.0 * 100.0;
        check (cpu < 10.0, "CPU use of one core for stereo 48 kHz (%, < 10)", cpu);
        std::printf ("  latency at 48 kHz: %d samples (reported to the host)\n", e.getLatencySamples());
    }

    std::printf ("\n%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
