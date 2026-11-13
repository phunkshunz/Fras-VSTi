// Ritar FRÄS-panelen till PNG: FrasSnapshot ut.png [skala]
#include "PluginEditor.h"
#include <cstdio>
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String out = argc > 1 ? argv[1] : "panel.png";
    const float scale = argc > 2 ? (float) std::atof (argv[2]) : 1.0f;
    sprak::laddaOm(); sprak::sattEngelska (false);
    if (out == "presets")
    {
        // alla lägen genom hela pluggen: inga toppar, inga NaN
        int bad = 0; float worst = 0;
        for (int i = 0; i < (int) fr::presets().size(); ++i)
        {
            FrasProcessor q; q.setRateAndBufferSizeDetails (48000.0, 512); q.prepareToPlay (48000.0, 512);
            q.applyPreset (i);
            juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; float pk = 0; bool fin = true;
            for (int blk = 0; blk < 94 * 4; ++blk)
            {
                for (int s = 0; s < 512; ++s) { const double t = (blk * 512 + s) / 48000.0, ph = std::fmod (t, 0.5);
                    const float v = (float) (0.5 * std::exp (-ph * 14.0) * std::sin (6.283 * 60 * t) + 0.2 * std::sin (6.283 * 440 * t));
                    b.setSample (0, s, v); b.setSample (1, s, v); }
                q.processBlock (b, m);
                for (int c = 0; c < 2; ++c) for (int s = 0; s < 512; ++s) { const float x = b.getSample (c, s); if (! std::isfinite (x)) fin = false; pk = std::max (pk, std::fabs (x)); }
            }
            worst = std::max (worst, pk);
            if (! fin || pk > 1.25f) { ++bad; std::printf ("  FEL %s / %s topp %.2f\n", fr::presets()[(size_t) i].cat, fr::presets()[(size_t) i].name, pk); }
        }
        std::printf ("LÄGEN    %d lägen, högsta topp %.2f, %d fel\n", (int) fr::presets().size(), worst, bad);
        return bad ? 1 : 0;
    }
    FrasProcessor p; p.setRateAndBufferSizeDetails (48000.0, 512); p.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    for (int i = 0; i < 8; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (30);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
    juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (out)); f.deleteFile();
    juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    std::printf ("wrote %s (%dx%d)\n", out.toRawUTF8(), img.getWidth(), img.getHeight());
}
