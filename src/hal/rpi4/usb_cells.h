/*
 * usb_cells.h - R0568 (ADR-0090 D6.4, RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; its Amendment A1 RATIFIED
 * 2026-11-24, its Amendment A2 RATIFIED 2026-11-25; releases/R0568_USB_Enumeration/specs/usb_host.md revision 6, 4.3, 5.2, 7.2): THE SHARED BLOCK between core 0 and core 3
 * in a USB-host image, header-only. Included by core 0's usb_boot.c, by smp_usb_ctx.c (the one definition, g_usb_cells), by the four
 * worker units and, under __ASSEMBLER__, by smp_usb_worker.S (the start word's offset and the CNTKCTL_EL1 constants, so the values the
 * .S assembles are the values T-ENC-U checks: Gate 2 N2-4).
 *
 * Each cell is 128-byte aligned and a multiple of 128 bytes, one (writer, reader) pair, no other object on its lines (ADR-0075 D5 as
 * AMENDED by ADR-0090 Amends row 11; the rule restated in ADR-0079 D2.3). Normal Write-Back memory, coherent between the cores: no
 * cache maintenance here (ADR-0090 D6.4). No read-modify-write instruction is used on any cell (U8): the stat seqlock's sequence word is
 * incremented by a plain load and a plain store (ADR-0084 D4.2), the log ring's head and tail are single-writer words, stored with
 * stlr (release) and loaded with ldar (acquire).
 */
#ifndef AMINDS_HAL_RPI4_USB_CELLS_H
#define AMINDS_HAL_RPI4_USB_CELLS_H

/* ---- shared with the assembly ------------------------------------------------------------------------------------------- */
#define USB_CTL_START          0      /* ctl.start is the block's first word: LDAR takes a base register only, [Xn] (Gate 2 C-8) */
/* CNTKCTL_EL1 (DDI 0487 M.d D24.10, D24.10.15; ADR-0090 D5.2; spec 5.2): bits [7:2] := EVNTI 11 (0xb0), EVNTDIR 0, EVNTEN 1 (0x4);
 * bit 17 EVNTIS := 0 (Gate 2 B-1 (a)). The .S clears USB_CNTKCTL_CLR_LO and USB_CNTKCTL_CLR_EVNTIS, then ORs USB_CNTKCTL_SET. */
#define USB_CNTKCTL_CLR_LO     0xfc
#define USB_CNTKCTL_CLR_EVNTIS 0x20000
#define USB_CNTKCTL_SET        0xb4

#ifndef __ASSEMBLER__

#include <stdint.h>
#include <stddef.h>

/* ---- the cells (spec 4.3) ---------------------------------------------------------------------------------------------------- */
#define USB_CELL_ALIGN   128u
#define USB_LOG_N        256u          /* records in the ring (ADR-0090 D6.4: 256 x 32 bytes) */
#define USB_SLOTS        8u            /* worker slots = MaxSlotsEn (ADR-0090 D6.1) [CONV] */
#define USB_ST_START     0u            /* stat.state */
#define USB_ST_RUN       1u
#define USB_ST_DEAD      2u

typedef struct {                       /* writer core 0 before start, reader core 3 */
    uint32_t start;                    /* 0, then 1 (run) or 2 (core 0 failed: never touch the controller); stlr, written last */
    uint32_t w50;                      /* the VL805's configuration word 0x50 after the notify (the TT quirk's selector, D7.6) */
    uint32_t form;                     /* 1 = A, 2 = B */
    uint32_t pad;
    uint64_t xhci_cpu_base;            /* XB: BAR0's CPU address */
    uint64_t bar_size;
    uint8_t  rsv[96];
} usb_ctl_t;

typedef struct {                       /* writer core 3, reader core 0: a seqlock */
    uint32_t seq;                      /* even = stable */
    uint32_t state;                    /* USB_ST_* */
    uint32_t dead_why;                 /* USBH_WHY_* */
    uint32_t polls;
    uint32_t events;
    uint32_t commands;
    uint32_t errors;
    uint32_t lost;
    uint32_t late;
    uint32_t ttq;                      /* TT-quirk waits that reached the 200 us bound */
    uint32_t stk_hw;                   /* the painted stack's high-water mark, bytes */
    uint32_t ndev;
    uint32_t nhub;
    uint32_t xfer[USB_SLOTS];          /* per worker slot; zeroed when the slot is allocated (Gate 2 N-9) */
    uint8_t  slot_id[USB_SLOTS];       /* the xHC's Slot ID per worker slot, 0 = free */
    uint8_t  rsv[384u - 13u * 4u - USB_SLOTS * 4u - USB_SLOTS];
} usb_stat_t;

typedef struct {                       /* one log record, 32 bytes (spec 4.3; the payloads: spec 7.2) */
    uint32_t seq;
    uint32_t t_ms;                     /* ms since core 3's start */
    uint8_t  type;                     /* USBH_REC_* */
    uint8_t  slot;                     /* worker slot, 0xFF none */
    uint16_t a;
    uint32_t b, c, d, e, f;
} usb_rec_t;

typedef struct {                       /* writer core 3, reader core 0 */
    uint32_t head;                     /* records written, mod 2^32; stlr */
    uint8_t  rsv[124];
    usb_rec_t rec[USB_LOG_N];
} usb_logw_t;

