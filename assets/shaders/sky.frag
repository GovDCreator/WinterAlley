#version 330 core
#include "common.glsl"

in vec2 vNdc;
out vec4 FragColor;

uniform mat4 uInvViewProj;
uniform vec3 uMoonDir;       // direction TOWARDS the moon
uniform vec3 uSkyZenith;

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

float fbm(vec2 p)
{
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 4; ++i) { s += a * vnoise(p); p *= 2.03; a *= 0.5; }
    return s;
}

void main()
{
    vec4 w = uInvViewProj * vec4(vNdc, 1.0, 1.0);
    vec3 dir = normalize(w.xyz / w.w - uCamPos);

    float up = clamp(dir.y, 0.0, 1.0);
    vec3 col = mix(uFogColor * 1.8, uSkyZenith, pow(up, 0.45));

    // slow snow-cloud layer
    vec2 cuv = dir.xz / (dir.y + 0.4) * 1.6 + vec2(uTime * 0.012, uTime * 0.005);
    float c = fbm(cuv);
    col *= 0.7 + 0.6 * c;

    // moon hidden behind the clouds
    float m = max(dot(dir, normalize(uMoonDir)), 0.0);
    col += vec3(0.50, 0.60, 0.85) * (smoothstep(0.9993, 0.9998, m) * 0.5 + pow(m, 160.0) * 0.45) * (0.35 + 0.65 * c);

    // lamp / fire glow in the haze above the alley
    col += fogScatter(dir, 90.0, uFogDensity * 0.6);

    FragColor = vec4(col, 1.0);
}
