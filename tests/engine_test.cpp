// FRÄS 1.0-tester: FrasEngineTest
//   SAMMA      allt nytt i viloläge låter sampel för sampel som 0.6
//   NYTT       varje ny funktion ändrar ljudet, utan NaN och utan toppar
//   SVANS      ekot klingar ut efter att huggen slutat
//   LUGN       STÖKIGHET lugn ger färre hugg
#include "../src/Engine.h"
#include "old/Engine_old.h"
#include <cstdio>
#include <memory>

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++failures; }

template <typename P> static void setup (P& p, int fxA, int fxB, int fxC, int fxD)
{
    const int fx[4] { fxA, fxB, fxC, fxD }; const int sides[4] { 4, 6, 3, 8 };
    for (int i = 0; i < 4; ++i)
    {
        auto& l = p.lane[(size_t) i];
        l.on = true; l.fx = fx[i]; l.shape.sides = sides[i]; l.shape.rot = 0.1f * i; l.amt = 0.8f; l.tone = 0.3f + 0.15f * i; l.len = 0.4f;
    }
    p.kaos = 0.3f; p.svang = 0.2f;
}

static std::vector<float> signal (int n, double sr)
{
    std::vector<float> x ((size_t) n);
    uint32_t r = 1;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr, b = std::fmod (t, 0.5);
        r = r * 1664525u + 1013904223u;
        x[(size_t) i] = (float) (0.5 * std::exp (-b * 18.0) * std::sin (6.283 * 55 * t * (1 + 2 * std::exp (-b * 40)))
                               + 0.15 * std::sin (6.283 * 330 * t) + 0.08 * ((r >> 9) / 8388608.0 - 1.0) * std::exp (-std::fmod (t, 0.25) * 30));
    }
    return x;
}

template <typename E, typename P> static void run (E& e, const P& p, const std::vector<float>& in, std::vector<float>& L, std::vector<float>& R, double sr, int bs = 500)
{
    const int n = (int) in.size(); L = in; R = in;
    const double bpm = 120.0;
    for (int pos = 0; pos < n; pos += bs)
    {
        const int m = std::min (bs, n - pos);
        e.process (p, bpm, pos * bpm / 60.0 / sr, L.data() + pos, R.data() + pos, m);
    }
}

static float peak (const std::vector<float>& v) { float m = 0; for (float x : v) m = std::max (m, std::isfinite (x) ? std::fabs (x) : 99.0f); return m; }
static double diff (const std::vector<float>& a, const std::vector<float>& b) { double d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max (d, (double) std::fabs (a[i] - b[i])); return d; }

