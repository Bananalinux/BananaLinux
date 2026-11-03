// osk.c: the on-screen keyboard (osk.h). A computer's game asks for keys the handheld has none of (LOAD"*",8,1 on
// a C64, a ZX Spectrum's keyword entry), and a Bluetooth keyboard is not always there: F + B draws a keyboard over
// the game's own frame, the pad types. It draws into the core's picture at the core's resolution (a 5x7 pixel font,
// one panel-wide row of keys at a time), so the display's nearest-neighbour scaling keeps every key crisp.
#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>

#include "bf.h"
#include "osk.h"

#define COLS 10
typedef struct { const char* label; unsigned key; } osk_k;

// page 0: letters and digits
static const osk_k P0[] = {
    { "1", RETROK_1 }, { "2", RETROK_2 }, { "3", RETROK_3 }, { "4", RETROK_4 }, { "5", RETROK_5 },
    { "6", RETROK_6 }, { "7", RETROK_7 }, { "8", RETROK_8 }, { "9", RETROK_9 }, { "0", RETROK_0 },
    { "Q", RETROK_q }, { "W", RETROK_w }, { "E", RETROK_e }, { "R", RETROK_r }, { "T", RETROK_t },
    { "Y", RETROK_y }, { "U", RETROK_u }, { "I", RETROK_i }, { "O", RETROK_o }, { "P", RETROK_p },
    { "A", RETROK_a }, { "S", RETROK_s }, { "D", RETROK_d }, { "F", RETROK_f }, { "G", RETROK_g },
    { "H", RETROK_h }, { "J", RETROK_j }, { "K", RETROK_k }, { "L", RETROK_l }, { ";", RETROK_SEMICOLON },
    { "SHIFT", RETROK_LSHIFT }, { "Z", RETROK_z }, { "X", RETROK_x }, { "C", RETROK_c }, { "V", RETROK_v },
    { "B", RETROK_b }, { "N", RETROK_n }, { "M", RETROK_m }, { ",", RETROK_COMMA }, { "DEL", RETROK_BACKSPACE },
};
// page 1: symbols, the ones the games' loaders and keyword entry need
static const osk_k P1[] = {
    { "!", RETROK_EXCLAIM }, { "\"", RETROK_QUOTEDBL }, { "#", RETROK_HASH }, { "$", RETROK_DOLLAR }, { "%", 37 /* '%' (libretro skips the name) */ },
    { "&", RETROK_AMPERSAND }, { "'", RETROK_QUOTE }, { "(", RETROK_LEFTPAREN }, { ")", RETROK_RIGHTPAREN }, { "*", RETROK_ASTERISK },
    { "+", RETROK_PLUS }, { ",", RETROK_COMMA }, { "-", RETROK_MINUS }, { ".", RETROK_PERIOD }, { "/", RETROK_SLASH },
    { ":", RETROK_COLON }, { ";", RETROK_SEMICOLON }, { "<", RETROK_LESS }, { "=", RETROK_EQUALS }, { ">", RETROK_GREATER },
    { "[", RETROK_LEFTBRACKET }, { "]", RETROK_RIGHTBRACKET }, { "\\", RETROK_BACKSLASH }, { "|", RETROK_BAR }, { "~", RETROK_TILDE },
    { "^", RETROK_CARET }, { "_", RETROK_UNDERSCORE }, { "@", RETROK_AT }, { "?", RETROK_QUESTION }, { "{", RETROK_LEFTBRACE },
    { "SPACE", RETROK_SPACE }, { "RETURN", RETROK_RETURN }, { "DEL", RETROK_BACKSPACE }, { "ESC", RETROK_ESCAPE }, { "SHIFT", RETROK_LSHIFT },
    { "CLR", RETROK_HOME }, { "TAB", RETROK_TAB }, { "CTRL", RETROK_LCTRL }, { "}", RETROK_RIGHTBRACE }, { "F1", RETROK_F1 },
};
// page 2: the keys a game uses while it plays (F1/F3 on a C64, the arrows, RUN/STOP)
static const osk_k P2[] = {
    { "F1", RETROK_F1 }, { "F2", RETROK_F2 }, { "F3", RETROK_F3 }, { "F4", RETROK_F4 }, { "F5", RETROK_F5 },
    { "F6", RETROK_F6 }, { "F7", RETROK_F7 }, { "F8", RETROK_F8 }, { "F9", RETROK_F9 }, { "F10", RETROK_F10 },
    { "HOME", RETROK_HOME }, { "CLR", RETROK_END }, { "PGUP", RETROK_PAGEUP }, { "PGDN", RETROK_PAGEDOWN }, { "TAB", RETROK_TAB },
    { "INS", RETROK_INSERT }, { "CAPS", RETROK_CAPSLOCK }, { "RUN", RETROK_ESCAPE }, { "STOP", RETROK_PAUSE }, { "ESC", RETROK_ESCAPE },
    { "RETURN", RETROK_RETURN }, { "SPACE", RETROK_SPACE }, { "DEL", RETROK_BACKSPACE }, { "SHIFT", RETROK_LSHIFT }, { "CTRL", RETROK_LCTRL },
    { "LEFT", RETROK_LEFT }, { "RIGHT", RETROK_RIGHT }, { "UP", RETROK_UP }, { "DOWN", RETROK_DOWN }, { "F11", RETROK_F11 },
};
static const struct { const char* name; const osk_k* k; int rows; } PAGES[] = {
    { "letters", P0, 4 }, { "symbols", P1, 4 }, { "keys", P2, 3 },
};
#define NPAGES ((int)(sizeof PAGES / sizeof PAGES[0]))

