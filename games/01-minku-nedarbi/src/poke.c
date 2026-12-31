#pragma code-name ("BANK3")
#pragma rodata-name ("BANK3")
#include "game.h"
#include "poke.h"

u8 fi_state, fi_x, fi_y, fi_lean;      /* fi_y: how far it is out, 0..16 */
u16 fi_t;
u8 fi_kind, fi_rim, fi_plat;
static u8 fi_slot;
static const u8 poke_snd[5] = { SFX_BLUB, SFX_WEB, SFX_TICK, SFX_POP, SFX_POP };
#define PK_INVADER_ROOM 3
static u8 j, k, d, q, x, y, a, t;
static const u8 *src;

void poke_reset(void)
{
    fi_state = FI_AWAY;
    fi_y = 0;
    k = ob_pals / 6;
    fi_kind = poke_kind[k];
    fi_plat = poke_plat[k];
    fi_rim = geo.y[fi_plat];
    fi_t = SECS(4);
}

/* ---- a room's own trouble: see PK_ in game.h. A warning first, then it is out for a second and pokes (or burns) a cat that stands right there ---- */
void poke(void)
{
    static u8 gap;
    if (fi_t) --fi_t;
    if (fi_state == FI_AWAY) {
        if (fi_t) return;
        fi_t = fps;
        if (fi_kind == PK_INVADER) {            /* out of the computer or the printer */
            fi_plat = poke_plat[PK_INVADER_ROOM] + (rand8() & 1);
            fi_rim = geo.y[fi_plat];
        }
        q = rand8();                            /* near a cat on the platform, or anywhere on it */
        if (cat_plat[0] == fi_plat) q = cat_px[0];
        if (cat_plat[1] == fi_plat && (q != cat_px[0] || (rand8() & 1))) q = cat_px[1];
        fi_slot = NONE;
        gap = 255;
        for (k = 0; k < geo.ns; ++k) {          /* the nearest place without an object */
            if (geo.spl[k] != fi_plat || slot_used[k]) continue;
            j = (geo.sbx[k] << 4) + 8;
            d = j > q ? j - q : q - j;
            if (d < gap) { gap = d; fi_slot = k; fi_x = j; }
        }
        if (fi_slot == NONE) return;
        slot_used[fi_slot] = 1;                 /* kept free while it is out */
        fi_state = FI_BUBBLES;
        fi_lean = 0;
        sfx(poke_snd[fi_kind]);
    } else if (fi_state == FI_BUBBLES) {
        if (!fi_t) { fi_state = FI_RISE; sfx(poke_snd[fi_kind]); }
    } else if (fi_state == FI_DIVE) {
        fi_lean = 0;
        if (fi_y) fi_y -= 2;
        else { slot_used[fi_slot] = 0; fi_state = FI_AWAY; fi_t = SECS(4) + rand8(); }
    } else {
        if (fi_state == FI_RISE) {
            fi_y += 2;
            if (fi_y == 16) { fi_state = FI_UP; fi_t = fps; }
        } else if (!fi_t) { fi_state = FI_DIVE; return; }
        if (fi_y < 8 || fi_lean) return;        /* one poke each time */
        for (c = 0; c < 2; ++c) {
            if (cat_plat[c] != fi_plat || cat_inv[c]) continue;
            d = cat_px[c];
            k = d > fi_x ? d - fi_x : fi_x - d;
            if (k >= 18) continue;
            fi_lean = d > fi_x ? 3 : (u8)-3;
            cat_inv[c] = fps;
            cat_plat[c] = NONE;                 /* up it goes */
            cat_vy[c] = -(s16)(k_jump >> 1);
            sub_score(c, 10);
            fx_add(FX_HIT, d, fi_rim - 8);
            sfx(SFX_BITE);
        }
    }
}

static void quad(void)          /* 16x16 at x, y from src */
{
    if (src[0]) oam_spr(x, y, src[0], a);
    if (src[1]) oam_spr(x + 8, y, src[1], a);
    if (src[2]) oam_spr(x, y + 8, src[2], a);
    if (src[3]) oam_spr(x + 8, y + 8, src[3], a);
}

void __fastcall__ poke_guide(u8 at)     /* the fish on the how-to page */
{
    x = 24;
    y = at;
    a = 3;
    src = poke_spr;
    quad();
}

void poke_draw(void)
{
    if (fi_state == FI_AWAY) return;
    x = fi_x - 8;
    src = poke_spr + (fi_kind << 2);
    if (fi_kind == PK_FISH || fi_kind >= PK_INVADER) {
        a = fi_kind == PK_FISH ? 3 : 2;
        if (fi_state == FI_BUBBLES) {
            if (a == 2) {                               /* a face flickers on the screen first */
                if (!(fi_t & 6)) return;
                if (fi_kind == PK_ALIEN) { x = 216; y = fi_rim + 14; }
                else { x = fi_plat == poke_plat[PK_INVADER_ROOM] ? 120 : 152; y = fi_rim + 1; }
                quad();
                return;
            }
            t = fi_t & 15;
            oam_spr(x, fi_rim - 24 + t, S_BUB, 3 | OAM_BEHIND);
            t = (fi_t + 8) & 15;
            oam_spr(x + 9, fi_rim - 24 + t, S_BUB, 3 | OAM_BEHIND);
            return;
        }
        x += fi_lean;                                   /* what is not out yet is hidden: it is behind the background */
        y = fi_rim - 1 - fi_y;
        a |= OAM_BEHIND;
        quad();
    } else if (fi_kind == PK_GNOME) {
        y = fi_rim + 9;                             /* the open drawer, in front of the gnome */
        if (fi_state == FI_BUBBLES && (fi_t & 4)) ++y;
        oam_spr(x, y, drawer_spr[0], 1);
        oam_spr(x + 8, y, drawer_spr[1], 1);
        if (!fi_y) return;
        x += fi_lean;
        y = fi_rim + 9 - fi_y;
        oam_spr(x, y, src[0], 2);
        oam_spr(x + 8, y, src[1], 2);
        if (fi_y < 8) return;                       /* the drawer covers only 8 pixels */
        oam_spr(x, y + 8, src[2], 2);
        oam_spr(x + 8, y + 8, src[3], 2);
    } else {
        y = fi_rim - 9;
        if (fi_state == FI_BUBBLES) {               /* the gas is lit: small blue flames */
            a = (frame & 4) ? 3 : 3 | OAM_FLIP_H;
            oam_spr(x, y, S_PILOT, a);
            oam_spr(x + 8, y, S_PILOT, a);
            return;
        }
        t = (frame >> 2) & 1;                       /* gold tips over a blue root */
        a = t ? OAM_FLIP_H : 0;
        if (fi_y >= 8) {
            oam_spr(x, y - 8, src[t], 1 | a);
            oam_spr(x + 8, y - 8, src[t ^ 1], 1 | a);
        }
        oam_spr(x, y, src[2 + t], 3 | a);
        oam_spr(x + 8, y, src[3 - t], 3 | a);
    }
}
