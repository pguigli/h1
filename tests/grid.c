/* PRESETS' order by family, and the grid it shows, on the core alone. Run by tests/run_tests.sh.
 *
 *   PRESETS steps through the instruments by family (the synths, then the bells, the bass, the recorded strings
 *   and the drums), round and round; every instrument keeps its number. While it turns, a grid at the top shows
 *   them all in that order, two letters each, the one in hand filled; it goes with the name. */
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
static int sq_x(int pos) { return (int)(120.0f - (7.0f * 28.0f + 25.0f) * 0.5f + (f32)(pos & 7) * 28.0f); }
static int sq_y(int pos, int top) { return top + (pos >> 3) * 25; }
static int cell_px(int pos, int top)             /* inside the square, near its top-left corner (clear of the letters) */
{
    return h1_framebuffer()[(sq_y(pos, top) + 3) * 240 + sq_x(pos) + 3];
}
static int edge_px(int pos, int top)             /* on its left edge, half-way down: the outline */
{
    return h1_framebuffer()[(sq_y(pos, top) + 10) * 240 + sq_x(pos) + 1];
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
    static const char *const want[] = {"COZY", "TURBO", "PIP", "INK", "TIDE", "ORBIT", "HAUNT", "URCHIN",
                                       "KNOT", "KOI", "LAVA", "TWANG", "BARD", "BONK", "TILT", "PLUNK"};
    int i, j, seen = 0, ok;
    h1_init(44100);
    go(300);

    /* ---- the order ---- */
    CHECK(h1_instrument_count() == 16 && (int)(sizeof want / sizeof want[0]) == 16, "sixteen instruments");
    ok = 1;
    for (i = 0; i < h1_instrument_count(); i++)
        ok &= !strcmp(h1_instrument_name(h1_instrument_at(i)), want[i]);
    CHECK(ok, "PRESETS' order: the synths, bells, bass, recorded strings, drums");
    ok = 1;
    for (i = 0; i < h1_instrument_count(); i++) {
        ok &= h1_instrument_at(h1_instrument_pos(i)) == i;
        seen |= 1 << h1_instrument_at(i);
    }
    CHECK(ok && seen == 0xFFFF, "every instrument once, its place and its number the two ways round");
    CHECK(h1_instrument_at(-1) == h1_instrument_at(15) && h1_instrument_at(16) == h1_instrument_at(0), "round and round");

    /* ---- the two letters ---- */
    ok = 1;
    for (i = 0; i < h1_instrument_count(); i++) {
        const char *c = h1_instrument_code(i);
        ok &= strlen(c) == 2 && c[0] == h1_instrument_name(i)[0];
        for (j = 0; j < i; j++)
            ok &= strcmp(c, h1_instrument_code(j)) != 0;
    }
    CHECK(ok, "two letters each, the name's first, no two the same");
    CHECK(!strcmp(h1_instrument_code(4), "TD") && !strcmp(h1_instrument_code(14), "TL"), "TIDE is TD, TILT is TL");

    /* ---- PRESETS ---- */
    CHECK(h1_instrument() == 0, "(COZY to start)");
    h1_encoder(H1_ENC_PRESET, 1);
    go(100);
    CHECK(!strcmp(h1_instrument_name(h1_instrument()), "TURBO") && h1_instrument() == 13,
          "PRESETS on from COZY: TURBO, still number 13");
    h1_encoder(H1_ENC_PRESET, -2);
    go(100);
    CHECK(!strcmp(h1_instrument_name(h1_instrument()), "PLUNK"), "and back past COZY: PLUNK, the last");
    seen = 0;
    for (i = 0; i < 16; i++) {
        h1_encoder(H1_ENC_PRESET, 1);
        seen |= 1 << h1_instrument();
    }
    CHECK(seen == 0xFFFF && !strcmp(h1_instrument_name(h1_instrument()), "PLUNK"), "sixteen steps: every one, and round");
    h1_encoder(H1_ENC_PRESET, 1);
    go(2000);

    /* ---- the grid (SETUP ANIM OFF: no picture behind it) ---- */
    opt[OPT_ANIM] = 1;
    go(300);
    CHECK(top_lit() == 0, "before PRESETS turns: nothing at the top");
    h1_encoder(H1_ENC_PRESET, 9);                /* KOI */
    go(150);
    CHECK(!strcmp(h1_instrument_name(h1_instrument()), "KOI"), "(KOI)");
    CHECK(cell_px(9, 7) > 200, "the grid: KOI's square filled");
    ok = 1;
    for (i = 0; i < 16; i++)
        if (i != 9)
            ok &= cell_px(i, 7) == 0 && edge_px(i, 7) > 0;
    CHECK(ok, "the fifteen others outlined, not filled");
    go(2000);
    CHECK(top_lit() == 0, "gone with the name");
    h1_control_set(H1_ENC_PRESET, 13);           /* TURBO, by its number (13), the simulator's slider's way */
    go(150);
    CHECK(h1_instrument() == 13 && cell_px(1, 7) > 200 && cell_px(13, 7) == 0,
          "set by its number: TURBO, second in PRESETS' order, filled there (not at 13)");
    h1_encoder(H1_ENC_K1, 1);                    /* a knob turned: the strip comes, the grid goes */
    go(60);
    CHECK(cell_px(1, 7) < 200 && edge_px(9, 7) == 0, "a knob turned: the grid makes way for the knob strip");
    go(2000);

    /* ---- the knob strip pinned: the grid under it ---- */
    st.hud = 1;
    h1_encoder(H1_ENC_PRESET, 1);                /* PIP */
    go(150);
    CHECK(cell_px(2, 35) > 200 && cell_px(2, 7) < 200, "under a pinned strip: the grid lower down, PIP filled");
    st.hud = 0;

    printf("grid: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