static bool on;
static int page, cx, cy;
static char typed[48];
static unsigned pend_key;   // the key pressed, released a few frames later (the core sees a press, not a blur)
static double pend_at;

// ---- a 5x7 pixel font, one byte a column (bit 0 the top row), as the pixel-art menus use --------------------------
static const char CHARS[] = " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`{|}~";
static const unsigned char GLYPHS[][5] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x5F, 0x00, 0x00 }, { 0x00, 0x07, 0x00, 0x07, 0x00 },
    { 0x14, 0x7F, 0x14, 0x7F, 0x14 }, { 0x24, 0x2A, 0x7F, 0x2A, 0x12 }, { 0x23, 0x13, 0x08, 0x64, 0x62 },
    { 0x36, 0x49, 0x55, 0x22, 0x50 }, { 0x00, 0x05, 0x03, 0x00, 0x00 }, { 0x00, 0x1C, 0x22, 0x41, 0x00 },
    { 0x00, 0x41, 0x22, 0x1C, 0x00 }, { 0x14, 0x08, 0x3E, 0x08, 0x14 }, { 0x08, 0x08, 0x3E, 0x08, 0x08 },
    { 0x00, 0x50, 0x30, 0x00, 0x00 }, { 0x08, 0x08, 0x08, 0x08, 0x08 }, { 0x00, 0x60, 0x60, 0x00, 0x00 },
    { 0x20, 0x10, 0x08, 0x04, 0x02 }, { 0x3E, 0x51, 0x49, 0x45, 0x3E }, { 0x00, 0x42, 0x7F, 0x40, 0x00 },
    { 0x42, 0x61, 0x51, 0x49, 0x46 }, { 0x21, 0x41, 0x45, 0x4B, 0x31 }, { 0x18, 0x14, 0x12, 0x7F, 0x10 },
    { 0x27, 0x45, 0x45, 0x45, 0x39 }, { 0x3C, 0x4A, 0x49, 0x49, 0x30 }, { 0x01, 0x71, 0x09, 0x05, 0x03 },
    { 0x36, 0x49, 0x49, 0x49, 0x36 }, { 0x06, 0x49, 0x49, 0x29, 0x1E }, { 0x00, 0x36, 0x36, 0x00, 0x00 },
    { 0x00, 0x56, 0x36, 0x00, 0x00 }, { 0x08, 0x14, 0x22, 0x41, 0x00 }, { 0x14, 0x14, 0x14, 0x14, 0x14 },
    { 0x00, 0x41, 0x22, 0x14, 0x08 }, { 0x02, 0x01, 0x51, 0x09, 0x06 }, { 0x32, 0x49, 0x79, 0x41, 0x3E },
    { 0x7E, 0x11, 0x11, 0x11, 0x7E }, { 0x7F, 0x49, 0x49, 0x49, 0x36 }, { 0x3E, 0x41, 0x41, 0x41, 0x22 },
    { 0x7F, 0x41, 0x41, 0x22, 0x1C }, { 0x7F, 0x49, 0x49, 0x49, 0x41 }, { 0x7F, 0x09, 0x09, 0x09, 0x01 },
    { 0x3E, 0x41, 0x49, 0x49, 0x7A }, { 0x7F, 0x08, 0x08, 0x08, 0x7F }, { 0x00, 0x41, 0x7F, 0x41, 0x00 },
    { 0x20, 0x40, 0x41, 0x3F, 0x01 }, { 0x7F, 0x08, 0x14, 0x22, 0x41 }, { 0x7F, 0x40, 0x40, 0x40, 0x40 },
    { 0x7F, 0x02, 0x0C, 0x02, 0x7F }, { 0x7F, 0x04, 0x08, 0x10, 0x7F }, { 0x3E, 0x41, 0x41, 0x41, 0x3E },
    { 0x7F, 0x09, 0x09, 0x09, 0x06 }, { 0x3E, 0x41, 0x51, 0x21, 0x5E }, { 0x7F, 0x09, 0x19, 0x29, 0x46 },
    { 0x46, 0x49, 0x49, 0x49, 0x31 }, { 0x01, 0x01, 0x7F, 0x01, 0x01 }, { 0x3F, 0x40, 0x40, 0x40, 0x3F },
    { 0x1F, 0x20, 0x40, 0x20, 0x1F }, { 0x3F, 0x40, 0x38, 0x40, 0x3F }, { 0x63, 0x14, 0x08, 0x14, 0x63 },
    { 0x07, 0x08, 0x70, 0x08, 0x07 }, { 0x61, 0x51, 0x49, 0x45, 0x43 }, { 0x00, 0x7F, 0x41, 0x41, 0x00 },
    { 0x02, 0x04, 0x08, 0x10, 0x20 }, { 0x00, 0x41, 0x41, 0x7F, 0x00 }, { 0x04, 0x02, 0x01, 0x02, 0x04 },
    { 0x40, 0x40, 0x40, 0x40, 0x40 }, { 0x00, 0x01, 0x02, 0x04, 0x00 }, { 0x00, 0x08, 0x36, 0x41, 0x00 },
    { 0x00, 0x00, 0x7F, 0x00, 0x00 }, { 0x00, 0x41, 0x36, 0x08, 0x00 }, { 0x08, 0x04, 0x08, 0x10, 0x08 },
};
#define NGLYPHS ((int)(sizeof GLYPHS / sizeof GLYPHS[0]))

