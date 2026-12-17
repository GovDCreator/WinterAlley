#include "hud/Hud.h"

#include "render/Shader.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

#include "hud/Font.inc"

Hud::Hud()
{
    shader_ = std::make_unique<Shader>("hud.vert", "hud.frag");

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    glBindVertexArray(0);
}

Hud::~Hud()
{
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
}

void Hud::rect(float x, float y, float w, float h, const glm::vec4& c)
{
    const float v[6][2] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y}, {x + w, y + h}, {x, y + h}};
    for (const auto& p : v) {
        data_.push_back(p[0]);
        data_.push_back(p[1]);
        data_.push_back(c.r);
        data_.push_back(c.g);
        data_.push_back(c.b);
        data_.push_back(c.a);
    }
}

void Hud::line(const glm::vec2& a, const glm::vec2& b, float thickness, const glm::vec4& c)
{
    const glm::vec2 d = b - a;
    const float len = glm::length(d);
    if (len < 1e-4f) return;
    const glm::vec2 n = glm::vec2(-d.y, d.x) / len * (thickness * 0.5f);
    const glm::vec2 p[4] = {a - n, a + n, b + n, b - n};
    const int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i : idx) {
        data_.push_back(p[i].x);
        data_.push_back(p[i].y);
        data_.push_back(c.r);
        data_.push_back(c.g);
        data_.push_back(c.b);
        data_.push_back(c.a);
    }
}

float Hud::textWidth(const std::string& s, float scale) const
{
    return s.empty() ? 0.0f : (static_cast<float>(s.size()) * 6.0f - 1.0f) * scale;
}

void Hud::text(float x, float y, float scale, const std::string& s, const glm::vec4& color)
{
    float penX = x;
    for (char raw : s) {
        const char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
        const char* found = std::strchr(kFontChars, ch);
        const size_t index = (found && ch != '\0') ? static_cast<size_t>(found - kFontChars) : std::strchr(kFontChars, ' ') - kFontChars;
        for (int row = 0; row < 7; ++row) {
            const unsigned bits = kFontRows[index][row];
            int col = 0;
            while (col < 5) {                                          // merge horizontal runs into one rectangle
                if (bits & (1u << (4 - col))) {
                    int end = col;
                    while (end + 1 < 5 && (bits & (1u << (4 - (end + 1))))) ++end;
                    rect(penX + static_cast<float>(col) * scale, y + static_cast<float>(6 - row) * scale,
                         static_cast<float>(end - col + 1) * scale, scale, color);
                    col = end + 1;
                } else {
                    ++col;
                }
            }
        }
        penX += 6.0f * scale;
    }
}

void Hud::textShadowed(float x, float y, float scale, const std::string& s, const glm::vec4& color)
{
    text(x + scale, y - scale, scale, s, glm::vec4(0.0f, 0.0f, 0.0f, color.a * 0.75f));
    text(x, y, scale, s, color);
}

void Hud::textCentered(float cx, float y, float scale, const std::string& s, const glm::vec4& color)
{
    textShadowed(cx - textWidth(s, scale) * 0.5f, y, scale, s, color);
}

void Hud::flush(int width, int height)
{
    if (data_.empty()) return;

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    shader_->use();
    shader_->setVec2("uScreen", glm::vec2(static_cast<float>(width), static_cast<float>(height)));

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data_.size() * sizeof(float)), data_.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(data_.size() / 6));
    glBindVertexArray(0);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    data_.clear();
}

