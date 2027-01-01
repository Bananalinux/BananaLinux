#include "menu.c"
#include <assert.h>

extern int banana_level_draw(uint32_t *px, int pitch, int w, int h, int brightness, int percent,
                             long long elapsed, long long remaining);

int main(int argc, char **argv) {
    assert(argc == 2);
    assert(fonts_ready());
    assert(ac_light == strtoul(argv[1], NULL, 16));
    for (int width = 640; width <= 960; width += 320) {
        int height = width * 3 / 4, pitch = width + 3;
        size_t bytes = (size_t)pitch * height * sizeof(uint32_t);
        uint32_t *actual = calloc(1, bytes), *expected = calloc(1, bytes);
        assert(actual && expected);
        for (int kind = 0; kind <= 1; kind++) {
            for (int percent = 0; percent <= 100; percent += 50) {
                for (int phase = 0; phase < 3; phase++) {
                    long long elapsed = phase == 0 ? 80 : 200;
                    long long remaining = phase == 2 ? 80 : 1000;
                    memset(actual, 0, bytes);
                    memset(expected, 0, bytes);
                    assert(banana_level_draw(actual, pitch, width, height, kind, percent,
                                             elapsed, remaining));
                    float sc = width / 640.0f;
                    canvas probe = { 0, width, height, sc }, *c = &probe;
                    int pw = S(310), ph = S(42), y = S(4);
                    ov_kind = kind; ov_pct = percent;
                    assert(ov_make(&OV, pw, ph, (width - pw) / 2, y, sc, ov_draw_level));
                    bmenu_ov_argb = 1;
                    ov_blit(&OV, expected, pitch, height, ov_slide(0, -elapsed, remaining, y + ph));
                    assert(memcmp(actual, expected, bytes) == 0);
                    if (percent && phase == 1) {
                        int found = 0;
                        for (int i = 0; i < pitch * height; i++)
                            if (actual[i] == (0xff000000u | ac_light)) found = 1;
                        assert(found);
                    }
                }
            }
        }
        free(actual);
        free(expected);
    }
    puts("azahar-level-test: passed");
    return 0;
}
