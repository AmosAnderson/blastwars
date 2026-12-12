#pragma bank 255
#include "blast.h"

/* Adjust cost before changing the coat count. Stash transfers keep the
   combined quantity unchanged. Legacy holdings stay unknown until empty. */
uint8_t cost_known(uint8_t i) BANKED {
    return !(run.unknown_costs & (1u << i));
}
void cost_add(uint8_t i, uint8_t qty, uint16_t price) BANKED {
    if (cost_known(i)) run.cost[i] += (uint32_t)price * qty;
}
uint16_t average_cost(uint8_t i) BANKED {
    uint16_t count = run.held[i] + run.stash[i];
    return count ? (uint16_t)((run.cost[i] + count / 2) / count) : 0;
}
uint32_t cost_of(uint8_t i, uint8_t qty) BANKED {
    uint16_t count = run.held[i] + run.stash[i];
    uint32_t total = run.cost[i], unit;
    if (!qty || !count) return 0;
    if (qty == count) return total;
    /* Multiplying up to 1,199 units at $60,000 by 200 can overflow 32 bits.
       Split off whole dollars, then round the fractional share just once. */
    unit = total / count;
    return unit * qty + ((total - unit * count) * qty + count / 2) / count;
}
void cost_remove(uint8_t i, uint8_t qty) BANKED {
    run.cost[i] -= cost_of(i, qty);
    if (qty == run.held[i] + run.stash[i]) run.unknown_costs &= ~(1u << i);
}
