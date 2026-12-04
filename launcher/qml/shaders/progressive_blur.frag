// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04 by Arin Launcher Contributors for the progressive grid backdrop.

#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 texelSize;
    vec2 direction;
    float maxRadius;
    float fadeStart;
    float fadeEnd;
    float yCoordScale;
    float sampleYScale;
    float topTintAlpha;
    vec4 tintColor;
};

layout(binding = 1) uniform sampler2D source;

float smootherstep(float u)
{
    return u * u * u * (u * (u * 6.0 - 15.0) + 10.0);
}

void main()
{
    float v = qt_TexCoord0.y * yCoordScale;
    float u = clamp((v - fadeStart) / max(0.0001, fadeEnd - fadeStart), 0.0, 1.0);
    float strength = 1.0 - smootherstep(u);
    vec2 uv = vec2(qt_TexCoord0.x, qt_TexCoord0.y * sampleYScale);

    vec4 blurred;
    if (strength <= 0.001) {
        blurred = texture(source, uv);
    } else {
        float sigma = max(0.001, maxRadius * strength);
        float stepPx = (2.6 * sigma) / 8.0;
        float weightSum = 0.0;
        blurred = vec4(0.0);
        for (int k = -8; k <= 8; ++k) {
            float offsetPx = float(k) * stepPx;
            float weight = exp(-0.5 * (offsetPx * offsetPx) / (sigma * sigma));
            vec2 sampleUv = clamp(uv + direction * texelSize * offsetPx, vec2(0.0), vec2(1.0));
            blurred += texture(source, sampleUv) * weight;
            weightSum += weight;
        }
        blurred /= weightSum;
    }

    float tintA = topTintAlpha * (strength * strength);
    vec4 tintPremul = vec4(tintColor.rgb * tintA, tintA);
    vec4 result = tintPremul + blurred * (1.0 - tintA);

    // The vertical pass overlays the live grid. Fade its coverage as the kernel
    // collapses so even a translucent source joins the live grid without a seam.
    float coverage = direction.y == 0.0 ? 1.0 : smootherstep(clamp(strength / 0.08, 0.0, 1.0));
    fragColor = result * (qt_Opacity * coverage);
}
