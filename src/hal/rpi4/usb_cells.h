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
#ifdef AM_CORES_USB_KBD
    uint32_t kb[21];                   /* R0573 (ADR-0093 D15, KB-4.6, KB-13.2): the keyboard glue's counters, same seqlock; [20] = kb_wr */
#ifdef AM_CORES_USB_PTR
    uint32_t pt[29];                   /* R0574 (MJ-4.7, MJ-12.2): the mouse and pad glue's counters, same seqlock */
#ifdef AM_CORES_USB_PAD
#ifdef AM_CORES_USB_PAD2
    uint32_t px[19];                   /* R0578 (ADR-0090 A7.5; TP-7.12): R0576's sixteen words and PX_P2ON, PX_P2OFF, PX_P2SW, APPENDED; same seqlock */
    uint8_t  rsv[384u - 13u * 4u - USB_SLOTS * 4u - USB_SLOTS - 21u * 4u - 29u * 4u - 19u * 4u];
#else
    uint32_t px[16];                   /* R0576 (SPEC OP-11.2, ADR-0090 A5.5): the pad selection's and the pad pool's counters, APPENDED after pt, same seqlock */
    uint8_t  rsv[384u - 13u * 4u - USB_SLOTS * 4u - USB_SLOTS - 21u * 4u - 29u * 4u - 16u * 4u];
#endif
#else
    uint8_t  rsv[384u - 13u * 4u - USB_SLOTS * 4u - USB_SLOTS - 21u * 4u - 29u * 4u];
#endif
#else
    uint8_t  rsv[384u - 13u * 4u - USB_SLOTS * 4u - USB_SLOTS - 21u * 4u];
#endif
#else
    uint8_t  rsv[384u - 13u * 4u - USB_SLOTS * 4u - USB_SLOTS];
#endif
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

#ifdef AM_CORES_USB_KBD
/* R0573 (ADR-0093 D3, ADR-0090 A3; KB-4.1): the virtual wire's cells. Same rules as the log ring's twin above, in the same direction. */
#define USB_KBW_N        512u          /* the wire's bytes (102 whole frames and 2 bytes; KB-4.2) */
#define USB_KBT_MAGIC    0x4B425431u   /* "KBT1" (KB-4.5) */
#define USB_KB_N         21u           /* stat.kb[] words (KB-13.2) */
typedef struct {                       /* writer core 3, reader core 0 */
    uint32_t wr;                       /* bytes written, free-running mod 2^32; stlr after the data stores */
    uint8_t  rsv[124];
    uint8_t  data[USB_KBW_N];
} usb_kbw_t;

typedef struct {                       /* writer core 0, reader core 3 */
    uint32_t rd;                       /* bytes consumed, free-running mod 2^32; stlr after the bytes are read */
    uint8_t  rsv[124];
} usb_kbr_t;

typedef struct {                       /* writer core 0 BEFORE ctl.start, reader core 3 */
    uint32_t magic;                    /* USB_KBT_MAGIC, stlr after keymap[] and hostmap[] */
    uint32_t form;                     /* the keymap's form factor */
    uint8_t  rsv[120];
    uint8_t  keymap[256];
    uint8_t  hostmap[256];
} usb_kbt_t;
#endif

#ifdef AM_CORES_USB_PTR
/* R0574 (MJ-4.2 to MJ-4.5): the pad table, written by core 0 BEFORE ctl.start, read by core 3; the magic is stored last. */
#define USB_PTT_MAGIC    0x50545431u   /* "PTT1" (MJ-4.3) */
#define USB_PT_N         29u           /* stat.pt[] words (MJ-12.2) */
typedef struct {                       /* writer core 0 BEFORE ctl.start, reader core 3 */
    uint32_t magic;                    /* USB_PTT_MAGIC, stlr after state, vid, pid, maplen and map */
    uint32_t state;                    /* 1 the walk of the stored descriptor succeeded, 2 it failed (a defect of the build) */
    uint16_t vid;                      /* the named device's identity, from am_pad_quirk.h (the only copy the worker reads) */
    uint16_t pid;
    uint32_t maplen;                   /* sizeof(am_pad_map_t) as core 0 compiled it */
    uint8_t  map[64];                  /* the bytes of an am_pad_map_t (MJ-4.6: copied byte by byte on core 3) */
    uint8_t  rsv[128u - 16u - 64u];
} usb_ptt_t;
#endif

