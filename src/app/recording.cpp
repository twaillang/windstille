// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/recording.hpp"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>

#include <glm/glm.hpp>

#include <wstdisplay/opengl_window.hpp>
#include <wstgui/screen_manager.hpp>
#include <wstinput/input_manager.hpp>

#include "app/config.hpp"
#include "app/input_demo.hpp"
#include "math/random.hpp"
#include "objects/doll.hpp"
#include "objects/player.hpp"
#include "util/pathname.hpp"

namespace windstille {

namespace {

constexpr unsigned long default_seed = 5489;

std::optional<glm::vec2>
get_player_position()
{
  if (Player::current())
  {
    return Player::current()->get_pos();
  }
  else if (Doll::current())
  {
    return Doll::current()->get_pos();
  }
  else
  {
    return std::nullopt;
  }
}

std::string
shorten_level(std::string const& level)
{
  if (level.empty())
  {
    return level;
  }

  auto const relative = std::filesystem::relative(level, Pathname::get_datadir());
  if (relative.empty() || *relative.begin() == "..")
  {
    return level;
  }
  else
  {
    return relative.generic_string();
  }
}

std::string
find_level(std::string const& level)
{
  Pathname const path(level, Pathname::kDataPath);
  return path.exists() ? path.get_sys_path() : level;
}

}

Recording::Recording(wstdisplay::OpenGLWindow& window, wstinput::InputManagerSDL& input,
                     wstgui::ScreenManager& screens, SoundManager& sound) :
  m_window(window),
  m_input(input),
  m_screens(screens),
  m_video(window, sound),
  m_recorder(),
  m_playback(),
  m_quit_after_playback(false),
  m_title_seconds(-1)
{
  m_screens.sig_input().connect([this]{ on_input(); });
  m_screens.sig_frame().connect([this]{ on_frame(); });
}

Recording::~Recording()
{
}

void
Recording::start()
{
  unsigned long seed = default_seed;

  if (config.is_set("playback-file"))
  {
    m_playback = std::make_unique<InputPlayback>(config.get_string("playback-file"),
                                                 m_input.get_controller_description());
    seed = m_playback->get_seed();
    if (!m_playback->get_level().empty())
    {
      config.set_string("levelfile", find_level(m_playback->get_level()));
    }
    m_screens.set_input_enabled(false);
  }

  if (config.is_set("recorder-file"))
  {
    m_recorder = std::make_unique<InputRecorder>(config.get_string("recorder-file"),
                                                 m_input.get_controller_description(),
                                                 shorten_level(config.get_string("levelfile")), seed);
  }

  if (m_playback || m_recorder)
  {
    rnd.seed(seed);
  }

  if (config.is_set("video-file"))
  {
    m_quit_after_playback = (m_playback != nullptr);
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
  if (m_recorder)
  {
    m_recorder->finish(get_player_position());
    m_recorder.reset();
  }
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
Recording::on_input()
{
  if (m_playback)
  {
    m_playback->play(m_input.get_controller());
  }

  if (m_recorder)
  {
    m_recorder->record(m_input.get_controller());
  }
}

void
Recording::on_frame()
{
  bool const was_active = m_video.active();
  m_video.capture(!m_quit_after_playback);
  update_title();

  if (was_active && !m_video.active())
  {
    update_timing();
    if (m_quit_after_playback)
    {
      m_screens.quit();
    }
  }

  if (m_playback && m_playback->is_finished())
  {
    finish_playback();
  }
}

void
Recording::finish_playback()
{
  std::cerr << "Playback finished after " << m_playback->get_frame() << " frames";
  if (auto const position = get_player_position())
  {
    std::cerr << std::setprecision(9) << ", player at " << position->x << " " << position->y;
    if (auto const& expected = m_playback->get_end_position())
    {
      std::cerr << (*position == *expected ? ", same as recorded" : ", NOT the same as recorded");
    }
  }
  std::cerr << std::endl;

  m_playback->release(m_input.get_controller());
  m_playback.reset();
  m_screens.set_input_enabled(true);

  if (m_quit_after_playback)
  {
    m_screens.quit();
  }
  else
  {
    update_timing();
  }
}

void
Recording::update_timing()
{
  bool const unattended = m_quit_after_playback && m_video.active();
  bool const fixed = m_video.active() || m_recorder || m_playback;

  m_window.set_vsync(!unattended);
  m_screens.set_fixed_frame(fixed ? 1000 / VideoRecorder::fps : 0, !unattended);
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
