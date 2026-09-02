/*
 * main.c - RP2040 keyboard firmware entry and USB HID host wiring
 * (R0424, R-d). SKELETON for the Pico-SDK build; NOT compiled host-side
 * (it needs TinyUSB and the SDK). The logic it wires together -
 * am_kbd_mcu_* and am_packetizer_* - IS host-tested
 * (test_rp2040_firmware). This file is the hardware glue Francesco
 * builds and validates on the device.
 *
 * THE PIPELINE (ADR-0034 D2/D5): USB HID report -> am_keymap (HID usage
 * -> Amiga raw, via a 256-entry table built once at init) ->
 * am_kbd_mcu_key (Caps Lock lock, reset combo) -> am_packetizer_send ->
 * UART TX -> the Pi (R-c). Modifier-byte bits go through
 * am_keymap_modifier() instead of the table (HID keeps modifiers in a
 * separate bitfield, and Right-Ctrl folds onto the Amiga's single Ctrl).
 *
 * THE REENTRANCY BUG THE PLAN FORBIDS: the supplied proposal called
 * tuh_task() from inside its reset path, re-entering the USB stack from
 * within a report callback. R-d MUST NOT carry it, and by construction
 * does not: the reset is just an am_kbd_mcu_key edge that emits a RESET
 * event through the packetizer; nothing in am_kbd_state.c or
 * am_packetizer.c calls tuh_task() or any USB routine. tuh_task() is
 * called ONLY from the main loop below, never from a callback.
 */
#include "pico/stdlib.h"
#include "tusb.h"
#include "am_kbd_state.h"
#include "am_packetizer.h"
#include "am_keymap.h"
#include "am_hid_report.h"
#include "am_hid_mount.h"

static am_kbd_mcu_t    g_mcu;
static am_packetizer_t g_pk;
static am_hid_report_t g_hid;   /* the previous boot report, for edge detection */
static am_hid_mount_t  g_mount; /* which interfaces are keyboards (see am_hid_mount.h) */

/* The HID-usage -> Amiga-raw table, built once at init. ISO is the
 * default physical form factor (the Amiga's own keymap.library still
 * does the LANGUAGE layout downstream, per am_keymap.h's design note);
 * flip to AM_KEYMAP_ANSI here if the attached USB keyboard is ANSI. */
#define KBD_FORM_FACTOR AM_KEYMAP_ISO
static uint8_t g_keymap[256];

/* --- the sinks --------------------------------------------------------- */
static void uart_tx(void *ctx, uint8_t byte)  { (void)ctx; uart_putc_raw(uart0, byte); }
static void mcu_emit(void *ctx, am_kbd_out_t out) { (void)ctx; am_packetizer_send(&g_pk, out); }

/* --- TinyUSB HID host callbacks (SDK) ---------------------------------- */
/* Turning HID's held-key SET into the make/break EDGES the state machine
 * wants is am_hid_report.c's job, not this file's. That is deliberate and
 * it is the repair of a real defect: R0424 left the conversion here, as a
 * comment block inside the one firmware file the project cannot host-test,
 * so the device enumerated and sent STATUS and could never send a
 * keystroke. Francesco found it by trying to validate R0424 on hardware.
 * The logic now has 22 host assertions behind it (test_am_hid_report);
 * what is left here is the call. */

static void hid_key_edge(void *ctx, uint8_t amiga_code, bool down)
{
    (void)ctx;
    am_kbd_mcu_key(&g_mcu, amiga_code, down);
}

/*
 * MOUNT AND UNMOUNT FIRE PER INTERFACE, NOT PER DEVICE, and a USB
 * keyboard routinely presents three: boot keyboard, consumer control
 * (media keys), system control. R0424 announced each one, so Francesco
 * saw three STATUS attached for one keyboard on 2026-09-03 and three
 * STATUS detached for one unplug - and every STATUS detached makes the
 * Pi release all held keys. am_hid_mount.c counts them and reports only
 * the two edges that mean anything; only the boot-keyboard interface is
 * accepted at all, so a media-key report can never reach a parser that
 * would read it as a boot report.
 */
