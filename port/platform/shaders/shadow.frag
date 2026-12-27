#version 450
// The sun's map's fragment shader for Vulkan, gfx.c's SHADOW_FS_SRC the same in GLSL: only depths are written, and a picture's clear
// texels cast nothing. make.sh compiles it to SPIR-V, shadow_frag.h.
layout(set = 2, binding = 0) uniform sampler2D tex;
layout(set = 3, binding = 0) uniform U {
    vec4 u_mode;
};
// Mesa's software Vulkan makes a shader again each time a uniform that an "if" goes by is set, at every draw, and keeps them all: seconds
// a picture, and its memory grew till it was killed. So those come by way of the pixel's place, which adds nothing to them.
vec4 mode;
layout(location = 0) in vec2 v_uv;

void main() {
    float none = min(gl_FragCoord.x, 0.0);
    mode = u_mode + none;
    if (mode.y > 0.5 && texture(tex, v_uv).a < 0.5) {
        discard;
    }
}
