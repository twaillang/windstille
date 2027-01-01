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

#ifndef HEADER_WINDSTILLE_APP_SOUND_MANAGER_HPP
#define HEADER_WINDSTILLE_APP_SOUND_MANAGER_HPP

#include <cstdint>
#include <memory>
#include <span>
#include <string>

#include <wstsound/fwd.hpp>

namespace wstsound {
class SoundManager;
} // namespace wstsound

namespace windstille {

class Pathname;
class SoundOutput;

class SoundManager
{
public:
  SoundManager();
  ~SoundManager();

  void play(Pathname const& filename);
  void play(Pathname const& filename, float gain, float pitch);
  void play_footstep(std::string const& surface, bool running);
  void play_pistol();
  void play_jump();
  void play_land();

  void play_music(Pathname const& filename, bool loop = false);
  void stop_music(bool fade = true);
  bool is_playing_music(Pathname const& filename) const;

  void enable_sound(bool enable);
  void enable_music(bool enable);

  void set_master_gain(float volume);
  void set_music_gain(float volume);
  void set_sound_gain(float volume);
  void set_voice_gain(float volume);

  void update(float delta);

  void hold_output(bool enabled);
  void render_output(std::span<int16_t> samples, bool audible);

  wstsound::SoundManager& get_mgr() const { return *m_manager; }

private:
  std::unique_ptr<wstsound::SoundManager> m_manager;
  std::unique_ptr<SoundOutput> m_output;

  wstsound::SoundSourcePtr m_current_music;
  wstsound::SoundSourcePtr m_next_music;
  std::string m_music_filename;
  uint32_t m_rng_state;
  int m_last_step;

private:
  float next_random(float min_value, float max_value);

private:
  SoundManager(SoundManager const&) = delete;
  SoundManager& operator=(SoundManager const&) = delete;
};

} // namespace windstille

#endif

/* EOF */
