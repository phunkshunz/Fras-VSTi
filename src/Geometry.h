#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>

// FRÄS-geometri: delas av ljudmotorn och GUI:t, så att det du ser är exakt det du hör.
//
// Ett varv runt cirkeln = en cykel (1/2, 1, 2 eller 4 takter).
// En form med N hörn ger N hugg per varv. Vrid flyttar formen, Snurr får den att rotera med tiden.
// Varje hörn har ett globalt nummer g som räknar upp för evigt. Sväng och Kaos flyttar varje
// hörn lite, styrt av en hash på g. Därför blir det samma mönster varje gång du spelar från samma ställe.
namespace fr::geo
{
inline uint32_t hash (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU;
    x ^= x >> 15; x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

// 0..1, olika för varje lane, hörn och "kanal"
inline float rnd (int lane, int64_t g, uint32_t salt)
{
    const uint32_t h = hash ((uint32_t) (g * 2654435761LL) ^ hash ((uint32_t) lane * 0x9E3779B9U + salt));
    return (float) (h & 0xffffff) / (float) 0x1000000;
}

struct Shape
{
    int sides = 4;     // 1..16
    float rot = 0.0f;  // 0..1 av ett varv
    float spin = 0.0f; // -1..1: hela varv extra per 8 cykler
};

struct Global
{
    float svang = 0.0f; // 0..1
    float kaos = 0.0f;  // 0..1 (redan inklusive makro)
};

// Formens position: cykler sedan start, minus vridningen.
// Snurr är max 1/8 av huvudhastigheten, så u går alltid framåt.
inline double laneU (double cycles, const Shape& s)
{
    return cycles - (double) s.rot - cycles * (double) s.spin * 0.125;
}

// Var i u-led hörn g hugger (i enheter av hörn, dvs dela med N för cykler)
inline double hitPos (int lane, int64_t g, const Shape& s, const Global& gl)
{
    double off = 0.0;
    if (g & 1) off += gl.svang * 0.33;                                  // släpande udda hörn = sväng
    off += (rnd (lane, g, 11) - 0.5f) * gl.kaos * 0.7f;                  // kaos rubbar hörnet
    (void) s;
    return (double) g + off;
}

// Kaos kan hoppa över hugg
inline bool skipped (int lane, int64_t g, const Global& gl)
{
    return rnd (lane, g, 23) < gl.kaos * 0.3f;
}

// Hur hårt hugget är (0.55..1): accent på hörn 0, lite liv i resten
inline float velocity (int lane, int64_t g, int sides, const Global& gl)
{
    const int64_t k = ((g % sides) + sides) % sides;
    float v = (k == 0) ? 1.0f : 0.78f;
    v += (rnd (lane, g, 37) - 0.5f) * (0.15f + gl.kaos * 0.3f);
    return std::clamp (v, 0.55f, 1.0f);
}

// Vinkeln (0..1, medsols från ettan) där hörn k i cykel c syns på skärmen just nu
inline double vertexAngle (int lane, int64_t g, const Shape& s, const Global& gl, double cycles)
{
    const int n = std::max (1, s.sides);
    const double pos = hitPos (lane, g, s, gl) / n;        // i u-led
    // u = cycles - rot - spinpart  =>  vinkel = pos + rot + spinpart
    const double a = pos + (double) s.rot + cycles * (double) s.spin * 0.125;
    return a - std::floor (a);
}
} // namespace fr::geo
