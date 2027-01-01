// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_OBJECTS_SPIDER_HPP
#define HEADER_WINDSTILLE_OBJECTS_SPIDER_HPP

#include <string>

#include "engine/entity.hpp"
#include "particles/particle_system.hpp"
#include "sprite2d/sprite.hpp"
#include "sprite3d/sprite3d.hpp"
#include "util/currenton.hpp"
#include "util/file_reader.hpp"

namespace windstille {

class SceneContext;

class Spider : public Entity,
               public Currenton<Spider>
{
private:
  enum State
  {
    IDLE,
    PACE,
    REAR,
    LUNGE_WINDUP,
    LUNGE,
    DYING
  };

  Sprite3D m_sprite;
  Sprite m_belly_light;
  Sprite m_explosion;
  ParticleSystem m_sparks;

  float m_z_pos;
  float m_min_x;
  float m_max_x;
  std::string m_callback;

  State m_state;
  int m_energy;
  int m_max_energy;
  bool m_east;
  float m_move_dir;
  float m_state_time;
  float m_walk_phase;
  float m_rear_amount;
  float m_flash_time;
  float m_die_time;
  bool m_threw_glue;
  bool m_threw_second_glue;
  int m_attack_count;

public:
  Spider(ReaderMapping const& props);
  ~Spider() override;

  void draw(SceneContext& sc) override;
  void update(float delta) override;

  std::optional<glm::vec2> get_target() const override;
  bool on_shot(glm::vec2 const& shot_pos, int damage) override;

  int get_energy() const { return m_energy; }
  int get_max_energy() const { return m_max_energy; }
  bool is_fighting() const { return m_state != IDLE && m_state != DYING; }
  bool is_enraged() const { return m_energy <= m_max_energy / 2; }

private:
  glm::vec2 get_belly_pos() const;
  void throw_glue(float speed_scale);
  void update_contact();
  surf::Color get_tint() const;
};

}

#endif

/* EOF */
