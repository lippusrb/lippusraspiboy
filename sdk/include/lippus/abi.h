#pragma once

#include <stdint.h>

#include "layout.h"

/* ABI fra il gioco e il firmware. Si aggiungono campi solo in coda.
   Se il layout cambia, va incrementato LIPPUS_API_VERSION. */

#define LIPPUS_UP (1u << 0)
#define LIPPUS_DOWN (1u << 1)
#define LIPPUS_LEFT (1u << 2)
#define LIPPUS_RIGHT (1u << 3)
#define LIPPUS_CLICK (1u << 4)
#define LIPPUS_A (1u << 5)
#define LIPPUS_B (1u << 6)
#define LIPPUS_X (1u << 7)
#define LIPPUS_Y (1u << 8)
#define LIPPUS_START (1u << 9)
#define LIPPUS_SELECT (1u << 10)

typedef struct lippus_pad {
    uint16_t held;
    uint16_t pressed;
    uint16_t released;
} lippus_pad_t;

/* Una nota di snd_tune. hz == 0 e' una pausa. */
typedef struct lippus_note {
    uint16_t hz;
    uint16_t ms;
} lippus_note_t;

typedef struct lippus_api {
    uint32_t version;
    uint16_t width;
    uint16_t height;
    void (*clear)(uint16_t color);
    void (*pixel)(int x, int y, uint16_t color);
    void (*fill_rect)(int x, int y, int w, int h, uint16_t color);
    void (*rect)(int x, int y, int w, int h, uint16_t color);
    void (*line)(int x0, int y0, int x1, int y1, uint16_t color);
    void (*circle)(int cx, int cy, int r, uint16_t color);
    void (*fill_circle)(int cx, int cy, int r, uint16_t color);
    void (*blit)(int x, int y, int w, int h, const uint16_t *pixels, int use_key,
                 uint16_t key);
    void (*text)(int x, int y, const char *s, uint16_t color, int scale);
    int (*text_width)(const char *s, int scale);
    void (*clip)(int x, int y, int w, int h);
    void (*present)(void);
    void (*pad)(lippus_pad_t *out);
    uint32_t (*ticks)(void);
    void (*sleep_ms)(uint32_t ms);
    void (*tone)(uint16_t hz);
    void (*exit_to_menu)(void);
    void (*sound)(uint8_t voice, uint8_t wave, uint16_t hz, uint8_t volume, uint16_t ms);
    void (*tune)(uint8_t voice, uint8_t wave, uint8_t volume, const lippus_note_t *notes,
                 uint16_t count);
    /* File /record/<nome> sulla SD. nome: 1-8 caratteri, lettere cifre e '_'.
       read: byte copiati, 0 se manca, -1 se errore. write: 0 ok, -1 errore.
       Al massimo LIPPUS_RECORD_MAX byte. La cartella si crea da sola. */
    int (*record_read)(const char *name, void *dst, uint32_t cap);
    int (*record_write)(const char *name, const void *src, uint32_t len);
    /* Campione 8 bit con segno, un colpo solo. count == 0 lo interrompe.
       Si somma alle quattro voci. Un nuovo play taglia quello in corso. */
    void (*play)(const int8_t *pcm, uint16_t count, uint8_t volume);
    /* File in /GAMES/<cartella>/<nome> sulla SD. cartella: 1-8 caratteri,
       lettere cifre e '_'. nome: 8.3, per esempio "limap00.txt".
       Legge da offset, al massimo cap byte. Byte copiati, 0 se manca
       o se offset e' oltre la fine, -1 se errore. Non scrive. */
    int (*file_read)(const char *folder, const char *name, void *dst, uint32_t cap,
                     uint32_t offset);
} lippus_api_t;

#define LIPPUS_RECORD_MAX 512u

/* Puntatore riempito dallo startup del gioco. Il firmware non lo definisce. */
extern const lippus_api_t *g_lippus_api;

static inline const lippus_api_t *lippus_api(void) {
    return g_lippus_api;
}
