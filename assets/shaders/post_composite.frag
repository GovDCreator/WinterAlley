#version 330 core

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uScene;
uniform sampler2D uBloom0;   // half resolution, tight glow
uniform sampler2D uBloom1;   // quarter resolution, wide glow

uniform int   uBloomOn;
uniform float uBloomStrength;
uniform float uExposure;
uniform float uVignette;
uniform float uTime;
uniform vec2  uResolution;

// ACES filmic curve (Narkowicz fit)
vec3 aces(vec3 x)
{
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

float hash12(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void main()
{
    vec3 c = texture(uScene, vUV).rgb;

    if (uBloomOn != 0)
        c += (texture(uBloom0, vUV).rgb * 0.6 + texture(uBloom1, vUV).rgb * 1.0) * uBloomStrength;

    c *= uExposure;

    // gentle cold grade in the shadows, keeps the warm lights warm
    float luma = dot(c, vec3(0.2126, 0.7152, 0.0722));
    c *= mix(vec3(0.90, 0.98, 1.12), vec3(1.0), smoothstep(0.0, 0.6, luma));

    c = aces(c);

    // vignette
    vec2 q = vUV - 0.5;
    c *= 1.0 - uVignette * smoothstep(0.30, 0.75, length(q));

    // film grain (hides banding in the dark fog gradients)
    c += (hash12(vUV * uResolution + fract(uTime) * 91.7) - 0.5) * 0.015;

    c = pow(max(c, 0.0), vec3(1.0 / 2.2));       // gamma correction
    FragColor = vec4(c, 1.0);
}
