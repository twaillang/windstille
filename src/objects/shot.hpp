// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_OBJECTS_SHOT_HPP
#define HEADER_WINDSTILLE_OBJECTS_SHOT_HPP

#include <glm/glm.hpp>

#include "engine/game_object.hpp"
#include "particles/particle_system.hpp"
#include "sprite2d/sprite.hpp"

namespace windstille {

class SceneContext;

class Shot : public GameObject
{
private:
  glm::vec2 m_start;
  glm::vec2 m_pos;
  glm::vec2 m_direction;
  int m_damage;
  float m_time;
  float m_age;
  bool m_hit;
  Sprite m_light;
  ParticleSystem m_sparks;

public:
  Shot(glm::vec2 const& pos, glm::vec2 const& direction, int damage);

  void draw(SceneContext& sc) override;
  void update(float delta) override;

private:
  bool check_hit();
};

}

#endif

/* EOF */
