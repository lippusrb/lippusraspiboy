#include "lippus.h"
#include "lippus/sfx.h"

#include "sprites.h"

/* Galleria subacquea, in orizzontale.
   La fiocina parte dal basso e sale: colpisce il bersaglio piu' basso
   sulla colonna. Sinistra e destra mirano, A spara.
   99 secondi. A 7000 i bersagli accelerano. A 18000 c'e' una partita omaggio. */

#define SUB 16
#define FISH_N 6
#define POP_N 4
#define SCORE_N 20
#define RECORD_NAME "SHARK"

#define KIND_NONE 0
#define KIND_SHARK 1
#define KIND_SWORD 2
#define KIND_OCTO 3
#define KIND_DIVER 4

#define PH_SWIM 0
#define PH_CLIMB 1
#define PH_ARC 2
#define PH_HIDE 3

#define ST_ATTRACT 0
#define ST_READY 1
#define ST_PLAY 2
#define ST_OVER 3
#define ST_NAME 4

#define COL_INK LIPPUS_RGB(232, 244, 236)
#define COL_DIM LIPPUS_RGB(150, 196, 168)
#define COL_SIGHT LIPPUS_RGB(96, 196, 255)
#define COL_BAD LIPPUS_RGB(255, 96, 72)
#define COL_PANEL LIPPUS_RGB(4, 18, 14)

static const lippus_note_t k_replay_tune[] = {
    {523, 80}, {659, 80}, {784, 120}, {1046, 180},
};

typedef struct {
    int kind;
    int x;
    int y;
    int dir;
    int cruise;
    int phase;
    int timer;
    int arc;
} fish_t;

typedef struct {
    int x;
    int y;
    int t;
    uint16_t color;
    char text[8];
} pop_t;

typedef struct {
    char name[3];
    int score;
} score_t;

static fish_t g_fish[FISH_N];
static pop_t g_pop[POP_N];
static score_t g_scores[SCORE_N];
static char g_rec[LIPPUS_RECORD_MAX];
static char g_initials[3];

static int g_w;
static int g_h;
static int g_state;
static int g_timer;
static int g_frame;
static int g_score;
static int g_peak;
static int g_hi;
static int g_time;
static int g_tick;
static int g_aim;
static int g_aim_hold;
static int g_sweep;
static int g_spear_on;
static int g_spear_x;
static int g_spear_y;
static int g_paused;
static int g_replay;
static int g_replay_used;
static int g_fast_snd;
static int g_diver_wait;
static int g_spawn_div;
static int g_score_n;
static int g_rank;
static int g_name_i;
static int g_letter_hold;
static int g_attract_page;
static int g_attract_t;
static uint32_t g_rng = 0xB1EE78u;

static unsigned rnd(void) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return g_rng >> 16;
}

static int fast(void) {
    return g_score >= 7000;
}

static int cruise_of(int base) {
    if (fast()) {
        return base + base / 2;
    }
    return base;
}

static void format_5(char *dst, int v) {
    int i;
    if (v < 0) {
        v = 0;
    }
    if (v > 99999) {
        v = 99999;
    }
    for (i = 4; i >= 0; i--) {
        dst[i] = (char)('0' + (v % 10));
        v /= 10;
    }
    dst[5] = 0;
}

static void format_u(char *dst, unsigned v) {
    char tmp[8];
    int n = 0;
    int i;
    if (v == 0) {
        dst[0] = '0';
        dst[1] = 0;
        return;
    }
    while (v > 0 && n < 7) {
        tmp[n++] = (char)('0' + (v % 10));
        v /= 10;
    }
    for (i = 0; i < n; i++) {
        dst[i] = tmp[n - 1 - i];
    }
    dst[n] = 0;
}

static void center(int y, const char *s, uint16_t color) {
    int x = (g_w - gfx_text_width(s, 1)) / 2;
    gfx_text(x, y, s, color, 1);
}

