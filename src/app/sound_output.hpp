// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_APP_SOUND_OUTPUT_HPP
#define HEADER_WINDSTILLE_APP_SOUND_OUTPUT_HPP

#include <cstdint>
#include <span>
#include <vector>

#include <SDL.h>

namespace wstsound {
class OpenALLoopbackDevice;
}

namespace windstille {

class SoundOutput
{
public:
  static constexpr int sample_rate = 48000;
  static constexpr int channels = 2;

public:
  explicit SoundOutput(wstsound::OpenALLoopbackDevice& device);
  ~SoundOutput();

  void update(float delta);
  void hold(bool enabled);
  void render(std::span<int16_t> samples, bool audible);

private:
  static void SDLCALL feed(void* userdata, Uint8* stream, int length);
  void mix(std::span<int16_t> samples);

private:
  wstsound::OpenALLoopbackDevice& m_device;
  SDL_AudioDeviceID m_speakers;
  bool m_held;
  float m_unheard;
  std::vector<int16_t> m_pending;

private:
  SoundOutput(SoundOutput const&) = delete;
  SoundOutput& operator=(SoundOutput const&) = delete;
};

}

#endif

/* EOF */
