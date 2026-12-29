/*
 * Tony E-Badge — LVGL v8 Round 240x240 UI, Pull-Down Status Shade & 8 Touch Games
 * Designed for BG02 (LJ733_MB_V1.5, ST7789P3, CST816D, PB7 ADKEY).
 * Preserves DonutCatDev's verified BG02 UPDATE (RCSP AE00) and soft power-off paths.
 */
#ifndef TONY_UI_H
#define TONY_UI_H

#include "audio_config.h"
#include "volume_node.h"
#include "tony_fitpro.h"
#include "tony_wallpapers.h"

extern void cpu_reset(void);
extern u8   get_vbat_percent(void);
extern u8   bt_rcsp_ble_conn_num(void);
extern int  lcd_drv_backlight_ctrl(u8 percent);

/* Forward hooks from lvgl_main.c */
static void update_open_cb(lv_event_t *e);
static void brightness_cb(lv_event_t *e);
static void ble_on(void);
static void ble_off(void);
static void bg02_request_power_off(void);

typedef enum {
    TONY_PAGE_GALLERY = 0,
    TONY_PAGE_MENU,
    TONY_PAGE_SHADE,
    TONY_PAGE_GAMES,
    TONY_PAGE_PLAY,
    TONY_PAGE_SLIDESHOW,
    TONY_PAGE_FLASHLIGHT,
    TONY_PAGE_LIGHT,
    TONY_PAGE_DELETE,
    TONY_PAGE_SETTINGS,
    TONY_PAGE_POWER,
    TONY_PAGE_FIND,
} tony_page_t;

static tony_page_t g_tpage = TONY_PAGE_GALLERY;
static tony_page_t g_thist[8];
static u8  g_thist_sp = 0;
static u8  g_tgallery_idx = 0;
static u8  g_tlamp_idx    = 0;
static u8  g_tgames_page  = 0;
static u8  g_tgame_id     = 0;
static u32 g_tavi_cursor  = 12;
static u32 g_tslide_ms    = 0;
static u8  g_tmedia_need_draw = 1;

static lv_obj_t *g_tscr_gal, *g_tscr_menu, *g_tscr_shade, *g_tscr_games, *g_tscr_play;
static lv_obj_t *g_tscr_light, *g_tscr_del, *g_tscr_set, *g_tscr_pwr, *g_tscr_find;
static lv_obj_t *g_tlbl_gal_rx, *g_tlbl_menu_clk, *g_tlbl_shade_clk, *g_tlbl_shade_info;
static lv_obj_t *g_tlbl_set_br, *g_tlbl_del_info, *g_tlbl_games_hdr, *g_tlbl_games_more;
static lv_obj_t *g_tbtn_games[4], *g_tlbl_games[4];
static lv_obj_t *g_tplay_score, *g_tplay_aux, *g_tplay_over;
static lv_obj_t *g_tspr[16]; /* recycled sprite pool for all 8 games (zero per-frame alloc) */

static void tony_fmt_clock(char *buf, int sz)
{
    u32 v = g_tony_clock_word;
    if (v) {
        u32 hh = (v >> 12) & 31;
        u32 mm = (v >> 6) & 63;
        snprintf(buf, sz, "%02u:%02u", hh, mm);
    } else {
        u32 mins = (timer_get_ms() / 60000UL) % 1440UL;
        snprintf(buf, sz, "%02u:%02u", (unsigned)(mins / 60), (unsigned)(mins % 60));
    }
}

static void tony_show_page_raw(tony_page_t p, u8 push_hist);
static void tony_draw_current_media(void);
static void tony_show_page(tony_page_t p) { tony_show_page_raw(p, 1); }
static void tony_go_back(void)
{
    if (g_thist_sp > 0) {
        tony_show_page_raw(g_thist[--g_thist_sp], 0);
    } else {
        tony_show_page_raw(TONY_PAGE_GALLERY, 0);
    }
}
static void tony_show_gallery(void)
{
    g_thist_sp = 0;
    tony_show_page_raw(TONY_PAGE_GALLERY, 0);
}
static void tony_show_settings(void) { tony_show_page_raw(TONY_PAGE_SETTINGS, 0); }

/* --- Lightweight 8-Game Engine (shared union < 512 bytes RAM) ------------ */
static u32 g_trng = 0x12345678UL;
static u32 tony_rand(void) { g_trng = g_trng * 1664525UL + 1013904223UL; return g_trng >> 16; }

typedef struct {
    int score, aux, over, started;
    int px, py, tx, ty, vx, vy;
    int bx, by, bvx, bvy;
    int x[8], y[8], v[8], f[8];
    u8  seq[16];
    int seq_len, step, show_idx, showing;
    u32 t0, t_last, t_next;
} tony_game_t;
static tony_game_t TG;

static void tony_spr_hide_all(void)
{
    for (int i = 0; i < 16; i++) {
        lv_obj_add_flag(g_tspr[i], LV_OBJ_FLAG_HIDDEN);
    }
}

