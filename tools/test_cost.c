#include <assert.h>
#include <string.h>
#include "bw_cost.c"

Run run;
static uint8_t ram[512];
#define BW_SAVE_BASE ram
#include "bw_save.c"

static void check_costs(void) {
    assert(average_cost(0) == 0 && cost_of(0, 0) == 0);
    cost_add(0, 2, 100); run.held[0] += 2;
    cost_add(0, 1, 201); ++run.held[0];
    cost_add(0, 1, 0); ++run.held[0];
    assert(average_cost(0) == 100 && cost_of(0, 2) == 201);
    ++run.stash[0]; --run.held[0];
    cost_remove(0, 2); run.held[0] -= 2;
    assert(run.cost[0] == 200 && average_cost(0) == 100);
    --run.stash[0]; ++run.held[0];
    cost_remove(0, 2); run.held[0] -= 2;
    assert(!run.cost[0] && cost_known(0));

    /* Compare against a wide reference at maximum carry and stash capacity. */
    run.stash[5] = 999;
    run.cost[5] = 999UL * 60000;
    cost_add(5, 200, 59999); run.held[5] = 200;
    for (uint16_t qty = 1; qty <= 200; ++qty) {
        assert(cost_of(5, qty) == (71939800ULL * qty + 599) / 1199);
    }
}

static void check_migration(uint8_t version) {
    /* Frozen little-endian run at sequence 17. The v1 save ends just before
       the closed-market flag and the v2 save also contains a full stash. */
    static const uint8_t legacy[65] = {
        [0] = 0x34, [1] = 0x12, [12] = 99, [34] = 2, [40] = 100, [41] = 12,
        [42] = 3, [43] = 90, [44] = 1, [45] = 1, [47] = 3, [49] = 1,
        [50] = 2, [52] = 8, [61] = 0xe7, [62] = 3
    };
    memset(ram, 0xff, sizeof(ram));
    ram[0] = 0xbc; ram[1] = version; ram[2] = 17; ram[3] = 0;
    ram[4] = version == 1 ? 0x6e : 0xaf;
    ram[5] = version == 1 ? 0x23 : 0x4a;
    memcpy(ram + 6, legacy, version == 1 ? 52 : 65);
    memset(&run, 0xff, sizeof(run));
    bw_restore();
    assert(run.cash == 0x1234 && run.best == 99 && run.best_set);
    assert(run.day == 12 && run.pending && run.found_count == 2);
    assert(run.held[0] == 2 && !cost_known(0) && cost_known(1));
    assert(run.closed == (version == 1 ? 0 : 8));
    assert(run.stash[4] == (version == 1 ? 0 : 999));
    assert(cost_known(4) == (version == 1));

    cost_add(0, 1, 500); ++run.held[0];
    cost_remove(0, 2); run.held[0] -= 2;
    cost_add(1, 3, 25); run.held[1] = 3;
    bw_store();
    assert(ram[257] == 3);
    memset(&run, 0, sizeof(run));
    bw_restore();
    assert(run.held[0] == 1 && !cost_known(0) && !run.cost[0]);
    assert(average_cost(1) == 25 && run.best == 99);
    cost_remove(0, 1); --run.held[0];
    cost_add(0, 2, 300); run.held[0] += 2;
    assert(cost_known(0) && average_cost(0) == 300);

    /* Corrupt the newest cost data. The older version must still restore. */
    ram[256 + 6 + 65] ^= 1;
    bw_restore();
    assert(run.held[0] == 2 && !cost_known(0) && !run.held[1]);
}

int main(void) {
    check_costs();
    check_migration(1);
    check_migration(2);
    return 0;
}
