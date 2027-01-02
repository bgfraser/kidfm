/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 bgfraser (kidfm); built on SLOOP by isod89 and Felucca by Leo Kuroshita, Hügelton Instruments */
/* kidfm: the kid mode, a simple panel over SLOOP (which stays whole behind the grown-up menu).
 *
 *   FX SEL ENV LFO   tracks 1..4 (bass, chords, tune, drums): press to pick one, press it again to turn it off / on
 *   PLAY             start / stop
 *   REC              record what is played into the loop (stopped: the first note starts it); again: stop recording.
 *                    Held: the track is cleared
 *   EDIT             oops: the last change undone (again: back)
 *   GLO              MAGIC: a pattern made up for the track picked. Held: a whole new song
 *   SEQ              the STEPS screen: the black keys pick a row (a drum sound, a note), the white keys are the 16
 *                    steps of the bar; OCT- / OCT+ the bar
 *   SAVE             the SONGS screen: tracks 1..4 are four songs, press: play it, held: save into it; REC held: an
 *                    empty song, and held again over it: the save of the song lit cleared
 *   ARP              the notes held ripple up (the arpeggiator on / off)
 *   HOME             back to the tracks (there: every note off)
 *   OCT- OCT+        one octave down / up
 *   SELECT           the tempo;  ALGORITHM  the family of sounds;  PRESETS  the sound
 *   KNOB 1..4        the track's volume, tone, echo, space
 *   OCT- + OCT+ + HOME held 3 s: the grown-up menu (kid mode / the full SLOOP, the loudest volume, the notes the keys
 *                    play, the loop's length, MAGIC, auto stop, the click, update mode). It works in SLOOP too.
 *
 * The audio ISR sees none of the buttons in kid mode (ui_layers.c layers_init); the keys play the track picked through
 * SLOOP's scale lock, so every key sounds right. Everything here is the UI's: compiled for size, never in the audio path. */
#if FELUCCA_KID
#define KID_HOLD_MS 1200u                       /* a hold that clears, saves or makes a song: this long, a bar fills */
#define KID_COMBO_MS 3000u                      /* the grown-up menu's three buttons */
enum { KS_MAIN, KS_STEPS, KS_SONGS, KS_MENU, KS_JAM };

static struct {
    uint8_t scr;                                /* KS_* */
    uint8_t snd[NPART];                         /* each part's place in KID_SND */
    uint8_t row[NTRK];                          /* STEPS: the row picked on each track */
    uint8_t page;                               /* STEPS: the bar shown */
    uint8_t prog;                               /* MAGIC: the chords (KID_PROG) when no track tells */
    uint8_t msel;                               /* the grown-up menu's line */
    uint8_t held, hold_done;                    /* the button (B_*) whose tap / hold is timed, NB: none; its hold fired */
    uint8_t wipe;                               /* SONGS: the song (1..4) whose save goes once the music has stopped */
    uint32_t hold_t0;
    uint32_t sess;                              /* STEPS: the undo session of this visit */
    uint32_t rnd;
    uint32_t c_head, c_row[NTRK], c_foot, c_dial, c_body[12];   /* what was drawn last */
} kid;
static step_t kid_buf[NSTEP];                   /* MAGIC: the pattern being made */

/* the sounds: seven families of eight, places in ui.c BANK (tests/kid_sim.c checks every name) */
#define KID_NBANK 7u
static const char *const KID_BANK[KID_NBANK] = {"BASS", "KEYS", "BELLS", "LEAD", "STRUM", "SOFT", "FUN"};
static const uint8_t KID_SND[KID_NBANK * 8u] = {
    11, 3, 10, 7, 6, 13, 14, 0,                 /* FUNK BASS, SUB BASS, FAT BASS, ACID 303, WOBBLE, GB BASS, UP BASS, 808 BOOM */
    27, 22, 24, 31, 34, 41, 40, 25,             /* GRAND PNO, RHODES, WURLI, CLAV, SOUL ORGAN, ROCK ORGAN, ACCORDION, M1 PIANO */
    91, 92, 93, 94, 100, 101, 103, 99,          /* MUSIC BOX, KALIMBA, MARIMBA, VIBES, STEEL DRUM, GLOCKEN, XYLOPHONE, HARP */
    75, 70, 79, 86, 74, 80, 72, 84,             /* GAME LEAD, SUPERSAW, PAN FLUTE, SQR LEAD, TALKBOX, HARMONICA, SYNC LEAD, ROBOT */
    110, 111, 114, 113, 105, 104, 61, 119,      /* NYLON GTR, STEEL GTR, BANJO, KOTO, SITAR, STR PLUCK, CELLO BOW, STEEL PAN */
    44, 52, 53, 46, 55, 57, 45, 48,             /* WARM PAD, CHOIR AAH, SOUL OOH, GLASS PAD, ENSEMBLE, SHIMMER, SAW PAD, CZ STRING */
    129, 133, 135, 121, 139, 145, 137, 81,      /* SYN BRASS, BRASS SECT, CHIP CHORD, 1BIT BEEP, HAND DRUM, TIMPANI, SCRATCH, NZ ARCADE */
};
static const char *const KID_ROLE[NTRK] = {"BASS", "CHORDS", "TUNE", "DRUMS"};
/* STEPS: the eleven black keys (key index) and, on the drum track, the sound of each */
static const uint8_t KID_BLACK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
static const uint8_t KID_LANE[11] = {0, 2, 3, 4, 5, 7, 9, 10, 11, 13, 15};   /* kick snare clap hat open rim toms crash shaker bell */
/* the grown-up menu: a line per byte of kid_cfg_t, in its order, then UPDATE MODE */
#define KID_NCFG 18u
static const uint8_t KID_CFG_N[KID_NCFG] = {2, 4, 5, 12, 3, 2, 3, 2, 4, 4, PUNCH_NFX, PUNCH_NFX, PUNCH_NFX,
                                             PUNCH_NFX, PUNCH_NFX, PUNCH_NFX, PUNCH_NFX, PUNCH_NFX};
static const uint8_t KID_SWING[4] = {0, 20, 40, 67};                /* SWING -> G_SWING (0 = 50 %, 100 = 75 %): off,
                                                                     * 55 %, 60 %, and 67 %, the triplet's */
static const uint8_t KID_DUST[4] = {0, 24, 56, 96};                 /* DUST -> G_DUST (0..127), fx.c's old sampler and record */
/* JAM: the eight pads' own effects (the grown-up menu's JAM PAD lines count on from them), and every effect's name here */
static const uint8_t KID_JAM_DEF[8] = {PX_LOOP8, PX_LOOP16, PX_REV, PX_LPF, PX_HPF, PX_ECHO, PX_CRUSH, PX_OCT};
static const char KID_FX_NAME[PUNCH_NFX][8] = {
    "AGAIN", "REPEAT", "STUTTER", "BUZZ", "JITTER", "REVERSE", "STOP", "SLOW", "DIVE", "RISE", "PHONE", "ROBOT", "CRUNCH", "CHOP",
    "ECHO", "WOBBLE", "NO BASS", "NO MID", "NO HIGH", "REWIND", "SQUEAK", "JET", "SPIN", "FREEZE", "GALLOP", "MONO", "FADE"};
static const uint16_t KID_VOL[4] = {22938, 16384, 11469, 0};        /* MAX VOLUME, Q15: 70 %, 50 %, 35 %, no cap */
static const uint8_t KID_BARS[3] = {2, 4, 1};
static const uint8_t KID_SCALE[5] = {5, 6, 1, 2, 0};                /* NOTES -> P_SCALE: PEN, MPEN, MAJ, MIN, CHR */

#define KID_BIT(b) (1u << panel.btn[b])
UI_SMALL static int kid_minor(void) { return kid_cfg.notes == 1u || kid_cfg.notes == 3u; }
UI_SMALL static uint32_t kid_rand(uint32_t n)
{
    kid.rnd ^= kid.rnd << 13;
    kid.rnd ^= kid.rnd >> 17;
    kid.rnd ^= kid.rnd << 5;
    return n ? (kid.rnd >> 8) % n : 0u;
}

