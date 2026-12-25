#version 410 core
in VS_OUT
{
    vec2 TexCoord;
} fs_in;

#define KERNEL_SIZE 9

uniform sampler2D screenTexture;
uniform float kernel[KERNEL_SIZE];

const float offset = 1.0 / 500.0;

const vec2 offsets[KERNEL_SIZE] = vec2[](
    vec2(-offset,  offset), // top-left
    vec2( 0.0f,    offset), // top-center
    vec2( offset,  offset), // top-right
    vec2(-offset,  0.0f),   // center-left
    vec2( 0.0f,    0.0f),   // center-center
    vec2( offset,  0.0f),   // center-right
    vec2(-offset, -offset), // bottom-left
    vec2( 0.0f,   -offset), // bottom-center
    vec2( offset, -offset)  // bottom-right
);

out vec4 fragColor;

void main() {
    vec3 sampleTex[KERNEL_SIZE];
    for(int i = 0; i < KERNEL_SIZE; ++i) {
        sampleTex[i] = vec3(texture(screenTexture, fs_in.TexCoord.st + offsets[i]));
    }

    vec3 col = vec3(0.0);
    for(int i = 0; i < KERNEL_SIZE; ++i)
        col += sampleTex[i] * kernel[i];

    fragColor = vec4(col, 1.0);
}
