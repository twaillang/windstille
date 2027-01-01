// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "objects/spider_arena.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

#include <surf/color.hpp>
#include <wstdisplay/canvas.hpp>
#include <wstdisplay/material.hpp>
#include <wstdisplay/shader_program.hpp>
#include <wstdisplay/vertex.hpp>

#include "app/app.hpp"
#include "app/sound_manager.hpp"
#include "display/scene_context.hpp"
#include "engine/camera.hpp"
#include "engine/sector.hpp"
#include "navigation/edge.hpp"
#include "navigation/navigation_graph.hpp"
#include "navigation/node.hpp"
#include "objects/decal.hpp"
#include "objects/doll.hpp"
#include "objects/spider.hpp"
#include "screen/game_session.hpp"
#include "util/pathname.hpp"

namespace windstille {

namespace {

float const BUILD_DURATION = 3.2f;
float const ARENA_ZOOM = 0.68f;

}

SpiderArena::SpiderArena(ReaderMapping const& props) :
  m_program(),
  m_back_material(),
  m_front_material(),
  m_left(-100.0f),
  m_right(1500.0f),
  m_top(-90.0f),
  m_bottom(730.0f),
  m_floor_y(538.0f),
  m_floor_min_x(40.0f),
  m_floor_max_x(1360.0f),
  m_left_plat_x0(100.0f),
  m_left_plat_x1(380.0f),
  m_right_plat_x0(1020.0f),
  m_right_plat_x1(1300.0f),
  m_plat_y(348.0f),
  m_time(0.0f),
  m_progress(0.0f),
  m_enrage(0.0f),
  m_nav_built(false),
  m_played_swoop(false),
  m_hid_decals(false)
{
  props.read("name", name);
  props.read("floor_y", m_floor_y);
  props.read("floor-y", m_floor_y);

  bool instant = false;
  props.read("instant", instant);

  try
  {
    wstdisplay::Device& device = g_app.device();
    m_program = device.load_program(Pathname("shader/spider_arena.vert").get_sys_path(),
                                    Pathname("shader/spider_arena.frag").get_sys_path());
    m_back_material = device.create_material(m_program);
    m_front_material = device.create_material(m_program);
  }
  catch (std::exception const& err)
  {
    std::cerr << "SpiderArena shader fallback: " << err.what() << "\n";
    m_front_material.reset();
    m_back_material.reset();
    m_program.reset();
  }

  if (instant)
  {
    m_progress = 1.0f;
    m_played_swoop = true;
    m_hid_decals = true;
    if (Sector::current())
    {
      for (auto const& obj : Sector::current()->get_objects())
      {
        if (dynamic_cast<Decal*>(obj.get()))
        {
          obj->set_active(false);
        }
      }
    }
    build_navigation();
  }
  else
  {
    g_app.sound().play(Pathname("sounds/arena_rise.wav"), 0.95f, 0.92f);
  }
}

SpiderArena::~SpiderArena()
{
}

void
SpiderArena::build_navigation()
{
  if (m_nav_built || !Sector::current())
  {
    return;
  }

  NavigationGraph& graph = Sector::current()->get_navigation_graph();
  std::vector<Node*> existing_nodes = graph.get_nodes();
  for (Node* node : existing_nodes)
  {
    graph.remove_node(NodeHandle(node));
  }

  NodeHandle const f1 = graph.add_node(glm::vec2(m_floor_min_x, m_floor_y));
  NodeHandle const f2 = graph.add_node(glm::vec2(m_floor_max_x, m_floor_y));
  graph.add_edge(f1, f2);

  NodeHandle const lp1 = graph.add_node(glm::vec2(m_left_plat_x0, m_plat_y));
  NodeHandle const lp2 = graph.add_node(glm::vec2(m_left_plat_x1, m_plat_y));
  graph.add_edge(lp1, lp2);

  NodeHandle const rp1 = graph.add_node(glm::vec2(m_right_plat_x0, m_plat_y));
  NodeHandle const rp2 = graph.add_node(glm::vec2(m_right_plat_x1, m_plat_y));
  graph.add_edge(rp1, rp2);

  m_nav_built = true;

  if (Doll* const doll = Doll::current())
  {
    glm::vec2 p = doll->get_pos();
    p.x = std::clamp(p.x, m_floor_min_x + 20.0f, m_floor_max_x - 20.0f);
    p.y = m_floor_y;
    doll->reattach_navgraph(p);
  }
}

void
SpiderArena::update(float delta)
{
  m_time += delta;

  if (m_progress < 1.0f)
  {
    m_progress = std::min(1.0f, m_progress + delta / BUILD_DURATION);
    if (!m_hid_decals && m_progress >= 0.34f && Sector::current())
    {
      m_hid_decals = true;
      for (auto const& obj : Sector::current()->get_objects())
      {
        if (dynamic_cast<Decal*>(obj.get()))
        {
          obj->set_active(false);
        }
      }
    }
    if (!m_played_swoop && m_progress >= 0.36f)
    {
      m_played_swoop = true;
      g_app.sound().play(Pathname("sounds/pan_swoop_long.wav"), 0.85f, 0.82f);
    }
    if (!m_nav_built && m_progress >= 0.92f)
    {
      build_navigation();
    }
  }

  float const target_enrage = (Spider::current() && Spider::current()->is_enraged()) ? 1.0f : 0.0f;
  m_enrage += (target_enrage - m_enrage) * std::min(1.0f, delta * 2.5f);

  bool const cutscene = GameSession::current() && GameSession::current()->is_cutscene();
  if (m_nav_built && !cutscene && Camera::current() && Doll::current())
  {
    Camera* const cam = Camera::current();
    cam->set_mode(Camera::CAMERA_INACTIVE);

    glm::vec2 const dp = Doll::current()->get_pos();
    glm::vec2 focus = dp;
    if (Spider::current())
    {
      focus = dp * 0.72f + Spider::current()->get_pos() * 0.28f;
    }

    float const target_x = std::clamp(focus.x, 490.0f, 910.0f);
    float const target_y = std::clamp(focus.y - 145.0f, 305.0f, 370.0f);
    glm::vec2 const cur = cam->get_pos();
    float const k = 1.0f - std::exp(-delta * 4.5f);
    cam->set_pos(cur.x + (target_x - cur.x) * k, cur.y + (target_y - cur.y) * k);
    cam->set_zoom(cam->get_zoom() + (ARENA_ZOOM - cam->get_zoom()) * k);
  }
}

void
SpiderArena::draw_pass(wstdisplay::Canvas& canvas, wstdisplay::Material* material, float z_pos, float pass_id) const
{
  wstdisplay::Canvas::Scope scope(canvas);
  canvas.set_z(z_pos);
  canvas.set_blend(wstdisplay::Blend::Alpha);

  if (!material)
  {
    if (pass_id < 0.5f)
    {
      canvas.fill_rect(geom::frect(m_left, m_top, m_right, m_bottom),
                       surf::Color(0.06f, 0.07f, 0.09f, m_progress));
      if (m_progress > 0.5f)
      {
        surf::Color const plat(0.88f, 0.90f, 0.94f, (m_progress - 0.5f) * 2.0f);
        canvas.fill_rect(geom::frect(m_left_plat_x0, m_plat_y, m_left_plat_x1, m_plat_y + 10.0f), plat);
        canvas.fill_rect(geom::frect(m_right_plat_x0, m_plat_y, m_right_plat_x1, m_plat_y + 10.0f), plat);
      }
    }
    return;
  }

  float const width = m_right - m_left;
  float const height = m_bottom - m_top;
  material->set_uniform("u_time", m_time);
  material->set_uniform("u_progress", m_progress);
  material->set_uniform("u_pass", pass_id);
  material->set_uniform("u_enrage", m_enrage);
  material->set_uniform("u_aspect", glm::vec2(width / height, 1.0f));

  wstdisplay::PackedColor const col = wstdisplay::packed_white;
  wstdisplay::Vertex const quad[4] = {
    {m_left,  m_top,    0.0f, 0.0f, col, col},
    {m_right, m_top,    1.0f, 0.0f, col, col},
    {m_right, m_bottom, 1.0f, 1.0f, col, col},
    {m_left,  m_bottom, 0.0f, 1.0f, col, col},
  };
  canvas.set_material(pass_id < 0.5f ? m_back_material : m_front_material);
  canvas.draw_quads({}, quad);
}

void
SpiderArena::draw(SceneContext& sc)
{
  if (m_progress <= 0.001f)
  {
    return;
  }

  {
    wstdisplay::Canvas& light = sc.light();
    wstdisplay::Canvas::Scope scope(light);
    light.set_z(0.0f);
    light.set_blend(wstdisplay::Blend::Alpha);
    float const la = std::min(1.0f, m_progress * 1.4f);
    light.fill_rect(geom::frect(m_left, m_top, m_right, m_bottom),
                    surf::Color(0.84f, 0.86f, 0.90f, la));
  }

  draw_pass(sc.color(), m_back_material ? &(*m_back_material) : nullptr, 40.0f, 0.0f);
  draw_pass(sc.color(), m_front_material ? &(*m_front_material) : nullptr, 115.0f, 1.0f);
}

}

/* EOF */
