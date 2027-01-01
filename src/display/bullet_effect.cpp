// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "display/bullet_effect.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

#include <surf/color.hpp>
#include <wstdisplay/canvas.hpp>
#include <wstdisplay/material.hpp>
#include <wstdisplay/shader_program.hpp>
#include <wstdisplay/vertex.hpp>

#include "util/pathname.hpp"

namespace windstille {

BulletEffect::BulletEffect(wstdisplay::Device& device, Pathname const& vert_path, Pathname const& frag_path) :
  m_program(),
  m_material()
{
  try
  {
    m_program = device.load_program(vert_path.get_sys_path(), frag_path.get_sys_path());
    m_material = device.create_material(m_program);
  }
  catch (std::exception const& err)
  {
    std::cerr << "BulletEffect shader fallback: " << err.what() << "\n";
    m_material.reset();
    m_program.reset();
  }
}

BulletEffect::~BulletEffect()
{
}

void
BulletEffect::draw_tracer(wstdisplay::Canvas& canvas, glm::vec2 const& tail, glm::vec2 const& head, float age) const
{
  glm::vec2 const diff = head - tail;
  float const len = glm::length(diff);
  if (len <= 0.5f)
  {
    return;
  }

  wstdisplay::Canvas::Scope scope(canvas);
  canvas.set_z(200.0f);
  canvas.set_blend(wstdisplay::Blend::Add);

  if (!m_material)
  {
    canvas.draw_line(geom::fpoint(tail), geom::fpoint(head), surf::Color(1.0f, 0.8f, 0.4f), 3.0f);
    return;
  }

  glm::vec2 const dir = diff / len;
  glm::vec2 const perp(-dir.y, dir.x);
  float const half_w = 13.0f;
  float const tip_ext = 6.0f;
  glm::vec2 const p0 = tail;
  glm::vec2 const p1 = head + dir * tip_ext;

  float const phase = std::fmod(std::max(0.0f, age) * 3.0f, 1.0f);
  wstdisplay::PackedColor const col = wstdisplay::packed_white;
  wstdisplay::PackedColor const eff = wstdisplay::pack_color(surf::Color(0.0f, phase, 1.0f, 1.0f));

  wstdisplay::Vertex const quad[4] = {
    {p0.x - perp.x * half_w, p0.y - perp.y * half_w, 0.0f, 0.0f, col, eff},
    {p1.x - perp.x * half_w, p1.y - perp.y * half_w, 1.0f, 0.0f, col, eff},
    {p1.x + perp.x * half_w, p1.y + perp.y * half_w, 1.0f, 1.0f, col, eff},
    {p0.x + perp.x * half_w, p0.y + perp.y * half_w, 0.0f, 1.0f, col, eff},
  };

  canvas.set_material(m_material);
  canvas.draw_quads({}, quad);
}

void
BulletEffect::draw_muzzle_flash(wstdisplay::Canvas& canvas, glm::vec2 const& pos, glm::vec2 const& dir, float progress) const
{
  if (progress < 0.0f || progress >= 1.0f)
  {
    return;
  }

  float const fade = 1.0f - progress;
  wstdisplay::Canvas::Scope scope(canvas);
  canvas.set_z(202.0f);
  canvas.set_blend(wstdisplay::Blend::Add);

  if (!m_material)
  {
    canvas.draw_line(geom::fpoint(pos), geom::fpoint(pos + dir * (24.0f * fade)),
                     surf::Color(1.0f, 0.85f, 0.4f, fade), 6.0f * fade);
    return;
  }

  glm::vec2 const perp(-dir.y, dir.x);
  float const length = 54.0f * (0.75f + 0.35f * fade);
  float const half_w = 24.0f * (0.75f + 0.35f * fade);
  glm::vec2 const p0 = pos - dir * 6.0f;
  glm::vec2 const p1 = pos + dir * length;

  wstdisplay::PackedColor const col = wstdisplay::packed_white;
  wstdisplay::PackedColor const eff = wstdisplay::pack_color(surf::Color(1.0f, progress, 1.0f, fade));

  wstdisplay::Vertex const quad[4] = {
    {p0.x - perp.x * half_w, p0.y - perp.y * half_w, 0.0f, 0.0f, col, eff},
    {p1.x - perp.x * half_w, p1.y - perp.y * half_w, 1.0f, 0.0f, col, eff},
    {p1.x + perp.x * half_w, p1.y + perp.y * half_w, 1.0f, 1.0f, col, eff},
    {p0.x + perp.x * half_w, p0.y + perp.y * half_w, 0.0f, 1.0f, col, eff},
  };

  canvas.set_material(m_material);
  canvas.draw_quads({}, quad);
}

}

/* EOF */
