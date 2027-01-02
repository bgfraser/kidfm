/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2027 bgfraser (kidfm) */
/* kidfm in a browser: the firmware's own UI, sequencer and sound (the harness of tests/ui_pages_test.c, with
 * firmware/src/kid.c on it as in tests/kid_sim.c) behind a handful of calls: buttons, keys and knobs in, the
 * screen, the lights and the sound out. tools/build_emu.py compiles it to WebAssembly for the site's PLAY page
 * (web/kidfm/play.html, web/kidfm/emu-worklet.js); tests/emu_native.c runs the same calls on the host.
 *
 * What is not the FM-1 here: there is no flash, so the four songs and the grown-up menu's settings live in RAM
 * and are gone when the page is closed; there is no USB, no MIDI and no update mode; and the clock is the
 * sound's own, a UI pass every 22 blocks of 32 samples (16 ms), as the tests run it. */
#define FELUCCA_KID 1
#define UI_PAGES_HARNESS_ONLY 1
#define UI_PAGES_OWN_SONGS 1
#include "../../tests/ui_pages_test.c"

/* the songs: project.c's formats and its capture / apply (the part the host tests build), the four slots in RAM
 * as the firmware keeps them when it has no flash. The functions below follow project.c's own, less the flash. */
#define PROJ_HOST 1
#include "../src/project.c"
static int project_used(uint32_t slot) { return proj_ok(&proj_slot[slot & 3u]); }
static void emu_apply(const project_t *p)           /* (project.c project_apply) */
{
    uint32_t k;
    transport_req = 2;
    panic_req = (1u << NTRK) - 1u;
    drum_mute = 0;
    for (k = 0; k < NTRK; k++)
        ex_off[k] = 0;
    proj_apply(p, 1);
    song.sel = (uint8_t)(p->sel < NTRK ? p->sel : 0u);
    sync_reload = 1;
    ui.force = 1;
}
static void project_save(uint32_t slot)
{
    if (song.playing || transport_req) { ui_message("STOP BEFORE SAVE"); return; }
    proj_capture(&proj_slot[slot & 3u]);
    ui_message("SAVED (RAM)");
}
static void project_load(uint32_t slot)
{
    if (song.playing || transport_req) { ui_message("STOP BEFORE LOAD"); return; }
    if (!project_used(slot)) { ui_message("EMPTY SECTION"); return; }
    emu_apply(&proj_slot[slot & 3u]);
}
static void project_erase(uint32_t slot)
{
    slot &= 3u;
    if (song.playing || transport_req) { ui_message("STOP BEFORE ERASE"); return; }
    if (!project_used(slot)) { ui_message("EMPTY SECTION"); return; }
    memset(&proj_slot[slot], 0, sizeof proj_slot[slot]);
    if (live_sec == (int8_t)slot)
        live_sec = -1;
    ui_message("ERASED");
}
static void section_store(uint32_t s)
{
    s &= 3u;
    proj_capture(&proj_slot[s]);
    live_sec = (int8_t)s;
}
static void section_load(uint32_t s)
{
    s &= 3u;
    emu_apply(&proj_slot[s]);
    live_sec = (int8_t)s;
}
static void persist_flush_now(void) {}
#include "../src/kid.c"

/* the lights: the harness has no key matrix, so every button (0..13) and key (14..40) gets a place of its own in
 * the LED columns here, and ui_input.c's led_put / kid.c's kid_leds light those */
static const int8_t FM1_KEYMAP[5][16] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15},
    {16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31},
    {32, 33, 34, 35, 36, 37, 38, 39, 40, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};

#define EMU_EXPORT __attribute__((used, visibility("default")))
#define EMU_SPLASH 75u                          /* UI passes (1.2 s) the start screen stays up */
static float emu_out[CTL * 2];
static uint8_t emu_lights[41];
static uint32_t emu_blocks, emu_passes, emu_booted;

