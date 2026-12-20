// sf3 - movie video and audio decoded natively with FFmpeg, retail build.
//
// The movies (360Resource\MOVIE\*.wmv) are ASF files with WMV3 video (one logo is WMV2) and WMA
// Pro audio, played by the XDK's XMV player: worker threads demux, decode and hand frames to the
// video renderer (824170D8, which copies them into three 8-bit plane textures and draws) and to
// the audio renderer (native output since sf3_xaudio.cpp). Here FFmpeg decodes both streams
// instead; the player keeps its demuxer, its timing and its renderers, so movies are shown,
// heard and timed as before. The guest codecs still run (they parse the streams: frame headers,
// packet sizes, sample counts), and their output is replaced in order by FFmpeg's:
//
//   82414E28 create a player (device, params, out): params +0 is 1 for a file (+0x20 the path)
//            or 3 for a movie in memory (+0x20 data, +0x24 size; the logos). When it succeeds,
//            a NativeMovie opens the same movie, from the title's file system (folder or disc
//            image) or from guest memory, once for the video and once for the audio (each with
//            its own reader, so neither waits on the other's queue), and decodes ahead.
//   82456698 the video codec's GetOutput (this, dst, capacity, out size, ...): copies the decoded
//            picture into the I420 sample buffer (Y w*h, then U and V w/2*h/2). It runs as
//            before; then the next FFmpeg picture is written over the buffer. The codec puts out
//            every frame once, in display order, as FFmpeg does, so the two stay in step (the
//            time it reports is always 0; the player times frames from the file).
//   82499898 the video codec's macroblock decode: skipped while a native movie plays (the codec
//            still parses every frame header, so its frame order and times are unchanged).
//   audio    the movie voice's SubmitPacket (sf3_xaudio.cpp) calls ReplaceAudio: the packet's
//            samples (big-endian float or 16-bit, in the voice's format) are overwritten with
//            the next FFmpeg samples, clipped to [-1, 1] as the game's decoder does. Checked
//            against the guest WMA Pro and WMA v2 decoders: identical (largest difference 0 on
//            every boot and story movie). The guest WMA decoder still runs (a small cost); it
//            writes its PCM through an intermediate buffer (824439C0 / 8245C688), so the
//            submit is the first place the final samples exist.
//   824146C8 the player's release: the NativeMovie goes with it.
//
// A stream FFmpeg cannot open keeps the guest decoder. SF3_MOVIE_DECODE=guest keeps it for all
// movies; SF3_MOVIE_PROBE=1 logs the matching and compares the audio with the guest decoder's.

#ifdef SF3_RETAIL

#include <algorithm>
#include <cmath>
#include <atomic>
#include <bit>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

#include <rex/filesystem/file.h>
#include <rex/filesystem/file_system.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_movie.h"

#define SF3_MOVIE(symbol)                                         \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_MOVIE(sub_82414E28)
SF3_MOVIE(sub_82456698)
SF3_MOVIE(sub_82499898)
SF3_MOVIE(sub_824146C8)
#undef SF3_MOVIE

namespace {

using sf3::Load32;
using sf3::Load8;

bool NativeEnabled() {
  static const bool enabled = [] {
    const char* env = std::getenv("SF3_MOVIE_DECODE");
    return !(env && std::string(env) == "guest");
  }();
  return enabled;
}

bool Probe() {
  static const bool probe = std::getenv("SF3_MOVIE_PROBE") != nullptr;
  return probe;
}

// Where a movie's bytes come from: a file of the title's file system or guest memory.
struct Origin {
  std::string path;              // a file, or empty
  const uint8_t* memory = nullptr;  // else the movie in guest memory
  uint32_t size = 0;
};

// One stream of a movie, decoded by FFmpeg on its own thread. The frames go to Keep, which
// may block while enough are queued (it returns false to stop).
class Stream {
 public:
  using KeepFn = std::function<bool(const AVFrame*)>;

  ~Stream() { Close(); }

