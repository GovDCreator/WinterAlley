#version 330 core
#include "common.glsl"
#include "shadow.glsl"

layout(location = 0) in vec2 aCorner;     // quad corner in [-1, 1]
layout(location = 1) in vec4 aPosSize;    // xyz = world position, w = radius (metres)
layout(location = 2) in vec4 aData;       // x = life 0..1, y = temperature, z = rotation, w = random seed

uniform mat4 uView;
uniform mat4 uProj;
uniform int  uKind;                       // 0 snow, 1 flame, 2 smoke, 3 spark

out vec2  vCorner;
out vec4  vData;
out vec3  vLit;
out vec3  vWorld;
out float vViewDist;

void main()
{
    vec3 right = vec3(uView[0][0], uView[1][0], uView[2][0]);
    vec3 up    = vec3(uView[0][1], uView[1][1], uView[2][1]);

    float c = cos(aData.z);
    float s = sin(aData.z);
    vec2 rc = vec2(c * aCorner.x - s * aCorner.y, s * aCorner.x + c * aCorner.y);

    vec3 world = aPosSize.xyz + (right * rc.x + up * rc.y) * aPosSize.w;

    vCorner   = aCorner;
    vData     = aData;
    vWorld    = world;
    vViewDist = length(uCamPos - aPosSize.xyz);

    // Snow is lit per flake (cheap): a faint cold glow + warm light from lamps and the fire.
    vec3 lit = vec3(0.0);
    if (uKind == 0)
    {
        lit = vec3(0.010, 0.013, 0.020);
        for (int i = 0; i < uNumLights; ++i)
        {
            float shadow = 1.0;
            if (i == 0)
                shadow = pointShadow(aPosSize.xyz, normalize(uLightPos[0] - aPosSize.xyz), 4);
            lit += uLightColor[i] * lightAtten(i, aPosSize.xyz) * 0.9 * shadow;
        }
    }
    vLit = lit;

    gl_Position = uProj * uView * vec4(world, 1.0);
}
