// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "objects/earth.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

#include <glm/glm.hpp>
#include <glm/trigonometric.hpp>

#include <wstdisplay/canvas.hpp>
#include <wstdisplay/material.hpp>
#include <wstdisplay/opengl_window.hpp>
#include <wstdisplay/shader_program.hpp>
#include <wstdisplay/texture_manager.hpp>
#include <wstdisplay/texture_params.hpp>
#include <wstdisplay/vertex.hpp>

#include "app/app.hpp"
#include "display/scene_context.hpp"
#include "engine/camera.hpp"
#include "screen/game_session.hpp"
#include "screen/view.hpp"
#include "sprite2d/manager.hpp"
#include "util/pathname.hpp"

namespace windstille {

Earth::Earth(ReaderMapping const& props) :
  m_program(),
  m_material(),
  m_color_tex(),
  m_surface_tex(),
  m_night_tex(),
  m_stars_tex(),
  m_fallback(),
  m_z_pos(1001.0f),
  m_time(0.0f),
  m_lon(-98.0f),
  m_lat(39.0f),
  m_zoom(2.8f),
  m_arc_boost(0.0f),
  m_idle_spin(0.0f),
  m_initialized(false)
{
  props.read("name", name);
  props.read("z_pos", m_z_pos);
  props.read("z-pos", m_z_pos);

  try
  {
    wstdisplay::Device& device = g_app.device();
    m_program = device.load_program(Pathname("shader/earth.vert").get_sys_path(),
                                    Pathname("shader/earth.frag").get_sys_path());
    m_material = device.create_material(m_program);

    wstdisplay::TextureParams params;
    params.filter = wstdisplay::TextureFilter::Linear;
    params.wrap_x = wstdisplay::TextureWrap::Repeat;
    params.wrap_y = wstdisplay::TextureWrap::Clamp;

    m_color_tex = g_app.texture().get(Pathname("images/earth/earth_color.jpg").get_sys_path(), params).get_texture();
    m_surface_tex = g_app.texture().get(Pathname("images/earth/earth_surface.jpg").get_sys_path(), params).get_texture();
    m_night_tex = g_app.texture().get(Pathname("images/earth/earth_night.jpg").get_sys_path(), params).get_texture();
    m_stars_tex = g_app.texture().get(Pathname("images/earth/earth_stars.jpg").get_sys_path(), params).get_texture();

    m_material->set_texture(1, m_surface_tex);
    m_material->set_texture(2, m_night_tex);
    m_material->set_texture(3, m_stars_tex);
  }
  catch (std::exception const& err)
  {
    std::cerr << "Earth shader fallback: " << err.what() << "\n";
    m_material.reset();
    m_program.reset();
    m_fallback = g_app.sprite().create(Pathname("images/planet.sprite"));
  }
}

Earth::~Earth()
{
}

void
Earth::update(float delta)
{
  m_time += delta;

  Camera const* const cam = Camera::current();
  if (!cam)
  {
    return;
  }

  float const target_lon = cam->get_pos().x;
  float const target_lat = std::clamp(cam->get_pos().y, -89.0f, 89.0f);
  float const target_zoom = std::clamp(cam->get_zoom(), 0.5f, 6.0f);

  if (!m_initialized)
  {
    m_lon = target_lon;
    m_lat = target_lat;
    m_zoom = target_zoom;
    m_initialized = true;
    return;
  }

  float const prev_lon = m_lon;
  float const prev_lat = m_lat;
  float const k = 1.0f - std::exp(-delta * 4.2f);
  m_lon += (target_lon - m_lon) * k;
  m_lat += (target_lat - m_lat) * k;
  m_zoom += (target_zoom - m_zoom) * k;

  float const speed = (delta > 0.0001f) ? std::hypot(m_lon - prev_lon, m_lat - prev_lat) / delta : 0.0f;
  float const desired_arc = std::clamp((speed - 6.0f) * 0.022f, 0.0f, 1.35f);
  m_arc_boost += (desired_arc - m_arc_boost) * (1.0f - std::exp(-delta * 5.0f));

  if (m_zoom < 1.35f && speed < 4.0f)
  {
    m_idle_spin += delta * 4.5f;
  }
}

void
Earth::draw(SceneContext& sc)
{
  if (!m_material)
  {
    if (m_fallback)
    {
      m_fallback.draw(sc.color(), glm::vec2(0.0f, 0.0f), m_z_pos);
    }
    return;
  }

  GameSession* const session = GameSession::current();
  if (!session || !session->get_view())
  {
    return;
  }

  geom::frect const clip = session->get_view()->get_clip_rect();
  geom::isize const win = g_app.window().get_size();
  glm::vec2 const res(static_cast<float>(std::max(1, win.width())),
                      static_cast<float>(std::max(1, win.height())));

  float const planet_radius = 2.0f;
  float const cam_z = 2.25f + 4.75f / std::pow(std::max(0.5f, m_zoom), 1.38f) + m_arc_boost;
  float const closeup = std::clamp((m_zoom - 1.0f) / 1.8f, 0.0f, 1.0f);
  glm::vec3 const sun_dir = glm::normalize(glm::mix(glm::vec3(0.90f, 0.20f, 0.38f),
                                                    glm::vec3(0.52f, 0.26f, 0.81f),
                                                    closeup));

  m_material->set_uniform("u_resolution", res);
  m_material->set_uniform("u_camera_pos", glm::vec3(0.0f, 0.0f, cam_z));
  m_material->set_uniform("u_sun_dir", sun_dir);
  m_material->set_uniform("u_lon", glm::radians(m_lon + m_idle_spin));
  m_material->set_uniform("u_lat", glm::radians(m_lat));
  m_material->set_uniform("u_time", m_time);
  m_material->set_uniform("u_planet_radius", planet_radius);
  m_material->set_uniform("u_clouds_density", 0.48f);

  wstdisplay::Canvas& canvas = sc.color();
  wstdisplay::Canvas::Scope scope(canvas);
  canvas.set_z(m_z_pos);
  canvas.set_blend(wstdisplay::Blend::Opaque);
  canvas.set_material(m_material);

  wstdisplay::PackedColor const col = wstdisplay::packed_white;
  wstdisplay::Vertex const quad[4] = {
    {clip.left(),  clip.top(),    0.0f, 0.0f, col, col},
    {clip.right(), clip.top(),    1.0f, 0.0f, col, col},
    {clip.right(), clip.bottom(), 1.0f, 1.0f, col, col},
    {clip.left(),  clip.bottom(), 0.0f, 1.0f, col, col},
  };
  canvas.draw_quads(m_color_tex, quad);
}

}

/* EOF */
