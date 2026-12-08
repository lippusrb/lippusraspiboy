#include "lippus.h"
#include "lippus/sfx.h"

#include <stddef.h>

#include "assets.h"
#include "rooms.h"
#include "campaign.h"

/* Incursore contro l'Egemonia. Stanze 20x14, una schermata ciascuna.
   A spara, B blocca la mira, X apre o sfiata, Y granata, click lama.
   Select breve cambia arma, Select lungo l'inventario, Start il menu.
   Otto slot in record/INCSAV0..7. Abort e la morte non li cancellano.
   Il sintetizzatore a campioni dei file audio non gira qui: il firmware
   ha quattro voci, e ogni effetto usa quelle. La musica e' un snd_tune
   in loop sulla voce 1. */

#define FRAME 33
#define MAP 8
#define COLS 20
#define ROWS 14
#define REC_NAME "INCURSOR"

#define D_NONE 0
#define D_CLOSED 1
#define D_LOCKED 2
#define D_OPEN 3

#define K_COMBAT 0
#define K_START 1
#define K_KEY 2
#define K_BOSS 3
#define K_LOOT 4
#define K_SECRET 5

#define AK_HATCH 18
#define AK_BUTTON 19
#define AK_GATE 20
#define AK_TIMED 21

#define W_PISTOL 0
#define W_SCATTER 1
#define W_RAIL 2
#define W_MINI 3

#define EK_GRUNT 0
#define EK_DROID 1
#define EK_ELITE 2
#define EK_BRUTE 3
#define EK_BOSS 4

#define SK_PULSE 0
#define SK_OC 1
#define SK_SCAT 2
#define SK_LASER 3
#define SK_ORB 4
#define SK_NADE 5

#define PK_MED 0
#define PK_SH 1
#define PK_FUS 2
#define PK_YEL 3
#define PK_RED 4
#define PK_KEY 5
#define PK_DATA 6
#define PK_WSC 7
#define PK_WRA 8
#define PK_WMI 9

#define BL_NONE 0
#define BL_MED 1
#define BL_SH 2
#define BL_AMMO 3

#define SFX_PULSE 1
#define SFX_OC 2
#define SFX_RAIL 3
#define SFX_BLADE 4
#define SFX_PARRY 5
#define SFX_VENT 6
#define SFX_ALARM 7
#define SFX_THROW 8
#define SFX_BOOM 9
#define SFX_SLOW_IN 10
#define SFX_SLOW_OUT 11
#define SFX_DOOR 12
#define SFX_LOCK 13
#define SFX_PICK 14
#define SFX_DROID 15
#define SFX_HIT 16
#define SFX_SCATTER 17
#define SFX_MINI 18
#define SFX_MINE 19
#define SFX_DEATH 20
#define SFX_STEP 21
#define SFX_DRY 22

#define TITLE_PAGES 5

#define ST_TITLE 0
#define ST_UP 1
#define ST_PLAY 2
#define ST_PAUSE 3
#define ST_INV 4
#define ST_DEAD 5
#define ST_DECK 6
#define ST_WIN 7
#define ST_SLOT 8
#define ST_CRAWL 9
#define ST_LANG 10
#define ST_PAK 11

#define SAVE_SLOTS 8

#define MAX_EN 8
#define MAX_SHOT 22
#define MAX_PICK 6
#define MAX_MINE 4
#define MAX_BAR 16
#define MAX_CRATE 3
#define MAX_VENT 8
#define MAX_CRUSH 2
#define MAX_FX 6
#define MAX_BOOM 8

typedef struct {
    uint8_t on, kind, tmpl, dist;
    uint8_t door[4];
    uint8_t visited, cleared, looted, keyed, trick, hatch, gate, down;
} Room;

typedef struct {
    int x, y, hp, maxhp, kind, on;
    int cd, burst, shield, kt, kvx, kvy, strafe;
    int mark;
} Enemy;

typedef struct {
    int x, y, vx, vy, life, dmg, team, kind, slow, on;
} Shot;

typedef struct {
    int x, y, kind, val, on;
} Pick;

typedef struct {
    int x, y, fuse, on;
} Mine;

typedef struct {
    int x, y, hp, loot, on;
} Barrel;

typedef struct {
    int x, y, hx, hy, gx, gy, vx, vy, secret, on;
} Crate;

typedef struct {
    int tx, ty, dir, on;
} Vent;

typedef struct {
    int x, y, dir, minx, maxx, on;
} Crush;

typedef struct {
    int x, y, t, on;
} Fx;

typedef struct __attribute__((packed)) {
    char magic[4];
    uint16_t data;
    uint8_t hp_rank, heat_rank, dot_rank, unlocks;
    uint8_t lang;
} Meta;

/* Formato precedente, un solo slot dentro INCURSOR. Si legge solo per migrarlo. */
typedef struct __attribute__((packed)) {
    char magic[4];
    uint16_t data;
    uint8_t hp_rank, heat_rank, dot_rank, unlocks;
    uint8_t has_save;
    uint8_t deck, rx, ry, face, weapon;
    uint8_t hp, sp, grenades, has_key, over;
    uint8_t ammo_s, ammo_y, heat, key_used, held;
    uint16_t px, py;
    uint32_t seed;
    uint8_t doors[64];
    uint8_t visited[8];
    uint8_t cleared[8];
    uint8_t looted[8];
} OldRec;

typedef struct __attribute__((packed)) {
    char magic[4];
    uint8_t deck, rx, ry, face, weapon;
    uint8_t hp, sp, grenades, has_key, over;
    uint8_t ammo_s, ammo_y, heat, key_used, held;
    uint16_t px, py;
    uint32_t seed;
    uint8_t doors[64];
    uint8_t visited[8];
    uint8_t cleared[8];
    uint8_t looted[8];
} SlotV1;

typedef struct __attribute__((packed)) {
    char magic[4];
    uint8_t deck, rx, ry, face, weapon;
    uint8_t hp, sp, grenades, has_key, over;
    uint8_t ammo_s, ammo_y, heat, key_used, held;
    uint16_t px, py;
    uint32_t seed;
    uint8_t doors[64];
    uint8_t visited[8];
    uint8_t cleared[8];
    uint8_t looted[8];
    uint8_t keyed[8];
    uint8_t pick_n;
    uint8_t pick_kind[6];
    uint8_t pick_val[6];
    uint16_t pick_x[6];
    uint16_t pick_y[6];
    uint16_t ward;
    uint8_t hatch[8];
    uint8_t gate[8];
    uint8_t back_ok, back_x, back_y, back_tx, back_ty;
} Slot;

typedef char old_rec_size_ok[(sizeof(OldRec) == 122) ? 1 : -1];
typedef char slot_v1_before_keyed[(offsetof(Slot, keyed) == sizeof(SlotV1)) ? 1 : -1];
typedef char slot_fits_record[(sizeof(Slot) <= 512) ? 1 : -1];

static const int NX[4] = {0, 1, 0, -1};
static const int NY[4] = {-1, 0, 1, 0};
static const int OPP[4] = {2, 3, 0, 1};
static const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
static const int DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
#define INC_ZONE_MAX 64

static int g_zones;
static const char *g_campaign_src = INC_CAMPAIGN;
static char g_zone_name[INC_ZONE_MAX][12];
static char g_pak_name[13];
static uint8_t g_pak_xx[100];
static char g_pak_title[100][21];
static int g_pak_n;
#define STORY_MAX 64
#define STORY_LEN 36
static char g_story_it[STORY_MAX][STORY_LEN];
static char g_story_en[STORY_MAX][STORY_LEN];
static int g_story_it_n;
static int g_story_en_n;
static char g_line[96];
static void campaign_init(void);

static const char *zone_name(int index) {
    campaign_init();
    if (g_zones <= 0) {
        return "SHIP";
    }
    if (index < 0) {
        index = 0;
    }
    if (index >= g_zones) {
        index = g_zones - 1;
    }
    return g_zone_name[index];
}
static const char *const BOSS_IT[3] = {"TORRETTE", "NUCLEO ALFA", "NUCLEO EGEMONE"};
static const char *const BOSS_EN[3] = {"TWIN TURRET", "CORE ALPHA", "HEGEMONY CORE"};
static const char *const PAUSE_IT[4] = {"RIPRENDI", "SALVA", "CARICA", "ESCI"};
static const char *const PAUSE_EN[4] = {"RESUME", "SAVE", "LOAD", "ABORT"};
static const char *const WEP_IT[4] = {"PISTOLA", "SCATTER", "RAIL", "MITRA"};
static const char *const WEP_EN[4] = {"PISTOL", "SCATTER", "RAIL", "MINIGUN"};

static uint16_t g_tile_rgb[TID_COUNT][256];
static uint16_t g_scratch[32 * 32];
static uint8_t g_tiles[ROWS][COLS];
static Room g_map[64];
static Enemy g_enemy[MAX_EN];
static Shot g_shot[MAX_SHOT];
static Pick g_pick[MAX_PICK];
static Mine g_mine[MAX_MINE];
static Barrel g_bar[MAX_BAR];
static Crate g_crate[MAX_CRATE];
static int g_ncrate;
static Vent g_vent[MAX_VENT];
static Crush g_crush[MAX_CRUSH];
static Fx g_fx[MAX_FX];
static int g_bx[MAX_BOOM], g_by[MAX_BOOM], g_bd[MAX_BOOM], g_bn;
static int g_nvent, g_ncrush, g_nbar, g_nmine;

static Meta g_meta;
static Slot g_slot[SAVE_SLOTS];
static uint8_t g_slot_ok[SAVE_SLOTS];
static uint32_t g_rng = 1;
static uint32_t g_seed = 1;

static int g_state, g_frame, g_tick, g_wait, g_menu, g_page;
static int g_deck, g_rx, g_ry, g_px, g_py, g_face;
static int g_hp, g_sp, g_heat, g_lock, g_over, g_weapon, g_held;
static int g_ammo_s, g_ammo_y, g_grenades, g_has_key, g_key_used;
static int g_data, g_hp_rank, g_heat_rank, g_dot_rank, g_unlocks;
static int g_cd, g_melee_cd, g_iframes, g_ward, g_combat, g_moving;
static int g_slow, g_slash, g_rail_t, g_rail_x, g_rail_y, g_grid_off;
static int g_btn_on, g_btn_tx, g_btn_ty;
static int g_gate_kind, g_gate_tx, g_gate_ty, g_gate_open, g_gate_timer;
static int g_back_ok, g_back_x, g_back_y, g_back_tx, g_back_ty;
static int g_hatch_hold, g_hatch_hold_tx, g_hatch_hold_ty;
static int g_shake, g_dot, g_boss_down, g_spiral, g_firing;
static int g_slot_mode, g_slot_back, g_confirm;
static int g_crawl;
static int g_lang;
static int g_start_x, g_start_y;
static uint16_t g_edge;
static int g_sel_track, g_sel_hold;
static char g_banner[28];
static int g_banner_t;
static int g_sox, g_soy;

static int ri(int x, int y) { return y * MAP + x; }

static int inside(int x, int y) {
    return (unsigned)x < MAP && (unsigned)y < MAP;
}

/* Fascia delle armi: stiva, propulsione, plancia. Il combattimento segue g_deck, 0..44. */
static int zone_tier(void) {
    int ship = g_deck / 3;
    if (ship < 5) {
        return 0;
    }
    if (ship < 10) {
        return 1;
    }
    return 2;
}

static int scaled_hp(int base) {
    return base + (base * g_deck) / 44;
}

static int pack_size(int keyroom) {
    int n = keyroom ? 2 + g_deck / 18 : 2 + g_deck / 9;
    int cap = keyroom ? 4 : 6;
    if (n > cap) {
        n = cap;
    }
    return n;
}

static int pack_kind(int slot) {
    int z = g_deck - slot * 4;
    if (z >= 34) {
        return EK_BRUTE;
    }
    if (z >= 20) {
        return EK_ELITE;
    }
    if (z >= 8) {
        return EK_DROID;
    }
    return EK_GRUNT;
}

static int iabs(int v) { return v < 0 ? -v : v; }

static unsigned rnd(void) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return g_rng >> 16;
}

static int bit_get(const uint8_t *b, int i) { return (b[i >> 3] >> (i & 7)) & 1; }

static void bit_set(uint8_t *b, int i, int v) {
    uint8_t m = (uint8_t)(1u << (i & 7));
    if (v) {
        b[i >> 3] |= m;
    } else {
        b[i >> 3] &= (uint8_t)~m;
    }
}

static uint16_t C(int idx) { return SCI_FI_PALETTE_32[idx]; }

static int hp_max(void) { return 100 + g_hp_rank * 10; }

static void banner(const char *s, int t) {
    int i = 0;
    while (s[i] && i < 27) {
        g_banner[i] = s[i];
        i++;
    }
    g_banner[i] = 0;
    g_banner_t = t;
}

static const char *tr(const char *it, const char *en) {
    return g_lang ? en : it;
}

static const char *wep_name(int i) {
    if (i < 0 || i > 3) {
        i = 0;
    }
    return g_lang ? WEP_EN[i] : WEP_IT[i];
}

static const char *boss_name(int i) {
    if (i < 0 || i > 2) {
        i = 0;
    }
    return g_lang ? BOSS_EN[i] : BOSS_IT[i];
}

static const char *pause_item(int i) {
    if (i < 0 || i > 3) {
        i = 0;
    }
    return g_lang ? PAUSE_EN[i] : PAUSE_IT[i];
}

static void mem_zero(void *p, int n) {
    int i;
    uint8_t *b = (uint8_t *)p;
    for (i = 0; i < n; i++) {
        b[i] = 0;
    }
}

static void slot_name(int i, char *d) {
    d[0] = 'I';
    d[1] = 'N';
    d[2] = 'C';
    d[3] = 'S';
    d[4] = 'A';
    d[5] = 'V';
    d[6] = (char)('0' + i);
    d[7] = 0;
}

static void store_meta(void) {
    g_meta.magic[0] = 'I';
    g_meta.magic[1] = 'N';
    g_meta.magic[2] = 'C';
    g_meta.magic[3] = '2';
    g_meta.data = (uint16_t)g_data;
    g_meta.hp_rank = (uint8_t)g_hp_rank;
    g_meta.heat_rank = (uint8_t)g_heat_rank;
    g_meta.dot_rank = (uint8_t)g_dot_rank;
    g_meta.unlocks = (uint8_t)g_unlocks;
    g_meta.lang = (uint8_t)(g_lang ? 1 : 0);
}

static void flush_disk(void) {
    store_meta();
    sys_record_write(REC_NAME, &g_meta, (int)sizeof(g_meta));
}

static int any_save(void) {
    int i;
    for (i = 0; i < SAVE_SLOTS; i++) {
        if (g_slot_ok[i]) {
            return 1;
        }
    }
    return 0;
}

static void read_slots(void) {
    int i;
    for (i = 0; i < SAVE_SLOTS; i++) {
        char name[8];
        Slot s;
        int n;
        slot_name(i, name);
        mem_zero(&s, (int)sizeof(s));
        n = sys_record_read(name, &s, (int)sizeof(s));
        if (n == (int)sizeof(s) && s.magic[0] == 'S' && s.magic[1] == 'A' && s.magic[2] == 'V' &&
            s.magic[3] == '4') {
            g_slot[i] = s;
            g_slot_ok[i] = 1;
        } else if (n == (int)sizeof(s) - 21 && s.magic[0] == 'S' && s.magic[1] == 'A' &&
                   s.magic[2] == 'V' && s.magic[3] == '3') {
            g_slot[i] = s;
            g_slot[i].magic[3] = '4';
            g_slot_ok[i] = 1;
        } else if (n == (int)sizeof(s) - 23 && s.magic[0] == 'S' && s.magic[1] == 'A' &&
                   s.magic[2] == 'V' && s.magic[3] == '2') {
            g_slot[i] = s;
            g_slot[i].magic[3] = '4';
            g_slot[i].ward = 0;
            g_slot_ok[i] = 1;
        } else if (n == (int)sizeof(SlotV1) && s.magic[0] == 'S' && s.magic[1] == 'A' &&
                   s.magic[2] == 'V' && s.magic[3] == '1') {
            int k;
            g_slot[i] = s;
            g_slot[i].magic[3] = '4';
            g_slot[i].pick_n = 0;
            for (k = 0; k < 8; k++) {
                g_slot[i].keyed[k] = s.visited[k];
            }
            g_slot_ok[i] = 1;
        } else {
            mem_zero(&g_slot[i], (int)sizeof(g_slot[i]));
            g_slot_ok[i] = 0;
        }
    }
}

static int write_slot(int i) {
    char name[8];
    slot_name(i, name);
    g_slot[i].magic[0] = 'S';
    g_slot[i].magic[1] = 'A';
    g_slot[i].magic[2] = 'V';
    g_slot[i].magic[3] = '4';
    if (sys_record_write(name, &g_slot[i], (int)sizeof(g_slot[i])) != 0) {
        return 0;
    }
    g_slot_ok[i] = 1;
    return 1;
}

static void take_meta(uint16_t data, uint8_t hp, uint8_t heat, uint8_t dot, uint8_t unlocks) {
    g_data = data;
    g_hp_rank = hp;
    g_heat_rank = heat;
    g_dot_rank = dot;
    g_unlocks = unlocks | 1;
    if (g_hp_rank > 3) {
        g_hp_rank = 3;
    }
    if (g_heat_rank > 2) {
        g_heat_rank = 2;
    }
    if (g_dot_rank > 2) {
        g_dot_rank = 2;
    }
}

static void grant_data(int n) {
    g_data += n;
    if (g_data > 999) {
        g_data = 999;
    }
    flush_disk();
}

static void fill_slot_from_old(int i, const OldRec *r) {
    int k;
    Slot *s = &g_slot[i];
    mem_zero(s, (int)sizeof(*s));
    s->deck = r->deck;
    s->rx = r->rx;
    s->ry = r->ry;
    s->face = r->face;
    s->weapon = r->weapon;
    s->hp = r->hp;
    s->sp = r->sp;
    s->grenades = r->grenades;
    s->has_key = r->has_key;
    s->over = r->over;
    s->ammo_s = r->ammo_s;
    s->ammo_y = r->ammo_y;
    s->heat = r->heat;
    s->key_used = r->key_used;
    s->held = r->held;
    s->px = r->px;
    s->py = r->py;
    s->seed = r->seed;
    for (k = 0; k < 64; k++) {
        s->doors[k] = r->doors[k];
    }
    for (k = 0; k < 8; k++) {
        s->visited[k] = r->visited[k];
        s->cleared[k] = r->cleared[k];
        s->looted[k] = r->looted[k];
        s->keyed[k] = r->visited[k];
    }
    s->pick_n = 0;
}

static void load_disk(void) {
    uint8_t raw[sizeof(OldRec)];
    int n;
    mem_zero(raw, (int)sizeof(raw));
    mem_zero(&g_meta, (int)sizeof(g_meta));
    n = sys_record_read(REC_NAME, raw, (int)sizeof(raw));
    if (n >= 10 && raw[0] == 'I' && raw[1] == 'N' && raw[2] == 'C' && raw[3] == '2') {
        Meta m;
        int i;
        int c = n < (int)sizeof(m) ? n : (int)sizeof(m);
        mem_zero(&m, (int)sizeof(m));
        for (i = 0; i < c; i++) {
            ((uint8_t *)&m)[i] = raw[i];
        }
        take_meta(m.data, m.hp_rank, m.heat_rank, m.dot_rank, m.unlocks);
        g_lang = (c > 10 && m.lang == 1) ? 1 : 0;
        read_slots();
        return;
    }
    if (n == (int)sizeof(OldRec) && raw[0] == 'I' && raw[1] == 'N' && raw[2] == 'C' && raw[3] == '1') {
        OldRec old;
        int i;
        mem_zero(&old, (int)sizeof(old));
        for (i = 0; i < (int)sizeof(old); i++) {
            ((uint8_t *)&old)[i] = raw[i];
        }
        take_meta(old.data, old.hp_rank, old.heat_rank, old.dot_rank, old.unlocks);
        read_slots();
        if (old.has_save && !g_slot_ok[0]) {
            fill_slot_from_old(0, &old);
            if (write_slot(0)) {
                flush_disk();
            }
        } else {
            flush_disk();
        }
        return;
    }
    take_meta(0, 0, 0, 0, 1);
    read_slots();
}

/* Musica di sottofondo su una voce. Lo spartito a tre canali (basso
   triangolo, arpeggio quadra, lead a dente di sega) non sta nel mixer:
   niente dente di sega, e snd_tune tiene una voce sola. La lead, se non
   e' una pausa, copre l'arpeggio; il basso resta fuori. Gli indici del
   file sono un'ottava sotto la tabella in Hz (N_A3 = 440, N_E4 = 659,
   N_A4 = 880, N_B2+12 = 494, N_C4+1 = 554).
   Infiltrazione 122 BPM (123 ms a sedicesimo), dal titolo e per la run.
   Boss 138 BPM (109 ms) solo nella stanza BOSS dell'ultima zona.
   snd_tune non fa loop e un snd_voice sulla stessa voce lo spegne:
   a fine frase si rilancia, e se lama o pickup prendono la voce 1 il
   tema riparte dal sedicesimo in corso quando l'effetto finisce.
   Gli spari stanno sulla voce 0 e non la rubano. */
#define BGM_INFILTRATION 1
#define BGM_BOSS_BATTLE 2
#define BGM_VOICE 1
#define BGM_LEN 32
#define BGM_INFIL_MS 123
#define BGM_BOSS_MS 109
/* Meta' del livello precedente, cosi' la quadra non copre gli spari.
   Di base e' spenta. Sul titolo Y e B alzano e abbassano: il primo
   scatto la fa partire, 2 e' questo volume, 4 il precedente. */
#define BGM_VOL_IN 18
#define BGM_VOL_BOSS 22
#define BGM_LVL_MAX 4
#define BGM_LVL_UNIT 2
#define BGM_LVL_DEF 0

#define BGM_N(hz, ms) {(uint16_t)(hz), (uint16_t)(ms)}

static const lippus_note_t g_bgm_infil[BGM_LEN] = {
    BGM_N(659, BGM_INFIL_MS), BGM_N(523, BGM_INFIL_MS), BGM_N(659, BGM_INFIL_MS), BGM_N(587, BGM_INFIL_MS),
    BGM_N(523, BGM_INFIL_MS), BGM_N(523, BGM_INFIL_MS), BGM_N(440, BGM_INFIL_MS), BGM_N(523, BGM_INFIL_MS),
    BGM_N(523, BGM_INFIL_MS), BGM_N(440, BGM_INFIL_MS), BGM_N(587, BGM_INFIL_MS), BGM_N(440, BGM_INFIL_MS),
    BGM_N(494, BGM_INFIL_MS), BGM_N(494, BGM_INFIL_MS), BGM_N(587, BGM_INFIL_MS), BGM_N(494, BGM_INFIL_MS),
    BGM_N(659, BGM_INFIL_MS), BGM_N(523, BGM_INFIL_MS), BGM_N(784, BGM_INFIL_MS), BGM_N(523, BGM_INFIL_MS),
    BGM_N(880, BGM_INFIL_MS), BGM_N(659, BGM_INFIL_MS), BGM_N(784, BGM_INFIL_MS), BGM_N(659, BGM_INFIL_MS),
    BGM_N(698, BGM_INFIL_MS), BGM_N(440, BGM_INFIL_MS), BGM_N(659, BGM_INFIL_MS), BGM_N(587, BGM_INFIL_MS),
    BGM_N(659, BGM_INFIL_MS), BGM_N(392, BGM_INFIL_MS), BGM_N(494, BGM_INFIL_MS), BGM_N(392, BGM_INFIL_MS),
};

static const lippus_note_t g_bgm_boss[BGM_LEN] = {
    BGM_N(880, BGM_BOSS_MS), BGM_N(349, BGM_BOSS_MS), BGM_N(880, BGM_BOSS_MS), BGM_N(784, BGM_BOSS_MS),
    BGM_N(698, BGM_BOSS_MS), BGM_N(349, BGM_BOSS_MS), BGM_N(587, BGM_BOSS_MS), BGM_N(349, BGM_BOSS_MS),
    BGM_N(698, BGM_BOSS_MS), BGM_N(587, BGM_BOSS_MS), BGM_N(784, BGM_BOSS_MS), BGM_N(698, BGM_BOSS_MS),
    BGM_N(659, BGM_BOSS_MS), BGM_N(554, BGM_BOSS_MS), BGM_N(659, BGM_BOSS_MS), BGM_N(554, BGM_BOSS_MS),
    BGM_N(587, BGM_BOSS_MS), BGM_N(349, BGM_BOSS_MS), BGM_N(698, BGM_BOSS_MS), BGM_N(587, BGM_BOSS_MS),
    BGM_N(880, BGM_BOSS_MS), BGM_N(440, BGM_BOSS_MS), BGM_N(784, BGM_BOSS_MS), BGM_N(698, BGM_BOSS_MS),
    BGM_N(784, BGM_BOSS_MS), BGM_N(466, BGM_BOSS_MS), BGM_N(698, BGM_BOSS_MS), BGM_N(659, BGM_BOSS_MS),
    BGM_N(587, BGM_BOSS_MS), BGM_N(659, BGM_BOSS_MS), BGM_N(784, BGM_BOSS_MS), BGM_N(659, BGM_BOSS_MS),
};

