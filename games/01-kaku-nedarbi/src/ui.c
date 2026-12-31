/* title, menu, HUD labels, results: all the text on screen */
#pragma code-name ("BANK2")
#pragma rodata-name ("BANK2")
#include "game.h"
#include "texts.h"

extern const u8 title_pal[];
static u8 i, cur, y;
static const char *s;

static const char *tx(u8 id) { return lang ? tx_en[id] : tx_lv[id]; }

static void __fastcall__ centre(u8 row, u8 id)
{
    s = tx(id);
    i = 0;
    while (s[i]) ++i;
    while (i && s[i - 1] == ' ') --i;
    put_str(NT_ADR(16 - (i >> 1), row), s);
}

static void text_screen(void)       /* blank, everything in the white palette */
{
    screen_clear();
    vram_adr(0x23C0);
    vram_fill(0xFF, 64);
}

/* ---- title ---- */
static u8 tt;
void ui_title(void)
{
    screen_clear();
    load_scene(0);
    vram_adr(0x3F00);
    vram_write(title_pal, 16);
    vram_adr(0x23C0 + 40);          /* rows 20-23 are under the shelf: white text there */
    vram_fill(0xF0, 8);
    centre(22, TX_PRESS);
    put_str(NT_ADR(14, 13), "2026");
    vram_adr(0x23C0 + 24);
    vram_fill(0xFF, 8);
    ppu_on();
    tt = 0;
    cat_dir[0] = 0;
    cat_dir[1] = 1;
}

void ui_title_frame(void)
{
    ++tt;
    oam_clear();
    c = 0;
    draw_cat(100, 160, (tt & 0x7F) < 14 ? F_PAW : (tt & 0x40) ? F_SIT : F_SIT2);
    c = 1;
    draw_cat(156, 160, (tt & 0x7F) < 14 ? F_STUN : (tt & 0x7F) > 100 ? F_PAW : F_SIT);
    if ((tt & 31) == 0) {
        s = tx(TX_PRESS);
        i = 0;
        while (s[i]) ++i;
        i = 16 - (i >> 1);
        if (tt & 32) buf_str(NT_ADR(10, 22), "            ");
        else buf_str(NT_ADR(i, 22), s);
    }
}

/* ---- menu ---- */
#define M_PLAYERS 0
#define M_ROOM 1
#define M_DAY 2
#define M_LANG 3
#define M_GUIDE 4
#define M_GO 5
#define ITEMS 6
static u8 later;

static void values(void)            /* rendering on: at most two lines a frame */
{
    buf_str(NT_ADR(14, 4), tx(players == 2 ? TX_P2 : TX_P1));
    buf_str(NT_ADR(14, 7), tx(TX_R0 + room));
}
static void values2(void)
{
    buf_str(NT_ADR(14, 8), tx(room >= ROOMS_BUILT ? TX_SOON : TX_NOSOON));
    buf_str(NT_ADR(14, 10), tx(TX_EVENING + day));
    buf_num(NT_ADR(14, 23), best[room], 5);
}

static void menu_draw(void)
{
    text_screen();
    put_str(NT_ADR(3, 4), tx(TX_PLAYERS));
    put_str(NT_ADR(3, 7), tx(TX_ROOM));
    put_str(NT_ADR(3, 10), tx(TX_SCENE));
    put_str(NT_ADR(3, 13), tx(TX_LANG));
    put_str(NT_ADR(14, 13), tx(TX_LANGN));
    put_str(NT_ADR(3, 16), tx(TX_GUIDE));
    put_str(NT_ADR(3, 19), tx(TX_GO));
    put_str(NT_ADR(3, 23), tx(TX_BEST));
    put_str(NT_ADR(14, 4), tx(players == 2 ? TX_P2 : TX_P1));
    put_str(NT_ADR(14, 7), tx(TX_R0 + room));
    put_str(NT_ADR(14, 8), tx(room >= ROOMS_BUILT ? TX_SOON : TX_NOSOON));
    put_str(NT_ADR(14, 10), tx(TX_EVENING + day));
    put_num(NT_ADR(14, 23), best[room], 5);
    ppu_on();
}

void ui_menu(void)
{
    cur = M_GO;
    later = 0;
    menu_draw();
}

