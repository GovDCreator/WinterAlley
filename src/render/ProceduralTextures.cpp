#include "render/ProceduralTextures.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {

using glm::vec3;

// ------------------------------------------------------------------ tileable noise helpers

std::uint32_t ihash(std::uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU;
    x ^= x >> 15; x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

float hash2(int x, int y, int seed)
{
    std::uint32_t h = ihash(static_cast<std::uint32_t>(x) * 374761393U +
                            static_cast<std::uint32_t>(y) * 668265263U +
                            static_cast<std::uint32_t>(seed) * 2246822519U);
    return static_cast<float>(h & 0xFFFFFFu) / 16777215.0f;
}

int wrapi(int v, int p)
{
    v %= p;
    return v < 0 ? v + p : v;
}

float smooth01(float t) { return t * t * (3.0f - 2.0f * t); }
float lerpf(float a, float b, float t) { return a + (b - a) * t; }

float smoothstepf(float e0, float e1, float x)
{
    float t = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// value noise that repeats every px / py lattice cells
float tnoise(float x, float y, int px, int py, int seed)
{
    const int x0 = static_cast<int>(std::floor(x));
    const int y0 = static_cast<int>(std::floor(y));
    const float fx = smooth01(x - static_cast<float>(x0));
    const float fy = smooth01(y - static_cast<float>(y0));

    const float a = hash2(wrapi(x0, px),     wrapi(y0, py),     seed);
    const float b = hash2(wrapi(x0 + 1, px), wrapi(y0, py),     seed);
    const float c = hash2(wrapi(x0, px),     wrapi(y0 + 1, py), seed);
    const float d = hash2(wrapi(x0 + 1, px), wrapi(y0 + 1, py), seed);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}

// u, v in [0,1); fx, fy = base lattice frequency (integers keep the result tileable)
float fbm(float u, float v, int fx, int fy, int octaves, int seed)
{
    float sum = 0.0f, amp = 0.5f, norm = 0.0f;
    for (int o = 0; o < octaves; ++o) {
        sum += amp * tnoise(u * static_cast<float>(fx), v * static_cast<float>(fy), fx, fy, seed + o * 13);
        norm += amp;
        amp *= 0.5f;
        fx *= 2;
        fy *= 2;
    }
    return sum / norm;
}

// ------------------------------------------------------------------ texture assembly

struct Field {
    int w, h;
    std::vector<float> height;
    std::vector<float> rough;
    std::vector<vec3>  color;      // sRGB-encoded values in 0..1

    Field(int w_, int h_)
        : w(w_), h(h_), height(static_cast<size_t>(w_) * h_), rough(static_cast<size_t>(w_) * h_), color(static_cast<size_t>(w_) * h_) {}

    size_t idx(int x, int y) const { return static_cast<size_t>(y) * w + x; }
};

std::uint8_t toByte(float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); }

ProceduralTextures::TexturePair finalize(const Field& f, float normalStrength)
{
    std::vector<std::uint8_t> albedo(static_cast<size_t>(f.w) * f.h * 4);
    std::vector<std::uint8_t> normal(static_cast<size_t>(f.w) * f.h * 4);

    for (int y = 0; y < f.h; ++y) {
        for (int x = 0; x < f.w; ++x) {
            const size_t i = f.idx(x, y);
            const vec3 c = f.color[i];
            albedo[i * 4 + 0] = toByte(c.r);
            albedo[i * 4 + 1] = toByte(c.g);
            albedo[i * 4 + 2] = toByte(c.b);
            albedo[i * 4 + 3] = 255;

            const float hl = f.height[f.idx(wrapi(x - 1, f.w), y)];
            const float hr = f.height[f.idx(wrapi(x + 1, f.w), y)];
            const float hu = f.height[f.idx(x, wrapi(y - 1, f.h))];
            const float hd = f.height[f.idx(x, wrapi(y + 1, f.h))];
            const float dx = (hr - hl) * 0.5f * normalStrength;
            const float dy = (hd - hu) * 0.5f * normalStrength;
            const vec3 n = glm::normalize(vec3(-dx, -dy, 1.0f));

            normal[i * 4 + 0] = toByte(n.x * 0.5f + 0.5f);
            normal[i * 4 + 1] = toByte(n.y * 0.5f + 0.5f);
            normal[i * 4 + 2] = toByte(n.z * 0.5f + 0.5f);
            normal[i * 4 + 3] = toByte(f.rough[i]);
        }
    }

    ProceduralTextures::TexturePair pair;
    pair.albedo = Texture(f.w, f.h, albedo, true);
    pair.normal = Texture(f.w, f.h, normal, false);
    return pair;
}

} // namespace

