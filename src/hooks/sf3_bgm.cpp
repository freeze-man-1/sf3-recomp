// sf3 - background music through the Xbox Music Player (XMP).
//
// Spectral Force 3 plays its BGM with XMPCreateTitlePlaylist / XMPPlayTitlePlaylist, giving the
// dashboard a one-song playlist that points at game:\360Resource\MEDIA\BGM\<id>.wma. ReXGlue 0.14
// keeps the XMP state but does not play the song ("unimplemented: Playlist playback"), so the
// battles are silent. These hooks watch the game's own XDK XMP wrappers (the originals still run,
// so the SDK state the game polls stays right) and play the song on the host through SDL3. XMP
// repeats the playlist by default, so the song loops until the game stops it.
//
// The song is the .wma the game names (WMA v2, 48 kHz stereo, as the console plays it), decoded
// with the bundled FFmpeg on a thread of its own while it already plays (a song takes a fraction
// of a second), and cut to the length in its header: the encoder pads the end with up to a few
// thousand frames of silence, which would put a gap into every loop. When there is no .wma (or
// FFmpeg cannot read it) the PCM .wav twin the retail disc keeps next to each song is played
// instead (the developers' lossless source of the .wma; the two line up sample for sample).
// SF3_BGM_SOURCE=wav prefers the .wav. Songs are read through the title's file system, so a disc
// image or the mods folder works.
//
// Guest wrappers (all send messages to XAM app 0xFA), devkit addresses; the retail ones are in
// src/sites/retail/bgm_sites.h:
//   0x82467A50 XMPCreateTitlePlaylist(client, songs, count, name, flags, song_handles, playlist_out)
//   0x82467BB8 XMPDeleteTitlePlaylist(client, playlist)
//   0x82467CA8 XMPPlayTitlePlaylist(client, playlist, song)
//   0x82467D08 XMPStop(client, ...)
//   0x82468068 XMPPause(client, ...)
//   0x82467E68 XMPSetVolume(client, f1 = volume)

#include "sf3_generated.h"
#include "sf3_settings.h"
#include "sf3_bgm.h"

#include <rex/kernel/guest_memory.h>
#include <rex/settings_registry.h>
#include <rex/setting.h>
#include <rex/logging/log_category.h>
#include <rex/filesystem/file.h>
#include <rex/filesystem/file_system.h>
#include <rex/kernel/title_runtime.h>
#include <rex/ppc/midasm.h>

#include <SDL3/SDL.h>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

#include <algorithm>
#include <chrono>
#include <atomic>
#include <cstring>
#include <thread>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <span>
#include <string>
#include <unordered_map>
#include <memory>
#include <vector>

namespace {

namespace fs = std::filesystem;

struct XmpSongIn {  // XMP_SONG_IN, 36 bytes
  be_u32 file_path;
  be_u32 name;
  be_u32 artist;
  be_u32 album;
  be_u32 album_artist;
  be_u32 genre;
  be_u32 track_number;
  be_u32 duration_ms;
  be_u32 format;
};

// One XMPCreateTitlePlaylist call: where the SDK writes the handles, and the songs' guest paths.
// Decodes a song file in memory with FFmpeg into interleaved 16-bit samples, a block at a time.
class SongDecoder {
 public:
  ~SongDecoder() {
    av_frame_free(&frame_);
    av_packet_free(&packet_);
    avcodec_free_context(&codec_);
    if (format_) avformat_close_input(&format_);
    if (io_) {
      av_freep(&io_->buffer);
      avio_context_free(&io_);
    }
  }

