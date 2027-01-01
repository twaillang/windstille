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
#include <wstdisplay/surface.hpp>
#include <wstdisplay/surface_manager.hpp>

#include "app/app.hpp"
#include "display/scene_context.hpp"
#include "engine/sector.hpp"
#include "objects/doll.hpp"
#include "objects/spider_arena.hpp"
#include "particles/spark_drawer.hpp"
#include "screen/game_session.hpp"
#include "sprite2d/manager.hpp"
#include "sprite3d/manager.hpp"
#include "util/file_reader.hpp"
#include "util/pathname.hpp"

namespace windstille {

namespace {

int const DEFAULT_ENERGY = 24;
float const GLUE_GRAVITY = 520.0f;
float const GLUE_DURATION = 1.4f;
float const GLUE_LIFE = 2.6f;

class GlueGlob : public GameObject
{
private:
  glm::vec2 m_pos;
  glm::vec2 m_vel;
  float m_floor_y;
  float m_time;
  wstdisplay::Surface m_blob;
  Sprite m_light;

public:
  GlueGlob(glm::vec2 const& pos, glm::vec2 const& vel, float floor_y) :
    m_pos(pos),
    m_vel(vel),
    m_floor_y(floor_y),
    m_time(0.0f),
    m_blob(g_app.surface().get(Pathname("images/particles/smoke2.png"))),
    m_light(g_app.sprite().create(Pathname("images/light.sprite")))
  {
    m_light.set_blend(wstdisplay::Blend::Add);
  }

  void draw(SceneContext& sc) override
  {
    m_light.draw(sc.light(), m_pos, 0.0f);

    wstdisplay::Canvas& canvas = sc.color();
    wstdisplay::Canvas::Scope scope(canvas);
    canvas.set_z(110.0f);
    float const w = m_blob.get_width();
    float const h = m_blob.get_height();
    canvas.draw(m_blob, wstdisplay::DrawParams()
                .set_pos(geom::fpoint(m_pos.x - w * 0.45f, m_pos.y - h * 0.45f))
                .set_scale(0.9f)
                .set_color(surf::Color(0.78f, 0.95f, 0.55f, 0.92f)));
    canvas.draw(m_blob, wstdisplay::DrawParams()
                .set_pos(geom::fpoint(m_pos.x - m_vel.x * 0.04f - w * 0.3f,
                                      m_pos.y - m_vel.y * 0.04f - h * 0.3f))
                .set_scale(0.6f)
                .set_color(surf::Color(0.75f, 0.90f, 0.50f, 0.55f)));
  }

