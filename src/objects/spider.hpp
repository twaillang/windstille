// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_OBJECTS_SPIDER_HPP
#define HEADER_WINDSTILLE_OBJECTS_SPIDER_HPP

#include <array>
#include <string>

#include <wstdisplay/surface.hpp>

#include "engine/entity.hpp"
#include "particles/particle_system.hpp"
#include "sprite2d/sprite.hpp"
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
    STALK,
    REAR_VOLLEY,
    LEAP_WINDUP,
    LEAP_AIR,
    LEAP_RECOVER,
    CHARGE_WINDUP,
    CHARGE_RUSH,
    STAGGER,
    CEILING_ASCEND,
    CEILING_STALK,
    CEILING_DROP,
    PHASE_ROAR,
    DYING
  };

  struct Leg
  {
    bool near_side;
    int slot;
    int gait_group;
    glm::vec2 hip_local;
    float rest_offset_x;
    float rest_offset_y;
    float l1;
    float l2;
    float l3;
    float thickness;
    glm::vec2 foot;
    glm::vec2 step_start;
    glm::vec2 step_target;
    float step_t;
    bool stepping;
    float step_height;
  };

  wstdisplay::Surface m_thorax;
  wstdisplay::Surface m_abdomen;
  wstdisplay::Surface m_femur;
  wstdisplay::Surface m_tibia;
  wstdisplay::Surface m_tarsus;
  Sprite m_belly_light;
  Sprite m_explosion;
  ParticleSystem m_sparks;
  ParticleSystem m_armor_sparks;

  std::array<Leg, 8> m_legs;

  float m_z_pos;
  float m_min_x;
  float m_max_x;
  float m_floor_y;
  std::string m_callback;

  State m_state;
  int m_energy;
  int m_max_energy;
  int m_phase;
  bool m_east;
  float m_move_dir;
  float m_state_time;
  float m_anim_time;
  float m_rear_amount;
  float m_crouch_amount;
  float m_body_offset_y;
  float m_thorax_pitch;
  float m_abdomen_pitch;
  float m_abdomen_vel;
  float m_flash_time;
  float m_spark_time;
  float m_armor_spark_time;
  float m_recoil;
  float m_die_time;
  float m_shake_time;
  int m_shots_fired;
  int m_attack_index;
  int m_leap_chain;
  float m_drop_x;
  bool m_silk_active;
  glm::vec2 m_vel;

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
  bool is_enraged() const { return m_phase >= 2; }
  int get_phase() const { return m_phase; }

private:
  void init_legs();
  void reset_legs_to_stance();
  void update_legs(float delta, bool grounded, float stride_speed);
  void update_body_pose(float delta);
  void choose_next_attack();
  void enter_state(State next);
  void throw_glue(float speed_scale, float spread_x);
  void spawn_shockwaves();
  void update_contact();

  glm::vec2 get_waist_pos() const;
  glm::vec2 get_hip_pos(Leg const& leg) const;
  glm::vec2 get_belly_pos() const;
  bool is_belly_exposed() const;
  surf::Color get_tint(bool near_side) const;

  void draw_leg(wstdisplay::Canvas& canvas, Leg const& leg, surf::Color const& color, float z_pos) const;
  void draw_segment(wstdisplay::Canvas& canvas, wstdisplay::Surface const& surf,
                    glm::vec2 const& a, glm::vec2 const& b,
                    float pivot_x, float tip_x, float pivot_y,
                    float thickness, bool flip_y, surf::Color const& color, float z_pos) const;
  void draw_eyes(SceneContext& sc, glm::vec2 const& waist, float dir) const;
};

}

#endif

/* EOF */
