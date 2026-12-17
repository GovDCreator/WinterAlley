#include "scene/Scene.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr float kPi = 3.14159265358979f;
}

// =============================================================================================
// construction
// =============================================================================================

Scene::Scene()
{
    brickTex_  = ProceduralTextures::brick();
    cobbleTex_ = ProceduralTextures::cobblestone();
    woodTex_   = ProceduralTextures::wood();
    rustTex_   = ProceduralTextures::rustMetal();
    snowTex_   = ProceduralTextures::snow();

    setupMaterials();
    buildGround();
    buildBuildings();
    buildStreets();
    buildProps();
    buildBarrel();
    buildSnowDrifts();
    finalizeMeshes();
}

void Scene::setupMaterials()
{
    batches_.resize(BATCH_COUNT);
    auto mat = [&](BatchId id) -> Material& { return batches_[id].material; };

    {   // soot-stained London stock brick
        Material& m = mat(BRICK);
        m.albedo = &brickTex_.albedo; m.normal = &brickTex_.normal;
        m.mapMode = 1; m.uvScale = 1.0f / 0.9f;
    }
    {   // Portland stone: sills, arches, cornices, pilasters, steps
        Material& m = mat(STONE);
        m.albedo = &cobbleTex_.albedo; m.normal = &cobbleTex_.normal;
        m.mapMode = 1; m.uvScale = 0.45f; m.tint = glm::vec3(1.7f, 1.7f, 1.8f);
    }
    {   // wet granite setts
        Material& m = mat(COBBLE);
        m.albedo = &cobbleTex_.albedo; m.normal = &cobbleTex_.normal;
        m.mapMode = 1; m.uvScale = 0.7f; m.normalStrength = 1.2f; m.snowCover = 0.55f;
    }
    {   // raw wood: doors, crates, bench, barrow
        Material& m = mat(WOOD);
        m.albedo = &woodTex_.albedo; m.normal = &woodTex_.normal;
        m.mapMode = 1; m.uvScale = 1.0f;
    }
    {   // dark painted / charred wood: sash frames, shopfronts, burning logs
        Material& m = mat(CHAR_WOOD);
        m.albedo = &woodTex_.albedo; m.normal = &woodTex_.normal;
        m.mapMode = 1; m.uvScale = 1.4f; m.tint = glm::vec3(0.30f, 0.28f, 0.28f);
    }
    {   // rusty sheet metal
        Material& m = mat(RUST);
        m.albedo = &rustTex_.albedo; m.normal = &rustTex_.normal;
        m.mapMode = 1; m.uvScale = 1.5f; m.metallic = 0.45f;
    }
    {   // black cast iron: drainpipes, door furniture, coal-hole covers, drain grates
        Material& m = mat(IRON);
        m.albedo = &rustTex_.albedo; m.normal = &rustTex_.normal;
        m.mapMode = 1; m.uvScale = 1.5f; m.tint = glm::vec3(0.35f, 0.36f, 0.40f);
        m.metallic = 0.7f; m.roughness = 0.8f;
    }
    {   // oil drums: wrapped with the cylinder's own UVs
        Material& m = mat(BARREL);
        m.albedo = &rustTex_.albedo; m.normal = &rustTex_.normal;
        m.mapMode = 0; m.uvScale = 1.0f; m.metallic = 0.45f; m.roughness = 0.7f;
    }
    {   // street-lamp glass (only on the two streets, never in the alley)
        Material& m = mat(LAMP_GLASS);
        m.mapMode = 2; m.tint = glm::vec3(0.1f); m.roughness = 0.2f;
        m.emissive = glm::vec3(1.0f, 0.72f, 0.32f) * 7.0f; m.snowCover = 0.0f;
        m.castsShadow = false;
    }
    {   // dark window glass (no lit windows: the fire is the only light)
        Material& m = mat(GLASS_DARK);
        m.mapMode = 2; m.tint = glm::vec3(0.012f, 0.018f, 0.028f); m.roughness = 0.08f; m.snowCover = 0.0f;
    }
    {   // old bill posters pasted on the brick
        Material& m = mat(PAPER);
        m.mapMode = 2; m.tint = glm::vec3(0.42f, 0.37f, 0.27f); m.roughness = 0.9f; m.snowCover = 0.0f;
        m.castsShadow = false;           // paper is paper-thin
    }
    {   // glowing coals (pulse with the flicker)
        Material& m = mat(EMBER);
        m.mapMode = 2; m.tint = glm::vec3(0.15f, 0.03f, 0.005f); m.roughness = 0.9f;
        m.emissive = glm::vec3(1.0f, 0.28f, 0.05f) * 2.4f; m.snowCover = 0.0f; m.flickerEmissive = true;
        m.castsShadow = false;
    }
    {   // the burning drum: same steel as the other barrels, but it does not cast a shadow (the fire is inside it)
        Material& m = mat(BARREL_FIRE);
        m.albedo = &rustTex_.albedo; m.normal = &rustTex_.normal;
        m.mapMode = 0; m.uvScale = 1.0f; m.metallic = 0.45f; m.roughness = 0.7f;
        m.castsShadow = false;
    }
    {   // the burning logs
        Material& m = mat(LOGS);
        m.albedo = &woodTex_.albedo; m.normal = &woodTex_.normal;
        m.mapMode = 1; m.uvScale = 1.4f; m.tint = glm::vec3(0.30f, 0.28f, 0.28f);
        m.castsShadow = false;
    }
    {   // snow banks
        Material& m = mat(SNOW_DRIFT);
        m.albedo = &snowTex_.albedo; m.normal = &snowTex_.normal;
        m.mapMode = 1; m.uvScale = 1.5f;
    }
}