static void tony_spr_box(int i, int x, int y, int w, int h, u32 hex, int rad)
{
    if (i < 0 || i >= 16) { return; }
    static u32 colors[16];
    static int radii[16];
    if (lv_obj_has_flag(g_tspr[i], LV_OBJ_FLAG_HIDDEN) ||
        colors[i] != hex || radii[i] != rad) {
        lv_obj_set_style_bg_color(g_tspr[i], lv_color_hex(hex), 0);
        lv_obj_set_style_radius(g_tspr[i], rad, 0);
        colors[i] = hex;
        radii[i] = rad;
        lv_obj_clear_flag(g_tspr[i], LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_set_pos(g_tspr[i], x, y);
    lv_obj_set_size(g_tspr[i], w, h);

}

static int shown_score, shown_aux;

static void tony_game_start(u8 id)
{
    shown_score = shown_aux = -1;
    g_tgame_id = id;
    memset(&TG, 0, sizeof(TG));
    TG.t0 = TG.t_last = timer_get_ms();
    tony_spr_hide_all();
    lv_obj_add_flag(g_tplay_over, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(g_tplay_aux, LV_OBJ_FLAG_HIDDEN);

    static const u32 bg_cols[8] = {
        0x071447, 0x173085, 0x0C1B33, 0x130F2E,
        0x0B1120, 0x090D1F, 0x102418, 0x060918
    };
    lv_obj_set_style_bg_color(g_tscr_play, lv_color_hex(bg_cols[id & 7]), 0);

    if (id == 0) { /* Balloon Pop */
        TG.aux = 60;
        for (int i = 0; i < 6; i++) {
            TG.x[i] = 44 + (int)(tony_rand() % 130);
            TG.y[i] = 220 + i * 32;
            TG.v[i] = 2 + (int)(tony_rand() % 3);
            TG.f[i] = (int)(tony_rand() % 6);
        }
    } else if (id == 1) { /* Tower Stack */
        TG.px = 120; TG.vx = 4; TG.py = 56; TG.tx = 120; TG.ty = 200;
        lv_obj_add_flag(g_tplay_aux, LV_OBJ_FLAG_HIDDEN);
    } else if (id == 2) { /* Flappy Dot */
        TG.py = 120; TG.vy = 0;
        TG.x[0] = 240; TG.y[0] = 110;
        TG.x[1] = 365; TG.y[1] = 130;
        lv_obj_add_flag(g_tplay_aux, LV_OBJ_FLAG_HIDDEN);
    } else if (id == 3) { /* Catch Stars */
        TG.px = TG.tx = 120; TG.aux = 3;
        for (int i = 0; i < 5; i++) {
            TG.x[i] = 46 + (int)(tony_rand() % 148);
            TG.y[i] = -i * 44;
            TG.v[i] = 3 + (i & 1);
            TG.f[i] = (tony_rand() % 4 == 0) ? 1 : 0; /* 1=bomb */
        }
    } else if (id == 4) { /* Color Ring (Simon) */
        TG.seq[0] = (u8)(tony_rand() & 3);
        TG.seq_len = 1; TG.showing = 1; TG.show_idx = -1; TG.t_next = TG.t0 + 400;
        lv_obj_add_flag(g_tplay_aux, LV_OBJ_FLAG_HIDDEN);
    } else if (id == 5) { /* Brick Breaker */
        TG.px = TG.tx = 120; TG.bx = 120; TG.by = 160; TG.bvx = 3; TG.bvy = -3;
        for (int i = 0; i < 8; i++) { TG.f[i] = 1; }
        lv_obj_add_flag(g_tplay_aux, LV_OBJ_FLAG_HIDDEN);
    } else if (id == 6) { /* Whack-a-Mole */
        TG.aux = 30; TG.bx = -1; TG.t_next = TG.t0 + 350;
    } else { /* Space Dodge */
        TG.px = TG.tx = 120; TG.py = TG.ty = 150;
        for (int i = 0; i < 6; i++) {
            TG.x[i] = 40 + (int)(tony_rand() % 160);
            TG.y[i] = -i * 40;
            TG.v[i] = 3 + (i % 3);
        }
        lv_obj_add_flag(g_tplay_aux, LV_OBJ_FLAG_HIDDEN);
    }
    tony_show_page(TONY_PAGE_PLAY);
}

static void tony_game_tick(void)
{
    if (g_tpage != TONY_PAGE_PLAY) { return; }
    u32 now = timer_get_ms();
    if (TG.over) {
        if (!lv_obj_has_flag(g_tplay_over, LV_OBJ_FLAG_HIDDEN)) { return; }
        lv_label_set_text_fmt(g_tplay_over, "Score: %d\nTap to replay", TG.score);
        lv_obj_clear_flag(g_tplay_over, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    static const u32 bcols[6] = {0xFF4D6D, 0x38BDF8, 0xFACC15, 0x4ADE80, 0xE879F9, 0xFB923C};

    if (g_tgame_id == 0) { /* Balloon Pop */
        int rem = 60 - (int)((now - TG.t0) / 1000UL);
        if (rem <= 0) { TG.over = 1; return; }
        TG.aux = rem;
        for (int i = 0; i < 6; i++) {
            TG.y[i] -= TG.v[i];
            if (TG.y[i] < -26) {
                TG.y[i] = 245;
                TG.x[i] = 44 + (int)(tony_rand() % 130);
                TG.f[i] = (int)(tony_rand() % 6);
            }
            tony_spr_box(i, TG.x[i] - 15, TG.y[i] - 18, 30, 36, bcols[TG.f[i] % 6], LV_RADIUS_CIRCLE);
        }
    } else if (g_tgame_id == 1) { /* Tower Stack */
        if (!TG.started) {
            TG.px += TG.vx;
            if (TG.px > 186 || TG.px < 54) { TG.vx = -TG.vx; }
        } else {
            TG.py += 9;
            if (TG.py >= TG.ty - 24) {
                int dx = TG.px - TG.tx;
                if (dx < 0) { dx = -dx; }
                if (dx > 30) { TG.over = 1; return; }
                TG.score++;
                TG.tx = TG.px;
                TG.py = 56;
                TG.started = 0;
                if (TG.vx > 0 && TG.vx < 8) { TG.vx++; }
                else if (TG.vx < 0 && TG.vx > -8) { TG.vx--; }
            }
        }
        tony_spr_box(0, TG.tx - 22, TG.ty, 44, 24, 0xD97706, 4);
        tony_spr_box(1, TG.px - 22, TG.py, 44, 24, 0xF59E0B, 4);
    } else if (g_tgame_id == 2) { /* Flappy Dot */
        if (TG.started) {
            TG.vy += 1; if (TG.vy > 7) { TG.vy = 7; }
            TG.py += TG.vy;
            if (TG.py < 14 || TG.py > 224) { TG.over = 1; return; }
            for (int i = 0; i < 2; i++) {
                TG.x[i] -= 3;
                if (TG.x[i] < -26) {
                    TG.x[i] = 246;
                    TG.y[i] = 74 + (int)(tony_rand() % 92);
                    TG.score++;
                }
                if (TG.x[i] < 92 && TG.x[i] + 24 > 72 &&
                    (TG.py < TG.y[i] - 32 || TG.py > TG.y[i] + 32)) {
                    TG.over = 1; return;
                }
            }
        }
        tony_spr_box(0, 72, TG.py - 10, 20, 20, 0xFACC15, LV_RADIUS_CIRCLE);
        for (int i = 0; i < 2; i++) {
            tony_spr_box(1 + i * 2, TG.x[i], 0, 24, TG.y[i] - 32, 0x22C55E, 2);
            tony_spr_box(2 + i * 2, TG.x[i], TG.y[i] + 32, 24, 240 - (TG.y[i] + 32), 0x22C55E, 2);
        }
    } else if (g_tgame_id == 3) { /* Catch Stars */
        TG.px += (TG.tx - TG.px) / 3;
        tony_spr_box(0, TG.px - 22, 184, 44, 12, 0x38BDF8, 6);
        for (int i = 0; i < 5; i++) {
            TG.y[i] += TG.v[i];
            if (TG.y[i] > 176 && TG.y[i] < 198 && TG.x[i] > TG.px - 26 && TG.x[i] < TG.px + 26) {
                if (TG.f[i]) { if (--TG.aux <= 0) { TG.over = 1; return; } }
                else { TG.score++; }
                TG.y[i] = -16; TG.x[i] = 46 + (int)(tony_rand() % 148); TG.f[i] = (tony_rand() % 4 == 0);
            } else if (TG.y[i] > 240) {
                TG.y[i] = -16; TG.x[i] = 46 + (int)(tony_rand() % 148); TG.f[i] = (tony_rand() % 4 == 0);
            }
            tony_spr_box(1 + i, TG.x[i] - 8, TG.y[i] - 8, 16, 16, TG.f[i] ? 0xEF4444 : 0xFACC15, LV_RADIUS_CIRCLE);
        }
    } else if (g_tgame_id == 4) { /* Color Ring */
        static const u32 qcol[4] = {0xEF4444, 0x3B82F6, 0x22C55E, 0xEAB308};
        static const u32 qdim[4] = {0x5C1919, 0x16305C, 0x104A24, 0x5C4805};
        if (TG.showing && now >= TG.t_next) {
            TG.show_idx++;
            if (TG.show_idx >= TG.seq_len) { TG.showing = 0; TG.bx = -1; TG.step = 0; }
            else { TG.bx = TG.seq[TG.show_idx]; TG.t_last = now + 380; TG.t_next = now + 560; }
        }
        int lit = (now <= TG.t_last) ? TG.bx : -1;
        tony_spr_box(0, 24,  24,  92, 92, lit == 0 ? qcol[0] : qdim[0], 14);
        tony_spr_box(1, 124, 24,  92, 92, lit == 1 ? qcol[1] : qdim[1], 14);
        tony_spr_box(2, 24,  124, 92, 92, lit == 2 ? qcol[2] : qdim[2], 14);
        tony_spr_box(3, 124, 124, 92, 92, lit == 3 ? qcol[3] : qdim[3], 14);
    } else if (g_tgame_id == 5) { /* Brick Breaker */
        TG.px += (TG.tx - TG.px) / 3;
        TG.bx += TG.bvx; TG.by += TG.bvy;
        if (TG.bx < 22 || TG.bx > 218) { TG.bvx = -TG.bvx; }
        if (TG.by < 22) { TG.bvy = -TG.bvy; }
        if (TG.by > 180 && TG.by < 194 && TG.bx > TG.px - 28 && TG.bx < TG.px + 28 && TG.bvy > 0) {
            TG.bvy = -TG.bvy;
        }
        if (TG.by > 234) { TG.over = 1; return; }
        int left = 0;
        for (int i = 0; i < 8; i++) {
            int r = i / 4, c = i % 4, rx = 44 + c * 39, ry = 48 + r * 20;
            if (TG.f[i]) {
                if (TG.bx > rx - 5 && TG.bx < rx + 39 && TG.by > ry - 5 && TG.by < ry + 19) {
                    TG.f[i] = 0; TG.bvy = -TG.bvy; TG.score += 10;
                } else {
                    left++;
                    tony_spr_box(2 + i, rx, ry, 34, 14, r ? 0x22C55E : 0xF97316, 4);
                }
            } else {
                lv_obj_add_flag(g_tspr[2 + i], LV_OBJ_FLAG_HIDDEN);
            }
        }
        if (!left) { TG.over = 1; return; }
        tony_spr_box(0, TG.px - 24, 186, 48, 10, 0x38BDF8, 5);
        tony_spr_box(1, TG.bx - 5, TG.by - 5, 10, 10, 0xFFFFFF, LV_RADIUS_CIRCLE);
    } else if (g_tgame_id == 6) { /* Whack-a-Mole */
        static const int mx[6] = {120, 170, 170, 120, 70, 70};
        static const int my[6] = {68,  97,  155, 184, 155, 97};
        int rem = 30 - (int)((now - TG.t0) / 1000UL);
        if (rem <= 0) { TG.over = 1; return; }
        TG.aux = rem;
        if (TG.bx >= 0 && now > TG.t_last) { TG.bx = -1; }
        if (TG.bx < 0 && now >= TG.t_next) {
            TG.bx = (int)(tony_rand() % 6);
            TG.t_last = now + 760;
            TG.t_next = TG.t_last + 220;
        }
        for (int i = 0; i < 6; i++) {
            tony_spr_box(i, mx[i] - 18, my[i] - 18, 36, 36, (TG.bx == i) ? 0xFACC15 : 0x06120B, LV_RADIUS_CIRCLE);
        }
    } else { /* Space Dodge */
        TG.px += (TG.tx - TG.px) / 3;
        TG.py += (TG.ty - TG.py) / 3;
        TG.score = (int)((now - TG.t0) / 250UL);
        tony_spr_box(0, TG.px - 8, TG.py - 8, 16, 16, 0x38BDF8, LV_RADIUS_CIRCLE);
        for (int i = 0; i < 6; i++) {
            TG.y[i] += TG.v[i];
            if (TG.y[i] > 246) { TG.y[i] = -12; TG.x[i] = 40 + (int)(tony_rand() % 160); }
            int dx = TG.x[i] - TG.px, dy = TG.y[i] - TG.py;
            if (dx * dx + dy * dy < 225) { TG.over = 1; return; }
            tony_spr_box(1 + i, TG.x[i] - 7, TG.y[i] - 7, 14, 14, 0xF97316, LV_RADIUS_CIRCLE);
        }
    }

    if (shown_score != TG.score) {
        shown_score = TG.score;
        lv_label_set_text_fmt(g_tplay_score, "%d", TG.score);
    }
    if (shown_aux == TG.aux) { return; }
    shown_aux = TG.aux;
    if (g_tgame_id == 0 || g_tgame_id == 6) {
        lv_label_set_text_fmt(g_tplay_aux, "%ds", TG.aux);
    } else if (g_tgame_id == 3) {
        lv_label_set_text_fmt(g_tplay_aux, "HP %d", TG.aux);
    }
}

static void tony_play_touch_cb(lv_event_t *e)
{
    lv_indev_t *in = lv_indev_get_act();
    if (!in) { return; }
    lv_point_t pt;
    lv_indev_get_point(in, &pt);
    if (TG.over) { tony_game_start(g_tgame_id); return; }

    if (g_tgame_id == 0) {
        for (int i = 0; i < 6; i++) {
            int dx = pt.x - TG.x[i], dy = pt.y - TG.y[i];
            if (dx * dx + dy * dy <= 784) {
                TG.score++;
                TG.y[i] = 248;
                TG.x[i] = 44 + (int)(tony_rand() % 130);
                break;
            }
        }
    } else if (g_tgame_id == 1) {
        TG.started = 1;
    } else if (g_tgame_id == 2) {
        TG.started = 1; TG.vy = -5;
    } else if (g_tgame_id == 3 || g_tgame_id == 5) {
        TG.tx = pt.x < 46 ? 46 : (pt.x > 194 ? 194 : pt.x);
    } else if (g_tgame_id == 4 && !TG.showing) {
        int q = (pt.x >= 120 ? 1 : 0) + (pt.y >= 120 ? 2 : 0);
        TG.bx = q; TG.t_last = timer_get_ms() + 200;
        if (q == TG.seq[TG.step]) {
            TG.step++;
            if (TG.step >= TG.seq_len) {
                TG.score++;
                if (TG.seq_len < 16) { TG.seq[TG.seq_len++] = (u8)(tony_rand() & 3); }
                TG.showing = 1; TG.show_idx = -1; TG.t_next = timer_get_ms() + 500;
            }
        } else { TG.over = 1; }
    } else if (g_tgame_id == 6 && TG.bx >= 0) {
        static const int mx[6] = {120, 170, 170, 120, 70, 70};
        static const int my[6] = {68,  97,  155, 184, 155, 97};
        int dx = pt.x - mx[TG.bx], dy = pt.y - my[TG.bx];
        if (dx * dx + dy * dy <= 900) {
            TG.score++; TG.bx = -1; TG.t_next = timer_get_ms() + 180;
        }
    } else if (g_tgame_id == 7) {
        TG.tx = pt.x < 44 ? 44 : (pt.x > 196 ? 196 : pt.x);
        TG.ty = pt.y < 44 ? 44 : (pt.y > 196 ? 196 : pt.y);
    }
    (void)e;
}

/* --- Gallery / Menu / Shade / Settings / Power Callbacks ----------------- */
static void tony_refresh_games_list(void)
{
    static const char *const gnames[8] = {
        "Balloon Pop", "Tower Stack", "Flappy Dot", "Catch Stars",
        "Color Ring",  "Brick Breaker", "Whack-a-Mole", "Space Dodge"
    };
    static const u32 gcols[8] = {
        0x38BDF8, 0xF59E0B, 0x22C55E, 0xA855F7,
        0xEC4899, 0xF97316, 0x84CC16, 0x06B6D4
    };
    lv_label_set_text_fmt(g_tlbl_games_hdr, "Games  %d/2", g_tgames_page + 1);
    for (int i = 0; i < 4; i++) {
        int idx = g_tgames_page * 4 + i;
        lv_label_set_text(g_tlbl_games[i], gnames[idx]);
        lv_obj_set_style_border_color(g_tbtn_games[i], lv_color_hex(gcols[idx]), 0);
    }
    lv_label_set_text(g_tlbl_games_more, g_tgames_page == 0 ? "More games >" : "< Back games");
}

static void tony_refresh_shade(void)
{
    char clk[16];
    tony_fmt_clock(clk, sizeof(clk));
    lv_label_set_text(g_tlbl_shade_clk, clk);
    lv_label_set_text_fmt(g_tlbl_shade_info,
        "Battery: %u%%%s\nBLE: %s\nNext: %u KiB | %u/6",
        (unsigned)get_vbat_percent(),
        get_charge_online_flag() ? " (Chg)" : "",
        bt_rcsp_ble_conn_num() ? "Connected" : "LJ733_V1_BadgeOK",
        (unsigned)(tony_media_free_bytes() / 1024UL),
        (unsigned)g_tony_dir.count);
}

/* The SDK refreshes again at the end of lv_timer_handler. The gallery
 * screen handles touch only, except while showing upload progress. */
int tony_gallery_owns_panel(void)
{
    return g_tscr_gal && lv_scr_act() == g_tscr_gal &&
           lv_obj_has_flag(g_tlbl_gal_rx, LV_OBJ_FLAG_HIDDEN);
}

static void tony_photo_pressed(lv_event_t *e)
{
    (void)e;
    photo_resume();
}

static void tony_photo_power_tick(void)
{
    u32 idle = lv_disp_get_inactive_time(NULL);
    if (g_tpage != TONY_PAGE_GALLERY || !tony_gallery_owns_panel() ||
        g_tmedia_need_draw || g_tony_rx_active || g_tony_media_dirty ||
        g_tony_find_active || g_tony_dbg_cmd || g_on_update_scr || g_badge_update_active ||
        idle < 1500 || (g_tgallery_idx >= TONY_BUILTIN_WP_COUNT &&
        (g_tgallery_idx >= TONY_BUILTIN_WP_COUNT + g_tony_dir.count ||
         g_tony_dir.items[g_tgallery_idx - TONY_BUILTIN_WP_COUNT].kind != 2))) {
        photo_resume();
        return;
    }
    if (!photo_clock_released && clock_unlock("ui_show") == 0) {
        photo_clock_released = 1;
    }
    /* Never brighten a deliberately dim setting. Only write on changes. */
    u8 cap = idle >= 10000 ? 10 : (idle >= 4000 ? 30 : 100);
    u8 level = g_bright_pct[g_bright_idx];
    if (level > cap && photo_dimmed != cap) {
        lcd_drv_backlight_ctrl(cap);
        photo_dimmed = cap;
    }
}

static u32 g_tavi_due;
static u32 g_tavi_period;

static u32 tony_avi_period_ms(const tony_media_item_t *it)
{
    /* Standard RIFF AVI starts with LIST hdrl, then avih.dwMicroSecPerFrame. */
    u8 h[12];
    if (it->len >= 36) {
        if (tzflash_read(h, sizeof(h), it->off + 24) < 0) { return 33; }
        if (memcmp(h, "avih", 4) == 0) {
            u32 us = h[8] | ((u32)h[9] << 8) | ((u32)h[10] << 16) | ((u32)h[11] << 24);
            if (us >= 33333 && us <= 1000000) { return (us + 500) / 1000; }
        }
    }
    return 33;
}

static void tony_draw_current_media(void)
{
    u8 total = (u8)(TONY_BUILTIN_WP_COUNT + g_tony_dir.count);
    u8 idx = (u8)(g_tgallery_idx % total);
    if (idx < TONY_BUILTIN_WP_COUNT) {
        tony_draw_mem_jpeg(g_tony_wp_data[idx], g_tony_wp_len[idx]);
    } else {
        const tony_media_item_t *it = &g_tony_dir.items[idx - TONY_BUILTIN_WP_COUNT];
        if (it->kind == 2) {
            tony_draw_flash_jpeg(it->off, it->len);
        } else if (it->kind == 1) {
            u32 now = timer_get_ms();
            if (g_tavi_cursor == 12) {
                g_tavi_period = tony_avi_period_ms(it);
                g_tavi_due = now;
            } else if ((int)(now - g_tavi_due) < 0) { return; }
            g_tavi_due += g_tavi_period;
            if ((int)(now - g_tavi_due) >= 0) { g_tavi_due = now + g_tavi_period; }
            u32 faddr = 0, flen = 0;
            if (tony_avi_next_frame(it, &g_tavi_cursor, &faddr, &flen) == 0) {
                tony_draw_flash_avi_frame(faddr, flen);
            }
        }
    }
}

extern int badge_volume_preview(void);
static lv_obj_t *g_volume_label, *g_delete_button;

static void tony_volume_update(int direction)
{
    int max = volume_ioc_get_max_level("Vol_SysTone");
    if (max <= 0) { lv_label_set_text(g_volume_label, "Sound N/A"); return; }
    int value = app_audio_get_volume(APP_AUDIO_STATE_WTONE);
    if (direction) { value += direction * ((max + 9) / 10); }
    if (value < 0) { value = 0; }
    if (value > max) { value = max; }
    if (direction) {
        app_audio_set_volume(APP_AUDIO_STATE_WTONE, value, 1);
        app_audio_set_mute_state(APP_AUDIO_STATE_WTONE, !value);
        if (value && badge_volume_preview() < 0) { tony_dbg_log("Tone unavailable"); }
    }
    lv_label_set_text_fmt(g_volume_label, "Vol %d%%", (value * 100 + max / 2) / max);
}

static void tony_volume_cb(lv_event_t *e)
{
    tony_volume_update(lv_event_get_user_data(e) ? 1 : -1);
}

static void tony_show_page_raw(tony_page_t p, u8 push_hist)
{
    photo_resume();
    if (g_tpage == TONY_PAGE_FLASHLIGHT && p != TONY_PAGE_FLASHLIGHT) {
        lcd_drv_backlight_ctrl(g_bright_pct[g_bright_idx]);
    }
    if (p == TONY_PAGE_GALLERY) { lv_disp_trig_activity(NULL); }
    if (push_hist && p != g_tpage && p != TONY_PAGE_GALLERY) {
        if (g_thist_sp < 8) { g_thist[g_thist_sp++] = g_tpage; }
    }
    if (p == TONY_PAGE_GALLERY) { g_thist_sp = 0; }
    g_tpage = p;
    g_tony_cur_page = (u8)p;
    tony_dbg_log("PAGE -> %u", (unsigned)p);
    g_tavi_cursor = 12;
    g_tslide_ms = timer_get_ms();
    if (p == TONY_PAGE_GALLERY || p == TONY_PAGE_SLIDESHOW) {
        lv_scr_load(g_tscr_gal);
        if (g_tony_rx_active) { g_tmedia_need_draw = 1; return; }
        lv_obj_add_flag(g_tlbl_gal_rx, LV_OBJ_FLAG_HIDDEN);
        g_tmedia_need_draw = 0;
        tony_draw_current_media();
    } else if (p == TONY_PAGE_MENU) {
        char clk[16]; tony_fmt_clock(clk, sizeof(clk));
        lv_label_set_text_fmt(g_tlbl_menu_clk, "Tony\nE-Badge\n%s", clk);
        lv_scr_load(g_tscr_menu);
    } else if (p == TONY_PAGE_SHADE) {
        tony_refresh_shade();
        lv_scr_load(g_tscr_shade);
    } else if (p == TONY_PAGE_GAMES) {
        tony_refresh_games_list();
        lv_scr_load(g_tscr_games);
    } else if (p == TONY_PAGE_PLAY) {
        lv_scr_load(g_tscr_play);
    } else if (p == TONY_PAGE_FLASHLIGHT) {
        lv_obj_set_style_bg_color(g_tscr_light, lv_color_white(), 0);
        lcd_drv_backlight_ctrl(100);
        lv_scr_load(g_tscr_light);
    } else if (p == TONY_PAGE_LIGHT) {
        static const u32 lcols[6] = {0xFFFFFF, 0xFF5E7E, 0x38BDF8, 0x4ADE80, 0xFACC15, 0xA855F7};
        lv_obj_set_style_bg_color(g_tscr_light, lv_color_hex(lcols[g_tlamp_idx % 6]), 0);
        lv_scr_load(g_tscr_light);
    } else if (p == TONY_PAGE_DELETE) {
        u32 idx = (u32)g_tgallery_idx - TONY_BUILTIN_WP_COUNT;
        lv_obj_add_flag(g_delete_button, LV_OBJ_FLAG_HIDDEN);
        if (!media_ready || media_readonly) {
            lv_label_set_text(g_tlbl_del_info, "Storage needs format\nReset media index?");
            lv_label_set_text(lv_obj_get_child(g_delete_button, 0), "Format");
            lv_obj_clear_flag(g_delete_button, LV_OBJ_FLAG_HIDDEN);
        } else if (idx >= g_tony_dir.count) {
            lv_label_set_text_fmt(g_tlbl_del_info, "Built-in image\nSwipe to your photo\n%u/6 stored", (unsigned)g_tony_dir.count);
        } else {
            const tony_media_item_t *it = &g_tony_dir.items[idx];
            lv_label_set_text_fmt(g_tlbl_del_info, "Delete %s %u?\n%u KiB | %u/6 stored",
                it->kind == 2 ? "photo" : "video", (unsigned)(idx + 1),
                (unsigned)(it->alloc / 1024), (unsigned)g_tony_dir.count);
            lv_label_set_text(lv_obj_get_child(g_delete_button, 0), "Delete");
            lv_obj_clear_flag(g_delete_button, LV_OBJ_FLAG_HIDDEN);
        }
        lv_scr_load(g_tscr_del);
    } else if (p == TONY_PAGE_SETTINGS) {
        lv_label_set_text_fmt(g_tlbl_set_br, "Brightness %d/%d", g_bright_idx + 1, BADGE_BRIGHT_STEPS);
        tony_volume_update(0);
        lv_scr_load(g_tscr_set);
    } else if (p == TONY_PAGE_POWER) {
        lv_scr_load(g_tscr_pwr);
    } else if (p == TONY_PAGE_FIND) {
        lv_scr_load(g_tscr_find);
        if (g_tony_find_active && app_audio_get_volume(APP_AUDIO_STATE_WTONE) > 0 &&
            !app_audio_get_mute_state(APP_AUDIO_STATE_WTONE)) {
            badge_volume_preview();
        }
    }
}

static void tony_open_update(lv_event_t *e)
{
    /* Switch cleanly from SuperBand BLE mode to DonutCatDev's verified RCSP OTA Update mode */
    if (badge_ble_battery_gate()) { return; }
    g_tony_superband_mode = 0;
    ble_off();
    update_open_cb(e);
}

static void tony_gal_gesture_cb(lv_event_t *e)
{
    lv_dir_t d = lv_indev_get_gesture_dir(lv_indev_get_act());
    u8 total = (u8)(TONY_BUILTIN_WP_COUNT + g_tony_dir.count);
    if (d == LV_DIR_BOTTOM) { tony_show_page(TONY_PAGE_SHADE); return; }
    if ((d == LV_DIR_LEFT || d == LV_DIR_RIGHT) && total > 1) {
        if (d == LV_DIR_LEFT) { g_tgallery_idx = (u8)((g_tgallery_idx + 1) % total); }
        else { g_tgallery_idx = (u8)((g_tgallery_idx + total - 1) % total); }
        g_tmedia_need_draw = 1;
        g_tavi_cursor = 12;
        return;
    }
    (void)e;
}
static void tony_gal_tap_cb(lv_event_t *e) { (void)e; tony_show_page(TONY_PAGE_MENU); }
static void tony_shade_cb(lv_event_t *e)
{
    if (e && lv_event_get_code(e) == LV_EVENT_GESTURE) {
        lv_dir_t d = lv_indev_get_gesture_dir(lv_indev_get_act());
        if (d != LV_DIR_TOP && d != LV_DIR_RIGHT) { return; }
    }
    tony_show_page(TONY_PAGE_GALLERY);
}
static void tony_back_gesture_cb(lv_event_t *e)
{
    (void)e;
    lv_dir_t d = lv_indev_get_gesture_dir(lv_indev_get_act());
    if (d != LV_DIR_RIGHT) { return; }
    tony_go_back();
}
static void tony_menu_btn_cb(lv_event_t *e)
{
    int idx = (int)(size_t)lv_event_get_user_data(e);
    switch (idx) {
    case 0: tony_show_page(TONY_PAGE_GAMES); break;
    case 1: tony_show_page(TONY_PAGE_SLIDESHOW); break;
    case 2: tony_show_page(TONY_PAGE_FLASHLIGHT); break;
    case 3: tony_show_page(TONY_PAGE_LIGHT); break;
    case 4: tony_show_page(TONY_PAGE_DELETE); break;
    case 5: tony_show_page(TONY_PAGE_SETTINGS); break;
    case 6: tony_open_update(e); break;
    case 7: tony_show_page(TONY_PAGE_POWER); break;
    default: tony_show_page(TONY_PAGE_GALLERY); break;
    }
}
static void tony_light_tap_cb(lv_event_t *e)
{
    (void)e;
    if (g_tpage == TONY_PAGE_LIGHT) {
        lv_point_t pt; lv_indev_get_point(lv_indev_get_act(), &pt);
        if (pt.x > 120) { g_tlamp_idx = (u8)((g_tlamp_idx + 1) % 6); tony_show_page(TONY_PAGE_LIGHT); return; }
    }
    tony_show_page(TONY_PAGE_MENU);
}
static void tony_game_pick_cb(lv_event_t *e)
{
    int slot = (int)(size_t)lv_event_get_user_data(e);
    tony_game_start((u8)(g_tgames_page * 4 + slot));
}
static void tony_game_more_cb(lv_event_t *e) { (void)e; g_tgames_page ^= 1; tony_refresh_games_list(); }
static void tony_del_ok_cb(lv_event_t *e)
{
    (void)e;
    if (!media_ready || media_readonly) {
        if (tony_media_reset() < 0) {
            lv_label_set_text(g_tlbl_del_info, "Format failed\nStorage busy or error");
            return;
        }
        g_tgallery_idx = 0;
        tony_show_page(TONY_PAGE_GALLERY);
        return;
    }
    if (g_tony_dir.count && g_tgallery_idx >= TONY_BUILTIN_WP_COUNT) {
        u32 up_idx = (u32)(g_tgallery_idx - TONY_BUILTIN_WP_COUNT);
        if (tony_media_delete(up_idx, 0) < 0) {
            lv_label_set_text(g_tlbl_del_info, "Not deleted\nStorage busy or error");
            return;
        }
        u8 total = (u8)(TONY_BUILTIN_WP_COUNT + g_tony_dir.count);
        if (g_tgallery_idx >= total) { g_tgallery_idx = 0; }
    }
    tony_show_page(TONY_PAGE_GALLERY);
}
static void tony_set_br_cb(lv_event_t *e)
{
    brightness_cb(e);
    lv_label_set_text_fmt(g_tlbl_set_br, "Brightness %d/%d", g_bright_idx + 1, BADGE_BRIGHT_STEPS);
}
static void tony_pwr_restart_cb(lv_event_t *e) { (void)e; ble_off(); cpu_reset(); }
static void tony_pwr_off_cb(lv_event_t *e)     { (void)e; bg02_request_power_off(); }
static void tony_back_menu_cb(lv_event_t *e)   { (void)e; tony_go_back(); }

static void tony_ui_timer_cb(lv_timer_t *t)
{
    (void)t;
    if (g_on_update_scr || g_charge_active || g_warn_active || g_badge_locked) { return; }

    /* Handle remote BLE Debug Console commands safely inside LVGL task */
    if (g_tony_dbg_cmd) {
        u8 cmd = g_tony_dbg_cmd;
        g_tony_dbg_cmd = 0;
        if (cmd == 1) {
            tony_open_update(NULL);
            return;
        } else if (cmd == 2) {
            ble_off();
            cpu_reset();
            return;
        } else if (cmd == 3) {
            if (tony_media_reset() < 0) {
                tony_dbg_log("ERR: clear failed (busy or flash error)");
                return;
            }
            tony_dbg_log("OK: media cleared");
            g_tgallery_idx = 0;
            tony_show_page(TONY_PAGE_GALLERY);
            return;
        } else if (cmd == 4) {
            lv_mem_monitor_t m;
            lv_mem_monitor(&m);
            tony_dbg_log("STAT BAT=%u%%(%umV) LV=%uB/%u%% MEDIA=%u/%u FREE=%uK",
                (unsigned)get_vbat_percent(), (unsigned)get_vbat_value(),
                (unsigned)m.free_size, (unsigned)m.used_pct,
                (unsigned)g_tony_dir.count, (unsigned)TONY_MAX_ITEMS,
                (unsigned)(tony_media_free_bytes() / 1024UL));
        } else if (cmd >= 10 && cmd <= 21) {
            tony_show_page((tony_page_t)(cmd - 10));
            return;
        }
    }

    /* Handle SuperBand Find equipment */
    if (g_tony_find_active && g_tpage != TONY_PAGE_FIND) {
        tony_show_page(TONY_PAGE_FIND);
        return;
    } else if (!g_tony_find_active && g_tpage == TONY_PAGE_FIND) {
        tony_show_page(TONY_PAGE_GALLERY);
        return;
    }

    /* Handle completed SuperBand photo/video upload */
    if (g_tony_media_dirty) {
        g_tony_media_dirty = 0;
        if (g_tony_dir.count) { g_tgallery_idx = (u8)(TONY_BUILTIN_WP_COUNT + g_tony_dir.count - 1); }
        tony_show_page(TONY_PAGE_GALLERY);
    }

    /* Show upload progress overlay if SuperBand is pushing a file */
    if (g_tony_rx_active && g_tony_rx_expected) {
        u32 pct = (g_tony_rx_used * 100UL) / g_tony_rx_expected;
        lv_label_set_text_fmt(g_tlbl_gal_rx, "SuperBand %u%%", (unsigned)pct);
        lv_obj_clear_flag(g_tlbl_gal_rx, LV_OBJ_FLAG_HIDDEN);
        return;
    } else if (!lv_obj_has_flag(g_tlbl_gal_rx, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_add_flag(g_tlbl_gal_rx, LV_OBJ_FLAG_HIDDEN);
        g_tmedia_need_draw = 1;
    }

    if (g_tpage == TONY_PAGE_PLAY) {
        tony_game_tick();
        return;
    }

    if (g_tpage == TONY_PAGE_SHADE) {
        static u32 s_shade_ms = 0;
        u32 now = timer_get_ms();
        if (now - s_shade_ms >= 1000UL) {
            s_shade_ms = now;
            tony_refresh_shade();
        }
        return;
    }

    if (g_tpage == TONY_PAGE_GALLERY || g_tpage == TONY_PAGE_SLIDESHOW) {
        u8 total = (u8)(TONY_BUILTIN_WP_COUNT + g_tony_dir.count);
        if (g_tpage == TONY_PAGE_SLIDESHOW && total > 1 &&
            timer_get_ms() - g_tslide_ms >= 3000UL) {
            g_tslide_ms = timer_get_ms();
            g_tgallery_idx = (u8)((g_tgallery_idx + 1) % total);
            g_tmedia_need_draw = 1;
            g_tavi_cursor = 12;
        }
        if (!tony_gallery_owns_panel()) { return; }
        u8 idx = (u8)(g_tgallery_idx % total);
        if (g_tmedia_need_draw || (idx >= TONY_BUILTIN_WP_COUNT &&
            g_tony_dir.items[idx - TONY_BUILTIN_WP_COUNT].kind == 1)) {
            g_tmedia_need_draw = 0;
            tony_draw_current_media();
        }
    }
}

static lv_obj_t *tony_mk_blur_bg(lv_obj_t *parent)
{
    lv_obj_t *img = lv_img_create(parent);
    lv_img_set_src(img, &g_tony_blur_dsc);
    lv_img_set_zoom(img, 1536); /* 40x40 * 6 = 240x240 pre-blurred frosted glass */
    lv_img_set_antialias(img, false); /* 4x faster render on CPU (source is already 2-pass blurred) */
    lv_obj_center(img);
    lv_obj_add_flag(img, LV_OBJ_FLAG_GESTURE_BUBBLE);
    return img;
}

static lv_obj_t *tony_mk_pill(lv_obj_t *parent, int y, int w, int h, u32 bg, const char *txt, lv_event_cb_t cb, void *ud)
{
    lv_obj_t *b = lv_btn_create(parent);
    lv_obj_set_size(b, w, h);
    lv_obj_align(b, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_set_style_bg_color(b, lv_color_hex(bg), 0);
    lv_obj_set_style_radius(b, h / 2, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_outline_width(b, 0, 0);
    lv_obj_add_flag(b, LV_OBJ_FLAG_GESTURE_BUBBLE);
    if (cb) { lv_obj_add_event_cb(b, cb, LV_EVENT_SHORT_CLICKED, ud); }
    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_center(l);
    return b;
}

static void tony_ui_build(void)
{
    tony_media_init();

    /* 1. Gallery / Home screen (solid opaque black so LVGL never flushes uninitialized snow) */
    g_tscr_gal = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_gal, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(g_tscr_gal, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(g_tscr_gal, lv_color_black(), 0);
    lv_obj_add_event_cb(g_tscr_gal, tony_photo_pressed, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(g_tscr_gal, tony_gal_gesture_cb, LV_EVENT_GESTURE, NULL);
    lv_obj_add_event_cb(g_tscr_gal, tony_gal_tap_cb, LV_EVENT_SHORT_CLICKED, NULL);
    g_tlbl_gal_rx = lv_label_create(g_tscr_gal);
    lv_obj_set_style_text_color(g_tlbl_gal_rx, lv_color_white(), 0);
    lv_obj_set_style_bg_color(g_tlbl_gal_rx, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(g_tlbl_gal_rx, LV_OPA_70, 0);
    lv_obj_set_style_pad_all(g_tlbl_gal_rx, 6, 0);
    lv_obj_set_style_radius(g_tlbl_gal_rx, 10, 0);
    lv_obj_align(g_tlbl_gal_rx, LV_ALIGN_BOTTOM_MID, 0, -24);
    lv_obj_add_flag(g_tlbl_gal_rx, LV_OBJ_FLAG_HIDDEN);

    /* 2. Radial Menu screen (frosted blurred wallpaper backdrop + 8 circular icons, swipe right = Back) */
    g_tscr_menu = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_menu, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(g_tscr_menu, lv_color_hex(0x0A1024), 0);
    lv_obj_add_event_cb(g_tscr_menu, tony_back_gesture_cb, LV_EVENT_GESTURE, NULL);
    tony_mk_blur_bg(g_tscr_menu);
    lv_obj_t *ctr = lv_btn_create(g_tscr_menu);
    lv_obj_set_size(ctr, 84, 84);
    lv_obj_center(ctr);
    lv_obj_set_style_radius(ctr, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(ctr, lv_color_hex(0x16213E), 0);
    lv_obj_set_style_shadow_width(ctr, 0, 0);
    lv_obj_set_style_border_width(ctr, 1, 0);
    lv_obj_set_style_border_color(ctr, lv_color_hex(0x38BDF8), 0);
    lv_obj_add_flag(ctr, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(ctr, tony_menu_btn_cb, LV_EVENT_SHORT_CLICKED, (void *)99);
    g_tlbl_menu_clk = lv_label_create(ctr);
    lv_obj_set_style_text_align(g_tlbl_menu_clk, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(g_tlbl_menu_clk, lv_color_white(), 0);
    lv_obj_center(g_tlbl_menu_clk);

    static const int rx[8] = {  0,  58,  82,  58,   0, -58, -82, -58 };
    static const int ry[8] = {-82, -58,   0,  58,  82,  58,   0, -58 };
    static const u32 rcol[8] = {0xEC4899, 0xFA9448, 0x16B6BC, 0xE9AD35, 0xEF5664, 0x7365ED, 0x38AE82, 0x64748B};
    static const char *const rsym[8] = {
        "GAME", LV_SYMBOL_IMAGE, LV_SYMBOL_CHARGE, LV_SYMBOL_EYE_OPEN,
        LV_SYMBOL_TRASH, LV_SYMBOL_SETTINGS, LV_SYMBOL_DOWNLOAD, LV_SYMBOL_POWER
    };
    for (int i = 0; i < 8; i++) {
        lv_obj_t *b = lv_btn_create(g_tscr_menu);
        lv_obj_set_size(b, 46, 46);
        lv_obj_align(b, LV_ALIGN_CENTER, rx[i], ry[i]);
        lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(b, lv_color_hex(rcol[i]), 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_add_flag(b, LV_OBJ_FLAG_GESTURE_BUBBLE);
        lv_obj_add_event_cb(b, tony_menu_btn_cb, LV_EVENT_SHORT_CLICKED, (void *)(size_t)i);
        lv_obj_t *l = lv_label_create(b);
        lv_label_set_text(l, rsym[i]);
        lv_obj_center(l);
    }

    /* 3. Pull-Down Status / Notification Shade */
    g_tscr_shade = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_shade, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(g_tscr_shade, lv_color_hex(0x0B132B), 0);
    lv_obj_add_event_cb(g_tscr_shade, tony_shade_cb, LV_EVENT_GESTURE, NULL);
    tony_mk_blur_bg(g_tscr_shade);
    g_tlbl_shade_clk = lv_label_create(g_tscr_shade);
    lv_obj_set_style_text_color(g_tlbl_shade_clk, lv_color_hex(0x7DD3FC), 0);
    lv_obj_align(g_tlbl_shade_clk, LV_ALIGN_TOP_MID, 0, 22);
    g_tlbl_shade_info = lv_label_create(g_tscr_shade);
    lv_obj_set_style_text_color(g_tlbl_shade_info, lv_color_white(), 0);
    lv_obj_set_style_text_align(g_tlbl_shade_info, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(g_tlbl_shade_info, LV_ALIGN_TOP_MID, 0, 56);
    tony_mk_pill(g_tscr_shade, 128, 136, 30, 0x38AE82, "Update", tony_open_update, NULL);
    tony_mk_pill(g_tscr_shade, 166, 136, 30, 0x334155, "Close",  tony_shade_cb, NULL);

    /* 4. Games Menu (2 pages x 4 games) */
    g_tscr_games = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_games, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(g_tscr_games, lv_color_hex(0x0A1024), 0);
    tony_mk_blur_bg(g_tscr_games);
    g_tlbl_games_hdr = lv_label_create(g_tscr_games);
    lv_obj_set_style_text_color(g_tlbl_games_hdr, lv_color_hex(0xF472B6), 0);
    lv_obj_align(g_tlbl_games_hdr, LV_ALIGN_TOP_MID, 0, 18);
    for (int i = 0; i < 4; i++) {
        g_tbtn_games[i] = lv_btn_create(g_tscr_games);
        lv_obj_set_size(g_tbtn_games[i], 158, 28);
        lv_obj_align(g_tbtn_games[i], LV_ALIGN_TOP_MID, 0, 44 + i * 34);
        lv_obj_set_style_bg_color(g_tbtn_games[i], lv_color_hex(0x16213E), 0);
        lv_obj_set_style_border_width(g_tbtn_games[i], 2, 0);
        lv_obj_set_style_radius(g_tbtn_games[i], 14, 0);
        lv_obj_add_event_cb(g_tbtn_games[i], tony_game_pick_cb, LV_EVENT_SHORT_CLICKED, (void *)(size_t)i);
        g_tlbl_games[i] = lv_label_create(g_tbtn_games[i]);
        lv_obj_center(g_tlbl_games[i]);
    }
    lv_obj_t *mb = tony_mk_pill(g_tscr_games, 184, 128, 28, 0x334155, "More games >", tony_game_more_cb, NULL);
    g_tlbl_games_more = lv_obj_get_child(mb, 0);

    /* 5. Game Play screen (16 recycled sprites + score/timer/gameover) */
    g_tscr_play = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_play, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(g_tscr_play, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(g_tscr_play, tony_play_touch_cb, LV_EVENT_PRESSED, NULL);
    for (int i = 0; i < 16; i++) {
        g_tspr[i] = lv_obj_create(g_tscr_play);
        lv_obj_clear_flag(g_tspr[i], LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_border_width(g_tspr[i], 0, 0);
        lv_obj_add_flag(g_tspr[i], LV_OBJ_FLAG_HIDDEN);
    }
    g_tplay_score = lv_label_create(g_tscr_play);
    lv_obj_set_style_text_color(g_tplay_score, lv_color_white(), 0);
    lv_obj_align(g_tplay_score, LV_ALIGN_TOP_MID, -28, 16);
    g_tplay_aux = lv_label_create(g_tscr_play);
    lv_obj_set_style_text_color(g_tplay_aux, lv_color_hex(0x7DD3FC), 0);
    lv_obj_align(g_tplay_aux, LV_ALIGN_TOP_MID, 28, 16);
    g_tplay_over = lv_label_create(g_tscr_play);
    lv_obj_set_style_text_color(g_tplay_over, lv_color_hex(0xFCA5A5), 0);
    lv_obj_set_style_bg_color(g_tplay_over, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(g_tplay_over, LV_OPA_80, 0);
    lv_obj_set_style_pad_all(g_tplay_over, 10, 0);
    lv_obj_set_style_radius(g_tplay_over, 12, 0);
    lv_obj_set_style_text_align(g_tplay_over, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(g_tplay_over);
    lv_obj_add_flag(g_tplay_over, LV_OBJ_FLAG_HIDDEN);

    /* 6. Flashlight / Light screen */
    g_tscr_light = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_light, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(g_tscr_light, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(g_tscr_light, tony_light_tap_cb, LV_EVENT_SHORT_CLICKED, NULL);

    /* 7. Delete screen */
    g_tscr_del = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_del, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(g_tscr_del, lv_color_hex(0x0A1024), 0);
    tony_mk_blur_bg(g_tscr_del);
    g_tlbl_del_info = lv_label_create(g_tscr_del);
    lv_obj_set_style_text_color(g_tlbl_del_info, lv_color_white(), 0);
    lv_obj_set_style_text_align(g_tlbl_del_info, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(g_tlbl_del_info, LV_ALIGN_TOP_MID, 0, 52);
    g_delete_button = tony_mk_pill(g_tscr_del, 108, 136, 34, 0xEF4444, "Delete", tony_del_ok_cb, NULL);
    tony_mk_pill(g_tscr_del, 154, 136, 34, 0x334155, "Cancel", tony_back_menu_cb, NULL);

    /* 8. Settings screen */
    g_tscr_set = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_set, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(g_tscr_set, lv_color_hex(0x0A1024), 0);
    tony_mk_blur_bg(g_tscr_set);
    lv_obj_t *sh = lv_label_create(g_tscr_set);
    lv_obj_set_style_text_color(sh, lv_color_hex(0x7DD3FC), 0);
    lv_label_set_text(sh, "Tony E-Badge");
    lv_obj_align(sh, LV_ALIGN_TOP_MID, 0, 14);
    lv_obj_t *brb = tony_mk_pill(g_tscr_set, 37, 150, 32, 0x1E293B, "Brightness", tony_set_br_cb, NULL);
    g_tlbl_set_br = lv_obj_get_child(brb, 0);
    lv_obj_t *minus = tony_mk_pill(g_tscr_set, 75, 48, 36, 0x334155, "-", tony_volume_cb, NULL);
    lv_obj_t *plus = tony_mk_pill(g_tscr_set, 75, 48, 36, 0x334155, "+", tony_volume_cb, (void *)1);
    lv_obj_set_x(minus, -70);
    lv_obj_set_x(plus, 70);
    g_volume_label = lv_label_create(g_tscr_set);
    lv_obj_set_style_text_color(g_volume_label, lv_color_white(), 0);
    lv_obj_align(g_volume_label, LV_ALIGN_TOP_MID, 0, 84);
    tony_mk_pill(g_tscr_set, 117, 156, 32, 0x38AE82, "Update (OTA)", tony_open_update, NULL);
    tony_mk_pill(g_tscr_set, 155, 146, 30, 0xEF4444, "Power", tony_menu_btn_cb, (void *)7);
    tony_mk_pill(g_tscr_set, 191, 108, 30, 0x334155, "< Back", tony_back_menu_cb, NULL);

    /* 9. Power screen (Restart + Power Off + Cancel) */
    g_tscr_pwr = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_pwr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(g_tscr_pwr, lv_color_hex(0x0A1024), 0);
    tony_mk_blur_bg(g_tscr_pwr);
    lv_obj_t *ph = lv_label_create(g_tscr_pwr);
    lv_obj_set_style_text_color(ph, lv_color_white(), 0);
    lv_label_set_text(ph, "Power");
    lv_obj_align(ph, LV_ALIGN_TOP_MID, 0, 32);
    tony_mk_pill(g_tscr_pwr, 72,  144, 36, 0xF59E0B, "Restart",   tony_pwr_restart_cb, NULL);
    tony_mk_pill(g_tscr_pwr, 120, 144, 36, 0xEF4444, "Power Off", tony_pwr_off_cb, NULL);
    tony_mk_pill(g_tscr_pwr, 172, 116, 30, 0x334155, "Cancel",    tony_back_menu_cb, NULL);

    /* 10. Find equipment screen */
    g_tscr_find = lv_obj_create(NULL);
    lv_obj_clear_flag(g_tscr_find, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(g_tscr_find, lv_color_hex(0x0C2D48), 0);
    lv_obj_t *fl = lv_label_create(g_tscr_find);
    lv_obj_set_style_text_color(fl, lv_color_white(), 0);
    lv_obj_set_style_text_align(fl, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(fl, "Find equipment\n\nTony E-Badge\nBG02");
    lv_obj_center(fl);

    lv_obj_add_event_cb(g_tscr_games, tony_back_gesture_cb, LV_EVENT_GESTURE, NULL);
    lv_obj_add_event_cb(g_tscr_play,  tony_back_gesture_cb, LV_EVENT_GESTURE, NULL);
    lv_obj_add_event_cb(g_tscr_light, tony_back_gesture_cb, LV_EVENT_GESTURE, NULL);
    lv_obj_add_event_cb(g_tscr_del,   tony_back_gesture_cb, LV_EVENT_GESTURE, NULL);
    lv_obj_add_event_cb(g_tscr_set,   tony_back_gesture_cb, LV_EVENT_GESTURE, NULL);
    lv_obj_add_event_cb(g_tscr_pwr,   tony_back_gesture_cb, LV_EVENT_GESTURE, NULL);
    lv_obj_add_event_cb(g_tscr_find,  tony_back_gesture_cb, LV_EVENT_GESTURE, NULL);
    for (int i = 0; i < 4; i++) {
        lv_obj_set_style_shadow_width(g_tbtn_games[i], 0, 0);
        lv_obj_add_flag(g_tbtn_games[i], LV_OBJ_FLAG_GESTURE_BUBBLE);
    }

    lv_timer_create(tony_ui_timer_cb, 33, NULL);
    tony_show_page(TONY_PAGE_GALLERY);
}

#endif /* TONY_UI_H */