static int g_bgm_theme;
static int g_bgm_vol;
static int g_bgm_lvl = BGM_LVL_DEF;
static int g_bgm_total;
static int g_bgm_pos;
static int g_bgm_hold;
static int g_bgm_need_arm;
static int g_bgm_running;
static const lippus_note_t *g_bgm_notes;
static int g_bgm_count;

static int bgm_level_vol(int base) {
    return base * g_bgm_lvl / BGM_LVL_UNIT;
}

static void bgm_set_theme(int theme) {
    const lippus_note_t *notes;
    int count;
    int vol;
    int total;
    int i;
    if (theme != BGM_BOSS_BATTLE) {
        theme = BGM_INFILTRATION;
    }
    if (theme == g_bgm_theme && g_bgm_notes) {
        return;
    }
    if (theme == BGM_BOSS_BATTLE) {
        notes = g_bgm_boss;
        count = BGM_LEN;
        vol = bgm_level_vol(BGM_VOL_BOSS);
    } else {
        notes = g_bgm_infil;
        count = BGM_LEN;
        vol = bgm_level_vol(BGM_VOL_IN);
    }
    total = 0;
    for (i = 0; i < count; i++) {
        total += (int)notes[i].ms;
    }
    g_bgm_theme = theme;
    g_bgm_notes = notes;
    g_bgm_count = count;
    g_bgm_vol = vol;
    g_bgm_total = total > 0 ? total : 1;
    g_bgm_pos = 0;
    g_bgm_running = 0;
    g_bgm_need_arm = 1;
}

static void bgm_arm(int pos) {
    int i;
    int acc;
    int step;
    if (!g_bgm_notes || g_bgm_count <= 0) {
        return;
    }
    if (pos < 0 || pos >= g_bgm_total) {
        pos = 0;
    }
    acc = 0;
    step = 0;
    for (i = 0; i < g_bgm_count; i++) {
        int dur = (int)g_bgm_notes[i].ms;
        if (pos < acc + dur) {
            step = i;
            /* Il firmware riparte dall'attacco del sedicesimo. */
            g_bgm_pos = acc;
            break;
        }
        acc += dur;
    }
    snd_tune(BGM_VOICE, SND_SQUARE, (unsigned)g_bgm_vol, g_bgm_notes + step,
             (unsigned)(g_bgm_count - step));
}

static void bgm_nudge(int dir) {
    int next = g_bgm_lvl + dir;
    int base;
    if (next < 0) {
        next = 0;
    }
    if (next > BGM_LVL_MAX) {
        next = BGM_LVL_MAX;
    }
    if (next == g_bgm_lvl) {
        return;
    }
    g_bgm_lvl = next;
    base = g_bgm_theme == BGM_BOSS_BATTLE ? BGM_VOL_BOSS : BGM_VOL_IN;
    g_bgm_vol = bgm_level_vol(base);
    g_bgm_need_arm = 1;
}

static void bgm_hold(int ms) {
    if (ms > g_bgm_hold) {
        g_bgm_hold = ms;
    }
}

static void bgm_follow(void) {
    int theme;
    if (g_state == ST_PAUSE || g_state == ST_INV || g_state == ST_SLOT) {
        return;
    }
    theme = BGM_INFILTRATION;
    if (g_state == ST_PLAY && g_deck == g_zones - 1 && (unsigned)g_rx < MAP && (unsigned)g_ry < MAP &&
        g_map[ri(g_rx, g_ry)].kind == K_BOSS) {
        theme = BGM_BOSS_BATTLE;
    }
    bgm_set_theme(theme);
}

static void bgm_tick(unsigned frame_ms) {
    if (frame_ms == 0) {
        frame_ms = 1;
    }
    bgm_follow();
    if (g_bgm_lvl <= 0) {
        if (g_bgm_running) {
            snd_voice(BGM_VOICE, SND_OFF, 0, 0, 0);
            g_bgm_running = 0;
        }
        g_bgm_need_arm = 0;
        return;
    }
    if (!g_bgm_notes || g_bgm_total <= 0) {
        return;
    }
    if (g_bgm_running) {
        g_bgm_pos += (int)frame_ms;
        if (g_bgm_pos >= g_bgm_total) {
            g_bgm_pos = 0;
            g_bgm_need_arm = 1;
        }
    }
    if (g_bgm_hold > 0) {
        g_bgm_hold -= (int)frame_ms;
        if (g_bgm_hold > 0) {
            return;
        }
        g_bgm_hold = 0;
        g_bgm_need_arm = 1;
    }
    if (!g_bgm_need_arm) {
        return;
    }
    g_bgm_need_arm = 0;
    g_bgm_running = 1;
    bgm_arm(g_bgm_pos);
}

static void sfx(int id) {
    switch (id) {
    case SFX_PULSE:
        sfx_sweep(0, SND_SQUARE, 1180, 240, 150, 90);
        break;
    case SFX_OC:
        sfx_sweep(0, SND_SQUARE, 1520, 180, 180, 160);
        sfx_sweep(1, SND_SQUARE, 760, 90, 140, 180);
        bgm_hold(180);
        break;
    case SFX_RAIL:
        sfx_sweep(0, SND_SQUARE, 1800, 70, 200, 220);
        sfx_sweep(3, SND_NOISE, 3200, 140, 170, 200);
        break;
    case SFX_BLADE:
        sfx_sweep(1, SND_TRIANGLE, 420, 130, 160, 140);
        sfx_sweep(3, SND_NOISE, 2400, 600, 100, 120);
        bgm_hold(140);
        break;
    case SFX_PARRY:
        sfx_sweep(0, SND_SQUARE, 1760, 2640, 180, 90);
        sfx_sweep(1, SND_TRIANGLE, 880, 1320, 150, 120);
        bgm_hold(120);
        break;
    case SFX_VENT:
        sfx_sweep(1, SND_TRIANGLE, 520, 1040, 160, 160);
        sfx_sweep(3, SND_NOISE, 3200, 900, 80, 100);
        bgm_hold(160);
        break;
    case SFX_ALARM:
        sfx_sweep(2, SND_SQUARE, 310, 140, 170, 280);
        break;
    case SFX_THROW:
        sfx_sweep(1, SND_TRIANGLE, 260, 620, 130, 110);
        bgm_hold(110);
        break;
    case SFX_BOOM:
        sfx_sweep(2, SND_SQUARE, 190, 40, 210, 360);
        sfx_sweep(3, SND_NOISE, 1600, 80, 200, 400);
        break;
    case SFX_SLOW_IN:
        sfx_sweep(2, SND_TRIANGLE, 640, 110, 150, 280);
        break;
    case SFX_SLOW_OUT:
        sfx_sweep(2, SND_TRIANGLE, 110, 640, 140, 200);
        break;
    case SFX_DOOR:
        sfx_sweep(2, SND_SQUARE, 140, 70, 140, 220);
        sfx_sweep(3, SND_NOISE, 2200, 700, 120, 200);
        break;
    case SFX_LOCK:
        sfx_sweep(1, SND_SQUARE, 150, 110, 160, 160);
        bgm_hold(160);
        break;
    case SFX_PICK:
        sfx_sweep(1, SND_TRIANGLE, 660, 1320, 150, 140);
        bgm_hold(140);
        break;
    case SFX_DROID:
        sfx_sweep(0, SND_SQUARE, 920, 1480, 110, 100);
        break;
    case SFX_HIT:
        sfx_sweep(0, SND_SQUARE, 280, 60, 190, 180);
        sfx_sweep(3, SND_NOISE, 1400, 200, 150, 160);
        break;
    case SFX_SCATTER:
        sfx_sweep(0, SND_SQUARE, 220, 70, 190, 160);
        sfx_sweep(3, SND_NOISE, 1800, 200, 170, 140);
        break;
    case SFX_MINI:
        sfx_sweep(0, SND_SQUARE, 1500, 900, 90, 45);
        break;
    case SFX_MINE:
        sfx_sweep(2, SND_SQUARE, 700, 900, 120, 50);
        break;
    case SFX_DEATH:
        sfx_sweep(0, SND_SQUARE, 520, 40, 200, 520);
        sfx_sweep(3, SND_NOISE, 900, 80, 180, 480);
        break;
    case SFX_STEP:
        sfx_sweep(2, SND_TRIANGLE, 90, 50, 80, 70);
        break;
    case SFX_DRY:
        sfx_sweep(1, SND_SQUARE, 180, 90, 80, 40);
        bgm_hold(40);
        break;
    default:
        break;
    }
}

static void bake_tiles(void) {
    int t, y, x;
    for (t = 0; t < TID_COUNT; t++) {
        const uint8_t (*tile)[16] = ROOM_TILESET[t];
        int keyed = t >= TID_IWALL_H && t <= TID_PIPE_V;
        for (y = 0; y < 16; y++) {
            for (x = 0; x < 16; x++) {
                uint8_t ix = tile[y][x];
                if (keyed && ix == 0) {
                    ix = TILE_FLOOR_PLATE[y][x];
                    if (ix == 0) {
                        ix = 1;
                    }
                }
                g_tile_rgb[t][y * 16 + x] = SCI_FI_PALETTE_32[ix];
            }
        }
    }
}

static void blit(int x, int y, const uint8_t *src, int w, int h, int flipx, int flipy) {
    int row, col;
    if (w <= 0 || h <= 0 || w > 32 || h > 32) {
        return;
    }
    for (row = 0; row < h; row++) {
        int sy = flipy ? h - 1 - row : row;
        const uint8_t *s = src + sy * w;
        uint16_t *d = g_scratch + row * w;
        for (col = 0; col < w; col++) {
            int sx = flipx ? w - 1 - col : col;
            uint8_t ix = s[sx];
            d[col] = ix ? SCI_FI_PALETTE_32[ix] : LIPPUS_MAGENTA;
        }
    }
    gfx_blit(x + g_sox, y + g_soy, w, h, g_scratch, 1, LIPPUS_MAGENTA);
}

static void blit_scaled(int x, int y, const uint8_t *src, int sw, int sh, int dw, int dh) {
    int row, col;
    if (dw <= 0 || dh <= 0 || dw > 32 || dh > 32) {
        return;
    }
    for (row = 0; row < dh; row++) {
        int sy = row * sh / dh;
        for (col = 0; col < dw; col++) {
            int sx = col * sw / dw;
            uint8_t ix = src[sy * sw + sx];
            g_scratch[row * dw + col] = ix ? SCI_FI_PALETTE_32[ix] : LIPPUS_MAGENTA;
        }
    }
    gfx_blit(x + g_sox, y + g_soy, dw, dh, g_scratch, 1, LIPPUS_MAGENTA);
}

static void tile_at(int x, int y, int tid) {
    if ((unsigned)tid >= TID_COUNT) {
        tid = 0;
    }
    gfx_blit(x + g_sox, y + g_soy, 16, 16, g_tile_rgb[tid], 0, 0);
}

static int text_w(const char *s, int scale) {
    int n = 0;
    while (s[n]) {
        n++;
    }
    return n * 9 * scale;
}

static void text(int x, int y, const char *s, int idx, int scale) {
    uint16_t col = C(idx);
    uint16_t sh = C(COL_VOID_BLACK);
    if (scale < 1) {
        scale = 1;
    }
    if (x < 0) {
        x = (320 - text_w(s, scale)) / 2;
        if (x < 0) {
            x = 0;
        }
    }
    while (*s) {
        char ch = *s++;
        const uint8_t *g;
        int row, colb;
        if (ch >= 'a' && ch <= 'z') {
            ch = (char)(ch - 32);
        }
        if (ch < 32 || ch > 95) {
            ch = '?';
        }
        g = GALACTIC_FONT_8X8[ch - 32];
        for (row = 0; row < 8; row++) {
            uint8_t bits = g[row];
            for (colb = 0; colb < 8; colb++) {
                if (bits & (uint8_t)(0x80 >> colb)) {
                    gfx_fill_rect(x + colb * scale + scale, y + row * scale + scale, scale, scale, sh);
                }
            }
        }
        for (row = 0; row < 8; row++) {
            uint8_t bits = g[row];
            for (colb = 0; colb < 8; colb++) {
                if (bits & (uint8_t)(0x80 >> colb)) {
                    gfx_fill_rect(x + colb * scale, y + row * scale, scale, scale, col);
                }
            }
        }
        x += 9 * scale;
    }
}

static void fmt_u(char *d, unsigned n) {
    char tmp[8];
    int i = 0;
    int j = 0;
    if (n == 0) {
        d[0] = '0';
        d[1] = 0;
        return;
    }
    while (n && i < 7) {
        tmp[i++] = (char)('0' + (n % 10));
        n /= 10;
    }
    while (i > 0) {
        d[j++] = tmp[--i];
    }
    d[j] = 0;
}

static int solid_tid(int tid) {
    return tid == TID_WALL_HULL || tid == TID_CRATE_COVER || tid == TID_DOOR_CLOSED ||
           tid == TID_DOOR_LOCKED || (tid >= TID_IWALL_H && tid <= TID_PIPE_V);
}

static int solid_at(int x, int y) {
    if (x < 0 || y < 0 || x >= 320 || y >= 224) {
        return 1;
    }
    if (g_gate_kind && !g_gate_open && (x >> 4) == g_gate_tx && (y >> 4) == g_gate_ty) {
        return 1;
    }
    return solid_tid(g_tiles[y >> 4][x >> 4]);
}

static int box_hit(int x, int y, int hw, int hh) {
    return solid_at(x - hw, y - hh) || solid_at(x + hw, y - hh) || solid_at(x - hw, y + hh) ||
           solid_at(x + hw, y + hh);
}

static int prop_blocks(int x, int y, int hw, int hh) {
    int i;
    for (i = 0; i < MAX_CRATE; i++) {
        if (g_crate[i].on && iabs(g_crate[i].x - x) < hw + 8 && iabs(g_crate[i].y - y) < hh + 8) {
            return 1;
        }
    }
    for (i = 0; i < MAX_BAR; i++) {
        if (g_bar[i].on && iabs(g_bar[i].x - x) < hw + 7 && iabs(g_bar[i].y - y) < hh + 7) {
            return 1;
        }
    }
    return 0;
}

static int crate_at_point(int x, int y) {
    int i;
    for (i = 0; i < MAX_CRATE; i++) {
        if (g_crate[i].on && iabs(g_crate[i].x - x) < 8 && iabs(g_crate[i].y - y) < 8) {
            return 1;
        }
    }
    return 0;
}

static void try_move(int *x, int *y, int dx, int dy, int hw, int hh) {
    int nx = *x + dx;
    int ny;
    if (!box_hit(nx, *y, hw, hh) && !prop_blocks(nx, *y, hw, hh)) {
        *x = nx;
    }
    ny = *y + dy;
    if (!box_hit(*x, ny, hw, hh) && !prop_blocks(*x, ny, hw, hh)) {
        *y = ny;
    }
}

static int grid_phase(int tx, int ty) {
    if (g_grid_off > 0) {
        return 0;
    }
    return (g_frame / 16 + tx + ty) & 3;
}

static int crate_covers(int tx, int ty) {
    int i;
    int x = tx * 16 + 8;
    int y = ty * 16 + 8;
    for (i = 0; i < MAX_CRATE; i++) {
        if (g_crate[i].on && iabs(g_crate[i].x - x) < 8 && iabs(g_crate[i].y - y) < 8) {
            return 1;
        }
    }
    return 0;
}

static int flame_cell(int tx, int ty) {
    int i, k;
    for (i = 0; i < g_nvent; i++) {
        int blocked = 0;
        if (!g_vent[i].on) {
            continue;
        }
        if (((g_frame / 22 + g_vent[i].tx) % 3) != 2) {
            continue;
        }
        for (k = 1; k <= 2; k++) {
            int cx = g_vent[i].tx + NX[g_vent[i].dir] * k;
            int cy = g_vent[i].ty + NY[g_vent[i].dir] * k;
            if (cx < 0 || cy < 0 || cx >= COLS || cy >= ROWS) {
                break;
            }
            if (solid_tid(g_tiles[cy][cx]) || crate_covers(cx, cy)) {
                blocked = 1;
            }
            if (blocked) {
                break;
            }
            if (cx == tx && cy == ty) {
                return 1;
            }
        }
    }
    return 0;
}

static int hazard_dmg(int x, int y) {
    int tx, ty, tid;
    if (x < 0 || y < 0 || x >= 320 || y >= 224) {
        return 0;
    }
    tx = x >> 4;
    ty = y >> 4;
    tid = g_tiles[ty][tx];
    if (tid == TID_HAZARD_GRID_OFF && grid_phase(tx, ty) == 3) {
        return 14;
    }
    if (flame_cell(tx, ty)) {
        return 18;
    }
    return 0;
}

static int los(int x0, int y0, int x1, int y1) {
    int dx = x1 - x0;
    int dy = y1 - y0;
    int steps = iabs(dx) > iabs(dy) ? iabs(dx) : iabs(dy);
    int i;
    steps /= 8;
    if (steps < 1) {
        steps = 1;
    }
    for (i = 1; i < steps; i++) {
        int x = x0 + dx * i / steps;
        int y = y0 + dy * i / steps;
        if (solid_at(x, y)) {
            return 0;
        }
    }
    return 1;
}

static int in_cone(int x, int y) {
    int dx = x - g_px;
    int dy = y - g_py;
    int dot = dx * DX[g_face] + dy * DY[g_face];
    int cross = dx * DY[g_face] - dy * DX[g_face];
    if (dot <= 0) {
        return 0;
    }
    return iabs(cross) <= dot + 10;
}

static void wipe_actors(void) {
    int i;
    for (i = 0; i < MAX_EN; i++) {
        g_enemy[i].on = 0;
    }
    for (i = 0; i < MAX_SHOT; i++) {
        g_shot[i].on = 0;
    }
    for (i = 0; i < MAX_PICK; i++) {
        g_pick[i].on = 0;
    }
    for (i = 0; i < MAX_MINE; i++) {
        g_mine[i].on = 0;
    }
    for (i = 0; i < MAX_BAR; i++) {
        g_bar[i].on = 0;
    }
    for (i = 0; i < MAX_CRATE; i++) {
        g_crate[i].on = 0;
        g_crate[i].vx = 0;
        g_crate[i].vy = 0;
    }
    for (i = 0; i < MAX_FX; i++) {
        g_fx[i].on = 0;
    }
    g_nvent = 0;
    g_ncrush = 0;
    g_nbar = 0;
    g_ncrate = 0;
    g_nmine = 0;
    g_bn = 0;
    g_rail_t = 0;
    g_slash = 0;
}

static void stamp_doors(void) {
    Room *r = &g_map[ri(g_rx, g_ry)];
    int d;
    for (d = 0; d < 4; d++) {
        int st = r->door[d];
        int tid = TID_WALL_HULL;
        int nx, ny, seen;
        if (!st) {
            continue;
        }
        nx = g_rx + NX[d];
        ny = g_ry + NY[d];
        seen = inside(nx, ny) && g_map[ri(nx, ny)].visited;
        if (st == D_OPEN) {
            tid = seen ? TID_DOOR_OPEN : TID_FOG;
        } else if (st == D_LOCKED) {
            tid = TID_DOOR_LOCKED;
        } else {
            tid = TID_DOOR_CLOSED;
        }
        if (d == 0 || d == 2) {
            int y = d == 0 ? 0 : 13;
            g_tiles[y][9] = (uint8_t)tid;
            g_tiles[y][10] = (uint8_t)tid;
        } else {
            int x = d == 3 ? 0 : 19;
            g_tiles[6][x] = (uint8_t)tid;
            g_tiles[7][x] = (uint8_t)tid;
        }
    }
}

static void seed_trial_props(const Room *r);

/* 18 stanze normali e, in piu', una nascosta. */
#define NORMAL_MAX 18
#define ART_MAX (NORMAL_MAX + 1)
static char g_art[ART_MAX][14][21];
static uint8_t g_art_ok[ART_MAX];
static uint8_t g_art_i[8][8];
#define ACT_MAX 24
static uint8_t g_act_on[ART_MAX];
static uint8_t g_act_n[ART_MAX];
static uint8_t g_act_k[ART_MAX][ACT_MAX];
static uint8_t g_act_x[ART_MAX][ACT_MAX];
static uint8_t g_act_y[ART_MAX][ACT_MAX];
static uint8_t g_act_v[ART_MAX][ACT_MAX];

static void clear_room_art(void) {
    int x, y;
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            g_art_i[x][y] = 255;
        }
    }
    for (x = 0; x < ART_MAX; x++) {
        g_art_ok[x] = 0;
        g_act_on[x] = 0;
        g_act_n[x] = 0;
    }
}

static void put_art_line(int slot, int row, const char *s) {
    int k = 0;
    while (k < 20 && s[k] && s[k] != '\n' && s[k] != '\r') {
        g_art[slot][row][k] = s[k];
        k++;
    }
    while (k < 20) {
        g_art[slot][row][k++] = '.';
    }
    g_art[slot][row][20] = 0;
}

static void place_barrel(int x, int y, int loot) {
    if (g_nbar >= MAX_BAR) {
        return;
    }
    g_bar[g_nbar].x = x;
    g_bar[g_nbar].y = y;
    g_bar[g_nbar].hp = 16;
    g_bar[g_nbar].loot = loot;
    g_bar[g_nbar].on = 1;
    g_nbar++;
}

static int listed_hatch(int slot, int tx, int ty) {
    int i;
    if (slot < 0 || slot >= ART_MAX) {
        return 0;
    }
    for (i = 0; i < g_act_n[slot]; i++) {
        if (g_act_k[slot][i] == AK_HATCH && g_act_x[slot][i] == tx && g_act_y[slot][i] == ty) {
            return 1;
        }
    }
    return 0;
}

static void build_geometry(void) {
    const Room *r = &g_map[ri(g_rx, g_ry)];
    int ty, tx;
    int rails[2];
    int nrail = 0;
    wipe_actors();
    g_btn_on = 0;
    g_gate_kind = 0;
    g_gate_open = 0;
    g_gate_timer = 0;
    {
        int slot = g_art_i[g_rx][g_ry];
        int authored = slot < ART_MAX && g_art_ok[slot];
        for (ty = 0; ty < ROWS; ty++) {
            for (tx = 0; tx < COLS; tx++) {
                char ch = authored ? g_art[slot][ty][tx] : TMPL[r->tmpl][ty][tx];
            int tid = TID_FLOOR_PLATE;
            if (ch == '#') {
                tid = TID_WALL_HULL;
            } else if (ch == 'C') {
                tid = TID_CRATE_COVER;
            } else if (ch == ',') {
                tid = TID_FLOOR_GRATE;
            } else if (ch == 'G') {
                tid = TID_HAZARD_GRID_OFF;
            } else if (ch == 'V') {
                tid = TID_HAZARD_VENT;
                if (g_nvent < MAX_VENT) {
                    int dir = 1;
                    if (tx == 0) {
                        dir = 1;
                    } else if (tx == 19) {
                        dir = 3;
                    } else if (ty == 0) {
                        dir = 2;
                    } else {
                        dir = 0;
                    }
                    g_vent[g_nvent].tx = tx;
                    g_vent[g_nvent].ty = ty;
                    g_vent[g_nvent].dir = dir;
                    g_vent[g_nvent].on = 1;
                    g_nvent++;
                }
            } else if (ch == 'R') {
                tid = TID_FLOOR_GRATE;
                if (nrail == 0 || rails[nrail - 1] != ty) {
                    if (nrail < 2) {
                        rails[nrail++] = ty;
                    }
                }
            } else if (ch == '[') {
                tid = TID_IWALL_HL;
            } else if (ch == '-') {
                tid = TID_IWALL_H;
            } else if (ch == ']') {
                tid = TID_IWALL_HR;
            } else if (ch == '|') {
                tid = TID_IWALL_V;
            } else if (ch == 'P') {
                tid = TID_IWALL_PILLAR;
            } else if (ch == 'T') {
                tid = TID_MACH_CONSOLE;
            } else if (ch == 'S') {
                tid = TID_MACH_SERVER;
            } else if (ch == 'N') {
                tid = TID_MACH_GENERATOR;
            } else if (ch == '=') {
                tid = TID_PIPE_H;
            } else if (ch == '!') {
                tid = TID_PIPE_V;
            } else if (ch == 'Z') {
                tid = TID_FLOOR_CAUTION;
            } else if (ch == '+') {
                tid = TID_FLOOR_PAD;
            } else if (ch == 'B' || ch == 'H' || ch == 'E' || ch == 'M') {
                int loot = BL_NONE;
                tid = TID_FLOOR_PLATE;
                if (!(r->hatch && listed_hatch(slot, tx, ty))) {
                    if (ch == 'H') {
                        loot = BL_MED;
                    } else if (ch == 'E') {
                        loot = BL_SH;
                    } else if (ch == 'M') {
                        loot = BL_AMMO;
                    }
                    place_barrel(tx * 16 + 8, ty * 16 + 8, loot);
                }
            }
            g_tiles[ty][tx] = (uint8_t)tid;
            }
        }
    }
    for (tx = 0; tx < nrail && g_ncrush < MAX_CRUSH; tx++) {
        g_crush[g_ncrush].x = 40;
        g_crush[g_ncrush].y = rails[tx] * 16 + 8;
        g_crush[g_ncrush].dir = (tx & 1) ? -1 : 1;
        g_crush[g_ncrush].minx = 24;
        g_crush[g_ncrush].maxx = 296;
        g_crush[g_ncrush].on = 1;
        g_ncrush++;
    }
    stamp_doors();
    seed_trial_props(r);
}