// ---------------------------------------------------------------------------------------------
// geometry helpers
// ---------------------------------------------------------------------------------------------

void Scene::cube(BatchId b, const glm::vec3& center, const glm::vec3& size)
{
    batches_[b].data.addCube(frame_ * glm::scale(glm::translate(glm::mat4(1.0f), center), size));
}

void Scene::cubeY(BatchId b, const glm::vec3& center, const glm::vec3& size, float angleY)
{
    glm::mat4 m = frame_ * glm::translate(glm::mat4(1.0f), center);
    m = glm::rotate(m, angleY, glm::vec3(0, 1, 0));
    m = glm::scale(m, size);
    batches_[b].data.addCube(m);
}

void Scene::cubeX(BatchId b, const glm::vec3& center, const glm::vec3& size, float angleX)
{
    glm::mat4 m = frame_ * glm::translate(glm::mat4(1.0f), center);
    m = glm::rotate(m, angleX, glm::vec3(1, 0, 0));
    m = glm::scale(m, size);
    batches_[b].data.addCube(m);
}

void Scene::cyl(BatchId b, const glm::vec3& center, float radius, float height, float topScale, int seg, bool caps)
{
    glm::mat4 m = frame_ * glm::translate(glm::mat4(1.0f), center);
    m = glm::scale(m, glm::vec3(radius * 2.0f, height, radius * 2.0f));
    batches_[b].data.addCylinder(m, seg, topScale, caps);
}

void Scene::cylBetween(BatchId b, const glm::vec3& a, const glm::vec3& c, float radius, int seg)
{
    const glm::vec3 d = c - a;
    const float len = glm::length(d);
    if (len < 1e-5f) return;
    const glm::vec3 dir = d / len;

    glm::mat4 m = frame_ * glm::translate(glm::mat4(1.0f), (a + c) * 0.5f);
    const float dp = glm::dot(glm::vec3(0, 1, 0), dir);
    if (dp < -0.9999f) {
        m = glm::rotate(m, kPi, glm::vec3(1, 0, 0));
    } else if (dp < 0.9999f) {
        const glm::vec3 axis = glm::normalize(glm::cross(glm::vec3(0, 1, 0), dir));
        m = glm::rotate(m, std::acos(dp), axis);
    }
    m = glm::scale(m, glm::vec3(radius * 2.0f, len, radius * 2.0f));
    batches_[b].data.addCylinder(m, seg, 1.0f, true);
}

void Scene::sphere(BatchId b, const glm::vec3& center, const glm::vec3& size)
{
    batches_[b].data.addSphere(frame_ * glm::scale(glm::translate(glm::mat4(1.0f), center), size));
}

// ---------------------------------------------------------------------------------------------
// ground
// ---------------------------------------------------------------------------------------------

void Scene::buildGround()
{
    // three cobbled areas: the alley, the street where the chase starts (z > 28) and the road at the far end (z < -28)
    const float w = halfWidth_ + 0.4f;
    cube(COBBLE, glm::vec3(0.0f, -0.5f, 0.0f), glm::vec3(2.0f * w, 1.0f, 2.0f * halfLength_));
    cube(COBBLE, glm::vec3(0.0f, -0.5f, 33.0f), glm::vec3(52.0f, 1.0f, 10.0f));
    cube(COBBLE, glm::vec3(0.0f, -0.5f, -33.0f), glm::vec3(140.0f, 1.0f, 10.0f));

    groundRects_ = {{glm::vec2(-w, -halfLength_), glm::vec2(w, halfLength_)},
                    {glm::vec2(-26.0f, 28.0f), glm::vec2(26.0f, 38.0f)},
                    {glm::vec2(-70.0f, -38.0f), glm::vec2(70.0f, -28.0f)}};
    walkable_ = {{glm::vec2(-halfWidth_, -28.3f), glm::vec2(halfWidth_, 28.3f)},
                 {glm::vec2(-25.0f, 27.7f), glm::vec2(25.0f, 37.4f)},
                 {glm::vec2(-25.0f, -37.4f), glm::vec2(25.0f, -27.7f)}};
}

// ---------------------------------------------------------------------------------------------
// Victorian terraced houses
// ---------------------------------------------------------------------------------------------

void Scene::buildBuildings()
{
    static const float widthsLeft[8]  = {7, 9, 6, 8, 8, 6, 7, 5};
    static const float widthsRight[8] = {8, 6, 9, 7, 6, 8, 5, 7};

    for (int side = -1; side <= 1; side += 2) {
        const float* widths = (side < 0) ? widthsLeft : widthsRight;
        float z = -halfLength_;
        for (int i = 0; i < 8; ++i) {
            const float height = rnd(10.0f, 14.5f);
            const float setback = rnd(0.0f, 0.25f);
            buildBuilding(side, z, z + widths[i], height, setback, halfWidth_);
            z += widths[i];
        }
    }
}

