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
};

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
    g.kaos = juce::jlimit (0.0f, 1.0f, p.kaos + juce::jmax (0.0f, p.makro - 0.6f) * 1.5f + (fill ? 0.35f : 0.0f));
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
};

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

    void prepare (double sampleRate, int /*maxBlock*/)
    {
        sr = sampleRate;
        ringLen = (int) (sr * 4.0) + 8;
        for (auto& ch : ring) ch.assign ((size_t) ringLen, 0.0f);
        for (auto& ch : outRing) ch.assign ((size_t) ringLen, 0.0f);
        combLen = (int) (sr * 0.06) + 8;
        for (auto& l : lanes)
            for (auto& c : l.comb) c.assign ((size_t) combLen, 0.0f);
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
    }

    // ppq = position i kvartsnoter. Kallas med block av godtycklig storlek.
    void process (const Patch& p, double bpm, double ppqStart, float* L, float* R, int n,
                  const MidiEv* ev = nullptr, int nEv = 0)
    {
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
        const geo::Global gl = makeGlobal (p, fill);
        const float resBoost = juce::jmax (0.0f, p.makro - 0.5f) * 2.0f;

        // Hoppade transporten (loop, scrub)? Då hugger vi inte på hela sträckan.
        const bool jumped = ! haveLast || std::abs (cyc0 - lastCyc) > 0.02 || cyc1 < cyc0;
        lastCyc = cyc1; haveLast = true;

        // Leta upp alla hugg i blocket
        struct Hit { int lane, offset; int64_t g; float vel; };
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
                    const int off = juce::jlimit (0, n - 1, (int) ((t - u0) / (u1 - u0) * n));
                    hits[nHits++] = { li, off, g, geo::velocity (li, g, lp.shape, gl) };
                }
            }
        }
        // sortera på tid, vid lika vinner lägst lane (LINJÄR och GRANNE)
        std::sort (hits, hits + nHits, [] (const Hit& a, const Hit& b) { return a.offset != b.offset ? a.offset < b.offset : a.lane < b.lane; });

        // blockvärden per lane
        float amtEff[kLanes], fTone[kLanes], q[kLanes], crushBits[kLanes], crushHold[kLanes], combFb[kLanes], combDelay[kLanes];
        for (int li = 0; li < kLanes; ++li)
        {
            const auto& lp = p.lane[(size_t) li];
            amtEff[li] = juce::jlimit (0.0f, 1.0f, lp.amt * depthScale);
            const float t = lp.tone;
            switch (lp.fx)
            {
                case FxPop:   fTone[li] = 200.0f * std::pow (60.0f, t); q[li] = 1.2f + 9.0f * amtEff[li] + 6.0f * resBoost; break;
                case FxSkar:  fTone[li] = 120.0f * std::pow (60.0f, t); q[li] = 1.0f + 3.0f * amtEff[li] + 3.0f * resBoost; break;
                default:      fTone[li] = 1000.0f; q[li] = 1.0f; break;
            }
            crushBits[li] = std::pow (2.0f, 14.0f - 11.0f * t * (0.4f + 0.6f * amtEff[li]));
            crushHold[li] = 1.0f + std::pow (t, 1.5f) * 40.0f * amtEff[li];
            const float midi = 33.0f + t * 48.0f;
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
                    continue;
                }
                if (e.note == midi::Broms || e.note == midi::Frys || e.note == midi::Bakat) startGesture (e.note);
                else if (e.note >= midi::Form1 && e.note < midi::Form1 + kLanes)
                {
                    const int li = e.note - midi::Form1;
                    if (p.linjar) for (int o = 0; o < kLanes; ++o) if (o != li) lanes[(size_t) o].choke();
                    trigger (li, p.lane[(size_t) li], juce::jlimit (0.55f, 1.0f, 0.5f + 0.5f * e.vel));
                    lastHitAt[(size_t) li] = sampleClock;
                    hitCount[(size_t) li].fetch_add (1, std::memory_order_relaxed);
                }
                else if (e.note >= midi::Scen1 && e.note < midi::Scen1 + 8) pendingScene.store (e.note - midi::Scen1);
            }

            const double ppq = ppqStart + i * beatsPerSample;
            const float dryL = L[i], dryR = R[i];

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
                trigger (h.lane, lp, h.vel);
                lanes[(size_t) h.lane].firedAt = sampleClock;
                lastHitAt[(size_t) h.lane] = sampleClock;
                hitCount[(size_t) h.lane].fetch_add (1, std::memory_order_relaxed);
                const int N = juce::jmax (1, lp.shape.sides);
                hitVertex[(size_t) h.lane].store ((int) geo::mod (h.g, N), std::memory_order_relaxed);
            }

            ring[0][(size_t) writePos] = dryL;
            ring[1][(size_t) writePos] = dryR;

            float x[2] = { dryL, dryR };
            for (int li = 0; li < kLanes; ++li)
            {
                auto& ls = lanes[(size_t) li];
                const auto& lp = p.lane[(size_t) li];
                const float e = ls.tick (atk);
                if (ls.idle) continue;
                const float w = e * amtEff[li] * ls.vel;
                switch (lp.fx)
                {
                    case FxPop:
                    {
                        // cutoff dyker från Ton ner till en åttondel: "pjoo"
                        const float fc = juce::jlimit (30.0f, 0.45f * (float) sr, fTone[li] * std::pow (0.125f, 1.0f - e));
                        const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
                        const float k = 1.0f / q[li];
                        const float wet = juce::jmin (1.0f, w * 2.5f);
                        const float comp = 1.0f / (1.0f + 0.06f * q[li]);
                        for (int c = 0; c < 2; ++c) { float hp; const float lpOut = ls.svf[(size_t) c].run (x[c], g, k, hp) * comp; x[c] += (lpOut - x[c]) * wet; }
                        break;
                    }
                    case FxSkar:
                    {
                        const float fc = juce::jlimit (20.0f, 0.45f * (float) sr, 20.0f + (fTone[li] - 20.0f) * e);
                        const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
                        const float k = 1.0f / q[li];
                        const float wet = juce::jmin (1.0f, w * 2.0f);
                        for (int c = 0; c < 2; ++c) { float hp; ls.svf[(size_t) c].run (x[c], g, k, hp); x[c] += (hp - x[c]) * wet; }
                        break;
                    }
                    case FxStutt:
                    case FxBak:
                    {
                        const int Ls = ls.sliceLen;
                        if (Ls < 16) break;
                        const int p0 = ls.playPos;
                        const float fade = (float) juce::jmin (48, Ls / 4);
                        const float win = juce::jmin (1.0f, juce::jmin ((float) p0 + 1.0f, (float) (Ls - p0)) / fade);
                        const int rel = lp.fx == FxBak ? (Ls - 1 - p0) : p0; // baklänges läser bakifrån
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
                        const float s0 = readRing (0, ls.tapePos), s1 = readRing (1, ls.tapePos);
                        x[0] += (s0 - x[0]) * w; x[1] += (s1 - x[1]) * w;
                        ls.tapePos += rate; if (ls.tapePos >= ringLen) ls.tapePos -= ringLen;
                        ++ls.tapeT;
                        break;
                    }
                    case FxFrys:
                    {
                        // två läshuvuden med triangelfönster, förskjutna ett halvt korn: kornet står kvar som en ton
                        const int G = ls.sliceLen;
                        if (G < 32) break;
                        const int pA = ls.playPos, pB = (ls.playPos + G / 2) % G;
                        const float wA = 1.0f - std::abs (2.0f * (float) pA / (float) G - 1.0f);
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
                            int r0 = ls.combPos - di; if (r0 < 0) r0 += combLen;
                            int r1 = r0 - 1; if (r1 < 0) r1 += combLen;
                            const float dl = buf[(size_t) r0] + (buf[(size_t) r1] - buf[(size_t) r0]) * fr;
                            const float y = std::tanh (x[c] * e + combFb[li] * dl);
                            buf[(size_t) ls.combPos] = y;
                            x[c] += (y * (1.0f - combFb[li] * 0.6f) - x[c]) * juce::jmin (1.0f, w * 1.4f);
                        }
                        if (++ls.combPos >= combLen) ls.combPos = 0;
                        break;
                    }
                    case FxTyst:
                    default:
                        x[0] *= 1.0f - w; x[1] *= 1.0f - w;
                        break;
                }
            }

            // mjuk säkerhetsmättning: resonans och kamfilter kan toppa högt
            for (auto& v : x) { const float a = std::abs (v); if (a > 0.8f) v = std::copysign (0.8f + 0.4f * std::tanh ((a - 0.8f) * 2.5f), v); }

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
            float yL = dryL + (x[0] - dryL) * wetMix;
            float yR = dryR + (x[1] - dryR) * wetMix;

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
        int64_t firedAt = INT64_MIN;

        void clear()
        {
            for (auto& s : svf) s.reset();
            for (auto& c : comb) std::fill (c.begin(), c.end(), 0.0f);
            combPos = 0; env = 0.0f; vel = 1.0f; stage = 0; holdLeft = 0; idle = true;
            sliceStart = sliceLen = playPos = 0; holdCount = 0.0f; held[0] = held[1] = 0.0f;
            tapePos = 0.0; tapeT = 0; tapeLen = 1; firedAt = INT64_MIN;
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
            oL = (at (0, i0) + (at (0, i0 + 1) - at (0, i0)) * fr) * fadeOut;
            oR = (at (1, i0) + (at (1, i0 + 1) - at (1, i0)) * fr) * fadeOut;
            gPos += rate; if (gPos >= ringLen) gPos -= ringLen;
        }
        else if (gestNote == midi::Frys)
        {
            const int G = gLen;
            const int pA = gT % G, pB = (gT + G / 2) % G;
            const float wA = 1.0f - std::abs (2.0f * (float) pA / (float) G - 1.0f), wB = 1.0f - wA;
            oL = at (0, gStart + pA) * wA + at (0, gStart + pB) * wB;
            oR = at (1, gStart + pA) * wA + at (1, gStart + pB) * wB;
        }
        else
        {
            const int G = gLen, pp = gT % G;
            const float fade = (float) juce::jmin (96, G / 4);
            const float win = juce::jmin (1.0f, juce::jmin ((float) pp + 1.0f, (float) (G - pp)) / fade);
            oL = at (0, gStart + G - 1 - pp) * win;
            oR = at (1, gStart + G - 1 - pp) * win;
        }
        ++gT;
    }

    inline float readRing (int c, double pos) const
    {
        const int i0 = (int) pos;
        const float fr = (float) (pos - i0);
        const int i1 = i0 + 1 >= ringLen ? 0 : i0 + 1;
        const auto& b = ring[(size_t) c];
        return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * fr;
    }

    void trigger (int li, const LanePatch& lp, float vel)
    {
        auto& ls = lanes[(size_t) li];
        const float stepLen = ls.stepSamples * lp.len;  // Längd = del av avståndet mellan hörnen
        ls.vel = vel;
        ls.stage = 1;
        ls.idle = false;
        const bool holdType = lp.fx == FxStutt || lp.fx == FxTyst || lp.fx == FxKrasch
                           || lp.fx == FxTejp || lp.fx == FxBak || lp.fx == FxFrys;
        if (holdType)
        {
            ls.holdLeft = (int) juce::jmax (8.0f, stepLen);
            ls.relCoef = (float) std::exp (-1.0 / (0.004 * sr));
        }
        else
        {
            ls.holdLeft = 0;
            ls.relCoef = (float) std::exp (-1.0 / juce::jmax (0.004 * sr, (double) stepLen * 0.45));
        }
        if (lp.fx == FxStutt || lp.fx == FxBak)
        {
            // Ton väljer bitens längd: 1/64 till 1/4 not, synkat till tempot
            const int idx = juce::jlimit (0, 4, (int) std::round (lp.tone * 4.0f));
            const double beats = 0.0625 * std::pow (2.0, idx);
            ls.sliceLen = juce::jlimit (16, ringLen / 2, (int) (beats * samplesPerBeat));
            ls.sliceStart = writePos - ls.sliceLen; if (ls.sliceStart < 0) ls.sliceStart += ringLen;
            ls.playPos = 0;
        }
        else if (lp.fx == FxFrys)
        {
            // Ton väljer kornets längd: 10 till 120 ms
            ls.sliceLen = juce::jlimit (32, ringLen / 2, (int) ((0.010 + 0.110 * lp.tone) * sr));
            ls.sliceStart = writePos - ls.sliceLen; if (ls.sliceStart < 0) ls.sliceStart += ringLen;
            ls.playPos = 0;
        }
        else if (lp.fx == FxTejp)
        {
            ls.tapePos = (double) writePos;
            ls.tapeT = 0;
            ls.tapeLen = ls.holdLeft;
        }
    }

    double sr = 44100.0, samplesPerBeat = 22050.0;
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

    // kick
    float kLp = 0.01f, kFastA = 0.1f, kFastR = 0.001f, kSlowA = 0.001f, kSlowR = 0.0001f;
    float kz1 = 0, kz2 = 0, kFast = 0, kSlow = 0, kickEnv = 0, sparGate = 1.0f;
    int64_t sinceKick = 1 << 30;
    std::array<float, 16> kickMap {};
    std::array<bool, 16> kickSeen {};
    int64_t lastKickBar = INT64_MIN;
};
} // namespace fr