static const uint16_t *fish_sprite(const fish_t *f, int *w, int *h) {
    int wag = (g_frame >> 3) & 1;
    int left = f->dir < 0;
    if (f->kind == KIND_SHARK) {
        /* In basso e' lo squalo orizzontale. Sul bordo e in alto
           usa la sagoma in diagonale, quella da 500 punti. */
        if (f->phase == PH_CLIMB || f->phase == PH_ARC) {
            *w = DIAG_A_W;
            *h = DIAG_A_H;
            if (left) {
                return wag ? k_diag_b_l : k_diag_a_l;
            }
            return wag ? k_diag_b : k_diag_a;
        }
        *w = SHARK_A_W;
        *h = SHARK_A_H;
        if (left) {
            return wag ? k_shark_b_l : k_shark_a_l;
        }
        return wag ? k_shark_b : k_shark_a;
    }
    if (f->kind == KIND_SWORD) {
        *w = SWORD_A_W;
        *h = SWORD_A_H;
        if (left) {
            return wag ? k_sword_b_l : k_sword_a_l;
        }
        return wag ? k_sword_b : k_sword_a;
    }
    if (f->kind == KIND_DIVER) {
        *w = DIVER_A_W;
        *h = DIVER_A_H;
        if (left) {
            return wag ? k_diver_b_l : k_diver_a_l;
        }
        return wag ? k_diver_b : k_diver_a;
    }
    *w = OCTO_A_W;
    *h = OCTO_A_H;
    return wag ? k_octo_b : k_octo_a;
}

static int fish_points(const fish_t *f) {
    if (f->kind == KIND_SWORD) {
        return 200;
    }
    if (f->kind == KIND_OCTO) {
        return 400;
    }
    if (f->kind == KIND_DIVER) {
        return -500;
    }
    if (f->y < 86) {
        return 500;
    }
    return 300;
}

static void popup(int x, int y, int pts) {
    int i;
    pop_t *p = 0;
    for (i = 0; i < POP_N; i++) {
        if (g_pop[i].t <= 0) {
            p = &g_pop[i];
            break;
        }
    }
    if (!p) {
        p = &g_pop[0];
    }
    p->x = x;
    p->y = y;
    p->t = 36;
    if (pts < 0) {
        p->color = COL_BAD;
        p->text[0] = '-';
        p->text[1] = '5';
        p->text[2] = '0';
        p->text[3] = '0';
        p->text[4] = 0;
    } else {
        p->color = COL_INK;
        format_u(p->text, (unsigned)pts);
    }
}

static void note_score(int pts) {
    if (pts < 0) {
        g_score += pts;
        if (g_score < 0) {
            g_score = 0;
        }
        sfx_sweep(1, SND_SQUARE, 240, 70, 170, 220);
    } else {
        g_score += pts;
        if (g_score > 99999) {
            g_score = 99999;
        }
        snd_voice(1, SND_SQUARE, (unsigned)(220 + pts), 150, 90);
        if (!g_fast_snd && g_score >= 7000) {
            g_fast_snd = 1;
            sfx_sweep(2, SND_TRIANGLE, 220, 880, 120, 360);
        }
        if (!g_replay && !g_replay_used && g_score >= 18000) {
            g_replay = 1;
            snd_tune(2, SND_TRIANGLE, 150, k_replay_tune, 4);
        }
    }
    if (g_score > g_peak) {
        g_peak = g_score;
    }
    if (g_peak > g_hi) {
        g_hi = g_peak;
    }
}

static void clear_fish(void) {
    int i;
    for (i = 0; i < FISH_N; i++) {
        g_fish[i].kind = KIND_NONE;
    }
    for (i = 0; i < POP_N; i++) {
        g_pop[i].t = 0;
    }
}

static fish_t *slot_new(void) {
    int i;
    for (i = 0; i < FISH_N; i++) {
        if (g_fish[i].kind == KIND_NONE) {
            return &g_fish[i];
        }
    }
    return 0;
}

static int count_kind(int kind) {
    int i;
    int n = 0;
    for (i = 0; i < FISH_N; i++) {
        if (g_fish[i].kind == kind) {
            n++;
        }
    }
    return n;
}

static void spawn_shark(void) {
    fish_t *f = slot_new();
    int dir = (rnd() & 1) ? 1 : -1;
    if (!f) {
        return;
    }
    f->kind = KIND_SHARK;
    f->dir = dir;
    f->arc = (rnd() & 1) ? 1 : 0;
    f->timer = 0;
    if ((rnd() % 5) == 0) {
        f->phase = PH_ARC;
        f->y = 42 + (int)(rnd() % 14);
        f->cruise = 40;
        f->x = dir > 0 ? -SHARK_A_W * SUB : g_w * SUB;
    } else {
        f->phase = PH_SWIM;
        f->y = 158 + (int)(rnd() % 26);
        f->cruise = 20;
        f->x = dir > 0 ? -SHARK_A_W * SUB : g_w * SUB;
    }
}

