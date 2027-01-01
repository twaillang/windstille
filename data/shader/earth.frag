// SPDX-FileCopyrightText: 2023 Julien Sulpis
// SPDX-License-Identifier: GPL-3.0-or-later

uniform sampler2D u_texture0;
uniform sampler2D u_texture1;
uniform sampler2D u_texture2;
uniform sampler2D u_texture3;

uniform vec2 u_resolution;
uniform vec3 u_camera_pos;
uniform vec3 u_sun_dir;
uniform float u_lon;
uniform float u_lat;
uniform float u_time;
uniform float u_planet_radius;
uniform float u_clouds_density;

varying vec2 v_texcoord;

const float PI = 3.14159265359;
const float INFINITY = 1e10;

float inverse_lerp(float v, float min_v, float max_v)
{
  return (v - min_v) / (max_v - min_v);
}

float remap(float v, float in_min, float in_max, float out_min, float out_max)
{
  float t = inverse_lerp(v, in_min, in_max);
  return mix(out_min, out_max, t);
}

mat3 rotate_x(float a)
{
  float c = cos(a);
  float s = sin(a);
  return mat3(
    vec3(1.0, 0.0, 0.0),
    vec3(0.0, c, s),
    vec3(0.0, -s, c)
  );
}

mat3 rotate_y(float a)
{
  float c = cos(a);
  float s = sin(a);
  return mat3(
    vec3(c, 0.0, -s),
    vec3(0.0, 1.0, 0.0),
    vec3(s, 0.0, c)
  );
}

vec2 sphere_uv(vec3 dir)
{
  float lon = atan(dir.x, dir.z);
  float lat = asin(clamp(dir.y, -1.0, 1.0));
  return vec2(
    0.5 + lon / (2.0 * PI),
    0.5 - lat / PI
  );
}

float sph_intersect(vec3 ro, vec3 rd, float radius)
{
  float b = dot(ro, rd);
  float c = dot(ro, ro) - radius * radius;
  float h = b * b - c;
  if (h < 0.0)
  {
    return -1.0;
  }
  return -b - sqrt(h);
}

float bump_height(vec3 local_pos)
{
  vec2 tc = sphere_uv(normalize(local_pos));
  return texture2D(u_texture1, tc).b * 0.014;
}

float planet_dist(vec3 ro, vec3 rd, mat3 rot)
{
  float len = sph_intersect(ro, rd, u_planet_radius);
  vec3 hit_p = ro + len * rd;
  vec3 local_p = rot * hit_p;
  return sph_intersect(ro, rd, u_planet_radius + bump_height(local_p));
}

vec3 planet_normal(vec3 p, mat3 rot)
{
  vec3 rd = normalize(-p);
  float dist = planet_dist(p, rd, rot);
  float eps = max(0.01, 0.025 * smoothstep(1300.0, 300.0, u_resolution.x));
  vec2 e = vec2(eps, 0.0);
  vec3 n = dist - vec3(
    planet_dist(p - e.xyy, rd, rot),
    planet_dist(p - e.yxy, rd, rot),
    planet_dist(p - e.yyx, rd, rot)
  );
  return normalize(n);
}

vec3 space_color(vec3 dir, mat3 rot)
{
  vec3 bg = rot * dir;
  vec2 tc = sphere_uv(normalize(bg));
  tc.x = 1.0 - tc.x;
  vec3 stars = texture2D(u_texture3, tc).rgb;
  return vec3(0.0, 0.0, 0.001) + stars * stars * 0.65;
}

