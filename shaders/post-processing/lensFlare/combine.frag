#version 410 core
in VS_OUT
{
    vec2 TexCoord;
} fs_in;

uniform sampler2D screenTexture;
uniform sampler2D flareTexture;
uniform float intensity;

out vec4 fragColor;

void main() {
    vec4 color = texture(screenTexture, fs_in.TexCoord);
    vec3 flare = texture(flareTexture, fs_in.TexCoord).rgb;

    fragColor = vec4(color.rgb + flare * intensity, color.a);
}