static void spawn_sword(void) {
    fish_t *f = slot_new();
    int dir = (rnd() & 1) ? 1 : -1;
    if (!f) {
        return;
    }
    f->kind = KIND_SWORD;
    f->phase = PH_SWIM;
    f->dir = dir;
    f->cruise = 11;
    f->arc = 0;
    f->y = 108 + (int)(rnd() % 22);
    f->timer = 36 + (int)(rnd() % 40);
    f->x = dir > 0 ? -SWORD_A_W * SUB : g_w * SUB;
}

static void spawn_octo(void) {
    fish_t *f = slot_new();
    if (!f) {
        return;
    }
    f->kind = KIND_OCTO;
    f->phase = PH_SWIM;
    f->dir = 1;
    f->cruise = 0;
    f->arc = 0;
    f->x = (28 + (int)(rnd() % (unsigned)(g_w - 28 - OCTO_A_W))) * SUB;
    f->y = 96 + (int)(rnd() % 96);
    f->timer = 52 + (int)(rnd() % 16);
}

static void spawn_diver(void) {
    fish_t *f = slot_new();
    int dir = (rnd() & 1) ? 1 : -1;
    if (!f) {
        return;
    }
    f->kind = KIND_DIVER;
    f->phase = PH_SWIM;
    f->dir = dir;
    f->cruise = 12;
    f->arc = 0;
    f->timer = 0;
    /* In mezzo all'acqua, sulla traiettoria della fiocina. */
    f->y = 112 + (int)(rnd() % 30);
    f->x = dir > 0 ? -DIVER_A_W * SUB : g_w * SUB;
}

static void spawn_missing(void) {
    if (count_kind(KIND_SHARK) < 2) {
        spawn_shark();
    }
    if (count_kind(KIND_SWORD) < 1) {
        spawn_sword();
    }
    if (count_kind(KIND_OCTO) < 1) {
        spawn_octo();
    }
    if (g_diver_wait > 0) {
        g_diver_wait--;
    } else if (count_kind(KIND_DIVER) == 0) {
        spawn_diver();
        if (g_state == ST_PLAY && g_time <= 60) {
            g_diver_wait = 30 * (5 + (int)(rnd() % 4));
        } else {
            g_diver_wait = 30 * (9 + (int)(rnd() % 6));
        }
    }
}

static int off_left(const fish_t *f, int w) {
    return (f->x >> 4) < -(w + 4);
}

static int off_right(const fish_t *f) {
    return (f->x >> 4) > g_w + 4;
}

static void move_fish(fish_t *f) {
    int px;
    int step;
    if (f->kind == KIND_NONE || f->phase == PH_HIDE) {
        return;
    }
    if (f->kind == KIND_OCTO) {
        if (f->timer > 0) {
            f->timer--;
        }
        if (f->phase == PH_SWIM && f->timer == 0) {
            f->phase = PH_HIDE;
            f->timer = 24 + (int)(rnd() % 20);
        }
        return;
    }
    if (f->kind == KIND_SHARK && f->phase == PH_CLIMB) {
        step = fast() ? 4 : 3;
        f->y -= step;
        if (f->dir > 0) {
            f->x = (g_w - DIAG_A_W - 2) * SUB;
        } else {
            f->x = 2 * SUB;
        }
        if (f->y <= 42) {
            f->phase = PH_ARC;
            f->dir = -f->dir;
            f->cruise = 40;
            f->y = 42;
        }
        return;
    }
    f->x += cruise_of(f->cruise) * f->dir;
    px = f->x >> 4;
    if (f->kind == KIND_SHARK && f->phase == PH_SWIM) {
        if (f->dir > 0 && px + SHARK_A_W >= g_w - 8) {
            if (f->arc) {
                f->phase = PH_CLIMB;
            } else {
                f->kind = KIND_NONE;
            }
        } else if (f->dir < 0 && px <= 6) {
            if (f->arc) {
                f->phase = PH_CLIMB;
            } else {
                f->kind = KIND_NONE;
            }
        }
        return;
    }
    if (f->kind == KIND_SWORD) {
        if (f->timer > 0) {
            f->timer--;
        } else {
            f->timer = 40 + (int)(rnd() % 36);
            if ((rnd() % 3) == 0 && px > 24 && px < g_w - SWORD_A_W - 24) {
                f->dir = -f->dir;
            }
        }
    }
    {
        int sw;
        int sh;
        fish_sprite(f, &sw, &sh);
        if (f->dir > 0 && off_right(f)) {
            f->kind = KIND_NONE;
        } else if (f->dir < 0 && off_left(f, sw)) {
            f->kind = KIND_NONE;
        }
    }
}

