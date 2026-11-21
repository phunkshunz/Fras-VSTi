#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "Engine.h"
#include "Nav.h"
#include "Presets.h"

// DEMO: byggs med -DFRAS_DEMO=ON. Samma kod, men bara några rattar öppna.
#ifndef FRAS_DEMO
 #define FRAS_DEMO 0
#endif

class FrasProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    FrasProcessor();
    ~FrasProcessor() override { stopTimer(); }
    mh::Nav nav;
    mh::NavMotor navMotor;
    std::atomic<bool> navReady { false };
    int navTries = 0;
    void foljMotorn (fr::Patch& p, int n);

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    static constexpr bool isDemo = FRAS_DEMO != 0;
    const juce::String getName() const override { return juce::String::fromUTF8 (isDemo ? "FRÄS DEMO" : "FRÄS"); }
    // Demons sex lägen, ett ur varje kategori (index i presets())
    static const std::vector<int>& demoPresets();
    static bool presetAllowed (int index);
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }   // MIDI UT: huggen som noter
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

    // SCENER: 8 sparade lägen. Hämtas med knapparna eller MIDI C3-G3.
    static constexpr int kScenes = 8;
    void storeScene (int i);
    void recallScene (int i);
    bool sceneStored (int i) const { return i >= 0 && i < kScenes && ! scenes[(size_t) i].empty(); }
    std::atomic<int> currentScene { -1 };

    // Läser rattarna till en Patch. Används av ljudet och av GUI:t.
    fr::Patch readPatch() const;

    juce::AudioProcessorValueTreeState apvts;
    fr::Engine engine;
    std::atomic<int> currentPreset { -1 };
    std::atomic<bool> playingLive { false };

private:
    void timerCallback() override;
   #if FRAS_DEMO
    std::vector<std::pair<juce::String, float>> demoLocked; // låsta parametrar och deras värden i läget
    void captureDemoLocks();
   #endif
    static bool sceneSkips (const juce::String& id) { return id == "mix" || id == "ut" || id == "fyll" || id == "glid" || id == "midiut"; }
    struct Glide { juce::String id; float from, to; };
    std::vector<Glide> glide;
    double glideStart = 0.0, glideLen = 0.0;

    double freePpq = 0.0;
    std::vector<float> monoBuf;
    std::vector<fr::MidiEv> midiEvents;
    std::array<std::vector<std::pair<juce::String, float>>, kScenes> scenes;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FrasProcessor)
};
