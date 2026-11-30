/*
 * sw_config.c — Caricamento configurazione da NVS
 *
 * Namespace NVS: "sw_cfg"
 * Chiavi (max 15 car):
 *   num_ch       u8    numero canali (1-4)
 *   ch0_type     u8    tipo CH0
 *   ch1_type     u8    tipo CH1
 *   ch2_type     u8    tipo CH2
 *   ch3_type     u8    tipo CH3
 *   ch0_in       u8    ingresso CH0 (relay/dimmer)
 *   ch1_in       u8    ingresso CH1
 *   ch2_in       u8    ingresso CH2
 *   ch3_in       u8    ingresso CH3
 *   ch0_in_up    u8    ingresso SU  tapparella A
 *   ch0_in_dn    u8    ingresso GIÙ tapparella A
 *   ch2_in_up    u8    ingresso SU  tapparella B
 *   ch2_in_dn    u8    ingresso GIÙ tapparella B
 *   rel_dbnce    u16   debounce relay (ms)
 *   rel_imp_ms   u16   durata impulso (ms)
 *   sh_ilock     u16   interlock tapparella (ms)
 *   sh_end_ext   u16   extra finecorsa (ms)
 *   sh_dbnce     u16   debounce tapparella (ms)
 *   sh_a_up_ms   u32   salita tapparella A (ms)
 *   sh_a_dn_ms   u32   discesa tapparella A (ms)
 *   sh_b_up_ms   u32   salita tapparella B (ms)
 *   sh_b_dn_ms   u32   discesa tapparella B (ms)
 *   dim_freq     u32   frequenza PWM (Hz)
 *   dim_res      u8    risoluzione PWM (bit)
 *   dim_fade     u16   fade on/off (ms)
 *   dim_lp_ms    u16   long press (ms)
 *   dim_dbnce    u16   debounce dimmer (ms)
 *   dim_step     u8    step dimming
 *   dim_step_ms  u16   intervallo step (ms)
 *   dim_def_lvl  u8    livello predefinito
 *   dim_btn_lvl  u8    BUTTON_ACTIVE_LEVEL
 */

#include "sw_config.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG    = "SW_CFG";
#define NVS_NS             "sw_cfg"

/* ── Istanza globale ──────────────────────────────────────────────────── */
sw_cfg_t g_sw_cfg;

/* ── Macro helper per lettura NVS con fallback al default ─────────────── */
#define NVS_GET_U8(h, key, field, def) \
    do { uint8_t _v = (def); nvs_get_u8(h, key, &_v); (field) = _v; } while(0)

#define NVS_GET_U16(h, key, field, def) \
    do { uint16_t _v = (def); nvs_get_u16(h, key, &_v); (field) = _v; } while(0)

#define NVS_GET_U32(h, key, field, def) \
    do { uint32_t _v = (def); nvs_get_u32(h, key, &_v); (field) = _v; } while(0)

/* ── sw_cfg_present ───────────────────────────────────────────────────── */
bool sw_cfg_present(void)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) return false;   /* namespace assente */
    uint8_t v;
    bool ok = (nvs_get_u8(h, "num_ch", &v) == ESP_OK);
    nvs_close(h);
    return ok;
}