static void tick_octo_hide(fish_t *f) {
    if (f->kind != KIND_OCTO || f->phase != PH_HIDE) {
        return;
    }
    if (f->timer > 0) {
        f->timer--;
        return;
    }
    f->phase = PH_SWIM;
    f->x = (28 + (int)(rnd() % (unsigned)(g_w - 28 - OCTO_A_W))) * SUB;
    f->y = 96 + (int)(rnd() % 96);
    f->timer = 48 + (int)(rnd() % 18);
}

static int fish_draw_x(const fish_t *f) {
    int x = f->x >> 4;
    if (f->kind == KIND_OCTO && f->timer < 14) {
        x += (g_frame & 1) ? -1 : 1;
    }
    return x;
}

/* Il primo pixel pieno che la fiocina incontra, dal basso. -1 se manca. */
static int spear_touch_y(const fish_t *f, int y_top, int y_bot) {
    int w;
    int h;
    int y;
    int c;
    const uint16_t *spr = fish_sprite(f, &w, &h);
    int x = fish_draw_x(f);
    if (y_bot < y_top) {
        int tmp = y_top;
        y_top = y_bot;
        y_bot = tmp;
    }
    for (y = y_bot; y >= y_top; y--) {
        int row = y - f->y;
        if (row < 0 || row >= h) {
            continue;
        }
        for (c = -1; c <= 1; c++) {
            int col = g_spear_x - x + c;
            if (col < 0 || col >= w) {
                continue;
            }
            if (spr[row * w + col] != LIPPUS_COLOR_KEY) {
                return y;
            }
        }
    }
    return -1;
}

static void spear_resolve(int y0, int y1) {
    int i;
    int best = -1;
    int best_y = -1;
    for (i = 0; i < FISH_N; i++) {
        fish_t *f = &g_fish[i];
        int hit;
        if (f->kind == KIND_NONE || f->phase == PH_HIDE) {
            continue;
        }
        hit = spear_touch_y(f, y0, y1);
        if (hit > best_y) {
            best_y = hit;
            best = i;
        }
    }
    if (best < 0) {
        return;
    }
    {
        fish_t *f = &g_fish[best];
        int pts = fish_points(f);
        int w;
        int h;
        fish_sprite(f, &w, &h);
        popup((f->x >> 4) + w / 2 - 12, f->y - 8, pts);
        note_score(pts);
        f->kind = KIND_NONE;
        g_spear_on = 0;
    }
}

static void tick_spear(void) {
    int prev;
    if (!g_spear_on) {
        return;
    }
    prev = g_spear_y;
    g_spear_y -= 9;
    if (g_spear_y < 18) {
        g_spear_on = 0;
        return;
    }
    spear_resolve(g_spear_y, prev);
}

static void tick_timer(void) {
    if (++g_tick < 30) {
        return;
    }
    g_tick = 0;
    if (g_time > 0) {
        g_time--;
    }
    if (g_time > 0 && g_time <= 10) {
        snd_voice(3, SND_SQUARE, 740, 90, 50);
    }
    if (g_time > 0) {
        return;
    }
    if (g_replay) {
        g_replay = 0;
        g_replay_used = 1;
        g_score = 0;
        g_time = 99;
        g_tick = 0;
        g_fast_snd = 0;
        g_timer = 40;
        snd_tune(2, SND_TRIANGLE, 150, k_replay_tune, 4);
        return;
    }
    g_state = ST_OVER;
    g_timer = 90;
    g_paused = 0;
    g_spear_on = 0;
    sfx_sweep(0, SND_TRIANGLE, 200, 50, 150, 420);
}

