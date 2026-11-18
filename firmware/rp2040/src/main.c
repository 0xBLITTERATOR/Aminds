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
#include "am_hostmap.h"      /* R0564: usage -> host function (F12 -> MENU) */
#include "am_hid_mount.h"
#include "am_mouse_report.h"
#include "am_hid_descriptor.h"
#include "am_pad_report.h"
#include "am_pad_quirk.h"
#include "host/usbh_pvt.h"   /* R0472 C-PAD3: the application-driver hook */

static am_kbd_mcu_t    g_mcu;
static am_packetizer_t g_pk;
static am_hid_report_t g_hid;   /* the previous boot report, for edge detection */
static am_hid_mount_t  g_mount; /* which interfaces are keyboards (see am_hid_mount.h) */

/*
 * R0473 - the pointing device. A SECOND INSTANCE of the same tracker,
 * not a second module: am_hid_mount.c holds no notion of a keyboard at
 * all, only (dev, instance) slots and the two presence edges, so the
 * class lives in WHICH instance a caller adds to.
 *
 * That separation is the release's main safeguard, not a tidiness: one
 * shared tracker would make unplugging a mouse emit the KEYBOARD's
 * STATUS detached, and the Pi releases every held key on that - the
 * R0424 defect Francesco found on the board on 2026-09-03.
 */
static am_hid_mount_t   g_mouse_mount;
static am_mouse_report_t g_mouse;

/*
 * R0472 - the switch device. A THIRD instance of the same tracker, on
 * the precedent the mouse set: am_hid_mount_t carries no device class,
 * so a class costs one variable and no edit to a tested file. Keeping
 * the three separate is what stops a pad's unplug from touching the
 * keyboard's presence, which the Pi answers by releasing every held key.
 */
static am_hid_mount_t  g_pad_mount;
static am_pad_map_t    g_pad_map;
static uint8_t         g_pad_sw;
static uint32_t          g_ptr_next_floor_ms;
static uint32_t          g_ptr_next_status_ms;

/* The HID-usage -> Amiga-raw table, built once at init. ISO is the
 * default physical form factor (the Amiga's own keymap.library still
 * does the LANGUAGE layout downstream, per am_keymap.h's design note);
 * flip to AM_KEYMAP_ANSI here if the attached USB keyboard is ANSI. */
#define KBD_FORM_FACTOR AM_KEYMAP_ISO
static uint8_t g_keymap[256];

/* R0564 (ADR-0086 D1.1): the usage -> host function table, built once at
 * init beside the keymap, and the host-edge sink passed at the feed call
 * (spec G1-2). The rules live in the host-tested modules; this is wiring. */
static uint8_t g_hostmap[256];

/* --- the sinks --------------------------------------------------------- */
static void uart_tx(void *ctx, uint8_t byte)  { (void)ctx; uart_putc_raw(uart0, byte); }
static void mcu_emit(void *ctx, am_kbd_out_t out) { (void)ctx; am_packetizer_send(&g_pk, out); }
/* R0473: the pointing converter's sink - the SAME packetizer, so both
 * families share one SEQ stream, which is what the Pi's gap rule
 * assumes. */
static void ptr_emit(void *ctx, uint8_t type, uint8_t arg)
{
    am_kbd_out_t out;
    (void)ctx;
    out.type = type;
    out.arg  = arg;
    am_packetizer_send(&g_pk, out);
}
static void ptr_dev_status(bool attached)
{
    ptr_emit(NULL, AM_PKT_DEV_STATUS,
             (uint8_t)(attached ? AM_PKT_DEV_ATTACHED : 0x00u));
}

/* R0472: the switch device's own presence, ARG bit 1 set. */
static void pad_dev_status(bool attached)
{
    ptr_emit(NULL, AM_PKT_DEV_STATUS,
             (uint8_t)(AM_PKT_DEV_SWITCH
                       | (uint8_t)(attached ? AM_PKT_DEV_ATTACHED : 0x00u)));
}

