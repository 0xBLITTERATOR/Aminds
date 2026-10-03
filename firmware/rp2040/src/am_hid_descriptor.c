/*
 * am_hid_descriptor.c - see am_hid_descriptor.h for why this exists
 * although TinyUSB ships a parser, and for the size-field trap.
 *
 * Freestanding: no libc, no allocation, every loop bounded by a
 * constant or by the descriptor's own length.
 */
#include "am_hid_descriptor.h"

/*
 * THE TRANSLATION THE SDK OMITS. The prefix's 2-bit size field encodes
 * 0, 1, 2 or 4 bytes - the value 3 means FOUR (TinyUSB's own builder:
 * HID_REPORT_DATA_3 is U32_TO_U8S_LE). Everything else in this file is
 * ordinary; this one line is the release's sharpest edge.
 */
static uint8_t item_data_len(uint8_t size_code)
{
    return (uint8_t)((size_code == 3u) ? 4u : size_code);
}

/* Little-endian, as HID item data always is. */
static uint32_t item_data(const uint8_t *p, uint8_t n)
{
    uint32_t v = 0u;
    uint8_t  i;

    for (i = 0u; i < n; i++) {
        v |= (uint32_t)p[i] << (8u * i);
    }
    return v;
}

/* Logical minimum may be negative; HID sign-extends by item width. */
static int32_t item_data_signed(const uint8_t *p, uint8_t n)
{
    uint32_t v = item_data(p, n);

    if (n == 1u && (v & 0x80u) != 0u) {
        return (int32_t)(v | 0xFFFFFF00u);
    }
    if (n == 2u && (v & 0x8000u) != 0u) {
        return (int32_t)(v | 0xFFFF0000u);
    }
    return (int32_t)v;
}

typedef struct walk_state {
    /* GLOBAL items persist until changed - that is what makes them
     * global, and a walk that reset them per item would mislocate every
     * field after the first. */
    uint16_t usage_page;
    uint8_t  report_size;
    uint8_t  report_count;
    uint8_t  report_id;
    int32_t  logical_min;
    int32_t  logical_max;

    /* LOCAL items are cleared after every MAIN item - the rule that
     * binds usages to the fields that follow them. */
    uint16_t usage[AM_HID_USAGE_QUEUE];
    uint8_t  usage_n;
    uint32_t usage_min;
    uint32_t usage_max;
    bool     have_usage_range;

    uint16_t bit_cursor;      /* position within the INPUT report's data */
    uint8_t  buttons_found;
} walk_state_t;

static void clear_local(walk_state_t *w)
{
    w->usage_n          = 0u;
    w->usage_min        = 0u;
    w->usage_max        = 0u;
    w->have_usage_range = false;
}

/*
 * The usage that applies to field `i` of a run: either the i-th queued
 * usage, or usage_min + i when the descriptor declared a RANGE - which
 * is how button arrays are normally written. When neither is present
 * the field is anonymous padding and matches nothing.
 */
static bool field_usage(const walk_state_t *w, uint8_t i, uint32_t *out)
{
    if (i < w->usage_n) {
        *out = w->usage[i];
        return true;
    }
    if (w->have_usage_range && (w->usage_min + i) <= w->usage_max) {
        *out = w->usage_min + i;
        return true;
    }
    /* A single usage before a multi-field run applies to all of them. */
    if (w->usage_n == 1u) {
        *out = w->usage[0];
        return true;
    }
    return false;
}

static void take_input(walk_state_t *w, am_pad_map_t *out)
{
    uint8_t i;

    for (i = 0u; i < w->report_count; i++) {
        uint32_t usage = 0u;
        uint16_t off   = (uint16_t)(w->bit_cursor + (uint16_t)i * w->report_size);

        if (!field_usage(w, i, &usage)) {
            continue;                     /* padding: no usage, no meaning */
        }

        if (w->usage_page == AM_HID_PAGE_DESKTOP
            && usage == AM_HID_USAGE_HAT_SWITCH
            && !out->hat.found) {
            out->hat.bit_offset = off;
            out->hat.bit_size   = w->report_size;
            out->hat.found      = true;
            /*
             * READ, never assumed (D5). A hat is commonly 0..7 and
             * sometimes 1..8; assuming the base rotates every direction
             * by one, on some devices only.
             */
            out->hat_logical_min = w->logical_min;
            out->hat_logical_max = w->logical_max;
        } else if (w->usage_page == AM_HID_PAGE_DESKTOP
                   && usage == AM_HID_USAGE_X && !out->axis_x.found) {
            out->axis_x.bit_offset = off;
            out->axis_x.bit_size   = w->report_size;
            out->axis_x.found      = true;
            out->x_logical_min     = w->logical_min;   /* read, never assumed */
            out->x_logical_max     = w->logical_max;
        } else if (w->usage_page == AM_HID_PAGE_DESKTOP
                   && usage == AM_HID_USAGE_Y && !out->axis_y.found) {
            out->axis_y.bit_offset = off;
            out->axis_y.bit_size   = w->report_size;
            out->axis_y.found      = true;
            out->y_logical_min     = w->logical_min;
            out->y_logical_max     = w->logical_max;
        } else if (w->usage_page == AM_HID_PAGE_BUTTON
                   && w->buttons_found < 2u) {
            out->button[w->buttons_found].bit_offset = off;
            out->button[w->buttons_found].bit_size   = w->report_size;
            out->button[w->buttons_found].found      = true;
            w->buttons_found++;
        }
    }

    /* Only an INPUT item occupies space in the input report. */
    w->bit_cursor = (uint16_t)(w->bit_cursor
                               + (uint16_t)w->report_size * (uint16_t)w->report_count);
}

