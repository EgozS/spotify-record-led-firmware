#include "celebrate.h"

#include <math.h>

#include "disc.h"  // DISC_SIZE

// Seconds, wrapped hourly so float precision stays good however long the board runs.
static inline float secs(uint32_t t_ms) { return (t_ms % 3600000u) / 1000.0f; }

static inline uint32_t hash(uint32_t x) {
    x = (x ^ (x >> 16)) * 0x45d9f3bu;
    x = (x ^ (x >> 16)) * 0x45d9f3bu;
    return x ^ (x >> 16);
}
// Repeatable pseudo-random number 0..1
static inline float rnd(uint32_t a, uint32_t b) { return (hash(a * 7919u + b) % 1000u) / 1000.0f; }

static inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

static void blend(uint8_t *out, int x, int y, float r, float g, float b, float a) {
    if (x < 0 || y < 0 || x >= DISC_SIZE || y >= DISC_SIZE || a <= 0) return;
    uint8_t *p = &out[(y * DISC_SIZE + x) * 3];
    p[0] = (uint8_t)(p[0] * (1 - a) + fminf(r, 255) * a);
    p[1] = (uint8_t)(p[1] * (1 - a) + fminf(g, 255) * a);
    p[2] = (uint8_t)(p[2] * (1 - a) + fminf(b, 255) * a);
}

const uint8_t *celebrate_color(uint32_t index) {
    static const uint8_t kColors[8][3] = {
        {255, 45, 60},  {255, 140, 20}, {255, 215, 30}, {50, 220, 80},
        {30, 200, 230}, {60, 110, 255}, {170, 80, 255}, {255, 70, 170},
    };
    return kColors[index % 8];
}

// ---------------------------------------------------------------- Birthday: balloons

#define NUM_BALLOONS 12

void celebrate_balloons(uint32_t t_ms, uint8_t *out) {
    const float t = secs(t_ms);
    for (int i = 0; i < NUM_BALLOONS; i++) {
        const float speed = 7 + rnd(i, 1) * 6;  // pixels per second
        const float travel = 90;
        const float d = t * speed + rnd(i, 2) * travel;
        const uint32_t cycle = (uint32_t)(d / travel);
        const float y = 72 - fmodf(d, travel);  // rises from below the panel to above it
        const uint32_t seed = i * 101 + cycle;  // new color and position on every trip
        const uint8_t *col = celebrate_color(hash(seed));
        const float x = 4 + (i * 27) % 57 + (rnd(seed, 3) - 0.5f) * 6 +
                        sinf(t * (1 + rnd(seed, 4)) + i) * (1.5f + 1.5f * rnd(seed, 5));  // side to side
        const float rx = 3.1f + rnd(seed, 6) * 0.7f, ry = rx * 1.25f;

        for (int k = 1; k <= 7; k++) {  // wiggling string
            blend(out, (int)lroundf(x + sinf(t * 4 + k * 0.9f + i) * 0.8f), (int)lroundf(y + ry + 1 + k), 190, 190, 190,
                  0.35f);
        }
        for (int py = (int)floorf(y - ry - 1); py <= y + ry + 1; py++) {
            for (int px = (int)floorf(x - rx - 1); px <= x + rx + 1; px++) {
                const float dx = px - x, dy = py - y;
                const float ex = dx / rx, ey = dy / ry;
                const float a = clamp01((1 - sqrtf(ex * ex + ey * ey)) * rx + 0.5f);
                if (a <= 0) continue;
                const float shade = 0.45f + 0.55f * clamp01(0.85f - (ex + ey) * 0.28f);
                float c[3] = {col[0] * shade, col[1] * shade, col[2] * shade};
                const float hx = dx + rx * 0.4f, hy = dy + ry * 0.45f;
                if (hx * hx + hy * hy < 1.2f)  // glossy highlight
                    for (float &v : c) v += (255 - v) * 0.7f;
                blend(out, px, py, c[0], c[1], c[2], a);
            }
        }
        blend(out, (int)lroundf(x), (int)lroundf(y + ry + 1), col[0], col[1], col[2], 0.8f);  // knot
    }
}

// ---------------------------------------------------------------- Birthday: butterflies

