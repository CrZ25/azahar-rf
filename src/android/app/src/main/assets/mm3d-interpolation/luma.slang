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
void main() {
    vec2 d = 0.25 / vec2(textureSize(Original, 0));
    vec2 luma = vec2(0.0);
    for (int y = -1; y <= 1; y += 2) {
        for (int x = -1; x <= 1; x += 2) {
            vec2 p = vTexCoord + vec2(x,y)*d;
            luma += vec2(dot(texture(OriginalHistory1,p).rgb, vec3(0.299,0.587,0.114)),
                         dot(texture(Original,p).rgb, vec3(0.299,0.587,0.114)));
        }
    }
    FragColor = vec4(luma*0.25, 0.0, 1.0);
}
