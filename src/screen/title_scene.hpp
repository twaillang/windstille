// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_SCREEN_TITLE_SCENE_HPP
#define HEADER_WINDSTILLE_SCREEN_TITLE_SCENE_HPP

#include <map>
#include <string>
#include <tuple>
#include <vector>

#include <wstdisplay/handle.hpp>

#include "screen/title_layout.hpp"

namespace wstdisplay {
class Font;
}

namespace windstille {

class TitleScene
{
public:
  enum class Direction { UP, DOWN, LEFT, RIGHT };

public:
  TitleScene();
  ~TitleScene();

  void draw(wstdisplay::Canvas& canvas);
  void update(float delta);

  bool select(int room);
  bool select(Direction direction);
  std::string const& get_selected_name() const;

  int room_at(glm::vec2 const& window_pos) const;

private:
  using Room = TitleLayout::Room;
  using Side = TitleLayout::Side;
  using Prop = TitleLayout::Prop;

  struct Flake
  {
    glm::vec2 pos = {};
    float depth = 0.0f;
    geom::frect source = {};
  };

  void update_view();
  int find_room(int floor, bool right) const;
  int get_floor_count() const;

  geom::frect get_floor_rect(int floor, bool right) const;
  surf::Color get_light_color(float light, float brightness) const;

  void create_snow();
  void draw_snow(wstdisplay::Canvas& canvas) const;
  void draw_sky(wstdisplay::Canvas& canvas) const;
  void draw_ground(wstdisplay::Canvas& canvas) const;
  void draw_prop(wstdisplay::Canvas& canvas, Prop const& prop, glm::vec2 const& pos,
                 surf::Color const& color, float motion) const;
  void draw_side(wstdisplay::Canvas& canvas, Side const& side, geom::frect const& rect, bool right, float light) const;
  void draw_elevator(wstdisplay::Canvas& canvas) const;
  void draw_label(wstdisplay::Canvas& canvas, Room const& room, float light);
  void draw_copyright(wstdisplay::Canvas& canvas);

  wstdisplay::Font const& get_font(std::string const& filename, int pixels, int border = 0);
  void unload_fonts();

private:
  TitleLayout m_layout;

  float m_scale;
  float m_density;
  glm::vec2 m_offset;
  geom::frect m_visible;
  std::map<std::tuple<std::string, int, int>, wstdisplay::FontId> m_fonts;

  float m_time;
  int m_selected;
  bool m_right_side;
  std::vector<float> m_lights;
  std::vector<Flake> m_snow;

  float m_elevator_floor;
  float m_elevator_start;
  float m_elevator_progress;

private:
  TitleScene(TitleScene const&) = delete;
  TitleScene& operator=(TitleScene const&) = delete;
};

}

#endif

/* EOF */
