// Subforge - preview generator (made by Hazzard)
// Renders the plugin window to a PNG and processes a demo bass line to WAV
// files (dry / default / max), so the result can be seen and heard without a DAW.
//
// usage: SubforgePreview <output-folder>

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

juce::AudioBuffer<float> processWith (const juce::AudioBuffer<float>& in, double sr, int preset)
{
    SubforgeProcessor p;
    p.setCurrentProgram (preset);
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
    const double sr = 48000.0;
    auto dry = makeDemoBass (sr, 8.0);
    if (argc > 2 && juce::String (argv[2]) == "--sine")   // analysis mode: pure 55 Hz tone at -12 dBFS
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < dry.getNumSamples(); ++i)
                dry.setSample (c, i, 0.25f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 55.0 * i / sr));

    auto shot = [&] (int preset, bool on, const juce::String& name)
    {
        SubforgeProcessor p;
        p.setCurrentProgram (preset);
        p.apvts.getParameter (ParamIDs::boostOn)->setValueNotifyingHost (on ? 1.0f : 0.0f);
        p.setPlayConfigDetails (2, 2, sr, 512);
        p.prepareToPlay (sr, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* sed = dynamic_cast<SubforgeEditor*> (ed.get());

        // play ~1.5 s of the demo so the analyzer and meters have something to show
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        for (int pos = 0; pos < (int) (sr * 1.5); pos += 512)
        {
            for (int c = 0; c < 2; ++c)
                buf.copyFrom (c, 0, dry, c, pos, 512);
            p.processBlock (buf, midi);
            if (sed != nullptr && (pos / 512) % 3 == 0)
                sed->pumpForPreview (1);
        }

        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto f = outDir.getChildFile (name);
        f.deleteFile();
        juce::FileOutputStream fos (f);
        juce::PNGImageFormat().writeImageToStream (img, fos);
        std::printf ("wrote %s\n", f.getFullPathName().toRawUTF8());
    };
    shot (1, true, "preview-on.png");
    shot (1, false, "preview-off.png");

    // ---- audio: one file per preset -----------------------------------------
    writeWav (outDir.getChildFile ("00-original.wav"), dry, sr);
    SubforgeProcessor names;
    for (int i = 0; i < names.getNumPrograms(); ++i)
    {
        auto fileName = juce::String (i + 1).paddedLeft ('0', 2) + "-"
                      + juce::File::createLegalFileName (names.getProgramName (i)).replaceCharacter (' ', '-') + ".wav";
        writeWav (outDir.getChildFile (fileName), processWith (dry, sr, i), sr);
    }
    std::printf ("wrote audio previews\n");
    return 0;
}
