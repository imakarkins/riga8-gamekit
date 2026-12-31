/* the two cats: walking, jumping, dropping, the paw. The jump numbers are mirrored in art.py
 * (routes for the computer's cat): change both. */
#include "game.h"

#pragma bss-name (push, "ZEROPAGE")
u8 c;
static u8 i, p, n, px, d;
static s16 v;
#pragma bss-name (pop)

u16 cat_x[2], cat_y[2];
s16 cat_vx[2], cat_vy[2];
u8 cat_px[2], cat_fy[2], cat_dir[2], cat_plat[2];
u8 cat_atk[2], cat_stun[2], cat_inv[2], cat_pad[2], cat_new[2], cat_frame[2];
static u8 cat_coy[2], cat_buf[2], cat_bbuf[2], cat_skip[2], cat_anim[2], cat_idle[2];
static u8 struck[2], old_pad[2];

void cats_reset(void)
{
    for (c = 0; c < 2; ++c) {
        cat_px[c] = c ? 172 : 68;
        cat_x[c] = (u16)cat_px[c] << 8;
        cat_y[c] = 208u << 8;
        cat_fy[c] = 208;
        cat_vx[c] = cat_vy[c] = 0;
        cat_dir[c] = c;
        cat_plat[c] = 0;
        cat_atk[c] = cat_stun[c] = cat_inv[c] = cat_pad[c] = cat_new[c] = 0;
        cat_coy[c] = cat_buf[c] = cat_bbuf[c] = cat_skip[c] = cat_anim[c] = cat_idle[c] = 0;
        cat_frame[c] = F_SIT;
        old_pad[c] = 0xFF;      /* a button held since the menu is not a press */
    }
}

u8 __fastcall__ land_on(u8 x, u8 oldy, u8 newy)
{
    static u8 y;
    for (i = 0; i < geo.np; ++i) {
        y = geo.y[i];
        if (y >= oldy && y <= newy && x >= geo.x0[i] && x <= geo.x1[i]) return i;
    }
    return NONE;
}