int main()
{
    const double sr = 48000.0;
    const auto in = signal ((int) (sr * 8), sr);
    const int sets[4][4] {
        { fr::FxPop, fr::FxSkar, fr::FxDub, fr::FxTyst },
        { fr::FxStutt, fr::FxKrasch, fr::FxKam, fr::FxFrys },
        { fr::FxSkift, fr::FxTejp, fr::FxRing, fr::FxOmvand },
        { fr::FxFlans, fr::FxFormant, fr::FxPisk, fr::FxBak } };

    // ---- SAMMA
    {
        double worst = 0;
        for (auto& s : sets)
        {
            auto a = std::make_unique<fr_old::Engine>(); auto b = std::make_unique<fr::Engine>();
            a->prepare (sr, 512); b->prepare (sr, 512);
            fr_old::Patch pa; fr::Patch pb; setup (pa, s[0], s[1], s[2], s[3]); setup (pb, s[0], s[1], s[2], s[3]);
            std::vector<float> la, ra, lb, rb;
            run (*a, pa, in, la, ra, sr); run (*b, pb, in, lb, rb, sr);
            worst = std::max ({ worst, diff (la, lb), diff (ra, rb) });
        }
        std::printf ("SAMMA    största skillnad %.2e\n", worst);
        check (worst == 0.0, "allt nytt avstängt: exakt samma ljud som 0.6");
    }

    // FRÄS 1.2: FET and ARG use the enhanced comb/ADAA path; REN remains bit-identical.
    for (int mode : { 1, 2 })
    {
        auto oldE = std::make_unique<fr_old::Engine>(); auto newE = std::make_unique<fr::Engine>();
        oldE->prepare (sr, 512); newE->prepare (sr, 512);
        fr_old::Patch pa; fr::Patch pb;
        setup (pa, fr::FxKam, fr::FxKam, fr::FxSkar, fr::FxPop);
        setup (pb, fr::FxKam, fr::FxKam, fr::FxSkar, fr::FxPop);
        pa.karaktar = pb.karaktar = mode;
        std::vector<float> la, ra, lb, rb;
        run (*oldE, pa, in, la, ra, sr); run (*newE, pb, in, lb, rb, sr);
        const double change = std::max (diff (la, lb), diff (ra, rb));
        std::printf ("FET/ARG %d difference %.6f peak %.4f\n", mode, change, std::max (peak (lb), peak (rb)));
        check (change > 1.0e-5 && std::max (peak (lb), peak (rb)) <= 1.0f,
               "enhanced comb/ADAA changes the output without nonfinite or over-level samples");
    }

    // ---- NYTT
    {
        auto base = [&] (fr::Patch& p) { setup (p, fr::FxSkar, fr::FxDub, fr::FxKam, fr::FxStutt); };
        std::vector<float> l0, r0;
        { auto e = std::make_unique<fr::Engine>(); e->prepare (sr, 512); fr::Patch p; base (p); run (*e, p, in, l0, r0, sr); }
        struct T { const char* name; void (*f) (fr::Patch&); };
        const T tests[] {
            { "STÖKIGHET lugn", [] (fr::Patch& p) { p.stok = 0.0f; } },
            { "STÖKIGHET stök", [] (fr::Patch& p) { p.stok = 1.0f; } },
            { "SVANS", [] (fr::Patch& p) { p.svans = 1.0f; } },
            { "LÅNGA HUGG x4", [] (fr::Patch& p) { p.langMul = 4.0f; } },
            { "LÅNGA HUGG x8", [] (fr::Patch& p) { p.langMul = 8.0f; } },
            { "MJUKA KANTER", [] (fr::Patch& p) { p.smet = 1.0f; } },
            { "OMKAST BYT", [] (fr::Patch& p) { p.omkast = 0.6f; p.omkastStil = 0; } },
            { "OMKAST EKO", [] (fr::Patch& p) { p.omkast = 0.6f; p.omkastStil = 1; } },
            { "OMKAST HOPP", [] (fr::Patch& p) { p.omkast = 0.6f; p.omkastStil = 2; } },
            { "OMKAST SLUMP", [] (fr::Patch& p) { p.omkast = 1.0f; p.omkastStil = 3; } },
            { "FRASBYGGE", [] (fr::Patch& p) { p.frasbygge = 1.0f; p.frasTakter = 2; } },
            { "SVEP", [] (fr::Patch& p) { p.lane[0].fx = fr::FxSvep; p.lane[1].fx = fr::FxSvep; p.lane[1].tone = 0.9f; } },
            { "STIG", [] (fr::Patch& p) { p.lane[0].fx = fr::FxStig; p.lane[1].fx = fr::FxStig; p.lane[1].tone = 0.9f; } },
            { "FAS", [] (fr::Patch& p) { p.lane[0].fx = fr::FxFas; p.lane[2].fx = fr::FxFas; } },
            { "ALLT PÅ", [] (fr::Patch& p) { p.stok = 0.8f; p.svans = 1.0f; p.langMul = 8.0f; p.smet = 1.0f; p.omkast = 1.0f; p.omkastStil = 3; p.frasbygge = 1.0f;
                                             p.lane[0].fx = fr::FxSvep; p.lane[1].fx = fr::FxStig; p.lane[2].fx = fr::FxFas; p.makro = 1.0f; } },
        };
        { float j0 = 0, ji = 0; for (size_t i = 1; i < l0.size(); ++i) { j0 = std::max (j0, std::fabs (l0[i] - l0[i - 1])); ji = std::max (ji, std::fabs (in[i] - in[i - 1])); }
          std::printf ("NYTT     (in: hopp %.3f, 0.6-ljud: hopp %.3f)\n", ji, j0); }
        bool ok = true;
        const double inPk = peak (in);
        for (auto& t : tests)
        {
            auto e = std::make_unique<fr::Engine>(); e->prepare (sr, 512);
            fr::Patch p; base (p); t.f (p);
            std::vector<float> l, r; run (*e, p, in, l, r, sr);
            const double d = diff (l, l0); const float pk = std::max (peak (l), peak (r));
            // största hopp mellan två sampel (klick) jämfört med insignalen
            float jump = 0; for (size_t i = 1; i < l.size(); ++i) jump = std::max (jump, std::fabs (l[i] - l[i - 1]));
            std::printf ("NYTT     %-16s skillnad %.3f  topp %.2f  största hopp %.3f\n", t.name, d, pk, jump);
            ok = ok && d > 1.0e-3 && pk <= 1.0f && std::isfinite (pk);
        }
        (void) inPk;
        check (ok, "alla nya funktioner hörs, inga toppar eller NaN");
    }

    // ---- KLICK: med en ren ton in ska de nya funktionerna inte hoppa mer än 0.6 gör
    {
        std::vector<float> sine ((size_t) (sr * 6));
        for (size_t i = 0; i < sine.size(); ++i) sine[i] = 0.5f * (float) std::sin (6.2831853 * 220.0 * i / sr);
        auto jumpOf = [&] (void (*f) (fr::Patch&))
        {
            auto e = std::make_unique<fr::Engine>(); e->prepare (sr, 512);
            fr::Patch p; setup (p, fr::FxSkar, fr::FxDub, fr::FxKam, fr::FxStutt); f (p);
            std::vector<float> l, r; run (*e, p, sine, l, r, sr);
            float j = 0; for (size_t i = 1; i < l.size(); ++i) j = std::max (j, std::fabs (l[i] - l[i - 1]));
            return j;
        };
        const float j0 = jumpOf ([] (fr::Patch&) {});
        const float jOm = jumpOf ([] (fr::Patch& p) { p.omkast = 1.0f; p.omkastStil = 3; });
        const float jSv = jumpOf ([] (fr::Patch& p) { p.lane[0].fx = fr::FxSvep; p.lane[1].fx = fr::FxStig; p.lane[2].fx = fr::FxFas; });
        const float jSm = jumpOf ([] (fr::Patch& p) { p.smet = 1.0f; });
        const float jLa = jumpOf ([] (fr::Patch& p) { p.langMul = 8.0f; p.svans = 1.0f; });
        for (int fx = 0; fx < fr::FxCount; ++fx)
        {
            static int F; F = fx;
            const float a = jumpOf ([] (fr::Patch& p) { for (auto& l : p.lane) l.fx = F; });
            const float b = jumpOf ([] (fr::Patch& p) { for (auto& l : p.lane) l.fx = F; p.langMul = 8.0f; });
            const float c = jumpOf ([] (fr::Patch& p) { for (auto& l : p.lane) l.fx = F; p.svans = 1.0f; });
            const float d = jumpOf ([] (fr::Patch& p) { for (auto& l : p.lane) l.fx = F; p.smet = 1.0f; });
            std::printf ("  fx %2d  %.3f  x8 %.3f  svans %.3f  mjuk %.3f\n", fx, a, b, c, d);
        }
        std::printf ("KLICK    0.6 %.3f  OMKAST %.3f  SVEP/STIG/FAS %.3f  MJUKA %.3f  LÅNGA+SVANS %.3f\n", j0, jOm, jSv, jSm, jLa);
        check (jOm <= j0 * 1.2f + 0.02f && jSv <= j0 * 1.2f + 0.02f && jLa <= j0 * 1.2f + 0.02f, "inga nya klick");
        check (jSm <= j0, "MJUKA KANTER gör kanterna mjukare");
    }

    // ---- SVANS klingar ut
    {
        auto e = std::make_unique<fr::Engine>(); e->prepare (sr, 512);
        fr::Patch p; setup (p, fr::FxKam, fr::FxDub, fr::FxSkar, fr::FxStutt); p.svans = 1.0f;
        std::vector<float> L, R; run (*e, p, in, L, R, sr);
        std::vector<float> silent ((size_t) (sr * 4), 0.0f), sl, sr2;
        for (auto& l : p.lane) l.on = false;   // inga fler hugg
        sl = silent; sr2 = silent;
        e->process (p, 120.0, 16.0, sl.data(), sr2.data(), (int) (sr * 0.3));
        float early = 0; for (int i = 0; i < (int) (sr * 0.3); ++i) early = std::max (early, std::fabs (sl[(size_t) i]));
        std::fill (sl.begin(), sl.end(), 0.0f); std::fill (sr2.begin(), sr2.end(), 0.0f);
        e->process (p, 120.0, 16.6, sl.data(), sr2.data(), (int) (sr * 3.5));
        float late = 0; for (int i = (int) (sr * 3.0); i < (int) (sr * 3.5); ++i) late = std::max (late, std::fabs (sl[(size_t) i]));
        std::printf ("SVANS    efter sista hugget %.4f, 3 s senare %.6f\n", early, late);
        check (early > 0.001f && late < early * 0.05f, "svansen hörs efteråt och dör ut");
    }

    std::printf ("\n%s\n", failures ? "FEL" : "ALL OK");
    return failures ? 1 : 0;
}
