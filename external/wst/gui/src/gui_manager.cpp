// SPDX-FileCopyrightText: 2005 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <wstgui/gui_manager.hpp>

#include <logmich/log.hpp>

#include <wstgui/root_component.hpp>

namespace wstgui {

GUIManager::GUIManager(Style& style) :
  m_root(new RootComponent(style)),
  m_style(style)
{
}

GUIManager::~GUIManager()
{
}

void
GUIManager::draw(wstdisplay::Canvas& canvas)
{
  m_root->draw(canvas);
}

void
GUIManager::update(float delta, const Controller& controller)
{
  m_root->update(delta, controller);

  if (!m_root->is_active()) {
    finish();
  }
}

RootComponent*
GUIManager::get_root() const
{
  return m_root.get();
}

} // namespace wstgui

/* EOF */
