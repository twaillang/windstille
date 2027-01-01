// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_APP_VIDEO_RECORDER_HPP
#define HEADER_WINDSTILLE_APP_VIDEO_RECORDER_HPP

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

#include <wstdisplay/fwd.hpp>

namespace windstille {

class SoundManager;

class VideoRecorder
{
public:
  static constexpr int fps = 50;

public:
  VideoRecorder(wstdisplay::OpenGLWindow& window, SoundManager& sound);
  ~VideoRecorder();

  void start(std::filesystem::path const& filename);
  void stop();
  bool active() const { return m_active; }
  bool failed() const { return m_failed; }
  int64_t get_frames() const { return m_frames; }

  void capture(bool audible);
  void wait();

private:
  class Encoder;

  void finish();
  void poll();
  void notify(std::string const& message);

private:
  wstdisplay::OpenGLWindow& m_window;
  SoundManager& m_sound;
  bool m_active;
  bool m_failed;
  int m_part;
  int64_t m_frames;
  std::filesystem::path m_filename;
  std::unique_ptr<Encoder> m_encoder;
  std::unique_ptr<Encoder> m_finishing;

private:
  VideoRecorder(VideoRecorder const&) = delete;
  VideoRecorder& operator=(VideoRecorder const&) = delete;
};

}

#endif

/* EOF */
