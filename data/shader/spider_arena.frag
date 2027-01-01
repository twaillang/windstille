// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

uniform float u_time;
uniform float u_progress;
uniform float u_pass;
uniform float u_enrage;
uniform vec2 u_aspect;

varying vec2 v_texcoord;

float hash21(vec2 p)
{
  p = fract(p * vec2(123.34, 456.21));
  p += dot(p, p + 45.32);
  return fract(p.x * p.y);
}

float noise(vec2 p)
{
  vec2 i = floor(p);
  vec2 f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  float a = hash21(i);
  float b = hash21(i + vec2(1.0, 0.0));
  float c = hash21(i + vec2(0.0, 1.0));
  float d = hash21(i + vec2(1.0, 1.0));
  return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p)
{
  float v = 0.0;
  float a = 0.5;
  mat2 rot = mat2(0.80, 0.60, -0.60, 0.80);
  for (int i = 0; i < 4; ++i)
  {
    v += a * noise(p);
    p = rot * p * 2.04 + vec2(13.1, 7.7);
    a *= 0.5;
  }
  return v;
}

float ease_out_cubic(float t)
{
  float c = clamp(t, 0.0, 1.0);
  float inv = 1.0 - c;
  return 1.0 - inv * inv * inv;
}

vec2 spider_web(vec2 uv, vec2 center, float radius, float spokes, float rings, float build)
{
  if (build <= 0.001)
  {
    return vec2(0.0);
  }
  vec2 d = (uv - center) * u_aspect;
  float r = length(d);
  float max_r = radius * ease_out_cubic(build);
  if (r > max_r + 0.025)
  {
    return vec2(0.0);
  }

  float ang = atan(d.y, d.x);
  float sector = 6.2831853 / spokes;
  float local_a = mod(ang + 3.14159265, sector) - 0.5 * sector;
  float spoke_dist = abs(local_a) * r;
  float spoke_w = mix(0.0016, 0.0028, clamp(r / max(radius, 0.001), 0.0, 1.0));
  float spoke_line = smoothstep(spoke_w, spoke_w * 0.2, spoke_dist);

  float sag = 1.0 - 0.14 * (1.0 - pow(abs(local_a) / (0.5 * sector), 2.0));
  float ring_coord = (r / max(radius, 0.001)) * rings * sag;
  float ring_frac = abs(fract(ring_coord) - 0.5);
  float ring_dist = ring_frac * (radius / rings);
  float ring_line = smoothstep(0.0024, 0.0005, ring_dist) * step(0.035, r);

  float radial_fade = smoothstep(max_r, max_r * 0.72, r) * smoothstep(0.005, 0.025, r);
  float web = max(spoke_line, ring_line * smoothstep(0.18, 0.55, build)) * radial_fade;

  float tip = smoothstep(0.035, 0.0, abs(r - max_r)) * (1.0 - smoothstep(0.88, 1.0, build));
  float glint = max(spoke_line, ring_line) * tip;
  return vec2(web, glint);
}

vec2 draw_platform(vec2 uv, float x0, float x1, float top_y, float build)
{
  if (build <= 0.001)
  {
    return vec2(0.0);
  }
  float e = ease_out_cubic(build);
  float py = top_y + (1.0 - e) * 0.16;
  float w = x1 - x0;
  float cx = 0.5 * (x0 + x1);
  float half_w = 0.5 * w * clamp(e * 1.15, 0.0, 1.0);

  float dx = abs(uv.x - cx);
  float inside_x = smoothstep(half_w + 0.005, half_w - 0.002, dx);
  float below_top = smoothstep(py - 0.006, py + 0.002, uv.y);

  float top_bar = exp(-pow((uv.y - py) / 0.0075, 2.0)) * inside_x;
  float top_glow = exp(-max(0.0, uv.y - py) * 20.0) * below_top * inside_x * 0.44;

  float edge_dist = abs(dx - half_w);
  float side_pillar = exp(-pow(edge_dist / 0.0075, 2.0)) * below_top * exp(-max(0.0, uv.y - py) * 11.0) * 0.58;
  float body_fill = inside_x * below_top * exp(-max(0.0, uv.y - py) * 13.0) * 0.16;

  float flash = smoothstep(0.65, 0.92, build) * (1.0 - smoothstep(0.92, 1.0, build));
  float sweep = exp(-pow((dx / max(half_w, 0.001) - (build - 0.55) * 2.8) * 5.0, 2.0)) * top_bar * flash;

  float val = (top_bar * 0.95 + top_glow + side_pillar + body_fill) * e;
  return vec2(val, sweep);
}

