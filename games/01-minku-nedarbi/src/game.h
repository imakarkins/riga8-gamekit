/* MINKU NEDARBI: shared state. cc65 traps: engine/README.md "Rules learned the hard way". */
#ifndef GAME_H
#define GAME_H
#include "riga8.h"
#include "tiles.h"
#include "textids.h"

#define ST_TITLE 0
#define ST_MENU  1
#define ST_READY 2
#define ST_PLAY  3
#define ST_PAUSE 4
#define ST_TIMEUP 5
#define ST_OVER  6
#define ST_GUIDE 7

#define BANK_DATA 1
#define BANK_UI   2
#define BANK_AI   3

#define ROUND_SECS 90
#define NONE 0xFF
#define NP 12                   /* platforms per room, also the stride of the route tables */
#define NOBJ 10
#define NMOUSE 2

/* sounds (home: main.c) */
#define SFX_JUMP 0
#define SFX_PAW 1
#define SFX_HIT 2
#define SFX_KNOCK 3
#define SFX_CRASH 4
#define SFX_HURT 5
#define SFX_STOMP 6
#define SFX_BITE 7
#define SFX_WEB 8
#define SFX_TICK 9
#define SFX_POP 10
#define SFX_BLUB 11
void __fastcall__ sfx(u8 id);

extern u8 state, demo, players, room, lang, day;
extern u8 secs_left;
extern u16 score[2];
extern u8 score_dirty[2];
extern u8 st_broken[2], st_mice[2], st_fights[2];
extern u8 new_best;
extern u16 best[5];
void __fastcall__ add_score(u8 who, u8 pts);
void __fastcall__ sub_score(u8 who, u8 pts);

/* speeds in 1/256 px per frame and times in frames, set for 50 or 60 Hz at boot */
extern u16 k_vmax, k_acc, k_jump, k_grav, k_fall, k_mouse;
extern u8 t_atk, t_hit, t_stun, t_inv, t_short, t_wob;

/* the room, copied to RAM: same order as geo in art.py */
typedef struct {
    u8 np, ns;
    u8 x0[NP], x1[NP], y[NP];
    u8 sbx[32], sby[32], spl[32], smul[32];
} geo_t;
extern geo_t geo;
extern u8 rt_hop[NP * NP], rt_take[NP * NP], rt_land[NP * NP], rt_drop[NP * NP];
extern u8 attr_ram[64];
extern u8 slot_used[32];

/* cats: 0 MURIS, 1 MINKA */
extern u8 c;                    /* the cat being worked on */
#pragma zpsym("c")
extern u16 cat_x[2], cat_y[2];  /* centre and feet, 8.8 */
extern s16 cat_vx[2], cat_vy[2];
extern u8 cat_px[2], cat_fy[2]; /* the same in pixels */
extern u8 cat_dir[2];           /* 0 right, 1 left */
extern u8 cat_plat[2];          /* platform stood on, NONE in the air */
extern u8 cat_atk[2], cat_stun[2], cat_inv[2], cat_pad[2], cat_new[2];
extern u8 cat_frame[2];
void cats_reset(void);
void cats_update(void);
u8 __fastcall__ land_on(u8 px, u8 oldy, u8 newy);  /* platform crossed on the way down, or NONE */

/* objects on the shelves */
#define OB_GONE 0
#define OB_ON   1
#define OB_WOB  2
#define OB_FALL 3
extern u8 ob_state[NOBJ], ob_kind[NOBJ], ob_slot[NOBJ], ob_hp[NOBJ], ob_web[NOBJ];
extern u8 ob_px[NOBJ], ob_py[NOBJ];     /* centre, pixels */
extern u8 ob_dirty[NOBJ];
extern u8 ob_tiles, ob_pals;
extern const u8 obj_worth[6];
#define OBJ_PTS 20              /* any object: x1 low, x2 middle, x3 top shelves */
extern u8 ms_state[NMOUSE], ms_px[NMOUSE], ms_fy[NMOUSE], ms_dir[NMOUSE], ms_safe[NMOUSE];
#define MS_AWAY 0
#define MS_RUN  1
#define MS_DROP 2
#define MS_FLAT 3
extern u8 sp_state, sp_x, sp_y, sp_tgt;
#define SP_AWAY 0
#define SP_DOWN 1
#define SP_WEAVE 2
#define SP_UP 3
/* what pokes the cats in this room: the fish in the tub, the gnome in the drawer, the gas flame */
extern u8 fi_kind, fi_rim;      /* the top of its platform */
#define PK_FISH 0
#define PK_GNOME 1
#define PK_FIRE 2
#define PK_INVADER 3            /* a pixel creature out of the study's computer and printer */
#define PK_ALIEN 4              /* out of the sitting room's TV */
extern u8 fi_state, fi_x, fi_y, fi_lean;
extern u16 fi_t;
#define FI_AWAY 0
#define FI_BUBBLES 1            /* a warning */
#define FI_RISE 2
#define FI_UP 3
#define FI_DIVE 4
extern u8 fx_t[4], fx_x[4], fx_y[4], fx_type[4];
#define FX_HIT 0
#define FX_CRASH 1
#define FX_STAR 2
extern u8 pop_t[2], pop_x[2], pop_y[2], pop_txt[2][4];
void things_reset(void);
void things_update(void);
void things_upload(void);
void things_preload(void);
void __fastcall__ paw_at(u8 hx, u8 hy);
void __fastcall__ fx_add(u8 type, u8 x, u8 y);

void draw_all(void);
void __fastcall__ draw_guide(u8 t);         /* the mouse, the spider and the fish on the how-to page */
void __fastcall__ draw_cat(u8 x, u8 foot, u8 frm);  /* cat c, facing cat_dir[c] */

void screen_clear(void);
void __fastcall__ load_scene(u8 n);         /* CHR page: 0 title, 1 + room * 2 + day */
extern u8 ntbuf[32];

BANKED(2)
void ui_title(void);
void ui_title_frame(void);
void ui_menu(void);
u8 ui_menu_frame(void);                     /* 1 start, 2 back, 3 how to play */
void ui_guide(void);
u8 ui_guide_frame(void);                    /* 1 when done */
void ui_hud(void);
void __fastcall__ ui_notice(u8 id);         /* line under the clock; NONE clears it */
void ui_over(void);
void ui_over_frame(void);
BANKED_END

BANKED(3)
void poke_reset(void);
void poke(void);
void poke_draw(void);
void __fastcall__ poke_guide(u8 at);
void ai_reset(void);
void ai_think(void);                        /* sets cat_pad[c] */
BANKED_END
#endif
