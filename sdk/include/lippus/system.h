#pragma once

#include <stddef.h>
#include <stdint.h>

#include "abi.h"

/* Millisecondi dal boot. Il contatore torna a zero circa ogni 49 giorni. */
static inline uint32_t sys_ticks(void) { return lippus_api()->ticks(); }

static inline void sys_sleep(uint32_t ms) { lippus_api()->sleep_ms(ms); }

/* Torna al menu. Equivale a tenere START e SELECT per circa 700 ms,
   controllo che il firmware fa dentro gfx_present, pad_read e sys_sleep. */
static inline void sys_exit(void) { lippus_api()->exit_to_menu(); }

/* Allocatore a bump nella RAM del gioco. Non si libera un singolo blocco:
   sys_alloc_reset() rimette tutto a disposizione. La memoria non e' azzerata.
   Vive nello stub del gioco, non nel firmware. */
void *sys_alloc(size_t bytes);
void sys_alloc_reset(void);

/* Chiamala a fine frame. Dorme quel che serve per restare su frame_ms. */
void sys_frame(uint32_t frame_ms);

/* Classifiche sulla SD, uguali per ogni gioco.
   Il firmware tiene i file in /record/ nella root della scheda, un file
   per gioco. Il nome e' quello passato qui (fino a 8 caratteri: lettere,
   cifre, '_'), salvato in maiuscolo, per esempio "MAZEMOUS".
   Copiare la cartella record su un'altra SD porta dietro le classifiche.
   Il contenuto del file lo sceglie il gioco. Lettura: byte copiati in dst,
   0 se il file non c'e' ancora, -1 se la scheda fallisce. Scrittura: 0 se
   va a buon fine, -1 altrimenti. Non si scrivono piu' di LIPPUS_RECORD_MAX
   byte. Sul Mac, ./play usa la cartella record/ nella directory corrente. */
static inline int sys_record_read(const char *name, void *dst, int cap) {
    if (!lippus_api()->record_read || cap < 0) {
        return -1;
    }
    return lippus_api()->record_read(name, dst, (uint32_t)cap);
}

static inline int sys_record_write(const char *name, const void *src, int len) {
    if (!lippus_api()->record_write || len < 0 || (uint32_t)len > LIPPUS_RECORD_MAX) {
        return -1;
    }
    return lippus_api()->record_write(name, src, (uint32_t)len);
}

/* File in /GAMES/<cartella>/<nome> sulla SD, sola lettura.
   cartella e' 1-8 caratteri (lettere, cifre, '_'), nome e' 8.3
   come "limap00.txt". Parte da offset. Ritorna i byte copiati,
   0 se il file non c'e' o offset e' oltre la fine, -1 se errore.
   Sul Pico serve il firmware con questa chiamata. Sull'emulatore
   ./play legge $LIPPUS_SD/GAMES/<cartella>/<nome>. */
static inline int sys_file_read(const char *folder, const char *name, void *dst, int cap,
                                unsigned offset) {
    if (!lippus_api()->file_read || cap < 0) {
        return -1;
    }
    return lippus_api()->file_read(folder, name, dst, (uint32_t)cap, (uint32_t)offset);
}
