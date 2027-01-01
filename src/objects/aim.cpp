// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "objects/aim.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

#include <glm/ext.hpp>

#include "app/controller_def.hpp"
#include "engine/entity.hpp"
#include "engine/sector.hpp"
#include "screen/game_session.hpp"
#include "screen/view.hpp"

namespace windstille {

namespace {

float const MIN_ELEVATION = glm::radians(-72.0f);
float const MAX_ELEVATION = glm::radians(70.0f);
float const TARGET_ANGLE = glm::radians(70.0f);
float const TARGET_DISTANCE = 1200.0f;
float const HOLD_TIME = 0.25f;

}

Aim::Aim() :
  m_enabled(true),
  m_pointer(false),
  m_east(false),
  m_hold(0.0f),
  m_elevation(0.0f)
{
}

void
Aim::track_pointer(wstinput::Controller const& controller)
{
  if (controller.button_was_pressed(POINTER_BUTTON))
  {
    m_pointer = true;
  }
  else if (!controller.get_button_state(POINTER_BUTTON))
  {
    m_pointer = false;
  }
}

void
Aim::update(wstinput::Controller const& controller, glm::vec2 const& shoulder, bool east, float delta)
{
  track_pointer(controller);

  m_hold = std::max(0.0f, m_hold - delta);

  if (!m_enabled || !(m_pointer || controller.get_button_state(AIM_BUTTON)))
  {
    return;
  }

  if (!is_active())
  {
    m_east = east;
  }
  m_hold = HOLD_TIME;

  glm::vec2 direction(controller.get_axis_state(X2_AXIS), controller.get_axis_state(Y2_AXIS));
  if (m_pointer)
  {
    glm::vec2 const pointer(controller.get_pointer_state(POINTER_X), controller.get_pointer_state(POINTER_Y));
    direction = GameSession::current()->get_view()->screen_to_world(pointer) - shoulder;
  }

  if (glm::length(direction) > 0.25f)
  {
    m_east = direction.x >= 0.0f;
    m_elevation = std::atan2(-direction.y, std::abs(direction.x));
  }
  else
  {
    float const x = controller.get_axis_state(X_AXIS);
    float const y = controller.get_axis_state(Y_AXIS);

    if (std::abs(x) > 0.5f)
    {
      m_east = x > 0.0f;
    }

    m_elevation = (std::abs(y) > 0.25f) ? -y * glm::radians(45.0f) : find_target(shoulder);
  }

  m_elevation = std::clamp(m_elevation, MIN_ELEVATION, MAX_ELEVATION);
}

float
Aim::find_target(glm::vec2 const& shoulder) const
{
  float elevation = 0.0f;
  float distance = TARGET_DISTANCE;

  for (auto const& object : Sector::current()->get_objects())
  {
    Entity const* const entity = dynamic_cast<Entity const*>(object.get());
    if (!entity || !entity->is_active())
    {
      continue;
    }

    std::optional<glm::vec2> const target = entity->get_target();
    if (!target)
    {
      continue;
    }

    glm::vec2 const direction = *target - shoulder;
    float const angle = std::atan2(-direction.y, std::abs(direction.x));
    if ((direction.x > 0.0f) == m_east && std::abs(angle) < TARGET_ANGLE && glm::length(direction) < distance)
    {
      elevation = angle;
      distance = glm::length(direction);
    }
  }

  return elevation;
}

glm::vec2
Aim::get_direction() const
{
  return {m_east ? std::cos(m_elevation) : -std::cos(m_elevation), -std::sin(m_elevation)};
}

}

/* EOF */