namespace ProceduralTextures {

// ------------------------------------------------------------------------------------------ brick
TexturePair brick()
{
    const int S = 512;
    const int cols = 4, rows = 12;
    Field f(S, S);

    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            const float u = (static_cast<float>(x) + 0.5f) / S;
            const float v = (static_cast<float>(y) + 0.5f) / S;

            const float rv = v * rows;
            const int row = static_cast<int>(std::floor(rv));
            const float yy = rv - static_cast<float>(row);
            const float xu = u * cols + ((row & 1) ? 0.5f : 0.0f);
            const int col = static_cast<int>(std::floor(xu));
            const float fx = xu - static_cast<float>(col);

            const float edgeX = std::min(fx, 1.0f - fx) * (static_cast<float>(S) / cols);
            const float edgeY = std::min(yy, 1.0f - yy) * (static_cast<float>(S) / rows);
            const float edge = std::min(edgeX, edgeY);
            const float mask = smoothstepf(2.0f, 4.5f, edge);       // 0 = mortar, 1 = brick face

            const int cw = wrapi(col, cols);
            const float bh  = hash2(cw, row, 7);
            const float bh2 = hash2(cw, row, 19);
            const float grain = fbm(u, v, 16, 16, 4, 3);
            const float soot  = fbm(u, v, 3, 3, 3, 41);

            vec3 brickCol = vec3(0.34f, 0.16f, 0.115f) * (0.65f + 0.7f * bh);
            brickCol *= 0.75f + 0.5f * grain;
            brickCol = glm::mix(brickCol, vec3(0.07f, 0.065f, 0.06f), std::clamp(soot * soot * 1.1f, 0.0f, 0.7f));

            const vec3 mortar = vec3(0.26f, 0.25f, 0.23f) * (0.7f + 0.5f * grain);

            const size_t i = f.idx(x, y);
            f.color[i]  = glm::mix(mortar, brickCol, mask);
            f.height[i] = mask * (0.55f + 0.35f * grain + 0.10f * bh2) + (1.0f - mask) * 0.08f;
            f.rough[i]  = 0.88f + 0.1f * grain;
        }
    }
    return finalize(f, 4.0f);
}

// ------------------------------------------------------------------------------------- cobblestone
TexturePair cobblestone()
{
    const int S = 512;
    const int N = 8;                    // stones per tile side
    Field f(S, S);

    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            const float u = (static_cast<float>(x) + 0.5f) / S;
            const float v = (static_cast<float>(y) + 0.5f) / S;
            const float px = u * N, py = v * N;
            const int cx = static_cast<int>(std::floor(px));
            const int cy = static_cast<int>(std::floor(py));

            float f1 = 1e9f, f2 = 1e9f;
            int id = 0;
            for (int j = -1; j <= 1; ++j) {
                for (int i = -1; i <= 1; ++i) {
                    const int gx = cx + i, gy = cy + j;
                    const int wx = wrapi(gx, N), wy = wrapi(gy, N);
                    const float fx = static_cast<float>(gx) + 0.15f + 0.7f * hash2(wx, wy, 11);
                    const float fy = static_cast<float>(gy) + 0.15f + 0.7f * hash2(wx, wy, 23);
                    const float d = std::hypot(px - fx, py - fy);
                    if (d < f1)      { f2 = f1; f1 = d; id = wy * N + wx; }
                    else if (d < f2) { f2 = d; }
                }
            }

            const float e = f2 - f1;                                   // distance to the stone edge (approx.)
            const float stone = smoothstepf(0.02f, 0.12f, e);
            const float grain = fbm(u, v, 24, 24, 3, 5);
            const float wet   = smoothstepf(0.35f, 0.65f, fbm(u, v, 3, 3, 3, 29));

            const float g = 0.17f + 0.17f * hash2(id, 0, 31);
            const float warm = hash2(id, 1, 37);
            vec3 stoneCol = vec3(g, g * 0.97f, g * 1.04f);
            if (warm > 0.8f) stoneCol = vec3(g * 1.15f, g * 0.95f, g * 0.80f);       // the odd brownish stone
            stoneCol *= 0.8f + 0.4f * grain;

            const vec3 grout = vec3(0.07f, 0.065f, 0.06f);
            vec3 col = glm::mix(grout, stoneCol, stone);
            col *= glm::mix(1.0f, 0.62f, wet);                          // wet stone is darker

            const size_t i = f.idx(x, y);
            f.color[i]  = col;
            f.height[i] = stone * (0.45f + 0.55f * smoothstepf(0.10f, 0.45f, e)) + 0.05f * grain;
            f.rough[i]  = glm::mix(0.15f, glm::mix(0.62f, 0.20f, wet), stone);   // puddly grout, glossy wet patches
        }
    }
    return finalize(f, 5.0f);
}