void Hud::draw(int width, int height, const HudState& s)
{
    data_.clear();
    const float W = static_cast<float>(width), H = static_cast<float>(height);
    const float scale = H / 900.0f;
    const float cx = W * 0.5f;
    const float cy = H * 0.5f;

    const glm::vec4 white(0.95f, 0.95f, 0.90f, 0.95f);
    const glm::vec4 shadow(0.0f, 0.0f, 0.0f, 0.55f);

    // ---- damage flash and low-health warning edges
    if (s.damageFlash > 0.01f)
        rect(0.0f, 0.0f, W, H, glm::vec4(0.55f, 0.02f, 0.02f, 0.38f * s.damageFlash));
    if (s.health < 0.3f && s.health > 0.0f) {
        const float pulse = 0.5f + 0.5f * std::sin(s.time * 6.0f);
        const float a = (0.3f - s.health) / 0.3f * (0.12f + 0.16f * pulse);
        const float t = 46.0f * scale;
        const glm::vec4 red(0.6f, 0.02f, 0.02f, a);
        rect(0.0f, 0.0f, W, t, red);
        rect(0.0f, H - t, W, t, red);
        rect(0.0f, t, t, H - 2 * t, red);
        rect(W - t, t, t, H - 2 * t, red);
    }

    // ---- crosshair: four arms that open up with movement and recoil, fading out when aiming down the sights
    const float armAlpha = 1.0f - std::clamp(s.aim * 1.4f, 0.0f, 1.0f);
    if (armAlpha > 0.02f) {
        const float gap = (5.0f + s.spreadPixels) * scale;
        const float len = 10.0f * scale;
        const float th = 2.0f * scale;
        const float o = 1.0f * scale;

        auto arms = [&](float grow, const glm::vec4& col) {
            rect(cx - gap - len - grow, cy - th * 0.5f - grow, len + 2 * grow, th + 2 * grow, col);
            rect(cx + gap - grow,       cy - th * 0.5f - grow, len + 2 * grow, th + 2 * grow, col);
            rect(cx - th * 0.5f - grow, cy + gap - grow,       th + 2 * grow, len + 2 * grow, col);
            rect(cx - th * 0.5f - grow, cy - gap - len - grow, th + 2 * grow, len + 2 * grow, col);
        };
        arms(o, glm::vec4(shadow.r, shadow.g, shadow.b, shadow.a * armAlpha));
        arms(0.0f, glm::vec4(white.r, white.g, white.b, white.a * armAlpha));
    }
    const float dot = 3.0f * scale;
    rect(cx - dot * 0.5f - scale, cy - dot * 0.5f - scale, dot + 2 * scale, dot + 2 * scale, shadow);
    rect(cx - dot * 0.5f, cy - dot * 0.5f, dot, dot, white);

    // ---- hit marker: a small X when a bullet hits an enemy
    if (s.hitMarker > 0.02f) {
        const float a = s.hitMarker;
        const float in = 7.0f * scale, out = 15.0f * scale, th = 2.5f * scale;
        const glm::vec4 col(1.0f, 0.35f, 0.25f, a);
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sy = -1; sy <= 1; sy += 2)
                line(glm::vec2(cx + sx * in, cy + sy * in), glm::vec2(cx + sx * out, cy + sy * out), th, col);
    }

    // ---- reload bar and prompt under the crosshair
    if (s.reloading) {
        const float w = 110.0f * scale, h = 5.0f * scale;
        const float x = cx - w * 0.5f, y = cy - 72.0f * scale;
        rect(x - scale, y - scale, w + 2 * scale, h + 2 * scale, shadow);
        rect(x, y, w * std::clamp(s.reloadProgress, 0.0f, 1.0f), h, white);
        textCentered(cx, y - 24.0f * scale, 2.5f * scale, "RELOADING", white);
    } else if (!s.prompt.empty()) {
        const float pulse = 0.65f + 0.35f * std::sin(s.time * 7.0f);
        textCentered(cx, cy - 96.0f * scale, 3.0f * scale, s.prompt, glm::vec4(1.0f, 0.82f, 0.45f, pulse));
    }

    // ---- objective (top centre) and pick-up message
    if (!s.objective.empty())
        textCentered(cx, H - 56.0f * scale, 3.0f * scale, s.objective, glm::vec4(0.95f, 0.90f, 0.78f, 0.95f));
    if (s.toastAlpha > 0.02f && !s.toast.empty())
        textCentered(cx, H - 100.0f * scale, 2.6f * scale, s.toast, glm::vec4(0.55f, 1.0f, 0.65f, s.toastAlpha));

    // ---- marker over the man we are chasing
    if (s.showMarker) {
        const float margin = 60.0f * scale;
        const float mx = std::clamp((s.markerNdc.x * 0.5f + 0.5f) * W, margin, W - margin);
        const float my = std::clamp((s.markerNdc.y * 0.5f + 0.5f) * H, margin, H - margin);
        const float r = 11.0f * scale;
        const glm::vec4 col(1.0f, 0.78f, 0.35f, 0.9f);
        const glm::vec2 p[4] = {{mx, my + r}, {mx + r, my}, {mx, my - r}, {mx - r, my}};
        for (int i = 0; i < 4; ++i) line(p[i], p[(i + 1) % 4], 2.5f * scale, col);
        const std::string d = std::to_string(static_cast<int>(s.markerDistance + 0.5f)) + "M";
        textCentered(mx, my - r - 24.0f * scale, 2.2f * scale, d, col);
    }

    // ---- health bar (bottom left)
    {
        const float x = 36.0f * scale, y = 34.0f * scale;
        const float w = 270.0f * scale, h = 22.0f * scale, b = 2.0f * scale;
        textShadowed(x, y + h + 10.0f * scale, 2.6f * scale, "HEALTH", white);

        rect(x - b, y - b, w + 2 * b, h + 2 * b, glm::vec4(0.0f, 0.0f, 0.0f, 0.75f));       // border
        rect(x, y, w, h, glm::vec4(0.12f, 0.03f, 0.03f, 0.85f));                           // empty part
        const float fill = std::clamp(s.health, 0.0f, 1.0f);
        const float pulse = (s.health < 0.3f) ? 0.75f + 0.25f * std::sin(s.time * 8.0f) : 1.0f;
        if (fill > 0.0f) {
            rect(x, y, w * fill, h, glm::vec4(0.72f * pulse, 0.10f * pulse, 0.08f * pulse, 0.95f));
            rect(x, y + h * 0.55f, w * fill, h * 0.45f, glm::vec4(1.0f, 0.35f, 0.25f, 0.30f));   // sheen
        }
        for (int i = 1; i < 4; ++i)                                                        // quarter ticks
            rect(x + w * static_cast<float>(i) * 0.25f - scale * 0.5f, y, scale, h, glm::vec4(0.0f, 0.0f, 0.0f, 0.55f));
        textShadowed(x + w + 14.0f * scale, y + 3.0f * scale, 2.6f * scale,
                     std::to_string(static_cast<int>(fill * 100.0f + 0.5f)), white);
    }

    // ---- ammunition: one brass round per chamber, spare rounds as a number
    {
        const float pw = 9.0f * scale, ph = 22.0f * scale, step = 15.0f * scale;
        const float x0 = W - 36.0f * scale - step * static_cast<float>(s.maxAmmo);
        const float y0 = 34.0f * scale;
        for (int i = 0; i < s.maxAmmo; ++i) {
            const float x = x0 + step * static_cast<float>(i);
            rect(x - scale, y0 - scale, pw + 2 * scale, ph + 2 * scale, shadow);
            if (i < s.ammo) {
                rect(x, y0, pw, ph * 0.62f, glm::vec4(0.85f, 0.62f, 0.22f, 0.95f));
                rect(x + scale, y0 + ph * 0.62f, pw - 2 * scale, ph * 0.38f, glm::vec4(0.55f, 0.55f, 0.58f, 0.95f));
            } else {
                rect(x, y0, pw, ph, glm::vec4(0.25f, 0.25f, 0.25f, 0.45f));
            }
        }
        const std::string res = "SPARE " + std::to_string(s.reserve);
        const glm::vec4 resCol = (s.reserve == 0) ? glm::vec4(1.0f, 0.4f, 0.3f, 0.95f) : white;
        textShadowed(W - 36.0f * scale - textWidth(res, 2.6f * scale), y0 + ph + 12.0f * scale, 2.6f * scale, res, resCol);
    }

    // ---- big banner ("THE END", "YOU DIED")
    if (s.bannerAlpha > 0.01f && !s.bannerTitle.empty()) {
        rect(0.0f, cy - 130.0f * scale, W, 260.0f * scale, glm::vec4(0.0f, 0.0f, 0.0f, 0.55f * s.bannerAlpha));
        textCentered(cx, cy - 10.0f * scale, 14.0f * scale, s.bannerTitle,
                     glm::vec4(s.bannerColor.r, s.bannerColor.g, s.bannerColor.b, s.bannerAlpha));
        if (!s.bannerSub.empty())
            textCentered(cx, cy - 80.0f * scale, 3.0f * scale, s.bannerSub, glm::vec4(0.9f, 0.9f, 0.85f, s.bannerAlpha));
    }

    flush(width, height);
}
