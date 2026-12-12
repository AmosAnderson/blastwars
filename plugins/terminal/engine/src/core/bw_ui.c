#pragma bank 255
#include "blast.h"
#include <string.h>

enum Ink { PAPER, TEAL, GOLD, BAND, AMBER };
static const char * const goods[] = {"WEED","LUDES","OPIUM","ACID","HEROIN","COCAINE"};
static const char * const stops[] = {"THE BRONX","BROOKLYN","MANHATTAN","QUEENS","CONEY IS.","CENTRAL PARK"};
static const char * const stops_long[] = {"THE BRONX","BROOKLYN","MANHATTAN","QUEENS","CONEY ISLAND","CENTRAL PARK"};
static const char * const services[] = {"PAY LOAN SHARK","DEPOSIT CASH","WITHDRAW CASH","CLINIC   $400","HOME STASH","BORROW CASH","FIELD GUIDE","SAVE & TITLE"};
static const char * const messages[] = {
    "", "PURCHASE FILLED", "SALE FILLED", "NOT ENOUGH CASH", "COAT IS FULL", "NONE IN YOUR COAT",
    "BRONX ACCESS ONLY", "DEBT PAYMENT MADE", "DEPOSIT RECEIVED", "CASH WITHDRAWN",
    "HEALTH RESTORED", "LOST THE TAIL", "YOU TOOK A HIT", "SEARCHED BY POLICE",
    "20 NEW COAT POCKETS", "SIDEARM ACQUIRED", "POLICE BACKED OFF", "OFFER DECLINED",
    "ALREADY AT FULL HP", "ACCOUNT IS EMPTY", "DEBT ALREADY CLEAR", "NO FUNDS TO MOVE",
    "NO LOCAL QUOTE", "GOODS STASHED", "GOODS RETRIEVED", "STASH LIMIT REACHED",
    "NONE IN YOUR STASH", "CASH BORROWED", "CREDIT LIMIT HIT", "WALLET FULL"
};
static uint8_t loaded_art = 255;

