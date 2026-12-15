/*
 * am_stop_screen.c - R0592 (ADR-0097 D6; spec KS-8.3, KS-8.4): the pure drawing of the stop screen. See the header.
 */
#include "am_stop_screen.h"
#include "rpi4/am_splash_logo.h"
#include "rpi4/am_menu_font.h"

uint32_t am_stop_screen_top(uint32_t height) { return height / 8u; }

uint32_t am_stop_screen_text_row(uint32_t height, unsigned line)
{
    return am_stop_screen_top(height) + AM_SPLASH_LOGO_H + AM_STOP_SCREEN_GAP + (uint32_t)line * AM_STOP_SCREEN_LINE_PITCH;
}

uint32_t am_stop_screen_logo_x(uint32_t width)
{
    return width > AM_SPLASH_LOGO_W ? (width - AM_SPLASH_LOGO_W) / 2u : 0u;
}

uint32_t am_stop_screen_text_x(uint32_t width, uint32_t longest)
{
    return width > AM_STOP_SCREEN_CELL * longest ? (width - AM_STOP_SCREEN_CELL * longest) / 2u : 0u;
}

static volatile uint32_t *row_ptr(volatile uint32_t *base, uint32_t pitch, uint32_t row)
{
    return (volatile uint32_t *)((uintptr_t)base + (uintptr_t)row * (uintptr_t)pitch);
}

void am_stop_screen_render(volatile uint32_t *base, uint32_t pitch, uint32_t width, uint32_t height, unsigned parity,
                           const char *const *lines, const uint8_t *line_accent, unsigned nlines)
{
    volatile uint32_t *half = row_ptr(base, pitch, (parity & 1u) * height);
    uint32_t x;
    uint32_t y;
    uint32_t longest = 0u;
    unsigned l;

    for (y = 0u; y < height; y++) {
        volatile uint32_t *row = row_ptr(half, pitch, y);
        for (x = 0u; x < width; x++) {
            row[x] = AM_STOP_SCREEN_COLOUR_BG;
        }
    }

    {   /* the logo, 1:1, clipped */
        uint32_t x0 = am_stop_screen_logo_x(width);
        uint32_t y0 = am_stop_screen_top(height);

        for (y = 0u; y < AM_SPLASH_LOGO_H && y0 + y < height; y++) {
            volatile uint32_t *row = row_ptr(half, pitch, y0 + y);
            for (x = 0u; x < AM_SPLASH_LOGO_W && x0 + x < width; x++) {
                row[x0 + x] = am_splash_logo_palette[am_splash_logo[y * AM_SPLASH_LOGO_W + x] & 7u];
            }
        }
    }

    for (l = 0u; l < nlines; l++) {
        uint32_t n = 0u;
        while (lines[l][n] != '\0') {
            n++;
        }
        if (n > longest) {
            longest = n;
        }
    }
    for (l = 0u; l < nlines; l++) {
        uint32_t tx = am_stop_screen_text_x(width, longest);
        uint32_t ty = am_stop_screen_text_row(height, l);
        uint32_t colour = (line_accent != 0 && line_accent[l] != 0u) ? AM_STOP_SCREEN_COLOUR_HEAD : AM_STOP_SCREEN_COLOUR_TEXT;
        uint32_t c;

        for (c = 0u; lines[l][c] != '\0'; c++) {
            const uint8_t *g = am_menu_font_glyph((uint8_t)lines[l][c]);
            uint32_t gy;
            uint32_t gx;

            for (gy = 0u; gy < 8u; gy++) {
                for (gx = 0u; gx < 8u; gx++) {
                    uint32_t dy;
                    uint32_t dx;

                    if ((g[gy] & (0x80u >> gx)) == 0u) {
                        continue;
                    }
                    for (dy = 0u; dy < 2u; dy++) {
                        uint32_t py = ty + gy * 2u + dy;

                        if (py >= height) {
                            continue;
                        }
                        for (dx = 0u; dx < 2u; dx++) {
                            uint32_t px = tx + c * AM_STOP_SCREEN_CELL + gx * 2u + dx;

                            if (px < width) {
                                row_ptr(half, pitch, py)[px] = colour;
                            }
                        }
                    }
                }
            }
        }
    }
}
