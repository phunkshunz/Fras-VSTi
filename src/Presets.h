#pragma once

#include "Params.h"

// Fabrikslägen. Varje rad: på, effekt, hörn, vrid (grader), snurr, djup, ton, längd, villkor.
// Efter LINJÄR: loop (0 av, 1/2/4/8/16 varv), déjà vu, frasfyll (0 av, 2/4/8/16 takter), kickspärr, pump.
namespace fr
{
struct PLane { bool on; int fx; int sides; float rotDeg, spin, amt, tone, len; int cond; };
// 0.5: andra effekt per hörn (fx2, läge 0 av / 1 varannat / 2 sista / 3 slump)
struct PX { int fx2 = -1; int fx2mode = 0; };
struct Preset
{
    const char* cat;
    const char* name;
    PLane l[kLanes];
    int takt; float svang, kaos, makro; bool linjar;
    int loop; float dejavu; int fras; bool kspar; float pump;
    PX x[kLanes] {};
    int bas = 0, karaktar = 0, folj = 0;   // bas-skydd (0 av, 1 80, 2 120, 3 180 Hz), filterkaraktär, följ
    // 1.0: stökighet, svans, långa hugg (0-3), mjuka kanter, omkast, omkast-stil, frasbygge
    float stok = 0.5f, svans = 0.0f; int lang = 0; float smet = 0.0f, omkast = 0.0f; int omkstil = 0; float bygg = 0.0f;
};

inline const juce::StringArray& presetCats()
{
    static const juce::StringArray c { "FUNK", u8 ("STÖK"), u8 ("LINJÄRT"), "FABRIK", u8 ("DÉJÀ VU"), "KICKEN STYR", "DUB", u8 ("METALL & RÖST"), "PROFFS", "GROOVE" };
    return c;
}

inline const std::vector<Preset>& presets()
{
    static const PLane off { false, FxPop, 4, 0, 0, 0.5f, 0.5f, 0.3f };
    static const std::vector<Preset> p {
        // ---------- FUNK: sväng, ghost-hugg och studsiga filter
        { "FUNK", "Femkantig funk",   { { true, FxPop, 5, 0, 0, 0.8f, 0.62f, 0.45f }, { true, FxTyst, 8, 22, 0, 0.55f, 0.5f, 0.25f }, off, off }, 1, 0.45f, 0.0f, 0.5f, false },
        { "FUNK", "Gummiband",        { { true, FxPop, 3, 0, 0, 0.9f, 0.55f, 0.7f }, { true, FxPop, 4, 45, 0, 0.6f, 0.8f, 0.3f }, { true, FxTyst, 16, 0, 0, 0.3f, 0.5f, 0.2f }, off }, 1, 0.55f, 0.05f, 0.5f, false },
        { "FUNK", "Wah-maskin",       { { true, FxPop, 6, 30, 0.2f, 0.85f, 0.7f, 0.55f }, { true, FxSkar, 5, 0, 0, 0.5f, 0.35f, 0.35f }, off, off }, 1, 0.35f, 0.0f, 0.55f, false },
        { "FUNK", "Sjuan svajar",     { { true, FxPop, 7, 0, 0, 0.8f, 0.5f, 0.5f }, { true, FxStutt, 4, 90, 0, 0.6f, 0.25f, 0.4f }, off, off }, 1, 0.3f, 0.0f, 0.5f, false },
        { "FUNK", "Kliande ghost",    { { true, FxTyst, 12, 15, 0, 0.6f, 0.5f, 0.3f }, { true, FxPop, 3, 0, 0, 0.9f, 0.45f, 0.65f }, { true, FxKrasch, 5, 72, 0, 0.35f, 0.5f, 0.3f }, off }, 1, 0.6f, 0.08f, 0.5f, false },
        { "FUNK", "Studsboll",        { { true, FxPop, 4, 0, -0.3f, 0.9f, 0.85f, 0.25f }, { true, FxPop, 5, 36, 0.3f, 0.7f, 0.4f, 0.4f }, off, off }, 1, 0.4f, 0.0f, 0.5f, false },
        // ---------- STÖK: glitch, krasch och stutter som poppar runt
        { "STÖK", "Kugghjul",    { { true, FxStutt, 5, 0, 0, 0.9f, 0.25f, 0.5f }, { true, FxKrasch, 7, 25, 0, 0.7f, 0.65f, 0.4f }, { true, FxPop, 3, 60, 0.2f, 0.8f, 0.6f, 0.4f }, off }, 1, 0.2f, 0.25f, 0.6f, false },
        { "STÖK", "Spånkross",   { { true, FxKrasch, 9, 0, 0, 0.85f, 0.8f, 0.35f }, { true, FxStutt, 4, 45, 0.4f, 0.8f, 0.0f, 0.6f }, off, off }, 1, 0.1f, 0.35f, 0.65f, false },
        { "STÖK", "Glappkontakt", { { true, FxTyst, 11, 0, 0.5f, 0.9f, 0.5f, 0.2f }, { true, FxStutt, 6, 20, -0.4f, 0.7f, 0.5f, 0.45f }, { true, FxKam, 5, 70, 0, 0.6f, 0.4f, 0.4f }, off }, 1, 0.15f, 0.4f, 0.65f, false },
        { "STÖK", "Fräsen går",  { { true, FxPop, 7, 0, 0.6f, 0.9f, 0.7f, 0.3f }, { true, FxKam, 5, 0, -0.6f, 0.75f, 0.55f, 0.35f }, { true, FxKrasch, 3, 40, 0.3f, 0.6f, 0.7f, 0.5f }, { true, FxStutt, 9, 0, 0, 0.5f, 0.25f, 0.3f } }, 1, 0.2f, 0.45f, 0.75f, false },
        { "STÖK", "Bitsmulor",   { { true, FxKrasch, 16, 0, 0, 0.55f, 0.85f, 0.4f }, { true, FxStutt, 3, 15, 0, 0.85f, 0.5f, 0.55f }, off, off }, 1, 0.0f, 0.3f, 0.55f, false },
        { "STÖK", "Totalhaveri", { { true, FxStutt, 13, 0, 1.0f, 0.9f, 0.0f, 0.5f }, { true, FxKrasch, 7, 0, -1.0f, 0.8f, 0.9f, 0.4f }, { true, FxPop, 5, 0, 0.5f, 0.9f, 0.8f, 0.3f }, { true, FxKam, 11, 0, -0.5f, 0.7f, 0.7f, 0.3f } }, 1, 0.3f, 0.7f, 0.9f, false },
        // ---------- LINJÄRT: ett hugg åt gången, som linjärt trumspel
        { "LINJÄRT", "Gadd-hack",   { { true, FxPop, 4, 0, 0, 0.9f, 0.5f, 0.6f }, { true, FxSkar, 6, 0, 0, 0.7f, 0.5f, 0.5f }, { true, FxTyst, 5, 0, 0, 0.7f, 0.5f, 0.5f }, off }, 1, 0.35f, 0.0f, 0.5f, true },
        { "LINJÄRT", "Trappsteg",   { { true, FxPop, 3, 0, 0, 0.9f, 0.4f, 0.7f }, { true, FxPop, 5, 0, 0, 0.8f, 0.7f, 0.6f }, { true, FxPop, 7, 0, 0, 0.7f, 0.9f, 0.5f }, off }, 1, 0.2f, 0.0f, 0.5f, true },
        { "LINJÄRT", "Pingis",      { { true, FxStutt, 4, 0, 0, 0.85f, 0.25f, 0.6f }, { true, FxPop, 6, 30, 0, 0.85f, 0.6f, 0.5f }, off, off }, 1, 0.25f, 0.05f, 0.5f, true },
        { "LINJÄRT", "Snubbelband", { { true, FxPop, 5, 0, 0.25f, 0.85f, 0.5f, 0.6f }, { true, FxKrasch, 7, 0, 0, 0.75f, 0.6f, 0.5f }, { true, FxTyst, 9, 0, -0.25f, 0.6f, 0.5f, 0.5f }, { true, FxSkar, 3, 0, 0, 0.6f, 0.5f, 0.5f } }, 1, 0.3f, 0.15f, 0.55f, true },
        { "LINJÄRT", "Morse",       { { true, FxTyst, 7, 0, 0, 0.95f, 0.5f, 0.7f }, { true, FxStutt, 5, 0, 0, 0.8f, 0.0f, 0.6f }, off, off }, 1, 0.0f, 0.1f, 0.5f, true },
        { "LINJÄRT", "Fyrfaldig",   { { true, FxPop, 4, 0, 0, 0.9f, 0.6f, 0.6f }, { true, FxKam, 6, 0, 0, 0.7f, 0.45f, 0.5f }, { true, FxStutt, 5, 0, 0, 0.7f, 0.25f, 0.5f }, { true, FxKrasch, 3, 0, 0, 0.6f, 0.7f, 0.5f } }, 2, 0.2f, 0.1f, 0.55f, true },
        // ---------- FABRIK: tungt, metall och långa varv
        { "FABRIK", "Presslinje",     { { true, FxKam, 4, 45, 0, 0.8f, 0.2f, 0.5f }, { true, FxPop, 16, 0, 0, 0.4f, 0.75f, 0.2f }, off, off }, 1, 0.0f, 0.0f, 0.55f, false },
        { "FABRIK", "Svarven",        { { true, FxPop, 6, 0, 0.8f, 0.85f, 0.65f, 0.35f }, { true, FxKam, 3, 0, -0.5f, 0.7f, 0.35f, 0.6f }, off, off }, 2, 0.0f, 0.1f, 0.6f, false },
        { "FABRIK", "Plåtregn",       { { true, FxKam, 9, 0, 0.2f, 0.75f, 0.75f, 0.3f }, { true, FxKam, 7, 20, -0.2f, 0.65f, 0.55f, 0.3f }, { true, FxTyst, 4, 45, 0, 0.4f, 0.5f, 0.2f }, off }, 1, 0.1f, 0.2f, 0.6f, false },
        { "FABRIK", "Ventilen",       { { true, FxSkar, 4, 45, 0, 0.9f, 0.6f, 0.6f }, { true, FxPop, 3, 0, 0, 0.6f, 0.3f, 0.8f }, off, off }, 1, 0.0f, 0.0f, 0.5f, false },
        { "FABRIK", "Kompressorn",    { { true, FxTyst, 4, 45, 0, 0.85f, 0.5f, 0.55f }, { true, FxKrasch, 8, 0, 0, 0.4f, 0.5f, 0.3f }, off, off }, 1, 0.0f, 0.0f, 0.5f, false },
        { "FABRIK", "Långa skiftet", { { true, FxPop, 11, 0, 0.3f, 0.8f, 0.6f, 0.4f }, { true, FxKam, 7, 0, -0.3f, 0.6f, 0.4f, 0.5f }, { true, FxStutt, 5, 0, 0, 0.5f, 0.5f, 0.4f }, off }, 3, 0.15f, 0.15f, 0.6f, false },
        // ---------- DÉJÀ VU: låst kaos, villkor och fills. Stökigt men det kommer tillbaka.
        { "DÉJÀ VU", "Marmorkulor",   { { true, FxPop, 7, 0, 0, 0.85f, 0.6f, 0.45f, 0 }, { true, FxStutt, 5, 30, 0, 0.75f, 0.25f, 0.4f, 0 }, { true, FxKrasch, 9, 0, 0, 0.5f, 0.6f, 0.3f, 1 }, off }, 1, 0.25f, 0.55f, 0.6f, false, 2, 0.9f, 0, false, 0.0f },
        { "DÉJÀ VU", "Fyra varv minne", { { true, FxPop, 5, 0, 0.2f, 0.85f, 0.55f, 0.5f, 0 }, { true, FxBak, 4, 45, 0, 0.8f, 0.5f, 0.6f, 6 }, { true, FxKam, 7, 0, 0, 0.6f, 0.45f, 0.4f, 2 }, off }, 1, 0.3f, 0.5f, 0.6f, false, 3, 0.85f, 3, false, 0.0f },
        { "DÉJÀ VU", "Pratande former", { { true, FxPop, 4, 0, 0, 0.9f, 0.6f, 0.5f, 0 }, { true, FxStutt, 7, 0, 0, 0.8f, 0.0f, 0.5f, 9 }, { true, FxKrasch, 5, 0, 0, 0.7f, 0.7f, 0.4f, 9 }, { true, FxFrys, 3, 0, 0, 0.6f, 0.4f, 0.6f, 9 } }, 1, 0.2f, 0.4f, 0.55f, false, 2, 0.8f, 0, false, 0.0f },
        { "DÉJÀ VU", "Frasbrytaren",  { { true, FxPop, 4, 45, 0, 0.8f, 0.5f, 0.5f, 8 }, { true, FxTejp, 2, 0, 0, 0.9f, 0.4f, 0.9f, 7 }, { true, FxStutt, 8, 0, 0, 0.85f, 0.0f, 0.5f, 7 }, { true, FxSkar, 5, 0, 0, 0.6f, 0.5f, 0.4f, 0 } }, 1, 0.25f, 0.3f, 0.55f, false, 2, 0.7f, 2, false, 0.0f },
        { "DÉJÀ VU", "Sakta förfall", { { true, FxKam, 9, 0, 0.3f, 0.7f, 0.55f, 0.35f, 0 }, { true, FxPop, 5, 0, 0, 0.85f, 0.65f, 0.4f, 0 }, { true, FxFrys, 3, 30, 0, 0.7f, 0.6f, 0.5f, 3 }, off }, 2, 0.15f, 0.6f, 0.65f, false, 5, 0.6f, 4, false, 0.0f },
        { "DÉJÀ VU", "Bandsallad",    { { true, FxTejp, 3, 0, 0, 0.85f, 0.3f, 0.7f, 0 }, { true, FxBak, 5, 20, 0, 0.8f, 0.25f, 0.5f, 1 }, { true, FxStutt, 7, 0, -0.3f, 0.7f, 0.0f, 0.4f, 2 }, off }, 1, 0.2f, 0.45f, 0.6f, true, 2, 0.85f, 3, false, 0.0f },
        // ---------- KICKEN STYR: stöket hamnar runt kicken, kicken står kvar torr
        { "KICKEN STYR", "Runt kicken",   { { true, FxStutt, 7, 0, 0, 0.9f, 0.25f, 0.5f, 0 }, { true, FxPop, 5, 0, 0, 0.85f, 0.6f, 0.45f, 0 }, { true, FxKrasch, 9, 0, 0, 0.7f, 0.65f, 0.4f, 0 }, off }, 1, 0.25f, 0.35f, 0.6f, false, 2, 0.7f, 0, true, 0.6f },
        { "KICKEN STYR", "Pumpfräs",      { { true, FxPop, 8, 0, 0, 0.9f, 0.7f, 0.6f, 0 }, { true, FxKam, 5, 0, 0.2f, 0.7f, 0.5f, 0.4f, 0 }, off, off }, 1, 0.3f, 0.2f, 0.6f, false, 2, 0.8f, 0, false, 1.0f },
        { "KICKEN STYR", "Linjärt mot kick", { { true, FxPop, 5, 0, 0, 0.9f, 0.55f, 0.6f, 0 }, { true, FxBak, 7, 0, 0, 0.8f, 0.25f, 0.5f, 0 }, { true, FxTyst, 4, 22, 0, 0.7f, 0.5f, 0.4f, 0 }, { true, FxFrys, 3, 0, 0, 0.6f, 0.5f, 0.5f, 3 } }, 1, 0.35f, 0.3f, 0.55f, true, 2, 0.75f, 3, true, 0.4f },
        { "KICKEN STYR", "Fräsen kör över", { { true, FxStutt, 11, 0, 0.5f, 0.9f, 0.0f, 0.4f, 0 }, { true, FxKrasch, 7, 0, -0.4f, 0.8f, 0.8f, 0.4f, 0 }, { true, FxTejp, 2, 45, 0, 0.9f, 0.5f, 0.9f, 4 }, { true, FxPop, 5, 0, 0, 0.9f, 0.75f, 0.35f, 9 } }, 1, 0.3f, 0.6f, 0.8f, false, 3, 0.8f, 2, true, 0.8f },
        // ---------- DUB: kast in i ekot, omvända svansar och rum. Bas-skyddet håller botten tajt.
        { "DUB", "Kast i tunneln",  { { true, FxDub, 4, 45, 0, 0.75f, 0.4f, 0.25f, 3 }, { true, FxPop, 5, 0, 0, 0.8f, 0.6f, 0.45f, 0 }, off, off }, 1, 0.3f, 0.0f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0 },
        { "DUB", "Sista ordet",     { { true, FxPop, 4, 0, 0, 0.85f, 0.55f, 0.5f, 0 }, { true, FxDub, 1, 315, 0, 0.8f, 0.7f, 0.3f, 6 }, off, off }, 1, 0.25f, 0.0f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0 },
        { "DUB", "Baklänges rum",   { { true, FxOmvand, 2, 90, 0, 0.85f, 0.35f, 0.9f, 0 }, { true, FxTyst, 8, 22, 0, 0.5f, 0.5f, 0.25f, 0 }, off, off }, 1, 0.2f, 0.0f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 0, 0 },
        { "DUB", "Ekokammare",      { { true, FxDub, 5, 0, 0.2f, 0.7f, 0.2f, 0.2f, 0 }, { true, FxFlans, 3, 30, 0, 0.7f, 0.6f, 0.5f, 0 }, { true, FxOmvand, 1, 270, 0, 0.7f, 0.0f, 0.9f, 4 }, off }, 2, 0.2f, 0.1f, 0.55f, false, 3, 0.6f, 0, false, 0.0f, {}, 2, 1, 0 },
        // ---------- METALL & RÖST: ring, formant, skift och fläns
        { "METALL & RÖST", "Robotprat",     { { true, FxFormant, 5, 0, 0, 0.85f, 0.25f, 0.55f, 0 }, { true, FxRing, 3, 40, 0, 0.6f, 0.55f, 0.35f, 0 }, off, off }, 1, 0.35f, 0.05f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 0, 0 },
        { "METALL & RÖST", "Jetplan",       { { true, FxFlans, 4, 0, 0, 0.9f, 0.85f, 0.7f, 0 }, { true, FxPop, 7, 0, 0.3f, 0.6f, 0.6f, 0.35f, 0 }, off, off }, 1, 0.2f, 0.0f, 0.55f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0 },
        { "METALL & RÖST", "Kvintsprång",   { { true, FxSkift, 5, 0, 0, 0.8f, 0.85f, 0.4f, 0 }, { true, FxStutt, 4, 45, 0, 0.7f, 0.25f, 0.4f, 0 }, off, off }, 1, 0.3f, 0.1f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, { {}, { FxSkift, 1 }, {}, {} }, 2, 0, 0 },
        { "METALL & RÖST", "Plåtrobot",     { { true, FxRing, 7, 0, 0.2f, 0.75f, 0.35f, 0.4f, 0 }, { true, FxKam, 5, 20, 0, 0.6f, 0.45f, 0.4f, 0 }, { true, FxPisk, 3, 0, 0, 0.8f, 0.5f, 0.6f, 0 }, off }, 1, 0.2f, 0.15f, 0.6f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 2, 0 },
        { "METALL & RÖST", "Piskrapp",      { { true, FxPisk, 6, 0, 0, 0.9f, 0.5f, 0.55f, 0 }, { true, FxPop, 4, 45, 0, 0.8f, 0.55f, 0.45f, 0 }, off, off }, 1, 0.4f, 0.0f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0 },
        // ---------- PROFFS: allt nytt på en gång, med bas-skydd och följ
        { "PROFFS", "Hörnspel",        { { true, FxPop, 5, 0, 0, 0.85f, 0.6f, 0.45f, 0 }, { true, FxStutt, 7, 0, 0, 0.75f, 0.25f, 0.4f, 0 }, off, off }, 1, 0.35f, 0.1f, 0.55f, false, 2, 0.0f, 0, false, 0.0f, { { FxDub, 2 }, { FxBak, 1 }, {}, {} }, 2, 1, 1 },
        { "PROFFS", "Följer låten",    { { true, FxPop, 8, 0, 0, 0.9f, 0.65f, 0.4f, 0 }, { true, FxFormant, 5, 30, 0, 0.6f, 0.5f, 0.45f, 0 }, { true, FxTyst, 16, 0, 0, 0.4f, 0.5f, 0.2f, 0 }, off }, 1, 0.3f, 0.1f, 0.55f, false, 2, 0.0f, 0, false, 0.0f, { {}, { FxRing, 3 }, {}, {} }, 2, 1, 3 },
        { "PROFFS", "Fet funk",        { { true, FxPop, 5, 0, 0, 0.9f, 0.55f, 0.55f, 0 }, { true, FxSkar, 7, 25, 0, 0.6f, 0.4f, 0.35f, 0 }, { true, FxFlans, 3, 0, 0, 0.5f, 0.5f, 0.6f, 0 }, off }, 1, 0.45f, 0.0f, 0.55f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 2 },
        { "PROFFS", "Arg maskin",      { { true, FxPop, 7, 0, 0.3f, 0.9f, 0.7f, 0.35f, 0 }, { true, FxKrasch, 5, 0, -0.3f, 0.6f, 0.6f, 0.35f, 0 }, { true, FxSkift, 3, 60, 0, 0.6f, 0.0f, 0.4f, 1 }, off }, 1, 0.2f, 0.3f, 0.7f, false, 2, 0.6f, 0, true, 0.3f, { { FxRing, 3 }, {}, {}, {} }, 2, 2, 2 },
        // ---------- GROOVE (1.0): längre hugg som hinner låta, svansar, omkast och fraser som bygger upp
        { "GROOVE", "Lugnt svep",      { { true, FxSvep, 4, 0, 0, 0.75f, 0.2f, 0.8f, 0 }, { true, FxTyst, 8, 22, 0, 0.35f, 0.5f, 0.25f, 0 }, off, off }, 1, 0.35f, 0.0f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0,
                                         0.25f, 0.45f, 1, 0.5f, 0.0f, 0, 0.0f },
        { "GROOVE", "Öppnar upp",      { { true, FxSvep, 2, 0, 0, 0.8f, 0.85f, 0.9f, 0 }, { true, FxPop, 5, 0, 0, 0.7f, 0.6f, 0.45f, 0 }, off, off }, 2, 0.3f, 0.0f, 0.5f, false, 2, 0.0f, 3, false, 0.0f, {}, 2, 1, 0,
                                         0.35f, 0.35f, 2, 0.4f, 0.0f, 0, 0.7f },
        { "GROOVE", "Stigande kvint",  { { true, FxStig, 2, 0, 0, 0.75f, 0.8f, 0.85f, 0 }, { true, FxStutt, 6, 30, 0, 0.6f, 0.25f, 0.4f, 0 }, off, off }, 1, 0.3f, 0.1f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 0, 0,
                                         0.3f, 0.5f, 1, 0.3f, 0.0f, 0, 0.0f },
        { "GROOVE", "Fallande oktav",  { { true, FxStig, 1, 270, 0, 0.8f, 0.0f, 0.9f, 0 }, { true, FxDub, 4, 45, 0, 0.6f, 0.4f, 0.25f, 3 }, off, off }, 1, 0.25f, 0.0f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0,
                                         0.4f, 0.6f, 2, 0.5f, 0.0f, 0, 0.0f },
        { "GROOVE", "Fasvågor",        { { true, FxFas, 3, 0, 0, 0.8f, 0.3f, 0.9f, 0 }, { true, FxPop, 5, 0, 0, 0.75f, 0.6f, 0.45f, 0 }, off, off }, 1, 0.4f, 0.0f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0,
                                         0.3f, 0.3f, 2, 0.6f, 0.0f, 0, 0.0f },
        { "GROOVE", "Remixad loop",    { { true, FxPop, 5, 0, 0, 0.7f, 0.6f, 0.45f, 0 }, off, off, off }, 1, 0.3f, 0.0f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0,
                                         0.5f, 0.25f, 0, 0.3f, 0.45f, 0, 0.0f },
        { "GROOVE", "Ekot svarar",     { { true, FxTyst, 8, 22, 0, 0.4f, 0.5f, 0.25f, 0 }, { true, FxSvep, 3, 0, 0, 0.6f, 0.3f, 0.7f, 0 }, off, off }, 1, 0.35f, 0.0f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0,
                                         0.4f, 0.5f, 1, 0.4f, 0.5f, 1, 0.0f },
        { "GROOVE", "Hoppar i slaget", { { true, FxStutt, 4, 0, 0, 0.7f, 0.25f, 0.5f, 0 }, { true, FxPop, 7, 0, 0, 0.6f, 0.65f, 0.4f, 0 }, off, off }, 1, 0.4f, 0.1f, 0.5f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0,
                                         0.5f, 0.2f, 0, 0.2f, 0.6f, 2, 0.0f },
        { "GROOVE", "Bygger fyra takter", { { true, FxPop, 5, 0, 0, 0.85f, 0.6f, 0.45f, 0 }, { true, FxStutt, 7, 0, 0, 0.75f, 0.25f, 0.4f, 0 }, { true, FxFas, 3, 0, 0, 0.6f, 0.5f, 0.7f, 0 }, off }, 1, 0.3f, 0.3f, 0.55f, false, 2, 0.0f, 2, false, 0.0f, {}, 2, 1, 0,
                                         0.6f, 0.35f, 0, 0.3f, 0.25f, 3, 1.0f },
        { "GROOVE", "Slumpad svans",   { { true, FxDub, 4, 0, 0, 0.7f, 0.5f, 0.3f, 0 }, { true, FxSvep, 5, 30, 0, 0.6f, 0.8f, 0.5f, 0 }, { true, FxKam, 3, 0, 0, 0.5f, 0.45f, 0.4f, 0 }, off }, 1, 0.3f, 0.2f, 0.55f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 1,
                                         0.65f, 0.6f, 0, 0.35f, 0.5f, 3, 0.0f },
        { "GROOVE", "Långsam dröm",    { { true, FxSvep, 1, 0, 0, 0.7f, 0.15f, 1.0f, 0 }, { true, FxFas, 2, 180, 0, 0.6f, 0.2f, 1.0f, 0 }, off, off }, 2, 0.2f, 0.0f, 0.45f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 0,
                                         0.1f, 0.7f, 3, 0.8f, 0.0f, 0, 0.0f },
        { "GROOVE", "Stök med vett",   { { true, FxPop, 7, 0, 0.2f, 0.8f, 0.65f, 0.5f, 0 }, { true, FxStig, 4, 45, 0, 0.6f, 0.65f, 0.6f, 0 }, { true, FxSvep, 5, 0, 0, 0.6f, 0.2f, 0.6f, 0 }, off }, 1, 0.35f, 0.25f, 0.55f, false, 2, 0.0f, 0, false, 0.0f, {}, 2, 1, 1,
                                         0.7f, 0.4f, 1, 0.4f, 0.3f, 2, 0.5f },
        { "GROOVE", "Skärande skift", { { true, FxSkar, 5, 0, 0.05f, 0.63f, 0.51f, 0.38f, 0 }, { true, FxPop, 7, 37, 0.07f, 0.51f, 0.37f, 0.32f, 0 }, { true, FxKam, 3, 104, 0.03f, 0.33f, 0.42f, 0.55f, 0 }, off }, 1, 0.45f, 0.18f, 0.50f, false, 3, 0.84f, 2, true, 0.38f, {}, 2, 2, 1, 0.55f, 0.27f, 1, 0.43f, 0.20f, 0, 0.35f },
        { "GROOVE", "Hål i asfalten", { { true, FxTyst, 7, 0, 0.05f, 0.63f, 0.51f, 0.38f, 0 }, { true, FxStutt, 5, 37, 0.07f, 0.51f, 0.37f, 0.32f, 0 }, { true, FxPop, 3, 104, 0.03f, 0.33f, 0.42f, 0.55f, 0 }, off }, 1, 0.37f, 0.22f, 0.50f, false, 3, 0.84f, 2, true, 0.38f, {}, 2, 1, 1, 0.55f, 0.15f, 1, 0.43f, 0.20f, 1, 0.35f },
        { "GROOVE", "Dub under tryck", { { true, FxDub, 5, 0, 0.05f, 0.63f, 0.51f, 0.38f, 0 }, { true, FxSkar, 7, 37, 0.07f, 0.51f, 0.37f, 0.32f, 0 }, { true, FxFas, 3, 104, 0.03f, 0.33f, 0.42f, 0.55f, 0 }, off }, 1, 0.41f, 0.13f, 0.50f, false, 3, 0.84f, 2, true, 0.38f, {}, 3, 1, 1, 0.55f, 0.62f, 1, 0.43f, 0.20f, 2, 0.35f },
        { "GROOVE", "Svart kam", { { true, FxKam, 7, 0, 0.05f, 0.63f, 0.51f, 0.38f, 0 }, { true, FxPop, 5, 37, 0.07f, 0.51f, 0.37f, 0.32f, 0 }, { true, FxStutt, 3, 104, 0.03f, 0.33f, 0.42f, 0.55f, 0 }, off }, 1, 0.36f, 0.25f, 0.50f, false, 3, 0.84f, 2, true, 0.38f, {}, 2, 2, 1, 0.55f, 0.32f, 1, 0.43f, 0.20f, 3, 0.35f },
        { "GROOVE", "Källarrotation", { { true, FxPop, 5, 0, 0.05f, 0.63f, 0.51f, 0.38f, 0 }, { true, FxFlans, 7, 37, 0.07f, 0.51f, 0.37f, 0.32f, 0 }, { true, FxTyst, 11, 104, 0.03f, 0.33f, 0.42f, 0.55f, 0 }, off }, 1, 0.32f, 0.16f, 0.50f, false, 3, 0.84f, 2, true, 0.38f, {}, 2, 1, 1, 0.55f, 0.29f, 1, 0.43f, 0.20f, 0, 0.35f },
        { "GROOVE", "Mekaniskt motstånd", { { true, FxStutt, 7, 0, 0.05f, 0.63f, 0.51f, 0.38f, 0 }, { true, FxKam, 11, 37, 0.07f, 0.51f, 0.37f, 0.32f, 0 }, { true, FxSkar, 5, 104, 0.03f, 0.33f, 0.42f, 0.55f, 0 }, off }, 1, 0.43f, 0.29f, 0.50f, false, 3, 0.84f, 2, true, 0.38f, {}, 3, 2, 1, 0.55f, 0.26f, 1, 0.43f, 0.20f, 1, 0.35f },
        { "GROOVE", "Skev svans", { { true, FxDub, 3, 0, 0.05f, 0.63f, 0.51f, 0.38f, 0 }, { true, FxSvep, 5, 37, 0.07f, 0.51f, 0.37f, 0.32f, 0 }, { true, FxFas, 7, 104, 0.03f, 0.33f, 0.42f, 0.55f, 0 }, off }, 1, 0.28f, 0.14f, 0.50f, false, 3, 0.84f, 2, true, 0.38f, {}, 2, 1, 1, 0.55f, 0.56f, 1, 0.43f, 0.20f, 2, 0.35f },
        { "GROOVE", "Nattpuls", { { true, FxPop, 7, 0, 0.05f, 0.63f, 0.51f, 0.38f, 0 }, { true, FxTyst, 5, 37, 0.07f, 0.51f, 0.37f, 0.32f, 0 }, { true, FxDub, 3, 104, 0.03f, 0.33f, 0.42f, 0.55f, 0 }, off }, 1, 0.41f, 0.12f, 0.50f, false, 3, 0.84f, 2, true, 0.38f, {}, 2, 1, 1, 0.55f, 0.43f, 1, 0.43f, 0.20f, 3, 0.35f },
    };
    return p;
}
} // namespace fr