/* ── sw_cfg_load ──────────────────────────────────────────────────────── */
void sw_cfg_load(void)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READONLY, &h);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "NVS namespace '%s' non trovato (0x%x) — uso default di fabbrica", NVS_NS, err);
        h = 0;
    }

    /* ── Canali ── */
    NVS_GET_U8(h, "num_ch",   g_sw_cfg.num_channels, 1);

    NVS_GET_U8(h, "ch0_type", g_sw_cfg.ch_type[0],   CH_RELAY_STABLE);
    NVS_GET_U8(h, "ch1_type", g_sw_cfg.ch_type[1],   CH_NONE);
    NVS_GET_U8(h, "ch2_type", g_sw_cfg.ch_type[2],   CH_NONE);
    NVS_GET_U8(h, "ch3_type", g_sw_cfg.ch_type[3],   CH_NONE);

    NVS_GET_U8(h, "ch0_in",   g_sw_cfg.ch_in_type[0], INPUT_BUTTON);
    NVS_GET_U8(h, "ch1_in",   g_sw_cfg.ch_in_type[1], INPUT_BUTTON);
    NVS_GET_U8(h, "ch2_in",   g_sw_cfg.ch_in_type[2], INPUT_BUTTON);
    NVS_GET_U8(h, "ch3_in",   g_sw_cfg.ch_in_type[3], INPUT_BUTTON);

    NVS_GET_U8(h, "ch0_in_up", g_sw_cfg.ch_in_up[0], INPUT_BUTTON);
    NVS_GET_U8(h, "ch0_in_dn", g_sw_cfg.ch_in_dn[0], INPUT_BUTTON);
    NVS_GET_U8(h, "ch2_in_up", g_sw_cfg.ch_in_up[2], INPUT_BUTTON);
    NVS_GET_U8(h, "ch2_in_dn", g_sw_cfg.ch_in_dn[2], INPUT_BUTTON);

    /* ── Parametri relay ── */
    NVS_GET_U16(h, "rel_dbnce",  g_sw_cfg.relay_debounce_ms, 200);
    NVS_GET_U16(h, "rel_imp_ms", g_sw_cfg.impulse_ms,        300);

    /* ── Parametri tapparella ── */
    NVS_GET_U16(h, "sh_ilock",   g_sw_cfg.sh_interlock_ms, 500);
    NVS_GET_U16(h, "sh_end_ext", g_sw_cfg.sh_endstop_ms,   2000);
    NVS_GET_U16(h, "sh_dbnce",   g_sw_cfg.sh_debounce_ms,  50);
    NVS_GET_U32(h, "sh_a_up_ms", g_sw_cfg.sh_up_ms[0],     53000);
    NVS_GET_U32(h, "sh_a_dn_ms", g_sw_cfg.sh_dn_ms[0],     52000);
    NVS_GET_U32(h, "sh_b_up_ms", g_sw_cfg.sh_up_ms[1],     53000);
    NVS_GET_U32(h, "sh_b_dn_ms", g_sw_cfg.sh_dn_ms[1],     52000);

    /* ── Parametri dimmer ── */
    NVS_GET_U32(h, "dim_freq",    g_sw_cfg.pwm_freq_hz,        1000);
    NVS_GET_U8 (h, "dim_res",     g_sw_cfg.pwm_resolution,       13);
    NVS_GET_U16(h, "dim_fade",    g_sw_cfg.fade_ms,             500);
    NVS_GET_U16(h, "dim_lp_ms",   g_sw_cfg.long_press_ms,       500);
    NVS_GET_U16(h, "dim_dbnce",   g_sw_cfg.dimmer_debounce_ms,   50);
    NVS_GET_U8 (h, "dim_step",    g_sw_cfg.dimming_step,           5);
    NVS_GET_U16(h, "dim_step_ms", g_sw_cfg.dimming_step_ms,      50);
    NVS_GET_U8 (h, "dim_def_lvl", g_sw_cfg.default_level,       128);
    NVS_GET_U8 (h, "dim_btn_lvl", g_sw_cfg.btn_active_level,      0);

    if (h) nvs_close(h);

    /* ── Flag derivati ── */
    g_sw_cfg.has_relay   = false;
    g_sw_cfg.has_shutter = false;
    g_sw_cfg.has_dimmer  = false;
    for (int i = 0; i < 4; i++) {
        if (g_sw_cfg.ch_type[i] == CH_RELAY_STABLE ||
            g_sw_cfg.ch_type[i] == CH_RELAY_IMPULSE)
            g_sw_cfg.has_relay = true;
        if (g_sw_cfg.ch_type[i] == CH_SHUTTER)
            g_sw_cfg.has_shutter = true;
        if (g_sw_cfg.ch_type[i] == CH_DIMMER)
            g_sw_cfg.has_dimmer = true;
    }

    /* ── Log riepilogo ── */
    ESP_LOGI(TAG, "Config caricata: %d canali | relay=%d shutter=%d dimmer=%d",
             g_sw_cfg.num_channels,
             g_sw_cfg.has_relay, g_sw_cfg.has_shutter, g_sw_cfg.has_dimmer);
    for (int i = 0; i < 4; i++) {
        if (g_sw_cfg.ch_type[i] != CH_NONE)
            ESP_LOGI(TAG, "  CH%d: type=%d in=%d", i,
                     g_sw_cfg.ch_type[i], g_sw_cfg.ch_in_type[i]);
    }
}

