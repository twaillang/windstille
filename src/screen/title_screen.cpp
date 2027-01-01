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

#include "screen/title_screen.hpp"

#include <wstinput/controller.hpp>

#include "app/app.hpp"
#include "app/controller_def.hpp"
#include "app/menu_manager.hpp"
#include "app/sound_manager.hpp"
#include "gui/panel_style.hpp"
#include "util/pathname.hpp"

namespace windstille {

TitleScreen::TitleScreen() :
  m_scene()
{
}

TitleScreen::~TitleScreen()
{
}

void
TitleScreen::on_startup()
{
  Pathname const music("music/Windstille_Ralph_Weinert.ogg");
  if (!g_app.sound().is_playing_music(music))
  {
    g_app.sound().play_music(music, true);
  }
}

void
TitleScreen::draw(wstdisplay::Canvas& canvas)
{
  m_scene.draw(canvas);
}

void
TitleScreen::animate(float delta)
{
  m_scene.update(delta);
}

void
TitleScreen::activate()
{
  g_app.style().on_activate();
  MenuManager::activate(m_scene.get_selected_name());
}

void
TitleScreen::update(float, wstinput::Controller const& controller)
{
  glm::vec2 const pointer(controller.get_pointer_state(POINTER_X), controller.get_pointer_state(POINTER_Y));

  for (auto const& event : controller.get_events())
  {
    bool changed = false;
    bool activated = false;

    if (event.type == wstinput::POINTER_EVENT)
    {
      changed = m_scene.select(m_scene.room_at(pointer));
    }
    else if (event.type == wstinput::BUTTON_EVENT && event.button.down)
    {
      switch (event.button.name)
      {
        case MENU_UP_BUTTON:
          changed = m_scene.select(TitleScene::Direction::UP);
          break;

        case MENU_DOWN_BUTTON:
          changed = m_scene.select(TitleScene::Direction::DOWN);
          break;

        case MENU_LEFT_BUTTON:
          changed = m_scene.select(TitleScene::Direction::LEFT);
          break;

        case MENU_RIGHT_BUTTON:
          changed = m_scene.select(TitleScene::Direction::RIGHT);
          break;

        case POINTER_BUTTON:
          changed = m_scene.select(m_scene.room_at(pointer));
          activated = m_scene.room_at(pointer) != -1;
          break;

        case OK_BUTTON:
        case ENTER_BUTTON:
          activated = true;
          break;

        default:
          break;
      }
    }

    if (changed)
    {
      g_app.style().on_select();
    }
    if (activated)
    {
      activate();
      return;
    }
  }
}

} // namespace windstille

/* EOF */
