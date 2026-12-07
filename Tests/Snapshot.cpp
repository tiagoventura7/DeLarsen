// Dev tool: renders the editor while a feedback loop is being processed and
// saves PNG screenshots (used for the README).  Usage: DeLarsenSnapshot <outdir>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());

    for (int lang = 0; lang < 2; ++lang)
    {
        DeLarsenProcessor proc;
        proc.setLanguage (lang);
        proc.setPlayConfigDetails (2, 2, 48000.0, 256);
        proc.prepareToPlay (48000.0, 256);

        // simple loop: voice-ish pulses + two room modes above unity gain
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        std::vector<float> hist (48000 * 6, 0.0f);
        double ph = 0; int n = 0;
        float z[3][2] {};
        const double fr[3] = { 1250.0, 2730.0, 640.0 };
        const float  gn[3] = { 1.35f, 1.2f, 1.25f };
        for (int blk = 0; blk < 48000 * 5 / 256; ++blk)
        {
            for (int i = 0; i < 256; ++i, ++n)
            {
                ph += (150.0 + 30.0 * std::sin (n / 9000.0)) / 48000.0;
                float s = 0.0f;
                if (ph >= 1.0) { ph -= 1.0; s = 0.6f; }
                float y = n >= 480 ? hist[(size_t) (n - 480)] : 0.0f, fb = 0.15f * y;
                for (int r = 0; r < 3; ++r)
                {
                    const double w = juce::MathConstants<double>::twoPi * fr[r] / 48000.0, al = std::sin (w) / 50.0, a0 = 1 + al;
                    const float b0 = (float) (al / a0), a1 = (float) (-2 * std::cos (w) / a0), a2 = (float) ((1 - al) / a0);
                    const float o = b0 * y + z[r][0];
                    z[r][0] = -a1 * o + z[r][1];
                    z[r][1] = -b0 * y - a2 * o;
                    fb += o * gn[r];
                }
                buf.setSample (0, i, s + fb);
                buf.setSample (1, i, s + fb);
            }
            proc.processBlock (buf, midi);
            for (int i = 0; i < 256; ++i)
                hist[(size_t) (n - 256 + i)] = 4.0f * std::tanh (buf.getSample (0, i) / 4.0f);
        }

        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditorIfNeeded());
        ed->setSize (980, 580);
        for (int k = 0; k < 6; ++k)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (40);
            proc.processBlock (buf, midi);
        }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = outDir.getChildFile (lang == 0 ? "screenshot-pt.png" : "screenshot-en.png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("saved %s\n", f.getFullPathName().toRawUTF8());
        ed.reset();
        proc.editorBeingDeleted (nullptr);
    }
    return 0;
}