static const unsigned char* glyph(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    const char* p = strchr(CHARS, c);
    if (!p || p - CHARS >= NGLYPHS) return GLYPHS[0];
    return GLYPHS[p - CHARS];
}

// ---- pixels: the two formats main.c hands the picture over in (RGB565, or XRGB8888 with a shader) -----------------
typedef struct { uint8_t* p; int pitch, w, h, fmt; } draw;
static void px(const draw* d, int x, int y, uint32_t rgb)
{
    if (x < 0 || y < 0 || x >= d->w || y >= d->h) return;
    if (d->fmt == RETRO_PIXEL_FORMAT_XRGB8888) ((uint32_t*)(d->p + (size_t)y * d->pitch))[x] = 0xff000000u | rgb;
    else ((uint16_t*)(d->p + (size_t)y * d->pitch))[x] = (uint16_t)((((rgb >> 19) & 0x1f) << 11) | (((rgb >> 10) & 0x3f) << 5) | ((rgb >> 3) & 0x1f));
}
static void rect(const draw* d, int x0, int y0, int x1, int y1, uint32_t rgb)
{
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) px(d, x, y, rgb);
}
static int text_w(const char* t, int s) { int n = (int)strlen(t); return n ? n * 6 * s - s : 0; }
static void text(const draw* d, const char* t, int x, int y, int s, uint32_t rgb)
{
    for (; *t; t++, x += 6 * s) {
        const unsigned char* g = glyph(*t);
        for (int c = 0; c < 5; c++)
            for (int r = 0; r < 7; r++)
                if (g[c] >> r & 1)
                    for (int a = 0; a < s; a++) for (int b = 0; b < s; b++) px(d, x + c * s + a, y + r * s + b, rgb);
    }
}

