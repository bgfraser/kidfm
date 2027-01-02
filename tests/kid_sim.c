/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 bgfraser (kidfm) */
/* kidfm: the kid mode (firmware/src/kid.c) on the host, over the harness of ui_pages_test.c (the real UI on a
 * framebuffer, the audio running between the frames). Renders its screens to DIR/kid-*.ppm for review and checks:
 *   the sounds   every place of KID_SND is the sound its comment names
 *   the panel    tracks, mute, sounds, knobs, octave, undo, clear, record, the STEPS screen, the SONGS screen
 *   MAGIC        every pattern in the key and scale of the menu, the parts on the same chords, the lengths
 *   grown-ups    the three-button combination (in kid mode and in SLOOP), every setting, the mode at power-on,
 *                the volume cap, what the kid mode must not let through (the layers, update mode)
 * then 30000 frames of random use: every draw stays on the screen, nothing asserts. */
#define FELUCCA_KID 1
#define UI_PAGES_HARNESS_ONLY 1
#include "ui_pages_test.c"
static void persist_flush_now(void) {}
/* the harness's songs 1 and 2 are saved for ever and its erase only counts. Here an erase is project.c's: refused
 * while the music plays or a stop is still asked for, the song's save gone, and no song lit if it was that one */
static uint32_t sim_gone;
static int sim_used(uint32_t i) { return project_used(i) && !((sim_gone >> i) & 1u); }
static void sim_erase(uint32_t i)
{
    if (song.playing || transport_req) { ui_message("STOP BEFORE ERASE"); return; }
    sim_gone |= 1u << i;
    if (live_sec == (int8_t)i)
        live_sec = -1;
    ui_message("ERASED");
}
#define project_used sim_used
#define project_erase sim_erase
#include "../firmware/src/kid.c"

static const char *const KID_NAMES[sizeof KID_SND] = {
    "FUNK BASS", "SUB BASS", "FAT BASS", "ACID 303", "WOBBLE", "GB BASS", "UP BASS", "808 BOOM",
    "GRAND PNO", "RHODES", "WURLI", "CLAV", "SOUL ORGAN", "ROCK ORGAN", "ACCORDION", "M1 PIANO",
    "MUSIC BOX", "KALIMBA", "MARIMBA", "VIBES", "STEEL DRUM", "GLOCKEN", "XYLOPHONE", "HARP",
    "GAME LEAD", "SUPERSAW", "PAN FLUTE", "SQR LEAD", "TALKBOX", "HARMONICA", "SYNC LEAD", "ROBOT",
    "NYLON GTR", "STEEL GTR", "BANJO", "KOTO", "SITAR", "STR PLUCK", "CELLO BOW", "STEEL PAN",
    "WARM PAD", "CHOIR AAH", "SOUL OOH", "GLASS PAD", "ENSEMBLE", "SHIMMER", "SAW PAD", "CZ STRING",
    "SYN BRASS", "BRASS SECT", "CHIP CHORD", "1BIT BEEP", "HAND DRUM", "TIMPANI", "SCRATCH", "NZ ARCADE",
};

static void turn(uint32_t role, int32_t n) { encs[panel.enc[role]] += n * panel.dir[role]; frame(); }
static void hold(uint32_t b, uint32_t ms)       /* a button held for ms, then let go */
{
    uint32_t n = ms / 16u + 1u;
    press(b);
    frames(n);
    release(b);
}
static void keydown(uint32_t k) { fm1_in.notes |= 1u << k; frame(); }
static void keyup(uint32_t k) { fm1_in.notes &= ~(1u << k); frame(); }
static const char *snd_name(uint32_t i) { return ENGINES[trk[i].eng_req % NENGINES]->presets[trk[i].preset].name; }
static uint32_t notes_on(const track_t *t)
{
    uint32_t i, n = 0;
    for (i = 0; i < trk_len(t); i++)
        n += (uint32_t)trk_step_on(t, i);
    return n;
}
/* every note of part i is in the major / minor scale of the menu's key */
static int kid_in_key(uint32_t i)
{
    const track_t *t = &trk[i];
    const uint8_t *tab = kid_minor() ? KID_MIN : KID_MAJ;
    uint32_t s, k, d;
    for (s = 0; s < trk_len(t); s++) {
        const step_t *st = &t->step[s];
        if (st->time != ST_NOTE)
            continue;
        if (!st->n || st->n > 4u)
            return 0;
        for (k = 0; k < st->n; k++) {
            for (d = 0; d < 7u; d++)
                if ((st->note[k] + 120u - kid_cfg.key) % 12u == tab[d])
                    break;
            if (d == 7u)
                return 0;
        }
    }
    return 1;
}
static uint32_t lowest_pc(uint32_t i, uint32_t s)   /* the pitch class of part i's lowest note in step s, 99: none */
{
    const step_t *st = &trk[i].step[s];
    uint32_t k, lo = 127;
    if (st->time != ST_NOTE || !st->n)
        return 99;
    for (k = 0; k < st->n; k++)
        if (st->note[k] < lo)
            lo = st->note[k];
    return lo % 12u;
}
static int32_t peak(uint32_t blocks)            /* the loudest output sample of the next blocks */
{
    static int32_t o[CTL * 2];
    int32_t p = 0;
    uint32_t q, i;
    for (q = 0; q < blocks; q++) {
        mix_block(o, CTL);
        for (i = 0; i < CTL * 2u; i++)
            if (o[i] > p || -o[i] > p)
                p = o[i] > 0 ? o[i] : -o[i];
    }
    return p;
}
static void combo(void)                          /* OCT- + OCT+ + HOME held to the end */
{
    edges_btn |= BT(B_OCTDN) | BT(B_OCTUP) | BT(B_HOME);
    fm1_in.buttons |= BT(B_OCTDN) | BT(B_OCTUP) | BT(B_HOME);
    frames(KID_COMBO_MS / 16u + 4u);
    fm1_in.buttons &= ~(BT(B_OCTDN) | BT(B_OCTUP) | BT(B_HOME));
    frames(2);
}
static void menu_line(uint32_t l) { while (kid.msel < l) turn(EN_SELECT, 1); while (kid.msel > l) turn(EN_SELECT, -1); }

