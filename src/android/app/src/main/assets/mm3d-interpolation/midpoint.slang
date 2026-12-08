#version 450
// SPDX-License-Identifier: GPL-3.0-or-later
layout(set = 0, binding = 0, std140) uniform UBO {
    mat4 MVP;
    vec4 OriginalSize;
    uint FrameCount;
    uint CurrentSubFrame;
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
layout(set = 0, binding = 3) uniform sampler2D Source;
void main() {
    vec3 current = texture(Original, vTexCoord).rgb;
    if (global.CurrentSubFrame != 2u || global.FrameCount < 2u) {
        FragColor = vec4(current, 1.0);
        return;
    }
    vec3 flow = texture(Source, vTexCoord).rgb;
    vec2 px = 1.0/(global.OriginalSize.x >= global.OriginalSize.y ?
                  vec2(400.0,240.0) : vec2(240.0,400.0));
    vec2 halfMotion = (flow.xy-0.5)*15.0*px;
    vec2 a = vTexCoord-halfMotion, b = vTexCoord+halfMotion;
    // Keep the native image at the borders, including the filter footprint.
    vec2 edge = max(px, 0.5 / global.OriginalSize.xy);
    if (flow.z < 0.2 || any(lessThanEqual(min(a,b), edge)) ||
        any(greaterThanEqual(max(a,b), 1.0-edge))) {
        FragColor = vec4(current, 1.0);
        return;
    }
    vec3 oldWarped = texture(OriginalHistory1, a).rgb;
    vec3 newWarped = texture(Original, b).rgb;
    float residual = dot(abs(oldWarped-newWarped), vec3(0.299,0.587,0.114));
    float trust = smoothstep(0.2,0.75,flow.z)*(1.0-smoothstep(0.05,0.18,residual));
    FragColor = vec4(mix(current, (oldWarped+newWarped)*0.5, trust), 1.0);
}