/* ------------------------------------------------------------ settings --- */
/* what the kid mode keeps true while it runs (a song loaded brings its own key, click, swing and dust): the keys of every
 * part locked to the scale of the menu, no chord mode, the click, the swing and the dust as the menu says */
UI_SMALL static void kid_lock(void)
{
    uint32_t i;
    for (i = 0; i < NPART; i++) {
        track_t *t = &trk[i];
        t->p[P_ROOT] = (int16_t)kid_cfg.key;
        t->p[P_SCALE] = (int16_t)KID_SCALE[kid_cfg.notes];
        t->p[P_QUANT] = (int16_t)(kid_cfg.notes != 4u);
        t->p[P_CHORD] = 0;
    }
    song.g[G_CLOCK] = (int16_t)(kid_cfg.click ? 1 : 0);
    song.g[G_SWING] = (int16_t)KID_SWING[kid_cfg.swing];
    song.g[G_DUST] = (int16_t)KID_DUST[kid_cfg.dust];
    song.solo = 0;
    if (kid.scr != KS_JAM)
        song.g[G_FILT] = 0;                         /* (JAM's WHOOSH: never left on the song) */
}
UI_SMALL static void kid_cfg_fix(void)              /* the menu's settings checked; MAX VOLUME holds in SLOOP too */
{
    uint32_t i;
    uint8_t *c = (uint8_t *)&kid_cfg;
    for (i = 0; i < KID_NCFG; i++)
        if (c[i] >= KID_CFG_N[i])
            c[i] = 0;                               /* (a record of another version: the default) */
    kid_cap = KID_VOL[kid_cfg.vol];
    for (i = 0; i < 8u; i++)
        KID_JAM_FX[i] = (uint8_t)((KID_JAM_DEF[i] + kid_cfg.pad[i]) % PUNCH_NFX);
}
UI_SMALL static void kid_go(uint32_t scr)           /* to a screen */
{
    kid.scr = (uint8_t)scr;
    kid.held = NB;
    kid.page = 0;
    kid.sess = (undo_sess += 4u) | 3u;
    kid_jam = scr == KS_JAM;                        /* JAM: the keys are effects (seq.c key_down), held */
    punch.keybit = 0;
    punch.req = -1;                                 /* (an effect held as the screen changes: let go) */
    ly_lock = scr == KS_STEPS ? LY_STEP : scr == KS_JAM ? LY_FX : LY_PLAY;   /* STEPS: the keys are the UI's (seq.c
                                                     * lk_q), they play nothing */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.msg_t = 0;
    ui.force = 1;
}
/* the place of part i's sound in KID_SND (as it is: none) */
UI_SMALL static void kid_snd_find(uint32_t i)
{
    uint32_t p;
    if (!bank_ready)
        bank_resolve();
    for (p = 0; p < sizeof KID_SND; p++)
        if (BANK[KID_SND[p]].e == trk[i].eng_req && bank_pi[KID_SND[p]] == trk[i].preset)
            kid.snd[i] = (uint8_t)p;
}
UI_SMALL static void kid_enter(int clear)
{
    uint32_t i;
    kid_on = 1;
    kid.held = NB;
    ui.menu = 0;
    ui.layer = LY_PLAY;
    ui.hold_kind = 0;
    ui.sheet = 0;
    song.seq_mode = 0;
    vis_on = 0;
    kb_grid = 0;
    if (arrangement_enabled) {                      /* (a song of sections playing: the loop again) */
        transport_req = 2;
        arrangement_enabled = 0;
    }
    song.octave = (int8_t)clamp(song.octave, -1, 1);
    layers_init();                                  /* (no button is the audio ISR's now) */
    kid_cfg_fix();
    rec_tempo = 0;                                  /* an empty song: SLOOP's free take (REC, play, REC on the beat: the
                                                     * loop and its tempo, seq.c ft_close); else at the tempo set */
    rec_count = 0;
    rec_quant_off = 0;
    kid_lock();
    for (i = 0; i < NPART; i++)
        kid_snd_find(i);
    kid.scr = KS_MAIN;
    ly_lock = LY_PLAY;
    if (clear)
        lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.force = 1;
}
UI_SMALL static void kid_leave(void)                /* to the full SLOOP */
{
    kid_on = 0;
    ly_lock = LY_PLAY;
    layers_init();
    go_home();
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.force = 1;
}
UI_SMALL static void kid_boot(void)                 /* power-on (main.c felucca_init, the settings read) */
{
    kid.rnd = 0x2545F491u;
    kid.held = NB;
    kid.snd[1] = 9;
    kid.snd[2] = 24;
    kid_cfg_fix();
    if (!kid_cfg.full)
        kid_enter(0);                               /* (the logo stays: main.c clears the screen after it) */
}

/* -------------------------------------------------------------- MAGIC --- */
/* A pattern made up for a track, by what the track is for: 1 a bass line, 2 chords, 3 a tune, 4 a drum beat. The
 * three parts follow the same chords: those the bass or the chords already play (the lowest note where each chord
 * begins), else a progression picked at random. All in the key and the scale of the grown-up menu. */
static const uint8_t KID_MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, KID_MIN[7] = {0, 2, 3, 5, 7, 8, 10};
static const uint8_t KID_PENT[2][5] = {{0, 1, 2, 4, 5}, {0, 2, 3, 4, 6}};   /* the tune's degrees: major, minor */
static const uint8_t KID_PROG[6][4] = {{0, 4, 5, 3}, {0, 5, 3, 4}, {0, 3, 4, 3}, {5, 3, 0, 4}, {0, 3, 0, 4}, {0, 2, 3, 4}};
static const uint16_t KID_BEAT[8][3] = {            /* kick, snare, hat: a bit per 1/16 */
    {0x1111, 0x1010, 0x4444},                       /* four on the floor */
    {0x0501, 0x1010, 0x5555},                       /* rock */
    {0x0481, 0x1010, 0x5555},                       /* boom bap */
    {0x1111, 0x1010, 0x5555},                       /* disco */
    {0x0909, 0x1010, 0xFFFF},                       /* funk */
    {0x0401, 0x0100, 0x5555},                       /* half time */
    {0x4141, 0x1010, 0x5555},                       /* latin */
    {0x1111, 0x4848, 0x5555},                       /* dembow */
};
static const uint16_t KID_BASS[6] = {0x0101, 0x5555, 0x4949, 0x4141, 0x1111, 0x0581};
static const uint16_t KID_STAB[3] = {0x1111, 0x4444, 0x2449};

