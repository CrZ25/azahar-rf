#version 450
// SPDX-License-Identifier: GPL-3.0-or-later
layout(set = 0, binding = 0, std140) uniform UBO {
    mat4 MVP;
    vec4 OriginalSize;
    uint FrameCount;
} global;

#pragma stage vertex
layout(location = 0) in vec4 Position;
layout(location = 1) in vec2 TexCoord;
layout(location = 0) out vec2 vTexCoord;
void main() {
    gl_Position = global.MVP * Position;
    vTexCoord = TexCoord;
}

#pragma stage fragment
layout(location = 0) in vec2 vTexCoord;
layout(location = 0) out vec4 FragColor;
layout(set = 0, binding = 1) uniform sampler2D Original;
layout(set = 0, binding = 2) uniform sampler2D OriginalHistory1;

// Work in native 3DS pixel units, independent of internal resolution.
vec2 unitPixel() {
    return 1.0 / (global.OriginalSize.x >= global.OriginalSize.y ?
                  vec2(400.0, 240.0) : vec2(240.0, 400.0));
}
float difference(vec2 p, vec2 motion) {
    vec2 a = p - motion * 0.5, b = p + motion * 0.5;
    if (any(lessThan(min(a,b), vec2(0.0))) || any(greaterThan(max(a,b), vec2(1.0))))
        return 1.0;
    return dot(abs(texture(OriginalHistory1, a).rgb - texture(Original, b).rgb),
               vec3(0.299, 0.587, 0.114));
}
float cost(vec2 p, vec2 motion, vec2 pixel) {
    vec2 d = pixel * 2.0;
    return (difference(p, motion)*2.0 +
            difference(p + vec2(d.x,0), motion) + difference(p - vec2(d.x,0), motion) +
            difference(p + vec2(0,d.y), motion) + difference(p - vec2(0,d.y), motion))/6.0;
}
void main() {
    vec2 px = unitPixel();
    vec2 best = vec2(0.0);
    float stationary = cost(vTexCoord, best, px);
    if (global.FrameCount < 2u || stationary < 0.015) {
        FragColor = vec4(0.5, 0.5, 0.0, 1.0);
        return;
    }
    float bestCost = stationary;
    // Hierarchical 8,4,2,1-pixel search, capped at 15 native pixels.
    for (int stepSize = 8; stepSize >= 1; stepSize /= 2) {
        vec2 center = best;
        for (int y = -1; y <= 1; ++y) {
            for (int x = -1; x <= 1; ++x) {
                vec2 candidate = clamp(center + vec2(x,y)*float(stepSize), -15.0, 15.0);
                float score = cost(vTexCoord, candidate*px, px) + length(candidate)*0.0008;
                if (score < bestCost) {
                    best = candidate;
                    bestCost = score;
                }
            }
        }
    }
    // Reject scene cuts, occlusion and ambiguous blocks instead of ghosting them.
    float confidence = smoothstep(0.015, 0.07, stationary-bestCost) *
                       (1.0-smoothstep(0.05, 0.14, bestCost));
    FragColor = vec4(best/30.0+0.5, confidence, 1.0);
}
