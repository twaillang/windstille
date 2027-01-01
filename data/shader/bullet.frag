// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

varying vec2 v_texcoord;
varying vec4 v_color;
varying vec4 v_effect;

void main()
{
  float u = v_texcoord.x;
  float dy = (v_texcoord.y - 0.5) * 2.0;
  float ady = abs(dy);

  if (v_effect.r > 0.5)
  {
    float fade = v_effect.a;
    float phase = v_effect.g * 6.2831853;
    float edge_x = smoothstep(0.0, 0.07, u) * smoothstep(1.0, 0.15, u);
    float jet_w = mix(0.14, 0.42, smoothstep(0.0, 0.28, u)) * mix(1.0, 0.08, smoothstep(0.28, 0.96, u));
    float jet = smoothstep(jet_w + 0.18, jet_w * 0.25, ady) * edge_x;
    float core = smoothstep(jet_w * 0.65, 0.0, ady) * smoothstep(0.0, 0.06, u) * smoothstep(0.75, 0.08, u);

    vec2 p = vec2(u - 0.14, dy * 0.65);
    float r = length(p);
    float ang = atan(p.y, p.x);
    float spike = pow(abs(cos(ang * 3.0 + phase * 0.5)), 4.0) * 0.35 + pow(abs(sin(ang * 5.0 - phase)), 6.0) * 0.2;
    float burst = smoothstep(0.38 + spike, 0.02, r) * smoothstep(0.0, 0.05, u);

    float vent_u = abs(u - 0.16);
    float vent_line = abs(ady - vent_u * 2.1 - 0.08);
    float vents = smoothstep(0.14, 0.01, vent_line) * smoothstep(0.34, 0.06, u) * smoothstep(0.04, 0.12, u) * smoothstep(0.95, 0.45, ady);

    float glow = clamp(jet * 0.95 + burst * 0.85 + vents * 0.65, 0.0, 1.5);
    float hot = clamp(core * 1.15 + smoothstep(0.16, 0.0, r) * 1.1, 0.0, 1.0);

    vec3 col = mix(vec3(1.0, 0.32, 0.05), vec3(1.0, 0.78, 0.28), clamp(glow, 0.0, 1.0));
    col = mix(col, vec3(1.0, 0.98, 0.90), hot);

    float alpha = clamp((glow * 0.85 + hot * 0.6) * fade * smoothstep(1.0, 0.82, ady), 0.0, 1.0);
    gl_FragColor = vec4(col * alpha, alpha);
  }
  else
  {
    float phase = v_effect.g * 6.2831853;
    float tail = smoothstep(0.0, 0.84, u);
    float head_cut = smoothstep(1.0, 0.96, u);
    float edge_y = smoothstep(1.0, 0.75, ady);

    float shimmer = 0.88 + 0.12 * sin(u * 22.0 - phase * 2.0) * cos(u * 9.0 + dy * 3.0);
    float wake_core = exp(-ady * (11.0 - 5.0 * tail)) * tail * head_cut * shimmer;
    float wake_bloom = exp(-ady * (3.6 - 1.2 * tail)) * pow(tail, 0.75) * head_cut * edge_y;

    float slug_t = clamp((u - 0.82) / 0.15, 0.0, 1.0);
    float slug_w = 0.21 * sqrt(max(0.0, 1.0 - slug_t * slug_t));
    float in_slug_x = smoothstep(0.80, 0.83, u) * smoothstep(0.98, 0.95, u);
    float slug = smoothstep(slug_w + 0.06, max(0.0, slug_w - 0.03), ady) * in_slug_x;
    float slug_spec = smoothstep(slug_w * 0.55, 0.0, abs(dy + 0.03)) * in_slug_x;

    vec2 tip_d = vec2((u - 0.91) * 3.4, dy * 1.15);
    float tip_glow = exp(-dot(tip_d, tip_d) * 5.0);

    vec3 outer_col = vec3(1.0, 0.34, 0.06);
    vec3 mid_col = vec3(1.0, 0.76, 0.26);
    vec3 core_col = vec3(1.0, 0.98, 0.88);
    vec3 brass_col = vec3(1.0, 0.82, 0.38);

    vec3 col = outer_col * wake_bloom * 0.85
             + mid_col * wake_core * 1.15
             + mid_col * tip_glow * 0.9
             + brass_col * slug * 1.1
             + core_col * (slug_spec * 0.95 + wake_core * tail * 0.65);

    float alpha = clamp((wake_bloom * 0.65 + wake_core * 0.95 + tip_glow * 0.75 + slug) * v_color.a * edge_y, 0.0, 1.0);
    gl_FragColor = vec4(col * v_color.rgb, alpha);
  }
}

/* EOF */
