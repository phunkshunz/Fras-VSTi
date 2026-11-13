#pragma once

#include "PluginProcessor.h"
#include "Gui.h"
#include "About.h"
#include "Licens.h"

class FrasContent;

class FrasEditor : public juce::AudioProcessorEditor
{
public:
    explicit FrasEditor (FrasProcessor&);
    ~FrasEditor() override;
    void resized() override;
    static constexpr int kW = 1050, kH = 700;   // kompakt (förut 1120 x 790)
    FrasProcessor& proc;

private:
    ArmLnF lnf;
    void byggPanel();
    std::unique_ptr<FrasContent> content;
    sprak::Knapp sprakKnapp;
    licens::Ruta licensRuta; // fullversionen: ber om nyckeln tills maskinen är upplåst
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FrasEditor)
};