  bool Open(std::vector<Uint8> file) {
    file_ = std::move(file);
    constexpr int kBuffer = 32 * 1024;
    io_ = avio_alloc_context(static_cast<unsigned char*>(av_malloc(kBuffer)), kBuffer, 0, this,
                             &SongDecoder::Read, nullptr, &SongDecoder::Seek);
    format_ = avformat_alloc_context();
    format_->pb = io_;
    if (avformat_open_input(&format_, nullptr, nullptr, nullptr) < 0) return false;
    if (avformat_find_stream_info(format_, nullptr) < 0) return false;
    index_ = av_find_best_stream(format_, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    if (index_ < 0) return false;
    const AVStream* stream = format_->streams[index_];
    const AVCodec* decoder = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!decoder) return false;
    codec_ = avcodec_alloc_context3(decoder);
    if (avcodec_parameters_to_context(codec_, stream->codecpar) < 0) return false;
    if (avcodec_open2(codec_, decoder, nullptr) < 0) return false;
    channels_ = codec_->ch_layout.nb_channels;
    rate_ = codec_->sample_rate;
    if (channels_ < 1 || rate_ < 1) return false;
    // The length the header gives (ASF: the play duration, in ms), without the encoder's padding.
    int64_t duration = stream->duration;
    AVRational base = stream->time_base;
    if (duration <= 0 && format_->duration > 0) {
      duration = format_->duration;
      base = AVRational{1, AV_TIME_BASE};
    }
    if (duration > 0) limit_ = av_rescale_q(duration, base, AVRational{1, rate_});
    packet_ = av_packet_alloc();
    frame_ = av_frame_alloc();
    return true;
  }

  int Channels() const { return channels_; }
  int Rate() const { return rate_; }

  // Appends the next decoded samples; false at the end.
  bool Next(std::vector<Sint16>& out) {
    for (;;) {
      const int r = avcodec_receive_frame(codec_, frame_);
      if (r >= 0) {
        Append(out);
        av_frame_unref(frame_);
        return limit_ < 0 || frames_ < limit_;
      }
      if (r != AVERROR(EAGAIN)) return false;  // the end, or an error
      if (av_read_frame(format_, packet_) < 0) {
        avcodec_send_packet(codec_, nullptr);  // drain
        continue;
      }
      if (packet_->stream_index == index_) avcodec_send_packet(codec_, packet_);
      av_packet_unref(packet_);
    }
  }

 private:
  void Append(std::vector<Sint16>& out) {
    int64_t n = frame_->nb_samples;
    if (limit_ >= 0) n = std::min<int64_t>(n, limit_ - frames_);
    if (n <= 0) return;
    const auto fmt = static_cast<AVSampleFormat>(frame_->format);
    const bool planar = av_sample_fmt_is_planar(fmt);
    const size_t start = out.size();
    out.resize(start + size_t(n) * size_t(channels_));
    Sint16* dst = out.data() + start;
    for (int64_t i = 0; i < n; ++i) {
      for (int c = 0; c < channels_; ++c) {
        const int plane = planar ? c : 0;
        const int64_t at = planar ? i : i * channels_ + c;
        float v = 0.0f;
        switch (planar ? av_get_packed_sample_fmt(fmt) : fmt) {
          case AV_SAMPLE_FMT_FLT: v = reinterpret_cast<const float*>(frame_->extended_data[plane])[at]; break;
          case AV_SAMPLE_FMT_S16: v = reinterpret_cast<const int16_t*>(frame_->extended_data[plane])[at] / 32768.0f; break;
          case AV_SAMPLE_FMT_S32: v = float(reinterpret_cast<const int32_t*>(frame_->extended_data[plane])[at] / 2147483648.0); break;
          default: break;
        }
        // Clipped as the .wav is (the WMA overshoots full scale by a few per cent at times).
        *dst++ = static_cast<Sint16>(std::lrint(std::clamp(v, -1.0f, 32767.0f / 32768.0f) * 32768.0f));
      }
    }
    frames_ += n;
  }

  static int Read(void* opaque, uint8_t* buffer, int size) {
    auto* self = static_cast<SongDecoder*>(opaque);
    if (self->position_ >= self->file_.size()) return AVERROR_EOF;
    const size_t n = std::min(size_t(size), self->file_.size() - self->position_);
    std::memcpy(buffer, self->file_.data() + self->position_, n);
    self->position_ += n;
    return int(n);
  }

