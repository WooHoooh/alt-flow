#pragma once

// GLSL sources for Alt Flow's GPU glass.
//
// The Liquid Glass lens follows Afterflow's glass::Batch pipeline and adapts the lens maths
// (superellipse SDF, the f(x) = 1 - b(ce)^(-dx-a) refraction curve and the edge glow constants)
// from OverShifted/LiquidGlass (MIT License, Copyright (c) 2026 Sepehr Kalanaki),
// https://github.com/OverShifted/LiquidGlass. The blur is a four-pass Dual Kawase chain, and
// Frosted Glass reuses the same captured, blurred backdrop without refraction. See
// THIRD_PARTY_NOTICES.md for the notice.
//
// These are GLSL ES 1.00 sources compiled through Cocos2d's CCGLProgram (the game's own shader
// loader, the same path on Windows, Apple and Android). Keep to that dialect: texture2D, no
// arrays or dynamic loops, and guarded divisions, powers and square roots. On GLSL ES the
// screen-space varyings use highp when the fragment stage supports it (mediump otherwise), and
// both stages use the same macro so the varying precision always matches at link time.

namespace aa::glass_shaders {

// ---- blur ---------------------------------------------------------------------------------------
//
// Dual Kawase blur, four passes: two downsamples (5 bilinear taps each) and two upsamples (9 taps
// each). It gives a smoother, wider frost than a wide sparse Gaussian, with 28 texture reads in
// total instead of 52. u_texel is one source texel in UV units, so the taps scale with the real
// texture size at 1x, 2x and 3x content scales. u_mode picks the pass: 0 = downsample, 1 = upsample.
// The last upsample sets u_dither to 1 for a 1/255 ordered dither that stops banding in dark tint.

inline constexpr char const* kBlurVertex = R"GLSL(
attribute vec4 a_position;
attribute vec2 a_texCoord;
#ifdef GL_ES
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#define AA_GLASS_HP highp
#else
precision mediump float;
#define AA_GLASS_HP mediump
#endif
#else
#define AA_GLASS_HP
#endif
varying AA_GLASS_HP vec2 v_uv;
void main() {
    gl_Position = vec4(a_position.xy, 0.0, 1.0);
    v_uv = a_texCoord;
}
)GLSL";

inline constexpr char const* kBlurFragment = R"GLSL(
#ifdef GL_ES
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#define AA_GLASS_HP highp
#else
precision mediump float;
#define AA_GLASS_HP mediump
#endif
#else
#define AA_GLASS_HP
#endif
varying AA_GLASS_HP vec2 v_uv;
uniform sampler2D u_texture;
uniform vec2 u_texel;   // 1.0 / source texture size in pixels
uniform float u_mode;   // 0.0 = downsample, 1.0 = upsample
uniform float u_dither; // 1.0 on the final pass only

float grain(vec2 co) {
    return fract(52.9829189 * fract(dot(co, vec2(0.06711056, 0.00583715))));
}

vec3 tapAt(vec2 uv) {
    return texture2D(u_texture, clamp(uv, vec2(0.0005), vec2(0.9995))).rgb;
}

