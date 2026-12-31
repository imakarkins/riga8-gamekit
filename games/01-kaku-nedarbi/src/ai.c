/* the computer's cat. It presses the same buttons as a person: ai_think() only fills cat_pad[c].
 * The way between shelves comes from art.py (rt_*: next platform, where to jump, where to land). */
#pragma code-name ("BANK3")
#pragma rodata-name ("BANK3")
#include "game.h"

u8 ai_tgt[2], ai_wait[2], ai_land[2];
static u8 ai_beat[2];
static u16 ai_left[2];
static u8 pad_, px, pl, o, t, k, d, w, i, bestv;

void ai_reset(void)
{
    ai_tgt[0] = ai_tgt[1] = NONE;
    ai_wait[0] = 30;
    ai_wait[1] = 40;
    ai_beat[0] = ai_beat[1] = 0;
}

static void choose(void)        /* the best of four random objects: value against distance */
{
    static u8 n;
    bestv = 0;
    t = NONE;
    for (n = 0; n < 4; ++n) {
        i = rand_below(NOBJ);
        if (ob_state[i] != OB_ON || ob_web[i]) continue;
        d = ob_px[i];
        d = d > px ? d - px : px - d;
        k = ob_py[i];
        w = cat_fy[c];
        k = k > w ? k - w : w - k;
        w = obj_worth[ob_kind[i]] * geo.smul[ob_slot[i]] + 64 - (d >> 3) - (k >> 2);
        if (w > bestv) { bestv = w; t = i; }
    }
    ai_tgt[c] = t;
    ai_left[c] = SECS(9);
}

static void go(void)            /* towards w */
{
    if (px + 1 < w) pad_ |= BTN_RIGHT;
    else if (px > w + 1) pad_ |= BTN_LEFT;
}

void ai_think(void)
{
    pad_ = 0;
    px = cat_px[c];
    pl = cat_plat[c];
    o = c ^ 1;
    if (ai_beat[c]) --ai_beat[c];
    if (pl == NONE) {                           /* in the air: steer to the landing place */
        w = ai_land[c];
        go();
        if (cat_vy[c] < 0) pad_ |= BTN_A;
        cat_pad[c] = pad_;
        return;
    }
    ai_land[c] = px;
    if (cat_stun[c]) { cat_pad[c] = 0; return; }

    /* a mouse coming: jump, and with luck land on it */
    for (i = 0; i < NMOUSE; ++i) {
        if (ms_state[i] != MS_RUN || ms_safe[i] || ms_fy[i] != cat_fy[c]) continue;
        d = ms_px[i];
        k = d > px ? d - px : px - d;
        if (k > 17 && k < 34 && (rand8() & 7) == 0) {
            ai_land[c] = d;
            cat_pad[c] = BTN_A;
            return;
        }
    }
    /* the other cat within reach: sometimes too tempting */
    if (!cat_inv[o] && !cat_atk[c]) {
        d = cat_px[o];
        k = d > px ? d - px : px - d;
        w = cat_fy[o];
        w = w > cat_fy[c] ? w - cat_fy[c] : cat_fy[c] - w;
        if (k < 24 && w < 10 && rand8() < 5) {
            cat_pad[c] = (d > px ? BTN_RIGHT : BTN_LEFT) | BTN_B;
            return;
        }
    }
    if (ai_wait[c]) { --ai_wait[c]; cat_pad[c] = 0; return; }

    t = ai_tgt[c];
    if (t != NONE) {
        --ai_left[c];
        if (ai_left[c] == 0) t = NONE;
        else if (ob_state[t] != OB_ON && ob_state[t] != OB_WOB) {
            ai_tgt[c] = NONE;
            ai_wait[c] = 32 + (rand8() & 63);   /* a moment to enjoy the crash */
            cat_pad[c] = 0;
            return;
        }
    }
    if (t == NONE) {
        choose();
        cat_pad[c] = 0;
        return;
    }

    k = geo.spl[ob_slot[t]];
    if (k != pl) {
        d = rt_hop[pl * NP + k];
        i = pl * NP + d;
        w = rt_take[i];
        d = px > w ? px - w : w - px;
        if (d <= 2) {
            ai_land[c] = rt_land[i];
            pad_ = rt_drop[i] ? BTN_DOWN : BTN_A;
            if (cat_vx[c]) pad_ = 0;            /* stand still first */
        } else go();
        cat_pad[c] = pad_;
        return;
    }
    /* same shelf: stand next to it, face it, swipe */
    d = ob_px[t];
    if (px < d) {
        k = d - px;
        w = d - 14;
        if (d < 28 || w < geo.x0[pl]) w = d + 14;
        pad_ = BTN_RIGHT;
    } else {
        k = px - d;
        w = d + 14;
        if (d > 228 || w > geo.x1[pl]) w = d - 14;
        pad_ = BTN_LEFT;
    }
    if (k >= 8 && k <= 19) {
        if (cat_dir[c] != (pad_ == BTN_LEFT)) { cat_pad[c] = pad_; return; }
        pad_ = 0;
        if (!ai_beat[c]) {
            pad_ = BTN_B;
            ai_beat[c] = t_atk + 12 + (rand8() & 31);
        }
    } else {
        pad_ = 0;
        go();
    }
    cat_pad[c] = pad_;
}
