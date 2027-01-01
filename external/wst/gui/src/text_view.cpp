// SPDX-FileCopyrightText: 2005 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <wstgui/text_view.hpp>

#include <wstinput/controller.hpp>

#include <wstgui/controller_def.hpp>
#include <wstgui/slider.hpp>

namespace wstgui {

TextView::TextView(Component* component) :
  Component(component),
  text_area(m_parent->get_style().get_font(), geom::frect(), false),
  m_dragging(false)
{
}

TextView::~TextView()
{
}

void
TextView::draw(wstdisplay::Canvas& canvas)
{
  text_area.draw(canvas);
}

void
TextView::update(float delta, const Controller& controller)
{
  text_area.update(delta);

  text_area.set_scroll_offset(text_area.get_scroll_offset() + 500.0f * controller.get_axis_state(Y2_AXIS) * delta);

  for(auto i = controller.get_events().begin(); i != controller.get_events().end(); ++i)
  {
    if (i->type == wstinput::POINTER_EVENT && i->axis.name == POINTER_Y)
    {
      if (m_dragging)
      {
        scroll_to_pointer(i->axis.pos);
      }
    }
    else if (i->type == wstinput::BALL_EVENT && i->axis.name == POINTER_WHEEL)
    {
      text_area.set_scroll_offset(text_area.get_scroll_offset() - 48.0f * i->axis.pos);
    }
    else if (i->type == wstinput::BUTTON_EVENT && i->button.name == POINTER_BUTTON)
    {
      glm::vec2 const pos(controller.get_pointer_state(POINTER_X), controller.get_pointer_state(POINTER_Y));
      if (!i->button.down)
      {
        m_dragging = false;
      }
      else if (text_area.get_max_scroll_offset() > 0.0f &&
               pos.x >= text_area.get_rect().right() &&
               geom::contains(m_geometry, geom::fpoint(pos)))
      {
        m_dragging = true;
        scroll_to_pointer(pos.y);
      }
      else
      {
        set_active(false);
      }
    }
    else if (i->type == wstinput::BUTTON_EVENT && i->button.down)
    {
      if (i->button.name == OK_BUTTON || i->button.name == ENTER_BUTTON)
      {
        set_active(false);
      }
      else if (i->button.name == CANCEL_BUTTON || i->button.name == ESCAPE_BUTTON ||
               i->button.name == POINTER_BACK_BUTTON)
      {
        set_active(false);
      }
    }
  }
}

void
TextView::scroll_to_pointer(float y)
{
  geom::frect const rect = text_area.get_rect();
  float const height = text_area.get_max_scroll_offset() + rect.height();
  text_area.set_scroll_offset((y - rect.top()) / rect.height() * height - rect.height() / 2.0f);
}

void
TextView::set_geometry(const geom::frect& rect_)
{
  Component::set_geometry(rect_);
  text_area.set_rect(geom::grow(rect_, -16.0f, -4.0f));
}

void
TextView::set_text(const std::string& text)
{
  text_area.set_text(text);
}

void
TextView::set_font(wstdisplay::Font const* font)
{
  text_area.set_font(font);
}

} // namespace wstgui

/* EOF */

