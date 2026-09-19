/*
 * am_mouse_report.c - see am_mouse_report.h for the layout's provenance
 * and for why the default CPI is a declared convention.
 *
 * Freestanding: no libc, no allocation, no SDK. Every path below is
 * straight-line or bounded by a constant.
 */
#include "am_mouse_report.h"

void am_mouse_report_init(am_mouse_report_t *r)
{
    if (r == (void *)0) {
        return;
    }
    r->buttons       = 0u;
    r->acc_x         = 0;
    r->acc_y         = 0;
    r->cpi           = (uint16_t)AM_MOUSE_DEFAULT_CPI;
    r->have_previous = false;
}

/*
 * THE CONVERSION, verbatim from A1.2(15) - and this arithmetic has been
 * wrong once already, by a factor of 200: the fifth blind Gate 2 found a
 * cap that would have pinned the mouse at 1.59 in/s against a design
 * point of 32. It is spelled out here and tested with worked numbers.
 *
 *     acc += delta * 200            200 Amiga counts per inch
 *     out  = clamp(acc / cpi, -127, +127)
 *     acc -= out * cpi              THE RESIDUAL - what does not fit
 *     acc  = clamp(acc, +/- 4*127*cpi)        the anti-windup cap
 *
 * THE CAP IS APPLIED TO THE RESIDUAL, after `out` is subtracted (C-8 of
 * the eighth blind review). Both placements are safe; only one is
 * testable, and this is it.
 *
 * WIDTH, so it is not magic: the largest cap is 4*127*1600 = 812,800,
 * which is 2,642x below int32_t's range.
 *
 * The residual is what makes slow motion work at all. At 1000 CPI one
 * reported count is 0.2 Amiga counts, so without carrying the remainder
 * every slow movement would truncate to zero and the pointer would never
 * move until the user swept the mouse.
 */
static int8_t convert(int32_t *acc, int8_t delta, uint16_t cpi)
{
    int32_t out;
    int32_t cap;

    if (cpi == 0u) {
        return 0;          /* never, but a division is never left open */
    }

    *acc += (int32_t)delta * (int32_t)AM_MOUSE_AMIGA_CPI;

    out = *acc / (int32_t)cpi;
    if (out > 127) {
        out = 127;
    } else if (out < -127) {
        out = -127;
    }

    *acc -= out * (int32_t)cpi;

    cap = 4 * 127 * (int32_t)cpi;
    if (*acc > cap) {
        *acc = cap;
    } else if (*acc < -cap) {
        *acc = -cap;
    }

    return (int8_t)out;
}

void am_mouse_report_feed(am_mouse_report_t *r,
                          const uint8_t *report, uint16_t len,
                          am_mouse_out_fn out, void *ctx)
{
    uint8_t buttons;
    int8_t  dx;
    int8_t  dy;

    if (r == (void *)0 || report == (void *)0 || out == (void *)0) {
        return;
    }
    /*
     * A SHORT report is honoured down to three bytes and ignored below
     * that. Three is buttons, x, y - the whole of what Aminds uses; a
     * device sending four or five adds wheel and pan, which are read
     * past and discarded, the OCS controller port having no scroll axis.
     */
    if (len < AM_MOUSE_REPORT_MIN_LEN) {
        return;
    }

    buttons = (uint8_t)(report[0] & AM_MOUSE_BUTTON_MASK);
    dx      = (int8_t)report[1];
    dy      = (int8_t)report[2];

    /*
     * BUTTONS FIRST, and only on a change. `have_previous` is what makes
     * the FIRST report emit its buttons even when they are zero: without
     * it a mouse attached with no button held would never state its
     * button word, and the Pi would be inferring rather than told.
     */
    if (!r->have_previous || buttons != r->buttons) {
        r->buttons       = buttons;
        r->have_previous = true;
        out(ctx, AM_PKT_PTR_BTN, buttons);
    }

    dx = convert(&r->acc_x, dx, r->cpi);
    dy = convert(&r->acc_y, dy, r->cpi);

    /*
     * Zero displacements are not sent. They carry nothing, and the link
     * is shared with the keyboard at roughly 21.7 % duty - an exposure
     * accepted at ratification, not one to enlarge for no payload.
     */
    if (dx != 0) {
        out(ctx, AM_PKT_PTR_DX, (uint8_t)dx);
    }
    if (dy != 0) {
        out(ctx, AM_PKT_PTR_DY, (uint8_t)dy);
    }
}

void am_mouse_report_floor(am_mouse_report_t *r, am_mouse_out_fn out, void *ctx)
{
    if (r == (void *)0 || out == (void *)0) {
        return;
    }
    /*
     * The floor states the BUTTON word and nothing else. No motion is
     * ever synthesised - a lost displacement is a lost fraction of an
     * inch, while an invented one moves the guest's pointer on its own.
     */
    r->have_previous = true;
    out(ctx, AM_PKT_PTR_BTN, r->buttons);
}
