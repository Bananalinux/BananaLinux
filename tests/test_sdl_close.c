// video_sdl.c: the compositor closing the window ends the game as the menu's Quit does (the automatic state kept), from
// the game's loop (bf_video_events) and with the menu up (menu_host.c's poll_ev, which then closes the menu); other
// events don't. menu_host.c is built into the test (poll_ev is static); the linker drops the parts not called here.
//   make test-sdl
#include <SDL.h>

#include "../src/menu_host.c"

static int quits, nosaves;
void bf_quit(bool nosave) { quits++; nosaves += nosave; }
bool bf_quitting(void) { return quits > 0; }
int bf_input_fds(int* fds, int max) { (void)fds; (void)max; return 0; }
void bf_input_read(int fd) { (void)fd; }
bool bf_input_raw_take(int* code, int* value) { (void)code; (void)value; return false; }
void bf_commands_poll(void) {}
void frontend_paused(void) {}
void bf_cpugov_ff_end(void) {}
void bf_cpugov_tick(void) {}

static int fails = 0;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static void push(Uint32 type) { SDL_Event e; SDL_zero(e); e.type = type; SDL_PushEvent(&e); }
static void tick(void)
{
    struct pollfd p = { bf_video_fd(), POLLIN, 0 };
    CHECK(poll(&p, 1, 1000) == 1);
    bf_video_events();
}

int main(void)
{
    bmenu_ev ev = { 0 };
    CHECK(bf_video_open(NULL));
    push(SDL_KEYDOWN);
    tick();
    CHECK(quits == 0);
    push(SDL_QUIT);
    tick();
    CHECK(quits == 1);

    quits = 0;
    next_service = 0;
    CHECK(poll_ev(NULL, &ev) == 0);
    push(SDL_QUIT);
    next_service = 0;
    CHECK(poll_ev(NULL, &ev) == 1);
    CHECK(quits == 1);
    CHECK(ev.key == BM_START && ev.down);
    CHECK(nosaves == 0);
    bf_video_close();
    if (fails) { fprintf(stderr, "%d failed\n", fails); return 1; }
    printf("SDL window close tests passed\n");
    return 0;
}