  bool Open(const Origin& origin, AVMediaType type, KeepFn keep) {
    keep_ = std::move(keep);
    memory_ = origin.memory;
    size_ = origin.size;
    if (!origin.path.empty()) {
      auto* runtime = REX_RUNTIME();
      if (!runtime) return false;
      rex::filesystem::OpenOptions options;
      options.require_file = true;
      auto opened = runtime->GetFileSystem().Open(origin.path, options);
      if (!opened || !opened->file) return false;
      file_ = std::move(opened->file);
      size_ = file_->GetInfo().size;
    }
    constexpr int kBuffer = 64 * 1024;
    auto* buffer = static_cast<uint8_t*>(av_malloc(kBuffer));
    io_ = avio_alloc_context(buffer, kBuffer, 0, this, &Stream::ReadPacket, nullptr, &Stream::Seek);
    format_ = avformat_alloc_context();
    format_->pb = io_;
    if (avformat_open_input(&format_, nullptr, nullptr, nullptr) < 0) return false;
    if (avformat_find_stream_info(format_, nullptr) < 0) return false;
    index_ = av_find_best_stream(format_, type, -1, -1, nullptr, 0);
    if (index_ < 0) return false;
    const AVCodecParameters* params = format_->streams[index_]->codecpar;
    const AVCodec* decoder = avcodec_find_decoder(params->codec_id);
    if (!decoder) return false;
    codec_ = avcodec_alloc_context3(decoder);
    if (avcodec_parameters_to_context(codec_, params) < 0) return false;
    if (type == AVMEDIA_TYPE_VIDEO) {
      codec_->thread_count = 0;  // as many as FFmpeg likes
      codec_->thread_type = FF_THREAD_FRAME | FF_THREAD_SLICE;
    }
    if (avcodec_open2(codec_, decoder, nullptr) < 0) return false;
    name_ = decoder->name;
    time_base_ = format_->streams[index_]->time_base;
    thread_ = std::thread([this] { Run(); });
    return true;
  }

  // Stops the thread; Keep must already return false or not block.
  void Close() {
    stop_ = true;
    if (thread_.joinable()) thread_.join();
    avcodec_free_context(&codec_);
    if (format_) avformat_close_input(&format_);
    if (io_) {
      av_freep(&io_->buffer);
      avio_context_free(&io_);
    }
  }

  const std::string& Name() const { return name_; }
  const AVCodecContext* Codec() const { return codec_; }
  AVRational TimeBase() const { return time_base_; }
  bool Done() const { return done_; }

 private:
  static int ReadPacket(void* opaque, uint8_t* buffer, int size) {
    auto* self = static_cast<Stream*>(opaque);
    if (self->position_ >= self->size_) return AVERROR_EOF;
    if (self->memory_) {
      const size_t n = size_t(std::min<uint64_t>(uint64_t(size), self->size_ - self->position_));
      std::memcpy(buffer, self->memory_ + self->position_, n);
      self->position_ += n;
      return int(n);
    }
    auto read = self->file_->Read(std::span<rex::u8>(buffer, size_t(size)), self->position_);
    if (!read || *read == 0) return AVERROR_EOF;
    self->position_ += *read;
    return int(*read);
  }

  static int64_t Seek(void* opaque, int64_t offset, int whence) {
    auto* self = static_cast<Stream*>(opaque);
    switch (whence & ~AVSEEK_FORCE) {
      case AVSEEK_SIZE: return int64_t(self->size_);
      case SEEK_SET: self->position_ = uint64_t(offset); break;
      case SEEK_CUR: self->position_ += uint64_t(offset); break;
      case SEEK_END: self->position_ = self->size_ + uint64_t(offset); break;
      default: return -1;
    }
    return int64_t(self->position_);
  }

  void Run() {
    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    bool eof = false;
    while (!stop_) {
      if (!eof) {
        if (av_read_frame(format_, packet) < 0) {
          eof = true;
          avcodec_send_packet(codec_, nullptr);  // flush
        } else {
          if (packet->stream_index == index_) avcodec_send_packet(codec_, packet);
          av_packet_unref(packet);
        }
      }
      int r;
      while ((r = avcodec_receive_frame(codec_, frame)) >= 0) {
        const bool more = keep_(frame);
        av_frame_unref(frame);
        if (!more) stop_ = true;
        if (stop_) break;
      }
      if (r != AVERROR(EAGAIN) && r < 0) break;  // the end of the stream, or an error
    }
    done_ = true;
    keep_(nullptr);  // tells the owner the stream ended
    av_frame_free(&frame);
    av_packet_free(&packet);
  }

