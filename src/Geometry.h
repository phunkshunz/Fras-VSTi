#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>

// FRÄS-geometri: delas av ljudmotorn och GUI:t, så att det du ser är exakt det du hör.
//
// Ett varv runt cirkeln = en cykel (1/2, 1, 2 eller 4 takter).
// En form med N hörn ger N hugg per varv. Vrid flyttar formen, Snurr får den att rotera med tiden.
// Varje hörn har ett globalt nummer g som räknar upp för evigt. Sväng och Kaos flyttar varje
// hörn lite, styrt av en hash. Därför blir det samma mönster varje gång du spelar från samma ställe.
//
// DÉJÀ VU (efter Mutable Instruments Marbles): kaoset kan låsas i en loop på 1–16 varv.
// Déjà vu 100 % = loopen upprepas exakt. 0 % = nytt kaos varje varv. Mellan = ett hörn här och där byts ut.
//
// VILLKOR (efter Elektrons trig conditions): en form kan hugga bara vissa varv (1:2, 3:4 ...),
// bara när FYLL är på, eller bara när grannformen nyss huggit.
namespace fr::geo
{
inline uint32_t hash (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU;
    x ^= x >> 15; x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

// 0..1, olika för varje lane, nyckel och "kanal"
inline float rnd (int lane, int64_t key, uint32_t salt)
{
    const uint32_t h = hash ((uint32_t) (key * 2654435761LL) ^ hash ((uint32_t) lane * 0x9E3779B9U + salt));
    return (float) (h & 0xffffff) / (float) 0x1000000;
}

inline int64_t floorDiv (int64_t a, int64_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
inline int64_t mod (int64_t a, int64_t b) { const int64_t m = a % b; return m < 0 ? m + b : m; }

struct Shape
{
    int sides = 4;     // 1..16
    float rot = 0.0f;  // 0..1 av ett varv
    float spin = 0.0f; // -1..1: hela varv extra per 8 cykler
};

struct Global
{
    float svang = 0.0f;  // 0..1
    float kaos = 0.0f;   // 0..1 (redan inklusive makro och fyll)
    int loopLen = 0;     // 0 = av, annars antal varv som kaoset upprepas över
    float dejavu = 0.0f; // 0..1, hur mycket av loopen som hålls fast
};

// Villkor per form
enum Cond { CAlltid = 0, C12, C22, C14, C24, C34, C44, CFyll, CEjFyll, CGranne, CondCount };

// Formens position: cykler sedan start, minus vridningen.
// Snurr är max 1/8 av huvudhastigheten, så u går alltid framåt.
inline double laneU (double cycles, const Shape& s)
{
    return cycles - (double) s.rot - cycles * (double) s.spin * 0.125;
}

// Slumpnyckeln för hörn g. Med DÉJÀ VU återanvänds samma nyckel varje loop.
inline int64_t key (int lane, int64_t g, const Shape& s, const Global& gl)
{
    if (gl.loopLen <= 0 || gl.dejavu <= 0.0f) return g;
    const int n = std::max (1, s.sides);
    const int64_t cyc = floorDiv (g, n);
    const int64_t k = mod (g, n);
    const int64_t locked = mod (cyc, gl.loopLen) * n + k + 1000000007LL; // egen nyckelrymd
    // ska just det här hörnet hållas fast eller bytas ut?
    return rnd (lane, g, 99) < gl.dejavu ? locked : g;
}

// Var i u-led hörn g hugger (i enheter av hörn, dvs dela med N för cykler)
inline double hitPos (int lane, int64_t g, const Shape& s, const Global& gl)
{
    double off = 0.0;
    if (g & 1) off += gl.svang * 0.33;                                           // släpande udda hörn = sväng
    off += (rnd (lane, key (lane, g, s, gl), 11) - 0.5f) * gl.kaos * 0.7f;        // kaos rubbar hörnet
    return (double) g + off;
}

// Kaos kan hoppa över hugg
inline bool skipped (int lane, int64_t g, const Shape& s, const Global& gl)
{
    return rnd (lane, key (lane, g, s, gl), 23) < gl.kaos * 0.3f;
}

// Klarar hörn g formens villkor? (GRANNE avgörs i motorn och räknas som sant här)
inline bool condPass (int cond, int64_t g, const Shape& s, bool fyll)
{
    const int n = std::max (1, s.sides);
    const int64_t c = floorDiv (g, n); // formens eget varv
    switch (cond)
    {
        case C12: return mod (c, 2) == 0;
        case C22: return mod (c, 2) == 1;
        case C14: return mod (c, 4) == 0;
        case C24: return mod (c, 4) == 1;
        case C34: return mod (c, 4) == 2;
        case C44: return mod (c, 4) == 3;
        case CFyll: return fyll;
        case CEjFyll: return ! fyll;
        default: return true;
    }
}

// Hur hårt hugget är (0.55..1): accent på hörn 0, lite liv i resten
inline float velocity (int lane, int64_t g, const Shape& s, const Global& gl)
{
    const int n = std::max (1, s.sides);
    float v = (mod (g, n) == 0) ? 1.0f : 0.78f;
    v += (rnd (lane, key (lane, g, s, gl), 37) - 0.5f) * (0.15f + gl.kaos * 0.3f);
    return std::clamp (v, 0.55f, 1.0f);
}

// Vinkeln (0..1, medsols från ettan) där hörn g syns på skärmen just nu
inline double vertexAngle (int lane, int64_t g, const Shape& s, const Global& gl, double cycles)
{
    const int n = std::max (1, s.sides);
    const double pos = hitPos (lane, g, s, gl) / n;        // i u-led
    // u = cycles - rot - spinpart  =>  vinkel = pos + rot + spinpart
    const double a = pos + (double) s.rot + cycles * (double) s.spin * 0.125;
    return a - std::floor (a);
}
} // namespace fr::geo