  void update(float delta) override
  {
    m_time += delta;
    m_vel.y += GLUE_GRAVITY * delta;
    m_pos += m_vel * delta;

    if (Doll* const doll = Doll::current())
    {
      glm::vec2 const dp = doll->get_pos();
      if (std::abs(m_pos.x - dp.x) < 42.0f &&
          m_pos.y >= dp.y - 185.0f &&
          m_pos.y <= dp.y + 10.0f)
      {
        doll->set_glued(GLUE_DURATION);
        doll->hit(1);
        remove();
        return;
      }
    }

    if (m_pos.y > m_floor_y + 16.0f || m_time > GLUE_LIFE)
    {
      remove();
    }
  }
};

}

Spider::Spider(ReaderMapping const& props) :
  m_sprite(g_app.sprite3d().create(Pathname("models/characters/spider/spider.wsprite"))),
  m_belly_light(g_app.sprite().create(Pathname("images/laserpointer_light.sprite"))),
  m_explosion(g_app.sprite().create(Pathname("images/explosion.sprite"))),
  m_sparks(),
  m_z_pos(50.0f),
  m_min_x(465.0f),
  m_max_x(730.0f),
  m_callback(),
  m_state(IDLE),
  m_energy(DEFAULT_ENERGY),
  m_max_energy(DEFAULT_ENERGY),
  m_east(true),
  m_move_dir(1.0f),
  m_state_time(0.0f),
  m_walk_phase(0.0f),
  m_rear_amount(0.0f),
  m_flash_time(0.0f),
  m_die_time(0.0f),
  m_threw_glue(false),
  m_threw_second_glue(false),
  m_attack_count(0)
{
  props.read("name", name);
  props.read("pos", pos);
  props.read("z-pos", m_z_pos);
  props.read("min-x", m_min_x);
  props.read("max-x", m_max_x);
  props.read("energy", m_max_energy);
  props.read("callback", m_callback);
  m_energy = m_max_energy;

  m_belly_light.set_blend(wstdisplay::Blend::Add);
  m_sprite.set_pose("Default", 0.0f, m_east);

  m_sparks.set_drawer(new SparkDrawer(surf::Color(1.0f, 0.7f, 0.3f), 2.5f));
  m_sparks.set_count(0);
  m_sparks.set_gravity(0.0f, 1.5f);
  m_sparks.set_velocity(120.0f, 420.0f);
  m_sparks.set_lifetime(0.5f);
  m_sparks.set_bunching(0.0f);
  m_sparks.set_count(28);
}

Spider::~Spider()
{
}

glm::vec2
Spider::get_belly_pos() const
{
  float const dir = m_east ? 1.0f : -1.0f;
  float const x_off = (35.0f + 50.0f * m_rear_amount) * dir;
  float const y_off = -58.0f - 48.0f * m_rear_amount;
  return pos + glm::vec2(x_off, y_off);
}

surf::Color
Spider::get_tint() const
{
  if (m_state == DYING)
  {
    float const fade = std::clamp(1.0f - m_die_time / 1.1f, 0.0f, 1.0f);
    return surf::Color(1.0f, 0.45f, 0.3f, fade);
  }

  if (m_flash_time > 0.0f)
  {
    return surf::Color(1.0f, 0.85f, 0.65f, 1.0f);
  }

  if (is_enraged())
  {
    float const pulse = 0.08f * std::sin(m_walk_phase * 2.5f);
    return surf::Color(1.0f, 0.42f + pulse, 0.32f + pulse, 1.0f);
  }

  if (m_state == LUNGE_WINDUP)
  {
    return surf::Color(1.0f, 0.65f, 0.45f, 1.0f);
  }

  return surf::Color(1.0f, 1.0f, 1.0f, 1.0f);
}

void
Spider::draw(SceneContext& sc)
{
  float const dir = m_east ? 1.0f : -1.0f;
  float const bob = (m_state == PACE || m_state == LUNGE) ? std::abs(std::sin(m_walk_phase)) * 7.0f : 0.0f;
  float const rock = (m_state == PACE) ? std::sin(m_walk_phase) * 3.0f : 0.0f;
  float const windup_dip = (m_state == LUNGE_WINDUP) ? 10.0f : 0.0f;
  float const rear_deg = -dir * (m_rear_amount * 34.0f) + rock;

  m_sprite.set_pose("Default", 0.0f, m_east);
  m_sprite.set_color(get_tint());

  {
    wstdisplay::Canvas& canvas = sc.color();
    wstdisplay::Canvas::Scope scope(canvas);
    canvas.translate(pos.x, pos.y - bob + windup_dip);
    canvas.rotate(rear_deg);
    m_sprite.draw(canvas, glm::vec2(0.0f, 0.0f), m_z_pos);
  }

  if (m_state != DYING && m_rear_amount > 0.25f)
  {
    glm::vec2 const belly = get_belly_pos();
    m_belly_light.set_scale(2.2f);
    m_belly_light.set_alpha(0.75f * m_rear_amount);
    m_belly_light.draw(sc.light(), belly, 0.0f);
    m_belly_light.set_alpha(0.55f * m_rear_amount);
    m_belly_light.draw(sc.highlight(), belly, 120.0f);
    m_belly_light.set_scale(1.0f);
  }

  if (m_state == DYING)
  {
    m_sparks.draw(sc);
    if (m_die_time < 0.7f)
    {
      glm::vec2 const exp_pos = pos + glm::vec2(-64.0f, -196.0f);
      m_explosion.draw(sc.color(), exp_pos, m_z_pos + 10.0f);
      m_belly_light.set_alpha(0.8f);
      m_belly_light.draw(sc.light(), pos + glm::vec2(0.0f, -80.0f), 0.0f);
    }
  }
}

void
Spider::throw_glue(float speed_scale)
{
  Doll const* const doll = Doll::current();
  if (!doll)
  {
    return;
  }

  float const dir = m_east ? 1.0f : -1.0f;
  glm::vec2 const mouth = pos + glm::vec2(dir * 95.0f, -145.0f);
  glm::vec2 const target = doll->get_pos() + glm::vec2(0.0f, -90.0f);
  float const dx = target.x - mouth.x;
  float const flight = std::clamp(std::abs(dx) / (300.0f * speed_scale), 0.55f, 1.35f);
  float const vx = dx / flight;
  float const vy = (target.y - mouth.y - 0.5f * GLUE_GRAVITY * flight * flight) / flight;

  Sector::current()->add(std::make_shared<GlueGlob>(mouth, glm::vec2(vx, vy), pos.y));
}

void
Spider::update_contact()
{
  Doll* const doll = Doll::current();
  if (!doll)
  {
    return;
  }

  glm::vec2 const dp = doll->get_pos();
  if (std::abs(dp.x - pos.x) < 110.0f && std::abs(dp.y - pos.y) < 100.0f)
  {
    doll->hit(2);
  }
}

void
Spider::update(float delta)
{
  m_flash_time = std::max(0.0f, m_flash_time - delta);

  if (m_state == DYING)
  {
    m_die_time += delta;
    m_explosion.update(delta);
    m_sparks.update(delta);
    if (m_die_time >= 1.1f)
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
    SpiderArena const* const arena = SpiderArena::current();
    if (arena && !arena->is_ready())
    {
      return;
    }
    float const trigger_dist = arena ? 850.0f : 360.0f;
    if (active && std::abs(doll->get_pos().x - pos.x) < trigger_dist)
    {
      m_state = PACE;
      m_state_time = 0.0f;
      m_move_dir = 1.0f;
    }
    return;
  }

  if (!active)
  {
    return;
  }

  bool const enraged = is_enraged();
  m_state_time += delta;
  m_walk_phase += delta * (enraged ? 11.0f : 7.0f);

  switch (m_state)
  {
    case IDLE:
    case DYING:
      break;

    case PACE:
    {
      m_rear_amount = std::max(0.0f, m_rear_amount - delta * 3.0f);
      m_east = doll->get_pos().x >= pos.x;

      float const speed = enraged ? 205.0f : 115.0f;
      pos.x += m_move_dir * speed * delta;
      if (pos.x <= m_min_x)
      {
        pos.x = m_min_x;
        m_move_dir = 1.0f;
      }
      else if (pos.x >= m_max_x)
      {
        pos.x = m_max_x;
        m_move_dir = -1.0f;
      }

      float const pace_duration = enraged ? 1.05f : 1.65f;
      if (m_state_time >= pace_duration)
      {
        m_state_time = 0.0f;
        m_attack_count += 1;
        if (enraged && (m_attack_count % 2 == 0))
        {
          m_state = LUNGE_WINDUP;
        }
        else
        {
          m_state = REAR;
          m_threw_glue = false;
          m_threw_second_glue = false;
        }
      }
    }
    break;

    case REAR:
    {
      float const hold_end = enraged ? 1.55f : 1.85f;
      float const total_end = hold_end + 0.35f;

      if (m_state_time < 0.35f)
      {
        m_rear_amount = std::min(1.0f, m_state_time / 0.35f);
      }
      else if (m_state_time < hold_end)
      {
        m_rear_amount = 1.0f;
        if (!m_threw_glue && m_state_time >= 0.65f)
        {
          m_threw_glue = true;
          throw_glue(enraged ? 1.15f : 1.0f);
        }
        if (enraged && !m_threw_second_glue && m_state_time >= 1.05f)
        {
          m_threw_second_glue = true;
          throw_glue(0.9f);
        }
      }
      else
      {
        m_rear_amount = std::max(0.0f, 1.0f - (m_state_time - hold_end) / 0.35f);
      }

      if (m_state_time >= total_end)
      {
        m_rear_amount = 0.0f;
        m_state = PACE;
        m_state_time = 0.0f;
        m_move_dir = (pos.x > (m_min_x + m_max_x) * 0.5f) ? -1.0f : 1.0f;
      }
    }
    break;

    case LUNGE_WINDUP:
    {
      m_east = doll->get_pos().x >= pos.x;
      if (m_state_time >= 0.38f)
      {
        m_state = LUNGE;
        m_state_time = 0.0f;
        m_move_dir = m_east ? 1.0f : -1.0f;
      }
    }
    break;

    case LUNGE:
    {
      pos.x = std::clamp(pos.x + m_move_dir * 340.0f * delta, m_min_x, m_max_x);
      if (m_state_time >= 0.55f)
      {
        m_state = REAR;
        m_state_time = 0.0f;
        m_threw_glue = false;
        m_threw_second_glue = false;
      }
    }
    break;
  }

  update_contact();
}

std::optional<glm::vec2>
Spider::get_target() const
{
  if (m_state == DYING || m_state == IDLE)
  {
    return std::nullopt;
  }
  else
  {
    return get_belly_pos();
  }
}

bool
Spider::on_shot(glm::vec2 const& shot_pos, int damage)
{
  if (m_state == DYING || m_state == IDLE)
  {
    return false;
  }

  glm::vec2 const belly = get_belly_pos();
  float const belly_rx = (m_rear_amount > 0.3f) ? 95.0f : 55.0f;
  float const belly_ry = (m_rear_amount > 0.3f) ? 80.0f : 44.0f;

  bool const hit_belly =
    std::abs(shot_pos.x - belly.x) <= belly_rx &&
    std::abs(shot_pos.y - belly.y) <= belly_ry;

  float const body_rx = (m_rear_amount > 0.3f) ? 85.0f : 115.0f;
  bool const hit_body =
    std::abs(shot_pos.x - pos.x) <= body_rx &&
    shot_pos.y >= pos.y - 175.0f &&
    shot_pos.y <= pos.y + 10.0f;

  if (!hit_belly && !hit_body)
  {
    return false;
  }

  int dealt = 0;
  if (hit_belly && m_rear_amount > 0.3f)
  {
    dealt = damage * 2;
  }
  else if (hit_belly)
  {
    dealt = damage;
  }
  else if (is_enraged())
  {
    dealt = damage;
  }

  if (dealt > 0)
  {
    m_energy = std::max(0, m_energy - dealt);
    m_flash_time = 0.14f;
    if (m_energy <= 0)
    {
      m_state = DYING;
      m_die_time = 0.0f;
      m_rear_amount = 0.0f;
      m_sparks.set_pos(pos + glm::vec2(0.0f, -80.0f));
    }
  }

  return true;
}

}

/* EOF */