  static int64_t Seek(void* opaque, int64_t offset, int whence) {
    auto* self = static_cast<SongDecoder*>(opaque);
    switch (whence & ~AVSEEK_FORCE) {
      case AVSEEK_SIZE: return int64_t(self->file_.size());
      case SEEK_SET: self->position_ = size_t(offset); break;
      case SEEK_CUR: self->position_ += size_t(offset); break;
      case SEEK_END: self->position_ = self->file_.size() + size_t(offset); break;
      default: return -1;
    }
    return int64_t(self->position_);
  }

  std::vector<Uint8> file_;
  size_t position_ = 0;
  AVIOContext* io_ = nullptr;
  AVFormatContext* format_ = nullptr;
  AVCodecContext* codec_ = nullptr;
  AVPacket* packet_ = nullptr;
  AVFrame* frame_ = nullptr;
  int index_ = -1, channels_ = 0, rate_ = 0;
  int64_t limit_ = -1, frames_ = 0;
};

bool PreferWav() {
  static const bool wav = [] {
    const char* env = std::getenv("SF3_BGM_SOURCE");
    return env && std::string(env) == "wav";
  }();
  return wav;
}

struct Playlist {
  u32 handle_out = 0;        // guest address the SDK writes the playlist handle to
  u32 song_handles_out = 0;  // guest address of the song handle array, or 0
  std::vector<std::string> paths;
};

class BgmPlayer {
 public:
  // The player is a function-local static, destroyed after main returns. Its decode thread is
  // still joinable then even when it has finished (it is joined only when the next song starts),
  // and destroying a joinable std::thread calls std::terminate: every window close aborted. Stop
  // and join it here. The audio stream is left alone: SDL may already be shut down by now, and the
  // process is ending.
  ~BgmPlayer() {
    stop_decode_ = true;
    if (decode_thread_.joinable()) decode_thread_.join();
  }

  void Shutdown() {
    std::lock_guard lock(mutex_);
    shut_down_ = true;  // the game may still ask for a song until it stops
    CloseLocked();
  }

  void OnCreate(u32 songs, u32 count, u32 song_handles_out, u32 handle_out) {
    auto* memory = REX_GUEST_MEMORY();
    if (!memory || !songs || !count || !handle_out) return;
    Playlist playlist{handle_out, song_handles_out, {}};
    for (u32 i = 0; i < std::min<u32>(count, 256); ++i) {
      std::string path;
      if (auto song = memory->Load<XmpSongIn>(songs + i * sizeof(XmpSongIn))) {
        if (auto path16 = memory->ReadString16(song->file_path)) {
          for (char16_t c : *path16) path.push_back(c < 0x80 ? static_cast<char>(c) : '?');
        }
      }
      playlist.paths.push_back(path);
    }
    REXLOG_INFO("[sf3 bgm] playlist of {} song(s), first {}", playlist.paths.size(),
                playlist.paths.empty() ? "" : playlist.paths.front());
    std::lock_guard lock(mutex_);
    std::erase_if(pending_, [&](const Playlist& p) { return p.handle_out == handle_out; });
    pending_.push_back(std::move(playlist));
    if (pending_.size() > 16) pending_.erase(pending_.begin());
  }

  // song is a song handle from the playlist's song handle array, or 0 for the first song.
  void OnPlay(u32 playlist, u32 song) {
    auto* memory = REX_GUEST_MEMORY();
    if (!memory) return;
    std::string guest_path;
    {
      std::lock_guard lock(mutex_);
      // The SDK wrote each new handle to its out pointer when the playlist was created.
      for (auto& p : pending_) {
        auto handle = memory->Load<be_u32>(p.handle_out);
        if (handle && u32{*handle} == playlist) known_[playlist] = p;
      }
      if (auto it = known_.find(playlist); it != known_.end() && !it->second.paths.empty()) {
        const Playlist& p = it->second;
        size_t index = 0;
        if (song && p.song_handles_out) {
          for (size_t i = 0; i < p.paths.size(); ++i) {
            auto h = memory->Load<be_u32>(p.song_handles_out + static_cast<u32>(i) * 4);
            if (h && u32{*h} == song) {
              index = i;
              break;
            }
          }
        }
        guest_path = p.paths[index];
      }
    }
    if (guest_path.empty()) {
      REXLOG_WARN("[sf3 bgm] play {:08X} song {:08X}: unknown playlist", playlist, song);
      return;
    }
    Play(guest_path);
  }

