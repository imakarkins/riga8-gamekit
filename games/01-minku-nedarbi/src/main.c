/* MINKU NEDARBI (Kitty Mischief): two cats, one room, ninety seconds, nothing left on the shelves.
 * main.c: start-up, the state machine, the round's clock and score, sound.
 */
#include "game.h"
#include "music.h"
#include "rooms_api.h"

u8 state, demo, players, room, lang, day;
u8 secs_left;
u16 score[2];
u8 score_dirty[2], st_broken[2], st_mice[2], st_fights[2], new_best;
u16 k_vmax, k_acc, k_jump, k_grav, k_fall, k_mouse;
u8 t_atk, t_hit, t_stun, t_inv, t_short, t_wob;
geo_t geo;
u8 rt_hop[NP * NP], rt_take[NP * NP], rt_land[NP * NP], rt_drop[NP * NP];
static u8 tick, time_dirty, song_now, guide_seen, demo_room;
static u16 wait;

#define BEST_SUM() (save_sum(best, sizeof(best)) + 2)  /* +2: scoring version, so records of the old scoring are dropped */
#pragma bss-name (push, "SAVE")
u16 best[5];
static u16 best_sum;
#pragma bss-name (pop)

extern const u8 obj_pal[];
static const u8 * const sounds[] = {
    sfx_jump, sfx_paw, sfx_hit, sfx_knock, sfx_crash, sfx_hurt, sfx_stomp, sfx_bite, sfx_web, sfx_tick, sfx_pop, sfx_blub
};
void __fastcall__ sfx(u8 id) { if (!demo) sfx_play(sounds[id]); }

static void __fastcall__ song(u8 n)
{
    if (song_now == n) return;
    song_now = n;
    if (n == 0) music_play_banked(MUSIC_BANK, song_title);
    else if (n == 1) music_play_banked(MUSIC_BANK, song_play);
    else music_play_banked(MUSIC_BANK, song_win);
}

/* ---- screens ---- */
extern const u8 room_pals[];
static const u8 *room_pal;
void screen_clear(void)
{
    ppu_off();
    vram_read_flush();
    irq_clear();
    vram_adr(0x2000);
    vram_fill(0, 0x400);
    oam_clear();
    chr_page(0);
    pal_all(room_pals);
}

void __fastcall__ load_scene(u8 n)
{
    chr_page(n);
    scene_upload(n);
}

/* ---- score ---- */
static void __fastcall__ popup(u8 who, u8 pts, u8 sign)
{
    static u8 h, *t;
    t = pop_txt[who];
    t[0] = sign;
    h = 0;
    while (pts >= 100) { pts -= 100; ++h; }
    t[3] = 0;
    if (h) { t[1] = '0' + h; ++t; t[2] = '0'; }     /* at most 210: three digits */
    h = 0;
    while (pts >= 10) { pts -= 10; ++h; }
    t[1] = '0' + h;
    t[2] = '0';
    pop_t[who] = fps;
    h = cat_px[who];
    pop_x[who] = h < 28 ? 8 : h > 224 ? 208 : h - 16;
    pop_y[who] = cat_fy[who] - 28;
    score_dirty[who] = 1;
}

void __fastcall__ add_score(u8 who, u8 pts)
{
    score[who] += pts;
    popup(who, pts, '+');
}

void __fastcall__ sub_score(u8 who, u8 pts)
{
    if (score[who] < pts) score[who] = 0;
    else score[who] -= pts;
    popup(who, pts, '-');
}

extern const u8 hud_dig[];
static const u16 tens[] = { 10000, 1000, 100, 10 };
static void __fastcall__ points(u8 who)     /* on the cat's plate, under its name */
{
    static u8 b[7], n, d;
    static u16 v;
    v = score[who];
    b[0] = b[6] = HUD_PLATE;
    for (n = 0; n < 4; ++n) {
        d = 0;
        while (v >= tens[n]) { v -= tens[n]; ++d; }
        b[n + 1] = hud_dig[d];
    }
    b[5] = hud_dig[(u8)v];
    buf_write(who ? NT_ADR(24, 2) : NT_ADR(1, 2), b, 7);
}

static void hud_update(void)
{
    static u8 b[4], s;
    if (score_dirty[0]) { score_dirty[0] = 0; points(0); }
    else if (score_dirty[1]) { score_dirty[1] = 0; points(1); }
    if (time_dirty) {
        time_dirty = 0;
        s = secs_left;
        b[0] = '0';
        if (s >= 60) { s -= 60; b[0] = '1'; }
        b[1] = ':';
        b[2] = '0';
        while (s >= 10) { s -= 10; ++b[2]; }
        b[3] = '0' + s;
        buf_write(NT_ADR(14, 2), b, 4);
    }
}

/* the falling object's palette follows the last object that was hit */
static u8 pal3;
static void obj_palette(void)
{
    static u8 i, p;
    for (i = 0; i < NOBJ; ++i) if (ob_state[i] >= OB_WOB) {
        p = obj_pal[ob_pals + ob_kind[i]];
        if (p != pal3) { pal3 = p; buf_write(0x3F1D, room_pal + 1 + (p << 2), 3); }
        return;
    }
}

/* ---- states ---- */
static void to_title(void)
{
    demo = 0;
    ui_title();
    song(0);
    state = ST_TITLE;
    wait = SECS(15);
}

static void to_menu(void)
{
    demo = 0;
    ui_menu();
    song(0);
    state = ST_MENU;
}