typedef struct {
    _Alignas(128) usb_ctl_t  ctl;
    _Alignas(128) usb_stat_t stat;
    _Alignas(128) usb_logw_t logw;
    _Alignas(128) usb_logr_t logr;
#ifdef AM_CORES_USB_KBD
    _Alignas(128) usb_kbw_t  kbw;
    _Alignas(128) usb_kbr_t  kbr;
    _Alignas(128) usb_kbt_t  kbt;
#endif
#ifdef AM_CORES_USB_PTR
    _Alignas(128) usb_ptt_t  ptt;
#endif
} usb_cells_t;

_Static_assert(offsetof(usb_cells_t, ctl) == 0u && offsetof(usb_ctl_t, start) == USB_CTL_START, "R0568: ctl.start at offset 0 (C-8)");
_Static_assert(sizeof(usb_ctl_t) == 128u, "R0568: ctl is 128 bytes");
_Static_assert(offsetof(usb_cells_t, stat) == 128u && sizeof(usb_stat_t) == 384u, "R0568: stat at 128, 384 bytes");
_Static_assert(sizeof(usb_rec_t) == 32u, "R0568: a record is 32 bytes");
_Static_assert(offsetof(usb_cells_t, logw) == 512u && sizeof(usb_logw_t) == 8320u, "R0568: logw at 512, 8,320 bytes");
_Static_assert(offsetof(usb_logw_t, rec) == 128u, "R0568: logw.head in its own 128 bytes");
_Static_assert(offsetof(usb_cells_t, logr) == 8832u && sizeof(usb_logr_t) == 128u, "R0568: logr at 8,832, 128 bytes");
#ifdef AM_CORES_USB_KBD
_Static_assert(sizeof(usb_stat_t) == 384u, "R0573: stat stays 384 bytes with kb[21]");
_Static_assert(offsetof(usb_stat_t, kb) == 92u, "R0573: kb follows slot_id at 92");
_Static_assert(offsetof(usb_cells_t, kbw) == 8960u && sizeof(usb_kbw_t) == 128u + USB_KBW_N, "R0573: kbw at 8,960: 128 + 512 bytes (KB-4.1)");
_Static_assert(offsetof(usb_kbw_t, data) == 128u, "R0573: kbw.wr in its own 128 bytes");
_Static_assert(offsetof(usb_cells_t, kbr) == 9600u && sizeof(usb_kbr_t) == 128u, "R0573: kbr at 9,600, 128 bytes");
_Static_assert(offsetof(usb_cells_t, kbt) == 9728u && sizeof(usb_kbt_t) == 128u + 2u * 256u, "R0573: kbt at 9,728: 128 + 2 x 256 bytes");
_Static_assert(offsetof(usb_kbt_t, keymap) == 128u && offsetof(usb_kbt_t, hostmap) == 384u, "R0573: kbt's tables at 128 and 384");
#ifdef AM_CORES_USB_PTR
_Static_assert(sizeof(usb_stat_t) == 384u, "R0574: stat stays 384 bytes with pt[29]");
_Static_assert(offsetof(usb_stat_t, pt) == 92u + 21u * 4u, "R0574: pt follows kb at 176 (MJ-4.7)");
_Static_assert(offsetof(usb_cells_t, ptt) == 10368u && sizeof(usb_ptt_t) == 128u, "R0574: ptt at 10,368, 128 bytes (MJ-4.2)");
_Static_assert(offsetof(usb_ptt_t, state) == 4u && offsetof(usb_ptt_t, vid) == 8u && offsetof(usb_ptt_t, pid) == 10u
               && offsetof(usb_ptt_t, maplen) == 12u && offsetof(usb_ptt_t, map) == 16u, "R0574: ptt's fields (MJ-4.2)");
_Static_assert(sizeof(usb_cells_t) == 10496u, "R0574: the block is 10,496 bytes with the pad table (MJ-4.2)");
#ifdef AM_CORES_USB_PAD
_Static_assert(offsetof(usb_stat_t, px) == 92u + 21u * 4u + 29u * 4u && sizeof(usb_stat_t) == 384u, "R0576: px[16] follows pt at 292, stat stays 384 bytes (OP-11.2)");
#endif
#ifdef AM_CORES_USB_PAD2
_Static_assert(sizeof(((usb_stat_t *)0)->px) == 19u * 4u && offsetof(usb_stat_t, px) + 19u * 4u == 368u && sizeof(usb_stat_t) == 384u,
               "R0578: px[19] at 292 ends at 368, stat stays 384 bytes (TP-7.12)");
