/*
**  Windstille - A Sci-Fi Action-Adventure Game
**  Copyright (C) 2000,2005 Ingo Ruhnke <grumbel@gmail.com>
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

#include <glm/glm.hpp>

#include <wstdisplay/opengl_window.hpp>
#include <glm/ext.hpp>

#include <wstinput/controller.hpp>

#include "app/app.hpp"
#include "app/controller_def.hpp"
#include "font/fonts.hpp"
#include "engine/script_manager.hpp"
#include <wstdisplay/canvas.hpp>
#include "hud/conversation.hpp"
#include "hud/pda.hpp"
#include "screen/game_session.hpp"

namespace windstille {

Conversation::Conversation() :
  pos(400, 300),
  direction(0.0f, 0.0f),
  active(false),
  selection(),
  hover(-1),
  grow(),
  time(0),
  choices()
{
  active = false;
  selection = 0;
}

void
Conversation::add(std::string const& text)
{
  if (!active)
  {
    choices.push_back(Choice(text, ""));
    if (selection >= int(choices.size()))
      selection = 0;
  }
}

void
Conversation::add(std::string const& topic, std::string const& text)
{
  if (!active)
  {
    choices.push_back(Choice(topic, text));
    if (selection >= int(choices.size()))
      selection = 0;
  }
}

geom::frect
Conversation::get_choice_rect(int choice) const
{
  float const segment = 360.0f / static_cast<float>(choices.size());
  float const distance = 160.0f;
  glm::vec2 const offset = glm::rotate(glm::vec2(0.0f, 1.0f),
                                       glm::radians(segment * static_cast<float>(choice)) - glm::half_pi<float>());
  glm::vec2 const textpos = pos + glm::vec2(0, 16.0f);
  geom::fsize const size(static_cast<float>(g_app.fonts().vera20->get_width(choices[choice].topic)) + 40.0f,
                         static_cast<float>(g_app.fonts().vera20->get_height()) + 25.0f);
  return geom::frect(textpos + distance * offset - glm::vec2(size.width()/2, size.height() - 15), size);
}

int
Conversation::get_choice_at(glm::vec2 const& point) const
{
  for (int i = 0; i < static_cast<int>(choices.size()); ++i)
  {
    if (geom::contains(get_choice_rect(i), geom::fpoint(point)))
    {
      return i;
    }
  }
  return -1;
}

void
Conversation::draw(wstdisplay::Canvas& canvas)
{
  if (!active)
    return;

  canvas.fill_circle(pos, 42.0f, surf::Color(0.5f, 0.5f, 0.5f, 0.75f));

  float segment = 360.0f / static_cast<float>(choices.size());

  for(int i = 0; i < static_cast<int>(choices.size()); ++i)
  { // FIXME:
    glm::vec2 offset(0.0f, 1.0f);
    offset = glm::rotate(offset, glm::radians(segment * static_cast<float>(i)) - glm::half_pi<float>());

    float start = -segment / 2.0f - 90.0f + segment * static_cast<float>(i);
    float end   = -segment / 2.0f - 90.0f + segment * static_cast<float>(i+1);

    float distance = 160.0f;

    glm::vec2 textpos = pos + glm::vec2(0, 16.0f);
    // FIXME: Doesn't handle multi line text
    geom::frect  rect = get_choice_rect(i);

    if (i == selection)
    {
      rect = geom::grow(rect, grow);

      canvas.fill_arc(pos, 42.0f, start, end, surf::Color(1.0f, 1.0f, 1.0f, 0.5f));
      canvas.fill_rounded_rect(rect, 5.0f, surf::Color(0.5f, 0.5f, 0.5f, 0.75f));

      canvas.draw_text(*g_app.fonts().vera20, glm::vec2(textpos.x + distance * offset.x,
                                                  textpos.y + distance * offset.y),
                                        choices[i].topic, surf::Color(1.0f, 1.0f, 0.0f), wstdisplay::TextAlign::Center);

      canvas.draw_text(*g_app.fonts().vera20, glm::vec2(400.0f, static_cast<float>(g_app.window().get_size().height()) - 32.0f),
                                            choices[i].text, surf::Color(1.0f, 1.0f, 1.0f), wstdisplay::TextAlign::Center);
      canvas.draw_rounded_rect(rect, 5.0f, surf::Color(1.0f, 1.0f, 0.0f));
    }
    else
    {
      canvas.fill_rounded_rect(rect, 5.0f, surf::Color(0.25f, 0.25f, 0.25f, 0.75f));
      canvas.draw_text(*g_app.fonts().vera20, glm::vec2(textpos.x + distance * offset.x,
                                                      textpos.y + distance * offset.y),
                                        choices[i].topic, surf::Color(0.8f, 0.8f, 0.8f), wstdisplay::TextAlign::Center);
      canvas.draw_rounded_rect(rect, 5.0f, surf::Color(1.0f, 1.0f, 1.0f));
    }

    //canvas.draw_arc(pos + 5.0f * offset, 32.0f,
    //                  start, end,
    //                  surf::Color(1.0f, 1.0f, 1.0f, 1.0f));

  }
  canvas.draw_circle(pos, 42.0f, surf::Color(1.0f, 1.0f, 1.0f, 0.5f));

  canvas.fill_circle(pos + direction * 34.0f, 8.0f, surf::Color(1.0f, 1.0f, 1.0f));
  //canvas.draw_line(pos, pos + direction*32.0f, surf::Color(0.0f, 0.0f, 0.0f));
}

void
Conversation::update(float delta, wstinput::Controller const& controller)
{
  time += delta;

  if (!active)
    return;

  grow = fabsf(sinf(time * 3.0f)) * 4.0f;

  bool clicked = false;
  for (auto const& event : controller.get_events())
  {
    bool const moved = event.type == wstinput::POINTER_EVENT;
    bool const pressed = event.type == wstinput::BUTTON_EVENT && event.button.name == POINTER_BUTTON && event.button.down;
    if (moved || pressed)
    {
      hover = get_choice_at(glm::vec2(controller.get_pointer_state(POINTER_X),
                                      controller.get_pointer_state(POINTER_Y)));
      clicked = clicked || (pressed && hover != -1);
    }
  }

  direction = glm::vec2(controller.get_axis_state(X_AXIS),
                       controller.get_axis_state(Y_AXIS));

  if (clicked)
  {
    selection = hover;
  }
  else if (fabsf(controller.get_axis_state(X_AXIS)) > 0.3f ||
           fabsf(controller.get_axis_state(Y_AXIS)) > 0.3f)
  {
    hover = -1;
    float segment = 360.0f / static_cast<float>(choices.size());
    float angle = glm::degrees(glm::wrapAngle(atan2f(direction.y, direction.x) + glm::half_pi<float>() + glm::radians(segment/2.0f)));

    int new_selection = int(angle / segment);
    new_selection = std::clamp(new_selection, 0, int(choices.size()));

    if (new_selection != selection) {
      selection = new_selection;
      // FIXME: Might be a good idea to do the woople-size per button, not globaly
      grow = 0.0f;
      time = 0;
    }
  }
  else
  {
    selection = hover;
  }

  if ((clicked || controller.button_was_pressed(OK_BUTTON)) && selection != -1)
  {
    active = false;
    hover = -1;
    GameSession::current()->get_pda().add_dialog("Jane",
                                                 choices[selection].topic + " - " +
                                                 choices[selection].text);
    choices.clear();
    GameSession::current()->set_control_state(GameSession::GAME);
    ScriptManager::current()->fire_wakeup_event(ScriptManager::CONVERSATION_CLOSED);
  }
}

int
Conversation::get_selection() const
{
  return selection;
}

void
Conversation::show()
{
  active = true;
}

} // namespace windstille

/* EOF */
