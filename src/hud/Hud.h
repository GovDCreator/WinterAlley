#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

class Shader;

struct HudState {
    // crosshair and weapon
    float spreadPixels = 0.0f;     // how far the crosshair arms are pushed outwards (movement, recent shots)
    float aim = 0.0f;              // 0 hip .. 1 aimed: the arms fade out, only the centre dot stays
    int   ammo = 6;                // rounds in the cylinder
    int   maxAmmo = 6;
    int   reserve = 0;             // spare rounds
    bool  reloading = false;
    float reloadProgress = 0.0f;
    float hitMarker = 0.0f;        // 1 right after a bullet hit an enemy, fades to 0

    // player
    float health = 1.0f;           // 0..1
    float damageFlash = 0.0f;      // 1 right after being hit, fades to 0
    float time = 0.0f;

    // messages
    std::string objective;         // top centre
    std::string prompt;            // under the crosshair, e.g. "PRESS R TO RELOAD"
    std::string toast;             // short pick-up message
    float toastAlpha = 0.0f;
    std::string bannerTitle;       // big centred text ("THE END", "YOU DIED")
    std::string bannerSub;
    float bannerAlpha = 0.0f;
    glm::vec3 bannerColor{0.95f, 0.92f, 0.85f};

    // marker over the man we are chasing
    bool showMarker = false;
    glm::vec2 markerNdc{0.0f};     // -1..1 on screen (already clamped to the screen edge when off screen)
    float markerDistance = 0.0f;
};

// 2D overlay drawn on top of the finished frame: crosshair, health bar, ammunition, objective text,
// chase marker and banners. Text uses a built-in 5x7 pixel font, so no font files are needed.
class Hud {
public:
    Hud();
    ~Hud();

    Hud(const Hud&) = delete;
    Hud& operator=(const Hud&) = delete;

    void draw(int width, int height, const HudState& state);

private:
    void rect(float x, float y, float w, float h, const glm::vec4& color);         // pixels, origin bottom-left
    void line(const glm::vec2& a, const glm::vec2& b, float thickness, const glm::vec4& color);
    void text(float x, float y, float scale, const std::string& s, const glm::vec4& color);
    void textShadowed(float x, float y, float scale, const std::string& s, const glm::vec4& color);
    void textCentered(float cx, float y, float scale, const std::string& s, const glm::vec4& color);
    float textWidth(const std::string& s, float scale) const;
    void flush(int width, int height);

    std::unique_ptr<Shader> shader_;
    GLuint vao_ = 0, vbo_ = 0;
    std::vector<float> data_;
};