#endif
#else
_Static_assert(sizeof(usb_cells_t) == 10368u, "R0573: the block is 10,368 bytes with the wire (KB-4.1)");
#endif
#else
_Static_assert(sizeof(usb_cells_t) == 8960u, "R0568: the block is 8,960 bytes");
#endif

/* ---- the record types (spec 7.2) ----------------------------------------------------------------------------------------- */
enum {
    USBH_REC_UP = 1, USBH_REC_UP2, USBH_REC_PSI, USBH_REC_ADDR, USBH_REC_PORT, USBH_REC_DEV, USBH_REC_IF, USBH_REC_HUB,
    USBH_REC_HID, USBH_REC_GONE, USBH_REC_ERR, USBH_REC_NOTE, USBH_REC_DEAD,
    USBH_REC_IFX, USBH_REC_EPST        /* revision 6 (ADR-0090 A2.4): an interface not armed; an armed pipe's Output Endpoint Context */
#ifdef AM_CORES_USB_PTR
    , USBH_REC_RDESC                   /* R0574 (MJ-9.1, MJ-12.1): 16 bytes of a class 3/0/0 interface's report descriptor, APPENDED */
#ifdef AM_CORES_USB_PAD
    , USBH_REC_PADCLS                  /* R0576 (SPEC OP-11.1): one interface's selection verdict, APPENDED after RDESC; written by usb_enum.c alone */
#endif
#endif
};
/* DEAD's why (spec 6.12), in that list's order */
enum {
    USBH_WHY_NONE = 0, USBH_WHY_DMA, USBH_WHY_CAPLEN, USBH_WHY_BAR, USBH_WHY_CNR, USBH_WHY_UNREADABLE, USBH_WHY_HCH, USBH_WHY_HCRST,
    USBH_WHY_PAGESIZE, USBH_WHY_SLOTS, USBH_WHY_SPB, USBH_WHY_XECP, USBH_WHY_USB2, USBH_WHY_PSIC, USBH_WHY_MEM, USBH_WHY_RUN,
    USBH_WHY_CMD, USBH_WHY_HSE, USBH_WHY_HCE, USBH_WHY_HALTED, USBH_WHY_GUARD, USBH_WHY_PED,
#ifdef AM_CORES_USB_KBD
    USBH_WHY_KBD,                      /* R0573 (KB-6.5): the glue's stage guard; appended before _N */
#ifdef AM_CORES_USB_PTR
    USBH_WHY_PTR,                      /* R0574 (MJ-12.1): the pointing glue's stage guard */
#endif
#endif
    USBH_WHY_N
};
/* port record events (spec 7.2) */
enum { USBH_PEV_CONNECT = 0, USBH_PEV_DISCONNECT, USBH_PEV_RESET, USBH_PEV_ENABLE, USBH_PEV_OC, USBH_PEV_DEBOUNCE };
/* speeds as the records carry them: 0 none, 1 FS, 2 LS, 3 HS, 4 SS (the class; the Slot Context value is sctx) */
enum { USBH_SPD_NONE = 0, USBH_SPD_FS = 1, USBH_SPD_LS = 2, USBH_SPD_HS = 3, USBH_SPD_SS = 4 };
/* gone reasons, err actions, hid kinds, note subjects (spec 7.2) */
enum { USBH_GONE_DETACH = 0, USBH_GONE_ABANDON, USBH_GONE_PARENT };
enum { USBH_ACT_RETRY = 0, USBH_ACT_ABANDON, USBH_ACT_RESET, USBH_ACT_DISARM, USBH_ACT_STALL };
enum { USBH_HID_LEN = 0, USBH_HID_DROPPED, USBH_HID_STALL, USBH_HID_SKIP };
#ifdef AM_CORES_USB_PTR
enum { USBH_HID_NAMED = USBH_HID_SKIP + 1 };   /* R0574 (MJ-7.2, MJ-12.1): the named device's report descriptor is never asked for; printed rd=named; APPENDED */
#endif
enum {
    USBH_NOTE_TTQ = 0, USBH_NOTE_DEBOUNCE, USBH_NOTE_LATE, USBH_NOTE_ERF, USBH_NOTE_SS, USBH_NOTE_PSIC, USBH_NOTE_DEEP,
    USBH_NOTE_PORT16, USBH_NOTE_CFGLONG, USBH_NOTE_IF3, USBH_NOTE_SPEED, USBH_NOTE_PSI14,
    USBH_NOTE_IFMAX, USBH_NOTE_MPSMAX, USBH_NOTE_CCONN   /* revision 6 (A2.3, A2.1); if3 kept for revision-5 captures, never written */
#ifdef AM_CORES_USB_KBD
    , USBH_NOTE_KBT, USBH_NOTE_KBDPROTO, USBH_NOTE_LED, USBH_NOTE_KBSTAGE   /* R0573 (KB-13.1), APPENDED: existing values unchanged */
#ifdef AM_CORES_USB_PTR
    , USBH_NOTE_PTT, USBH_NOTE_PTRPROTO, USBH_NOTE_PTSTAGE                  /* R0574 (MJ-12.1), APPENDED */
#ifdef AM_CORES_USB_PAD2
    , USBH_NOTE_PLAYERS                /* R0578 (TP-7.12, ADR-0090 A7.5), APPENDED: the assignment's tuple changed; n = devices, c = M, d = D0's ws + 1, e = D1's ws + 1, f = p2_on */
#endif
#endif
#endif
};
#ifdef AM_CORES_USB_KBD
/* stat.kb[] indices (KB-13.2) */
enum { KB_REP = 0, KB_SHORT, KB_EDGE, KB_FR, KB_DROP, KB_HOLD, KB_IDLE_OK, KB_IDLE_STALL, KB_IDLE_FAIL, KB_PROT_OK, KB_PROT_STALL, KB_PROT_FAIL,
       KB_LED_SENT, KB_LED_OK, KB_LED_STALL, KB_LED_FAIL, KB_LED_LAST, KB_MOUNT, KB_UNMOUNT, KB_SKIP, KB_WR };
