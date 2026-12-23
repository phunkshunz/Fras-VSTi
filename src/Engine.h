#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <vector>
#include "Params.h"
#include "Geometry.h"

// FRÄS ljudmotor. Fyra former roterar runt takten. Varje hörn som passerar hugger med formens effekt.
// Formerna ligger i serie: form 1 -> form 2 -> form 3 -> form 4.
namespace fr
{
struct LanePatch
{
    bool on = false;
    int fx = FxPop;
    int cond = geo::CAlltid;
    geo::Shape shape;
    float amt = 0.8f, tone = 0.5f, len = 0.35f;
    int fx2 = -1;             // EFFEKT PER HÖRN: andra effekten (-1 = ingen)
    int fx2mode = 0;          // 0 av, 1 varannat hörn, 2 sista hörnet, 3 slump 30 %
};

struct Patch
{
    std::array<LanePatch, kLanes> lane;
    double cycleBeats = 4.0;
    float svang = 0.0f, kaos = 0.0f, makro = 0.5f;
    bool linjar = false;
    int loopLen = 0;          // DÉJÀ VU: varv
    float dejavu = 0.0f;
    bool fyll = false;        // FYLL-knappen
    int frasTakter = 0;       // automatisk fyll sista takten i varje fras
    bool kickSparr = false;   // inga hugg där kicken slår
    float pump = 0.0f;        // effekten duckar mot kicken
    float mix = 1.0f, outGain = 1.0f;
    float basHz = 0.0f;       // BAS-SKYDD: under detta går ljudet orört (och i mono). 0 = av
    int karaktar = 0;         // filterkaraktär: 0 REN, 1 FET, 2 ARG
    int tonart = -1;          // KAM och RING i tonart (0 = C ... 11 = B), -1 = fri
    float folj = 0.0f;        // FÖLJ: huggen följer ljudets egna slag
    bool midiUt = false;      // huggen ut som MIDI-noter
    // ---- FRÄS 1.0 (alla i viloläge = exakt som 0.6)
    float stok = 0.5f;        // STÖKIGHET: 0 = lugnt (få, långa hugg), 0,5 = som förut, 1 = fullt stök
    float svans = 0.0f;       // SVANS: effekterna klingar ut i ett eko efter hugget
    float langMul = 1.0f;     // LÅNGA HUGG: x1, x2, x4, x8
    float smet = 0.0f;        // MJUKA KANTER: längre toning in och ut
    float omkast = 0.0f;      // OMKAST: hur ofta en sextondel byts mot en annan ur takten
    int omkastStil = 0;       // 0 BYT, 1 EKO, 2 HOPP, 3 SLUMP
    float frasbygge = 0.0f;   // FRASBYGGE: lugnt i början av frasen, mer stök mot slutet
};

// Utgående MIDI: varje hugg blir en not (C2 = form 1 ... D#2 = form 4) på kanal 1
struct MidiOut { int offset; int note; int vel; bool on; };

// MIDI-gester. Noterna följer Bitwig/Ableton, där mitten-C (60) heter C3.
namespace midi
{
constexpr int Broms = 36;   // C1  bandet bromsar in, hela utgången
constexpr int Rusa = 37;    // C#1 formerna snurrar dubbelt så fort
constexpr int Frys = 38;    // D1  fryser utgången
constexpr int Fyll = 39;    // D#1 FYLL så länge tangenten hålls
constexpr int Bakat = 40;   // E1  senaste taktslaget baklänges
constexpr int Halva = 41;   // F1  formerna snurrar halvt så fort
constexpr int Form1 = 48;   // C2..D#2 hugger form 1-4 direkt
constexpr int Scen1 = 60;   // C3..G3 hämtar scen 1-8
constexpr int Tonart = 72;  // C4 och uppåt: hållen ton väljer tonart för KAM och RING
}

struct MidiEv { int offset; int note; float vel; bool on; };

// Samma uträkning i motorn och GUI:t: är fyll på just nu, och hur mycket kaos blir det?
inline bool fillActive (const Patch& p, double ppq, bool midiFill = false)
{
    if (p.fyll || midiFill) return true;
    if (p.frasTakter <= 0) return false;
    const int64_t bar = (int64_t) std::floor (ppq / 4.0);
    return geo::mod (bar, p.frasTakter) == p.frasTakter - 1;
}

inline geo::Global makeGlobal (const Patch& p, bool fill)
{
    geo::Global g;
    g.svang = p.svang;
    g.kaos = juce::jlimit (0.0f, 1.0f, p.kaos + juce::jmax (0.0f, p.makro - 0.6f) * 1.5f + (fill ? 0.35f : 0.0f)
                                        + juce::jmax (0.0f, p.stok - 0.5f) * 0.9f);   // STÖKIGHET över mitten: mer kaos
    g.loopLen = p.loopLen;
    g.dejavu = p.dejavu;
    return g;
}

// Topology-preserving state variable filter (Zavalishin). Stabil även när cutoff hoppar.
struct Svf
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    // returnerar lp, sätter hp
    inline float run (float x, float g, float k, float& hp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        hp = x - k * v1 - v2;
        return v2;
    }
    // Med karaktär: FET mättar tillståndet mjukt (varmt, runt), ARG klipper resonansen
    // osymmetriskt (skrikigt, som ett gammalt halvledarfilter).
    inline float runNl (float x, float g, float k, float& hp, int mode)
    {
        if (mode == 0) return run (x, g, k, hp);
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        if (mode == 1) { ic1 = std::tanh (ic1 * 0.7f) / 0.7f; ic2 = std::tanh (ic2 * 0.5f) / 0.5f; }
        else ic1 = ic1 > 0.0f ? std::tanh (ic1 * 1.4f) / 1.4f : std::tanh (ic1 * 0.8f) / 0.8f;
        hp = x - k * v1 - v2;
        return v2;
    }
};

// 4-punkts Hermite: ren läsning mellan samplen (bandbroms, flänsning, tonhöjdsskift)
inline float hermite (float y0, float y1, float y2, float y3, float t)
{
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + y1;
}

// Utgångens säkerhetsmättning, med första ordningens anti-aliasing (ADAA) där kurvan böjer
namespace sat
{
inline float f (float x) { const float a = std::abs (x); return a <= 0.8f ? x : std::copysign (0.8f + 0.4f * std::tanh ((a - 0.8f) * 2.5f), x); }
inline float logcosh (float z) { z = std::abs (z); return z + std::log1p (std::exp (-2.0f * z)) - 0.69314718f; }
inline float F (float x) { const float a = std::abs (x); return a <= 0.8f ? 0.5f * a * a : 0.32f + 0.8f * (a - 0.8f) + 0.16f * logcosh ((a - 0.8f) * 2.5f); }

// Double-precision ADAA for the enhanced FET/ARG modes.
inline double logcosh (double z) { z = std::abs (z); return z + std::log1p (std::exp (-2.0 * z)) - 0.6931471805599453; }
inline double F (double x) { const double a = std::abs (x); return a <= 0.8 ? 0.5 * a * a : 0.32 + 0.8 * (a - 0.8) + 0.16 * logcosh ((a - 0.8) * 2.5); }
inline float adaa (float x, float& prev, bool enhanced)
{
    if (! std::isfinite (x)) { prev = 0.f; return 0.f; }
    float y;
    if (std::abs (x) <= 0.8f && std::abs (prev) <= 0.8f) y = x;          // linjärt: ingen fördröjning
    else if (std::abs (x - prev) < 1.0e-4f) y = f (0.5f * (x + prev));
    else if (enhanced) y = (float) ((F ((double) x) - F ((double) prev)) / ((double) x - prev));
    else y = (F (x) - F (prev)) / (x - prev); // REN: preserve old renders
    prev = x;
    return y;
}
}

class Engine
{
public:
    // GUI läser dessa
    std::array<std::atomic<int>, kLanes> hitCount {};
    std::array<std::atomic<int>, kLanes> hitVertex {};
    std::array<std::atomic<float>, kLanes> envLive {};
    std::atomic<double> cyclesLive { 0.0 };
    std::atomic<double> ppqLive { 0.0 };
    std::atomic<double> bpmLive { 120.0 };
    std::atomic<bool> fillLive { false };
    std::atomic<float> kickLive { 0.0f };
    std::array<std::atomic<float>, 16> kickMapLive {};
    std::atomic<int> gestureLive { -1 };     // vilken gest som spelar (MIDI-not) eller -1
    std::atomic<int> pendingScene { -1 };    // scen som MIDI bett om, hämtas av processorn

    // MIDI UT: fylls under process(), processorn skickar dem vidare
    std::array<MidiOut, 128> midiOut {};
    int midiOutN = 0;

