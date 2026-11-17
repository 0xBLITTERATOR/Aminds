/*
 * am_hid_report.c - the HID boot report -> Amiga key edge conversion.
 * See am_hid_report.h for why this is a separate, host-testable module
 * instead of the comment block it used to be inside main.c.
 *
 * Freestanding: no libc, no allocation, no SDK. Six keys and eight
 * modifier bits mean every loop below is bounded by a constant.
 */
#include "am_hid_report.h"
#include "am_keymap.h"

/* The two HID modifier bits that fold onto the Amiga's single Ctrl. */
#define HID_MOD_LCTRL_BIT 0u
#define HID_MOD_RCTRL_BIT 4u
#define HID_MOD_CTRL_MASK ((1u << HID_MOD_LCTRL_BIT) | (1u << HID_MOD_RCTRL_BIT))

void am_hid_report_init(am_hid_report_t *r)
{
    unsigned i;

    if (r == (void *)0) {
        return;
    }
    r->mods = 0u;
    for (i = 0u; i < AM_HID_KEYS_IN_REPORT; i++) {
        r->keys[i] = AM_HID_USAGE_NONE;
    }
    r->have_previous = false;
}

/* A usage that names a key, as opposed to "nothing" or a rollover error. */
static bool usage_is_key(uint8_t usage)
{
    return usage != AM_HID_USAGE_NONE
        && usage != AM_HID_USAGE_ERR_ROLLOVER
        && usage != AM_HID_USAGE_ERR_POSTFAIL
        && usage != AM_HID_USAGE_ERR_UNDEFINED;
}

static bool set_contains(const uint8_t *set, unsigned n, uint8_t usage)
{
    unsigned i;

    for (i = 0u; i < n; i++) {
        if (set[i] == usage) {
            return true;
        }
    }
    return false;
}

/* Emit one edge if the usage maps to an Amiga key at all. */
static void emit_usage(const uint8_t keymap[256], uint8_t usage, bool down,
                       am_hid_key_fn on_key, void *ctx,
                       const am_hid_host_sink_t *host)
{
    uint8_t amiga;

    if (!usage_is_key(usage)) {
        return;
    }
    amiga = keymap[usage];
    if (amiga == AM_KEY_NONE) {
        /* A key with no Amiga position: not the guest's. R0564 (ADR-0086
         * D1.1): it may still be a HOST function (F12), reported through
         * the optional host sink; otherwise silently not ours, as before. */
        if (host != (void *)0 && host->map != (void *)0
                && host->on_host != (void *)0) {
            uint8_t fn = host->map[usage];
            if (fn != AM_HOST_NONE) {
                host->on_host(host->ctx, fn, down);
            }
        }
        return;
    }
    on_key(ctx, amiga, down);
}

/* The derived Ctrl state: the Amiga's one Ctrl is held if EITHER HID
 * Ctrl bit is set. */
static bool ctrl_held(uint8_t mods)
{
    return (mods & HID_MOD_CTRL_MASK) != 0u;
}

/* Every modifier bit except the two Ctrl bits, which are handled by the
 * fold above and must not also be diffed individually. */
static bool bit_is_plain_modifier(unsigned bit)
{
    return bit != HID_MOD_LCTRL_BIT && bit != HID_MOD_RCTRL_BIT;
}

static void diff_modifiers(uint8_t was, uint8_t now, bool want_down,
                           am_hid_key_fn on_key, void *ctx)
{
    unsigned bit;

    /* The folded Ctrl first, as one key. */
    if (ctrl_held(now) != ctrl_held(was) && ctrl_held(now) == want_down) {
        on_key(ctx, AM_MOD_CTRL, want_down);
    }

    for (bit = 0u; bit < 8u; bit++) {
        bool then_held = ((was >> bit) & 1u) != 0u;
        bool now_held  = ((now >> bit) & 1u) != 0u;
        uint8_t amiga;

        if (!bit_is_plain_modifier(bit) || then_held == now_held
                || now_held != want_down) {
            continue;
        }
        amiga = am_keymap_modifier((uint8_t)bit);
        if (amiga != AM_KEY_NONE) {
            on_key(ctx, amiga, want_down);
        }
    }
}

void am_hid_report_feed(am_hid_report_t *r,
                        const uint8_t *report, uint16_t len,
                        const uint8_t keymap[256],
                        am_hid_key_fn on_key, void *ctx,
                        const am_hid_host_sink_t *host)
{
    uint8_t now_keys[AM_HID_KEYS_IN_REPORT];
    uint8_t now_mods;
    unsigned i;

    if (r == (void *)0 || report == (void *)0 || keymap == (void *)0
            || on_key == (void *)0 || len == 0u) {
        return;
    }

    /* Read the report defensively: anything the report is too short to
     * carry reads as "no key", which releases it rather than keeping a
     * key held forever on a truncated report. */
    now_mods = report[0];
    for (i = 0u; i < AM_HID_KEYS_IN_REPORT; i++) {
        unsigned index = i + 2u;
        now_keys[i] = (index < (unsigned)len) ? report[index]
                                              : AM_HID_USAGE_NONE;
    }

    /*
     * A rollover report says "I cannot tell you what is held". It is not
     * evidence that anything was released, so nothing is diffed from it
     * and the previous report is left standing: the next good report
     * diffs against reality rather than against a fiction. The modifier
     * byte is still trustworthy during a rollover, so it is still
     * diffed - a Ctrl release during a key jam must not be missed.
     */
    if (set_contains(now_keys, AM_HID_KEYS_IN_REPORT,
                     AM_HID_USAGE_ERR_ROLLOVER)) {
        diff_modifiers(r->mods, now_mods, false, on_key, ctx);
        diff_modifiers(r->mods, now_mods, true, on_key, ctx);
        r->mods = now_mods;
        return;
    }

    /* 1. key releases: in the previous set, absent from this one. */
    if (r->have_previous) {
        for (i = 0u; i < AM_HID_KEYS_IN_REPORT; i++) {
            if (!set_contains(now_keys, AM_HID_KEYS_IN_REPORT, r->keys[i])) {
                emit_usage(keymap, r->keys[i], false, on_key, ctx, host);
            }
        }
    }

    /* 2. modifier releases, after the keys they qualified. */
    diff_modifiers(r->mods, now_mods, false, on_key, ctx);

    /* 3. modifier presses, before the keys they qualify. */
    diff_modifiers(r->mods, now_mods, true, on_key, ctx);

    /* 4. key presses: in this set, absent from the previous one. */
    for (i = 0u; i < AM_HID_KEYS_IN_REPORT; i++) {
        if (!r->have_previous
                || !set_contains(r->keys, AM_HID_KEYS_IN_REPORT, now_keys[i])) {
            emit_usage(keymap, now_keys[i], true, on_key, ctx, host);
        }
    }

    r->mods = now_mods;
    for (i = 0u; i < AM_HID_KEYS_IN_REPORT; i++) {
        r->keys[i] = now_keys[i];
    }
    r->have_previous = true;
}