#ifdef AM_CORES_USB_PTR
/* stat.pt[] indices (MJ-12.2) */
enum { PT_REP = 0, PT_SHORT, PT_LOST, PT_FR, PT_FLOOR, PT_STAT, PT_DEFER, PT_DROP, PT_HOLD, PT_PROT_OK, PT_PROT_STALL, PT_PROT_FAIL,
       PT_MOUNT, PT_UNMOUNT, PT_SKIP, PD_REP, PD_CHG, PD_LOST, PD_DROP, PD_HOLD, PD_MOUNT, PD_UNMOUNT, PD_UNSUP, PD_NAMED, PD_OTHER, PD_MAP,
       PT_PARK, PT_UNPARK, PT_PDROP };
#ifdef AM_CORES_USB_PAD
/* stat.px[] indices (R0576, SPEC OP-11.2, in its order). Owners: PX_WALK .. PX_FULL, PX_COLL, PX_DTMAX, PX_PRJ usb_enum.c; PX_MOUNT .. PX_FLUSH, PX_MFULL usb_ptr.c */
#ifdef AM_CORES_USB_PAD2
#define USB_PX_N 19u                   /* R0578 (TP-7.12): three words appended, owner usb_ptr.c: 0x0B sent, 0x0A sent, player-2 words sent */
#else
#define USB_PX_N 16u
#endif
#ifdef AM_CORES_USB_PAD2
enum { PX_WALK = 0, PX_DRV, PX_NOTJOY, PX_STRUCT, PX_OTHER, PX_FULL, PX_MOUNT, PX_UNMOUNT, PX_RID, PX_OR, PX_DEFER, PX_FLUSH, PX_COLL, PX_DTMAX, PX_PRJ, PX_MFULL,
       PX_P2ON, PX_P2OFF, PX_P2SW };   /* R0578 (TP-7.12): appended */
#else
enum { PX_WALK = 0, PX_DRV, PX_NOTJOY, PX_STRUCT, PX_OTHER, PX_FULL, PX_MOUNT, PX_UNMOUNT, PX_RID, PX_OR, PX_DEFER, PX_FLUSH, PX_COLL, PX_DTMAX, PX_PRJ, PX_MFULL };
#endif
#endif
#endif
#endif
#define USBH_STEP_H   0x100u           /* err step: E<n> = n, H<n> = 0x100 | n, X = 0x200 */
#define USBH_STEP_X   0x200u

#endif /* !__ASSEMBLER__ */
#endif /* AMINDS_HAL_RPI4_USB_CELLS_H */
