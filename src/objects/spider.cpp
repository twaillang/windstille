// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "objects/spider.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>

#include <glm/ext.hpp>

#include <wstdisplay/canvas.hpp>
#include <wstdisplay/draw_params.hpp>
#include <wstdisplay/surface_manager.hpp>

#include "app/app.hpp"
#include "app/sound_manager.hpp"
#include "display/scene_context.hpp"
#include "engine/camera.hpp"
#include "engine/sector.hpp"
#include "objects/doll.hpp"
#include "objects/spider_arena.hpp"
#include "particles/spark_drawer.hpp"
#include "screen/game_session.hpp"
#include "sprite2d/manager.hpp"
#include "util/pathname.hpp"

namespace windstille {

namespace {

int const DEFAULT_ENERGY = 36;
float const GLUE_GRAVITY = 580.0f;
float const GLUE_DURATION = 1.15f;
float const GLUE_LIFE = 2.6f;
float const LEAP_GRAVITY = 1520.0f;
float const BODY_BASE_HEIGHT = 112.0f;
float const CEILING_Y = 72.0f;
float const PLAT_Y = 348.0f;

bool is_over_platform(float x)
{
  return (x >= 100.0f && x <= 380.0f) || (x >= 1020.0f && x <= 1300.0f);
}

class WebPuddle : public GameObject
{
private:
  glm::vec2 m_pos;
  float m_life;
  float m_max_life;
  float m_snare_cd;
  wstdisplay::Surface m_blob;
  Sprite m_light;

public:
  WebPuddle(glm::vec2 const& pos, float duration) :
    m_pos(pos),
    m_life(0.0f),
    m_max_life(duration),
    m_snare_cd(0.0f),
    m_blob(g_app.surface().get(Pathname("images/particles/smoke2.png"))),
    m_light(g_app.sprite().create(Pathname("images/light.sprite")))
  {
    m_light.set_blend(wstdisplay::Blend::Add);
  }

  void draw(SceneContext& sc) override
  {
    float const fade_in = std::min(1.0f, m_life * 5.0f);
    float const fade_out = std::min(1.0f, (m_max_life - m_life) * 1.4f);
    float const alpha = std::clamp(fade_in * fade_out, 0.0f, 1.0f);
    if (alpha <= 0.01f)
    {
      return;
    }

    m_light.set_scale(1.15f);
    m_light.set_color(surf::Color(0.55f, 0.95f, 0.35f, 0.36f * alpha));
    m_light.draw(sc.light(), m_pos + glm::vec2(0.0f, -8.0f), 0.0f);

    wstdisplay::Canvas& canvas = sc.color();
    wstdisplay::Canvas::Scope scope(canvas);
    canvas.set_z(94.0f);
    float const pulse = 1.0f + 0.05f * std::sin(m_life * 5.5f);
    float const bw = m_blob.get_width();
    float const bh = m_blob.get_height();

    float const w1 = 116.0f * pulse;
    float const h1 = 22.0f;
    canvas.draw(m_blob, wstdisplay::DrawParams()
                .set_pos(geom::fpoint(m_pos.x - w1 * 0.5f, m_pos.y - h1 * 0.65f))
                .set_scale(glm::vec2(w1 / bw, h1 / bh))
                .set_color(surf::Color(0.45f, 0.78f, 0.28f, 0.64f * alpha)));

    float const w2 = 76.0f * pulse;
    float const h2 = 15.0f;
    canvas.draw(m_blob, wstdisplay::DrawParams()
                .set_pos(geom::fpoint(m_pos.x - w2 * 0.5f + 8.0f, m_pos.y - h2 * 0.72f))
                .set_scale(glm::vec2(w2 / bw, h2 / bh))
                .set_color(surf::Color(0.76f, 0.98f, 0.48f, 0.78f * alpha)));

    surf::Color const silk(0.86f, 0.98f, 0.74f, 0.52f * alpha);
    for (int i = -2; i <= 2; ++i)
    {
      float const x0 = m_pos.x + static_cast<float>(i) * 18.0f;
      float const x1 = x0 + 18.0f;
      float const dip = (i % 2 == 0) ? 5.0f : 3.0f;
      canvas.draw_line(geom::fpoint(x0, m_pos.y - 3.0f),
                       geom::fpoint((x0 + x1) * 0.5f, m_pos.y - dip - 3.0f), silk, 1.4f);
      canvas.draw_line(geom::fpoint((x0 + x1) * 0.5f, m_pos.y - dip - 3.0f),
                       geom::fpoint(x1, m_pos.y - 3.0f), silk, 1.4f);
    }
  }

  void update(float delta) override
  {
    m_life += delta;
    m_snare_cd = std::max(0.0f, m_snare_cd - delta);
    if (m_life >= m_max_life)
    {
      remove();
      return;
    }

    if (m_snare_cd <= 0.0f)
    {
      if (Doll* const doll = Doll::current())
      {
        glm::vec2 const dp = doll->get_pos();
        if (std::abs(dp.x - m_pos.x) < 42.0f && std::abs(dp.y - m_pos.y) < 18.0f)
        {
          doll->set_glued(0.65f);
          m_snare_cd = 1.65f;
        }
      }
    }
  }
};

class ShockRipple : public GameObject
{
private:
  glm::vec2 m_pos;
  float m_vel_x;
  float m_life;
  float m_max_life;
  float m_min_x;
  float m_max_x;
  bool m_hit;
  wstdisplay::Surface m_blob;
  Sprite m_light;

public:
  ShockRipple(glm::vec2 const& pos, float vel_x, float min_x, float max_x) :
    m_pos(pos),
    m_vel_x(vel_x),
    m_life(0.0f),
    m_max_life(1.45f),
    m_min_x(min_x),
    m_max_x(max_x),
    m_hit(false),
    m_blob(g_app.surface().get(Pathname("images/particles/smoke2.png"))),
    m_light(g_app.sprite().create(Pathname("images/light.sprite")))
  {
    m_light.set_blend(wstdisplay::Blend::Add);
  }

  void draw(SceneContext& sc) override
  {
    float const fade = std::clamp(1.0f - m_life / m_max_life, 0.0f, 1.0f);
    float const dir = (m_vel_x >= 0.0f) ? 1.0f : -1.0f;

    m_light.set_scale(1.45f * (0.7f + 0.3f * fade));
    m_light.set_color(surf::Color(0.92f, 0.94f, 1.0f, 0.65f * fade));
    m_light.draw(sc.light(), m_pos + glm::vec2(dir * 8.0f, -22.0f), 0.0f);
    m_light.set_scale(0.95f * fade);
    m_light.set_color(surf::Color(1.0f, 0.92f, 0.85f, 0.50f * fade));
    m_light.draw(sc.highlight(), m_pos + glm::vec2(dir * 10.0f, -18.0f), 116.0f);

    wstdisplay::Canvas& canvas = sc.color();
    wstdisplay::Canvas::Scope scope(canvas);
    canvas.set_z(117.0f);
    float const bw = m_blob.get_width();
    float const bh = m_blob.get_height();

    for (int i = 0; i < 3; ++i)
    {
      float const trail = static_cast<float>(i);
      float const w = (72.0f + trail * 20.0f) * (0.85f + 0.2f * fade);
      float const h = (64.0f - trail * 14.0f) * (0.76f + 0.30f * fade);
      float const ox = -dir * trail * 24.0f;
      float const oy = -h * 0.86f + trail * 5.0f;
      float const a = (0.90f - trail * 0.24f) * fade;
      canvas.draw(m_blob, wstdisplay::DrawParams()
                  .set_pos(geom::fpoint(m_pos.x + ox - w * 0.5f, m_pos.y + oy))
                  .set_scale(glm::vec2(w / bw, h / bh))
                  .set_color(surf::Color(0.92f, 0.95f, 1.0f, a)));
    }
  }

