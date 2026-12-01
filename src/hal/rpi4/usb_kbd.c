/*
 * usb_kbd.c - R0573 (ADR-0093 D1-D7, D10-D11; ADR-0090 Amendment A3; both RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)";
 * releases/R0573_USB_Keyboard/specs/usb_keyboard.md revision 5, section 6): THE VIRTUAL KEYBOARD MCU on core 3 - the glue that runs the keyboard's six
 * portable units (src/hal/usbhid/, unchanged) on a boot keyboard's reports and hands their 5-byte frames to core 0 on the virtual wire (kbw).
 * Built only with AMINDS_USB_KBD (macro AM_CORES_USB_KBD), in the K RANGE of ADR-0090 A3 (rules K1-K9, checked on the linked ELF):
 * no static storage (K4: every datum is in usbh_state.kb), the four callbacks' addresses formed once, in usbh_kbd_init (K3), no call but the
 * glue's, the four unit objects' and the closed list of K1 (usbh_log, usbh_job_push, usbh_job_queued, usbh_pipe_arm, usbh_buf8, usbh_dead).
 * Core 3 calls no function of the port, a model, a seam, the menu or the bridge (KB-5.5): its only output toward the guest is the wire.
 * Every extern function of the file is named usbh_kbd_* (KB-2).
 */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "usb_host.h"
#include "usb_cells.h"
#include "aminds/am_packet.h"

#define S usbh_state
#define K S.kb

#define KB_WORST_BYTES 100u             /* KB-6.7: the worst report is 20 frames = 100 bytes; a keyboard pipe is armed only with this much room (KB-6.9) */

static void usbh_kbd_cb_key(void *ctx, uint8_t code, bool down)
{
    (void)ctx;
    am_kbd_mcu_key(&K.mcu, code, down);
    K.kb[KB_EDGE]++;
}

static void usbh_kbd_cb_host(void *ctx, uint8_t fn, bool down)
{
    (void)ctx;
    am_kbd_mcu_host(&K.mcu, fn, down);
    K.kb[KB_EDGE]++;
}

static void usbh_kbd_cb_emit(void *ctx, am_kbd_out_t out)
{
    (void)ctx;
    am_packetizer_send(&K.pk, out);
}

/* the packetizer's byte sink: append to the stage; a byte beyond the array is NOT stored (KB-6.5: it sets stage_over and does nothing else) */
static void usbh_kbd_cb_tx(void *ctx, uint8_t byte)
{
    (void)ctx;
    if (K.stage_n >= (uint32_t)sizeof K.stage) {
        K.stage_over = 1u;
        return;
    }
    K.stage[K.stage_n] = byte;
    K.stage_n++;
    if (K.stage_n % AM_PKT_LEN == 0u) {
        K.stage_fr++;
    }
}

/* KB-4.5, KB-6.2: called once by core 3 after it reads ctl.start == 1 and before its first poll */
void usbh_kbd_init(void)
{
    uint32_t m = __atomic_load_n(&S.cells->kbt.magic, __ATOMIC_ACQUIRE);

    K.enabled = 0u;
    K.stage_n = 0u;
    K.stage_fr = 0u;
    K.stage_over = 0u;
    if (m != USB_KBT_MAGIC) {
        usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_KBT, m, 0u, 0u, 0u, 0u);    /* the glue is disabled: an unwritten table would type the grave key */
        return;
    }
    am_hid_report_init(&K.rep);
    am_hid_mount_init(&K.mnt);
    am_kbd_mcu_init(&K.mcu, usbh_kbd_cb_emit, &K);
    am_packetizer_init(&K.pk, usbh_kbd_cb_tx, &K);
    K.key_fn = usbh_kbd_cb_key;
    K.hostsink.map = S.cells->kbt.hostmap;
    K.hostsink.on_host = usbh_kbd_cb_host;
    K.hostsink.ctx = &K;
    K.led_on = 0u;                      /* "the LED is dark at power-up" (KB-6.2) */
    K.led_sent = 0u;
    K.enabled = 1u;
}

#ifdef AM_CORES_USB_PTR
/* R0574 (MJ-8.3 (1)): the shared publisher, EXTERN, still noinline and still that name (KB-12.5 finds it by name): it publishes the staged group as ONE unit or drops it whole and
 * returns the two counts; it no longer counts kb_fr or kb_drop and no longer resets the keyboard's unit (the keyboard's entry points do that, usbh_kbd_publish_k). kb_wr, the ring's
 * copy of wr shared by every tenant, STAYS here. Two words returned in x0 and x1: no memory, no helper. */
__attribute__((noinline)) usbh_pub_t usbh_kbd_publish(void)
{
    usb_cells_t *c = S.cells;
    uint32_t wr = K.kb[KB_WR];
    uint32_t rd = __atomic_load_n(&c->kbr.rd, __ATOMIC_ACQUIRE);
    uint32_t n = K.stage_n, i, room = USB_KBW_N - (wr - rd);
    usbh_pub_t r;

    r.published = 0u;
    r.dropped = 0u;
    if (n == 0u) {
        return r;
    }
    if (n <= room) {
        for (i = 0u; i < n; i++) {
            c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = K.stage[i];
        }
        __atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELEASE);
        K.kb[KB_WR] = wr + n;
        r.published = K.stage_fr;
    } else {
        r.dropped = K.stage_fr;
    }
    K.stage_n = 0u;
    K.stage_fr = 0u;
    return r;
}

