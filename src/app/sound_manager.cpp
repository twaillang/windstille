/*
**  Windstille - A Sci-Fi Action-Adventure Game
**  Copyright (C) 2018 Ingo Ruhnke <grumbel@gmail.com>
**
**  This program is free software: you can redistribute it and/or modify
**  it under the terms of the GNU General Public License as published by
**  the Free Software Foundation, either version 3 of the License, or
**  (at your option) any later version.
**
**  This program is distributed in the hope that it will be useful,
**  but WITHOUT ANY WARRANTY; without even the implied warranty of
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**  GNU General Public License for more details.
**
**  You should have received a copy of the GNU General Public License
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <algorithm>
#include <iostream>
#include "app/sound_manager.hpp"

#include <wstsound/openal_system.hpp>
#include <wstsound/sound_manager.hpp>
#include <wstsound/sound_source.hpp>

#include "app/sound_output.hpp"
#include "util/pathname.hpp"

namespace windstille {

SoundManager::SoundManager() :
  m_manager(),
  m_output(),
  m_current_music(),
  m_next_music(),
  m_music_filename(),
  m_rng_state(0x9e3779b9u),
  m_last_step(-1)
{
#if defined(WSTSOUND_WITH_LOOPBACK) && !defined(ANDROID) && !defined(__ANDROID__) && !defined(WINDSTILLE_R36S)
  try
  {
    auto openal = std::make_unique<wstsound::OpenALSystem>();
    auto& device = openal->open_loopback_device(SoundOutput::sample_rate, SoundOutput::channels);
    m_manager = std::make_unique<wstsound::SoundManager>(std::move(openal));
    m_output = std::make_unique<SoundOutput>(device);
  }
  catch (std::exception const& err)
  {
    std::cerr << "Recordings will have no sound: " << err.what() << std::endl;
    m_manager.reset();
  }
#endif

  if (!m_manager)
  {
    m_manager = std::make_unique<wstsound::SoundManager>();
  }
}

SoundManager::~SoundManager()
{
}

void
SoundManager::play(Pathname const& filename)
{
  auto source = m_manager->sound().play(filename.get_sys_path());
  m_manager->manage(std::move(source));
}

void
SoundManager::play(Pathname const& filename, float gain, float pitch)
{
  auto source = m_manager->sound().prepare(filename.get_sys_path());
  source->set_gain(std::clamp(gain, 0.0f, 1.0f));
  source->set_pitch(std::clamp(pitch, 0.5f, 2.0f));
  source->play();
  m_manager->manage(std::move(source));
}

float
SoundManager::next_random(float min_value, float max_value)
{
  uint32_t x = m_rng_state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  m_rng_state = x;
  float const t = static_cast<float>(x & 0x00ffffffu) / static_cast<float>(0x01000000u);
  return min_value + (max_value - min_value) * t;
}

void
SoundManager::play_footstep(std::string const& surface, bool running)
{
  int step = static_cast<int>(next_random(0.0f, 4.0f));
  if (step >= 4)
  {
    step = 3;
  }
  if (step == m_last_step)
  {
    step = (step + 1) % 4;
  }
  m_last_step = step;

  std::string prefix = "sounds/step_boot_";
  if (surface == "dirt")
  {
    prefix = "sounds/step_dirt_";
  }
  else if (surface == "stone")
  {
    prefix = "sounds/step_stone_";
  }

  float const gain = running ? next_random(0.90f, 1.00f) : next_random(0.76f, 0.90f);
  float const pitch = running ? next_random(0.97f, 1.09f) : next_random(0.92f, 1.06f);
  play(Pathname(prefix + std::to_string(step + 1) + ".wav"), gain, pitch);
}

void
SoundManager::play_pistol()
{
  play(Pathname("sounds/pistol.wav"), 0.95f, next_random(0.96f, 1.04f));
}

void
SoundManager::play_jump()
{
  play(Pathname("sounds/jump.wav"), 0.95f, next_random(0.95f, 1.05f));
}

void
SoundManager::play_land()
{
  play(Pathname("sounds/land.wav"), 0.95f, next_random(0.94f, 1.06f));
}

void
SoundManager::play_music(Pathname const& filename, bool loop)
{
  m_music_filename.clear();

  // Music is often Ogg; R36S builds may omit libvorbis. Never let a failed
  // load abort the process (exception unwind can still be fragile mid-frame).
  try {
    m_current_music = m_manager->music().prepare(filename.get_sys_path());
    m_current_music->set_looping(loop);
    m_current_music->play();
    m_music_filename = filename.get_sys_path();
  } catch (std::exception const& err) {
    std::cerr << "play_music: " << filename << ": " << err.what() << std::endl;
  } catch (...) {
    std::cerr << "play_music: " << filename << ": unknown error (ignored)\n";
  }
}

void
SoundManager::stop_music(bool fade)
{
  m_music_filename.clear();

  if (!m_current_music)
  {
    return;
  }
  else if (fade)
  {
    m_current_music->set_fading(wstsound::FadeDirection::Out, 1.0f);
  }
  else
  {
    m_current_music.reset();
  }
}

bool
SoundManager::is_playing_music(Pathname const& filename) const
{
  return m_music_filename == filename.get_sys_path();
}

void
SoundManager::set_master_gain(float volume)
{
  m_manager->set_gain(volume);
}

void
SoundManager::set_music_gain(float volume)
{
  m_manager->music().set_gain(volume);
}

void
SoundManager::set_sound_gain(float volume)
{
  m_manager->sound().set_gain(volume);
}

void
SoundManager::set_voice_gain(float volume)
{
   m_manager->voice().set_gain(volume);
}

void
SoundManager::enable_sound(bool enable)
{
}

void
SoundManager::enable_music(bool enable)
{
}

void
SoundManager::update(float delta)
{
  m_manager->update(delta);

  if (m_output)
  {
    m_output->update(delta);
  }
}

void
SoundManager::hold_output(bool enabled)
{
  if (m_output)
  {
    m_output->hold(enabled);
  }
}

void
SoundManager::render_output(std::span<int16_t> samples, bool audible)
{
  if (m_output)
  {
    m_output->render(samples, audible);
  }
  else
  {
    std::ranges::fill(samples, int16_t{0});
  }
}

} // namespace windstille

/* EOF */