/*
 * A REFUSED DEVICE MUST NOT BE SILENT. Nothing happening is how R0470's
 * third sitting read as a dead wire for three sittings. The refusal
 * travels on reserved bit 2 of DEV_STATUS, which the ratified amendment
 * reserves and which a receiver IGNORES - so this is forward-compatible
 * by the contract's own rule.
 *
 * HONEST LIMIT (R-PAD1): the Pi ignores it today, so the information is
 * in a capture and not yet on a status line. Making it visible to a
 * person needs a consumer, and that is another release's work.
 */
#define AM_PKT_DEV_UNSUPPORTED 0x04u
static void pad_dev_unsupported(void)
{
    ptr_emit(NULL, AM_PKT_DEV_STATUS,
             (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_UNSUPPORTED));
}

/* --- R0472, convention C-PAD3: the Competition Pro's own driver ---------- */
/*
 * WHY (am_pad_quirk.h has the full record): the Speedlink Competition Pro
 * (0079:181c) drops off the bus when asked for its HID report descriptor,
 * and TinyUSB's HID host always asks. TinyUSB 0.18 lets the application
 * supply class drivers that are tried BEFORE the built-in ones
 * (usbh_app_driver_get_cb, usbh_pvt.h); this one claims ONLY that VID:PID
 * and never sends the request: it opens the interrupt IN endpoint, and the
 * descriptor walked is the one stored in am_pad_quirk.c, read from the same
 * device on a PC. Every other device returns false from open() and reaches
 * TinyUSB's own HID driver exactly as before. The reports go through the
 * same am_pad_report_to_sw and the same SW_STATE / DEV_STATUS packets as any
 * pad. Nothing here prints except in the diagnostic build.
 */
static am_pad_map_t g_cpro_map;
static bool         g_cpro_map_ok;
static struct {
    bool     active;
    uint8_t  daddr;
    uint8_t  ep_in;
    uint16_t ep_size;
    uint8_t  sw;
#if AMINDS_TUSB_LOG
    uint32_t reports;
#endif
} g_cpro;
CFG_TUH_MEM_SECTION CFG_TUH_MEM_ALIGN static uint8_t g_cpro_buf[64];

static bool cpro_arm(void)
{
    uint16_t n = g_cpro.ep_size < sizeof(g_cpro_buf) ? g_cpro.ep_size : (uint16_t)sizeof(g_cpro_buf);
    if (!usbh_edpt_claim(g_cpro.daddr, g_cpro.ep_in)) {
        return false;
    }
    if (!usbh_edpt_xfer(g_cpro.daddr, g_cpro.ep_in, g_cpro_buf, n)) {
        (void)usbh_edpt_release(g_cpro.daddr, g_cpro.ep_in);
        return false;
    }
    return true;
}

static bool cpro_init(void)   { g_cpro.active = false; return true; }
static bool cpro_deinit(void) { return true; }

static bool cpro_open(uint8_t rhport, uint8_t daddr,
                      tusb_desc_interface_t const *itf, uint16_t max_len)
{
    uint16_t vid = 0u, pid = 0u;
    uint8_t const *p = (uint8_t const *)itf;
    uint8_t const *end = p + max_len;
    (void)rhport;

    if (!g_cpro_map_ok || g_cpro.active
        || itf->bInterfaceClass != TUSB_CLASS_HID
        || !tuh_vid_pid_get(daddr, &vid, &pid) || !am_pad_quirk_cpro(vid, pid)) {
        return false;                    /* not this device: TinyUSB's HID driver */
    }
    for (p = tu_desc_next(p); p < end; p = tu_desc_next(p)) {
        if (tu_desc_type(p) == TUSB_DESC_ENDPOINT) {
            tusb_desc_endpoint_t const *ep = (tusb_desc_endpoint_t const *)p;
            if (tu_edpt_dir(ep->bEndpointAddress) == TUSB_DIR_IN
                && ep->bmAttributes.xfer == TUSB_XFER_INTERRUPT) {
                if (!tuh_edpt_open(daddr, ep)) {
                    return false;
                }
                g_cpro.ep_in   = ep->bEndpointAddress;
                g_cpro.ep_size = tu_edpt_packet_size(ep);
                g_cpro.daddr   = daddr;
                g_cpro.active  = true;
                g_cpro.sw      = 0u;
#if AMINDS_TUSB_LOG
                g_cpro.reports = 0u;
                printf("[DIAG] C-PAD3: Competition Pro claimed, addr=%u ep_in=%02x size=%u - no report descriptor request\r\n",
                       (unsigned)daddr, (unsigned)g_cpro.ep_in, (unsigned)g_cpro.ep_size);
#endif
                return true;
            }
        }
    }
    return false;
}

