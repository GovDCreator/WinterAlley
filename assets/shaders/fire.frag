#version 330 core
#include "common.glsl"
#include "shadow.glsl"

in vec2  vCorner;
in vec4  vData;       // x = life 0..1, y = temperature, z = rotation, w = seed
in vec3  vLit;
in vec3  vWorld;
in float vViewDist;

out vec4 FragColor;

uniform int uKind;    // 1 flame, 2 smoke, 3 spark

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

// black-body-ish ramp: red -> orange -> yellow -> white-hot
vec3 flameRamp(float t)
{
    vec3 red    = vec3(0.70, 0.07, 0.02);
    vec3 orange = vec3(1.00, 0.36, 0.05);
    vec3 yellow = vec3(1.00, 0.76, 0.24);
    vec3 white  = vec3(1.00, 0.94, 0.70);
    vec3 c = mix(red, orange, smoothstep(0.0, 0.40, t));
    c = mix(c, yellow, smoothstep(0.35, 0.75, t));
    c = mix(c, white,  smoothstep(0.80, 1.00, t));
    return c;
}

void main()
{
    float life = vData.x;
    float temp = vData.y;
    float seed = vData.w;
    float r = length(vCorner);
    if (r > 1.0) discard;

    float nearFade = smoothstep(0.2, 0.9, vViewDist);

    if (uKind == 1)                       // ---------------- flame (additive)
    {
        float n = vnoise(vCorner * 3.0 + vec2(seed * 17.0, -uTime * 3.5 + seed * 9.0));
        float d = r + (n - 0.5) * 0.55 + 0.20 * vCorner.y;      // licking, upward-skewed shape
        float shape = smoothstep(1.0, 0.0, d);
        shape *= shape;

        float t    = clamp(temp * (1.0 - life * 0.9), 0.0, 1.0);
        float fade = smoothstep(0.0, 0.08, life) * (1.0 - smoothstep(0.5, 1.0, life));
        vec3  col  = flameRamp(t) * (0.9 + 1.25 * t);

        FragColor = vec4(col, shape * fade * 0.40 * nearFade);
    }
    else if (uKind == 2)                  // ---------------- smoke (alpha blended)
    {
        float n = vnoise(vCorner * 2.5 + seed * 31.0 + uTime * 0.15);
        float shape = smoothstep(1.0, 0.1, r + (n - 0.5) * 0.6);
        float fade  = smoothstep(0.0, 0.15, life) * (1.0 - smoothstep(0.4, 1.0, life));

        // temp doubles as "albedo" for smoke: 0 = dark wood smoke, 1 = pale gunpowder smoke.
        // The puff is lit by the real point lights (fire, muzzle flash), so it is invisible in the dark.
        float albedo = mix(0.10, 0.55, temp);
        vec3 irradiance = vec3(0.004);
        for (int i = 0; i < uNumLights; ++i)
        {
            float shadow = 1.0;
            if (i == 0)
                shadow = pointShadow(vWorld, normalize(uLightPos[0] - vWorld), 4);
            irradiance += uLightColor[i] * lightAtten(i, vWorld) * shadow;
        }
        vec3 col = albedo * irradiance * 0.35;
        col += vec3(1.0, 0.42, 0.12) * 0.5 * pow(1.0 - life, 3.0) * (1.0 - temp);   // glow near the flames

        float f = fogAmount(vWorld);
        col = mix(col, uFogColor, f);

        FragColor = vec4(col, shape * fade * mix(0.14, 0.30, smoothstep(0.0, 0.5, temp)) * (1.0 - f * 0.5) * nearFade);
    }
    else                                  // ---------------- spark (additive)
    {
        float s = smoothstep(1.0, 0.0, r);
        s *= s;
        float flick = 0.6 + 0.4 * sin(uTime * 40.0 + seed * 100.0);
        float fade  = 1.0 - smoothstep(0.6, 1.0, life);
        vec3 col = mix(vec3(1.0, 0.35, 0.05), vec3(1.0, 0.80, 0.35), temp) * 5.0 * flick;

        FragColor = vec4(col, s * fade * nearFade);
    }
}
