// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "util/process_pipe.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  define WIN32_LEAN_AND_MEAN
#  define NOGDI
#  include <windows.h>
#else
#  include <cerrno>
#  include <csignal>
#  include <cstring>
#  include <fcntl.h>
#  include <pthread.h>
#  include <sys/wait.h>
#  include <unistd.h>
#endif

namespace windstille {

#ifdef _WIN32

namespace {

std::wstring
widen(std::string const& text)
{
  int const length = static_cast<int>(text.size());
  int const size = MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0);
  std::wstring result(static_cast<size_t>(size), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.data(), length, result.data(), size);
  return result;
}

std::wstring
quote(std::wstring const& arg)
{
  std::wstring result = L"\"";
  size_t backslashes = 0;
  for (wchar_t const c : arg)
  {
    if (c == L'\\')
    {
      backslashes += 1;
    }
    else
    {
      if (c == L'"')
      {
        result.append(backslashes + 1, L'\\');
      }
      backslashes = 0;
    }
    result += c;
  }
  result.append(backslashes, L'\\');
  return result + L"\"";
}

void
close_handle(HANDLE& handle)
{
  if (handle != nullptr)
  {
    CloseHandle(handle);
    handle = nullptr;
  }
}

}

struct ProcessPipe::Impl
{
  HANDLE input = nullptr;
  HANDLE output = nullptr;
  HANDLE process = nullptr;

  ~Impl()
  {
    close_handle(input);
    close_handle(output);
    close_handle(process);
  }
};

ProcessPipe::ProcessPipe(std::vector<std::string> const& args) :
  m_impl(std::make_unique<Impl>())
{
  std::wstring command;
  for (auto const& arg : args)
  {
    if (!command.empty())
    {
      command += L' ';
    }
    command += quote(widen(arg));
  }

  SECURITY_ATTRIBUTES inherit = {};
  inherit.nLength = sizeof(inherit);
  inherit.bInheritHandle = TRUE;

  HANDLE child_input = nullptr;
  HANDLE child_output = nullptr;
  bool const connected =
    CreatePipe(&child_input, &m_impl->input, &inherit, 1 << 20) &&
    SetHandleInformation(m_impl->input, HANDLE_FLAG_INHERIT, 0) &&
    CreatePipe(&m_impl->output, &child_output, &inherit, 0) &&
    SetHandleInformation(m_impl->output, HANDLE_FLAG_INHERIT, 0);

  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = child_input;
  startup.hStdOutput = child_output;
  startup.hStdError = child_output;

  PROCESS_INFORMATION info = {};
  bool const started = connected &&
    CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE,
                   CREATE_NO_WINDOW, nullptr, nullptr, &startup, &info);
  DWORD const error = GetLastError();

  close_handle(child_input);
  close_handle(child_output);

  if (!started)
  {
    throw std::runtime_error("couldn't start '" + args.front() + "', error " + std::to_string(error));
  }
  else
  {
    CloseHandle(info.hThread);
    m_impl->process = info.hProcess;
  }
}

bool
ProcessPipe::write(std::span<uint8_t const> data)
{
  while (!data.empty())
  {
    DWORD written = 0;
    DWORD const size = static_cast<DWORD>(std::min<size_t>(data.size(), 1 << 20));
    if (!WriteFile(m_impl->input, data.data(), size, &written, nullptr))
    {
      return false;
    }
    data = data.subspan(written);
  }
  return true;
}

int
ProcessPipe::finish(std::string& output)
{
  close_handle(m_impl->input);

  std::array<char, 4096> buffer;
  DWORD length = 0;
  while (ReadFile(m_impl->output, buffer.data(), static_cast<DWORD>(buffer.size()), &length, nullptr) && length > 0)
  {
    output.append(buffer.data(), length);
  }

  DWORD code = 1;
  WaitForSingleObject(m_impl->process, INFINITE);
  GetExitCodeProcess(m_impl->process, &code);
  return static_cast<int>(code);
}

#else

namespace {

void
close_fd(int& fd)
{
  if (fd >= 0)
  {
    close(fd);
    fd = -1;
  }
}

void
make_pipe(int (&fds)[2])
{
  if (pipe(fds) != 0)
  {
    throw std::runtime_error(std::string("couldn't create pipe: ") + strerror(errno));
  }
  else
  {
    fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    fcntl(fds[1], F_SETFD, FD_CLOEXEC);
  }
}

}

struct ProcessPipe::Impl
{
  int input[2] = {-1, -1};
  int output[2] = {-1, -1};
  int status[2] = {-1, -1};
  pid_t process = -1;

  ~Impl()
  {
    for (int* fds : {input, output, status})
    {
      close_fd(fds[0]);
      close_fd(fds[1]);
    }
    if (process > 0)
    {
      waitpid(process, nullptr, 0);
    }
  }
};

ProcessPipe::ProcessPipe(std::vector<std::string> const& args) :
  m_impl(std::make_unique<Impl>())
{
  std::vector<char*> argv;
  for (auto const& arg : args)
  {
    argv.push_back(const_cast<char*>(arg.c_str()));
  }
  argv.push_back(nullptr);

  make_pipe(m_impl->input);
  make_pipe(m_impl->output);
  make_pipe(m_impl->status);

  m_impl->process = fork();
  if (m_impl->process == 0)
  {
    dup2(m_impl->input[0], STDIN_FILENO);
    dup2(m_impl->output[1], STDOUT_FILENO);
    dup2(m_impl->output[1], STDERR_FILENO);
    execvp(argv[0], argv.data());
    int const error = errno;
    [[maybe_unused]] ssize_t const ignored = ::write(m_impl->status[1], &error, sizeof(error));
    _exit(127);
  }

  int error = (m_impl->process < 0) ? errno : 0;
  close_fd(m_impl->input[0]);
  close_fd(m_impl->output[1]);
  close_fd(m_impl->status[1]);

  if (error != 0 || read(m_impl->status[0], &error, sizeof(error)) > 0)
  {
    throw std::runtime_error("couldn't start '" + args.front() + "': " + strerror(error));
  }
}

bool
ProcessPipe::write(std::span<uint8_t const> data)
{
  sigset_t signals;
  sigemptyset(&signals);
  sigaddset(&signals, SIGPIPE);
  pthread_sigmask(SIG_BLOCK, &signals, nullptr);

  while (!data.empty())
  {
    ssize_t const written = ::write(m_impl->input[1], data.data(), data.size());
    if (written >= 0)
    {
      data = data.subspan(static_cast<size_t>(written));
    }
    else if (errno != EINTR)
    {
      return false;
    }
  }
  return true;
}

int
ProcessPipe::finish(std::string& output)
{
  close_fd(m_impl->input[1]);

  std::array<char, 4096> buffer;
  ssize_t length = 0;
  while ((length = read(m_impl->output[0], buffer.data(), buffer.size())) > 0 ||
         (length < 0 && errno == EINTR))
  {
    output.append(buffer.data(), static_cast<size_t>(std::max<ssize_t>(length, 0)));
  }

  int status = 0;
  waitpid(m_impl->process, &status, 0);
  m_impl->process = -1;
  return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

#endif

ProcessPipe::~ProcessPipe()
{
}

}

/* EOF */
