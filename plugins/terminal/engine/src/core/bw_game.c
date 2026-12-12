#pragma bank 255
#include "blast.h"
#include "vm.h"
#include <string.h>

Run run;
uint8_t page, cursor, selling, item, account, notice, guide_sheet, guide_return, taking, stash_item;
uint32_t amount, limit;
uint32_t cash_step, seized_cash;
uint8_t seized_units, had_best;
int32_t prior_best;
static uint16_t idle_seed;
static const uint16_t floor_price[] = {100, 10, 300, 750, 4500, 15000};
static const uint16_t price_span[] = {551, 51, 601, 1851, 6201, 13501};

static uint16_t roll(uint16_t range) {
    uint16_t x = run.seed;
    x ^= x << 7; x ^= x >> 9; x ^= x << 8;
    run.seed = x;
    return x % range;
}
static uint32_t plus(uint32_t a, uint32_t b) {
    return b >= MONEY_LIMIT - a ? MONEY_LIMIT : a + b;
}
uint8_t cargo(void) BANKED {
    uint8_t count = 0;
    for (uint8_t i = 0; i != GOODS; ++i) count += run.held[i];
    return count;
}
int32_t worth(void) BANKED {
    int32_t value = (int32_t)run.cash + (int32_t)run.bank - (int32_t)run.debt;
    for (uint8_t i = 0; i != GOODS; ++i) value += (int32_t)run.price[i] * (run.held[i] + run.stash[i]);
    return value;
}
static void quotes(void) {
    for (uint8_t i = 0; i != GOODS; ++i) {
        uint16_t p = floor_price[i] + roll(price_span[i]);
        /* Each stop has a different abundant commodity. */
        if (run.stop == i) p -= p >> 2;
        run.price[i] = p;
    }
}
static void market(void) { page = MARKET; cursor = item; }
static uint8_t forfeited(uint8_t held) { return held - held / 2; }
static void seizure_preview(void) {
    seized_units = 0;
    for (uint8_t i = 0; i != GOODS; ++i) seized_units += forfeited(run.held[i]);
    seized_cash = run.cash / 5;
}
static void show_stop(void) {
    /* Older saves can have an unresolved offer at the end of the line. */
    if (run.day == DAYS && (run.incident == TAILOR || run.incident == DEALER)) {
        run.pending = 0; run.incident = QUIET;
    }
    if (!run.pending) { market(); return; }
    if (run.incident == TAIL) seizure_preview();
    cursor = 0;
    page = run.incident == FOUND ? BULLETIN : ENCOUNTER;
}
static void begin(void) {
    int32_t best = run.best;
    uint8_t has_best = run.best_set;
    memset(&run, 0, sizeof(run));
    run.best = best; run.best_set = has_best;
    run.seed = idle_seed ^ ((uint16_t)DIV_REG << 8);
    if (!run.seed) run.seed = 0x1984;
    run.cash = 2000; run.debt = 5500; run.cap = 100; run.day = 1;
    run.health = 100; run.active = 1;
    selling = item = cursor = notice = 0;
    quotes(); bw_store(); market();
}
static void finish(void) {
    had_best = run.best_set; prior_best = run.best;
    run.score = worth();
    run.record = !run.best_set || run.score > run.best;
    if (run.record) { run.best = run.score; run.best_set = 1; }
    run.active = 0; run.pending = 0; bw_store(); page = RESULTS;
}
static void arrive(uint8_t destination) {
    uint8_t chance, space;
    uint32_t shocked;
    run.stop = destination; ++run.day;
    run.debt = plus(run.debt, run.debt / 10);
    run.bank = plus(run.bank, run.bank / 20);
    quotes(); run.incident = QUIET; run.pending = 0;
    chance = roll(100); run.special = roll(GOODS);
    if (chance < 22) {
        run.incident = CLEARANCE; run.price[run.special] /= 4;
    } else if (chance < 43) {
        run.incident = SHORTAGE;
        shocked = (uint32_t)run.price[run.special] * 3;
        run.price[run.special] = shocked > 60000 ? 60000 : (uint16_t)shocked;
    } else if (chance < 57) {
        run.incident = TAIL; run.pending = 1;
    } else if (chance < 66 && run.cap < 200) {
        if (run.day < DAYS) { run.incident = TAILOR; run.pending = 1; }
    } else if (chance < 73 && !run.gun) {
        if (run.day < DAYS) { run.incident = DEALER; run.pending = 1; }
    } else if (chance < 84 && (space = run.cap - cargo()) != 0) {
        run.incident = FOUND; run.found_count = 2 + roll(5);
        if (run.found_count > space) run.found_count = space;
        cost_add(run.special, run.found_count, 0);
        run.held[run.special] += run.found_count;
        /* Save the goods with the unread bulletin. Resuming only shows it. */
        run.pending = 1;
    }
    item = cursor = selling = notice = 0;
    run.closed = 0;
    if (run.day < DAYS && roll(3) == 0) {
        uint8_t off = roll(GOODS);
        if (off != run.special) run.closed = 1u << off;
    }
    show_stop();
    bw_store(); bw_sound(RIDE);
}
static void adjust(uint8_t k, uint32_t step) {
    uint32_t by = k & (J_UP | J_DOWN) ? step : 1;
    if (k & J_SELECT) amount = amount == limit ? 1 : limit;
    else if (k & (J_UP | J_RIGHT)) amount = limit - amount < by ? limit : amount + by;
    else if (k & (J_DOWN | J_LEFT)) amount = amount <= by ? 1 : amount - by;
}
static void open_account(void) {
    amount = limit;
    cash_step = limit >= 100 ? 100 : limit >= 10 ? 10 : 1;
    page = ACCOUNT;
}
static void adjust_cash(uint8_t k) {
    if (k & J_LEFT) {
        if (cash_step * 10 <= limit) cash_step *= 10;
    } else if (k & J_RIGHT) {
        if (cash_step > 1) cash_step /= 10;
    } else adjust(k, cash_step);
}
static void pick(uint8_t k, uint8_t count) {
    if (k & J_UP) cursor = cursor ? cursor - 1 : count - 1;
    else if (k & J_DOWN) cursor = (cursor + 1) % count;
}
static void say(uint8_t message, uint8_t sound) {
    notice = message; bw_sound(sound);
}
static void open_order(void) {
    uint8_t free = run.cap - cargo();
    item = cursor;
    if (run.closed & (1u << item)) { say(CLOSED, REFUSE); return; }
    if (selling) {
        /* Don't promise proceeds that would be lost at the wallet cap. */
        limit = run.held[item];
        if (limit * run.price[item] > MONEY_LIMIT - run.cash) {
            limit = (MONEY_LIMIT - run.cash) / run.price[item];
            if (!limit) { say(WALLET_FULL, REFUSE); return; }
        }
    } else {
        limit = run.cash / run.price[item];
        if (limit > free) limit = free;
    }
    if (!limit) {
        say(selling ? NO_STOCK : free ? NO_CASH : NO_ROOM, REFUSE); return;
    }
    amount = 1; page = ORDER;
}
static void trade(void) {
    uint32_t total = amount * run.price[item];
    if (selling) {
        cost_remove(item, (uint8_t)amount);
        run.held[item] -= (uint8_t)amount; run.cash = plus(run.cash, total);
    } else {
        cost_add(item, (uint8_t)amount, run.price[item]);
        run.held[item] += (uint8_t)amount; run.cash -= total;
    }
    bw_store(); market(); say(selling ? SOLD : BOUGHT, ACCEPT);
}
static void encounter(void) {
    uint8_t result = PASSED;
    if (run.incident == TAIL) {
        if (!cursor) {
            if (roll(100) < 68) result = ESCAPED;
            else result = WOUNDED;
        } else if (cursor == 1 && run.gun) {
            result = roll(100) < 78 ? WON_FIGHT : WOUNDED;
        } else {
            result = SEIZED;
            for (uint8_t i = 0; i != GOODS; ++i) {
                if (run.held[i]) cost_remove(i, forfeited(run.held[i]));
                run.held[i] /= 2;
            }
            run.cash -= seized_cash;
        }
        if (result == WOUNDED) {
            uint8_t loss = 19 + roll(20);
            run.health = run.health > loss ? run.health - loss : 0;
        }
    } else if (!cursor) {
        uint16_t cost = run.incident == TAILOR ? 650 : 1200;
        if (run.cash < cost) { say(NO_CASH, REFUSE); return; }
        run.cash -= cost;
        if (run.incident == TAILOR) { run.cap += 20; result = COAT_UP; }
        else { run.gun = 1; result = ARMED; }
    }
    run.pending = 0; run.incident = QUIET;
    if (!run.health) { finish(); return; }
    bw_store(); notice = result; page = BULLETIN; bw_sound(ACCEPT);
}
static void guide(uint8_t origin) {
    guide_return = origin; guide_sheet = 0; page = GUIDE;
}
static void ledger_action(void) {
    account = cursor;
    if (account == TITLE_MENU) { page = TITLE; notice = 0; return; }
    if (account == FIELD_GUIDE) { guide(LEDGER); return; }
    if (run.stop) { say(HOME_ONLY, REFUSE); return; }
    if (account == STASH) {
        page = LOCKER; taking = 0; stash_item = cursor = 0; return;
    }
    if (account == BORROW) {
        if (run.debt >= 10000) { say(CREDIT_LIMIT, REFUSE); return; }
        limit = 10000 - run.debt;
        if (limit > MONEY_LIMIT - run.cash) limit = MONEY_LIMIT - run.cash;
        if (!limit) { say(NO_FUNDS, REFUSE); return; }
        open_account(); return;
    }
    if (account == CLINIC) {
        if (run.health == 100) { say(FULL_HEALTH, REFUSE); return; }
        if (run.cash < 400) { say(NO_CASH, REFUSE); return; }
        run.health = 100; run.cash -= 400; bw_store(); say(PATCHED, ACCEPT); return;
    }
    if (account == REPAY && !run.debt) { say(NO_DEBT, REFUSE); return; }
    limit = account == WITHDRAW ? run.bank : run.cash;
    if (account == REPAY && limit > run.debt) limit = run.debt;
    if (account == DEPOSIT && limit > MONEY_LIMIT-run.bank) limit = MONEY_LIMIT-run.bank;
    if (account == WITHDRAW && limit > MONEY_LIMIT-run.cash) limit = MONEY_LIMIT-run.cash;
    if (!limit) { say(account == WITHDRAW && !run.bank ? EMPTY_ACCOUNT : NO_FUNDS, REFUSE); return; }
    open_account();
}
static void transfer(void) {
    if (account == BORROW) { run.cash += amount; run.debt += amount; notice = BORROWED; }
    if (account == REPAY) { run.cash -= amount; run.debt -= amount; notice = PAID; }
    if (account == DEPOSIT) { run.cash -= amount; run.bank += amount; notice = DEPOSITED; }
    if (account == WITHDRAW) { run.bank -= amount; run.cash += amount; notice = WITHDRAWN; }
    page = LEDGER; bw_store(); bw_sound(ACCEPT);
}