UI_SMALL static int32_t kid_deg(int32_t d)          /* degree d of the scale (any sign), in semitones from its root */
{
    int32_t o = d >= 0 ? d / 7 : -((6 - d) / 7);
    return 12 * o + (kid_minor() ? KID_MIN : KID_MAJ)[d - 7 * o];
}
/* the chord (its root's degree) of segment seg for track self: as the bass or the chords play it, else KID_PROG */
UI_SMALL static uint32_t kid_chord(uint32_t seg, uint32_t seglen, uint32_t self)
{
    uint32_t i, k, d;
    for (i = 0; i < 2u; i++) {
        const step_t *st = &trk[i].step[(seg * seglen) % NSTEP];
        uint32_t lo = 127;
        if (i == self || !step_on(st))
            continue;
        for (k = 0; k < st->n && k < 4u; k++)
            if (st->note[k] < lo)
                lo = st->note[k];
        for (d = 0; d < 7u; d++)
            if ((uint32_t)kid_deg((int32_t)d) == (lo + 120u - kid_cfg.key) % 12u)
                return d;
    }
    return KID_PROG[kid.prog % 6u][seg & 3u];
}
UI_SMALL static void kid_put(uint32_t i, uint32_t note)   /* a note into step i of the pattern being made */
{
    step_t *s = &kid_buf[i % NSTEP];
    if (s->time != ST_NOTE)
        s->n = 0;
    if (s->n < 4u)
        s->note[s->n++] = (uint8_t)clamp((int32_t)note, 0, 127);
    s->time = ST_NOTE;
    s->vel = 100;
}
UI_SMALL static void kid_make(uint32_t ti, uint32_t len)
{
    track_t *t = &trk[ti];
    uint32_t bars = len / 16u, seglen = bars > 1u ? 16u : 8u, i, tie = 0;
    int32_t key = (int32_t)kid_cfg.key;
    memset(kid_buf, 0, sizeof kid_buf);
    if (ti == TRK_DRUM) {
        dstep_t *d = (dstep_t *)kid_buf;
        const uint16_t *b = KID_BEAT[kid_rand(8)];
        uint32_t sn = kid_rand(3) ? 2u : 3u, fill = bars > 1u && kid_rand(3), extra = kid_rand(4);
        for (i = 0; i < len; i++) {
            uint32_t s = i & 15u, last = i >= len - 16u;
            if ((b[0] >> s) & 1u)
                dstep_set(&d[i], 0, LV_NORM, 0);
            if (last && fill && s >= 12u) {             /* the last beat: a fill down the toms */
                dstep_set(&d[i], s == 12u ? 2u : s == 13u ? 10u : s == 14u ? 10u : 9u, s == 13u ? LV_SOFT : LV_NORM, 0);
                continue;
            }
            if ((b[1] >> s) & 1u)
                dstep_set(&d[i], sn, LV_NORM, 0);
            if ((b[2] >> s) & 1u)
                dstep_set(&d[i], 4, (s & 3u) ? LV_SOFT : LV_NORM, 0);
            if (extra == 1u && s == 14u && last)
                dstep_set(&d[i], 5, LV_NORM, 0);        /* an open hat into the next round */
            if (extra == 2u && (s & 3u) == 2u)
                dstep_set(&d[i], 13, LV_GHOST, 0);      /* a shaker between */
        }
        if (!kid_rand(3))
            dstep_set(&d[0], 11, LV_SOFT, 0);           /* a crash on the one */
    } else {
        uint32_t style = kid_rand(6), poly = t->p[P_VOICE] == V_POLY, minor = (uint32_t)kid_minor(), keep = 0;
        uint16_t rh[2];
        int32_t p = 2 + (int32_t)kid_rand(4);
        for (i = 0; i < NSTEP; i++)
            kid_buf[i].time = ST_REST;
        for (i = 0; i < 2u; i++) {                      /* the tune's rhythm: two bars of it (the odd bars, the even) */
            uint32_t s;
            rh[i] = 1;
            for (s = 1; s < 16u; s++)
                if (kid_rand(100) < ((s & 1u) ? 10u : (s & 3u) ? 50u : 72u))
                    rh[i] |= (uint16_t)(1u << s);
        }
        for (i = 0; i < len; i++) {
            uint32_t s = i & 15u, seg = i / seglen, first = i % seglen == 0u, d = kid_chord(seg, seglen, ti), k;
            if (ti == 0u) {                             /* the bass: the chord's root, low; now and then its fifth or octave */
                uint16_t m = KID_BASS[style];
                int32_t root = 36 + key + kid_deg((int32_t)d);
                if (root > 47)
                    root -= 12;
                if (first || ((m >> s) & 1u)) {
                    kid_put(i, (uint32_t)(root + (s >= 12u && !first && !kid_rand(3) ? (kid_rand(2) ? 12 : 7) : 0)));
                    tie = style == 0u ? 5u : style == 4u ? 1u : 0u;
                } else if (tie) {
                    kid_buf[i].time = ST_TIE;
                    tie--;
                }
            } else if (ti == 1u) {                      /* the chords: three notes around the middle of the keys */
                int32_t base = 60 + key - (d >= 4u ? 12 : 0);
                uint32_t held = style < 2u, arp = !poly || style == 5u;
                if (arp) {                              /* (a sound of one voice: the chord's notes in turn) */
                    static const uint8_t UP[4] = {0, 2, 4, 2};
                    if (!(s & 1u))
                        kid_put(i, (uint32_t)(base + kid_deg((int32_t)(d + UP[(s >> 1) & 3u]))));
                } else if (first || (!held && ((KID_STAB[style - 2u] >> s) & 1u))) {
                    for (k = 0; k < 3u; k++)
                        kid_put(i, (uint32_t)(base + kid_deg((int32_t)(d + 2u * k))));
                } else if (held && i % seglen < seglen - 1u) {
                    kid_buf[i].time = ST_TIE;
                }
            } else {                                    /* the tune: up and down the pentatonic, on a note of the chord
                                                         * where each chord begins; the third bar plays the first again */
                uint32_t bar = i / 16u;
                if (!s && bar == 0u)
                    keep = kid.rnd;
                if (!s && bar == 2u) {
                    kid.rnd = keep;
                    p = 2 + (int32_t)kid_rand(4);
                }
                if ((rh[bar & 1u] >> s) & 1u) {
                    static const int8_t WALK[7] = {-2, -1, -1, 0, 1, 1, 2};
                    if (first || !s) {                  /* the nearest note of the chord */
                        static const int8_t NEAR[5] = {0, 1, -1, 2, -2};
                        for (k = 0; k < 5u; k++) {
                            int32_t q = p + NEAR[k];
                            uint32_t dg = KID_PENT[minor][(uint32_t)(q + 10) % 5u];
                            if (q >= 0 && q <= 9 && (dg == d % 7u || dg == (d + 2u) % 7u || dg == (d + 4u) % 7u)) {
                                p = q;
                                break;
                            }
                        }
                    } else {
                        p = clamp(p + WALK[kid_rand(7)], 0, 9);
                    }
                    kid_put(i, (uint32_t)(60 + key + kid_deg((int32_t)KID_PENT[minor][(uint32_t)p % 5u] + 7 * (p / 5))));
                    tie = kid_rand(2);
                } else if (tie) {
                    kid_buf[i].time = ST_TIE;           /* a longer note */
                    tie = 0;
                }
            }
        }
    }
    undo_mark(t, (undo_sess += 4u) | 3u);
    fm1_irq_off();                                      /* the audio ISR must not play half a pattern */
    steps_clear(t);
    t->p[P_SLEN] = (int16_t)len;
    t->p[P_SDIV] = 2;                                   /* 1/16 */
    memcpy(t->step, kid_buf, sizeof t->step);
    t->p[P_MUTE] = 0;
    t->seq_active = 1;
    fm1_irq_on();
    sync_reload = 1;
    ui.force = 1;
}
UI_SMALL static uint32_t kid_len(void)              /* the loop's steps: as the tracks that play something, else the menu's */
{
    uint32_t i, len = 0;
    for (i = 0; i < NTRK; i++)
        if (!track_empty(&trk[i]) && trk_len(&trk[i]) > len)
            len = trk_len(&trk[i]);
    if (!len)
        len = 16u * KID_BARS[kid_cfg.bars];
    return len > 32u ? 64u : len > 16u ? 32u : 16u;
}
UI_SMALL static void kid_magic(int song_too)
{
    uint32_t i, len;
    if (kid_cfg.magic_off) {
        ui_message("MAGIC IS OFF");
        return;
    }
    kid.rnd ^= fm1_ms * 2654435761u + fm1_ticks();
    if (!kid.rnd)
        kid.rnd = 1;
    if (song_too) {                                     /* a whole song: new chords, every track, the menu's length */
        kid.prog = (uint8_t)kid_rand(6);
        len = 16u * KID_BARS[kid_cfg.bars];
        song.rec = 0;
        rec_wait = 0;
        for (i = 0; i < NPART; i++) {                   /* (the old bass and chords tell nothing) */
            fm1_irq_off();
            steps_clear(&trk[i]);
            fm1_irq_on();
        }
        for (i = 0; i < NTRK; i++)
            kid_make(i, len);
        ui_message("A NEW SONG!");
    } else {
        if (project_empty())
            kid.prog = (uint8_t)kid_rand(6);
        kid_make(song.sel % NTRK, kid_len());
        ui_message("MAGIC!");
    }
    if (!song.playing && !ft_owns_press())
        transport_req = 1;                              /* heard at once */
}

