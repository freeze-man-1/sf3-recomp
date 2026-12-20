// sf3 - movie video and audio decoded natively with FFmpeg (sf3_movie.cpp).
#pragma once

#include <cstdint>

namespace sf3::movie {

// Replaces a packet the movie player submits to its audio voice (big-endian samples, bits 32
// for float or 16 for signed, interleaved by the voice's channel count) with the next audio
// FFmpeg decoded, when a native movie with audio plays. Returns false when it changed nothing.
bool ReplaceAudio(uint8_t* data, uint32_t bytes, int bits, int channels);

// Closes the movie that is open, if any: stops its decoder threads and closes its file. Called
// when the game stops (Sf3App::OnStop), while the title's file system still exists; left to
// static teardown, the file's close ran after the file system was gone and crashed the exit of a
// window closed during a movie.
void Shutdown();

}  // namespace sf3::movie
