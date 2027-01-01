/*
**  Windstille - A Sci-Fi Action-Adventure Game
**  Copyright (C) 2005 Ingo Ruhnke <grumbel@gmail.com>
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

#include "objects/hedgehog.hpp"

#include "display/scene_context.hpp"

#include "app/app.hpp"
#include "objects/player.hpp"
#include "util/pathname.hpp"
#include "sprite2d/manager.hpp"

namespace windstille {

Hedgehog::Hedgehog(ReaderMapping const& props) :
  sprite(g_app.sprite().create(Pathname("images/hedgehog.sprite"))),
  die_sprite(g_app.sprite().create(Pathname("images/hedgehog_die.sprite"))),
  light(g_app.sprite().create(Pathname("images/hedgehog_light.sprite"))),
  highlight(g_app.sprite().create(Pathname("images/hedgehog_highlight.sprite"))),
  direction_left(false),
  m_energy(2),
  m_die_time(0.0f),
  state(WALKING)
{
  props.read("name", name);
  props.read("pos",  pos);

  light.set_blend(wstdisplay::Blend::Add);
  highlight.set_blend(wstdisplay::Blend::Add);
}

Hedgehog::~Hedgehog()
{
}

void
Hedgehog::draw(SceneContext& sc)
{
  Sprite* s;

  if (state == DYING)
    s = &die_sprite;
  else
    s = &sprite;

  if (direction_left)
    s->set_hflip(true);
  else
    s->set_hflip(false);

  s->draw(sc.color(), pos, 2);
  //s->draw(int(pos.x), int(pos.y));
  light.draw(sc.light(), pos, 0);
  highlight.draw(sc.highlight(), pos, 0);
}

void
Hedgehog::update(float delta)
{
  if (state == DYING)
  {
    m_die_time += delta;
    if (m_die_time >= 0.5f || die_sprite.is_finished())
      remove();
    die_sprite.update(delta);
    return;
  }
  else
  {
    sprite.update(delta);
    bool was_on_ground = false;

    if (on_ground())
    {
      was_on_ground = true;
      if (velocity.y > 0.0f)
      {
        velocity.y = 0.0f;
        pos.y = truncf(pos.y / static_cast<float>(TILE_SIZE)) * static_cast<float>(TILE_SIZE) + static_cast<float>(TILE_SIZE) - 1.0f;
      }
      if (direction_left)
        velocity.x = -32.0f;
      else
        velocity.x = 32.0f;
    }
    else
    {
      velocity.y += GRAVITY * delta;
    }

    glm::vec2 old_pos = pos;
    pos += velocity * delta;

    if ((was_on_ground && !on_ground()) || in_wall())
    {
      direction_left = !direction_left;
      pos = old_pos;
    }
  }

  // Check if the player got hit
  // FIXME: Insert pixel perfect collision detection here
  glm::vec2 player_pos = Player::current()->get_pos();
  if (pos.x - 20 < player_pos.x
      && pos.x + 20 > player_pos.x
      && pos.y - 20 < player_pos.y
      && pos.y + 5  > player_pos.y)
    Player::current()->hit(5);
}

void
Hedgehog::die()
{
  state = DYING;
  m_die_time = 0.0f;
}

std::optional<glm::vec2>
Hedgehog::get_target() const
{
  if (state == DYING)
  {
    return std::nullopt;
  }
  else
  {
    glm::vec2 const origin = pos + sprite.get_offset();
    return origin + glm::vec2(sprite.get_width(), sprite.get_height()) * 0.5f;
  }
}

bool
Hedgehog::on_shot(glm::vec2 const& shot_pos, int damage)
{
  if (state == DYING)
  {
    return false;
  }
  else
  {
    glm::vec2 const origin = pos + sprite.get_offset();
    float const pad = 4.0f;
    if (shot_pos.x >= origin.x - pad && shot_pos.x <= origin.x + sprite.get_width() + pad &&
        shot_pos.y >= origin.y - pad && shot_pos.y <= origin.y + sprite.get_height() + pad)
    {
      m_energy -= damage;
      if (m_energy <= 0)
      {
        die();
      }
      return true;
    }
    else
    {
      return false;
    }
  }
}

} // namespace windstille

/* EOF */