/* -------------------------------------------------------------- STEPS --- */
UI_SMALL static uint32_t kid_row_note(const track_t *t, uint32_t r)   /* a synth part: the note of row r */
{
    uint32_t mask = t->p[P_SCALE] ? scale_mask(t) : SCALE_MASK[1];
    int32_t n = 60 + t->p[P_ROOT] + t->p[P_TRANS], guard = 160;
    while (r && guard--) {
        n++;
        if ((mask >> (uint32_t)((n - t->p[P_ROOT] + 120) % 12)) & 1u)
            r--;
    }
    return (uint32_t)clamp(n, 0, 127);
}
UI_SMALL static void kid_hear(uint32_t r)           /* the row's sound */
{
    if (is_drum(TSEL))
        audition_lane(KID_LANE[r]);
    else
        kid_aud = (uint16_t)(0x8000u | (uint32_t)song.sel << 8 | kid_row_note(TSEL, r));
}
UI_SMALL static void kid_step_key(uint32_t k)       /* a key on the STEPS screen */
{
    track_t *t = TSEL;
    uint32_t r, idx, on = 0, j;
    for (r = 0; r < 11u; r++)
        if (KID_BLACK[r] == k) {                        /* a black key: its row */
            kid.row[song.sel % NTRK] = (uint8_t)r;
            kid_hear(r);
            return;
        }
    r = kid.row[song.sel % NTRK];
    idx = kid.page * 16u + lane_of_key(k);              /* a white key: its step in the bar shown */
    if (idx >= trk_len(t))
        return;
    undo_mark(t, kid.sess);
    fm1_irq_off();
    if (is_drum(t)) {
        dstep_t *d = &t->dstep[idx];
        if (dstep_has(d, KID_LANE[r])) {
            dstep_clr(d, KID_LANE[r]);
        } else {
            dstep_set(d, KID_LANE[r], LV_NORM, 0);
            on = 1;
        }
    } else {
        step_t *st = &t->step[idx];
        uint32_t note = kid_row_note(t, r), n = 0;
        uint8_t keep[4];
        for (j = 0; st->time == ST_NOTE && j < st->n && j < 4u; j++)
            if (st->note[j] != note)
                keep[n++] = st->note[j];
        if (st->time == ST_NOTE && n < st->n) {         /* it was there: out (the others stay) */
            step_clear(st);
            for (j = 0; j < n; j++)
                step_add(t, idx, keep[j], 100, LV_NORM, 0);
        } else {
            step_add(t, idx, note, 100, LV_NORM, 0);
            on = 1;
        }
    }
    t->seq_active = 1;
    fm1_irq_on();
    if (on && !song.playing)
        kid_hear(r);
    sync_reload = 1;
}
/* the cell of row r in step idx: 0 nothing, 1 a hit / a note, 2 a note held on (a tie), 3 a note off the rows */
UI_SMALL static uint32_t kid_cell(const track_t *t, uint32_t idx, uint32_t r, const uint8_t *rn)
{
    const step_t *st = &t->step[idx];
    uint32_t k, guard = NSTEP, tied = 0;
    if (is_drum(t))
        return (uint32_t)dstep_has(&t->dstep[idx], KID_LANE[r]);
    while (st->time == ST_TIE && idx && guard--) {      /* a tie: the note before it goes on */
        st = &t->step[--idx];
        tied = 1;
    }
    if (st->time != ST_NOTE)
        return 0;
    for (k = 0; k < st->n && k < 4u; k++) {
        if (st->note[k] == rn[r])
            return tied ? 2u : 1u;
        if (!tied && ((r == 0u && st->note[k] < rn[0]) || (r == 10u && st->note[k] > rn[10])))
            return 3u;
    }
    return 0;
}
UI_SMALL static void kid_rows_notes(const track_t *t, uint8_t *rn)
{
    uint32_t r;
    for (r = 0; r < 11u; r++)
        rn[r] = (uint8_t)(is_drum(t) ? 0u : kid_row_note(t, r));
}
#define KID_CX(c) (6 + (int32_t)(c) * 14 + (int32_t)((c) >> 2) * 2)
UI_SMALL static void kid_steps_draw(void)
{
    track_t *t = TSEL;
    uint32_t sel = song.sel % NTRK, len = trk_len(t), row = kid.row[sel], r, c, pos = t->seq_idx % len;
    uint8_t rn[11];
    kid_rows_notes(t, rn);
    for (r = 0; r < 11u; r++) {                         /* a strip a row, drawn when it changes; row 0 at the bottom */
        uint8_t cell[16];
        uint32_t sig = sel * 7u + (r == row) * 31u + kid.page * 131u + len * 977u + rn[r] * 7919u;
        for (c = 0; c < 16u; c++) {
            uint32_t idx = kid.page * 16u + c;
            cell[c] = (uint8_t)(idx < len ? 1u + kid_cell(t, idx, r, rn) : 0u);
            sig = sig * 5u + cell[c];
        }
        if (!ui.force && sig == kid.c_body[r])
            continue;
        kid.c_body[r] = sig;
        cv_begin(240, 12, C_BLACK);
        if (r == row)
            cv_rect(0, 1, 3, 10, TE_COL[sel]);
        for (c = 0; c < 16u; c++) {
            int32_t x = KID_CX(c);
            if (!cell[c])
                continue;
            cv_rect(x, 1, 12, 10, cell[c] == 2u ? TE_COL[sel] : cell[c] == 4u ? TE_DIM[sel] :
                    r == row ? ((c & 3u) ? TE_G2 : TE_G3) : ((c & 3u) ? TE_G1 : TE_G2));
            if (cell[c] == 3u)
                cv_rect(x, 4, 12, 4, TE_MID[sel]);      /* held on */
        }
        cv_blit(0, 44u + (10u - r) * 12u);
    }
    {                                                   /* where it plays: a mark under its step */
        uint32_t at = song.playing && pos / 16u == kid.page ? pos % 16u : 16u;
        if (ui.force || at != kid.c_body[11]) {
            kid.c_body[11] = at;
            cv_begin(240, 4, C_BLACK);
            if (at < 16u)
                cv_rect(KID_CX(at), 0, 12, 4, C_WHITE);
            cv_blit(0, 177);
        }
    }
}

/* -------------------------------------------------------------- input --- */
UI_SMALL static void kid_clear(uint32_t i)          /* track i empty (EDIT brings it back) */
{
    track_t *t = &trk[i % NTRK];
    undo_mark(t, (undo_sess += 4u) | 3u);
    fm1_irq_off();
    track_defaults_steps(t);
    t->nheld = 0;                                       /* (and a chord the arpeggiator holds) */
    t->arp_phys = 0;
    fm1_irq_on();
    sync_reload = 1;
}
UI_SMALL static void kid_sound(int32_t bank, int32_t s)   /* ALGORITHM / PRESETS: the family, the sound */
{
    uint32_t sel = song.sel % NTRK;
    if (sel == TRK_DRUM) {                              /* the drum track: the kits (the factory ones) */
        TDRUM->p[P_E0] = (int16_t)clamp(TDRUM->p[P_E0] + s + 5 * bank, 0, (int32_t)DRUM_USR - 1);
        sync_reload = 1;
    } else {
        int32_t n = (int32_t)sizeof KID_SND, p = kid.snd[sel];
        p = ((p + 8 * bank + s) % n + n) % n;
        kid.snd[sel] = (uint8_t)p;
        preset_go_to(TSEL, KID_SND[p]);
        if (bank)
            ui_message(KID_BANK[(uint32_t)p / 8u]);     /* the family, said as ALGORITHM turns */
    }
    ui.force = 1;
}
/* SONGS, REC held: a song with something in it is emptied and its save stays (0). Held again, over the empty song,
 * the save of the song lit goes (1..4): two holds, so that a new song after a save does not cost the save */
