// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_SCREEN_TITLE_LAYOUT_HPP
#define HEADER_WINDSTILLE_SCREEN_TITLE_LAYOUT_HPP

#include <optional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include <surf/color.hpp>

#include "screen/picture.hpp"
#include "util/file_reader.hpp"

namespace windstille {

class Pathname;

class TitleLayout
{
public:
  enum class Motion { NONE, SWAY, TWITCH, BOB };

  struct Prop
  {
    Picture picture = {};
    glm::vec2 size = {};
    glm::vec2 pos = {};
    Motion motion = Motion::NONE;
  };

  struct Side
  {
    Picture wall = {};
    glm::vec2 wall_size = {};
    float wall_brightness = 1.0f;
    std::vector<Prop> props = {};
  };

  struct Room
  {
    std::string name = {};
    std::string label = {};
    int font_size = 20;
    int floor = 0;
    std::optional<Side> left = {};
    std::optional<Side> right = {};
  };

public:
  explicit TitleLayout(Pathname const& filename);

private:
  void read_backdrop(ReaderMapping const& reader);
  void read_elevator(ReaderMapping const& reader);
  void read_floors(ReaderMapping const& reader);
  void read_labels(ReaderMapping const& reader);
  void read_rooms(ReaderMapping const& reader);

public:
  glm::vec2 size = {};

  surf::Color sky_top = {};
  surf::Color sky_bottom = {};
  float horizon = {};

  Picture snow = {};
  float snow_bottom = {};
  int snow_count = {};
  glm::vec2 snow_size = {};
  glm::vec2 snow_speed = {};
  float snow_drift = {};
  std::vector<float> snow_flakes = {};

  Picture planet = {};
  glm::vec2 planet_source_center = {};
  glm::vec2 planet_source_radius = {};
  glm::vec2 planet_pos = {};
  float planet_width = {};
  float planet_bob = {};

  Picture rock = {};
  glm::vec2 rock_size = {};
  float rock_top = {};
  float rock_brightness = {};

  Picture ground = {};
  glm::vec2 ground_size = {};
  float ground_top = {};

  std::vector<Prop> scenery = {};

  Picture elevator = {};
  float elevator_x = {};
  float elevator_height = {};
  float elevator_duration = {};
  glm::vec2 shaft = {};
  glm::vec2 cable = {};
  Picture passenger = {};
  float passenger_size = {};
  std::vector<float> elevator_window = {};
  Picture wheel = {};
  glm::vec2 wheel_pos = {};
  float wheel_width = {};
  float wheel_turn = {};

  float floor_top = {};
  float floor_step = {};
  float floor_height = {};
  glm::vec2 left = {};
  glm::vec2 right = {};
  Picture slab = {};
  float slab_height = {};
  Picture post = {};
  float post_width = {};
  Picture glow = {};
  surf::Color glow_color = {};
  surf::Color dark = {};
  float fade = {};

  std::string label_font = {};
  float label_x = {};
  surf::Color label_color = {};
  surf::Color label_selected_color = {};
  float label_glow = {};
  float label_shadow = {};
  float label_fade_time = {};
  float label_fade_margin = {};
  std::vector<float> label_fade_pos = {};
  std::vector<float> label_fade_alpha = {};

  std::vector<Room> rooms = {};
};

}

#endif

/* EOF */