/* ── Configurazione via BLE ───────────────────────────────────────────────
 * Tabella dei campi del blocco (dopo il byte di versione), nell'ordine del blocco.
 * Limiti ripresi dal vecchio configure.py (tempi tapparella: da 1 s a 10 min). La pagina
 * tools/ble_update.html usa la stessa tabella: tenerle allineate. */
typedef struct {
    const char *key;     /* chiave NVS (namespace "sw_cfg") */
    uint8_t     size;    /* 1, 2 o 4 byte, come il campo di sw_cfg_t */
    uint16_t    off;     /* offsetof in sw_cfg_t */
    uint32_t    min, max;
} cfg_field_t;

#define F(k, fld, sz, mn, mx) { k, sz, (uint16_t)offsetof(sw_cfg_t, fld), mn, mx }

static const cfg_field_t s_fields[] = {
    F("num_ch",      num_channels,       1, 1, 4),
    F("ch0_type",    ch_type[0],         1, 0, 4),
    F("ch1_type",    ch_type[1],         1, 0, 4),
    F("ch2_type",    ch_type[2],         1, 0, 4),
    F("ch3_type",    ch_type[3],         1, 0, 4),
    F("ch0_in",      ch_in_type[0],      1, 0, 1),
    F("ch1_in",      ch_in_type[1],      1, 0, 1),
    F("ch2_in",      ch_in_type[2],      1, 0, 1),
    F("ch3_in",      ch_in_type[3],      1, 0, 1),
    F("ch0_in_up",   ch_in_up[0],        1, 0, 1),
    F("ch0_in_dn",   ch_in_dn[0],        1, 0, 1),
    F("ch2_in_up",   ch_in_up[2],        1, 0, 1),
    F("ch2_in_dn",   ch_in_dn[2],        1, 0, 1),
    F("rel_dbnce",   relay_debounce_ms,  2, 10, 2000),
    F("rel_imp_ms",  impulse_ms,         2, 50, 5000),
    F("sh_ilock",    sh_interlock_ms,    2, 100, 3000),
    F("sh_end_ext",  sh_endstop_ms,      2, 0, 5000),
    F("sh_dbnce",    sh_debounce_ms,     2, 10, 2000),
    F("sh_a_up_ms",  sh_up_ms[0],        4, 1000, 600000),
    F("sh_a_dn_ms",  sh_dn_ms[0],        4, 1000, 600000),
    F("sh_b_up_ms",  sh_up_ms[1],        4, 1000, 600000),
    F("sh_b_dn_ms",  sh_dn_ms[1],        4, 1000, 600000),
    F("dim_freq",    pwm_freq_hz,        4, 100, 40000),
    F("dim_res",     pwm_resolution,     1, 8, 14),
    F("dim_fade",    fade_ms,            2, 0, 5000),
    F("dim_lp_ms",   long_press_ms,      2, 200, 3000),
    F("dim_dbnce",   dimmer_debounce_ms, 2, 10, 500),
    F("dim_step",    dimming_step,       1, 1, 50),
    F("dim_step_ms", dimming_step_ms,    2, 10, 500),
    F("dim_def_lvl", default_level,      1, 1, 254),
    F("dim_btn_lvl", btn_active_level,   1, 0, 1),
};
#define N_FIELDS (sizeof(s_fields) / sizeof(s_fields[0]))