void celebrate_butterflies(uint32_t t_ms, uint8_t *out) {
    // 7x5 sprites, wings open -> half -> closed. U/L upper/lower wing, w wing spot, b body.
    static const char *kFrames[3][5] = {
        {"UU...UU", "UwU.UwU", ".UUbUU.", ".LLbLL.", ".L...L."},
        {".U...U.", ".UU.UU.", "..UbU..", "..LbL..", "..L.L.."},
        {"..U.U..", "..UbU..", "...b...", "..LbL..", "...b..."},
    };
    static const uint8_t kWing[3][2][3] = {
        {{255, 130, 20}, {255, 220, 60}},
        {{40, 170, 255}, {120, 240, 255}},
        {{240, 60, 220}, {255, 150, 200}},
    };
    static const int kFlap[4] = {0, 1, 2, 1};
    const float t = secs(t_ms);
    for (int i = 0; i < 3; i++) {
        const float x = 32 + 25 * sinf(t * (0.37f + 0.09f * i) + i * 2.1f) + 3 * sinf(t * 1.7f + i);
        const float y = 32 + 22 * sinf(t * (0.53f - 0.07f * i) + i * 4.0f) + 3 * sinf(t * 2.3f + i * 3);
        const int frame = kFlap[(int)(t * 11 + i) % 4];
        const int x0 = (int)lroundf(x) - 3, y0 = (int)lroundf(y) - 2;
        for (int r = 0; r < 5; r++) {
            for (int c = 0; c < 7; c++) {
                const char ch = kFrames[frame][r][c];
                if (ch == '.') continue;
                static const uint8_t kSpot[3] = {255, 255, 255}, kBody[3] = {230, 220, 200};
                const uint8_t *col = ch == 'U' ? kWing[i][0] : ch == 'L' ? kWing[i][1] : ch == 'w' ? kSpot : kBody;
                blend(out, x0 + c, y0 + r, col[0], col[1], col[2], 1);
            }
        }
    }
}

// ---------------------------------------------------------------- Anniversary: hearts

float celebrate_beat(uint32_t t_ms) {
    const float u = fmodf(secs(t_ms), 1.3f);
    return expf(-(u - 0.1f) * (u - 0.1f) / 0.004f) + 0.7f * expf(-(u - 0.38f) * (u - 0.38f) / 0.004f);
}

// Anti-aliased heart (3x3 samples per pixel) of "radius" s centered at cx, cy.
static void heart(uint8_t *out, float cx, float cy, float s, float r, float g, float b, float alpha) {
    for (int y = (int)floorf(cy - s - 1); y <= cy + s + 1; y++) {
        for (int x = (int)floorf(cx - s - 1); x <= cx + s + 1; x++) {
            int cover = 0;
            for (int sy = 0; sy < 3; sy++) {
                for (int sx = 0; sx < 3; sx++) {
                    const float u = (x + (sx - 1) / 3.0f - cx) / s * 1.2f;
                    const float v = -(y + (sy - 1) / 3.0f - cy) / s * 1.2f + 0.15f;
                    const float q = u * u + v * v - 1;
                    if (q * q * q - u * u * v * v * v <= 0) cover++;
                }
            }
            if (cover) blend(out, x, y, r, g, b, alpha * cover / 9.0f);
        }
    }
}

void celebrate_hearts(uint32_t t_ms, uint8_t *out) {
    static const uint8_t kPinks[3][3] = {{255, 30, 70}, {255, 80, 140}, {255, 130, 170}};
    const float t = secs(t_ms);
    for (int i = 0; i < 11; i++) {
        const float d = t * (5 + 5 * rnd(i, 11)) + rnd(i, 12) * 76;
        const uint32_t cycle = (uint32_t)(d / 76);
        const float y = 69 - fmodf(d, 76);
        const float s = 2.2f + 1.6f * rnd(i * 31 + cycle, 13);
        const uint8_t *c = kPinks[hash(i + cycle * 17) % 3];
        heart(out, 4 + (i * 29) % 57 + sinf(t * 1.4f + i) * 2, y, s, c[0], c[1], c[2], 0.7f);
    }
}