/* MJ-8.3 (2): what KB-6.6 did inside the publisher, done by the keyboard's entry points from the return and AFTER it: the same operations, the same order relative to the stlr, the same counters */
static void usbh_kbd_publish_k(void)
{
    usbh_pub_t p = usbh_kbd_publish();

    K.kb[KB_FR] += p.published;
    if (p.dropped != 0u) {
        K.kb[KB_DROP] += p.dropped;
        am_hid_report_init(&K.rep);
    }
}

/* MJ-8.3 (3): the free bytes of the ring (one ldar of rd, no stlr), for usb_ptr.o's room tests */
uint32_t usbh_kbd_free(void)
{
    return USB_KBW_N - (K.kb[KB_WR] - __atomic_load_n(&S.cells->kbr.rd, __ATOMIC_ACQUIRE));
}

/* MJ-8.3 (3): an overrun stage reset WITHOUT the keyboard's unit (R0573's own guard keeps its inline reset including am_hid_report_init); returns the stage_n the overrun reached, else 0 */
uint32_t usbh_kbd_stage_guard(void)
{
    uint32_t n = 0u;

    if (K.stage_over) {
        n = K.stage_n;
        K.stage_n = 0u;
        K.stage_fr = 0u;
        K.stage_over = 0u;
    }
    return n;
}
#else
/* KB-6.6: the staged group is published as ONE unit, or dropped whole (and the unit's previous report forgotten) */
static __attribute__((noinline)) void usbh_kbd_publish(void)
{
    usb_cells_t *c = S.cells;
    uint32_t wr = K.kb[KB_WR];
    uint32_t rd = __atomic_load_n(&c->kbr.rd, __ATOMIC_ACQUIRE);
    uint32_t n = K.stage_n, i, room = USB_KBW_N - (wr - rd);

    if (n == 0u) {
        return;
    }
    if (n <= room) {
        for (i = 0u; i < n; i++) {
            c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = K.stage[i];
        }
        __atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELEASE);
        K.kb[KB_FR] += K.stage_fr;
        K.kb[KB_WR] = wr + n;
    } else {
        K.kb[KB_DROP] += K.stage_fr;
        am_hid_report_init(&K.rep);
    }
    K.stage_n = 0u;
    K.stage_fr = 0u;
}
#endif

/* the stage guard (KB-6.5): the stage is reset FIRST; the extern entry points then note and die (usbh_kbd_dead never does) */
static uint32_t usbh_kbd_overrun(void)
{
    uint32_t n = K.stage_n;

    K.stage_n = 0u;
    K.stage_fr = 0u;
    K.stage_over = 0u;
    am_hid_report_init(&K.rep);
    return n;
}

static void usbh_kbd_finish(void)
{
    uint32_t n;

    if (K.stage_over) {
        n = usbh_kbd_overrun();
        usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_KBSTAGE, n, 0u, 0u, 0u, 0u);
        usbh_dead(USBH_WHY_KBD);
        return;
    }
#ifdef AM_CORES_USB_PTR
    usbh_kbd_publish_k();                                         /* R0574 (MJ-8.3 (2)): kb_fr, kb_drop and the unit's resync after the shared publisher's return */
#else
    usbh_kbd_publish();
#endif
}

/* KB-8.2: the LED job for every mounted keyboard interface that has none queued; the job reads led_want when it starts */
static void usbh_kbd_led_push(void)
{
    uint32_t w, k;

    for (w = 0u; w < USBH_SLOTS; w++) {
        if (!S.s[w].used) {
            continue;
        }
        for (k = 0u; k < USBH_PIPES; k++) {
            if (S.s[w].p[k].kbd && !usbh_job_queued(J_KBDLED, w, k)) {
                usbh_job_push(J_KBDLED, w, k, 0u);
            }
        }
    }
}

/* KB-6.3: at E16, before the pipes are armed */
void usbh_kbd_mount(uint32_t ws, uint32_t pi)
{
    if (!K.enabled) {
        return;
    }
    if (am_hid_mount_add(&K.mnt, (uint8_t)ws, (uint8_t)pi)) {
        am_hid_report_init(&K.rep);
        am_kbd_mcu_attached(&K.mcu);
    }
    K.kb[KB_MOUNT]++;
    K.led_want = K.mcu.caps_locked ? 1u : 0u;
    if (!usbh_job_queued(J_KBDLED, ws, pi)) {
        usbh_job_push(J_KBDLED, ws, pi, 0u);
    }
    usbh_kbd_finish();
}

