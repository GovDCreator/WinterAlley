#version 330 core

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uScene;
uniform float uThreshold;

// Bright-pass: keep only HDR energy above the threshold (fire, lamps, lit windows, sparks).
void main()
{
    vec3 c = min(texture(uScene, vUV).rgb, vec3(24.0));     // clamp fireflies
    float l = max(max(c.r, c.g), c.b);
    float k = max(l - uThreshold, 0.0) / max(l, 1e-4);
    FragColor = vec4(c * k, 1.0);
}