  void update(float delta) override
  {
    m_life += delta;
    m_pos.x += m_vel_x * delta;
    if (m_life >= m_max_life || m_pos.x < m_min_x || m_pos.x > m_max_x)
    {
      remove();
      return;
    }

    if (!m_hit)
    {
      if (Doll* const doll = Doll::current())
      {
        glm::vec2 const dp = doll->get_pos();
        if (std::abs(dp.x - m_pos.x) < 34.0f && dp.y >= m_pos.y - 38.0f && dp.y <= m_pos.y + 16.0f)
        {
          doll->hit(2);
          m_hit = true;
        }
      }
    }
  }
};

class GlueGlob : public GameObject
{
private:
  glm::vec2 m_pos;
  glm::vec2 m_vel;
  float m_floor_y;
  bool m_leave_puddle;
  float m_time;
  wstdisplay::Surface m_blob;
  Sprite m_light;

public:
  GlueGlob(glm::vec2 const& pos, glm::vec2 const& vel, float floor_y, bool leave_puddle) :
    m_pos(pos),
    m_vel(vel),
    m_floor_y(floor_y),
    m_leave_puddle(leave_puddle),
    m_time(0.0f),
    m_blob(g_app.surface().get(Pathname("images/particles/smoke2.png"))),
    m_light(g_app.sprite().create(Pathname("images/light.sprite")))
  {
    m_light.set_blend(wstdisplay::Blend::Add);
  }

  void draw(SceneContext& sc) override
  {
    m_light.set_scale(0.85f);
    m_light.set_color(surf::Color(0.65f, 1.0f, 0.35f, 0.72f));
    m_light.draw(sc.light(), m_pos, 0.0f);

    wstdisplay::Canvas& canvas = sc.color();
    wstdisplay::Canvas::Scope scope(canvas);
    canvas.set_z(110.0f);
    float const w = m_blob.get_width();
    float const h = m_blob.get_height();

    for (int i = 2; i >= 0; --i)
    {
      float const t = static_cast<float>(i) * 0.032f;
      float const sc_val = 0.88f - static_cast<float>(i) * 0.22f;
      float const a = 0.94f - static_cast<float>(i) * 0.25f;
      canvas.draw(m_blob, wstdisplay::DrawParams()
                  .set_pos(geom::fpoint(m_pos.x - m_vel.x * t - w * sc_val * 0.5f,
                                        m_pos.y - m_vel.y * t - h * sc_val * 0.5f))
                  .set_scale(sc_val)
                  .set_color(surf::Color(0.72f + 0.08f * (2 - i), 0.96f, 0.44f, a)));
    }
  }

