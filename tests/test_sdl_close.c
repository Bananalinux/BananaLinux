// video_sdl.c: the compositor closing the window ends the game as the menu's Quit does (the automatic state kept), from
// the game's loop (bf_video_events) and with the menu up (bf_video_idle); other events don't.
//   make test-sdl
#include <poll.h>

#include "../src/video_sdl.c"

static int quits, nosaves;
void bf_quit(bool nosave) { quits++; nosaves += nosave; }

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
    CHECK(bf_video_open(NULL));
    push(SDL_KEYDOWN);
    tick();
    bf_video_idle();
    CHECK(quits == 0);
    push(SDL_QUIT);
    tick();
    CHECK(quits == 1);
    push(SDL_QUIT);
    bf_video_idle();
    CHECK(quits == 2);
    CHECK(nosaves == 0);
    bf_video_close();
    if (fails) { fprintf(stderr, "%d failed\n", fails); return 1; }
    printf("SDL window close tests passed\n");
    return 0;
}