static int spawn_cell_ok(int tx, int ty) {
    int tid;
    if (tx < 2 || ty < 2 || tx > 17 || ty > 11) {
        return 0;
    }
    if ((tx == 9 || tx == 10) && (ty < 4 || ty > 9)) {
        return 0;
    }
    if ((ty == 6 || ty == 7) && (tx < 4 || tx > 15)) {
        return 0;
    }
    tid = g_tiles[ty][tx];
    return tid == TID_FLOOR_PLATE || tid == TID_FLOOR_GRATE || tid == TID_FLOOR_CAUTION ||
           tid == TID_FLOOR_PAD;
}

static int take_prop_cell(int *tx, int *ty, int ax, int ay) {
    static const int ox[8] = {4, 15, 4, 15, 6, 13, 3, 16};
    static const int oy[8] = {10, 4, 4, 10, 9, 4, 9, 5};
    int i;
    int px = g_px >> 4;
    int py = g_py >> 4;
    for (i = 0; i < 8; i++) {
        if (ox[i] == ax && oy[i] == ay) {
            continue;
        }
        if (!spawn_cell_ok(ox[i], oy[i])) {
            continue;
        }
        if (iabs(ox[i] - px) + iabs(oy[i] - py) < 3) {
            continue;
        }
        *tx = ox[i];
        *ty = oy[i];
        return 1;
    }
    return 0;
}

static int row_open(int ty) {
    int tx;
    int n = 0;
    if (ty < 2 || ty > 11) {
        return 0;
    }
    for (tx = 2; tx <= 17; tx++) {
        if (!solid_tid(g_tiles[ty][tx])) {
            n++;
        }
    }
    return n >= 14;
}

/* Sui primi ponti i disegni di stanza non hanno barili ne' binari.
   Le tre casse sulle pedane le mette la mappa, non questo riempimento. */
static void seed_trial_props(const Room *r) {
    int tx, ty, ax, ay, py;
    int slot = g_art_i[g_rx][g_ry];
    if (r->kind == K_SECRET) {
        return;
    }
    if (slot < ART_MAX && g_act_on[slot]) {
        return;
    }
    ax = -1;
    ay = -1;
    if (g_deck < 15 && g_ncrate == 0 &&
        (r->kind == K_START || (r->kind == K_COMBAT && r->dist <= 2)) &&
        take_prop_cell(&tx, &ty, ax, ay)) {
        g_crate[0].x = tx * 16 + 8;
        g_crate[0].y = ty * 16 + 8;
        g_crate[0].hx = g_crate[0].x;
        g_crate[0].hy = g_crate[0].y;
        g_crate[0].gx = g_crate[0].x;
        g_crate[0].gy = g_crate[0].y;
        g_crate[0].secret = 0;
        g_crate[0].on = 1;
        g_ncrate = 1;
        ax = tx;
        ay = ty;
    }
    if (g_deck >= 15) {
        return;
    }
    if ((r->kind == K_START || (r->kind == K_COMBAT && r->dist <= 2)) && g_nbar == 0 &&
        take_prop_cell(&tx, &ty, ax, ay)) {
        place_barrel(tx * 16 + 8, ty * 16 + 8, BL_NONE);
    }
    if (r->trick || r->kind != K_COMBAT || r->dist != 1 || g_ncrush > 0) {
        return;
    }
    py = g_py >> 4;
    for (ty = 3; ty <= 10; ty++) {
        if (ty == 6 || ty == 7 || iabs(ty - py) < 2 || !row_open(ty)) {
            continue;
        }
        g_crush[g_ncrush].x = 48;
        g_crush[g_ncrush].y = ty * 16 + 8;
        g_crush[g_ncrush].dir = 1;
        g_crush[g_ncrush].minx = 32;
        g_crush[g_ncrush].maxx = 288;
        g_crush[g_ncrush].on = 1;
        g_ncrush++;
        break;
    }
}

static int pick_cell(int *ox, int *oy) {
    int n, i, tx, ty;
    for (n = 0; n < 40; n++) {
        tx = 2 + (int)(rnd() % 16);
        ty = 2 + (int)(rnd() % 10);
        if (!spawn_cell_ok(tx, ty)) {
            continue;
        }
        *ox = tx * 16 + 8;
        *oy = ty * 16 + 8;
        if (iabs(*ox - g_px) + iabs(*oy - g_py) < 48) {
            continue;
        }
        if (prop_blocks(*ox, *oy, 4, 4)) {
            continue;
        }
        for (i = 0; i < MAX_EN; i++) {
            if (g_enemy[i].on && iabs(g_enemy[i].x - *ox) < 20 && iabs(g_enemy[i].y - *oy) < 20) {
                break;
            }
        }
        if (i == MAX_EN) {
            return 1;
        }
    }
    return 0;
}

static int spawn_pick(int x, int y, int kind, int val) {
    int i;
    for (i = 0; i < MAX_PICK; i++) {
        if (!g_pick[i].on) {
            g_pick[i].x = x;
            g_pick[i].y = y;
            g_pick[i].kind = kind;
            g_pick[i].val = val;
            g_pick[i].on = 1;
            return 1;
        }
    }
    return 0;
}

static void queue_boom(int x, int y, int dmg);

static void burst_barrel(int i) {
    int x, y, loot;
    if (i < 0 || i >= MAX_BAR || !g_bar[i].on) {
        return;
    }
    x = g_bar[i].x;
    y = g_bar[i].y;
    loot = g_bar[i].loot;
    g_bar[i].on = 0;
    if (loot == BL_MED) {
        spawn_pick(x, y, PK_MED, 35);
    } else if (loot == BL_SH) {
        spawn_pick(x, y, PK_SH, 25);
    } else if (loot == BL_AMMO) {
        spawn_pick(x, y, PK_FUS, 12);
    }
    queue_boom(x, y, 36);
}

static char room_cell(int id, int x, int y) {
    int rx = id % MAP;
    int ry = id / MAP;
    int slot = g_art_i[rx][ry];
    if (slot < ART_MAX && g_art_ok[slot]) {
        return g_art[slot][y][x];
    }
    return TMPL[g_map[id].tmpl][y][x];
}

/* Prima riga di almeno tre pedane, in orizzontale e poi in verticale.
   Le mete sono le prime tre di quella riga. */
static int find_pad_run(int id, int gx[3], int gy[3]) {
    int y, x, run;
    for (y = 0; y < ROWS; y++) {
        run = 0;
        for (x = 0; x < COLS; x++) {
            if (room_cell(id, x, y) == '+') {
                run++;
                if (run >= 3) {
                    gx[0] = x - 2;
                    gx[1] = x - 1;
                    gx[2] = x;
                    gy[0] = y;
                    gy[1] = y;
                    gy[2] = y;
                    return 1;
                }
            } else {
                run = 0;
            }
        }
    }
    for (x = 0; x < COLS; x++) {
        run = 0;
        for (y = 0; y < ROWS; y++) {
            if (room_cell(id, x, y) == '+') {
                run++;
                if (run >= 3) {
                    gy[0] = y - 2;
                    gy[1] = y - 1;
                    gy[2] = y;
                    gx[0] = x;
                    gx[1] = x;
                    gx[2] = x;
                    return 1;
                }
            } else {
                run = 0;
            }
        }
    }
    return 0;
}

static int authored_crate_count(int id) {
    int rx = id % MAP;
    int ry = id / MAP;
    int slot = g_art_i[rx][ry];
    int n = 0;
    int i;
    if (slot >= ART_MAX || !g_act_on[slot]) {
        return 0;
    }
    for (i = 0; i < g_act_n[slot]; i++) {
        if (g_act_k[slot][i] == 7) {
            n++;
        }
    }
    return n;
}

/* Arma sulle zone 1, 16 e 31. Altrove un medkit. L'invulnerabilità la
   assegna raise_zone, e solo alla stanza già prevista da questo premio. */
static int align_prize(void) {
    if (g_deck == 0 || g_deck == 15 || g_deck == 30) {
        return 2;
    }
    return 1;
}

/* Tre casse messe in mappa puntano alle tre pedane in fila.
   Senza quella riga la meta non è la casella di partenza. */
static void bind_crate_pads(void) {
    int gx[3], gy[3];
    int i;
    int id = ri(g_rx, g_ry);
    if (g_ncrate < 3 || !find_pad_run(id, gx, gy)) {
        for (i = 0; i < 3; i++) {
            g_crate[i].gx = -100;
            g_crate[i].gy = -100;
        }
        return;
    }
    for (i = 0; i < 3; i++) {
        g_crate[i].gx = gx[i] * 16 + 8;
        g_crate[i].gy = gy[i] * 16 + 8;
    }
}

static void spawn_enemy(int kind, int x, int y, int mark) {
    int i;
    Enemy *e = 0;
    for (i = 0; i < MAX_EN; i++) {
        if (!g_enemy[i].on) {
            e = &g_enemy[i];
            break;
        }
    }
    if (!e) {
        return;
    }
    e->on = 1;
    e->kind = kind;
    e->mark = mark;
    e->x = x;
    e->y = y;
    e->cd = 20 + (int)(rnd() % 20);
    e->burst = 0;
    e->shield = kind == EK_ELITE ? 1 : 0;
    e->kt = 0;
    e->kvx = 0;
    e->kvy = 0;
    e->strafe = 1;
    if (kind == EK_GRUNT) {
        e->hp = scaled_hp(30);
    } else if (kind == EK_DROID) {
        e->hp = scaled_hp(16);
        sfx(SFX_DROID);
    } else if (kind == EK_ELITE) {
        e->hp = scaled_hp(52);
    } else if (kind == EK_BRUTE) {
        e->hp = scaled_hp(120);
    } else {
        e->hp = 220 + g_deck * 15;
    }
    e->maxhp = e->hp;
}

static void spawn_mine(void) {
    int x, y, i;
    if (g_nmine >= MAX_MINE || !pick_cell(&x, &y)) {
        return;
    }
    for (i = 0; i < MAX_MINE; i++) {
        if (!g_mine[i].on) {
            g_mine[i].x = x;
            g_mine[i].y = y;
            g_mine[i].fuse = -1;
            g_mine[i].on = 1;
            g_nmine++;
            return;
        }
    }
}

static void spawn_pack(int n) {
    int i, x, y;
    int skipped = 0;
    Room *r = &g_map[ri(g_rx, g_ry)];
    if (n > MAX_EN) {
        n = MAX_EN;
    }
    for (i = 0; i < n; i++) {
        if (r->down & (uint8_t)(1u << i)) {
            skipped++;
            continue;
        }
        if (pick_cell(&x, &y)) {
            spawn_enemy(pack_kind(i), x, y, i);
        }
    }
    if (n > 0 && skipped == n) {
        r->cleared = 1;
    }
}

/* Lo scatter è in zona 0, il rail dalla 15, il minigun dalla 30.
   Da lì in poi le munizioni girano: più l'arma è forte, più sono rare. */
static void lay_ammo(void) {
    int x, y;
    if ((rnd() % 2) == 0 && pick_cell(&x, &y)) {
        spawn_pick(x, y, PK_FUS, 12);
    }
    if (g_deck >= 30) {
        if ((rnd() % 5) == 0 && pick_cell(&x, &y)) {
            spawn_pick(x, y, PK_YEL, 8);
        }
    } else if (g_deck >= 15) {
        if ((rnd() % 3) == 0 && pick_cell(&x, &y)) {
            spawn_pick(x, y, PK_YEL, 16);
        }
    }
}

static void spawn_population(void) {
    Room *r = &g_map[ri(g_rx, g_ry)];
    int x, y;
    int tier = zone_tier();
    int sig = tier == 0 ? PK_WSC : (tier == 1 ? PK_WRA : PK_WMI);
    int bit = tier == 0 ? 2 : (tier == 1 ? 4 : 8);
    int mines;
    int slot = g_art_i[g_rx][g_ry];
    g_rng = g_seed ^ ((uint32_t)g_rx << 16) ^ ((uint32_t)g_ry * 0x45D9F3Bu);
    if (!g_rng) {
        g_rng = 1;
    }
    if (slot < ART_MAX && g_act_on[slot]) {
        int i;
        int enemies = 0;
        int picks = 0;
        if (!r->looted) {
            for (i = 0; i < g_act_n[slot]; i++) {
                int k = g_act_k[slot][i];
                int ax = g_act_x[slot][i] * 16 + 8;
                int ay = g_act_y[slot][i] * 16 + 8;
                int val = g_act_v[slot][i];
                if (k == 6 && g_nmine < MAX_MINE) {
                    int m;
                    for (m = 0; m < MAX_MINE; m++) {
                        if (!g_mine[m].on) {
                            g_mine[m].x = ax;
                            g_mine[m].y = ay;
                            g_mine[m].fuse = -1;
                            g_mine[m].on = 1;
                            g_nmine++;
                            break;
                        }
                    }
                } else if (k == 7 && g_ncrate < MAX_CRATE &&
                           !(r->hatch && listed_hatch(slot, g_act_x[slot][i], g_act_y[slot][i]))) {
                    int c;
                    for (c = 0; c < MAX_CRATE; c++) {
                        if (!g_crate[c].on) {
                            g_crate[c].x = ax;
                            g_crate[c].y = ay;
                            g_crate[c].hx = ax;
                            g_crate[c].hy = ay;
                            g_crate[c].gx = ax;
                            g_crate[c].gy = ay;
                            g_crate[c].secret = 0;
                            g_crate[c].on = 1;
                            g_ncrate++;
                            break;
                        }
                    }
                } else if (k >= 8 && k <= 17 && picks < MAX_PICK) {
                    int pk = PK_MED;
                    if (k == 9) {
                        pk = PK_SH;
                    } else if (k == 10) {
                        pk = PK_FUS;
                    } else if (k == 11) {
                        pk = PK_YEL;
                    } else if (k == 12) {
                        pk = PK_RED;
                    } else if (k == 13) {
                        pk = PK_KEY;
                    } else if (k == 14) {
                        pk = PK_DATA;
                    } else if (k == 15) {
                        pk = PK_WSC;
                    } else if (k == 16) {
                        pk = PK_WRA;
                    } else if (k == 17) {
                        pk = PK_WMI;
                    }
                    if (spawn_pick(ax, ay, pk, val)) {
                        picks++;
                    }
                }
            }
            r->looted = 1;
        }
        if (!r->cleared) {
            int alive = 0;
            for (i = 0; i < g_act_n[slot] && enemies < MAX_EN; i++) {
                int k = g_act_k[slot][i];
                int ek = -1;
                if (k == 1) {
                    ek = EK_GRUNT;
                } else if (k == 2) {
                    ek = EK_DROID;
                } else if (k == 3) {
                    ek = EK_ELITE;
                } else if (k == 4) {
                    ek = EK_BRUTE;
                } else if (k == 5) {
                    ek = EK_BOSS;
                }
                if (ek >= 0) {
                    if (r->down & (uint8_t)(1u << enemies)) {
                        enemies++;
                        continue;
                    }
                    spawn_enemy(ek, g_act_x[slot][i] * 16 + 8, g_act_y[slot][i] * 16 + 8, enemies);
                    enemies++;
                    alive++;
                }
            }
            if (alive == 0 || r->kind == K_START) {
                r->cleared = 1;
            }
        }
        if (r->kind == K_START) {
            r->cleared = 1;
            r->looted = 1;
        }
        bind_crate_pads();
        return;
    }
    if (r->kind == K_START || r->kind == K_SECRET) {
        r->cleared = 1;
        r->looted = 1;
        return;
    }
    if (!r->looted && r->kind == K_LOOT) {
        if (pick_cell(&x, &y)) {
            int kit = 35;
            if (g_deck >= 32) {
                kit = 0;
            } else if (g_deck >= 16) {
                kit = 70;
            } else if (g_deck < 6) {
                kit = 15;
            }
            spawn_pick(x, y, PK_MED, kit);
        }
        if (pick_cell(&x, &y)) {
            spawn_pick(x, y, PK_FUS, 16);
        }
        if (g_deck >= 15 && pick_cell(&x, &y)) {
            spawn_pick(x, y, PK_YEL, g_deck >= 30 ? 8 : 18);
        }
        if (g_deck >= 22 && pick_cell(&x, &y)) {
            spawn_pick(x, y, PK_FUS, 12);
        }
        if (g_deck >= 8 && pick_cell(&x, &y)) {
            spawn_pick(x, y, PK_SH, 25);
        }
        if (g_deck >= 28 && pick_cell(&x, &y)) {
            spawn_pick(x, y, (g_deck >= 38) ? PK_RED : PK_DATA, 1);
        }
        r->looted = 1;
        r->cleared = 1;
        return;
    }
    if (r->kind == K_KEY && !r->looted) {
        if (pick_cell(&x, &y)) {
            if (g_held & bit) {
                if (tier == 0) {
                    spawn_pick(x, y, PK_FUS, 20);
                } else {
                    spawn_pick(x, y, PK_YEL, tier == 2 ? 10 : 22);
                }
            } else {
                spawn_pick(x, y, sig, 1);
            }
        }
        r->looted = 1;
    }
    if (r->kind == K_KEY && !r->keyed && pick_cell(&x, &y)) {
        spawn_pick(x, y, PK_KEY, 1);
    }
    if (r->cleared) {
        return;
    }
    if (r->kind == K_BOSS) {
        if (r->down & 1u) {
            r->cleared = 1;
            return;
        }
        spawn_enemy(EK_BOSS, 160, 104, 0);
        return;
    }
    if (!r->looted && r->kind == K_COMBAT) {
        if ((rnd() % 5) == 0 && pick_cell(&x, &y)) {
            int roll = (int)(rnd() % 10);
            int kit = 15;
            if (roll >= 8 && g_deck >= 24) {
                kit = 0;
            } else if (roll >= 6) {
                kit = 70;
            } else if (roll >= 3) {
                kit = 35;
            }
            spawn_pick(x, y, PK_MED, kit);
        }
        lay_ammo();
        r->looted = 1;
    }
    spawn_pack(pack_size(r->kind == K_KEY));
    mines = g_deck / 15;
    if (r->kind == K_COMBAT) {
        while (mines > 0) {
            spawn_mine();
            mines--;
        }
    }
}

static void bind_room_devices(void) {
    int slot = g_art_i[g_rx][g_ry];
    int i;
    Room *r = &g_map[ri(g_rx, g_ry)];
    g_btn_on = 0;
    g_gate_kind = 0;
    g_gate_open = 0;
    g_gate_timer = 0;
    if (slot >= ART_MAX || !g_act_on[slot]) {
        return;
    }
    for (i = 0; i < g_act_n[slot]; i++) {
        int k = g_act_k[slot][i];
        if (k == AK_BUTTON) {
            g_btn_on = 1;
            g_btn_tx = g_act_x[slot][i];
            g_btn_ty = g_act_y[slot][i];
        } else if (k == AK_GATE || k == AK_TIMED) {
            g_gate_kind = k == AK_TIMED ? 2 : 1;
            g_gate_tx = g_act_x[slot][i];
            g_gate_ty = g_act_y[slot][i];
            if (g_gate_kind == 1 && r->gate) {
                g_gate_open = 1;
            }
        }
    }
}

static void enter_at(int x, int y, int travel, int breach) {
    int first;
    g_hatch_hold = 0;
    g_rx = x;
    g_ry = y;
    first = !g_map[ri(x, y)].visited;
    if (travel < 0) {
        g_px = 160;
        g_py = 112;
    } else if (OPP[travel] == 0) {
        g_px = 160;
        g_py = 40;
    } else if (OPP[travel] == 2) {
        g_px = 160;
        g_py = 184;
    } else if (OPP[travel] == 3) {
        g_px = 40;
        g_py = 112;
    } else {
        g_px = 280;
        g_py = 112;
    }
    build_geometry();
    spawn_population();
    bind_room_devices();
    if (box_hit(g_px, g_py, 5, 6)) {
        g_px = 160;
        g_py = 112;
    }
    g_map[ri(x, y)].visited = 1;
    if (breach && first) {
        g_slow = 14;
        sfx(SFX_SLOW_IN);
        if (g_map[ri(x, y)].kind == K_BOSS) {
            banner(boss_name(zone_tier()), 90);
        }
    }
}

static void lock_toward(int id, int nid) {
    int d;
    int fx = id % MAP;
    int fy = id / MAP;
    int tx = nid % MAP;
    int ty = nid / MAP;
    for (d = 0; d < 4; d++) {
        if (fx + NX[d] == tx && fy + NY[d] == ty) {
            g_map[id].door[d] = D_LOCKED;
            g_map[nid].door[OPP[d]] = D_LOCKED;
            return;
        }
    }
}

/* Segreti nei rami laterali. Porte in piu' solo dopo la prima chiave,
   cosi' la via del boss non si chiude prima di poterla aprire. */
static void raise_zone(void) {
    int parent[64];
    uint8_t onpath[64];
    uint8_t protect[64];
    uint8_t q[64];
    int start = ri(g_start_x, g_start_y);
    int boss = -1;
    int keyd = 0;
    int qh = 0;
    int qt = 0;
    int i;
    int puzzles = g_deck / 12;
    int quota = 1 + g_deck / 12;
    for (i = 0; i < 64; i++) {
        parent[i] = -1;
        onpath[i] = 0;
        protect[i] = 0;
        if (g_map[i].on && g_map[i].kind == K_BOSS) {
            boss = i;
        }
    }
    if (boss < 0) {
        return;
    }
    parent[start] = start;
    q[qt++] = (uint8_t)start;
    while (qh < qt) {
        int id = q[qh++];
        int x = id % MAP;
        int y = id / MAP;
        int d;
        for (d = 0; d < 4; d++) {
            int nx, ny, n;
            if (!g_map[id].door[d]) {
                continue;
            }
            nx = x + NX[d];
            ny = y + NY[d];
            if (!inside(nx, ny)) {
                continue;
            }
            n = ri(nx, ny);
            if (!g_map[n].on || parent[n] >= 0) {
                continue;
            }
            parent[n] = id;
            q[qt++] = (uint8_t)n;
        }
    }
    i = boss;
    while (i >= 0) {
        onpath[i] = 1;
        if (i == start) {
            break;
        }
        i = parent[i];
    }
    for (i = 0; i < 64; i++) {
        int p;
        if (!g_map[i].on || g_map[i].kind != K_KEY) {
            continue;
        }
        if (g_map[i].dist > keyd) {
            keyd = g_map[i].dist;
        }
        p = i;
        while (p >= 0 && !protect[p]) {
            protect[p] = 1;
            if (p == start) {
                break;
            }
            p = parent[p];
        }
    }
    for (i = 0; i < puzzles; i++) {
        int gate = -1;
        int gate_d = 99;
        int key = -1;
        int key_d = 99;
        int id;
        for (id = 0; id < 64; id++) {
            int d;
            if (!onpath[id] || g_map[id].kind != K_COMBAT || protect[id]) {
                continue;
            }
            if (g_map[id].dist <= keyd || g_map[id].dist >= gate_d) {
                continue;
            }
            for (d = 0; d < 4; d++) {
                int nx, ny, n;
                if (g_map[id].door[d] != D_CLOSED) {
                    continue;
                }
                nx = (id % MAP) + NX[d];
                ny = (id / MAP) + NY[d];
                if (!inside(nx, ny)) {
                    continue;
                }
                n = ri(nx, ny);
                if (g_map[n].on && onpath[n] && g_map[n].dist < g_map[id].dist) {
                    gate = id;
                    gate_d = g_map[id].dist;
                }
            }
        }
        if (gate < 0) {
            break;
        }
        for (id = 0; id < 64; id++) {
            if (g_map[id].kind != K_COMBAT || !g_map[id].on) {
                continue;
            }
            if (g_map[id].dist < 1 || g_map[id].dist >= g_map[gate].dist) {
                continue;
            }
            if (g_map[id].dist < key_d) {
                key_d = g_map[id].dist;
                key = id;
            }
        }
        if (key < 0) {
            break;
        }
        g_map[key].kind = K_KEY;
        for (id = 0; id < 4; id++) {
            int nx = (gate % MAP) + NX[id];
            int ny = (gate / MAP) + NY[id];
            int n;
            if (g_map[gate].door[id] != D_CLOSED || !inside(nx, ny)) {
                continue;
            }
            n = ri(nx, ny);
            if (g_map[n].on && g_map[n].dist < g_map[gate].dist) {
                lock_toward(gate, n);
                break;
            }
        }
    }
    {
        int loot = 0;
        int have;
        int ward = -1;
        int ward_d = -1;
        int id;
        int pad_x[3], pad_y[3];
        for (id = 0; id < 64; id++) {
            g_map[id].trick = 0;
            if (g_map[id].on && g_map[id].kind == K_LOOT) {
                loot++;
            }
        }
        for (id = 0; id < 64; id++) {
            if (!g_map[id].on || g_map[id].kind != K_COMBAT || g_map[id].dist < 1) {
                continue;
            }
            if (g_deck >= 16 && onpath[id] && g_map[id].dist < g_map[boss].dist && g_map[id].dist > ward_d) {
                ward_d = g_map[id].dist;
                ward = id;
            }
        }
        for (id = 0; id < 64; id++) {
            if (!g_map[id].on) {
                continue;
            }
            if (authored_crate_count(id) >= 3 && find_pad_run(id, pad_x, pad_y)) {
                g_map[id].trick = (uint8_t)align_prize();
            }
        }
        if (ward >= 0 && g_map[ward].trick) {
            g_map[ward].trick = 3;
        }
        have = loot;
        for (id = 0; id < 64; id++) {
            if (g_map[id].trick) {
                have++;
            }
        }
        while (have < quota) {
            int best = -1;
            int best_d = -1;
            for (id = 0; id < 64; id++) {
                if (onpath[id] || !g_map[id].on || g_map[id].kind != K_COMBAT || g_map[id].trick) {
                    continue;
                }
                if (g_map[id].dist > best_d) {
                    best_d = g_map[id].dist;
                    best = id;
                }
            }
            if (best < 0) {
                break;
            }
            g_map[best].kind = K_LOOT;
            have++;
        }
    }
}