    void prepare (double sampleRate, int /*maxBlock*/)
    {
        sr = std::isfinite (sampleRate) && sampleRate >= 8000.0 && sampleRate <= 384000.0 ? sampleRate : 48000.0;
        ringLen = (int) (sr * 4.0) + 8;
        for (auto& ch : ring) ch.assign ((size_t) ringLen, 0.0f);
        for (auto& ch : outRing) ch.assign ((size_t) ringLen, 0.0f);
        combLen = (int) (sr * 0.06) + 8;
        tailLen = (int) (sr * 2.5) + 8;
        for (auto& ch : tail) ch.assign ((size_t) tailLen, 0.0f);
        { static const int tl[4] { 347, 491, 389, 563 }; for (int a = 0; a < 4; ++a) tailAp[(size_t) a].assign ((size_t) juce::jmax (8, (int) (tl[a] * sr / 44100.0)), 0.0f); }
        tailLpA = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 3500.0f / (float) sr);
        tailHpA = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 220.0f / (float) sr);
        echoLen = (int) (sr * 2.0) + 8;
        static const int apBase[4] { 225, 556, 441, 341 };
        for (auto& l : lanes)
        {
            for (auto& c : l.comb) c.assign ((size_t) combLen, 0.0f);
            for (auto& c : l.echo) c.assign ((size_t) echoLen, 0.0f);
            for (int a = 0; a < 8; ++a)
            {
                l.apLen[a] = juce::jmax (8, (int) (apBase[a % 4] * sr / 44100.0));
                l.ap[(size_t) a].assign ((size_t) l.apLen[a], 0.0f);
            }
        }
        // FÖLJ: snabb och långsam följare på ingången
        fFastA = 1.0f - std::exp (-1.0f / (0.0005f * (float) sr)); fFastR = 1.0f - std::exp (-1.0f / (0.04f * (float) sr));
        fSlowA = 1.0f - std::exp (-1.0f / (0.05f * (float) sr));   fSlowR = 1.0f - std::exp (-1.0f / (0.4f * (float) sr));
        dubHp = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 250.0f / (float) sr);
        dubLp = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 2800.0f / (float) sr);
        atk = 1.0f / (float) (0.0012 * sr);
        // kickdetektor: lowpass runt 120 Hz och två följare
        kLp = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 120.0f / (float) sr);
        kFastA = 1.0f - std::exp (-1.0f / (0.0005f * (float) sr));
        kFastR = 1.0f - std::exp (-1.0f / (0.030f * (float) sr));
        kSlowA = 1.0f - std::exp (-1.0f / (0.030f * (float) sr));
        kSlowR = 1.0f - std::exp (-1.0f / (0.250f * (float) sr));
        reset();
    }

    void reset()
    {
        for (auto& ch : ring) std::fill (ch.begin(), ch.end(), 0.0f);
        for (auto& ch : outRing) std::fill (ch.begin(), ch.end(), 0.0f);
        for (auto& l : lanes) l.clear();
        held.fill (false); gest = -1; gestGain = 0.0f; speedMul = 1.0;
        writePos = 0;
        haveLast = false;
        mixSm = 1.0f; outSm = 1.0f;
        kz1 = kz2 = kFast = kSlow = kickEnv = 0.0f; sparGate = 1.0f;
        sinceKick = 1 << 30;
        kickMap.fill (0.0f); kickSeen.fill (false); lastKickBar = INT64_MIN;
        sampleClock = 0;
        for (auto& t : lastHitAt) t = INT64_MIN / 2;
        for (auto& x : xo) for (auto& f : x) f.reset();
        satPrev[0] = satPrev[1] = 0.0f;
        fFast = fSlow = 0.0f;
        curBasHz = -1.0f; basOn = 0.0f; basSwitch = 1.0f; basTarget = 0.0f;
        liveKey = -1;
        nOffs = 0; midiOutN = 0;
        for (auto& ch : tail) std::fill (ch.begin(), ch.end(), 0.0f);
        for (auto& ch : tailAp) std::fill (ch.begin(), ch.end(), 0.0f);
        tailPos = 0; tailEnergy = 0.0f; tailLp[0] = tailLp[1] = tailHp[0] = tailHp[1] = 0.0f;
        for (auto& q : tailApPos) q = 0;
        omkK = INT64_MIN; omkDelay = omkPrev = 0.0; omkFade = 1.0f; omkActive = false;
        atkNow = 1.0f / (float) (0.0012 * sr);
    }

    // ppq = position i kvartsnoter. Kallas med block av godtycklig storlek.
    void process (const Patch& p, double bpm, double ppqStart, float* L, float* R, int n,
                  const MidiEv* ev = nullptr, int nEv = 0)
    {
        midiOutN = 0;
        if (n <= 0) return;
        samplesPerBeat = sr * 60.0 / juce::jmax (20.0, bpm);
        const double beatsPerSample = bpm / 60.0 / sr;
        const double cycleBeats = p.cycleBeats;

        // RUSA och HALVA: formerna går på en egen klocka så länge tangenten hålls.
        // Släpps den hoppar klockan tillbaka i synk med takten.
        const double newSpeed = held[(size_t) midi::Rusa] ? 2.0 : (held[(size_t) midi::Halva] ? 0.5 : 1.0);
        const double realCyc0 = ppqStart / cycleBeats;
        const double realCyc1 = (ppqStart + n * beatsPerSample) / cycleBeats;
        double cyc0 = realCyc0, cyc1 = realCyc1;
        if (newSpeed != 1.0)
        {
            cyc0 = speedMul != 1.0 ? virtCyc : realCyc0;
            cyc1 = cyc0 + (realCyc1 - realCyc0) * newSpeed;
            virtCyc = cyc1;
        }
        speedMul = newSpeed;
        cyclesLive.store (cyc0);
        ppqLive.store (ppqStart);
        bpmLive.store (bpm);

        // FYLL: knappen eller sista takten i frasen. Under fyll ökar kaoset.
        const bool fill = fillActive (p, ppqStart, held[(size_t) midi::Fyll]);
        fillLive.store (fill);

        // MAKRO: från lugnt till fullt fräs-kaos
        const float depthScale = 0.25f + 1.25f * p.makro;
        geo::Global gl = makeGlobal (p, fill);
        if (p.frasbygge > 0.001f)
        {
            const int bars = p.frasTakter > 0 ? p.frasTakter : 8;
            const double prog = std::fmod (juce::jmax (0.0, ppqStart) / 4.0, (double) bars) / (double) bars;
            gl.kaos = juce::jlimit (0.0f, 1.0f, gl.kaos + p.frasbygge * 0.35f * (float) (prog * prog));
        }
        const float resBoost = juce::jmax (0.0f, p.makro - 0.5f) * 2.0f;
        // ---- FRÄS 1.0: STÖKIGHET, LÅNGA HUGG, MJUKA KANTER och FRASBYGGE
        {
            const float lugn = juce::jmax (0.0f, 0.5f - p.stok) * 2.0f, stokig = juce::jmax (0.0f, p.stok - 0.5f) * 2.0f;
            lenMul = p.langMul * (1.0f + 3.0f * lugn) * (1.0f - 0.55f * stokig);
            thinP = lugn * 0.7f;
            smetNow = juce::jlimit (0.0f, 1.0f, p.smet);
            atkNow = 1.0f / (float) ((0.0012 + 0.015 * smetNow) * sr);
            fasBygge = 1.0f;
            if (p.frasbygge > 0.001f)
            {
                const int bars = p.frasTakter > 0 ? p.frasTakter : 8;
                const double prog = std::fmod (juce::jmax (0.0, ppqStart) / 4.0, (double) bars) / (double) bars;
                fasBygge = 1.0f - p.frasbygge * 0.85f * (float) (1.0 - prog);
            }
        }

        // Hoppade transporten (loop, scrub)? Då hugger vi inte på hela sträckan.
        const bool jumped = ! haveLast || std::abs (cyc0 - lastCyc) > 0.02 || cyc1 < cyc0;
        lastCyc = cyc1; haveLast = true;

        // Leta upp alla hugg i blocket
        struct Hit { int lane, offset; int64_t g; float vel; int sides; };
        Hit hits[kLanes * 8]; int nHits = 0;
        const double samplesPerCycle = cycleBeats / beatsPerSample;

        for (int li = 0; li < kLanes; ++li)
        {
            const auto& lp = p.lane[(size_t) li];
            auto& ls = lanes[(size_t) li];
            const int N = juce::jlimit (1, kMaxSides, lp.shape.sides);
            ls.stepSamples = (float) (samplesPerCycle / N);
            if (! lp.on || jumped) continue;
            const double u0 = geo::laneU (cyc0, lp.shape) * N;
            const double u1 = geo::laneU (cyc1, lp.shape) * N;
            if (u1 <= u0) continue;
            for (int64_t g = (int64_t) std::floor (u0) - 1; g <= (int64_t) std::floor (u1) + 1 && nHits < kLanes * 8; ++g)
            {
                const double t = geo::hitPos (li, g, lp.shape, gl);
                if (t >= u0 && t < u1 && ! geo::skipped (li, g, lp.shape, gl) && geo::condPass (lp.cond, g, lp.shape, fill))
                {
                    // STÖKIGHET under mitten: färre hugg (hörn 1 blir alltid kvar), så de som blir kvar får plats att låta
                    if (thinP > 0.0f && geo::mod (g, (int64_t) N) != 0 && geo::rnd (li, g, 0x5707u) < thinP) continue;
                    const int off = juce::jlimit (0, n - 1, (int) ((t - u0) / (u1 - u0) * n));
                    hits[nHits++] = { li, off, g, geo::velocity (li, g, lp.shape, gl), N };
                }
            }
        }
        // sortera på tid, vid lika vinner lägst lane (LINJÄR och GRANNE)
        std::sort (hits, hits + nHits, [] (const Hit& a, const Hit& b) { return a.offset != b.offset ? a.offset < b.offset : a.lane < b.lane; });

        // tonart: en hållen MIDI-not (C4 och uppåt) väljer tonart live, annars parametern
        const int key = liveKey >= 0 ? liveKey : p.tonart;
        // BAS-SKYDD: delningsfrekvens (Linkwitz-Riley 24 dB, summerar platt). Byts den av/på tonas utgången kort.
        {
            const float want = p.basHz > 1.0f ? 1.0f : 0.0f;
            if (want != basTarget) { basTarget = want; basSwitch = -1.0e-6f; }   // tona ner, byt, tona upp
            if (p.basHz > 1.0f && std::abs (p.basHz - curBasHz) > 0.5f)
            {
                curBasHz = p.basHz;
                xoG = std::tan (juce::MathConstants<float>::pi * curBasHz / (float) sr);
            }
        }
        const float xoK = 1.41421356f;
        const float swStep = 1.0f / (0.006f * (float) sr);

        // blockvärden per lane
        float amtEff[kLanes], fTone[kLanes], q[kLanes], crushBits[kLanes], crushHold[kLanes], combFb[kLanes], combDelay[kLanes];
        for (int li = 0; li < kLanes; ++li)
        {
            const auto& lp = p.lane[(size_t) li];
            amtEff[li] = juce::jlimit (0.0f, 1.0f, lp.amt * depthScale * fasBygge);
            const float t = lp.tone;
            switch (lp.fx)
            {
                case FxPop:   fTone[li] = 200.0f * std::pow (60.0f, t); q[li] = 1.2f + 9.0f * amtEff[li] + 6.0f * resBoost; break;
                case FxSkar:  fTone[li] = 120.0f * std::pow (60.0f, t); q[li] = 1.0f + 3.0f * amtEff[li] + 3.0f * resBoost; break;
                default:      fTone[li] = 1000.0f; q[li] = 1.0f; break;
            }
            crushBits[li] = std::pow (2.0f, 14.0f - 11.0f * t * (0.4f + 0.6f * amtEff[li]));
            crushHold[li] = 1.0f + std::pow (t, 1.5f) * 40.0f * amtEff[li];
            float midi = 33.0f + t * 48.0f;
            if (key >= 0) midi = snapToKey (midi, key);
            combDelay[li] = juce::jlimit (2.0f, (float) combLen - 4.0f, (float) (sr / (440.0 * std::pow (2.0, (midi - 69.0) / 12.0))));
            combFb[li] = juce::jlimit (0.0f, 0.97f, 0.55f + 0.38f * amtEff[li] + 0.04f * resBoost);
        }

        const float mixT = p.mix, outT = p.outGain;
        const float smA = 1.0f - std::exp (-1.0f / (0.02f * (float) sr));
        const float kickRel = (float) std::exp (-1.0 / (0.16 * samplesPerBeat)); // pumpen släpper på en sextondel
        const int64_t granneWin = (int64_t) (0.5 * samplesPerBeat);              // GRANNE: inom en åttondel
        const int64_t kickGuard = (int64_t) (0.035 * sr);
        const float gateA = 1.0f - std::exp (-1.0f / (0.0015f * (float) sr));
        gestA = 1.0f - std::exp (-1.0f / (0.004f * (float) sr));
        int hi = 0, ei = 0;

        for (int i = 0; i < n; ++i, ++sampleClock)
        {
            // ---- MIDI: gester, manuella hugg och scener
            while (ei < nEv && ev[ei].offset <= i)
            {
                const auto& e = ev[ei++];
                if (e.note < 0 || e.note > 127) continue;
                held[(size_t) e.note] = e.on;
                if (! e.on)
                {
                    if (e.note == gest) gest = -1; // släpp: tillbaka till levande ljud
                    if (e.note >= midi::Tonart && liveKey == e.note % 12)
                    {
                        liveKey = -1;
                        for (int nn = midi::Tonart; nn < 128; ++nn) if (held[(size_t) nn]) liveKey = nn % 12;
                    }
                    continue;
                }
                if (e.note == midi::Broms || e.note == midi::Frys || e.note == midi::Bakat) startGesture (e.note);
                else if (e.note >= midi::Form1 && e.note < midi::Form1 + kLanes)
                {
                    const int li = e.note - midi::Form1;
                    if (p.linjar) for (int o = 0; o < kLanes; ++o) if (o != li) lanes[(size_t) o].choke();
                    trigger (li, p.lane[(size_t) li], juce::jlimit (0.55f, 1.0f, 0.5f + 0.5f * e.vel), p.lane[(size_t) li].fx, i, p);
                    lastHitAt[(size_t) li] = sampleClock;
                    hitCount[(size_t) li].fetch_add (1, std::memory_order_relaxed);
                }
                else if (e.note >= midi::Scen1 && e.note < midi::Scen1 + 8) pendingScene.store (e.note - midi::Scen1);
                else if (e.note >= midi::Tonart) liveKey = e.note % 12;
            }

            const double ppq = ppqStart + i * beatsPerSample;
            const float dryL = L[i], dryR = R[i];

            // FÖLJ: hur mycket det slår i ljudet just nu
            {
                const float a = std::abs (0.5f * (dryL + dryR));
                fFast += (a - fFast) * (a > fFast ? fFastA : fFastR);
                fSlow += (a - fSlow) * (a > fSlow ? fSlowA : fSlowR);
            }

            // BAS-SKYDD: botten delas av och går förbi alla effekter, i mono
            float lowM = 0.0f, hiL = dryL, hiR = dryR;
            if (basOn > 0.5f || basTarget > 0.5f)
            {
                float lo[2], h[2];
                const float in[2] { dryL, dryR };
                for (int c = 0; c < 2; ++c)
                {
                    float hp1, hp2, d1, d2;
                    const float l1 = xo[(size_t) c][0].run (in[c], xoG, xoK, d1);
                    lo[c] = xo[(size_t) c][1].run (l1, xoG, xoK, d2);
                    xo[(size_t) c][2].run (in[c], xoG, xoK, hp1);
                    xo[(size_t) c][3].run (hp1, xoG, xoK, hp2);
                    h[c] = hp2;
                }
                if (basOn > 0.5f) { lowM = 0.5f * (lo[0] + lo[1]); hiL = h[0]; hiR = h[1]; }
            }

            // ---- kickdetektor, och FRÄS lär sig var i takten kicken brukar slå
            {
                const int64_t bar = (int64_t) std::floor (ppq / 4.0);
                if (bar != lastKickBar)
                {
                    if (lastKickBar != INT64_MIN && bar == lastKickBar + 1)
                        for (int b = 0; b < 16; ++b) if (! kickSeen[(size_t) b]) kickMap[(size_t) b] *= 0.6f;
                    kickSeen.fill (false);
                    lastKickBar = bar;
                }
                const float m = 0.5f * (dryL + dryR);
                kz1 += (m - kz1) * kLp; kz2 += (kz1 - kz2) * kLp;
                const float a = std::abs (kz2);
                kFast += (a - kFast) * (a > kFast ? kFastA : kFastR);
                kSlow += (a - kSlow) * (a > kSlow ? kSlowA : kSlowR);
                ++sinceKick;
                if (kFast > 0.04f && kFast > kSlow * 1.8f && sinceKick > (int64_t) (0.09 * sr))
                {
                    sinceKick = 0;
                    kickEnv = 1.0f;
                    // detektorn ligger några ms efter, så räkna bakåt till närmaste sextondel
                    const double pos = (ppq - 0.004 * sr * beatsPerSample) * 4.0;
                    const int bin = (int) geo::mod ((int64_t) std::llround (pos), 16);
                    kickSeen[(size_t) bin] = true;
                    kickMap[(size_t) bin] += (1.0f - kickMap[(size_t) bin]) * 0.5f;
                }
                kickEnv *= kickRel;
            }

            // ---- OMKAST: en sextondel byts mot en annan ur takten, i takt (som en remix av loopen)
            if (p.omkast > 0.001f || omkActive)
            {
                const double six = samplesPerBeat * 0.25;
                const int64_t k = (int64_t) std::floor (ppq * 4.0);
                if (k != omkK)
                {
                    omkK = k;
                    const int kin = (int) geo::mod (k, 16);
                    const int64_t bar = (int64_t) std::floor (ppq / 4.0);
                    int src = kin;
                    if (p.omkast > 0.001f && geo::rnd (11, bar * 16 + kin, 0x0A11u) < p.omkast)
                    {
                        const float r = geo::rnd (12, bar * 16 + kin, 0x0A12u);
                        switch (p.omkastStil)
                        {
                            case 0:  src = kin ^ 1; break;                                    // BYT: grannar byter plats
                            case 1:  src = juce::jmax (0, kin - 1 - (int) (r * 2.0f)); break;  // EKO: en tidigare sextondel igen
                            case 2:  src = (kin / 4) * 4 + (int) (r * 3.999f); break;          // HOPP: inom samma taktslag
                            default: src = (int) (r * 15.999f); break;                         // SLUMP: var som helst i takten
                        }
                    }
                    double d = 0.0;
                    if (src < kin) d = (kin - src) * six;                       // redan spelat i denna takt
                    else if (src > kin) d = 16.0 * six - (src - kin) * six;     // från förra takten
                    if (d > ringLen - 64) d = 0.0;
                    if (std::abs (d - omkDelay) > 0.5)
                    {
                        omkPrev = omkDelay; omkDelay = d; omkFade = 0.0f;
                    }
                }
                const float fadeStep = 1.0f / (float) ((0.003 + 0.012 * smetNow) * sr);
                omkFade = juce::jmin (1.0f, omkFade + fadeStep);
                auto readD = [&] (int c, double d, float live) { return d < 0.5 ? live : readRingBack (c, (float) d); };
                const float g = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * omkFade);
                const float nl = readD (0, omkDelay, hiL) * g + readD (0, omkPrev, hiL) * (1.0f - g);
                const float nr = readD (1, omkDelay, hiR) * g + readD (1, omkPrev, hiR) * (1.0f - g);
                omkActive = omkDelay > 0.5 || omkFade < 1.0f;
                omkL = nl; omkR = nr;
            }
            else { omkL = hiL; omkR = hiR; }

            // ---- starta hugg som faller på detta sample
            while (hi < nHits && hits[hi].offset == i)
            {
                const auto& h = hits[hi++];
                const auto& lp = p.lane[(size_t) h.lane];

                // GRANNE: bara om formen ovanför nyss huggit
                if (lp.cond == geo::CGranne)
                {
                    const int nb = (h.lane + kLanes - 1) % kLanes;
                    if (! p.lane[(size_t) nb].on || sampleClock - lastHitAt[(size_t) nb] > granneWin) continue;
                }
                // KICK-SPÄRR: inte där kicken brukar slå, och inte precis efter en kick
                if (p.kickSparr)
                {
                    const double pos = ppq * 4.0;
                    const double r = std::round (pos);
                    const int bin = (int) geo::mod ((int64_t) r, 16);
                    if ((kickMap[(size_t) bin] > 0.45f && std::abs (pos - r) < 0.3) || sinceKick < kickGuard) continue;
                }
                if (p.linjar)
                {
                    // linjärt: ett hugg åt gången, inget annat får låta samtidigt
                    bool clash = false;
                    for (int j = 0; j < hi - 1; ++j) if (hits[j].offset == i && lanes[(size_t) hits[j].lane].firedAt == sampleClock) clash = true;
                    if (clash) continue;
                    for (int o = 0; o < kLanes; ++o) if (o != h.lane) lanes[(size_t) o].choke();
                }
                // FÖLJ: hårdare där ljudet slår, svagare i dalarna, och inga hugg i tystnad
                float vel = h.vel;
                if (p.folj > 0.001f)
                {
                    if (fSlow < 0.0004f && p.folj > 0.5f) continue;
                    const float r = juce::jlimit (0.3f, 2.5f, fFast / (fSlow + 1.0e-4f));
                    vel = juce::jlimit (0.15f, 1.0f, vel * (1.0f + p.folj * 0.6f * (r - 1.0f)));
                }
                // EFFEKT PER HÖRN
                int fxNow = lp.fx;
                if (lp.fx2 >= 0 && lp.fx2mode > 0)
                {
                    const int vtx = (int) geo::mod (h.g, (int64_t) juce::jmax (1, h.sides));
                    const bool use2 = lp.fx2mode == 1 ? (vtx % 2) == 1
                                    : lp.fx2mode == 2 ? vtx == h.sides - 1
                                    : geo::rnd (h.lane, h.g, 0x51F7u) < 0.3f;
                    if (use2) fxNow = lp.fx2;
                }
                trigger (h.lane, lp, vel, fxNow, i, p);
                lanes[(size_t) h.lane].firedAt = sampleClock;
                lastHitAt[(size_t) h.lane] = sampleClock;
                hitCount[(size_t) h.lane].fetch_add (1, std::memory_order_relaxed);
                const int N = juce::jmax (1, lp.shape.sides);
                hitVertex[(size_t) h.lane].store ((int) geo::mod (h.g, N), std::memory_order_relaxed);
            }

            ring[0][(size_t) writePos] = hiL;
            ring[1][(size_t) writePos] = hiR;

            float x[2] = { omkL, omkR };
            float activity = 0.0f;   // SVANS: hur mycket som huggs just nu
            for (int li = 0; li < kLanes; ++li)
            {
                auto& ls = lanes[(size_t) li];
                const auto& lp = p.lane[(size_t) li];
                if (ls.duckOn && ls.env < 0.02f) trigger (li, lp, ls.duckVel, ls.duckFx, i, p, true);
                const float e = ls.tick (atkNow);
                if (! ls.idle) { ++ls.sweepT; activity = juce::jmax (activity, e * amtEff[li] * ls.vel); }
                const int fxNow = ls.curFx;
                // DUB-KAST: ekot fortsätter klinga när hugget är slut, även om formen byter effekt
                if (ls.dubLive || (! ls.idle && fxNow == FxDub))
                {
                    const float wIn = (! ls.idle && fxNow == FxDub) ? e * amtEff[li] * ls.vel : 0.0f;
                    runDub (ls, x, wIn, amtEff[li]);
                }
                if (ls.idle) continue;
                const float w = e * amtEff[li] * ls.vel;
                switch (fxNow)
                {
                    case FxPop:
                    {
                        // cutoff dyker från Ton ner till en åttondel: "pjoo"
                        const float fc = juce::jlimit (30.0f, 0.45f * (float) sr, fTone[li] * std::pow (0.125f, 1.0f - e));
                        const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
                        const float k = 1.0f / q[li];
                        const float wet = juce::jmin (1.0f, w * 2.5f);
                        const float comp = 1.0f / (1.0f + 0.06f * q[li]);
                        const float drv = p.karaktar == 1 ? 1.6f : (p.karaktar == 2 ? 2.2f : 1.0f);
                        for (int c = 0; c < 2; ++c)
                        {
                            float hp;
                            const float in = p.karaktar == 0 ? x[c] : std::tanh (x[c] * drv) / drv;
                            const float lpOut = ls.svf[(size_t) c].runNl (in, g, k * (p.karaktar == 2 ? 0.7f : 1.0f), hp, p.karaktar) * comp;
                            x[c] += (lpOut - x[c]) * wet;
                        }
                        break;
                    }
                    case FxSkar:
                    {
                        const float fc = juce::jlimit (20.0f, 0.45f * (float) sr, 20.0f + (fTone[li] - 20.0f) * e);
                        const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
                        const float k = 1.0f / q[li];
                        const float wet = juce::jmin (1.0f, w * 2.0f);
                        for (int c = 0; c < 2; ++c)
                        {
                            float hp;
                            const float in = p.karaktar == 0 ? x[c] : std::tanh (x[c] * 1.5f) / 1.5f;
                            ls.svf[(size_t) c].runNl (in, g, k * (p.karaktar == 2 ? 0.7f : 1.0f), hp, p.karaktar);
                            x[c] += (hp - x[c]) * wet;
                        }
                        break;
                    }
                    case FxStutt:
                    case FxBak:
                    {
                        const int Ls = ls.sliceLen;
                        if (Ls < 16) break;
                        const int p0 = ls.playPos;
                        const float win = edgeWin (p0, Ls);
                        const int rel = fxNow == FxBak ? (Ls - 1 - p0) : p0; // baklänges läser bakifrån
                        int idx = ls.sliceStart + rel; if (idx >= ringLen) idx -= ringLen;
                        for (int c = 0; c < 2; ++c) { const float s = ring[(size_t) c][(size_t) idx] * win; x[c] += (s - x[c]) * w; }
                        if (++ls.playPos >= Ls) ls.playPos = 0;
                        break;
                    }
                    case FxTejp:
                    {
                        // bandet bromsar: läshuvudet går allt långsammare tills det står still
                        const float prog = juce::jlimit (0.0f, 1.0f, (float) ls.tapeT / (float) juce::jmax (1, ls.tapeLen));
                        const float rate = std::pow (1.0f - prog, 0.35f + 2.5f * lp.tone);
                        // som ett riktigt band: diskanten försvinner när farten sjunker, och motorn svajar lite
                        const float lpc = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * (150.0f + 17000.0f * rate * rate) / (float) sr);
                        ls.tapeWow += 2.0 * juce::MathConstants<double>::pi * 5.3 / sr;
                        const double wob = 1.0 + 0.004 * (1.0 - rate) * std::sin (ls.tapeWow);
                        float s0 = readRing (0, ls.tapePos), s1 = readRing (1, ls.tapePos);
                        ls.tapeLp[0] += (s0 - ls.tapeLp[0]) * lpc; ls.tapeLp[1] += (s1 - ls.tapeLp[1]) * lpc;
                        s0 = ls.tapeLp[0]; s1 = ls.tapeLp[1];
                        // de sista millisekunderna tonas ut så att stoppet inte klickar
                        const float endFade = juce::jlimit (0.0f, 1.0f, (float) (ls.tapeLen - ls.tapeT) / (0.003f * (float) sr));
                        s0 *= endFade; s1 *= endFade;
                        x[0] += (s0 - x[0]) * w; x[1] += (s1 - x[1]) * w;
                        ls.tapePos += rate * wob; if (ls.tapePos >= ringLen) ls.tapePos -= ringLen;
                        ++ls.tapeT;
                        break;
                    }
                    case FxFrys:
                    {
                        // två läshuvuden med triangelfönster, förskjutna ett halvt korn: kornet står kvar som en ton
                        const int G = ls.sliceLen;
                        if (G < 32) break;
                        const int pA = ls.playPos, pB = (ls.playPos + G / 2) % G;
                        // sin²/cos²: summerar till 1 och har inga knyck i kurvan
                        const float sA = std::sin (juce::MathConstants<float>::pi * (float) pA / (float) G);
                        const float wA = sA * sA;
                        const float wB = 1.0f - wA;
                        int iA = ls.sliceStart + pA; if (iA >= ringLen) iA -= ringLen;
                        int iB = ls.sliceStart + pB; if (iB >= ringLen) iB -= ringLen;
                        for (int c = 0; c < 2; ++c)
                        {
                            const float s = ring[(size_t) c][(size_t) iA] * wA + ring[(size_t) c][(size_t) iB] * wB;
                            x[c] += (s - x[c]) * w;
                        }
                        if (++ls.playPos >= G) ls.playPos = 0;
                        break;
                    }
                    case FxKrasch:
                    {
                        ls.holdCount += 1.0f;
                        if (ls.holdCount >= crushHold[li]) { ls.holdCount -= crushHold[li]; ls.held[0] = x[0]; ls.held[1] = x[1]; }
                        const float steps = crushBits[li];
                        for (int c = 0; c < 2; ++c)
                        {
                            const float s = std::round (juce::jlimit (-1.5f, 1.5f, ls.held[c] * 1.3f) * steps) / steps;
                            x[c] += (s - x[c]) * w;
                        }
                        break;
                    }
                    case FxKam:
                    {
                        const float d = combDelay[li];
                        const int di = (int) d; const float fr = d - (float) di;
                        for (int c = 0; c < 2; ++c)
                        {
                            auto& buf = ls.comb[(size_t) c];
                            // REN keeps the original response; FET/ARG use four-point delay reads.
                            float dl;
                            if (p.karaktar != 0) dl = readBuf (buf, combLen, ls.combPos, d);
                            else
                            {
                                int r0 = ls.combPos - di; if (r0 < 0) r0 += combLen;
                                int r1 = r0 - 1; if (r1 < 0) r1 += combLen;
                                dl = buf[(size_t) r0] + (buf[(size_t) r1] - buf[(size_t) r0]) * fr;
                            }
                            const float y = std::tanh (x[c] * e + combFb[li] * dl);
                            buf[(size_t) ls.combPos] = y;
                            x[c] += (y * (1.0f - combFb[li] * 0.6f) - x[c]) * juce::jmin (1.0f, w * 1.4f);
                        }
                        if (++ls.combPos >= combLen) ls.combPos = 0;
                        break;
                    }
                    case FxFlans:
                    {
                        // jetsvep: kort fördröjning som glider medan hugget klingar av
                        const float dMax = (0.001f + 0.008f * lp.tone) * (float) sr;
                        const float dMin = 0.0003f * (float) sr;
                        const float fb = 0.45f + 0.45f * amtEff[li];
                        for (int c = 0; c < 2; ++c)
                        {
                            auto& buf = ls.comb[(size_t) c];
                            const float d = dMin + (dMax - dMin) * (1.0f - e) + (c == 1 ? 0.00025f * (float) sr : 0.0f);
                            const float dl = readBuf (buf, combLen, ls.combPos, d);
                            buf[(size_t) ls.combPos] = std::tanh (x[c] + fb * dl);
                            const float y = 0.7f * (x[c] + dl);
                            x[c] += (y - x[c]) * juce::jmin (1.0f, w * 1.6f);
                        }
                        if (++ls.combPos >= combLen) ls.combPos = 0;
                        break;
                    }
                    case FxRing:
                    {
                        // ringmodulator: bärvågen sjunker i ton när hugget klingar av ("pjiu")
                        float midiR = 28.0f + lp.tone * 60.0f;
                        if (key >= 0) midiR = snapToKey (midiR, key);
                        const double f = 440.0 * std::pow (2.0, (midiR - 69.0) / 12.0) * (1.0 + 1.5 * e);
                        ls.ringPh += 2.0 * juce::MathConstants<double>::pi * f / sr;
                        if (ls.ringPh > 6.283185307179586) ls.ringPh -= 6.283185307179586;
                        const float m = (float) std::sin (ls.ringPh);
                        for (int c = 0; c < 2; ++c) x[c] += (x[c] * m - x[c]) * w;
                        break;
                    }
                    case FxDub:
                        break;   // sköts av runDub ovan
                    case FxSkift:
                    {
                        // tonhöjdsskift med två läshuvuden: -12, -7, -5, +5, +7 eller +12 halvtoner
                        static const float semis[6] { -12.0f, -7.0f, -5.0f, 5.0f, 7.0f, 12.0f };
                        const float ratio = std::pow (2.0f, semis[juce::jlimit (0, 5, (int) (lp.tone * 5.999f))] / 12.0f);
                        const float W = 0.045f * (float) sr;
                        ls.shPh += (1.0 - ratio) / W;
                        ls.shPh -= std::floor (ls.shPh);
                        const float pa = (float) ls.shPh, pb = pa + 0.5f >= 1.0f ? pa - 0.5f : pa + 0.5f;
                        const float sA = std::sin (juce::MathConstants<float>::pi * pa), gA = sA * sA, gB = 1.0f - gA;
                        for (int c = 0; c < 2; ++c)
                        {
                            const float y = readRingBack (c, 2.0f + pa * W) * gA + readRingBack (c, 2.0f + pb * W) * gB;
                            x[c] += (y - x[c]) * w;
                        }
                        break;
                    }
                    case FxFormant:
                    {
                        // ljudet "pratar": tre formanter glider från en vokal till en annan
                        static const float vow[5][3] { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } };
                        static const float gain[3] { 1.0f, 0.7f, 0.4f }, qs[3] { 6.0f, 8.0f, 10.0f };
                        const int a = juce::jlimit (0, 4, (int) std::round (lp.tone * 4.0f)), b = (a + 2) % 5;
                        float gq[3];
                        for (int k = 0; k < 3; ++k)
                        {
                            const float fc = vow[b][k] + (vow[a][k] - vow[b][k]) * e;
                            gq[k] = std::tan (juce::MathConstants<float>::pi * juce::jmin (fc, 0.45f * (float) sr) / (float) sr);
                        }
                        for (int c = 0; c < 2; ++c)
                        {
                            float y = 0.0f;
                            for (int k = 0; k < 3; ++k)
                            {
                                float hp;
                                const float k2 = 1.0f / qs[k];
                                const float lpv = ls.fsvf[(size_t) (c * 3 + k)].run (x[c], gq[k], k2, hp);
                                y += (x[c] - hp - lpv) / k2 * k2 * gain[k];   // bandpass (normerad)
                            }
                            x[c] += (y * 2.2f - x[c]) * juce::jmin (1.0f, w * 1.5f);
                        }
                        break;
                    }
                    case FxPisk:
                    {
                        // ljudet piskas från ena sidan till den andra under hugget
                        const float pos = juce::jlimit (-1.0f, 1.0f, ls.piskDir * (2.0f * (1.0f - e) - 1.0f));
                        const float ang = (pos + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
                        const float m = 0.5f * (x[0] + x[1]);
                        const float yL = m * std::cos (ang) * 1.41421356f, yR = m * std::sin (ang) * 1.41421356f;
                        const float wp = juce::jmin (1.0f, w * 1.3f);
                        x[0] += (yL - x[0]) * wp; x[1] += (yR - x[1]) * wp;
                        break;
                    }
                    case FxOmvand:
                    {
                        // omvänd svans: det som nyss lät spelas baklänges genom ett diffust rum och sväller upp
                        const int Ls = ls.sliceLen;
                        if (Ls < 32) break;
                        const int p0 = ls.playPos;
                        int idx = ls.sliceStart + (Ls - 1 - p0); if (idx >= ringLen) idx -= ringLen;
                        const float prog = (float) p0 / (float) Ls;
                        const float swell = prog * prog * edgeWin (p0, Ls);
                        for (int c = 0; c < 2; ++c)
                        {
                            float v = ring[(size_t) c][(size_t) idx];
                            for (int a = 0; a < 4; ++a) v = allpass (ls, c * 4 + a, v, 0.6f);
                            x[c] += (v * 1.6f * swell - x[c]) * w;
                        }
                        if (++ls.playPos >= Ls) ls.playPos = 0;
                        break;
                    }
                    case FxSvep:
                    {
                        // filtersvep över hela hugget: Ton under mitten = stänger (mörkare), över = öppnar (ljusare)
                        const float prog = juce::jlimit (0.0f, 1.0f, (float) ls.sweepT / (float) juce::jmax (1, ls.sweepLen));
                        const bool up = lp.tone >= 0.5f;
                        const float range = 0.5f + std::abs (lp.tone - 0.5f) * 1.0f;   // längre från mitten = större svep
                        const float lo = std::log (180.0f), hiF = std::log (juce::jmin (14000.0f, 0.42f * (float) sr));
                        const float t = std::pow (prog, 0.7f) * range;
                        const float lf = up ? lo + (hiF - lo) * t : hiF - (hiF - lo) * t;
                        const float g = std::tan (juce::MathConstants<float>::pi * std::exp (lf) / (float) sr);
                        const float k = 1.0f / (0.7f + 2.5f * amtEff[li] + 2.0f * resBoost);
                        const float wet = juce::jmin (1.0f, w * 2.0f);
                        for (int c = 0; c < 2; ++c)
                        {
                            float hp;
                            const float y = ls.svf[(size_t) c].runNl (x[c], g, k, hp, p.karaktar) / (1.0f + 0.08f / k);
                            x[c] += (y - x[c]) * wet;
                        }
                        break;
                    }
                    case FxStig:
                    {
                        // tonhöjden glider under hugget till ett intervall i tonarten: Ton = -12, -7, -5, +5, +7 eller +12
                        static const float semis[6] { -12.0f, -7.0f, -5.0f, 5.0f, 7.0f, 12.0f };
                        const float target = semis[juce::jlimit (0, 5, (int) (lp.tone * 5.999f))];
                        const float prog = juce::jlimit (0.0f, 1.0f, (float) ls.sweepT / (float) juce::jmax (1, ls.sweepLen));
                        const float ratio = std::pow (2.0f, target * prog * prog / 12.0f);
                        const float W = 0.045f * (float) sr;
                        ls.shPh += (1.0 - ratio) / W;
                        ls.shPh -= std::floor (ls.shPh);
                        const float pa = (float) ls.shPh, pb = pa + 0.5f >= 1.0f ? pa - 0.5f : pa + 0.5f;
                        const float sA = std::sin (juce::MathConstants<float>::pi * pa), gA = sA * sA, gB = 1.0f - gA;
                        for (int c = 0; c < 2; ++c)
                        {
                            const float y = readRingBack (c, 2.0f + pa * W) * gA + readRingBack (c, 2.0f + pb * W) * gB;
                            x[c] += (y - x[c]) * w;
                        }
                        break;
                    }
                    case FxFas:
                    {
                        // phaser som sveper under hugget. Ton = hur många svep
                        const float prog = juce::jlimit (0.0f, 1.0f, (float) ls.sweepT / (float) juce::jmax (1, ls.sweepLen));
                        const float sweeps = 0.5f + lp.tone * 3.5f;
                        const float m = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * prog * sweeps);
                        const float fc = 180.0f * std::pow (2.0f, m * 5.5f);
                        const float tt = std::tan (juce::MathConstants<float>::pi * juce::jmin (fc, 0.42f * (float) sr) / (float) sr);
                        const float a = (tt - 1.0f) / (tt + 1.0f);
                        const float fb = 0.25f + 0.55f * amtEff[li];
                        for (int c = 0; c < 2; ++c)
                        {
                            float u = x[c] + ls.phFb[c] * fb;
                            for (int st = 0; st < 6; ++st)
                            {
                                const float y = a * u + ls.phz[(size_t) c][(size_t) st];
                                ls.phz[(size_t) c][(size_t) st] = u - a * y;
                                u = y;
                            }
                            ls.phFb[c] = std::tanh (u);
                            const float out = 0.5f * (x[c] + u);
                            x[c] += (out * 1.1f - x[c]) * juce::jmin (1.0f, w * 1.5f);
                        }
                        break;
                    }
                    case FxTyst:
                    default:
                        x[0] *= 1.0f - w; x[1] *= 1.0f - w;
                        break;
                }
            }

            // ---- SVANS: det som huggs matas in i ett mörkt pingpong-eko med lite rum, som klingar ut efteråt
            if (p.svans > 0.001f || tailEnergy > 1.0e-6f)
            {
                const float sv = juce::jlimit (0.0f, 1.0f, p.svans);
                const int D = juce::jlimit (64, tailLen - 4, (int) (0.75 * samplesPerBeat));   // punkterad åttondel
                int r = tailPos - D; if (r < 0) r += tailLen;
                const float dl = tail[0][(size_t) r], dr = tail[1][(size_t) r];
                const float fb = 0.3f + 0.45f * sv;
                const float inL = x[0] * activity * sv, inR = x[1] * activity * sv;
                auto tone = [&] (float v, int c)
                {
                    tailLp[c] += (v - tailLp[c]) * tailLpA;
                    tailHp[c] += (tailLp[c] - tailHp[c]) * tailHpA;
                    return std::tanh ((tailLp[c] - tailHp[c]) * 1.1f) / 1.1f;
                };
                tail[0][(size_t) tailPos] = inL + fb * tone (dr, 0);
                tail[1][(size_t) tailPos] = inR + fb * tone (dl, 1);
                if (++tailPos >= tailLen) tailPos = 0;
                // lite diffusion så att ekot blir ett rum och inte bara upprepningar
                float oL = dl, oR = dr;
                for (int a = 0; a < 2; ++a)
                {
                    auto& b0 = tailAp[(size_t) a]; auto& b1 = tailAp[(size_t) (a + 2)];
                    const int L0 = (int) b0.size(), L1 = (int) b1.size();
                    const float d0 = b0[(size_t) tailApPos[a]], d1 = b1[(size_t) tailApPos[a + 2]];
                    const float y0 = -0.55f * oL + d0, y1 = -0.55f * oR + d1;
                    b0[(size_t) tailApPos[a]] = oL + 0.55f * y0; b1[(size_t) tailApPos[a + 2]] = oR + 0.55f * y1;
                    if (++tailApPos[a] >= L0) tailApPos[a] = 0;
                    if (++tailApPos[a + 2] >= L1) tailApPos[a + 2] = 0;
                    oL = y0; oR = y1;
                }
                const float outG = 0.9f * juce::jmax (sv, 0.0001f);
                x[0] += oL * outG; x[1] += oR * outG;
                tailEnergy = tailEnergy * 0.9995f + std::abs (dl) + std::abs (dr) + std::abs (inL);
            }

            // mjuk säkerhetsmättning: resonans och kamfilter kan toppa högt
            x[0] = sat::adaa (x[0], satPrev[0], p.karaktar != 0);
            x[1] = sat::adaa (x[1], satPrev[1], p.karaktar != 0);

            mixSm += (mixT - mixSm) * smA;
            outSm += (outT - outSm) * smA;
            // KICK-SPÄRR: en grind som stänger effekten strax före en inlärd kick och öppnar efter
            float gateT = 1.0f;
            if (p.kickSparr)
            {
                const double pos = ppq * 4.0;
                const double r = std::round (pos);
                const int bin = (int) geo::mod ((int64_t) r, 16);
                if ((kickMap[(size_t) bin] > 0.45f && pos > r - 0.05 && pos < r + 0.22) || sinceKick < kickGuard) gateT = 0.0f;
            }
            sparGate += (gateT - sparGate) * gateA;

            // KICK-PUMP: kicken trycker undan effekten och går igenom torr
            const float wetMix = mixSm * (1.0f - p.pump * kickEnv) * sparGate;
            float yL = hiL + (x[0] - hiL) * wetMix + lowM;
            float yR = hiR + (x[1] - hiR) * wetMix + lowM;
            // BAS-SKYDD av/på: 6 ms ner, byt läge, 6 ms upp, så att bytet inte klickar
            if (basSwitch < 1.0f)
            {
                if (basSwitch < 0.0f) { basSwitch -= swStep; if (basSwitch <= -1.0f) { basOn = basTarget; basSwitch = 0.0f; } }
                else basSwitch = juce::jmin (1.0f, basSwitch + swStep);
                const float gsw = basSwitch < 0.0f ? 1.0f + basSwitch : basSwitch;
                yL *= gsw; yR *= gsw;
            }

            // ---- gester: spelar med utgången som råmaterial
            outRing[0][(size_t) writePos] = yL;
            outRing[1][(size_t) writePos] = yR;
            gestGain += ((gest >= 0 ? 1.0f : 0.0f) - gestGain) * gestA;
            if (gestGain > 1.0e-4f && gestNote >= 0)
            {
                float gL = 0, gR = 0;
                gestureSample (gL, gR);
                yL += (gL - yL) * gestGain;
                yR += (gR - yR) * gestGain;
            }
            else if (gest < 0) gestNote = -1;

            L[i] = yL * outSm;
            R[i] = yR * outSm;
            if (++writePos >= ringLen) writePos = 0;
        }

        // MIDI UT: note off för hugg som tar slut i det här blocket
        for (int k = 0; k < nOffs;)
        {
            if (offs[(size_t) k].at < n || ! p.midiUt)
            {
                if (midiOutN < (int) midiOut.size()) midiOut[(size_t) midiOutN++] = { (int) juce::jlimit<int64_t> (0, n - 1, offs[(size_t) k].at), offs[(size_t) k].note, 0, false };
                offs[(size_t) k] = offs[(size_t) --nOffs];
            }
            else { offs[(size_t) k].at -= n; ++k; }
        }

        for (int li = 0; li < kLanes; ++li) envLive[(size_t) li].store (lanes[(size_t) li].env, std::memory_order_relaxed);
        for (int b = 0; b < 16; ++b) kickMapLive[(size_t) b].store (kickMap[(size_t) b], std::memory_order_relaxed);
        kickLive.store (kickEnv, std::memory_order_relaxed);
        gestureLive.store (gest, std::memory_order_relaxed);
    }

