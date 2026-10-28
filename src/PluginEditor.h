#pragma once

#include "PluginProcessor.h"
#include "Gui.h"
#include "About.h"

class FrasContent;

class FrasEditor : public juce::AudioProcessorEditor
{
public:
    explicit FrasEditor (FrasProcessor&);
    ~FrasEditor() override;
    void resized() override;
    static constexpr int kW = 1120, kH = 740;
    FrasProcessor& proc;

private:
    ArmLnF lnf;
    std::unique_ptr<FrasContent> content;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FrasEditor)
};