static bool cpro_set_config(uint8_t daddr, uint8_t itf_num)
{
    if (!g_cpro.active || daddr != g_cpro.daddr) {
        return false;
    }
    pad_dev_status(true);                        /* DEV_STATUS attached */
    usbh_driver_set_config_complete(daddr, itf_num);
#if AMINDS_TUSB_LOG
    printf("[DIAG] C-PAD3: configured, reading reports\r\n");
#endif
    (void)cpro_arm();
    return true;
}

static bool cpro_xfer_cb(uint8_t daddr, uint8_t ep_addr, xfer_result_t result, uint32_t xferred)
{
    if (!g_cpro.active || daddr != g_cpro.daddr || ep_addr != g_cpro.ep_in) {
        return false;
    }
    if (result == XFER_RESULT_SUCCESS) {
        uint8_t sw = am_pad_report_to_sw(&g_cpro_map, g_cpro_buf, (uint16_t)xferred);
#if AMINDS_TUSB_LOG
        if (g_cpro.reports++ < 3u) {
            printf("[DIAG] C-PAD3: report %lu, %lu bytes, sw=%02x\r\n",
                   (unsigned long)g_cpro.reports, (unsigned long)xferred, (unsigned)sw);
        }
#endif
        if (sw != g_cpro.sw) {
            g_cpro.sw = sw;
            ptr_emit(NULL, AM_PKT_SW_STATE, sw);
        }
    }
    (void)cpro_arm();                            /* ask for the next report */
    return true;
}

static void cpro_close(uint8_t daddr)
{
    if (g_cpro.active && daddr == g_cpro.daddr) {
        g_cpro.active = false;
        g_cpro.sw = 0u;
        pad_dev_status(false);
#if AMINDS_TUSB_LOG
        printf("[DIAG] C-PAD3: closed\r\n");
#endif
    }
}

static usbh_class_driver_t const g_app_drivers[] = {
    {
        .name       = "AM_CPRO",
        .init       = cpro_init,
        .deinit     = cpro_deinit,
        .open       = cpro_open,
        .set_config = cpro_set_config,
        .xfer_cb    = cpro_xfer_cb,
        .close      = cpro_close,
    },
};

usbh_class_driver_t const *usbh_app_driver_get_cb(uint8_t *driver_count)
{
    *driver_count = (uint8_t)TU_ARRAY_SIZE(g_app_drivers);
    return g_app_drivers;
}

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

/* R0564 (ADR-0086 D1.1): F12's edge, never a key of the guest. */
static void hid_host_edge(void *ctx, uint8_t fn, bool down) { (void)ctx; am_kbd_mcu_host(&g_mcu, fn, down); }
static const am_hid_host_sink_t g_host_sink = { g_hostmap, hid_host_edge, NULL };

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
    /* R0472: `desc` is no longer discarded - it is how a pad is read. */

    uint8_t proto = tuh_hid_interface_protocol(dev_addr, instance);
#if AMINDS_TUSB_LOG
    printf("[DIAG] HID mount: addr=%u instance=%u protocol=%u report_desc=%u bytes\r\n",
           (unsigned)dev_addr, (unsigned)instance, (unsigned)proto, (unsigned)len);