  void update(float delta) override
  {
    float const prev_y = m_pos.y;
    m_time += delta;
    m_vel.y += GLUE_GRAVITY * delta;
    m_pos += m_vel * delta;

    if (Doll* const doll = Doll::current())
    {
      glm::vec2 const dp = doll->get_pos();
      if (std::abs(m_pos.x - dp.x) < 38.0f &&
          m_pos.y >= dp.y - 178.0f &&
          m_pos.y <= dp.y + 10.0f)
      {
        doll->set_glued(GLUE_DURATION);
        doll->hit(1);
        remove();
        return;
      }
    }

    if (m_leave_puddle && m_vel.y > 0.0f && prev_y <= PLAT_Y && m_pos.y >= PLAT_Y && is_over_platform(m_pos.x))
    {
      if (Sector::current())
      {
        Sector::current()->add(std::make_shared<WebPuddle>(glm::vec2(m_pos.x, PLAT_Y), 3.6f));
      }
      remove();
      return;
    }

    if (m_pos.y >= m_floor_y)
    {
      if (m_leave_puddle && Sector::current())
      {
        Sector::current()->add(std::make_shared<WebPuddle>(glm::vec2(m_pos.x, m_floor_y), 3.8f));
      }
      remove();
      return;
    }

    if (m_time > GLUE_LIFE)
    {
      remove();
    }
  }
};

glm::vec2 rotate_vec(glm::vec2 const& v, float rad)
{
  float const c = std::cos(rad);
  float const s = std::sin(rad);
  return glm::vec2(v.x * c - v.y * s, v.x * s + v.y * c);
}

glm::vec2 solve_two_bone_up(glm::vec2 const& a, glm::vec2 const& b, float l1, float l2)
{
  glm::vec2 const diff = b - a;
  float const len = glm::length(diff);
  float const dist = std::clamp(len, std::abs(l1 - l2) + 2.0f, l1 + l2 - 1.0f);
  glm::vec2 const dir = (len > 0.001f) ? (diff / len) : glm::vec2(1.0f, 0.0f);
  float const cos_a = std::clamp((l1 * l1 + dist * dist - l2 * l2) / (2.0f * l1 * dist), -1.0f, 1.0f);
  float const sin_a = std::sqrt(std::max(0.0f, 1.0f - cos_a * cos_a));

  glm::vec2 const p1(-dir.y, dir.x);
  glm::vec2 const p2(dir.y, -dir.x);
  glm::vec2 const up_perp = (p1.y < p2.y) ? p1 : p2;

  return a + dir * (l1 * cos_a) + up_perp * (l1 * sin_a);
}

}

Spider::Spider(ReaderMapping const& props) :
  m_thorax(g_app.surface().get(Pathname("images/spider/thorax.png"))),
  m_abdomen(g_app.surface().get(Pathname("images/spider/abdomen.png"))),
  m_femur(g_app.surface().get(Pathname("images/spider/leg_femur.png"))),
  m_tibia(g_app.surface().get(Pathname("images/spider/leg_tibia.png"))),
  m_tarsus(g_app.surface().get(Pathname("images/spider/leg_tarsus.png"))),
  m_belly_light(g_app.sprite().create(Pathname("images/laserpointer_light.sprite"))),
  m_explosion(g_app.sprite().create(Pathname("images/explosion.sprite"))),
  m_sparks(),
  m_armor_sparks(),
  m_legs(),
  m_z_pos(58.0f),
  m_min_x(180.0f),
  m_max_x(1220.0f),
  m_floor_y(538.0f),
  m_callback(),
  m_state(IDLE),
  m_energy(DEFAULT_ENERGY),
  m_max_energy(DEFAULT_ENERGY),
  m_phase(1),
  m_east(true),
  m_move_dir(1.0f),
  m_state_time(0.0f),
  m_anim_time(0.0f),
  m_rear_amount(0.0f),
  m_crouch_amount(0.0f),
  m_body_offset_y(0.0f),
  m_thorax_pitch(0.0f),
  m_abdomen_pitch(0.0f),
  m_abdomen_vel(0.0f),
  m_flash_time(0.0f),
  m_spark_time(0.0f),
  m_armor_spark_time(0.0f),
  m_recoil(0.0f),
  m_die_time(0.0f),
  m_shake_time(0.0f),
  m_shots_fired(0),
  m_attack_index(0),
  m_leap_chain(0),
  m_drop_x(560.0f),
  m_silk_active(false),
  m_vel(0.0f, 0.0f)
{
  props.read("name", name);
  props.read("pos", pos);
  props.read("z-pos", m_z_pos);
  props.read("min-x", m_min_x);
  props.read("max-x", m_max_x);
  props.read("energy", m_max_energy);
  props.read("callback", m_callback);
  m_energy = m_max_energy;
  m_floor_y = pos.y;
  m_drop_x = pos.x;

  m_belly_light.set_blend(wstdisplay::Blend::Add);

  m_sparks.set_drawer(new SparkDrawer(surf::Color(1.0f, 0.52f, 0.14f), 3.0f));
  m_sparks.set_gravity(0.0f, 1.8f);
  m_sparks.set_velocity(150.0f, 480.0f);
  m_sparks.set_lifetime(0.42f);
  m_sparks.set_bunching(0.0f);
  m_sparks.set_count(0);

  m_armor_sparks.set_drawer(new SparkDrawer(surf::Color(0.80f, 0.92f, 1.0f), 2.2f));
  m_armor_sparks.set_gravity(0.0f, 1.5f);
  m_armor_sparks.set_velocity(110.0f, 300.0f);
  m_armor_sparks.set_lifetime(0.26f);
  m_armor_sparks.set_bunching(0.0f);
  m_armor_sparks.set_count(0);

  init_legs();
  reset_legs_to_stance();
}

Spider::~Spider()
{
}

void
Spider::init_legs()
{
  struct Spec
  {
    bool near_side;
    int slot;
    int gait;
    float hx;
    float hy;
    float rx;
    float ry;
    float l1;
    float l2;
    float l3;
    float thick;
  };

  std::array<Spec, 8> const specs = {{
    {false, 0, 0,   2.0f,  12.0f, -176.0f, -7.0f, 108.0f,  98.0f, 66.0f, 0.34f},
    {false, 1, 1,  16.0f,  14.0f,  -88.0f, -8.0f,  98.0f,  88.0f, 58.0f, 0.32f},
    {false, 2, 0,  30.0f,  16.0f,  108.0f, -7.0f, 100.0f,  92.0f, 62.0f, 0.33f},
    {false, 3, 1,  44.0f,  14.0f,  190.0f, -5.0f, 116.0f, 104.0f, 70.0f, 0.35f},
    {true,  0, 1,   0.0f,  18.0f, -160.0f,  2.0f, 110.0f, 100.0f, 68.0f, 0.40f},
    {true,  1, 0,  14.0f,  20.0f,  -68.0f,  4.0f, 100.0f,  90.0f, 60.0f, 0.38f},
    {true,  2, 1,  28.0f,  22.0f,  124.0f,  4.0f, 102.0f,  94.0f, 64.0f, 0.39f},
    {true,  3, 0,  42.0f,  20.0f,  208.0f,  2.0f, 118.0f, 106.0f, 72.0f, 0.42f},
  }};

  for (size_t i = 0; i < 8; ++i)
  {
    Spec const& s = specs[i];
    Leg& leg = m_legs[i];
    leg.near_side = s.near_side;
    leg.slot = s.slot;
    leg.gait_group = s.gait;
    leg.hip_local = glm::vec2(s.hx, s.hy);
    leg.rest_offset_x = s.rx;
    leg.rest_offset_y = s.ry;
    leg.l1 = s.l1;
    leg.l2 = s.l2;
    leg.l3 = s.l3;
    leg.thickness = s.thick;
    leg.step_t = 1.0f;
    leg.stepping = false;
    leg.step_height = 55.0f;
  }
}

void
Spider::reset_legs_to_stance()
{
  float const dir = m_east ? 1.0f : -1.0f;
  for (Leg& leg : m_legs)
  {
    leg.foot = glm::vec2(pos.x + dir * leg.rest_offset_x, m_floor_y + leg.rest_offset_y);
    leg.step_start = leg.foot;
    leg.step_target = leg.foot;
    leg.step_t = 1.0f;
    leg.stepping = false;
  }
}

glm::vec2
Spider::get_waist_pos() const
{
  float const dir = m_east ? 1.0f : -1.0f;
  float const breathe = std::sin(m_anim_time * (m_phase >= 2 ? 5.2f : 3.2f)) * 4.5f;
  float const crouch_y = m_crouch_amount * 40.0f;
  float const rear_y = -m_rear_amount * 46.0f;
  float const recoil_x = -dir * m_recoil * 15.0f;
  return glm::vec2(pos.x + recoil_x, pos.y - BODY_BASE_HEIGHT + m_body_offset_y + breathe + crouch_y + rear_y);
}

glm::vec2
Spider::get_hip_pos(Leg const& leg) const
{
  float const dir = m_east ? 1.0f : -1.0f;
  glm::vec2 local(leg.hip_local.x * dir, leg.hip_local.y);
  float const pitch = m_thorax_pitch * dir;
  return get_waist_pos() + rotate_vec(local, pitch);
}

glm::vec2
Spider::get_belly_pos() const
{
  float const dir = m_east ? 1.0f : -1.0f;
  glm::vec2 local((42.0f + 16.0f * m_rear_amount) * dir, 22.0f - 8.0f * m_rear_amount);
  return get_waist_pos() + rotate_vec(local, m_thorax_pitch * dir);
}

bool
Spider::is_belly_exposed() const
{
  return m_rear_amount > 0.35f ||
         m_state == LEAP_AIR ||
         m_state == STAGGER;
}

surf::Color
Spider::get_tint(bool near_side) const
{
  float const depth = near_side ? 1.0f : 0.56f;

  if (m_state == DYING)
  {
    float const fade = std::clamp(1.0f - m_die_time / 1.60f, 0.0f, 1.0f);
    return surf::Color(1.0f * depth, 0.36f * depth, 0.22f * depth, fade);
  }

  if (m_flash_time > 0.0f)
  {
    return surf::Color(1.0f, 0.85f * depth + 0.15f, 0.72f * depth + 0.15f, 1.0f);
  }

  if (m_phase == 3)
  {
    float const pulse = 0.10f * std::sin(m_anim_time * 9.5f);
    return surf::Color(1.0f * depth, (0.30f + pulse) * depth, (0.24f + pulse) * depth, 1.0f);
  }

  if (m_phase == 2)
  {
    float const pulse = 0.06f * std::sin(m_anim_time * 6.5f);
    return surf::Color(1.0f * depth, (0.54f + pulse) * depth, (0.42f + pulse) * depth, 1.0f);
  }

  if (m_state == LEAP_WINDUP || m_state == CHARGE_WINDUP)
  {
    float const warn = 0.5f + 0.5f * std::sin(m_state_time * 26.0f);
    return surf::Color(1.0f * depth, (0.76f - 0.20f * warn) * depth, (0.64f - 0.26f * warn) * depth, 1.0f);
  }

  return surf::Color(0.95f * depth, 0.94f * depth, 0.96f * depth, 1.0f);
}

void
Spider::draw_segment(wstdisplay::Canvas& canvas, wstdisplay::Surface const& surf,
                     glm::vec2 const& a, glm::vec2 const& b,
                     float pivot_x, float tip_x, float pivot_y,
                     float thickness, bool flip_y, surf::Color const& color, float z_pos) const
{
  glm::vec2 const diff = b - a;
  float const dist = glm::length(diff);
  if (dist < 1.0f)
  {
    return;
  }

  float const span = tip_x - pivot_x;
  float const angle = glm::degrees(std::atan2(diff.y, diff.x));
  float const sx = dist / span;
  float const sy = thickness * (flip_y ? -1.0f : 1.0f);

  wstdisplay::Canvas::Scope scope(canvas);
  canvas.set_z(z_pos);
  canvas.translate(a.x, a.y);
  canvas.rotate(angle);
  canvas.scale(sx, sy);
  canvas.draw(surf, wstdisplay::DrawParams()
              .set_pos(geom::fpoint(-pivot_x, -pivot_y))
              .set_color(color));
}

void
Spider::draw_leg(wstdisplay::Canvas& canvas, Leg const& leg, surf::Color const& color, float z_pos) const
{
  glm::vec2 const hip = get_hip_pos(leg);
  glm::vec2 const foot = leg.foot;
  float const dir = m_east ? 1.0f : -1.0f;
  float const leg_side = (leg.slot >= 2) ? dir : -dir;

  glm::vec2 to_foot = foot - hip;
  float const reach = glm::length(to_foot);

  glm::vec2 ankle;
  bool const raised_front = (leg.slot >= 2) && (m_rear_amount > 0.25f || m_state == PHASE_ROAR);
  if (raised_front)
  {
    ankle = foot + glm::vec2(-leg_side * leg.l3 * 0.34f, -leg.l3 * 0.78f);
  }
  else if (m_state == LEAP_AIR || m_state == CEILING_ASCEND || m_state == CEILING_STALK || m_state == CEILING_DROP)
  {
    glm::vec2 const d = (reach > 1.0f) ? (to_foot / reach) : glm::vec2(leg_side, 0.5f);
    ankle = foot - glm::normalize(d + glm::vec2(-leg_side * 0.25f, 0.35f)) * leg.l3;
  }
  else
  {
    float const slant = (leg.slot == 0 || leg.slot == 3) ? 0.34f : 0.22f;
    ankle = foot + glm::vec2(-leg_side * leg.l3 * slant, -leg.l3 * 0.92f);
  }

  glm::vec2 const knee = solve_two_bone_up(hip, ankle, leg.l1, leg.l2);

  bool const flip_tarsus = (leg_side < 0.0f);
  draw_segment(canvas, m_femur,  hip,   knee,  18.6f, 173.4f, 36.0f, leg.thickness,         false,       color, z_pos);
  draw_segment(canvas, m_tibia,  knee,  ankle, 18.6f, 173.4f, 32.0f, leg.thickness * 0.92f, false,       color, z_pos + 0.4f);
  draw_segment(canvas, m_tarsus, ankle, foot,  15.5f, 144.5f, 28.0f, leg.thickness * 0.84f, flip_tarsus, color, z_pos + 0.8f);
}

void
Spider::draw_eyes(SceneContext& sc, glm::vec2 const& waist, float dir) const
{
  if (m_state == DYING && m_die_time > 0.7f)
  {
    return;
  }

  bool const flare = (m_state == LEAP_WINDUP || m_state == CHARGE_WINDUP ||
                      m_state == PHASE_ROAR || m_state == CEILING_DROP);
  float const pulse = 0.82f + 0.18f * std::sin(m_anim_time * (flare ? 24.0f : 7.0f));
  float const pitch = m_thorax_pitch * dir;

  struct EyeSpec
  {
    float x;
    float y;
    float r;
  };

  std::array<EyeSpec, 6> const eyes = {{
    {118.0f, 18.0f, 4.0f},
    {130.0f, 21.0f, 4.6f},
    {141.0f, 26.0f, 3.6f},
    {113.0f, 27.0f, 2.9f},
    {125.0f, 30.0f, 3.1f},
    {136.0f, 33.0f, 2.7f},
  }};

  surf::Color const rim(0.14f, 0.04f, 0.03f, 0.95f);
  surf::Color const outer = (m_phase >= 2 || flare)
    ? surf::Color(1.0f, flare ? 0.45f : 0.16f, 0.10f, 0.96f)
    : surf::Color(1.0f, 0.62f, 0.14f, 0.94f);
  surf::Color const core = flare
    ? surf::Color(1.0f, 0.96f, 0.82f, 0.98f)
    : surf::Color(1.0f, 0.88f, 0.56f, 0.95f);

  wstdisplay::Canvas& canvas = sc.color();
  wstdisplay::Canvas::Scope scope(canvas);
  canvas.set_z(m_z_pos + 2.5f);
  canvas.translate(waist.x, waist.y);
  canvas.rotate(glm::degrees(pitch));
  canvas.scale(0.68f * dir, 0.68f);

  for (EyeSpec const& e : eyes)
  {
    float const r = e.r * (flare ? 1.18f : 1.0f);
    canvas.fill_rect(geom::frect(e.x - r - 1.4f, e.y - r - 1.4f, e.x + r + 1.4f, e.y + r + 1.4f), rim);
    canvas.fill_rect(geom::frect(e.x - r, e.y - r, e.x + r, e.y + r), outer);
    canvas.fill_rect(geom::frect(e.x - r * 0.45f, e.y - r * 0.45f, e.x + r * 0.45f, e.y + r * 0.45f), core);
  }

  glm::vec2 const brow_local(131.0f * 0.68f * dir, 24.0f * 0.68f);
  glm::vec2 const brow_world = waist + rotate_vec(brow_local, pitch);
  Sprite glow = m_belly_light;
  glow.set_scale((flare ? 1.25f : 0.72f) * pulse);
  glow.set_alpha(flare ? 0.85f : 0.48f);
  glow.draw(sc.light(), brow_world, 0.0f);
  if (flare || m_phase >= 2)
  {
    glow.set_scale(0.55f * pulse);
    glow.set_alpha(flare ? 0.70f : 0.35f);
    glow.draw(sc.highlight(), brow_world, 118.0f);
  }
}

void
Spider::draw(SceneContext& sc)
{
  wstdisplay::Canvas& canvas = sc.color();

  if (m_silk_active)
  {
    wstdisplay::Canvas::Scope scope(canvas);
    canvas.set_z(m_z_pos - 8.0f);
    glm::vec2 const anchor = get_waist_pos();
    canvas.draw_line(geom::fpoint(anchor.x, -90.0f), geom::fpoint(anchor.x, anchor.y),
                     surf::Color(0.88f, 0.92f, 0.98f, 0.78f), 2.8f);
    if (m_state == CEILING_STALK)
    {
      bool const locked = (m_state_time > 0.76f);
      float const blink = 0.65f + 0.35f * std::sin(m_state_time * 32.0f);
      canvas.draw_line(geom::fpoint(m_drop_x, anchor.y), geom::fpoint(m_drop_x, m_floor_y),
                       surf::Color(1.0f, locked ? 0.25f : 0.45f, 0.22f, locked ? blink : 0.42f),
                       locked ? 3.2f : 1.6f);
      Sprite mark = m_belly_light;
      mark.set_scale(locked ? (2.2f * blink) : 1.35f);
      mark.set_alpha(locked ? (0.90f * blink) : 0.45f);
      mark.draw(sc.light(), glm::vec2(m_drop_x, m_floor_y - 6.0f), 0.0f);
      if (locked)
      {
        mark.set_scale(1.4f * blink);
        mark.draw(sc.highlight(), glm::vec2(m_drop_x, m_floor_y - 6.0f), 118.0f);
      }
    }
  }

  surf::Color const far_tint = get_tint(false);
  surf::Color const near_tint = get_tint(true);

  for (Leg const& leg : m_legs)
  {
    if (!leg.near_side)
    {
      draw_leg(canvas, leg, far_tint, m_z_pos - 6.0f + static_cast<float>(leg.slot) * 0.2f);
    }
  }

  float const dir = m_east ? 1.0f : -1.0f;
  glm::vec2 const waist = get_waist_pos();
  float const ab_pulse = 1.0f + 0.045f * std::sin(m_anim_time * (m_phase >= 2 ? 7.5f : 3.8f));

  {
    wstdisplay::Canvas::Scope scope(canvas);
    canvas.set_z(m_z_pos - 1.0f);
    canvas.translate(waist.x, waist.y);
    canvas.rotate(glm::degrees(m_abdomen_pitch * dir));
    canvas.scale(0.76f * dir * ab_pulse, 0.76f * (2.0f - ab_pulse));
    canvas.draw(m_abdomen, wstdisplay::DrawParams()
                .set_pos(geom::fpoint(-214.9f, -136.3f))
                .set_color(near_tint));
  }

  {
    wstdisplay::Canvas::Scope scope(canvas);
    canvas.set_z(m_z_pos + 1.0f);
    canvas.translate(waist.x, waist.y);
    canvas.rotate(glm::degrees(m_thorax_pitch * dir));
    canvas.scale(0.68f * dir, 0.68f);
    canvas.draw(m_thorax, wstdisplay::DrawParams()
                .set_pos(geom::fpoint(-43.9f, -63.1f))
                .set_color(near_tint));

    float const jaw_open = (m_state == REAR_VOLLEY || m_state == PHASE_ROAR ||
                            m_state == CHARGE_WINDUP || m_state == LEAP_WINDUP)
      ? (18.0f + 12.0f * std::sin(m_anim_time * 24.0f))
      : (4.0f * std::sin(m_anim_time * 8.0f));
    for (int j = 0; j < 2; ++j)
    {
      wstdisplay::Canvas::Scope fang_scope(canvas);
      canvas.set_z(m_z_pos + (j == 0 ? 0.5f : 2.2f));
      canvas.translate(134.0f + static_cast<float>(j) * 9.0f, 48.0f + static_cast<float>(j) * 4.0f);
      canvas.rotate(66.0f - jaw_open + static_cast<float>(j) * 14.0f);
      canvas.scale(0.36f, 0.42f);
      canvas.draw(m_tarsus, wstdisplay::DrawParams()
                  .set_pos(geom::fpoint(-15.5f, -28.0f))
                  .set_color(j == 0 ? far_tint : near_tint));
    }
  }

  draw_eyes(sc, waist, dir);

  for (Leg const& leg : m_legs)
  {
    if (leg.near_side)
    {
      draw_leg(canvas, leg, near_tint, m_z_pos + 5.0f + static_cast<float>(leg.slot) * 0.3f);
    }
  }

  if (m_state != DYING && is_belly_exposed())
  {
    glm::vec2 const belly = get_belly_pos();
    float const pulse = 0.85f + 0.22f * std::sin(m_anim_time * 14.0f);
    float const strength = (m_state == LEAP_AIR || m_state == STAGGER) ? 1.0f : m_rear_amount;
    m_belly_light.set_scale(2.6f * pulse);
    m_belly_light.set_alpha(0.92f * strength);
    m_belly_light.draw(sc.light(), belly, 0.0f);
    m_belly_light.set_scale(1.65f * pulse);
    m_belly_light.set_alpha(0.75f * strength);
    m_belly_light.draw(sc.highlight(), belly, 120.0f);
    m_belly_light.set_scale(1.0f);
  }

  m_sparks.draw(sc);
  m_armor_sparks.draw(sc);

  if (m_state == DYING)
  {
    std::array<glm::vec2, 3> const offsets = {{
      glm::vec2(-64.0f, -72.0f),
      glm::vec2(-110.0f, -88.0f),
      glm::vec2(-20.0f, -58.0f),
    }};
    for (int i = 0; i < 3; ++i)
    {
      float const start_t = static_cast<float>(i) * 0.32f;
      if (m_die_time >= start_t && m_die_time < start_t + 0.95f)
      {
        glm::vec2 const ep = waist + offsets[i];
        m_explosion.draw(sc.color(), ep, 118.0f + static_cast<float>(i));
      }
    }
    if (m_die_time < 1.35f)
    {
      m_belly_light.set_scale(3.4f);
      m_belly_light.set_alpha(0.90f * (1.0f - m_die_time / 1.35f));
      m_belly_light.draw(sc.light(), waist, 0.0f);
      m_belly_light.set_scale(1.0f);
    }
  }
}

void
Spider::update_legs(float delta, bool grounded, float stride_speed)
{
  float const dir = m_east ? 1.0f : -1.0f;

  if (m_state == DYING)
  {
    for (size_t i = 0; i < 8; ++i)
    {
      Leg& leg = m_legs[i];
      glm::vec2 const hip = get_hip_pos(leg);
      float const curl = std::min(1.0f, m_die_time * 1.45f);
      float const spasm = std::sin(m_die_time * 28.0f + static_cast<float>(i) * 2.1f) * 18.0f * (1.0f - curl * 0.7f);
      glm::vec2 const target(hip.x + (leg.slot >= 2 ? dir : -dir) * (44.0f - 26.0f * curl) + spasm * 0.5f,
                             m_floor_y - 8.0f * curl + spasm);
      leg.foot += (target - leg.foot) * std::min(1.0f, delta * 5.5f);
    }
    return;
  }

  if (!grounded)
  {
    for (Leg& leg : m_legs)
    {
      glm::vec2 const hip = get_hip_pos(leg);
      float const side = (leg.slot >= 2) ? dir : -dir;
      float const spread = (leg.slot == 0 || leg.slot == 3) ? 1.18f : 0.74f;
      float const tuck = (m_state == CEILING_ASCEND || m_state == CEILING_STALK) ? 0.55f : 0.94f;
      float const flutter = std::sin(m_anim_time * 18.0f + static_cast<float>(leg.slot) * 1.7f) * 15.0f;
      glm::vec2 const target(hip.x + side * (120.0f * spread * tuck) + flutter * 0.4f,
                             hip.y + 96.0f * tuck + flutter);
      leg.foot += (target - leg.foot) * std::min(1.0f, delta * 12.0f);
      leg.stepping = false;
      leg.step_t = 1.0f;
    }
    return;
  }

  int group_stepping[2] = {0, 0};
  for (Leg const& leg : m_legs)
  {
    if (leg.stepping)
    {
      group_stepping[leg.gait_group] += 1;
    }
  }

  float const step_duration = std::clamp(0.24f - stride_speed * 0.00024f, 0.09f, 0.22f);
  float const trigger_dist = std::clamp(44.0f + stride_speed * 0.055f, 44.0f, 84.0f);
  float const lead = std::clamp(m_vel.x * step_duration * 0.65f, -74.0f, 74.0f);

  for (size_t i = 0; i < 8; ++i)
  {
    Leg& leg = m_legs[i];
    bool const front_raised = (leg.slot >= 2) && (m_rear_amount > 0.2f || m_state == PHASE_ROAR);
    if (front_raised)
    {
      glm::vec2 const hip = get_hip_pos(leg);
      float const wave = std::sin(m_anim_time * 12.0f + static_cast<float>(i) * 1.35f);
      float const lift = (leg.slot == 3) ? 1.0f : 0.72f;
      glm::vec2 const target(
        hip.x + dir * (128.0f + 28.0f * wave) * lift,
        hip.y - (52.0f + 32.0f * std::cos(m_anim_time * 11.0f + static_cast<float>(i))) * m_rear_amount * lift);
      leg.foot += (target - leg.foot) * std::min(1.0f, delta * 13.0f);
      leg.stepping = false;
      leg.step_t = 1.0f;
      continue;
    }

    if (m_state == CHARGE_WINDUP && leg.slot == 3)
    {
      float const scrape = std::sin(m_state_time * 30.0f + (leg.near_side ? 0.0f : 3.14f));
      glm::vec2 const target(pos.x + dir * (leg.rest_offset_x + 32.0f * scrape),
                             m_floor_y + leg.rest_offset_y - std::max(0.0f, scrape) * 32.0f);
      leg.foot += (target - leg.foot) * std::min(1.0f, delta * 18.0f);
      leg.stepping = false;
      continue;
    }

    float const stance_scale = (m_rear_amount > 0.2f && leg.slot < 2) ? 1.15f : 1.0f;
    glm::vec2 const ideal(
      std::clamp(pos.x + dir * leg.rest_offset_x * stance_scale + lead, m_min_x - 160.0f, m_max_x + 160.0f),
      m_floor_y + leg.rest_offset_y);

    if (leg.stepping)
    {
      leg.step_t += delta / step_duration;
      if (leg.step_t >= 1.0f)
      {
        leg.step_t = 1.0f;
        leg.stepping = false;
        leg.foot = leg.step_target;
        m_body_offset_y = std::min(12.0f, m_body_offset_y + 2.2f);
      }
      else
      {
        float const t = leg.step_t;
        float const smooth = t * t * (3.0f - 2.0f * t);
        glm::vec2 p = glm::mix(leg.step_start, leg.step_target, smooth);
        p.y -= std::sin(t * 3.14159265f) * leg.step_height;
        leg.foot = p;
      }
    }
    else
    {
      float const dist = glm::length(ideal - leg.foot);
      int const other = 1 - leg.gait_group;
      if ((dist > trigger_dist && group_stepping[other] == 0) || dist > trigger_dist * 1.85f)
      {
        leg.stepping = true;
        leg.step_t = 0.0f;
        leg.step_start = leg.foot;
        leg.step_target = ideal;
        leg.step_height = std::clamp(40.0f + dist * 0.36f, 40.0f, 80.0f);
        group_stepping[leg.gait_group] += 1;
      }
    }
  }
}

void
Spider::update_body_pose(float delta)
{
  float target_rear = 0.0f;
  float target_crouch = 0.0f;
  float target_thorax = 0.0f;
  float target_abdomen = 0.0f;

  switch (m_state)
  {
    case IDLE:
      break;
    case STALK:
      target_thorax = std::sin(m_anim_time * 9.5f) * 0.055f;
      target_abdomen = -0.06f + std::sin(m_anim_time * 9.5f - 0.8f) * 0.075f;
      break;
    case REAR_VOLLEY:
      target_rear = (m_state_time < 0.30f) ? (m_state_time / 0.30f) :
                    (m_state_time > 1.55f ? std::max(0.0f, 1.0f - (m_state_time - 1.55f) / 0.30f) : 1.0f);
      target_thorax = -0.70f * target_rear;
      target_abdomen = 0.25f * target_rear;
      break;
    case LEAP_WINDUP:
      target_crouch = std::min(1.0f, m_state_time / 0.34f);
      target_thorax = -0.24f * target_crouch;
      target_abdomen = 0.18f * target_crouch;
      break;
    case LEAP_AIR:
      target_thorax = std::clamp(m_vel.y * 0.00055f, -0.48f, 0.38f);
      target_abdomen = -target_thorax * 0.55f;
      break;
    case LEAP_RECOVER:
      target_crouch = std::max(0.0f, 1.0f - m_state_time / 0.50f) * 0.88f;
      target_thorax = 0.18f * target_crouch;
      break;
    case CHARGE_WINDUP:
      target_crouch = 0.78f;
      target_thorax = 0.16f;
      target_abdomen = -0.20f;
      break;
    case CHARGE_RUSH:
      target_crouch = 0.34f;
      target_thorax = 0.20f;
      target_abdomen = -0.15f + std::sin(m_anim_time * 26.0f) * 0.065f;
      break;
    case STAGGER:
      target_rear = 0.78f * std::clamp(1.0f - m_state_time / 1.0f, 0.28f, 1.0f);
      target_thorax = -0.60f * target_rear + std::sin(m_state_time * 20.0f) * 0.08f;
      target_abdomen = 0.28f;
      break;
    case CEILING_ASCEND:
    case CEILING_STALK:
      target_thorax = 0.28f;
      target_abdomen = -0.22f;
      break;
    case CEILING_DROP:
      target_thorax = 0.54f;
      target_abdomen = -0.36f;
      break;
    case PHASE_ROAR:
      target_rear = 1.0f;
      target_thorax = -0.82f + std::sin(m_state_time * 32.0f) * 0.09f;
      target_abdomen = 0.32f;
      break;
    case DYING:
      target_crouch = std::min(1.0f, m_die_time * 1.35f) * 1.50f;
      target_thorax = 0.36f * target_crouch;
      target_abdomen = -0.26f * target_crouch;
      break;
  }

  float const k = 1.0f - std::exp(-delta * 12.0f);
  m_rear_amount += (target_rear - m_rear_amount) * k;
  m_crouch_amount += (target_crouch - m_crouch_amount) * k;
  m_thorax_pitch += (target_thorax - m_thorax_pitch) * k;

  float const ab_force = (target_abdomen - m_abdomen_pitch) * 65.0f - m_abdomen_vel * 9.0f;
  m_abdomen_vel += ab_force * delta;
  m_abdomen_pitch += m_abdomen_vel * delta;

  m_body_offset_y += (0.0f - m_body_offset_y) * (1.0f - std::exp(-delta * 10.0f));
  m_recoil = std::max(0.0f, m_recoil - delta * 5.0f);
}

void
Spider::enter_state(State next)
{
  m_state = next;
  m_state_time = 0.0f;
  m_shots_fired = 0;
  m_vel = glm::vec2(0.0f, 0.0f);

  if (next != CEILING_ASCEND && next != CEILING_STALK && next != CEILING_DROP)
  {
    m_silk_active = false;
  }
}

void
Spider::choose_next_attack()
{
  m_attack_index += 1;

  if (m_phase == 1)
  {
    if (m_attack_index % 2 == 1)
    {
      enter_state(REAR_VOLLEY);
    }
    else
    {
      m_leap_chain = 0;
      enter_state(LEAP_WINDUP);
    }
  }
  else if (m_phase == 2)
  {
    switch (m_attack_index % 4)
    {
      case 1: enter_state(CHARGE_WINDUP); break;
      case 2: enter_state(REAR_VOLLEY); break;
      case 3: enter_state(CEILING_ASCEND); break;
      default:
        m_leap_chain = 0;
        enter_state(LEAP_WINDUP);
        break;
    }
  }
  else
  {
    switch (m_attack_index % 4)
    {
      case 1: enter_state(CEILING_ASCEND); break;
      case 2:
        m_leap_chain = 1;
        enter_state(LEAP_WINDUP);
        break;
      case 3: enter_state(CHARGE_WINDUP); break;
      default: enter_state(REAR_VOLLEY); break;
    }
  }
}

void
Spider::throw_glue(float speed_scale, float spread_x)
{
  Doll const* const doll = Doll::current();
  if (!doll)
  {
    return;
  }

  float const dir = m_east ? 1.0f : -1.0f;
  glm::vec2 const mouth = get_waist_pos() + rotate_vec(glm::vec2(96.0f * dir, 14.0f), m_thorax_pitch * dir);
  glm::vec2 const target = doll->get_pos() + glm::vec2(spread_x, -92.0f);
  float const dx = target.x - mouth.x;
  float const flight = std::clamp(std::abs(dx) / (370.0f * speed_scale), 0.45f, 1.18f);
  float const vx = dx / flight;
  float const vy = (target.y - mouth.y - 0.5f * GLUE_GRAVITY * flight * flight) / flight;

  bool const puddle = (m_phase >= 2);
  Sector::current()->add(std::make_shared<GlueGlob>(mouth, glm::vec2(vx, vy), m_floor_y, puddle));
}

void
Spider::spawn_shockwaves()
{
  if (!Sector::current())
  {
    return;
  }

  float const speed = (m_phase >= 3) ? 445.0f : 365.0f;
  Sector::current()->add(std::make_shared<ShockRipple>(glm::vec2(pos.x - 42.0f, m_floor_y), -speed, m_min_x - 140.0f, m_max_x + 140.0f));
  Sector::current()->add(std::make_shared<ShockRipple>(glm::vec2(pos.x + 42.0f, m_floor_y),  speed, m_min_x - 140.0f, m_max_x + 140.0f));
  g_app.sound().play_land();
  m_shake_time = 0.28f;
  m_body_offset_y = 28.0f;
}

void
Spider::update_contact()
{
  Doll* const doll = Doll::current();
  if (!doll || m_state == CEILING_ASCEND || m_state == CEILING_STALK)
  {
    return;
  }

  glm::vec2 const dp = doll->get_pos();
  glm::vec2 const center = get_waist_pos();
  if (std::abs(dp.x - center.x) < 92.0f &&
      dp.y >= center.y - 58.0f &&
      dp.y - 175.0f <= center.y + 68.0f)
  {
    int const dmg = (m_state == CHARGE_RUSH || m_state == CEILING_DROP) ? 3
      : (m_state == LEAP_AIR ? 2 : 1);
    doll->hit(dmg);
  }
}

void
Spider::update(float delta)
{
  m_anim_time += delta;
  m_flash_time = std::max(0.0f, m_flash_time - delta);
  m_sparks.update(delta);
  m_armor_sparks.update(delta);
  if (m_spark_time > 0.0f)
  {
    m_spark_time = std::max(0.0f, m_spark_time - delta);
    if (m_spark_time <= 0.0f)
    {
      m_sparks.set_count(0);
    }
  }
  if (m_armor_spark_time > 0.0f)
  {
    m_armor_spark_time = std::max(0.0f, m_armor_spark_time - delta);
    if (m_armor_spark_time <= 0.0f)
    {
      m_armor_sparks.set_count(0);
    }
  }

  if (m_shake_time > 0.0f)
  {
    m_shake_time = std::max(0.0f, m_shake_time - delta);
    if (Camera* const cam = Camera::current())
    {
      float const mag = (m_shake_time / 0.28f) * 7.0f;
      glm::vec2 const cp = cam->get_pos();
      float nx = cp.x + std::sin(m_anim_time * 95.0f) * mag * 0.45f;
      float ny = cp.y + std::cos(m_anim_time * 115.0f) * mag;
      if (SpiderArena::current())
      {
        nx = std::clamp(nx, 494.0f, 906.0f);
        ny = std::clamp(ny, 298.0f, 376.0f);
      }
      cam->set_pos(nx, ny);
    }
  }

  if (m_state == DYING)
  {
    m_die_time += delta;
    m_explosion.update(delta);
    update_body_pose(delta);
    update_legs(delta, true, 0.0f);
    if (m_die_time >= 1.60f)
    {
      if (!m_callback.empty())
      {
        try
        {
          Sector::current()->call_script_function(m_callback);
        }
        catch (std::exception const& err)
        {
          std::cerr << "Spider callback failed: " << err.what() << "\n";
        }
      }
      remove();
    }
    return;
  }

  Doll const* const doll = Doll::current();
  if (!doll)
  {
    return;
  }

  bool const cutscene = GameSession::current() && GameSession::current()->is_cutscene();
  bool const active = GameSession::current() && GameSession::current()->is_active() && !cutscene;

  if (m_state == IDLE)
  {
    m_east = doll->get_pos().x >= pos.x;
    update_body_pose(delta);
    update_legs(delta, true, 0.0f);

    SpiderArena const* const arena = SpiderArena::current();
    if (arena && !arena->is_ready())
    {
      return;
    }
    float const trigger_dist = arena ? 850.0f : 360.0f;
    if (active && std::abs(doll->get_pos().x - pos.x) < trigger_dist)
    {
      enter_state(STALK);
      m_move_dir = m_east ? 1.0f : -1.0f;
    }
    return;
  }

  if (!active)
  {
    update_body_pose(delta);
    update_legs(delta, pos.y >= m_floor_y - 2.0f, 0.0f);
    return;
  }

  m_state_time += delta;
  bool grounded = true;
  float stride_speed = 0.0f;

  switch (m_state)
  {
    case IDLE:
    case DYING:
      break;

    case PHASE_ROAR:
      if (std::abs(doll->get_pos().x - pos.x) > 35.0f)
      {
        m_east = doll->get_pos().x >= pos.x;
      }
      if (m_state_time >= 0.85f)
      {
        if (m_phase == 2)
        {
          m_attack_index = 1;
          enter_state(CHARGE_WINDUP);
        }
        else
        {
          m_attack_index = 1;
          enter_state(CEILING_ASCEND);
        }
      }
      break;

    case STALK:
    {
      float const dx = doll->get_pos().x - pos.x;
      if (std::abs(dx) > 35.0f)
      {
        m_east = dx >= 0.0f;
      }
      float const want_dist = (m_phase >= 2) ? 250.0f : 310.0f;
      if (std::abs(dx) > want_dist + 60.0f)
      {
        m_move_dir = (dx > 0.0f) ? 1.0f : -1.0f;
      }
      else if (std::abs(dx) < want_dist - 100.0f)
      {
        m_move_dir = (dx > 0.0f) ? -1.0f : 1.0f;
      }

      float const speed = (m_phase == 3) ? 260.0f : (m_phase == 2 ? 205.0f : 150.0f);
      m_vel.x = m_move_dir * speed;
      pos.x = std::clamp(pos.x + m_vel.x * delta, m_min_x, m_max_x);
      if (pos.x <= m_min_x + 2.0f)
      {
        m_move_dir = 1.0f;
      }
      else if (pos.x >= m_max_x - 2.0f)
      {
        m_move_dir = -1.0f;
      }
      stride_speed = speed;

      float const dur = (m_phase == 3) ? 0.65f : (m_phase == 2 ? 0.88f : 1.15f);
      if (m_state_time >= dur)
      {
        choose_next_attack();
      }
    }
    break;

    case REAR_VOLLEY:
    {
      if (std::abs(doll->get_pos().x - pos.x) > 35.0f)
      {
        m_east = doll->get_pos().x >= pos.x;
      }
      int const total_shots = (m_phase == 3) ? 4 : (m_phase == 2 ? 3 : 2);
      float const first_t = 0.42f;
      float const interval = (m_phase == 3) ? 0.24f : 0.34f;
      if (m_shots_fired < total_shots && m_state_time >= first_t + static_cast<float>(m_shots_fired) * interval)
      {
        float const spread = (m_shots_fired == 0) ? 0.0f : ((m_shots_fired % 2 == 1) ? -92.0f : 92.0f);
        throw_glue(m_phase >= 2 ? 1.18f : 1.0f, spread);
        m_shots_fired += 1;
        m_abdomen_vel -= 3.8f;
      }
      if (m_state_time >= 1.80f)
      {
        enter_state(STALK);
      }
    }
    break;

    case LEAP_WINDUP:
    {
      if (std::abs(doll->get_pos().x - pos.x) > 35.0f)
      {
        m_east = doll->get_pos().x >= pos.x;
      }
      float const windup = (m_phase == 3) ? 0.36f : 0.46f;
      if (m_state_time >= windup)
      {
        glm::vec2 const dp = doll->get_pos();
        bool const player_high = (dp.y < m_floor_y - 90.0f);
        float const target_x = std::clamp(dp.x, m_min_x + 20.0f, m_max_x - 20.0f);
        float const flight = player_high ? 1.06f : ((m_phase == 3) ? 0.86f : 0.96f);
        float const vx = std::clamp((target_x - pos.x) / flight, -600.0f, 600.0f);
        float const vy = -0.5f * LEAP_GRAVITY * flight;
        enter_state(LEAP_AIR);
        m_vel = glm::vec2(vx, vy);
        g_app.sound().play_jump();
      }
    }
    break;

    case LEAP_AIR:
    {
      grounded = false;
      m_vel.y += LEAP_GRAVITY * delta;
      pos += m_vel * delta;
      pos.x = std::clamp(pos.x, m_min_x, m_max_x);
      if (pos.y >= m_floor_y)
      {
        pos.y = m_floor_y;
        m_vel = glm::vec2(0.0f, 0.0f);
        spawn_shockwaves();
        if (m_leap_chain > 0)
        {
          m_leap_chain -= 1;
          enter_state(LEAP_WINDUP);
        }
        else
        {
          enter_state(LEAP_RECOVER);
        }
      }
    }
    break;

    case LEAP_RECOVER:
    {
      float const rec = (m_phase == 3) ? 0.40f : 0.56f;
      if (m_state_time >= rec)
      {
        enter_state(STALK);
      }
    }
    break;

    case CHARGE_WINDUP:
    {
      if (std::abs(doll->get_pos().x - pos.x) > 35.0f)
      {
        m_east = doll->get_pos().x >= pos.x;
      }
      float const windup = (m_phase == 3) ? 0.42f : 0.54f;
      if (m_state_time >= windup)
      {
        enter_state(CHARGE_RUSH);
        m_move_dir = m_east ? 1.0f : -1.0f;
        g_app.sound().play(Pathname("sounds/pan_swoop.wav"), 0.88f, 1.15f);
      }
    }
    break;

    case CHARGE_RUSH:
    {
      float const speed = (m_phase == 3) ? 600.0f : 520.0f;
      m_vel.x = m_move_dir * speed;
      pos.x += m_vel.x * delta;
      stride_speed = speed;
      bool const hit_edge = (pos.x <= m_min_x) || (pos.x >= m_max_x);
      pos.x = std::clamp(pos.x, m_min_x, m_max_x);
      if (hit_edge || m_state_time >= 1.20f)
      {
        if (hit_edge)
        {
          m_shake_time = 0.24f;
          g_app.sound().play_land();
        }
        enter_state(STAGGER);
      }
    }
    break;

    case STAGGER:
    {
      float const dur = (m_phase == 3) ? 0.78f : 0.96f;
      if (m_state_time >= dur)
      {
        enter_state(STALK);
      }
    }
    break;

    case CEILING_ASCEND:
    {
      grounded = false;
      m_silk_active = true;
      pos.y -= 820.0f * delta;
      if (pos.y <= CEILING_Y)
      {
        pos.y = CEILING_Y;
        m_drop_x = std::clamp(doll->get_pos().x, m_min_x + 40.0f, m_max_x - 40.0f);
        enter_state(CEILING_STALK);
        m_silk_active = true;
      }
    }
    break;

    case CEILING_STALK:
    {
      grounded = false;
      m_silk_active = true;
      if (m_state_time < 0.76f)
      {
        float const want_x = std::clamp(doll->get_pos().x, m_min_x + 40.0f, m_max_x - 40.0f);
        m_drop_x += (want_x - m_drop_x) * std::min(1.0f, delta * 8.0f);
        pos.x = m_drop_x;
      }
      if (m_state_time >= 1.14f)
      {
        enter_state(CEILING_DROP);
        m_silk_active = true;
        m_vel = glm::vec2(0.0f, 220.0f);
        g_app.sound().play(Pathname("sounds/pan_swoop.wav"), 0.88f, 0.82f);
      }
    }
    break;

    case CEILING_DROP:
    {
      grounded = false;
      m_silk_active = true;
      m_vel.y += 2350.0f * delta;
      pos.y += m_vel.y * delta;
      if (pos.y >= m_floor_y)
      {
        pos.y = m_floor_y;
        m_silk_active = false;
        spawn_shockwaves();
        enter_state(STAGGER);
      }
    }
    break;
  }

  update_body_pose(delta);
  update_legs(delta, grounded, stride_speed);
  update_contact();
}

std::optional<glm::vec2>
Spider::get_target() const
{
  if (m_state == DYING || m_state == IDLE || m_state == CEILING_ASCEND || m_state == CEILING_STALK)
  {
    return std::nullopt;
  }
  return get_belly_pos();
}

bool
Spider::on_shot(glm::vec2 const& shot_pos, int damage)
{
  if (m_state == DYING || m_state == IDLE || m_state == CEILING_ASCEND || m_state == CEILING_STALK)
  {
    return false;
  }

  glm::vec2 const belly = get_belly_pos();
  bool const exposed = is_belly_exposed();
  float const belly_rx = exposed ? 98.0f : 80.0f;
  float const belly_up = exposed ? 76.0f : 44.0f;
  float const belly_dn = exposed ? 78.0f : 56.0f;

  bool const hit_belly =
    std::abs(shot_pos.x - belly.x) <= belly_rx &&
    shot_pos.y >= belly.y - belly_up &&
    shot_pos.y <= belly.y + belly_dn;

  glm::vec2 const waist = get_waist_pos();
  bool const hit_body =
    std::abs(shot_pos.x - waist.x) <= 112.0f &&
    shot_pos.y >= waist.y - 86.0f &&
    shot_pos.y <= waist.y + 68.0f;

  if (!hit_belly && !hit_body)
  {
    return false;
  }

  if (m_state == PHASE_ROAR)
  {
    m_armor_sparks.set_count(0);
    m_armor_sparks.set_pos(shot_pos);
    m_armor_sparks.set_count(12);
    m_armor_spark_time = 0.25f;
    return true;
  }

  int dealt = 0;
  if (hit_belly && exposed)
  {
    dealt = damage * 2;
    m_sparks.set_count(0);
    m_sparks.set_pos(shot_pos);
    m_sparks.set_count(22);
    m_spark_time = 0.40f;
    m_recoil = 1.0f;
    m_abdomen_vel += 4.5f;
  }
  else if (hit_belly)
  {
    dealt = damage;
    m_sparks.set_count(0);
    m_sparks.set_pos(shot_pos);
    m_sparks.set_count(9);
    m_spark_time = 0.34f;
    m_recoil = 0.40f;
  }
  else
  {
    dealt = (m_phase >= 3) ? damage : 0;
    m_armor_sparks.set_count(0);
    m_armor_sparks.set_pos(shot_pos);
    m_armor_sparks.set_count(12);
    m_armor_spark_time = 0.25f;
  }

  if (dealt > 0)
  {
    m_energy = std::max(0, m_energy - dealt);
    m_flash_time = 0.12f;

    int const next_phase = (m_energy <= m_max_energy / 3) ? 3 :
                           (m_energy <= m_max_energy * 2 / 3 ? 2 : 1);
    if (m_energy <= 0)
    {
      enter_state(DYING);
      m_die_time = 0.0f;
      m_shake_time = 0.28f;
      m_sparks.set_count(0);
      m_sparks.set_pos(waist);
      m_sparks.set_count(44);
      m_spark_time = 1.55f;
      g_app.sound().play(Pathname("sounds/arena_rise.wav"), 1.0f, 0.72f);
    }
    else if (next_phase > m_phase)
    {
      m_phase = next_phase;
      m_leap_chain = 0;
      if (pos.y >= m_floor_y - 4.0f)
      {
        enter_state(PHASE_ROAR);
        m_shake_time = 0.24f;
      }
      g_app.sound().play(Pathname("sounds/arena_rise.wav"), 0.95f, (m_phase == 3) ? 1.32f : 1.18f);
    }
  }

  return true;
}

}

/* EOF */