  KeepFn keep_;
  std::unique_ptr<rex::filesystem::IFile> file_;
  const uint8_t* memory_ = nullptr;
  uint64_t size_ = 0, position_ = 0;
  AVIOContext* io_ = nullptr;
  AVFormatContext* format_ = nullptr;
  AVCodecContext* codec_ = nullptr;
  AVRational time_base_{1, 1000};
  int index_ = -1;
  std::string name_;
  std::thread thread_;
  std::atomic<bool> stop_{false}, done_{false};
};

// One decoded picture, I420 without padding, and its time in milliseconds.
struct Picture {
  int64_t ms = 0;
  int width = 0, height = 0;
  std::vector<uint8_t> data;
};

// A movie's native decoders: the pictures and the audio frames, queued in order.
class NativeMovie {
 public:
  ~NativeMovie() {
    {
      std::lock_guard lock(mutex_);
      stop_ = true;
    }
    changed_.notify_all();
    video_.Close();
    audio_.Close();
  }

  // Opens the video and audio; false when neither can be decoded.
  bool Open(const Origin& origin) {
    const std::string what = origin.path.empty() ? std::string("a movie in memory") : origin.path;
    have_video_ = video_.Open(origin, AVMEDIA_TYPE_VIDEO,
                              [this](const AVFrame* f) { return KeepPicture(f); });
    if (have_video_) {
      REXLOG_INFO("[sf3 movie] {}: video decodes natively ({} {}x{})", what, video_.Name(),
                  video_.Codec()->width, video_.Codec()->height);
    } else {
      video_.Close();
    }
    have_audio_ = audio_.Open(origin, AVMEDIA_TYPE_AUDIO,
                              [this](const AVFrame* f) { return KeepAudio(f); });
    if (have_audio_) {
      REXLOG_INFO("[sf3 movie] {}: audio decodes natively ({} {} channels, {} Hz)", what,
                  audio_.Name(), audio_.Codec()->ch_layout.nb_channels, audio_.Codec()->sample_rate);
    } else {
      audio_.Close();
    }
    return have_video_ || have_audio_;
  }

  bool HasVideo() const { return have_video_; }
  bool HasAudio() const { return have_audio_; }

  // Writes the next picture as I420 into the planes; false when there is none (the guest's
  // buffer stays as it is).
  bool FillPicture(int width, int height, uint8_t* y, uint8_t* u, uint8_t* v) {
    std::unique_lock lock(mutex_);
    changed_.wait_for(lock, std::chrono::seconds(1),
                      [this] { return !pictures_.empty() || video_done_ || stop_; });
    ++outputs_;
    if (pictures_.empty()) {
      if (Probe()) REXLOG_INFO("[sf3 movie] no picture for output {}", outputs_);
      return false;
    }
    Picture picture = std::move(pictures_.front());
    pictures_.pop_front();
    changed_.notify_all();
    lock.unlock();
    if (picture.width != width || picture.height != height) return false;
    const size_t luma = size_t(width) * height, chroma = luma / 4;
    std::memcpy(y, picture.data.data(), luma);
    std::memcpy(u, picture.data.data() + luma, chroma);
    std::memcpy(v, picture.data.data() + luma + chroma, chroma);
    if (Probe() && (outputs_ % 150) == 1)
      REXLOG_INFO("[sf3 movie] output {}: picture at {} ms", outputs_, picture.ms);
    return true;
  }

  // Writes the next frames of audio over a packet of the guest's (big-endian float or 16-bit,
  // with its channel count); the frames FFmpeg has not got (its end) stay as the guest decoded
  // them.
  bool FillAudio(uint8_t* out, uint32_t frames, int bits, int channels) {
    const size_t want = size_t(frames) * size_t(channels);
    std::unique_lock lock(mutex_);
    changed_.wait_for(lock, std::chrono::seconds(1),
                      [&] { return samples_.size() >= want || audio_done_ || stop_; });
    if (channels != audio_channels_) {
      if (!channel_warned_)
        REXLOG_WARN("[sf3 movie] the voice has {} channels, FFmpeg {}: the game decodes the audio",
                    channels, audio_channels_);
      channel_warned_ = true;
      return false;
    }
    const size_t n = std::min(want, samples_.size());
    if (Probe()) Compare(out, n, bits);
    for (size_t i = 0; i < n; ++i) {
      const float v = std::clamp(samples_[i], -1.0f, 1.0f);  // as the game's decoder clips
      if (bits == 32) {
        const uint32_t w = std::byteswap(std::bit_cast<uint32_t>(v));
        std::memcpy(out + i * 4, &w, 4);
      } else {
        const int s = int(std::lrint(v * 32767.0f));
        const uint16_t w = std::byteswap(uint16_t(int16_t(s)));
        std::memcpy(out + i * 2, &w, 2);
      }
    }
    samples_.erase(samples_.begin(), samples_.begin() + ptrdiff_t(n));
    audio_frames_ += n / size_t(channels);
    changed_.notify_all();
    if (Probe() && n < want)
      REXLOG_INFO("[sf3 movie] audio: {} of {} frames at frame {}", n / size_t(channels), frames,
                  audio_frames_);
    return n != 0;
  }