void Scene::buildBuilding(int side, float z0, float z1, float height, float setback, float halfW)
{
    const float W = z1 - z0;
    const float zc = 0.5f * (z0 + z1);
    const float wallX = static_cast<float>(side) * (halfW + setback);   // x of the facade plane
    const float dirA = -static_cast<float>(side);                            // +/-1: direction towards the alley centre

    auto px = [&](float p) { return wallX + dirA * p; };

    // Slab attached to the facade, protruding p metres; it also reaches 6 cm into the wall so no faces are coplanar.
    auto slab = [&](BatchId b, float p, float y, float z, float sy, float sz) {
        cube(b, glm::vec3(px((p - 0.06f) * 0.5f), y, z), glm::vec3(p + 0.06f, sy, sz));
    };

    // Segmental / gauged arch of stone voussoirs with a keystone, in the plane of the facade.
    auto arch = [&](float zCentre, float yTop, float halfSpan, float rise, int n, float protrude) {
        const float spacing = 2.0f * halfSpan / static_cast<float>(n - 1);
        for (int k = 0; k < n; ++k) {
            const float s = 2.0f * static_cast<float>(k) / static_cast<float>(n - 1) - 1.0f;     // -1 .. 1
            const float z = zCentre + halfSpan * s;
            const float y = yTop + rise * (1.0f - s * s);
            const float slope = -2.0f * rise * s / halfSpan;
            cubeX(STONE, glm::vec3(px((protrude - 0.06f) * 0.5f), y, z),
                  glm::vec3(protrude + 0.06f, 0.15f, spacing * 1.15f), -std::atan(slope));
        }
        slab(STONE, protrude + 0.04f, yTop + rise + 0.03f, zCentre, 0.22f, spacing * 1.5f);          // keystone
    };

    {   // facade plane in world space (for bullets); frame_ places the local row in the world
        Facade f;
        f.origin = glm::vec3(frame_ * glm::vec4(wallX, 0.0f, zc, 1.0f));
        f.normal = glm::normalize(glm::mat3(frame_) * glm::vec3(dirA, 0.0f, 0.0f));
        f.along = glm::normalize(glm::mat3(frame_) * glm::vec3(0.0f, 0.0f, 1.0f));
        f.halfWidth = 0.5f * W;
        f.height = height;
        facades_.push_back(f);
    }

    // ---- main block (7 m deep), parapet wall and stone coping
    cube(BRICK, glm::vec3(static_cast<float>(side) * (halfW + setback + 3.5f), height * 0.5f, zc), glm::vec3(7.0f, height, W));
    const float parapetX = static_cast<float>(side) * (halfW + setback + 0.2f);
    cube(BRICK, glm::vec3(parapetX, height + 0.30f, zc), glm::vec3(0.4f, 0.6f, W));
    cube(STONE, glm::vec3(parapetX, height + 0.63f, zc), glm::vec3(0.5f, 0.06f, W + 0.02f));

    // ---- plinth, string courses and cornice
    slab(STONE, 0.12f, 0.25f, zc, 0.5f, W);
    const float fh = 3.0f;
    const int floors = std::max(3, static_cast<int>(height / fh));
    for (int f = 1; f < floors; ++f)
        slab(STONE, 0.10f, f * fh, zc, 0.14f, W);
    slab(STONE, 0.30f, height - 0.20f, zc, 0.40f, W);

    // ---- front door: stone surround, fanlight under a stone arch, iron straps, knocker and step
    const float doorZ = rnd(z0 + 1.8f, z1 - 1.8f);
    slab(STONE, 0.16f, 1.4f, doorZ - 0.62f, 2.8f, 0.16f);
    slab(STONE, 0.16f, 1.4f, doorZ + 0.62f, 2.8f, 0.16f);
    slab(STONE, 0.45f, 0.09f, doorZ, 0.18f, 1.5f);
    slab(WOOD, 0.06f, 1.15f, doorZ, 2.3f, 1.08f);
    for (float y : {0.6f, 1.15f, 1.7f})
        slab(IRON, 0.09f, y, doorZ, 0.08f, 1.0f);
    slab(CHAR_WOOD, 0.10f, 2.34f, doorZ, 0.06f, 1.08f);
    slab(GLASS_DARK, 0.04f, 2.60f, doorZ, 0.36f, 1.08f);
    arch(doorZ, 2.80f, 0.74f, 0.22f, 9, 0.18f);
    slab(IRON, 0.12f, 1.65f, doorZ, 0.10f, 0.06f);                         // knocker
    slab(IRON, 0.12f, 1.10f, doorZ + 0.4f, 0.05f, 0.05f);                  // door handle

    // ---- Victorian shopfront on some houses: pilasters, fascia board, large panes on a stall riser
    float shopA = 0.0f, shopB = 0.0f;
    bool hasShop = false;
    if (rnd(0.0f, 1.0f) < 0.45f) {
        if (doorZ - (z0 + 0.5f) > (z1 - 0.5f) - doorZ) { shopA = z0 + 0.5f;     shopB = doorZ - 0.95f; }
        else                                           { shopA = doorZ + 0.95f; shopB = z1 - 0.5f; }
        hasShop = (shopB - shopA) > 1.8f;
    }
    if (hasShop) {
        const float len = shopB - shopA;
        const float mid = 0.5f * (shopA + shopB);
        slab(GLASS_DARK, 0.05f, 1.35f, mid, 1.7f, len - 0.1f);
        slab(CHAR_WOOD, 0.14f, 0.25f, mid, 0.5f, len);                      // stall riser
        const int panes = std::max(1, static_cast<int>(len / 1.0f));
        for (int i = 1; i < panes; ++i)
            slab(CHAR_WOOD, 0.10f, 1.35f, shopA + len * static_cast<float>(i) / panes, 1.7f, 0.05f);
        slab(CHAR_WOOD, 0.10f, 2.20f, mid, 0.06f, len);                     // transom bar
        slab(CHAR_WOOD, 0.22f, 2.55f, mid, 0.50f, len + 0.1f);              // fascia board
        slab(STONE, 0.30f, 2.84f, mid, 0.08f, len + 0.3f);                  // shop cornice
        slab(STONE, 0.24f, 1.42f, shopA - 0.08f, 2.84f, 0.20f);             // pilasters
        slab(STONE, 0.24f, 1.42f, shopB + 0.08f, 2.84f, 0.20f);
    }

    // ---- sash windows with glazing bars, stone sills and brick-arch heads
    std::vector<float> groundWindowZ;
    const int cols = std::max(1, static_cast<int>(W / 2.6f));
    const float spacing = W / static_cast<float>(cols);
    for (int f = 0; f < floors; ++f) {
        for (int i = 0; i < cols; ++i) {
            const float wz = z0 + spacing * (static_cast<float>(i) + 0.5f);
            const float yc = (f == 0) ? 1.85f : f * fh + 1.55f;
            const float wh = (f == 0) ? 1.0f : 1.5f;
            const float ww = 0.95f;
            if (f == 0 && std::fabs(wz - doorZ) < 1.35f) continue;
            if (f == 0 && hasShop && wz > shopA - 0.5f && wz < shopB + 0.5f) continue;

            slab(GLASS_DARK, 0.04f, yc, wz, wh, ww);

            slab(CHAR_WOOD, 0.12f, yc + wh * 0.5f + 0.04f, wz, 0.08f, ww + 0.16f);
            slab(CHAR_WOOD, 0.12f, yc - wh * 0.5f - 0.04f, wz, 0.08f, ww + 0.16f);
            slab(CHAR_WOOD, 0.12f, yc, wz - ww * 0.5f - 0.04f, wh, 0.08f);
            slab(CHAR_WOOD, 0.12f, yc, wz + ww * 0.5f + 0.04f, wh, 0.08f);
            slab(CHAR_WOOD, 0.10f, yc, wz, wh, 0.04f);                      // vertical glazing bar
            slab(CHAR_WOOD, 0.11f, yc, wz, 0.06f, ww);                      // sash meeting rail

            slab(STONE, 0.26f, yc - wh * 0.5f - 0.12f, wz, 0.08f, ww + 0.30f);   // sill (collects snow)
            if (f >= 1)
                arch(wz, yc + wh * 0.5f + 0.12f, ww * 0.5f + 0.16f, 0.16f, 7, 0.14f);
            else
                slab(STONE, 0.16f, yc + wh * 0.5f + 0.14f, wz, 0.10f, ww + 0.30f);

            if (f == 0) groundWindowZ.push_back(wz);
        }
    }

    // ---- torn bill posters pasted on bare brick
    int posters = 0;
    for (int tries = 0; tries < 10 && posters < 2; ++tries) {
        const float pz = rnd(z0 + 0.7f, z1 - 0.7f);
        bool ok = std::fabs(pz - doorZ) > 1.0f && std::fabs(pz - (z0 + 0.25f)) > 0.4f;
        if (hasShop && pz > shopA - 0.8f && pz < shopB + 0.8f) ok = false;
        for (float gz : groundWindowZ)
            if (std::fabs(pz - gz) < 0.8f) ok = false;
        if (ok) {
            slab(PAPER, 0.02f, rnd(1.2f, 1.8f), pz, rnd(0.6f, 0.9f), rnd(0.4f, 0.6f));
            ++posters;
        }
    }

    // ---- cast-iron downpipe from a hopper head, with brackets and a flared foot
    const float pipeZ = z0 + 0.25f;
    slab(IRON, 0.22f, height - 0.45f, pipeZ, 0.30f, 0.25f);
    cyl(IRON, glm::vec3(px(0.09f), (height - 0.55f) * 0.5f, pipeZ), 0.055f, height - 0.55f, 1.0f, 12);
    for (float y = 0.8f; y < height - 0.7f; y += 2.2f)
        cyl(IRON, glm::vec3(px(0.09f), y, pipeZ), 0.08f, 0.05f, 1.0f, 12);
    cyl(IRON, glm::vec3(px(0.09f), 0.12f, pipeZ), 0.08f, 0.24f, 1.0f, 12);

    // ---- hanging shop sign, or else a horizontal gas pipe
    const bool sign = rnd(0.0f, 1.0f) < 0.4f;
    if (sign) {
        cube(IRON, glm::vec3(px(0.47f), 3.4f, doorZ), glm::vec3(1.06f, 0.05f, 0.05f));
        cube(WOOD, glm::vec3(px(0.55f), 3.06f, doorZ), glm::vec3(0.8f, 0.5f, 0.05f));
        cube(IRON, glm::vec3(px(0.20f), 3.28f, doorZ), glm::vec3(0.02f, 0.2f, 0.02f));
        cube(IRON, glm::vec3(px(0.90f), 3.28f, doorZ), glm::vec3(0.02f, 0.2f, 0.02f));
    } else if (rnd(0.0f, 1.0f) < 0.5f) {
        cylBetween(IRON, glm::vec3(px(0.10f), 3.25f, z0 + 0.4f), glm::vec3(px(0.10f), 3.25f, z1 - 0.4f), 0.035f, 10);
    }

    // ---- brick chimney stacks with clay pots (the London skyline)
    const int chimneys = rnd(0.0f, 1.0f) < 0.5f ? 2 : 1;
    for (int k = 0; k < chimneys; ++k) {
        const float cx = static_cast<float>(side) * (halfW + setback + rnd(1.2f, 5.5f));
        const float cz = z0 + rnd(1.0f, W - 1.0f);
        cube(BRICK, glm::vec3(cx, height + 1.1f, cz), glm::vec3(0.9f, 2.2f, 0.9f));
        cube(STONE, glm::vec3(cx, height + 2.25f, cz), glm::vec3(1.1f, 0.15f, 1.1f));
        cyl(BRICK, glm::vec3(cx - 0.2f, height + 2.5f, cz), 0.09f, 0.45f, 0.8f, 12);
        cyl(BRICK, glm::vec3(cx + 0.2f, height + 2.5f, cz), 0.09f, 0.45f, 0.8f, 12);
    }
}

