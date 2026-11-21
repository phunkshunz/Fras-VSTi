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
// Nya effekter ligger sist så att gamla projekt laddar rätt
enum Fx { FxPop = 0, FxSkar, FxStutt, FxKrasch, FxKam, FxTyst, FxTejp, FxBak, FxFrys,
          FxFlans, FxRing, FxDub, FxSkift, FxFormant, FxPisk, FxOmvand,
          FxSvep, FxStig, FxFas,   // FRÄS 1.0: effekter som rör sig under hugget
          FxCount };

inline const juce::StringArray& fxNames()
{
    static const juce::StringArray n { "POP", u8 ("SKÄR"), "STUTT", "KRASCH", "KAM", "TYST", "TEJPSTOPP", u8 ("BAKLÄNGES"), "FRYS",
                                       u8 ("FLÄNS"), "RING", "DUB-KAST", "SKIFT", "FORMANT", "PISK", u8 ("OMVÄND SVANS"),
                                       "SVEP", "STIG", "FAS" };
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
        u8 ("Tystar ljudet: hål i grooven"),
        u8 ("Bandet bromsar in. Ton = hur snabbt"),
        u8 ("Spelar senaste biten baklänges"),
        u8 ("Fryser ett litet korn till en ton som står kvar"),
        u8 ("Jetsvep: en kort fördröjning som glider. Ton = hur djupt"),
        u8 ("Ringmodulator: metalliskt, robotaktigt. Ton = bärvågens tonhöjd"),
        u8 ("Bara hugget kastas in i ett pingpong-eko. Ton = 1/8, 3/16, 1/4 eller 3/8"),
        u8 ("Hugget hoppar i tonhöjd. Ton = -12, -7, -5, +5, +7 eller +12 halvtoner"),
        u8 ("Ljudet pratar: formanter glider mellan vokaler. Ton = vilken vokal"),
        u8 ("Ljudet piskas från ena sidan till den andra"),
        u8 ("Det som nyss lät spelas baklänges genom ett rum och sväller upp. Ton = längd"),
        u8 ("Filtersvep över hela hugget. Ton under mitten = stänger, över mitten = öppnar"),
        u8 ("Tonhöjden glider under hugget till ett intervall. Ton = -12, -7, -5, +5, +7 eller +12"),
        u8 ("Phaser som sveper under hugget. Ton = hur många svep")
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

// Villkor per form (efter Elektrons trig conditions)
inline const juce::StringArray& condNames()
{
    static const juce::StringArray n { "ALLTID", "1:2", "2:2", "1:4", "2:4", "3:4", "4:4", "FYLL", "EJ FYLL", "GRANNE" };
    return n;
}
inline const juce::StringArray& condHelp()
{
    static const juce::StringArray n {
        u8 ("Hugger varje varv"),
        u8 ("Bara första varvet av två"), u8 ("Bara andra varvet av två"),
        u8 ("Bara varv 1 av 4"), u8 ("Bara varv 2 av 4"), u8 ("Bara varv 3 av 4"), u8 ("Bara varv 4 av 4"),
        u8 ("Bara när FYLL är på"), u8 ("Bara när FYLL är av"),
        u8 ("Bara när formen ovanför nyss huggit")
    };
    return n;
}

// DÉJÀ VU: hur många varv kaoset upprepas över
inline const juce::StringArray& loopNames()
{
    static const juce::StringArray n { "LOOP AV", "1 varv", "2 varv", "4 varv", "8 varv", "16 varv" };
    return n;
}
inline int loopVarv (int i) { static const int v[] = { 0, 1, 2, 4, 8, 16 }; return v[juce::jlimit (0, 5, i)]; }

// Automatisk fyll sista takten i varje fras
inline const juce::StringArray& frasNames()
{
    static const juce::StringArray n { "FRASFYLL AV", "var 2:a takt", "var 4:e takt", "var 8:e takt", "var 16:e takt" };
    return n;
}
inline int frasTakter (int i) { static const int v[] = { 0, 2, 4, 8, 16 }; return v[juce::jlimit (0, 4, i)]; }

// Nya val i 0.5 (ligger sist i parameterlistan så att gamla projekt och automation behåller sina platser)
inline const juce::StringArray& fx2ModeNames()
{
    static const juce::StringArray n { u8 ("HÖRN: EN EFFEKT"), u8 ("HÖRN: VARANNAT"), u8 ("HÖRN: SISTA"), u8 ("HÖRN: SLUMP") };
    return n;
}
inline const juce::StringArray& basNames()
{
    static const juce::StringArray n { "BAS-SKYDD AV", "BAS-SKYDD 80 Hz", "BAS-SKYDD 120 Hz", "BAS-SKYDD 180 Hz" };
    return n;
}
inline float basHz (int i) { static const float v[] = { 0.0f, 80.0f, 120.0f, 180.0f }; return v[juce::jlimit (0, 3, i)]; }
inline const juce::StringArray& karaktarNames()
{
    static const juce::StringArray n { "FILTER: REN", "FILTER: FET", "FILTER: ARG" };
    return n;
}
inline const juce::StringArray& tonartNames()
{
    static const juce::StringArray n { "TONART: FRI", "TONART C", "TONART C#", "TONART D", "TONART D#", "TONART E", "TONART F",
                                       "TONART F#", "TONART G", "TONART G#", "TONART A", "TONART A#", "TONART B" };
    return n;
}
inline const juce::StringArray& foljNames()
{
    static const juce::StringArray n { u8 ("FÖLJ AV"), u8 ("FÖLJ LÄTT"), u8 ("FÖLJ MEDEL"), u8 ("FÖLJ FULL") };
    return n;
}
inline float foljAmt (int i) { static const float v[] = { 0.0f, 0.33f, 0.66f, 1.0f }; return v[juce::jlimit (0, 3, i)]; }
inline const juce::StringArray& glidNames()
{
    static const juce::StringArray n { "SCEN: DIREKT", "SCEN: GLID 1 takt", "SCEN: GLID 2 takter", "SCEN: GLID 4 takter" };
    return n;
}
inline double glidBeats (int i) { static const double v[] = { 0.0, 4.0, 8.0, 16.0 }; return v[juce::jlimit (0, 3, i)]; }

inline const juce::StringArray& langNames()
{
    static const juce::StringArray n { u8 ("HUGG: VANLIGA"), u8 ("HUGG: x2"), u8 ("HUGG: x4"), u8 ("HUGG: x8") };
    return n;
}
inline float langMul (int i) { static const float v[] = { 1.0f, 2.0f, 4.0f, 8.0f }; return v[juce::jlimit (0, 3, i)]; }
inline const juce::StringArray& omkastNames()
{
    static const juce::StringArray n { "OMKAST: BYT", "OMKAST: EKO", "OMKAST: HOPP", "OMKAST: SLUMP" };
    return n;
}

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
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { lid (i, "cond"), 2 }, n + "Villkor", condNames(), 0));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { lid (i, "len"), 1 }, n + "Langd", NormalisableRange<float> (0.02f, 1.0f, 0.0f, 0.6f), 0.35f, pct));
    }

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "takt", 1 }, "Takt", taktNames(), 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "svang", 1 }, "Svang", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "kaos", 1 }, "Kaos", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "makro", 1 }, "Makro", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "linjar", 1 }, "Linjar", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "loop", 2 }, "Loop", loopNames(), 2));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "dejavu", 2 }, "Deja vu", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "fyll", 2 }, "Fyll", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "frasfyll", 2 }, "Frasfyll", frasNames(), 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "kspar", 2 }, "Kickspar", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "pump", 2 }, "Pump", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ut", 1 }, "Ut", NormalisableRange<float> (-24.0f, 12.0f), 0.0f,
               AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));

    // ---- 0.5: effekt per hörn, bas-skydd, karaktär, tonart, följ, scenglid, MIDI ut
    for (int i = 0; i < kLanes; ++i)
    {
        const String n = "Form " + String (i + 1) + " ";
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { lid (i, "fx2m"), 1 }, n + "Horn-lage", fx2ModeNames(), 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { lid (i, "fx2"), 1 }, n + "Effekt 2", fxNames(), FxStutt));
    }
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bas", 1 }, "Bas-skydd", basNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "karaktar", 1 }, "Filterkaraktar", karaktarNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "tonart", 1 }, "Tonart", tonartNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "folj", 1 }, "Folj", foljNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "glid", 1 }, "Scenglid", glidNames(), 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "midiut", 1 }, "MIDI ut", false));
    // ---- 1.0: stöka roligare
    // MOTOR (1.1): hur mycket FRÄS följer motorn i BETONG via NAV. Ingen motor = som förut.
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "motor", 1 }, "Motor", NormalisableRange<float> (0.0f, 1.0f), 0.7f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "stok", 1 }, u8 ("Stökighet"), NormalisableRange<float> (0.0f, 1.0f), 0.5f,
               AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) {
                   return v < 0.48f ? u8 ("LUGN ") + String (roundToInt ((0.5f - v) * 200.0f)) : (v > 0.52f ? u8 ("STÖK ") + String (roundToInt ((v - 0.5f) * 200.0f)) : String ("MITT")); })));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "svans", 1 }, "Svans", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "lang", 1 }, u8 ("Långa hugg"), langNames(), 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "smet", 1 }, "Mjuka kanter", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "omkast", 1 }, "Omkast", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "omkstil", 1 }, "Omkast stil", omkastNames(), 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "frasbygge", 1 }, "Frasbygge", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    return l;
}
} // namespace fr