EMU_EXPORT void emu_init(void)
{
    uint32_t i;
    panel = PANEL_DEFAULT;
    layers_init();
    settings.palette = 4;
    palette_set(4);
    host_tracks_init();
    song.g[G_BPM] = 100;
    for (i = 0; i < NPART; i++) {
        set_engine_of(&trk[i], TRK_DEF[i][0]);
        apply_preset_to(&trk[i], TRK_DEF[i][1]);
        trk[i].engine = trk[i].eng_req;
    }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    go_home();
    memset(proj_slot, 0, sizeof proj_slot);
    sloop_splash();
    emu_blocks = emu_passes = emu_booted = 0;
}

EMU_EXPORT uint32_t emu_rate(void) { return FS; }
EMU_EXPORT uint32_t emu_frames(void) { return CTL; }
EMU_EXPORT uint16_t *emu_screen(void) { return screen; }       /* 240 x 240, RGB565 with its bytes swapped (as the LCD takes it) */
EMU_EXPORT uint32_t emu_passes_run(void) { return emu_passes; }

/* a button by its label (panel.c: 0 FX .. 13 OCT+), a key (0..26, F to G) and a knob by its role (panel.c:
 * 0 SELECT, 1 ALGORITHM, 2 PRESETS, 3..6 KNOB 1..4; n detents, + clockwise) */
EMU_EXPORT void emu_button(uint32_t label, uint32_t down)
{
    uint32_t bit;
    if (label >= NB)
        return;
    bit = 1u << panel.btn[label];
    if (down) {
        if (!(fm1_in.buttons & bit))
            edges_btn |= bit;
        fm1_in.buttons |= bit;
    } else {
        fm1_in.buttons &= ~bit;
    }
}
EMU_EXPORT void emu_key(uint32_t key, uint32_t down)
{
    if (key >= 27u)
        return;
    if (down)
        fm1_in.notes |= 1u << key;
    else
        fm1_in.notes &= ~(1u << key);
}
EMU_EXPORT void emu_turn(uint32_t role, int32_t n)
{
    if (role < NE && n >= -8 && n <= 8)
        encs[panel.enc[role]] += n * panel.dir[role];
}
EMU_EXPORT void emu_release_all(void)            /* the page lost the keyboard: nothing stays held */
{
    fm1_in.buttons = 0;
    fm1_in.notes = 0;
}

/* the lights as last set: per button (0..13, by label) and key (14..40), 0 off, 1 the faint backlight, 2 dim, 3 lit */
EMU_EXPORT uint8_t *emu_leds(void)
{
    uint32_t i;
    for (i = 0; i < 41u; i++) {
        uint32_t id = i < NB ? panel.btn[i] : i, q = led_pos[id], c = q >> 3, m = 1u << (q & 7u);
        emu_lights[i] = q == 0xFFu ? 0u : (fm1_led[c] & m) ? 3u : (fm1_led_dim[c] & m) ? 2u : (fm1_led_bg[c] & m) ? 1u : 0u;
    }
    return emu_lights;
}

/* the next 32 stereo samples (-1..1, left and right by turns); every 22nd call a pass of the UI after them */
EMU_EXPORT float *emu_block(void)
{
    static int32_t o[CTL * 2];
    uint32_t i;
    mix_block(o, CTL);
    for (i = 1; i < CTL; i += 2u) {                 /* the scope, as audio.c fills it */
        scope_bufr[scope_w & (SCOPE_N - 1u)] = vis_tap[2u * i + 1u];
        scope_buf[scope_w++ & (SCOPE_N - 1u)] = vis_tap[2u * i];
    }
    for (i = 0; i < CTL * 2u; i++)
        emu_out[i] = (float)clamp(o[i], -32768, 32767) / 32768.0f;
    if (++emu_blocks >= 22u) {
        emu_blocks = 0;
        emu_passes++;
        if (!emu_booted) {                          /* the start screen first, then the kid mode, as at power-on */
            if (emu_passes >= EMU_SPLASH) {
                emu_booted = 1;
                kid_boot();
                lcd_fill(0, 0, 240, 240, C_BLACK);
                ui.force = 1;
            }
            edges_btn = 0;
        } else {
            ui_input();
            ui_leds();
            ui_draw();
        }
        fm1_ms += 16;
    }
    return emu_out;
}
