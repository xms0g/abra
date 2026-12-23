#version 410 core
in VS_OUT
{
    vec2 TexCoord;
} fs_in;

uniform sampler2D screenTexture;
uniform float intensity;
uniform float radius;

out vec4 fragColor;

void main() {
    vec4 color = texture(screenTexture, fs_in.TexCoord);

    // Distance from the screen center, normalized to 1.0 at the corners.
    float dist = length(fs_in.TexCoord - 0.5) * 1.41421356;
    float falloff = smoothstep(radius, 1.0, dist);

    fragColor = vec4(color.rgb * (1.0 - intensity * falloff), color.a);
}
