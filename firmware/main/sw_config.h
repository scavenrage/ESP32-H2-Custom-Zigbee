/*
 * sw_config.h — Configurazione runtime del dispositivo (letta da NVS)
 *
 * I parametri sono memorizzati nella partizione NVS sotto il namespace "sw_cfg".
 * Si scrivono via BLE (tools/ble_update.html, sezione Configuration): un modulo senza
 * configurazione entra da solo in modalità BLE al primo avvio (vedi app_main).
 * Gli aggiornamenti del firmware toccano solo la partizione app; la NVS resta intatta.
 *
 * Uso:
 *   #include "sw_config.h"
 *   sw_cfg_load();          // chiamare prima di qualsiasi init hardware
 *   if (g_sw_cfg.has_relay) relay_init(...);
 */

#pragma once

#include "config.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* ── Struttura configurazione ─────────────────────────────────────────── */

typedef struct {

    /* ── Canali ── */
    uint8_t  num_channels;       /* numero canali attivi (1-4)          */
    uint8_t  ch_type[4];         /* CH_NONE / CH_RELAY_* / CH_SHUTTER / CH_DIMMER */
    uint8_t  ch_in_type[4];      /* INPUT_BUTTON / INPUT_SWITCH  (relay, dimmer)  */
    uint8_t  ch_in_up[4];        /* tipo ingresso SU  tapparella (per ch 0 e 2)   */
    uint8_t  ch_in_dn[4];        /* tipo ingresso GIÙ tapparella (per ch 0 e 2)   */

    /* ── Flag derivati (calcolati da ch_type[]) ── */
    bool     has_relay;
    bool     has_shutter;
    bool     has_dimmer;

    /* ── Parametri relay ── */
    uint16_t relay_debounce_ms;  /* debounce ingresso (ms)              */
    uint16_t impulse_ms;         /* durata impulso uscita (ms)          */

    /* ── Parametri tapparella ── */
    uint16_t sh_interlock_ms;    /* pausa inversione motore (ms)        */
    uint16_t sh_endstop_ms;      /* margine extra finecorsa (ms)        */
    uint16_t sh_debounce_ms;     /* debounce ingressi tapparella (ms)   */
    uint32_t sh_up_ms[2];        /* tempo salita  [0]=A [1]=B (ms)      */
    uint32_t sh_dn_ms[2];        /* tempo discesa [0]=A [1]=B (ms)      */

    /* ── Parametri dimmer ── */
    uint32_t pwm_freq_hz;        /* frequenza PWM (Hz)                  */
    uint8_t  pwm_resolution;     /* risoluzione bit (es. 13 = 0..8191)  */
    uint16_t fade_ms;            /* durata fade on/off (ms)             */
    uint16_t long_press_ms;      /* soglia pressione lunga (ms)         */
    uint16_t dimmer_debounce_ms; /* debounce pulsante dimmer (ms)       */
    uint8_t  dimming_step;       /* step per pressione lunga (0-255)    */
    uint16_t dimming_step_ms;    /* intervallo tra step (ms)            */
    uint8_t  default_level;      /* livello predefinito all'accensione  */
    uint8_t  btn_active_level;   /* 0=attivo-basso, 1=attivo-alto       */

} sw_cfg_t;

/* ── Istanza globale ──────────────────────────────────────────────────── */
extern sw_cfg_t g_sw_cfg;

/* ── API ──────────────────────────────────────────────────────────────── */

/**
 * Carica la configurazione dalla NVS (namespace "sw_cfg").
 * Valori mancanti vengono sostituiti con i default di fabbrica.
 * Calcola anche i flag has_relay / has_shutter / has_dimmer.
 * Deve essere chiamata PRIMA di qualsiasi init hardware.
 */
void sw_cfg_load(void);

/** true se in NVS c'è una configurazione salvata (namespace "sw_cfg" con la chiave num_ch). */
bool sw_cfg_present(void);

/* ── Configurazione via BLE (tools/ble_update.html, caratteristica CONFIG) ──
 * Blocco binario little endian: [versione=SW_CFG_BLOB_VER] + i campi della tabella in sw_config.c,
 * nello stesso ordine, ciascuno da 1/2/4 byte (stesso tipo del campo di sw_cfg_t). */
#define SW_CFG_BLOB_VER   1
#define SW_CFG_BLOB_LEN   56

/* Esito di sw_cfg_store() (dettaglio: indice del campo o del canale, da 1) */
#define SW_CFG_OK         0
#define SW_CFG_E_LEN      1   /* lunghezza o versione del blocco non valida */
#define SW_CFG_E_RANGE    2   /* campo fuori dai limiti (dettaglio = indice del campo) */
#define SW_CFG_E_STRUCT   3   /* combinazione di canali non valida (dettaglio = canale) */
#define SW_CFG_E_NVS      4   /* scrittura in NVS fallita */

/** Scrive in out (SW_CFG_BLOB_LEN byte) la configurazione di g_sw_cfg. Ritorna la lunghezza. */
size_t sw_cfg_pack(uint8_t *out);

/**
 * Controlla un blocco ricevuto (limiti dei campi, tapparella su CH1/CH3 con il canale
 * successivo libero, dimmer solo su CH1, canali oltre num_ch liberi) e, se valido, lo scrive
 * nel namespace NVS "sw_cfg". Non tocca le credenziali Zigbee. Effetto al prossimo avvio.
 * Ritorna SW_CFG_OK o un codice SW_CFG_E_*; *detail = indice del campo/canale (da 1) o 0.
 */
int sw_cfg_store(const uint8_t *in, size_t len, uint32_t *detail);
