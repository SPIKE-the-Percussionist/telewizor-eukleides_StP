// SPIKE 2026-12-21: the state each geometry pattern keeps in the shared scratch block (see the .ino).
// Kept in this header so the Arduino tool's own function declarations, which it puts at the top of the
// sketch, can already see these types.
#ifndef GEO_STATE_H
#define GEO_STATE_H
#include <stdint.h>

struct WireS { uint16_t a; uint8_t k, n; uint8_t sx[11], sy[11]; };
struct RippleS { uint8_t x[6], y[6]; uint16_t r[6]; };
struct HarmS { uint32_t p1, p2, p3, p4; uint16_t amp; uint8_t px, py, fresh; };
struct MoireS { uint32_t ph[4]; uint8_t ax, ay, bx, by, step, k, drawn; };
struct RibbonS { uint32_t t; uint8_t k, n, odd; uint8_t L[14][4]; };
struct PhaseS { uint8_t h[64]; uint8_t i, k, penX, penY, drawn; };
struct StringS { uint8_t n, last; };
struct TruchetS { uint8_t g[10]; uint8_t k; uint16_t acc; };
struct WhirlS { uint16_t rot; uint8_t k, f, drawn; };
struct PolarS { uint8_t h[64]; uint8_t i, k, drawn; uint16_t rot; };
struct EpiS { uint8_t r[4]; int8_t f[4]; uint16_t ph[4]; uint8_t n, head, lastF, drawn, turn; int8_t jx[5], jy[5]; uint8_t tx[44], ty[44]; };
struct RoseS { uint8_t n, d, c; int8_t px, py; };
struct CompassS { uint8_t k, i, j, hold, on, leg; uint16_t p; int16_t cx, cy, px, py, tx, ty; };
struct GoldS { uint16_t z; uint8_t out; uint8_t l[34][4]; };
struct MoebS { uint16_t a, u; uint8_t k; uint8_t p[24][4]; };
struct BreathS { uint16_t r1, r2; uint8_t k, e; int8_t d[2][16][2]; };
struct TessS { uint16_t a, b; uint8_t k; uint8_t p[16][2]; };
struct RidgeS { uint8_t x[4], inv[4], f[4]; int8_t was[16]; uint16_t ph[4]; uint8_t amp[16][4]; };
struct PackS { uint8_t n, full; uint16_t acc; uint8_t c[46][3]; };

#endif