// A row of Victorian houses along a street. `frame` maps the row's local space (x = away from the street,
// z = along it) into the world; `halfW` is the half width of the street the row faces.
void Scene::buildRow(const glm::mat4& frame, float halfW, float zFrom, float zTo)
{
    frame_ = frame;
    float z = zFrom;
    while (z < zTo - 0.5f) {
        float w = std::min(rnd(6.0f, 9.0f), zTo - z);
        if (zTo - z - w < 4.5f) w = zTo - z;
        buildBuilding(+1, z, z + w, rnd(10.0f, 14.5f), rnd(0.0f, 0.2f), halfW);
        z += w;
    }
    frame_ = glm::mat4(1.0f);
}

// The street where the chase begins (centre z = +33) and the road where the car waits (centre z = -33).
void Scene::buildStreets()
{
    const float hw = 5.0f;                       // both are 10 m wide
    auto rot = [](float deg) { return glm::rotate(glm::mat4(1.0f), glm::radians(deg), glm::vec3(0, 1, 0)); };
    auto at = [](float z) { return glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, z)); };

    // start street: houses on the far side (z = 38) and on both sides of the alley mouth (z = 28)
    buildRow(at(33.0f) * rot(-90.0f), hw, -26.0f, 26.0f);
    buildRow(at(33.0f) * rot( 90.0f), hw, -26.0f, -9.4f);
    buildRow(at(33.0f) * rot( 90.0f), hw,   9.4f, 26.0f);

    // far road: houses on the far side (z = -38) and on both sides of the alley mouth (z = -28)
    buildRow(at(-33.0f) * rot( 90.0f), hw, -26.0f, 26.0f);
    buildRow(at(-33.0f) * rot(-90.0f), hw, -26.0f, -9.4f);
    buildRow(at(-33.0f) * rot(-90.0f), hw,   9.4f, 26.0f);

    // gas lamps ONLY out on the streets - the alley itself stays dark. Ranges are short so they do not leak into it.
    addPostLamp(13.0f, 29.0f);
    addPostLamp(-11.0f, -29.5f);
    addPostLamp(11.0f, -29.5f);
}