static uint32_t field_get(const sw_cfg_t *c, const cfg_field_t *f)
{
    const uint8_t *p = (const uint8_t *)c + f->off;
    if (f->size == 1) return *p;
    if (f->size == 2) { uint16_t v; memcpy(&v, p, 2); return v; }
    uint32_t v; memcpy(&v, p, 4); return v;
}

static void field_set(sw_cfg_t *c, const cfg_field_t *f, uint32_t v)
{
    uint8_t *p = (uint8_t *)c + f->off;
    if (f->size == 1)      { *p = (uint8_t)v; }
    else if (f->size == 2) { uint16_t w = (uint16_t)v; memcpy(p, &w, 2); }
    else                   { memcpy(p, &v, 4); }
}

size_t sw_cfg_pack(uint8_t *out)
{
    size_t n = 0;
    out[n++] = SW_CFG_BLOB_VER;
    for (size_t i = 0; i < N_FIELDS; i++) {
        uint32_t v = field_get(&g_sw_cfg, &s_fields[i]);
        for (int b = 0; b < s_fields[i].size; b++) out[n++] = (uint8_t)(v >> (8 * b));
    }
    return n;   /* = SW_CFG_BLOB_LEN */
}

int sw_cfg_store(const uint8_t *in, size_t len, uint32_t *detail)
{
    *detail = 0;
    if (len != SW_CFG_BLOB_LEN || in[0] != SW_CFG_BLOB_VER) return SW_CFG_E_LEN;

    /* 1. Lettura e limiti dei singoli campi */
    sw_cfg_t c = g_sw_cfg;
    size_t n = 1;
    for (size_t i = 0; i < N_FIELDS; i++) {
        uint32_t v = 0;
        for (int b = 0; b < s_fields[i].size; b++) v |= (uint32_t)in[n++] << (8 * b);
        if (v < s_fields[i].min || v > s_fields[i].max) { *detail = i + 1; return SW_CFG_E_RANGE; }
        field_set(&c, &s_fields[i], v);
    }

    /* 2. Combinazione dei canali */
    for (int ch = 0; ch < 4; ch++) {
        uint8_t t = c.ch_type[ch];
        if (ch >= c.num_channels && t != CH_NONE)        { *detail = ch + 1; return SW_CFG_E_STRUCT; }
        if (t == CH_DIMMER && ch != 0)                   { *detail = ch + 1; return SW_CFG_E_STRUCT; }
        if (t == CH_SHUTTER &&
            (ch % 2 != 0 || ch + 1 >= c.num_channels || c.ch_type[ch + 1] != CH_NONE))
                                                         { *detail = ch + 1; return SW_CFG_E_STRUCT; }
    }

    /* 3. Scrittura in NVS */
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) return SW_CFG_E_NVS;
    esp_err_t err = ESP_OK;
    for (size_t i = 0; i < N_FIELDS && err == ESP_OK; i++) {
        uint32_t v = field_get(&c, &s_fields[i]);
        if (s_fields[i].size == 1)      err = nvs_set_u8(h, s_fields[i].key, (uint8_t)v);
        else if (s_fields[i].size == 2) err = nvs_set_u16(h, s_fields[i].key, (uint16_t)v);
        else                            err = nvs_set_u32(h, s_fields[i].key, v);
    }
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "scrittura configurazione: %s", esp_err_to_name(err));
        return SW_CFG_E_NVS;
    }
    g_sw_cfg = c;
    ESP_LOGW(TAG, "nuova configurazione salvata via BLE: %d canali, tipi %d/%d/%d/%d (attiva al riavvio)",
             c.num_channels, c.ch_type[0], c.ch_type[1], c.ch_type[2], c.ch_type[3]);
    return SW_CFG_OK;
}
