/*
**  Windstille - A Sci-Fi Action-Adventure Game
**  Copyright (C) 2009 Ingo Ruhnke <grumbel@gmail.com>
**
**  This program is free software: you can redistribute it and/or modify
**  it under the terms of the GNU General Public License as published by
**  the Free Software Foundation, either version 3 of the License, or
**  (at your option) any later version.
**
**  This program is distributed in the hope that it will be useful,
**  but WITHOUT ANY WARRANTY; without even the implied warranty of
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**  GNU General Public License for more details.
**
**  You should have received a copy of the GNU General Public License
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef HEADER_WINDSTILLE_OBJECTS_DOLL_HPP
#define HEADER_WINDSTILLE_OBJECTS_DOLL_HPP

#include <memory>

#include <glm/glm.hpp>
#include "engine/game_object.hpp"
#include "objects/aim.hpp"
#include "objects/pistol.hpp"
#include "sprite3d/sprite3d.hpp"
#include "util/currenton.hpp"

namespace wstinput {
class Controller;
} // namespace wstinput

namespace windstille {

class SceneContext;

class EdgePosition;
class Entity;

using Controller = wstinput::Controller;

/** A controllable character */
class Doll : public GameObject,
             public Currenton<Doll>
{
private:
  enum State {
    kNoState,
    kFalling,
    kWalking,
    kRunning,
    kStanding,
    kDucking,
    kRolling,
    kAiming,
    kListing,
    kSwinging,
    kClimbing,
    kJumpUp
  };

  Sprite3D m_sprite;
  glm::vec2 m_velocity;
  glm::vec2 m_pos;
  glm::vec2 m_last_pos;
  std::unique_ptr<EdgePosition> m_edge_position;
  State m_state;
  Aim m_aim;
  Pistol m_pistol;
  int m_energy;
  float m_hit_count;
  float m_glue_time;
  float m_fall_time;

public:
  Doll();
  ~Doll() override;

  void draw (SceneContext& ) override;
  void update (float delta) override;
  void update(wstinput::Controller const& controller, float delta);

  glm::vec2 get_pos() const { return m_pos; }
  void set_pos(glm::vec2 const& pos);
  void reattach_navgraph(glm::vec2 const& pos);
  void set_armed(bool armed) { m_aim.set_enabled(armed); }
  int get_energy() const { return m_energy; }
  int get_max_energy() const;
  void hit(int points);
  void set_glued(float seconds);
  bool is_glued() const { return m_glue_time > 0.0f; }

private:
  void walk(glm::vec2 const& adv);
  glm::vec2 get_hand_pos() const;
  void update_aim(wstinput::Controller const& controller, float delta);

  Entity* find_useable_entity() const;

  void set_state_falling();
  void set_state_standing();
  void set_state_walking();
  void set_state_running();
  void set_state_ducking();
  void set_state_jump_up();
  void set_state_jump_up(float vx);
  bool has_floor_below(float margin) const;
  void drop_through_platform();
  void set_state_rolling();
  void set_state_listing();
  void set_state_swinging();
  void set_state_climbing();
  void set_state_jump();

  void update_falling(wstinput::Controller const& controller, float delta);
  void update_standing(wstinput::Controller const& controller, float delta);
  void update_walking(wstinput::Controller const& controller, float delta);
  void update_running(wstinput::Controller const& controller, float delta);
  void update_ducking(wstinput::Controller const& controller, float delta);
  void update_jump_up(wstinput::Controller const& controller, float delta);
  void update_rolling(wstinput::Controller const& controller, float delta);
  void update_listing(wstinput::Controller const& controller, float delta);
  void update_swinging(wstinput::Controller const& controller, float delta);
  void update_climbing(wstinput::Controller const& controller, float delta);
  void update_jump(wstinput::Controller const& controller, float delta);

private:
  Doll(Doll const&);
  Doll& operator=(Doll const&);
};

} // namespace windstille

#endif

/* EOF */
