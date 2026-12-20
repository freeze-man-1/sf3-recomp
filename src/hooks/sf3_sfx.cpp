// sf3 - native mixer for the engine's sound voices. See sf3_sfx.h.
//
// Levels. Through XAudio, a one-shot voice sends channel 0 to all six speakers at 1.0, and a
// wave bank voice (no output map) sends a mono entry to the front left and right at 1.0, a stereo
// one left to left and right to right. ReXGlue adds the voices per speaker, applies apu.gain and
// clamps each speaker to [-1, 1]. On a stereo device PipeWire then folds the six channels into two
// without normalising: front + 0.707 centre + 0.707 rear (LFE, low-passed, is left out here). The
// mixer keeps those steps with two buses: the front pair (effects and voice lines) and the other
// speakers (effects only, the same signal on centre and both rears). apu.mute silences it.

#include "sf3_sfx.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/settings_registry.h>

namespace sf3::sfx {
namespace {

constexpr int kRate = 48000;
constexpr float kRearFold = 1.41421356f;  // centre + left or right rear, each at 0.70710678

// A one-shot voice's wave is copied (left only). A streaming voice's packet stays in guest memory
// and is read as it plays, as XAudio does: the movie decoder fills a packet's buffer after
// submitting it.
enum class Format { kU8, kS16, kF32 };  // big-endian, as the guest leaves them

struct Packet {
  std::vector<float> left;
  const uint8_t* data = nullptr;
  uint32_t frames = 0;
  uint32_t context = 0;
};

struct Voice {
  bool stream = false;  // a wave bank voice: reports packets, plays on the front pair only
  uint32_t channels = 1;
  Format format = Format::kS16;
  double step = 1.0;      // source samples per output sample
  double position = 0.0;  // in the front packet
  std::deque<Packet> packets;
  std::deque<uint32_t> done;
  float volume = 1.0f;
  bool started = false;
  bool stopped = false;
  bool end_of_stream = false;
  double played = 0.0;  // source samples
  uint32_t refs = 1;
  uint32_t callback = 0, callback_context = 0;
  int Kind() const { return callback ? 2 : stream ? 1 : 0; }  // effect, voice line, movie
  bool Running() const { return started && !stopped && !(end_of_stream && packets.empty()); }
};

struct Pending {
  uint32_t callback, voice_context, packet_context;
};

class Mixer {
 public:
  uint32_t Create(const uint8_t* samples, uint32_t bytes, uint32_t channels, uint32_t rate) {
    if (channels == 0 || rate == 0) return 0;
    Voice voice;
    voice.step = double(rate) / kRate;
    Packet packet;
    const uint32_t frames = bytes / (2 * channels);
    packet.frames = frames;
    packet.left.resize(frames);
    for (uint32_t i = 0; i < frames; ++i) packet.left[i] = S16(samples + size_t(i) * 2 * channels);
    voice.packets.push_back(std::move(packet));
    return Add(std::move(voice), "one-shot", rate);
  }

  uint32_t CreateStream(uint32_t channels, uint32_t rate, Format format, uint32_t callback,
                        uint32_t callback_context) {
    if (channels == 0 || channels > 2 || rate == 0) return 0;
    Voice voice;
    voice.stream = true;
    voice.callback = callback;
    voice.callback_context = callback_context;
    voice.channels = channels;
    voice.format = format;
    voice.step = double(rate) / kRate;
    return Add(std::move(voice), "wave bank", rate);
  }

  void Submit(uint32_t handle, const uint8_t* data, uint32_t bytes, uint32_t context) {
    std::lock_guard lock(mutex_);
    auto it = voices_.find(handle);
    if (it == voices_.end()) return;
    Voice& v = it->second;
    Packet packet;
    packet.context = context;
    packet.data = data;
    const uint32_t size = v.format == Format::kU8 ? 1 : v.format == Format::kS16 ? 2 : 4;
    packet.frames = bytes / (size * v.channels);
    if (v.packets.empty()) v.position = 0.0;
    v.end_of_stream = false;
    v.packets.push_back(std::move(packet));
  }

  bool WaitCallback(std::chrono::milliseconds timeout) {
    std::unique_lock lock(mutex_);
    return pending_cv_.wait_for(lock, timeout, [this] { return !pending_.empty(); });
  }