static void tick_aim(const lippus_pad_t *pad, int auto_sweep) {
    int left = pad_held(pad, LIPPUS_LEFT);
    int right = pad_held(pad, LIPPUS_RIGHT);
    int step;
    if (left || right) {
        g_aim_hold++;
        step = g_aim_hold > 8 ? 7 : 4;
        if (left) {
            g_aim -= step;
        }
        if (right) {
            g_aim += step;
        }
    } else {
        g_aim_hold = 0;
        if (auto_sweep) {
            g_aim += g_sweep;
            if (g_aim > g_w - 28 || g_aim < 28) {
                g_sweep = -g_sweep;
            }
        }
    }
    if (g_aim < 12) {
        g_aim = 12;
    }
    if (g_aim > g_w - 12) {
        g_aim = g_w - 12;
    }
}

static void tick_sea(const lippus_pad_t *pad, int live) {
    int i;
    if (live && !g_paused && pad_pressed(pad, LIPPUS_A) && !g_spear_on) {
        g_spear_on = 1;
        g_spear_x = g_aim;
        g_spear_y = g_h - 8;
        snd_voice(0, SND_NOISE, 1600, 120, 70);
    }
    if (!g_paused) {
        for (i = 0; i < FISH_N; i++) {
            move_fish(&g_fish[i]);
            tick_octo_hide(&g_fish[i]);
        }
        if (++g_spawn_div >= 10) {
            g_spawn_div = 0;
            spawn_missing();
        }
        if (live) {
            tick_spear();
            tick_timer();
        }
        for (i = 0; i < POP_N; i++) {
            if (g_pop[i].t > 0) {
                g_pop[i].t--;
                if ((g_pop[i].t & 1) == 0 && g_pop[i].y > 16) {
                    g_pop[i].y--;
                }
            }
        }
    }
}

static void draw_fish(const fish_t *f) {
    int w;
    int h;
    int x;
    int ox = 0;
    const uint16_t *spr;
    if (f->kind == KIND_NONE || f->phase == PH_HIDE) {
        return;
    }
    spr = fish_sprite(f, &w, &h);
    x = f->x >> 4;
    if (f->kind == KIND_OCTO && f->timer < 14) {
        ox = (g_frame & 1) ? -1 : 1;
    }
    gfx_blit(x + ox, f->y, w, h, spr, 1, LIPPUS_COLOR_KEY);
}

static void draw_spear(void) {
    int x = g_spear_x;
    int y = g_spear_y;
    gfx_line(x, y, x, y + 14, COL_INK);
    gfx_line(x - 2, y + 4, x, y, COL_INK);
    gfx_line(x + 2, y + 4, x, y, COL_INK);
}

static void draw_sight(void) {
    int x = g_aim;
    int y = 26;
    gfx_circle(x, y, 6, COL_SIGHT);
    gfx_line(x - 4, y - 4, x + 4, y + 4, COL_SIGHT);
    gfx_line(x - 4, y + 4, x + 4, y - 4, COL_SIGHT);
    gfx_line(x, g_h - 8, x, g_h - 1, COL_INK);
}

static void draw_hud(int show_time) {
    char hi[6];
    char sc[6];
    char tm[3];
    int time_n = show_time ? g_time : 0;
    format_5(hi, g_hi);
    format_5(sc, show_time ? g_score : 0);
    tm[0] = (char)('0' + time_n / 10);
    tm[1] = (char)('0' + time_n % 10);
    tm[2] = 0;
    gfx_text(6, 4, "HI", COL_DIM, 1);
    gfx_text(24, 4, hi, COL_INK, 1);
    gfx_text((g_w - gfx_text_width("TIME 00", 1)) / 2, 4, "TIME", COL_DIM, 1);
    gfx_text((g_w - gfx_text_width("TIME 00", 1)) / 2 + gfx_text_width("TIME ", 1), 4, tm, COL_INK, 1);
    gfx_text(g_w - 8 - gfx_text_width(sc, 1), 4, sc, COL_INK, 1);
    if (g_replay) {
        gfx_text(g_w - 8 - gfx_text_width("REPLAY", 1), 14, "REPLAY", COL_INK, 1);
    }
}

static void draw_pops(void) {
    int i;
    for (i = 0; i < POP_N; i++) {
        if (g_pop[i].t > 0) {
            gfx_text(g_pop[i].x, g_pop[i].y, g_pop[i].text, g_pop[i].color, 1);
        }
    }
}

