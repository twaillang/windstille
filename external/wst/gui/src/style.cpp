// SPDX-FileCopyrightText: 2018 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <wstgui/style.hpp>

namespace wstgui {

Style::Style(wstdisplay::Font const* font) :
  m_font(font)
{
}

Style::~Style()
{
}

wstdisplay::Font const*
Style::get_font() const
{
  return m_font;
}

wstdisplay::Font const*
Style::get_small_font() const
{
  return m_font;
}

void
Style::draw_panel(wstdisplay::Canvas& canvas, geom::frect const& rect) const
{
  canvas.fill_rounded_rect(rect, 5.0f, surf::Color(0.0f, 0.0f, 0.0f, 0.7f));
  canvas.draw_rounded_rect(rect, 5.0f, surf::Color(1.0f, 1.0f, 1.0f, 0.5f));
}

void
Style::draw_selection(wstdisplay::Canvas& canvas, geom::frect const& rect) const
{
  canvas.fill_rounded_rect(rect, 5.0f, surf::Color(0.5f, 0.5f, 0.5f, 0.75f));
  canvas.draw_rounded_rect(rect, 5.0f, surf::Color(1.0f, 1.0f, 1.0f, 1.0f));
}

surf::Color
Style::get_text_color(bool selected) const
{
  return selected ? surf::Color(1.0f, 1.0f, 1.0f) : surf::Color(0.75f, 0.75f, 0.75f);
}

} // namespace wstgui

/* EOF */
