#pragma bank 255
#include "blast.h"
#include "interrupts.h"
#include <string.h>

uint8_t bw_map[360], bw_attrs[360];
static uint8_t skyline_base;

/* Art bytes live in the caller's ROM bank. Keep this copier in fixed ROM. */
void bw_picture(uint8_t y, uint8_t rows, uint8_t count, const uint8_t *patterns,
                const uint8_t *map, const uint8_t *attrs, uint8_t reload) NONBANKED {
    uint8_t *tiles = bw_map + 20u*y, *colors = bw_attrs + 20u*y;
    if (rows == 18) {
        /* Keep the title resident in bank 1 from the first frame onward. */
        if (!(LCDC_REG & LCDCF_ON)) {
            VBK_REG = VBK_BANK_1;
            set_bkg_data(0, count, patterns);
            VBK_REG = VBK_BANK_0;
        }
        memcpy(tiles, map, 360);
        memcpy(colors, attrs, 360);
        return;
    }

    /* Bank 0 holds the font at 32..99. Stage the next 20x4 skyline
       in the unused 78-tile slot, either 100..177 or 178..255. */
    if (reload) {
        skyline_base = skyline_base == 100 ? 178 : 100;
        set_bkg_data(skyline_base, count, patterns);
    }
    for (uint8_t i = 0; i != 80; ++i) {
        tiles[i] = (uint8_t)(map[i] + skyline_base);
        colors[i] = attrs[i] & ~BKGF_BANK1;
    }
}

#include "bw_font.inc"

void bw_display_init(void) BANKED {
    /* The terminal owns its tilemap, scrolling and four sound channels. */
    disable_interrupts();
    remove_VBL(VBL_isr);
    set_interrupts(VBL_IFLAG);
    enable_interrupts();
    display_off();
    LCDC_REG = LCDCF_BG8000 | LCDCF_BGON;
    SCX_REG = SCY_REG = 0;
    VBK_REG = 0;
    set_bkg_data(32, 68, font_tiles);
    NR52_REG = 0x80;
    NR50_REG = 0x66;
    NR51_REG = 0x22;
}

void bw_present(uint8_t art, uint8_t reload) BANKED {
    /* Fill both planes of the hidden map before making it visible. */
    uint8_t next = LCDC_REG ^ LCDCF_BG9C00;
    uint8_t *back = next & LCDCF_BG9C00 ? _SCRN1 : _SCRN0;
    VBK_REG = VBK_ATTRIBUTES;
    set_tiles(0, 0, 20, 18, back, bw_attrs);
    VBK_REG = VBK_TILES;
    set_tiles(0, 0, 20, 18, back, bw_map);

    if (next & LCDCF_ON) vsync();
    if (reload) bw_palette(art);
    LCDC_REG = next | LCDCF_ON;
}

static uint8_t notes_left, tick;
static uint16_t next_pitch, last_pitch;
static void tone(uint16_t pitch, uint8_t envelope) {
    NR21_REG = 0x80;
    NR22_REG = envelope;
    NR23_REG = (uint8_t)pitch;
    NR24_REG = 0x80 | (uint8_t)(pitch >> 8);
}

void bw_sound(uint8_t sound) BANKED {
    notes_left = 0;
    switch (sound) {
        case CLICK: tone(1730, 0x42); break;
        case REFUSE: tone(1120, 0x72); break;
        case RIDE:
        case INTRO_CHIME:
            tone(1751, 0x83);
            next_pitch = 1812; last_pitch = 1850; notes_left = 2; tick = 9; break;
        default:
            tone(1720, 0x62); next_pitch = 1840; notes_left = 1; tick = 5;
    }
}

void bw_audio_tick(void) BANKED {
    if (notes_left && !--tick) {
        tone(next_pitch, 0x73); next_pitch = last_pitch; --notes_left; tick = 10;
    }
}
