#version 410 core
in VS_OUT
{
    vec2 TexCoord;
} fs_in;

uniform sampler2D brightTexture;
uniform float haloRadius; // in units of screen height

const int GHOST_COUNT = 6;

// A light at offset s from the screen center produces a ghost at -s / scale.
const float ghostScales[GHOST_COUNT] = float[](0.7, 1.4, 2.6, 4.5, -3.0, -1.8);
const vec3 ghostTints[GHOST_COUNT] = vec3[](
    vec3(0.16, 0.22, 0.32),
    vec3(0.30, 0.22, 0.14),
    vec3(0.16, 0.32, 0.22),
    vec3(0.34, 0.26, 0.16),
    vec3(0.18, 0.22, 0.36),
    vec3(0.28, 0.16, 0.26)
);
const float HALO_STRENGTH = 0.4;
const float CHROMATIC_SHIFT = 0.008;

out vec4 fragColor;

// Fades out lights close to the screen border, which also rejects samples outside of it.
float borderFade(vec2 uv) {
    vec2 edge = smoothstep(vec2(0.0), vec2(0.1), min(uv, 1.0 - uv));
    return edge.x * edge.y;
}

vec3 sampleBright(vec2 uv, vec2 shift) {
    vec3 color = vec3(
        texture(brightTexture, uv - shift).r,
        texture(brightTexture, uv).g,
        texture(brightTexture, uv + shift).b
    );
    return color * borderFade(uv);
}

void main() {
    vec2 size = vec2(textureSize(brightTexture, 0));
    vec2 aspect = vec2(size.x / size.y, 1.0);

    // Offset from the center, mirrored: flares appear opposite to the light.
    vec2 mirrored = 0.5 - fs_in.TexCoord;
    vec2 centered = mirrored * aspect;
    vec2 direction = centered / max(length(centered), 1e-4) / aspect;
    vec2 shift = direction * CHROMATIC_SHIFT;

    vec3 result = vec3(0.0);
    for (int i = 0; i < GHOST_COUNT; ++i) {
        result += sampleBright(0.5 + mirrored * ghostScales[i], shift) * ghostTints[i];
    }

    result += sampleBright(0.5 + mirrored - direction * haloRadius, shift * 2.0) * HALO_STRENGTH;

    fragColor = vec4(result, 1.0);
}
