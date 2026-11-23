/*
 * am_pad_report.c - see am_pad_report.h. The declared mapping, applied
 * to the positions am_hid_descriptor found.
 */
#include "am_pad_report.h"

/*
 * Read `bits` bits at `off` from `data`, LSB-first within each byte,
 * which is how HID packs report fields.
 *
 * `*present` says whether the field was carried IN FULL. That output is
 * not decoration, and it was added after criterion D7 failed on the
 * first implementation: bits beyond a short report were read as zero,
 * and for a hat based at zero **zero is a meaningful value** - it means
 * UP. A pad sending short reports would therefore have presented a
 * permanently held forward direction.
 *
 * An absent field must be ABSENT, not zero. For a button the two
 * coincide (not carried, not pressed); for the hat they do not, and
 * that difference is the whole reason this parameter exists.
 */
static uint32_t read_bits(const uint8_t *data, uint16_t len,
                          uint16_t off, uint8_t bits, bool *present)
{
    uint32_t v = 0u;
    uint8_t  i;

    if (present != (void *)0) {
        *present = true;
    }
    if (bits > 32u) {
        bits = 32u;
    }
    for (i = 0u; i < bits; i++) {
        uint16_t bit   = (uint16_t)(off + i);
        uint16_t byte  = (uint16_t)(bit >> 3);
        uint8_t  shift = (uint8_t)(bit & 7u);

        if (byte >= len) {
            if (present != (void *)0) {
                *present = false;       /* the field is not all here */
            }
            break;
        }
        if (((data[byte] >> shift) & 1u) != 0u) {
            v |= (uint32_t)1u << i;
        }
    }
    return v;
}

/*
 * THE HAT'S GEOMETRY. Normalised so 0 is up and the value increases
 * clockwise - the layout every hat switch uses - and the diagonals
 * close BOTH of their switches, which is what an Amiga joystick does
 * and what CC-35 governs on the Pi side.
 */
static uint8_t hat_to_switches(uint8_t pos)
{
    switch (pos) {
    case 0u: return AM_SW_FORWARD;
    case 1u: return (uint8_t)(AM_SW_FORWARD | AM_SW_RIGHT);
    case 2u: return AM_SW_RIGHT;
    case 3u: return (uint8_t)(AM_SW_BACK | AM_SW_RIGHT);
    case 4u: return AM_SW_BACK;
    case 5u: return (uint8_t)(AM_SW_BACK | AM_SW_LEFT);
    case 6u: return AM_SW_LEFT;
    case 7u: return (uint8_t)(AM_SW_FORWARD | AM_SW_LEFT);
    default: return 0u;                 /* outside the range: centred */
    }
}

/*
 * AN AXIS AS TWO SWITCHES - C-PAD2, a convention, declared 2026-10-03
 * with C-PAD1's extension to the X/Y axes.
 *
 * "Pushed" is the outer QUARTER of the axis's travel at either end:
 * at or below min + (max - min) / 4, or at or above max - (max - min) / 4.
 * The quarter is this release's choice, not a sourced figure - nothing
 * in the corpus says where an analogue stick becomes a pushed switch -
 * and it is recorded as convention C-PAD2 with that disclosure. It is
 * symmetric, leaves the centre half dead so a resting analogue stick
 * closes nothing, and for a DIGITAL stick such as the Competition Pro,
 * whose axes report only their two extremes and their centre, it cannot
 * matter at all.
 *
 * The value is sign-extended by its field width when the logical minimum
 * is negative (a signed axis), so the comparison is made in the range
 * the descriptor declared. An axis the report does not carry closes
 * nothing, for the hat's reason: absent is not a value.
 */
static int32_t axis_value(const uint8_t *data, uint16_t dlen,
                          const am_pad_field_t *f, int32_t lmin, bool *present)
{
    uint32_t raw = read_bits(data, dlen, f->bit_offset, f->bit_size, present);

    if (lmin < 0 && f->bit_size > 0u && f->bit_size < 32u
        && (raw & ((uint32_t)1u << (f->bit_size - 1u))) != 0u) {
        raw |= ~(((uint32_t)1u << f->bit_size) - 1u);   /* sign-extend */
    }
    return (int32_t)raw;
}

