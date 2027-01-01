// SPDX-FileCopyrightText: 2005 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <wstgui/menu_component.hpp>

#include <algorithm>
#include <cmath>

#include <wstinput/controller.hpp>
#include <wstdisplay/canvas.hpp>

#include <wstgui/controller_def.hpp>
#include <wstgui/menu_item.hpp>
#include <wstgui/style.hpp>
#include <wstgui/tab_component.hpp>

namespace wstgui {

MenuComponent::MenuComponent(bool allow_cancel_, Component* parent_) :
  Component(parent_),
  m_items(),
  m_current_item(0),
  m_font(get_style().get_font()),
  m_allow_cancel(allow_cancel_),
  m_scroll_mode(false),
  m_scroll_offset(0),
  m_num_displayable_items(-1),
  m_drag(Drag::NONE)
{
}

MenuComponent::~MenuComponent()
{
}

void
MenuComponent::add_item(std::unique_ptr<MenuItem> item)
{
  m_items.emplace_back(std::move(item));

  if (calc_height() >= m_geometry.height())
  {
    m_scroll_mode   = true;
    m_scroll_offset = 0;
  }
}

void
MenuComponent::draw(wstdisplay::Canvas& canvas)
{
  for(int i = m_scroll_offset; i < m_scroll_offset + visible_items(); ++i)
  {
    m_items[i]->draw(canvas, item_rect(i), is_active() && i == m_current_item);
  }

  if (m_scroll_mode)
  { // we can only display a subset of items and have to scroll
    // draw scrollbar
    float scrollbar_height = (m_geometry.height() - 4.0f) * static_cast<float>(m_num_displayable_items) / static_cast<float>(m_items.size());
    float scrollbar_incr   = (m_geometry.height() - 4.0f) * static_cast<float>(m_scroll_offset) / static_cast<float>(m_items.size());

    canvas.fill_rounded_rect(geom::frect(m_geometry.right() - 24, m_geometry.top() + 2.0f + scrollbar_incr,
                                     m_geometry.right() - 2,  m_geometry.top() + 2.0f + scrollbar_incr + scrollbar_height),
                         5.0f,
                         surf::Color(0.5f, 0.5f, 0.5f, 0.75f));

    canvas.draw_rounded_rect(geom::frect(m_geometry.right() - 24, m_geometry.top() + 2.0f,
                                     m_geometry.right() - 2,  m_geometry.bottom() - 2.0f),
                         5.0f,
                         surf::Color(1.0f, 1.0f, 1.0f, 1.0f));
  }
}

void
MenuComponent::update(float delta, const Controller& controller)
{
  int const previous_item = m_current_item;

  for(size_t i = 0; i < m_items.size(); ++i)
  {
    m_items[i]->update(delta);
  }

  for(auto i = controller.get_events().begin();
      i != controller.get_events().end();
      ++i)
  {
    if (i->type == wstinput::POINTER_EVENT && (i->axis.name == POINTER_X || i->axis.name == POINTER_Y))
    {
      on_pointer_motion(glm::vec2(controller.get_pointer_state(POINTER_X), controller.get_pointer_state(POINTER_Y)));
    }
    else if (i->type == wstinput::BALL_EVENT && i->axis.name == POINTER_WHEEL)
    {
      on_pointer_wheel(glm::vec2(controller.get_pointer_state(POINTER_X), controller.get_pointer_state(POINTER_Y)),
                       i->axis.pos);
    }
    else if (i->type == wstinput::BUTTON_EVENT && i->button.name == POINTER_BUTTON)
    {
      if (i->button.down)
      {
        on_pointer_press(glm::vec2(controller.get_pointer_state(POINTER_X), controller.get_pointer_state(POINTER_Y)));
      }
      else
      {
        m_drag = Drag::NONE;
      }
    }
    else if (i->type == wstinput::BUTTON_EVENT && i->button.down)
    {
      if (i->button.name == OK_BUTTON || i->button.name == ENTER_BUTTON)
      {
        get_style().on_activate();
        m_items[m_current_item]->click();
      }
      else if (i->button.name == CANCEL_BUTTON ||
               i->button.name == ESCAPE_BUTTON ||
               i->button.name == PAUSE_BUTTON ||
               i->button.name == POINTER_BACK_BUTTON)
      {
        if (m_allow_cancel) // FIXME: Could use a signal instead
        {
            // FIXMESOUND: g_app.sound().play(Pathname("sounds/menu_click.wav", Pathname::kDataPath));
          set_active(false);
        }
      }
      else if (i->button.name == MENU_LEFT_BUTTON)
      {
        m_items[m_current_item]->incr();
      }
      else if (i->button.name == MENU_RIGHT_BUTTON)
      {
        m_items[m_current_item]->decr();
      }
      else if (i->button.name == MENU_UP_BUTTON)
      {
        // FIXMESOUND: g_app.sound().play(Pathname("sounds/menu_change.wav", Pathname::kDataPath));

        m_current_item = m_current_item - 1;
        if (m_current_item < 0)
        {
          if (dynamic_cast<TabComponent*>(m_parent))
          {
            m_current_item = 0;
            set_active(false);
          }
          else
          {
            m_current_item = static_cast<int>(m_items.size())-1;
          }
        }

        adjust_scroll_offset();
      }
      else if (i->button.name == MENU_DOWN_BUTTON)
      {
        // FIXMESOUND: g_app.sound().play(Pathname("sounds/menu_change.wav", Pathname::kDataPath));

        if (dynamic_cast<TabComponent*>(m_parent))
        {
          m_current_item = std::clamp(m_current_item + 1, 0, static_cast<int>(m_items.size()-1));
        }
        else
        {
          m_current_item += 1;
          if (m_current_item >= static_cast<int>(m_items.size()))
          {
            m_current_item = 0;
          }

        }

        adjust_scroll_offset();
      }
    }
  }

  if (m_current_item != previous_item)
  {
    get_style().on_select();
  }
}

void
MenuComponent::set_font(wstdisplay::Font const* font_)
{
  m_font = font_;
}

wstdisplay::Font const*
MenuComponent::get_font()
{
  return m_font;
}

geom::fsize
MenuComponent::get_prefered_size() const
{
  /*
    float width = 0;
    for(Items::iterator i = items.begin(); i != items.end(); ++i)
    {
    width = std::max(get_width())
    }  */
  return geom::fsize(m_geometry.width(),
                     item_height() * static_cast<float>(std::min(10, int(m_items.size()))) + 12.0f);
}

float
MenuComponent::calc_height()
{
  return static_cast<float>(m_items.size()) * item_height();
}

float
MenuComponent::item_height() const
{
  float spacing = 10.0f;
  return static_cast<float>(m_font->get_height()) + spacing * 2.0f;
}

void
MenuComponent::adjust_scroll_offset()
{
  if (m_scroll_mode)
  {
    if (m_current_item - m_scroll_offset >= m_num_displayable_items)
    { // scrolling down
      m_scroll_offset = m_current_item - (m_num_displayable_items - 1);
    }
    else if (m_current_item < m_scroll_offset)
    { // scrolling up
      m_scroll_offset = m_current_item;
    }
  }
}

int
MenuComponent::visible_items() const
{
  return m_scroll_mode ? m_num_displayable_items : static_cast<int>(m_items.size());
}

geom::frect
MenuComponent::item_rect(int item) const
{
  float const top = m_geometry.top() + static_cast<float>(item - m_scroll_offset) * item_height();
  return geom::frect(m_geometry.left(), top + 2.0f,
                     m_geometry.right() - (m_scroll_mode ? 32.0f : 0.0f), top + item_height() - 2.0f);
}

int
MenuComponent::item_at(glm::vec2 const& pos) const
{
  for (int i = m_scroll_offset; i < m_scroll_offset + visible_items(); ++i)
  {
    if (geom::contains(geom::grow(item_rect(i), 0.0f, 2.0f), geom::fpoint(pos)))
    {
      return i;
    }
  }
  return -1;
}

void
MenuComponent::select_item_at(glm::vec2 const& pos)
{
  int const item = item_at(pos);
  if (item != -1)
  {
    m_current_item = item;
  }
}

void
MenuComponent::scroll_to(int offset)
{
  if (m_scroll_mode)
  {
    m_scroll_offset = std::clamp(offset, 0, static_cast<int>(m_items.size()) - m_num_displayable_items);
    m_current_item = std::clamp(m_current_item, m_scroll_offset, m_scroll_offset + m_num_displayable_items - 1);
  }
}

void
MenuComponent::scroll_to_pointer(float y)
{
  float const position = (y - m_geometry.top() - 2.0f) / (m_geometry.height() - 4.0f);
  scroll_to(static_cast<int>(std::round(position * static_cast<float>(m_items.size())
                                        - static_cast<float>(m_num_displayable_items) / 2.0f)));
}

void
MenuComponent::on_pointer_motion(glm::vec2 const& pos)
{
  switch (m_drag)
  {
    case Drag::NONE:
      select_item_at(pos);
      break;

    case Drag::ITEM:
      m_items[m_current_item]->pointer_drag(item_rect(m_current_item), pos.x);
      break;

    case Drag::SCROLLBAR:
      scroll_to_pointer(pos.y);
      break;
  }
}

void
MenuComponent::on_pointer_press(glm::vec2 const& pos)
{
  int const item = item_at(pos);
  if (item != -1)
  {
    m_current_item = item;
    get_style().on_activate();
    if (m_items[item]->pointer_press(item_rect(item), pos.x))
    {
      m_drag = Drag::ITEM;
    }
  }
  else if (m_scroll_mode && geom::contains(m_geometry, geom::fpoint(pos)))
  {
    m_drag = Drag::SCROLLBAR;
    scroll_to_pointer(pos.y);
  }
}

void
MenuComponent::on_pointer_wheel(glm::vec2 const& pos, float movement)
{
  if (m_drag == Drag::NONE)
  {
    scroll_to(m_scroll_offset - static_cast<int>(movement));
    if (m_scroll_mode)
    {
      select_item_at(pos);
    }
  }
}

void
MenuComponent::set_geometry(const geom::frect& rect)
{
  m_num_displayable_items = static_cast<int>(rect.height() / item_height());

  if (m_num_displayable_items < int(m_items.size()))
  {
    m_scroll_mode   = true;
    m_scroll_offset = 0;
  }
  else
  {
    m_scroll_mode   = false;
    m_scroll_offset = 0;
  }

  Component::set_geometry(rect);
}

} // namespace wstgui

/* EOF */