// ---- the drawing -------------------------------------------------------------------------------------------------
void bf_osk_draw(void* picture, int pitch_bytes, int w, int h, int fmt)
{
    if (!on || w < 80 || h < 60) return;
    const int s = w >= 560 ? 2 : 1;                    // the font's scale: 1x under a 640-wide picture
    const int rows = PAGES[page].rows;
    const int panel = h * 55 / 100;
    const int y0 = h - panel, hdr = 9 * s + 2;
    const int kw = w / COLS, kh = (panel - hdr) / rows;
    if (kw < 8 || kh < 8) return;
    draw d = { (uint8_t*)picture, pitch_bytes, w, h, fmt };
    const uint32_t BG = 0x10161a, KEY = 0x2a343b, EDGE = 0x0a0e10, LIGHT = 0xf2f4f5, MUTED = 0x9fb0bd, SEL = 0xe8a33d, SELTX = 0x14181c;

    rect(&d, 0, y0, w, h, BG);
    // the header: the page and what has been typed
    char head[80];
    snprintf(head, sizeof head, "%s%s%s", PAGES[page].name, typed[0] ? "  " : "", typed);
    text(&d, head, 2 * s, y0 + 1, s, MUTED);
    rect(&d, 0, y0 + hdr - 1, w, y0 + hdr, EDGE);

    for (int r = 0; r < rows; r++)
        for (int c = 0; c < COLS; c++) {
            const osk_k* k = &PAGES[page].k[r * COLS + c];
            const int x0 = c * kw + 2, x1 = (c + 1) * kw - 2;
            const int ky0 = y0 + hdr + r * kh + 2, ky1 = y0 + hdr + (r + 1) * kh - 2;
            const bool sel = r == cy && c == cx;
            rect(&d, x0, ky0, x1, ky1, sel ? SEL : EDGE);
            rect(&d, x0 + 1, ky0 + 1, x1 - 1, ky1 - 1, sel ? SEL : KEY);
            const int tw = text_w(k->label, s), tx = x0 + (x1 - x0 - tw) / 2;
            const int ty = ky0 + ((ky1 - ky0) - 7 * s) / 2;
            text(&d, k->label, tx, ty, s, sel ? SELTX : LIGHT);
        }
}

// ---- the state ---------------------------------------------------------------------------------------------------
void bf_osk_close(void)
{
    if (pend_key) { bf_core_key(false, pend_key, 0); pend_key = 0; }
    on = false;
    typed[0] = 0;
}
bool bf_osk_active(void) { return on; }
void bf_osk_toggle(void)
{
    if (on) { bf_osk_close(); bf_log("osk: closed"); return; }
    on = true; page = 0; cx = cy = 0; typed[0] = 0;
    bf_log("osk: open (%s)", bf_core_has_keyboard() ? "the core wants keys" : "the core may poll RETRO_DEVICE_KEYBOARD");
}
void bf_osk_tick(void)
{
    if (pend_key && bf_now_ms() >= pend_at) { bf_core_key(false, pend_key, 0); pend_key = 0; }
}

static void type_key(unsigned k)
{
    if (pend_key) { bf_core_key(false, pend_key, 0); pend_key = 0; }
    bf_core_key(true, k, 0);
    pend_key = k;
    pend_at = bf_now_ms() + 70;   // (4 frames at 60 Hz: the core's matrix scan sees the press)
    const size_t n = strlen(typed);
    if (k == RETROK_BACKSPACE) { if (n) typed[n - 1] = 0; }
    else if (k == RETROK_RETURN || k == RETROK_ESCAPE) typed[0] = 0;
    else if (n < sizeof typed - 2 && k >= 32 && k < 127) { typed[n] = (char)k; typed[n + 1] = 0; }
}

bool bf_osk_input(int id, bool down)
{
    if (!on) return false;
    if (!down) return true;   // (the pad's releases: the game doesn't need them either)
    const int rows = PAGES[page].rows;
    switch (id) {
    case RETRO_DEVICE_ID_JOYPAD_UP: if (--cy < 0) cy = rows - 1; break;
    case RETRO_DEVICE_ID_JOYPAD_DOWN: if (++cy >= rows) cy = 0; break;
    case RETRO_DEVICE_ID_JOYPAD_LEFT: if (--cx < 0) cx = COLS - 1; break;
    case RETRO_DEVICE_ID_JOYPAD_RIGHT: if (++cx >= COLS) cx = 0; break;
    case RETRO_DEVICE_ID_JOYPAD_L: page = (page + NPAGES - 1) % NPAGES; if (cy >= PAGES[page].rows) cy = PAGES[page].rows - 1; break;
    case RETRO_DEVICE_ID_JOYPAD_R: page = (page + 1) % NPAGES; if (cy >= PAGES[page].rows) cy = PAGES[page].rows - 1; break;
    case RETRO_DEVICE_ID_JOYPAD_Y: page = (page + 1) % NPAGES; if (cy >= PAGES[page].rows) cy = PAGES[page].rows - 1; break;
    case RETRO_DEVICE_ID_JOYPAD_A: type_key(PAGES[page].k[cy * COLS + cx].key); break;
    case RETRO_DEVICE_ID_JOYPAD_X: type_key(RETROK_BACKSPACE); break;
    case RETRO_DEVICE_ID_JOYPAD_START: type_key(RETROK_RETURN); break;
    case RETRO_DEVICE_ID_JOYPAD_SELECT: type_key(RETROK_ESCAPE); break;
    case RETRO_DEVICE_ID_JOYPAD_B: bf_osk_close(); break;
    default: break;
    }
    return true;
}
