// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_APP_RECORDING_HPP
#define HEADER_WINDSTILLE_APP_RECORDING_HPP

#include <memory>

#include <wstdisplay/fwd.hpp>
#include <wstgui/fwd.hpp>

#include "app/video_recorder.hpp"

namespace wstinput {
class InputManagerSDL;
}

namespace windstille {

class InputPlayback;
class InputRecorder;
class SoundManager;

class Recording
{
public:
  Recording(wstdisplay::OpenGLWindow& window, wstinput::InputManagerSDL& input,
            wstgui::ScreenManager& screens, SoundManager& sound);
  ~Recording();

  void start();
  void finish();
  void toggle_video();

private:
  void on_input();
  void on_frame();
  void finish_playback();
  void update_timing();
  void update_title();

private:
  wstdisplay::OpenGLWindow& m_window;
  wstinput::InputManagerSDL& m_input;
  wstgui::ScreenManager& m_screens;
  VideoRecorder m_video;
  std::unique_ptr<InputRecorder> m_recorder;
  std::unique_ptr<InputPlayback> m_playback;
  bool m_quit_after_playback;
  int m_title_seconds;

private:
  Recording(Recording const&) = delete;
  Recording& operator=(Recording const&) = delete;
};

}

#endif

/* EOF */
