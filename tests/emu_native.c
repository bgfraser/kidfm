/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2027 bgfraser (kidfm) */
/* The emulator's core (firmware/host/emu.c) on the host, through the calls the browser makes: it starts on the
 * start screen and then the kid mode, a key sounds and lights, REC and PLAY make a loop, a song is saved, cleared
 * and loaded from RAM, the knobs and the grown-up menu answer. Prints a sum of the screen and of the sound, which
 * tests/emu_test.mjs compares with the WebAssembly build's. */
#include "../firmware/host/emu.c"

static int fails;
static void ok(int c, const char *what) { printf("emu: %-84s %s\n", what, c ? "ok" : "FAIL"); fails += !c; }
static uint32_t sum_screen(void) { uint32_t h = 2166136261u, i; for (i = 0; i < 240u * 240u; i++) h = (h ^ emu_screen()[i]) * 16777619u; return h; }
static uint32_t asum;
static float apeak;
static void run(uint32_t passes)                 /* that many UI passes of sound */
{
    uint32_t n = passes * 22u, i;
    while (n--) {
        const float *o = emu_block();
        for (i = 0; i < emu_frames() * 2u; i++) {
            int32_t v = (int32_t)(o[i] * 32768.0f);
            asum = (asum ^ (uint32_t)v) * 16777619u;
            if (o[i] > apeak) apeak = o[i];
            if (-o[i] > apeak) apeak = -o[i];
        }
    }
}
static void tap_b(uint32_t b) { emu_button(b, 1); run(3); emu_button(b, 0); run(3); }
static void hold_b(uint32_t b, uint32_t passes) { emu_button(b, 1); run(passes); emu_button(b, 0); run(3); }
static void tap_k(uint32_t k, uint32_t passes) { emu_key(k, 1); run(passes); emu_key(k, 0); run(4); }

int main(void)
{
    uint32_t s0, s1, i;
    emu_init();
    asum = 2166136261u;
    ok(emu_rate() == 44100u && emu_frames() == 32u, "44.1 kHz in blocks of 32");
    run(10);
    s0 = sum_screen();
    ok(!kid_on, "the start screen first");
    run(80);
    ok(kid_on && kid.scr == KS_MAIN && sum_screen() != s0, "then the kid mode, its tracks screen");
    apeak = 0;
    run(20);
    ok(apeak == 0.0f, "nothing touched: silence");
    emu_key(7, 1); run(4);
    ok(emu_leds()[14 + 7] == 3u, "a key held: its light");
    run(20); emu_key(7, 0); run(10);
    ok(apeak > 0.01f, "and its sound");
    ok(emu_leds()[14 + 7] != 3u, "let go: the light off");

    tap_b(B_REC);                                /* an empty song: the first loop by ear */
    tap_k(0, 12); tap_k(4, 12); tap_k(7, 12); tap_k(4, 12);
    tap_b(B_REC);
    run(10);
    ok(song.playing && !project_empty(), "REC, four notes, REC: a loop, playing");
    ok(emu_leds()[B_PLAY] == 3u || emu_leds()[B_PLAY] == 0u, "PLAY's light follows it");
    tap_b(B_SAVE);
    ok(kid.scr == KS_SONGS, "SAVE: the SONGS screen");
    hold_b(B_SCL, 90);                           /* hold 2: saved there, the loop still playing */
    ok(project_used(1) && live_sec == 1 && song.playing, "2 held: saved in song 2 (RAM), the music goes on");
    tap_b(B_PLAY); run(30);
    hold_b(B_REC, 90);
    ok(project_empty() && project_used(1), "REC held on SONGS: a new song, the save kept");
    tap_b(B_SCL); run(10);
    ok(!project_empty() && live_sec == 1, "2 pressed: song 2 back from RAM");
    hold_b(B_REC, 90); hold_b(B_REC, 90);
    ok(!project_used(1), "REC held twice: the save cleared");
    tap_b(B_HOME);
    ok(kid.scr == KS_MAIN, "HOME: the tracks screen");

    s0 = sum_screen();
    emu_turn(EN_K1, 2); run(4);
    ok(sum_screen() != s0, "KNOB 1 turned: the screen answers");
    emu_button(B_OCTDN, 1); emu_button(B_OCTUP, 1); emu_button(B_HOME, 1); run(200);
    emu_release_all(); run(4);
    ok(kid.scr == KS_MENU, "OCT- + OCT+ + HOME held: the grown-up menu");
    for (i = 0; i < 8u; i++) { emu_turn(EN_SELECT, 1); run(2); }
    emu_turn(EN_K1, 1); run(2);
    ok(kid.msel == 8u && kid_cfg.swing == 1u, "SELECT to SWING, KNOB 1: LIGHT");
    tap_b(B_HOME);
    ok(kid.scr == KS_MAIN && song.g[G_SWING] == 20, "HOME: the tracks screen again, the swing in force");
    emu_button(B_OCTDN, 1); emu_button(B_OCTUP, 1); emu_button(B_HOME, 1); run(200);
    emu_release_all(); run(4);
    for (i = 0; i < 8u; i++) { emu_turn(EN_SELECT, 1); run(2); }
    emu_turn(EN_K1, -1); run(2);
    tap_b(B_HOME);
    ok(kid.scr == KS_MAIN && song.g[G_SWING] == 0, "and off again");
    tap_b(B_GLO); run(10);
    ok(!project_empty(), "GLO: MAGIC makes a pattern");
    tap_b(B_PLAY); run(120);
    s1 = sum_screen();
    printf("emu: screen %08x sound %08x after %u passes\n", s1, asum, emu_passes_run());
    printf(fails ? "emu: FAIL\n" : "emu: PASS\n");
    return fails ? 1 : 0;
}
