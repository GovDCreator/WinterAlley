#include "audio/Audio.h"
#include "game/Game.h"

#include "effects/Decals.h"
#include "effects/ImpactSystem.h"
#include "render/MeshBuild.h"
#include "render/Shader.h"
#include "scene/Scene.h"
#include "weapon/Weapon.h"

#include <algorithm>
#include <cmath>
#include <utility>

using glm::mat4;
using glm::vec2;
using glm::vec3;

namespace {

constexpr float kPi = 3.14159265358979f;
const vec3 kCarParking(6.4f, 0.0f, -34.0f);

float smooth(float t) { t = std::clamp(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

float wrapAngle(float a)
{
    while (a > kPi) a -= 2.0f * kPi;
    while (a < -kPi) a += 2.0f * kPi;
    return a;
}

// ray against a vertical cylinder; returns the entry distance or -1
float rayVerticalCylinder(const vec3& o, const vec3& d, float cx, float cz, float r, float y0, float y1)
{
    const float a = d.x * d.x + d.z * d.z;
    if (a < 1e-8f) return -1.0f;
    const float ox = o.x - cx, oz = o.z - cz;
    const float b = 2.0f * (ox * d.x + oz * d.z);
    const float c = ox * ox + oz * oz - r * r;
    const float disc = b * b - 4.0f * a * c;
    if (disc < 0.0f) return -1.0f;
    const float t = (-b - std::sqrt(disc)) / (2.0f * a);
    if (t < 0.0f) return -1.0f;
    const float y = o.y + d.y * t;
    return (y < y0 || y > y1) ? -1.0f : t;
}

float raySphere(const vec3& o, const vec3& d, const vec3& c, float r)
{
    const vec3 oc = o - c;
    const float b = glm::dot(oc, d);
    const float cc = glm::dot(oc, oc) - r * r;
    const float disc = b * b - cc;
    if (disc < 0.0f) return -1.0f;
    const float t = -b - std::sqrt(disc);
    return t < 0.0f ? -1.0f : t;
}

CharacterStyle figureStyle()
{
    CharacterStyle s;
    s.silhouette = true;           // a shadow: pure black
    s.topHat = true;
    s.cane = true;
    s.coatLength = 0.78f;          // long frock coat
    return s;
}

CharacterStyle thugStyle()
{
    CharacterStyle s;
    s.coat = vec3(0.10f, 0.082f, 0.065f);
    s.trousers = vec3(0.045f, 0.042f, 0.040f);
    s.skin = vec3(0.34f, 0.22f, 0.16f);
    s.hat = vec3(0.07f, 0.06f, 0.05f);
    s.shoes = vec3(0.02f, 0.018f, 0.016f);
    s.cap = true;
    s.gun = true;
    s.coatLength = 0.36f;
    return s;
}

} // namespace

Game::Game(const Scene& scene, ImpactSystem& impacts, Decals& decals, Audio& audio)
    : scene_(scene), impacts_(impacts), decals_(decals), audio_(audio), figureModel_(figureStyle()), thugModel_(thugStyle())
{
    buildPickupMeshes();
    reset();
}

void Game::buildPickupMeshes()
{
    using namespace meshbuild;
    auto add = [](std::vector<PickupPart>& list, const MeshData& m, const vec3& tint, const vec3& emissive, float metallic) {
        PickupPart p;
        p.mesh = Mesh(m);
        p.tint = tint;
        p.emissive = emissive;
        p.metallic = metallic;
        list.push_back(std::move(p));
    };

    // ammunition box with brass rounds standing in it
    {
        MeshData box1;
        box(box1, vec3(0.0f, 0.04f, 0.0f), vec3(0.17f, 0.08f, 0.11f));
        add(ammoParts_, box1, vec3(0.16f, 0.09f, 0.05f), vec3(0.45f, 0.26f, 0.08f) * 0.35f, 0.0f);
        MeshData rounds;
        for (int i = 0; i < 4; ++i)
            cylBetween(rounds, vec3(-0.06f + 0.04f * static_cast<float>(i), 0.07f, 0.0f), vec3(-0.06f + 0.04f * static_cast<float>(i), 0.14f, 0.0f), 0.014f, 8);
        add(ammoParts_, rounds, vec3(0.60f, 0.40f, 0.10f), vec3(0.8f, 0.5f, 0.1f) * 0.35f, 0.9f);
    }
    // tonic bottle (dark green glass, faintly glowing so it can be found in the dark)
    {
        MeshData bottle;
        cylBetween(bottle, vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 0.13f, 0.0f), 0.04f, 10);
        cylBetween(bottle, vec3(0.0f, 0.13f, 0.0f), vec3(0.0f, 0.20f, 0.0f), 0.017f, 8);
        add(tonicParts_, bottle, vec3(0.03f, 0.18f, 0.10f), vec3(0.08f, 0.55f, 0.32f) * 0.35f, 0.0f);
        MeshData cork;
        cylBetween(cork, vec3(0.0f, 0.20f, 0.0f), vec3(0.0f, 0.225f, 0.0f), 0.014f, 8);
        add(tonicParts_, cork, vec3(0.30f, 0.20f, 0.10f), vec3(0.0f), 0.0f);
    }
}

void Game::reset()
{
    // ---- the man we chase
    figureState_ = FigureState::Running;
    car_.reset(kCarParking);
    const vec3 door = car_.doorWorld();
    path_ = {vec2(15.0f, 33.2f), vec2(2.5f, 33.2f), vec2(0.9f, 32.2f), vec2(0.4f, 30.0f), vec2(0.4f, 26.0f),
             vec2(0.4f, -27.0f), vec2(1.5f, -29.6f), vec2(door.x, door.z)};
    figurePos_ = vec3(path_[0].x, 0.0f, path_[0].y);
    pathIndex_ = 1;
    figureYaw_ = kPi * 0.5f;                       // facing -X
    figurePhase_ = 0.0f;
    figureSpeed_ = 0.0f;
    figureCrouch_ = 0.0f;
    boardTimer_ = 0.0f;
    engineTimer_ = 0.0f;
    puffTimer_ = 0.0f;

    // ---- henchmen, one per hiding place
    enemies_.clear();
    int index = 0;
    for (const Scene::CoverSpot& spot : scene_.coverSpots()) {
        Enemy e;
        e.hider = spot.hider;
        e.peekDir = spot.peekDir;
        e.pos = spot.hider;
        e.yaw = std::atan2(-spot.peekDir.x, -spot.peekDir.y);
        e.timer = rnd(0.2f, 0.8f);
        e.index = index++;
        enemies_.push_back(e);
    }

    pickups_.clear();
    health_ = 100.0f;
    playerDead_ = false;
    hurt_ = false;
    damageFlash_ = 0.0f;
    deadTime_ = 0.0f;
    ended_ = false;
    endTime_ = 0.0f;
    toast_.clear();
    toastTimer_ = 0.0f;
}

int Game::enemiesAlive() const
{
    int n = 0;
    for (const Enemy& e : enemies_)
        if (e.state != EnemyState::Dead) ++n;
    return n;
}

void Game::say(const std::string& message)
{
    toast_ = message;
    toastTimer_ = 2.4f;
}

void Game::damagePlayer(float amount)
{
    if (playerDead_) return;
    health_ -= amount;
    damageFlash_ = 1.0f;
    hurt_ = true;
    if (health_ <= 0.0f) {
        health_ = 0.0f;
        playerDead_ = true;
        deadTime_ = 0.0f;
    }
}

// ----------------------------------------------------------------------------------------------
// update
// ----------------------------------------------------------------------------------------------

void Game::update(float dt, float time, const vec3& playerPos, const vec3& playerEye, Weapon& weapon)
{
    playerPos_ = playerPos;
    damageFlash_ = std::max(0.0f, damageFlash_ - dt * 1.8f);
    toastTimer_ = std::max(0.0f, toastTimer_ - dt);

    if (playerDead_) {
        deadTime_ += dt;
        return;
    }

    updateFigure(dt, playerPos);
    car_.update(dt, time);

    // engine exhaust: pale puffs behind the car
    puffTimer_ -= dt;
    if (car_.engineOn() && puffTimer_ <= 0.0f) {
        puffTimer_ = 0.06f;
        impacts_.puff(car_.exhaustWorld(), vec3(rnd(0.5f, 1.3f), rnd(0.3f, 0.7f), rnd(-0.25f, 0.25f)), 0.10f, 2.4f, 0.55f);
    }

    if (car_.position().x < -64.0f && !ended_) ended_ = true;
    if (ended_) endTime_ += dt;

    updateEnemies(dt, time, playerPos, playerEye);
    updatePickups(dt, playerPos, weapon);
}

void Game::updateFigure(float dt, const vec3& playerPos)
{
    const vec3 door = car_.doorWorld();

    switch (figureState_) {
    case FigureState::Running: {
        // he keeps a lead of roughly 10-18 m: sprinting flat out, but never so far that you lose him
        const float dx = playerPos.x - figurePos_.x, dz = playerPos.z - figurePos_.z;
        const float d = std::sqrt(dx * dx + dz * dz);
        const float speed = 4.6f * std::clamp((19.0f - d) / 8.0f, 0.0f, 1.0f);
        figureSpeed_ += (speed - figureSpeed_) * (1.0f - std::exp(-6.0f * dt));

        if (pathIndex_ < path_.size()) {
            const vec2 target = path_[pathIndex_];
            vec2 to = target - vec2(figurePos_.x, figurePos_.z);
            const float len = glm::length(to);
            const float step = figureSpeed_ * dt;
            if (len <= step + 1e-4f) {
                figurePos_.x = target.x;
                figurePos_.z = target.y;
                ++pathIndex_;
            } else if (len > 1e-4f) {
                to /= len;
                figurePos_.x += to.x * step;
                figurePos_.z += to.y * step;
                const float desired = std::atan2(-to.x, -to.y);                 // the model faces -Z
                figureYaw_ += wrapAngle(desired - figureYaw_) * (1.0f - std::exp(-10.0f * dt));
            }
            figurePhase_ += figureSpeed_ * 3.0f * dt;
        } else {
            figureState_ = FigureState::Waiting;
            figureSpeed_ = 0.0f;
        }
        break;
    }
    case FigureState::Waiting: {
        // he waits by the car, looking back down the alley, until you come close or reach the road
        const float desired = std::atan2(0.2f, 1.0f);
        figureYaw_ += wrapAngle(desired - figureYaw_) * (1.0f - std::exp(-4.0f * dt));
        const float dx = playerPos.x - figurePos_.x, dz = playerPos.z - figurePos_.z;
        if (std::sqrt(dx * dx + dz * dz) < 13.0f || playerPos.z < -27.5f) {
            figureState_ = FigureState::Boarding;
            boardTimer_ = 0.0f;
            boardFrom_ = figurePos_;
        }
        break;
    }
    case FigureState::Boarding: {
        boardTimer_ += dt;
        const float t = smooth(boardTimer_ / 0.9f);
        figurePos_ = glm::mix(boardFrom_, car_.seatWorld(), t);
        figureCrouch_ = 0.35f * t;
        figureYaw_ += wrapAngle(car_.yaw() - figureYaw_) * (1.0f - std::exp(-8.0f * dt));
        if (boardTimer_ >= 0.9f) {
            figureState_ = FigureState::Seated;
            car_.startEngine();
            engineTimer_ = 0.0f;
        }
        break;
    }
    case FigureState::Seated:
        figurePos_ = car_.seatWorld();
        figureYaw_ = car_.yaw();
        engineTimer_ += dt;
        if (engineTimer_ > 1.8f && !car_.driving()) car_.startDriving();
        break;
    }
    (void)door;
}

void Game::updateEnemies(float dt, float time, const vec3& playerPos, const vec3& playerEye)
{
    (void)time;
    for (Enemy& e : enemies_) {
        e.flash += dt;

        if (e.state == EnemyState::Dead) {
            e.fall = std::min(1.0f, e.fall + dt / 0.7f);
            continue;
        }

        const float dx = playerPos.x - e.hider.x, dz = playerPos.z - e.hider.z;
        const float dist = std::sqrt(dx * dx + dz * dz);
        const float oldPeek = e.peek;

        switch (e.state) {
        case EnemyState::Hidden:
            e.timer -= dt;
            if (e.timer <= 0.0f && dist < 14.0f) e.state = EnemyState::PeekOut;
            break;
        case EnemyState::PeekOut:
            e.peek = std::min(1.0f, e.peek + dt / 0.35f);
            if (e.peek >= 1.0f) {
                e.state = EnemyState::Shooting;
                e.shotsLeft = 2 + static_cast<int>(rnd(0.0f, 1.99f));
                e.shotTimer = 0.55f;                       // reaction time: you get a moment to shoot first
                e.holdTimer = 0.0f;
            }
            break;
        case EnemyState::Shooting:
            if (e.shotsLeft > 0) {
                e.shotTimer -= dt;
                if (e.shotTimer <= 0.0f) {
                    enemyFire(e, playerPos, playerEye);
                    --e.shotsLeft;
                    e.shotTimer = 0.45f;
                    if (e.shotsLeft == 0) e.holdTimer = 0.4f;
                }
            } else {
                e.holdTimer -= dt;
                if (e.holdTimer <= 0.0f) e.state = EnemyState::PeekBack;
            }
            break;
        case EnemyState::PeekBack:
            e.peek = std::max(0.0f, e.peek - dt / 0.35f);
            if (e.peek <= 0.0f) {
                e.state = EnemyState::Hidden;
                e.timer = rnd(1.4f, 2.6f);
            }
            break;
        case EnemyState::Dead:
            break;
        }

        // animation: crouched behind cover, standing up and leaning out to shoot
        const float lean = smooth(e.peek);
        e.pos = e.hider + vec3(e.peekDir.x, 0.0f, e.peekDir.y) * (0.95f * lean);
        e.stride = (std::fabs(e.peek - oldPeek) > 1e-5f) ? 0.55f : 0.0f;
        if (e.stride > 0.0f) e.phase += dt * 9.0f;

        if (e.peek > 0.05f) {
            const float tx = playerPos.x - e.pos.x, tz = playerPos.z - e.pos.z;
            const float desired = std::atan2(-tx, -tz);
            e.yaw += wrapAngle(desired - e.yaw) * (1.0f - std::exp(-12.0f * dt));
        }
    }
}

void Game::enemyFire(Enemy& e, const vec3& playerPos, const vec3& playerEye)
{
    const vec3 fwd(-std::sin(e.yaw), 0.0f, -std::cos(e.yaw));
    const vec3 origin = e.pos + vec3(0.0f, 1.38f, 0.0f) + fwd * 0.62f;
    const vec3 target = playerEye + vec3(0.0f, -0.35f, 0.0f);          // aims at the chest
    vec3 toTarget = target - origin;
    const float dist = glm::length(toTarget);
    if (dist < 0.5f) return;
    vec3 dir = toTarget / dist;

    // inaccuracy grows with distance
    const vec3 helper = (std::fabs(dir.y) < 0.9f) ? vec3(0, 1, 0) : vec3(1, 0, 0);
    const vec3 t = glm::normalize(glm::cross(dir, helper));
    const vec3 b = glm::cross(dir, t);
    const float spread = std::tan(glm::radians(1.0f + 0.30f * dist)) * std::sqrt(rnd(0.0f, 1.0f));
    const float ang = rnd(0.0f, 2.0f * kPi);
    dir = glm::normalize(dir + (t * std::cos(ang) + b * std::sin(ang)) * spread);

    RayHit hit;
    const bool sceneHit = scene_.raycast(origin, dir, 80.0f, hit);
    const float tScene = sceneHit ? hit.distance : 80.0f;
    const float tPlayer = rayVerticalCylinder(origin, dir, playerPos.x, playerPos.z, 0.34f, 0.0f, 1.85f);

    audio_.playAt("gunshot.wav", origin);
    impacts_.muzzleFlash(origin + fwd * 0.05f, dir);
    e.flash = 0.0f;
    e.flashPos = origin + fwd * 0.25f;

    if (tPlayer > 0.0f && tPlayer < tScene) {
        damagePlayer(rnd(8.0f, 13.0f));
    } else if (sceneHit) {                                             // a miss: sparks and a bullet hole near you
        impacts_.impact(hit.position, hit.normal, hit.surface);
        decals_.add(hit.position, hit.normal);
    }
}

void Game::updatePickups(float dt, const vec3& playerPos, Weapon& weapon)
{
    for (Pickup& p : pickups_) {
        if (p.taken) continue;
        p.phase += dt;
        const float dx = playerPos.x - p.pos.x, dz = playerPos.z - p.pos.z;
        if (dx * dx + dz * dz < 0.85f * 0.85f) {
            p.taken = true;
            audio_.play("pickup.wav");
            if (p.type == PickupType::Ammo) {
                weapon.addReserve(6);
                say("+6 ROUNDS");
            } else {
                health_ = std::min(100.0f, health_ + 35.0f);
                say("+35 HEALTH");
            }
        }
    }
}

ShotResult Game::playerShot(const vec3& origin, const vec3& dir, float sceneDistance)
{
    ShotResult r;
    float bestT = sceneDistance;
    int best = -1;
    bool bestHead = false;

    for (size_t i = 0; i < enemies_.size(); ++i) {
        const Enemy& e = enemies_[i];
        if (e.state == EnemyState::Dead) continue;
        const float cs = 1.0f - 0.38f * (1.0f - smooth(e.peek));       // crouched when hidden
        const float tBody = rayVerticalCylinder(origin, dir, e.pos.x, e.pos.z, 0.27f, 0.0f, 1.50f * cs);
        const float tHead = raySphere(origin, dir, e.pos + vec3(0.0f, 1.62f * cs, 0.0f), 0.14f);

        float t = -1.0f;
        bool head = false;
        if (tHead > 0.0f && (tBody < 0.0f || tHead <= tBody + 0.02f)) { t = tHead; head = true; }
        else if (tBody > 0.0f) t = tBody;

        if (t > 0.0f && t < bestT) { bestT = t; best = static_cast<int>(i); bestHead = head; }
    }

    if (best >= 0) {
        Enemy& e = enemies_[static_cast<size_t>(best)];
        r.hitEnemy = true;
        r.headshot = bestHead;
        r.position = origin + dir * bestT;
        r.distance = bestT;

        e.health = 0.0f; // Any registered head or body hit takes down a henchman.
        if (e.health <= 0.0f) {
            e.state = EnemyState::Dead;
            e.fall = 0.0f;
            r.killed = true;
            Pickup p;
            p.type = (e.index % 2 == 1) ? PickupType::Tonic : PickupType::Ammo;
            p.pos = vec3(e.pos.x, 0.12f, e.pos.z);
            p.phase = rnd(0.0f, 6.0f);
            pickups_.push_back(p);
        }
    }
    return r;
}

// ----------------------------------------------------------------------------------------------
// presentation
// ----------------------------------------------------------------------------------------------

std::string Game::objective() const
{
    if (playerDead_ || ended_) return "";
    if (car_.engineOn()) return "HE IS GETTING AWAY!";

    const int alive = enemiesAlive();
    bool someoneAttacks = false;
    for (const Enemy& e : enemies_)
        if (e.state != EnemyState::Dead && e.state != EnemyState::Hidden) someoneAttacks = true;

    const bool inAlley = playerPos_.z < 27.5f;
    if (alive > 0 && (inAlley || someoneAttacks))
        return "SHOOT THE HENCHMEN: " + std::to_string(alive) + " LEFT";
    if (!inAlley) return "FOLLOW THE MAN INTO THE ALLEY";
    return "GET TO THE ROAD BEFORE HE ESCAPES";
}

glm::vec3 Game::figureHeadPosition() const
{
    return figurePos_ + vec3(0.0f, 1.9f - 0.5f * figureCrouch_, 0.0f);
}

CharacterPose Game::figurePose() const
{
    CharacterPose p;
    p.root = glm::rotate(glm::translate(mat4(1.0f), figurePos_), figureYaw_, vec3(0, 1, 0));
    p.phase = figurePhase_;
    p.stride = std::clamp(figureSpeed_ / 4.6f, 0.0f, 1.0f);
    p.crouch = figureCrouch_;
    return p;
}

CharacterPose Game::enemyPose(const Enemy& e) const
{
    CharacterPose p;
    mat4 m = glm::translate(mat4(1.0f), e.pos + vec3(0.0f, 0.10f * e.fall, 0.0f));
    m = glm::rotate(m, e.yaw, vec3(0, 1, 0));
    m = glm::rotate(m, 1.45f * smooth(e.fall), vec3(1, 0, 0));          // keels over backwards when shot
    p.root = m;
    p.phase = e.phase;
    p.stride = e.stride;
    if (e.state == EnemyState::Dead) {
        p.crouch = 0.0f;
        p.aim = 0.0f;
    } else {
        p.crouch = 1.0f - smooth(e.peek);
        p.aim = (e.state == EnemyState::Shooting) ? 1.0f : smooth(e.peek) * 0.6f;
    }
    return p;
}

void Game::draw(Shader& sh, float time) const
{
    figureModel_.draw(sh, figurePose());
    for (const Enemy& e : enemies_)
        thugModel_.draw(sh, enemyPose(e));
    car_.draw(sh);

    // pickups spin and bob a little
    sh.setInt("uMapMode", 2);
    sh.setFloat("uUVScale", 1.0f);
    sh.setFloat("uSnowCover", 0.0f);
    sh.setFloat("uNormalStrength", 1.0f);
    sh.setFloat("uRoughness", 0.5f);
    for (const Pickup& p : pickups_) {
        if (p.taken) continue;
        mat4 m = glm::translate(mat4(1.0f), p.pos + vec3(0.0f, 0.05f + 0.04f * std::sin(time * 2.0f + p.phase), 0.0f));
        m = glm::rotate(m, time * 1.2f + p.phase, vec3(0, 1, 0));
        const std::vector<PickupPart>& parts = (p.type == PickupType::Ammo) ? ammoParts_ : tonicParts_;
        for (const PickupPart& part : parts) {
            sh.setVec3("uTint", part.tint);
            sh.setVec3("uEmissive", part.emissive);
            sh.setFloat("uMetallic", part.metallic);
            sh.setMat4("uModel", m);
            part.mesh.draw();
        }
    }
}

void Game::drawShadowCasters(Shader& sh) const
{
    figureModel_.drawShadow(sh, figurePose());
    for (const Enemy& e : enemies_)
        thugModel_.drawShadow(sh, enemyPose(e));
    car_.drawShadow(sh);
}

void Game::appendLights(std::vector<PointLight>& out) const
{
    for (const Enemy& e : enemies_) {
        if (e.flash < 0.12f) {
            PointLight l;
            l.position = e.flashPos;
            l.color = vec3(1.0f, 0.78f, 0.45f);
            l.intensity = 220.0f * std::exp(-e.flash * 35.0f);
            l.range = 24.0f;
            out.push_back(l);
        }
    }
    if (car_.lampGlow() > 0.02f) {
        PointLight l;
        l.position = car_.lampWorld();
        l.color = vec3(1.0f, 0.78f, 0.42f);
        l.intensity = 45.0f * car_.lampGlow();
        l.range = 16.0f;
        out.push_back(l);
    }
    for (const PointLight& lamp : scene_.lamps())
        out.push_back(lamp);
}