 private:
  // With SF3_MOVIE_PROBE: how close the guest decoder's samples are to FFmpeg's (logged now and
  // then as the peak of each and the largest difference).
  void Compare(const uint8_t* out, size_t n, int bits) {
    for (size_t i = 0; i < n; ++i) {
      float guest;
      if (bits == 32) {
        uint32_t w;
        std::memcpy(&w, out + i * 4, 4);
        guest = std::bit_cast<float>(std::byteswap(w));
      } else {
        uint16_t w;
        std::memcpy(&w, out + i * 2, 2);
        guest = float(int16_t(std::byteswap(w))) / 32768.0f;
      }
      const float native = std::clamp(samples_[i], -1.0f, 1.0f);
      peak_guest_ = std::max(peak_guest_, std::abs(guest));
      peak_native_ = std::max(peak_native_, std::abs(native));
      diff_ = std::max(diff_, std::abs(guest - native));
    }
    if (++compares_ % 100 == 0) {
      REXLOG_INFO("[sf3 movie] audio at frame {}: peak guest {:.3f} native {:.3f}, max diff {:.4f}",
                  audio_frames_, peak_guest_, peak_native_, diff_);
      peak_guest_ = peak_native_ = diff_ = 0;
    }
  }
  float peak_guest_ = 0, peak_native_ = 0, diff_ = 0;
  unsigned compares_ = 0;

  static constexpr size_t kPicturesAhead = 6;
  static constexpr size_t kSamplesAhead = 2 * 48000 * 8;  // two seconds of up to 8 channels

  bool KeepPicture(const AVFrame* frame) {
    if (!frame) {
      std::lock_guard lock(mutex_);
      video_done_ = true;
      changed_.notify_all();
      return false;
    }
    if (frame->format != AV_PIX_FMT_YUV420P) return true;
    Picture picture;
    picture.ms = av_rescale_q(frame->best_effort_timestamp, video_.TimeBase(), AVRational{1, 1000});
    picture.width = frame->width;
    picture.height = frame->height;
    const int w = frame->width, h = frame->height;
    picture.data.resize(size_t(w) * h * 3 / 2);
    uint8_t* out = picture.data.data();
    for (int plane = 0; plane < 3; ++plane) {
      const int pw = plane ? w / 2 : w, ph = plane ? h / 2 : h;
      for (int row = 0; row < ph; ++row, out += pw)
        std::memcpy(out, frame->data[plane] + size_t(row) * frame->linesize[plane], size_t(pw));
    }
    std::unique_lock lock(mutex_);
    changed_.wait(lock, [this] { return pictures_.size() < kPicturesAhead || stop_; });
    if (stop_) return false;
    pictures_.push_back(std::move(picture));
    changed_.notify_all();
    return true;
  }

  // Keeps planar or packed float audio, interleaved.
  bool KeepAudio(const AVFrame* frame) {
    if (!frame) {
      std::lock_guard lock(mutex_);
      audio_done_ = true;
      changed_.notify_all();
      return false;
    }
    const int channels = frame->ch_layout.nb_channels;
    const bool planar = frame->format == AV_SAMPLE_FMT_FLTP;
    if ((!planar && frame->format != AV_SAMPLE_FMT_FLT) || channels < 1) return true;
    std::unique_lock lock(mutex_);
    if (audio_channels_ == 0) audio_channels_ = channels;
    if (channels != audio_channels_) return true;
    changed_.wait(lock, [this] { return samples_.size() < kSamplesAhead || stop_; });
    if (stop_) return false;
    for (int i = 0; i < frame->nb_samples; ++i) {
      for (int c = 0; c < channels; ++c) {
        const float* src = reinterpret_cast<const float*>(planar ? frame->extended_data[c]
                                                                 : frame->extended_data[0]);
        samples_.push_back(planar ? src[i] : src[i * channels + c]);
      }
    }
    changed_.notify_all();
    return true;
  }