void Scene::addPostLamp(float x, float z)
{
    cyl(IRON, glm::vec3(x, 0.20f, z), 0.22f, 0.40f, 0.55f, 16);
    cyl(IRON, glm::vec3(x, 1.70f, z), 0.06f, 2.60f, 1.0f, 12);
    cyl(IRON, glm::vec3(x, 1.00f, z), 0.10f, 0.07f, 1.0f, 12);
    cube(IRON, glm::vec3(x, 2.55f, z), glm::vec3(0.70f, 0.035f, 0.035f));
    cyl(IRON, glm::vec3(x, 3.04f, z), 0.20f, 0.10f, 0.60f, 12);
    cyl(LAMP_GLASS, glm::vec3(x, 3.30f, z), 0.17f, 0.42f, 0.80f, 12, true);
    for (int k = 0; k < 4; ++k) {
        const float a = kPi * 0.5f * static_cast<float>(k) + kPi * 0.25f;
        cube(IRON, glm::vec3(x + 0.155f * std::cos(a), 3.30f, z + 0.155f * std::sin(a)), glm::vec3(0.025f, 0.44f, 0.025f));
    }
    cyl(IRON, glm::vec3(x, 3.55f, z), 0.26f, 0.16f, 0.12f, 12);
    sphere(IRON, glm::vec3(x, 3.68f, z), glm::vec3(0.08f));

    PointLight l;
    l.position = glm::vec3(x, 3.30f, z);
    l.color = glm::vec3(1.0f, 0.62f, 0.25f);
    l.intensity = 30.0f;
    l.range = 11.0f;
    lamps_.push_back(l);
    circles_.push_back({glm::vec2(x, z), 0.20f});
}

// ---------------------------------------------------------------------------------------------
// props
// ---------------------------------------------------------------------------------------------

void Scene::addClosedBarrel(float x, float z)
{
    cyl(BARREL, glm::vec3(x, 0.45f, z), 0.29f, 0.9f, 1.0f, 20, true);
    for (float y : {0.15f, 0.45f, 0.75f})
        cyl(BARREL, glm::vec3(x, y, z), 0.302f, 0.04f, 1.0f, 20, false);
    circles_.push_back({glm::vec2(x, z), 0.40f});
    hitCylinders_.push_back({glm::vec2(x, z), 0.30f, 0.9f, Surface::Metal});
}

