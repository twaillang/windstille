// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/recording.hpp"

#include <filesystem>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include <wstdisplay/opengl_window.hpp>
#include <wstgui/screen_manager.hpp>

#include "app/config.hpp"
#include "util/pathname.hpp"

namespace windstille {

Recording::Recording(wstdisplay::OpenGLWindow& window, wstgui::ScreenManager& screens, SoundManager& sound) :
  m_window(window),
  m_screens(screens),
  m_video(window, sound),
  m_title_seconds(-1)
{
  m_screens.sig_frame().connect([this]{ on_frame(); });
}

Recording::~Recording()
{
}

void
Recording::start()
{
  if (config.is_set("video-file"))
  {
    m_video.start(config.get_string("video-file"));
    if (m_video.failed())
    {
      throw std::runtime_error("--record-video did not record a video");
    }
  }

  update_timing();
}

void
Recording::finish()
{
  m_video.stop();
  m_video.wait();

  if (config.is_set("video-file") && m_video.failed())
  {
    throw std::runtime_error("--record-video did not record a complete video");
  }
}

void
Recording::toggle_video()
{
  if (m_video.active())
  {
    m_video.stop();
  }
  else
  {
    std::filesystem::create_directories(Pathname("videos", Pathname::kUserPath).get_sys_path());

    int count = 0;
    Pathname filename;
    do
    {
      std::ostringstream name;
      name << "videos/windstille" << std::setfill('0') << std::setw(4) << count << ".mp4";
      filename = Pathname(name.str(), Pathname::kUserPath);
      count += 1;
    }
    while (filename.exists());

    m_video.start(filename.get_sys_path());
  }
  update_timing();
}

void
Recording::on_frame()
{
  bool const was_active = m_video.active();
  m_video.capture(true);
  update_title();

  if (was_active && !m_video.active())
  {
    update_timing();
  }
}

void
Recording::update_timing()
{
  m_screens.set_fixed_frame(m_video.active() ? 1000 / VideoRecorder::fps : 0);
}

void
Recording::update_title()
{
  int const seconds = m_video.active() ? static_cast<int>(m_video.get_frames() / VideoRecorder::fps) : -1;
  if (seconds != m_title_seconds)
  {
    m_title_seconds = seconds;

    std::ostringstream title;
    title << "Windstille";
    if (seconds >= 0)
    {
      title << " - recording " << seconds / 60 << ":" << std::setfill('0') << std::setw(2) << seconds % 60;
    }
    m_window.set_title(title.str());
  }
}

}

/* EOF */
