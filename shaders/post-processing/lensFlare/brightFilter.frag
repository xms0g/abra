#version 410 core
in VS_OUT
{
    vec2 TexCoord;
} fs_in;

uniform sampler2D screenTexture;
uniform float threshold;

// Keeps extremely bright HDR texels from turning the whole flare white.
const float MAX_BRIGHTNESS = 10.0;

out vec4 fragColor;

void main() {
    vec3 color = min(texture(screenTexture, fs_in.TexCoord).rgb, vec3(MAX_BRIGHTNESS));
    float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));

    // Soft knee ending at the threshold, so a threshold of 1.0 still works with LDR buffers.
    fragColor = vec4(color * smoothstep(threshold - 0.1, threshold, brightness), 1.0);
}
