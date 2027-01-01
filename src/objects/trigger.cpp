/*
**  Windstille - A Sci-Fi Action-Adventure Game
**  Copyright (C) 2000 Ingo Ruhnke <grumbel@gmail.com>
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

#include "objects/trigger.hpp"

#include "display/scene_context.hpp"

#include <iostream>

#include "engine/sector.hpp"
#include "objects/doll.hpp"
#include "objects/player.hpp"

namespace windstille {

Trigger::Trigger(ReaderMapping const& props) :
  area(),
  callback(),
  triggered(false),
  last_trigger(),
  one_time_trigger(false)
{
  float x = 0;
  float y = 0;
  float width = -1;
  float height = -1;

  bool const has_pos = props.read("x", x) && props.read("y", y);
  props.read("width", width);
  props.read("height", height);
  props.read("callback", callback);
  props.read("one-time-trigger", one_time_trigger);

  if(!has_pos || width < 0 || height < 0)
    throw std::runtime_error("Invalid or missing area in Trigger object");

  area = geom::frect(x, y,
                     x + width,
                     y + height);
}

Trigger::~Trigger()
{
}

void
Trigger::draw (SceneContext& )
{
}

void
Trigger::update(float /*delta*/)
{
  //FIXME use proper collision detection
  glm::vec2 pos(0.0f, 0.0f);
  if (Player::current())
    pos = Player::current()->get_pos();
  else if (Doll::current())
    pos = Doll::current()->get_pos();
  else
    return;

  if (!geom::contains(area, geom::fpoint(pos)))
  {
    last_trigger = false;
    return;
  }

  if(triggered && one_time_trigger)
    return;

  if (!last_trigger)
  {
    triggered = true;
    try
    {
      Sector::current()->call_script_function(callback);
    }
    catch(std::exception& e)
    {
      std::cerr << "Couldn't run trigger-script: " << e.what() << "\n";
    }
  }
  last_trigger = true;
}

} // namespace windstille

/* EOF */
