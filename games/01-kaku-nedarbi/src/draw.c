/* sprites. Up to 8 fit on one line: the cats come first (taking turns), the rest rotate. */
#include "game.h"
#include "sprdata.h"
const u8 obj_worth[6] = { 18, 16, 14, 14, 12, 10 };

#pragma bss-name (push, "ZEROPAGE")
static u8 i, j, x, y, a, t;
static const u8 *src;
#pragma bss-name (pop)
static u8 turn;

static void quad(void)          /* 16x16 at x, y from src */
{
    if (src[0]) oam_spr(x, y, src[0], a);
    if (src[1]) oam_spr(x + 8, y, src[1], a);
    if (src[2]) oam_spr(x, y + 8, src[2], a);
    if (src[3]) oam_spr(x + 8, y + 8, src[3], a);
}

void __fastcall__ draw_cat(u8 cx, u8 foot, u8 frm)
{
    src = cat_tiles + (u8)((c ? frm + 8 : frm) * 6);
    x = cx - 12;
    y = foot - 17;
    a = c;
    if (cat_dir[c]) {
        a |= OAM_FLIP_H;
        x += 16;
        if (src[0]) oam_spr(x, y, src[0], a);
        if (src[1]) oam_spr(x - 8, y, src[1], a);
        if (src[2]) oam_spr(x - 16, y, src[2], a);
        y += 8;
        if (src[3]) oam_spr(x, y, src[3], a);
        if (src[4]) oam_spr(x - 8, y, src[4], a);
        if (src[5]) oam_spr(x - 16, y, src[5], a);
    } else {
        if (src[0]) oam_spr(x, y, src[0], a);
        if (src[1]) oam_spr(x + 8, y, src[1], a);
        if (src[2]) oam_spr(x + 16, y, src[2], a);
        y += 8;
        if (src[3]) oam_spr(x, y, src[3], a);
        if (src[4]) oam_spr(x + 8, y, src[4], a);
        if (src[5]) oam_spr(x + 16, y, src[5], a);
    }
}

static void one_cat(void)
{
    if (cat_stun[c]) {
        x = cat_px[c] - 4 + ((frame & 16) ? 6 : (u8)-6);
        oam_spr(x, cat_fy[c] - 26, S_STAR, 1);
    } else if (cat_inv[c] && (frame & 4)) return;       /* blinks while untouchable */
    draw_cat(cat_px[c], cat_fy[c], cat_frame[c]);
}

static void group(void)         /* one group of things, i = 0..6 */
{
    if (i < NMOUSE) {
        j = ms_state[i];
        if (j == MS_AWAY || (ms_safe[i] & 4)) return;
        x = ms_px[i] - 8;
        y = ms_fy[i] - 9;
        if (j == MS_FLAT) y += 3;
        src = mouse_spr + (((frame & 4) && j == MS_RUN) ? 2 : 0);
        a = 2;
        if (j == MS_FLAT) a |= OAM_FLIP_V;
        if (ms_dir[i]) {
            a |= OAM_FLIP_H;
            oam_spr(x, y, src[1], a);
            oam_spr(x + 8, y, src[0], a);
        } else {
            oam_spr(x, y, src[0], a);
            oam_spr(x + 8, y, src[1], a);
        }
    } else if (i == 2) {
        if (sp_state == SP_AWAY) return;
        x = sp_x - 8;
        y = sp_y - 9;
        a = 2;
        src = spider_spr + ((frame & 8) && sp_state != SP_AWAY ? 4 : 0);
        quad();
    } else if (i == 6) {
        if (fi_state == FI_AWAY) return;
        if (fi_state == FI_BUBBLES) {
            t = fi_t & 15;
            oam_spr(fi_x - 8, FISH_RIM - 24 + t, S_BUB, 3 | OAM_BEHIND);
            t = (fi_t + 8) & 15;
            oam_spr(fi_x + 1, FISH_RIM - 24 + t, S_BUB, 3 | OAM_BEHIND);
            return;
        }
        x = fi_x - 8 + fi_lean;                         /* the tub hides what is not out yet */
        y = FISH_RIM - 1 - fi_y;
        a = 3 | OAM_BEHIND;
        src = fish_spr;
        quad();
    } else if (i == 3) {
        a = 3;
        for (j = 0; j < NOBJ; ++j) {
            t = ob_state[j];
            if (t < OB_WOB) continue;
            x = ob_px[j] - 8;
            y = ob_py[j] - 9;
            if (t == OB_WOB) x += (frame & 4) ? 1 : (u8)-1;
            a = 3;
            if (t == OB_FALL && (frame & 8)) a = 3 | OAM_FLIP_H;
            src = obj_spr + ob_tiles + (ob_kind[j] << 2);
            if (a & OAM_FLIP_H) {
                oam_spr(x, y, src[1], a);
                oam_spr(x + 8, y, src[0], a);
                oam_spr(x, y + 8, src[3], a);
                oam_spr(x + 8, y + 8, src[2], a);
            } else quad();
        }
    } else if (i == 4) {
        for (j = 0; j < 4; ++j) {
            t = fx_t[j];
            if (!t) continue;
            x = fx_x[j] - 4;
            y = fx_y[j] - 5;
            if (fx_type[j] == FX_HIT) { if (t > 8) oam_spr(x, y, S_HIT, 0); }
            else if (fx_type[j] == FX_STAR) {
                oam_spr(x, y - 4, S_STAR, 1);
            } else {                                    /* shards fly apart */
                t = t_atk + 4 - t;
                oam_spr(x - t, y - (t >> 1), S_SHARD, 3);
                oam_spr(x + t, y - (t >> 1), S_SHARD, 3 | OAM_FLIP_H);
                oam_spr(x - (t >> 1), y - t, S_SHARD, 3);
                oam_spr(x + (t >> 1), y - t, S_SHARD, 3 | OAM_FLIP_H);
            }
        }
    } else {
        for (j = 0; j < 2; ++j) {
            if (!pop_t[j]) continue;
            x = pop_x[j];
            y = pop_y[j];
            for (t = 0; t < 4; ++t) {
                if (pop_txt[j][t]) oam_spr(x, y, pop_txt[j][t], j);
                x += 8;
            }
        }
    }
}

void draw_all(void)
{
    static u8 g;
    oam_clear();
    c = frame & 1;
    one_cat();
    c ^= 1;
    one_cat();
    if (++turn >= 7) turn = 0;
    i = turn;
    for (g = 0; g < 7; ++g) {
        group();
        if (++i >= 7) i = 0;
    }
    if (sp_state != SP_AWAY) {                          /* the thread, last: it may be cut short */
        x = sp_x - 4;
        for (y = 31; y < sp_y - 9; y += 8) oam_spr(x, y, S_THREAD, 2);
    }
}

void __fastcall__ draw_guide(u8 g)
{
    a = 2;
    x = 24;
    y = 47;
    src = mouse_spr + ((g & 8) ? 2 : 0);
    oam_spr(x, y, src[0], a);
    oam_spr(x + 8, y, src[1], a);
    y = 100 + ((g & 32) ? 31 - (g & 31) : (g & 31)) / 4;
    src = spider_spr + ((g & 8) ? 4 : 0);
    x = 24;
    quad();
    oam_spr(x + 4, y - 8, S_THREAD, 2);
    a = 3;
    y = 180 - ((g & 32) ? 2 : 0);
    src = fish_spr;
    quad();
}
