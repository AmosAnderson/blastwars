/* Compile with tools/run_tests.py. Drive the cartridge's own input handlers. */
#include <assert.h>
#include "bw_game.c"
#include "bw_cost.c"

void bw_display_init(void) {}
void bw_restore(void) {}
void bw_store(void) {}
void bw_sound(uint8_t sound) { (void)sound; }
void bw_audio_tick(void) {}
void bw_render(void) {}

static void test_trades_and_stash(void) {
    begin();
    run.price[0] = 100;
    input(J_A); input(J_SELECT); input(J_A);
    assert(run.held[0] == 20 && run.cash == 0 && average_cost(0) == 100);
    run.price[0] = 120;
    input(J_RIGHT);
    assert(selling && !repeated_directions(J_RIGHT) && !repeated_directions(J_LEFT));
    assert(repeated_directions(J_DOWN) == J_DOWN);
    input(J_A); input(J_UP); input(J_LEFT);
    assert(page == ORDER && amount == 10 && cost_of(0, amount) == 1000);
    input(J_A);
    assert(run.cash == 1200 && run.held[0] == 10 && run.cost[0] == 1000);

    input(J_SELECT); cursor = STASH; input(J_A);
    input(J_A); input(J_SELECT); input(J_A);
    assert(page == LOCKER && run.stash[0] == 10 && cargo() == 0);
    input(J_RIGHT);
    assert(taking && !repeated_directions(J_RIGHT) && !repeated_directions(J_LEFT));
    input(J_A); input(J_A);
    assert(run.stash[0] == 9 && run.held[0] == 1 && average_cost(0) == 100);
}

static void test_cash_desk(void) {
    begin();
    run.cash = 100000;
    input(J_SELECT); input(J_DOWN); input(J_A);
    assert(page == ACCOUNT && cash_step == 100 && amount == 100000);
    input(J_LEFT); input(J_LEFT);
    for (int i = 0; i < 5; ++i) input(J_DOWN);
    assert(amount == 50000);
    input(J_A);
    assert(run.bank == 50000 && run.cash == 50000);

    input(J_DOWN); input(J_A);  /* Withdraw */
    input(J_UP); assert(amount == 50000);
    input(J_SELECT); input(J_DOWN); assert(amount == 1);
    input(J_RIGHT); input(J_RIGHT); input(J_UP);
    assert(amount == 2);
    input(J_SELECT); assert(amount == 50000);
    input(J_B);
    assert(run.bank == 50000 && run.cash == 50000);
    run.bank = 7; input(J_A); input(J_DOWN);
    assert(amount == 6);
    input(J_A);
    assert(run.bank == 1 && run.cash == 50006);

    /* An order can't sell goods for cash that won't fit in the wallet. */
    input(J_B);
    run.cash = MONEY_LIMIT - 100;
    run.price[0] = 100; run.held[0] = 2;
    input(J_RIGHT); input(J_A);
    assert(page == ORDER && limit == 1);
    input(J_A); input(J_A);
    assert(page == MARKET && notice == WALLET_FULL && run.held[0] == 1 && run.cash == MONEY_LIMIT);
}

static void test_surrender(void) {
    begin();
    run.cash = 68;
    run.held[0] = 17; run.cost[0] = 1700;
    run.pending = 1; run.incident = TAIL;
    show_stop(); input(J_DOWN);
    assert(seized_units == 9 && seized_cash == 13);
    input(J_A);
    assert(page == BULLETIN && notice == SEIZED && run.cash == 55);
    assert(cargo() == 8 && run.cost[0] == 800);

    /* The game rounds each stack separately and never touches the stash. */
    run.cash = 4; run.stash[1] = 10;
    run.held[1] = run.held[2] = 1;
    run.pending = 1; run.incident = TAIL;
    show_stop(); input(J_DOWN);
    assert(seized_units == 6 && seized_cash == 0);
    input(J_A);
    assert(cargo() == 4 && run.cash == 4 && run.stash[1] == 10);
}

static void test_rides(void) {
    int finds = 0, jackpots = 0;
    for (int seed = 1; seed <= 65535; ++seed) {
        idle_seed = seed; begin();
        input(J_START); input(J_A);
        assert(run.stop == 1 && run.day == 2 && run.debt == 6050);
        if (run.incident == FOUND) {
            ++finds;
            assert(cargo() == run.found_count && average_cost(run.special) == 0);
            if ((uint32_t)run.found_count * run.price[run.special] >= run.debt) ++jackpots;
            show_stop(); input(J_A);
            assert(!run.pending && cargo() == run.found_count);
        }

        idle_seed = seed; begin();
        run.day = DAYS - 1; run.bank = 1000;
        input(J_START); input(J_A);
        assert(run.day == DAYS && run.bank == 1050 && !run.closed);
        assert(run.incident != TAILOR && run.incident != DEALER);
    }
    /* The first-ride distribution from the v1.1 Bronx to Brooklyn sweep. */
    assert(finds == 7205 && jackpots == 2964);
}

static void test_settlement(void) {
    begin();
    run.day = DAYS; run.cash = 34; run.bank = 76105; run.debt = 0;
    run.held[0] = 29; run.price[0] = 549; run.cost[0] = 7366;
    run.best_set = 1; run.best = 90000;
    /* Older saves can resume into an offer on the last day. */
    run.pending = 1; run.incident = TAILOR;
    show_stop(); assert(page == MARKET && !run.pending);
    input(J_START);
    assert(page == SETTLE && worth() == 92060);
    input(J_B); input(J_B); input(J_A); input(J_SELECT); input(J_A);
    assert(cargo() == 0 && run.cash == 15955 && run.cost[0] == 0);
    input(J_START); input(J_A);
    assert(page == RESULTS && !run.active && run.score == 92060);
    assert(had_best && prior_best == 90000 && run.record && run.best == 92060);
}

int main(void) {
    test_trades_and_stash();
    test_cash_desk();
    test_surrender();
    test_rides();
    test_settlement();
    return 0;
}