void main() {
    vec3 col;
    if (u_mode < 0.5) {
        // Dual Kawase downsample: centre weight 4, four diagonal neighbours weight 1.
        // Offsets of half a source texel make bilinear filtering average each 2x2 block.
        vec2 h = u_texel * 0.5;
        col = tapAt(v_uv) * 4.0;
        col += tapAt(v_uv + vec2(-h.x, -h.y));
        col += tapAt(v_uv + vec2( h.x, -h.y));
        col += tapAt(v_uv + vec2(-h.x,  h.y));
        col += tapAt(v_uv + vec2( h.x,  h.y));
        col *= 0.125;
    } else {
        // Dual Kawase upsample: 9-tap tent (4 centre, 8, 4) over the lower-resolution source.
        // It spans one source texel each way, a little wider than the half-texel variants, for
        // a smooth frosted spread without extra passes.
        vec2 t = u_texel;
        vec3 sum = tapAt(v_uv) * 4.0;
        sum += (tapAt(v_uv + vec2(-t.x, 0.0)) + tapAt(v_uv + vec2(t.x, 0.0))) * 2.0;
        sum += (tapAt(v_uv + vec2(0.0, -t.y)) + tapAt(v_uv + vec2(0.0, t.y))) * 2.0;
        sum += tapAt(v_uv + vec2(-t.x, -t.y));
        sum += tapAt(v_uv + vec2( t.x, -t.y));
        sum += tapAt(v_uv + vec2(-t.x,  t.y));
        sum += tapAt(v_uv + vec2( t.x,  t.y));
        col = sum * 0.0625;
    }
    if (u_dither > 0.5) {
        col += (grain(gl_FragCoord.xy) - 0.5) * (1.0 / 255.0);
    }
    gl_FragColor = vec4(clamp(col, 0.0, 1.0), 1.0);
}
)GLSL";

// ---- glass lens ---------------------------------------------------------------------------------

inline constexpr char const* kLensVertex = R"GLSL(
attribute vec4 a_position;
#ifdef GL_ES
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#define AA_GLASS_HP highp
#else
precision mediump float;
#define AA_GLASS_HP mediump
#endif
#else
#define AA_GLASS_HP
#endif
uniform vec2 u_origin;
uniform AA_GLASS_HP vec2 u_size;
varying AA_GLASS_HP vec2 v_local;
varying AA_GLASS_HP vec2 v_screen;
varying AA_GLASS_HP vec2 v_center;
void main() {
    vec4 pos = CC_MVPMatrix * vec4(a_position.xy, 0.0, 1.0);
    gl_Position = pos;
    v_local = a_position.xy - u_origin;
    float w = abs(pos.w) > 0.00001 ? pos.w : 0.00001;
    v_screen = pos.xy / w * 0.5 + 0.5;
    vec4 c = CC_MVPMatrix * vec4(u_origin + u_size * 0.5, 0.0, 1.0);
    float cw = abs(c.w) > 0.00001 ? c.w : 0.00001;
    v_center = c.xy / cw * 0.5 + 0.5;
}
)GLSL";

// The glass surface. u_frost picks the look:
//
//   Liquid Glass (u_frost < 0.5): the Afterflow lens. A rounded superellipse (n = 3), a normal
//   from the SDF, a gentle refraction toward the rim (capped at 12 local points so the centre
//   stays clear), two extra backdrop samples for RGB dispersion strictly along the rounded rim
//   and lit corners, the pointer-steered edge light, the accent tint, a crisp top-left cut-glass
//   rim (about 1.5 physical pixels wide) and a soft inner sheen/gloss.
//
//   Frosted Glass (u_frost >= 0.5): the same rounded SDF and blurred backdrop, sampled straight
//   with a slight zoom (no refraction and no dispersion). A light desaturation and milky wash,
//   stronger dimming of bright backdrop areas for readable light text, a soft top sheen, very
//   fine static grain, the same floor/tint mix and lift, and the same directional top-left
//   cut-glass rim and inner sheen.
//
// u_look.x is an extra rim boost (hover/press, normally 0); u_look.y is a small additive lift.
// u_border holds the shape border colour and alpha; the rim uses it so the panel can choose the
// border strength. u_pixel is physical pixels per local unit, so the rim and anti-aliasing stay
// sharp on every screen scale.