static void move(void)
{
    static u8 oldy, newy;
    static u16 t;

    p = cat_pad[c];
    n = p & ~old_pad[c];
    old_pad[c] = p;
    cat_new[c] = n;
    if (cat_inv[c]) --cat_inv[c];
    if (cat_stun[c]) { --cat_stun[c]; p = 0; n = 0; cat_buf[c] = 0; cat_bbuf[c] = 0; }

    /* sideways: quick start and stop */
    v = cat_vx[c];
    if (p & BTN_LEFT) {
        cat_dir[c] = 1;
        v -= k_acc;
        if (v < -(s16)k_vmax) v = -(s16)k_vmax;
    } else if (p & BTN_RIGHT) {
        cat_dir[c] = 0;
        v += k_acc;
        if (v > (s16)k_vmax) v = k_vmax;
    } else if (v > 0) {
        v -= k_acc;
        if (v < 0) v = 0;
    } else if (v < 0) {
        v += k_acc;
        if (v > 0) v = 0;
    }
    cat_vx[c] = v;
    if (v) {
        t = cat_x[c] + v;
        if (t < (12u << 8)) t = 12u << 8;
        if (t > (244u << 8)) t = 244u << 8;
        cat_x[c] = t;
        cat_px[c] = t >> 8;
    }
    px = cat_px[c];

    /* jump: buffered, with coyote time; letting go early makes it lower */
    if (n & BTN_A) cat_buf[c] = t_short;
    else if (cat_buf[c]) --cat_buf[c];
    i = cat_plat[c];
    if (i != NONE) {
        cat_coy[c] = t_short;
        if (px < geo.x0[i] || px > geo.x1[i]) { cat_plat[c] = NONE; cat_vy[c] = 0; }
        else if ((n & BTN_DOWN) && i) {         /* drop through the shelf */
            cat_plat[c] = NONE;
            cat_vy[c] = 0;
            cat_skip[c] = geo.y[i];
            cat_coy[c] = 0;
        }
    } else if (cat_coy[c]) --cat_coy[c];
    if (cat_buf[c] && cat_coy[c]) {
        cat_buf[c] = 0;
        cat_coy[c] = 0;
        cat_plat[c] = NONE;
        cat_vy[c] = -(s16)k_jump;
        cat_skip[c] = 0;
        sfx(SFX_JUMP);
    }

    if (cat_plat[c] == NONE) {
        v = cat_vy[c];
        if (v < -512 && !(p & BTN_A) && !cat_stun[c]) v = -512;
        v += k_grav;
        if (v > (s16)k_fall) v = k_fall;
        cat_vy[c] = v;
        oldy = cat_fy[c];
        cat_y[c] += v;
        newy = cat_y[c] >> 8;
        if (v > 0) {
            if (cat_skip[c]) {
                if (oldy <= cat_skip[c]) oldy = cat_skip[c] + 1;
                else cat_skip[c] = 0;
            }
            d = newy < oldy ? NONE : land_on(px, oldy, newy);
            if (d != NONE) {
                cat_plat[c] = d;
                newy = geo.y[d];
                cat_y[c] = (u16)newy << 8;
                cat_vy[c] = 0;
                cat_skip[c] = 0;
            }
        }
        cat_fy[c] = newy;
    }

    /* the paw */
    if (n & BTN_B) cat_bbuf[c] = t_short;
    else if (cat_bbuf[c]) --cat_bbuf[c];
    if (cat_atk[c]) --cat_atk[c];
    else if (cat_bbuf[c] && !cat_stun[c]) {
        cat_bbuf[c] = 0;
        cat_atk[c] = t_atk;
        sfx(SFX_PAW);
    }

    /* picture */
    if (cat_stun[c]) d = F_STUN;
    else if (cat_atk[c] > 3) d = F_PAW;
    else if (cat_plat[c] == NONE) d = cat_vy[c] < 0 ? F_JUMP : F_FALL;
    else if (cat_vx[c]) {
        ++cat_anim[c];
        d = (cat_anim[c] >> 2) & 3;
        d = d == 0 ? F_WALK1 : d == 2 ? F_WALK2 : F_SIT;
        cat_idle[c] = 0;
    } else {
        ++cat_idle[c];
        d = (cat_idle[c] & 0x60) == 0x60 ? F_SIT2 : F_SIT;
    }
    cat_frame[c] = d;
}

static void paw(void)
{
    static u8 hx, hy, o;
    if (cat_atk[c] != t_hit) return;
    px = cat_px[c];
    hx = cat_dir[c] ? (px > 14 ? px - 14 : 0) : (px < 241 ? px + 14 : 255);
    hy = cat_fy[c] - 8;
    o = c ^ 1;
    if (!cat_inv[o]) {
        px = cat_px[o];
        d = px > hx ? px - hx : hx - px;
        i = cat_fy[o] - 8;
        i = i > hy ? i - hy : hy - i;
        if (d < 14 && i < 13) { struck[o] = 1; return; }
    }
    paw_at(hx, hy);
}

/* both cats move, then both paws count: neither gains from being first */
void cats_update(void)
{
    struck[0] = struck[1] = 0;
    c = frame & 1;
    move();
    c ^= 1;
    move();
    paw();
    c ^= 1;
    paw();
    for (c = 0; c < 2; ++c) {
        if (!struck[c]) continue;
        cat_stun[c] = t_stun;
        cat_inv[c] = t_inv;
        cat_atk[c] = 0;
        cat_vx[c] = cat_dir[c ^ 1] ? -(s16)k_vmax * 2 : (s16)k_vmax * 2;
        ++st_fights[c ^ 1];
        sub_score(c, 20);
        fx_add(FX_HIT, cat_px[c], cat_fy[c] - 8);
        sfx(SFX_HURT);
    }
}
