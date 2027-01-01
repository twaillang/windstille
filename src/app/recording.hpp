// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_APP_RECORDING_HPP
#define HEADER_WINDSTILLE_APP_RECORDING_HPP

#include <wstdisplay/fwd.hpp>
#include <wstgui/fwd.hpp>

#include "app/video_recorder.hpp"

namespace windstille {

class SoundManager;

class Recording
{
public:
  Recording(wstdisplay::OpenGLWindow& window, wstgui::ScreenManager& screens, SoundManager& sound);
  ~Recording();

  void start();
  void finish();
  void toggle_video();

private:
  void on_frame();
  void update_timing();
  void update_title();

private:
  wstdisplay::OpenGLWindow& m_window;
  wstgui::ScreenManager& m_screens;
  VideoRecorder m_video;
  int m_title_seconds;

private:
  Recording(Recording const&) = delete;
  Recording& operator=(Recording const&) = delete;
};

}

#endif

/* EOF */
