/* The hush (HOME held), on the core alone, its panel worked as a hand would. Run by tests/run_tests.sh.
 *
 *   HOME held: everything stops at once, without a click. The notes, ECHO and SPACE's tails and BARD's drone fade
 *   over about 20 ms and are gone, not let go to run down; the next note starts from nothing, with its attack; a
 *   loop or a step pattern stops as PLAY stops it (a take going in is kept), and PLAY starts it again. A CC 123
 *   from MIDI lets the notes go as before, and leaves the sequencer running. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/internal.h"
#include "../core/h1.h"

static uint32_t ms;
static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

static int32_t peak, jump, last_l;
static double energy;
static int frames;
static void render1(void)                        /* one audio block, 256 frames (5.8 ms) */
{
    static int32_t out[512];
    int k;
    h1_render(out, 256);
    for (k = 0; k < 512; k++) {
        int32_t a = out[k] < 0 ? -out[k] : out[k];
        if (a > peak) peak = a;
        energy += (double)out[k] * (double)out[k];
    }
    for (k = 0; k < 512; k += 2) {               /* the largest step from one sample to the next: a click is one */
        int32_t d = out[k] - last_l;
        if (d < 0) d = -d;
        if (d > jump) jump = d;
        last_l = out[k];
    }
    if (++frames % 3 == 0)
        h1_frame(ms += 17);
}
static void go(int msec)
{
    int blocks = msec * 441 / 2560 + 1, i;
    for (i = 0; i < blocks; i++)
        render1();
}
static int32_t peak_of(int blocks) { int i; peak = 0; for (i = 0; i < blocks; i++) render1(); return peak; }
static void tap(int b) { h1_button(b, 1); go(40); h1_button(b, 0); go(40); }
static void note(int key, int msec) { h1_key(key, 1); go(msec); h1_key(key, 0); go(60); }
static void inst(int i) { h1_encoder(H1_ENC_PRESET, h1_instrument_pos(i) - h1_instrument_pos(h1_instrument())); go(600); }
static void hold_home(void) { h1_button(H1_BTN_HOME, 1); go(800); h1_button(H1_BTN_HOME, 0); go(40); }
static double win(int msec) { energy = 0; go(msec); return energy; }
static int seq_running(void)
{
    SeqInfo si;
    eng_seq_info(&si);
    return si.mode == SEQ_STEP ? si.playing : si.loop_state == LOOP_PLAY || si.loop_state == LOOP_DUB;
}
enum { COZY, ORBIT, KOI, HAUNT, TIDE, PIP, BONK, URCHIN, TWANG, LAVA, KNOT, INK, BARD };

