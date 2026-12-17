#version 330 core

in vec3 vWorld;

uniform vec3  uLightPos;
uniform float uFar;

out float FragDistance;

// store the distance to the light (0..1 of the light's range) in the cube map
void main()
{
    FragDistance = length(vWorld - uLightPos) / uFar;
}