static int line_exact(const char *s, const char *w) {
    while (*w) {
        if (*s++ != *w++) {
            return 0;
        }
    }
    return *s == '\n' || *s == '\r' || *s == 0;
}

static int line_field(const char *s, const char *w) {
    while (*w) {
        if (*s++ != *w++) {
            return 0;
        }
    }
    return *s == ' ';
}

static int read_num(const char **ps) {
    const char *s = *ps;
    int n = 0;
    while (*s == ' ') {
        s++;
    }
    while (*s >= '0' && *s <= '9') {
        n = n * 10 + (*s - '0');
        s++;
    }
    *ps = s;
    return n;
}

static uint32_t read_u32(const char **ps) {
    const char *s = *ps;
    uint32_t n = 0;
    while (*s == ' ') {
        s++;
    }
    while (*s >= '0' && *s <= '9') {
        n = n * 10u + (uint32_t)(*s - '0');
        s++;
    }
    *ps = s;
    return n;
}

static int word_kind(const char *s) {
    if (s[0] == 's' && s[1] == 'e') {
        return K_SECRET;
    }
    if (s[0] == 's') {
        return K_START;
    }
    if (s[0] == 'k') {
        return K_KEY;
    }
    if (s[0] == 'b') {
        return K_BOSS;
    }
    if (s[0] == 'l') {
        return K_LOOT;
    }
    return K_COMBAT;
}

static int door_code(char c) {
    if (c == 'c') {
        return D_CLOSED;
    }
    if (c == 'l') {
        return D_LOCKED;
    }
    if (c == 'o') {
        return D_OPEN;
    }
    return D_NONE;
}

static void pak_filename(int xx, char *dst) {
    dst[0] = 'l';
    dst[1] = 'i';
    dst[2] = 'm';
    dst[3] = 'a';
    dst[4] = 'p';
    dst[5] = (char)('0' + xx / 10);
    dst[6] = (char)('0' + xx % 10);
    dst[7] = '.';
    dst[8] = 't';
    dst[9] = 'x';
    dst[10] = 't';
    dst[11] = 0;
}

static int file_chunk(const char *name, void *dst, int cap, unsigned offset) {
    if (!lippus_api() || !lippus_api()->file_read) {
        return -1;
    }
    return sys_file_read("INCURSOR", name, dst, cap, offset);
}

typedef struct {
    const char *mem;
    uint32_t offset;
    int chunk_pos;
    int chunk_len;
    int use_file;
    char chunk[256];
} MapIn;

static MapIn g_in;

static void map_open(void) {
    g_in.mem = 0;
    g_in.offset = 0;
    g_in.chunk_pos = 0;
    g_in.chunk_len = 0;
    g_in.use_file = g_pak_name[0] != 0;
    if (!g_in.use_file) {
        g_in.mem = g_campaign_src;
    }
}

static int map_fetch(void) {
    if (!g_in.use_file) {
        unsigned char c;
        if (!g_in.mem || !g_in.mem[g_in.offset]) {
            return -1;
        }
        c = (unsigned char)g_in.mem[g_in.offset];
        g_in.offset++;
        return (int)c;
    }
    if (g_in.chunk_pos >= g_in.chunk_len) {
        int n = file_chunk(g_pak_name, g_in.chunk, 256, g_in.offset);
        if (n <= 0) {
            return -1;
        }
        g_in.offset += (uint32_t)n;
        g_in.chunk_len = n;
        g_in.chunk_pos = 0;
    }
    return (unsigned char)g_in.chunk[g_in.chunk_pos++];
}

static int map_line(char *dst, int cap) {
    int n = 0;
    int any = 0;
    for (;;) {
        int c = map_fetch();
        if (c < 0) {
            dst[n] = 0;
            return any;
        }
        any = 1;
        if (c == '\r') {
            continue;
        }
        if (c == '\n') {
            dst[n] = 0;
            return 1;
        }
        if (n < cap - 1) {
            dst[n++] = (char)c;
        }
    }
}

static void push_story(int which, const char *s) {
    char (*row)[STORY_LEN];
    int *count;
    int k = 0;
    if (which == 2) {
        row = g_story_en;
        count = &g_story_en_n;
    } else {
        row = g_story_it;
        count = &g_story_it_n;
    }
    if (*count >= STORY_MAX) {
        return;
    }
    while (s[k] && s[k] != '\n' && s[k] != '\r' && k < STORY_LEN - 1) {
        row[*count][k] = s[k];
        k++;
    }
    row[*count][k] = 0;
    (*count)++;
}

static void read_title_into(const char *file, char *dst) {
    char buf[512];
    int n;
    int i = 0;
    dst[0] = 0;
    n = file_chunk(file, buf, 511, 0);
    if (n <= 0) {
        return;
    }
    while (i < n) {
        int start = i;
        char saved;
        while (i < n && buf[i] != '\n' && buf[i] != '\r') {
            i++;
        }
        saved = buf[i];
        buf[i] = 0;
        if (line_field(buf + start, "title")) {
            const char *s = buf + start + 6;
            int k = 0;
            while (*s == ' ') {
                s++;
            }
            while (*s && k < 20) {
                dst[k++] = *s++;
            }
            dst[k] = 0;
            return;
        }
        if (line_exact(buf + start, "zone")) {
            return;
        }
        buf[i] = saved;
        while (i < n && (buf[i] == '\n' || buf[i] == '\r')) {
            i++;
        }
    }
}

static void scan_paks(void) {
    int xx;
    g_pak_n = 0;
    g_pak_name[0] = 0;
    if (!lippus_api() || !lippus_api()->file_read) {
        return;
    }
    for (xx = 0; xx < 100; xx++) {
        char name[13];
        char probe;
        int n;
        pak_filename(xx, name);
        n = file_chunk(name, &probe, 1, 0);
        if (n <= 0) {
            continue;
        }
        g_pak_xx[g_pak_n] = (uint8_t)xx;
        read_title_into(name, g_pak_title[g_pak_n]);
        if (!g_pak_title[g_pak_n][0]) {
            g_pak_title[g_pak_n][0] = 'L';
            g_pak_title[g_pak_n][1] = 'I';
            g_pak_title[g_pak_n][2] = 'M';
            g_pak_title[g_pak_n][3] = 'A';
            g_pak_title[g_pak_n][4] = 'P';
            g_pak_title[g_pak_n][5] = ' ';
            g_pak_title[g_pak_n][6] = (char)('0' + xx / 10);
            g_pak_title[g_pak_n][7] = (char)('0' + xx % 10);
            g_pak_title[g_pak_n][8] = 0;
        }
        g_pak_n++;
    }
}

static void use_pak(int slot) {
    if (slot < 0 || slot >= g_pak_n) {
        g_pak_name[0] = 0;
        return;
    }
    pak_filename(g_pak_xx[slot], g_pak_name);
    g_zones = 0;
    g_story_it_n = 0;
    g_story_en_n = 0;
}

static void copy_name(int index, const char *s) {
    int k = 0;
    s += 5;
    while (*s && *s != '\n' && *s != '\r' && k < 11) {
        g_zone_name[index][k++] = *s++;
    }
    g_zone_name[index][k] = 0;
}

static void finish_zone_name(int n) {
    if (!g_zone_name[n][0]) {
        g_zone_name[n][0] = 'Z';
        g_zone_name[n][1] = 0;
    }
}

static void campaign_init(void) {
    int n = 0;
    int in_zone = 0;
    int story = 0;
    if (g_zones > 0) {
        return;
    }
    g_story_it_n = 0;
    g_story_en_n = 0;
    map_open();
    while (map_line(g_line, (int)sizeof g_line) && n < INC_ZONE_MAX) {
        if (line_exact(g_line, "story it")) {
            story = 1;
            continue;
        }
        if (line_exact(g_line, "story en")) {
            story = 2;
            continue;
        }
        if (line_exact(g_line, "story end")) {
            story = 0;
            continue;
        }
        if (story && !line_exact(g_line, "zone")) {
            push_story(story, g_line);
            continue;
        }
        story = 0;
        if (line_exact(g_line, "zone")) {
            if (in_zone) {
                finish_zone_name(n);
                n++;
                if (n >= INC_ZONE_MAX) {
                    break;
                }
            }
            in_zone = 1;
            g_zone_name[n][0] = 0;
            continue;
        }
        if (!in_zone) {
            continue;
        }
        if (line_exact(g_line, "end")) {
            finish_zone_name(n);
            n++;
            in_zone = 0;
            continue;
        }
        if (line_field(g_line, "name")) {
            copy_name(n, g_line);
        }
    }
    if (in_zone && n < INC_ZONE_MAX) {
        finish_zone_name(n);
        n++;
    }
    g_zones = n > 0 ? n : 1;
}

static void load_zone(int index) {
    int i;
    int rooms = 0;
    int plain = 0;
    int hidden = 0;
    int seen = 0;
    int in_block = 0;
    int art_slot = -1;
    campaign_init();
    if (index < 0) {
        index = 0;
    }
    if (index >= g_zones) {
        index = g_zones - 1;
    }
    g_deck = index;
    g_seed = 1;
    g_start_x = 2;
    g_start_y = 5;
    clear_room_art();
    for (i = 0; i < 64; i++) {
        int d;
        g_map[i].on = 0;
        g_map[i].kind = K_COMBAT;
        g_map[i].tmpl = 0;
        g_map[i].dist = 0;
        g_map[i].visited = 0;
        g_map[i].cleared = 0;
        g_map[i].looted = 0;
        g_map[i].keyed = 0;
        g_map[i].trick = 0;
        g_map[i].hatch = 0;
        g_map[i].gate = 0;
        g_map[i].down = 0;
        for (d = 0; d < 4; d++) {
            g_map[i].door[d] = D_NONE;
        }
    }
    map_open();
    while (map_line(g_line, (int)sizeof g_line)) {
        if (!in_block) {
            if (line_exact(g_line, "zone")) {
                if (seen == index) {
                    in_block = 1;
                }
                seen++;
            }
            continue;
        }
        if (line_exact(g_line, "end") || line_exact(g_line, "zone")) {
            break;
        }
        if (line_exact(g_line, "grid")) {
            int row;
            for (row = 0; row < 14; row++) {
                if (!map_line(g_line, (int)sizeof g_line)) {
                    break;
                }
                if (art_slot >= 0) {
                    put_art_line(art_slot, row, g_line);
                }
            }
            if (art_slot >= 0) {
                g_art_ok[art_slot] = 1;
            }
            continue;
        }
        if (line_exact(g_line, "actors")) {
            int closed = 0;
            if (art_slot >= 0 && art_slot < ART_MAX) {
                g_act_on[art_slot] = 1;
                g_act_n[art_slot] = 0;
            }
            while (map_line(g_line, (int)sizeof g_line)) {
                int kind = 0;
                int i;
                const char *p = g_line;
                static const char *const name[] = {
                    "grunt", "droid", "elite", "brute", "boss", "mine", "crate",
                    "med", "shield", "fusion", "yellow", "red", "key", "data",
                    "scatter", "rail", "minigun", "hatch", "button", "gate", "timed"
                };
                if (line_exact(g_line, "endactors")) {
                    break;
                }
                if (line_exact(g_line, "end") || line_exact(g_line, "zone")) {
                    closed = 1;
                    break;
                }
                if (art_slot < 0 || art_slot >= ART_MAX || g_act_n[art_slot] >= ACT_MAX) {
                    continue;
                }
                for (i = 0; i < 21; i++) {
                    const char *w = name[i];
                    p = g_line;
                    while (*w && *p == *w) {
                        p++;
                        w++;
                    }
                    if (*w == 0 && (*p == ' ' || *p == 0)) {
                        kind = i + 1;
                        break;
                    }
                }
                if (kind) {
                    int n;
                    int x = read_num(&p);
                    int y = read_num(&p);
                    int val = 0;
                    int has = 0;
                    static const uint8_t defv[] = {
                        0, 0, 0, 0, 0, 0, 0,
                        35, 25, 12, 16, 1, 1, 1, 1, 1, 1,
                        0, 0, 0, 0
                    };
                    while (*p == ' ') {
                        p++;
                    }
                    if (*p >= '0' && *p <= '9') {
                        val = read_num(&p);
                        has = 1;
                    }
                    if (!has) {
                        val = defv[kind - 1];
                    }
                    if (x < 0) {
                        x = 0;
                    }
                    if (x > 19) {
                        x = 19;
                    }
                    if (y < 0) {
                        y = 0;
                    }
                    if (y > 13) {
                        y = 13;
                    }
                    n = g_act_n[art_slot]++;
                    g_act_k[art_slot][n] = (uint8_t)kind;
                    g_act_x[art_slot][n] = (uint8_t)x;
                    g_act_y[art_slot][n] = (uint8_t)y;
                    g_act_v[art_slot][n] = (uint8_t)val;
                }
            }
            if (closed) {
                break;
            }
            continue;
        }
        if (line_field(g_line, "seed")) {
            const char *p = g_line + 5;
            g_seed = read_u32(&p);
        } else if (line_field(g_line, "start")) {
            const char *p = g_line + 6;
            g_start_x = read_num(&p);
            g_start_y = read_num(&p);
        } else if (line_field(g_line, "room")) {
            const char *p = g_line + 5;
            int x = read_num(&p);
            int y = read_num(&p);
            int kind, tmpl, dist, d;
            int take;
            Room *r;
            while (*p == ' ') {
                p++;
            }
            kind = word_kind(p);
            while (*p && *p != ' ') {
                p++;
            }
            tmpl = read_num(&p);
            dist = read_num(&p);
            while (*p == ' ') {
                p++;
            }
            take = inside(x, y) && rooms < ART_MAX;
            if (take) {
                if (kind == K_SECRET) {
                    take = hidden == 0;
                } else {
                    take = plain < NORMAL_MAX;
                }
            }
            if (!take) {
                art_slot = -1;
            } else {
                r = &g_map[ri(x, y)];
                r->on = 1;
                r->kind = (uint8_t)kind;
                r->tmpl = (uint8_t)tmpl;
                r->dist = (uint8_t)dist;
                for (d = 0; d < 4 && p[d] && p[d] != '\n' && p[d] != '\r'; d++) {
                    r->door[d] = (uint8_t)door_code(p[d]);
                }
                g_art_i[x][y] = (uint8_t)rooms;
                art_slot = rooms;
                rooms++;
                if (kind == K_SECRET) {
                    hidden++;
                } else {
                    plain++;
                }
            }
        }
    }
    g_rng = g_seed ? g_seed : 1;
    if (!inside(g_start_x, g_start_y)) {
        g_start_x = 2;
        g_start_y = 5;
    }
    g_back_ok = 0;
    g_map[ri(g_start_x, g_start_y)].visited = 1;
    g_map[ri(g_start_x, g_start_y)].cleared = 1;
    g_map[ri(g_start_x, g_start_y)].looted = 1;
    if (inside(g_start_x, g_start_y)) {
        int slot = g_art_i[g_start_x][g_start_y];
        if (slot < ART_MAX && g_act_on[slot]) {
            int n;
            int foe = 0;
            g_map[ri(g_start_x, g_start_y)].looted = 0;
            for (n = 0; n < g_act_n[slot]; n++) {
                if (g_act_k[slot][n] >= 1 && g_act_k[slot][n] <= 5) {
                    foe = 1;
                }
            }
            if (foe) {
                g_map[ri(g_start_x, g_start_y)].cleared = 0;
            }
        }
    }
    raise_zone();
}

static void queue_boom(int x, int y, int dmg);
static void kill_enemy(int index, int close);
static void damage_enemy(int index, int dmg, int kx, int ky, int close, int pierce);

static void queue_boom(int x, int y, int dmg) {
    if (g_bn >= MAX_BOOM) {
        return;
    }
    g_bx[g_bn] = x;
    g_by[g_bn] = y;
    g_bd[g_bn] = dmg;
    g_bn++;
}

static void spawn_fx(int x, int y) {
    int i;
    for (i = 0; i < MAX_FX; i++) {
        if (!g_fx[i].on) {
            g_fx[i].x = x;
            g_fx[i].y = y;
            g_fx[i].t = 12;
            g_fx[i].on = 1;
            return;
        }
    }
}

static void hurt_player(int dmg) {
    int to_hp, to_sh;
    if (dmg <= 0 || g_iframes > 0 || g_ward > 0 || g_state != ST_PLAY || g_hp <= 0) {
        return;
    }
    to_hp = dmg / 4;
    to_sh = dmg - to_hp;
    if (to_sh > g_sp) {
        to_hp += to_sh - g_sp;
        to_sh = g_sp;
    }
    g_sp -= to_sh;
    g_hp -= to_hp;
    if (g_hp < 0) {
        g_hp = 0;
    }
    g_iframes = 22;
    g_combat = 100;
    g_shake = 5;
    sfx(SFX_HIT);
}

static void maybe_drop(int x, int y, int kind, int close) {
    int roll = (int)(rnd() % 100);
    int bonus = close ? 18 : 0;
    if (kind == EK_GRUNT) {
        if (roll < 24 + bonus) {
            spawn_pick(x, y, PK_MED, (rnd() % 3) == 0 ? 35 : 15);
        } else if (roll < 55 + bonus) {
            if (g_deck >= 15 && (rnd() % 3) == 0) {
                spawn_pick(x, y, PK_YEL, g_deck >= 30 ? 8 : 14);
            } else {
                spawn_pick(x, y, PK_FUS, 10);
            }
        }
    } else if (kind == EK_DROID) {
        if (roll < 20 + bonus) {
            spawn_pick(x, y, PK_MED, 15);
        }
    } else     if (kind == EK_ELITE) {
        int pool = g_unlocks & ~g_held & 0x0E;
        if (pool && roll < 35) {
            int w = (pool & 2) ? PK_WSC : ((pool & 4) ? PK_WRA : PK_WMI);
            spawn_pick(x, y, w, 1);
        } else if (roll < 30 + bonus) {
            spawn_pick(x, y, PK_MED, (rnd() & 1) ? 70 : 35);
        } else if (g_deck >= 15) {
            spawn_pick(x, y, PK_YEL, g_deck >= 30 ? 8 : 16);
        } else {
            spawn_pick(x, y, PK_FUS, 12);
        }
        if (!spawn_pick(x + 8, y, PK_DATA, 1)) {
            grant_data(1);
        }
    } else if (kind == EK_BRUTE) {
        spawn_pick(x, y, PK_MED, (rnd() % 4) == 0 ? 0 : 70);
        if (g_deck >= 15) {
            spawn_pick(x + 10, y, PK_YEL, g_deck >= 30 ? 8 : 16);
        } else {
            spawn_pick(x + 10, y, PK_FUS, 12);
        }
        if (!spawn_pick(x - 8, y, PK_DATA, 2)) {
            grant_data(2);
        }
    } else if (kind == EK_BOSS) {
        spawn_pick(x, y + 14, PK_MED, 0);
        spawn_pick(x + 14, y, PK_SH, 25);
        spawn_pick(x - 14, y, PK_RED, 1);
        if (!spawn_pick(x, y - 14, PK_DATA, 3)) {
            grant_data(3);
        }
    }
}

static void kill_enemy(int index, int close) {
    Enemy *e = &g_enemy[index];
    int k, x, y;
    if (!e->on) {
        return;
    }
    k = e->kind;
    x = e->x;
    y = e->y;
    if (e->mark >= 0 && e->mark < MAX_EN) {
        g_map[ri(g_rx, g_ry)].down |= (uint8_t)(1u << e->mark);
    }
    e->on = 0;
    maybe_drop(x, y, k, close);
    spawn_fx(x, y);
    if (k == EK_DROID) {
        queue_boom(x, y, 26);
    }
    if (k == EK_BOSS) {
        g_boss_down = 1;
    }
}

static int frontal_shield(const Enemy *e, int vx, int vy) {
    int tox = e->x - g_px;
    int toy = e->y - g_py;
    return vx * tox + vy * toy > 0;
}

static void damage_enemy(int index, int dmg, int kx, int ky, int close, int pierce) {
    Enemy *e = &g_enemy[index];
    if (!e->on || dmg <= 0) {
        return;
    }
    if (e->shield && e->kind == EK_ELITE) {
        if (pierce) {
            e->shield = 0;
        } else if (frontal_shield(e, kx, ky)) {
            sfx(SFX_PARRY);
            return;
        }
    }
    e->hp -= dmg;
    if (e->kind != EK_BOSS) {
        if (e->kind == EK_BRUTE) {
            kx /= 2;
            ky /= 2;
        }
        e->kvx = kx;
        e->kvy = ky;
        e->kt = 5;
    }
    if (e->hp <= 0) {
        kill_enemy(index, close);
    }
}

static void apply_boom(int x, int y, int dmg) {
    int i;
    int rad = 30;
    spawn_fx(x, y);
    g_shake = 7;
    if (dmg >= 30) {
        g_grid_off = 160;
    }
    if (iabs(g_px - x) < rad && iabs(g_py - y) < rad) {
        hurt_player(dmg);
    }
    for (i = 0; i < MAX_EN; i++) {
        int hw = g_enemy[i].kind == EK_BRUTE ? 12 : 10;
        if (!g_enemy[i].on) {
            continue;
        }
        if (iabs(g_enemy[i].x - x) <= rad + hw && iabs(g_enemy[i].y - y) <= rad + hw) {
            damage_enemy(i, dmg, g_enemy[i].x - x, g_enemy[i].y - y, 0, 1);
        }
    }
    for (i = 0; i < MAX_BAR; i++) {
        if (!g_bar[i].on) {
            continue;
        }
        if (iabs(g_bar[i].x - x) < rad && iabs(g_bar[i].y - y) < rad) {
            burst_barrel(i);
        }
    }
    for (i = 0; i < MAX_MINE; i++) {
        if (!g_mine[i].on) {
            continue;
        }
        if (iabs(g_mine[i].x - x) < rad && iabs(g_mine[i].y - y) < rad) {
            g_mine[i].on = 0;
            queue_boom(g_mine[i].x, g_mine[i].y, 28);
        }
    }
}

static void run_booms(void) {
    int i = 0;
    int any = g_bn > 0;
    while (i < g_bn && i < MAX_BOOM) {
        int x = g_bx[i];
        int y = g_by[i];
        int d = g_bd[i];
        i++;
        apply_boom(x, y, d);
    }
    g_bn = 0;
    if (any) {
        sfx(SFX_BOOM);
    }
}

static int spawn_shot(int x, int y, int vx, int vy, int life, int dmg, int team, int kind, int slow) {
    int i;
    for (i = 0; i < MAX_SHOT; i++) {
        if (!g_shot[i].on) {
            g_shot[i].x = x;
            g_shot[i].y = y;
            g_shot[i].vx = vx;
            g_shot[i].vy = vy;
            g_shot[i].life = life;
            g_shot[i].dmg = dmg;
            g_shot[i].team = team;
            g_shot[i].kind = kind;
            g_shot[i].slow = slow;
            g_shot[i].on = 1;
            return 1;
        }
    }
    return 0;
}

static void vel_toward(int x, int y, int tx, int ty, int speed, int *vx, int *vy) {
    int dx = tx - x;
    int dy = ty - y;
    int ax = iabs(dx);
    int ay = iabs(dy);
    int steps = ax > ay ? ax : ay;
    if (steps < 1) {
        steps = 1;
    }
    *vx = dx * speed / steps;
    *vy = dy * speed / steps;
    if (*vx == 0 && *vy == 0) {
        *vx = speed;
    }
}

static void aim_player(int speed, int *vx, int *vy) {
    if (g_dot >= 0 && g_dot < MAX_EN && g_enemy[g_dot].on) {
        vel_toward(g_px, g_py, g_enemy[g_dot].x, g_enemy[g_dot].y, speed, vx, vy);
    } else {
        *vx = DX[g_face] * speed;
        *vy = DY[g_face] * speed;
        if (*vx == 0 && *vy == 0) {
            *vy = speed;
        }
    }
}