inline constexpr char const* kLensFragment = R"GLSL(
#ifdef GL_ES
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#define AA_GLASS_HP highp
#else
precision mediump float;
#define AA_GLASS_HP mediump
#endif
#else
#define AA_GLASS_HP
#endif
varying AA_GLASS_HP vec2 v_local;
varying AA_GLASS_HP vec2 v_screen;
varying AA_GLASS_HP vec2 v_center;
uniform sampler2D u_texture;
uniform AA_GLASS_HP vec2 u_size;
uniform float u_radius;
uniform float u_pixel;
uniform vec2 u_tintRG;
uniform vec2 u_tintBA;
uniform vec2 u_look;
uniform vec2 u_uvPerLocal;
uniform float u_adapt;
uniform float u_light;
uniform vec2 u_floorRG;
uniform float u_floorB;
uniform float u_floor;
uniform float u_frost;
uniform vec2 u_borderRG;
uniform vec2 u_borderBA;
const float POWER = 3.0;
const float A = 0.7;
const float B = 2.3;
const float C = 5.2;
const float D = 6.9;
const float GLOW_WEIGHT = 0.26;
const float GLOW_BIAS = 0.0;
const float GLOW_EDGE0 = 0.0;
const float GLOW_EDGE1 = 0.06;
// Outward normal of the top-left lit edges, normalised: (-0.55, 0.85).
const vec2 RIM_LIGHT = vec2(-0.5433, 0.8396);

float sdSuperellipse(vec2 p, float n, float r) {
    vec2 a = abs(p);
    float rn = pow(max(r, 0.001), n);
    float num = pow(a.x, n) + pow(a.y, n) - rn;
    float den = n * sqrt(pow(a.x, 2.0 * n - 2.0) + pow(a.y, 2.0 * n - 2.0)) + 0.00001;
    return num / den;
}

float sdShape(vec2 p) {
    vec2 halfSize = u_size * 0.5;
    float r = clamp(u_radius, 0.0, min(halfSize.x, halfSize.y));
    vec2 q = abs(p) - (halfSize - vec2(r));
    if (q.x > 0.0 && q.y > 0.0) return sdSuperellipse(q, POWER, r);
    return max(q.x, q.y) - r;
}

float f(float x) {
    return 1.0 - B * pow(C * 2.718281828459045, -D * x - A);
}

float grain(vec2 co) {
    return fract(52.9829189 * fract(dot(co, vec2(0.06711056, 0.00583715))));
}

vec3 backdrop(vec2 uv) {
    return texture2D(u_texture, clamp(uv, vec2(0.001), vec2(0.999))).rgb;
}

