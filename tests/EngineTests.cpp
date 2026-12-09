// Subforge - automatic DSP tests (made by Hazzard)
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
    int   type = 0;
    float sub  = 0.0f;
    float freq = 110.0f;
    bool  mono = false;
    float mix  = 1.0f;
    float out  = 0.0f;
    float harm = 0.0f;
    float punch = 0.0f;
    float duck = 0.0f;
    bool  listen = false;
    float color = 0.4f;
};

BassParams P (const Settings& s)
{
    BassParams p;
    p.bass = s.bass; p.boostOn = s.on; p.saturation = s.sat; p.satType = s.type; p.sub = s.sub;
    p.freqHz = s.freq; p.mono = s.mono; p.mix = s.mix; p.outputDb = s.out;
    p.harmonics = s.harm; p.punch = s.punch; p.duck = s.duck; p.listen = s.listen;
    p.harmColor = s.color;
    return p;
}

/** Runs the engine and returns the output (latency removed). */
juce::AudioBuffer<float> run (double sr, int seconds10ths, const Settings& st, Gen gen,
                              int block = 512, int channels = 2,
                              std::function<void (BassEngine&, int)> perBlock = {})
{
    BassEngine e;
    e.setParameters (P (st));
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

/** Energy of one frequency (Hann windowed), channel ch. */
double tonePower (const juce::AudioBuffer<float>& b, int ch, double sr, double f, int from, int to)
{
    const double w = 2.0 * juce::MathConstants<double>::pi * f / sr;
    double re = 0, im = 0;
    for (int i = from; i < to; ++i)
    {
        const double win = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * (i - from) / (to - from));
        re += b.getSample (ch, i) * win * std::cos (w * i);
        im += b.getSample (ch, i) * win * std::sin (w * i);
    }
    return re * re + im * im;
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
    std::printf ("Subforge - DSP tests\n\n");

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
                            [] (BassEngine& e, int blk) { e.setParameters (P ({ 1.0f, (blk / 20) % 2 == 0, 0.5f })); });
        const float sSteady = maxStep (steady, 0, (int) (sr * 0.3));
        const float sToggle = maxStep (toggled, 0, (int) (sr * 0.3));
        check (sToggle < sSteady * 1.6f, "max sample jump while toggling vs steady (ratio < 1.6)", sToggle / sSteady);

        // reference: the steepest of the two end states (saturation makes edges steeper by nature)
        auto endLo = run (sr, 20, { 0.0f, true, 0.0f }, sine (sr, 60.0, amp), 128);
        auto endHi = run (sr, 20, { 1.0f, true, 1.0f }, sine (sr, 60.0, amp), 128);
        const float sEnds = juce::jmax (maxStep (endLo, 0, (int) (sr * 0.3)), maxStep (endHi, 0, (int) (sr * 0.3)));
        auto knobs = run (sr, 20, { 0.0f, true, 0.0f }, sine (sr, 60.0, amp), 128, 2,
                          [] (BassEngine& e, int blk) { const float v = (blk / 15) % 2 ? 1.0f : 0.0f; e.setParameters (P ({ v, true, v })); });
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
            e.setParameters (P ({ 1.0f, true, 1.0f }));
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
    std::printf ("\n8) SUB generator: adds an octave below\n");
    {
        const double amp = std::pow (10.0, -18.0 / 20.0);
        const int from = (int) (sr * 0.8), to = (int) (sr * 1.6);
        auto withSub = run (sr, 18, { 0.0f, true, 0.0f, 0, 1.0f }, sine (sr, 100.0, amp));
        auto noSub   = run (sr, 18, { 0.0f, true, 0.0f, 0, 0.0f }, sine (sr, 100.0, amp));
        auto subOff  = run (sr, 18, { 0.0f, false, 0.0f, 0, 1.0f }, sine (sr, 100.0, amp));
        const double ref = tonePower (noSub, 0, sr, 100.0, from, to);
        const double s50 = 10.0 * std::log10 (tonePower (withSub, 0, sr, 50.0, from, to) / ref);
        const double n50 = 10.0 * std::log10 (tonePower (noSub, 0, sr, 50.0, from, to) / ref + 1e-30);
        const double o50 = 10.0 * std::log10 (tonePower (subOff, 0, sr, 50.0, from, to) / ref + 1e-30);
        check (s50 > -10.0 && s50 < 6.0, "SUB 100%: 50 Hz octave vs 100 Hz note (dB, -10..6)", s50);
        check (n50 < -60.0, "SUB 0%: no octave below (dB < -60)", n50);
        check (o50 < -60.0, "SUB with ganho OFF: no octave below (dB < -60)", o50);
        auto subSilence = run (sr, 15, { 1.0f, true, 0.0f, 0, 1.0f }, [] (int, int) { return 0.0f; });
        check (peakOf (subSilence) < 1.0e-6f, "SUB on silence: stays silent (peak)", peakOf (subSilence));
    }

    //--------------------------------------------------------------------------
    std::printf ("\n9) FREQUENCIA moves the bass region\n");
    {
        Settings lo { 1.0f, true, 0.0f, 0, 0.0f, 60.0f };
        Settings hi { 1.0f, true, 0.0f, 0, 0.0f, 250.0f };
        const double gLo = gainDb (sr, 180.0, lo), gHi = gainDb (sr, 180.0, hi);
        check (gHi > 3.0, "FREQ 250 Hz: 180 Hz gets boosted (dB > 3)", gHi);
        check (gLo < 1.5, "FREQ 60 Hz: 180 Hz barely touched (dB < 1.5)", gLo);
        const double k1 = gainDb (sr, 3000.0, hi);
        check (std::abs (k1) < 0.5, "FREQ 250 Hz: 3 kHz untouched (dB, |x|<0.5)", k1);

        const double amp = std::pow (10.0, -12.0 / 20.0);
        auto steady = run (sr, 20, { 0.8f, true, 0.4f, 0, 0.3f, 250.0f }, sine (sr, 70.0, amp), 128);
        auto sweep  = run (sr, 20, { 0.8f, true, 0.4f, 0, 0.3f, 60.0f }, sine (sr, 70.0, amp), 128, 2,
                           [] (BassEngine& e, int blk) { Settings st { 0.8f, true, 0.4f, 0, 0.3f, (blk / 10) % 2 ? 250.0f : 60.0f };
                                                         e.setParameters (P (st)); });
        const float r = maxStep (sweep, 0, (int) (sr * 0.3)) / maxStep (steady, 0, (int) (sr * 0.3));
        check (allFinite (sweep) && r < 1.6f, "FREQ jumping 60<->250 Hz: no clicks (ratio < 1.6)", r);
    }

    //--------------------------------------------------------------------------
    std::printf ("\n10) GRAVE MONO\n");
    {
        const double amp = 0.2, tau = 2.0 * juce::MathConstants<double>::pi;
        // low end fully out of phase (L = -R), plus a 3 kHz tone only on the left
        auto gen = [=] (int ch, int n) {
            const double lo = amp * std::sin (tau * 60.0 * n / sr) * (ch == 0 ? 1.0 : -1.0);
            const double hi = ch == 0 ? amp * std::sin (tau * 3000.0 * n / sr) : 0.0;
            return (float) (lo + hi); };
        const int from = (int) (sr * 0.8), to = (int) (sr * 1.4);
        auto off = run (sr, 15, { 0.0f, false, 0.0f, 0, 0.0f, 250.0f, false }, gen);
        auto on  = run (sr, 15, { 0.0f, false, 0.0f, 0, 0.0f, 250.0f, true }, gen);
        const double lowOff = 10.0 * std::log10 (tonePower (off, 0, sr, 60.0, from, to));
        const double lowOn  = 10.0 * std::log10 (tonePower (on, 0, sr, 60.0, from, to) + 1e-30);
        check (lowOff - lowOn > 40.0, "MONO on: out-of-phase bass collapses to mono (dB drop > 40)", lowOff - lowOn);
        const double hiL = 10.0 * std::log10 (tonePower (on, 0, sr, 3000.0, from, to) / tonePower (off, 0, sr, 3000.0, from, to));
        const double hiR = 10.0 * std::log10 (tonePower (on, 1, sr, 3000.0, from, to) / tonePower (off, 0, sr, 3000.0, from, to) + 1e-30);
        check (std::abs (hiL) < 0.2, "MONO on: highs keep their stereo (left, dB)", hiL);
        check (hiR < -40.0, "MONO on: highs do not leak to the right (dB < -40)", hiR);
    }

    //--------------------------------------------------------------------------
    std::printf ("\n11) MIX and SAIDA\n");
    {
        Settings dryOnly { 1.0f, true, 1.0f, 2, 1.0f, 150.0f, true, 0.0f };
        for (double f : { 50.0, 110.0, 1000.0 })
        {
            const double g = gainDb (sr, f, dryOnly);
            char label[96];
            std::snprintf (label, sizeof label, "MIX 0%% (all maxed): gain at %5.0f Hz (dB, |x|<0.1)", f);
            check (std::abs (g) < 0.1, label, g);
        }
        // half mix must sit between dry and wet, never dip (phase cancellation)
        for (double f : { 80.0, 110.0, 140.0 })
        {
            Settings wet { 1.0f, true, 0.0f, 0, 0.0f, 110.0f, false, 1.0f };
            Settings half = wet; half.mix = 0.5f;
            const double gw = gainDb (sr, f, wet), gh = gainDb (sr, f, half);
            char label[96];
            std::snprintf (label, sizeof label, "MIX 50%% at %4.0f Hz: between dry (0) and wet (%.1f)", f, gw);
            check (gh > -0.1 && gh < gw + 0.1, label, gh);
        }
        Settings quiet { 0.0f, false, 0.0f, 0, 0.0f, 110.0f, false, 1.0f, -6.0f };
        const double g = gainDb (sr, 1000.0, quiet);
        check (std::abs (g + 6.0) < 0.1, "SAIDA -6 dB: gain (dB, -6 +/- 0.1)", g);
        Settings loud = quiet; loud.out = 6.0f;
        const double g2 = gainDb (sr, 1000.0, loud);
        check (std::abs (g2 - 6.0) < 0.1, "SAIDA +6 dB: gain (dB, 6 +/- 0.1)", g2);
    }

    //--------------------------------------------------------------------------
    std::printf ("\n12) Saturation types: Valvula / Fita / Fuzz\n");
    {
        const double amp = std::pow (10.0, -12.0 / 20.0);
        const int from = (int) (sr * 0.8), to = (int) (sr * 1.4);
        auto clean = run (sr, 15, { 0.0f, false, 0.0f }, sine (sr, 80.0, amp));
        const char* names[] = { "Valvula", "Fita", "Fuzz" };
        for (int t = 0; t < 3; ++t)
        {
            auto out = run (sr, 15, { 0.0f, false, 1.0f, t }, sine (sr, 80.0, amp));
            const double lvl = toDb (rms (out, 0, from, to) / rms (clean, 0, from, to));
            const double thd = thdDb (out, sr, 80.0, from, to);
            char label[96];
            std::snprintf (label, sizeof label, "%-8s 100%%: level vs clean (dB, |x|<1.5)", names[t]);
            check (allFinite (out) && std::abs (lvl) < 1.5, label, lvl);
            std::snprintf (label, sizeof label, "%-8s 100%%: harmonics present (THD dB > -30)", names[t]);
            check (thd > -30.0, label, thd);
        }
        auto steady = run (sr, 20, { 0.5f, true, 0.7f, 2 }, sine (sr, 60.0, amp), 128);
        auto sw = run (sr, 20, { 0.5f, true, 0.7f, 0 }, sine (sr, 60.0, amp), 128, 2,
                       [] (BassEngine& e, int blk) { Settings st { 0.5f, true, 0.7f, (blk / 8) % 3 }; e.setParameters (P (st)); });
        const float r = maxStep (sw, 0, (int) (sr * 0.3)) / maxStep (steady, 0, (int) (sr * 0.3));
        check (r < 1.3f, "switching type while playing: no clicks (ratio < 1.3)", r);
    }

    //--------------------------------------------------------------------------
    std::printf ("\n13) Meters\n");
    {
        BassEngine e;
        e.setParameters (P ({ 1.0f, true, 0.0f }));
        e.prepare (sr, 512, 2);
        juce::AudioBuffer<float> buf (2, 512);
        float gr = 0, outPk = 0, inPk = 0;
        for (int blk = 0; blk < 100; ++blk)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    buf.setSample (c, i, 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * 60.0f * (float) (blk * 512 + i) / (float) sr));
            e.process (buf);
            gr = juce::jmax (gr, e.readGainReductionDb());
            outPk = juce::jmax (outPk, e.readOutputPeak());
            inPk = juce::jmax (inPk, e.readInputPeak());
        }
        check (std::abs (inPk - 0.5f) < 0.01f, "input meter reads the input peak (0.5)", inPk);
        check (outPk > 0.3f && outPk <= 1.0f, "output meter reads a sane peak", outPk);
        check (gr > 1.0f, "compressor meter shows gain reduction on loud bass (dB > 1)", gr);
    }


    //--------------------------------------------------------------------------
    std::printf ("\n14) HARMONICOS, PUNCH, DUCK, OUVIR GRAVE\n");
    {
        const int from = (int) (sr * 0.8), to = (int) (sr * 1.4);
        const double amp = std::pow (10.0, -12.0 / 20.0);

        // HARMONICOS: adds overtones of the bass (2nd/3rd harmonic of 60 Hz)
        Settings h0 { 0.0f, true, 0.0f }; h0.harm = 0.0f;
        Settings h1 = h0; h1.harm = 1.0f;
        auto a0 = run (sr, 15, h0, sine (sr, 60.0, amp));
        auto a1 = run (sr, 15, h1, sine (sr, 60.0, amp));
        const double ov0 = 10.0 * std::log10 ((tonePower (a0, 0, sr, 180.0, from, to) + tonePower (a0, 0, sr, 240.0, from, to)) / tonePower (a0, 0, sr, 60.0, from, to) + 1e-30);
        const double ov1 = 10.0 * std::log10 ((tonePower (a1, 0, sr, 180.0, from, to) + tonePower (a1, 0, sr, 240.0, from, to)) / tonePower (a1, 0, sr, 60.0, from, to) + 1e-30);
        check (ov0 < -80.0, "HARMONICOS 0%: no overtones (dB < -80)", ov0);
        check (ov1 > -40.0, "HARMONICOS 100%: overtones for small speakers (dB > -40)", ov1);
        Settings hOff = h1; hOff.on = false;
        auto aOff = run (sr, 15, hOff, sine (sr, 60.0, amp));
        const double ovOff = 10.0 * std::log10 ((tonePower (aOff, 0, sr, 180.0, from, to) + 1e-30) / tonePower (aOff, 0, sr, 60.0, from, to));
        check (ovOff < -80.0, "HARMONICOS with ganho OFF: no overtones (dB < -80)", ovOff);

        // COR: left = round (even harmonics dominate), right = raw (odd harmonics dominate)
        auto evenOdd = [&] (float color)
        {
            Settings c = h1; c.color = color;
            auto a = run (sr, 15, c, sine (sr, 60.0, amp));
            const double even = tonePower (a, 0, sr, 120.0, from, to) + tonePower (a, 0, sr, 240.0, from, to);
            const double odd  = tonePower (a, 0, sr, 180.0, from, to) + tonePower (a, 0, sr, 300.0, from, to);
            return 10.0 * std::log10 ((even + 1e-30) / (odd + 1e-30));
        };
        const double eoRound = evenOdd (0.0f), eoRaw = evenOdd (1.0f);
        check (eoRound > 0.0, "COR 0% (redondo): even harmonics dominate (even/odd dB > 0)", eoRound);
        check (eoRaw < -10.0, "COR 100% (rasgado): odd harmonics dominate (even/odd dB < -10)", eoRaw);

        // PUNCH: plucked bass notes -> attack/sustain ratio goes up (+) or down (-)
        auto pluck = [=] (int, int n) {
            const double t = std::fmod (n / sr, 0.25);
            return (float) (0.4 * std::sin (2.0 * juce::MathConstants<double>::pi * 55.0 * n / sr) * (0.3 + 0.7 * std::exp (-t * 25.0))); };
        auto attackRatio = [&] (const juce::AudioBuffer<float>& b)
        {
            double att = 0, sus = 0;
            for (int k = 4; k < 6; ++k)
            {
                const int s0 = (int) (sr * 0.25 * k);
                att += rms (b, 0, s0, s0 + (int) (sr * 0.02));
                sus += rms (b, 0, s0 + (int) (sr * 0.15), s0 + (int) (sr * 0.22));
            }
            return toDb (att / sus);
        };
        Settings pN { 0.0f, true, 0.0f, 0, 0.0f, 150.0f };
        Settings pP = pN; pP.punch = 1.0f;
        Settings pM = pN; pM.punch = -1.0f;
        const double rN = attackRatio (run (sr, 20, pN, pluck));
        const double rP = attackRatio (run (sr, 20, pP, pluck));
        const double rM = attackRatio (run (sr, 20, pM, pluck));
        check (rP > rN + 1.5, "PUNCH +100%: stronger attack than neutral (dB)", rP - rN);
        check (rM < rN - 1.5, "PUNCH -100%: smoother attack than neutral (dB)", rM - rN);

        // DUCK: sidechain kick pulls the bass down, highs untouched
        auto duckRun = [&] (float duckAmount, bool withSidechain, double toneHz)
        {
            BassEngine e;
            Settings st { 0.0f, true, 0.0f }; st.duck = duckAmount;
            e.setParameters (P (st));
            e.prepare (sr, 256, 2);
            const int lat = e.getLatencySamples();
            const int len = (int) (sr * 1.5);
            juce::AudioBuffer<float> out (2, len), buf (2, 256), sc (2, 256);
            for (int n = 0; n < len; n += 256)
            {
                for (int i = 0; i < 256; ++i)
                {
                    const double t = (n + i) / sr;
                    const float x = (float) (0.3 * std::sin (2.0 * juce::MathConstants<double>::pi * toneHz * t));
                    const bool kick = std::fmod (t, 0.5) < 0.08; // kick burst every 0.5 s
                    const float k = kick ? (float) (0.9 * std::sin (2.0 * juce::MathConstants<double>::pi * 60.0 * t)) : 0.0f;
                    for (int c = 0; c < 2; ++c) { buf.setSample (c, i, x); sc.setSample (c, i, k); }
                }
                e.process (buf, withSidechain ? &sc : nullptr);
                for (int i = 0; i < 256; ++i)
                    if (n + i - lat >= 0 && n + i - lat < len)
                        for (int c = 0; c < 2; ++c)
                            out.setSample (c, n + i - lat, buf.getSample (c, i));
            }
            // level during kick (t = 1.02..1.06 s) relative to the steady level (no kick, separate run)
            return std::make_pair (rms (out, 0, (int) (sr * 1.02), (int) (sr * 1.06)),
                                   rms (out, 0, (int) (sr * 1.36), (int) (sr * 1.46)));
        };
        const double ref50 = duckRun (0.0f, false, 50.0).second;
        const double ref3k = duckRun (0.0f, false, 3000.0).second;
        const auto on50 = duckRun (1.0f, true, 50.0);
        const double dOn   = toDb (on50.first / ref50);
        const double dBack = toDb (on50.second / ref50);
        const double dOff  = toDb (duckRun (0.0f, true, 50.0).first / ref50);
        const double dNoSc = toDb (duckRun (1.0f, false, 50.0).first / ref50);
        const double dHigh = toDb (duckRun (1.0f, true, 3000.0).first / ref3k);
        check (dBack > -1.5, "DUCK: bass is back ~0.3 s after the kick (dB > -1.5)", dBack);
        check (dOn < -10.0, "DUCK 100% + kick: bass ducks during the kick (dB < -10)", dOn);
        check (std::abs (dOff) < 0.5, "DUCK 0%: no ducking (dB, |x|<0.5)", dOff);
        check (std::abs (dNoSc) < 0.5, "DUCK without sidechain: no ducking (dB, |x|<0.5)", dNoSc);
        check (std::abs (dHigh) < 0.5, "DUCK: highs are not ducked (dB, |x|<0.5)", dHigh);

        // OUVIR GRAVE: only the low band comes out
        Settings lis { 0.0f, false, 0.0f }; lis.listen = true;
        const double l60 = gainDb (sr, 50.0, lis), l3k = gainDb (sr, 3000.0, lis);
        check (std::abs (l60) < 0.5, "OUVIR GRAVE: bass passes (dB, |x|<0.5)", l60);
        check (l3k < -40.0, "OUVIR GRAVE: highs muted (dB < -40)", l3k);
    }

    //--------------------------------------------------------------------------
    std::printf ("\n15) Performance\n");
    {
        BassEngine e;
        Settings all { 1.0f, true, 1.0f, 2, 1.0f, 150.0f, true, 0.7f, 0.0f, 1.0f, 1.0f, 1.0f, false };
        e.setParameters (P (all));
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