static int find_dot(void) {
    int best = -1;
    int best_d = 999999;
    int range = 78 + g_dot_rank * 28;
    int i;
    for (i = 0; i < MAX_EN; i++) {
        int dx, dy, d2, dot, cross;
        if (!g_enemy[i].on) {
            continue;
        }
        dx = g_enemy[i].x - g_px;
        dy = g_enemy[i].y - g_py;
        d2 = dx * dx + dy * dy;
        if (d2 > range * range) {
            continue;
        }
        dot = dx * DX[g_face] + dy * DY[g_face];
        cross = dx * DY[g_face] - dy * DX[g_face];
        if (dot <= 0 || iabs(cross) > dot) {
            continue;
        }
        if (!los(g_px, g_py, g_enemy[i].x, g_enemy[i].y)) {
            continue;
        }
        if (d2 < best_d) {
            best_d = d2;
            best = i;
        }
    }
    return best;
}

static int nearest_door(void) {
    Room *r = &g_map[ri(g_rx, g_ry)];
    int best = -1;
    int best_d = 40 * 40;
    int d;
    for (d = 0; d < 4; d++) {
        int cx = 160;
        int cy = 112;
        int dx, dy, d2;
        if (r->door[d] != D_CLOSED && r->door[d] != D_LOCKED) {
            continue;
        }
        if (d == 0) {
            cy = 8;
        } else if (d == 2) {
            cy = 216;
        } else if (d == 3) {
            cx = 8;
        } else {
            cx = 312;
        }
        dx = g_px - cx;
        dy = g_py - cy;
        d2 = dx * dx + dy * dy;
        if (d2 < best_d) {
            best_d = d2;
            best = d;
        }
    }
    return best;
}

static void set_link(int d, int st) {
    int nx = g_rx + NX[d];
    int ny = g_ry + NY[d];
    g_map[ri(g_rx, g_ry)].door[d] = (uint8_t)st;
    if (inside(nx, ny) && g_map[ri(nx, ny)].on) {
        g_map[ri(nx, ny)].door[OPP[d]] = (uint8_t)st;
    }
}

static void use_door(int d) {
    Room *r = &g_map[ri(g_rx, g_ry)];
    if (r->door[d] == D_LOCKED) {
        if (g_has_key <= 0) {
            sfx(SFX_LOCK);
            banner(tr("SERVE LA CHIAVE", "KEYCARD REQUIRED"), 50);
            return;
        }
        g_has_key--;
        g_key_used = 1;
    }
    set_link(d, D_OPEN);
    stamp_doors();
    sfx(SFX_DOOR);
}

static int stood_door(void) {
    int tx = g_px >> 4;
    int ty = g_py >> 4;
    int tid;
    if (tx < 0 || ty < 0 || tx >= COLS || ty >= ROWS) {
        return -1;
    }
    tid = g_tiles[ty][tx];
    if (tid != TID_DOOR_OPEN && tid != TID_FOG) {
        return -1;
    }
    if (ty == 0) {
        return 0;
    }
    if (ty == 13) {
        return 2;
    }
    if (tx == 0) {
        return 3;
    }
    if (tx == 19) {
        return 1;
    }
    return -1;
}

static void try_vent(void) {
    if (g_weapon != W_PISTOL) {
        return;
    }
    if (g_heat <= 0 && g_lock <= 0) {
        return;
    }
    if (g_lock <= 0 && g_heat >= 55 && g_heat <= 75) {
        g_heat = 0;
        g_over = 3;
        sfx(SFX_VENT);
        banner(tr("SFIATO", "VENT"), 30);
    } else {
        g_lock = 45;
        g_heat = 100;
        sfx(SFX_ALARM);
    }
}

static void fire_weapon(void) {
    int vx, vy, i, dmg, kind;
    if (g_cd > 0 || g_lock > 0) {
        return;
    }
    g_dot = find_dot();
    if (g_weapon == W_PISTOL) {
        int gain = 22 - g_heat_rank * 5;
        if (gain < 8) {
            gain = 8;
        }
        dmg = g_over > 0 ? 18 : 12;
        kind = g_over > 0 ? SK_OC : SK_PULSE;
        if (g_over > 0) {
            g_over--;
            sfx(SFX_OC);
        } else {
            sfx(SFX_PULSE);
        }
        aim_player(6, &vx, &vy);
        spawn_shot(g_px, g_py, vx, vy, 26, dmg, 0, kind, 0);
        g_heat += gain;
        if (g_heat >= 100) {
            g_heat = 100;
            g_lock = 45;
            sfx(SFX_ALARM);
        }
        g_cd = 8;
        g_combat = 80;
    } else if (g_weapon == W_SCATTER) {
        if (g_ammo_s <= 0) {
            sfx(SFX_DRY);
            g_cd = 10;
            return;
        }
        g_ammo_s--;
        sfx(SFX_SCATTER);
        for (i = -2; i <= 2; i++) {
            int px = -DY[g_face];
            int py = DX[g_face];
            aim_player(5, &vx, &vy);
            vx += px * i;
            vy += py * i;
            spawn_shot(g_px, g_py, vx, vy, 8, 8, 0, SK_SCAT, 0);
        }
        g_cd = 16;
        g_combat = 80;
    } else if (g_weapon == W_RAIL) {
        int x, y, s;
        int hit[MAX_EN];
        if (g_ammo_y < 2) {
            sfx(SFX_DRY);
            g_cd = 10;
            return;
        }
        g_ammo_y -= 2;
        sfx(SFX_RAIL);
        aim_player(6, &vx, &vy);
        x = g_px;
        y = g_py;
        for (i = 0; i < MAX_EN; i++) {
            hit[i] = 0;
        }
        for (s = 0; s < 36; s++) {
            int b;
            x += vx;
            y += vy;
            if (solid_at(x, y)) {
                break;
            }
            for (i = 0; i < MAX_EN; i++) {
                int hw = g_enemy[i].kind == EK_BOSS ? 16 : (g_enemy[i].kind == EK_BRUTE ? 12 : 8);
                if (!g_enemy[i].on || hit[i]) {
                    continue;
                }
                if (iabs(g_enemy[i].x - x) <= hw && iabs(g_enemy[i].y - y) <= hw) {
                    hit[i] = 1;
                    damage_enemy(i, 42, vx, vy, 0, 1);
                }
            }
            for (b = 0; b < MAX_BAR; b++) {
                if (g_bar[b].on && iabs(g_bar[b].x - x) < 8 && iabs(g_bar[b].y - y) < 8) {
                    g_bar[b].hp -= 42;
                    if (g_bar[b].hp <= 0) {
                        burst_barrel(b);
                    }
                }
            }
        }
        g_rail_x = x;
        g_rail_y = y;
        g_rail_t = 4;
        g_cd = 26;
        g_combat = 80;
    } else if (g_weapon == W_MINI) {
        if (g_ammo_y <= 0) {
            sfx(SFX_DRY);
            g_cd = 8;
            return;
        }
        g_ammo_y--;
        sfx(SFX_MINI);
        aim_player(7, &vx, &vy);
        spawn_shot(g_px, g_py, vx, vy, 18, 6, 0, SK_PULSE, 0);
        g_cd = 3;
        g_combat = 80;
    }
}

static void do_melee(void) {
    int i;
    if (g_melee_cd > 0) {
        return;
    }
    g_slash = 8;
    g_melee_cd = 16;
    sfx(SFX_BLADE);
    g_combat = 70;
    for (i = 0; i < MAX_EN; i++) {
        int dx, dy;
        if (!g_enemy[i].on) {
            continue;
        }
        dx = g_enemy[i].x - g_px;
        dy = g_enemy[i].y - g_py;
        if (iabs(dx) > 26 || iabs(dy) > 26 || !in_cone(g_enemy[i].x, g_enemy[i].y)) {
            continue;
        }
        if (g_enemy[i].shield) {
            g_enemy[i].shield = 0;
        }
        damage_enemy(i, 28, DX[g_face] * 6, DY[g_face] * 6, 1, 1);
    }
    for (i = 0; i < MAX_SHOT; i++) {
        if (!g_shot[i].on || !g_shot[i].team || !g_shot[i].slow) {
            continue;
        }
        if (iabs(g_shot[i].x - g_px) < 22 && iabs(g_shot[i].y - g_py) < 22 &&
            in_cone(g_shot[i].x, g_shot[i].y)) {
            g_shot[i].vx = -g_shot[i].vx;
            g_shot[i].vy = -g_shot[i].vy;
            g_shot[i].team = 0;
            g_shot[i].dmg += 4;
            sfx(SFX_PARRY);
        }
    }
}

static void do_grenade(void) {
    int vx, vy;
    if (g_cd > 0) {
        return;
    }
    if (g_grenades <= 0) {
        sfx(SFX_DRY);
        g_cd = 12;
        return;
    }
    g_grenades--;
    aim_player(3, &vx, &vy);
    spawn_shot(g_px, g_py, vx, vy, 18, 48, 0, SK_NADE, 0);
    sfx(SFX_THROW);
    g_cd = 18;
    g_combat = 80;
}

static void take_pick(int i) {
    Pick *p = &g_pick[i];
    int bit = 0;
    int wep = -1;
    if (p->kind == PK_MED) {
        if (p->val <= 0) {
            g_hp = hp_max();
            banner(tr("KIT PIENO", "FULL MEDKIT"), 45);
        } else {
            g_hp += p->val;
            if (g_hp > hp_max()) {
                g_hp = hp_max();
            }
            if (p->val >= 70) {
                banner(tr("PACCO SALUTE", "MED PACK"), 40);
            } else if (p->val >= 35) {
                banner(tr("KIT", "MEDKIT"), 30);
            } else {
                banner(tr("CEROTTO", "PATCH"), 30);
            }
        }
    } else if (p->kind == PK_SH) {
        g_sp += 25;
        if (g_sp > 50) {
            g_sp = 50;
        }
    } else if (p->kind == PK_FUS) {
        g_ammo_s += p->val >= 8 ? p->val : 10;
        if (g_ammo_s > 80) {
            g_ammo_s = 80;
        }
    } else if (p->kind == PK_YEL) {
        g_ammo_y += p->val >= 8 ? p->val : 28;
        if (g_ammo_y > 200) {
            g_ammo_y = 200;
        }
    } else if (p->kind == PK_RED) {
        if (g_grenades < 4) {
            g_grenades++;
        }
    } else if (p->kind == PK_KEY) {
        if (g_has_key < 6) {
            g_has_key++;
        }
        g_map[ri(g_rx, g_ry)].keyed = 1;
        banner(g_has_key > 1 ? tr("CHIAVI", "KEYCARDS") : tr("CHIAVE", "KEYCARD"), 50);
    } else if (p->kind == PK_DATA) {
        grant_data(p->val > 0 ? p->val : 1);
        banner(tr("DATI TATTICI", "TACTICAL DATA"), 40);
    } else if (p->kind == PK_WSC) {
        bit = 2;
        wep = W_SCATTER;
        g_ammo_s += 16;
    } else if (p->kind == PK_WRA) {
        bit = 4;
        wep = W_RAIL;
        g_ammo_y += 36;
    } else if (p->kind == PK_WMI) {
        bit = 8;
        wep = W_MINI;
        g_ammo_y += 50;
    }
    if (bit) {
        g_held |= bit;
        g_unlocks |= bit;
        g_weapon = wep;
        if (g_ammo_s > 80) {
            g_ammo_s = 80;
        }
        if (g_ammo_y > 200) {
            g_ammo_y = 200;
        }
        banner(wep_name(wep), 50);
        flush_disk();
    }
    p->on = 0;
    sfx(SFX_PICK);
}

static void cap_ammo_fields(void) {
    if (g_ammo_s > 200) {
        g_ammo_s = 200;
    }
    if (g_ammo_y > 200) {
        g_ammo_y = 200;
    }
}

static void die(void) {
    g_hp = 0;
    g_state = ST_DEAD;
    g_wait = 40;
    sfx(SFX_DEATH);
    flush_disk();
}

static void cycle_weapon(void) {
    int w = g_weapon;
    int i;
    for (i = 0; i < 4; i++) {
        w = (w + 1) & 3;
        if (g_held & (1 << w)) {
            g_weapon = w;
            sfx(SFX_PICK);
            return;
        }
    }
}

static int enemy_half(const Enemy *e) {
    if (e->kind == EK_BOSS) {
        return 14;
    }
    if (e->kind == EK_BRUTE) {
        return 10;
    }
    return 7;
}

static void step_axis(Enemy *e, int dx, int dy, int step) {
    int sx = 0;
    int sy = 0;
    int hw = enemy_half(e);
    int ox, oy;
    if (dx == 0 && dy == 0) {
        return;
    }
    if (iabs(dx) >= iabs(dy)) {
        sx = dx > 0 ? step : -step;
    } else {
        sy = dy > 0 ? step : -step;
    }
    ox = e->x;
    oy = e->y;
    try_move(&e->x, &e->y, sx, sy, hw, hw);
    if (e->x != ox || e->y != oy) {
        return;
    }
    if (sx) {
        sy = dy > 0 ? step : (dy < 0 ? -step : 0);
        sx = 0;
    } else {
        sx = dx > 0 ? step : (dx < 0 ? -step : 0);
        sy = 0;
    }
    try_move(&e->x, &e->y, sx, sy, hw, hw);
}

static void enemy_bullet(int x, int y, int tx, int ty, int speed, int dmg, int slow) {
    int vx, vy;
    vel_toward(x, y, tx, ty, speed, &vx, &vy);
    spawn_shot(x, y, vx, vy, slow ? 48 : 36, dmg, 1, slow ? SK_ORB : SK_LASER, slow);
    g_combat = 80;
}

static void think_enemy(Enemy *e, int index) {
    int dx = g_px - e->x;
    int dy = g_py - e->y;
    int d2 = dx * dx + dy * dy;
    int hw = enemy_half(e);
    (void)index;
    if (e->kt > 0) {
        try_move(&e->x, &e->y, e->kvx, e->kvy, hw, hw);
        e->kt--;
        return;
    }
    if (e->kind == EK_BOSS) {
        int phase = 0;
        if (e->cd > 0) {
            e->cd--;
            return;
        }
        if (e->hp * 3 < e->maxhp) {
            phase = 2;
        } else if (e->hp * 2 < e->maxhp) {
            phase = 1;
        }
        if (phase == 0 || g_deck < 16) {
            int d;
            int step = 2 + g_deck / 22;
            for (d = 0; d < 8; d++) {
                spawn_shot(e->x, e->y, DX[d] * step, DY[d] * step, 34, 8 + g_deck / 5, 1, SK_LASER, 0);
            }
        }
        if (phase >= 1 && g_deck >= 16) {
            int shot = 8 + g_deck / 5;
            enemy_bullet(e->x, e->y, g_px, g_py, 3, shot, 0);
            if (g_deck >= 30) {
                enemy_bullet(e->x - 12, e->y, g_px, g_py, 3, shot, 0);
            }
        }
        if (phase == 0 && g_deck >= 32) {
            enemy_bullet(e->x, e->y, g_px, g_py, 3, 8 + g_deck / 5, 0);
        }
        if (phase >= (g_deck >= 36 ? 1 : 2) && g_deck >= 24) {
            int n = 0;
            int i;
            int d0 = g_spiral & 7;
            int cap = 1 + (g_deck >= 28) + (g_deck >= 40);
            for (i = 0; i < 6; i++) {
                int d = (d0 + i) & 7;
                spawn_shot(e->x, e->y, DX[d] * 2, DY[d] * 2, 40, 8 + g_deck / 5, 1, SK_ORB, 1);
            }
            g_spiral++;
            for (i = 0; i < MAX_EN; i++) {
                if (g_enemy[i].on && g_enemy[i].kind != EK_BOSS) {
                    n++;
                }
            }
            if (phase == 2 && n < cap) {
                int sx, sy;
                if (pick_cell(&sx, &sy)) {
                    spawn_enemy(g_deck >= 38 ? EK_ELITE : EK_DROID, sx, sy, -1);
                }
            }
        }
        e->cd = 48 - g_deck / 4;
        if (phase == 2) {
            e->cd -= 6;
        }
        if (e->cd < 22) {
            e->cd = 22;
        }
        return;
    }
    if (e->kind == EK_DROID) {
        step_axis(e, dx, dy, 2);
        if (d2 < 15 * 15) {
            kill_enemy((int)(e - g_enemy), 0);
        }
        return;
    }
    if (e->kind == EK_GRUNT) {
        int flee = e->hp * 2 < e->maxhp;
        int mx = dx;
        int my = dy;
        if (flee || d2 < 38 * 38) {
            mx = -dx;
            my = -dy;
        } else if (d2 < 92 * 92) {
            mx = 0;
            my = 0;
        }
        step_axis(e, mx, my, 1);
        if (e->cd > 0) {
            e->cd--;
        } else if (!flee && d2 < 120 * 120 && d2 > 20 * 20 && los(e->x, e->y, g_px, g_py)) {
            enemy_bullet(e->x, e->y, g_px, g_py, 3, 8 + g_deck / 10, 0);
            e->cd = 50 - g_deck / 10;
        }
        return;
    }
    if (e->kind == EK_ELITE) {
        int px = -dy;
        int py = dx;
        if (e->strafe < 0) {
            px = -px;
            py = -py;
        }
        if (px == 0 && py == 0) {
            px = e->strafe;
        }
        {
            int ox = e->x;
            int oy = e->y;
            step_axis(e, px, py, 1);
            if (e->x == ox && e->y == oy) {
                e->strafe = -e->strafe;
            }
        }
        if ((g_tick % 28) == 0) {
            sfx(SFX_STEP);
        }
        if (e->cd > 0) {
            e->cd--;
        }
        if (e->burst > 0 && e->cd <= 0 && los(e->x, e->y, g_px, g_py)) {
            enemy_bullet(e->x, e->y, g_px, g_py, 4, 8 + g_deck / 8, 0);
            e->burst--;
            e->cd = e->burst ? 6 : 50;
        } else if (e->burst <= 0 && e->cd <= 0 && d2 < 140 * 140 && los(e->x, e->y, g_px, g_py)) {
            e->burst = 3;
        }
        if (d2 < 12 * 12 && (g_tick & 7) == 0) {
            hurt_player(10);
        }
        return;
    }
    if ((g_tick & 1) == 0) {
        step_axis(e, dx, dy, 1);
    }
    if ((g_tick % 30) == 0) {
        sfx(SFX_STEP);
    }
    if (e->cd > 0) {
        e->cd--;
    } else {
        int base = 2;
        int a;
        if (iabs(dx) > iabs(dy) * 2) {
            base = dx > 0 ? 0 : 4;
        } else if (iabs(dy) > iabs(dx) * 2) {
            base = dy > 0 ? 2 : 6;
        } else if (dx >= 0 && dy >= 0) {
            base = 1;
        } else if (dx < 0 && dy >= 0) {
            base = 3;
        } else if (dx < 0) {
            base = 5;
        } else {
            base = 7;
        }
        for (a = -2; a <= 2; a++) {
            int d = (base + a) & 7;
            spawn_shot(e->x, e->y, DX[d] * 2, DY[d] * 2, 46, 12 + g_deck / 8, 1, SK_ORB, 1);
        }
        e->cd = 56;
    }
    if (d2 < 14 * 14 && (g_tick & 7) == 0) {
        hurt_player(12);
    }
}

static void sim_shots(void) {
    int i, e;
    for (i = 0; i < MAX_SHOT; i++) {
        Shot *s = &g_shot[i];
        int hit = 0;
        if (!s->on) {
            continue;
        }
        s->x += s->vx;
        s->y += s->vy;
        s->life--;
        if (s->x < 0 || s->y < 0 || s->x >= 320 || s->y >= 224 || s->life <= 0) {
            if (s->kind == SK_NADE) {
                queue_boom(s->x, s->y, s->dmg);
            }
            s->on = 0;
            continue;
        }
        if (solid_at(s->x, s->y) || crate_at_point(s->x, s->y)) {
            if (s->kind == SK_NADE) {
                queue_boom(s->x, s->y, s->dmg);
            }
            s->on = 0;
            continue;
        }
        if (s->kind == SK_NADE) {
            for (e = 0; e < MAX_EN; e++) {
                int hw;
                if (!g_enemy[e].on) {
                    continue;
                }
                hw = enemy_half(&g_enemy[e]) + 4;
                if (iabs(g_enemy[e].x - s->x) <= hw && iabs(g_enemy[e].y - s->y) <= hw) {
                    queue_boom(s->x, s->y, s->dmg);
                    s->on = 0;
                    break;
                }
            }
            continue;
        }
        if (s->team == 0) {
            for (e = 0; e < MAX_EN; e++) {
                int hw;
                if (!g_enemy[e].on) {
                    continue;
                }
                hw = enemy_half(&g_enemy[e]);
                if (iabs(g_enemy[e].x - s->x) <= hw && iabs(g_enemy[e].y - s->y) <= hw) {
                    int close = s->kind == SK_SCAT;
                    damage_enemy(e, s->dmg, s->vx, s->vy, close, 0);
                    hit = 1;
                    break;
                }
            }
            if (!hit) {
                for (e = 0; e < MAX_BAR; e++) {
                    if (g_bar[e].on && iabs(g_bar[e].x - s->x) < 8 && iabs(g_bar[e].y - s->y) < 8) {
                        g_bar[e].hp -= s->dmg;
                        if (g_bar[e].hp <= 0) {
                            burst_barrel(e);
                        }
                        hit = 1;
                        break;
                    }
                }
            }
        } else if (iabs(g_px - s->x) < 7 && iabs(g_py - s->y) < 8) {
            hurt_player(s->dmg);
            hit = 1;
        }
        if (hit) {
            s->on = 0;
        }
    }
}

static void sim_mines(void) {
    int i, e;
    for (i = 0; i < MAX_MINE; i++) {
        Mine *m = &g_mine[i];
        int trip = 0;
        if (!m->on) {
            continue;
        }
        if (iabs(g_px - m->x) < 18 && iabs(g_py - m->y) < 18) {
            trip = 1;
        }
        for (e = 0; e < MAX_EN; e++) {
            if (g_enemy[e].on && iabs(g_enemy[e].x - m->x) < 14 && iabs(g_enemy[e].y - m->y) < 14) {
                trip = 1;
            }
        }
        if (m->fuse < 0) {
            if (trip) {
                m->fuse = 18;
            }
        } else {
            m->fuse--;
            if ((m->fuse % 6) == 0) {
                sfx(SFX_MINE);
            }
            if (m->fuse <= 0) {
                m->on = 0;
                queue_boom(m->x, m->y, 30);
            }
        }
    }
}

static void sim_crush(void) {
    int i, e;
    for (i = 0; i < g_ncrush; i++) {
        Crush *c = &g_crush[i];
        if (!c->on) {
            continue;
        }
        c->x += c->dir * 2;
        if (c->x < c->minx || c->x > c->maxx) {
            c->dir = -c->dir;
            c->x += c->dir * 2;
        }
        for (e = 0; e < MAX_CRATE; e++) {
            if (!g_crate[e].on) {
                continue;
            }
            if (iabs(g_crate[e].x - c->x) < 14 && iabs(g_crate[e].y - c->y) < 12) {
                c->dir = -c->dir;
                c->x += c->dir * 2;
                break;
            }
        }
        if (e < MAX_CRATE) {
            continue;
        }
        for (e = 0; e < MAX_BAR; e++) {
            if (g_bar[e].on && iabs(g_bar[e].x - c->x) < 12 && iabs(g_bar[e].y - c->y) < 12) {
                burst_barrel(e);
            }
        }
        if (iabs(g_px - c->x) < 12 && iabs(g_py - c->y) < 12) {
            hurt_player(34);
        }
        for (e = 0; e < MAX_EN; e++) {
            if (!g_enemy[e].on || g_enemy[e].kind == EK_BOSS) {
                continue;
            }
            if (iabs(g_enemy[e].x - c->x) < 12 && iabs(g_enemy[e].y - c->y) < 12) {
                damage_enemy(e, 40, c->dir * 4, 0, 0, 1);
            }
        }
    }
}

static int crate_busy(int x, int y, int self) {
    int i;
    for (i = 0; i < MAX_CRATE; i++) {
        if (i == self || !g_crate[i].on) {
            continue;
        }
        if (iabs(g_crate[i].x - x) < 14 && iabs(g_crate[i].y - y) < 14) {
            return 1;
        }
    }
    for (i = 0; i < MAX_BAR; i++) {
        if (g_bar[i].on && iabs(g_bar[i].x - x) < 14 && iabs(g_bar[i].y - y) < 14) {
            return 1;
        }
    }
    for (i = 0; i < MAX_MINE; i++) {
        if (g_mine[i].on && iabs(g_mine[i].x - x) < 14 && iabs(g_mine[i].y - y) < 14) {
            return 1;
        }
    }
    for (i = 0; i < g_ncrush; i++) {
        if (g_crush[i].on && iabs(g_crush[i].x - x) < 14 && iabs(g_crush[i].y - y) < 14) {
            return 1;
        }
    }
    return 0;
}

static int crate_blocked(int x, int y, int self) {
    return box_hit(x, y, 7, 7) || crate_busy(x, y, self);
}

static void crush_enemies(int x, int y) {
    int e;
    for (e = 0; e < MAX_EN; e++) {
        if (!g_enemy[e].on) {
            continue;
        }
        if (iabs(g_enemy[e].x - x) < 14 && iabs(g_enemy[e].y - y) < 14) {
            kill_enemy(e, 1);
            sfx(SFX_HIT);
        }
    }
}