/* the unmount itself: no guard (KB-6.5: the guard sits in the extern entry points only; DEAD re-enters here with an empty stage) */
static void usbh_kbd_unmount_one(uint32_t ws, uint32_t pi)
{
    if (!am_hid_mount_has(&K.mnt, (uint8_t)ws, (uint8_t)pi)) {
        return;
    }
    if (am_hid_mount_remove(&K.mnt, (uint8_t)ws, (uint8_t)pi)) {
        am_hid_report_init(&K.rep);
        am_kbd_mcu_detached(&K.mcu);
    }
    K.kb[KB_UNMOUNT]++;
}

/* KB-9.1, KB-9.3 */
void usbh_kbd_unmount(uint32_t ws, uint32_t pi)
{
    if (!K.enabled) {
        return;
    }
    usbh_kbd_unmount_one(ws, pi);
    usbh_kbd_finish();
}

/* KB-6.4: after the count, the length and the civac of the report buffer, BEFORE the pipe's re-arm */
void usbh_kbd_report(uint32_t ws, uint32_t pi, uint32_t len)
{
    uint8_t rep8[AM_HID_REPORT_LEN];
    uint32_t i;

    if (!K.enabled) {
        return;
    }
    if (len != AM_HID_REPORT_LEN) {
        K.kb[KB_SHORT]++;
        return;
    }
    for (i = 0u; i < AM_HID_REPORT_LEN; i++) {                        /* copy, THEN re-arm: the re-armed TD reuses the buffer (KB-6.4 (b), F20) */
        rep8[i] = (uint8_t)usbh_buf8(ws, USBH_BUF_RING(pi) + i);
    }
    if (!am_hid_mount_has(&K.mnt, (uint8_t)ws, (uint8_t)pi)) {
        return;
    }
    K.kb[KB_REP]++;
    am_hid_report_feed(&K.rep, rep8, AM_HID_REPORT_LEN, S.cells->kbt.keymap, K.key_fn, &K, &K.hostsink);
    if ((K.mcu.caps_locked ? 1u : 0u) != K.led_want) {                /* KB-8.2: after each report's feed, not each edge */
        K.led_want = K.mcu.caps_locked ? 1u : 0u;
        usbh_kbd_led_push();
    }
    usbh_kbd_finish();
}

/* KB-9.5: before usbh_dead's own publication; best effort (a frame is published if the ring has room); never calls usbh_dead */
void usbh_kbd_dead(void)
{
    uint32_t w, k;

    if (!K.enabled) {
        return;
    }
    if (K.stage_over) {
        (void)usbh_kbd_overrun();
    }
    for (w = 0u; w < USBH_SLOTS; w++) {
        for (k = 0u; k < USBH_PIPES; k++) {
            if (S.s[w].p[k].kbd) {
                usbh_kbd_unmount_one(w, k);
                S.s[w].p[k].kbd = 0u;
                S.s[w].p[k].held = 0u;
            }
        }
    }
#ifdef AM_CORES_USB_PTR
    usbh_kbd_publish_k();                                         /* R0574 (MJ-8.3 (2)): kb_fr, kb_drop and the unit's resync after the shared publisher's return */
#else
    usbh_kbd_publish();
#endif
}

static uint32_t usbh_kbd_room(void)
{
    return USB_KBW_N - (K.kb[KB_WR] - __atomic_load_n(&S.cells->kbr.rd, __ATOMIC_ACQUIRE));
}

/* KB-6.9: the arm decision at each of the three arm sites; 1 = the caller may arm, 0 = held (no TD outstanding) */
int usbh_kbd_arm_ok(uint32_t ws, uint32_t pi)
{
    usbh_pipe_t *p = &S.s[ws].p[pi];

    if (!p->kbd) {
        return 1;
    }
    if (usbh_kbd_room() >= KB_WORST_BYTES) {
        p->held = 0u;
        return 1;
    }
    if (!p->held) {
        p->held = 1u;
        K.kb[KB_HOLD]++;
    }
    return 0;
}

/* every step of the worker: a held pipe is armed once the ring has room */
void usbh_kbd_hold_poll(void)
{
    uint32_t w, k;

    for (w = 0u; w < USBH_SLOTS; w++) {
        if (!S.s[w].used) {
            continue;
        }
        for (k = 0u; k < USBH_PIPES; k++) {
#ifdef AM_CORES_USB_PTR
            if (S.s[w].p[k].pk != 0u) {
                continue;                                             /* R0574 (MJ-8.2): a mouse or pad pipe is armed by usbh_ptr_hold_poll, by its own kind's need */
            }
#endif
            if (S.s[w].p[k].held && usbh_kbd_room() >= KB_WORST_BYTES) {
                S.s[w].p[k].held = 0u;
                usbh_pipe_arm(w, k);
            }
        }
    }
}

/* the LED report's byte (KB-8.3): bit 1 = Caps Lock; Num Lock, Scroll Lock, Compose, Kana and the constant bits 5-7 are 0 (absolute report) */
uint32_t usbh_kbd_led_byte(void)
{
    return K.led_want ? 0x02u : 0x00u;
}
