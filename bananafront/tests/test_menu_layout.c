// The single-panel menu fits both 4:3 panels and the RG DDS's wider game screen.
#include "menu.c"

int ra_progress(unsigned* unlocked, unsigned* total) { *unlocked = *total = 0; return 0; }
int ra_recent(ra_recent_t* out, int max) { (void)out; (void)max; return 0; }
int ra_popup_take(char* l1, int n1, char* l2, int n2, char* badge, int nb, uint32_t* accent, int* ms)
{
    (void)l1; (void)n1; (void)l2; (void)n2; (void)badge; (void)nb; (void)accent; (void)ms; return 0;
}

static int width, height, fails;
static uint32_t* panel;
static int fake_canvas(void* ctx, int i, uint32_t** px, int* pitch, int* w, int* h)
{
    (void)ctx;
    if (i == 0) return -1;
    *px = panel; *pitch = width * 4; *w = width; *h = height;
    return 0;
}
static void fake_show(void* ctx, int i, int k) { (void)ctx; (void)i; (void)k; }
static int hotkey(void* ctx, int i, const char** keys, const char** what)
{
    (void)ctx; (void)i; (void)keys; (void)what; return 0;
}
static int opt_count(void* ctx) { (void)ctx; return 2; }
static const char* opt_label(void* ctx, int i) { (void)ctx; return i ? "Picture size" : "Shader"; }
static const char* opt_value(void* ctx, int i, int v) { (void)ctx; (void)i; (void)v; return "Off"; }
static int opt_get(void* ctx, int i) { (void)ctx; (void)i; return 0; }

static void check(int ok, const char* what)
{
    printf("%s %dx%d %s\n", ok ? "ok  " : "FAIL", width, height, what);
    if (!ok) fails++;
}
static int inside(rect r)
{
    return r.x0 >= 0 && r.y0 >= 0 && r.x1 <= width && r.y1 <= height && r.x0 < r.x1 && r.y0 < r.y1;
}
static void preview(const char* page)
{
    const char* prefix = getenv("BANANA_MENU_PREVIEW");
    if (!prefix || !*prefix) return;
    char path[1024];
    if (snprintf(path, sizeof path, "%s-%dx%d-%s.ppm", prefix, width, height, page) >= (int)sizeof path) { fails++; return; }
    FILE* f = fopen(path, "wb");
    if (!f) { perror(path); fails++; return; }
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    for (int i = 0; i < width * height; i++) {
        uint32_t p = panel[i];
        unsigned char rgb[3] = { p >> 16, p >> 8, p };
        if (fwrite(rgb, 1, sizeof rgb, f) != sizeof rgb) { fails++; break; }
    }
    if (fclose(f)) { perror(path); fails++; }
}
static void run_size(int w, int h)
{
    width = w; height = h;
    panel = calloc((size_t)w * h, sizeof *panel);
    if (!panel) { perror("calloc"); fails++; return; }
    H = (bmenu_host){ .canvas = fake_canvas, .show = fake_show, .hotkey = hotkey,
                      .opt_count = opt_count, .opt_label = opt_label, .opt_value_name = opt_value, .opt_get = opt_get };
    inited = single = 0;
    if (!setup()) { check(0, "menu setup"); free(panel); return; }
    snprintf(gtitle, sizeof gtitle, "Pokemon Red Version");
    bri = 80; vol = 50; sel_main = sel_slot = sel_set = 0;
    make_rows();

    scr = SC_MAIN;
    draw_bottom(); show(1);
    int tiles_fit = 1;
    for (int i = 0; i < 6; i++) tiles_fit &= inside(R_TILE[i]);
    check(tiles_fit && inside(R_MBRI) && inside(R_FOOT_L) && inside(R_FOOT_R) && inside(R_KEYS),
          "main page controls fit");
    check(R_TILE[3].y1 <= R_MBRI.y0 && R_MBRI.y1 < R_FOOT_L.y0 &&
          R_FOOT_L.x1 < R_KEYS.x0 && R_KEYS.x1 < R_FOOT_R.x0, "main page controls do not overlap");
    check(R_TILE[0].x0 < w / 10 && R_TILE[2].x1 > w * 9 / 10, "tiles use the panel width");
    preview("main");

    scr = SC_SAVE;
    draw_bottom();
    int slots_fit = 1;
    for (int i = 0; i < NSLOT; i++) slots_fit &= inside(R_SLOT[i]) && R_SLOT[i].y1 < R_FOOT_L.y0;
    check(slots_fit, "save slots fit above the footer");
    tap((R_SLOT[7].x0 + R_SLOT[7].x1) / 2, (R_SLOT[7].y0 + R_SLOT[7].y1) / 2);
    check(sel_slot == 7, "slot hit testing follows the layout");

    scr = SC_SET;
    draw_bottom(); show(1);
    int rows_fit = 1;
    for (int i = 0; i < nrows; i++) rows_fit &= inside(R_ROW[i]) && R_ROW[i].y1 < R_FOOT_L.y0;
    check(rows_fit, "quick settings rows fit above the footer");
    preview("settings");

    free(CV[0].px); free(CV[1].px); free(bgtop); free(panel);
    CV[0].px = CV[1].px = bgtop = panel = NULL;
}
int main(void)
{
    const char* fonts = getenv("BANANA_RNDS_FONTS");
    if (!fonts || !*fonts) fonts = "/usr/share/banana/rnds/fonts";
    char med[512], reg[512];
    snprintf(med, sizeof med, "%s/PixelifySans-Medium.ttf", fonts);
    snprintf(reg, sizeof reg, "%s/PixelifySans-Regular.ttf", fonts);
    if (access(med, R_OK) || access(reg, R_OK)) { fprintf(stderr, "missing menu fonts in %s\n", fonts); return 1; }
    setenv("BANANAFRONT_MENU_FONT", med, 1);
    setenv("BANANAFRONT_MENU_FONT_REG", reg, 1);
    setenv("BANANA_LANGUAGE", "en", 1);
    setenv("BANANA_LANG_DIR", "/nonexistent", 1);
    run_size(640, 480);
    run_size(1024, 768);
    run_size(960, 720);
    run_size(1200, 720);
    return fails ? 1 : 0;
}