void main() {
    vec2 p = v_local - u_size * 0.5;
    float sd = sdShape(p);
    float alpha = clamp(0.5 - sd * u_pixel, 0.0, 1.0);
    if (alpha <= 0.0) discard;

    vec2 halfSize = max(u_size * 0.5, vec2(0.001));
    float halfMin = min(halfSize.x, halfSize.y);
    float innerPx = max(-sd, 0.0) * u_pixel;
    float dist = clamp(max(-sd, 0.0) / max(halfMin, 0.001), 0.0, 1.0);
    float topness = clamp(v_local.y / max(u_size.y, 0.001), 0.0, 1.0);
    vec4 tint = vec4(u_tintRG, u_tintBA);
    vec4 edge = vec4(u_borderRG, u_borderBA);

    // SDF normal, used for refraction, dispersion and the directional rim.
    float e = 0.5;
    vec2 g = vec2(sdShape(p + vec2(e, 0.0)) - sdShape(p - vec2(e, 0.0)),
                  sdShape(p + vec2(0.0, e)) - sdShape(p - vec2(0.0, e)));
    float glen = length(g);
    vec2 n = glen > 0.0001 ? g / glen : vec2(0.0);

    vec2 dir = p / max(halfSize, vec2(0.001));
    float angle = atan(dir.y, dir.x + step(length(dir), 0.0001));

    // Directional cut-glass rim: bright along the top and left edges and their rounded corners,
    // almost gone on the bottom and right. rimBand is about 1.5 physical pixels wide.
    float rimFacing = clamp(dot(n, RIM_LIGHT), 0.0, 1.0);
    float rimDir = smoothstep(0.08, 0.85, rimFacing);
    float rimBand = 1.0 - smoothstep(0.35, 1.55, innerPx);
    float rimGain = clamp(edge.a * 1.6 + 0.06 + u_look.x, 0.06, 0.55);
    vec3 rimColor = edge.rgb;
    float gloss = pow(rimFacing, 5.0) * exp(-innerPx * 0.11);

    vec3 col;
    if (u_frost < 0.5) {
        // Liquid Glass: subtle organic edge refraction, then RGB dispersion only near the rim.
        float bend = pow(clamp(f(dist), 0.0, 1.0), 1.08);
        float bevel = smoothstep(0.0, 0.04, dist);
        float push = min((1.0 - bend) * halfMin * 0.62, 12.0) * bevel;
        float zoom = mix(0.94, 1.0, clamp((max(u_size.x, u_size.y) - 120.0) / 300.0, 0.0, 1.0));
        vec2 uv = v_screen + (v_screen - v_center) * (zoom - 1.0) - n * push * u_uvPerLocal;
        uv = clamp(uv, vec2(0.001), vec2(0.999));

        vec3 mid = backdrop(uv);
        float dispMask = 1.0 - smoothstep(1.0, 16.0, innerPx);
        float fringe = dispMask * (0.35 + 0.65 * rimDir);
        vec2 shift = n * fringe * 1.35 * u_uvPerLocal;
        vec3 disp = vec3(backdrop(uv + shift).r, mid.g, backdrop(uv - shift).b);
        col = mix(mid, disp, fringe * 0.9);

        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        col = u_adapt > 0.0 ? col * (1.0 - 0.58 * smoothstep(0.28, 0.95, lum))
                            : mix(col, vec3(1.0), 0.55 * (1.0 - smoothstep(0.05, 0.6, lum)));
        col = mix(col, vec3(u_floorRG, u_floorB), clamp(u_floor, 0.0, 1.0));
        float glowEdge = 1.0 - smoothstep(GLOW_EDGE0, GLOW_EDGE1, dist);
        col *= 1.0 + sin(angle - u_light) * GLOW_WEIGHT * glowEdge + GLOW_BIAS;
        col = mix(col, tint.rgb, clamp(tint.a, 0.0, 1.0)) + u_look.y + (1.0 - bend) * 0.10;

        col += rimColor * rimBand * rimGain * (0.25 + 0.95 * rimDir);
        col += mix(rimColor, vec3(1.0), 0.5) * gloss * 0.10;
        col += vec3(1.0) * exp(-innerPx * 0.20) * (0.015 + 0.065 * rimDir);
    } else {
        // Frosted Glass: straight blurred backdrop, milky wash, top sheen and fine grain.
        vec2 uv = v_center + (v_screen - v_center) * 1.025;
        vec3 base = backdrop(uv);
        float lum = dot(base, vec3(0.299, 0.587, 0.114));
        base = mix(base, vec3(lum), 0.15);
        base *= 1.0 - 0.58 * smoothstep(0.24, 0.95, lum);
        base += vec3(0.028, 0.034, 0.050) * (0.30 + 0.70 * topness);
        base += (grain(gl_FragCoord.xy) - 0.5) * 0.016;
        base = mix(base, vec3(u_floorRG, u_floorB), clamp(u_floor, 0.0, 1.0));
        base = mix(base, tint.rgb, clamp(tint.a, 0.0, 1.0));
        base += u_look.y;

        base += rimColor * rimBand * rimGain * (0.22 + 0.95 * rimDir);
        base += mix(rimColor, vec3(1.0), 0.45) * exp(-innerPx * 0.18) *
                (0.012 + 0.060 * rimDir * (0.40 + 0.60 * topness));
        col = base;
    }

    gl_FragColor = vec4(max(col, vec3(0.0)), alpha);
}
)GLSL";

} // namespace aa::glass_shaders
