/*
**  Windstille - A Sci-Fi Action-Adventure Game
**  Copyright (C) 2005 Matthias Braun <matze@braunis.de>
**
**  This program is free software: you can redistribute it and/or modify
**  it under the terms of the GNU General Public License as published by
**  the Free Software Foundation, either version 3 of the License, or
**  (at your option) any later version.
**
**  This program is distributed in the hope that it will be useful,
**  but WITHOUT ANY WARRANTY; without even the implied warranty of
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**  GNU General Public License for more details.
**
**  You should have received a copy of the GNU General Public License
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <algorithm>
#include <cmath>
#include <memory>

#include <glm/ext.hpp>

#include <wstdisplay/canvas.hpp>

#include "app/app.hpp"
#include "app/sound_manager.hpp"

#include "display/scene_context.hpp"
#include "engine/sector.hpp"
#include "objects/laser_pointer.hpp"
#include "objects/pistol.hpp"
#include "objects/shot.hpp"
#include "util/pathname.hpp"
#include "sprite3d/manager.hpp"

namespace windstille {

namespace {

float const RELOAD_TIME = 0.35f;
int const DAMAGE = 1;

}

Pistol::Pistol() :
  sprite(g_app.sprite3d().create(Pathname("models/objects/pistol/pistol.wsprite"))),
  m_reload_time(0.0f),
  laser_pointer(new LaserPointer())
{
}

Pistol::~Pistol()
{
  delete laser_pointer;
}

void
Pistol::draw(SceneContext& sc)
{
  sprite.draw(sc.color(), glm::vec2(0, 0), 1000);
  // Disabled for now and done in the player class
  //if(laser_pointer)
  //  laser_pointer->draw(sc);
}

void
Pistol::draw(SceneContext& sc, glm::vec2 const& pos, glm::vec2 const& direction, float scale)
{
  bool const east = direction.x >= 0.0f;
  float const angle = glm::degrees(std::atan2(direction.y, std::abs(direction.x)));

  wstdisplay::Canvas& canvas = sc.color();
  wstdisplay::Canvas::Scope scope(canvas);
  canvas.translate(pos.x, pos.y);
  canvas.rotate(east ? angle : -angle);
  canvas.scale(scale, scale);
  sprite.draw(canvas, glm::vec2(0.0f, 0.0f), 101.0f,
              glm::rotate(glm::mat4(1.0f), glm::radians(east ? 180.0f : 0.0f), glm::vec3(0.0f, 1.0f, 0.0f)));
}

void
Pistol::update(float delta)
{
  if(laser_pointer)
    laser_pointer->update(delta);

  sprite.update(delta);
  m_reload_time = std::max(0.0f, m_reload_time - delta);
}

void
Pistol::fire(glm::vec2 const& pos, glm::vec2 const& direction)
{
  if (m_reload_time <= 0.0f)
  {
    m_reload_time = RELOAD_TIME;
    Sector::current()->add(std::make_shared<Shot>(pos, direction, DAMAGE));
    g_app.sound().play_pistol();
  }
}

} // namespace windstille

/* EOF */
