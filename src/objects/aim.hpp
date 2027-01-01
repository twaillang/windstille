// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_OBJECTS_AIM_HPP
#define HEADER_WINDSTILLE_OBJECTS_AIM_HPP

#include <glm/glm.hpp>

#include <wstinput/controller.hpp>

namespace windstille {

class Aim
{
private:
  bool m_enabled;
  bool m_pointer;
  bool m_east;
  float m_hold;
  float m_elevation;

public:
  Aim();

  void set_enabled(bool enabled) { m_enabled = enabled; }
  void track_pointer(wstinput::Controller const& controller);
  void update(wstinput::Controller const& controller, glm::vec2 const& shoulder, bool east, float delta);

  bool is_active() const { return m_hold > 0.0f; }
  bool is_east() const { return m_east; }
  float get_elevation() const { return m_elevation; }
  glm::vec2 get_direction() const;

private:
  float find_target(glm::vec2 const& shoulder) const;
};

}

#endif

/* EOF */
