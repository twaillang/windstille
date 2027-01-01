// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "screen/title_layout.hpp"

#include <map>
#include <stdexcept>

#include "util/pathname.hpp"

namespace windstille {

namespace {

ReaderMapping read_section(ReaderMapping const& reader, char const* name)
{
  ReaderMapping section;
  reader.must_read(name, section);
  return section;
}

Picture read_picture(ReaderMapping const& reader, char const* name)
{
  std::string filename;
  reader.must_read(name, filename);
  return Picture(Pathname(filename));
}

TitleLayout::Motion motion_from_string(std::string const& text)
{
  static std::map<std::string, TitleLayout::Motion> const s_motions = {
    {"none", TitleLayout::Motion::NONE},
    {"sway", TitleLayout::Motion::SWAY},
    {"twitch", TitleLayout::Motion::TWITCH},
    {"bob", TitleLayout::Motion::BOB}
  };

  auto const it = s_motions.find(text);
  if (it == s_motions.end())
  {
    throw std::runtime_error("unknown motion '" + text + "'");
  }
  else
  {
    return it->second;
  }
}

std::vector<TitleLayout::Prop> read_props(ReaderMapping const& reader, char const* name)
{
  ReaderCollection collection;
  reader.must_read(name, collection);

  std::vector<TitleLayout::Prop> props;
  for (ReaderObject const& object : collection.get_objects())
  {
    ReaderMapping const mapping = object.get_mapping();
    TitleLayout::Prop prop;
    prop.picture = read_picture(mapping, "image");
    mapping.must_read("pos", prop.pos);
    if (mapping.read("width", prop.size.x))
    {
      prop.size.y = prop.size.x / prop.picture.get_aspect();
    }
    else
    {
      mapping.must_read("height", prop.size.y);
      prop.size.x = prop.size.y * prop.picture.get_aspect();
    }

    std::string motion = "none";
    mapping.read("motion", motion);
    prop.motion = motion_from_string(motion);
    props.push_back(std::move(prop));
  }
  return props;
}

std::optional<TitleLayout::Side> read_side(ReaderMapping const& reader, char const* name)
{
  ReaderMapping mapping;
  if (!reader.read(name, mapping))
  {
    return std::nullopt;
  }
  else
  {
    TitleLayout::Side side;
    side.wall = read_picture(mapping, "wall");
    mapping.must_read("wall-size", side.wall_size);
    mapping.read("wall-brightness", side.wall_brightness);
    side.props = read_props(mapping, "props");
    return side;
  }
}

}

TitleLayout::TitleLayout(Pathname const& filename)
{
  ReaderDocument const document = ReaderDocument::from_file(filename.get_sys_path());
  if (document.get_name() != "windstille-titlescreen")
  {
    throw std::runtime_error(filename.get_sys_path() + " is not a title screen layout");
  }
  else
  {
    ReaderMapping const reader = document.get_mapping();
    reader.must_read("size", size);
    read_backdrop(reader);
    read_elevator(read_section(reader, "elevator"));
    read_floors(read_section(reader, "floors"));
    read_labels(read_section(reader, "labels"));
    read_rooms(reader);
  }
}

void
TitleLayout::read_backdrop(ReaderMapping const& reader)
{
  ReaderMapping const sky_reader = read_section(reader, "sky");
  sky_reader.must_read("top", sky_top);
  sky_reader.must_read("bottom", sky_bottom);
  sky_reader.must_read("horizon", horizon);

  ReaderMapping const snow_reader = read_section(reader, "snow");
  snow = read_picture(snow_reader, "image");
  snow_reader.must_read("bottom", snow_bottom);
  snow_reader.must_read("count", snow_count);
  snow_reader.must_read("size", snow_size);
  snow_reader.must_read("speed", snow_speed);
  snow_reader.must_read("drift", snow_drift);
  snow_reader.must_read("flakes", snow_flakes);
  if (snow_flakes.empty() || snow_flakes.size() % 4 != 0)
  {
    throw std::runtime_error("the flakes of the snow need x, y, width and height each");
  }

  ReaderMapping const planet_reader = read_section(reader, "planet");
  planet = read_picture(planet_reader, "image");
  planet_reader.must_read("center", planet_source_center);
  planet_reader.must_read("radius", planet_source_radius);
  planet_reader.must_read("pos", planet_pos);
  planet_reader.must_read("width", planet_width);
  planet_reader.must_read("bob", planet_bob);

  ReaderMapping const rock_reader = read_section(reader, "rock");
  rock = read_picture(rock_reader, "image");
  rock_reader.must_read("size", rock_size);
  rock_reader.must_read("top", rock_top);
  rock_reader.must_read("brightness", rock_brightness);

  ReaderMapping const ground_reader = read_section(reader, "ground");
  ground = read_picture(ground_reader, "image");
  ground_reader.must_read("size", ground_size);
  ground_reader.must_read("top", ground_top);

  scenery = read_props(reader, "scenery");
}

void
TitleLayout::read_elevator(ReaderMapping const& reader)
{
  elevator = read_picture(reader, "image");
  reader.must_read("x", elevator_x);
  reader.must_read("height", elevator_height);
  reader.must_read("duration", elevator_duration);
  reader.must_read("shaft", shaft);
  reader.must_read("cable", cable);
  passenger = read_picture(reader, "passenger");
  reader.must_read("passenger-size", passenger_size);
  reader.must_read("window", elevator_window);
  if (elevator_window.size() != 4)
  {
    throw std::runtime_error("the window of the elevator needs x, y, width and height");
  }
  wheel = read_picture(reader, "wheel");
  reader.must_read("wheel-pos", wheel_pos);
  reader.must_read("wheel-width", wheel_width);
  reader.must_read("wheel-turn", wheel_turn);
}

void
TitleLayout::read_floors(ReaderMapping const& reader)
{
  reader.must_read("top", floor_top);
  reader.must_read("step", floor_step);
  reader.must_read("height", floor_height);
  reader.must_read("left", left);
  reader.must_read("right", right);
  slab = read_picture(reader, "slab");
  reader.must_read("slab-height", slab_height);
  post = read_picture(reader, "post");
  reader.must_read("post-width", post_width);
  glow = read_picture(reader, "glow");
  reader.must_read("glow-color", glow_color);
  reader.must_read("dark", dark);
  reader.must_read("fade", fade);
}

void
TitleLayout::read_labels(ReaderMapping const& reader)
{
  reader.must_read("font", label_font);
  reader.must_read("x", label_x);
  reader.must_read("color", label_color);
  reader.must_read("selected-color", label_selected_color);
  reader.must_read("glow", label_glow);
  reader.must_read("shadow", label_shadow);
  reader.must_read("fade-time", label_fade_time);
  reader.must_read("fade-margin", label_fade_margin);
  reader.must_read("fade-pos", label_fade_pos);
  reader.must_read("fade-alpha", label_fade_alpha);
  if (label_fade_pos.empty() || label_fade_pos.size() != label_fade_alpha.size())
  {
    throw std::runtime_error("the fade of the labels needs as many positions as alpha values");
  }
}

void
TitleLayout::read_rooms(ReaderMapping const& reader)
{
  ReaderCollection collection;
  reader.must_read("rooms", collection);
  for (ReaderObject const& object : collection.get_objects())
  {
    ReaderMapping const mapping = object.get_mapping();
    Room room;
    mapping.must_read("name", room.name);
    mapping.must_read("label", room.label);
    mapping.must_read("font-size", room.font_size);
    mapping.must_read("floor", room.floor);
    room.left = read_side(mapping, "left");
    room.right = read_side(mapping, "right");
    if (!room.left && !room.right)
    {
      throw std::runtime_error("room '" + room.name + "' has no side");
    }
    rooms.push_back(std::move(room));
  }

  if (rooms.empty())
  {
    throw std::runtime_error("the title screen has no rooms");
  }
}

}

/* EOF */
