#version 330 core
#include "common.glsl"

in vec2  vCorner;
in vec4  vData;
in vec3  vLit;
in vec3  vWorld;
in float vViewDist;

out vec4 FragColor;

void main()
{
    float r = length(vCorner);
    if (r > 1.0) discard;

    // soft disc with a faint six-armed modulation that rotates with the flake
    float ang  = atan(vCorner.y, vCorner.x) + vData.z;
    float star = 0.8 + 0.2 * cos(6.0 * ang);
    float a = smoothstep(1.0, 0.2, r) * star;

    a *= smoothstep(0.15, 0.8, vViewDist);       // don't pop right in front of the eye

    float f = fogAmount(vWorld);
    vec3 col = mix(vLit, uFogColor, f * 0.7);
    a *= 1.0 - f * 0.5;

    FragColor = vec4(col, a * 0.9);
}