  void OnDelete(u32 playlist) {
    std::lock_guard lock(mutex_);
    known_.erase(playlist);
  }

  void Stop() {
    std::lock_guard lock(mutex_);
    CloseLocked();
  }

  void Pause() {
    std::lock_guard lock(mutex_);
    if (stream_) SDL_PauseAudioStreamDevice(stream_);
  }

  void SetVolume(float volume) {
    std::lock_guard lock(mutex_);
    volume_ = std::clamp(volume, 0.0f, 1.0f);
    if (stream_) SDL_SetAudioStreamGain(stream_, Gain());
  }

 private:
  float Gain() const {
    // The game asks for 0.25. On the console that is the dashboard music level, which sits well
    // above the effects, so scale it to about the level of the game's own mix (x2), then by the
    // player's music volume (sf3.music_volume), the master volume and mute (apu.gain, apu.mute, as
    // the effects mixer in sf3_sfx.cpp) and SF3_BGM_GAIN if set.
    static const float env_scale = [] {
      const char* env = std::getenv("SF3_BGM_GAIN");
      return env ? static_cast<float>(std::atof(env)) / 2.0f : 1.0f;
    }();
    return volume_ * 2.0f * env_scale * static_cast<float>(Sf3Config().music_volume.Get()) *
           MasterGain();
  }

  // apu.gain, or 0 with apu.mute: read again at most every quarter second (the feed calls this).
  static float MasterGain() {
    static std::atomic<int64_t> read_at{INT64_MIN / 2};
    static std::atomic<float> gain{1.0f};
    const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::steady_clock::now().time_since_epoch())
                            .count();
    if (now - read_at.load(std::memory_order_relaxed) > 250) {
      read_at.store(now, std::memory_order_relaxed);
      auto& settings = REX_SETTINGS();
      float g = 1.0f;
      if (auto s = settings.Find("apu.gain")) g = std::strtof((*s)->GetText().c_str(), nullptr);
      if (auto s = settings.Find("apu.mute"); s && (*s)->GetText() == "true") g = 0.0f;
      gain.store(g, std::memory_order_relaxed);
    }
    return gain.load(std::memory_order_relaxed);
  }

  // game:\360Resource\MEDIA\BGM\4000200.wma -> game:\360Resource\MEDIA\BGM\4000200.wav
  static std::string WavPath(const std::string& guest) {
    const auto dot = guest.rfind('.');
    return dot == std::string::npos ? guest : guest.substr(0, dot) + ".wav";
  }

  // Reads a whole file through the title's file system, so the songs come from wherever the game
  // reads its own files: a folder, a disc image (.iso) or the mods folder overlay.
  static bool ReadGuestFile(const std::string& path, std::vector<Uint8>& out) {
    auto* runtime = REX_RUNTIME();
    if (!runtime) return false;
    rex::filesystem::OpenOptions options;
    options.require_file = true;
    auto opened = runtime->GetFileSystem().Open(path, options);
    if (!opened || !opened->file) return false;
    rex::filesystem::IFile& file = *opened->file;
    out.resize(static_cast<size_t>(file.GetInfo().size));
    size_t done = 0;
    while (done < out.size()) {
      auto read = file.Read(std::span<rex::u8>(out.data() + done, out.size() - done), done);
      if (!read || *read == 0) break;
      done += *read;
    }
    out.resize(done);
    return !out.empty();
  }