static void input(uint8_t k) {
    uint8_t count;
    switch (page) {
    case TITLE:
        if (k & J_SELECT) guide(TITLE);
        else if ((k & J_B) && run.active) page = RESTART;
        else if (k & (J_START | J_A)) {
            if (!run.active) page = BRIEF;
            else show_stop();
            bw_sound(INTRO_CHIME);
        }
        break;
    case RESTART:
        if (k & J_B) page = TITLE;
        else if (k & J_A) page = BRIEF;
        break;
    case BRIEF:
        if (k & (J_START | J_A)) begin();
        else if (k & J_B) page = TITLE;
        break;
    case MARKET:
        notice = NONE;
        if (k & J_START) {
            page = run.day == DAYS ? SETTLE : SUBWAY;
            cursor = (run.stop + 1) % STOPS;
        } else if (k & J_SELECT) { page = LEDGER; cursor = 0; }
        else if (k & (J_LEFT | J_RIGHT | J_B)) selling ^= 1;
        else if (k & J_A) open_order();
        else { pick(k, GOODS); item = cursor; }
        break;
    case ORDER:
        if (k & J_B) market();
        else if (k & J_A) trade();
        else adjust(k, 10);
        break;
    case SUBWAY:
        if (k & J_B) market();
        else if (k & J_A) { if (cursor != run.stop) arrive(cursor); }
        else {
            pick(k, STOPS); if (cursor == run.stop) pick(k, STOPS);
        }
        break;
    case LEDGER:
        notice = NONE;
        if (k & (J_B | J_SELECT)) market();
        else if (k & J_A) ledger_action();
        else pick(k, 8);
        break;
    case LOCKER:
        notice = NONE;
        if (k & J_B) { page = LEDGER; cursor = STASH; }
        else if (k & (J_LEFT | J_RIGHT)) taking ^= 1;
        else if (k & J_A) {
            stash_item = cursor;
            if (taking) {
                limit = run.cap - cargo();
                if (limit > run.stash[cursor]) limit = run.stash[cursor];
                if (!limit) { say(run.stash[cursor] ? NO_ROOM : LOCKER_EMPTY, REFUSE); break; }
            } else {
                limit = 999u - run.stash[cursor];
                if (limit > run.held[cursor]) limit = run.held[cursor];
                if (!limit) { say(run.held[cursor] ? LOCKER_FULL : NO_STOCK, REFUSE); break; }
            }
            page = MOVE_GOODS; amount = 1;
        } else pick(k, GOODS);
        break;
    case MOVE_GOODS:
        if (k & J_B) page = LOCKER;
        else if (k & J_A) {
            if (taking) {
                run.held[stash_item] += (uint8_t)amount; run.stash[stash_item] -= (uint16_t)amount;
            } else {
                run.held[stash_item] -= (uint8_t)amount; run.stash[stash_item] += (uint16_t)amount;
            }
            bw_store(); page = LOCKER; say(taking ? TAKEN : STOWED, ACCEPT);
        } else adjust(k, 10);
        break;
    case ACCOUNT:
        if (k & J_B) page = LEDGER;
        else if (k & J_A) transfer();
        else adjust_cash(k);
        break;
    case ENCOUNTER:
        notice = NONE;
        count = run.incident == TAIL && run.gun ? 3 : 2;
        if (k & J_A) encounter();
        else pick(k, count);
        break;
    case BULLETIN:
        if (k & (J_A | J_B | J_START)) {
            if (run.pending) { run.pending = 0; bw_store(); }
            market(); notice = NONE;
        }
        break;
    case GUIDE:
        if (k & J_B) page = guide_return;
        else if (k & J_LEFT) { if (guide_sheet) --guide_sheet; }
        else if (k & (J_RIGHT | J_A)) {
            if (++guide_sheet == 4) page = guide_return;
        }
        break;
    case SETTLE:
        if (k & J_B) market();
        else if (k & J_A) finish();
        break;
    case RESULTS:
        if (k & (J_A | J_START)) page = TITLE;
        break;
    }
}
/* List navigation repeats. Mode switches and guide pages need a fresh press. */
static uint8_t repeated_directions(uint8_t held) {
    if (page == ORDER || page == MOVE_GOODS || page == ACCOUNT)
        return held & (J_UP | J_DOWN | J_LEFT | J_RIGHT);
    if (page == MARKET || page == LOCKER || page == SUBWAY || page == LEDGER || page == ENCOUNTER)
        return held & (J_UP | J_DOWN);
    return 0;
}
void bw_launch(SCRIPT_CTX *ctx) OLDCALL BANKED {
    uint8_t prev, held, press, repeat = 0;
    (void)ctx;
    bw_display_init(); bw_restore(); page = TITLE;
    bw_render(); bw_sound(INTRO_CHIME); prev = joypad();
    while (1) {
        vsync(); bw_audio_tick(); ++idle_seed;
        held = joypad(); press = held & ~prev;
        if (held != prev) repeat = 18;
        else if (held & (J_UP | J_DOWN | J_LEFT | J_RIGHT)) {
            if (repeat) --repeat;
            if (!repeat) { press |= repeated_directions(held); repeat = 5; }
        }
        prev = held;
        if (press) { bw_sound(CLICK); input(press); bw_render(); }
    }
}
