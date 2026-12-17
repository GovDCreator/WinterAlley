#version 330 core

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uImage;
uniform vec2 uDir;          // (1,0) horizontal, (0,1) vertical

const float W[5] = float[5](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main()
{
    vec2 ts = 1.0 / vec2(textureSize(uImage, 0));
    vec3 r = texture(uImage, vUV).rgb * W[0];
    for (int i = 1; i < 5; ++i)
    {
        vec2 o = uDir * ts * float(i);
        r += texture(uImage, vUV + o).rgb * W[i];
        r += texture(uImage, vUV - o).rgb * W[i];
    }
    FragColor = vec4(r, 1.0);
}