vec3 atmosphere_color(vec3 ro, vec3 rd, float space_mask, vec3 sun_dir)
{
  float cam_dist = length(ro);
  float edge_dist = sqrt(max(0.001, cam_dist * cam_dist - u_planet_radius * u_planet_radius));
  float planet_mask = 1.0 - space_mask;

  vec3 at_edge = ro + rd * edge_dist;
  float dist_from_edge = abs(length(at_edge) - u_planet_radius);
  float planet_edge = max(u_planet_radius - dist_from_edge, 0.0) / u_planet_radius;
  float sun_dot = clamp(remap(dot(sun_dir, at_edge), -u_planet_radius, u_planet_radius * 0.55, 0.0, 1.0), 0.0, 1.0);
  float atm_mask = pow(sun_dot, 3.2) * 0.34 * u_planet_radius * 3.0;

  vec3 atm = vec3(pow(planet_edge, 110.0)) * 0.55;
  atm += pow(planet_edge, 46.0) * 0.34 * (1.5 - planet_mask);
  atm += pow(planet_edge, 14.0) * 0.022;
  atm += pow(planet_edge, 5.0) * 0.055 * planet_mask;

  return atm * vec3(0.08, 0.38, 0.95) * atm_mask;
}

vec3 tone_map(vec3 color)
{
  float exposure = 1.45;
  color *= exposure / (1.0 + color / exposure);
  return pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));
}

void main()
{
  vec2 centered = vec2(v_texcoord.x - 0.5, 0.5 - v_texcoord.y);
  vec2 uv = centered * u_resolution / min(u_resolution.x, u_resolution.y);

  vec3 ro = u_camera_pos;
  float focal = 0.85;
  vec3 rd = normalize(vec3(uv * focal, -1.0));
  vec3 sun_dir = normalize(u_sun_dir);
  mat3 rot = rotate_y(u_lon) * rotate_x(-u_lat);

  float len = sph_intersect(ro, rd, u_planet_radius);
  vec3 color = vec3(0.0);
  float space_mask = 1.0;

  if (len > 0.0 && len < INFINITY)
  {
    space_mask = 0.0;
    vec3 hit_p = ro + len * rd;
    vec3 local_p = rot * hit_p;
    vec2 tc = sphere_uv(normalize(local_p));

    vec3 albedo = texture2D(u_texture0, tc).rgb;
    vec3 surf = texture2D(u_texture1, tc).rgb;
    vec2 cloud_tc = vec2(fract(tc.x - u_time * 0.004), tc.y);
    float cloud_sample = texture2D(u_texture1, cloud_tc).r;
    float spec_mask = surf.g;

    vec3 normal = planet_normal(hit_p, rot);

    float clouds = cloud_sample;
    float c_thresh = 1.0 - u_clouds_density;
    float c_smooth = u_clouds_density * (1.0 - u_clouds_density);
    clouds *= smoothstep(c_thresh - c_smooth, c_thresh, clouds);
    albedo = mix(albedo, vec3(0.98, 0.99, 1.0), clouds * 0.92);

    float n_dot_l = clamp(dot(normal, sun_dir), 0.0, 1.0);
    float direct = pow(n_dot_l, 1.65) * 2.8;
    vec3 diffuse = albedo * (vec3(0.025, 0.032, 0.048) + direct * vec3(1.0, 0.98, 0.92));

    vec3 reflected = normalize(reflect(-sun_dir, normal));
    vec3 view_dir = normalize(ro - hit_p);
    float spec_val = pow(max(0.0, dot(view_dir, reflected)), 14.0) * 0.55;
    vec3 spec_col = vec3(spec_val * spec_mask * (1.0 - clouds * 0.85)) * vec3(0.9, 0.95, 1.0);

    float night_mask = smoothstep(0.18, -0.22, dot(normal, sun_dir));
    float night_raw = texture2D(u_texture2, tc).r;
    vec3 night_col = pow(night_raw, 1.9) * vec3(1.0, 0.78, 0.45) * night_mask * 2.4 * (1.0 - clouds * 0.55);

    color = diffuse + spec_col + night_col;
  }
  else
  {
    float zoom_bg = min(u_resolution.x / u_resolution.y, 1.0);
    vec3 bg_rd = normalize(vec3(uv * zoom_bg, -1.0));
    color = space_color(bg_rd, rot);
  }

  color += atmosphere_color(ro, rd, space_mask, sun_dir);
  color = tone_map(color);
  color *= 1.0 - 0.35 * pow(length(uv), 3.0);

  gl_FragColor = vec4(color, 1.0);
}
/* EOF */