static void note_crate_secret(Crate *c) {
    if (c->secret && (iabs(c->x - c->hx) > 12 || iabs(c->y - c->hy) > 12)) {
        c->secret = 0;
        g_map[ri(g_rx, g_ry)].keyed = 1;
        spawn_pick(c->hx, c->hy, PK_MED, 35);
        banner(tr("SEGRETO", "SECRET"), 50);
    }
}

static void push_crates(int sx, int sy) {
    int i;
    int px = g_px + sx;
    int py = g_py + sy;
    if (!sx && !sy) {
        return;
    }
    for (i = 0; i < MAX_CRATE; i++) {
        Crate *c = &g_crate[i];
        int dx, dy;
        if (!c->on) {
            continue;
        }
        dx = c->x - g_px;
        dy = c->y - g_py;
        if (iabs(c->x - px) >= 14 || iabs(c->y - py) >= 14) {
            continue;
        }
        if ((sx && dx * sx > 0) || (sy && dy * sy > 0)) {
            c->vx = sx > 0 ? 2 : sx < 0 ? -2 : 0;
            c->vy = sy > 0 ? 2 : sy < 0 ? -2 : 0;
        }
    }
}

static void slide_crates(void) {
    int i;
    for (i = 0; i < MAX_CRATE; i++) {
        Crate *c = &g_crate[i];
        int ox, oy, tx, ty, nx, ny;
        if (!c->on || (!c->vx && !c->vy)) {
            continue;
        }
        ox = c->x;
        oy = c->y;
        nx = ox + c->vx;
        ny = oy;
        if (c->vx && crate_blocked(nx, ny, i)) {
            c->vx = 0;
            nx = ox;
        }
        ny = oy + c->vy;
        if (c->vy && crate_blocked(nx, ny, i)) {
            c->vy = 0;
            ny = oy;
        }
        if (nx == ox && ny == oy) {
            continue;
        }
        c->x = nx;
        c->y = ny;
        crush_enemies(c->x, c->y);
        tx = c->x >> 4;
        ty = c->y >> 4;
        if ((tx != (ox >> 4) || ty != (oy >> 4)) &&
            (unsigned)tx < COLS && (unsigned)ty < ROWS &&
            g_tiles[ty][tx] == TID_FLOOR_PAD) {
            c->x = tx * 16 + 8;
            c->y = ty * 16 + 8;
            c->vx = 0;
            c->vy = 0;
        }
        note_crate_secret(c);
    }
}

static void grant_trick(int kind) {
    if (kind == 3) {
        g_ward = 60 * 1000 / FRAME;
        banner(tr("INVUL 60", "WARD 60"), 70);
    } else if (kind == 2) {
        int tier = zone_tier();
        int bit = tier == 0 ? 2 : (tier == 1 ? 4 : 8);
        int wep = tier == 0 ? W_SCATTER : (tier == 1 ? W_RAIL : W_MINI);
        if (g_held & bit) {
            if (tier == 0) {
                g_ammo_s += 24;
            } else {
                g_ammo_y += tier == 2 ? 12 : 24;
            }
            banner(tr("MUNIZIONI", "AMMO"), 40);
        } else {
            g_held |= bit;
            g_unlocks |= bit;
            g_weapon = wep;
            if (tier == 0) {
                g_ammo_s += 16;
            } else {
                g_ammo_y += tier == 2 ? 20 : 36;
            }
            banner(wep_name(wep), 50);
            flush_disk();
        }
        cap_ammo_fields();
    } else {
        int kit = g_deck >= 24 ? 70 : (g_deck >= 8 ? 35 : 15);
        g_hp += kit;
        if (g_hp > hp_max()) {
            g_hp = hp_max();
        }
        banner(kit >= 70 ? tr("PACCO SALUTE", "MED PACK") : tr("KIT", "MEDKIT"), 40);
    }
    sfx(SFX_PICK);
}

static void check_align(void) {
    Room *r;
    int g, i;
    if (g_ncrate < 3) {
        return;
    }
    r = &g_map[ri(g_rx, g_ry)];
    if (!r->trick || r->keyed) {
        return;
    }
    for (g = 0; g < 3; g++) {
        int ok = 0;
        for (i = 0; i < 3; i++) {
            if (!g_crate[i].on) {
                return;
            }
            if (iabs(g_crate[i].x - g_crate[g].gx) <= 8 && iabs(g_crate[i].y - g_crate[g].gy) <= 8) {
                ok = 1;
            }
        }
        if (!ok) {
            return;
        }
    }
    for (i = 0; i < 3; i++) {
        g_crate[i].on = 0;
        g_crate[i].vx = 0;
        g_crate[i].vy = 0;
    }
    g_ncrate = 0;
    r->keyed = 1;
    grant_trick(r->trick);
}

static int hatch_hidden(int tx, int ty) {
    int i;
    if (crate_covers(tx, ty)) {
        return 1;
    }
    for (i = 0; i < MAX_BAR; i++) {
        if (g_bar[i].on && (g_bar[i].x >> 4) == tx && (g_bar[i].y >> 4) == ty) {
            return 1;
        }
    }
    return 0;
}

static void note_hatch_open(void) {
    int slot = g_art_i[g_rx][g_ry];
    int i;
    if (slot >= ART_MAX || !g_act_on[slot]) {
        return;
    }
    for (i = 0; i < g_act_n[slot]; i++) {
        if (g_act_k[slot][i] == AK_HATCH &&
            !hatch_hidden(g_act_x[slot][i], g_act_y[slot][i])) {
            g_map[ri(g_rx, g_ry)].hatch = 1;
        }
    }
}

static int hatch_in_room(int id, int *tx, int *ty) {
    int slot;
    int i;
    if (id < 0 || id >= 64) {
        return 0;
    }
    slot = g_art_i[id % MAP][id / MAP];
    if (slot >= ART_MAX || !g_act_on[slot]) {
        return 0;
    }
    for (i = 0; i < g_act_n[slot]; i++) {
        if (g_act_k[slot][i] == AK_HATCH) {
            *tx = g_act_x[slot][i];
            *ty = g_act_y[slot][i];
            return 1;
        }
    }
    return 0;
}

static void enter_hatch(int x, int y, int tx, int ty) {
    enter_at(x, y, -1, 1);
    g_px = tx * 16 + 8;
    g_py = ty * 16 + 8;
    g_hatch_hold = 1;
    g_hatch_hold_tx = tx;
    g_hatch_hold_ty = ty;
    if (g_map[ri(x, y)].kind == K_SECRET) {
        banner(tr("SEGRETO", "SECRET"), 50);
    }
}

static int try_hatch(void) {
    int slot = g_art_i[g_rx][g_ry];
    int i;
    int tx = g_px >> 4;
    int ty = g_py >> 4;
    int hx, hy, dest;
    if (g_hatch_hold) {
        if (tx == g_hatch_hold_tx && ty == g_hatch_hold_ty) {
            return 0;
        }
        g_hatch_hold = 0;
    }
    if (slot >= ART_MAX || !g_act_on[slot]) {
        return 0;
    }
    for (i = 0; i < g_act_n[slot]; i++) {
        if (g_act_k[slot][i] == AK_HATCH && g_act_x[slot][i] == tx && g_act_y[slot][i] == ty) {
            break;
        }
    }
    if (i >= g_act_n[slot] || hatch_hidden(tx, ty)) {
        return 0;
    }
    g_map[ri(g_rx, g_ry)].hatch = 1;
    if (g_map[ri(g_rx, g_ry)].kind == K_SECRET) {
        if (!g_back_ok) {
            return 0;
        }
        enter_hatch(g_back_x, g_back_y, g_back_tx, g_back_ty);
        return 1;
    }
    dest = -1;
    hx = 0;
    hy = 0;
    for (i = 0; i < 64; i++) {
        if (g_map[i].on && g_map[i].kind == K_SECRET && hatch_in_room(i, &hx, &hy)) {
            dest = i;
            break;
        }
    }
    if (dest < 0) {
        return 0;
    }
    g_back_ok = 1;
    g_back_x = g_rx;
    g_back_y = g_ry;
    g_back_tx = tx;
    g_back_ty = ty;
    enter_hatch(dest % MAP, dest / MAP, hx, hy);
    return 1;
}

/* 1 se il giocatore è sul pulsante. X lo preme; camminarci non basta. */
static int press_button(void) {
    int tx = g_px >> 4;
    int ty = g_py >> 4;
    if (!g_btn_on || tx != g_btn_tx || ty != g_btn_ty) {
        return 0;
    }
    if (!g_gate_kind || (g_gate_kind == 1 && g_gate_open)) {
        return 1;
    }
    g_gate_open = 1;
    if (g_gate_kind == 1) {
        g_map[ri(g_rx, g_ry)].gate = 1;
        banner(tr("APERTO", "OPEN"), 40);
    } else {
        g_gate_timer = 15 * 1000 / FRAME;
        banner(tr("15 SECONDI", "15 SECONDS"), 40);
    }
    sfx(SFX_DOOR);
    return 1;
}

static void tick_gate(void) {
    if (g_gate_kind != 2 || !g_gate_open) {
        return;
    }
    if (g_gate_timer > 0) {
        g_gate_timer--;
    }
    if (g_gate_timer > 0) {
        return;
    }
    if ((g_px >> 4) == g_gate_tx && (g_py >> 4) == g_gate_ty) {
        return;
    }
    if (crate_covers(g_gate_tx, g_gate_ty)) {
        return;
    }
    g_gate_open = 0;
    banner(tr("CHIUSO", "CLOSED"), 30);
}

static void sim_world(const lippus_pad_t *pad) {
    int hx = pad_held(pad, LIPPUS_RIGHT) - pad_held(pad, LIPPUS_LEFT);
    int hy = pad_held(pad, LIPPUS_DOWN) - pad_held(pad, LIPPUS_UP);
    int step = 2;
    int i, any, d, door;
    g_firing = pad_held(pad, LIPPUS_A);
    if (g_weapon == W_MINI && g_firing && g_ammo_y > 0) {
        step = (g_tick & 2) ? 1 : 2;
    }
    if (hx && hy) {
        step = 1;
    }
    if ((hx || hy) && !pad_held(pad, LIPPUS_B)) {
        g_face = hx > 0 && hy > 0 ? 1 : hx < 0 && hy > 0 ? 3 : hx < 0 && hy < 0 ? 5 : hx > 0 && hy < 0 ? 7
                 : hx > 0                                                                          ? 0
                 : hx < 0                                                                          ? 4
                 : hy > 0                                                                          ? 2
                                                                                                   : 6;
    }
    g_moving = hx || hy;
    if (g_moving) {
        push_crates(hx * step, hy * step);
    }
    slide_crates();
    if (g_moving || g_ncrate) {
        if (g_moving) {
            try_move(&g_px, &g_py, hx * step, hy * step, 5, 6);
        }
        check_align();
    }
    note_hatch_open();
    tick_gate();
    if (try_hatch()) {
        g_tick++;
        return;
    }
    door = stood_door();
    if (door >= 0) {
        int go = (door == 0 && hy < 0) || (door == 2 && hy > 0) || (door == 3 && hx < 0) ||
                 (door == 1 && hx > 0);
        int nx = g_rx + NX[door];
        int ny = g_ry + NY[door];
        if (go && inside(nx, ny) && g_map[ri(nx, ny)].on && g_map[ri(g_rx, g_ry)].door[door] == D_OPEN) {
            int first = !g_map[ri(nx, ny)].visited;
            enter_at(nx, ny, door, 1);
            if (!first) {
                sfx(SFX_DOOR);
            }
            g_tick++;
            return;
        }
    }
    if (g_edge & LIPPUS_X) {
        if (!press_button()) {
            d = nearest_door();
            if (d >= 0) {
                use_door(d);
            } else {
                try_vent();
            }
        }
    }
    if (g_edge & LIPPUS_CLICK) {
        do_melee();
    }
    if (g_edge & LIPPUS_Y) {
        do_grenade();
    }
    if (g_firing) {
        fire_weapon();
    } else if (g_weapon == W_PISTOL && g_lock <= 0 && g_heat > 0) {
        g_heat -= 2;
        if (g_heat < 0) {
            g_heat = 0;
        }
    }
    if (g_lock > 0) {
        g_lock--;
        if (g_lock == 0 && g_heat > 60) {
            g_heat = 60;
        }
    }
    if (g_cd > 0) {
        g_cd--;
    }
    if (g_melee_cd > 0) {
        g_melee_cd--;
    }
    if (g_iframes > 0) {
        g_iframes--;
    }
    if (g_ward > 0) {
        g_ward--;
        if (g_ward == 0) {
            banner(tr("INVUL FINITA", "WARD DOWN"), 30);
        }
    }
    if (g_combat > 0) {
        g_combat--;
    } else if (g_sp < 50 && (g_tick % 12) == 0) {
        g_sp++;
    }
    if (g_grid_off > 0) {
        g_grid_off--;
    }
    if (g_slash > 0) {
        g_slash--;
    }
    if (g_rail_t > 0) {
        g_rail_t--;
    }
    for (i = 0; i < MAX_EN; i++) {
        if (g_enemy[i].on) {
            think_enemy(&g_enemy[i], i);
        }
    }
    sim_shots();
    sim_mines();
    sim_crush();
    if ((g_tick & 7) == 0) {
        int hz = hazard_dmg(g_px, g_py);
        if (hz) {
            hurt_player(hz);
        }
        for (i = 0; i < MAX_EN; i++) {
            int ed;
            if (!g_enemy[i].on) {
                continue;
            }
            ed = hazard_dmg(g_enemy[i].x, g_enemy[i].y);
            if (ed) {
                damage_enemy(i, ed, g_px - g_enemy[i].x, g_py - g_enemy[i].y, 0, 0);
            }
        }
    }
    for (i = 0; i < MAX_PICK; i++) {
        if (g_pick[i].on && iabs(g_pick[i].x - g_px) < 12 && iabs(g_pick[i].y - g_py) < 12) {
            take_pick(i);
        }
    }
    run_booms();
    cap_ammo_fields();
    if (g_hp <= 0) {
        die();
        g_tick++;
        return;
    }
    if (g_boss_down) {
        g_boss_down = 0;
        g_map[ri(g_rx, g_ry)].cleared = 1;
        g_state = g_deck >= g_zones - 1 ? ST_WIN : ST_DECK;
        g_wait = 28;
        g_tick++;
        return;
    }
    any = 0;
    for (i = 0; i < MAX_EN; i++) {
        if (g_enemy[i].on) {
            any = 1;
        }
    }
    if (!any) {
        g_map[ri(g_rx, g_ry)].cleared = 1;
    }
    for (i = 0; i < MAX_FX; i++) {
        if (g_fx[i].on && --g_fx[i].t <= 0) {
            g_fx[i].on = 0;
        }
    }
    if ((g_tick % 90) == 0) {
        for (i = 0; i < MAX_EN; i++) {
            if (g_enemy[i].on && g_enemy[i].kind == EK_DROID) {
                sfx(SFX_DROID);
                break;
            }
        }
    }
    g_tick++;
}

static int capture_save(int slot) {
    int i;
    Slot *s;
    if (slot < 0 || slot >= SAVE_SLOTS) {
        return 0;
    }
    s = &g_slot[slot];
    mem_zero(s, (int)sizeof(*s));
    s->deck = (uint8_t)g_deck;
    s->rx = (uint8_t)g_rx;
    s->ry = (uint8_t)g_ry;
    s->face = (uint8_t)g_face;
    s->weapon = (uint8_t)g_weapon;
    s->hp = (uint8_t)(g_hp > 255 ? 255 : g_hp);
    s->sp = (uint8_t)g_sp;
    s->grenades = (uint8_t)g_grenades;
    s->has_key = (uint8_t)g_has_key;
    s->over = (uint8_t)g_over;
    s->ammo_s = (uint8_t)(g_ammo_s > 255 ? 255 : g_ammo_s);
    s->ammo_y = (uint8_t)(g_ammo_y > 255 ? 255 : g_ammo_y);
    s->heat = (uint8_t)g_heat;
    s->key_used = (uint8_t)g_key_used;
    s->held = (uint8_t)g_held;
    s->ward = (uint16_t)(g_ward > 65535 ? 65535 : g_ward);
    s->px = (uint16_t)g_px;
    s->py = (uint16_t)g_py;
    s->seed = g_seed;
    for (i = 0; i < 64; i++) {
        s->doors[i] = (uint8_t)(g_map[i].door[0] | (g_map[i].door[1] << 2) |
                                (g_map[i].door[2] << 4) | (g_map[i].door[3] << 6));
        bit_set(s->visited, i, g_map[i].visited);
        bit_set(s->cleared, i, g_map[i].cleared);
        bit_set(s->looted, i, g_map[i].looted);
        bit_set(s->keyed, i, g_map[i].keyed);
        bit_set(s->hatch, i, g_map[i].hatch);
        bit_set(s->gate, i, g_map[i].gate);
    }
    s->back_ok = (uint8_t)g_back_ok;
    s->back_x = (uint8_t)g_back_x;
    s->back_y = (uint8_t)g_back_y;
    s->back_tx = (uint8_t)g_back_tx;
    s->back_ty = (uint8_t)g_back_ty;
    s->pick_n = 0;
    for (i = 0; i < 6; i++) {
        if (!g_pick[i].on || s->pick_n >= 6) {
            continue;
        }
        s->pick_kind[s->pick_n] = (uint8_t)g_pick[i].kind;
        s->pick_val[s->pick_n] = (uint8_t)(g_pick[i].val < 0 ? 0 : g_pick[i].val);
        s->pick_x[s->pick_n] = (uint16_t)g_pick[i].x;
        s->pick_y[s->pick_n] = (uint16_t)g_pick[i].y;
        s->pick_n++;
    }
    return write_slot(slot);
}

static void apply_save(int slot) {
    int i;
    Slot *s;
    if (slot < 0 || slot >= SAVE_SLOTS || !g_slot_ok[slot]) {
        return;
    }
    s = &g_slot[slot];
    load_zone(s->deck);
    for (i = 0; i < 64; i++) {
        int d;
        for (d = 0; d < 4; d++) {
            g_map[i].door[d] = (uint8_t)((s->doors[i] >> (d * 2)) & 3);
        }
        g_map[i].visited = (uint8_t)bit_get(s->visited, i);
        g_map[i].cleared = (uint8_t)bit_get(s->cleared, i);
        g_map[i].looted = (uint8_t)bit_get(s->looted, i);
        g_map[i].keyed = (uint8_t)bit_get(s->keyed, i);
        g_map[i].hatch = (uint8_t)bit_get(s->hatch, i);
        g_map[i].gate = (uint8_t)bit_get(s->gate, i);
    }
    g_back_ok = s->back_ok;
    g_back_x = s->back_x;
    g_back_y = s->back_y;
    g_back_tx = s->back_tx;
    g_back_ty = s->back_ty;
    g_rx = s->rx;
    g_ry = s->ry;
    if (!inside(g_rx, g_ry) || !g_map[ri(g_rx, g_ry)].on) {
        g_rx = g_start_x;
        g_ry = g_start_y;
    }
    g_face = s->face & 7;
    g_weapon = s->weapon & 3;
    g_hp = s->hp;
    g_sp = s->sp;
    g_grenades = s->grenades;
    g_has_key = s->has_key;
    g_over = s->over;
    g_ammo_s = s->ammo_s;
    g_ammo_y = s->ammo_y;
    g_heat = s->heat;
    g_key_used = s->key_used;
    g_held = s->held | 1;
    g_ward = s->ward;
    if ((g_held & (1 << g_weapon)) == 0) {
        g_weapon = W_PISTOL;
    }
    g_lock = 0;
    g_cd = 0;
    g_iframes = 0;
    g_slow = 0;
    g_boss_down = 0;
    g_edge = 0;
    build_geometry();
    spawn_population();
    bind_room_devices();
    g_px = s->px;
    g_py = s->py;
    if (box_hit(g_px, g_py, 5, 6)) {
        g_px = 160;
        g_py = 112;
    }
    if (listed_hatch(g_art_i[g_rx][g_ry], g_px >> 4, g_py >> 4)) {
        g_hatch_hold = 1;
        g_hatch_hold_tx = g_px >> 4;
        g_hatch_hold_ty = g_py >> 4;
    }
    for (i = 0; i < MAX_PICK; i++) {
        g_pick[i].on = 0;
    }
    for (i = 0; i < s->pick_n && i < 6; i++) {
        spawn_pick(s->pick_x[i], s->pick_y[i], s->pick_kind[i], s->pick_val[i]);
    }
    if (g_hp > hp_max()) {
        g_hp = hp_max();
    }
    if (g_hp < 1) {
        g_hp = 1;
    }
    g_state = ST_PLAY;
    banner(tr("CARICATO", "LOADED"), 40);
}

static void open_slots(int mode, int back) {
    int i;
    g_slot_mode = mode;
    g_slot_back = back;
    g_confirm = 0;
    g_menu = 0;
    if (mode == 0) {
        for (i = 0; i < SAVE_SLOTS; i++) {
            if (!g_slot_ok[i]) {
                g_menu = i;
                break;
            }
        }
    } else {
        for (i = 0; i < SAVE_SLOTS; i++) {
            if (g_slot_ok[i]) {
                g_menu = i;
                break;
            }
        }
    }
    g_state = ST_SLOT;
}

static void begin_run(void) {
    g_hp = hp_max();
    g_sp = 50;
    g_heat = 0;
    g_lock = 0;
    g_over = 0;
    g_weapon = W_PISTOL;
    g_held = 1;
    g_ammo_s = 0;
    g_ammo_y = 0;
    g_grenades = 1;
    g_has_key = 0;
    g_key_used = 0;
    g_face = 2;
    g_cd = 0;
    g_melee_cd = 0;
    g_iframes = 0;
    g_ward = 0;
    g_combat = 0;
    g_slow = 0;
    g_boss_down = 0;
    g_edge = 0;
    load_zone(0);
    enter_at(g_start_x, g_start_y, -1, 0);
    g_state = ST_PLAY;
    banner(zone_name(0), 70);
}

static void next_deck(void) {
    if (g_deck + 1 >= g_zones) {
        g_state = ST_WIN;
        return;
    }
    g_has_key = 0;
    g_key_used = 0;
    g_hp += 40;
    if (g_hp > hp_max()) {
        g_hp = hp_max();
    }
    g_sp = 50;
    g_heat = 0;
    g_lock = 0;
    load_zone(g_deck + 1);
    enter_at(g_start_x, g_start_y, -1, 0);
    g_state = ST_PLAY;
    banner(zone_name(g_deck), 80);
}

static void draw_flames(void) {
    int i, k;
    for (i = 0; i < g_nvent; i++) {
        int blocked = 0;
        if (!g_vent[i].on || ((g_frame / 22 + g_vent[i].tx) % 3) != 2) {
            continue;
        }
        for (k = 1; k <= 2; k++) {
            int cx = g_vent[i].tx + NX[g_vent[i].dir] * k;
            int cy = g_vent[i].ty + NY[g_vent[i].dir] * k;
            int col = k == 1 ? COL_SPARK_YELLOW : COL_PLASMA_ORANGE;
            if ((unsigned)cx >= COLS || (unsigned)cy >= ROWS) {
                break;
            }
            if (solid_tid(g_tiles[cy][cx]) || crate_covers(cx, cy)) {
                blocked = 1;
            }
            if (blocked) {
                break;
            }
            gfx_fill_rect(cx * 16 + 4 + g_sox, cy * 16 + 3 + g_soy, 8, 10, C(col));
        }
    }
}

static void draw_player(void) {
    const uint8_t *sp;
    int flip = 0;
    int f = g_moving ? ((g_tick / 6) & 1) : 0;
    int ox, oy;
    if (g_iframes && (g_frame & 2)) {
        return;
    }
    if (g_face == 6) {
        sp = f ? &SPR_PLAYER_N_1[0][0] : &SPR_PLAYER_N_0[0][0];
    } else if (g_face == 2) {
        sp = f ? &SPR_PLAYER_S_1[0][0] : &SPR_PLAYER_S_0[0][0];
    } else if (g_face == 1 || g_face == 3) {
        sp = f ? &SPR_PLAYER_SE_1[0][0] : &SPR_PLAYER_SE_0[0][0];
        flip = g_face == 3;
    } else if (g_face == 7 || g_face == 5) {
        sp = f ? &SPR_PLAYER_NE_1[0][0] : &SPR_PLAYER_NE_0[0][0];
        flip = g_face == 5;
    } else {
        sp = f ? &SPR_PLAYER_E_1[0][0] : &SPR_PLAYER_E_0[0][0];
        flip = g_face == 4;
    }
    blit(g_px - 8, g_py - 8, sp, 16, 16, flip, 0);
    if (g_ward > 0) {
        gfx_rect(g_px - 9 + g_sox, g_py - 9 + g_soy, 18, 18, C(COL_BATTERY_GOLD));
    }
    if (g_slash > 0) {
        const uint8_t *sl = &SPR_THERMAL_SLASH_E[0][0];
        int fx = 0;
        int fy = 0;
        if (g_face == 2) {
            sl = &SPR_THERMAL_SLASH_S[0][0];
        } else if (g_face == 6) {
            sl = &SPR_THERMAL_SLASH_S[0][0];
            fy = 1;
        } else if (g_face == 4 || g_face == 3 || g_face == 5) {
            fx = 1;
        }
        ox = DX[g_face] * 12;
        oy = DY[g_face] * 12;
        blit(g_px - 8 + ox, g_py - 8 + oy, sl, 16, 16, fx, fy);
    }
}

