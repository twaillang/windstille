// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/panel_style.hpp"

#include <array>

#include <wstdisplay/canvas.hpp>
#include <wstdisplay/surface_manager.hpp>

#include "app/app.hpp"
#include "app/sound_manager.hpp"
#include "util/pathname.hpp"

namespace windstille {

PanelStyle::PanelStyle(wstdisplay::Font const* font, wstdisplay::SurfaceManager& surfaces) :
  wstgui::Style(font),
  m_frame(surfaces.get(Pathname("images/decal/wallplate.png")))
{
}

void
PanelStyle::draw_panel(wstdisplay::Canvas& canvas, geom::frect const& rect) const
{
  constexpr float border = 12.0f;

  geom::frect const outer = geom::grow(rect, border - 4.0f);
  surf::Color const color(0.55f, 0.62f, 0.76f);
  std::array<float, 4> const src_x = {0.0f, border, m_frame.get_width() - border, m_frame.get_width()};
  std::array<float, 4> const src_y = {0.0f, border, m_frame.get_height() - border, m_frame.get_height()};
  std::array<float, 4> const dst_x = {outer.left(), outer.left() + border, outer.right() - border, outer.right()};
  std::array<float, 4> const dst_y = {outer.top(), outer.top() + border, outer.bottom() - border, outer.bottom()};

  canvas.fill_rect(geom::frect(outer.left() + 6.0f, outer.top() + 8.0f, outer.right() + 6.0f, outer.bottom() + 8.0f),
                   surf::Color(0.0f, 0.0f, 0.0f, 0.45f));
  for (size_t y = 0; y < 3; ++y)
  {
    for (size_t x = 0; x < 3; ++x)
    {
      canvas.draw(m_frame.region(geom::frect(src_x[x], src_y[y], src_x[x + 1], src_y[y + 1])),
                  geom::frect(dst_x[x], dst_y[y], dst_x[x + 1], dst_y[y + 1]), color);
    }
  }
  canvas.fill_rect(geom::grow(rect, -2.0f), surf::Color(0.075f, 0.09f, 0.13f));
}

void
PanelStyle::draw_selection(wstdisplay::Canvas& canvas, geom::frect const& rect) const
{
  canvas.fill_rounded_rect(rect, 4.0f, surf::Color(1.0f, 0.824f, 0.247f));
}

surf::Color
PanelStyle::get_text_color(bool selected) const
{
  return selected ? surf::Color(0.09f, 0.09f, 0.11f) : surf::Color(0.84f, 0.87f, 0.93f);
}

void
PanelStyle::on_select() const
{
  g_app.sound().play(Pathname("sounds/menu_change.wav"));
}

void
PanelStyle::on_activate() const
{
  g_app.sound().play(Pathname("sounds/menu_click.wav"));
}

} // namespace windstille

/* EOF */
