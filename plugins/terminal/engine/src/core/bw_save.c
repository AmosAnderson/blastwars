#pragma bank 255
#include "blast.h"
#include <string.h>
#include <stddef.h>

/* GB Studio reserves RAM banks 0..2 for its VM. Use bank 3 for two
   alternating records. The commit marker is always the final byte written. */
typedef struct {
    uint8_t valid, version;
    uint16_t seq, checksum;
    Run data;
} Save;
typedef char SaveFitsSlot[sizeof(Save) <= 0x100u ? 1 : -1];
#define SAVE_VERSION 3
#ifndef BW_SAVE_BASE
#define BW_SAVE_BASE 0xa000u
#endif
static uint16_t sequence;
static uint8_t last_slot;

static uint16_t checksum(const volatile uint8_t *bytes, uint16_t length, uint16_t seq) {
    uint16_t value = 0x4257u ^ seq;
    while (length--) value = (value << 5 | value >> 11) ^ *bytes++;
    return value;
}
static volatile Save *slot(uint8_t n) {
    return (volatile Save *)(BW_SAVE_BASE + (n ? 0x100u : 0));
}
static uint8_t data_length(uint8_t version) {
    if (version == 1) return offsetof(Run, closed);
    if (version == 2) return offsetof(Run, cost);
    return sizeof(Run);
}
static uint8_t valid(const volatile Save *s) {
    return s->valid == 0xbc && s->version >= 1 && s->version <= SAVE_VERSION &&
           s->checksum == checksum((const volatile uint8_t *)&s->data, data_length(s->version), s->seq);
}
void bw_restore(void) BANKED {
    volatile Save *s;
    uint8_t a, b;
    ENABLE_RAM_MBC5; SWITCH_RAM_MBC5(3);
    a = valid(slot(0)); b = valid(slot(1));
    if (a || b) {
        last_slot = b && (!a || (int16_t)(slot(1)->seq - slot(0)->seq) > 0);
        s = slot(last_slot);
        sequence = s->seq;
        memset(&run, 0, sizeof(run));
        memcpy(&run, (const void *)&s->data, data_length(s->version));
        if (s->version < 3) {
            for (uint8_t i = 0; i != GOODS; ++i) {
                if (run.held[i] || run.stash[i]) run.unknown_costs |= 1u << i;
            }
        }
    }
    SWITCH_RAM_MBC5(0);
}
void bw_store(void) BANKED {
    volatile Save *s;
    ENABLE_RAM_MBC5; SWITCH_RAM_MBC5(3);
    last_slot ^= 1;
    s = slot(last_slot); s->valid = 0; s->version = SAVE_VERSION; s->seq = ++sequence;
    memcpy((void *)&s->data, &run, sizeof(Run));
    s->checksum = checksum((const uint8_t *)&run, sizeof(Run), sequence);
    s->valid = 0xbc;
    SWITCH_RAM_MBC5(0);
}
