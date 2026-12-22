// Renders the SKWIDE editor to a PNG without a host, after playing a stereo psy loop through it.
//   SkwideShot <out.png> [preset index] [scale]
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto out = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "skwide.png");
    SkwideAudioProcessor proc;
    const double sr = 48000.0;
    proc.setPlayConfigDetails (2, 2, sr, 512);
    proc.prepareToPlay (sr, 512);
    if (argc > 2)
        proc.setCurrentProgram (juce::String (argv[2]).getIntValue());
    std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
    if (argc > 3)
        editor->setSize (juce::roundToInt (1200.0 * juce::String (argv[3]).getDoubleValue()), juce::roundToInt (952.0 * juce::String (argv[3]).getDoubleValue()));

    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    juce::Random rnd (7);
    int pos = 0;
    for (int frame = 0; frame < 60; ++frame)
    {
        for (int k = 0; k < 4; ++k, pos += 512)
        {
            for (int i = 0; i < 512; ++i)
            {
                const double t = (pos + i) / sr;
                double l = 0.0, r = 0.0;
                for (double hz : { 220.0, 330.0, 523.0 })
                {
                    l += (std::fmod (hz * 0.997 * t, 1.0) * 2.0 - 1.0) * 0.07;
                    r += (std::fmod (hz * 1.004 * t, 1.0) * 2.0 - 1.0) * 0.07;
                }
                const double sub = std::sin (juce::MathConstants<double>::twoPi * 55.0 * t) * 0.25, n = (rnd.nextFloat() - 0.5f) * 0.08;
                buf.setSample (0, i, (float) (l + sub + n));
                buf.setSample (1, i, (float) (r + sub + n));
            }
            proc.processBlock (buf, midi);
        }
        juce::MessageManager::getInstance()->runDispatchLoopUntil (35);
    }

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    const bool ok = stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream);
    std::printf ("%s %s (%dx%d)\n", ok ? "wrote" : "could not write", out.getFullPathName().toRawUTF8(), image.getWidth(), image.getHeight());
    editor.reset();
    return ok ? 0 : 1;
}