UI_SMALL static uint32_t kid_wipe_of(void)
{
    return live_sec >= 0 && project_used((uint32_t)live_sec) && project_empty() ? (uint32_t)live_sec + 1u : 0u;
}
UI_SMALL static void kid_tap(uint32_t b)            /* a button of two uses let go early: its tap */
{
    if (b == B_GLO) {
        kid_magic(0);
    } else if (b == B_REC) {
        if (kid.scr == KS_MAIN)                         /* (STEPS: the keys are steps, nothing to record) */
            rec_toggle();
    } else if (b == B_ARP) {                            /* JAM, and back */
        kid_go(kid.scr == KS_JAM ? KS_MAIN : KS_JAM);
    } else if (b == B_SAVE) {
        kid_go(KS_SONGS);
    } else if (b <= B_LFO) {                            /* SONGS: play the song */
        if (!project_used(b)) {
            ui_message("EMPTY: HOLD TO SAVE");
        } else {
            char m[8] = "SONG 1";
            m[5] = (char)('1' + b);
            song.rec = 0;
            rec_wait = 0;
            if (song.playing)
                live_req = (int8_t)b;                   /* on the next bar, in time */
            else
                section_load(b);
            ui_message(m);
        }
    }
}
UI_SMALL static void kid_held(uint32_t b)           /* held to the end */
{
    uint32_t i;
    if (b == B_GLO) {
        kid_magic(1);
    } else if (b == B_ARP) {                            /* RIPPLE: the keys held played one after the other */
        if (song.sel % NTRK == TRK_DRUM) {
            ui_message("PICK TRACK 1 2 OR 3");
        } else {
            track_t *t = TSEL;
            t->p[P_AMODE] = (int16_t)!t->p[P_AMODE];   /* UP */
            t->p[P_ARATE] = 1;                          /* 1/8 */
            t->p[P_AOCT] = 2;
            ui_message(t->p[P_AMODE] ? "RIPPLE ON: HOLD KEYS" : "RIPPLE OFF");
        }
    } else if (b == B_SAVE) {                           /* KEEP: what was just played, kept (seq.c kc_block) */
        if (!kc_n) {
            ui_message("PLAY SOMETHING FIRST");
        } else {
            rec_wait = 0;
            kid_keep = (uint8_t)kid_len();
            sync_reload = 1;
            ui_message("KEPT IT!");
        }
    } else if (b == B_REC) {
        song.rec = 0;
        rec_wait = 0;
        if (kid.scr == KS_SONGS) {                      /* an empty song; over one, the save of the song lit */
            transport_req = 2;
            kid.wipe = (uint8_t)kid_wipe_of();          /* (when stopped: kid_input) */
            if (!kid.wipe) {
                for (i = 0; i < NTRK; i++)
                    kid_clear(i);
                ui_message("NEW SONG");
            }
        } else {
            kid_clear(song.sel);
            ui_message("CLEARED");
        }
    } else if (b <= B_LFO) {                            /* SONGS: save. The music plays on: the song is in RAM at once
                                                         * and in the flash when the music next stops (a write stops
                                                         * the audio: project.c sections_flush) */
        char m[8] = "SAVED 1";
        m[6] = (char)('1' + b);
        section_store(b);
        ui_message(m);
    }
    ui.force = 1;
}
UI_SMALL static const char *kid_menu_name(uint32_t i)
{
    static const char *const N[11] = {"MODE", "MAX VOLUME", "NOTES", "KEY", "LOOP", "MAGIC", "AUTO STOP", "CLICK", "SWING",
                                      "DUST", "UPDATE MODE"};
    static char pad[] = "JAM PAD 1";
    if (i < 10u || i >= KID_NCFG)
        return N[i < 10u ? i : 10u];
    pad[8] = (char)('1' + i - 10u);
    return pad;
}
UI_SMALL static const char *kid_menu_val(uint32_t i)
{
    static const char *const V[] = {"KID", "FULL SLOOP", "70%", "50%", "35%", "100%", "EASY", "EASY MINOR", "MAJOR",
                                    "MINOR", "ALL", "2 BARS", "4 BARS", "1 BAR", "ON", "OFF", "5 MIN", "15 MIN", "OFF",
                                    "OFF", "ON", "OFF", "LIGHT", "MEDIUM", "HEAVY"};
    static const uint8_t AT[10] = {0, 2, 6, 0, 11, 14, 16, 19, 21, 21};
    uint32_t v;
    if (i >= KID_NCFG)
        return "PRESS REC";
    if (i >= 10u)
        return KID_FX_NAME[KID_JAM_FX[i - 10u]];
    v = ((const uint8_t *)&kid_cfg)[i];
    return i == 3u ? N_NOTE[v % 12u] : V[AT[i] + v];
}
UI_SMALL static void kid_menu_input(uint32_t pressed)
{
    int32_t s = panel_enc(EN_SELECT), v = panel_enc(EN_K1);
    uint32_t k;
    for (k = EN_ALGO; k < NE; k++)
        if (k != EN_K1)
            panel_enc(k);                               /* (the other knobs: nothing, and nothing afterwards) */
    if (pressed & KID_BIT(B_OCTDN))
        s--;
    if (pressed & KID_BIT(B_OCTUP))
        s++;
    if (pressed & KID_BIT(B_REC))
        v++;
    if (s) {
        kid.msel = (uint8_t)clamp((int32_t)kid.msel + (s > 0 ? 1 : -1), 0, (int32_t)KID_NCFG);
        ui.force = 1;
    }
    if (v && kid.msel < KID_NCFG) {
        uint8_t *c = &((uint8_t *)&kid_cfg)[kid.msel];
        int32_t n = KID_CFG_N[kid.msel];
        *c = (uint8_t)(((int32_t)*c + (v > 0 ? 1 : -1) + n) % n);
        kid_cfg_fix();
        fav_dirty = 1;                                  /* kept with the settings, once nothing plays (project.c) */
        settings_later = 1;
        ui.force = 1;
    } else if (kid.msel == KID_NCFG && (pressed & KID_BIT(B_REC))) {
        kid_uboot = 1;                                  /* main.c: the update mode, as OCT- + OCT+ held in SLOOP */
    }
    if (pressed & KID_BIT(B_HOME)) {                    /* done: to the mode it says */
        if (kid_cfg.full)
            kid_leave();
        else
            kid_enter(1);
    }
}
/* the grown-up menu, from the kid mode or from SLOOP (the three buttons, or its MENU's KIDFM section: ui_menu.c) */
UI_SMALL static void kid_grown(void)
{
    if (!kid_on) {                                      /* from SLOOP: the panel is the menu's, nothing of the song
                                                         * changes (the kid mode's scale lock comes with MODE KID) */
        if (ui.menu)
            menu_close();                               /* (its settings saved, as OCT- there) */
        kid_on = 1;
        ui.menu = 0;
        layers_init();
    }
    kid.msel = 0;
    kid_go(KS_MENU);
}
/* OCT- + OCT+ + HOME held: the grown-up menu, a countdown first. In SLOOP too (ui_input.c): 1 while the three are
 * down, and then they are nobody else's (no menu of HOME's, no page of the OCTs') */
