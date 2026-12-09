// Hazzard Bass - preview generator (made by Hazzard)
// Renders the plugin window to a PNG and processes a demo bass line to WAV
// files (dry / default / max), so the result can be seen and heard without a DAW.
//
// usage: HazzardBassPreview <output-folder>

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

namespace
{
/** Simple demo bass line: detuned saw + sine sub with plucky envelope, plus a kick-ish thump. */
juce::AudioBuffer<float> makeDemoBass (double sr, double seconds)
{
    const int len = (int) (sr * seconds);
    juce::AudioBuffer<float> b (2, len);
    b.clear();

    const double bpm = 140.0, step = 60.0 / bpm / 2.0; // eighth notes
    const int notes[] = { 28, 28, 31, 28, 33, 31, 26, 28 }; // E1 E1 G1 E1 A1 G1 D1 E1
    double ph1 = 0, ph2 = 0, ph3 = 0;

    for (int i = 0; i < len; ++i)
    {
        const double t = i / sr;
        const int idx = (int) (t / step);
        const double tn = t - idx * step;
        const double f = 440.0 * std::pow (2.0, (notes[idx % 8] - 69) / 12.0);

        ph1 += f / sr;         ph1 -= std::floor (ph1);
        ph2 += f * 1.006 / sr; ph2 -= std::floor (ph2);
        ph3 += f / sr;         ph3 -= std::floor (ph3);

        const double env = std::exp (-tn * 5.0) * (1.0 - std::exp (-tn * 400.0));
        const double saw = (2.0 * ph1 - 1.0) + (2.0 * ph2 - 1.0);
        const double sub = std::sin (2.0 * juce::MathConstants<double>::pi * ph3);

        // crude lowpass on the saw by mixing with the sub
        double s = env * (0.08 * saw + 0.35 * sub);

        // kick on every quarter
        const double tq = std::fmod (t, step * 2.0);
        const double kf = 45.0 + 120.0 * std::exp (-tq * 35.0);
        s += 0.35 * std::sin (2.0 * juce::MathConstants<double>::pi * kf * tq) * std::exp (-tq * 9.0);

        b.setSample (0, i, (float) s);
        b.setSample (1, i, (float) s);
    }
    return b;
}

void writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    if (auto* w = wav.createWriterFor (os.get(), sr, (unsigned) b.getNumChannels(), 24, {}, 0))
    {
        os.release();
        std::unique_ptr<juce::AudioFormatWriter> writer (w);
        writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }
}

juce::AudioBuffer<float> processWith (const juce::AudioBuffer<float>& in, double sr,
                                      float bass, bool on, float sat)
{
    HazzardBassProcessor p;
    p.apvts.getParameter (ParamIDs::bass)->setValueNotifyingHost (bass / 100.0f);
    p.apvts.getParameter (ParamIDs::boostOn)->setValueNotifyingHost (on ? 1.0f : 0.0f);
    p.apvts.getParameter (ParamIDs::saturation)->setValueNotifyingHost (sat / 100.0f);

    const int block = 512;
    p.setPlayConfigDetails (2, 2, sr, block);
    p.prepareToPlay (sr, block);
    const int lat = p.getLatencySamples();

    juce::AudioBuffer<float> out (2, in.getNumSamples());
    out.clear();
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;

    for (int pos = 0; pos < in.getNumSamples() + lat; pos += block)
    {
        buf.clear();
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < block; ++i)
                if (pos + i < in.getNumSamples())
                    buf.setSample (c, i, in.getSample (c, pos + i));
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < block; ++i)
            {
                const int o = pos + i - lat;
                if (o >= 0 && o < out.getNumSamples())
                    out.setSample (c, o, buf.getSample (c, i));
            }
    }
    return out;
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    const juce::File outDir (argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                      : juce::File::getCurrentWorkingDirectory());
    outDir.createDirectory();

    // ---- screenshots ------------------------------------------------------
    auto shot = [&] (float bass, bool on, float sat, const juce::String& name)
    {
        HazzardBassProcessor p;
        p.apvts.getParameter (ParamIDs::bass)->setValueNotifyingHost (bass / 100.0f);
        p.apvts.getParameter (ParamIDs::boostOn)->setValueNotifyingHost (on ? 1.0f : 0.0f);
        p.apvts.getParameter (ParamIDs::saturation)->setValueNotifyingHost (sat / 100.0f);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto f = outDir.getChildFile (name);
        f.deleteFile();
        juce::FileOutputStream fos (f);
        juce::PNGImageFormat().writeImageToStream (img, fos);
        std::printf ("wrote %s\n", f.getFullPathName().toRawUTF8());
    };
    shot (65.0f, true, 40.0f, "preview-on.png");
    shot (65.0f, false, 40.0f, "preview-off.png");

    // ---- audio ------------------------------------------------------------
    const double sr = 48000.0;
    auto dry = makeDemoBass (sr, 8.0);
    writeWav (outDir.getChildFile ("1-original.wav"), dry, sr);
    writeWav (outDir.getChildFile ("2-hazzard-padrao.wav"), processWith (dry, sr, 50.0f, true, 25.0f), sr);
    writeWav (outDir.getChildFile ("3-hazzard-grave-max.wav"), processWith (dry, sr, 100.0f, true, 0.0f), sr);
    writeWav (outDir.getChildFile ("4-hazzard-saturacao-max.wav"), processWith (dry, sr, 0.0f, false, 100.0f), sr);
    writeWav (outDir.getChildFile ("5-hazzard-tudo-max.wav"), processWith (dry, sr, 100.0f, true, 100.0f), sr);
    std::printf ("wrote audio previews\n");
    return 0;
}