u8 ui_menu_frame(void)
{
    static u8 p;
    if (later) { later = 0; values2(); }
    p = pad_new[0] | pad_new[1];
    if (p & BTN_B) { ui_snd_back(); return 2; }
    if (p & BTN_UP) { cur = cur ? cur - 1 : ITEMS - 1; ui_snd_move(); }
    if (p & (BTN_DOWN | BTN_SELECT)) { ++cur; if (cur == ITEMS) cur = 0; ui_snd_move(); }
    if (cur == M_GO) {
        if (p & (BTN_A | BTN_START)) {
            if (room >= ROOMS_BUILT) { ui_snd_back(); cur = M_ROOM; }      /* not built yet */
            else { ui_snd_open(); return 1; }
        }
    } else if (cur == M_GUIDE && (p & (BTN_A | BTN_START))) {
        ui_snd_open();
        return 3;
    } else if (p & BTN_START) {
        cur = M_GO;
        ui_snd_move();
    } else if (cur != M_GUIDE && (p & (BTN_LEFT | BTN_RIGHT | BTN_A))) {
        ui_snd_move();
        if (cur == M_PLAYERS) players ^= 3;
        else if (cur == M_DAY) day ^= 1;
        else if (cur == M_ROOM) {
            if (p & BTN_LEFT) room = room ? room - 1 : 4;
            else room = room == 4 ? 0 : room + 1;
        } else { lang ^= 1; menu_draw(); }
        values();
        later = 1;
    }
    oam_clear();
    y = (4 + cur * 3) << 3;
    oam_spr(12 + ((frame >> 4) & 1), y - 1, S_PAWCUR, 1);
    cat_dir[0] = cat_dir[1] = 1;
    c = 0;
    draw_cat(200, 192, (frame & 0x40) ? F_SIT : F_SIT2);
    c = 1;
    if (players == 2 || (frame & 0x20)) draw_cat(228, 192, F_SIT);
    return 0;
}

/* ---- how to play: controls, the chosen room's objects (from its CHR page), dangers ---- */
extern const u8 obj_bg[], obj_pal[], obj_hits[];
extern const u8 room_pals[];
extern u8 attr_ram[64];
#define LAST_PAGE 2
static u8 page, gt;
static const u8 *q;

static void __fastcall__ line(u8 row, u8 id) { put_str(NT_ADR(8, row), tx(id)); }

static void guide_draw(void)
{
    static u8 a, r;
    text_screen();
    r = page == 1 && room < ROOMS_BUILT ? room : 0;
    chr_page(1 + (r << 1));
    pal_all(room_pals + ((u16)r << 6));
    centre(2, page == 0 ? TX_G1 : page == LAST_PAGE ? TX_G3 : TX_R0 + r);
    if (page == 0) {
        centre(4, TX_GOAL1);
        centre(6, TX_GOAL2);
        line(10, TX_WALK);
        line(14, TX_JUMP);
        line(18, TX_PAW);
        line(22, TX_DROP);
    } else if (page < LAST_PAGE) {
        put_str(NT_ADR(20, 4), tx(TX_HITSN));
        for (i = 0; i < 64; ++i) attr_ram[i] = 0xFF;
        for (i = 0; i < 6; ++i) {
            y = 6 + (i << 1);
            q = obj_bg + r * 24 + (i << 2);
            vram_adr(NT_ADR(2, y));
            vram_write(q, 2);
            vram_adr(NT_ADR(2, y + 1));
            vram_write(q + 2, 2);
            put_str(NT_ADR(5, y + 1), tx(TX_O0 + r * 6 + i));
            put_num(NT_ADR(23, y + 1), obj_hits[i], 1);
            /* the icon's palette: block (1, y / 2) */
            a = (y >> 2) << 3;
            if (y & 2) attr_ram[a] = (attr_ram[a] & 0x3F) | (obj_pal[r * 6 + i] << 6);
            else attr_ram[a] = (attr_ram[a] & 0xF3) | (obj_pal[r * 6 + i] << 2);
        }
        centre(19, TX_LOW);
        centre(21, TX_MID);
        centre(23, TX_TOP);
        vram_adr(0x23C0);
        vram_write(attr_ram, 64);
    } else {
        line(4, TX_E1); line(6, TX_E2); line(8, TX_E3);
        line(11, TX_E4); line(13, TX_E5); line(15, TX_E6);
        line(18, TX_E7); line(20, TX_E8);
        line(23, TX_FISH);
    }
    centre(26, TX_NEXT);
    ppu_on();
}