bool am_hid_descriptor_walk(const uint8_t *desc, uint16_t len,
                            am_pad_map_t *out)
{
    walk_state_t w;
    uint8_t      i;

    if (desc == (void *)0 || out == (void *)0) {
        return false;
    }

    /* Zero both structures by hand: freestanding, no string.h. */
    for (i = 0u; i < (uint8_t)sizeof(w); i++) {
        ((uint8_t *)&w)[i] = 0u;
    }
    out->ok              = false;
    out->report_id       = 0u;
    out->hat.bit_offset  = 0u;
    out->hat.bit_size    = 0u;
    out->hat.found       = false;
    out->hat_logical_min = 0;
    out->hat_logical_max = 0;
    out->button[0].bit_offset = 0u;
    out->button[0].bit_size   = 0u;
    out->button[0].found      = false;
    out->button[1].bit_offset = 0u;
    out->button[1].bit_size   = 0u;
    out->button[1].found      = false;
    out->axis_x.bit_offset = 0u;
    out->axis_x.bit_size   = 0u;
    out->axis_x.found      = false;
    out->x_logical_min     = 0;
    out->x_logical_max     = 0;
    out->axis_y.bit_offset = 0u;
    out->axis_y.bit_size   = 0u;
    out->axis_y.found      = false;
    out->y_logical_min     = 0;
    out->y_logical_max     = 0;

    while (len >= 1u) {
        uint8_t  prefix = *desc++;
        uint8_t  tag    = (uint8_t)(prefix >> 4);
        uint8_t  type   = (uint8_t)((prefix >> 2) & 0x03u);
        uint8_t  dlen   = item_data_len((uint8_t)(prefix & 0x03u));

        len--;
        if (dlen > len) {
            break;               /* truncated item: stop, never read past */
        }

        switch (type) {
        case AM_RI_TYPE_GLOBAL:
            switch (tag) {
            case AM_RI_GLOBAL_USAGE_PAGE:
                w.usage_page = (uint16_t)item_data(desc, dlen);
                break;
            case AM_RI_GLOBAL_LOGICAL_MIN:
                w.logical_min = item_data_signed(desc, dlen);
                break;
            case AM_RI_GLOBAL_LOGICAL_MAX:
                w.logical_max = item_data_signed(desc, dlen);
                break;
            case AM_RI_GLOBAL_REPORT_SIZE:
                w.report_size = (uint8_t)item_data(desc, dlen);
                break;
            case AM_RI_GLOBAL_REPORT_COUNT:
                w.report_count = (uint8_t)item_data(desc, dlen);
                break;
            case AM_RI_GLOBAL_REPORT_ID:
                /*
                 * A new report id starts a new report, so the bit
                 * cursor restarts. The id itself travels as the
                 * report's first byte, which the extractor accounts
                 * for - not this walk, whose offsets are within the
                 * DATA.
                 */
                w.report_id   = (uint8_t)item_data(desc, dlen);
                w.bit_cursor  = 0u;
                out->report_id = w.report_id;
                break;
            default:
                break;
            }
            break;

        case AM_RI_TYPE_LOCAL:
            switch (tag) {
            case AM_RI_LOCAL_USAGE:
                if (w.usage_n < AM_HID_USAGE_QUEUE) {
                    w.usage[w.usage_n++] = (uint16_t)item_data(desc, dlen);
                }
                break;
            case AM_RI_LOCAL_USAGE_MIN:
                w.usage_min        = item_data(desc, dlen);
                w.have_usage_range = true;
                break;
            case AM_RI_LOCAL_USAGE_MAX:
                w.usage_max        = item_data(desc, dlen);
                w.have_usage_range = true;
                break;
            default:
                break;
            }
            break;

        case AM_RI_TYPE_MAIN:
            if (tag == AM_RI_MAIN_INPUT) {
                take_input(&w, out);
            }
            /*
             * OUTPUT and FEATURE occupy no space in the INPUT report,
             * so the cursor does not move for them. COLLECTION and its
             * end carry no fields either. All of them clear the local
             * state, which is the rule that keeps usages bound to the
             * item that follows them.
             */
            clear_local(&w);
            break;

        default:
            break;                /* reserved type: skip its data */
        }

        desc += dlen;
        len  -= dlen;
    }

    /* C-PAD1 as extended (2026-10-03): directions from a hat OR from an
     * X/Y axis pair; two buttons either way. */
    out->ok = (out->hat.found || (out->axis_x.found && out->axis_y.found))
              && out->button[0].found && out->button[1].found;
    return out->ok;
}
