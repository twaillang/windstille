// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/input_demo.hpp"

#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

#include <wstinput/controller.hpp>

namespace windstille {

InputRecorder::InputRecorder(std::filesystem::path const& filename,
                             wstinput::ControllerDescription const& description,
                             std::string const& level, unsigned long seed) :
  m_out(filename),
  m_description(description),
  m_frame(0)
{
  if (!m_out)
  {
    throw std::runtime_error("couldn't write input recording " + filename.string());
  }
  else
  {
    m_out << std::setprecision(std::numeric_limits<float>::max_digits10);
    m_out << "windstille-demo 1\n";
    if (!level.empty())
    {
      m_out << "level " << level << "\n";
    }
    m_out << "seed " << seed << std::endl;
  }
}

void
InputRecorder::record(wstinput::Controller const& controller)
{
  for (auto const& event : controller.get_events())
  {
    switch (event.type)
    {
      case wstinput::BUTTON_EVENT:
        m_out << m_frame << " " << m_description.get_definition(event.button.name).name
              << " " << (event.button.down ? 1 : 0) << std::endl;
        break;

      case wstinput::AXIS_EVENT:
      case wstinput::BALL_EVENT:
      case wstinput::POINTER_EVENT:
        m_out << m_frame << " " << m_description.get_definition(event.axis.name).name
              << " " << event.axis.pos << std::endl;
        break;

      default:
        break;
    }
  }
  m_frame += 1;
}

void
InputRecorder::finish(std::optional<glm::vec2> const& position)
{
  m_out << m_frame << " end";
  if (position)
  {
    m_out << " " << position->x << " " << position->y;
  }
  m_out << std::endl;
}

InputPlayback::InputPlayback(std::filesystem::path const& filename,
                             wstinput::ControllerDescription const& description) :
  m_description(description),
  m_level(),
  m_seed(5489),
  m_events(),
  m_next_event(0),
  m_frame(0),
  m_end(0),
  m_end_position()
{
  std::ifstream in(filename);
  std::string line;
  if (!std::getline(in, line) || !line.starts_with("windstille-demo 1"))
  {
    throw std::runtime_error(filename.string() + " is not a Windstille input recording");
  }

  for (int number = 2; std::getline(in, line); ++number)
  {
    try
    {
      parse_line(line);
    }
    catch (std::exception const& err)
    {
      throw std::runtime_error(filename.string() + ":" + std::to_string(number) + ": " + err.what());
    }
  }
}

void
InputPlayback::parse_line(std::string const& line)
{
  std::istringstream in(line);
  std::string word;
  if (!(in >> word))
  {
    return;
  }
  else if (word == "level")
  {
    std::getline(in >> std::ws, m_level);
    if (m_level.ends_with('\r'))
    {
      m_level.pop_back();
    }
  }
  else if (word == "seed")
  {
    in >> m_seed;
  }
  else
  {
    int const frame = std::stoi(word);
    if (frame < m_end)
    {
      throw std::runtime_error("frames must not go backwards");
    }
    m_end = frame;

    in >> word;
    if (word == "end")
    {
      glm::vec2 position;
      if (in >> position.x >> position.y)
      {
        m_end_position = position;
      }
    }
    else
    {
      Event event{frame, m_description.get_definition(word), 0.0f};
      if (!(in >> event.value))
      {
        throw std::runtime_error("value missing for " + word);
      }
      m_events.push_back(event);
    }
  }
}

void
InputPlayback::send(wstinput::Controller& controller, Event const& event)
{
  switch (event.definition.type)
  {
    case wstinput::BUTTON_EVENT:
      controller.add_button_event(event.definition.id, event.value != 0.0f);
      break;

    case wstinput::AXIS_EVENT:
      controller.add_axis_event(event.definition.id, event.value);
      break;

    case wstinput::BALL_EVENT:
      controller.add_ball_event(event.definition.id, event.value);
      break;

    case wstinput::POINTER_EVENT:
      controller.add_pointer_event(event.definition.id, event.value);
      break;

    default:
      break;
  }
}

void
InputPlayback::play(wstinput::Controller& controller)
{
  controller.clear();
  while (m_next_event < m_events.size() && m_events[m_next_event].frame == m_frame)
  {
    send(controller, m_events[m_next_event]);
    m_next_event += 1;
  }
  m_frame += 1;
}

void
InputPlayback::release(wstinput::Controller& controller) const
{
  for (auto const& event : m_events)
  {
    send(controller, Event{event.frame, event.definition, 0.0f});
  }
}

}

/* EOF */
