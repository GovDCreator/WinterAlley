#version 330 core

layout(location = 0) in vec3 aPos;

uniform mat4 uViewProj;     // one of the six cube faces, seen from the light
uniform mat4 uModel;        // identity for the baked alley; set per part for characters and the car

out vec3 vWorld;

void main()
{
    vec4 world = uModel * vec4(aPos, 1.0);
    vWorld = world.xyz;
    gl_Position = uViewProj * world;
}