// A costermonger's barrow: the kind of handcart every Victorian London street had.
void Scene::addBarrow(float x, float z)
{
    cube(WOOD, glm::vec3(x, 0.55f, z), glm::vec3(0.9f, 0.08f, 1.6f));                         // bed
    for (float dx : {-0.43f, 0.43f})
        cube(WOOD, glm::vec3(x + dx, 0.70f, z), glm::vec3(0.04f, 0.25f, 1.6f));                // sides
    for (float dz : {-0.78f, 0.78f})
        cube(WOOD, glm::vec3(x, 0.70f, z + dz), glm::vec3(0.9f, 0.25f, 0.04f));                // front and back boards
    for (float dx : {-0.5f, 0.5f})                                                              // spoked wheels (solid discs)
        cylBetween(IRON, glm::vec3(x + dx - 0.025f, 0.40f, z + 0.1f), glm::vec3(x + dx + 0.025f, 0.40f, z + 0.1f), 0.40f, 24);
    cylBetween(IRON, glm::vec3(x - 0.55f, 0.40f, z + 0.1f), glm::vec3(x + 0.55f, 0.40f, z + 0.1f), 0.03f, 10);   // axle
    for (float dx : {-0.35f, 0.35f}) {
        cylBetween(WOOD, glm::vec3(x + dx, 0.55f, z + 0.8f), glm::vec3(x + dx, 0.78f, z + 1.85f), 0.025f, 8);   // handles
        cube(WOOD, glm::vec3(x + dx, 0.28f, z - 0.70f), glm::vec3(0.04f, 0.56f, 0.04f));                          // prop legs
    }
    boxes_.push_back({glm::vec2(x - 0.65f, z - 0.85f), glm::vec2(x + 0.65f, z + 1.9f)});
    hitBoxes_.push_back({glm::vec3(x - 0.5f, 0.0f, z - 0.82f), glm::vec3(x + 0.5f, 0.85f, z + 0.82f), Surface::Wood});
}

void Scene::buildProps()
{
    // crates: wood box with two darker bands
    auto crate = [&](float x, float y, float z, float size, float angle) {
        cubeY(WOOD, glm::vec3(x, y, z), glm::vec3(size), angle);
        for (float dy : {-0.32f, 0.32f})
            cubeY(CHAR_WOOD, glm::vec3(x, y + dy * size, z), glm::vec3(size * 1.03f, size * 0.09f, size * 1.03f), angle);
        const float r = size * 0.72f;
        boxes_.push_back({glm::vec2(x - r, z - r), glm::vec2(x + r, z + r)});
        const float h = size * 0.5f;
        hitBoxes_.push_back({glm::vec3(x - h, y - h, z - h), glm::vec3(x + h, y + h, z + h), Surface::Wood});
    };

    crate(1.65f, 0.40f, -1.30f, 0.80f,  0.10f);
    crate(1.70f, 0.40f, -2.20f, 0.80f, -0.08f);
    crate(1.68f, 1.20f, -1.75f, 0.80f,  0.35f);
    crate(-1.75f, 0.35f, 6.50f, 0.70f,  0.20f);
    crate(-1.80f, 0.35f, 7.30f, 0.70f, -0.10f);

    crate(1.75f, 0.40f, -19.0f, 0.80f,  0.15f);              // cover for the henchman near the end of the alley
    crate(-1.75f, 0.40f, -22.6f, 0.80f, -0.10f);
    crate(-1.72f, 1.20f, -22.6f, 0.80f,  0.25f);

    addClosedBarrel(-1.85f, 5.20f);
    addClosedBarrel( 1.80f, -8.00f);
    addClosedBarrel( 1.40f, -8.35f);

    addBarrow(-1.40f, -14.5f);

    // where the henchmen hide: each crouches behind a prop and leans out sideways to shoot
    coverSpots_ = {
        {glm::vec3( 1.90f, 0.0f,  27.2f), glm::vec2(-1.0f, 0.0f)},   // pocket just inside the alley mouth
        {glm::vec3(-1.95f, 0.0f,   4.3f), glm::vec2( 1.0f, 0.0f)},   // behind the barrel
        {glm::vec3( 1.55f, 0.0f,  -3.25f), glm::vec2(-1.0f, 0.0f)},   // behind the crates by the fire; peeks further into the clear lane
        {glm::vec3( 1.75f, 0.0f,  -9.1f), glm::vec2(-1.0f, 0.0f)},   // behind the spare barrels
        {glm::vec3(-1.60f, 0.0f, -16.1f), glm::vec2( 1.0f, 0.0f)},   // behind the barrow
        {glm::vec3( 1.75f, 0.0f, -20.2f), glm::vec2(-1.0f, 0.0f)},   // behind the crates
        {glm::vec3(-1.80f, 0.0f, -23.7f), glm::vec2( 1.0f, 0.0f)},   // behind the last crates
    };

    // bench against the left wall
    cube(WOOD, glm::vec3(-1.85f, 0.50f, -10.0f), glm::vec3(0.50f, 0.06f, 1.70f));
    for (float dz : {-0.75f, 0.75f})
        for (float dx : {-0.18f, 0.18f})
            cube(IRON, glm::vec3(-1.85f + dx, 0.25f, -10.0f + dz), glm::vec3(0.05f, 0.50f, 0.05f));
    boxes_.push_back({glm::vec2(-2.2f, -10.9f), glm::vec2(-1.55f, -9.1f)});
    hitBoxes_.push_back({glm::vec3(-2.1f, 0.0f, -10.85f), glm::vec3(-1.6f, 0.53f, -9.15f), Surface::Wood});

    // cast-iron coal-hole covers and drain grates set into the setts
    int i = 0;
    for (float z : {10.0f, 2.5f, -9.0f, -17.0f, -22.0f}) {
        cyl(IRON, glm::vec3((i++ % 2 == 0) ? 1.55f : -1.55f, 0.010f, z), 0.20f, 0.02f, 1.0f, 20, true);
    }
    for (float z : {12.0f, -0.5f, -11.0f, -20.0f})
        cube(IRON, glm::vec3(0.0f, 0.012f, z), glm::vec3(0.5f, 0.024f, 0.35f));
}

