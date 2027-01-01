// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_OBJECTS_SPIDER_ARENA_HPP
#define HEADER_WINDSTILLE_OBJECTS_SPIDER_ARENA_HPP

#include <glm/glm.hpp>

#include <wstdisplay/device.hpp>

#include "engine/game_object.hpp"
#include "util/currenton.hpp"
#include "util/file_reader.hpp"

namespace windstille {

class SceneContext;

class SpiderArena : public GameObject,
                    public Currenton<SpiderArena>
{
private:
  wstdisplay::Unique<wstdisplay::ShaderProgram> m_program;
  wstdisplay::Unique<wstdisplay::Material> m_back_material;
  wstdisplay::Unique<wstdisplay::Material> m_front_material;

  float m_left;
  float m_right;
  float m_top;
  float m_bottom;
  float m_floor_y;
  float m_floor_min_x;
  float m_floor_max_x;
  float m_left_plat_x0;
  float m_left_plat_x1;
  float m_right_plat_x0;
  float m_right_plat_x1;
  float m_plat_y;

  float m_time;
  float m_progress;
  float m_enrage;
  bool m_nav_built;
  bool m_played_swoop;
  bool m_hid_decals;

public:
  SpiderArena(ReaderMapping const& props);
  ~SpiderArena() override;

  void draw(SceneContext& sc) override;
  void update(float delta) override;

  bool is_ready() const { return m_nav_built; }
  float get_floor_min_x() const { return m_floor_min_x; }
  float get_floor_max_x() const { return m_floor_max_x; }

private:
  void build_navigation();
  void draw_pass(wstdisplay::Canvas& canvas, wstdisplay::Material* material, float z_pos, float pass_id) const;
};

}

#endif

/* EOF */