static void cell(uint8_t x,uint8_t y,uint8_t tile,uint8_t ink) {
    uint16_t pos = (uint16_t)y*20 + x;
    bw_map[pos] = tile; bw_attrs[pos] = ink;
}
static void line(uint8_t y,uint8_t tile,uint8_t ink) {
    memset(bw_map+20u*y,tile,20); memset(bw_attrs+20u*y,ink,20);
}
static void label(uint8_t x,uint8_t y,const char *s,uint8_t ink) {
    while (*s && x<20) cell(x++,y,*s++,ink);
}
static void centered(uint8_t y,const char *s,uint8_t ink) {
    uint8_t size = strlen(s);
    label(size < 20 ? (20-size)/2 : 0,y,s,ink);
}
/* Place an unsigned amount against a right edge without allocating a string. */
static void number(uint8_t edge,uint8_t y,uint32_t value,uint8_t ink,uint8_t money,uint8_t negative) {
    uint8_t group = 0;
    do {
        if (group == 3 && money) { cell(--edge,y,',',ink); group = 0; }
        cell(--edge,y,'0' + value % 10,ink); value /= 10; ++group;
    } while (value && edge);
    if (money && edge) cell(--edge,y,'$',ink);
    if (negative && edge) cell(--edge,y,'-',ink);
}
static void signed_cash(uint8_t y,int32_t v,uint8_t ink) {
    number(19,y,v < 0 ? (uint32_t)-v : (uint32_t)v,ink,1,v<0);
}
static void metric(uint8_t y,const char *name,uint32_t value,uint8_t money) {
    label(1,y,name,TEAL); number(19,y,value,PAPER,money,0);
}
static void header(const char *name) {
    line(0,' ',BAND); label(1,0,name,BAND);
    if (run.active && page != BRIEF) {
        cell(15,0,'0'+run.day/10,BAND); cell(16,0,'0'+run.day%10,BAND);
        label(17,0,"/30",BAND);
    }
}
static void strip(uint8_t y,const char *s) {
    line(y,' ',BAND); label(1,y,s,BAND);
}
static void option(uint8_t row,uint8_t id,const char *s) {
    uint8_t ink = id == cursor ? GOLD : PAPER;
    if (id == cursor) { line(row,' ',ink); cell(0,row,97,ink); }
    label(2,row,s,ink);
}
static void feedback(uint8_t y) {
    if (notice) centered(y,messages[notice],AMBER);
}
static void draw_art(uint8_t id, uint8_t reload) {
    switch(id) {
        case 0: art_title(0,reload); break;
        case 1: art_bronx(1,reload); break;
        case 2: art_brooklyn(1,reload); break;
        case 3: art_manhattan(1,reload); break;
        case 4: art_queens(1,reload); break;
        case 5: art_coney(1,reload); break;
        case 6: art_park(1,reload); break;
        default: art_subway(1,reload);
    }
}
static void title(void) {
    line(16,' ',GOLD); centered(16,run.active ? "START  CONTINUE" : "PRESS START",GOLD);
    line(17,' ',PAPER);
    centered(17,run.active ? "B NEW   SELECT GUIDE" : "SELECT  FIELD GUIDE",TEAL);
}
static void brief(void) {
    header("BLAST WARS");
    strip(5,"THE BRONX / 1984");
    label(1,7,"$2,000 IN CASH.",PAPER);
    label(1,8,"100 EMPTY POCKETS.",PAPER);
    label(1,10,"YOU OWE $5,500.",AMBER);
    label(1,11,"+10% EACH RIDE.",AMBER);
    label(1,12,"BUY LOW. SELL HIGH.",PAPER);
    label(1,13,"MAKE IT TO DAY 30.",PAPER);
    line(15,96,TEAL); centered(16,"A  HIT THE STREET",TEAL); centered(17,"B  TITLE",TEAL);
}
static void market_screen(void) {
    uint8_t row,ink;
    header(stops[run.stop]);
    metric(5,"CASH",run.cash,1);
    label(1,6,"COAT",TEAL); number(15,6,cargo(),PAPER,0,0); cell(15,6,'/',TEAL);
    number(19,6,run.cap,PAPER,0,0);
    line(7,' ',BAND); label(2,7,selling ? "SELL" : "BUY",selling ? AMBER : TEAL);
    label(10,7,"PRICE",BAND); label(17,7,"BAG",BAND);
    for (uint8_t i=0;i<GOODS;++i) {
        row=8+i; ink = cursor==i ? GOLD : PAPER;
        option(row,i,goods[i]);
        if (run.closed & (1u<<i)) label(13,row,"--",ink);
        else number(15,row,run.price[i],ink,0,0);
        number(20,row,run.held[i],run.held[i] && i!=cursor ? TEAL : ink,0,0);
    }
    if (notice) feedback(14);
    else if (run.incident==CLEARANCE || run.incident==SHORTAGE) {
        label(1,14,goods[run.special],AMBER);
        label(9,14,run.incident==CLEARANCE ? "PRICE CRASH" : "PRICE SPIKE",AMBER);
    } else if (run.incident==FOUND) {
        label(1,14,"FOUND",AMBER); number(8,14,run.found_count,AMBER,0,0); label(9,14,goods[run.special],AMBER);
    } else centered(14,"MARKET STEADY",TEAL);
    line(15,96,TEAL); label(0,16,"A DEAL",PAPER); label(9,16,"<> BUY/SELL",TEAL);
    label(0,17,run.day==DAYS ? "START NET" : "START RIDE",PAPER); label(11,17,"SEL BOOKS",TEAL);
}
static void order(void) {
    uint32_t total;
    int32_t margin;
    if (page==MOVE_GOODS) {
        header(taking ? "FROM STASH" : "TO STASH"); strip(5,goods[stash_item]);
        metric(7,"IN STASH",run.stash[stash_item],0);
        metric(8,"IN COAT",run.held[stash_item],0);
    } else {
        header(selling ? "SELL ORDER" : "BUY ORDER"); strip(5,goods[item]);
        metric(6,"UNIT PRICE",run.price[item],1);
        metric(7,"IN COAT",run.held[item],0);
        if (!selling) metric(8,"CASH",run.cash,1);
        else if (cost_known(item)) metric(8,"AVG COST",average_cost(item),1);
        else { label(1,8,"AVG COST",TEAL); label(17,8,"--",PAPER); }
    }
    line(10,' ',GOLD); label(1,10,"QUANTITY",GOLD); number(19,10,amount,GOLD,0,0);
    if (page==MOVE_GOODS) metric(12,"CAN MOVE",limit,0);
    else {
        total = amount * run.price[item];
        metric(12,"TOTAL",total,1);
        if (!selling) metric(13,"LEFT",run.cash-total,1);
        else if (!cost_known(item)) centered(13,"COST UNKNOWN",AMBER);
        else {
            margin = (int32_t)total - (int32_t)cost_of(item,(uint8_t)amount);
            label(1,13,margin < 0 ? "LOSS" : "PROFIT",margin < 0 ? AMBER : TEAL);
            signed_cash(13,margin,margin < 0 ? AMBER : TEAL);
        }
    }
    line(14,96,TEAL); centered(15,"L/R 1    U/D 10",TEAL);
    centered(16,"SELECT MAX / MIN",TEAL); centered(17,page==ORDER ? "A FILL    B BACK" : "A MOVE    B BACK",PAPER);
}
static void highlight_station(uint8_t stop, uint8_t palette) {
    static const uint8_t map_cols[] = {1,5,8,10,13,17};
    static const uint8_t map_rows[] = {3,2,4,2,3,3};
    uint8_t pos = map_rows[stop]*20 + map_cols[stop];
    bw_attrs[pos] = (bw_attrs[pos]&0xf8) | palette;
}
static void subway(void) {
    highlight_station(run.stop,7); highlight_station(cursor,4);
    header("SUBWAY"); strip(5,"SELECT DESTINATION");
    for (uint8_t i=0;i<STOPS;++i) {
        uint8_t y=7+i;
        option(y,i,stops_long[i]);
        cell(0,y,i==cursor ? 97 : 99,i==cursor ? GOLD : TEAL);
        if (i==run.stop) label(16,y,"HERE",TEAL);
    }
    line(13,96,TEAL);
    label(1,14,"OFTEN LOW",TEAL); label(12,14,goods[cursor],PAPER);
    centered(15,run.day==DAYS-1 ? "FINAL RIDE" : "ONE RIDE = ONE DAY",AMBER);
    centered(17,"A BOARD   B BACK",PAPER);
}
static void ledger(void) {
    header("THE BOOKS");
    metric(5,"CASH",run.cash,1); metric(6,"BANK",run.bank,1); metric(7,"DEBT",run.debt,1);
    label(1,8,"HEALTH",TEAL); number(10,8,run.health,PAPER,0,0); cell(10,8,'%',PAPER);
    if (run.gun) label(13,8,"ARMED",AMBER);
    strip(9,run.stop ? "BRONX ONLY" : "BRONX SERVICES");
    uint8_t first = cursor > 5 ? cursor-5 : 0;
    cell(17,9,'1'+cursor,BAND); label(18,9,"/8",BAND);
    for (uint8_t i=0;i<6;++i) option(10+i,first+i,services[first+i]);
    feedback(16); centered(17,"A OPEN    B BACK",TEAL);
}
/* Preserve the selected place even when the amount drops below it. */
static void cash_entry(void) {
    uint32_t value = amount, step = cash_step;
    uint8_t edge = 19, group = 0;
    do {
        if (group == 3) { cell(--edge,10,',',GOLD); group = 0; }
        cell(--edge,10,'0' + value % 10,step == 1 ? PAPER : GOLD);
        value /= 10; step /= 10; ++group;
    } while (value || step);
    cell(--edge,10,'$',GOLD);
}
static void account_screen(void) {
    header("CASH DESK"); strip(5,services[account]);
    metric(7,"WALLET",run.cash,1); metric(8,(account==REPAY || account==BORROW) ? "DEBT" : "BANK",(account==REPAY || account==BORROW) ? run.debt : run.bank,1);
    line(10,' ',GOLD); label(1,10,"AMOUNT",GOLD); cash_entry();
    metric(12,"U/D BY",cash_step,1);
    line(14,96,TEAL); centered(15,"L/R SELECT DIGIT",TEAL); centered(16,"SELECT MAX / MIN",TEAL);
    centered(17,"A SIGN    B BACK",PAPER);
}
static void locker(void) {
    header("HOME STASH"); strip(5,"BRONX / SAFEKEEPING");
    line(7,' ',BAND); label(2,7,taking ? "TAKE" : "STORE",BAND);
    label(10,7,"COAT",BAND); label(15,7,"STASH",BAND);
    for (uint8_t i=0;i<GOODS;++i) {
        uint8_t y = 8+i, ink = cursor==i ? GOLD : PAPER;
        option(y,i,goods[i]); number(14,y,run.held[i],ink,0,0); number(20,y,run.stash[i],ink,0,0);
    }
    feedback(14); line(15,96,TEAL); centered(16,"<> STORE / TAKE",TEAL);
    centered(17,"A MOVE    B BACK",PAPER);
}
static void incident(void) {
    header("STREET WIRE");
    if (run.incident == TAIL) {
        strip(5,"POLICE ON THE LINE");
        label(1,6,"OFFICER HARDASS",PAPER); label(1,7,"BLOCKS THE STAIRS.",PAPER);
        metric(8,"HEALTH",run.health,0);
        option(10,0,"RUN"); if (run.gun) option(11,1,"STAND AND FIGHT");
        option(run.gun ? 12 : 11,run.gun ? 2 : 1,"SURRENDER");
        centered(13,"SURRENDER COST",AMBER);
        metric(14,"UNITS",seized_units,0); metric(15,"CASH",seized_cash,1);
    } else {
        strip(5,run.incident==TAILOR ? "THE TAILOR" : "A STREET OFFER");
        label(1,7,run.incident==TAILOR ? "A SECONDHAND COAT." : "A WORN SIDEARM.",PAPER);
        label(1,8,run.incident==TAILOR ? "20 MORE POCKETS." : "ONE MORE OPTION",PAPER);
        if(run.incident==DEALER) label(1,9,"IN A POLICE CHASE.",PAPER);
        option(11,0,run.incident==TAILOR ? "BUY FOR $650" : "BUY FOR $1,200");
        option(12,1,"WALK AWAY");
        metric(14,"WALLET",run.cash,1);
    }
    feedback(16); centered(17,"A CHOOSE",TEAL);
}
static void bulletin(void) {
    header("STREET WIRE");
    centered(16,"A  TO MARKET",PAPER);
    if (run.incident == FOUND) {
        const char *name = goods[run.special];
        uint8_t x = (20 - 3 - strlen(name)) / 2;
        strip(5,"SUBWAY FIND");
        centered(8,"UNDER YOUR SEAT...",PAPER);
        cell(x,10,'+',AMBER); number(x+2,10,run.found_count,AMBER,0,0);
        label(x+3,10,name,AMBER);
        centered(12,"ADDED TO YOUR COAT",TEAL);
        return;
    }
    strip(5,"DISPATCH"); centered(8,messages[notice],AMBER);
    if (notice==SEIZED) { metric(10,"UNITS LOST",seized_units,0); metric(11,"CASH",seized_cash,1); }
    else if (notice==WOUNDED) metric(10,"HEALTH LEFT",run.health,0);
    else centered(11,"THE TRAIN ROLLS ON.",TEAL);
}
static const char * const guide_text[][8] = {
    {"BUY LOW. SELL HIGH.","B SWITCHES SIDES.","A OPENS AN ORDER.","SELECT MAX OR MIN.","","SELL ORDERS SHOW","PROFIT FROM THE AVG","COST OF YOUR STOCK."},
    {"START TO RIDE.","ONE RIDE = ONE DAY.","THE MAP HINTS AT","LOCAL BARGAINS.","BROOKLYN OFTEN HAS","CHEAPER LUDES.","WATCH FOR CRASHES","AND PRICE SPIKES."},
    {"SELECT OPENS BOOKS.","BANK EARNS 5% DAILY.","DEBT GROWS BY 10%.","","BACK IN THE BRONX","BANK CASH, PAY DEBT","OR STASH GOODS SAFE","FROM SEARCHES."},
    {"WATCH YOUR HEALTH.","ZERO ENDS YOUR RUN.","","START ON DAY 30","TO SEE YOUR SCORE.","CASH + BANK + GOODS","LESS DEBT. STASH AND","COAT BOTH COUNT."}
};
static const char * const chapters[] = {"01 / TRADING","02 / SUBWAY","03 / THE BOOKS","04 / SURVIVAL"};
static void guide_screen(void) {
    header("FIELD GUIDE"); strip(5,chapters[guide_sheet]);
    for (uint8_t i=0;i<8;++i) label(0,7+i,guide_text[guide_sheet][i],PAPER);
    line(15,96,TEAL); centered(17,guide_sheet==3 ? "A DONE    B BACK" : "A NEXT    B BACK",TEAL);
}
static void statement(void) {
    header(page==SETTLE ? "LAST STOP" : "FINAL STATEMENT");
    strip(5,page==SETTLE ? "DAY 30 / CASH OUT" : run.health ? "THE MONTH IS UP" : "END OF THE LINE");
    metric(7,"CASH",run.cash,1); metric(8,"BANK",run.bank,1);
    metric(9,"GOODS",(uint32_t)(worth()-(int32_t)run.cash-(int32_t)run.bank+(int32_t)run.debt),1);
    metric(10,"DEBT",run.debt,1); line(11,96,TEAL);
    label(1,12,"NET",TEAL); signed_cash(12,page==SETTLE ? worth() : run.score,PAPER);
    if (page==SETTLE) {
        centered(14,"COAT + STASH COUNT",TEAL);
        centered(15,"AT TODAY'S PRICES",TEAL);
    } else {
        label(1,13,had_best ? "PREV" : "BEST",TEAL);
        signed_cash(13,had_best ? prior_best : run.best,PAPER);
        if (had_best) {
            label(1,14,"DIFF",TEAL);
            signed_cash(14,run.score-prior_best,run.score < prior_best ? AMBER : TEAL);
        }
        if (run.record) centered(15,"NEW PERSONAL BEST",AMBER);
    }
    centered(17,page==SETTLE ? "A SETTLE   B BACK" : "A  TITLE",PAPER);
}
void bw_render(void) BANKED {
    uint8_t art = page==TITLE ? 0 : (page==SUBWAY || page==GUIDE || page==SETTLE || page==RESULTS) ? 7 :
                  (page==BRIEF || page==RESTART) ? 1 : run.stop+1;
    uint8_t reload = loaded_art!=art;
    memset(bw_map,' ',360); memset(bw_attrs,PAPER,360);
    draw_art(art,reload); bw_skyline(art); loaded_art=art;
    switch(page) {
        case TITLE:title();break; case BRIEF:brief();break; case MARKET:market_screen();break;
        case ORDER:case MOVE_GOODS:order();break; case LOCKER:locker();break; case SUBWAY:subway();break; case LEDGER:ledger();break;
        case ACCOUNT:account_screen();break; case ENCOUNTER:incident();break; case BULLETIN:bulletin();break;
        case GUIDE:guide_screen();break; case SETTLE:case RESULTS:statement();break;
        case RESTART:header("NEW RUN");strip(5,"REPLACE SAVED RUN?");
            centered(8,"YOUR CURRENT RUN",PAPER);centered(9,"WILL BE REPLACED.",PAPER);
            centered(11,"YOUR BEST IS KEPT.",TEAL);centered(16,"A NEW     B BACK",AMBER);break;
    }
    bw_present(art,reload);
}