void Scene::buildSnowDrifts()
{
    for (int i = 0; i < 30; ++i) {
        const int side = (i % 2 == 0) ? -1 : 1;
        const float z = rnd(-halfLength_ + 1.0f, halfLength_ - 1.0f);
        if (z > -7.0f && z < -1.0f) continue;                 // keep the fire's surroundings clear (it melts the snow)
        const float x = static_cast<float>(side) * (halfWidth_ - rnd(0.05f, 0.25f));
        const float len = rnd(0.8f, 2.2f), wid = rnd(0.5f, 0.9f), h = rnd(0.14f, 0.30f);
        sphere(SNOW_DRIFT, glm::vec3(x, 0.0f, z), glm::vec3(wid, h * 2.0f, len));
    }
    sphere(SNOW_DRIFT, glm::vec3(1.75f, 0.0f, -1.80f), glm::vec3(1.5f, 0.4f, 2.4f));     // around the crates
}

// ---------------------------------------------------------------------------------------------
// the burning drum - the only light source in the alley
// ---------------------------------------------------------------------------------------------

void Scene::buildBarrel()
{
    const glm::vec3 p = barrelPos_;
    const float R = barrelRadius_;
    const float H = barrelHeight_;

    // open-topped steel drum with rolling hoops and a rolled rim
    cyl(BARREL_FIRE, glm::vec3(p.x, H * 0.5f, p.z), R, H, 1.0f, 28, false);
    cyl(BARREL_FIRE, glm::vec3(p.x, 0.02f, p.z), R, 0.04f, 1.0f, 28, true);
    for (float y : {0.12f, 0.45f, 0.78f})
        cyl(BARREL_FIRE, glm::vec3(p.x, y, p.z), R + 0.012f, 0.045f, 1.0f, 28, false);
    cyl(BARREL_FIRE, glm::vec3(p.x, H - 0.02f, p.z), R + 0.02f, 0.04f, 1.0f, 28, false);

    // coal bed + criss-crossed logs
    cyl(EMBER, glm::vec3(p.x, 0.50f, p.z), R - 0.03f, 0.04f, 1.0f, 24, true);
    for (int i = 0; i < 8; ++i) {
        const int layer = i / 3;
        const float theta = static_cast<float>(i) * 0.83f + rnd(-0.2f, 0.2f);
        const glm::vec3 d(std::cos(theta), 0.0f, std::sin(theta));
        const glm::vec3 c(p.x + rnd(-0.05f, 0.05f), 0.58f + 0.085f * static_cast<float>(layer) + rnd(-0.01f, 0.01f), p.z + rnd(-0.05f, 0.05f));
        const float half = rnd(0.16f, 0.20f);
        const float tilt = rnd(-0.07f, 0.07f);
        cylBetween(LOGS, c - d * half + glm::vec3(0, -tilt, 0), c + d * half + glm::vec3(0, tilt, 0), rnd(0.04f, 0.06f), 10);
    }
    for (int i = 0; i < 7; ++i) {                                  // little glowing coals between the logs
        const float a = rnd(0.0f, 2.0f * kPi);
        const float r = rnd(0.0f, 0.2f);
        cubeY(EMBER, glm::vec3(p.x + r * std::cos(a), rnd(0.60f, 0.78f), p.z + r * std::sin(a)), glm::vec3(0.05f, 0.03f, 0.05f), a);
    }

    // vent slots: orange light leaking out of the side of the drum
    for (int k = 0; k < 4; ++k) {
        const float phi = kPi * 0.5f * static_cast<float>(k) + 0.4f;
        cubeY(EMBER, glm::vec3(p.x + (R + 0.004f) * std::cos(phi), 0.36f, p.z + (R + 0.004f) * std::sin(phi)),
              glm::vec3(0.02f, 0.06f, 0.12f), -phi);
    }

    fireOrigin_ = glm::vec3(p.x, 0.72f, p.z);

    barrelLight_.position = glm::vec3(p.x, 1.15f, p.z);
    barrelLight_.color = glm::vec3(1.0f, 0.42f, 0.12f);
    barrelLight_.intensity = 65.0f;             // warm local pool of firelight
    barrelLight_.range = 10.0f;

    circles_.push_back({glm::vec2(p.x, p.z), 0.42f});
    hitCylinders_.push_back({glm::vec2(p.x, p.z), R + 0.02f, H, Surface::Metal});
}

// =============================================================================================
// runtime
// =============================================================================================

void Scene::finalizeMeshes()
{
    for (Batch& b : batches_) {
        b.mesh = Mesh(b.data);
        b.data = MeshData();          // free the CPU copy
    }
}

void Scene::update(float dt)
{
    time_ += dt;
}

void Scene::render(Shader& sh, float flicker) const
{
    for (const Batch& b : batches_) {
        if (b.mesh.empty()) continue;
        const Material& m = b.material;

        if (m.albedo) m.albedo->bind(0);
        if (m.normal) m.normal->bind(1);

        sh.setInt("uMapMode", m.mapMode);
        sh.setFloat("uUVScale", m.uvScale);
        sh.setVec3("uTint", m.tint);
        sh.setFloat("uRoughness", m.roughness);
        sh.setFloat("uMetallic", m.metallic);
        sh.setVec3("uEmissive", m.emissive * (m.flickerEmissive ? flicker : 1.0f));
        sh.setFloat("uSnowCover", m.snowCover);
        sh.setFloat("uNormalStrength", m.normalStrength);

        b.mesh.draw();
    }
}