static void draw_sea(void) {
    int i;
    gfx_blit(0, 0, SEA_W, SEA_H, k_sea, 0, 0);
    for (i = 0; i < FISH_N; i++) {
        draw_fish(&g_fish[i]);
    }
    if (g_spear_on) {
        draw_spear();
    }
    draw_pops();
    draw_sight();
}

static void panel(void) {
    gfx_fill_rect(16, 22, g_w - 32, 188, COL_PANEL);
}

static void draw_rules(void) {
    panel();
    center(30, "BLUE SHARK", COL_INK);
    center(48, "LEFT RIGHT AIM", COL_DIM);
    center(60, "A FIRES THE SPEAR", COL_DIM);
    center(72, "IT HITS THE LOWEST ONE", COL_DIM);
    center(90, "SWORDFISH   200", COL_INK);
    center(102, "SHARK LOW   300", COL_INK);
    center(114, "OCTOPUS     400", COL_INK);
    center(126, "SHARK HIGH  500", COL_INK);
    center(138, "DIVER      -500", COL_BAD);
    center(156, "7000 SPEEDS THEM UP", COL_DIM);
    center(168, "18000 EARNS A REPLAY", COL_DIM);
    center(180, "99 SECONDS", COL_DIM);
}

static void draw_score_row(int x, int y, int rank, const score_t *row, uint16_t color) {
    char pos[4];
    char name[4];
    char num[8];
    format_u(pos, (unsigned)(rank + 1));
    name[0] = row->name[0];
    name[1] = row->name[1];
    name[2] = row->name[2];
    name[3] = 0;
    format_u(num, (unsigned)row->score);
    gfx_text(x, y, pos, color, 1);
    gfx_text(x + 24, y, name, color, 1);
    gfx_text(x + 132 - gfx_text_width(num, 1), y, num, color, 1);
}

static void draw_scores(void) {
    int i;
    panel();
    center(28, "TOP SCORES", COL_INK);
    if (g_score_n == 0) {
        center(100, "NO SCORES YET", COL_DIM);
        return;
    }
    for (i = 0; i < g_score_n; i++) {
        uint16_t color = (i == g_rank) ? LIPPUS_YELLOW : COL_INK;
        int col = i / 10;
        int row = i % 10;
        draw_score_row(28 + col * 148, 46 + row * 15, i, &g_scores[i], color);
    }
}

static void draw_press(void) {
    if ((g_frame & 16) == 0) {
        center(216, "PRESS START", COL_INK);
    }
}

static void draw_world(int show_time) {
    draw_sea();
    draw_hud(show_time);
}

static int score_qualifies(int score) {
    if (score <= 0) {
        return 0;
    }
    if (g_score_n < SCORE_N) {
        return 1;
    }
    return score > g_scores[g_score_n - 1].score;
}

static void scores_load(void) {
    int got;
    int i = 0;
    g_score_n = 0;
    got = sys_record_read(RECORD_NAME, g_rec, LIPPUS_RECORD_MAX - 1);
    if (got <= 0) {
        return;
    }
    if (got > (int)LIPPUS_RECORD_MAX - 1) {
        got = (int)LIPPUS_RECORD_MAX - 1;
    }
    g_rec[got] = 0;
    while (g_rec[i] && g_score_n < SCORE_N) {
        int used = 0;
        int score = 0;
        char a;
        char b;
        char c;
        if (g_rec[i] == '\n' || g_rec[i] == '\r') {
            i++;
            continue;
        }
        if (i + 4 >= got) {
            break;
        }
        a = g_rec[i];
        b = g_rec[i + 1];
        c = g_rec[i + 2];
        if (a < 'A' || a > 'Z' || b < 'A' || b > 'Z' || c < 'A' || c > 'Z' || g_rec[i + 3] != ' ') {
            while (g_rec[i] && g_rec[i] != '\n') {
                i++;
            }
            continue;
        }
        i += 4;
        while (g_rec[i] >= '0' && g_rec[i] <= '9' && used < 9) {
            score = score * 10 + (g_rec[i] - '0');
            i++;
            used++;
        }
        if (used > 0 && score > 0) {
            g_scores[g_score_n].name[0] = a;
            g_scores[g_score_n].name[1] = b;
            g_scores[g_score_n].name[2] = c;
            g_scores[g_score_n].score = score;
            g_score_n++;
        }
        while (g_rec[i] && g_rec[i] != '\n') {
            i++;
        }
    }
    if (g_score_n > 0 && g_scores[0].score > g_hi) {
        g_hi = g_scores[0].score;
    }
}

