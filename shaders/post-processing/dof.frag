#version 410 core
in VS_OUT {
    vec2 TexCoord;
} fs_in;

uniform sampler2D screenTexture;
uniform sampler2D sceneDepth;
uniform float nearPlane;
uniform float farPlane;
uniform float focusDistance;
uniform float blurRadius;
out vec4 fragColor;

float viewDepth(vec2 uv) {
    float depth = textureLod(sceneDepth, uv, 0.0).r;
    return nearPlane * farPlane / mix(farPlane, nearPlane, depth);
}

float circleRadius(float z) {
    return blurRadius * min(abs(1.0 - focusDistance / z), 1.0);
}

void main() {
    vec2 uv = fs_in.TexCoord;
    float z = viewDepth(uv);
    float radius = circleRadius(z);
    vec4 center = texture(screenTexture, uv);
    if (radius < 0.5) {
        fragColor = center;
        return;
    }

    vec2 pixel = 1.0 / vec2(textureSize(screenTexture, 0));
    vec3 sum = center.rgb;
    float total = 1.0;
    // Uniform disk sampling with the golden angle.
    for (int i = 1; i <= 32; ++i) {
        float angle = float(i) * 2.39996323;
        float dist = radius * sqrt(float(i) / 32.0);
        vec2 tap = uv + vec2(cos(angle), sin(angle)) * dist * pixel;
        tap = clamp(tap, pixel * 0.5, 1.0 - pixel * 0.5);
        float sampleZ = viewDepth(tap);
        // Keep sharp foreground silhouettes out of distant blur.
        float weight = sampleZ < z
            ? smoothstep(dist - 0.5, dist + 0.5, circleRadius(sampleZ))
            : 1.0;
        sum += textureLod(screenTexture, tap, 0.0).rgb * weight;
        total += weight;
    }
    fragColor = vec4(sum / total, center.a);
}
