#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aUV;
layout(location = 2) in float aSeed;

uniform mat4 uViewProj;

out vec3  vWorld;
out vec2  vUV;
out float vSeed;

void main()
{
    vWorld = aPos;
    vUV = aUV;
    vSeed = aSeed;
    gl_Position = uViewProj * vec4(aPos, 1.0);
}
