// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_GUI_PANEL_STYLE_HPP
#define HEADER_WINDSTILLE_GUI_PANEL_STYLE_HPP

#include <wstdisplay/surface.hpp>
#include <wstgui/style.hpp>

namespace wstdisplay {
class SurfaceManager;
} // namespace wstdisplay

namespace windstille {

class PanelStyle : public wstgui::Style
{
public:
  PanelStyle(wstdisplay::Font const* font, wstdisplay::SurfaceManager& surfaces);

  void draw_panel(wstdisplay::Canvas& canvas, geom::frect const& rect) const override;
  void draw_selection(wstdisplay::Canvas& canvas, geom::frect const& rect) const override;
  surf::Color get_text_color(bool selected) const override;

  void on_select() const override;
  void on_activate() const override;

private:
  wstdisplay::Surface m_frame;
};

} // namespace windstille

#endif

/* EOF */
