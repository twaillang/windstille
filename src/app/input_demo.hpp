// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_APP_INPUT_DEMO_HPP
#define HEADER_WINDSTILLE_APP_INPUT_DEMO_HPP

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include <wstinput/controller_description.hpp>

namespace wstinput {
class Controller;
}

namespace windstille {

class InputRecorder
{
public:
  InputRecorder(std::filesystem::path const& filename,
                wstinput::ControllerDescription const& description,
                std::string const& level, unsigned long seed);

  void record(wstinput::Controller const& controller);
  void finish(std::optional<glm::vec2> const& position);

private:
  std::ofstream m_out;
  wstinput::ControllerDescription const& m_description;
  int m_frame;

private:
  InputRecorder(InputRecorder const&) = delete;
  InputRecorder& operator=(InputRecorder const&) = delete;
};

class InputPlayback
{
public:
  InputPlayback(std::filesystem::path const& filename,
                wstinput::ControllerDescription const& description);

  void play(wstinput::Controller& controller);
  void release(wstinput::Controller& controller) const;

  bool is_finished() const { return m_frame >= m_end; }
  int get_frame() const { return m_frame; }
  std::string const& get_level() const { return m_level; }
  unsigned long get_seed() const { return m_seed; }
  std::optional<glm::vec2> const& get_end_position() const { return m_end_position; }

private:
  struct Event
  {
    int frame;
    wstinput::InputEventDefinition definition;
    float value;
  };

  void parse_line(std::string const& line);
  static void send(wstinput::Controller& controller, Event const& event);

private:
  wstinput::ControllerDescription const& m_description;
  std::string m_level;
  unsigned long m_seed;
  std::vector<Event> m_events;
  size_t m_next_event;
  int m_frame;
  int m_end;
  std::optional<glm::vec2> m_end_position;

private:
  InputPlayback(InputPlayback const&) = delete;
  InputPlayback& operator=(InputPlayback const&) = delete;
};

}

#endif

/* EOF */
