/* storage.c -- see storage.h */
#include "storage.h"
#include "hal.h"

#define REC_MAGIC 0x4247u        /* "BG" */

typedef struct {
    uint16_t magic;
    uint8_t  type;
    uint8_t  version;
    uint32_t seq;
    uint16_t len;
    uint16_t crc;                /* over the payload */
} rec_hdr_t;                     /* 12 bytes */

typedef char check_cfg_size[(sizeof(bg_config_t) + sizeof(rec_hdr_t) <= REC_SIZE) ? 1 : -1];
typedef char check_stats_size[(sizeof(bg_stats_t) + sizeof(rec_hdr_t) <= REC_SIZE) ? 1 : -1];

static uint32_t s_seq;           /* highest sequence number seen         */
static int      s_bank = -1;     /* active bank                          */
static uint32_t s_free;          /* offset of first free slot (or size)  */
static uint32_t s_writes;

uint16_t crc16_ccitt(const void *data, uint32_t len, uint16_t crc)
{
    const uint8_t *p = (const uint8_t *)data;
    while (len--) {
        crc ^= (uint16_t)(*p++ << 8);
        for (int i = 0; i < 8; i++) crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
    }
    return crc;
}

uint32_t storage_write_count(void) { return s_writes; }

static const rec_hdr_t *rec_at(int bank, uint32_t off)
{
    return (const rec_hdr_t *)((const uint8_t *)hal_flash_bank_ptr(bank) + off);
}

static bool rec_valid(const rec_hdr_t *h)
{
    if (h->magic != REC_MAGIC || h->len > REC_SIZE - sizeof(rec_hdr_t)) return false;
    return crc16_ccitt(h + 1, h->len, 0xFFFFu) == h->crc;
}

static bool slot_empty(int bank, uint32_t off)
{
    const uint32_t *w = (const uint32_t *)rec_at(bank, off);
    for (uint32_t i = 0; i < REC_SIZE / 4; i++) if (w[i] != 0xFFFFFFFFu) return false;
    return true;
}

/* newest valid record of a type in a bank, or NULL */
static const rec_hdr_t *newest(int bank, uint8_t type)
{
    const rec_hdr_t *best = 0;
    for (uint32_t off = 0; off + REC_SIZE <= hal_flash_bank_size(); off += REC_SIZE) {
        const rec_hdr_t *h = rec_at(bank, off);
        if (rec_valid(h) && h->type == type && (!best || h->seq > best->seq)) best = h;
    }
    return best;
}

static void scan(void)
{
    uint32_t best_seq[2] = { 0, 0 };
    bool any[2] = { false, false };
    s_seq = 0;
    for (int b = 0; b < 2; b++)
        for (uint32_t off = 0; off + REC_SIZE <= hal_flash_bank_size(); off += REC_SIZE) {
            const rec_hdr_t *h = rec_at(b, off);
            if (!rec_valid(h)) continue;
            any[b] = true;
            if (h->seq > best_seq[b]) best_seq[b] = h->seq;
            if (h->seq > s_seq) s_seq = h->seq;
        }
    s_bank = (any[1] && (!any[0] || best_seq[1] > best_seq[0])) ? 1 : 0;
    /* first free slot AFTER the last used one (a half-written slot is skipped) */
    s_free = 0;
    for (uint32_t off = 0; off + REC_SIZE <= hal_flash_bank_size(); off += REC_SIZE)
        if (!slot_empty(s_bank, off)) s_free = off + REC_SIZE;
}

static bool write_rec(int bank, uint32_t off, uint8_t type, const void *data, uint16_t len)
{
    uint8_t buf[REC_SIZE];
    for (uint32_t i = 0; i < REC_SIZE; i++) buf[i] = 0xFF;
    rec_hdr_t h = { REC_MAGIC, type, 1, ++s_seq, len, crc16_ccitt(data, len, 0xFFFFu) };
    const uint8_t *hp = (const uint8_t *)&h, *dp = (const uint8_t *)data;
    for (uint32_t i = 0; i < sizeof h; i++) buf[i] = hp[i];
    for (uint32_t i = 0; i < len; i++) buf[sizeof h + i] = dp[i];
    uint32_t n = (sizeof h + len + 3u) & ~3u;
    s_writes++;
    return hal_flash_write(bank, off, buf, n);
}

static bool save(uint8_t type, const void *data, uint16_t len)
{
    if (s_bank < 0) scan();
    if (s_free + REC_SIZE <= hal_flash_bank_size()) {
        bool ok = write_rec(s_bank, s_free, type, data, len);
        s_free += REC_SIZE;
        return ok;
    }
    /* bank full: compact into the other bank */
    int old = s_bank, nb = 1 - s_bank;
    uint8_t keep[REC_SIZE];
    uint16_t keep_len = 0;
    uint8_t keep_type = (type == REC_CONFIG) ? REC_STATS : REC_CONFIG;
    const rec_hdr_t *k = newest(old, keep_type);
    if (k) {
        keep_len = k->len;
        const uint8_t *src = (const uint8_t *)(k + 1);
        for (uint32_t i = 0; i < keep_len; i++) keep[i] = src[i];
    }
    if (!hal_flash_erase(nb)) return false;
    uint32_t off = 0;
    bool ok = true;
    if (keep_len) { ok &= write_rec(nb, off, keep_type, keep, keep_len); off += REC_SIZE; }
    ok &= write_rec(nb, off, type, data, len);
    off += REC_SIZE;
    if (!ok) return false;               /* old bank still intact */
    ok = hal_flash_erase(old);
    s_bank = nb;
    s_free = off;
    return ok;
}

int storage_load(bg_config_t *cfg, bg_stats_t *stats)
{
    scan();
    int found = 0;
    for (int pass = 0; pass < 2; pass++) {
        uint8_t type = pass ? REC_STATS : REC_CONFIG;
        const rec_hdr_t *best = 0;
        for (int b = 0; b < 2; b++) {
            const rec_hdr_t *h = newest(b, type);
            if (h && (!best || h->seq > best->seq)) best = h;
        }
        if (!best) continue;
        void *dst = pass ? (void *)stats : (void *)cfg;
        uint32_t want = pass ? sizeof *stats : sizeof *cfg;
        if (!dst || best->len != want) continue;  /* different firmware layout: ignore */
        const uint8_t *src = (const uint8_t *)(best + 1);
        if (!pass && ((const bg_config_t *)(const void *)src)->magic != CFG_MAGIC) continue;
        for (uint32_t i = 0; i < want; i++) ((uint8_t *)dst)[i] = src[i];
        found |= pass ? 2 : 1;
    }
    return found;
}

bool storage_save_config(const bg_config_t *cfg) { return save(REC_CONFIG, cfg, sizeof *cfg); }
bool storage_save_stats(const bg_stats_t *stats) { return save(REC_STATS, stats, sizeof *stats); }

bool storage_erase_all(void)
{
    bool ok = hal_flash_erase(0) && hal_flash_erase(1);
    s_bank = 0; s_free = 0; s_seq = 0;
    return ok;
}
