// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/video_recorder.hpp"

#include <algorithm>
#include <atomic>
#include <bit>
#include <condition_variable>
#include <deque>
#include <initializer_list>
#include <iostream>
#include <mutex>
#include <span>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include <SDL.h>

#include <surf/software_surface.hpp>
#include <wstdisplay/opengl_window.hpp>

#include "app/console.hpp"
#include "app/sound_manager.hpp"
#include "app/sound_output.hpp"
#include "util/process_pipe.hpp"

namespace windstille {

namespace {

constexpr int samples_per_frame = SoundOutput::sample_rate / VideoRecorder::fps;
constexpr int frame_ms = 1000 / VideoRecorder::fps;
constexpr size_t max_queued = 8;

std::string
to_utf8(std::filesystem::path const& path)
{
  auto const text = path.u8string();
  return std::string(text.begin(), text.end());
}

std::string
find_ffmpeg()
{
#ifdef _WIN32
  std::string const name = "ffmpeg.exe";
#else
  std::string const name = "ffmpeg";
#endif

  if (char* const base = SDL_GetBasePath())
  {
    std::string const path = base + name;
    SDL_free(base);

    std::u8string const utf8(path.begin(), path.end());
    std::error_code error;
    if (std::filesystem::is_regular_file(std::filesystem::path(utf8), error))
    {
      return path;
    }
  }
  return name;
}

using Bytes = std::vector<uint8_t>;

void
append(Bytes& out, std::span<uint8_t const> data)
{
  out.insert(out.end(), data.begin(), data.end());
}

void
append_number(Bytes& out, uint64_t value, int bytes)
{
  for (int i = bytes - 1; i >= 0; --i)
  {
    out.push_back(static_cast<uint8_t>(value >> (8 * i)));
  }
}

void
append_header(Bytes& out, uint32_t id, uint64_t size)
{
  append_number(out, id, (static_cast<int>(std::bit_width(id)) + 7) / 8);
  append_number(out, size | (uint64_t{1} << 56), 8);
}

Bytes
element(uint32_t id, std::span<uint8_t const> data)
{
  Bytes out;
  append_header(out, id, data.size());
  append(out, data);
  return out;
}

Bytes
number(uint32_t id, uint64_t value)
{
  Bytes data;
  append_number(data, value, 8);
  return element(id, data);
}

Bytes
text(uint32_t id, std::string_view value)
{
  return element(id, Bytes(value.begin(), value.end()));
}

Bytes
group(uint32_t id, std::initializer_list<Bytes> children)
{
  Bytes data;
  for (auto const& child : children)
  {
    append(data, child);
  }
  return element(id, data);
}

Bytes
matroska_header(geom::isize const& size)
{
  constexpr uint64_t unknown_size = (uint64_t{1} << 56) - 1;

  Bytes out = group(0x1A45DFA3, {
      text(0x4282, "matroska"),
      number(0x4287, 4),
      number(0x4285, 2)});
  append_header(out, 0x18538067, unknown_size);
  append(out, group(0x1549A966, {
        number(0x2AD7B1, 1000000),
        text(0x4D80, "Windstille"),
        text(0x5741, "Windstille")}));
  append(out, group(0x1654AE6B, {
        group(0xAE, {
            number(0xD7, 1),
            number(0x73C5, 1),
            number(0x83, 1),
            number(0x23E383, static_cast<uint64_t>(frame_ms) * 1000000),
            text(0x86, "V_UNCOMPRESSED"),
            group(0xE0, {
                number(0xB0, static_cast<uint64_t>(size.width())),
                number(0xBA, static_cast<uint64_t>(size.height())),
                text(0x2EB524, "RGBA")})}),
        group(0xAE, {
            number(0xD7, 2),
            number(0x73C5, 2),
            number(0x83, 2),
            text(0x86, "A_PCM/INT/LIT"),
            group(0xE1, {
                number(0xB5, std::bit_cast<uint64_t>(static_cast<double>(SoundOutput::sample_rate))),
                number(0x9F, SoundOutput::channels),
                number(0x6264, 16)})})}));
  return out;
}

void
append_block_header(Bytes& out, int track, size_t size)
{
  append_header(out, 0xA3, size + 4);
  out.push_back(static_cast<uint8_t>(0x80 | track));
  append_number(out, 0, 2);
  out.push_back(0x80);
}

struct Frame
{
  surf::SoftwareSurface picture = {};
  std::vector<int16_t> sound = {};
};

}

class VideoRecorder::Encoder
{
public:
  Encoder(std::filesystem::path const& filename, geom::isize const& size) :
    m_filename(filename),
    m_size(size),
    m_process(arguments(filename)),
    m_mutex(),
    m_wake(),
    m_queue(),
    m_output(),
    m_closed(false),
    m_failed(false),
    m_done(false),
    m_thread([this]{ run(); })
  {
  }

  ~Encoder()
  {
    close();
    wait();
  }

  bool failed() const { return m_failed; }
  bool done() const { return m_done; }
  geom::isize const& size() const { return m_size; }
  std::filesystem::path const& filename() const { return m_filename; }
  std::string const& output() const { return m_output; }

  void push(Frame frame)
  {
    {
      std::unique_lock lock(m_mutex);
      m_wake.wait(lock, [this]{ return m_queue.size() < max_queued; });
      m_queue.push_back(std::move(frame));
    }
    m_wake.notify_all();
  }

  void close()
  {
    {
      std::scoped_lock lock(m_mutex);
      m_closed = true;
    }
    m_wake.notify_all();
  }

