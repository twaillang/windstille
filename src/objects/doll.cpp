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

#include "objects/doll.hpp"

#include "display/scene_context.hpp"

#include <cmath>
#include <iostream>

#include <algorithm>

#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <glm/gtx/projection.hpp>

#include <geom/line.hpp>
#include <wstinput/controller.hpp>

#include "app/app.hpp"
#include "app/controller_def.hpp"
#include "app/globals.hpp"
#include "app/sound_manager.hpp"
#include "engine/entity.hpp"
#include "engine/sector.hpp"
#include "font/fonts.hpp"
#include "navigation/edge.hpp"
#include "navigation/edge_position.hpp"
#include "navigation/navigation_graph.hpp"
#include "navigation/node.hpp"
#include "objects/spider_arena.hpp"
#include "screen/game_session.hpp"
#include <wstdisplay/canvas.hpp>
#include <wstdisplay/draw_params.hpp>
#include <wstdisplay/surface.hpp>
#include <wstdisplay/surface_manager.hpp>
#include "sprite3d/manager.hpp"

namespace windstille {

namespace {

float const SHOULDER_HEIGHT = 175.0f;
float const MUZZLE_DISTANCE = 36.0f;
float const JUMP_VELOCITY = -830.0f;
float const JUMP_GRAVITY = 1550.0f;
int const MAX_ENERGY = 16;

}

Doll::Doll() :
  m_sprite(),
  m_velocity(0.0f, 500.0f),
  m_pos(200, 600),
  m_last_pos(m_pos),
  m_edge_position(),
  m_state(kNoState),
  m_aim(),
  m_pistol(),
  m_energy(MAX_ENERGY),
  m_hit_count(0.0f),
  m_glue_time(0.0f),
  m_fall_time(0.0f)
{
  m_sprite = g_app.sprite3d().create(Pathname("models/characters/jane/jane.wsprite"));

  set_state_falling();
}

Doll::~Doll()
{
}

void
Doll::set_pos(glm::vec2 const& pos)
{
  m_pos = pos;
  m_last_pos = pos;
}

void
Doll::reattach_navgraph(glm::vec2 const& pos)
{
  m_edge_position.reset();
  m_pos = pos;
  m_last_pos = pos;
  m_velocity = glm::vec2(0.0f, 0.0f);

  std::vector<EdgePosition> const intersections =
    Sector::current()->get_navigation_graph().find_intersections(
      geom::fline(pos + glm::vec2(0.0f, -24.0f), pos + glm::vec2(0.0f, 40.0f)));
  if (!intersections.empty())
  {
    m_edge_position.reset(new EdgePosition(intersections.front()));
    m_pos = m_edge_position->get_pos();
    m_last_pos = m_pos;
    set_state_standing();
  }
  else
  {
    set_state_falling();
  }
}

bool
Doll::has_floor_below(float margin) const
{
  std::vector<EdgePosition> const hits =
    Sector::current()->get_navigation_graph().find_intersections(
      geom::fline(m_pos + glm::vec2(0.0f, margin), m_pos + glm::vec2(0.0f, 560.0f)));
  return !hits.empty();
}

void
Doll::drop_through_platform()
{
  m_edge_position.reset();
  m_pos.y += 12.0f;
  m_last_pos = m_pos;
  m_velocity = glm::vec2(0.0f, 90.0f);
  set_state_falling();
}

void
Doll::draw (SceneContext& sc)
{
  bool const blink = m_hit_count > 0.0f && static_cast<int>(m_hit_count * 12.0f) % 2 != 0;
  if (!blink)
  {
    {
      wstdisplay::Canvas& canvas = sc.color();
      wstdisplay::Canvas::Scope scope(canvas);
      canvas.translate(m_pos.x, m_pos.y);
      canvas.scale(2.0f, 2.0f);
      m_sprite.draw(canvas, glm::vec2(0.0f, 0.0f), 100.0f);
    }

    if (m_state == kAiming)
    {
      m_pistol.draw(sc, get_hand_pos(), m_aim.get_direction(), 2.0f);
    }
  }

  if (m_glue_time > 0.0f)
  {
    wstdisplay::Canvas& canvas = sc.color();
    wstdisplay::Canvas::Scope scope(canvas);
    canvas.set_z(105.0f);
    float const alpha = std::min(1.0f, m_glue_time * 1.5f);
    surf::Color const web(0.82f, 0.92f, 0.65f, 0.75f * alpha);
    wstdisplay::Surface const blob = g_app.surface().get(Pathname("images/particles/smoke2.png"));
    canvas.draw(blob, wstdisplay::DrawParams()
                .set_pos(geom::fpoint(m_pos.x - 42.0f, m_pos.y - 115.0f))
                .set_scale(1.3f)
                .set_color(surf::Color(0.80f, 0.92f, 0.62f, 0.6f * alpha)));
    canvas.draw_line(geom::fpoint(m_pos.x - 32.0f, m_pos.y - 15.0f), geom::fpoint(m_pos.x + 30.0f, m_pos.y - 85.0f), web, 3.0f);
    canvas.draw_line(geom::fpoint(m_pos.x + 28.0f, m_pos.y - 12.0f), geom::fpoint(m_pos.x - 28.0f, m_pos.y - 95.0f), web, 3.0f);
    canvas.draw_line(geom::fpoint(m_pos.x - 26.0f, m_pos.y - 45.0f), geom::fpoint(m_pos.x + 26.0f, m_pos.y - 40.0f), web, 3.0f);
    canvas.draw_line(geom::fpoint(m_pos.x - 22.0f, m_pos.y - 115.0f), geom::fpoint(m_pos.x + 22.0f, m_pos.y - 125.0f), web, 2.5f);
  }

  if (Entity const* entity = find_useable_entity())
  {
    wstdisplay::Canvas::Scope scope(sc.highlight());
    sc.highlight().set_z(1000);
    sc.highlight().draw_text(*g_app.fonts().ttffont,
                             geom::fpoint(entity->get_pos().x, entity->get_pos().y - 270.0f),
                             "[" + entity->get_use_verb() + "]");
  }

  if (navigation_debug)
  {
    sc.highlight().fill_rect(geom::frect(m_pos - glm::vec2(-10.0f, -10.0f),
                                         m_pos + glm::vec2(-10.0f, -10.0f)),
                             surf::Color(1.0f, 1.0f, 1.0f));
  }
}

void
Doll::update (float /*delta*/)
{
}

void
Doll::update(wstinput::Controller const& controller, float delta)
{
  m_hit_count = std::max(0.0f, m_hit_count - delta);
  m_glue_time = std::max(0.0f, m_glue_time - delta);

  if (m_energy <= 0)
  {
    return;
  }

  glm::vec2 stick(controller.get_axis_state(X_AXIS) * delta * 200.0f,
                 controller.get_axis_state(Y_AXIS) * delta * 200.0f);

  update_aim(controller, delta);

  if (m_glue_time > 0.0f)
  {
    if (!m_edge_position)
    {
      if (m_state != kFalling)
      {
        m_velocity.x = 0.0f;
        set_state_falling();
      }
      update_falling(controller, delta);
    }
    else if (m_state != kAiming)
    {
      set_state_standing();
    }
    if (m_state != kAiming)
    {
      m_sprite.update(delta);
    }
    m_last_pos = m_pos;
    return;
  }

  switch(m_state)
  {
    case kAiming:   break;
    case kFalling:  update_falling(controller, delta);  break;
    case kWalking:  update_walking(controller, delta);  break;
    case kRunning:  update_running(controller, delta);  break;
    case kStanding: update_standing(controller, delta); break;
    case kDucking:  update_ducking(controller, delta);  break;
    case kJumpUp:   update_jump_up(controller, delta);  break;
    case kRolling:  update_rolling(controller, delta);  break;
    case kListing:  update_listing(controller, delta);  break;
    case kSwinging: update_swinging(controller, delta);  break;
    case kClimbing: update_climbing(controller, delta);  break;
    case kNoState:  break;
  }

  if (m_state != kAiming)
  {
    m_sprite.update(delta);
    if ((m_state == kWalking || m_state == kRunning) &&
        glm::length(m_pos - m_last_pos) > 0.5f &&
        (m_sprite.passed_marker("RightFoot") || m_sprite.passed_marker("LeftFoot")))
    {
      g_app.sound().play_footstep(Sector::current()->get_surface(), m_state == kRunning);
    }
  }
  m_last_pos = m_pos;
}

glm::vec2
Doll::get_hand_pos() const
{
  glm::vec4 const hand = m_sprite.get_attachment_point_matrix(m_sprite.get_attachment_point_id("Weapon"))[3];
  return m_pos + 2.0f * glm::vec2(hand.x, hand.y);
}

void
Doll::update_aim(wstinput::Controller const& controller, float delta)
{
  m_pistol.update(delta);
  m_aim.track_pointer(controller);

  if (m_state != kStanding && m_state != kWalking && m_state != kRunning &&
      m_state != kDucking && m_state != kAiming)
  {
    return;
  }

  m_aim.update(controller, m_pos + glm::vec2(0.0f, -SHOULDER_HEIGHT), m_sprite.get_rot(), delta);

  if (m_aim.is_active())
  {
    m_state = kAiming;
    float const pose = 3.0f + std::min(0.0f, m_aim.get_elevation()) / glm::radians(50.0f) * 0.8f;
    m_sprite.set_pose("PullGun", pose, m_aim.is_east());
    m_pistol.fire(get_hand_pos() + m_aim.get_direction() * MUZZLE_DISTANCE, m_aim.get_direction());
  }
  else if (m_state == kAiming)
  {
    set_state_standing();
    m_sprite.set_rot(m_aim.is_east());
  }
}

int
Doll::get_max_energy() const
{
  return MAX_ENERGY;
}

void
Doll::hit(int points)
{
  if (m_energy > 0 && m_hit_count <= 0.0f)
  {
    m_energy = std::max(0, m_energy - points);
    m_hit_count = 1.0f;

    if (m_energy <= 0)
    {
      GameSession::current()->restart_sector();
    }
  }
}

void
Doll::set_glued(float seconds)
{
  m_glue_time = std::max(m_glue_time, seconds);
}

void
Doll::set_state_jump_up()
{
  set_state_jump_up(0.0f);
}

void
Doll::set_state_jump_up(float vx)
{
  if (m_state != kJumpUp)
  {
    m_state = kJumpUp;
    m_edge_position.reset();
    m_velocity = glm::vec2(vx, JUMP_VELOCITY);
    m_sprite.set_action("JumpUp");
    m_sprite.set_next_action("JumpUp");
    g_app.sound().play_jump();
  }
}

void
Doll::set_state_falling()
{
  if (m_state != kFalling)
  {
    m_state = kFalling;
    m_fall_time = 0.0f;
  }
}

void
Doll::set_state_standing()
{
  if (m_state != kStanding)
  {
    m_state = kStanding;
    m_sprite.set_action("Stand");
  }
}

void
Doll::set_state_walking()
{
  if (m_state != kWalking)
  {
    m_state = kWalking;
    m_sprite.set_action("Walk");
  }
}

void
Doll::set_state_running()
{
  if (m_state != kRunning)
  {
    m_state = kRunning;
    m_sprite.set_action("Run");
  }
}

void
Doll::set_state_ducking()
{
  if (m_state != kDucking)
  {
    m_state = kDucking;
    m_sprite.set_action("StandToDuck");
    m_sprite.set_next_action("Ducking");
  }
}

void
Doll::set_state_rolling()
{
  if (m_state != kRolling)
  {
    m_sprite.set_action("Roll");

    switch(m_state)
    {
      case kStanding: m_sprite.set_next_action("Stand"); break;
      case kWalking:  m_sprite.set_next_action("Walk"); break;
      case kRunning:  m_sprite.set_next_action("Run"); break;
      default:        m_sprite.set_next_action("Run"); break;
    }

    m_state = kRolling;
  }
}

void
Doll::set_state_listing()
{
  if (m_state != kListing)
  {
    m_state = kListing;
    m_sprite.set_action("Listen");
  }
}

void
Doll::set_state_swinging()
{
  if (m_state != kSwinging)
  {
    m_state = kSwinging;
    m_sprite.set_action("Switching");
  }
}

void
Doll::set_state_climbing()
{
  if (m_state != kClimbing)
  {
    m_state = kClimbing;
    m_sprite.set_action("Climb");
  }
}

void
Doll::set_state_jump()
{

}


void
Doll::update_falling(wstinput::Controller const& controller, float delta)
{
  m_fall_time += delta;

  float const axis_x = controller.get_axis_state(X_AXIS);
  float const air_speed = controller.get_button_state(RUN_BUTTON) ? 400.0f : 240.0f;
  if (std::abs(axis_x) > 0.1f)
  {
    m_velocity.x = axis_x * air_speed;
    m_sprite.set_rot(axis_x > 0.0f);
  }
  else
  {
    m_velocity.x *= std::max(0.0f, 1.0f - delta * 4.0f);
  }

  m_velocity.y = std::min(1000.0f, m_velocity.y + JUMP_GRAVITY * delta);
  m_pos += m_velocity * delta;

  if (SpiderArena const* const arena = SpiderArena::current(); arena && arena->is_ready())
  {
    m_pos.x = std::clamp(m_pos.x, arena->get_floor_min_x(), arena->get_floor_max_x());
  }

  std::vector<EdgePosition> const& intersections =
    Sector::current()->get_navigation_graph().find_intersections(geom::fline(m_last_pos, m_pos));

  if (!intersections.empty())
  {
    EdgePosition best = intersections.front();
    for (EdgePosition const& ep : intersections)
    {
      if (ep.get_pos().y < best.get_pos().y)
      {
        best = ep;
      }
    }
    m_edge_position.reset(new EdgePosition(best));
    m_pos = m_edge_position->get_pos();
    m_velocity = glm::vec2(0.0f, 0.0f);
    if (m_fall_time > 0.15f)
    {
      g_app.sound().play_land();
    }
    m_fall_time = 0.0f;
    set_state_standing();
  }
}

Entity*
Doll::find_useable_entity() const
{
  for (auto const& object : Sector::current()->get_objects())
  {
    Entity* entity = dynamic_cast<Entity*>(object.get());

    if (entity && entity->is_active() && entity->is_useable() &&
        std::abs(entity->get_pos().x - m_pos.x) < 64.0f &&
        std::abs(entity->get_pos().y - m_pos.y) < 256.0f)
    {
      return entity;
    }
  }

  return nullptr;
}

void
Doll::update_standing(wstinput::Controller const& controller, float /*delta*/)
{
  if (controller.button_was_pressed(USE_BUTTON))
  {
    if (Entity* entity = find_useable_entity())
    {
      entity->use();
    }
  }
  else if (controller.get_axis_state(Y_AXIS) > 0)
  {
    set_state_ducking();
  }
  else if (controller.button_was_pressed(JUMP_BUTTON))
  {
    if (controller.get_axis_state(Y_AXIS) > 0.5f && has_floor_below(12.0f))
    {
      drop_through_platform();
    }
    else
    {
      set_state_jump_up(0.0f);
    }
  }
  else if (controller.get_axis_state(X_AXIS) > 0 ||
           controller.get_axis_state(X_AXIS) < 0)
  {
    if (controller.get_button_state(RUN_BUTTON))
    {
      set_state_running();
    }
    else
    {
      set_state_walking();
    }
  }
}

void
Doll::update_walking(wstinput::Controller const& controller, float delta)
{
  glm::vec2 stick(controller.get_axis_state(X_AXIS) * delta * 200.0f,
                 controller.get_axis_state(Y_AXIS) * delta * 200.0f);
  walk(stick);

  if (controller.button_was_pressed(JUMP_BUTTON))
  {
    if (controller.get_axis_state(Y_AXIS) > 0.5f && has_floor_below(12.0f))
    {
      drop_through_platform();
    }
    else
    {
      set_state_jump_up(controller.get_axis_state(X_AXIS) * 220.0f);
    }
    return;
  }

  if (controller.get_axis_state(Y_AXIS) > 0)
  {
    set_state_rolling();
  }
  else
  {
    if (controller.get_axis_state(X_AXIS) == 0)
    {
      set_state_standing();
    }
    else if (controller.get_button_state(RUN_BUTTON))
    {
      set_state_running();
    }
  }
}

void
Doll::update_running(wstinput::Controller const& controller, float delta)
{
  glm::vec2 stick(controller.get_axis_state(X_AXIS) * delta * 200.0f,
                 controller.get_axis_state(Y_AXIS) * delta * 200.0f);

  walk(stick * 2.5f);

  if (controller.button_was_pressed(JUMP_BUTTON))
  {
    if (controller.get_axis_state(Y_AXIS) > 0.5f && has_floor_below(12.0f))
    {
      drop_through_platform();
    }
    else
    {
      set_state_jump_up(controller.get_axis_state(X_AXIS) * 440.0f);
    }
    return;
  }

  if (controller.get_axis_state(Y_AXIS) > 0)
  {
    set_state_rolling();
  }
  else
  {
    if (controller.get_axis_state(X_AXIS) == 0)
    {
      set_state_standing();
    }
    else if (!controller.get_button_state(RUN_BUTTON))
    {
      set_state_walking();
    }
  }
}

void
Doll::update_ducking(wstinput::Controller const& controller, float /*delta*/)
{
  if (controller.button_was_pressed(JUMP_BUTTON) && has_floor_below(12.0f))
  {
    drop_through_platform();
    return;
  }
  if (controller.get_axis_state(Y_AXIS) < 0)
  {
    set_state_standing();
  }
  else if (controller.get_axis_state(X_AXIS) > 0 ||
           controller.get_axis_state(X_AXIS) < 0)
  {
    if (controller.get_button_state(RUN_BUTTON))
    {
      set_state_running();
    }
    else
    {
      set_state_walking();
    }
  }
}

void
Doll::update_jump_up(wstinput::Controller const& controller, float delta)
{
  float const axis_x = controller.get_axis_state(X_AXIS);
  float const air_speed = controller.get_button_state(RUN_BUTTON) ? 440.0f : 260.0f;
  if (std::abs(axis_x) > 0.1f)
  {
    m_velocity.x = axis_x * air_speed;
    m_sprite.set_rot(axis_x > 0.0f);
  }
  else
  {
    m_velocity.x *= std::max(0.0f, 1.0f - delta * 2.5f);
  }

  m_velocity.y = std::min(1000.0f, m_velocity.y + JUMP_GRAVITY * delta);
  m_pos += m_velocity * delta;

  if (SpiderArena const* const arena = SpiderArena::current(); arena && arena->is_ready())
  {
    m_pos.x = std::clamp(m_pos.x, arena->get_floor_min_x(), arena->get_floor_max_x());
  }

  if (m_velocity.y > 0.0f)
  {
    std::vector<EdgePosition> const intersections =
      Sector::current()->get_navigation_graph().find_intersections(geom::fline(m_last_pos, m_pos));

    if (!intersections.empty())
    {
      EdgePosition best = intersections.front();
      for (EdgePosition const& ep : intersections)
      {
        if (ep.get_pos().y < best.get_pos().y)
        {
          best = ep;
        }
      }
      m_edge_position.reset(new EdgePosition(best));
      m_pos = m_edge_position->get_pos();
      m_velocity = glm::vec2(0.0f, 0.0f);
      g_app.sound().play_land();

      if (std::abs(axis_x) > 0.1f)
      {
        if (controller.get_button_state(RUN_BUTTON))
        {
          set_state_running();
        }
        else
        {
          set_state_walking();
        }
      }
      else
      {
        set_state_standing();
      }
    }
  }
}

void
Doll::walk(glm::vec2 const& adv_)
{
  if (adv_.x > 0)
  {
    m_sprite.set_rot(true);
  }
  else if (adv_.x < 0)
  {
    m_sprite.set_rot(false);
  }

  if (m_edge_position)
  {
    Node* next_node = nullptr;
    glm::vec2 adv(adv_);
    m_edge_position->advance(adv, next_node);

    if (!(adv.x == 0.0f && adv.y == 0.0f))
    { // Not all advancement got used up, which means we have hit
      // the end of a edge

      // FIXME: This should be a while loop, currently we are just
      // discarding the rest movement

      EdgePosition next_edge;
      float length = 0;
      for(Node::Edges::iterator i = next_node->edges.begin(); i != next_node->edges.end(); ++i)
      {
        if (m_edge_position->get_edge() != i->edge)
        { // Find out into the direction of which edge the stick is pointing
          glm::vec2 proj = glm::proj(adv_, i->edge->get_vector());

          if (glm::length(proj) > length)
          {
            next_edge = *i;
            length    = glm::length(proj);
          }
        }
      }

      if (!next_edge.edge)
      {
        if (has_floor_below(12.0f))
        {
          m_pos = m_edge_position->get_pos();
          m_pos.x += (adv_.x > 0.0f) ? 8.0f : -8.0f;
          m_pos.y += 6.0f;
          m_last_pos = m_pos;
          m_edge_position.reset();
          m_velocity = glm::vec2((adv_.x > 0.0f) ? 180.0f : -180.0f, 0.0f);
          set_state_falling();
          return;
        }
      }
      else
      {
        //std::cout << "transition: " << next_edge << std::endl;
        *m_edge_position = next_edge;
      }
    }

    m_pos = m_edge_position->get_pos();
  }
}

void
Doll::update_rolling(wstinput::Controller const& controller, float delta)
{
  glm::vec2 stick(controller.get_axis_state(X_AXIS) * delta * 200.0f,
                 controller.get_axis_state(Y_AXIS) * delta * 200.0f);

  walk(stick * 2.5f);

  // FIXME: Need an Sprite::action_done() instead
  if (m_sprite.switched_actions())
  {
    if (controller.get_axis_state(X_AXIS) > 0 ||
        controller.get_axis_state(X_AXIS) < 0)
    {
      if (controller.get_button_state(RUN_BUTTON))
      {
        set_state_running();
      }
      else
      {
        set_state_walking();
      }
    }
    else
    {
      set_state_standing();
    }
  }
}

void
Doll::update_listing(wstinput::Controller const& controller, float /*delta*/)
{
}

void
Doll::update_swinging(wstinput::Controller const& controller, float /*delta*/)
{
}

void
Doll::update_climbing(wstinput::Controller const& controller, float /*delta*/)
{
}

void
Doll::update_jump(wstinput::Controller const& controller, float /*delta*/)
{
}

} // namespace windstille

/* EOF */
