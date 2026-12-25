#include <juce_audio_processors/juce_audio_processors.h>
#include "../src/Sprak.h"
#include <iostream>
#include <set>
#include <vector>

static void collectText (juce::Component& c, std::set<std::string>& values)
{
    if (auto* b = dynamic_cast<juce::Button*> (&c)) values.insert (b->getButtonText().toStdString());
    if (auto* b = dynamic_cast<juce::ComboBox*> (&c))
    {
        values.insert (b->getText().toStdString());
        for (int i = 0; i < b->getNumItems(); ++i)
            values.insert (b->getItemText (i).toStdString());
    }
    for (auto* child : c.getChildren()) collectText (*child, values);
}
int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());
    processor->setRateAndBufferSizeDetails (48000, 512);
    processor->prepareToPlay (48000, 512);
    std::vector<float> original;
    for (auto* p : processor->getParameters()) original.push_back (p->getValue());
    sprak::laddaOm();
    const auto prior = sprak::engelska();
    int result = 0;
    for (bool english : { true, false })
    {
        sprak::sattEngelska (english);
        std::unique_ptr<juce::AudioProcessorEditor> editor (processor->createEditor());
        if (! editor || ! editor->isResizable()) { result = 1; break; }
        auto* bounds = editor->getConstrainer();
        if (! bounds || bounds->getMinimumWidth() <= 0 ||
            bounds->getMaximumWidth() <= bounds->getMinimumWidth()) { result = 2; break; }
        const auto normal = editor->getLocalBounds();
        for (auto width : { bounds->getMinimumWidth(), bounds->getMaximumWidth(), normal.getWidth() })
        {
            const auto height = juce::roundToInt (width / bounds->getFixedAspectRatio());
            editor->setSize (width, height);
            juce::Component* surface = nullptr;
            sprak::Knapp* language = nullptr;
            for (auto* child : editor->getChildren())
            {
                if (auto* candidate = dynamic_cast<sprak::Knapp*> (child)) language = candidate;
                auto r = child->getBoundsInParent();
                if (child->isVisible() && std::abs (r.getWidth() - width) <= 3 &&
                    std::abs (r.getHeight() - height) <= 3)
                {
                    if (! surface || child->getNumChildComponents() > surface->getNumChildComponents())
                        surface = child;
                }
            }
            std::cout << (english ? "EN" : "SV") << " " << width << " x " << height
                      << " fitted=" << (surface != nullptr) << " language=" << (language != nullptr) << std::endl;
            if (! surface || ! language || ! language->isVisible()) { result = 3; break; }
            auto image = surface->createComponentSnapshot (surface->getLocalBounds());
            if (! image.isValid()) { result = 4; break; }
            if (width == normal.getWidth())
            {
                std::set<std::string> values;
                collectText (*surface, values);
                const std::vector<std::string> required = english
                    ? std::vector<std::string>{"SHAPE 1","CORNER: ONE FX","BASS GUARD OFF","FILTER: CLEAN","KEY: FREE","FOLLOW OFF","SCENE: INSTANT","MIDI OUT","STUTTER","1 bar"}
                    : std::vector<std::string>{u8"FORM 1",u8"HÖRN: EN EFFEKT",u8"BAS-SKYDD AV",u8"FILTER: REN",u8"TONART: FRI",u8"FÖLJ AV",u8"SCEN: DIREKT",u8"MIDI UT",u8"STUTT",u8"1 takt"};
                for (auto& expected : required)
                    if (values.count (expected) != 1)
                    {
                        std::cerr << "Missing actual localized control: " << expected << std::endl;
                        result = 6;
                    }
                if (result != 0) break;
                // Compose the actual panel and its actual language button at their native
                // positions. This excludes the separate activation dialog, not the license logic.
                auto button = language->createComponentSnapshot (language->getLocalBounds());
                juce::Graphics g (image);
                const auto r = language->getBoundsInParent();
                g.drawImageAt (button, r.getX(), r.getY());
                juce::FileOutputStream stream (juce::File::getCurrentWorkingDirectory().getChildFile (
                    english ? "panel_en.png" : "panel_sv.png"));
                if (! stream.openedOk() || ! juce::PNGImageFormat().writeImageToStream (image, stream)) { result = 5; break; }
                stream.flush();
                if (english && ! juce::File::getCurrentWorkingDirectory().getChildFile ("panel_en.png")
                                  .copyFileTo (juce::File::getCurrentWorkingDirectory().getChildFile ("panel.png"))) { result = 8; break; }
            }
        }
        editor.reset();
        if (result != 0) break;
        size_t i = 0;
        for (auto* p : processor->getParameters())
            if (i >= original.size() || std::abs (p->getValue() - original[i++]) > 1.0e-6f)
            {
                std::cerr << "Audio parameter changed during locale render" << std::endl;
                result = 7; break;
            }
        if (result) break;
    }
    sprak::sattEngelska (prior);
    processor->releaseResources();
    return result;
}