  bool PopCallback(uint32_t* callback, uint32_t* voice_context, uint32_t* packet_context) {
    std::lock_guard lock(mutex_);
    if (pending_.empty()) return false;
    *callback = pending_.front().callback;
    *voice_context = pending_.front().voice_context;
    *packet_context = pending_.front().packet_context;
    pending_.pop_front();
    return true;
  }

  // Drops the callbacks not yet run for a voice's packets (a flush: XAudio reports none for them,
  // and the movie renderer resets its own count of queued packets after one).
  void DropCallbacks(uint32_t handle) {
    std::lock_guard lock(mutex_);
    const auto it = voices_.find(handle);
    if (it == voices_.end() || !it->second.callback) return;
    const uint32_t context = it->second.callback_context;
    std::erase_if(pending_, [&](const Pending& p) { return p.voice_context == context; });
  }

  template <typename F>
  void With(uint32_t handle, F&& f) {
    std::lock_guard lock(mutex_);
    if (auto it = voices_.find(handle); it != voices_.end()) f(it->second);
  }

  void Shutdown() {
    std::lock_guard lock(mutex_);  // Feed holds it while it reads the voices
    stopped_ = true;
  }

  bool Playing(uint32_t handle) {
    std::lock_guard lock(mutex_);
    auto it = voices_.find(handle);
    return it != voices_.end() && it->second.started && !it->second.stopped &&
           !it->second.packets.empty();
  }

  bool PopDone(uint32_t handle, uint32_t* context) {
    std::lock_guard lock(mutex_);
    auto it = voices_.find(handle);
    if (it == voices_.end() || it->second.done.empty()) return false;
    *context = it->second.done.front();
    it->second.done.pop_front();
    return true;
  }

  void Release(uint32_t handle) {
    std::lock_guard lock(mutex_);
    auto it = voices_.find(handle);
    if (it != voices_.end() && --it->second.refs == 0) voices_.erase(it);
  }

 private:
  static float S16(const uint8_t* s) { return float(int16_t(uint16_t(s[0] << 8 | s[1]))) / 32768.0f; }
  static float U8(const uint8_t* s) { return (float(s[0]) - 128.0f) / 128.0f; }
  static float F32(const uint8_t* s) {
    const uint32_t w = uint32_t(s[0]) << 24 | uint32_t(s[1]) << 16 | uint32_t(s[2]) << 8 | s[3];
    float f;
    std::memcpy(&f, &w, 4);
    return std::isfinite(f) ? f : 0.0f;
  }

  uint32_t Add(Voice voice, const char* kind, uint32_t rate) {
    std::lock_guard lock(mutex_);
    if (!OpenLocked()) return 0;
    uint32_t handle;
    do {
      next_ = (next_ + 1) & 0xFFFF;
      handle = 0x00F50000u | next_;
    } while (next_ == 0 || voices_.count(handle));
    const bool stream = voice.stream;
    voices_.emplace(handle, std::move(voice));
    bool& logged = stream ? logged_stream_ : logged_oneshot_;
    if (!logged) {
      logged = true;
      REXLOG_INFO("[sf3 sfx] {} voices play natively through SDL (first: {} Hz)", kind, rate);
    }
    return handle;
  }

  bool OpenLocked() {
    if (stream_) return true;
    if (failed_) return false;
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_F32;
    spec.channels = 2;
    spec.freq = kRate;
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &Mixer::Feed, this);
    if (!stream_) {
      failed_ = true;
      REXLOG_WARN("[sf3 sfx] SDL_OpenAudioDeviceStream failed: {}", SDL_GetError());
      return false;
    }
    SDL_ResumeAudioStreamDevice(stream_);
    return true;
  }

  // apu.gain and apu.mute, read again every quarter second.
  float Gain() {
    const auto now = std::chrono::steady_clock::now();
    if (now - read_ > std::chrono::milliseconds(250)) {
      read_ = now;
      auto& settings = REX_SETTINGS();
      float gain = 1.0f;
      if (auto s = settings.Find("apu.gain")) gain = std::strtof((*s)->GetText().c_str(), nullptr);
      if (auto s = settings.Find("apu.mute"); s && (*s)->GetText() == "true") gain = 0.0f;
      gain_ = gain;
    }
    return gain_;
  }