// --------------------------------------------------------------------------------------------- wood
TexturePair wood()
{
    const int S = 256;
    const int planks = 4;
    Field f(S, S);

    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            const float u = (static_cast<float>(x) + 0.5f) / S;
            const float v = (static_cast<float>(y) + 0.5f) / S;

            const int plank = static_cast<int>(std::floor(u * planks));
            const float fu = u * planks - static_cast<float>(plank);

            const float uu = u + static_cast<float>(plank) * 0.37f;
            const float g = fbm(uu - std::floor(uu), v, 20, 2, 4, 17);
            const float rings = 0.5f + 0.5f * std::sin(fu * 38.0f + g * 9.0f + static_cast<float>(plank) * 3.1f);
            const float tone = 0.45f * rings + 0.55f * g;

            vec3 col = glm::mix(vec3(0.17f, 0.095f, 0.05f), vec3(0.40f, 0.25f, 0.12f), tone);
            col *= 0.8f + 0.4f * hash2(plank, 0, 3);

            const float gap = smoothstepf(0.0f, 0.04f, std::min(fu, 1.0f - fu));
            col = glm::mix(vec3(0.03f, 0.02f, 0.015f), col, gap);

            const size_t i = f.idx(x, y);
            f.color[i]  = col;
            f.height[i] = gap * (0.55f + 0.30f * rings + 0.15f * g);
            f.rough[i]  = 0.78f;
        }
    }
    return finalize(f, 3.0f);
}

// ---------------------------------------------------------------------------------------- rust metal
TexturePair rustMetal()
{
    const int S = 256;
    Field f(S, S);

    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            const float u = (static_cast<float>(x) + 0.5f) / S;
            const float v = (static_cast<float>(y) + 0.5f) / S;

            const float n      = fbm(u, v, 4, 4, 5, 3);
            const float streak = fbm(u, v, 24, 2, 3, 4);          // long vertical drips
            const float fine   = fbm(u, v, 32, 32, 3, 8);
            const float rust   = smoothstepf(0.45f, 0.70f, n * 0.7f + streak * 0.5f);

            const vec3 paint(0.10f, 0.11f, 0.12f);
            const vec3 rustCol = glm::mix(vec3(0.30f, 0.13f, 0.05f), vec3(0.50f, 0.23f, 0.08f), fine);
            vec3 col = glm::mix(paint, rustCol, rust);
            col *= 0.8f + 0.4f * fine;

            const size_t i = f.idx(x, y);
            f.color[i]  = col;
            f.height[i] = 0.5f + 0.35f * fine + 0.25f * rust * n;
            f.rough[i]  = glm::mix(0.45f, 0.85f, rust);
        }
    }
    return finalize(f, 2.5f);
}

// ---------------------------------------------------------------------------------------------- snow
TexturePair snow()
{
    const int S = 128;
    Field f(S, S);

    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            const float u = (static_cast<float>(x) + 0.5f) / S;
            const float v = (static_cast<float>(y) + 0.5f) / S;
            const float n = fbm(u, v, 8, 8, 4, 61);

            const size_t i = f.idx(x, y);
            f.color[i]  = vec3(0.80f, 0.85f, 0.95f) * (0.88f + 0.12f * n);
            f.height[i] = n;
            f.rough[i]  = 0.82f;
        }
    }
    return finalize(f, 2.0f);
}

} // namespace ProceduralTextures
