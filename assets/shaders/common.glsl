// common.glsl - pulled in with  #include "common.glsl"  (handled by Shader.cpp)
// Point lights + fog + analytic "volumetric" light scattering shared by every shader.

#define MAX_LIGHTS 12

uniform int   uNumLights;
uniform vec3  uLightPos[MAX_LIGHTS];
uniform vec3  uLightColor[MAX_LIGHTS];   // radiance = colour * intensity (HDR)
uniform float uLightRange[MAX_LIGHTS];

uniform vec3  uCamPos;
uniform float uTime;

uniform vec3  uFogColor;
uniform float uFogDensity;
uniform float uFogHeightFalloff;
uniform float uScatter;

// Inverse-square falloff with a smooth window so lights have a finite range.
float lightAtten(int i, vec3 p)
{
    float d = length(uLightPos[i] - p);
    float x = clamp(d / uLightRange[i], 0.0, 1.0);
    float w = 1.0 - x * x * x * x;
    w *= w;
    return w / (d * d + 0.6);
}

// Fog is thicker near the ground (cold air pooling in the alley).
float fogDensityAt(vec3 worldPos)
{
    float h = 0.5 * (max(uCamPos.y, 0.0) + max(worldPos.y, 0.0));
    return uFogDensity * (0.55 + 0.9 * exp(-uFogHeightFalloff * h));
}

float fogAmount(vec3 worldPos)
{
    float dist = length(worldPos - uCamPos);
    return 1.0 - exp(-fogDensityAt(worldPos) * dist);
}

// Light in-scattered towards the eye along a view ray of length 'dist'.
// For a point light the integral of 1/r^2 along the ray has a closed form (atan),
// so lamps and the fire get soft halos inside the fog without ray marching.
vec3 fogScatter(vec3 dir, float dist, float dens)
{
    vec3 acc = vec3(0.0);
    for (int i = 0; i < uNumLights; ++i)
    {
        vec3  pc = uLightPos[i] - uCamPos;
        float t0 = dot(pc, dir);
        // Clip the integration to the intersection of the view ray and light sphere.
        float r = max(uLightRange[i], 1e-4);
        float h2 = max(dot(pc, pc) - t0 * t0, 0.0);
        if (h2 >= r * r) continue;
        float halfChord = sqrt(r * r - h2);
        float lo = max(0.0, t0 - halfChord);
        float hi = min(dist, t0 + halfChord);
        if (hi <= lo) continue;
        float h = sqrt(h2 + 0.6);
        float I = (atan((hi - t0) / h) - atan((lo - t0) / h)) / h;
        // Smoothly fade grazing rays, and attenuate fog between the light and eye.
        float closest = clamp(t0, lo, hi);
        float x2 = clamp((h2 + (closest - t0) * (closest - t0)) / (r * r), 0.0, 1.0);
        float window = 1.0 - x2 * x2;
        acc += uLightColor[i] * max(I, 0.0) * window * window * exp(-dens * lo);
    }
    return acc * dens * uScatter;
}

vec3 applyFog(vec3 color, vec3 worldPos)
{
    vec3  d    = worldPos - uCamPos;
    float dist = length(d);
    vec3  dir  = d / max(dist, 1e-4);
    float dens = fogDensityAt(worldPos);
    float f    = 1.0 - exp(-dens * dist);
    return mix(color, uFogColor, f) + fogScatter(dir, dist, dens) * (1.0 - 0.5 * f);
}