  // Adds the voice's next frames: one-shots to every bus, wave bank voices to the front pair.
  void MixVoice(Voice& v, size_t frames) {
    for (size_t i = 0; i < frames && !v.packets.empty();) {
      Packet& p = v.packets.front();
      const size_t n = p.frames;
      if (v.position >= double(n)) {
        v.position -= double(n);
        if (v.callback != 0) {
          pending_.push_back({v.callback, v.callback_context, p.context});
        } else if (v.stream) {
          v.done.push_back(p.context);
        }
        v.packets.pop_front();
        continue;
      }
      const size_t at = size_t(v.position);
      const float frac = float(v.position - double(at));
      const size_t next = at + 1 < n ? at + 1 : at;
      auto read = [&](size_t frame, uint32_t channel) {
        if (!p.data) return p.left[frame];
        const size_t index = frame * v.channels + channel;
        switch (v.format) {
          case Format::kU8: return U8(p.data + index);
          case Format::kS16: return S16(p.data + index * 2);
          default: return F32(p.data + index * 4);
        }
      };
      auto sample = [&](uint32_t channel) {
        const float a = read(at, channel), b = read(next, channel);
        return (a + (b - a) * frac) * v.volume;
      };
      const float l = sample(0);
      const float r = v.channels == 2 ? sample(1) : l;
      front_l_[i] += l;
      front_r_[i] += r;
      if (probe_) {
        float* peak = probe_peak_[v.Kind()];
        peak[0] = std::max(peak[0], std::fabs(l));
        peak[1] = std::max(peak[1], std::fabs(r));
      }
      if (!v.stream) rest_[i] += l;
      v.position += v.step;
      v.played += v.step;
      ++i;
    }
  }

  static void SDLCALL Feed(void* user, SDL_AudioStream* stream, int additional, int) {
    auto* self = static_cast<Mixer*>(user);
    if (additional <= 0) return;
    const size_t frames = size_t(additional) / (2 * sizeof(float));
    if (frames == 0) return;
    std::unique_lock lock(self->mutex_);
    if (self->stopped_) {  // the voices' samples are in guest memory, which may be gone
      self->out_.assign(frames * 2, 0.0f);
      SDL_PutAudioStreamData(stream, self->out_.data(), int(frames * 2 * sizeof(float)));
      return;
    }
    const float gain = self->Gain();
    self->front_l_.assign(frames, 0.0f);
    self->front_r_.assign(frames, 0.0f);
    self->rest_.assign(frames, 0.0f);
    for (auto& [handle, v] : self->voices_) {
      if (v.Running()) self->MixVoice(v, frames);
    }
    self->out_.resize(frames * 2);
    auto speaker = [gain](float x) { return std::clamp(x * gain, -1.0f, 1.0f); };
    for (size_t i = 0; i < frames; ++i) {
      const float rest = speaker(self->rest_[i]) * kRearFold;
      self->out_[i * 2] = std::clamp(speaker(self->front_l_[i]) + rest, -1.0f, 1.0f);
      self->out_[i * 2 + 1] = std::clamp(speaker(self->front_r_[i]) + rest, -1.0f, 1.0f);
    }
    SDL_PutAudioStreamData(stream, self->out_.data(), int(frames * 2 * sizeof(float)));
    if (self->probe_) self->Probe();
    const bool callbacks = !self->pending_.empty();
    lock.unlock();
    if (callbacks) self->pending_cv_.notify_one();
  }

  // SF3_SFX_PROBE=1: every 2 s, the peak of each kind of voice (before the gain and the fold).
  void Probe() {
    const auto now = std::chrono::steady_clock::now();
    if (now - probe_time_ < std::chrono::seconds(2)) return;
    probe_time_ = now;
    std::fprintf(stderr, "[sf3 sfx] voices=%zu effects %.3f/%.3f voice lines %.3f/%.3f movie %.3f/%.3f\n",
                 voices_.size(), probe_peak_[0][0], probe_peak_[0][1], probe_peak_[1][0],
                 probe_peak_[1][1], probe_peak_[2][0], probe_peak_[2][1]);
    for (auto& peak : probe_peak_) peak[0] = peak[1] = 0.0f;
  }

