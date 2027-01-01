// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/sound_output.hpp"

#include <algorithm>

#include <logmich/log.hpp>
#include <wstsound/openal_loopback_device.hpp>

namespace windstille {

SoundOutput::SoundOutput(wstsound::OpenALLoopbackDevice& device) :
  m_device(device),
  m_speakers(0),
  m_held(false),
  m_unheard(0.0f),
  m_pending()
{
  SDL_AudioSpec spec = {};
  spec.freq = sample_rate;
  spec.format = AUDIO_S16SYS;
  spec.channels = channels;
  spec.samples = 1024;
  spec.callback = &SoundOutput::feed;
  spec.userdata = this;

  if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
  {
    m_speakers = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
  }

  if (m_speakers == 0)
  {
    log_error("couldn't open the speakers, only recordings have sound: {}", SDL_GetError());
  }
  else
  {
    SDL_PauseAudioDevice(m_speakers, 0);
  }
}

SoundOutput::~SoundOutput()
{
  if (m_speakers != 0)
  {
    SDL_CloseAudioDevice(m_speakers);
  }
  SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void
SoundOutput::mix(std::span<int16_t> samples)
{
  m_device.read(samples.data(), samples.size_bytes());
}

void SDLCALL
SoundOutput::feed(void* userdata, Uint8* stream, int length)
{
  auto& self = *static_cast<SoundOutput*>(userdata);
  std::span<int16_t> samples(reinterpret_cast<int16_t*>(stream), static_cast<size_t>(length) / sizeof(int16_t));

  size_t const count = std::min(samples.size(), self.m_pending.size());
  auto const pending_end = self.m_pending.begin() + static_cast<std::ptrdiff_t>(count);
  std::copy(self.m_pending.begin(), pending_end, samples.begin());
  self.m_pending.erase(self.m_pending.begin(), pending_end);

  auto const rest = samples.subspan(count);
  if (self.m_held)
  {
    std::ranges::fill(rest, int16_t{0});
  }
  else if (!rest.empty())
  {
    self.mix(rest);
  }
}

void
SoundOutput::update(float delta)
{
  if (m_speakers != 0 || m_held)
  {
    return;
  }

  m_unheard += std::min(delta, 1.0f) * static_cast<float>(sample_rate);
  auto const frames = static_cast<size_t>(m_unheard);
  m_unheard -= static_cast<float>(frames);

  std::vector<int16_t> samples(frames * channels);
  mix(samples);
}

void
SoundOutput::hold(bool enabled)
{
  SDL_LockAudioDevice(m_speakers);
  m_held = enabled;
  SDL_UnlockAudioDevice(m_speakers);
}

void
SoundOutput::render(std::span<int16_t> samples, bool audible)
{
  mix(samples);

  if (!audible || m_speakers == 0)
  {
    return;
  }

  SDL_LockAudioDevice(m_speakers);
  if (m_pending.empty())
  {
    m_pending.resize(samples.size() * 2);
  }
  if (m_pending.size() <= samples.size() * 8)
  {
    m_pending.insert(m_pending.end(), samples.begin(), samples.end());
  }
  SDL_UnlockAudioDevice(m_speakers);
}

}

/* EOF */