static void draw_enemy(const Enemy *e) {
    const uint8_t *sp;
    int flipx = 0;
    int flipy = 0;
    int dx = g_px - e->x;
    int dy = g_py - e->y;
    int east = iabs(dx) > iabs(dy);
    if (e->kind == EK_BOSS) {
        blit(e->x - 16, e->y - 16, &SPR_BOSS_CORE_32[0][0], 32, 32, 0, 0);
        return;
    }
    if (e->kind == EK_BRUTE) {
        blit(e->x - 12, e->y - 14, &SPR_ENEMY_BRUTE_24[0][0], 24, 24, dx < 0, 0);
        return;
    }
    if (e->kind == EK_DROID) {
        sp = ((g_tick / 6) & 1) ? &SPR_ENEMY_DROID_1[0][0] : &SPR_ENEMY_DROID_0[0][0];
        blit(e->x - 8, e->y - 8, sp, 16, 16, 0, 0);
        return;
    }
    if (e->kind == EK_ELITE) {
        if (east) {
            sp = &SPR_ENEMY_ELITE_E_0[0][0];
            flipx = dx < 0;
        } else {
            sp = &SPR_ENEMY_ELITE_S_0[0][0];
            flipy = dy < 0;
        }
    } else if (east) {
        sp = &SPR_ENEMY_GRUNT_E_0[0][0];
        flipx = dx < 0;
    } else {
        sp = ((g_tick / 7) & 1) ? &SPR_ENEMY_GRUNT_S_1[0][0] : &SPR_ENEMY_GRUNT_S_0[0][0];
        flipy = dy < 0;
    }
    blit(e->x - 8, e->y - 8, sp, 16, 16, flipx, flipy);
    if (e->kind == EK_ELITE && e->shield) {
        gfx_fill_rect(e->x - 6 + g_sox, e->y - 10 + g_soy, 12, 2, C(COL_ION_CYAN));
    }
}

static void draw_medkit(int x, int y, int val) {
    int side = 10;
    int marks = 1;
    int i;
    if (val <= 0) {
        side = 22;
        marks = 4;
    } else if (val >= 70) {
        side = 18;
        marks = 3;
    } else if (val >= 35) {
        side = 14;
        marks = 2;
    }
    blit_scaled(x - side / 2, y - side / 2, &SPR_DROP_MEDKIT[0][0], 16, 16, side, side);
    for (i = 0; i < marks; i++) {
        int px = x - marks * 2 + i * 4;
        gfx_fill_rect(px + g_sox, y + side / 2 + 1 + g_soy, 2, 2, C(COL_NEON_LIME));
    }
}

static const uint8_t *pick_sprite(int kind) {
    if (kind == PK_MED) {
        return &SPR_DROP_MEDKIT[0][0];
    }
    if (kind == PK_SH) {
        return &SPR_DROP_SHIELD_CELL[0][0];
    }
    if (kind == PK_FUS) {
        return &SPR_DROP_FUSION_CELL[0][0];
    }
    if (kind == PK_YEL) {
        return &SPR_DROP_YELLOW_BATTERY[0][0];
    }
    if (kind == PK_RED) {
        return &SPR_DROP_RED_CORE[0][0];
    }
    if (kind == PK_KEY) {
        return &SPR_DROP_KEYCARD[0][0];
    }
    if (kind == PK_DATA) {
        return &SPR_DROP_TACTICAL_DATA[0][0];
    }
    if (kind == PK_WSC) {
        return &ICON_WEP_SCATTERGUN[0][0];
    }
    if (kind == PK_WRA) {
        return &ICON_WEP_RAILGUN[0][0];
    }
    return &ICON_WEP_MINIGUN[0][0];
}

static const uint8_t *shot_sprite(int kind) {
    if (kind == SK_OC || kind == SK_SCAT) {
        return &SPR_PROJ_PULSE_OVERCHARGE[0][0];
    }
    if (kind == SK_LASER) {
        return &SPR_PROJ_ENEMY_LASER[0][0];
    }
    if (kind == SK_ORB) {
        return &SPR_PROJ_BRUTE_ORB[0][0];
    }
    if (kind == SK_NADE) {
        return &SPR_GRENADE_PLASMA_8[0][0];
    }
    return &SPR_PROJ_PULSE_PLAYER[0][0];
}

static void draw_map(int x, int y, int scale) {
    int ry, rx;
    if (y >= 16) {
        gfx_fill_rect(x - 1, y - 1, MAP * scale + 2, MAP * scale + 2, C(COL_HULL_DARK));
    } else {
        gfx_fill_rect(x, y, MAP * scale, MAP * scale, C(COL_HULL_DARK));
    }
    for (ry = 0; ry < MAP; ry++) {
        for (rx = 0; rx < MAP; rx++) {
            int id = ri(rx, ry);
            int col = -1;
            int known, near, d;
            if (!g_map[id].on || (g_map[id].kind == K_SECRET && (rx != g_rx || ry != g_ry))) {
                continue;
            }
            known = g_map[id].visited;
            near = 0;
            for (d = 0; d < 4; d++) {
                int nx = rx + NX[d];
                int ny = ry + NY[d];
                if (g_map[id].door[d] && inside(nx, ny) && g_map[ri(nx, ny)].visited) {
                    near = 1;
                }
            }
            if (rx == g_rx && ry == g_ry && g_state != ST_TITLE && g_state != ST_UP) {
                col = COL_ICE_GLOW;
            } else if (g_map[id].kind == K_BOSS && !g_map[id].cleared) {
                col = COL_LASER_RED;
            } else if (known) {
                col = COL_STEEL_MID;
            } else if (near) {
                col = COL_SHIELD_BLUE;
            }
            if (col >= 0) {
                gfx_fill_rect(x + rx * scale, y + ry * scale, scale, scale, C(col));
            }
        }
    }
}

static void crate_edge(int x, int y, int col) {
    uint16_t c = C(col);
    x += g_sox;
    y += g_soy;
    gfx_fill_rect(x, y, 16, 2, c);
    gfx_fill_rect(x, y + 14, 16, 2, c);
    gfx_fill_rect(x, y, 2, 16, c);
    gfx_fill_rect(x + 14, y, 2, 16, c);
}

static void draw_world(void) {
    int ty, tx, i;
    g_sox = 0;
    g_soy = 0;
    if (g_shake > 0) {
        g_sox = (g_frame & 2) ? 2 : -2;
        g_soy = (g_frame & 1) ? 1 : -1;
        g_shake--;
    }
    gfx_clear(C(COL_VOID_BLACK));
    gfx_clip(0, 0, 320, 224);
    for (ty = 0; ty < ROWS; ty++) {
        for (tx = 0; tx < COLS; tx++) {
            int tid = g_tiles[ty][tx];
            if (tid == TID_HAZARD_GRID_OFF) {
                int p = grid_phase(tx, ty);
                int on = p == 3 || (p == 2 && (g_frame & 4));
                tid = on ? TID_HAZARD_GRID_ON : TID_HAZARD_GRID_OFF;
            }
            tile_at(tx * 16, ty * 16, tid);
            if (g_tiles[ty][tx] == TID_CRATE_COVER) {
                crate_edge(tx * 16, ty * 16, COL_SHIELD_BLUE);
            }
        }
    }
    draw_flames();
    for (i = 0; i < MAX_MINE; i++) {
        if (!g_mine[i].on) {
            continue;
        }
        if (g_mine[i].fuse >= 0 && (g_frame & 2)) {
            continue;
        }
        blit(g_mine[i].x - 8, g_mine[i].y - 8, &SPR_HAZARD_MINE[0][0], 16, 16, 0, 0);
    }
    for (i = 0; i < MAX_BAR; i++) {
        if (g_bar[i].on) {
            blit(g_bar[i].x - 8, g_bar[i].y - 8, &SPR_BARREL_PLASMA[0][0], 16, 16, 0, 0);
        }
    }
    for (i = 0; i < MAX_CRATE; i++) {
        if (g_crate[i].on) {
            tile_at(g_crate[i].x - 8, g_crate[i].y - 8, TID_CRATE_COVER);
            crate_edge(g_crate[i].x - 8, g_crate[i].y - 8, COL_BATTERY_GOLD);
        }
    }
    {
        int slot = g_art_i[g_rx][g_ry];
        if (slot < ART_MAX && g_act_on[slot]) {
            for (i = 0; i < g_act_n[slot]; i++) {
                int hx, hy;
                if (g_act_k[slot][i] != AK_HATCH) {
                    continue;
                }
                hx = g_act_x[slot][i];
                hy = g_act_y[slot][i];
                if (!hatch_hidden(hx, hy)) {
                    int x = hx * 16 + g_sox;
                    int y = hy * 16 + g_soy;
                    gfx_fill_rect(x + 2, y + 2, 12, 12, C(COL_HULL_DARK));
                    gfx_fill_rect(x + 5, y + 5, 6, 6, C(COL_SHIELD_BLUE));
                }
            }
        }
    }
    if (g_btn_on) {
        int x = g_btn_tx * 16 + g_sox;
        int y = g_btn_ty * 16 + g_soy;
        gfx_fill_rect(x + 1, y + 1, 14, 14, C(COL_HULL_DARK));
        gfx_fill_rect(x + 3, y + 3, 10, 10, C(COL_AMBER_DARK));
        gfx_fill_rect(x + 4, y + 4, 8, 8, C(COL_BATTERY_GOLD));
        gfx_fill_rect(x + 5, y + 5, 3, 3, C(COL_SPARK_YELLOW));
    }
    if (g_gate_kind) {
        int x = g_gate_tx * 16 + g_sox;
        int y = g_gate_ty * 16 + g_soy;
        if (g_gate_open) {
            gfx_fill_rect(x + 2, y + 7, 12, 2, C(COL_ICE_GLOW));
        } else {
            gfx_fill_rect(x + 2, y + 2, 12, 12, C(COL_HULL_DARK));
            gfx_fill_rect(x + 3, y + 4, 10, 2, C(COL_LASER_RED));
            gfx_fill_rect(x + 3, y + 10, 10, 2, C(COL_LASER_RED));
        }
    }
    for (i = 0; i < g_ncrush; i++) {
        if (g_crush[i].on) {
            blit(g_crush[i].x - 8, g_crush[i].y - 8, &SPR_HAZARD_CRUSHER[0][0], 16, 16, 0, 0);
        }
    }
    for (i = 0; i < MAX_PICK; i++) {
        if (g_pick[i].on) {
            if (g_pick[i].kind == PK_MED) {
                draw_medkit(g_pick[i].x, g_pick[i].y, g_pick[i].val);
            } else {
                blit(g_pick[i].x - 8, g_pick[i].y - 8, pick_sprite(g_pick[i].kind), 16, 16, 0, 0);
            }
        }
    }
    for (i = 0; i < MAX_EN; i++) {
        if (g_enemy[i].on) {
            draw_enemy(&g_enemy[i]);
        }
    }
    if (g_state != ST_TITLE) {
        draw_player();
    }
    for (i = 0; i < MAX_SHOT; i++) {
        if (!g_shot[i].on) {
            continue;
        }
        blit(g_shot[i].x - 4, g_shot[i].y - 4, shot_sprite(g_shot[i].kind), 8, 8, 0, 0);
    }
    g_dot = find_dot();
    if (g_dot >= 0) {
        blit(g_enemy[g_dot].x - 8, g_enemy[g_dot].y - 8, &SPR_REDDOT_RETICLE[0][0], 16, 16, 0, 0);
    }
    if (g_rail_t > 0) {
        gfx_line(g_px + g_sox, g_py + g_soy, g_rail_x + g_sox, g_rail_y + g_soy, C(COL_ION_CYAN));
    }
    for (i = 0; i < MAX_FX; i++) {
        const uint8_t *sp;
        if (!g_fx[i].on) {
            continue;
        }
        sp = g_fx[i].t > 8 ? &SPR_EXPLOSION_0[0][0]
                           : (g_fx[i].t > 4 ? &SPR_EXPLOSION_1[0][0] : &SPR_EXPLOSION_2[0][0]);
        blit(g_fx[i].x - 8, g_fx[i].y - 8, sp, 16, 16, 0, 0);
    }
    gfx_clip(0, 0, 0, 0);
    g_sox = 0;
    g_soy = 0;
}

static void draw_hud(void) {
    int hp_w, sh_w, i;
    char num[8];
    gfx_fill_rect(0, 224, 320, 16, C(COL_VOID_BLACK));
    gfx_fill_rect(0, 224, 320, 1, C(COL_STEEL_SHADOW));
    blit(2, 225, &ICON_HUD_HP_8[0][0], 8, 8, 0, 0);
    gfx_fill_rect(12, 227, 90, 4, C(COL_HULL_DARK));
    hp_w = hp_max() > 0 ? g_hp * 88 / hp_max() : 0;
    if (hp_w > 0) {
        gfx_fill_rect(13, 228, hp_w, 2, C(g_hp * 4 < hp_max() ? COL_CORAL_GLOW : COL_LASER_RED));
    }
    blit(2, 232, &ICON_HUD_SHIELD_8[0][0], 8, 8, 0, 0);
    gfx_fill_rect(12, 234, 90, 4, C(COL_HULL_DARK));
    sh_w = g_sp * 88 / 50;
    if (sh_w > 0) {
        gfx_fill_rect(13, 235, sh_w, 2, C(COL_ION_CYAN));
    }
    if (g_weapon == W_PISTOL) {
        int heat_w = g_heat * 78 / 100;
        int hx0 = 122 + 55 * 78 / 100;
        int hx1 = 122 + 75 * 78 / 100;
        int col = g_lock ? ((g_frame & 4) ? COL_LASER_RED : COL_BATTERY_GOLD)
                         : (g_heat > 75 ? COL_PLASMA_ORANGE : COL_MOSS_TECH);
        gfx_fill_rect(120, 230, 82, 8, C(COL_HULL_DARK));
        if (heat_w > 0) {
            gfx_fill_rect(122, 232, heat_w, 4, C(col));
        }
        if (hx1 > hx0) {
            gfx_fill_rect(hx0, 228, hx1 - hx0, 1, C(COL_ICE_GLOW));
            gfx_fill_rect(hx0, 238, hx1 - hx0, 1, C(COL_VENOM_GREEN));
        }
        for (i = 0; i < g_over && i < 3; i++) {
            gfx_fill_rect(206 + i * 4, 232, 3, 4, C(COL_NEON_LIME));
        }
    } else {
        const uint8_t *ic = g_weapon == W_SCATTER ? &ICON_WEP_SCATTERGUN[0][0]
                            : g_weapon == W_RAIL  ? &ICON_WEP_RAILGUN[0][0]
                                                  : &ICON_WEP_MINIGUN[0][0];
        blit(116, 224, ic, 16, 16, 0, 0);
        fmt_u(num, (unsigned)(g_weapon == W_SCATTER ? g_ammo_s : g_ammo_y));
        text(134, 230, num, COL_BATTERY_GOLD, 1);
    }
    for (i = 0; i < 4; i++) {
        if (i < g_grenades) {
            blit(214 + i * 10, 230, &ICON_HUD_GRENADE_8[0][0], 8, 8, 0, 0);
        } else {
            gfx_fill_rect(216 + i * 10, 232, 4, 4, C(COL_HULL_DARK));
        }
    }
    if (g_ward > 0) {
        int sec = (g_ward * FRAME + 999) / 1000;
        fmt_u(num, (unsigned)sec);
        text(236, 16, tr("INV", "WARD"), COL_BATTERY_GOLD, 1);
        text(276, 16, num, COL_BATTERY_GOLD, 1);
    }
    if (g_has_key > 0) {
        char num[4];
        blit(248, 230, &ICON_HUD_KEYCARD_8[0][0], 8, 8, 0, 0);
        if (g_has_key > 1) {
            num[0] = (char)('0' + (g_has_key > 9 ? 9 : g_has_key));
            num[1] = 0;
            text(258, 228, num, COL_LASER_RED, 1);
        }
    }
    draw_map(300, 224, 2);
}

static void draw_banner(void) {
    if (g_banner_t > 0 && g_banner[0]) {
        text(-1, 8, g_banner, COL_CHROME_WHITE, 1);
        g_banner_t--;
    }
}

static void panel(int x, int y, int w, int h) {
    gfx_fill_rect(x, y, w, h, C(COL_VOID_BLACK));
    gfx_rect(x, y, w, h, C(COL_TITANIUM_LIGHT));
}

static void title_bg(void) {
    int ty, tx;
    gfx_clear(C(COL_VOID_BLACK));
    g_sox = 0;
    g_soy = 0;
    for (ty = 0; ty < 14; ty++) {
        for (tx = 0; tx < 20; tx++) {
            int tid = (ty == 0 || ty == 13 || tx == 0 || tx == 19) ? TID_WALL_HULL : TID_FLOOR_PLATE;
            if (ty == 4 && (tx == 3 || tx == 16)) {
                tid = TID_CRATE_COVER;
            }
            tile_at(tx * 16, ty * 16, tid);
        }
    }
    blit(12, 168, &SPR_PLAYER_E_0[0][0], 16, 16, 0, 0);
    blit(292, 168, &SPR_ENEMY_GRUNT_E_0[0][0], 16, 16, 1, 0);
}

static void draw_vol_hint(void) {
    char line[20];
    int i;
    int n = 0;
    const char *p = "Y+  B-  VOL ";
    while (*p && n < 14) {
        line[n++] = *p++;
    }
    for (i = 0; i < BGM_LVL_MAX; i++) {
        line[n++] = (char)(i < g_bgm_lvl ? '#' : '-');
    }
    line[n] = 0;
    text(-1, 162, line, g_bgm_lvl ? COL_BATTERY_GOLD : COL_STEEL_MID, 1);
}

static void title_foot(void) {
    char num[8];
    text(-1, 176, tr("PREMI START", "PRESS START"), COL_NEON_LIME, 1);
    text(-1, 188, tr("SELECT POTENZIA", "SELECT UPGRADES"), COL_BATTERY_GOLD, 1);
    fmt_u(num, (unsigned)g_data);
    text(40, 206, tr("DATI", "DATA"), COL_TITANIUM_LIGHT, 1);
    text(80, 206, num, COL_NEON_LIME, 1);
    if (any_save()) {
        text(168, 206, tr("X CARICA", "X LOAD"), COL_ION_CYAN, 1);
    }
}

static void loot_row(int y, const uint8_t *spr, const char *name, const char *note, int col) {
    int bob = (g_frame / 10) & 1;
    blit(48, y + bob, spr, 16, 16, 0, 0);
    text(72, y, name, col, 1);
    text(72, y + 8, note, COL_TITANIUM_LIGHT, 1);
}

static void draw_title(void) {
    char num[8];
    title_bg();
    panel(28, 8, 264, 224);
    if (g_page == 1) {
        text(-1, 16, tr("ARMI A TERRA", "GUNS ON THE FLOOR"), COL_ION_CYAN, 1);
        text(-1, 28, tr("SALA CHIAVE, UNA A ZONA", "KEYCARD ROOM, ONE PER ZONE"), COL_TITANIUM_LIGHT, 1);
        loot_row(46, &ICON_WEP_SCATTERGUN[0][0], "SCATTER", tr("STIVA", "HOLD"), COL_PLASMA_ORANGE);
        loot_row(70, &ICON_WEP_RAILGUN[0][0], "RAIL", tr("MOTORI", "DRIVE"), COL_ION_CYAN);
        loot_row(94, &ICON_WEP_MINIGUN[0][0], tr("MITRA", "MINIGUN"), tr("ARMERIA", "ARMORY"), COL_BATTERY_GOLD);
        loot_row(126, &ICON_WEP_PISTOL[0][0], tr("PISTOLA", "PISTOL"), tr("GIA' CON TE", "ALREADY WITH YOU"),
                 COL_CHROME_WHITE);
        title_foot();
    } else if (g_page == 2) {
        text(-1, 16, tr("KIT SALUTE", "MEDKITS"), COL_NEON_LIME, 1);
        loot_row(30, &SPR_DROP_MEDKIT[0][0], tr("DAL CEROTTO AL PIENO", "PATCH TO FULL"),
                 tr("15  35  70  TUTTA", "15  35  70  ALL HP"), COL_NEON_LIME);
        loot_row(54, &SPR_DROP_SHIELD_CELL[0][0], tr("CELLA SCUDO", "SHIELD CELL"),
                 tr("RICARICA LO SCUDO", "RESTORES SHIELD"), COL_ION_CYAN);
        text(-1, 76, tr("MUNIZIONI", "AMMO"), COL_BATTERY_GOLD, 1);
        loot_row(90, &SPR_DROP_FUSION_CELL[0][0], tr("CELLA FUSION", "FUSION CELL"), "SCATTER", COL_PLASMA_ORANGE);
        loot_row(112, &SPR_DROP_YELLOW_BATTERY[0][0], tr("CELLA GIALLA", "YELLOW CELL"),
                 tr("RAIL E MITRA", "RAIL AND MINIGUN"), COL_BATTERY_GOLD);
        loot_row(134, &SPR_DROP_RED_CORE[0][0], tr("NUCLEO ROSSO", "RED CORE"), tr("GRANATE", "GRENADES"),
                 COL_LASER_RED);
        title_foot();
    } else {
        text(-1, 20, "INCURSORE", COL_ION_CYAN, 2);
        text(-1, 56, tr("VS EGEMONIA", "VS HEGEMONY"), COL_PLASMA_VIOLET, 1);
        if (g_page == 3) {
            text(-1, 80, tr("LEVA MUOVE E MIRA", "STICK MOVE AND AIM"), COL_CHROME_WHITE, 1);
            text(-1, 96, tr("A SPARA    B STRAFE", "A FIRE    B STRAFE"), COL_CHROME_WHITE, 1);
            text(-1, 112, tr("X PORTA O SFIATO", "X DOOR OR VENT"), COL_CHROME_WHITE, 1);
            text(-1, 128, tr("Y GRANATA", "Y GRENADE"), COL_CHROME_WHITE, 1);
            text(-1, 144, tr("CLICK LAMA", "CLICK BLADE"), COL_CHROME_WHITE, 1);
        } else if (g_page == 4) {
            text(-1, 80, tr("SELECT CAMBIA ARMA", "SELECT SWAPS GUNS"), COL_CHROME_WHITE, 1);
            text(-1, 96, tr("TIENI SELECT: ZAINO", "HOLD SELECT FOR GEAR"), COL_CHROME_WHITE, 1);
            text(-1, 120, tr("LA MORTE AZZERA LA RUN", "DEATH RESETS THE RUN"), COL_LASER_RED, 1);
            text(-1, 136, tr("I DATI RESTANO", "DATA STAYS WITH YOU"), COL_NEON_LIME, 1);
        } else {
            text(-1, 84, tr("LE FRECCE CAMBIANO PAGINA", "STICK FLIPS THESE SLIDES"), COL_CHROME_WHITE, 1);
            text(-1, 108, tr("ARMI, KIT, MUNIZIONI", "GUNS, MEDKIT, AMMO"), COL_BATTERY_GOLD, 1);
            fmt_u(num, (unsigned)g_data);
            text(96, 132, tr("DATI", "DATA"), COL_TITANIUM_LIGHT, 1);
            text(136, 132, num, COL_NEON_LIME, 1);
        }
        text(-1, 176, tr("PREMI START", "PRESS START"), COL_NEON_LIME, 1);
        text(-1, 192, tr("SELECT POTENZIA", "SELECT UPGRADES"), COL_BATTERY_GOLD, 1);
        if (any_save()) {
            text(-1, 208, tr("X CARICA", "X LOAD"), COL_ION_CYAN, 1);
        }
    }
    draw_vol_hint();
    text(-1, 220, tr("CLICK LINGUA", "CLICK LANGUAGE"), COL_ION_CYAN, 1);
}

static void draw_upgrade(void) {
    char num[8];
    int i;
    const char *name0 = tr("SCAFO +10 PS", "HULL +10 HP");
    const char *name1 = tr("RAFFREDDAMENTO", "COOLANT");
    const char *name2 = tr("MIRINO ROSSO", "RED DOT");
    const char *name[3];
    int rank[3];
    int maxr[3];
    rank[0] = g_hp_rank;
    rank[1] = g_heat_rank;
    rank[2] = g_dot_rank;
    maxr[0] = 3;
    maxr[1] = 2;
    maxr[2] = 2;
    name[0] = name0;
    name[1] = name1;
    name[2] = name2;
    draw_title();
    panel(28, 16, 264, 200);
    text(-1, 26, tr("DATI TATTICI", "TACTICAL DATA"), COL_ION_CYAN, 1);
    fmt_u(num, (unsigned)g_data);
    text(-1, 40, num, COL_NEON_LIME, 1);
    for (i = 0; i < 3; i++) {
        char row[20];
        int n = 0;
        const char *s = name[i];
        int y = 64 + i * 28;
        while (s[n] && n < 16) {
            row[n] = s[n];
            n++;
        }
        row[n] = 0;
        text(48, y, i == g_menu ? ">" : " ", COL_SPARK_YELLOW, 1);
        text(64, y, row, i == g_menu ? COL_CHROME_WHITE : COL_TITANIUM_LIGHT, 1);
        fmt_u(num, (unsigned)rank[i]);
        text(210, y, num, COL_BATTERY_GOLD, 1);
        text(226, y, "/", COL_STEEL_MID, 1);
        fmt_u(num, (unsigned)maxr[i]);
        text(240, y, num, COL_STEEL_MID, 1);
    }
    text(-1, 160, tr("COSTO 3    A COMPRA", "COST 3    A BUY"), COL_VENOM_GREEN, 1);
    text(-1, 178, tr("B INDIETRO", "B BACK"), COL_TITANIUM_LIGHT, 1);
    text(-1, 196, tr("LE ARMI RESTANO", "GUNS STAY IN THE POOL"), COL_STEEL_MID, 1);
}

