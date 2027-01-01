// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_DISPLAY_BULLET_EFFECT_HPP
#define HEADER_WINDSTILLE_DISPLAY_BULLET_EFFECT_HPP

#include <glm/glm.hpp>

#include <wstdisplay/device.hpp>
#include <wstdisplay/fwd.hpp>

namespace windstille {

class Pathname;

class BulletEffect
{
private:
  wstdisplay::Unique<wstdisplay::ShaderProgram> m_program;
  wstdisplay::Unique<wstdisplay::Material> m_material;

public:
  BulletEffect(wstdisplay::Device& device, Pathname const& vert_path, Pathname const& frag_path);
  ~BulletEffect();

  void draw_tracer(wstdisplay::Canvas& canvas, glm::vec2 const& tail, glm::vec2 const& head, float age) const;
  void draw_muzzle_flash(wstdisplay::Canvas& canvas, glm::vec2 const& pos, glm::vec2 const& dir, float progress) const;

private:
  BulletEffect(BulletEffect const&) = delete;
  BulletEffect& operator=(BulletEffect const&) = delete;
};

}

#endif

/* EOF */