  void Play(const std::string& guest_path) {
    std::lock_guard lock(mutex_);
    if (shut_down_) return;
    if (stream_ && guest_path == current_) {  // same song: resume, do not restart
      SDL_ResumeAudioStreamDevice(stream_);
      return;
    }
    CloseLocked();
    SDL_AudioSpec spec{};
    std::string source;
    std::unique_ptr<SongDecoder> decoder;
    std::vector<Uint8> file;
    if (!PreferWav() && ReadGuestFile(guest_path, file)) {
      decoder = std::make_unique<SongDecoder>();
      if (decoder->Open(std::move(file))) {
        spec = {SDL_AUDIO_S16, decoder->Channels(), decoder->Rate()};
        source = guest_path;
        complete_ = false;
      } else {
        REXLOG_WARN("[sf3 bgm] FFmpeg cannot read {}; trying the .wav", guest_path);
        decoder.reset();
      }
    }
    if (!decoder) {
      const std::string wav = WavPath(guest_path);
      if (!ReadGuestFile(wav, file)) {
        REXLOG_WARN("[sf3 bgm] no playable file for {}", guest_path);
        return;
      }
      Uint8* data = nullptr;
      Uint32 length = 0;
      if (!SDL_LoadWAV_IO(SDL_IOFromConstMem(file.data(), file.size()), true, &spec, &data,
                          &length)) {
        REXLOG_WARN("[sf3 bgm] SDL_LoadWAV({}) failed: {}", wav, SDL_GetError());
        return;
      }
      pcm_.assign(data, data + length);
      SDL_free(data);
      source = wav;
      complete_ = true;
    }
    frame_bytes_ = SDL_AUDIO_FRAMESIZE(spec);
    position_ = 0;
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &BgmPlayer::Feed,
                                        this);
    if (!stream_) {
      REXLOG_WARN("[sf3 bgm] SDL_OpenAudioDeviceStream failed: {}", SDL_GetError());
      pcm_.clear();
      return;
    }
    current_ = guest_path;
    SDL_SetAudioStreamGain(stream_, Gain());
    if (decoder) {
      // Decodes the rest while the song plays; Feed waits at the end of what is there so far.
      stop_decode_ = false;
      decode_thread_ = std::thread([this, d = std::move(decoder), source, rate = spec.freq]() mutable {
        const uint64_t started = SDL_GetTicks();
        std::vector<Sint16> block;
        bool more = true;
        while (more && !stop_decode_) {
          block.clear();
          for (int i = 0; i < 16 && more; ++i) more = d->Next(block);
          std::lock_guard lock(mutex_);
          if (stop_decode_) break;
          const auto* bytes = reinterpret_cast<const Uint8*>(block.data());
          pcm_.insert(pcm_.end(), bytes, bytes + block.size() * sizeof(Sint16));
        }
        std::lock_guard lock(mutex_);
        if (stop_decode_) return;
        complete_ = true;
        REXLOG_INFO("[sf3 bgm] decoded {} ({:.1f} s of music in {} ms)", source,
                    frame_bytes_ ? double(pcm_.size()) / frame_bytes_ / rate : 0.0,
                    SDL_GetTicks() - started);
      });
    }
    SDL_ResumeAudioStreamDevice(stream_);
    std::fprintf(stderr, "[sf3 bgm] playing %s\n", source.c_str());
  }

  void CloseLocked() {
    if (decode_thread_.joinable()) {
      stop_decode_ = true;
      std::thread thread = std::move(decode_thread_);
      mutex_.unlock();  // the decode thread takes the mutex
      thread.join();
      mutex_.lock();
    }
    if (stream_) {
      SDL_AudioStream* stream = stream_;
      stream_ = nullptr;
      mutex_.unlock();  // the feed callback takes the mutex
      SDL_DestroyAudioStream(stream);
      mutex_.lock();
    }
    pcm_.clear();
    current_.clear();
  }

  // Loops the song: SDL asks for more data whenever the device needs it.
  static void SDLCALL Feed(void* user, SDL_AudioStream* stream, int additional, int) {
    auto* self = static_cast<BgmPlayer*>(user);
    std::lock_guard lock(self->mutex_);
    if (self->pcm_.empty() || additional <= 0) return;
    SDL_SetAudioStreamGain(stream, self->Gain());  // follows sf3.music_volume while playing
    size_t want = static_cast<size_t>(additional);
    while (want > 0) {
      if (self->position_ >= self->pcm_.size()) {
        if (!self->complete_) break;  // still decoding: the rest comes on the next call
        self->position_ = 0;
      }
      size_t chunk = std::min(want, self->pcm_.size() - self->position_);
      if (self->frame_bytes_) chunk -= chunk % self->frame_bytes_;
      if (chunk == 0) break;
      SDL_PutAudioStreamData(stream, self->pcm_.data() + self->position_, static_cast<int>(chunk));
      self->position_ += chunk;
      want -= chunk;
    }
  }

  std::recursive_mutex mutex_;
  std::vector<Playlist> pending_;
  std::unordered_map<u32, Playlist> known_;
  SDL_AudioStream* stream_ = nullptr;
  std::vector<Uint8> pcm_;
  size_t position_ = 0;
  int frame_bytes_ = 0;
  std::string current_;  // guest path of the song (the .wma the game names)
  bool complete_ = true;  // pcm_ holds the whole song (else the decode thread is adding to it)
  std::atomic<bool> stop_decode_{false};
  std::thread decode_thread_;
  float volume_ = 1.0f;
  bool shut_down_ = false;
};

