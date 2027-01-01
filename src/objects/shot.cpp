// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "objects/shot.hpp"

#include <algorithm>
#include <cmath>

#include <wstdisplay/canvas.hpp>

#include "app/app.hpp"
#include "display/bullet_effect.hpp"
#include "display/scene_context.hpp"
#include "engine/entity.hpp"
#include "engine/sector.hpp"
#include "particles/spark_drawer.hpp"
#include "sprite2d/manager.hpp"
#include "tile/tile_map.hpp"
#include "util/pathname.hpp"

namespace windstille {

namespace {

float const SPEED = 1800.0f;
float const LENGTH = 92.0f;
float const LIFE_TIME = 0.8f;
float const SPARK_TIME = 0.25f;
float const MUZZLE_TIME = 0.075f;

}

Shot::Shot(glm::vec2 const& pos, glm::vec2 const& direction, int damage) :
  m_start(pos),
  m_pos(pos),
  m_direction(direction),
  m_damage(damage),
  m_time(0.0f),
  m_age(0.0f),
  m_hit(false),
  m_light(g_app.sprite().create(Pathname("images/laserpointer_light.sprite"))),
  m_sparks()
{
  m_light.set_blend(wstdisplay::Blend::Add);

  m_sparks.set_drawer(new SparkDrawer(surf::Color(1.0f, 0.8f, 0.4f), 1.5f));
  m_sparks.set_count(0);
  m_sparks.set_pos(0.0f, 0.0f);
  m_sparks.set_gravity(0.0f, 0.5f);
  m_sparks.set_velocity(80.0f, 320.0f);
  m_sparks.set_lifetime(SPARK_TIME);
  m_sparks.set_bunching(0.0f);
  m_sparks.set_count(16);
}

void
Shot::draw(SceneContext& sc)
{
  if (m_age < MUZZLE_TIME)
  {
    float const progress = m_age / MUZZLE_TIME;
    g_app.bullet_effect().draw_muzzle_flash(sc.highlight(), m_start, m_direction, progress);
    m_light.set_scale(1.8f * (1.0f - progress * 0.5f));
    m_light.set_alpha(1.0f - progress);
    m_light.draw(sc.light(), m_start + m_direction * 12.0f, 0.0f);
    m_light.set_scale(1.0f);
    m_light.set_alpha(1.0f);
  }

  m_light.draw(sc.light(), m_pos, 0.0f);

  if (m_hit)
  {
    m_light.draw(sc.highlight(), m_pos, 200.0f);
    m_sparks.draw(sc);
  }
  else
  {
    glm::vec2 const tail = m_pos - m_direction * std::min(LENGTH, glm::length(m_pos - m_start));
    g_app.bullet_effect().draw_tracer(sc.highlight(), tail, m_pos, m_age);
  }
}

void
Shot::update(float delta)
{
  m_time += delta;
  m_age += delta;

  if (m_hit)
  {
    m_sparks.update(delta);
    if (m_time > SPARK_TIME)
    {
      remove();
    }
  }
  else if (m_time > LIFE_TIME)
  {
    remove();
  }
  else
  {
    float const dist = SPEED * delta;
    int const steps = std::max(1, static_cast<int>(std::ceil(dist / 8.0f)));
    glm::vec2 const step = m_direction * (dist / static_cast<float>(steps));
    for (int i = 0; i < steps; ++i)
    {
      m_pos += step;
      if (check_hit())
      {
        m_hit = true;
        m_time = 0.0f;
        m_sparks.set_pos(m_pos);
        break;
      }
    }
  }
}

bool
Shot::check_hit()
{
  if (TileMap* const tilemap = Sector::current()->get_tilemap())
  {
    if (tilemap->is_ground(m_pos.x, m_pos.y))
    {
      return true;
    }
  }

  for (auto const& object : Sector::current()->get_objects())
  {
    Entity* const entity = dynamic_cast<Entity*>(object.get());
    if (entity && entity->is_active() && entity->on_shot(m_pos, m_damage))
    {
      return true;
    }
  }

  return false;
}

}

/* EOF */
