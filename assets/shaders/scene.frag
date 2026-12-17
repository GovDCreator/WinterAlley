#version 330 core
#include "common.glsl"
#include "shadow.glsl"

in vec3 vWorld;
in vec3 vNormal;
in vec2 vUV;

out vec4 FragColor;

uniform sampler2D uAlbedo;
uniform sampler2D uNormalMap;   // rgb = tangent-space normal, a = roughness

uniform int   uMapMode;         // 0 = mesh UVs, 1 = world box-mapping + normal map, 2 = flat colour (uTint)
uniform float uUVScale;         // texture repeats per metre
uniform vec3  uTint;
uniform float uRoughness;       // multiplier (or absolute value in mode 0/2)
uniform float uMetallic;
uniform vec3  uEmissive;
uniform float uSnowCover;
uniform float uNormalStrength;

uniform vec3 uMoonDir;          // direction TOWARDS the moon
uniform vec3 uMoonColor;
uniform vec3 uAmbientSky;
uniform vec3 uAmbientGround;
uniform vec3 uFirePos;          // used to melt snow near the barrel

const float PI = 3.14159265359;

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
    float a = hash12(i);
    float b = hash12(i + vec2(1.0, 0.0));
    float c = hash12(i + vec2(0.0, 1.0));
    float d = hash12(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float D_GGX(float NdH, float a)
{
    float a2 = a * a;
    float d = NdH * NdH * (a2 - 1.0) + 1.0;
    return a2 / (PI * d * d + 1e-6);
}

float G_Schlick(float NdX, float rough)
{
    float k = (rough + 1.0) * (rough + 1.0) / 8.0;
    return NdX / (NdX * (1.0 - k) + k);
}

vec3 brdf(vec3 L, vec3 N, vec3 V, vec3 albedo, float rough, float metal, vec3 F0)
{
    vec3  H   = normalize(L + V);
    float NdL = max(dot(N, L), 0.0);
    float NdV = max(dot(N, V), 1e-3);
    float NdH = max(dot(N, H), 0.0);
    float VdH = max(dot(V, H), 0.0);

    float a = rough * rough;
    float D = D_GGX(NdH, a);
    float G = G_Schlick(NdV, rough) * G_Schlick(NdL, rough);
    vec3  F = F0 + (1.0 - F0) * pow(1.0 - VdH, 5.0);

    vec3 spec = D * G * F / (4.0 * NdV * NdL + 1e-4);
    vec3 kd   = (1.0 - F) * (1.0 - metal);
    return (kd * albedo / PI + spec) * NdL;
}

void main()
{
    vec3 V  = normalize(uCamPos - vWorld);
    vec3 Ng = normalize(vNormal);
    if (dot(Ng, V) < 0.0) Ng = -Ng;          // two-sided (barrel interior, thin geometry)

    vec3  N = Ng;
    vec3  albedo;
    float rough;

    if (uMapMode == 1)
    {
        // World-space box mapping: pick the dominant axis, so scaled cubes never stretch the texture.
        vec3 an = abs(Ng);
        vec3 T, B;
        vec2 uv;
        if (an.x >= an.y && an.x >= an.z)      { T = vec3(0, 0, 1); B = vec3(0, 1, 0); uv = vec2(vWorld.z, vWorld.y); }
        else if (an.y >= an.z)                 { T = vec3(1, 0, 0); B = vec3(0, 0, 1); uv = vec2(vWorld.x, vWorld.z); }
        else                                   { T = vec3(1, 0, 0); B = vec3(0, 1, 0); uv = vec2(vWorld.x, vWorld.y); }
        uv *= uUVScale;

        albedo = texture(uAlbedo, uv).rgb * uTint;
        vec4 nm = texture(uNormalMap, uv);
        vec3 nts = nm.xyz * 2.0 - 1.0;
        nts.xy *= uNormalStrength;
        N = normalize(T * nts.x + B * nts.y + Ng * nts.z);
        rough = nm.a * uRoughness;
    }
    else if (uMapMode == 0)
    {
        albedo = texture(uAlbedo, vUV * uUVScale).rgb * uTint;
        rough = uRoughness;
    }
    else
    {
        albedo = uTint;
        rough = uRoughness;
    }

    float metal = uMetallic;

    // ---- snow settles on upward-facing surfaces, thinner near walls' opposite side and melted by the fire
    float cover = uSnowCover * smoothstep(0.6, 0.9, Ng.y);
    cover *= 0.55 + 0.45 * vnoise(vWorld.xz * 2.5 + vWorld.y * 1.7);
    if (Ng.y > 0.9 && vWorld.y < 0.1)
        cover *= mix(0.25, 1.0, smoothstep(0.9, 2.0, abs(vWorld.x)));    // road: drifts pile up at the walls
    cover *= smoothstep(0.7, 3.2, distance(vWorld, uFirePos));            // melted around the barrel
    cover = clamp(cover, 0.0, 1.0);

    albedo = mix(albedo, vec3(0.62, 0.68, 0.78), cover);
    rough  = mix(rough, 0.85, cover);
    metal *= 1.0 - cover;
    N = normalize(mix(N, Ng, cover * 0.75));

    rough = clamp(rough, 0.07, 1.0);
    vec3 F0 = mix(vec3(0.04), albedo, metal);

    // ---- cheap fake ambient occlusion: darker near the ground
    float ao = 0.6 + 0.4 * smoothstep(0.0, 2.5, vWorld.y);

    // ---- lighting
    vec3 Lo = brdf(normalize(uMoonDir), N, V, albedo, rough, metal, F0) * uMoonColor;

    for (int i = 0; i < uNumLights; ++i)
    {
        vec3  toL = uLightPos[i] - vWorld;
        float d   = length(toL);
        vec3  L   = toL / max(d, 1e-4);
        float shadow = (i == 0) ? pointShadow(vWorld, Ng, 16) : 1.0;     // the barrel fire casts shadows
        Lo += brdf(L, N, V, albedo, rough, metal, F0) * uLightColor[i] * lightAtten(i, vWorld) * shadow;
    }

    // ambient: cold hemisphere light + faint sky reflection (matters on wet, glossy surfaces)
    vec3 hemi = mix(uAmbientGround, uAmbientSky, N.y * 0.5 + 0.5);
    vec3 ambient = hemi * albedo * (1.0 - metal) * ao;

    float NdV = max(dot(N, V), 0.0);
    vec3  R   = reflect(-V, N);
    vec3  env = mix(uAmbientGround, uAmbientSky * 2.0, R.y * 0.5 + 0.5);
    vec3  Fa  = F0 + (max(vec3(1.0 - rough), F0) - F0) * pow(1.0 - NdV, 5.0);
    ambient += env * Fa * (1.0 - rough) * ao;

    vec3 color = ambient + Lo + uEmissive;
    color = applyFog(color, vWorld);

    FragColor = vec4(color, 1.0);
}
