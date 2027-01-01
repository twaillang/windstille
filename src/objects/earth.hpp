// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_OBJECTS_EARTH_HPP
#define HEADER_WINDSTILLE_OBJECTS_EARTH_HPP

#include <wstdisplay/device.hpp>
#include <wstdisplay/handle.hpp>

#include "engine/game_object.hpp"
#include "sprite2d/sprite.hpp"
#include "util/file_reader.hpp"

namespace windstille {

class SceneContext;

class Earth : public GameObject
{
private:
  wstdisplay::Unique<wstdisplay::ShaderProgram> m_program;
  wstdisplay::Unique<wstdisplay::Material> m_material;
  wstdisplay::TextureId m_color_tex;
  wstdisplay::TextureId m_surface_tex;
  wstdisplay::TextureId m_night_tex;
  wstdisplay::TextureId m_stars_tex;
  Sprite m_fallback;

  float m_z_pos;
  float m_time;
  float m_lon;
  float m_lat;
  float m_zoom;
  float m_arc_boost;
  float m_idle_spin;
  bool m_initialized;

public:
  Earth(ReaderMapping const& props);
  ~Earth() override;

  void draw(SceneContext& sc) override;
  void update(float delta) override;
};

}

#endif

/* EOF */