float star_motes(vec2 uv, float t, float density, float seed_offset)
{
  vec2 p = uv * u_aspect * density;
  p.y += t * 0.22;
  p.x += sin(uv.y * 5.0 + t * 0.35 + seed_offset) * 0.18;
  vec2 id = floor(p);
  vec2 gv = fract(p) - 0.5;
  float r = hash21(id + seed_offset);
  if (r < 0.86)
  {
    return 0.0;
  }
  vec2 jitter = vec2(hash21(id + 17.3 + seed_offset), hash21(id + 41.9 + seed_offset)) - 0.5;
  float d = length(gv - jitter * 0.65);
  float twinkle = 0.55 + 0.45 * sin(t * (2.2 + r * 3.0) + r * 40.0);
  float size = mix(0.025, 0.055, fract(r * 19.7));
  return smoothstep(size, size * 0.15, d) * twinkle;
}

void main()
{
  vec2 uv = v_texcoord;
  float t = u_time;
  float p = clamp(u_progress, 0.0, 1.0);

  vec3 mist_tint = mix(vec3(0.76, 0.78, 0.82), vec3(0.84, 0.56, 0.56), u_enrage * 0.45);
  vec3 web_tint = mix(vec3(0.72, 0.75, 0.80), vec3(0.85, 0.65, 0.65), u_enrage * 0.35);

  if (u_pass < 0.5)
  {
    float veil = ease_out_cubic(p / 0.32);
    float floor_y = 0.766;

    vec3 bg = mix(vec3(0.020, 0.022, 0.028), vec3(0.075, 0.080, 0.092), smoothstep(0.0, 0.82, uv.y));
    bg = mix(bg, vec3(0.006, 0.008, 0.012), smoothstep(0.42, 0.04, uv.y) * smoothstep(0.32, 0.82, uv.x));

    float col_x = uv.x * 2.8;
    float wisp1 = fbm(vec2(col_x * 1.15 - uv.y * 0.55 - t * 0.032, uv.y * 2.2 + t * 0.07));
    float wisp2 = fbm(vec2(col_x * 1.75 - uv.y * 0.35 + t * 0.022 + 4.3, uv.y * 3.0 + t * 0.09));
    float arch_l = smoothstep(0.42, 0.0, uv.x) * (0.42 + 0.58 * wisp1);
    float arch_c = exp(-pow((uv.x - 0.58 + (uv.y - 0.5) * 0.14) / 0.13, 2.0)) * smoothstep(0.02, 0.92, uv.y) * (0.35 + 0.65 * wisp2);
    float arch_r = exp(-pow((uv.x - 0.90 + (uv.y - 0.5) * 0.10) / 0.11, 2.0)) * smoothstep(0.06, 0.92, uv.y) * (0.35 + 0.65 * wisp1);
    float mist_bg = clamp(arch_l * 0.48 + arch_c * 0.52 + arch_r * 0.46 + wisp2 * 0.14, 0.0, 1.0);
    bg += mist_tint * mist_bg * 0.42;

    float floor_build = ease_out_cubic((p - 0.16) / 0.36);
    float half_span = 0.52 * floor_build;
    float on_floor_x = smoothstep(half_span + 0.04, half_span - 0.02, abs(uv.x - 0.5));
    float floor_band = smoothstep(floor_y - 0.09, floor_y + 0.05, uv.y) * on_floor_x;
    float floor_haze = fbm(vec2(uv.x * 6.5 - t * 0.07, uv.y * 5.0 + t * 0.06));
    bg += mist_tint * floor_band * (0.24 + 0.28 * floor_haze);

    float floor_lip = exp(-pow((uv.y - floor_y) / 0.014, 2.0)) * on_floor_x;
    bg += vec3(0.84, 0.87, 0.92) * floor_lip * (0.14 + 0.42 * (1.0 - floor_build));

    float shock_dist = abs(abs(uv.x - 0.5) - half_span);
    float shock = exp(-pow(shock_dist / 0.025, 2.0)) * exp(-pow((uv.y - floor_y) / 0.035, 2.0)) * (1.0 - smoothstep(0.85, 1.0, floor_build)) * step(0.01, floor_build);
    bg += vec3(0.95, 0.98, 1.0) * shock * 1.1;

    float web_build = clamp((p - 0.36) / 0.38, 0.0, 1.0);
    vec2 w_tr = spider_web(uv, vec2(0.96, 0.46), 0.34, 13.0, 9.0, web_build);
    vec2 w_tl = spider_web(uv, vec2(0.03, 0.22), 0.24, 11.0, 7.0, web_build);
    bg += web_tint * (w_tr.x * 0.26 + w_tl.x * 0.14);
    bg += vec3(0.95, 0.98, 1.0) * (w_tr.y + w_tl.y) * 0.70;

    float mote_build = ease_out_cubic((p - 0.45) / 0.40);
    float motes = star_motes(uv, t * (1.0 + u_enrage * 0.7), 11.0, 1.0) +
                  star_motes(uv, t * (0.65 + u_enrage * 0.5), 17.0, 9.3) * 0.75;
    bg += vec3(0.94, 0.96, 1.0) * motes * mote_build * smoothstep(0.98, 0.08, uv.y) * 0.90;

    float plat_build = clamp((p - 0.52) / 0.40, 0.0, 1.0);
    vec2 pl = draw_platform(uv, 0.125, 0.300, 0.534, plat_build);
    vec2 pr = draw_platform(uv, 0.700, 0.875, 0.534, clamp((p - 0.56) / 0.38, 0.0, 1.0));
    bg += vec3(0.90, 0.93, 0.97) * (pl.x + pr.x);
    bg += vec3(1.0, 1.0, 1.0) * (pl.y + pr.y) * 0.85;

    float edge_vignette = smoothstep(0.0, 0.06, uv.x) * smoothstep(1.0, 0.94, uv.x);
    bg *= mix(0.65, 1.0, edge_vignette);

    gl_FragColor = vec4(bg, veil);
  }
  else
  {
    float fg_build = ease_out_cubic((p - 0.22) / 0.55);
    float fog_low = smoothstep(0.64, 0.98, uv.y);
    float n1 = fbm(vec2(uv.x * 4.2 + t * 0.05, uv.y * 3.6 - t * 0.07));
    float n2 = fbm(vec2(uv.x * 6.8 - t * 0.04 + 9.2, uv.y * 4.8 - t * 0.09));

    float col_c = exp(-pow((uv.x - 0.56 - sin(uv.y * 3.0 + t * 0.2) * 0.04) / 0.10, 2.0)) * smoothstep(0.28, 0.95, uv.y) * n1;
    float col_r = exp(-pow((uv.x - 0.89 + cos(uv.y * 2.5 - t * 0.18) * 0.03) / 0.10, 2.0)) * smoothstep(0.32, 0.95, uv.y) * n2;
    float col_l = exp(-pow((uv.x - 0.14) / 0.11, 2.0)) * smoothstep(0.38, 0.96, uv.y) * n2;
    float smoke = clamp(fog_low * (0.34 + 0.42 * n1) + (col_c + col_r + col_l) * 0.30, 0.0, 0.72);

    float web_build = clamp((p - 0.38) / 0.38, 0.0, 1.0);
    vec2 w_bl = spider_web(uv, vec2(0.24, 0.96), 0.42, 16.0, 11.0, web_build);
    vec2 w_bc = spider_web(uv, vec2(0.43, 1.02), 0.34, 14.0, 9.0, clamp((p - 0.44) / 0.36, 0.0, 1.0));
    float web_alpha = clamp((w_bl.x + w_bc.x) * 0.40, 0.0, 0.55);
    float web_glint = (w_bl.y + w_bc.y) * 0.9;

    float fg_motes = star_motes(uv, t * 1.15, 7.5, 23.4) * smoothstep(0.95, 0.25, uv.y) * ease_out_cubic((p - 0.55) / 0.35);

    vec3 fg_col = mist_tint * smoke * 0.72 + web_tint * web_alpha + vec3(0.96, 0.98, 1.0) * (web_glint + fg_motes * 0.7);
    float alpha = clamp((smoke * 0.56 + web_alpha + web_glint * 0.6 + fg_motes * 0.55) * fg_build, 0.0, 0.78);
    gl_FragColor = vec4(fg_col, alpha);
  }
}
/* EOF */