#endif

    if (proto == HID_ITF_PROTOCOL_KEYBOARD) {
        if (am_hid_mount_add(&g_mount, dev_addr, instance)) {
            am_hid_report_init(&g_hid);          /* nothing held yet */
            am_kbd_mcu_attached(&g_mcu);         /* STATUS attached, once */
        }
    } else if (proto == HID_ITF_PROTOCOL_MOUSE) {
        /*
         * R0473. The device is ALREADY in boot protocol - hid_host.h:
         * "Device will be initialized in Boot protocol for simplicity" -
         * so this call confirms a state rather than establishing one.
         * It is here to state the assumption in the code instead of
         * resting on an SDK default a future version could change
         * silently (Sec 7.2), and it therefore needs no completion
         * callback and creates no sequencing hazard.
         */
        (void)tuh_hid_set_protocol(dev_addr, instance, HID_PROTOCOL_BOOT);
        if (am_hid_mount_add(&g_mouse_mount, dev_addr, instance)) {
            am_mouse_report_init(&g_mouse);
            ptr_dev_status(true);                /* DEV_STATUS attached, once */
        }
    } else {
        /*
         * R0472 - HID_ITF_PROTOCOL_NONE, which is what a gamepad or a
         * joystick enumerates as: the USB boot protocols cover only
         * keyboards and mice. So NO set_protocol call here, that being
         * supported only for a boot interface - R0473's refusal of this
         * branch was correct, and what changes is that the DESCRIPTOR is
         * now read instead of discarded.
         */
        if (am_hid_descriptor_walk(desc, len, &g_pad_map)) {
            if (am_hid_mount_add(&g_pad_mount, dev_addr, instance)) {
                g_pad_sw = 0u;
                pad_dev_status(true);
            }
        } else {
            pad_dev_unsupported();
            return;   /* no reports requested: nothing here can be parsed */
        }
    }
    tuh_hid_receive_report(dev_addr, instance);
}

