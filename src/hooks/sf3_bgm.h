// sf3 - the background music player (sf3_bgm.cpp).
#pragma once

namespace sf3::bgm {

/**
 * Stops the music for good: joins the decode thread and closes the SDL audio stream, whose callback
 * points at the player. Called when the game stops, while SDL is still running; left to static
 * teardown the callback could run on the destroyed player.
 */
void Shutdown();

}  // namespace sf3::bgm
