/* everything that is not a cat: objects, mice, the spider, sparks and the +points */
#include "game.h"

#pragma bss-name (push, "ZEROPAGE")
static u8 i, j, k, d, q;
#pragma bss-name (pop)

u8 ob_state[NOBJ], ob_kind[NOBJ], ob_slot[NOBJ], ob_hp[NOBJ], ob_web[NOBJ], ob_px[NOBJ], ob_py[NOBJ], ob_dirty[NOBJ];
static u16 ob_t[NOBJ], ob_fy[NOBJ];
static s16 ob_vy[NOBJ];
static u8 ob_side[NOBJ], ob_own[NOBJ];     /* which way it was pushed, and by which cat */
u8 ob_tiles, ob_pals;        /* where this room's six objects start in the tables */
u8 slot_used[32], attr_ram[64];

u8 ms_state[NMOUSE], ms_px[NMOUSE], ms_fy[NMOUSE], ms_dir[NMOUSE], ms_safe[NMOUSE];
static u8 ms_plat[NMOUSE];
static u16 ms_x[NMOUSE], ms_t[NMOUSE];

u8 sp_state, sp_x, sp_y, sp_tgt;
static u16 sp_t;

u8 fx_t[4], fx_x[4], fx_y[4], fx_type[4];
static u8 fx_next, up_next;
u8 pop_t[2], pop_x[2], pop_y[2], pop_txt[2][4];

extern const u8 obj_bg[], obj_web[], obj_pal[], obj_hits[];
static const u8 kind_pick[16] = { 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5 };

void __fastcall__ fx_add(u8 type, u8 x, u8 y)
{
    fx_next = (fx_next + 1) & 3;
    fx_type[fx_next] = type;
    fx_x[fx_next] = x;
    fx_y[fx_next] = y;
    fx_t[fx_next] = t_atk + 4;
}

/* object i appears on a random free place, not on top of a cat */
static void place(void)
{
    k = rand_below(geo.ns);
    for (j = 0; j < geo.ns; ++j) {
        if (++k >= geo.ns) k = 0;
        if (slot_used[k]) continue;
        q = (geo.sbx[k] << 4) + 8;
        d = (geo.sby[k] << 4) + 16;
        if (d == cat_fy[0] && (u8)(cat_px[0] - q + 28) < 56) continue;
        if (d == cat_fy[1] && (u8)(cat_px[1] - q + 28) < 56) continue;
        break;
    }
    if (j == geo.ns) { ob_t[i] = fps; return; }
    slot_used[k] = 1;
    ob_slot[i] = k;
    ob_px[i] = q;
    ob_py[i] = d - 8;
    k = kind_pick[rand8() & 15];
    for (q = 0; q < 12; ++q) {      /* never more than two of a kind, and never side by side (if it can be helped) */
        d = 0;
        for (j = 0; j < NOBJ; ++j) {
            if (ob_state[j] == OB_GONE || ob_kind[j] != k) continue;
            ++d;
            if (q < 6 && geo.sby[ob_slot[j]] == geo.sby[ob_slot[i]]
                && (u8)(geo.sbx[ob_slot[j]] - geo.sbx[ob_slot[i]] + 1) < 3) d = 2;
        }
        if (d < 2) break;
        if (++k == 6) k = 0;
    }
    ob_kind[i] = k;
    ob_hp[i] = obj_hits[k];
    ob_web[i] = 0;
    ob_state[i] = OB_ON;
    ob_dirty[i] = 1;
}

void things_reset(void)
{
    for (i = 0; i < 32; ++i) slot_used[i] = 0;
    for (i = 0; i < NOBJ; ++i) ob_state[i] = OB_GONE;
    for (i = 0; i < NOBJ; ++i) place();
    for (i = 0; i < 4; ++i) fx_t[i] = 0;
    pop_t[0] = pop_t[1] = 0;
    for (i = 0; i < NMOUSE; ++i) {
        ms_state[i] = MS_AWAY;
        ms_t[i] = i ? SECS(28) : SECS(5);
    }
    sp_state = SP_AWAY;
    sp_t = SECS(8);
    poke_reset();
    fi_t = SECS(4);
}