static void to_guide(void)
{
    guide_seen = 1;
    ui_guide();
    state = ST_GUIDE;
}

static void start_round(void)
{
    static u8 r;
    set_seed(frame | 1);
    r = demo ? demo_room : room;
    ob_tiles = r * 24;
    ob_pals = r * 6;
    room_geo(r);
    score[0] = score[1] = 0;
    st_broken[0] = st_broken[1] = st_mice[0] = st_mice[1] = st_fights[0] = st_fights[1] = 0;
    cats_reset();
    things_reset();
    ai_reset();
    screen_clear();
    load_scene(1 + (r << 1) + day);
    room_pal = room_pals + ((u16)r << 6) + (day ? 32 : 0);
    pal_all(room_pal);
    things_preload();
    ui_hud();
    pal3 = NONE;
    score_dirty[0] = score_dirty[1] = 1;
    time_dirty = 1;
    secs_left = demo ? 20 : ROUND_SECS;
    tick = 0;
    ppu_on();
    song(1);
    ui_notice(demo ? TX_DEMO : TX_READY);
    draw_all();
    state = ST_READY;
    wait = SECS(2);
}

static void finish(void)
{
    static u8 i;
    if (demo) { to_title(); return; }
    new_best = 0;
    if (players == 1 && score[0] > best[room]) {
        best[room] = score[0];
        best_sum = BEST_SUM();
        new_best = 1;
    }
    ui_over();
    song(2);
    state = ST_OVER;
    wait = SECS(1);
    for (i = 0; i < 2; ++i) cat_stun[i] = 0;
}

static void play_frame(void)
{
    if (demo && (pad_new[0] | pad_new[1])) { to_title(); return; }
    if (!demo && ((pad_new[0] | pad_new[1]) & BTN_START)) {
        state = ST_PAUSE;
        ui_notice(TX_PAUSE);
        ui_snd_open();
        snd_volume(5);
        return;
    }
    cat_pad[0] = pad[0];
    cat_pad[1] = pad[1];
    if (demo) { c = 0; ai_think(); }
    if (demo || players == 1) { c = 1; ai_think(); }
    cats_update();
    things_update();
    draw_all();
    things_upload();
    hud_update();
    obj_palette();
    if (++tick >= fps) {
        tick = 0;
        --secs_left;
        time_dirty = 1;
        if (secs_left == 0) {
            state = ST_TIMEUP;
            ui_notice(TX_END);
            music_stop();
            song_now = NONE;
            sfx(SFX_TICK);
            wait = SECS(2);
        } else if (secs_left <= 10) sfx(SFX_TICK);
    }
}

void main(void)
{
    static u8 m;
    riga8_boot();
    snd_init();
    if (fps == 60) {
        k_vmax = 384; k_acc = 64; k_jump = 1178; k_grav = 64; k_fall = 1024; k_mouse = 192;
        t_atk = 16; t_hit = 12; t_stun = 36; t_inv = 156; t_short = 6; t_wob = 14;
    } else {
        k_vmax = 461; k_acc = 92; k_jump = 1414; k_grav = 92; k_fall = 1229; k_mouse = 230;
        t_atk = 13; t_hit = 10; t_stun = 30; t_inv = 130; t_short = 5; t_wob = 12;
    }
    if (BEST_SUM() != best_sum) {
        for (m = 0; m < 5; ++m) best[m] = 0;
        best_sum = BEST_SUM();
    }
    lang = ui_lang(0);
    m = (console_flags >> 4) & 7;               /* the mode picked on the console's game page */
    players = m == 3 || (!m && (console_flags & CONSOLE_TWO_PADS)) ? 2 : 1;
    room = 0;
    song_now = NONE;
    to_title();
    for (;;) {
        pad_poll();
        if (state == ST_TITLE) {
            ui_title_frame();
            if (pad_new[0] | pad_new[1]) {
                ui_snd_open();
                if (guide_seen) to_menu(); else to_guide();     /* first time: how to play */
            } else {
                --wait;
                if (wait == 0) {               /* the demo shows every room, evening and day */
                    demo = 1;
                    day ^= 1;
                    if (day && ++demo_room >= ROOMS_BUILT) demo_room = 0;
                    start_round();
                }
            }
        } else if (state == ST_MENU) {
            m = ui_menu_frame();
            if (m == 1) start_round();
            else if (m == 2) to_title();
            else if (m == 3) to_guide();
        } else if (state == ST_GUIDE) {
            if (ui_guide_frame()) to_menu();
        } else if (state == ST_READY) {
            things_upload();
            hud_update();
            --wait;
            if (demo && (pad_new[0] | pad_new[1])) to_title();
            else if (wait == 0) {
                if (!demo) ui_notice(NONE);
                state = ST_PLAY;
            }
        } else if (state == ST_PLAY) {
            play_frame();
        } else if (state == ST_PAUSE) {
            m = pad_new[0] | pad_new[1];
            if (m & BTN_START) {
                ui_notice(NONE);
                snd_volume(15);
                state = ST_PLAY;
            } else if (m & BTN_SELECT) { ui_snd_back(); to_menu(); }
        } else if (state == ST_TIMEUP) {
            hud_update();
            --wait;
            if (wait == 0) finish();
        } else {
            ui_over_frame();
            if (wait) --wait;
            else if ((pad_new[0] | pad_new[1]) & (BTN_START | BTN_A)) { ui_snd_open(); to_menu(); }
        }
        if (idle_timeout() && state != ST_TITLE && !demo) to_title();
        frame_end();
    }
}
