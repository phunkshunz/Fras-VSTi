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
    geo::Shape shape;
    float amt = 0.8f, tone = 0.5f, len = 0.35f;
};

struct Patch
{
    std::array<LanePatch, kLanes> lane;
    double cycleBeats = 4.0;
    float svang = 0.0f, kaos = 0.0f, makro = 0.5f;
    bool linjar = false;
    float mix = 1.0f, outGain = 1.0f;
};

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
    std::atomic<double> bpmLive { 120.0 };

    void prepare (double sampleRate, int /*maxBlock*/)
    {
        sr = sampleRate;
        ringLen = (int) (sr * 4.0) + 8;
        for (auto& ch : ring) ch.assign ((size_t) ringLen, 0.0f);
        combLen = (int) (sr * 0.06) + 8;
        for (auto& l : lanes)
        {
            for (auto& c : l.comb) c.assign ((size_t) combLen, 0.0f);
            l = LaneState { l.comb };
        }
        writePos = 0;
        haveLast = false;
        mixSm = 1.0f; outSm = 1.0f;
        atk = 1.0f / (float) (0.0012 * sr);
        fastRel = (float) std::exp (-1.0 / (0.003 * sr));
    }

    void reset()
    {
        for (auto& ch : ring) std::fill (ch.begin(), ch.end(), 0.0f);
        for (auto& l : lanes)
        {
            for (auto& c : l.comb) std::fill (c.begin(), c.end(), 0.0f);
            l = LaneState { l.comb };
        }
        haveLast = false;
    }

    // ppq = position i kvartsnoter. Kallas med block av godtycklig storlek.
    void process (const Patch& p, double bpm, double ppqStart, float* L, float* R, int n)
    {
        if (n <= 0) return;
        samplesPerBeat = sr * 60.0 / juce::jmax (20.0, bpm);
        const double beatsPerSample = bpm / 60.0 / sr;
        const double cycleBeats = p.cycleBeats;
        const double cyc0 = ppqStart / cycleBeats;
        const double cyc1 = (ppqStart + n * beatsPerSample) / cycleBeats;
        cyclesLive.store (cyc0);
        bpmLive.store (bpm);

        // MAKRO: från lugnt till fullt fräs-kaos
        const float depthScale = 0.25f + 1.25f * p.makro;
        geo::Global gl;
        gl.svang = p.svang;
        gl.kaos = juce::jlimit (0.0f, 1.0f, p.kaos + juce::jmax (0.0f, p.makro - 0.6f) * 1.5f);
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
            const auto& lp = p.lane[li];
            auto& ls = lanes[li];
            const int N = juce::jlimit (1, kMaxSides, lp.shape.sides);
            ls.stepSamples = (float) (samplesPerCycle / N);
            if (! lp.on || jumped) continue;
            const double u0 = geo::laneU (cyc0, lp.shape) * N;
            const double u1 = geo::laneU (cyc1, lp.shape) * N;
            if (u1 <= u0) continue;
            for (int64_t g = (int64_t) std::floor (u0) - 1; g <= (int64_t) std::floor (u1) + 1 && nHits < kLanes * 8; ++g)
            {
                const double t = geo::hitPos (li, g, lp.shape, gl);
                if (t >= u0 && t < u1 && ! geo::skipped (li, g, gl))
                {
                    const int off = juce::jlimit (0, n - 1, (int) ((t - u0) / (u1 - u0) * n));
                    hits[nHits++] = { li, off, g, geo::velocity (li, g, N, gl) };
                }
            }
        }
        // sortera på tid, vid lika vinner lägst lane (LINJÄR)
        std::sort (hits, hits + nHits, [] (const Hit& a, const Hit& b) { return a.offset != b.offset ? a.offset < b.offset : a.lane < b.lane; });

        // blockvärden per lane
        float amtEff[kLanes], fTone[kLanes], q[kLanes], crushBits[kLanes], crushHold[kLanes], combFb[kLanes], combDelay[kLanes];
        for (int li = 0; li < kLanes; ++li)
        {
            const auto& lp = p.lane[li];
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
        int hi = 0;

        for (int i = 0; i < n; ++i)
        {
            // starta hugg som faller på detta sample
            while (hi < nHits && hits[hi].offset == i)
            {
                const auto& h = hits[hi++];
                if (p.linjar)
                {
                    // linjärt: ett hugg åt gången, inget annat får låta samtidigt
                    bool clash = false;
                    for (int j = 0; j < hi - 1; ++j) if (hits[j].offset == i) clash = true;
                    if (clash) continue;
                    for (int o = 0; o < kLanes; ++o) if (o != h.lane) lanes[o].choke();
                }
                trigger (h.lane, p.lane[h.lane], h.vel);
                hitCount[h.lane].fetch_add (1, std::memory_order_relaxed);
                const int N = juce::jmax (1, p.lane[h.lane].shape.sides);
                hitVertex[h.lane].store ((int) (((h.g % N) + N) % N), std::memory_order_relaxed);
            }

            const float dryL = L[i], dryR = R[i];
            ring[0][(size_t) writePos] = dryL;
            ring[1][(size_t) writePos] = dryR;

            float x[2] = { dryL, dryR };
            for (int li = 0; li < kLanes; ++li)
            {
                auto& ls = lanes[li];
                const auto& lp = p.lane[li];
                const float e = ls.tick (atk, fastRel);
                if (e <= 1.0e-5f && ls.idle) continue;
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
                        for (int c = 0; c < 2; ++c) { float hp; ls.svf[c].run (x[c], g, k, hp); x[c] += (hp - x[c]) * wet; }
                        break;
                    }
                    case FxStutt:
                    {
                        const int Ls = ls.sliceLen;
                        if (Ls < 16) break;
                        const int p0 = ls.playPos;
                        const float fade = (float) juce::jmin (48, Ls / 4);
                        const float win = juce::jmin (1.0f, juce::jmin ((float) p0 + 1.0f, (float) (Ls - p0)) / fade);
                        int idx = ls.sliceStart + p0; if (idx >= ringLen) idx -= ringLen;
                        for (int c = 0; c < 2; ++c) { const float s = ring[(size_t) c][(size_t) idx] * win; x[c] += (s - x[c]) * w; }
                        if (++ls.playPos >= Ls) ls.playPos = 0;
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
            L[i] = (dryL + (x[0] - dryL) * mixSm) * outSm;
            R[i] = (dryR + (x[1] - dryR) * mixSm) * outSm;
            if (++writePos >= ringLen) writePos = 0;
        }

        for (int li = 0; li < kLanes; ++li) envLive[li].store (lanes[li].env, std::memory_order_relaxed);
    }

private:
    struct LaneState
    {
        explicit LaneState (std::array<std::vector<float>, 2>& keep) { comb.swap (keep); }
        LaneState() = default;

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

        inline float tick (float atk, float /*fastRel*/)
        {
            switch (stage)
            {
                case 1: env += atk; if (env >= 1.0f) { env = 1.0f; stage = holdLeft > 0 ? 2 : 3; } break;
                case 2: if (--holdLeft <= 0) stage = 3; break;
                case 3: env *= relCoef; if (env < 1.0e-4f) { env = 0.0f; stage = 0; } break;
                default: break;
            }
            idle = (stage == 0 && env == 0.0f);
            return env;
        }
        void choke() { if (stage != 0) { stage = 3; relCoef = juce::jmin (relCoef, 0.993f); } }
    };

    void trigger (int li, const LanePatch& lp, float vel)
    {
        auto& ls = lanes[li];
        const float stepLen = ls.stepSamples * lp.len;  // Längd = del av avståndet mellan hörnen
        ls.vel = vel;
        ls.stage = 1;
        ls.idle = false;
        const bool holdType = lp.fx == FxStutt || lp.fx == FxTyst || lp.fx == FxKrasch;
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
        if (lp.fx == FxStutt)
        {
            // Ton väljer bitens längd: 1/64 till 1/4 not, synkat till tempot
            const int idx = juce::jlimit (0, 4, (int) std::round (lp.tone * 4.0f));
            const double beats = 0.0625 * std::pow (2.0, idx);
            ls.sliceLen = juce::jlimit (16, ringLen / 2, (int) (beats * samplesPerBeat));
            ls.sliceStart = writePos - ls.sliceLen; if (ls.sliceStart < 0) ls.sliceStart += ringLen;
            ls.playPos = 0;
        }
    }

private:
    double sr = 44100.0, samplesPerBeat = 22050.0;
    std::array<std::vector<float>, 2> ring;
    int ringLen = 0, writePos = 0, combLen = 0;
    std::array<LaneState, kLanes> lanes;
    bool haveLast = false; double lastCyc = 0.0;
    float mixSm = 1.0f, outSm = 1.0f, atk = 0.01f, fastRel = 0.99f;
};
} // namespace fr