static void scores_save(void) {
    int n = 0;
    int i;
    for (i = 0; i < g_score_n; i++) {
        char num[8];
        int k;
        if (n + 16 >= (int)LIPPUS_RECORD_MAX) {
            break;
        }
        g_rec[n++] = g_scores[i].name[0];
        g_rec[n++] = g_scores[i].name[1];
        g_rec[n++] = g_scores[i].name[2];
        g_rec[n++] = ' ';
        format_u(num, (unsigned)g_scores[i].score);
        for (k = 0; num[k]; k++) {
            g_rec[n++] = num[k];
        }
        g_rec[n++] = '\n';
    }
    sys_record_write(RECORD_NAME, g_rec, n);
}

static void score_insert(int score) {
    int at = g_score_n;
    int last;
    int i;
    for (i = 0; i < g_score_n; i++) {
        if (score > g_scores[i].score) {
            at = i;
            break;
        }
    }
    if (at >= SCORE_N) {
        g_rank = -1;
        return;
    }
    last = g_score_n < SCORE_N ? g_score_n : SCORE_N - 1;
    for (i = last; i > at; i--) {
        g_scores[i] = g_scores[i - 1];
    }
    g_scores[at].name[0] = g_initials[0];
    g_scores[at].name[1] = g_initials[1];
    g_scores[at].name[2] = g_initials[2];
    g_scores[at].score = score;
    if (g_score_n < SCORE_N) {
        g_score_n++;
    }
    g_rank = at;
}

static void enter_name(void) {
    g_initials[0] = 'A';
    g_initials[1] = 'A';
    g_initials[2] = 'A';
    g_name_i = 0;
    g_letter_hold = 0;
    g_state = ST_NAME;
}

static void new_game(void) {
    g_rng ^= sys_ticks() | 1u;
    clear_fish();
    g_score = 0;
    g_peak = 0;
    g_time = 99;
    g_tick = 0;
    g_spear_on = 0;
    g_paused = 0;
    g_replay = 0;
    g_replay_used = 0;
    g_fast_snd = 0;
    g_aim = g_w / 2;
    g_aim_hold = 0;
    g_diver_wait = 30 * 8;
    g_spawn_div = 0;
    g_timer = 45;
    g_state = ST_READY;
    spawn_shark();
    spawn_sword();
    spawn_octo();
    spawn_shark();
    spawn_diver();
}

static void finish_over(void) {
    if (score_qualifies(g_peak)) {
        enter_name();
    } else {
        g_state = ST_ATTRACT;
        g_attract_page = 2;
        g_attract_t = 0;
        g_spear_on = 0;
    }
}

static void tick_name(const lippus_pad_t *pad) {
    int move = 0;
    if (pad_pressed(pad, LIPPUS_UP)) {
        move = 1;
    } else if (pad_pressed(pad, LIPPUS_DOWN)) {
        move = -1;
    }
    if (move == 0 && (pad_held(pad, LIPPUS_UP) || pad_held(pad, LIPPUS_DOWN))) {
        if (++g_letter_hold > 10 && (g_letter_hold & 3) == 0) {
            move = pad_held(pad, LIPPUS_UP) ? 1 : -1;
        }
    } else {
        g_letter_hold = 0;
    }
    if (move != 0) {
        char ch = (char)(g_initials[g_name_i] + move);
        if (ch < 'A') {
            ch = 'Z';
        }
        if (ch > 'Z') {
            ch = 'A';
        }
        g_initials[g_name_i] = ch;
    }
    if (pad_pressed(pad, LIPPUS_LEFT) && g_name_i > 0) {
        g_name_i--;
    }
    if (pad_pressed(pad, LIPPUS_RIGHT) && g_name_i < 2) {
        g_name_i++;
    }
    if (pad_pressed(pad, LIPPUS_A) || pad_pressed(pad, LIPPUS_START)) {
        score_insert(g_peak);
        scores_save();
        g_state = ST_ATTRACT;
        g_attract_page = 2;
        g_attract_t = 0;
    }
}