UI_SMALL static int kid_combo(void)
{
    static uint32_t t0;
    static uint8_t shown;
    static int8_t oct;
    uint32_t all = KID_BIT(B_OCTDN) | KID_BIT(B_OCTUP) | KID_BIT(B_HOME), el;
    if (!(fm1_in.buttons & (KID_BIT(B_OCTDN) | KID_BIT(B_OCTUP))))
        oct = song.octave;                              /* (the two OCTs on the way in move it: put back below) */
    if ((fm1_in.buttons & all) != all || (kid_on && kid.scr == KS_MENU)) {
        t0 = fm1_ms;
        shown = 0;
        return 0;
    }
    el = fm1_ms - t0;
    if (el >= KID_COMBO_MS) {
        song.octave = oct;
        kid_grown();
    } else if (el > 500u) {
        uint32_t left = (KID_COMBO_MS - el + 999u) / 1000u;
        if (left != shown) {
            char d[2] = {(char)('0' + left), 0};
            ui_say("GROWN-UPS IN ", d);
            shown = (uint8_t)left;
        }
    }
    return 1;
}
UI_SMALL static void kid_input(void)
{
    uint32_t pressed = kid_pressed, id, b, k, sel;
    int32_t s;
    while (lk_r != lk_w) {                              /* STEPS: the keys (seq.c: in order, none lost) */
        uint32_t e = lk_q[lk_r % LKQ];
        lk_r++;
        if (kid.scr == KS_STEPS && (e & 0x80u))
            kid_step_key(e & 0x7Fu);
    }
    if (kid.wipe && !transport_req) {                   /* SONGS, REC held over an empty song: stopped by now (an
                                                         * erase stops the audio: project.c project_erase) */
        uint32_t w = kid.wipe - 1u;
        kid.wipe = 0;
        if (!song.playing) {                            /* (PLAY in between: nothing goes) */
            char m[] = "SONG 1 CLEARED";
            m[5] = (char)('1' + w);
            project_erase(w);
            if (!project_used(w))                       /* (else its own message: the flash refused) */
                ui_message(m);
            ui.force = 1;
        }
    }
    if (song.playing && kid_cfg.stop != 2u && fm1_ms - ui_input_ms > (kid_cfg.stop ? 900000u : 300000u))
        transport_req = 2;                              /* left playing: stopped, so that the song is kept (the
                                                         * autosave waits for silence: project.c) */
    if (kid.scr == KS_MENU) {
        kid_menu_input(pressed);
        return;
    }
    kid_lock();
    sel = song.sel % NTRK;
    if (sel < NPART && (BANK[KID_SND[kid.snd[sel]]].e != trk[sel].eng_req || bank_pi[KID_SND[kid.snd[sel]]] != trk[sel].preset))
        kid_snd_find(sel);                              /* (a song loaded: its sounds) */
    if (kid.held != NB) {                               /* a button of two uses: its tap, or its hold */
        if (!(fm1_in.buttons & KID_BIT(kid.held))) {
            if (!kid.hold_done)
                kid_tap(kid.held);
            kid.held = NB;
            kid.c_foot = 0;
        } else if (!kid.hold_done && fm1_ms - kid.hold_t0 >= KID_HOLD_MS) {
            kid.hold_done = 1;
            kid_held(kid.held);
        }
    }
    for (id = 0; id < 14u; id++) {
        if (!((pressed >> id) & 1u))
            continue;
        b = panel_btn_of(id);
        switch (b) {
        case B_FX:
        case B_SCL:
        case B_ENV:
        case B_LFO:
            if (kid.scr == KS_SONGS)
                goto hold;
            if (b == sel || kid.scr == KS_JAM) {        /* the one picked (JAM: any, at once): off / on */
                trk[b].p[P_MUTE] = (int16_t)!trk[b].p[P_MUTE];
                ui_say(KID_ROLE[b], trk[b].p[P_MUTE] ? " OFF" : " ON");
            } else {
                track_select(b);
                kid.page = 0;
                kid.sess = (undo_sess += 4u) | 3u;
            }
            ui.force = 1;
            break;
        case B_GLO:
        case B_REC:
            if (kid.scr == KS_JAM || ft_owns_press())   /* (JAM changes nothing of the song; a free take: this REC
                                                         * closed it, seq.c, and is no tap or hold of ours) */
                break;
            /* fall through */
        case B_ARP:                                     /* tap: JAM; held: RIPPLE */
        hold:
            if (kid.held == NB) {
                kid.held = (uint8_t)b;
                kid.hold_done = 0;
                kid.hold_t0 = fm1_ms;
            }
            break;
        case B_PLAY:
            if (!ft_owns_press())
                transport_req = song.playing ? 2 : 1;
            break;
        case B_EDIT:
            ui_message(undo_swap(0) ? "OOPS: UNDONE" : undo_swap(1) ? "BACK AGAIN" : "NOTHING TO UNDO");
            break;
        case B_HOME:
            if (kid.scr == KS_MAIN)
                panic_req = (1u << NTRK) - 1u;          /* every note off */
            else
                kid_go(KS_MAIN);
            break;
        case B_SAVE:                                    /* tap: SONGS; held: KEEP */
            if (kid.scr == KS_MAIN)
                goto hold;
            kid_go(kid.scr == KS_SONGS ? KS_MAIN : KS_SONGS);
            break;
        case B_SEQ:
            kid_go(kid.scr == KS_STEPS ? KS_MAIN : KS_STEPS);
            break;
        case B_OCTDN:
        case B_OCTUP:
            if (kid.scr == KS_STEPS) {                  /* the bar shown */
                kid.page = (uint8_t)clamp((int32_t)kid.page + (b == B_OCTUP ? 1 : -1), 0, (int32_t)(trk_len(TSEL) - 1u) / 16);
                ui.force = 1;
            } else if ((fm1_in.buttons & (KID_BIT(B_OCTDN) | KID_BIT(B_OCTUP))) == (KID_BIT(B_OCTDN) | KID_BIT(B_OCTUP))) {
                song.octave = 0;
            } else {
                song.octave = (int8_t)clamp(song.octave + (b == B_OCTUP ? 1 : -1), -1, 1);
            }
            break;
        default:
            break;
        }
    }
    if (kid.scr == KS_JAM) {                            /* KNOB 1: WHOOSH, the whole band through the DJ filter; the
                                                         * sound's knobs wait (read here: nothing afterwards) */
        if ((s = panel_enc(EN_K1)) != 0)
            song.g[G_FILT] = (int16_t)clamp(song.g[G_FILT] + accel(EN_K1, s, 127), -64, 63);
        for (k = EN_ALGO; k < NE; k++)
            panel_enc(k);
    }
    if ((s = panel_enc(EN_SELECT)) != 0) {              /* the tempo */
        song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + accel(EN_SELECT, s, 200), 60, 180);
        ui.bpm_t = 40;
    }
    s = panel_enc(EN_ALGO);
    k = (uint32_t)panel_enc(EN_PRESET);
    if (s || k)
        kid_sound(s > 0 ? 1 : s < 0 ? -1 : 0, (int32_t)k > 0 ? 1 : (int32_t)k < 0 ? -1 : 0);
    for (k = 0; k < 4u; k++) {                          /* KNOB 1..4: volume, tone, echo, space */
        static const uint8_t TP_ID[4] = {P_LEVEL, P_TFLT, P_DLY, P_REV}, DR_ID[4] = {G_DRLVL, 0, G_DRDLY, G_DRREV};
        int16_t *v = sel == TRK_DRUM && k != 1u ? &song.g[DR_ID[k]] : &TSEL->p[TP_ID[k]];
        if ((s = panel_enc(EN_K1 + k)) == 0)
            continue;
        *v = (int16_t)clamp(*v + accel(EN_K1 + k, s, 127), k == 1u ? -64 : 0, k == 1u ? 63 : 127);
        ui.hot_col = (uint8_t)k;
        ui.hot_t = 40;
    }
}