  Stream video_, audio_;
  bool have_video_ = false, have_audio_ = false;
  int audio_channels_ = 0;
  bool channel_warned_ = false;

  std::mutex mutex_;
  std::condition_variable changed_;
  std::deque<Picture> pictures_;
  std::deque<float> samples_;
  bool stop_ = false, video_done_ = false, audio_done_ = false;
  unsigned outputs_ = 0;
  uint64_t audio_frames_ = 0;
};

std::mutex g_mutex;
std::shared_ptr<NativeMovie> g_movie;

std::shared_ptr<NativeMovie> Current() {
  std::lock_guard lock(g_mutex);
  return g_movie;
}

std::string GuestString(u8* base, uint32_t address) {
  std::string s;
  while (address && s.size() < 512) {
    const char c = char(Load8(base, address++));
    if (!c) break;
    s.push_back(c);
  }
  return s;
}

}  // namespace

// Create a player (device, params, out player).
REX_HOOK_RAW(sub_82414E28) {
  const uint32_t params = ctx.r4.u32;
  const uint32_t type = Load32(base, params);
  const uint32_t where = Load32(base, params + 0x20), size = Load32(base, params + 0x24);
  Origin origin;
  if (type == 1) origin.path = GuestString(base, where);
  if (type == 3) {
    origin.memory = base + where;
    origin.size = size;
  }
  __imp__sub_82414E28(ctx, base);
  if (!NativeEnabled() || int32_t(ctx.r3.u32) < 0) return;
  auto movie = std::make_shared<NativeMovie>();
  if ((type != 1 && type != 3) || !movie->Open(origin)) {
    REXLOG_WARN("[sf3 movie] a movie (type {}) FFmpeg cannot read: the game decodes it", type);
    movie.reset();
  }
  std::lock_guard lock(g_mutex);
  g_movie = std::move(movie);
}

// The player's release: its native decoders go too.
REX_HOOK_RAW(sub_824146C8) {
  __imp__sub_824146C8(ctx, base);
  std::shared_ptr<NativeMovie> old;
  {
    std::lock_guard lock(g_mutex);
    old = std::move(g_movie);
  }
}

// The video codec's macroblock decode: nothing to do while FFmpeg supplies the pictures.
REX_HOOK_RAW(sub_82499898) {
  if (auto movie = Current(); movie && movie->HasVideo()) {
    ctx.r3.u64 = 0;
    return;
  }
  __imp__sub_82499898(ctx, base);
}

// The video codec's GetOutput: the guest copy runs (it keeps the codec's bookkeeping), then the
// next FFmpeg picture replaces the pixels.
REX_HOOK_RAW(sub_82456698) {
  const uint32_t self = ctx.r3.u32, dst = ctx.r4.u32, out_size = ctx.r6.u32;
  __imp__sub_82456698(ctx, base);
  auto movie = Current();
  if (!movie || !movie->HasVideo() || int32_t(ctx.r3.u32) < 0 || Load32(base, out_size) == 0)
    return;
  const uint32_t state = Load32(base, self + 32);
  const int width = int(Load32(base, state + 32)), height = int(Load32(base, state + 36));
  const uint32_t luma = uint32_t(width) * uint32_t(height);
  movie->FillPicture(width, height, base + dst, base + dst + luma, base + dst + luma + luma / 4);
}

namespace sf3::movie {

bool ReplaceAudio(uint8_t* data, uint32_t bytes, int bits, int channels) {
  auto movie = Current();
  if (!movie || !movie->HasAudio() || (bits != 32 && bits != 16) || channels < 1) return false;
  return movie->FillAudio(data, bytes / uint32_t(bits / 8 * channels), bits, channels);
}

void Shutdown() {
  std::shared_ptr<NativeMovie> old;
  {
    std::lock_guard lock(g_mutex);
    old = std::move(g_movie);
  }
  if (old) REXLOG_INFO("[sf3 movie] the game stopped during a movie: closed it");
}

}  // namespace sf3::movie

#endif  // SF3_RETAIL
