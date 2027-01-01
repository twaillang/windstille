// SPDX-FileCopyrightText: 2018 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_STYLE_HPP
#define HEADER_WINDSTILLE_STYLE_HPP

#include <wstdisplay/font/font.hpp>

namespace wstgui {

class Style
{
public:
  Style(wstdisplay::Font const* font);
  virtual ~Style();

  wstdisplay::Font const* get_font() const;
  wstdisplay::Font const* get_small_font() const;

  virtual void draw_panel(wstdisplay::Canvas& canvas, geom::frect const& rect) const;
  virtual void draw_selection(wstdisplay::Canvas& canvas, geom::frect const& rect) const;
  virtual surf::Color get_text_color(bool selected) const;

  virtual void on_select() const {}
  virtual void on_activate() const {}

private:
  wstdisplay::Font const* m_font;

private:
  Style(const Style&) = delete;
  Style& operator=(const Style&) = delete;
};

} // namespace wstgui

#endif

/* EOF */
