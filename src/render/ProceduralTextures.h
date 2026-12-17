#pragma once
#include "render/Texture.h"

// All surface textures are generated in code at start-up (no image files needed):
// every set is a tileable albedo map (sRGB) plus a normal map whose alpha channel stores roughness.
namespace ProceduralTextures {

struct TexturePair {
    Texture albedo;
    Texture normal;     // rgb = tangent-space normal, a = roughness
};

TexturePair brick();        // 4 x 12 bricks per tile = 0.9 m x 0.9 m, soot-stained
TexturePair cobblestone();  // 8 x 8 voronoi stones, wet patches (low roughness)
TexturePair wood();         // 4 vertical planks
TexturePair rustMetal();    // painted iron with rust streaks
TexturePair snow();         // fine sparkly noise

} // namespace ProceduralTextures