  std::mutex mutex_;
  std::unordered_map<uint32_t, Voice> voices_;
  std::deque<Pending> pending_;
  std::condition_variable pending_cv_;
  uint32_t next_ = 0;
  SDL_AudioStream* stream_ = nullptr;
  bool failed_ = false;
  bool stopped_ = false;  // Shutdown: mix nothing more
  bool logged_oneshot_ = false, logged_stream_ = false;
  std::vector<float> front_l_, front_r_, rest_, out_;
  float gain_ = 1.0f;
  std::chrono::steady_clock::time_point read_{};
  const bool probe_ = std::getenv("SF3_SFX_PROBE") != nullptr;
  float probe_peak_[3][2] = {};
  std::chrono::steady_clock::time_point probe_time_{};
};

Mixer& TheMixer() {
  static Mixer* mixer = new Mixer;  // never destroyed: SDL may still call Feed at exit
  return *mixer;
}

}  // namespace

bool Enabled() {
  static const bool enabled = [] {
    const char* env = std::getenv("SF3_SFX_OUTPUT");
    return !(env && std::string(env) == "xaudio");
  }();
  return enabled;
}

uint32_t Create(const uint8_t* samples, uint32_t bytes, uint32_t channels, uint32_t rate) {
  return TheMixer().Create(samples, bytes, channels, rate);
}
uint32_t CreateStream(uint32_t channels, uint32_t rate, int bits, uint32_t callback,
                      uint32_t callback_context) {
  const Format format = bits == 8 ? Format::kU8 : bits == 16 ? Format::kS16 : Format::kF32;
  if (bits != 8 && bits != 16 && bits != 32) return 0;
  return TheMixer().CreateStream(channels, rate, format, callback, callback_context);
}
bool WaitCallback(uint32_t timeout_ms) {
  return TheMixer().WaitCallback(std::chrono::milliseconds(timeout_ms));
}
bool PopCallback(uint32_t* callback, uint32_t* voice_context, uint32_t* packet_context) {
  return TheMixer().PopCallback(callback, voice_context, packet_context);
}
void EndOfStream(uint32_t handle) {
  TheMixer().With(handle, [](Voice& v) { v.end_of_stream = true; });
}
uint32_t Position(uint32_t handle) {
  uint32_t position = 0;
  TheMixer().With(handle, [&](Voice& v) { position = uint32_t(v.played); });
  return position;
}
bool Running(uint32_t handle) {
  bool running = false;
  TheMixer().With(handle, [&](Voice& v) { running = v.Running(); });
  return running;
}
void SetFormat(uint32_t handle, int bits, uint32_t channels, uint32_t rate) {
  if ((bits != 8 && bits != 16 && bits != 32) || channels == 0 || channels > 2 || rate == 0) return;
  TheMixer().With(handle, [&](Voice& v) {
    if (!v.stream) return;
    v.format = bits == 8 ? Format::kU8 : bits == 16 ? Format::kS16 : Format::kF32;
    v.channels = channels;
    v.step = double(rate) / kRate;
  });
}
void AddRef(uint32_t handle) {
  TheMixer().With(handle, [](Voice& v) { ++v.refs; });
}
void Submit(uint32_t handle, const uint8_t* data, uint32_t bytes, uint32_t context) {
  TheMixer().Submit(handle, data, bytes, context);
}
void Flush(uint32_t handle) {
  TheMixer().DropCallbacks(handle);
  TheMixer().With(handle, [](Voice& v) {
    v.packets.clear();
    v.position = 0.0;
    v.played = 0.0;
  });
}
bool PopDone(uint32_t handle, uint32_t* context) { return TheMixer().PopDone(handle, context); }
void Start(uint32_t handle) {
  TheMixer().With(handle, [](Voice& v) {
    v.started = true;
    v.stopped = false;
  });
}
void Stop(uint32_t handle) {
  TheMixer().With(handle, [](Voice& v) { v.stopped = true; });
}
void SetVolume(uint32_t handle, float volume) {
  TheMixer().With(handle, [volume](Voice& v) { v.volume = volume; });
}
bool Playing(uint32_t handle) { return TheMixer().Playing(handle); }
void Shutdown() { TheMixer().Shutdown(); }
void Release(uint32_t handle) { TheMixer().Release(handle); }

}  // namespace sf3::sfx