private:
    struct LaneState
    {
        std::array<Svf, 2> svf;
        std::array<std::vector<float>, 2> comb;
        int combPos = 0;
        float env = 0.0f, vel = 1.0f;
        int stage = 0;          // 0 vila, 1 attack, 2 håll, 3 släpp
        int holdLeft = 0;
        float relCoef = 0.999f;
        bool idle = true;
        float stepSamples = 1000.0f;
        int sliceStart = 0, sliceLen = 0, playPos = 0;
        float holdCount = 0.0f, held[2] { 0, 0 };
        double tapePos = 0.0; int tapeT = 0, tapeLen = 1;
        double tapeWow = 0.0; float tapeLp[2] { 0, 0 };
        int64_t firedAt = INT64_MIN;
        int curFx = FxPop;
        // nya effekter
        double ringPh = 0.0, shPh = 0.0;
        std::array<Svf, 6> fsvf;
        float piskDir = 1.0f;
        std::array<std::vector<float>, 2> echo;
        int echoPos = 0, dubLen = 1000;
        float dubLpS[2] { 0, 0 }, dubHpS[2] { 0, 0 }, dubEnergy = 0.0f;
        bool dubLive = false;
        std::array<std::vector<float>, 8> ap;
        int apLen[8] {}, apPos[8] {};
        // FRÄS 1.0: svepen och phasern
        int sweepT = 0, sweepLen = 1;
        bool duckOn = false; int duckFx = 0; float duckVel = 1.0f;
        std::array<std::array<float, 6>, 2> phz {};
        float phFb[2] { 0, 0 };

        void clear()
        {
            for (auto& s : svf) s.reset();
            for (auto& c : comb) std::fill (c.begin(), c.end(), 0.0f);
            combPos = 0; env = 0.0f; vel = 1.0f; stage = 0; holdLeft = 0; idle = true;
            sliceStart = sliceLen = playPos = 0; holdCount = 0.0f; held[0] = held[1] = 0.0f;
            tapePos = 0.0; tapeT = 0; tapeLen = 1; firedAt = INT64_MIN;
            tapeWow = 0.0; tapeLp[0] = tapeLp[1] = 0.0f; curFx = FxPop;
            ringPh = shPh = 0.0; for (auto& f : fsvf) f.reset(); piskDir = 1.0f;
            for (auto& c : echo) std::fill (c.begin(), c.end(), 0.0f);
            echoPos = 0; dubLpS[0] = dubLpS[1] = dubHpS[0] = dubHpS[1] = 0.0f; dubEnergy = 0.0f; dubLive = false;
            for (auto& c : ap) std::fill (c.begin(), c.end(), 0.0f);
            for (auto& q : apPos) q = 0;
            duckOn = false; sweepT = 0; sweepLen = 1; for (auto& ch : phz) ch.fill (0.0f); phFb[0] = phFb[1] = 0.0f;
        }

        inline float tick (float atk)
        {
            switch (stage)
            {
                case 1: env += atk; if (env >= 1.0f) { env = 1.0f; stage = holdLeft > 0 ? 2 : 3; } break;
                case 2: if (--holdLeft <= 0) stage = 3; break;
                case 3: env *= relCoef; if (env < 1.0e-4f) { env = 0.0f; stage = 0; } break;
                default: break;
            }
            idle = stage == 0;
            return env;
        }
        void choke() { if (stage != 0) { stage = 3; relCoef = juce::jmin (relCoef, 0.993f); } }
    };

    void startGesture (int note)
    {
        gest = gestNote = note;
        gT = 0;
        if (note == midi::Broms)
        {
            gPos = (double) writePos;
            gLen = (int) samplesPerBeat;                 // stannar på ett taktslag
        }
        else if (note == midi::Frys)
        {
            gLen = juce::jlimit (64, ringLen / 4, (int) (0.25 * samplesPerBeat)); // en sextondel
            gStart = writePos - gLen; if (gStart < 0) gStart += ringLen;
        }
        else // Bakat
        {
            gLen = juce::jlimit (64, ringLen / 2, (int) samplesPerBeat);
            gStart = writePos - gLen; if (gStart < 0) gStart += ringLen;
        }
    }

    void gestureSample (float& oL, float& oR)
    {
        auto at = [this] (int c, int idx) { if (idx >= ringLen) idx -= ringLen; if (idx < 0) idx += ringLen; return outRing[(size_t) c][(size_t) idx]; };
        if (gestNote == midi::Broms)
        {
            const float prog = juce::jlimit (0.0f, 1.0f, (float) gT / (float) gLen);
            const float rate = std::pow (1.0f - prog, 1.3f);
            const int i0 = (int) gPos; const float fr = (float) (gPos - i0);
            const float fadeOut = std::pow (1.0f - prog, 0.3f); // när bandet står still är det tyst
            const float lpc = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * (150.0f + 17000.0f * rate * rate) / (float) sr);
            gLp[0] += (hermite (at (0, i0 - 1), at (0, i0), at (0, i0 + 1), at (0, i0 + 2), fr) - gLp[0]) * lpc;
            gLp[1] += (hermite (at (1, i0 - 1), at (1, i0), at (1, i0 + 1), at (1, i0 + 2), fr) - gLp[1]) * lpc;
            oL = gLp[0] * fadeOut;
            oR = gLp[1] * fadeOut;
            gPos += rate; if (gPos >= ringLen) gPos -= ringLen;
        }
        else if (gestNote == midi::Frys)
        {
            const int G = gLen;
            const int pA = gT % G, pB = (gT + G / 2) % G;
            const float sA = std::sin (juce::MathConstants<float>::pi * (float) pA / (float) G);
            const float wA = sA * sA, wB = 1.0f - wA;
            oL = at (0, gStart + pA) * wA + at (0, gStart + pB) * wB;
            oR = at (1, gStart + pA) * wA + at (1, gStart + pB) * wB;
        }
        else
        {
            const int G = gLen, pp = gT % G;
            const float win = edgeWin (pp, G);
            oL = at (0, gStart + G - 1 - pp) * win;
            oR = at (1, gStart + G - 1 - pp) * win;
        }
        ++gT;
    }

    inline float readRing (int c, double pos) const
    {
        const int i0 = (int) pos;
        const float fr = (float) (pos - i0);
        const auto& b = ring[(size_t) c];
        auto at = [&] (int k) { if (k < 0) k += ringLen; if (k >= ringLen) k -= ringLen; return b[(size_t) k]; };
        return hermite (at (i0 - 1), at (i0), at (i0 + 1), at (i0 + 2), fr);
    }
    // läser d samplar bakåt från skrivhuvudet (bråkdelar tillåtna)
    inline float readRingBack (int c, float d) const
    {
        double pos = (double) writePos - (double) d;
        while (pos < 0.0) pos += ringLen;
        return readRing (c, pos);
    }
    static inline float readBuf (const std::vector<float>& b, int len, int wp, float d)
    {
        float pos = (float) wp - d;
        while (pos < 0.0f) pos += (float) len;
        const int i0 = (int) pos; const float fr = pos - (float) i0;
        auto at = [&] (int k) { if (k < 0) k += len; if (k >= len) k -= len; return b[(size_t) k]; };
        return hermite (at (i0 - 1), at (i0), at (i0 + 1), at (i0 + 2), fr);
    }
    // mjuka kanter på en upprepad bit: 2,5 ms cosinus, kortare om biten är kort
    inline float edgeWin (int pos, int len) const
    {
        const float fade = juce::jmax (4.0f, juce::jmin ((0.0025f + 0.02f * smetNow) * (float) sr, (float) len / 4.0f));
        const float d = juce::jmin ((float) pos + 0.5f, (float) (len - pos) - 0.5f);
        if (d >= fade) return 1.0f;
        const float t = juce::jmax (0.0f, d / fade);
        return 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * t);
    }
    static inline float snapToKey (float midi, int key)
    {
        // närmaste ton i naturlig moll (techno)
        static const int scale[7] { 0, 2, 3, 5, 7, 8, 10 };
        const int m = (int) std::round (midi);
        int best = m, bestD = 99;
        for (int d = -6; d <= 6; ++d)
        {
            const int cand = m + d, deg = ((cand - key) % 12 + 12) % 12;
            for (int sc : scale) if (sc == deg && std::abs (d) < bestD) { bestD = std::abs (d); best = cand; }
        }
        return (float) best;
    }
    static inline float allpass (LaneState& ls, int a, float x, float g)
    {
        auto& b = ls.ap[(size_t) a];
        int& pos = ls.apPos[a];
        const float d = b[(size_t) pos];
        const float y = -g * x + d;
        b[(size_t) pos] = x + g * y;
        if (++pos >= ls.apLen[a]) pos = 0;
        return y;
    }
    // DUB-KAST: pingpong-eko med filter och mättning i återkopplingen, tempo-synkat
    void runDub (LaneState& ls, float* x, float wIn, float amt)
    {
        auto& eL = ls.echo[0]; auto& eR = ls.echo[1];
        const int D = juce::jlimit (16, echoLen - 4, ls.dubLen);
        int r = ls.echoPos - D; if (r < 0) r += echoLen;
        const float dl = eL[(size_t) r], dr = eR[(size_t) r];
        const float fb = 0.45f + 0.4f * amt;
        auto shape = [&] (float v, int c)
        {
            ls.dubLpS[c] += (v - ls.dubLpS[c]) * dubLp;
            ls.dubHpS[c] += (ls.dubLpS[c] - ls.dubHpS[c]) * dubHp;
            return std::tanh ((ls.dubLpS[c] - ls.dubHpS[c]) * 1.2f) / 1.2f;
        };
        const float in = 0.5f * (x[0] + x[1]) * wIn;
        eL[(size_t) ls.echoPos] = in + fb * shape (dr, 0);
        eR[(size_t) ls.echoPos] = fb * shape (dl, 1);
        if (++ls.echoPos >= echoLen) ls.echoPos = 0;
        const float outG = 0.45f + 0.35f * amt;
        x[0] += dl * outG; x[1] += dr * outG;
        ls.dubEnergy = ls.dubEnergy * 0.9995f + std::abs (dl) + std::abs (dr) + std::abs (in);
        ls.dubLive = ls.dubEnergy > 1.0e-4f;
    }

    void trigger (int li, const LanePatch& lp, float vel, int fx, int offset, const Patch& p, bool fromDuck = false)
    {
        auto& ls = lanes[(size_t) li];
        // LÅNGA HUGG / LUGN: ett långt hugg får klinga klart i stället för att klippas av nästa hörn.
        // Och klingar det fortfarande ut tonas det snabbt ner först, så att bytet aldrig klickar.
        if (! fromDuck && (lenMul > 1.001f || smetNow > 0.001f))
        {
            if (ls.stage == 1 || ls.stage == 2) { if (ls.curFx == fx && lenMul > 1.001f) return; }
            if (ls.stage != 0 && ls.env > 0.02f)
            {
                ls.duckOn = true; ls.duckFx = fx; ls.duckVel = vel;
                ls.stage = 3; ls.holdLeft = 0;
                ls.relCoef = (float) std::exp (-1.0 / ((0.002 + 0.01 * smetNow) * sr));
                return;
            }
        }
        ls.duckOn = false;
        // Längd = del av avståndet mellan hörnen (LÅNGA HUGG och STÖKIGHET kan göra det längre, upp till fyra takter)
        const float stepLen = juce::jmin (ls.stepSamples * lp.len * lenMul, (float) (ringLen / 2));
        // byter formen effekt rensas fördröjningen, så att inget gammalt ljud läcker in
        if (fx != ls.curFx && (fx == FxKam || fx == FxFlans)) for (auto& c : ls.comb) std::fill (c.begin(), c.end(), 0.0f);
        ls.curFx = fx;
        ls.vel = vel;
        ls.stage = 1;
        ls.idle = false;
        const bool holdType = fx == FxStutt || fx == FxTyst || fx == FxKrasch || fx == FxTejp || fx == FxBak
                           || fx == FxFrys || fx == FxSkift || fx == FxDub || fx == FxOmvand
                           || fx == FxSvep || fx == FxStig || fx == FxFas;
        const double minRel = (0.004 + 0.04 * smetNow) * sr;   // MJUKA KANTER: längre släpp
        if (holdType)
        {
            ls.holdLeft = (int) juce::jmax (8.0f, stepLen);
            ls.relCoef = (float) std::exp (-1.0 / minRel);
        }
        else
        {
            ls.holdLeft = 0;
            ls.relCoef = (float) std::exp (-1.0 / juce::jmax (minRel, (double) stepLen * 0.45));
        }
        ls.sweepT = 0;
        ls.sweepLen = juce::jmax (1, ls.holdLeft);
        if (fx == FxFas && ls.curFx != FxFas) for (auto& ch : ls.phz) ch.fill (0.0f);
        // MIDI UT: hugget som en not, lika lång som hugget
        if (p.midiUt && midiOutN < (int) midiOut.size() - 1)
        {
            const int note = 48 + li, v = juce::jlimit (1, 127, (int) std::lround (vel * 127.0f));
            for (int k = 0; k < nOffs; ++k)   // samma not ligger kvar: släpp den först
                if (offs[(size_t) k].note == note) { midiOut[(size_t) midiOutN++] = { offset, note, 0, false }; offs[(size_t) k] = offs[(size_t) --nOffs]; break; }
            if (midiOutN < (int) midiOut.size()) midiOut[(size_t) midiOutN++] = { offset, note, v, true };
            if (nOffs < (int) offs.size()) offs[(size_t) nOffs++] = { note, (int64_t) offset + (int64_t) juce::jmax (0.002 * sr, (double) juce::jmax (8.0f, stepLen)) };
        }
        if (fx == FxPisk) ls.piskDir = -ls.piskDir;
        if (fx == FxDub)
        {
            static const double beats[4] { 0.5, 0.75, 1.0, 1.5 };
            ls.dubLen = (int) (beats[juce::jlimit (0, 3, (int) (lp.tone * 3.999f))] * samplesPerBeat);
        }
        if (fx == FxOmvand)
        {
            // Ton väljer svansens längd: 1/16 till 1/2 takt
            const int idx = juce::jlimit (0, 3, (int) (lp.tone * 3.999f));
            const double bts = 0.25 * std::pow (2.0, idx);
            ls.sliceLen = juce::jlimit (32, ringLen / 2, (int) (bts * samplesPerBeat));
            ls.sliceStart = writePos - ls.sliceLen; if (ls.sliceStart < 0) ls.sliceStart += ringLen;
            ls.playPos = 0;
            ls.holdLeft = juce::jmax (ls.holdLeft, ls.sliceLen);
        }
        if (fx == FxStutt || fx == FxBak)
        {
            // Ton väljer bitens längd: 1/64 till 1/4 not, synkat till tempot
            const int idx = juce::jlimit (0, 4, (int) std::round (lp.tone * 4.0f));
            const double beats = 0.0625 * std::pow (2.0, idx);
            ls.sliceLen = juce::jlimit (16, ringLen / 2, (int) (beats * samplesPerBeat));
            ls.sliceStart = writePos - ls.sliceLen; if (ls.sliceStart < 0) ls.sliceStart += ringLen;
            ls.playPos = 0;
        }
        else if (fx == FxFrys)
        {
            // Ton väljer kornets längd: 10 till 120 ms
            ls.sliceLen = juce::jlimit (32, ringLen / 2, (int) ((0.010 + 0.110 * lp.tone) * sr));
            ls.sliceStart = writePos - ls.sliceLen; if (ls.sliceStart < 0) ls.sliceStart += ringLen;
            ls.playPos = 0;
        }
        else if (fx == FxTejp)
        {
            ls.tapePos = (double) writePos;
            ls.tapeT = 0;
            ls.tapeLen = ls.holdLeft;
            ls.tapeLp[0] = ring[0][(size_t) writePos]; ls.tapeLp[1] = ring[1][(size_t) writePos];
        }
    }

    double sr = 44100.0, samplesPerBeat = 22050.0;
    // FRÄS 1.0
    float lenMul = 1.0f, thinP = 0.0f, smetNow = 0.0f, atkNow = 0.0f, fasBygge = 1.0f;
    int64_t omkK = INT64_MIN; double omkDelay = 0.0, omkPrev = 0.0; float omkFade = 1.0f, omkL = 0.0f, omkR = 0.0f; bool omkActive = false;
    std::array<std::vector<float>, 2> tail; int tailLen = 1, tailPos = 0;
    float tailLp[2] { 0, 0 }, tailHp[2] { 0, 0 }, tailLpA = 0.1f, tailHpA = 0.01f, tailEnergy = 0.0f;
    std::array<std::vector<float>, 4> tailAp; int tailApPos[4] {};
    std::array<std::vector<float>, 2> ring, outRing;
    int ringLen = 1, writePos = 0, combLen = 1;
    std::array<LaneState, kLanes> lanes;
    std::array<int64_t, kLanes> lastHitAt {};
    int64_t sampleClock = 0;
    bool haveLast = false; double lastCyc = 0.0;
    float mixSm = 1.0f, outSm = 1.0f, atk = 0.01f;

    // MIDI och gester
    std::array<bool, 128> held {};
    int gest = -1, gestNote = -1, gT = 0, gLen = 1, gStart = 0;
    double gPos = 0.0, virtCyc = 0.0, speedMul = 1.0;
    float gestGain = 0.0f, gestA = 0.01f;

    // BAS-SKYDD, FÖLJ, ADAA, tonart, dub, MIDI UT
    std::array<std::array<Svf, 4>, 2> xo;
    float xoG = 0.01f, curBasHz = -1.0f, basOn = 0.0f, basSwitch = 1.0f, basTarget = 0.0f;
    float satPrev[2] { 0, 0 };
    float fFast = 0, fSlow = 0, fFastA = 0.1f, fFastR = 0.001f, fSlowA = 0.001f, fSlowR = 0.0001f;
    int liveKey = -1;
    int echoLen = 1;
    float dubHp = 0.01f, dubLp = 0.3f;
    float gLp[2] { 0, 0 };
    struct Off { int note; int64_t at; };
    std::array<Off, 16> offs {};
    int nOffs = 0;

    // kick
    float kLp = 0.01f, kFastA = 0.1f, kFastR = 0.001f, kSlowA = 0.001f, kSlowR = 0.0001f;
    float kz1 = 0, kz2 = 0, kFast = 0, kSlow = 0, kickEnv = 0, sparGate = 1.0f;
    int64_t sinceKick = 1 << 30;
    std::array<float, 16> kickMap {};
    std::array<bool, 16> kickSeen {};
    int64_t lastKickBar = INT64_MIN;
};
} // namespace fr
