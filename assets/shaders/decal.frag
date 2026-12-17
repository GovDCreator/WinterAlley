#version 330 core
#include "common.glsl"
#include "shadow.glsl"

in vec3  vWorld;
in vec2  vUV;
in float vSeed;

out vec4 FragColor;

float hash12(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float vnoise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash12(i), hash12(i + vec2(1, 0)), f.x),
               mix(hash12(i + vec2(0, 1)), hash12(i + vec2(1, 1)), f.x), f.y);
}

// Bullet hole: black core with a ragged, lighter crater of chipped brick / stone around it.
void main()
{
    vec2 p = vUV * 2.0 - 1.0;
    float r = length(p);
    if (r > 1.0) discard;

    float ragged = r + (vnoise(p * 5.0 + vSeed * 17.0) - 0.5) * 0.35;
    float hole = smoothstep(0.34, 0.24, ragged);
    float chip = smoothstep(1.0, 0.35, ragged);

    vec3 irradiance = vec3(0.0);
    for (int i = 0; i < uNumLights; ++i)
    {
        float shadow = 1.0;
        if (i == 0)
            shadow = pointShadow(vWorld, normalize(uLightPos[0] - vWorld), 8);
        irradiance += uLightColor[i] * lightAtten(i, vWorld) * shadow;
    }

    vec3 chipCol = vec3(0.34, 0.28, 0.23) * (0.004 + irradiance * 0.09);
    vec3 col = mix(chipCol, vec3(0.0), hole);
    col = applyFog(col, vWorld);

    float alpha = max(hole, chip * 0.55);
    FragColor = vec4(col, alpha);
}
