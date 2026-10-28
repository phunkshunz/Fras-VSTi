#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// FRÄS: alla parametrar på ett ställe.
// Fyra former (lanes). Varje hörn i en form är ett hugg i ljudet.
namespace fr
{
constexpr int kLanes = 4;
constexpr int kMaxSides = 16;

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

// Effekterna en form kan hugga med
enum Fx { FxPop = 0, FxSkar, FxStutt, FxKrasch, FxKam, FxTyst, FxCount };

inline const juce::StringArray& fxNames()
{
    static const juce::StringArray n { "POP", u8 ("SKÄR"), "STUTT", "KRASCH", "KAM", "TYST" };
    return n;
}

inline const juce::StringArray& fxHelp()
{
    static const juce::StringArray n {
        u8 ("Resonant lowpass som öppnar och smäller igen"),
        u8 ("Highpass som skär bort botten i ett hugg"),
        u8 ("Hackar upp en bit ljud och upprepar den"),
        u8 ("Bitkross och sänkt samplerate"),
        u8 ("Kamfilter med tonhöjd, metalliskt"),
        u8 ("Tystar ljudet: hål i grooven")
    };
    return n;
}

// Hur lång tid ett varv runt cirkeln tar
inline const juce::StringArray& taktNames()
{
    static const juce::StringArray n { u8 ("1/2 takt"), "1 takt", "2 takter", "4 takter" };
    return n;
}
inline double taktBeats (int i) { static const double b[] = { 2.0, 4.0, 8.0, 16.0 }; return b[juce::jlimit (0, 3, i)]; }

inline juce::String lid (int lane, const char* name) { return "l" + juce::String (lane + 1) + "_" + name; }

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; });
    auto bip = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (roundToInt (v * 100.0f)); });

    static const int defSides[] = { 4, 3, 5, 7 };
    static const int defFx[]    = { FxPop, FxStutt, FxKrasch, FxKam };
    static const bool defOn[]   = { true, true, false, false };

    for (int i = 0; i < kLanes; ++i)
    {
        const String n = "Form " + String (i + 1) + " ";
        l.add (std::make_unique<AudioParameterBool> (ParameterID { lid (i, "on"), 1 }, n + "Pa", defOn[i]));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { lid (i, "fx"), 1 }, n + "Effekt", fxNames(), defFx[i]));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { lid (i, "sides"), 1 }, n + "Horn", 1, kMaxSides, defSides[i]));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { lid (i, "rot"), 1 }, n + "Vrid", NormalisableRange<float> (0.0f, 1.0f), 0.0f,
                   AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 360.0f)) + String::fromUTF8 ("°"); })));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { lid (i, "spin"), 1 }, n + "Snurr", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, bip));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { lid (i, "amt"), 1 }, n + "Djup", NormalisableRange<float> (0.0f, 1.0f), 0.8f, pct));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { lid (i, "tone"), 1 }, n + "Ton", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { lid (i, "len"), 1 }, n + "Langd", NormalisableRange<float> (0.02f, 1.0f, 0.0f, 0.6f), 0.35f, pct));
    }

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "takt", 1 }, "Takt", taktNames(), 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "svang", 1 }, "Svang", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "kaos", 1 }, "Kaos", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "makro", 1 }, "Makro", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "linjar", 1 }, "Linjar", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ut", 1 }, "Ut", NormalisableRange<float> (-24.0f, 12.0f), 0.0f,
               AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));
    return l;
}
} // namespace fr