int main(int argc, char **argv)
{
    uint32_t i, k;
    outdir = argc > 1 ? argv[1] : "build/host";
    panel = PANEL_DEFAULT;
    layers_init();
    settings.palette = 4;
    palette_set(4);
    host_tracks_init();
    song.g[G_BPM] = 100;
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    go_home();
    sloop_splash(); ppm("kid-splash");
    kid_boot();
    lcd_fill(0, 0, 240, 240, C_BLACK);
    check(kid_on && kid.scr == KS_MAIN, "power-on: the kid mode, its tracks screen");

    bank_resolve();
    for (i = 0; i < sizeof KID_SND; i++)
        if (KID_SND[i] >= NBANK || strcmp(BANK[KID_SND[i]].name, KID_NAMES[i])) {
            printf("kid: sound %u is %s, not %s\n", i, KID_SND[i] < NBANK ? BANK[KID_SND[i]].name : "?", KID_NAMES[i]);
            fails++;
        }
    {   /* (the bits of STEPS' and JAM's locks are no button's: above the 14 buttons) */
        uint32_t l, any = 0;
        for (l = LY_FX; l < LY_COUNT; l++)
            any |= ly_bit[l];
        check(!(any & 0x3FFFFFFFu) && ly_bit[LY_MIX] == 0 && dyn_bit[0] == 0 && dyn_bit[1] == 0, "kid mode: no button is a layer or a modifier of the audio ISR");
    }
    check(trk[0].p[P_SCALE] == 5 && trk[2].p[P_QUANT] == 1 && trk[1].p[P_ROOT] == 0, "kid mode: the keys locked to C pentatonic (EASY)");
    frames(3); ppm("kid-main-empty");

    /* tracks, mute, sounds */
    tap(B_ENV);
    check(song.sel == 2, "ENV: track 3 picked");
    tap(B_ENV);
    check(trk[2].p[P_MUTE] == 1, "ENV again: track 3 off");
    frames(2); ppm("kid-main-off");
    tap(B_ENV);
    check(trk[2].p[P_MUTE] == 0, "and on again");
    turn(EN_PRESET, 1);
    check(!strcmp(snd_name(2), "SUPERSAW"), "PRESETS: the next sound of the family (LEAD: SUPERSAW)");
    turn(EN_ALGO, 1);
    check(!strcmp(snd_name(2), "STEEL GTR"), "ALGORITHM: the next family, the same place (STRUM: STEEL GTR)");
    turn(EN_ALGO, -1); turn(EN_PRESET, -1);
    check(!strcmp(snd_name(2), "GAME LEAD"), "and back (GAME LEAD)");
    tap(B_LFO);
    k = (uint32_t)TDRUM->p[P_E0];
    turn(EN_PRESET, 1);
    check(song.sel == 3 && (uint32_t)TDRUM->p[P_E0] == k + 1u, "LFO: the drum track; PRESETS: the next kit");
    turn(EN_PRESET, 100);
    check((uint32_t)TDRUM->p[P_E0] == k + 2u, "one kit a turn, however fast");
    for (i = 0; i < 60; i++) turn(EN_ALGO, 1);
    check(TDRUM->p[P_E0] == (int16_t)(DRUM_USR - 1u), "the kits end at the last factory kit");
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    tap(B_FX);
    {   /* the knobs */
        int16_t l0 = trk[0].p[P_LEVEL];
        turn(EN_K1, -3); turn(EN_K2, 2); turn(EN_K3, 4); turn(EN_K4, 5);
        check(trk[0].p[P_LEVEL] < l0 && trk[0].p[P_TFLT] > 0 && trk[0].p[P_DLY] > 0 && trk[0].p[P_REV] > 0, "KNOB 1..4: volume, tone, echo, space");
        frames(2); ppm("kid-main-knobs");
        trk[0].p[P_LEVEL] = l0; trk[0].p[P_TFLT] = 0; trk[0].p[P_DLY] = 0;
        turn(EN_SELECT, 5);
        check(song.g[G_BPM] > 100, "SELECT: the tempo");
        for (i = 0; i < 80; i++) turn(EN_SELECT, 4);
        check(song.g[G_BPM] == 180, "the tempo stops at 180");
        song.g[G_BPM] = 100;
    }
    tap(B_OCTUP); tap(B_OCTUP);
    check(song.octave == 1, "OCT+: one octave up, no further");
    tap(B_OCTDN); tap(B_OCTDN); tap(B_OCTDN);
    check(song.octave == -1, "OCT-: one octave down, no further");
    tap(B_OCTUP);

    /* record, an empty song: SLOOP's free take. REC arms, the first note starts the take (no tempo, nothing loops
     * yet), REC on the beat closes it: the take is the loop, at the tempo that fits it. PLAY drops it instead */
    tap(B_ENV);
    check(project_empty() && !rec_tempo, "an empty song, the kid mode: the first loop is a free take");
    tap(B_REC);
    check(rec_wait && !song.playing, "REC, stopped: armed");
    frames(2); ppm("kid-rec-armed");
    keydown(7); frames(6); keyup(7);
    check(ft_on && !rec_wait && !song.playing && !song.rec, "the first note of an empty song: a free take, nothing loops yet");
    frames(20);
    tap(B_PLAY); frames(4);
    check(!ft_on && !song.playing && !rec_wait && project_empty(), "PLAY: the take dropped, the song still empty, nothing plays");
    frames(40);                                             /* (the press was the take's: past its 300 ms) */
    {
        const uint32_t full = (uint32_t)(4.8 * FS / CTL);   /* 2 bars of the 100 BPM set, in blocks */
        tap(B_REC);
        keydown(7); frames(6); keyup(7);
        check(ft_on && !song.playing, "armed again, a note: the take runs");
        frames(40); ppm("kid-free-take");
        check(!strcmp(ui.msg, "REC AGAIN TO LOOP IT"), "the take says how it ends");
        tap(B_GLO); tap(B_FX);                              /* (MAGIC waits; another track looked at: the take stays its own) */
        check(ft_on && project_empty(), "MAGIC during a take: nothing made");
        tap(B_ENV);
        while (ft_t < full / 2u) frame();
        keydown(11); frames(6); keyup(11);
        while (ft_t + 22u < full) frame();
        press(B_REC);
        check(!ft_on && song.playing && !song.rec && !rec_wait, "REC on the beat: the take is closed, the loop plays, not recording");
        check(notes_on(&trk[2]) == 2u && trk_step_on(&trk[2], 0) && trk_step_on(&trk[2], 16) && trk_len(&trk[2]) == 32u,
              "the loop: 2 bars, the first note on step 1, the second half way, where it was played");
        check(song.g[G_BPM] == 100 && trk_len(&trk[0]) == 32u && trk_len(TDRUM) == 32u, "played to the tempo set: kept; every track as long");
        frames(KID_HOLD_MS / 16u + 20u);                    /* the REC that closed it, kept down: no hold of ours */
        check(notes_on(&trk[2]) == 2u && song.playing, "that REC held on: nothing cleared");
        release(B_REC); frames(4);
        check(!song.rec && !rec_wait && kid_in_key(2), "let go: not recording; the loop is in the scale");
        tap(B_EDIT);
        check(project_empty(), "EDIT: oops, the take undone");
        tap(B_EDIT);
        check(notes_on(&trk[2]) == 2u, "EDIT again: back");
        tap(B_PLAY);
        check(!song.playing, "PLAY: stopped");
    }
    /* record, a song with notes: stopped, the first note starts the loop, at its tempo */
    tap(B_REC);
    check(rec_wait && !song.playing, "REC, a song with notes, stopped: armed");
    keydown(7); frames(6); keyup(7);
    check(song.playing && song.rec && !ft_on, "the first note starts the loop, recording");
    frames(20); keydown(11); frames(6); keyup(11);
    frames(10); ppm("kid-recording");
    tap(B_REC);
    check(!song.rec && song.playing && notes_on(&trk[2]) >= 2u, "REC again: recording off, the loop plays what was played");
    check(kid_in_key(2), "what the keys recorded is in the scale");
    k = notes_on(&trk[2]);
    tap(B_EDIT);
    check(notes_on(&trk[2]) < k, "EDIT: oops, the take undone");
    tap(B_EDIT);
    check(notes_on(&trk[2]) == k, "EDIT again: back");
    hold(B_REC, 400);
    check(notes_on(&trk[2]) == k && (song.rec || rec_wait || 1), "REC let go early: nothing cleared");
    song.rec = 0; rec_wait = 0;
    press(B_REC); frames(40); ppm("kid-hold-clear"); frames(60); release(B_REC);
    check(notes_on(&trk[2]) == 0u && !song.rec, "REC held: the track cleared");
    tap(B_EDIT);
    check(notes_on(&trk[2]) == k, "EDIT: the cleared track is back");
    tap(B_PLAY);
    frames(4);
    check(!song.playing, "PLAY: stopped");

    /* KEEP: what was just played without REC, kept by SAVE held */
    {
        uint32_t later, exp, n0;
        frames(4);
        check(kc_n == 0u, "KEEP: a take that REC recorded is not noted again");
        k = notes_on(&trk[2]);
        hold(B_SAVE, 1500);
        check(kid.scr == KS_MAIN && !song.playing && notes_on(&trk[2]) == k, "SAVE held, nothing played: nothing changes");
        tap(B_FX);
        steps_clear(&trk[0]);
        keydown(3); frames(19); keyup(3);               /* two steps long at 100 BPM */
        frames(17);
        keydown(5); frames(4); keyup(5);                /* on the fifth step */
        frames(6);
        check(kc_n == 2u && !notes_on(&trk[0]) && !song.playing, "two notes played, stopped: noted, the track still empty");
        frames(2); ppm("kid-keep-ready");
        press(B_SAVE); frames(40); ppm("kid-keep-hold"); frames(60); release(B_SAVE); frames(2);
        ppm("kid-keep-done");
        check(song.playing && kid.scr == KS_MAIN, "SAVE held: the loop plays, still on the tracks");
        check(notes_on(&trk[0]) == 2u && trk_step_on(&trk[0], 0) && trk_step_on(&trk[0], 4),
              "what was played is the loop: the first note on step 1, the next where it was played");
        check(trk[0].step[1].time != ST_REST && trk[0].step[2].time == ST_REST, "a note held is as long as it was held");
        check(trk_len(&trk[0]) == trk_len(&trk[2]) && kid_in_key(0), "as long as the song's loop, in the scale");
        check(kc_n == 0u && !song.rec && !rec_wait, "kept once: nothing left to keep, REC is off");
        tap(B_EDIT);
        check(notes_on(&trk[0]) == 0u, "EDIT: oops, not kept");
        tap(B_EDIT);
        check(notes_on(&trk[0]) == 2u, "EDIT again: kept");
        tap(B_LFO);                                     /* the drums, as the loop plays */
        steps_clear(TDRUM);
        frames(3);
        exp = rec_target(TDRUM, &later) % 32u;
        keydown(0); keyup(0); frames(20); keydown(2); keyup(2); frames(6);
        check(song.playing && kc_n == 2u && !notes_on(TDRUM), "two drums hit over the loop: noted, not in the pattern");
        hold(B_SAVE, 1500);
        check(song.playing && notes_on(TDRUM) == 2u && trk_len(TDRUM) == trk_len(&trk[2]) &&
              (trk_step_on(TDRUM, exp) || trk_step_on(TDRUM, (exp + 1u) % 32u)), "SAVE held, playing: on the steps they were heard on");
        n0 = notes_on(&trk[0]);
        check(n0 == 2u, "and nothing of another track");
        tap(B_REC); keydown(4); keyup(4); frames(4); tap(B_REC);
        check(kc_n == 0u, "a note REC recorded: not noted");
        keydown(4); keyup(4); frames(4);
        check(kc_n == 1u, "a note played after it: noted");
        frames(1900);
        check(kc_n == 0u, "half a minute later: forgotten");
        tap(B_PLAY); frames(4);
        tap(B_SCL);                                     /* stopped: a phrase starts after a bar of silence */
        steps_clear(&trk[1]);
        keydown(8); keyup(8); frames(190);
        keydown(10); keyup(10); frames(17); keydown(12); keyup(12); frames(4);
        check(kc_n == 3u, "a note, a long wait, two notes");
        hold(B_SAVE, 1500);
        check(song.playing && notes_on(&trk[1]) == 2u && trk_step_on(&trk[1], 0) && trk_step_on(&trk[1], 2),
              "SAVE held: the two notes after the wait, from step 1");
        tap(B_PLAY); frames(4);
        tap(B_SAVE);
        check(kid.scr == KS_SONGS, "SAVE tapped: the SONGS screen, as ever");
        tap(B_SAVE);
        check(kid.scr == KS_MAIN && !song.playing, "and back");
        tap(B_ENV);
    }

    /* MAGIC */
    for (i = 0; i < NTRK; i++) { steps_clear(&trk[i]); }
    tap(B_LFO);
    tap(B_GLO);
    frames(4);
    check(notes_on(TDRUM) > 4u && song.playing && trk_len(TDRUM) == 32u, "GLO on the drum track: a beat of two bars, playing");
    ppm("kid-magic-msg");
    tap(B_FX); tap(B_GLO); frames(2);
    tap(B_SCL); tap(B_GLO); frames(2);
    tap(B_ENV); tap(B_GLO); frames(2);
    check(notes_on(&trk[0]) && notes_on(&trk[1]) && notes_on(&trk[2]), "GLO on each part: a bass line, chords, a tune");
    check(kid_in_key(0) && kid_in_key(1) && kid_in_key(2), "all in the key");
    check(lowest_pc(0, 0) == lowest_pc(1, 0) && lowest_pc(0, 16) == lowest_pc(1, 16), "the bass and the chords on the same chords");
    frames(60); ppm("kid-main-song");
    {   /* many songs, every setting of NOTES, KEY and LOOP: in the key, the lengths, the parts together */
        uint32_t bad = 0, n;
        for (n = 0; n < 400u; n++) {
            kid_cfg.notes = (uint8_t)(n % 5u);
            kid_cfg.key = (uint8_t)(n % 12u);
            kid_cfg.bars = (uint8_t)(n % 3u);
            kid_lock();
            fm1_ms += 37;
            kid_magic(1);
            frames(2);
            for (i = 0; i < NTRK; i++)
                bad += trk_len(&trk[i]) != 16u * KID_BARS[kid_cfg.bars] || !notes_on(&trk[i]);
            bad += !kid_in_key(0) || !kid_in_key(1) || !kid_in_key(2);
            for (k = 0; k < trk_len(&trk[0]); k += trk_len(&trk[0]) > 16u ? 16u : 8u)
                bad += lowest_pc(0, k) == 99u || lowest_pc(0, k) != lowest_pc(1, k);
            if (n % 7u == 0u) {                          /* one track again: still on the song's chords */
                uint32_t pc = lowest_pc(1, 0);
                song.sel = 0;
                kid_magic(0);
                bad += lowest_pc(0, 0) != pc;
            }
        }
        check(!bad, "400 MAGIC songs (every NOTES, KEY, LOOP): in key, full length, bass and chords together");
        kid_cfg.notes = 0; kid_cfg.key = 0; kid_cfg.bars = 0;
        kid_lock();
        kid_magic(1);
    }
    press(B_GLO); frames(40); ppm("kid-hold-magic"); frames(60); release(B_GLO);
    check(notes_on(&trk[0]) && notes_on(TDRUM), "GLO held: a whole new song");
    frames(90); ppm("kid-main-playing");
    kid_cfg.magic_off = 1;
    k = notes_on(TDRUM);
    steps_clear(TDRUM);
    tap(B_LFO); tap(B_GLO); frames(2);
    check(notes_on(TDRUM) == 0u, "MAGIC OFF in the menu: GLO makes nothing");
    kid_cfg.magic_off = 0;
    tap(B_GLO); frames(2);

    /* STEPS */
    tap(B_SEQ);
    check(kid.scr == KS_STEPS && ly_lock == LY_STEP, "SEQ: the STEPS screen, the keys are its steps");
    steps_clear(TDRUM);
    key(KID_BLACK[0]);
    key(key_of_white(0)); key(key_of_white(4)); key(key_of_white(8)); key(key_of_white(12));
    check(dstep_has(&TDRUM->dstep[0], 0) && dstep_has(&TDRUM->dstep[12], 0) && !dstep_has(&TDRUM->dstep[1], 0), "black key 1 + white keys: kicks on the four beats");
    key(KID_BLACK[1]);
    key(key_of_white(4)); key(key_of_white(12));
    check(dstep_has(&TDRUM->dstep[4], 2) && dstep_has(&TDRUM->dstep[4], 0), "black key 2: the snare's row, on the same steps as the kick");
    key(key_of_white(4));
    check(!dstep_has(&TDRUM->dstep[4], 2) && dstep_has(&TDRUM->dstep[4], 0), "the white key again: the snare out, the kick stays");
    key(key_of_white(4));
    key(KID_BLACK[3]);
    for (i = 0; i < 16; i += 2) key(key_of_white(i));
    frames(30); ppm("kid-steps-drums");
    tap(B_OCTUP);
    check(kid.page == 1, "OCT+: the second bar");
    key(key_of_white(0));
    check(dstep_has(&TDRUM->dstep[16], 4), "its first white key: step 17");
    frames(4); ppm("kid-steps-drums-bar2");
    tap(B_OCTUP);
    check(kid.page == 1, "no bar past the loop's end");
    tap(B_ENV);
    check(song.sel == 2 && kid.page == 0, "ENV: the tune's steps, its first bar");
    steps_clear(&trk[2]);
    key(KID_BLACK[2]); key(key_of_white(0)); key(key_of_white(3));
    key(KID_BLACK[4]); key(key_of_white(6));
    key(KID_BLACK[7]); key(key_of_white(8)); key(key_of_white(0));
    check(trk[2].step[0].time == ST_NOTE && trk[2].step[6].n == 1 && kid_in_key(2), "the tune's rows are notes of the scale");
    check(trk[2].step[0].n == (trk[2].p[P_VOICE] == V_POLY ? 2u : 1u), "two rows on one step: a chord on a sound of many voices, else the last one");
    trk[2].step[9].time = ST_TIE;
    frames(40); ppm("kid-steps-tune");
    k = notes_on(&trk[2]);
    tap(B_EDIT);
    check(notes_on(&trk[2]) == 0u, "EDIT: every step put on this visit undone");
    tap(B_EDIT);
    check(notes_on(&trk[2]) == k, "and back");
    tap(B_SEQ);
    check(kid.scr == KS_MAIN && ly_lock == LY_PLAY, "SEQ again: the tracks, the keys play");

    /* SONGS */
    tap(B_SAVE);
    check(kid.scr == KS_SONGS, "SAVE: the SONGS screen");
    frames(3); ppm("kid-songs");
    if (!song.playing) { tap(B_PLAY); frames(4); }
    k = sec_stores;
    press(B_ENV); frames(40); ppm("kid-hold-save"); frames(60); release(B_ENV);
    frames(4);
    check(sec_stores == k + 1u && live_sec == 2 && song.playing && !transport_req && !strcmp(ui.msg, "SAVED 3"),
          "track 3 held, the loop playing: saved into song 3, and the music plays on");
    ppm("kid-songs-saved");
    tap(B_PLAY); frames(4);
    hold(B_ENV, 1500); frames(4);
    check(sec_stores == k + 2u && !song.playing, "track 3 held, stopped: saved again, still stopped");
    k = sec_loads;
    tap(B_FX);
    check(sec_loads == k + 1u, "track 1 pressed, stopped: song 1 loaded");
    tap(B_LFO);
    check(sec_loads == k + 1u, "an empty song: nothing loaded");
    frames(2); ppm("kid-songs-empty");
    tap(B_PLAY); frames(4);
    tap(B_SCL);
    check(live_req == 1 || live_sec == 1, "playing: song 2 asked for on the next bar");
    frames(40);
    {   /* REC held: an empty song, the saves as they were; held again over the empty song: the save of the song lit */
        int32_t lit;
        check(!project_empty() && live_sec >= 0 && sim_used((uint32_t)live_sec), "(a song with notes, a saved song lit)");
        lit = live_sec;
        press(B_REC); frames(40); ppm("kid-hold-new-song"); frames(60); release(B_REC); frames(4);
        check(project_empty() && !song.playing && !sim_gone && live_sec == lit && !strcmp(ui.msg, "NEW SONG"),
              "REC held on SONGS: an empty song, stopped; its save is still there, and lit");
        frames(45); ppm("kid-songs-clear");
        tap(B_REC); frames(4);
        check(!sim_gone && !rec_wait && !song.rec, "REC tapped on SONGS: nothing");
        press(B_REC); frames(40); ppm("kid-hold-clear-save"); frames(60); release(B_REC); frames(4);
        check(sim_gone == 1u << lit && live_sec < 0 && !sim_used((uint32_t)lit) && ui.msg[5] == '1' + lit &&
              !strcmp(ui.msg + 6, " CLEARED"), "REC held again, the song empty: the save of the song lit is cleared, none lit");
        frames(2); ppm("kid-songs-cleared");
        check((kid.c_body[0] & 15u) == (3u & ~(1u << lit)), "the song cleared is drawn EMPTY, the other saved one SONG");
        hold(B_REC, 1500); frames(4);
        check(sim_gone == 1u << lit && !strcmp(ui.msg, "NEW SONG"), "and again, no song lit: an empty song, no other save touched");
        lit = lit ? 0 : 1;                                  /* the other saved song, loaded (the harness loads no notes) */
        tap(B_FX + (uint32_t)lit); frames(2);
        check(live_sec == lit && project_empty(), "(the other saved song lit, the song empty)");
        tap(B_PLAY); frames(4);
        kid.wipe = (uint8_t)(lit + 1); frames(3);           /* (as if PLAY came between the hold and the stop) */
        check(song.playing && !kid.wipe && sim_used((uint32_t)lit) && strcmp(ui.msg, "STOP BEFORE ERASE"),
              "a clear overtaken by PLAY: nothing goes, nothing said");
        hold(B_REC, 1500); frames(6);
        check(!song.playing && sim_gone == 3u && live_sec < 0, "REC held, an empty song playing: stopped first, then its save cleared");
        sim_gone = 0;                                       /* (songs 1 and 2 saved again, for what follows) */
        tap(B_PLAY); frames(4);
        kid.wipe = 1; transport_req = 2; kid_input();       /* (the stop asked for, the audio not there yet) */
        check(kid.wipe == 1u && !sim_gone, "a clear waits for the stop it asked for");
        frames(3);
        check(!song.playing && !kid.wipe && sim_gone == 1u, "and goes once the music has stopped");
        sim_gone = 0;
    }
    tap(B_HOME);
    check(kid.scr == KS_MAIN, "HOME: the tracks");

    /* the arpeggiator */
    tap(B_SCL); hold(B_ARP, 1300); frames(2);
    check(trk[1].p[P_AMODE] == 1 && kid.scr == KS_MAIN, "ARP held: the notes held ripple");
    frames(2); ppm("kid-ripple");
    hold(B_ARP, 1300); frames(2);
    check(trk[1].p[P_AMODE] == 0, "ARP held again: off");
    {   /* JAM: the keys are eight effects held, the four buttons the players, KNOB 1 the filter; the song untouched */
        uint32_t n0 = notes_on(&trk[0]) + notes_on(&trk[1]) + notes_on(&trk[2]) + notes_on(&trk[3]), i;
        int16_t m3 = trk[3].p[P_MUTE];
        static const uint8_t first[8] = {0, 4, 7, 11, 14, 17, 21, 24}, last[8] = {3, 6, 10, 13, 16, 20, 23, 26};
        int ok = 1;
        if (!song.playing) { tap(B_PLAY); frames(4); }
        tap(B_ARP); frames(2);
        check(kid.scr == KS_JAM && kid_jam && ly_lock == LY_FX && punch.req < 0, "ARP: JAM, the keys are the effects'");
        ppm("kid-jam");
        for (i = 0; i < 8u; i++) {                      /* every pad, by its first and its last key */
            keydown(first[i]); frames(3);
            ok &= punch.req == (int8_t)KID_JAM_FX[i] && kid_jam_on() == i;
            if (i == 4u) ppm("kid-jam-held");
            keyup(first[i]); frames(3);
            ok &= punch.req < 0;
            keydown(last[i]); frames(3);
            ok &= punch.req == (int8_t)KID_JAM_FX[i];
            keyup(last[i]); frames(3);
            ok &= punch.req < 0;
        }
        check(ok, "each of the eight pads holds its effect while a key of it is down, and lets go");
        keydown(14); frames(20);
        check(punch.cur == PX_HPF && peak(8) >= 0, "RISE held: the punch-in runs on the mix");
        keyup(14); frames(20);
        keydown(11); frames(20);
        check(punch.cur == PX_LPF && KID_JAM_FX[3] == PX_LPF && KID_JAM_FX[4] == PX_HPF, "DIVE on the pad before it: the two filter sweeps");
        {   /* the sweeps take four beats of the tempo: 2.4 s at 100 BPM, 150 frames */
            int32_t top = 127 << 8, end = 34 << 8, half;
            frames(55);                                 /* 75 frames held: two beats */
            half = punch.cut;
            check(half < top - (93 << 8) * 45 / 100 && half > top - (93 << 8) * 55 / 100, "DIVE held two beats: half way down");
            frames(65);                                 /* 140 frames: not quite four beats */
            check(punch.cut > end && punch.cut < end + (93 << 8) / 8, "just short of four beats: nearly there");
            frames(20);
            check(punch.cut == end, "four beats: all the way, and it stays");
            keyup(11); frames(20);
            song.g[G_BPM] = 60;                         /* half the tempo: twice as long */
            keydown(14); frames(125);                   /* RISE, two beats of four seconds */
            half = punch.cut;
            check(punch.cur == PX_HPF && half < top - (39 << 8) * 45 / 100 && half > top - (39 << 8) * 55 / 100,
                  "RISE at 60 BPM, two beats: half way up");
            keyup(14); frames(20);
            song.g[G_BPM] = 100;
        }
        check(punch.req < 0 && !fm1_in.notes, "let go: the mix back");
        tap(B_LFO);
        check(trk[3].p[P_MUTE] == !m3 && song.sel == 1, "a track button: that player off at once, no track picked");
        tap(B_LFO);
        check(trk[3].p[P_MUTE] == m3, "again: on");
        turn(EN_K1, -5);
        check(song.g[G_FILT] < 0, "KNOB 1: WHOOSH, the band through the filter");
        frames(2); ppm("kid-jam-whoosh");
        hold(B_REC, 1500); tap(B_GLO); hold(B_GLO, 1500); turn(EN_ALGO, 1); turn(EN_PRESET, 1); turn(EN_K2, 3);
        check(kid.scr == KS_JAM && !song.rec && !rec_wait &&
              notes_on(&trk[0]) + notes_on(&trk[1]) + notes_on(&trk[2]) + notes_on(&trk[3]) == n0,
              "REC, MAGIC and the sound's knobs: nothing of the song changes in JAM");
        keydown(2); frames(3);
        tap(B_HOME); frames(2);
        check(kid.scr == KS_MAIN && !kid_jam && ly_lock == LY_PLAY && punch.req < 0 && song.g[G_FILT] == 0,
              "HOME with a pad held: the tracks again, the effect and the filter gone");
        keyup(2); frames(3);
        check(punch.req < 0, "(its key let go afterwards: nothing)");
        tap(B_ARP); frames(2); tap(B_ARP); frames(2);
        check(kid.scr == KS_MAIN, "ARP in JAM: back too");
        tap(B_ARP); tap(B_SEQ);
        check(kid.scr == KS_STEPS && !kid_jam && ly_lock == LY_STEP, "JAM to STEPS: the keys are steps");
        tap(B_HOME);
    }

    /* what the kid mode must not let through */
    {
        uint32_t page = ui.page, home = ui.home;
        hold(B_HOME, 2000);
        check(!ui.menu, "HOME held: no SLOOP menu");
        hold(B_FX, 1500); hold(B_GLO, 300); hold(B_EDIT, 1500); hold(B_SCL, 1500);
        check(ui.layer == LY_PLAY && ly_lock == LY_PLAY && ui.page == page && ui.home == home && !punch.hold, "no layer, no page of SLOOP behind the buttons");
        edges_btn |= BT(B_OCTDN) | BT(B_OCTUP);
        fm1_in.buttons |= BT(B_OCTDN) | BT(B_OCTUP);
        frames(400);
        fm1_in.buttons &= ~(BT(B_OCTDN) | BT(B_OCTUP));
        frames(2);
        check(kid_on && !kid_uboot, "OCT- + OCT+ held: nothing (update mode is the grown-up menu's)");
    }

    /* the grown-up menu */
    edges_btn |= BT(B_OCTDN) | BT(B_OCTUP) | BT(B_HOME);
    fm1_in.buttons |= BT(B_OCTDN) | BT(B_OCTUP) | BT(B_HOME);
    frames(100); ppm("kid-combo-countdown");
    check(kid.scr != KS_MENU, "the three buttons, 1.6 s: not yet");
    fm1_in.buttons &= ~(BT(B_OCTDN) | BT(B_OCTUP) | BT(B_HOME));
    frames(2);
    combo();
    check(kid.scr == KS_MENU, "OCT- + OCT+ + HOME held 3 s: the grown-up menu");
    frames(2); ppm("kid-menu");
    menu_line(1); turn(EN_K1, 1);
    check(kid_cfg.vol == 1 && kid_cap == 16384 && fav_dirty && settings_later, "MAX VOLUME 50 %: the cap set, kept with the settings");
    menu_line(2); turn(EN_K1, 1); turn(EN_K1, 1);
    menu_line(3); turn(EN_K1, 1); turn(EN_K1, 1);
    menu_line(4); turn(EN_K1, 1);
    menu_line(7); turn(EN_K1, 1);
    frames(2); ppm("kid-menu-set");
    menu_line(8); turn(EN_K1, 1); turn(EN_K1, 1);
    check(kid_cfg.swing == 2u && !strcmp(kid_menu_name(8), "SWING") && !strcmp(kid_menu_val(8), "MEDIUM") &&
          !strcmp(kid_menu_name(7), "CLICK") && !strcmp(kid_menu_name(10), "JAM PAD 1") &&
          !strcmp(kid_menu_name(17), "JAM PAD 8") && !strcmp(kid_menu_name(18), "UPDATE MODE"), "SWING, before the pads: MEDIUM");
    frames(2); ppm("kid-menu-swing");
    menu_line(9); turn(EN_K1, 1);
    check(kid_cfg.dust == 1u && !strcmp(kid_menu_name(9), "DUST") && !strcmp(kid_menu_val(9), "LIGHT"), "DUST, below SWING: LIGHT");
    turn(EN_K1, 1); turn(EN_K1, 1);
    check(kid_cfg.dust == 3u && !strcmp(kid_menu_val(9), "HEAVY"), "DUST: HEAVY");
    frames(2); ppm("kid-menu-dust");
    tap(B_HOME);
    check(kid_on && kid.scr == KS_MAIN, "HOME: back to the kid mode");
    check(song.g[G_SWING] == 40, "SWING MEDIUM: the song's swing, in force");
    song.g[G_SWING] = 0; frames(2);
    check(song.g[G_SWING] == 40, "a song loaded with another swing: the menu's again");
    check(song.g[G_DUST] == 96, "DUST HEAVY: the song's dust, in force");
    song.g[G_DUST] = 0; frames(2);
    check(song.g[G_DUST] == 96, "a song loaded with another dust: the menu's again");
    check(trk[0].p[P_SCALE] == 1 && trk[0].p[P_ROOT] == 2 && song.g[G_CLOCK] == 1, "NOTES MAJOR, KEY D, CLICK ON: in force");
    tap(B_LFO); tap(B_GLO); frames(2);
    check(trk_len(TDRUM) == 64u, "LOOP 4 BARS: the next MAGIC is four bars long");
    tap(B_PLAY); frames(4);
    {   /* the cap: the same loud mix, MASTER full, with and without */
        int32_t a, b;
        song.master_q12 = 4096;
        kid_cfg.vol = 3; kid_cfg_fix();
        kid_magic(1); frames(4);
        a = peak(2000);
        kid_cfg.vol = 1; kid_cfg_fix();
        b = peak(2000);
        printf("kid: peak %d uncapped, %d at 50 %%\n", a, b);
        check(a > 4000 && b <= a / 2 + 2 && b > a / 4, "MAX VOLUME 50 %: the output peaks at half");
        check(b <= 16384, "and never above half of full scale");
        tap(B_PLAY); frames(4);
    }
    combo();
    menu_line(0); turn(EN_K1, 1);
    check(kid_cfg.full == 1, "MODE: FULL SLOOP");
    menu_line(KID_NCFG);
    frames(2); ppm("kid-menu-update");
    tap(B_HOME);
    check(!kid_on && ly_bit[LY_FX] != 0 && dyn_bit[0] != 0, "HOME: the full SLOOP, its layers back");
    frames(4); ppm("kid-sloop");
    hold(B_HOME, 1000);
    check(ui.menu == 1, "SLOOP: HOME held opens its menu, as ever");
    tap(B_HOME); frames(2); ui.menu = 0; frames(2);
    {   /* the menu from SLOOP changes nothing of the song */
        int16_t sc = trk[0].p[P_SCALE];
        trk[0].p[P_SCALE] = 9;
        combo();
        check(kid_on && kid.scr == KS_MENU, "SLOOP: the three buttons open the grown-up menu too");
        tap(B_HOME);
        check(!kid_on && trk[0].p[P_SCALE] == 9, "and back to SLOOP: its scale untouched");
        trk[0].p[P_SCALE] = sc;
    }
    {   /* the three as fingers put them down, the OCTs then HOME: SLOOP does nothing of its own meanwhile */
        uint32_t three = BT(B_OCTDN) | BT(B_OCTUP) | BT(B_HOME);
        song.octave = 2; frames(2);
        edges_btn |= BT(B_OCTDN); fm1_in.buttons |= BT(B_OCTDN); frames(3);
        edges_btn |= BT(B_OCTUP); fm1_in.buttons |= BT(B_OCTUP); frames(3);
        edges_btn |= BT(B_HOME); fm1_in.buttons |= BT(B_HOME); frames(1500u / 16u);
        check(!kid_on && !ui.menu, "SLOOP: the three held: HOME opens no menu of SLOOP's under them");
        frames(1700u / 16u);
        check(kid_on && kid.scr == KS_MENU && song.octave == 2, "then the grown-up menu, the octave as it was");
        fm1_in.buttons &= ~three; frames(2);
        tap(B_HOME);
        check(!kid_on && !ui.menu, "let go, HOME: SLOOP again, no menu left open");
    }
    {   /* and by SLOOP's own MENU: its last section */
        hold(B_HOME, 1000);
        for (i = 0; i < 5; i++) turn(EN_SELECT, 1);
        frames(2); ppm("kid-sloop-menu");
        check(ui.menu == 1 && ui.menu_sel == MI_KID, "SLOOP's MENU: a KIDFM section after SYSTEM");
        tap(B_OCTUP);
        check(kid_on && kid.scr == KS_MENU && !ui.menu, "OCT+ there: the grown-up menu");
        frames(2); tap(B_HOME);
        check(!kid_on && !ui.menu, "HOME: SLOOP again");
    }
    combo();
    menu_line(13); turn(EN_K1, 1);                      /* JAM PAD 4: the effect after its own */
    check(kid_cfg.pad[3] == 1u && KID_JAM_FX[3] == PX_LPF + 1u && fav_dirty, "JAM PAD 4, KNOB 1: the next effect on that pad, kept with the settings");
    frames(2); ppm("kid-menu-pads");
    turn(EN_K1, -1); turn(EN_K1, -1);
    check(KID_JAM_FX[3] == PX_LPF - 1u, "back past its own: the one before (all 27 in a ring)");
    {   /* the pad on the JAM screen, and through the settings' record */
        side_rec_t r;
        side_fill(&r);
        memset(&kid_cfg, 0, sizeof kid_cfg); kid_cfg_fix();
        side_take(&r); kid_cfg_fix();
        check(KID_JAM_FX[3] == PX_LPF - 1u && KID_JAM_FX[4] == PX_HPF, "the settings' record: the pad's effect out and in");
        memset(r.kpad, 0xFF, sizeof r.kpad);            /* a record of 0.4 and before: nothing written there */
        side_take(&r); kid_cfg_fix();
        check(KID_JAM_FX[3] == PX_LPF && !kid_cfg.pad[3], "a record of before the pads: the pads' own effects");
        kid_cfg.pad[3] = 26; kid_cfg.full = 0; kid_cfg_fix();
        tap(B_HOME); tap(B_ARP); frames(3); ppm("kid-jam-custom");
        keydown(11); frames(4);
        check(kid.scr == KS_JAM && punch.req == (int8_t)(PX_LPF - 1) && kid_jam_on() == 3u, "in JAM: the pad plays the effect chosen");
        keyup(11); frames(4); tap(B_ARP);
        combo();
        kid_cfg.full = 1;
    }
    menu_line(KID_NCFG); tap(B_REC);
    check(kid_uboot == 1, "UPDATE MODE + REC: asked for (main.c)");
    kid_uboot = 0;
    menu_line(0); turn(EN_K1, 1);
    for (i = 1; i < KID_NCFG; i++) { menu_line(i); while (((uint8_t *)&kid_cfg)[i]) turn(EN_K1, 1); }
    tap(B_HOME);
    check(kid_on && kid.scr == KS_MAIN && !kid_cfg.full && trk[0].p[P_SCALE] == 5, "MODE KID, every setting at its default: the kid mode again");
    {   /* a settings record of another version */
        kid_cfg.vol = 200; kid_cfg.notes = 9;
        kid_cfg_fix();
        check(kid_cfg.vol == 0 && kid_cfg.notes == 0 && kid_cap == KID_VOL[0], "settings out of range: the defaults");
    }
    {   /* the side record keeps the settings */
        side_rec_t r;
        kid_cfg_t was;
        kid_cfg.key = 7; kid_cfg.bars = 2; kid_cfg.swing = 3; kid_cfg.dust = 2;
        was = kid_cfg;
        side_fill(&r);
        memset(&kid_cfg, 0, sizeof kid_cfg);
        side_take(&r);
        check(!memcmp(&was, &kid_cfg, sizeof was), "the settings' side record: the grown-up menu's settings out and in");
        r.kid[3] = 3;
        side_take(&r);
        check(kid_cfg.key == 7, "a record that fails its CRC: not taken");
        kid_cfg.key = 0; kid_cfg.bars = 0; kid_cfg.swing = 0; kid_cfg.dust = 0;
    }
    {   /* left playing: stopped after five minutes without a touch */
        kid_magic(1); frames(4);
        check(song.playing, "(a song playing)");
        fm1_ms += 299000u; frames(4);
        check(song.playing, "4 min 59 s untouched: still playing");
        fm1_ms += 2000u; frames(6);
        check(!song.playing, "5 minutes untouched: stopped (the autosave can run)");
    }

    {   /* random use: nothing asserts, every draw stays on the screen, the kid mode holds */
        uint32_t n, rnd = 12345u, left = 0;
        for (n = 0; n < 30000u; n++) {
            rnd = rnd * 1664525u + 1013904223u;
            if ((rnd >> 28) < 3u) {
                uint32_t b = (rnd >> 8) % NB;
                edges_btn |= BT(b);
                fm1_in.buttons |= BT(b);
            } else if ((rnd >> 28) < 7u) {
                fm1_in.buttons &= ~BT((rnd >> 8) % NB);
            } else if ((rnd >> 28) < 10u) {
                fm1_in.notes ^= 1u << ((rnd >> 8) % 27u);
            } else if ((rnd >> 28) < 12u) {
                encs[(rnd >> 8) % 7u] += (int32_t)((rnd >> 12) % 5u) - 2;
            }
            if (kid.scr == KS_MENU) {                    /* (a random walk may reach the menu: MODE stays KID) */
                kid_cfg.full = 0;
                kid_uboot = 0;
            }
            frame();
            left += !kid_on;
        }
        fm1_in.buttons = 0; fm1_in.notes = 0;
        frames(4);
        check(!left && !ui.menu && ui.layer == LY_PLAY, "30000 frames of random use: the kid mode holds, SLOOP's screens stay shut");
        ppm("kid-after-fuzz");
    }
    printf("kid: %s\n", fails ? "FAIL" : "PASS");
    return fails != 0;
}