void ui_guide(void)
{
    page = 0;
    gt = 0;
    guide_draw();
}

u8 ui_guide_frame(void)
{
    static u8 p, t;
    p = pad_new[0] | pad_new[1];
    if (p & BTN_B) { ui_snd_back(); return 1; }
    if (p & BTN_LEFT) {
        if (page) { ui_snd_move(); --page; guide_draw(); }
    } else if (p & (BTN_A | BTN_START | BTN_RIGHT)) {
        ui_snd_open();
        if (page == LAST_PAGE) return 1;
        ++page;
        guide_draw();
    }
    ++gt;
    t = gt & 63;
    oam_clear();
    c = 0;
    cat_dir[0] = 0;
    if (page == 0) {                            /* the cat shows every button */
        draw_cat(24 + (t >> 2), 92, (gt & 8) ? F_WALK1 : F_WALK2);
        i = t < 32 ? t : 63 - t;                /* 0..31..0 */
        i = i > 16 ? 12 : i;
        draw_cat(32, 124 - i, t < 32 ? F_JUMP : F_FALL);
        draw_cat(32, 156, t < 16 ? F_PAW : F_SIT);
        draw_cat(32, 180 + (t >> 2), t < 8 ? F_SIT : F_FALL);
    } else if (page == LAST_PAGE) {
        draw_guide(gt);
        draw_cat(18, 164, t < 16 ? F_PAW : F_SIT);
        c = 1;
        cat_dir[1] = 1;
        draw_cat(43, 164, t > 4 && t < 40 ? F_STUN : F_SIT);
    }
    return 0;
}

/* ---- in the room ---- */
extern const u8 hud_names[];
void ui_hud(void)                   /* rendering off */
{
    vram_adr(NT_ADR(1, 1));             /* each name on its plate, in the cat's own colours */
    vram_write(hud_names, 7);
    vram_adr(NT_ADR(24, 1));
    vram_write(hud_names + 7, 7);
    centre(1, TX_TIME);
}

void __fastcall__ ui_notice(u8 id)
{
    static u8 b[16], n;
    for (i = 0; i < 16; ++i) b[i] = ' ';
    if (id != NONE) {
        s = tx(id);
        n = 0;
        while (s[n]) ++n;
        y = 8 - (n >> 1);
        for (i = 0; i < n; ++i) { b[y] = s[i]; ++y; }
    }
    buf_write(NT_ADR(8, 3), b, 16);
}

/* ---- results ---- */
static u8 win;
void ui_over(void)
{
    text_screen();
    win = score[0] > score[1] ? 0 : score[1] > score[0] ? 1 : 2;
    centre(4, TX_WIN0 + win);
    if (new_best) centre(6, TX_NEWBEST);
    put_str(NT_ADR(14, 14), "MURIS");
    put_str(NT_ADR(23, 14), "MINKA");
    for (i = 0; i < 4; ++i) put_str(NT_ADR(4, 16 + i * 2), tx(TX_POINTS + i));
    for (i = 0; i < 2; ++i) {
        y = i ? 23 : 14;
        put_num(NT_ADR(y, 16), score[i], 5);
        put_num(NT_ADR(y + 2, 18), st_broken[i], 3);
        put_num(NT_ADR(y + 2, 20), st_mice[i], 3);
        put_num(NT_ADR(y + 2, 22), st_fights[i], 3);
    }
    centre(25, TX_PRESS);
    ppu_on();
}

void ui_over_frame(void)
{
    oam_clear();
    for (c = 0; c < 2; ++c) {
        cat_dir[c] = c;
        i = c ? 204 : 132;
        if (win == c && (frame & 16)) draw_cat(i, 92, F_JUMP);
        else draw_cat(i, 100, win == c ? F_FALL : win == 2 ? F_SIT : F_SIT2);
    }
}