static uint8_t axis_to_switches(int32_t v, int32_t lmin, int32_t lmax,
                                uint8_t low_switch, uint8_t high_switch)
{
    int32_t quarter;

    if (lmax <= lmin) {
        return 0u;                      /* a degenerate range closes nothing */
    }
    quarter = (lmax - lmin) / 4;
    if (v <= lmin + quarter) {
        return low_switch;
    }
    if (v >= lmax - quarter) {
        return high_switch;
    }
    return 0u;
}

uint8_t am_pad_report_to_sw(const am_pad_map_t *map,
                            const uint8_t *report, uint16_t len)
{
    const uint8_t *data;
    uint16_t       dlen;
    uint8_t        sw = 0u;

    if (map == (void *)0 || report == (void *)0 || !map->ok) {
        return 0u;
    }

    /*
     * THE REPORT ID BYTE. Declared ids travel as the report's first
     * byte, and the walk's offsets are relative to the data after it.
     * Skipping it here, once, is what keeps every offset honest; not
     * skipping it would shift every field by eight bits and give a
     * joystick that moves confidently in the wrong direction.
     */
    if (map->report_id != 0u) {
        if (len == 0u) {
            return 0u;
        }
        data = report + 1;
        dlen = (uint16_t)(len - 1u);
    } else {
        data = report;
        dlen = len;
    }

    if (map->hat.found) {
        bool    hat_present = false;
        int32_t raw = (int32_t)read_bits(data, dlen, map->hat.bit_offset,
                                         map->hat.bit_size, &hat_present);
        /*
         * NORMALISED BY THE DESCRIPTOR'S OWN MINIMUM, never by an
         * assumed base (D5). Hats are commonly 0..7 and sometimes 1..8;
         * assuming would rotate every direction by one, on some devices
         * only - the defect that looks like a wiring fault.
         */
        if (hat_present
            && raw >= map->hat_logical_min && raw <= map->hat_logical_max) {
            sw |= hat_to_switches((uint8_t)(raw - map->hat_logical_min));
        }
        /*
         * Outside the range is the null position: nothing closed. So is
         * a hat the report did not carry - NOT the value zero, which
         * for a zero-based hat would mean UP and would hold a direction
         * down for as long as the device sent short reports.
         */
    }

    /*
     * THE X/Y AXES (C-PAD1 as extended, C-PAD2 for the threshold). HID's
     * Generic Desktop axes grow rightwards for X and DOWNWARDS for Y, so
     * a low Y is forward. The result is ORed with the hat's: a device
     * with both reports whichever moves.
     */
    if (map->axis_x.found && map->axis_y.found) {
        bool    px = false, py = false;
        int32_t x  = axis_value(data, dlen, &map->axis_x, map->x_logical_min, &px);
        int32_t y  = axis_value(data, dlen, &map->axis_y, map->y_logical_min, &py);

        if (px) {
            sw |= axis_to_switches(x, map->x_logical_min, map->x_logical_max,
                                   AM_SW_LEFT, AM_SW_RIGHT);
        }
        if (py) {
            sw |= axis_to_switches(y, map->y_logical_min, map->y_logical_max,
                                   AM_SW_FORWARD, AM_SW_BACK);
        }
    }

    if (map->button[0].found
        && read_bits(data, dlen, map->button[0].bit_offset,
                     map->button[0].bit_size, (void *)0) != 0u) {
        sw |= AM_SW_BUTTON1;
    }
    if (map->button[1].found
        && read_bits(data, dlen, map->button[1].bit_offset,
                     map->button[1].bit_size, (void *)0) != 0u) {
        sw |= AM_SW_BUTTON2;
    }

    return sw;
}
