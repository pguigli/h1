/* The grid PRESETS shows, on the core alone. Run by tests/run_tests.sh.
 *
 *   With the instrument's name (PRESETS turned, the start, HOME), a grid at the top shows all sixteen instruments
 *   in PRESETS' order, two letters each, the one in hand filled, the others outlined; it goes with the name, makes
 *   way for the knob strip when a knob turns, and sits under the strip when that is pinned. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/internal.h"
#include "../core/h1.h"

static uint32_t ms;
static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

static void go(int msec)
{
    static int32_t out[512];
    int blocks = msec * 441 / 2560 + 1, i;
    for (i = 0; i < blocks; i++) {
        h1_render(out, 256);
        if (i % 3 == 0)
            h1_frame(ms += 17);
    }
}
/* the geometry of ui.c draw_grid: a square's left edge, and its top (7, or 35 under a pinned knob strip) */
static int sq_x(int n) { return (int)(120.0f - (7.0f * 28.0f + 25.0f) * 0.5f + (f32)(n & 7) * 28.0f); }
static int sq_y(int n, int top) { return top + (n >> 3) * 25; }
static int cell_px(int n, int top)               /* inside the square, near its top-left corner (clear of the letters) */
{
    return h1_framebuffer()[(sq_y(n, top) + 3) * 240 + sq_x(n) + 3];
}
static int edge_px(int n, int top)               /* on its left edge, half-way down: the outline */
{
    return h1_framebuffer()[(sq_y(n, top) + 10) * 240 + sq_x(n) + 1];
}
static int top_lit(void)                         /* lit pixels above the name */
{
    const uint8_t *fb = h1_framebuffer();
    int i, n = 0;
    for (i = 0; i < 60 * 240; i++)
        n += fb[i] != 0;
    return n;
}

int main(void)
{
    int i, j, ok;
    h1_init(44100);
    go(300);

    /* ---- the two letters ---- */
    CHECK(h1_instrument_count() == 16, "sixteen instruments, two rows of eight");
    ok = 1;
    for (i = 0; i < h1_instrument_count(); i++) {
        const char *c = h1_instrument_code(i);
        ok &= strlen(c) == 2 && c[0] == h1_instrument_name(i)[0];
        for (j = 0; j < i; j++)
            ok &= strcmp(c, h1_instrument_code(j)) != 0;
    }
    CHECK(ok, "two letters each, the name's first, no two the same");
    CHECK(!strcmp(h1_instrument_code(4), "TD") && !strcmp(h1_instrument_code(14), "TL"), "TIDE is TD, TILT is TL");

    /* ---- PRESETS: the order as it was, by number ---- */
    CHECK(h1_instrument() == 0, "(COZY to start)");
    h1_encoder(H1_ENC_PRESET, 1);
    go(100);
    CHECK(!strcmp(h1_instrument_name(h1_instrument()), "ORBIT"), "PRESETS on from COZY: ORBIT, as before");
    h1_encoder(H1_ENC_PRESET, -2);
    go(100);
    CHECK(!strcmp(h1_instrument_name(h1_instrument()), "PLUNK"), "and back past COZY: PLUNK, the last");
    h1_encoder(H1_ENC_PRESET, 1);
    go(2000);

    /* ---- the grid (SETUP ANIM OFF: no picture behind it) ---- */
    opt[OPT_ANIM] = 1;
    go(300);
    CHECK(top_lit() == 0, "before PRESETS turns: nothing at the top");
    h1_encoder(H1_ENC_PRESET, 2);                /* KOI, number 2 */
    go(150);
    CHECK(!strcmp(h1_instrument_name(h1_instrument()), "KOI"), "(KOI)");
    CHECK(cell_px(2, 7) > 200, "the grid: KOI's square filled, third in the first row");
    ok = 1;
    for (i = 0; i < 16; i++)
        if (i != 2)
            ok &= cell_px(i, 7) == 0 && edge_px(i, 7) > 0;
    CHECK(ok, "the fifteen others outlined, not filled");
    go(2000);
    CHECK(top_lit() == 0, "gone with the name");
    h1_control_set(H1_ENC_PRESET, 13);           /* TURBO, the simulator's slider's way */
    go(150);
    CHECK(h1_instrument() == 13 && cell_px(13, 7) > 200 && cell_px(2, 7) == 0, "TURBO: its square filled (second row)");
    h1_encoder(H1_ENC_K1, 1);                    /* a knob turned: the strip comes, the grid goes */
    go(60);
    CHECK(cell_px(13, 7) < 200 && edge_px(9, 7) == 0, "a knob turned: the grid makes way for the knob strip");
    go(2000);

    /* ---- the knob strip pinned: the grid under it ---- */
    st.hud = 1;
    h1_encoder(H1_ENC_PRESET, -8);               /* PIP, number 5 */
    go(150);
    CHECK(h1_instrument() == 5 && cell_px(5, 35) > 200 && cell_px(5, 7) < 200, "under a pinned strip: the grid lower down, PIP filled");
    st.hud = 0;

    printf("grid: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
