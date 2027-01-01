// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_WINDSTILLE_UTIL_PROCESS_PIPE_HPP
#define HEADER_WINDSTILLE_UTIL_PROCESS_PIPE_HPP

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace windstille {

class ProcessPipe
{
public:
  explicit ProcessPipe(std::vector<std::string> const& args);
  ~ProcessPipe();

  bool write(std::span<uint8_t const> data);
  int finish(std::string& output);

private:
  struct Impl;
  std::unique_ptr<Impl> m_impl;

private:
  ProcessPipe(ProcessPipe const&) = delete;
  ProcessPipe& operator=(ProcessPipe const&) = delete;
};

}

#endif

/* EOF */
