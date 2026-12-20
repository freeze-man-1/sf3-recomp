// sf3 - native output for the engine's sound voices: the one-shot voices (sound effects) and the
// wave bank streamer's two voices (voice lines from MEDIA\Voice\VoiceBank.xwb).
//
// The engine plays each effect as a whole WAV on its own XAudio source voice (Sf3Wave_CreateVoice,
// Sf3Voice_Play / Stop / Update / SetVolume / Release in sf3_sound.cpp), and streams voice lines
// in 2 KB packets on two more (Sf3WaveBankVoice_Setup / Start / Finish, Sf3WaveBank_VoiceThread).
// With native output those functions hand the samples to this mixer instead, which plays them
// through SDL3 next to the music, and give the engine a handle in place of the XAudio voice.
// The movie player's voice is native too: sf3_xaudio.cpp hooks XAudio's source voice API and
// makes a streaming voice for it, whose packet callbacks run on a guest thread of its own
// (WaitCallback, PopCallback). XAudio is then not connected to the audio driver at all; the music
// plays through SDL3 on its own (sf3_bgm.cpp).
//
// SF3_SFX_OUTPUT=xaudio keeps the XAudio voices.
#pragma once

#include <cstdint>

namespace sf3::sfx {

/** True when the engine's voices play through this mixer. */
bool Enabled();

/** True for a handle Create or CreateStream returned (below 0x01000000: no guest object). */
inline bool IsHandle(uint32_t handle) { return (handle & 0xFFFF0000u) == 0x00F50000u; }

/**
 * Makes a stopped one-shot voice from a whole wave of big-endian 16-bit PCM, as the engine leaves
 * it in guest memory. Only channel 0 is played, at full level on every speaker, as the engine's
 * output map does.
 *
 * @return The handle, or 0 when the wave cannot be played.
 */
uint32_t Create(const uint8_t* samples, uint32_t bytes, uint32_t channels, uint32_t rate);

/**
 * Makes a stopped streaming voice for packets of big-endian samples: bits 8 (unsigned), 16 or
 * 32 (float). One channel plays on the front left and right, two on one each (XAudio's default
 * map for a voice without one).
 *
 * @return The handle, or 0.
 */
uint32_t CreateStream(uint32_t channels, uint32_t rate, int bits, uint32_t callback = 0,
                      uint32_t callback_context = 0);

/**
 * The next packet played by a voice with a callback: the guest function and the two words it gets
 * a pointer to (the voice's callback context, the packet's context).
 */
bool PopCallback(uint32_t* callback, uint32_t* voice_context, uint32_t* packet_context);
/** Waits up to timeout_ms for a played packet whose callback has not run; true if there is one. */
bool WaitCallback(uint32_t timeout_ms);
/** After the queued packets the voice stops (XAudio's discontinuity). */
void EndOfStream(uint32_t handle);
/** Source samples played since the voice was made or flushed. */
uint32_t Position(uint32_t handle);
/** True from Start until Stop, or until the queue drains after EndOfStream. */
bool Running(uint32_t handle);
void AddRef(uint32_t handle);
/** Changes a streaming voice's sample format (bits 8, 16 or 32 float), channels and rate. */
void SetFormat(uint32_t handle, int bits, uint32_t channels, uint32_t rate);

/** Queues a packet of a streaming voice, read from data as it plays; context comes back from
 * PopDone or the callback. */
void Submit(uint32_t handle, const uint8_t* data, uint32_t bytes, uint32_t context);
/** Drops the queued packets of a streaming voice without reporting them. */
void Flush(uint32_t handle);
/** The context of the oldest packet played to the end and not yet popped. */
bool PopDone(uint32_t handle, uint32_t* context);

void Start(uint32_t handle);
void Stop(uint32_t handle);
void SetVolume(uint32_t handle, float volume);
/** For a one-shot voice: true from Start until the last sample has been played or Stop. */
bool Playing(uint32_t handle);
/** Drops a reference; the voice goes with the last. */
void Release(uint32_t handle);

/**
 * Stops mixing for good: from its return the audio thread reads no voice's samples, which are in
 * guest memory. Called when the game stops, before the title's memory is released.
 */
void Shutdown();

}  // namespace sf3::sfx
