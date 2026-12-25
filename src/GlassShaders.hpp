#pragma once

// GLSL sources for Alt Flow's GPU glass.
//
// The Liquid Glass path follows Afterflow's glass::Batch pipeline and adapts the lens maths
// (superellipse SDF, the f(x) = 1 - b(ce)^(-dx-a) refraction curve, the edge glow constants and
// the 13-tap separable blur kernel) from OverShifted/LiquidGlass (MIT License, Copyright (c) 2026
// Sepehr Kalanaki), https://github.com/OverShifted/LiquidGlass. The Frosted Glass path reuses
// the same captured, blurred backdrop and samples it without refraction. See
// THIRD_PARTY_NOTICES.md for the notice.
//
// These are GLSL ES 1.00 sources compiled through Cocos2d's CCGLProgram (the game's own shader
// loader, the same path on Windows, Apple and Android). Keep to that dialect: texture2D, no
// arrays or dynamic loops, and guarded divisions, powers and square roots.

namespace aa::glass_shaders {

inline constexpr char const* kBlurVertex =
    "attribute vec4 a_position;\n"
    "attribute vec2 a_texCoord;\n"
    "varying vec2 v_uv;\n"
    "void main() { gl_Position = vec4(a_position.xy, 0.0, 1.0); v_uv = a_texCoord; }\n";

// 13-tap separable Gaussian, sigma 3, normalised. Six mirrored pairs plus the centre.
// u_blurStep is one tap step in UV units; six steps cover the wanted blur radius.
inline constexpr char const* kBlurFragment =
    "#ifdef GL_ES\n"
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
    "precision highp float;\n"
    "#else\n"
    "precision mediump float;\n"
    "#endif\n"
    "#endif\n"
    "varying vec2 v_uv;\n"
    "uniform sampler2D u_texture;\n"
    "uniform vec2 u_blurStep;\n"
    "void main() {\n"
    "  vec2 s = u_blurStep;\n"
    "  vec3 c = texture2D(u_texture, v_uv).rgb * 0.13702;\n"
    "  c += (texture2D(u_texture, v_uv + s * 1.0).rgb + texture2D(u_texture, v_uv - s * 1.0).rgb) * 0.12965;\n"
    "  c += (texture2D(u_texture, v_uv + s * 2.0).rgb + texture2D(u_texture, v_uv - s * 2.0).rgb) * 0.10972;\n"
    "  c += (texture2D(u_texture, v_uv + s * 3.0).rgb + texture2D(u_texture, v_uv - s * 3.0).rgb) * 0.08311;\n"
    "  c += (texture2D(u_texture, v_uv + s * 4.0).rgb + texture2D(u_texture, v_uv - s * 4.0).rgb) * 0.05633;\n"
    "  c += (texture2D(u_texture, v_uv + s * 5.0).rgb + texture2D(u_texture, v_uv - s * 5.0).rgb) * 0.03418;\n"
    "  c += (texture2D(u_texture, v_uv + s * 6.0).rgb + texture2D(u_texture, v_uv - s * 6.0).rgb) * 0.01854;\n"
    "  gl_FragColor = vec4(c, 1.0);\n"
    "}\n";

inline constexpr char const* kLensVertex =
    "attribute vec4 a_position;\n"
    "#ifdef GL_ES\n"
    "#define AA_GLASS_FLOAT mediump\n"
    "#else\n"
    "#define AA_GLASS_FLOAT\n"
    "#endif\n"
    "uniform vec2 u_origin;\n"
    "uniform AA_GLASS_FLOAT vec2 u_size;\n"
    "varying vec2 v_local;\n"
    "varying vec2 v_screen;\n"
    "varying vec2 v_center;\n"
    "void main() {\n"
    "  vec4 pos = CC_MVPMatrix * vec4(a_position.xy, 0.0, 1.0);\n"
    "  gl_Position = pos;\n"
    "  v_local = a_position.xy - u_origin;\n"
    "  v_screen = pos.xy / pos.w * 0.5 + 0.5;\n"
    "  vec4 c = CC_MVPMatrix * vec4(u_origin + u_size * 0.5, 0.0, 1.0);\n"
    "  v_center = c.xy / c.w * 0.5 + 0.5;\n"
    "}\n";

// The glass surface. u_frost picks the look:
//
//   Liquid Glass (u_frost < 0.5): the Afterflow lens. A rounded superellipse (n = 3), a normal
//   from the SDF, exponential refraction toward the rim, the backdrop zoom, a graded light at
//   the edge, the accent tint and the crisp inner rim.
//
//   Frosted Glass (u_frost >= 0.5): the same rounded SDF and blurred backdrop, sampled straight
//   with a slight zoom (no refraction). A light desaturation and milky wash, stronger dimming of
//   bright backdrop areas for readable light text, a soft sheen toward the top, very fine static
//   grain, the same floor/tint mix and lift, and a crisp rim that blends white with the shape's
//   border colour.
//
//   Christmas (u_christmas > 0.5) is not a third glass look: it is a small layer on top of
//   whichever look is picked. It adds a champagne-gold diagonal sheen and a warm crown light,
//   plus a faint icy tint toward the bottom. The blur, the capture and both programs are the
//   same; the emerald and gold colours come from the panel's shape fills and borders.
inline constexpr char const* kLensFragment =
    "#ifdef GL_ES\n"
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
    "precision highp float;\n"
    "#else\n"
    "precision mediump float;\n"
    "#endif\n"
    "#endif\n"
    "varying vec2 v_local;\n"
    "varying vec2 v_screen;\n"
    "varying vec2 v_center;\n"
    "uniform sampler2D u_texture;\n"
    "#ifdef GL_ES\n"
    "#define AA_GLASS_FLOAT mediump\n"
    "#else\n"
    "#define AA_GLASS_FLOAT\n"
    "#endif\n"
    "uniform AA_GLASS_FLOAT vec2 u_size;\n"
    "uniform float u_radius;\n"
    "uniform float u_pixel;\n"
    "uniform vec2 u_tintRG;\n"
    "uniform vec2 u_tintBA;\n"
    "uniform vec2 u_look;\n"
    "uniform vec2 u_uvPerLocal;\n"
    "uniform float u_adapt;\n"
    "uniform float u_light;\n"
    "uniform vec2 u_floorRG;\n"
    "uniform float u_floorB;\n"
    "uniform float u_floor;\n"
    "uniform float u_frost;\n"
    "uniform vec2 u_borderRG;\n"
    "uniform vec2 u_borderBA;\n"
    "uniform float u_christmas;\n"
    "const float POWER = 3.0;\n"
    "const float A = 0.7; const float B = 2.3; const float C = 5.2; const float D = 6.9; const float FPOW = 1.0;\n"
    "const float GLOW_WEIGHT = 0.3; const float GLOW_BIAS = 0.0; const float GLOW_EDGE0 = 0.0; const float GLOW_EDGE1 = 0.06;\n"
    "float sdSuperellipse(vec2 p, float n, float r) {\n"
    "  vec2 a = abs(p);\n"
    "  float num = pow(a.x, n) + pow(a.y, n) - pow(r, n);\n"
    "  float den = n * sqrt(pow(a.x, 2.0 * n - 2.0) + pow(a.y, 2.0 * n - 2.0)) + 0.00001;\n"
    "  return num / den;\n"
    "}\n"
    "float sdShape(vec2 p) {\n"
    "  vec2 q = abs(p) - (u_size * 0.5 - vec2(u_radius));\n"
    "  if (q.x > 0.0 && q.y > 0.0) return sdSuperellipse(q, POWER, u_radius);\n"
    "  return max(q.x, q.y) - u_radius;\n"
    "}\n"
    "float f(float x) { return 1.0 - B * pow(C * 2.718281828459045, -D * x - A); }\n"
    "float grain(vec2 co) { return fract(52.9829189 * fract(dot(co, vec2(0.06711056, 0.00583715)))); }\n"
    "void main() {\n"
    "  vec2 p = v_local - u_size * 0.5;\n"
    "  float sd = sdShape(p);\n"
    "  float alpha = clamp(0.5 - sd * u_pixel, 0.0, 1.0);\n"
    "  if (alpha <= 0.0) discard;\n"
    "  float halfMin = 0.5 * min(u_size.x, u_size.y);\n"
    "  float dist = max(-sd, 0.0) / halfMin;\n"
    "  vec2 dir = vec2(p.x / max(u_size.x, 0.001), p.y / max(u_size.y, 0.001));\n"
    "  float angle = atan(dir.y, dir.x + step(length(dir), 0.0001));\n"
    "  float zoom = mix(0.88, 1.0, clamp((0.5 * max(u_size.x, u_size.y) - 20.0) / 80.0, 0.0, 1.0));\n"
    "  vec4 tint = vec4(u_tintRG, u_tintBA);\n"
    "  vec3 col;\n"
    "  if (u_frost < 0.5) {\n"
    "    float bend = pow(clamp(f(dist), 0.0, 1.0), FPOW);\n"
    "    vec2 g = vec2(sdShape(p + vec2(0.5, 0.0)) - sdShape(p - vec2(0.5, 0.0)),\n"
    "                  sdShape(p + vec2(0.0, 0.5)) - sdShape(p - vec2(0.0, 0.5)));\n"
    "    float glen = length(g);\n"
    "    vec2 n = glen > 0.0001 ? g / glen : vec2(0.0);\n"
    "    float push = min((1.0 - bend) * halfMin * 0.9, 16.0);\n"
    "    vec2 uv = v_screen + (v_screen - v_center) * (zoom - 1.0) - n * push * u_uvPerLocal;\n"
    "    uv = clamp(uv, vec2(0.001), vec2(0.999));\n"
    "    col = texture2D(u_texture, uv).rgb;\n"
    "    float lum = dot(col, vec3(0.299, 0.587, 0.114));\n"
    "    col = u_adapt > 0.0 ? col * (1.0 - 0.62 * smoothstep(0.28, 0.95, lum))\n"
    "                        : mix(col, vec3(1.0), 0.55 * (1.0 - smoothstep(0.05, 0.6, lum)));\n"
    "    col = mix(col, vec3(u_floorRG, u_floorB), u_floor);\n"
    "    col *= sin(angle - u_light) * GLOW_WEIGHT * (1.0 - smoothstep(GLOW_EDGE0, GLOW_EDGE1, dist)) + 1.0 + GLOW_BIAS;\n"
    "    col = mix(col, tint.rgb, tint.a) + u_look.y + (1.0 - bend) * 0.22;\n"
    "    float rim = clamp(1.0 - (-sd * u_pixel) / 1.6, 0.0, 1.0);\n"
    "    col += rim * u_look.x * (0.2 + 0.8 * abs(sin(angle - u_light)));\n"
    "  } else {\n"
    "    vec2 uv = v_center + (v_screen - v_center) * 1.03;\n"
    "    uv = clamp(uv, vec2(0.001), vec2(0.999));\n"
    "    vec3 base = texture2D(u_texture, uv).rgb;\n"
    "    float lum = dot(base, vec3(0.299, 0.587, 0.114));\n"
    "    float topness = clamp(v_local.y / max(u_size.y, 0.001), 0.0, 1.0);\n"
    "    float speck = grain(gl_FragCoord.xy);\n"
    "    float inner = max(-sd * u_pixel, 0.0);\n"
    "    float rim = clamp(1.0 - inner / 1.4, 0.0, 1.0);\n"
    "    vec4 edge = vec4(u_borderRG, u_borderBA);\n"
    "    vec3 rimColor = mix(vec3(1.0), edge.rgb, 0.6);\n"
    "    float edgeLight = 0.05 + u_look.x * 0.35 + edge.a * 0.20;\n"
    "    base = mix(base, vec3(lum), 0.14);\n"
    "    base *= 1.0 - 0.58 * smoothstep(0.26, 0.95, lum);\n"
    "    base += vec3(0.030, 0.032, 0.045) * (0.35 + 0.65 * topness);\n"
    "    base += (speck - 0.5) * 0.018;\n"
    "    base = mix(base, vec3(u_floorRG, u_floorB), u_floor);\n"
    "    base = mix(base, tint.rgb, tint.a);\n"
    "    base += u_look.y;\n"
    "    base += rim * rimColor * edgeLight * (0.45 + 0.55 * topness);\n"
    "    col = base;\n"
    "  }\n"
    "  if (u_christmas > 0.5) {\n"
    "    float top = clamp(v_local.y / max(u_size.y, 0.001), 0.0, 1.0);\n"
    "    float diag = (v_local.x / max(u_size.x, 0.001)) * 0.75 + top * 0.9;\n"
    "    float sweep = 0.64 + 0.05 * sin(u_light * 1.7);\n"
    "    float sheen = 1.0 - smoothstep(0.0, 0.075, abs(diag - sweep));\n"
    "    float crown = top * top * (3.0 - 2.0 * top);\n"
    "    col += vec3(0.96, 0.84, 0.58) * (sheen * 0.055 + crown * 0.028);\n"
    "    col += vec3(0.72, 0.86, 0.96) * (1.0 - top) * 0.020;\n"
    "  }\n"
    "  gl_FragColor = vec4(col, alpha);\n"
    "}\n";

} // namespace aa::glass_shaders