void Scene::renderShadowCasters() const
{
    for (const Batch& b : batches_)
        if (b.material.castsShadow && !b.mesh.empty())
            b.mesh.draw();
}

glm::vec3 Scene::clampToWalkable(glm::vec3 p, float r) const
{
    float best = 1e30f;
    glm::vec2 bestQ(p.x, p.z);
    for (const Rect& R : walkable_) {
        const glm::vec2 lo = R.min + glm::vec2(r), hi = R.max - glm::vec2(r);
        const glm::vec2 q(std::clamp(p.x, lo.x, hi.x), std::clamp(p.z, lo.y, hi.y));
        const float d = glm::length(q - glm::vec2(p.x, p.z));
        if (d < best) { best = d; bestQ = q; }
    }
    p.x = bestQ.x;
    p.z = bestQ.y;
    return p;
}

glm::vec3 Scene::collide(glm::vec3 p, float r) const
{
    p = clampToWalkable(p, r);

    for (const Circle& c : circles_) {
        glm::vec2 d(p.x - c.c.x, p.z - c.c.y);
        const float dist = glm::length(d);
        const float minDist = c.r + r;
        if (dist < minDist) {
            d = (dist > 1e-4f) ? d / dist : glm::vec2(1.0f, 0.0f);
            p.x = c.c.x + d.x * minDist;
            p.z = c.c.y + d.y * minDist;
        }
    }

    for (const Box& b : boxes_) {
        const glm::vec2 closest(std::clamp(p.x, b.min.x, b.max.x), std::clamp(p.z, b.min.y, b.max.y));
        glm::vec2 d(p.x - closest.x, p.z - closest.y);
        const float dist = glm::length(d);
        if (dist < r) {
            if (dist > 1e-4f) {
                d /= dist;
                p.x = closest.x + d.x * r;
                p.z = closest.y + d.y * r;
            } else {
                p.x = b.max.x + r;      // standing exactly inside: just shove out to one side
            }
        }
    }

    // props may push us into a wall: clamp once more
    return clampToWalkable(p, r);
}

// ---------------------------------------------------------------------------------------------
// ray casting (bullets)
// ---------------------------------------------------------------------------------------------

bool Scene::raycast(const glm::vec3& o, const glm::vec3& d, float maxDist, RayHit& out) const
{
    float bestT = maxDist;
    bool found = false;

    auto consider = [&](float t, const glm::vec3& n, Surface s) {
        if (t > 1e-4f && t < bestT && glm::dot(n, d) < 0.0f) {
            bestT = t;
            out.position = o + d * t;
            out.normal = n;
            out.surface = s;
            out.distance = t;
            found = true;
        }
    };

    // ground (alley, start street, far road)
    if (d.y < -1e-5f) {
        const float t = -o.y / d.y;
        const glm::vec3 p = o + d * t;
        for (const Rect& R : groundRects_)
            if (p.x >= R.min.x && p.x <= R.max.x && p.z >= R.min.y && p.z <= R.max.y) {
                consider(t, glm::vec3(0, 1, 0), Surface::Cobble);
                break;
            }
    }

    // house fronts
    for (const Facade& f : facades_) {
        const float denom = glm::dot(d, f.normal);
        if (denom > -1e-6f) continue;
        const float t = glm::dot(f.origin - o, f.normal) / denom;
        if (t <= 0.0f) continue;
        const glm::vec3 p = o + d * t;
        if (p.y >= 0.0f && p.y <= f.height + 0.65f && std::fabs(glm::dot(p - f.origin, f.along)) <= f.halfWidth)
            consider(t, f.normal, Surface::Brick);
    }

    // crates, bench, barrow
    for (const HitBox& b : hitBoxes_) {
        float tmin = 0.0f, tmax = bestT;
        glm::vec3 n(0.0f);
        bool ok = true;
        for (int i = 0; i < 3 && ok; ++i) {
            if (std::fabs(d[i]) < 1e-8f) {
                if (o[i] < b.min[i] || o[i] > b.max[i]) ok = false;
            } else {
                float t1 = (b.min[i] - o[i]) / d[i];
                float t2 = (b.max[i] - o[i]) / d[i];
                float sign = -1.0f;                        // entering through the min face -> normal points to -axis
                if (t1 > t2) { std::swap(t1, t2); sign = 1.0f; }
                if (t1 > tmin) { tmin = t1; n = glm::vec3(0.0f); n[i] = sign; }
                tmax = std::min(tmax, t2);
                if (tmin > tmax) ok = false;
            }
        }
        if (ok) consider(tmin, n, b.surface);
    }

    // barrels (vertical cylinders)
    for (const HitCylinder& c : hitCylinders_) {
        const float a = d.x * d.x + d.z * d.z;
        if (a < 1e-8f) continue;
        const float ox = o.x - c.c.x, oz = o.z - c.c.y;
        const float b = 2.0f * (ox * d.x + oz * d.z);
        const float cc = ox * ox + oz * oz - c.r * c.r;
        const float disc = b * b - 4.0f * a * cc;
        if (disc < 0.0f) continue;
        const float t = (-b - std::sqrt(disc)) / (2.0f * a);
        const glm::vec3 p = o + d * t;
        if (p.y >= 0.0f && p.y <= c.h)
            consider(t, glm::normalize(glm::vec3(p.x - c.c.x, 0.0f, p.z - c.c.y)), c.surface);
    }

    return found;
}
