#ifndef BLAST_WARS_H
#define BLAST_WARS_H
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>

#define GOODS 6
#define STOPS 6
#define DAYS 30
#define MONEY_LIMIT 99999999UL

enum Page { TITLE, BRIEF, MARKET, ORDER, SUBWAY, LEDGER, ACCOUNT, ENCOUNTER,
            BULLETIN, GUIDE, SETTLE, RESULTS, RESTART, LOCKER, MOVE_GOODS };
enum Incident { QUIET, CLEARANCE, SHORTAGE, FOUND, TAIL, TAILOR, DEALER };
enum Notice { NONE, BOUGHT, SOLD, NO_CASH, NO_ROOM, NO_STOCK, HOME_ONLY, PAID,
              DEPOSITED, WITHDRAWN, PATCHED, ESCAPED, WOUNDED, SEIZED,
              COAT_UP, ARMED, WON_FIGHT, PASSED, FULL_HEALTH, EMPTY_ACCOUNT,
              NO_DEBT, NO_FUNDS, CLOSED, STOWED, TAKEN, LOCKER_FULL, LOCKER_EMPTY, BORROWED, CREDIT_LIMIT };
enum Account { REPAY, DEPOSIT, WITHDRAW, CLINIC, STASH, BORROW, FIELD_GUIDE, TITLE_MENU };
enum Sfx { CLICK, ACCEPT, REFUSE, RIDE, INTRO_CHIME };

typedef struct {
    uint32_t cash, bank, debt;
    int32_t best, score;
    uint16_t seed, price[GOODS];
    uint8_t held[GOODS], cap, day, stop, health, active, best_set;
    uint8_t gun, incident, special, pending, found_count, record;
    uint8_t closed;
    uint16_t stash[GOODS];
} Run;
extern Run run;
extern uint8_t page, cursor, selling, item, account, notice, guide_sheet, guide_return, taking, stash_item;
extern uint32_t amount, limit;
extern uint8_t bw_map[360], bw_attrs[360];
uint8_t cargo(void) BANKED;
int32_t worth(void) BANKED;
void bw_render(void) BANKED;
void bw_display_init(void) BANKED;
void bw_sound(uint8_t sound) BANKED;
void bw_audio_tick(void) BANKED;
void bw_picture(uint8_t y, uint8_t rows, uint8_t count, const uint8_t *patterns,
                const uint8_t *map, const uint8_t *attrs, uint8_t reload) NONBANKED;
void art_title(uint8_t y, uint8_t reload) BANKED;
void art_bronx(uint8_t y, uint8_t reload) BANKED;
void art_brooklyn(uint8_t y, uint8_t reload) BANKED;
void art_manhattan(uint8_t y, uint8_t reload) BANKED;
void art_queens(uint8_t y, uint8_t reload) BANKED;
void art_coney(uint8_t y, uint8_t reload) BANKED;
void art_park(uint8_t y, uint8_t reload) BANKED;
void art_subway(uint8_t y, uint8_t reload) BANKED;
void bw_store(void) BANKED;
void bw_restore(void) BANKED;
#endif
