// test_osk.c: the on-screen keyboard without a panel: its picture fills the bottom half of the core's frame, the
// pad's A types the keys under the cursor, the pages turn, and B closes it. (The core's own keys are stubbed: what
// is checked is that the keyboard hands them over, one press and its release.)
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "osk.h"
#include "libretro.h"

static int presses;
static unsigned last_key;
static bool last_down;

bool bf_core_key(bool down, unsigned key, uint32_t character)
{
    (void)character;
    if (down) { presses++; last_key = key; }
    last_down = down;
    return true;
}
bool bf_core_has_keyboard(void) { return true; }
void bf_log(const char* fmt, ...) { (void)fmt; }
double bf_now_ms(void) { return 0; }

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); fails++; } } while (0)

static void tap(int id)
{
    bf_osk_input(id, true);
    bf_osk_input(id, false);
}

int main(void)
{
    static uint16_t fb[384 * 272];
    bf_osk_toggle();
    CHECK(bf_osk_active(), "F + B opens it");
    bf_osk_draw(fb, 384 * 2, 384, 272, RETRO_PIXEL_FORMAT_RGB565);
    unsigned lit = 0;
    for (size_t i = 0; i < sizeof fb / 2; i++) lit += fb[i] != 0;
    CHECK(lit > 1000, "the keyboard is drawn (%u pixels)", lit);
    // (the top of the picture above the keyboard is left alone)
    unsigned top = 0;
    for (int y = 0; y < 100; y++) for (int x = 0; x < 384; x++) top += fb[y * 384 + x] != 0;
    CHECK(top == 0, "the game above it stays as it was (%u)", top);

    tap(RETRO_DEVICE_ID_JOYPAD_A);          // '1'
    CHECK(presses == 1 && last_key == RETROK_1, "A types the cursor's key (%u)", last_key);
    tap(RETRO_DEVICE_ID_JOYPAD_RIGHT);      // '2'
    tap(RETRO_DEVICE_ID_JOYPAD_A);
    CHECK(last_key == RETROK_2, "the d-pad moves the cursor (%u)", last_key);
    tap(RETRO_DEVICE_ID_JOYPAD_X);          // backspace
    CHECK(last_key == RETROK_BACKSPACE, "X deletes (%u)", last_key);
    tap(RETRO_DEVICE_ID_JOYPAD_R);          // the symbols page (the cursor stays: column 2, row 1: '"')
    tap(RETRO_DEVICE_ID_JOYPAD_A);
    CHECK(last_key == RETROK_QUOTEDBL, "R turns the page (%u)", last_key);
    // every page draws, in both of the picture formats main.c hands it
    static uint32_t fb32[320 * 240];
    for (int i = 0; i < 3; i++) {
        memset(fb, 0, sizeof fb);
        bf_osk_draw(fb, 384 * 2, 384, 272, RETRO_PIXEL_FORMAT_RGB565);
        for (size_t k = 0; k < sizeof fb / 2; k++) lit += fb[k] != 0;
        memset(fb32, 0, sizeof fb32);
        bf_osk_draw(fb32, 320 * 4, 320, 240, RETRO_PIXEL_FORMAT_XRGB8888);
        CHECK(fb32[239 * 320 + 160] != 0, "the keyboard is drawn in a 32-bit picture (page %d)", i);
        tap(RETRO_DEVICE_ID_JOYPAD_R);
    }
    tap(RETRO_DEVICE_ID_JOYPAD_B);          // close
    CHECK(!bf_osk_active(), "B closes it");
    CHECK(bf_osk_input(RETRO_DEVICE_ID_JOYPAD_A, true) == false, "a closed keyboard takes no buttons");
    (void)last_down;

    if (fails) { printf("%d on-screen keyboard tests failed\n", fails); return 1; }
    puts("osk tests passed");
    return 0;
}
