// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "screen/title_scene.hpp"

#include <algorithm>
#include <cmath>
#include <random>

#include <wstdisplay/canvas.hpp>
#include <wstdisplay/font/font.hpp>
#include <wstdisplay/font/font_manager.hpp>
#include <wstdisplay/opengl_window.hpp>

#include "app/app.hpp"
#include "app/windstille.hpp"
#include "font/fonts.hpp"
#include "util/pathname.hpp"

namespace windstille {

namespace {

surf::Color mix(surf::Color const& lhs, surf::Color const& rhs, float t)
{
  return surf::Color(lhs.r + (rhs.r - lhs.r) * t,
                     lhs.g + (rhs.g - lhs.g) * t,
                     lhs.b + (rhs.b - lhs.b) * t,
                     lhs.a + (rhs.a - lhs.a) * t);
}

std::string to_upper(std::string text)
{
  for (char& c : text)
  {
    if (c >= 'a' && c <= 'z')
    {
      c = static_cast<char>(c - 'a' + 'A');
    }
  }
  return text;
}

}

TitleScene::TitleScene() :
  m_layout(Pathname("titlescreen.scm")),
  m_scale(1.0f),
  m_density(1.0f),
  m_offset(0.0f, 0.0f),
  m_visible(),
  m_fonts(),
  m_time(0.0f),
  m_selected(0),
  m_right_side(false),
  m_lights(m_layout.rooms.size(), 0.0f),
  m_snow(),
  m_elevator_floor(static_cast<float>(m_layout.rooms.front().floor)),
  m_elevator_start(m_elevator_floor),
  m_elevator_progress(1.0f)
{
  create_snow();
  update_view();
}

TitleScene::~TitleScene()
{
  unload_fonts();
}

void
TitleScene::update_view()
{
  geom::fsize const window(g_app.window().get_size());
  float const scale = std::min(window.width() / m_layout.size.x, window.height() / m_layout.size.y);
  float const density = static_cast<float>(g_app.window().get_drawable_size().width()) / window.width();
  if (scale != m_scale || density != m_density)
  {
    unload_fonts();
  }

  m_scale = scale;
  m_density = density;
  m_offset = glm::vec2(window.width() - m_layout.size.x * m_scale,
                       window.height() - m_layout.size.y * m_scale) / 2.0f;
  m_visible = geom::frect(-m_offset.x / m_scale, -m_offset.y / m_scale,
                          (window.width() - m_offset.x) / m_scale, (window.height() - m_offset.y) / m_scale);
}

wstdisplay::Font const&
TitleScene::get_font(std::string const& filename, int pixels, int border)
{
  auto it = m_fonts.find({filename, pixels, border});
  if (it == m_fonts.end())
  {
    wstdisplay::FontId const font = g_app.fonts().get_manager().load(Pathname(filename).get_sys_path(), pixels,
                                                                     wstdisplay::FontEffect{.border = border, .outline = false});
    it = m_fonts.emplace(std::tuple(filename, pixels, border), font).first;
  }
  return g_app.fonts().get_manager().get(it->second);
}

void
TitleScene::unload_fonts()
{
  for (auto const& [key, font] : m_fonts)
  {
    g_app.fonts().get_manager().unload(font);
  }
  m_fonts.clear();
}

void
TitleScene::update(float delta)
{
  m_time += delta;

  for (int i = 0; i < static_cast<int>(m_lights.size()); ++i)
  {
    float const step = delta / m_layout.fade;
    m_lights[i] = std::clamp(m_lights[i] + (i == m_selected ? step : -step), 0.0f, 1.0f);
  }

  if (m_elevator_progress < 1.0f)
  {
    m_elevator_progress = std::min(m_elevator_progress + delta / m_layout.elevator_duration, 1.0f);
    m_elevator_floor = glm::mix(m_elevator_start, static_cast<float>(m_layout.rooms[m_selected].floor),
                                glm::smoothstep(0.0f, 1.0f, m_elevator_progress));
  }
}

std::string const&
TitleScene::get_selected_name() const
{
  return m_layout.rooms[m_selected].name;
}

bool
TitleScene::select(int room)
{
  if (room < 0 || room == m_selected)
  {
    return false;
  }
  else
  {
    Room const& target = m_layout.rooms[room];
    if (target.floor != m_layout.rooms[m_selected].floor)
    {
      m_elevator_start = m_elevator_floor;
      m_elevator_progress = 0.0f;
    }
    if (!target.left || !target.right)
    {
      m_right_side = target.right.has_value();
    }
    m_selected = room;
    return true;
  }
}

int
TitleScene::find_room(int floor, bool right) const
{
  int other = -1;
  for (int i = 0; i < static_cast<int>(m_layout.rooms.size()); ++i)
  {
    Room const& room = m_layout.rooms[i];
    if (room.floor == floor)
    {
      if (right ? room.right.has_value() : room.left.has_value())
      {
        return i;
      }
      else
      {
        other = i;
      }
    }
  }
  return other;
}

int
TitleScene::get_floor_count() const
{
  int count = 0;
  for (Room const& room : m_layout.rooms)
  {
    count = std::max(count, room.floor + 1);
  }
  return count;
}

bool
TitleScene::select(Direction direction)
{
  int const count = get_floor_count();
  int const floor = m_layout.rooms[m_selected].floor;
  switch (direction)
  {
    case Direction::UP:
      return select(find_room((floor + count - 1) % count, m_right_side));

    case Direction::DOWN:
      return select(find_room((floor + 1) % count, m_right_side));

    case Direction::LEFT:
      m_right_side = false;
      return select(find_room(floor, m_right_side));

    case Direction::RIGHT:
      m_right_side = true;
      return select(find_room(floor, m_right_side));
  }
  return false;
}

geom::frect
TitleScene::get_floor_rect(int floor, bool right) const
{
  glm::vec2 const& side = right ? m_layout.right : m_layout.left;
  return geom::frect(geom::fpoint(side.x, m_layout.floor_top + static_cast<float>(floor) * m_layout.floor_step),
                     geom::fsize(side.y, m_layout.floor_height));
}

int
TitleScene::room_at(glm::vec2 const& window_pos) const
{
  geom::fpoint const pos((window_pos - m_offset) / m_scale);
  for (int i = 0; i < static_cast<int>(m_layout.rooms.size()); ++i)
  {
    Room const& room = m_layout.rooms[i];
    if ((room.left && geom::contains(get_floor_rect(room.floor, false), pos)) ||
        (room.right && geom::contains(get_floor_rect(room.floor, true), pos)))
    {
      return i;
    }
  }
  return -1;
}

surf::Color
TitleScene::get_light_color(float light, float brightness) const
{
  surf::Color const color = mix(m_layout.dark, surf::Color(1.0f, 1.0f, 1.0f), light);
  return surf::Color(color.r * brightness, color.g * brightness, color.b * brightness);
}

void
TitleScene::draw(wstdisplay::Canvas& canvas)
{
  update_view();

  {
    wstdisplay::Canvas::Scope const scope(canvas);
    canvas.translate(m_offset.x, m_offset.y);
    canvas.scale(m_scale, m_scale);

    draw_sky(canvas);
    draw_ground(canvas);
    draw_elevator(canvas);

    for (int i = 0; i < static_cast<int>(m_layout.rooms.size()); ++i)
    {
      Room const& room = m_layout.rooms[i];
      if (room.left)
      {
        draw_side(canvas, *room.left, get_floor_rect(room.floor, false), false, m_lights[i]);
      }
      if (room.right)
      {
        draw_side(canvas, *room.right, get_floor_rect(room.floor, true), true, m_lights[i]);
      }
    }

    for (int i = 0; i < static_cast<int>(m_layout.rooms.size()); ++i)
    {
      draw_label(canvas, m_layout.rooms[i], m_lights[i]);
    }
  }

  draw_copyright(canvas);
}

void
TitleScene::draw_sky(wstdisplay::Canvas& canvas) const
{
  canvas.fill_vertical_gradient(geom::frect(m_visible.left(), m_visible.top(), m_visible.right(), m_layout.horizon),
                                m_layout.sky_top, m_layout.sky_bottom);

  float const radius = m_layout.planet_width / 2.0f;
  m_layout.planet.draw_disc(canvas,
                            m_layout.planet_pos + glm::vec2(radius, radius + std::sin(m_time * 0.5f) * m_layout.planet_bob),
                            radius, m_layout.planet_source_center, m_layout.planet_source_radius);

  draw_snow(canvas);
}

void
TitleScene::create_snow()
{
  std::minstd_rand random;
  auto const next = [&random]() {
    return static_cast<float>(random() % 10000u) / 10000.0f;
  };

  size_t const source_count = m_layout.snow_flakes.size() / 4;
  for (int i = 0; i < m_layout.snow_count; ++i)
  {
    float const* const source = &m_layout.snow_flakes[static_cast<size_t>(i) % source_count * 4];
    Flake flake;
    flake.pos.x = next();
    flake.pos.y = next();
    flake.depth = next();
    flake.source = geom::frect(geom::fpoint(source[0], source[1]), geom::fsize(source[2], source[3]));
    m_snow.push_back(flake);
  }
}

void
TitleScene::draw_snow(wstdisplay::Canvas& canvas) const
{
  wstdisplay::Canvas::Scope const scope(canvas);
  canvas.clip(geom::frect(m_visible.left(), m_visible.top(), m_visible.right(), m_layout.snow_bottom));

  glm::vec2 const area(m_visible.width(), m_layout.snow_bottom - m_visible.top() + m_layout.snow_size.y);
  for (Flake const& flake : m_snow)
  {
    float const width = glm::mix(m_layout.snow_size.x, m_layout.snow_size.y, flake.depth);
    float const speed = glm::mix(m_layout.snow_speed.x, m_layout.snow_speed.y, flake.depth);
    glm::vec2 const pos = glm::mod(flake.pos * area + glm::vec2(0.0f, m_time * speed), area);
    float const sway = std::sin(m_time * 0.7f + flake.pos.x * 40.0f) * m_layout.snow_drift;
    m_layout.snow.draw_region(canvas, flake.source,
                              geom::frect(geom::fpoint(m_visible.left() + pos.x + sway, m_visible.top() + pos.y - m_layout.snow_size.y),
                                          geom::fsize(width, width * flake.source.height() / flake.source.width())),
                              surf::Color(1.0f, 1.0f, 1.0f, glm::mix(0.55f, 1.0f, flake.depth)));
  }
}

void
TitleScene::draw_ground(wstdisplay::Canvas& canvas) const
{
  float const brightness = m_layout.rock_brightness;
  m_layout.rock.draw_tiled(canvas,
                           geom::frect(m_visible.left(), m_layout.rock_top, m_visible.right(), m_visible.bottom()),
                           geom::fsize(m_layout.rock_size.x, m_layout.rock_size.y), glm::vec2(-m_visible.left(), 0.0f),
                           surf::Color(brightness, brightness, brightness));
  m_layout.ground.draw_tiled(canvas,
                             geom::frect(geom::fpoint(m_visible.left(), m_layout.ground_top),
                                         geom::fsize(m_visible.width(), m_layout.ground_size.y)),
                             geom::fsize(m_layout.ground_size.x, m_layout.ground_size.y),
                             glm::vec2(-m_visible.left(), 0.0f), surf::Color(1.0f, 1.0f, 1.0f));

  for (Prop const& prop : m_layout.scenery)
  {
    draw_prop(canvas, prop, prop.pos, surf::Color(1.0f, 1.0f, 1.0f), 0.0f);
  }
}

void
TitleScene::draw_prop(wstdisplay::Canvas& canvas, Prop const& prop, glm::vec2 const& pos,
                      surf::Color const& color, float motion) const
{
  glm::vec2 const bottom = pos + glm::vec2(prop.size.x / 2.0f, 0.0f);

  wstdisplay::Canvas::Scope const scope(canvas);
  switch (prop.motion)
  {
    case TitleLayout::Motion::NONE:
      canvas.translate(bottom.x, bottom.y);
      break;

    case TitleLayout::Motion::SWAY:
      canvas.translate(bottom.x, bottom.y - prop.size.y);
      canvas.rotate(std::sin(m_time * 2.4f + prop.pos.x) * 6.0f * motion);
      canvas.translate(0.0f, prop.size.y);
      break;

    case TitleLayout::Motion::TWITCH:
      canvas.translate(bottom.x, bottom.y);
      if (std::fmod(m_time, 1.5f) < 0.35f)
      {
        canvas.rotate(std::sin(m_time * 55.0f) * 4.0f * motion);
      }
      break;

    case TitleLayout::Motion::BOB:
      canvas.translate(bottom.x + std::sin(m_time * 1.3f) * 6.0f * motion,
                       bottom.y - std::abs(std::sin(m_time * 3.0f)) * 4.0f * motion);
      break;
  }
  prop.picture.draw(canvas, geom::frect(-prop.size.x / 2.0f, -prop.size.y, prop.size.x / 2.0f, 0.0f), color);
}

void
TitleScene::draw_side(wstdisplay::Canvas& canvas, Side const& side, geom::frect const& rect, bool right, float light) const
{
  surf::Color const color = get_light_color(light, 1.0f);
  surf::Color const wall_color = get_light_color(light, side.wall_brightness);
  geom::fsize const wall_size(side.wall_size.x, side.wall_size.y);

  m_layout.slab.draw(canvas, geom::frect(rect.left(), rect.bottom(), rect.right(), rect.bottom() + m_layout.slab_height), color);
  side.wall.draw_tiled(canvas, rect, wall_size, glm::vec2(0.0f, 0.0f), wall_color);

  wstdisplay::Canvas::Scope const scope(canvas);
  if (wall_color.r > 1.0f || wall_color.g > 1.0f || wall_color.b > 1.0f)
  {
    wstdisplay::Canvas::Scope const blend_scope(canvas);
    canvas.set_blend(wstdisplay::Blend::Add);
    side.wall.draw_tiled(canvas, rect, wall_size, glm::vec2(0.0f, 0.0f),
                         surf::Color(wall_color.r - 1.0f, wall_color.g - 1.0f, wall_color.b - 1.0f));
  }

  canvas.clip(rect);
  for (Prop const& prop : side.props)
  {
    draw_prop(canvas, prop, glm::vec2(rect.left() + prop.pos.x, rect.bottom() - prop.pos.y), color, light);
  }

  float const post_x = right ? rect.right() - m_layout.post_width : rect.left();
  m_layout.post.draw(canvas, geom::frect(geom::fpoint(post_x, rect.top()), geom::fsize(m_layout.post_width, rect.height())), color);

  if (light > 0.0f)
  {
    wstdisplay::Canvas::Scope const blend_scope(canvas);
    canvas.set_blend(wstdisplay::Blend::Add);
    surf::Color glow_color = m_layout.glow_color;
    glow_color.a *= light;
    m_layout.glow.draw(canvas, geom::frect(rect.left(), rect.top() - rect.height(), rect.right(), rect.bottom()), glow_color);
  }
}

void
TitleScene::draw_elevator(wstdisplay::Canvas& canvas) const
{
  float const shaft_left = m_layout.shaft.x;
  float const shaft_right = m_layout.shaft.x + m_layout.shaft.y;
  float const shaft_top = m_layout.horizon - 7.0f;
  float const shaft_bottom = m_layout.floor_top + m_layout.floor_step * static_cast<float>(get_floor_count());

  canvas.fill_rect(geom::frect(shaft_left, shaft_top, shaft_right, shaft_bottom), surf::Color(0.03f, 0.03f, 0.05f));
  for (float const x : {shaft_left + 3.0f, shaft_right - 7.0f})
  {
    canvas.fill_horizontal_gradient(geom::frect(x, shaft_top, x + 4.0f, shaft_bottom),
                                    surf::Color(0.42f, 0.45f, 0.52f), surf::Color(0.16f, 0.17f, 0.21f));
  }

  {
    wstdisplay::Canvas::Scope const scope(canvas);
    float const radius = m_layout.wheel_width / 2.0f;
    canvas.translate(m_layout.wheel_pos.x + radius, m_layout.wheel_pos.y + radius);
    canvas.rotate(m_elevator_floor * m_layout.wheel_turn);
    m_layout.wheel.draw(canvas, geom::frect(-radius, -radius, radius, radius), surf::Color(1.0f, 1.0f, 1.0f));
  }

  float const top = m_layout.floor_top + m_elevator_floor * m_layout.floor_step;
  float const width = m_layout.elevator_height * m_layout.elevator.get_aspect();
  canvas.fill_rect(geom::frect(m_layout.cable.x, shaft_top, m_layout.cable.x + m_layout.cable.y, top + 6.0f),
                   surf::Color(0.55f, 0.57f, 0.62f));
  m_layout.elevator.draw(canvas, geom::frect(geom::fpoint(m_layout.elevator_x, top), geom::fsize(width, m_layout.elevator_height)),
                         surf::Color(1.0f, 1.0f, 1.0f));

  wstdisplay::Canvas::Scope const scope(canvas);
  geom::frect const window(geom::fpoint(m_layout.elevator_x + m_layout.elevator_window[0], top + m_layout.elevator_window[1]),
                           geom::fsize(m_layout.elevator_window[2], m_layout.elevator_window[3]));
  canvas.clip(window);
  m_layout.passenger.draw(canvas,
                          geom::frect(geom::fpoint(window.left() + (window.width() - m_layout.passenger_size) / 2.0f,
                                                   window.bottom() - m_layout.passenger_size),
                                      geom::fsize(m_layout.passenger_size, m_layout.passenger_size)),
                          surf::Color(1.0f, 1.0f, 1.0f));
}

void
TitleScene::draw_label(wstdisplay::Canvas& canvas, Room const& room, float light)
{
  geom::frect const rect = get_floor_rect(room.floor, !room.left);
  float const post = room.left ? m_layout.post_width : 0.0f;
  float const margin = m_layout.label_fade_margin;
  geom::frect const area(rect.left() + post + margin, rect.top() + margin,
                         rect.right() - m_layout.post_width + post - margin, rect.bottom() - margin);

  float const fade = std::min(light * m_layout.fade / m_layout.label_fade_time, 1.0f);
  if (fade > 0.0f)
  {
    for (size_t i = 1; i < m_layout.label_fade_pos.size(); ++i)
    {
      canvas.fill_horizontal_gradient(geom::frect(area.left() + area.width() * m_layout.label_fade_pos[i - 1], area.top(),
                                                  area.left() + area.width() * m_layout.label_fade_pos[i], area.bottom()),
                                      surf::Color(1.0f, 1.0f, 1.0f, m_layout.label_fade_alpha[i - 1] * fade),
                                      surf::Color(1.0f, 1.0f, 1.0f, m_layout.label_fade_alpha[i] * fade));
    }
  }

  float const font_scale = m_scale * m_density;
  int const pixels = std::max(static_cast<int>(std::round(static_cast<float>(room.font_size) * font_scale)), 1);
  std::string const text = to_upper(room.label);

  wstdisplay::Canvas::Scope const scope(canvas);
  canvas.translate(area.left() + area.width() * m_layout.label_x, rect.top() + rect.height() / 2.0f);
  canvas.scale(1.0f / font_scale, 1.0f / font_scale);
  geom::fpoint const pos(0.0f, static_cast<float>(pixels) * 0.36f);
  auto const draw_soft = [&](float size, int steps, surf::Color const& color) {
    for (int i = 1; i <= steps; ++i)
    {
      int const border = std::max(static_cast<int>(std::round(size * font_scale * static_cast<float>(i) / static_cast<float>(steps))), 1);
      canvas.draw_text(get_font(m_layout.label_font, pixels, border), pos, text, color);
    }
  };

  draw_soft(9.0f, 6, surf::Color(0.0f, 0.0f, 0.0f, m_layout.label_shadow));
  if (fade > 0.0f)
  {
    draw_soft(3.0f, 3, surf::Color(1.0f, 1.0f, 1.0f, m_layout.label_glow * fade));
  }
  canvas.draw_text(get_font(m_layout.label_font, pixels), pos, text, mix(m_layout.label_color, m_layout.label_selected_color, fade));
}

void
TitleScene::draw_copyright(wstdisplay::Canvas& canvas)
{
  geom::fsize const window(g_app.window().get_size());
  float const size = std::max(12.0f * m_scale, 9.0f);
  wstdisplay::Font const& font = get_font("fonts/Vera.ttf", static_cast<int>(std::round(size * m_density)));

  wstdisplay::Canvas::Scope const scope(canvas);
  canvas.translate(window.width() / 2.0f, window.height() - size * 0.45f);
  canvas.scale(1.0f / m_density, 1.0f / m_density);
  canvas.draw_text(font, geom::fpoint(0.0f, 0.0f),
                   "Windstille " WINDSTILLE_VERSION " - Copyright (C) 2009 Ingo Ruhnke <grumbel@gmail.com>",
                   surf::Color(0.72f, 0.75f, 0.82f), wstdisplay::TextAlign::Center);
}

}

/* EOF */