/* --------------------------------------------------------------- LEDs --- */
UI_SMALL static void kid_leds(void)
{
    uint8_t nl[FM1_NCOL] = {0}, dl[FM1_NCOL] = {0}, bl[FM1_NCOL] = {0};
    uint32_t k, c, keys, dim = 0, back, sel = song.sel % NTRK, blink = (fm1_ms / 125u) & 1u, jam = kid.scr == KS_JAM;
    track_t *t = TSEL;
    for (k = 0; k < NTRK; k++) {
        uint32_t on = kid.scr == KS_SONGS ? (int8_t)k == live_sec
                      : jam ? !trk[k].p[P_MUTE] : k == sel && (!trk[k].p[P_MUTE] || (fm1_ms / 300u) & 1u);
        uint32_t some = kid.scr == KS_SONGS ? (uint32_t)project_used(k) : !trk[k].p[P_MUTE];
        led_put(nl, panel.btn[B_FX + k], (int)on);
        led_put(dl, panel.btn[B_FX + k], (int)(some && !on));
    }
    led_put(nl, panel.btn[B_PLAY], play_led());
    led_put(nl, panel.btn[B_REC], song.rec != 0u || ft_on || (rec_wait && blink) || (kid.held == B_REC && ((fm1_ms / 60u) & 1u)));
    led_put(nl, panel.btn[B_SEQ], kid.scr == KS_STEPS);
    led_put(nl, panel.btn[B_SAVE], kid.scr == KS_SONGS || (kid.held == B_SAVE && ((fm1_ms / 60u) & 1u)));
    led_put(dl, panel.btn[B_SAVE], kid.scr == KS_MAIN && kc_n != 0u);   /* (something to keep) */
    led_put(nl, panel.btn[B_ARP], jam || (sel != TRK_DRUM && t->p[P_AMODE] != 0));
    led_put(nl, panel.btn[B_GLO], kid.held == B_GLO && ((fm1_ms / 60u) & 1u));
    led_put(dl, panel.btn[B_GLO], !kid_cfg.magic_off);
    led_put(dl, panel.btn[B_EDIT], undo.valid);
    led_put(dl, panel.btn[B_HOME], kid.scr != KS_MAIN);
    led_put(nl, panel.btn[B_OCTDN], kid.scr == KS_STEPS ? kid.page > 0u : song.octave < 0);
    led_put(nl, panel.btn[B_OCTUP], kid.scr == KS_STEPS ? (kid.page + 1u) * 16u < trk_len(t) : song.octave > 0);
    if (kid.scr == KS_STEPS) {                          /* the white keys: the row's steps; the black keys: the rows */
        uint32_t row = kid.row[sel], len = trk_len(t);
        uint8_t rn[11];
        kid_rows_notes(t, rn);
        keys = 0;
        for (k = 0; k < 16u; k++) {
            uint32_t idx = kid.page * 16u + k, on, any = 0, r;
            if (idx >= len)
                continue;
            on = kid_cell(t, idx, row, rn) == 1u;
            for (r = 0; r < 11u && !any; r++)
                any = kid_cell(t, idx, r, rn) != 0u;
            if (song.playing && idx == t->seq_idx % len)
                on = !on || blink;
            if (on)
                keys |= 1u << key_of_white(k);
            else if (any)
                dim |= 1u << key_of_white(k);
        }
        for (k = 0; k < 11u; k++)
            if (k == row)
                keys |= 1u << KID_BLACK[k];
            else
                dim |= 1u << KID_BLACK[k];
    } else if (jam) {                                   /* the eight pads: every other one glows, the one held is lit */
        keys = 0;
        for (k = 0; k < 27u; k++) {
            uint32_t z = KID_JAM_PAD(k);
            if (punch.req == (int8_t)KID_JAM_FX[z])
                keys |= 1u << k;
            else if (!(z & 1u))
                dim |= 1u << k;
        }
    } else {
        keys = keys_sounding(t) | fm1_in.notes;         /* what sounds, the loop's notes too */
    }
    back = lights_keys_mask() & ~keys & ~dim;
    for (k = 0; k < 27u; k++) {
        led_put(nl, 14u + k, (int)((keys >> k) & 1u));
        led_put(dl, 14u + k, (int)((dim >> k) & 1u));
        led_put(bl, 14u + k, (int)((back >> k) & 1u));
    }
    if (lights_lvl)
        for (k = 0; k < NB; k++)
            led_put(bl, panel.btn[k], 1);
    for (c = 0; c < FM1_NCOL; c++) {
        fm1_led[c] = nl[c];
        fm1_led_dim[c] = (uint8_t)(dl[c] & ~nl[c]);
        fm1_led_bg[c] = (uint8_t)(bl[c] & ~nl[c] & ~dl[c]);
    }
    fm1_led_bg_ns = LIGHTS_NS[lights_lvl % LIGHTS_N];
}

