// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "screen/picture.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include <surf/pixel_data.hpp>
#include <surf/software_surface.hpp>
#include <wstdisplay/canvas.hpp>
#include <wstdisplay/opengl_window.hpp>
#include <wstdisplay/surface_manager.hpp>

#include "app/app.hpp"
#include "util/pathname.hpp"

namespace windstille {

namespace {

using PixelData = surf::PixelData<surf::RGBA8Pixel>;

PixelData halve(surf::PixelView<surf::RGBA8Pixel> const& src)
{
  PixelData dst(geom::isize(src.get_width() / 2, src.get_height() / 2));
  for (int y = 0; y < dst.get_height(); ++y)
  {
    surf::RGBA8Pixel const* const upper = src.get_row(2 * y);
    surf::RGBA8Pixel const* const lower = src.get_row(2 * y + 1);
    surf::RGBA8Pixel* const out = dst.get_row(y);
    for (int x = 0; x < dst.get_width(); ++x)
    {
      std::array<surf::RGBA8Pixel, 4> const pixels = {upper[2 * x], upper[2 * x + 1], lower[2 * x], lower[2 * x + 1]};
      int r = 0;
      int g = 0;
      int b = 0;
      int a = 0;
      for (auto const& pixel : pixels)
      {
        r += pixel.r * pixel.a;
        g += pixel.g * pixel.a;
        b += pixel.b * pixel.a;
        a += pixel.a;
      }
      int const weight = std::max(a, 1);
      out[x].r = static_cast<uint8_t>(r / weight);
      out[x].g = static_cast<uint8_t>(g / weight);
      out[x].b = static_cast<uint8_t>(b / weight);
      out[x].a = static_cast<uint8_t>(a / 4);
    }
  }
  return dst;
}

float repeat(float value, float length)
{
  return value - std::floor(value / length) * length;
}

}

Picture::Picture() :
  m_levels()
{
}

Picture::Picture(Pathname const& filename) :
  m_levels()
{
  surf::SoftwareSurface image = surf::convert(surf::SoftwareSurface::from_file(filename.get_sys_path()),
                                              surf::PixelFormat::RGBA8);
  m_levels.push_back(g_app.surface().create(image));
  while (image.get_width() >= 32 && image.get_height() >= 32)
  {
    image = surf::SoftwareSurface(halve(image.as_pixelview<surf::RGBA8Pixel>()));
    m_levels.push_back(g_app.surface().create(image));
  }
}

geom::fsize
Picture::get_size() const
{
  return m_levels.front().get_size();
}

float
Picture::get_aspect() const
{
  return get_size().width() / get_size().height();
}

wstdisplay::Surface const&
Picture::pick(wstdisplay::Canvas const& canvas, float width) const
{
  glm::mat3 const& transform = canvas.get_transform();
  float const density = static_cast<float>(g_app.window().get_drawable_size().width())
    / static_cast<float>(g_app.window().get_size().width());
  float const pixels = width * std::hypot(transform[0][0], transform[0][1]) * density;

  size_t level = 0;
  while (level + 1 < m_levels.size() && m_levels[level + 1].get_width() >= pixels * 0.9f)
  {
    level += 1;
  }
  return m_levels[level];
}

void
Picture::draw(wstdisplay::Canvas& canvas, geom::frect const& rect, surf::Color const& color) const
{
  canvas.draw(pick(canvas, rect.width()), rect, color);
}

void
Picture::draw_region(wstdisplay::Canvas& canvas, geom::frect const& source, geom::frect const& rect,
                     surf::Color const& color) const
{
  canvas.draw(m_levels.front().region(source), rect, color);
}

void
Picture::draw_tiled(wstdisplay::Canvas& canvas, geom::frect const& rect, geom::fsize const& tile,
                    glm::vec2 const& offset, surf::Color const& color) const
{
  wstdisplay::Surface const& surface = pick(canvas, tile.width());
  float const scale_x = surface.get_width() / tile.width();
  float const scale_y = surface.get_height() / tile.height();

  for (float y = rect.top() - repeat(-offset.y, tile.height()); y < rect.bottom(); y += tile.height())
  {
    for (float x = rect.left() - repeat(-offset.x, tile.width()); x < rect.right(); x += tile.width())
    {
      geom::frect const part(std::max(x, rect.left()), std::max(y, rect.top()),
                             std::min(x + tile.width(), rect.right()), std::min(y + tile.height(), rect.bottom()));
      if (part.width() > 0.0f && part.height() > 0.0f)
      {
        geom::frect const source((part.left() - x) * scale_x, (part.top() - y) * scale_y,
                                 (part.right() - x) * scale_x, (part.bottom() - y) * scale_y);
        canvas.draw(surface.region(source), part, color);
      }
    }
  }
}

void
Picture::draw_disc(wstdisplay::Canvas& canvas, glm::vec2 const& center, float radius,
                   glm::vec2 const& source_center, glm::vec2 const& source_radius) const
{
  constexpr int segments = 96;

  geom::fsize const size = get_size();
  wstdisplay::Surface const& surface = pick(canvas, size.width() * radius / source_radius.x);
  geom::frect const& uv = surface.get_uv();

  auto const vertex = [&](glm::vec2 const& direction, float distance, float alpha) {
    glm::vec2 const source = source_center + direction * source_radius * std::min(distance / radius, 1.0f);
    wstdisplay::Vertex result;
    result.x = center.x + direction.x * distance;
    result.y = center.y + direction.y * distance;
    result.u = uv.left() + uv.width() * source.x / size.width();
    result.v = uv.top() + uv.height() * source.y / size.height();
    result.color = wstdisplay::pack_color(surf::Color(1.0f, 1.0f, 1.0f, alpha));
    return result;
  };

  std::vector<wstdisplay::Vertex> vertices = {vertex(glm::vec2(0.0f, 0.0f), 0.0f, 1.0f)};
  std::vector<uint16_t> indices;
  for (int i = 0; i < segments; ++i)
  {
    float const angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(segments);
    glm::vec2 const direction(std::cos(angle), std::sin(angle));
    vertices.push_back(vertex(direction, radius - 1.0f, 1.0f));
    vertices.push_back(vertex(direction, radius + 0.5f, 0.0f));

    uint16_t const inner = static_cast<uint16_t>(1 + 2 * i);
    uint16_t const outer = static_cast<uint16_t>(inner + 1);
    uint16_t const next_inner = static_cast<uint16_t>(1 + 2 * ((i + 1) % segments));
    uint16_t const next_outer = static_cast<uint16_t>(next_inner + 1);
    for (uint16_t const index : {uint16_t(0), inner, next_inner, inner, outer, next_outer, inner, next_outer, next_inner})
    {
      indices.push_back(index);
    }
  }
  canvas.draw_triangles(surface.get_texture(), vertices, indices);
}

}

/* EOF */