static void draw_pause(void) {
    int i;
    draw_world();
    draw_hud();
    panel(80, 48, 160, 128);
    text(-1, 58, tr("SISTEMA", "SYSTEM"), COL_ION_CYAN, 1);
    for (i = 0; i < 4; i++) {
        text(112, 78 + i * 16, i == g_menu ? ">" : " ", COL_SPARK_YELLOW, 1);
        text(128, 78 + i * 16, pause_item(i), i == g_menu ? COL_CHROME_WHITE : COL_TITANIUM_LIGHT, 1);
    }
}

static void draw_slots(void) {
    int i;
    if (g_slot_back == ST_PAUSE) {
        draw_world();
        draw_hud();
    } else {
        title_bg();
    }
    panel(16, 8, 288, 208);
    text(-1, 16, g_slot_mode ? tr("CARICA SLOT", "LOAD SLOT") : tr("SALVA SLOT", "SAVE SLOT"), COL_ION_CYAN, 1);
    for (i = 0; i < SAVE_SLOTS; i++) {
        char num[8];
        int y = 36 + i * 18;
        int on = i == g_menu;
        int col = on ? COL_CHROME_WHITE : COL_TITANIUM_LIGHT;
        text(28, y, on ? ">" : " ", COL_SPARK_YELLOW, 1);
        num[0] = (char)('1' + i);
        num[1] = 0;
        text(44, y, num, col, 1);
        if (!g_slot_ok[i]) {
            text(62, y, tr("VUOTO", "EMPTY"), on ? COL_STEEL_MID : COL_STEEL_SHADOW, 1);
            continue;
        }
        text(62, y, zone_name(g_slot[i].deck), col, 1);
        fmt_u(num, g_slot[i].rx);
        text(148, y, num, col, 1);
        text(166, y, ",", COL_STEEL_MID, 1);
        fmt_u(num, g_slot[i].ry);
        text(174, y, num, col, 1);
        text(206, y, tr("PS", "HP"), COL_STEEL_MID, 1);
        fmt_u(num, g_slot[i].hp);
        text(228, y, num, COL_NEON_LIME, 1);
    }
    if (g_confirm) {
        text(-1, 188, tr("SOVRASCRIVI? A SI  B NO", "OVERWRITE?  A YES  B NO"), COL_LASER_RED, 1);
    } else if (g_slot_mode) {
        text(-1, 188, tr("A CARICA   B INDIETRO", "A LOAD    B BACK"), COL_TITANIUM_LIGHT, 1);
    } else {
        text(-1, 188, tr("A SALVA    B INDIETRO", "A SAVE    B BACK"), COL_TITANIUM_LIGHT, 1);
    }
}

static void draw_inv(void) {
    int i;
    char num[8];
    draw_world();
    draw_hud();
    panel(16, 16, 200, 190);
    text(28, 24, tr("ZAINO", "GEAR"), COL_ION_CYAN, 1);
    for (i = 0; i < 4; i++) {
        int have = (g_held & (1 << i)) != 0;
        text(28, 42 + i * 16, wep_name(i), have ? COL_CHROME_WHITE : COL_STEEL_SHADOW, 1);
        if (i == W_PISTOL) {
            text(120, 42, "INF", COL_VENOM_GREEN, 1);
        } else if (have) {
            fmt_u(num, (unsigned)(i == W_SCATTER ? g_ammo_s : g_ammo_y));
            text(120, 42 + i * 16, num, COL_BATTERY_GOLD, 1);
        }
    }
    text(28, 112, tr("GRANATE", "GRENADES"), COL_CHROME_WHITE, 1);
    fmt_u(num, (unsigned)g_grenades);
    text(120, 112, num, COL_PLASMA_VIOLET, 1);
    text(28, 128, tr("CHIAVI", "KEYCARDS"), COL_CHROME_WHITE, 1);
    fmt_u(num, (unsigned)g_has_key);
    text(120, 128, num, g_has_key ? COL_LASER_RED : COL_STEEL_MID, 1);
    text(28, 144, tr("DATI", "DATA"), COL_CHROME_WHITE, 1);
    fmt_u(num, (unsigned)g_data);
    text(120, 144, num, COL_NEON_LIME, 1);
    text(28, 168, tr("B CHIUDI", "B CLOSE"), COL_TITANIUM_LIGHT, 1);
    draw_map(230, 36, 8);
    text(230, 110, zone_name(g_deck), COL_ION_CYAN, 1);
}

static void draw_end(const char *a, const char *b, const char *c) {
    draw_world();
    draw_hud();
    panel(50, 70, 220, 90);
    text(-1, 84, a, COL_LASER_RED, 1);
    text(-1, 104, b, COL_CHROME_WHITE, 1);
    text(-1, 124, c, COL_TITANIUM_LIGHT, 1);
}

static void buy_upgrade(void) {
    int *rank = g_menu == 0 ? &g_hp_rank : (g_menu == 1 ? &g_heat_rank : &g_dot_rank);
    int maxr = g_menu == 0 ? 3 : 2;
    if (*rank >= maxr || g_data < 3) {
        sfx(SFX_LOCK);
        return;
    }
    g_data -= 3;
    (*rank)++;
    flush_disk();
    sfx(SFX_VENT);
}

static const char *const CRAWL_IT[] = {
    "NELL'ORLO ESTERNO DELLA GALASSIA,",
    "SOTTO IL GIOGO DELL'EGEMONIA...",
    "",
    "INCURSORE vs EGEMONIA",
    "",
    "EPISODIO I",
    "L'ASSALTO ALL'INCROCIATORE",
    "",
    "",
    "Sono tempi bui per i mondi liberi.",
    "La flotta dell'EGEMONIA ha chiuso",
    "ogni rotta commerciale con la sua",
    "ammiraglia corazzata, una fortezza",
    "spaziale ritenuta inespugnabile.",
    "",
    "A bordo di una capsula furtiva,",
    "un solitario INCURSORE ha appena",
    "forzato i portelli della STIVA",
    "INFERIORE per colpire il nemico",
    "dal suo interno.",
    "",
    "La missione e' disperata:",
    "risalire tutti i QUINDICI PONTI",
    "della nave, dalla Stiva fino",
    "alla PLANCIA DI COMANDO SUPREMA,",
    "e distruggere il Nucleo Centrale.",
    "",
    "Per sopravvivere alle difese",
    "dell'Egemonia dovrai padroneggiare",
    "ogni risorsa a bordo:",
    "",
    "- LE CHIAVI COLORATE: recupera le",
    "  Keycard Ciano, Gialla, Rossa e",
    "  Viola per aprire le paratie",
    "  blindate che sbarrano i ponti.",
    "",
    "- ENIGMI E COPERTURE: spingi le",
    "  casse cargo per proteggerti dal",
    "  fuoco nemico o per tenere attive",
    "  le pedane a pressione nascoste.",
    "",
    "- ESPLOSIONI E SEGRETI: fai",
    "  saltare in aria i barili al",
    "  plasma o usa le granate per",
    "  abbattere i muri crepati.",
    "",
    "Dietro le pareti segrete si",
    "celano armi sperimentali,",
    "potenziamenti vitali e gli",
    "ASCENSORI DI SERVIZIO OCCULTI,",
    "scorciatoie capaci di farti",
    "saltare interi ponti verso la",
    "vetta dell'incrociatore.",
    "",
    "Impugna la pistola a impulsi,",
    "affila la lama termica e",
    "prepara l'irruzione.",
    "",
    "Il destino del settore e' nelle",
    "tue mani, Incursore....",
    0,
};

static const char *const CRAWL_EN[] = {
    "ON THE OUTER RIM OF THE GALAXY,",
    "UNDER THE YOKE OF THE HEGEMONY...",
    "",
    "INCURSOR VS HEGEMONY",
    "",
    "EPISODE I",
    "ASSAULT ON THE CRUISER",
    "",
    "",
    "Dark times for the free worlds.",
    "The HEGEMONY fleet has closed",
    "every trade route with its",
    "armored flagship, a fortress",
    "thought to be impregnable.",
    "",
    "Aboard a stealth pod,",
    "a lone INCURSOR has just",
    "forced the LOWER HOLD hatches",
    "to strike the enemy",
    "from the inside.",
    "",
    "The mission is desperate:",
    "climb all FIFTEEN DECKS,",
    "from the Hold up to the",
    "SUPREME COMMAND BRIDGE,",
    "and destroy the Central Core.",
    "",
    "To survive the defenses",
    "of the Hegemony you must",
    "master every resource aboard:",
    "",
    "- COLORED KEYS: recover the",
    "  Cyan, Yellow, Red and",
    "  Violet keycards to open",
    "  the sealed deck bulkheads.",
    "",
    "- PUZZLES AND COVER: push",
    "  cargo crates to block",
    "  enemy fire, or to hold",
    "  hidden pressure plates.",
    "",
    "- BLASTS AND SECRETS: blow",
    "  the plasma barrels, or use",
    "  grenades to break open",
    "  the cracked walls.",
    "",
    "Behind the secret walls",
    "lie experimental weapons,",
    "vital upgrades and the",
    "HIDDEN SERVICE LIFTS,",
    "shortcuts that skip whole",
    "decks on the way up",
    "the cruiser.",
    "",
    "Draw the pulse pistol,",
    "hone the thermal blade",
    "and prepare the breach.",
    "",
    "The fate of the sector is",
    "in your hands, Incursor....",
    0,
};

static void draw_stars(void) {
    uint32_t n = 0x1A2B3C4Du;
    int i;
    for (i = 0; i < 56; i++) {
        int x, y;
        n = n * 1664525u + 1013904223u;
        x = (int)((n >> 16) % 320u);
        n = n * 1664525u + 1013904223u;
        y = (int)((n >> 16) % 232u);
        if (((g_frame + i * 3) & 31) < 6) {
            continue;
        }
        gfx_fill_rect(x, y, 1, 1, C(((i + g_frame) & 8) ? COL_CHROME_WHITE : COL_STEEL_MID));
    }
}

static void open_crawl(void) {
    g_state = ST_CRAWL;
    g_crawl = 0;
    g_wait = 0;
    g_sox = 0;
    g_soy = 0;
}

static int crawl_skip(const lippus_pad_t *pad) {
    return (pad->pressed & (LIPPUS_A | LIPPUS_B | LIPPUS_X | LIPPUS_Y | LIPPUS_CLICK | LIPPUS_START |
                            LIPPUS_SELECT)) != 0;
}

static const char *crawl_at(int i) {
    if (g_lang && g_story_en_n > 0) {
        return i < g_story_en_n ? g_story_en[i] : 0;
    }
    if (!g_lang && g_story_it_n > 0) {
        return i < g_story_it_n ? g_story_it[i] : 0;
    }
    return g_lang ? CRAWL_EN[i] : CRAWL_IT[i];
}

static void draw_crawl(void) {
    int i;
    int last = 0;
    const char *line;
    g_sox = 0;
    g_soy = 0;
    gfx_clear(C(COL_VOID_BLACK));
    draw_stars();
    for (i = 0; (line = crawl_at(i)) != 0; i++) {
        int y = 248 - g_crawl + i * 12;
        int col = COL_BATTERY_GOLD;
        last = i;
        if (i < 2) {
            col = COL_ION_CYAN;
        } else if (i == 3 || i == 5 || i == 6) {
            col = COL_SPARK_YELLOW;
        }
        if (y > -10 && y < 230 && line[0]) {
            text(-1, y, line, col, 1);
        }
    }
    if (248 - g_crawl + last * 12 < -16) {
        g_wait = -1;
    }
}

static void tick_crawl(const lippus_pad_t *pad) {
    if (crawl_skip(pad)) {
        begin_run();
        return;
    }
    if (g_wait > 0) {
        g_wait--;
    } else if (g_wait < 0) {
        begin_run();
        return;
    } else {
        g_crawl++;
    }
    draw_crawl();
}

static void draw_lang(void) {
    title_bg();
    panel(48, 56, 224, 128);
    text(-1, 68, tr("LINGUA", "LANGUAGE"), COL_ION_CYAN, 1);
    text(78, 96, g_menu == 0 ? ">" : " ", COL_SPARK_YELLOW, 1);
    text(96, 96, "ITALIANO", g_menu == 0 ? COL_CHROME_WHITE : COL_TITANIUM_LIGHT, 1);
    text(78, 116, g_menu == 1 ? ">" : " ", COL_SPARK_YELLOW, 1);
    text(96, 116, "ENGLISH", g_menu == 1 ? COL_CHROME_WHITE : COL_TITANIUM_LIGHT, 1);
    text(-1, 152, tr("A SCEGLI   B INDIETRO", "A CHOOSE   B BACK"), COL_TITANIUM_LIGHT, 1);
}

static void draw_paks(void) {
    int first = 0;
    int i;
    int row = 0;
    char num[8];
    title_bg();
    text(-1, 16, tr("SCEGLI MAPPA", "CHOOSE MAP"), COL_ION_CYAN, 1);
    if (g_menu > 3) {
        first = g_menu - 3;
    }
    if (g_pak_n > 8 && first > g_pak_n - 8) {
        first = g_pak_n - 8;
    }
    if (first < 0) {
        first = 0;
    }
    for (i = first; i < g_pak_n && row < 8; i++) {
        int y = 40 + row * 18;
        int on = i == g_menu;
        num[0] = (char)('0' + g_pak_xx[i] / 10);
        num[1] = (char)('0' + g_pak_xx[i] % 10);
        num[2] = 0;
        text(28, y, on ? ">" : " ", COL_SPARK_YELLOW, 1);
        text(46, y, num, on ? COL_BATTERY_GOLD : COL_TITANIUM_LIGHT, 1);
        text(72, y, g_pak_title[i], on ? COL_CHROME_WHITE : COL_TITANIUM_LIGHT, 1);
        row++;
    }
    text(-1, 206, tr("A GIOCA", "A PLAY"), COL_TITANIUM_LIGHT, 1);
}

static void tick_paks(const lippus_pad_t *pad) {
    if (g_pak_n < 1) {
        g_state = ST_TITLE;
        return;
    }
    if (pad_pressed(pad, LIPPUS_UP)) {
        g_menu = (g_menu + g_pak_n - 1) % g_pak_n;
    }
    if (pad_pressed(pad, LIPPUS_DOWN)) {
        g_menu = (g_menu + 1) % g_pak_n;
    }
    if (pad_pressed(pad, LIPPUS_A) || pad_pressed(pad, LIPPUS_START)) {
        use_pak(g_menu);
        campaign_init();
        g_state = ST_TITLE;
        return;
    }
    draw_paks();
}

static void tick_lang(const lippus_pad_t *pad) {
    if (pad_pressed(pad, LIPPUS_UP) || pad_pressed(pad, LIPPUS_DOWN)) {
        g_menu = g_menu ? 0 : 1;
    }
    if (pad_pressed(pad, LIPPUS_A) || pad_pressed(pad, LIPPUS_START)) {
        g_lang = g_menu ? 1 : 0;
        flush_disk();
        g_state = ST_TITLE;
        return;
    }
    if (pad_pressed(pad, LIPPUS_B)) {
        g_state = ST_TITLE;
        return;
    }
    draw_lang();
}

static void tick_title(const lippus_pad_t *pad) {
    if ((g_frame % 180) == 0) {
        g_page = (g_page + 1) % TITLE_PAGES;
    }
    if (pad_pressed(pad, LIPPUS_LEFT)) {
        g_page = (g_page + TITLE_PAGES - 1) % TITLE_PAGES;
    }
    if (pad_pressed(pad, LIPPUS_RIGHT)) {
        g_page = (g_page + 1) % TITLE_PAGES;
    }
    if (pad_pressed(pad, LIPPUS_Y)) {
        bgm_nudge(1);
    }
    if (pad_pressed(pad, LIPPUS_B)) {
        bgm_nudge(-1);
    }
    if (pad_pressed(pad, LIPPUS_CLICK)) {
        g_menu = g_lang ? 1 : 0;
        g_state = ST_LANG;
        return;
    }
    if (pad_pressed(pad, LIPPUS_START) || pad_pressed(pad, LIPPUS_A)) {
        open_crawl();
        return;
    }
    if (pad_pressed(pad, LIPPUS_SELECT)) {
        g_state = ST_UP;
        g_menu = 0;
        return;
    }
    if (pad_pressed(pad, LIPPUS_X) && any_save()) {
        open_slots(1, ST_TITLE);
        draw_slots();
        return;
    }
    draw_title();
    draw_banner();
}

static void tick_up(const lippus_pad_t *pad) {
    if (pad_pressed(pad, LIPPUS_UP)) {
        g_menu = (g_menu + 2) % 3;
    }
    if (pad_pressed(pad, LIPPUS_DOWN)) {
        g_menu = (g_menu + 1) % 3;
    }
    if (pad_pressed(pad, LIPPUS_A)) {
        buy_upgrade();
    }
    if (pad_pressed(pad, LIPPUS_B) || pad_pressed(pad, LIPPUS_START)) {
        g_state = ST_TITLE;
    }
    draw_upgrade();
}

static void tick_play(const lippus_pad_t *pad) {
    int sim = 1;
    g_edge |= pad->pressed;
    if (pad_pressed(pad, LIPPUS_SELECT)) {
        g_sel_track = 1;
        g_sel_hold = 0;
    }
    if (g_sel_track && pad_held(pad, LIPPUS_SELECT)) {
        g_sel_hold += FRAME;
    }
    if (g_sel_track && g_sel_hold >= 300) {
        g_state = ST_INV;
        g_sel_track = 0;
    } else if (g_sel_track && pad_released(pad, LIPPUS_SELECT)) {
        if (g_sel_hold < 300) {
            cycle_weapon();
        }
        g_sel_track = 0;
    }
    if (g_edge & LIPPUS_START) {
        g_edge = (uint16_t)(g_edge & (uint16_t)~LIPPUS_START);
        g_state = ST_PAUSE;
        g_menu = 0;
    }
    if (g_slow > 0) {
        sim = (g_frame % 3) == 0;
        g_slow--;
        if (g_slow == 0) {
            sfx(SFX_SLOW_OUT);
        }
    }
    if (g_state == ST_PLAY && sim) {
        sim_world(pad);
        g_edge = 0;
    }
    if (g_state == ST_INV) {
        return;
    }
    draw_world();
    draw_hud();
    draw_banner();
}

static void tick_pause(const lippus_pad_t *pad) {
    if (pad_pressed(pad, LIPPUS_UP)) {
        g_menu = (g_menu + 3) & 3;
    }
    if (pad_pressed(pad, LIPPUS_DOWN)) {
        g_menu = (g_menu + 1) & 3;
    }
    if (pad_pressed(pad, LIPPUS_B) || (pad_pressed(pad, LIPPUS_START) && g_menu == 0)) {
        g_state = ST_PLAY;
    }
    if (pad_pressed(pad, LIPPUS_A) || (pad_pressed(pad, LIPPUS_START) && g_menu != 0)) {
        if (g_menu == 0) {
            g_state = ST_PLAY;
        } else if (g_menu == 1) {
            open_slots(0, ST_PAUSE);
        } else if (g_menu == 2) {
            open_slots(1, ST_PAUSE);
        } else {
            g_state = ST_TITLE;
        }
    }
    if (g_state == ST_PAUSE) {
        draw_pause();
        draw_banner();
    } else if (g_state == ST_SLOT) {
        draw_slots();
        draw_banner();
    }
}

static void leave_slots(void) {
    g_state = g_slot_back;
    g_confirm = 0;
    if (g_state == ST_PAUSE) {
        g_menu = g_slot_mode ? 2 : 1;
        draw_pause();
        draw_banner();
    } else {
        draw_title();
    }
}

static void tick_slot(const lippus_pad_t *pad) {
    if (g_confirm) {
        if (pad_pressed(pad, LIPPUS_A) || pad_pressed(pad, LIPPUS_START)) {
            if (capture_save(g_menu)) {
                banner(tr("SALVATO", "SAVED"), 40);
                sfx(SFX_PICK);
            } else {
                banner(tr("ERRORE", "FAILED"), 40);
                sfx(SFX_LOCK);
            }
            g_confirm = 0;
        } else if (pad_pressed(pad, LIPPUS_B)) {
            g_confirm = 0;
        }
        draw_slots();
        draw_banner();
        return;
    }
    if (pad_pressed(pad, LIPPUS_UP)) {
        g_menu = (g_menu + SAVE_SLOTS - 1) % SAVE_SLOTS;
    }
    if (pad_pressed(pad, LIPPUS_DOWN)) {
        g_menu = (g_menu + 1) % SAVE_SLOTS;
    }
    if (pad_pressed(pad, LIPPUS_B)) {
        leave_slots();
        return;
    }
    if (pad_pressed(pad, LIPPUS_A) || pad_pressed(pad, LIPPUS_START)) {
        if (g_slot_mode) {
            if (!g_slot_ok[g_menu]) {
                sfx(SFX_LOCK);
            } else {
                apply_save(g_menu);
                if (g_state == ST_PLAY) {
                    draw_world();
                    draw_hud();
                    draw_banner();
                    return;
                }
            }
        } else if (g_slot_ok[g_menu]) {
            g_confirm = 1;
        } else if (capture_save(g_menu)) {
            banner(tr("SALVATO", "SAVED"), 40);
            sfx(SFX_PICK);
        } else {
            banner(tr("ERRORE", "FAILED"), 40);
            sfx(SFX_LOCK);
        }
    }
    draw_slots();
    draw_banner();
}

static void tick_inv(const lippus_pad_t *pad) {
    if (pad_pressed(pad, LIPPUS_B) || pad_pressed(pad, LIPPUS_SELECT) || pad_pressed(pad, LIPPUS_START)) {
        g_state = ST_PLAY;
    }
    draw_inv();
    draw_banner();
}

static void tick_dead(const lippus_pad_t *pad) {
    if (g_wait > 0) {
        g_wait--;
    } else if (pad_pressed(pad, LIPPUS_A)) {
        begin_run();
        return;
    } else if (pad_pressed(pad, LIPPUS_B)) {
        g_state = ST_TITLE;
        return;
    }
    draw_end(tr("SISTEMA KO", "SYSTEM FAILURE"), tr("DATI CONSERVATI", "DATA KEPT"),
             tr("A RIPROVA   B TITOLO", "A RETRY   B TITLE"));
}

static void tick_deck(const lippus_pad_t *pad) {
    if (g_wait > 0) {
        g_wait--;
    } else if (pad_pressed(pad, LIPPUS_A)) {
        next_deck();
        return;
    }
    draw_end(zone_name(g_deck), tr("ZONA LIBERA", "ZONE CLEAR"), tr("A PROSSIMA ZONA", "A NEXT ZONE"));
}

static void tick_win(const lippus_pad_t *pad) {
    if (g_wait > 0) {
        g_wait--;
    } else if (pad_pressed(pad, LIPPUS_A) || pad_pressed(pad, LIPPUS_START)) {
        g_state = ST_TITLE;
        return;
    }
    draw_end(tr("EGEMONIA CADUTA", "HEGEMONY FALLS"), tr("LA NAVE E' TUA", "THE SHIP IS YOURS"),
             tr("A TITOLO", "A TITLE"));
}

void lippus_main(void) {
    scan_paks();
    load_disk();
    bake_tiles();
    g_face = 2;
    bgm_set_theme(BGM_INFILTRATION);
    if (g_pak_n > 1) {
        g_menu = 0;
        g_state = ST_PAK;
    } else {
        if (g_pak_n == 1) {
            use_pak(0);
        }
        campaign_init();
        g_state = ST_TITLE;
    }
    for (;;) {
        lippus_pad_t pad = pad_poll();
        sfx_tick(FRAME);
        bgm_tick(FRAME);
        if (g_state == ST_TITLE) {
            tick_title(&pad);
        } else if (g_state == ST_UP) {
            tick_up(&pad);
        } else if (g_state == ST_PLAY) {
            tick_play(&pad);
        } else if (g_state == ST_PAUSE) {
            tick_pause(&pad);
        } else if (g_state == ST_INV) {
            tick_inv(&pad);
        } else if (g_state == ST_DEAD) {
            tick_dead(&pad);
        } else if (g_state == ST_DECK) {
            tick_deck(&pad);
        } else if (g_state == ST_SLOT) {
            tick_slot(&pad);
        } else if (g_state == ST_CRAWL) {
            tick_crawl(&pad);
        } else if (g_state == ST_LANG) {
            tick_lang(&pad);
        } else if (g_state == ST_PAK) {
            tick_paks(&pad);
        } else {
            tick_win(&pad);
        }
        gfx_present();
        sys_frame(FRAME);
        g_frame++;
    }
}