void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance)
{
    if (am_hid_mount_remove(&g_mount, dev_addr, instance)) {
        am_hid_report_init(&g_hid);              /* forget what was held */
        am_kbd_mcu_detached(&g_mcu);             /* STATUS detached, once */
    }
    /* R0473: a separate tracker, so a mouse unplug reaches ONLY this. */
    if (am_hid_mount_remove(&g_mouse_mount, dev_addr, instance)) {
        am_mouse_report_init(&g_mouse);
        ptr_dev_status(false);
    }
    if (am_hid_mount_remove(&g_pad_mount, dev_addr, instance)) {
        g_pad_sw = 0u;
        pad_dev_status(false);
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
        am_hid_report_feed(&g_hid, report, len, g_keymap, hid_key_edge, NULL, &g_host_sink);
    } else if (am_hid_mount_has(&g_mouse_mount, dev_addr, instance)) {
        am_mouse_report_feed(&g_mouse, report, len, ptr_emit, NULL);
    } else if (am_hid_mount_has(&g_pad_mount, dev_addr, instance)) {
        /* R0472: absolute state, so it is sent only when it CHANGES -
         * the link is shared with two other families at about 21.7 %
         * duty already. */
        uint8_t sw = am_pad_report_to_sw(&g_pad_map, report, len);
        if (sw != g_pad_sw) {
            g_pad_sw = sw;
            ptr_emit(NULL, AM_PKT_SW_STATE, sw);
        }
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

/*
 * R0473 - the two timed obligations, and the timebase they introduce.
 *
 * This firmware read no clock before now: main() was tuh_task() in a
 * bare loop. Both obligations below need one, and the source is the
 * SDK's own to_ms_since_boot(get_absolute_time()).
 *
 * THAT IS A CHANGE FROM THIS RELEASE'S OWN SPECIFICATION, made by the
 * compiler rather than by preference. Gate 1 chose board_millis() on the
 * grounds that tinyusb_board is already linked, so it would cost no new
 * dependency. Building the image disproved the premise: board_millis is
 * declared in bsp/board_api.h, whose include path comes from the
 * tinyusb_bsp interface target, and the build failed with an implicit
 * declaration. The SDK route needs NO new header and NO new link -
 * pico/stdlib.h, already included here, includes pico/time.h at its
 * line 12 - so it is smaller by exactly the measure Gate 1 was using.
 *
 *   - THE FLOOR (A1.2(16)): a sample at least every 8 ms while a
 *     pointing device is attached, moving or still. Its purpose is
 *     upstream: the Pi's gap rule and its button recovery both need
 *     samples to arrive when nothing moves.
 *   - THE REPEAT (A1.2(13)): DEV_STATUS attached re-sent once per
 *     second, which is what makes a LOST attach self-heal within a
 *     second instead of needing a recovery rule.
 *
 * NEITHER IS SENT FROM A USB CALLBACK. main.c's own header records why:
 * the supplied proposal called tuh_task() from inside a report callback,
 * re-entering the USB stack. This runs in the loop, and calls no USB
 * routine.
 */
#define AM_PTR_FLOOR_MS    8u
#define AM_PTR_STATUS_MS   1000u

static void ptr_service(uint32_t now_ms)
{
    if (am_hid_mount_count(&g_mouse_mount) == 0u) {
        return;                                  /* nothing attached */
    }
    if ((int32_t)(now_ms - g_ptr_next_floor_ms) >= 0) {
        g_ptr_next_floor_ms = now_ms + AM_PTR_FLOOR_MS;
        am_mouse_report_floor(&g_mouse, ptr_emit, NULL);
    }
    if ((int32_t)(now_ms - g_ptr_next_status_ms) >= 0) {
        g_ptr_next_status_ms = now_ms + AM_PTR_STATUS_MS;
        ptr_dev_status(true);
    }
}

#if AMINDS_TUSB_LOG
/* R0472 Gate 4 diagnostic build only (CMake AMINDS_TUSB_LOG): name every
 * device TinyUSB finishes enumerating, beside TinyUSB's own log on UART1,
 * so a capture shows how far a device got. Never in the image of record. */
void tuh_mount_cb(uint8_t dev_addr)
{
    uint16_t vid = 0u, pid = 0u;
    (void)tuh_vid_pid_get(dev_addr, &vid, &pid);
    printf("[DIAG] device mounted: addr=%u vid=%04x pid=%04x\r\n",
           (unsigned)dev_addr, (unsigned)vid, (unsigned)pid);
}

void tuh_umount_cb(uint8_t dev_addr)
{
    printf("[DIAG] device unmounted: addr=%u\r\n", (unsigned)dev_addr);
}
#endif

int main(void)
{
#if AMINDS_TUSB_LOG
    stdio_init_all();                            /* UART1 GP4 in this build only */
    printf("\r\n=== aminds_kbd DIAG: TinyUSB log level 2 on UART1 GP4, 115200 8N1 ===\r\n");
#endif
    uart_init(uart0, 115200);                    /* packet contract §1 */
    gpio_set_function(AM_UART_TX_PIN, GPIO_FUNC_UART);
    uart_set_format(uart0, 8, 1, UART_PARITY_NONE);   /* 8N1, contract §1 */
    uart_set_fifo_enabled(uart0, true);
    am_keymap_build(g_keymap, KBD_FORM_FACTOR);  /* HID->Amiga table, once */
    am_hostmap_build(g_hostmap);                 /* R0564: HID->host function table, once */
    am_hid_report_init(&g_hid);                  /* nothing held at power-on */
    am_hid_mount_init(&g_mount);                 /* no keyboard interfaces yet */
    am_hid_mount_init(&g_mouse_mount);           /* R0473: nor pointing ones */
    am_hid_mount_init(&g_pad_mount);             /* R0472: nor switch ones */
    am_mouse_report_init(&g_mouse);
    g_cpro_map_ok = am_hid_descriptor_walk(am_pad_quirk_cpro_desc,           /* R0472 C-PAD3 */
                                           (uint16_t)AM_PAD_QUIRK_CPRO_DESC_LEN, &g_cpro_map);
    am_packetizer_init(&g_pk, uart_tx, NULL);
    am_kbd_mcu_init(&g_mcu, mcu_emit, NULL);
    tusb_init();

    for (;;) {
        tuh_task();                              /* the ONLY tuh_task() call */
        ptr_service(to_ms_since_boot(get_absolute_time()));  /* R0473 */
    }
    return 0;
}
