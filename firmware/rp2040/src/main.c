/*
 * main.c - RP2040 keyboard firmware entry and USB HID host wiring
 * (R0424, R-d). SKELETON for the Pico-SDK build; NOT compiled host-side
 * (it needs TinyUSB and the SDK). The logic it wires together -
 * am_kbd_mcu_* and am_packetizer_* - IS host-tested
 * (test_rp2040_firmware). This file is the hardware glue Francesco
 * builds and validates on the device.
 *
 * THE PIPELINE (ADR-0034 D2/D5): USB HID report -> am_keymap (HID usage
 * -> Amiga raw) -> am_kbd_mcu_key (Caps Lock lock, reset combo) ->
 * am_packetizer_send -> UART TX -> the Pi (R-c).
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

static am_kbd_mcu_t    g_mcu;
static am_packetizer_t g_pk;

/* --- the sinks --------------------------------------------------------- */
static void uart_tx(void *ctx, uint8_t byte)  { (void)ctx; uart_putc_raw(uart0, byte); }
static void mcu_emit(void *ctx, am_kbd_out_t out) { (void)ctx; am_packetizer_send(&g_pk, out); }

/* --- TinyUSB HID host callbacks (SDK) ---------------------------------- */
/* Track the previous report so we can turn HID's held-key SET into the
 * make/break EDGES the state machine wants. (De-duping here is also what
 * keeps a held key from storming the reset path.) */
static uint8_t s_prev[6];

void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance,
                      const uint8_t *desc, uint16_t len)
{
    (void)desc; (void)len;
    am_kbd_mcu_attached(&g_mcu);                 /* STATUS attached, first packet */
    tuh_hid_receive_report(dev_addr, instance);
}

void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance)
{
    (void)dev_addr; (void)instance;
    am_kbd_mcu_detached(&g_mcu);                 /* STATUS detached -> Pi release-all */
}

void tuh_hid_report_received_cb(uint8_t dev_addr, uint8_t instance,
                                const uint8_t *report, uint16_t len)
{
    /* A HID keyboard report: modifiers byte + 6 keycodes. Diff against
     * the previous to emit BREAK for released keys and MAKE for new ones,
     * each mapped HID->Amiga first. (Full diff logic omitted from the
     * skeleton; the point is it produces am_kbd_mcu_key edges and NOTHING
     * re-enters the USB stack.) Modifiers -> Ctrl/Amiga qualifiers.
     */
    /* ... diff report vs s_prev, for each change:
     *        uint8_t amiga = am_keymap_hid_to_amiga(hid_usage);
     *        if (amiga != 0xFFu) am_kbd_mcu_key(&g_mcu, amiga, pressed);
     * ... then remember it: */
    if (len >= sizeof(s_prev) + 2u) { /* copy the 6 keycodes */ }

    tuh_hid_receive_report(dev_addr, instance);  /* ask for the next report */
}

int main(void)
{
    stdio_init_all();
    uart_init(uart0, 115200);                    /* packet contract §1 */
    am_packetizer_init(&g_pk, uart_tx, NULL);
    am_kbd_mcu_init(&g_mcu, mcu_emit, NULL);
    tusb_init();

    for (;;) {
        tuh_task();                              /* the ONLY tuh_task() call */
    }
    return 0;
}