/* ---- objects on the background ---- */
static u16 adr;
static u8 four[2];
static const u8 *src;

static void ob_cells(void)          /* object i: where, and which tiles (src = 0: empty) */
{
    k = ob_slot[i];
    j = geo.sby[k];
    q = geo.sbx[k];
    adr = 0x2000 + ((u16)j << 6) + ((u16)q << 1);
    src = 0;
    if (ob_state[i] == OB_ON) {
        d = ob_kind[i] << 2;
        src = (ob_web[i] ? obj_web : obj_bg) + ob_tiles + d;
    }
    /* palette of this 16x16 block */
    k = (j >> 1 << 3) + (q >> 1);
    d = ((j & 1) << 2) | ((q & 1) << 1);
    attr_ram[k] = (attr_ram[k] & ~(3 << d)) | (obj_pal[ob_pals + ob_kind[i]] << d);
}

void things_upload(void)            /* at most two objects a frame */
{
    static u8 cnt, done;
    done = 0;
    for (cnt = 0; cnt < NOBJ; ++cnt) {
        if (++up_next >= NOBJ) up_next = 0;
        if (!ob_dirty[up_next]) continue;
        i = up_next;
        ob_dirty[i] = 0;
        ob_cells();
        buf_put(0x23C0 + k, attr_ram[k]);
        if (src) {
            buf_write(adr, src, 2);
            buf_write(adr + 32, src + 2, 2);
        } else {
            four[0] = four[1] = 0;
            buf_write(adr, four, 2);
            buf_write(adr + 32, four, 2);
        }
        if (++done == 2) return;
    }
}

void things_preload(void)           /* rendering off: the whole room at once */
{
    for (i = 0; i < NOBJ; ++i) {
        ob_dirty[i] = 0;
        ob_cells();
        if (!src) continue;
        vram_adr(adr);
        vram_write(src, 2);
        vram_adr(adr + 32);
        vram_write(src + 2, 2);
    }
    vram_adr(0x23C0);
    vram_write(attr_ram, 64);
}

/* cat c's paw comes down at (hx, hy) */
void __fastcall__ paw_at(u8 hx, u8 hy)
{
    static u8 bestd, b, x, y;
    x = hx;
    y = hy;
    bestd = 15;
    b = NONE;
    for (i = 0; i < NOBJ; ++i) {
        j = ob_state[i];
        if (j != OB_ON && j != OB_WOB) continue;
        d = ob_py[i];
        d = d > y ? d - y : y - d;
        if (d >= 13) continue;
        d = ob_px[i];
        d = d > x ? d - x : x - d;
        if (d < bestd) { bestd = d; b = i; }
    }
    /* a paw also chases a mouse or the spider away */
    for (i = 0; i < NMOUSE; ++i) {
        if (ms_state[i] != MS_RUN) continue;
        d = ms_fy[i] - 6;
        d = d > y ? d - y : y - d;
        k = ms_px[i];
        k = k > x ? k - x : x - k;
        if (d < 13 && k < 15) {
            ms_dir[i] = cat_dir[c];
            ms_safe[i] = t_stun;
            sfx(SFX_STOMP);
        }
    }
    if (sp_state == SP_DOWN || sp_state == SP_WEAVE) {
        d = sp_y > y ? sp_y - y : y - sp_y;
        k = sp_x > x ? sp_x - x : x - sp_x;
        if (d < 18 && k < 15) sp_state = SP_UP;
    }
    if (fi_kind != PK_FIRE && (fi_state == FI_RISE || fi_state == FI_UP)) {
        k = fi_x > x ? fi_x - x : x - fi_x;
        if (k < 16 && y > fi_rim - 22 && y < fi_rim + 4) { fi_state = FI_DIVE; sfx(SFX_STOMP); }
    }
    if (b == NONE) return;
    fx_add(FX_HIT, x, y);
    if (ob_web[b]) {                /* the cobweb takes the blow */
        --ob_web[b];
        if (!ob_web[b]) ob_dirty[b] = 1;
        sfx(SFX_WEB);
        return;
    }
    ob_side[b] = cat_dir[c];
    --ob_hp[b];
    ob_dirty[b] = 1;
    if (ob_hp[b]) {
        ob_state[b] = OB_WOB;
        ob_t[b] = t_wob;
        sfx(SFX_HIT);
        return;
    }
    ob_state[b] = OB_FALL;
    ob_own[b] = c;
    ob_fy[b] = (u16)ob_py[b] << 8;
    ob_vy[b] = -(s16)(k_jump >> 1);
    ++st_broken[c];
    d = geo.smul[ob_slot[b]];           /* every object is worth the same: only the height counts */
    q = OBJ_PTS;
    while (--d) q += OBJ_PTS;
    add_score(c, q);
    sfx(SFX_KNOCK);
}

