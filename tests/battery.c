/* The battery on the GLOBAL page, on the core alone. Run by tests/run_tests.sh.
 *
 *   The port gives the battery every frame (h1_battery: 0-3 bars, 4 a USB host has the FM-1, -1 not read). The GLOBAL page
 *   shows it under the panel's squares, right-aligned with them, above BRIGHT's column: 0-3 bars in an outline,
 *   a plug on USB, nothing before the first reading. No other page shows it, and nothing else is drawn there. */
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
static void tap(int b) { h1_button(b, 1); go(40); h1_button(b, 0); go(40); }
static int px(int x, int y) { return h1_framebuffer()[y * 240 + x]; }
static int lit(int x0, int y0, int x1, int y1)  /* lit pixels in x0..x1-1, y0..y1-1 */
{
    int x, y, n = 0;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++)
            n += px(x, y) != 0;
    return n;
}
/* the icon's box (ui.c draw_battery: pixels x 208-227, y 41-50), a pixel of margin round it */
static int box_lit(void) { return lit(206, 39, 231, 53); }
static int bar(int i) { return px(211 + i * 5, 45); }  /* the middle of bar i */
static int outline(void) { return px(208, 45); }       /* the outline's left side */
static int plug(void) { return px(224, 45); }          /* the plug's body (the gap right of the third bar) */
static int bars(void) { return (bar(0) != 0) + (bar(1) != 0) + (bar(2) != 0); }

int main(void)
{
    int i, ok, rightmost, x, y;
    h1_init(44100);
    opt[OPT_ANIM] = 1;                           /* SETUP ANIM OFF: no picture behind */
    go(300);
    tap(H1_BTN_GLO);
    go(400);
    CHECK(h1_page() == PG_GLO, "(GLO tapped: the GLOBAL page)");

    /* ---- nothing before the first reading ---- */
    CHECK(box_lit() == 0, "not read yet: nothing in the battery's place");

    /* ---- 0 to 3 bars ---- */
    ok = 1;
    for (i = 0; i <= 3; i++) {
        h1_battery(i);
        go(60);
        ok &= outline() > 0 && bars() == i;
        for (x = 0; x < i; x++)
            ok &= bar(x) > 0;
        if (!ok)
            printf("  at %d bars: outline %d, bars lit %d\n", i, outline(), bars());
    }
    CHECK(ok, "0-3: the outline, and as many bars as the level, from the left");
    h1_battery(0);
    go(60);
    CHECK(outline() > 0 && bars() == 0 && px(227, 45) > 0, "empty: the outline and its nub, no bar");
    h1_battery(3);
    go(60);
    CHECK(outline() < bar(0), "the bars brighter than the outline");

    /* ---- USB ---- */
    h1_battery(4);
    go(60);
    CHECK(plug() > 0 && outline() == 0 && bar(0) == 0 && px(221, 41) > 0 && px(223, 49) > 0,
          "USB power: the plug (prongs, body, cord), no outline, no bars");

    /* ---- a reading lost, or out of range: nothing ---- */
    h1_battery(-1);
    go(60);
    CHECK(box_lit() == 0, "-1 again: nothing");
    h1_battery(7);
    go(60);
    CHECK(box_lit() == 0, "out of range: taken as not read, nothing");
    h1_battery(-5);
    go(60);
    CHECK(box_lit() == 0, "below range: nothing");

    /* ---- nothing else there: the hint (each click option) and BRIGHT at its top ---- */
    h1_battery(-1);
    st.glo[3] = 100;
    ok = 1;
    rightmost = 0;
    for (i = 0; i < 3; i++) {
        st.seq[5] = (uint8_t)i;
        go(60);
        ok &= box_lit() == 0;
        for (y = 39; y < 56; y++)
            for (x = 0; x < 206; x++)
                if (px(x, y) && x > rightmost)
                    rightmost = x;
    }
    CHECK(ok, "BRIGHT at 100, each click option: nothing else in the battery's place");
    printf("  (the HOLD GLO hint ends at x %d; the icon starts at 208)\n", rightmost);
    CHECK(rightmost > 60 && rightmost < 190, "the HOLD GLO hint ends well left of the icon");
    st.seq[5] = 0;
    h1_battery(3);
    go(60);
    CHECK(lit(206, 31, 231, 41) == 0 && lit(206, 51, 231, 58) == 0 && lit(206, 58, 231, 60) > 0,
          "clear rows above and below the icon, down to BRIGHT's top at 100");
    CHECK(lit(165, 12, 229, 32) > 0, "(the panel's squares are above it)");

    /* ---- only GLOBAL ---- */
    tap(H1_BTN_FX);
    go(400);
    CHECK(h1_page() == PG_FX && box_lit() == 0, "the FX page: no battery");
    tap(H1_BTN_HOME);
    go(400);
    CHECK(h1_page() == PG_HOME && box_lit() == 0, "home: no battery");
    tap(H1_BTN_GLO);
    go(400);
    CHECK(h1_page() == PG_GLO && bars() == 3, "back to GLOBAL: three bars");

    printf("battery: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