typedef struct {                       /* writer core 0, reader core 3 */
    uint32_t tail;                     /* records consumed, mod 2^32; stlr */
    uint8_t  rsv[124];
} usb_logr_t;

typedef struct {
    _Alignas(128) usb_ctl_t  ctl;
    _Alignas(128) usb_stat_t stat;
    _Alignas(128) usb_logw_t logw;
    _Alignas(128) usb_logr_t logr;
} usb_cells_t;

_Static_assert(offsetof(usb_cells_t, ctl) == 0u && offsetof(usb_ctl_t, start) == USB_CTL_START, "R0568: ctl.start at offset 0 (C-8)");
_Static_assert(sizeof(usb_ctl_t) == 128u, "R0568: ctl is 128 bytes");
_Static_assert(offsetof(usb_cells_t, stat) == 128u && sizeof(usb_stat_t) == 384u, "R0568: stat at 128, 384 bytes");
_Static_assert(sizeof(usb_rec_t) == 32u, "R0568: a record is 32 bytes");
_Static_assert(offsetof(usb_cells_t, logw) == 512u && sizeof(usb_logw_t) == 8320u, "R0568: logw at 512, 8,320 bytes");
_Static_assert(offsetof(usb_logw_t, rec) == 128u, "R0568: logw.head in its own 128 bytes");
_Static_assert(offsetof(usb_cells_t, logr) == 8832u && sizeof(usb_logr_t) == 128u, "R0568: logr at 8,832, 128 bytes");
_Static_assert(sizeof(usb_cells_t) == 8960u, "R0568: the block is 8,960 bytes");

/* ---- the record types (spec 7.2) ----------------------------------------------------------------------------------------- */
enum {
    USBH_REC_UP = 1, USBH_REC_UP2, USBH_REC_PSI, USBH_REC_ADDR, USBH_REC_PORT, USBH_REC_DEV, USBH_REC_IF, USBH_REC_HUB,
    USBH_REC_HID, USBH_REC_GONE, USBH_REC_ERR, USBH_REC_NOTE, USBH_REC_DEAD,
    USBH_REC_IFX, USBH_REC_EPST        /* revision 6 (ADR-0090 A2.4): an interface not armed; an armed pipe's Output Endpoint Context */
};
/* DEAD's why (spec 6.12), in that list's order */
enum {
    USBH_WHY_NONE = 0, USBH_WHY_DMA, USBH_WHY_CAPLEN, USBH_WHY_BAR, USBH_WHY_CNR, USBH_WHY_UNREADABLE, USBH_WHY_HCH, USBH_WHY_HCRST,
    USBH_WHY_PAGESIZE, USBH_WHY_SLOTS, USBH_WHY_SPB, USBH_WHY_XECP, USBH_WHY_USB2, USBH_WHY_PSIC, USBH_WHY_MEM, USBH_WHY_RUN,
    USBH_WHY_CMD, USBH_WHY_HSE, USBH_WHY_HCE, USBH_WHY_HALTED, USBH_WHY_GUARD, USBH_WHY_PED, USBH_WHY_N
};
/* port record events (spec 7.2) */
enum { USBH_PEV_CONNECT = 0, USBH_PEV_DISCONNECT, USBH_PEV_RESET, USBH_PEV_ENABLE, USBH_PEV_OC, USBH_PEV_DEBOUNCE };
/* speeds as the records carry them: 0 none, 1 FS, 2 LS, 3 HS, 4 SS (the class; the Slot Context value is sctx) */
enum { USBH_SPD_NONE = 0, USBH_SPD_FS = 1, USBH_SPD_LS = 2, USBH_SPD_HS = 3, USBH_SPD_SS = 4 };
/* gone reasons, err actions, hid kinds, note subjects (spec 7.2) */
enum { USBH_GONE_DETACH = 0, USBH_GONE_ABANDON, USBH_GONE_PARENT };
enum { USBH_ACT_RETRY = 0, USBH_ACT_ABANDON, USBH_ACT_RESET, USBH_ACT_DISARM, USBH_ACT_STALL };
enum { USBH_HID_LEN = 0, USBH_HID_DROPPED, USBH_HID_STALL, USBH_HID_SKIP };
enum {
    USBH_NOTE_TTQ = 0, USBH_NOTE_DEBOUNCE, USBH_NOTE_LATE, USBH_NOTE_ERF, USBH_NOTE_SS, USBH_NOTE_PSIC, USBH_NOTE_DEEP,
    USBH_NOTE_PORT16, USBH_NOTE_CFGLONG, USBH_NOTE_IF3, USBH_NOTE_SPEED, USBH_NOTE_PSI14,
    USBH_NOTE_IFMAX, USBH_NOTE_MPSMAX, USBH_NOTE_CCONN   /* revision 6 (A2.3, A2.1); if3 kept for revision-5 captures, never written */
};
#define USBH_STEP_H   0x100u           /* err step: E<n> = n, H<n> = 0x100 | n, X = 0x200 */
#define USBH_STEP_X   0x200u

#endif /* !__ASSEMBLER__ */
#endif /* AMINDS_HAL_RPI4_USB_CELLS_H */
