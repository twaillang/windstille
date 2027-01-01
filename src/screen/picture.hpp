// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_SCREEN_PICTURE_HPP
#define HEADER_WINDSTILLE_SCREEN_PICTURE_HPP

#include <vector>

#include <geom/geom.hpp>
#include <surf/color.hpp>
#include <wstdisplay/surface.hpp>

namespace wstdisplay {
class Canvas;
}

namespace windstille {

class Pathname;

class Picture
{
public:
  Picture();
  explicit Picture(Pathname const& filename);

  geom::fsize get_size() const;
  float get_aspect() const;

  void draw(wstdisplay::Canvas& canvas, geom::frect const& rect, surf::Color const& color) const;
  void draw_region(wstdisplay::Canvas& canvas, geom::frect const& source, geom::frect const& rect,
                   surf::Color const& color) const;
  void draw_tiled(wstdisplay::Canvas& canvas, geom::frect const& rect, geom::fsize const& tile,
                  glm::vec2 const& offset, surf::Color const& color) const;
  void draw_disc(wstdisplay::Canvas& canvas, glm::vec2 const& center, float radius,
                 glm::vec2 const& source_center, glm::vec2 const& source_radius) const;

private:
  wstdisplay::Surface const& pick(wstdisplay::Canvas const& canvas, float width) const;

private:
  std::vector<wstdisplay::Surface> m_levels;
};

}

#endif

/* EOF */