int main(void)
{
    double before, after;
    int32_t steady, attack, fade[6];
    uint32_t h;
    int i;
    h1_init(44100);
    go(300);

    /* ---- a note's attack from nothing, to compare with the one after a hush ---- */
    inst(TIDE);
    memset(st.ip[TIDE].fx, 0, sizeof st.ip[TIDE].fx);
    st.ip[TIDE].fx[3] = 50;                      /* (TONE in the middle: neither filter) */
    go(200);
    h1_key(0, 1);
    attack = peak_of(2);
    h1_key(0, 0);
    go(4000);

    /* ---- a held chord on a pad: faded over about 20 ms and gone, not let go over its release ---- */
    h1_key(0, 1); h1_key(4, 1); h1_key(7, 1);
    go(1500);
    jump = 0;
    steady = peak_of(50);
    steady = steady > 0 ? steady : 1;
    i = jump;
    h = eng_hushes;
    jump = 0;
    eng_post(EV_PANIC, 0);
    for (int b = 0; b < 6; b++)
        fade[b] = peak_of(1);
    CHECK(jump <= i + i / 2, "the fade has no click: no step larger than the chord's own");
    CHECK(fade[1] > steady / 4, "6-12 ms in, the chord is still heard: a fade, not a cut");
    CHECK(fade[5] == 0, "29-35 ms in, nothing");
    CHECK(eng_hushes == h + 1, "a hush clears everything once");
    peak = 0;
    go(300);
    h1_key(0, 0); h1_key(4, 0); h1_key(7, 0);
    CHECK(peak == 0, "a held chord: silent after the hush, keys still down");
    go(100);
    h1_key(0, 1);
    CHECK(peak_of(2) < 2 * attack, "the next note starts from nothing, with its attack (not at the level the hush left)");
    h1_key(0, 0);
    go(1500);

    /* ---- ECHO and SPACE up: their tails go too ---- */
    st.ip[TIDE].fx[0] = 80;
    st.ip[TIDE].fx[2] = 80;
    go(200);
    note(0, 600);
    go(100);
    hold_home();                                 /* (the panel's way: HOME held 0.8 s) */
    peak = 0;
    go(300);
    CHECK(peak == 0, "ECHO and SPACE: their tails gone");
    note(4, 300);
    go(200);
    CHECK(win(200) > 0.0, "and a new note sounds after it");
    hold_home();

    /* ---- BARD's drone: gone at once, not held 1.2 s and run down ---- */
    memset(st.ip[TIDE].fx, 0, sizeof st.ip[TIDE].fx);
    inst(BARD);
    memset(st.ip[BARD].fx, 0, sizeof st.ip[BARD].fx);
    st.ip[BARD].fx[3] = 50;
    h1_encoder(H1_ENC_K1, 60);                   /* DRONE up */
    go(200);
    note(0, 800);
    go(100);
    CHECK(win(200) > 0.0, "BARD sounds");
    eng_post(EV_PANIC, 0);
    go(100);
    peak = 0;
    go(400);
    CHECK(peak == 0, "BARD: the drone gone with the hush");

    /* ---- a loop playing: it stops, and PLAY starts it again ---- */
    inst(COZY);
    st.seq[6] = 1;                               /* LAYERS on */
    st.seq[3] = 0;                               /* SNAP FREE */
    st.seq[1] = 0;                               /* BARS 1 */
    tap(H1_BTN_REC);
    note(0, 300); note(4, 300); note(7, 300);
    go(1500);
    tap(H1_BTN_REC);
    go(2000);
    CHECK(seq_running(), "the loop plays");
    before = win(2000);
    hold_home();
    CHECK(!seq_running(), "HOME held: the loop stopped");
    go(200);
    after = win(2000);
    CHECK(after < before * 0.02, "and nothing of it is heard (COZY's dust aside)");
    tap(H1_BTN_PLAY);
    go(300);
    CHECK(seq_running(), "PLAY starts it again");
    CHECK(win(2000) > before * 0.3, "and it sounds");

    /* ---- a CC 123 from MIDI: no hush, the loop plays on (as before) ---- */
    h = eng_hushes;
    eng_post(EV_PANIC, 1);
    go(300);
    CHECK(seq_running() && eng_hushes == h, "CC 123: the loop plays on, no hush");
    tap(H1_BTN_PLAY);
    go(300);

    /* ---- a first take going in: stopped and kept, as PLAY keeps it ---- */
    eng_post(EV_CLEAR, 0);
    go(200);
    CHECK(eng_loop_used() == 0, "(the loop cleared)");
    tap(H1_BTN_REC);
    note(0, 300); note(4, 300);
    go(300);
    hold_home();
    CHECK(!seq_running() && eng_loop_used() > 0, "HOME held during a take: stopped, its notes kept");
    tap(H1_BTN_PLAY);
    go(300);
    CHECK(seq_running() && win(1500) > 0.0, "and PLAY plays them");
    tap(H1_BTN_PLAY);
    go(300);

    /* ---- a step pattern playing: it stops too ---- */
    st.seq[0] = SEQ_STEP;
    st.seq[6] = 0;                               /* (LAYERS off: the steps play on the instrument in hand) */
    for (i = 0; i < 8; i++)
        st.steps[i][0] = (uint8_t)(1 + 2 * i);
    tap(H1_BTN_PLAY);
    go(500);
    CHECK(seq_running(), "the steps play");
    hold_home();
    CHECK(!seq_running(), "HOME held: the steps stopped");

    printf("hush: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