void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance,
                      const uint8_t *desc, uint16_t len)
{
    (void)desc; (void)len;

    if (tuh_hid_interface_protocol(dev_addr, instance)
            != HID_ITF_PROTOCOL_KEYBOARD) {
        return;   /* not a keyboard: no STATUS, and no reports requested */
    }
    if (am_hid_mount_add(&g_mount, dev_addr, instance)) {
        am_hid_report_init(&g_hid);              /* nothing held yet */
        am_kbd_mcu_attached(&g_mcu);             /* STATUS attached, once */
    }
    tuh_hid_receive_report(dev_addr, instance);
}

void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance)
{
    if (am_hid_mount_remove(&g_mount, dev_addr, instance)) {
        am_hid_report_init(&g_hid);              /* forget what was held */
        am_kbd_mcu_detached(&g_mcu);             /* STATUS detached, once */
    }
}

void tuh_hid_report_received_cb(uint8_t dev_addr, uint8_t instance,
                                const uint8_t *report, uint16_t len)
{
    /*
     * A HID boot keyboard report: modifier byte, a reserved byte, then up
     * to six concurrently held keycodes whose ORDER IS NOT SIGNIFICANT.
     * am_hid_report_feed diffs it against the previous one and calls
     * hid_key_edge once per real edge, already translated to an Amiga raw
     * code: the Ctrl fold, the qualifier ordering, the rollover rule and
     * the unmapped-position rule all live there, under test.
     *
     * Caps Lock arrives here as an ordinary key (HID 0x39 -> Amiga 0x62);
     * am_kbd_state.c owns the LOCK toggle, and this file must not.
     *
     * NOTHING below re-enters the USB stack except the final request for
     * the next report, which is what the SDK requires. The reset combo is
     * an am_kbd_mcu_key edge like any other and calls no USB routine -
     * the reentrancy bug this file's header forbids stays forbidden.
     */
    if (am_hid_mount_has(&g_mount, dev_addr, instance)) {
        am_hid_report_feed(&g_hid, report, len, g_keymap, hid_key_edge, NULL);
    }

    tuh_hid_receive_report(dev_addr, instance);  /* ask for the next report */
}

/*
 * The wire. GP0 is uart0's TX; it goes to the Pi's GPIO15 (RXD0), and
 * the link is unidirectional, so GP1 is left alone.
 *
 * WHY THE PIN FUNCTION IS SET EXPLICITLY, and why stdio is not used.
 * `uart_init()` configures the UART peripheral but does NOT mux the
 * GPIO onto it; until 2026-09-03 the only thing muxing GP0 was a side
 * effect of `stdio_init_all()`, which is exactly the kind of behaviour
 * that works until someone changes a build option (Manifest Sec 7.2,
 * No Magic). Worse, stdio on uart0 shares this wire: a single SDK
 * `printf` - or a panic message - would inject bytes into the middle of
 * a 5-byte packet and show up on the Pi as bad_sync climbing. So stdio
 * over UART is off (see CMakeLists.txt) and the mux is stated here.
 */
#define AM_UART_TX_PIN 0u

int main(void)
{
    uart_init(uart0, 115200);                    /* packet contract §1 */
    gpio_set_function(AM_UART_TX_PIN, GPIO_FUNC_UART);
    uart_set_format(uart0, 8, 1, UART_PARITY_NONE);   /* 8N1, contract §1 */
    uart_set_fifo_enabled(uart0, true);
    am_keymap_build(g_keymap, KBD_FORM_FACTOR);  /* HID->Amiga table, once */
    am_hid_report_init(&g_hid);                  /* nothing held at power-on */
    am_hid_mount_init(&g_mount);                 /* no keyboard interfaces yet */
    am_packetizer_init(&g_pk, uart_tx, NULL);
    am_kbd_mcu_init(&g_mcu, mcu_emit, NULL);
    tusb_init();

    for (;;) {
        tuh_task();                              /* the ONLY tuh_task() call */
    }
    return 0;
}