/* object i is on its way down: a mouse under it is worth 30 to the cat that pushed it */
static void drop_on_mouse(void)
{
    for (k = 0; k < NMOUSE; ++k) {
        if (ms_state[k] != MS_RUN && ms_state[k] != MS_DROP) continue;
        d = ob_px[i];
        q = ms_px[k];
        d = d > q ? d - q : q - d;
        if (d >= 14) continue;
        d = ob_py[i];
        q = ms_fy[k] - 6;
        d = d > q ? d - q : q - d;
        if (d >= 11) continue;
        ms_state[k] = MS_FLAT;
        ms_t[k] = fps >> 1;
        q = ob_own[i];
        ++st_mice[q];
        add_score(q, 30);
        fx_add(FX_HIT, ms_px[k], ms_fy[k] - 6);
        sfx(SFX_STOMP);
    }
}

static void objects(void)
{
    for (i = 0; i < NOBJ; ++i) {
        j = ob_state[i];
        if (j == OB_ON) {
            if (ob_web[i]) {
                --ob_t[i];
                if (ob_t[i] == 0) { ob_web[i] = 0; ob_dirty[i] = 1; }
            }
        } else if (j == OB_WOB) {
            --ob_t[i];
            if (ob_t[i] == 0) { ob_state[i] = OB_ON; ob_dirty[i] = 1; }
        } else if (j == OB_FALL) {
            ob_vy[i] += k_grav;
            if (ob_vy[i] > (s16)k_fall) ob_vy[i] = k_fall;
            ob_fy[i] += ob_vy[i];
            ob_py[i] = ob_fy[i] >> 8;
            if (ob_side[i]) { if (ob_px[i] > 9) --ob_px[i]; }
            else if (ob_px[i] < 246) ++ob_px[i];
            if (ob_vy[i] > 0) drop_on_mouse();
            if (ob_py[i] >= 200) {
                ob_state[i] = OB_GONE;
                slot_used[ob_slot[i]] = 0;
                ob_t[i] = SECS(3) + rand8();
                fx_add(FX_CRASH, ob_px[i], 200);
                sfx(SFX_CRASH);
            }
        } else {
            --ob_t[i];
            if (ob_t[i] == 0) {
                place();
                if (ob_state[i] == OB_ON) { fx_add(FX_STAR, ob_px[i], ob_py[i]); sfx(SFX_POP); }
            }
        }
    }
}