BgmPlayer& Bgm() {
  static BgmPlayer player;
  return player;
}

}  // namespace

namespace sf3::bgm {
void Shutdown() { Bgm().Shutdown(); }
}  // namespace sf3::bgm

REX_MIDASM_HOOK(Sf3XmpCreate, (u32 songs, u32 count, u32 song_handles_out, u32 handle_out)) {
  Bgm().OnCreate(songs, count, song_handles_out, handle_out);
}

REX_MIDASM_HOOK(Sf3XmpPlay, (u32 playlist, u32 song)) {
  REXLOG_INFO("[sf3 bgm] XMP play playlist {:08X} song {:08X}", playlist, song);
  Bgm().OnPlay(playlist, song);
}

REX_MIDASM_HOOK(Sf3XmpDelete, (u32 playlist)) {
  REXLOG_INFO("[sf3 bgm] XMP delete playlist {:08X}", playlist);
  Bgm().OnDelete(playlist);
}

REX_MIDASM_HOOK(Sf3XmpStop, ()) {
  REXLOG_INFO("[sf3 bgm] XMP stop");
  Bgm().Stop();
}

REX_MIDASM_HOOK(Sf3XmpPause, ()) {
  REXLOG_INFO("[sf3 bgm] XMP pause");
  Bgm().Pause();
}

// XMPSetPlaybackController (message 0x7001A): (xmp_client r3, controller r4, playback_client r5).
// The retail build sends playback_client 0 after each movie; devkit never sends this message.
// ReXGlue 0.14 takes 0 as "the system music player owns playback" and then ignores
// XMPPlayTitlePlaylist, so XMPGetStatus keeps reporting idle. Both builds only stop the current
// song and start the next one when the status says playing, so retail stayed on its first song.
// Keep playback with the title (1), as it is on devkit, where the message is never sent.
REX_MIDASM_HOOK(Sf3XmpSetController,
                (PPCRegister & xmp_client, PPCRegister& controller, PPCRegister& playback_client)) {
  REXLOG_INFO("[sf3 bgm] XMP set playback controller ({}, {}, {})", xmp_client.u32,
              controller.u32, playback_client.u32);
  if (playback_client.u32 == 0) playback_client.u32 = 1;
}

// The other XMP wrappers, logged only, to see what the game calls (message ids 0x7000x).
REX_MIDASM_HOOK(Sf3XmpMsg08, ()) { REXLOG_INFO("[sf3 bgm] XMP message 0x08"); }
REX_MIDASM_HOOK(Sf3XmpMsg09, ()) { REXLOG_INFO("[sf3 bgm] XMP message 0x09"); }
REX_MIDASM_HOOK(Sf3XmpMsg1B, ()) { REXLOG_INFO("[sf3 bgm] XMP message 0x1B"); }

REX_MIDASM_HOOK(Sf3XmpSetVolume, (f64 volume)) { Bgm().SetVolume(static_cast<float>(volume)); }

// Where the bodies above attach: one file per game build, so each build's codegen (which scans
// src/hooks plus its own src/sites/<build>) sees only its own addresses.
#ifdef SF3_RETAIL
#include "sites/retail/bgm_sites.h"
#else
#include "sites/devkit/bgm_sites.h"
#endif
