// osk.h: BananaFront's on-screen keyboard, for the emulated computers whose games want keys (the Commodore 64
// through VICE, the ZX Spectrum through Fuse). F + B opens and closes it; the pad moves, A types the key, B closes,
// X deletes, Y or L/R change the page, START is Return and SELECT Escape. A USB or Bluetooth keyboard types
// straight into the game instead (input.c), the on-screen one being what the handheld itself has.
#pragma once
#include <stdbool.h>
#include <stdint.h>

void bf_osk_toggle(void);
bool bf_osk_active(void);
void bf_osk_close(void);
void bf_osk_tick(void);                        // the key's release, a few frames after its press
bool bf_osk_input(int joypad_id, bool down);   // true: the button was the keyboard's, the game doesn't see it
// the keyboard over the game's own frame (the core's picture, before it goes to the panel): the bottom half, drawn
// with a small pixel font so it keeps its size on the panel whatever the core's resolution
void bf_osk_draw(void* px, int pitch_bytes, int w, int h, int fmt);