  void wait()
  {
    if (m_thread.joinable())
    {
      m_thread.join();
    }
  }

private:
  static std::vector<std::string> arguments(std::filesystem::path const& filename)
  {
    return {
      find_ffmpeg(), "-hide_banner", "-loglevel", "error", "-xerror", "-n",
      "-f", "matroska", "-i", "pipe:0",
      "-vf", "crop=trunc(iw/2)*2:trunc(ih/2)*2,scale=out_color_matrix=bt709:out_range=tv,"
             "setparams=color_primaries=bt709:color_trc=bt709",
      "-c:v", "libx264", "-preset", "veryfast", "-crf", "18", "-pix_fmt", "yuv420p",
      "-colorspace", "bt709",
      "-c:a", "aac", "-b:a", "192k",
      "-movflags", "+faststart",
      to_utf8(filename)
    };
  }

  bool write_frame(Frame const& frame, int64_t index)
  {
    std::span const picture(static_cast<uint8_t const*>(frame.picture.get_data()),
                            static_cast<size_t>(m_size.width()) * static_cast<size_t>(m_size.height()) * 4);
    std::span const sound(reinterpret_cast<uint8_t const*>(frame.sound.data()),
                          frame.sound.size() * sizeof(int16_t));

    Bytes picture_header;
    append_block_header(picture_header, 1, picture.size());
    Bytes tail;
    append_block_header(tail, 2, sound.size());
    append(tail, sound);

    Bytes const time = number(0xE7, static_cast<uint64_t>(index * frame_ms));
    Bytes head;
    append_header(head, 0x1F43B675,
                  time.size() + picture_header.size() + picture.size() + tail.size());
    append(head, time);
    append(head, picture_header);
    return m_process.write(head) && m_process.write(picture) && m_process.write(tail);
  }

  void run()
  {
    if (!m_process.write(matroska_header(m_size)))
    {
      m_failed = true;
    }

    for (int64_t index = 0; ; ++index)
    {
      Frame frame;
      {
        std::unique_lock lock(m_mutex);
        m_wake.wait(lock, [this]{ return m_closed || !m_queue.empty(); });
        if (m_queue.empty())
        {
          break;
        }
        frame = std::move(m_queue.front());
        m_queue.pop_front();
      }
      m_wake.notify_all();

      if (!m_failed && !write_frame(frame, index))
      {
        m_failed = true;
      }
    }

    if (m_process.finish(m_output) != 0)
    {
      m_failed = true;
    }
    m_done = true;
  }

private:
  std::filesystem::path m_filename;
  geom::isize m_size;
  ProcessPipe m_process;
  std::mutex m_mutex;
  std::condition_variable m_wake;
  std::deque<Frame> m_queue;
  std::string m_output;
  bool m_closed;
  std::atomic<bool> m_failed;
  std::atomic<bool> m_done;
  std::thread m_thread;
};

VideoRecorder::VideoRecorder(wstdisplay::OpenGLWindow& window, SoundManager& sound) :
  m_window(window),
  m_sound(sound),
  m_active(false),
  m_failed(false),
  m_part(1),
  m_frames(0),
  m_filename(),
  m_encoder(),
  m_finishing()
{
}

VideoRecorder::~VideoRecorder()
{
  stop();
  wait();
}

void
VideoRecorder::notify(std::string const& message)
{
  std::cerr << message << std::endl;
  ConsoleLog << message << std::endl;
}

void
VideoRecorder::start(std::filesystem::path const& filename)
{
  if (m_active)
  {
    return;
  }

  std::error_code error;
  if (std::filesystem::exists(filename, error))
  {
    m_failed = true;
    notify("Video already exists: " + to_utf8(filename));
    return;
  }

  std::cerr << "Recording video to " << to_utf8(filename) << std::endl;
  m_filename = filename;
  m_part = 1;
  m_frames = 0;
  m_active = true;
  m_failed = false;
  m_sound.hold_output(true);
}

void
VideoRecorder::finish()
{
  if (m_encoder)
  {
    wait();
    m_encoder->close();
    m_finishing = std::move(m_encoder);
  }
}

void
VideoRecorder::stop()
{
  if (m_active)
  {
    m_active = false;
    m_sound.hold_output(false);
    finish();
  }
}

void
VideoRecorder::capture(bool audible)
{
  poll();

  if (!m_active)
  {
    return;
  }

  Frame frame;
  frame.picture = m_window.screenshot();
  geom::isize const size = frame.picture.get_size();

  if (m_encoder && m_encoder->size() != size)
  {
    finish();
    m_part += 1;
  }

  if (!m_encoder)
  {
    auto filename = m_filename;
    if (m_part > 1)
    {
      filename.replace_filename(m_filename.stem().concat("-part" + std::to_string(m_part)).concat(m_filename.extension().native()));
    }

    try
    {
      m_encoder = std::make_unique<Encoder>(filename, size);
    }
    catch (std::exception const& err)
    {
      stop();
      m_failed = true;
      notify(std::string("Recording a video needs ffmpeg, which was not found: ") + err.what());
      return;
    }
  }

  frame.sound.resize(static_cast<size_t>(samples_per_frame) * SoundOutput::channels);
  m_sound.render_output(frame.sound, audible);
  m_encoder->push(std::move(frame));
  m_frames += 1;

  if (m_encoder->failed())
  {
    stop();
  }
}

void
VideoRecorder::wait()
{
  if (m_finishing)
  {
    m_finishing->wait();
    poll();
  }
}

void
VideoRecorder::poll()
{
  if (!m_finishing || !m_finishing->done())
  {
    return;
  }

  if (m_finishing->failed())
  {
    m_failed = true;
    notify("Recording the video failed: " + m_finishing->output());
  }
  else
  {
    notify("Saved video " + to_utf8(m_finishing->filename()));
  }
  m_finishing.reset();
}

}

/* EOF */