/* ---- mice ---- */
static void mice(void)
{
    for (i = 0; i < NMOUSE; ++i) {
        j = ms_state[i];
        if (ms_t[i]) --ms_t[i];
        if (j == MS_AWAY) {
            if (ms_t[i]) continue;
            k = 1 + rand_below(geo.np - 1);         /* out from behind something on a shelf */
            d = rand8() & 1;
            ms_plat[i] = k;
            ms_dir[i] = d;
            ms_px[i] = d ? geo.x1[k] - 14 : geo.x0[k] + 14;
            ms_x[i] = (u16)ms_px[i] << 8;
            ms_fy[i] = geo.y[k];
            ms_safe[i] = fps;
            ms_state[i] = MS_RUN;
            ms_t[i] = SECS(14);
            continue;
        }
        if (j == MS_FLAT) {
            if (!ms_t[i]) { ms_state[i] = MS_AWAY; ms_t[i] = SECS(5) + rand8(); }
            continue;
        }
        if (ms_safe[i]) --ms_safe[i];
        if (j == MS_DROP) {
            d = ms_fy[i];
            ms_fy[i] = d + 3;
            k = land_on(ms_px[i], d + 1, d + 3);
            if (k != NONE) { ms_plat[i] = k; ms_fy[i] = geo.y[k]; ms_state[i] = MS_RUN; }
        } else {
            if (ms_dir[i]) ms_x[i] -= k_mouse; else ms_x[i] += k_mouse;
            d = ms_x[i] >> 8;
            ms_px[i] = d;
            k = ms_plat[i];
            if (!k) {
                if (d < 9 || d > 247) {
                    if (ms_t[i]) ms_dir[i] ^= 1, ms_x[i] = d < 9 ? 9u << 8 : 247u << 8;
                    else { ms_state[i] = MS_AWAY; ms_t[i] = SECS(4) + rand8(); continue; }
                }
            } else if ((ms_dir[i] && d < geo.x0[k] + 8) || (!ms_dir[i] && d > geo.x1[k] - 8)) {
                /* the edge: turn round, or jump down to what is below */
                if (d < 12 || d > 244 || (ms_t[i] && (rand8() & 1))) ms_dir[i] ^= 1;
                else {
                    ms_x[i] = ms_dir[i] ? ms_x[i] - (14u << 8) : ms_x[i] + (14u << 8);
                    ms_px[i] = ms_x[i] >> 8;
                    ms_state[i] = MS_DROP;
                }
            }
        }
        if (ms_safe[i]) continue;
        for (c = 0; c < 2; ++c) {
            d = cat_px[c];
            k = ms_px[i];
            d = d > k ? d - k : k - d;
            if (d >= 14) continue;
            d = cat_fy[c];
            k = ms_fy[i];
            if (d > k + 12 || d + 11 < k) continue;     /* feet between 11 above and 12 below */
            if (cat_plat[c] == NONE && cat_vy[c] > 0 && d < k) {
                ms_state[i] = MS_FLAT;                  /* pounced on */
                ms_t[i] = fps >> 1;
                cat_vy[c] = -(s16)(k_jump >> 1);
                ++st_mice[c];
                add_score(c, 30);
                sfx(SFX_STOMP);
                break;
            }
            if (cat_inv[c] || cat_plat[c] == NONE) continue;
            cat_inv[c] = fps;
            sub_score(c, 10);
            fx_add(FX_HIT, ms_px[i], ms_fy[i] - 6);
            sfx(SFX_BITE);
        }
    }
}

/* ---- the spider ---- */
static void spider(void)
{
    if (sp_state == SP_AWAY) {
        --sp_t;
        if (sp_t) return;
        sp_t = SECS(2);
        i = rand_below(NOBJ);
        if (ob_state[i] != OB_ON || ob_web[i]) return;
        sp_tgt = i;
        sp_x = ob_px[i];
        sp_y = 40;
        sp_state = SP_DOWN;
    } else if (sp_state == SP_DOWN) {
        i = sp_tgt;
        if (ob_state[i] == OB_GONE || ob_state[i] == OB_FALL) { sp_state = SP_UP; return; }
        if (frame & 1) return;
        sp_y += 2;
        d = ob_py[i] - 12;
        if (sp_y >= d) { sp_y = d; sp_state = SP_WEAVE; sp_t = fps; }
    } else if (sp_state == SP_WEAVE) {
        i = sp_tgt;
        if (ob_state[i] == OB_GONE || ob_state[i] == OB_FALL) { sp_state = SP_UP; return; }
        --sp_t;
        if (sp_t == 0) {
            sp_state = SP_UP;
            if (ob_state[i] == OB_ON) {
                ob_web[i] = 2;
                ob_t[i] = SECS(10);
                ob_dirty[i] = 1;
                sfx(SFX_WEB);
            }
        }
    } else {
        if (sp_y > 42) sp_y -= 2;
        else { sp_state = SP_AWAY; sp_t = SECS(4) + rand8(); }
    }
}

void things_update(void)
{
    objects();
    mice();
    spider();
    poke();
    for (i = 0; i < 4; ++i) if (fx_t[i]) --fx_t[i];
    for (i = 0; i < 2; ++i) if (pop_t[i]) { --pop_t[i]; if (pop_t[i] & 1) --pop_y[i]; }
}
