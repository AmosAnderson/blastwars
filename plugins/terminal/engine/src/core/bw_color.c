#pragma bank 255
#include "blast.h"

/* Native 5-bit CGB channels. Keep the terminal inks stable across stops. */
#define NIGHT RGB(1, 2, 5)
#define SIGNAL NIGHT, RGB(12, 6, 12), RGB(31, 10, 8), RGB(31, 24, 10)
static const palette_color_t terminal[] = {
    NIGHT, RGB(5, 7,11), RGB(10,13,17), RGB(31,30,26), /* paper */
    NIGHT, RGB(5, 8,12), RGB( 8,14,17), RGB(11,28,25), /* mint */
    RGB(31,24,10), RGB(28,16,10), RGB(20,11, 7), NIGHT, /* cursor */
    RGB(4, 8,13), RGB(7,12,17), RGB(12,19,22), RGB(28,31,30),
    SIGNAL
};

/* Slots 5–7 hold the skyline, its landmark and the moon. The identical
   first color makes tile boundaries disappear into the night sky. */
static const palette_color_t districts[][12] = {
    /* Title — elevated train, sunset, cream lettering. */
    { NIGHT, RGB(4,10,15), RGB( 8,23,23), RGB(24,31,24),
      NIGHT, RGB(8, 6,15), RGB(23,10,16), RGB(31,17,10),
      NIGHT, RGB(7,11,14), RGB(15,21,21), RGB(31,30,25) },
    /* Bronx — blue brick, gilded windows. */
    { NIGHT, RGB(4, 9,15), RGB( 8,20,22), RGB(31,25,13),
      NIGHT, RGB(5,10,16), RGB(16,22,23), RGB(31,29,19),
      NIGHT, RGB(4, 9,15), RGB(21,28,26), RGB(31,25,13) },
    /* Brooklyn — violet suspension bridge, pink cables. */
    { NIGHT, RGB(8, 7,16), RGB(19,11,23), RGB(31,16,17),
      NIGHT, RGB(8, 7,16), RGB(31,19,13), RGB(31,24,16),
      NIGHT, RGB(8, 7,16), RGB(31,23,17), RGB(31,16,17) },
    /* Manhattan — ice blue towers, warm spires. */
    { NIGHT, RGB(6,11,19), RGB(10,22,30), RGB(31,29,17),
      NIGHT, RGB(8,14,22), RGB(19,28,31), RGB(31,21, 9),
      NIGHT, RGB(6,11,19), RGB(26,30,31), RGB(31,29,17) },
    /* Queens — a turquoise globe on a lavender horizon. */
    { NIGHT, RGB(8, 7,17), RGB(19,14,26), RGB(31,20,17),
      NIGHT, RGB(8, 7,17), RGB( 5,24,25), RGB(27,31,19),
      NIGHT, RGB(8, 7,17), RGB(31,21,15), RGB(31,20,17) },
    /* Coney Island — neon wheel, sunset coaster. */
    { NIGHT, RGB(11,5,13), RGB(29, 8,12), RGB(31,22, 8),
      NIGHT, RGB(11,5,13), RGB(22,10,23), RGB( 9,30,27),
      NIGHT, RGB(11,5,13), RGB(31,17, 9), RGB(31,22, 8) },
    /* Central Park — jade trees and amber lamps. */
    { NIGHT, RGB(3,10,13), RGB( 6,21,15), RGB(31,23,10),
      NIGHT, RGB(3,10,13), RGB(10,25,16), RGB(31,27,14),
      NIGHT, RGB(3,10,13), RGB(21,29,22), RGB(31,23,10) },
    /* Subway — mint rails, peach junctions, icy current station. */
    { NIGHT, RGB(4, 9,14), RGB( 6,21,21), RGB(20,30,24),
      NIGHT, RGB(4, 9,14), RGB(22,11,17), RGB(31,20,13),
      NIGHT, RGB(4, 9,14), RGB(12,20,28), RGB(31,31,31) }
};

void bw_palette(uint8_t art) BANKED {
    if (!art) set_bkg_palette(0, 5, terminal);
    set_bkg_palette(5, 3, districts[art]);
}

/* Regions are tile columns and rows within the four-row illustration.
   Keep the original flip bits and VRAM bank from the packed artwork. */
static void tint(uint8_t x, uint8_t width, uint8_t rows, uint8_t ink) {
    uint8_t *p = bw_attrs + 20 + x;
    while (rows--) {
        for (uint8_t i = 0; i < width; ++i) p[i] = (p[i] & 0xf8) | ink;
        p += 20;
    }
}
void bw_skyline(uint8_t art) BANKED {
    if (!art || art == 7) return;
    tint(0, 20, 4, 5);
    switch (art) {
        case 1: tint(5, 5, 4, 6); break;
        case 2: tint(3, 2, 4, 6); tint(12, 3, 4, 6); break;
        case 3: tint(3, 2, 4, 6); tint(10, 3, 4, 6); break;
        case 4: tint(6, 5, 4, 6); break;
        case 5: tint(4, 5, 4, 6); break;
        case 6: tint(5, 9, 4, 6); break;
    }
    tint(15, 3, art == 5 || art == 6 ? 2 : 3, 7);
}