/* ------------------------------------------------------------ screens --- */
UI_SMALL static void kid_msg_bar(void)              /* a message: a white bar across the footer's canvas */
{
    cv_rect(0, 10, 240, 32, C_WHITE);
    cv_text((240 - text_w(&FONT_S, ui.msg)) / 2, 18, &FONT_S, ui.msg, C_BLACK);
}
/* the footer of STEPS and SONGS: a word large with a note at its right, a line under them (or the message) */
UI_SMALL static void kid_text_foot(const char *big, uint16_t col, const char *right, const char *small)
{
    uint32_t sig = studio_hash(studio_hash(studio_hash(studio_hash(col, big), right), small), ui.msg_t ? ui.msg : "") & 0x7FFFFFFFu;
    if (!ui.force && sig == kid.c_foot)
        return;
    kid.c_foot = sig;
    cv_begin(240, 56, C_BLACK);
    if (ui.msg_t) {
        kid_msg_bar();
    } else {
        cv_text(4, 0, &FONT_L, big, col);
        cv_text(236 - text_w(&FONT_S, right), 8, &FONT_S, right, TE_G4);
        cv_text(4, 38, &FONT_S, small, TE_G3);
    }
    cv_blit(0, 184);
}
UI_SMALL static void kid_tracks_draw(void)          /* the four tracks: number, sound, the bar that plays */
{
    uint32_t i, j;
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        char b[16], n[2] = {(char)('1' + i), 0};
        uint32_t selected = song.sel == i, len = trk_len(t) > NSTEP ? NSTEP : trk_len(t), pos = t->seq_idx % len;
        uint32_t off = t->p[P_MUTE] != 0, rec = (song.rec >> i) & 1u, bank = song.playing ? pos / 16u : 0u, h;
        uint16_t col = off ? TE_G3 : TE_COL[i], dim = off ? TE_G1 : TE_DIM[i];
        if (i == TRK_DRUM) {
            str_cpy(b, DRUM_KIT_NAMES[drum_kit()], 10);
            str_cpy(b + str_len(b), " KIT", 5);
        } else
            trk_short_name(i, b);
        h = studio_hash(selected + off * 997u + rec * 1999u + len * 37u + song.playing * 7u + pos * 71u, b);
        for (j = 0; j < 16u; j++)
            h = h * 31u + (uint32_t)(bank * 16u + j < len && trk_step_on(t, bank * 16u + j));
        if (!ui.force && h == kid.c_row[i])
            continue;
        kid.c_row[i] = h;
        cv_begin(240, 36, C_BLACK);
        if (selected)
            cv_rect(0, 0, 36, 36, C_WHITE);
        cv_rect(2, 2, 32, 32, selected ? col : dim);
        cv_text(10, 2, &FONT_L, n, selected ? C_BLACK : col);
        cv_text(42, 1, &FONT_S, b, selected ? C_WHITE : TE_G4);
        if (rec) {
            cv_rect(200, 2, 36, 15, TE_RED);
            cv_text(206, 1, &FONT_S, "REC", C_WHITE);
        } else if (off) {
            cv_text(212, 1, &FONT_S, "OFF", TE_G3);
        }
        for (j = 0; j < 16u; j++) {
            uint32_t p = bank * 16u + j;
            int32_t x = 42 + (int32_t)j * 12 + (int32_t)(j >> 2) * 2;
            if (p >= len)
                continue;
            cv_rect(x, 21, 10, 10, trk_step_on(t, p) ? (selected ? col : dim) : TE_G1);
            if (song.playing && p == pos)
                cv_rect(x, 32, 10, 3, C_WHITE);
        }
        cv_blit(0, 40u + i * 36u);
    }
}
UI_SMALL static void kid_songs_draw(void)
{
    uint32_t i, sig = (uint32_t)(live_sec + 1) * 16u + 0x100u;   /* (never 0; bits 0..3: the songs saved) */
    for (i = 0; i < 4u; i++)
        sig |= (uint32_t)(project_used(i) != 0) << i;
    if (!ui.force && sig == kid.c_body[0])
        return;
    kid.c_body[0] = sig;
    cv_begin(240, 100, C_BLACK);
    for (i = 0; i < 4u; i++) {
        char n[2] = {(char)('1' + i), 0};
        int32_t x = 6 + (int32_t)i * 58;
        uint32_t used = (sig >> i) & 1u;
        if (live_sec == (int8_t)i)
            cv_rect(x - 3, 3, 60, 94, C_WHITE);         /* the song that plays */
        cv_rect(x, 6, 54, 88, used ? TE_COL[i] : TE_G1);
        cv_text(x + 19, 18, &FONT_L, n, used ? C_BLACK : TE_G3);
        te_text_c(x + 27, 64, used ? "SONG" : "EMPTY", used ? C_BLACK : TE_G3);
    }
    cv_blit(0, 44);
}
/* JAM: the eight pads as the keys have them, left to right and the second row after the first; the four players */
UI_SMALL static uint32_t kid_jam_on(void)           /* the pad held, 8: none */
{
    uint32_t i;
    for (i = 0; i < 8u && punch.req != (int8_t)KID_JAM_FX[i]; i++) {
    }
    return i;
}
UI_SMALL static void kid_jam_draw(void)
{
    uint32_t i, on = kid_jam_on(), sig = on + 16u;
    for (i = 0; i < NTRK; i++)
        sig = sig * 2u + (trk[i].p[P_MUTE] != 0);
    if (!ui.force && sig == kid.c_body[0])
        return;
    kid.c_body[0] = sig;
    cv_begin(240, 124, C_BLACK);
    for (i = 0; i < 8u; i++) {
        int32_t x = 2 + (int32_t)(i & 3u) * 60, y = 2 + (int32_t)(i >> 2) * 48;
        cv_rect(x, y, 56, 44, i == on ? C_WHITE : TE_G1);
        te_text_c(x + 28, y + 14, KID_FX_NAME[KID_JAM_FX[i]], i == on ? C_BLACK : TE_G4);
    }
    for (i = 0; i < NTRK; i++) {                        /* FX SEL ENV LFO: each player on / off */
        char n[2] = {(char)('1' + i), 0};
        int32_t x = 2 + (int32_t)i * 60;
        uint32_t off = trk[i].p[P_MUTE] != 0;
        cv_rect(x, 102, 56, 20, off ? TE_G1 : TE_COL[i]);
        te_text_c(x + 28, 104, n, off ? TE_G3 : C_BLACK);
    }
    cv_blit(0, 44);
}
UI_SMALL static void kid_menu_draw(void)
{
    uint32_t i, sig = kid.msel * 31u + 7u, top = kid.msel > 8u ? kid.msel - 8u : 0u;
    for (i = 0; i < KID_NCFG; i++)
        sig = sig * 13u + ((const uint8_t *)&kid_cfg)[i];
    if (!ui.force && sig == kid.c_body[0])
        return;
    kid.c_body[0] = sig;
    cv_begin(240, 22, C_BLACK);
    cv_text(4, 2, &FONT_S, "GROWN-UPS", C_WHITE);
    cv_text(236 - text_w(&FONT_S, FELUCCA_VERSION), 2, &FONT_S, FELUCCA_VERSION, TE_G3);
    cv_rect(0, 21, 240, 1, TE_G2);
    cv_blit(0, 0);
    for (i = top; i < top + 9u; i++) {                  /* nine lines of the eighteen, the one picked in sight */
        const char *v = kid_menu_val(i);
        uint32_t on = i == kid.msel;
        cv_begin(240, 18, on ? TE_G2 : C_BLACK);
        cv_text(6, 1, &FONT_S, kid_menu_name(i), on ? C_WHITE : TE_G4);
        cv_text(234 - text_w(&FONT_S, v), 1, &FONT_S, v, on ? TE_COL[2] : TE_G3);
        cv_blit(0, 24u + (i - top) * 18u);
    }
    cv_begin(240, 52, C_BLACK);
    cv_text(4, 2, &FONT_S, "SELECT: LINE   KNOB 1: SET", TE_G3);
    cv_text(4, 18, &FONT_S, "HOME: DONE", TE_G3);
    cv_text(4, 35, &FONT_S, "SLOOP 2.8.5 + FELUCCA  GPL-3", TE_G2);
    cv_blit(0, 188);
}
UI_SMALL static void kid_draw(void)
{
    static const char *const HOLD[3] = {"MAGIC SONG", "CLEAR", "SAVE"};
    uint32_t sel = song.sel % NTRK, el = fm1_ms - kid.hold_t0;
    track_t *t = TSEL;
    if (kid.scr == KS_MENU) {
        kid_menu_draw();
        return;
    }
    if ((rec_wait || ft_on) && !ui.msg_t)               /* armed: the first note starts the loop, or the free take */
        ui_message(ft_on ? "REC AGAIN TO LOOP IT" : "PLAY SOME NOTES!");
    te_header(kid.scr == KS_STEPS ? "STEPS" : kid.scr == KS_SONGS ? "SONGS" : kid.scr == KS_JAM ? "JAM" : KID_ROLE[sel],
              kid.scr == KS_SONGS || kid.scr == KS_JAM ? C_WHITE : TE_COL[sel], &kid.c_head, -1);
    if (kid.scr == KS_STEPS)
        kid_steps_draw();
    else if (kid.scr == KS_SONGS)
        kid_songs_draw();
    else if (kid.scr == KS_JAM)
        kid_jam_draw();
    else
        kid_tracks_draw();
    if (kid.held != NB && !kid.hold_done && el > 250u) {   /* a hold: its bar fills, let go before the end: its tap */
        uint32_t w = el * 232u / KID_HOLD_MS, sig = 0x80000000u | (w / 4u);
        if (ui.force || sig != kid.c_foot) {
            kid.c_foot = sig;
            kid.c_dial = ~0u;
            cv_begin(240, 56, C_BLACK);
            te_text_c(120, 2, kid.held == B_GLO ? HOLD[0] : kid.held == B_ARP ? "RIPPLE" : kid.held == B_SAVE ? "KEEP IT" :
                      kid.held == B_REC ? (kid.scr != KS_SONGS ? HOLD[1] : kid_wipe_of() ? "CLEAR SAVED SONG" : "NEW SONG") : HOLD[2],
                      C_WHITE);
            cv_rect(4, 24, 232, 22, TE_G1);
            cv_rect(4, 24, (int32_t)(w > 232u ? 232u : w), 22, kid.held == B_GLO || kid.held == B_ARP || kid.held == B_SAVE ? TE_COL[2] : TE_RED);
            cv_blit(0, 184);
        }
        return;
    }
    if (kid.c_foot & 0x80000000u) {                     /* the bar is over: the footer again */
        kid.c_foot = 0;
        kid.c_dial = ~0u;
    }
    if (kid.scr == KS_STEPS) {
        char big[12], bar[12];
        uint32_t row = kid.row[sel];
        if (is_drum(t)) {
            str_cpy(big, LANE_NAME[KID_LANE[row]], sizeof big);
        } else {
            uint32_t n = kid_row_note(t, row);
            str_cpy(big, N_NOTE[n % 12u], sizeof big);
            fmt_int(big + str_len(big), (int32_t)(n / 12u) - 1);
        }
        str_cpy(bar, "BAR ", sizeof bar);
        fmt_int(bar + 4, (int32_t)kid.page + 1);
        str_cpy(bar + str_len(bar), "/", 2);
        fmt_int(bar + str_len(bar), (int32_t)(trk_len(t) + 15u) / 16);
        kid_text_foot(big, TE_COL[sel], bar, "BLACK KEY: ROW  WHITE: STEP");
    } else if (kid.scr == KS_SONGS) {
        kid_text_foot("SONGS", C_WHITE, kid_wipe_of() ? "HOLD REC: CLEAR" : "HOLD REC: NEW", "PRESS: PLAY IT   HOLD: SAVE");
    } else if (kid.scr == KS_JAM) {
        uint32_t on = kid_jam_on();
        int32_t f = song.g[G_FILT];
        kid_text_foot(on < 8u ? KID_FX_NAME[KID_JAM_FX[on]] : "JAM", C_WHITE, f < 0 ? "WHOOSH LOW" : f > 0 ? "WHOOSH HIGH" : "KNOB 1: WHOOSH",
                      "HOLD A KEY    1-4: ON / OFF");
    } else {                                            /* KNOB 1..4 */
        static const char *const lab[4] = {"LOUD", "TONE", "ECHO", "SPACE"};
        static char v[4][6];
        const char *val[4] = {v[0], v[1], v[2], v[3]};
        int32_t ratio[4], k;
        int32_t x[4] = {sel == TRK_DRUM ? song.g[G_DRLVL] : t->p[P_LEVEL], t->p[P_TFLT] + 64,
                        sel == TRK_DRUM ? song.g[G_DRDLY] : t->p[P_DLY], sel == TRK_DRUM ? song.g[G_DRREV] : t->p[P_REV]};
        for (k = 0; k < 4; k++) {
            ratio[k] = x[k] * 1000 / 127;
            fmt_int(v[k], k == 1 ? x[k] - 64 : x[k] * 100 / 127);
        }
        te_dials(184, lab, val, ratio, sel, &kid.c_dial);
    }
}
#endif /* FELUCCA_KID */
