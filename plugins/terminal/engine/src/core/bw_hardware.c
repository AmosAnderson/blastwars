#pragma bank 255
#include "blast.h"
#include "interrupts.h"
#include <string.h>

uint8_t bw_map[360], bw_attrs[360];

/* Art bytes live in the caller's ROM bank. Keep this copier in fixed ROM. */
void bw_picture(uint8_t y, uint8_t rows, uint8_t count, const uint8_t *patterns,
                const uint8_t *map, const uint8_t *attrs, uint8_t reload) NONBANKED {
    if (reload) {
        VBK_REG = 1;
        set_bkg_data(0, count, patterns);
        VBK_REG = 0;
    }
    memcpy(bw_map + 20u*y, map, 20u*rows);
    memcpy(bw_attrs + 20u*y, attrs, 20u*rows);
}

#include "bw_font.inc"

#define INK(r,g,b) RGB((r)>>3,(g)>>3,(b)>>3)
static const palette_color_t inks[] = {
    INK(16,24,40), INK(40,54,76), INK(62,81,92), INK(241,235,209),
    INK(16,24,40), INK(38,60,77), INK(48,83,94), INK(112,202,186),
    INK(248,191,103), INK(211,145,92), INK(170,120,80), INK(22,26,41),
    INK(36,63,77), INK(47,83,94), INK(84,119,125), INK(219,238,211),
    INK(17,24,43), INK(67,50,75), INK(214,92,74), INK(255,188,105),
    INK(16,26,43), INK(36,80,101), INK(88,163,161), INK(213,227,181),
    INK(22,26,48), INK(56,56,89), INK(153,96,122), INK(242,163,120),
    INK(20,26,41), INK(58,83,99), INK(134,157,155), INK(244,234,196)
};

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
    set_bkg_palette(0, 8, inks);
    NR52_REG = 0x80;
    NR50_REG = 0x66;
    NR51_REG = 0x22;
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
