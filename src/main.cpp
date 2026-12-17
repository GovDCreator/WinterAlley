// Winter Alley - chase a shadow through a foggy Victorian alley, shoot the henchmen hiding in it,
// and reach the road before he escapes in an early motorcar. The only light in the alley is a burning drum.
// C++17 / OpenGL 3.3 core.

#include "audio/Audio.h"
#include "core/Camera.h"
#include "core/WalkBob.h"
#include "core/Window.h"
#include "effects/Decals.h"
#include "effects/FireSystem.h"
#include "effects/FogSystem.h"
#include "effects/ImpactSystem.h"
#include "effects/SnowSystem.h"
#include "game/Game.h"
#include "hud/Hud.h"
#include "render/Light.h"
#include "render/Renderer.h"
#include "scene/Scene.h"
#include "weapon/Weapon.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <iostream>
#include <random>
#include <string>

namespace {

constexpr float kEyeHeight = 1.7f;
constexpr float kPlayerRadius = 0.30f;
constexpr float kWalkSpeed = 2.2f;
constexpr float kBaseFov = 62.0f;
constexpr float kAimFov = 46.0f;
constexpr float kBaseSensitivity = 0.10f;

float smooth01(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

void printControls()
{
    std::cout <<
        "\n=== Winter Alley ===\n"
        "  Follow the man in the top hat into the alley, shoot the henchmen hiding in it,\n"
        "  and reach the road before he escapes.\n\n"
        "  W A S D        walk            Mouse   look around\n"
        "  Shift          sprint          ESC     quit\n"
        "  Left click     fire the Colt revolver\n"
        "  Right button   aim down the sights (hold)\n"
        "  R              reload (spare rounds are taken from your pouch)\n"
        "  ENTER          restart after dying or at the end\n"
        "  F              toggle free-fly (debug)      H  head-bob      B  bloom      T  shadows\n"
        "  - / =          exposure down / up (hold)    [ / ]  fog density down / up (hold)\n"
        "  J / K          ambient light down / up (hold)\n\n";
}

} // namespace

int main()
{
    try {
        Window window(1600, 900, "Winter Alley - Victorian London");
        Renderer renderer(window.width(), window.height());
        window.onResize = [&](int w, int h) { renderer.resize(w, h); };

        Scene scene;
        FogSystem fog;
        SnowSystem snow(14000);
        FireSystem fire(scene.fireOrigin());
        ImpactSystem impacts;
        Decals decals;
        Audio audio;
        Game game(scene, impacts, decals, audio);
        Hud hud;
        Weapon weapon;
        Camera camera;
        FireFlicker flicker;
        WalkBob bob;
        std::mt19937 rng(2024);
        std::uniform_real_distribution<float> uni(0.0f, 1.0f);

        bool flyMode = false;
        glm::vec3 velocity(0.0f);

        float flashTimer = 10.0f;                 // muzzle-flash light
        glm::vec3 flashPos(0.0f);
        float hitMarker = 0.0f;                   // HUD: bullet hit an enemy
        float hurtKick = 0.0f;                    // view jolt when the player is hit (degrees)
        float hurtRoll = 0.0f;

        auto restart = [&]() {
            camera.position = Game::playerStart();
            camera.yaw = Game::playerStartYaw();
            camera.pitch = -2.0f;
            camera.eyeOffset = glm::vec3(0.0f);
            camera.roll = 0.0f;
            camera.pitchOffset = 0.0f;
            velocity = glm::vec3(0.0f);
            flyMode = false;
            weapon.reset();
            impacts.clear();
            decals.clear();
            game.reset();
            flashTimer = 10.0f;
            hitMarker = hurtKick = hurtRoll = 0.0f;
        };
        restart();
        audio.listener(camera.eye(), camera.viewFront());
        audio.startFire(scene.fireOrigin());
        float stepDistance = 0.0f;

        double lastTime = glfwGetTime();
        double titleTimer = 0.0;
        int frames = 0;

        printControls();

        while (!window.shouldClose()) {
            const double now = glfwGetTime();
            const float dt = std::min(0.05f, static_cast<float>(now - lastTime));
            lastTime = now;
            const float t = static_cast<float>(now);

            window.pollEvents();
            if (window.width() == 0 || window.height() == 0) continue;               // minimised

            const bool dead = game.playerDead();

            // ------------------------------------------------------------------ input
            if (window.isKeyDown(GLFW_KEY_ESCAPE)) window.close();
            if ((dead || (game.ended() && game.endTime() > 2.0f)) && window.wasKeyPressed(GLFW_KEY_ENTER)) restart();

            const float aimLevel = weapon.aim();
            camera.sensitivity = kBaseSensitivity * glm::mix(1.0f, 0.55f, aimLevel);
            camera.fov = glm::mix(kBaseFov, kAimFov, aimLevel);

            glm::vec2 mouse = window.consumeMouseDelta();
            const bool firePressed = window.wasMousePressed(GLFW_MOUSE_BUTTON_LEFT);
            const bool reloadPressed = window.wasKeyPressed(GLFW_KEY_R);
            if (dead) mouse = glm::vec2(0.0f);                                        // the camera lies on the ground
            camera.rotate(mouse.x, mouse.y);

            if (window.wasKeyPressed(GLFW_KEY_F)) {
                flyMode = !flyMode;
                if (!flyMode) camera.position.y = kEyeHeight;
            }
            if (window.wasKeyPressed(GLFW_KEY_B)) renderer.post.bloom = !renderer.post.bloom;
            if (window.wasKeyPressed(GLFW_KEY_T)) renderer.shadows = !renderer.shadows;
            if (window.wasKeyPressed(GLFW_KEY_H)) bob.enabled = !bob.enabled;

            if (window.isKeyDown(GLFW_KEY_J))
                renderer.ambientStrength = std::max(0.25f, renderer.ambientStrength * std::exp(-0.8f * dt));
            if (window.isKeyDown(GLFW_KEY_K))
                renderer.ambientStrength = std::min(3.0f, renderer.ambientStrength * std::exp(0.8f * dt));

            if (window.isKeyDown(GLFW_KEY_MINUS))
                renderer.post.exposure = std::max(0.2f, renderer.post.exposure * std::exp(-0.8f * dt));
            if (window.isKeyDown(GLFW_KEY_EQUAL))
                renderer.post.exposure = std::min(8.0f, renderer.post.exposure * std::exp(0.8f * dt));
            if (window.isKeyDown(GLFW_KEY_LEFT_BRACKET))
                fog.density = std::max(0.005f, fog.density * std::exp(-0.8f * dt));
            if (window.isKeyDown(GLFW_KEY_RIGHT_BRACKET))
                fog.density = std::min(0.30f, fog.density * std::exp(0.8f * dt));

            glm::vec3 forward = camera.front();
            const glm::vec3 right = camera.right();
            if (!flyMode) {
                forward.y = 0.0f;
                if (glm::length(forward) > 1e-4f) forward = glm::normalize(forward);
            }

            glm::vec3 move(0.0f);
            if (!dead) {
                if (window.isKeyDown(GLFW_KEY_W)) move += forward;
                if (window.isKeyDown(GLFW_KEY_S)) move -= forward;
                if (window.isKeyDown(GLFW_KEY_D)) move += right;
                if (window.isKeyDown(GLFW_KEY_A)) move -= right;
                if (flyMode) {
                    if (window.isKeyDown(GLFW_KEY_SPACE)) move += glm::vec3(0, 1, 0);
                    if (window.isKeyDown(GLFW_KEY_LEFT_CONTROL)) move -= glm::vec3(0, 1, 0);
                }
            }

            float speed = flyMode ? 6.0f : kWalkSpeed;
            if (window.isKeyDown(GLFW_KEY_LEFT_SHIFT)) speed *= flyMode ? 2.2f : 1.8f;
            speed *= glm::mix(1.0f, 0.6f, aimLevel);

            const glm::vec3 wanted = (glm::length(move) > 1e-4f) ? glm::normalize(move) * speed : glm::vec3(0.0f);
            velocity += (wanted - velocity) * (1.0f - std::exp(-9.0f * dt));

            const glm::vec3 before = camera.position;
            camera.position += velocity * dt;

            if (flyMode) {
                camera.position.y = std::max(0.3f, camera.position.y);
            } else {
                camera.position.y = kEyeHeight;
                camera.position = scene.collide(camera.position, kPlayerRadius);
            }

            float actualSpeed = 0.0f;
            if (!flyMode && dt > 1e-5f) {
                glm::vec3 d = camera.position - before;
                d.y = 0.0f;
                actualSpeed = glm::length(d) / dt;
            }
            bob.dampen = 1.0f - 0.7f * aimLevel;
            bob.update(dt, actualSpeed, t, !flyMode && !dead);

            // ------------------------------------------------------------------ weapon
            WeaponInput wi;
            wi.firePressed = firePressed && !dead;
            wi.aimHeld = window.isMouseDown(GLFW_MOUSE_BUTTON_RIGHT) && !dead;
            wi.reloadPressed = reloadPressed && !dead;
            wi.mouseDelta = mouse;
            wi.walkPhase = bob.phase();
            wi.walkIntensity = bob.intensity();
            const bool wasReloading = weapon.reloading();
            const WeaponEvents shot = weapon.update(dt, t, wi);
            if (!wasReloading && weapon.reloading()) audio.play("reload.wav");
            if (shot.dryFire) audio.play("click.wav");
            if (shot.fired) audio.play("gunshot.wav");
            if (!dead && !flyMode && actualSpeed > 0.2f) {
                stepDistance += actualSpeed * dt;
                if (stepDistance >= 0.85f) { audio.play("step.wav"); stepDistance = 0.0f; }
            } else stepDistance = 0.0f;

            // the bullet leaves along the view direction as it was BEFORE this shot's recoil is applied
            const glm::vec3 bulletOrigin = camera.eye();
            glm::vec3 bulletDir = camera.viewFront();
            if (shot.fired) {
                const float spread = weapon.spreadDegrees(actualSpeed);
                const float r = std::tan(glm::radians(spread)) * std::sqrt(uni(rng));
                const float a = 6.2831853f * uni(rng);
                bulletDir = glm::normalize(bulletDir + camera.viewRight() * (r * std::cos(a)) + camera.viewUp() * (r * std::sin(a)));
            }

            // hurt jolt and death camera
            hurtKick *= std::exp(-7.0f * dt);
            hurtRoll *= std::exp(-5.0f * dt);
            glm::vec3 eyeExtra(0.0f);
            float deadRoll = 0.0f;
            if (dead) {
                eyeExtra.y = -1.25f * smooth01(game.deadTime() / 1.1f);
                deadRoll = 1.3f * smooth01(game.deadTime() / 0.9f);
            }

            camera.eyeOffset = bob.offset(camera.right()) + eyeExtra;
            camera.roll = bob.rollRadians() + hurtRoll + deadRoll;
            camera.pitchOffset = bob.pitchOffsetDegrees() + weapon.cameraKickDegrees() + hurtKick;

            audio.listener(camera.eye(), camera.viewFront());
            const glm::mat4 view = camera.view();

            if (shot.fired) {
                const glm::vec3 muzzle = glm::vec3(glm::inverse(view) * weapon.localTransform() * glm::vec4(weapon.muzzleLocal(), 1.0f));
                impacts.muzzleFlash(muzzle, bulletDir);
                flashTimer = 0.0f;
                flashPos = muzzle + bulletDir * 0.2f;

                RayHit hit;
                const bool sceneHit = scene.raycast(bulletOrigin, bulletDir, 200.0f, hit);
                const ShotResult sr = game.playerShot(bulletOrigin, bulletDir, sceneHit ? hit.distance : 200.0f);
                if (sr.hitEnemy) {
                    impacts.impact(sr.position, -bulletDir, Surface::Wood);              // dust from the coat
                    hitMarker = sr.killed || sr.headshot ? 1.0f : 0.75f;
                } else if (sceneHit) {
                    impacts.impact(hit.position, hit.normal, hit.surface);
                    decals.add(hit.position, hit.normal);
                }
            }

            // ------------------------------------------------------------------ update
            scene.update(dt);
            fog.update(dt);
            snow.update(dt, t, camera.position, scene.barrelPosition());
            fire.update(dt, t);
            game.update(dt, t, camera.position, camera.eye(), weapon);
            impacts.update(dt);
            flashTimer += dt;
            hitMarker = std::max(0.0f, hitMarker - dt * 3.5f);

            if (game.consumeHurt()) {
                audio.play("hurt.wav");                                                     // someone hit us
                hurtKick = 3.2f;
                hurtRoll = (uni(rng) < 0.5f ? -1.0f : 1.0f) * 0.07f;
            }

            // ------------------------------------------------------------------ frame description
            const float fl = flicker.evaluate(t);

            FrameContext ctx;
            ctx.view = view;
            ctx.proj = camera.projection(window.aspect());
            ctx.camPos = camera.eye();
            ctx.time = t;
            ctx.flicker = fl;
            ctx.firePos = scene.barrelPosition() + glm::vec3(0.0f, 0.9f, 0.0f);

            // the barrel light is first - and the only permanent light in the alley
            PointLight barrel = scene.barrelLightBase();
            barrel.intensity *= fl;
            barrel.position += glm::vec3(0.04f * std::sin(t * 13.0f), 0.06f * std::sin(t * 17.0f + 1.0f), 0.04f * std::cos(t * 11.0f));
            ctx.lights.push_back(barrel);

            if (flashTimer < 0.15f) {                                                      // our own gunshot
                PointLight flash;
                flash.position = flashPos;
                flash.color = glm::vec3(1.0f, 0.78f, 0.45f);
                flash.intensity = 350.0f * std::exp(-flashTimer * 35.0f);
                flash.range = 30.0f;
                ctx.lights.push_back(flash);
            }
            game.appendLights(ctx.lights);                                                 // enemy flashes, car lamps, street lamps

            // ------------------------------------------------------------------ render
            renderer.beginFrame(ctx, fog);
            renderer.renderShadows(scene, game);
            renderer.renderSky();
            renderer.renderEnvironment(scene);
            renderer.renderCharacters(game, t);
            renderer.renderDecals(decals);
            renderer.renderSnow(snow);
            renderer.renderFire(fire);
            renderer.renderImpacts(impacts);
            if (!dead) renderer.renderViewmodel(weapon);
            renderer.endFrame();

            // ------------------------------------------------------------------ HUD
            HudState hs;
            hs.spreadPixels = weapon.spreadDegrees(actualSpeed) * 7.0f;
            hs.aim = weapon.aim();
            hs.ammo = weapon.ammo();
            hs.maxAmmo = Weapon::kMaxAmmo;
            hs.reserve = weapon.reserve();
            hs.reloading = weapon.reloading();
            hs.reloadProgress = weapon.reloadProgress();
            hs.hitMarker = hitMarker;
            hs.health = game.health();
            hs.damageFlash = game.damageFlash();
            hs.time = t;
            hs.objective = game.objective();
            hs.toast = game.toast();
            hs.toastAlpha = game.toastAlpha();

            if (!dead && !weapon.reloading() && weapon.ammo() == 0)
                hs.prompt = (weapon.reserve() > 0) ? "PRESS R TO RELOAD" : "NO AMMO";

            if (!dead && !game.ended()) {                                                  // marker over the man we chase
                const glm::vec3 head = game.figureHeadPosition();
                const glm::vec4 clip = ctx.proj * ctx.view * glm::vec4(head, 1.0f);
                hs.showMarker = true;
                if (clip.w > 0.05f) hs.markerNdc = glm::vec2(clip.x, clip.y) / clip.w;
                else hs.markerNdc = glm::vec2(-clip.x, -clip.y) / std::max(1e-3f, std::fabs(clip.w));
                hs.markerDistance = glm::length(head - camera.eye());
            }

            if (dead) {
                hs.bannerTitle = "YOU DIED";
                hs.bannerSub = "PRESS ENTER TO TRY AGAIN";
                hs.bannerAlpha = smooth01(game.deadTime() / 1.2f);
                hs.bannerColor = glm::vec3(0.85f, 0.15f, 0.12f);
            } else if (game.ended() && game.endTime() > 1.2f) {
                hs.bannerTitle = "THE END";
                hs.bannerSub = (game.endTime() > 3.0f) ? "PRESS ENTER TO PLAY AGAIN" : "";
                hs.bannerAlpha = smooth01((game.endTime() - 1.2f) / 1.5f);
            }
            hud.draw(window.width(), window.height(), hs);

            window.swapBuffers();

            // ------------------------------------------------------------------ title bar stats
            ++frames;
            titleTimer += dt;
            if (titleTimer >= 0.5) {
                char buf[160];
                std::snprintf(buf, sizeof(buf), "Winter Alley | %.0f fps | health %d | rounds %d+%d | shadows %s%s",
                              static_cast<double>(frames) / titleTimer, static_cast<int>(game.health() * 100.0f + 0.5f),
                              weapon.ammo(), weapon.reserve(), renderer.shadows ? "on" : "off", flyMode ? " | fly" : "");
                window.setTitle(buf);
                titleTimer = 0.0;
                frames = 0;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
