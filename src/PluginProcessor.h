#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "Engine.h"
#include "Presets.h"

class FrasProcessor : public juce::AudioProcessor
{
public:
    FrasProcessor();
    ~FrasProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return juce::String::fromUTF8 ("FRÄS"); }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void setParam (const juce::String& id, float realValue);
    void applyPreset (int index);
    void randomiseAll();
    void randomiseLane (int lane);

    // Läser rattarna till en Patch. Används av ljudet och av GUI:t.
    fr::Patch readPatch() const;

    juce::AudioProcessorValueTreeState apvts;
    fr::Engine engine;
    std::atomic<int> currentPreset { -1 };
    std::atomic<bool> playingLive { false };

private:
    double freePpq = 0.0;
    std::vector<float> monoBuf;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FrasProcessor)
};