static void draw_name(void) {
    char shown[4];
    char num[8];
    format_u(num, (unsigned)g_peak);
    draw_sea();
    panel();
    center(40, "HIGH SCORE", COL_INK);
    center(58, num, COL_INK);
    center(84, "YOUR NAME", COL_DIM);
    shown[0] = g_initials[0];
    shown[1] = g_initials[1];
    shown[2] = g_initials[2];
    shown[3] = 0;
    center(112, shown, LIPPUS_YELLOW);
    if ((g_frame & 8) == 0) {
        char one[2];
        int x = (g_w - gfx_text_width(shown, 1)) / 2;
        int i;
        one[1] = 0;
        for (i = 0; i < g_name_i; i++) {
            one[0] = shown[i];
            x += gfx_text_width(one, 1);
        }
        one[0] = shown[g_name_i];
        gfx_fill_rect(x, 124, gfx_text_width(one, 1), 2, LIPPUS_YELLOW);
    }
    center(150, "UP DOWN CHANGES", COL_DIM);
    center(164, "LEFT RIGHT MOVES", COL_DIM);
    center(178, "START ENTERS", COL_DIM);
}

static void draw_attract(void) {
    draw_world(0);
    if (g_attract_page == 1) {
        draw_rules();
    } else if (g_attract_page == 2) {
        draw_scores();
    } else if ((g_frame & 16) == 0) {
        center(108, "BLUE SHARK", COL_INK);
    }
    draw_press();
}

void lippus_main(void) {
    g_w = gfx_width();
    g_h = gfx_height();
    g_rank = -1;
    g_sweep = 2;
    g_aim = g_w / 2;
    g_hi = 0;
    scores_load();
    clear_fish();
    g_diver_wait = 30 * 6;
    g_state = ST_ATTRACT;
    g_attract_page = 0;
    g_attract_t = 0;
    spawn_shark();
    spawn_sword();
    spawn_octo();
    spawn_diver();

    for (;;) {
        lippus_pad_t pad = pad_poll();
        g_frame++;
        sfx_tick(33);

        if (g_state == ST_ATTRACT) {
            if (pad_pressed(&pad, LIPPUS_START)) {
                g_rank = -1;
                new_game();
            } else {
                int len = g_attract_page == 0 ? 240 : 180;
                tick_aim(&pad, 1);
                tick_sea(&pad, 0);
                if (++g_attract_t >= len) {
                    g_attract_t = 0;
                    g_attract_page = (g_attract_page + 1) % 3;
                }
                draw_attract();
            }
            if (g_state != ST_ATTRACT) {
                draw_world(1);
            }
            gfx_present();
            sys_frame(33);
            continue;
        }

        if (g_state == ST_NAME) {
            tick_name(&pad);
            if (g_state == ST_NAME) {
                draw_name();
            } else {
                draw_attract();
            }
            gfx_present();
            sys_frame(33);
            continue;
        }

        if (g_state == ST_OVER) {
            draw_world(1);
            center(108, "GAME OVER", COL_INK);
            if (pad_pressed(&pad, LIPPUS_START) || --g_timer <= 0) {
                finish_over();
            }
            gfx_present();
            sys_frame(33);
            continue;
        }

        if (g_state == ST_PLAY && pad_pressed(&pad, LIPPUS_START)) {
            g_paused = !g_paused;
        }

        if (!g_paused) {
            tick_aim(&pad, 0);
        }
        if (g_state == ST_READY) {
            tick_sea(&pad, 0);
            if (--g_timer <= 0) {
                g_state = ST_PLAY;
                g_tick = 0;
            }
        } else {
            tick_sea(&pad, 1);
        }

        if (g_state == ST_OVER) {
            draw_world(1);
            center(108, "GAME OVER", COL_INK);
        } else {
            draw_world(1);
            if (g_state == ST_READY && (g_frame & 8) == 0) {
                center(108, "- START -", COL_INK);
            }
            if (g_state == ST_PLAY && g_paused) {
                center(108, "PAUSED", COL_INK);
            }
            if (g_state == ST_PLAY && !g_paused && g_replay_used && g_timer > 0) {
                center(92, "REPLAY", COL_INK);
                g_timer--;
            }
        }
        gfx_present();
        sys_frame(33);
    }
}
