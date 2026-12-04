/*
 * usb_host.h - R0568 (ADR-0090, RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; its Amendment A1 RATIFIED 2026-11-24;
 * its Amendment A2 RATIFIED 2026-11-25; releases/R0568_USB_Enumeration/specs/usb_host.md revision 6): the USB worker's internal types and declarations, shared by its four
 * units (usb_worker.c, usb_xhci.c, usb_enum.c, usb_hub.c) and by the host tests. Core 3 only; core 0 includes usb_cells.h, never this.
 *
 * Every register offset, bit, request code and descriptor field is a named macro with its citation (No Magic, Manifest 7.2). xHCI =
 * Intel 868295 rev 1.2c, document pages (ADR-0088 S1) [PRIMARY layout; the VL805's values HYP]; USB 2.0 = the usb.org package's
 * usb_20.pdf, PDF pages (ADR-0088 S1); USB3 §8.9 = USB 3.2 r1.1 §8.9, the Route String's format only (ADR-0088 A1). No line of an S2
 * source is copied, translated or paraphrased line by line (ADR-0088 S2, S7, "decisione b").
 *
 * The rule set U1-U12 (ADR-0090 D4) binds the four units: they include only <stdint.h>, <stddef.h>, <stdbool.h>, <stdatomic.h>, this
 * header, usb_host_hw.h and usb_cells.h; they hold no const object of static storage, no string literal, no initialised automatic
 * aggregate (U4); every static datum lives in usbh_state or usbh_dma (U10); no function pointer (U6: no blr).
 */
#ifndef AMINDS_HAL_RPI4_USB_HOST_H
#define AMINDS_HAL_RPI4_USB_HOST_H

#include <stdint.h>
#include <stddef.h>
#include "usb_cells.h"
#ifdef AM_CORES_USB_KBD
/* R0573 (ADR-0093; KB-4.7, KB-5.3 K4): the glue's state type needs the units' own types; includes: the four unit headers and aminds/am_packet.h only. */
#include "../usbhid/am_hid_report.h"
#include "../usbhid/am_hid_mount.h"
#include "../usbhid/am_kbd_state.h"
#include "../usbhid/am_packetizer.h"
#ifdef AM_CORES_USB_PTR
/* R0574 (MJ-4.8, MJ-5.2): the pointing glue's state needs the two new K-range units' types (the converter and the pad decoder) and the map's type. */
#include "../usbhid/am_mouse_report.h"
#include "../usbhid/am_hid_descriptor.h"
#include "../usbhid/am_pad_report.h"
#ifdef AM_CORES_USB_PAD
#include "am_hid_select.h"             /* R0576 (SPEC OP-6.5): the selection's types for the glue's state; Pi-only, src/hal/rpi4/ */
#endif
#endif
#endif

/* ---- the DMA block (spec 4.1; ADR-0090 D6.1) ------------------------------------------------------------------------------- */
#define USBH_PAGE        4096u
#define USBH_SLOTS       USB_SLOTS      /* MaxSlotsEn, ADR-0090 D6.1 [CONV] */
#define USBH_SLOT_PAGES  8u             /* revision 6 (A2.3): Output, Input, EP0, rings A-D, the buffer page (was 6) */
#define USBH_SP_RESERVE  128u           /* ADR-0089 D7.5's reserve, carried */
#define USBH_PAGES       (5u + USBH_SLOTS * USBH_SLOT_PAGES + USBH_SP_RESERVE)     /* 197 (A2.3; was 181) */
#define USBH_DMA_BYTES   (USBH_PAGES * USBH_PAGE)                                  /* 806,912 (A2.3; was 741,376) */
#define USBH_PW          (USBH_PAGE / 4u)
#define USBH_PG_DCBAA    0u
#define USBH_PG_SPARR    1u
#define USBH_PG_ERST     2u
#define USBH_PG_CR       3u
#define USBH_PG_ER       4u
#define USBH_PG_SLOT0    5u
#define USBH_PG_SP0      (5u + USBH_SLOTS * USBH_SLOT_PAGES)                       /* 69 (A2.3; was 53) */
#define USBH_SPG_OUT     0u             /* slot page offsets (spec 4.1's table) */
#define USBH_SPG_IN      1u
#define USBH_SPG_EP0     2u
#define USBH_SPG_RA      3u             /* ring k (A..D) = page USBH_SPG_RA + k (A2.3) */
#define USBH_SPG_BUF     7u             /* (A2.3; was 5) */
#define USBH_BUF_CTL     0u             /* the buffer page: [0, 2048) control data, [2048 + 512k, 2560 + 512k) ring k's report area (A2.3) */
#define USBH_BUF_CTL_LEN 2048u
#define USBH_BUF_A       2048u
#define USBH_BUF_AREA    512u           /* one ring's report area; an armed endpoint's Max Packet Size is at most this (A2.3, note mpsmax) */
#define USBH_BUF_RING(k) (USBH_BUF_A + USBH_BUF_AREA * (k))
#define USBH_PIPES       4u             /* the HID interfaces armed per device (A2.3, THE SESSION'S CHOICE (A2-i); was 2) */
#define USBH_IFX         8u             /* the ifx entries kept per slot (A2.4's worst case, "at most 8 interfaces each") [CONV, Gate 3 on A2] */
#define USBH_RING_TRBS   128u           /* every ring: 128 TRBs, TRB 127 a Link TRB with Toggle Cycle (spec 4.1) */
#define USBH_LINK_IDX    127u
#define USBH_TRB_BYTES   16u
#define USBH_LINE        64u            /* the Cortex-A72's line (am_fb_rpi4.c:128) [REPO; OBS] */

extern volatile uint32_t usbh_dma[USBH_PAGES * USBH_PAGE / 4u];

/* ---- xHCI registers (xHCI §5.3-§5.6) ------------------------------------------------------------------------------------- */
#define XC_CAPLEN        0x00u          /* CAPLENGTH 7:0, HCIVERSION 31:16 (Table 5-9, p.348) */
#define XC_HCSP1         0x04u          /* MaxSlots 7:0, MaxIntrs 18:8, MaxPorts 31:24 (Table 5-10, p.349) */
#define XC_HCSP2         0x08u          /* Max Scratchpad Bufs Hi 25:21, Lo 31:27 (Table 5-11, p.350-351) */
#define XC_HCCP1         0x10u          /* AC64 0, PPC 3, CSZ 2, xECP 31:16 (Table 5-13, p.352-354) */
#define XC_DBOFF         0x14u          /* 31:2 (Table 5-15, p.355) */
#define XC_RTSOFF        0x18u          /* 31:5 (Table 5-16, p.355) */
#define XC_CAP_MIN       0x20u          /* caplen's validity floor (ADR-0089 conventions) */
#define XC_HCSP1_SLOTS(v)   ((v) & 0xFFu)
#define XC_HCSP1_PORTS(v)   (((v) >> 24) & 0xFFu)
#define XC_HCSP2_SPB(v)     ((((v) >> 21) & 0x1Fu) << 5 | (((v) >> 27) & 0x1Fu))
#define XC_HCCP1_CSZ(v)     (((v) >> 2) & 1u)
#define XC_HCCP1_PPC(v)     (((v) >> 3) & 1u)
#define XC_HCCP1_XECP(v)    (((v) >> 16) & 0xFFFFu)      /* in dwords from the base */
#define XC_DBOFF_MASK    0xFFFFFFFCu
#define XC_RTSOFF_MASK   0xFFFFFFE0u
#define XO_USBCMD        0x00u          /* Table 5-18, p.357 */
#define XO_USBSTS        0x04u
#define XO_PAGESIZE      0x08u
#define XO_CRCR_LO       0x18u
#define XO_CRCR_HI       0x1Cu
#define XO_DCBAAP_LO     0x30u
#define XO_DCBAAP_HI     0x34u
#define XO_CONFIG        0x38u
#define XO_PORTSC        0x400u         /* PORTSC n = OP + 0x400 + 0x10 (n - 1) (p.371) */
#define XO_PORT_STRIDE   0x10u
#define CMD_RS           0x00000001u    /* Run/Stop (p.358) */
#define CMD_HCRST        0x00000002u    /* p.360 */
#define CMD_INTE         0x00000004u    /* never set (T-STRUCT-U (c)) */
#define CMD_HSEE         0x00000008u    /* never set */
#define STS_HCH          0x00000001u    /* p.362 */
#define STS_HSE          0x00000004u    /* Host System Error (p.362) */
#define STS_EINT         0x00000008u
#define STS_CNR          0x00000800u    /* Controller Not Ready (p.365) */
#define STS_HCE          0x00001000u    /* Host Controller Error (p.365) */
#define PAGESIZE_4K      0x00000001u    /* bit 0 = 4 KiB (p.366) */
#define CRCR_RCS         0x00000001u    /* Ring Cycle State (p.367) */
#define CRCR_CS          0x00000002u    /* Command Stop */
#define CRCR_CA          0x00000004u    /* Command Abort (RW1S, p.368) */
#define CRCR_CRR         0x00000008u    /* Command Ring Running (RO) */
#define CONFIG_SLOTS     0x000000FFu
#define PS_CCS           0x00000001u    /* PORTSC (Table 5-27, p.371-379) */
#define PS_PED           0x00000002u    /* RW1CS: written 1 disables the port (p.372) */
#define PS_OCA           0x00000008u
#define PS_PR            0x00000010u
#define PS_PLS_MASK      0x000001E0u    /* 8:5, RWS (ignored unless LWS = 1, p.374) */
#define PS_PP            0x00000200u    /* RWS (p.375) */
#define PS_SPEED(v)      (((v) >> 10) & 0xFu)
#define PS_PIC_MASK      0x0000C000u    /* 15:14 RWS (p.376) */
#define PS_LWS           0x00010000u
#define PS_CSC           0x00020000u    /* 17-23: RW1CS change bits */
#define PS_PEC           0x00040000u
#define PS_WRC           0x00080000u
#define PS_OCC           0x00100000u
#define PS_PRC           0x00200000u
#define PS_PLC           0x00400000u
#define PS_CEC           0x00800000u
#define PS_CHANGES       0x00FE0000u
#define PS_WAKE_MASK     0x0E000000u    /* WCE, WDE, WOE 25-27, RWS (p.379) */
#define PS_PRESERVE      (PS_PLS_MASK | PS_PP | PS_PIC_MASK | PS_WAKE_MASK)       /* spec 6.10 */
#define XR_IR0           0x20u          /* the primary interrupter (Table 5-35, p.389) */
#define XR_MFINDEX       0x00u          /* MFINDEX, RT + 0 (p.389): 13:0 */
#define XI_IMAN          0x00u
#define XI_ERSTSZ        0x08u
#define XI_ERSTBA_LO     0x10u
#define XI_ERSTBA_HI     0x14u
#define XI_ERDP_LO       0x18u
#define XI_ERDP_HI       0x1Cu
#define IMAN_IP          0x00000001u    /* RW1C */
#define IMAN_IE          0x00000002u    /* never set */
#define ERDP_EHB         0x00000008u    /* RW1C (p.394-395) */
#define XCAP_ID(v)       ((v) & 0xFFu)  /* extended capability header (Table 7-1, p.476): ID 7:0, Next 15:8 in DWORDS */
#define XCAP_NEXT(v)     (((v) >> 8) & 0xFFu)
#define XCAP_LEGACY      1u
#define XCAP_PROTO       2u             /* Supported Protocol (Tables 7-6..7-10, p.480-482) */
#define XCAP_MAX         32u            /* at most 32 entries [xecp] */
#define XP_MAJOR(v)      (((v) >> 24) & 0xFFu)
#define XP_PORT_OFF(v)   ((v) & 0xFFu)
#define XP_PORT_CNT(v)   (((v) >> 8) & 0xFFu)
#define XP_PSIC(v)       (((v) >> 28) & 0xFu)
#define XP_STYPE(v)      ((v) & 0x1Fu)
#define XP_PSI_OFF       0x10u          /* the PSI dwords "immediately follow the Dword at offset 10h" - read from 10h STRICTLY, a [CONV]
                                         * on contested text (A1.3.2): Figure 7-1's first row "13-10H"; p.481 and the last row read 14h */

/* ---- the PSI dword (Table 7-10, p.482) ------------------------------------------------------------------------------------- */
#define PSI_PSIV(d)      ((d) & 0xFu)            /* 3:0; 0 reserved, never defined by a PSI */
#define PSI_PSIE(d)      (((d) >> 4) & 3u)       /* 5:4: base-10 exponent x 3 (0 b/s, 1 Kb/s, 2 Mb/s, 3 Gb/s) */
#define PSI_PLT(d)       (((d) >> 6) & 3u)       /* 7:6: 0 symmetric, 1 reserved, 2 asymmetric Rx, 3 asymmetric Tx */
#define PSI_PFD(d)       (((d) >> 8) & 1u)       /* 8 */
#define PSI_PSIM(d)      (((d) >> 16) & 0xFFFFu) /* 31:16 */
#define PSI_HS_RATE      480000000ull            /* USB 2.0 high speed */
#define PSI_FS_RATE      12000000ull
#define PSI_LS_RATE      1500000ull
#define PSI_KILO         1000u
/* the default Speed IDs with PSIC = 0 (Table 7-13, p.485): FS 1, LS 2, HS 3 [PRIMARY]; the same values are the declared convention
 * FS 1, LS 2 behind a hub under PSIC != 0 (A1.3.5 [CONV], H31; grounded by ADR-0088 Addendum A2) */
#define SPD_ID_FS        1u
#define SPD_ID_LS        2u
#define SPD_ID_HS        3u

/* ---- TRBs (xHCI §6.4; Table 6-91 p.470-471 the types; Table 6-90 p.466-469 the completion codes) ------------------------------ */
#define TRB_CYCLE        0x00000001u
#define TRB_TC           0x00000002u    /* the Link TRB's Toggle Cycle (p.459) */
#define TRB_ISP          0x00000004u    /* Interrupt on Short Packet (p.440) */
#define TRB_IOC          0x00000020u    /* p.440 */
#define TRB_IDT          0x00000040u    /* Immediate Data (Table 6-26, bit 6, p.431; corrected from p.441 by R0573, KB-19.2) */
#define TRB_BSR          0x00000200u    /* Address Device's Block Set Address Request, bit 9, always 0 here */
#define TRB_TYPE_SHIFT   10u
#define TRB_TYPE(d3)     (((d3) >> TRB_TYPE_SHIFT) & 0x3Fu)
#define TRB_DIR_IN       0x00010000u    /* Data Stage DIR, Status Stage DIR (bit 16) */
#define TRB_TRT_SHIFT    16u            /* Setup's Transfer Type 17:16: 0 none, 2 OUT, 3 IN (Table 6-26, p.432; corrected from p.441 by R0573, KB-19.2) */
#define TRB_TRT_NONE     0u
#define TRB_TRT_IN       3u
#ifdef AM_CORES_USB_KBD
#define TRB_TRT_OUT      2u             /* R0573 (KB-7.8): the OUT Data Stage (Table 6-26, bits 17:16, p.432) */
#endif
#define TRB_SLOT_SHIFT   24u            /* Slot ID 31:24 in command TRBs */
#define TRB_EP_SHIFT     16u            /* Endpoint ID 20:16 */
#define TRB_ST_SHIFT     16u            /* Enable Slot's Slot Type 20:16 */
#define T_NORMAL         1u
#define T_SETUP          2u
#define T_DATA           3u
#define T_STATUS         4u
#define T_LINK           6u
#define T_ENSLOT         9u
#define T_DISSLOT        10u
#define T_ADDRDEV        11u
#define T_CFGEP          12u
#define T_EVALCTX        13u
#define T_RESETEP        14u
#define T_STOPEP         15u
#define T_SETTRDQ        16u
#define T_NOOP           23u
#define T_EV_XFER        32u
#define T_EV_CCE         33u
#define T_EV_PSC         34u
#define T_EV_HC          37u
#define CC_SUCCESS       1u
#define CC_DATA_BUF      2u
#define CC_BABBLE        3u
#define CC_TRANSACTION   4u
#define CC_TRB           5u
#define CC_STALL         6u
#define CC_PARAMETER     17u
#define CC_SHORT         13u
#define CC_RING_UNDERRUN 14u
#define CC_EVENT_RING_FULL 21u
#define CC_CTX_STATE     19u
#define CC_MISSED        23u
#define CC_CMD_STOPPED   24u            /* Command Ring Stopped (p.468) */
#define CC_CMD_ABORTED   25u            /* Command Aborted */
#define CC_STOPPED       26u
#define CC_SPLIT         36u
#define CC_TIMEOUT       0xFFu          /* the worker's own "no completion within the bound" (never a controller code) */
#define EV_CC(d2)        (((d2) >> 24) & 0xFFu)
#define EV_RESIDUAL(d2)  ((d2) & 0x00FFFFFFu)
#define EV_SLOT(d3)      (((d3) >> 24) & 0xFFu)
#define EV_EPID(d3)      (((d3) >> 16) & 0x1Fu)
#define EV_PORT(d0)      (((d0) >> 24) & 0xFFu)

/* ---- contexts (xHCI §6.2.2-§6.2.5, p.407-418) -------------------------------------------------------------------------------- */
#define SC_ROUTE_MASK    0x000FFFFFu    /* Slot dw0: Route 19:0, Speed 23:20, MTT 25, Hub 26, Context Entries 31:27 (Table 6-4, p.408) */
#define SC_SPEED_SHIFT   20u
#define SC_MTT           (1u << 25)
#define SC_HUB           (1u << 26)
#define SC_ENTRIES_SHIFT 27u
#define SC_ROOT_SHIFT    16u            /* dw1: Root Hub Port Number 23:16, Number of Ports 31:24 (Table 6-5, p.409) */
#define SC_NPORTS_SHIFT  24u
#define SC_PPORT_SHIFT   8u             /* dw2: Parent Hub Slot ID 7:0, Parent Port 15:8, TTT 17:16, Interrupter 31:22 (Table 6-6) */
#define SC_TTT_SHIFT     16u
#define SC_ADDR(d3)      ((d3) & 0xFFu) /* dw3: USB Device Address 7:0, Slot State 31:27 (Table 6-7, p.410) */
#define SC_STATE(d3)     (((d3) >> 27) & 0x1Fu)
#define SC_ST_ADDRESSED  2u
#define SC_ST_CONFIGURED 3u
#define EC_INTERVAL_SHIFT 16u           /* EP dw0: Interval 23:16 (Table 6-8, p.413) */
#define EC_CERR_SHIFT    1u             /* EP dw1: CErr 2:1, EP Type 5:3, Max Burst 15:8, MPS 31:16 (Table 6-9, p.415) */
#define EC_TYPE_SHIFT    3u
#define EC_MPS_SHIFT     16u
#define EC_DCS           0x00000001u    /* EP dw2 bit 0 (Table 6-10, p.416) */
#define EP_TYPE_CTRL     4u             /* Table 6-9: 4 Control Bidirectional, 7 Interrupt IN */
#define EP_TYPE_INT_IN   7u
#define EC_CERR_NORMAL   3u             /* footnote 112: "Software should set CErr to '3' for normal operations" */
#define ICC_A0           0x00000001u    /* Input Control Context dw1: Add flags (Table 6-16) */
#define ICC_A1           0x00000002u

/* ---- USB 2.0 requests and descriptors (ch. 9, ch. 11) ----------------------------------------------------------------------- */
#define RT_D2H_STD_DEV   0x80u          /* bmRequestType (Table 9-2, p.276) */
#define RT_H2D_STD_DEV   0x00u
#define RT_H2D_STD_EP    0x02u
#ifdef AM_CORES_USB_KBD
#define RT_H2D_CLS_IF    0x21u          /* R0573 (KB-7.8): class, interface, host to device (USB 2.0 Table 9-2, p.276) */
#endif
#define RT_D2H_STD_IF    0x81u
#define RT_D2H_CLS_DEV   0xA0u          /* hub class: GetHubDescriptor, GetHubStatus (Table 11-15, p.448) */
#define RT_D2H_CLS_OTH   0xA3u          /* GetPortStatus */
#define RT_H2D_CLS_DEV   0x20u          /* ClearHubFeature */
#define RT_H2D_CLS_OTH   0x23u          /* SetPortFeature, ClearPortFeature, ClearTTBuffer (p.449-452) */
#define RQ_GET_STATUS    0u             /* Table 9-4, p.279 */
#define RQ_CLEAR_FEATURE 1u
#define RQ_SET_FEATURE   3u
#define RQ_GET_DESCRIPTOR 6u
#define RQ_SET_CONFIGURATION 9u
#ifdef AM_CORES_USB_KBD
#define RQ_SET_REPORT    9u             /* R0573 (HID 7.2.2); NOT RQ_SET_CONFIGURATION: a different request type */
#define RQ_SET_IDLE      0x0Au          /* HID 7.2.4 */
#define RQ_SET_PROTOCOL  0x0Bu          /* HID 7.2.6 */
#endif
#define RQ_CLEAR_TT_BUFFER 8u           /* Table 11-16, p.448 */
#define FS_ENDPOINT_HALT 0u             /* Table 9-6 */
#define DT_DEVICE        1u             /* Table 9-5 */
#define DT_CONFIG        2u
#define DT_INTERFACE     4u
#define DT_ENDPOINT      5u
#define DT_HID           0x21u          /* HID 1.11 7.1 */
#define DT_HID_REPORT    0x22u
#define DT_HUB           0x29u          /* Table 11-13, p.437 */
#define HUB_CLASS        9u
#define HID_CLASS        3u
#define HUB_DESC_LEN     71u            /* 7 + 2 x 32 for 255 ports [INF from Table 11-13's variable fields] */
#define PF_CONNECTION    0u             /* port features (Table 11-17, p.449) */
#define PF_ENABLE        1u
#define PF_RESET         4u
#define PF_POWER         8u
#define PF_C_CONNECTION  16u
#define PF_C_ENABLE      17u
#define PF_C_SUSPEND     18u
#define PF_C_OVER_CURRENT 19u
#define PF_C_RESET       20u
#define HF_C_LOCAL_POWER 0u             /* hub features */
#define HF_C_OVER_CURRENT 1u
#define WPS_CONNECTION   0x0001u        /* wPortStatus (Table 11-21, p.455) */
#define WPS_ENABLE       0x0002u
#define WPS_OVER_CURRENT 0x0008u
#define WPS_RESET        0x0010u
#define WPS_POWER        0x0100u
#define WPS_LOW_SPEED    0x0200u
#define WPS_HIGH_SPEED   0x0400u
#define WPC_CONNECTION   0x0001u        /* wPortChange (Table 11-22, p.457); bit 5 masked (spec 6.7 H7) */
#define WPC_ENABLE       0x0002u
#define WPC_SUSPEND      0x0004u
#define WPC_OVER_CURRENT 0x0008u
#define WPC_RESET        0x0010u
#define WPC_MASK         0x001Fu
#define EPA_IN           0x80u          /* bEndpointAddress bit 7 (Table 9-13, p.297) */
#define EPA_NUM(a)       ((a) & 0x0Fu)
#define EPATTR_TYPE(a)   ((a) & 3u)     /* bmAttributes 1:0: 3 interrupt */
#define EPATTR_INT       3u
#define USBH_MAX_PORTS_HUB 14u          /* a hub of more than 14 ports is configured, its ports never powered (spec 6.7 H2) [CONV] */
#define USBH_MAX_DEPTH   5u             /* a sixth hub in a path is not enumerated (spec 6.7 H9) */

/* ---- timing (spec 6; every figure the source's or a declared [CONV]) ---------------------------------------------------------- */
#define USBH_US          1000000ull
#define USBH_POLL_FLOOR_US 64u          /* spec 6.3 (ADR-0090 D5.4) */
#define USBH_EV_PER_POLL 32u
#define USBH_CNR_MS      2000u          /* W2 */
#define USBH_HCH_MS      100u           /* W3, W11, DEAD */
#define USBH_HCRST_MS    1000u          /* W3 */
#define USBH_CMD_MS      1000u          /* a command's deadline (ADR-0090 D13.5; Gate 2 N-6) */
#define USBH_CRR_MS      5000u          /* CRR after an abort (p.94) */
#define USBH_DEBOUNCE_MS 100u           /* E1: TATTDB (USB 2.0 §7.1.7.3, p.150) */
#define USBH_RESET_MS    500u           /* E2, H8 [CONV] */
#define USBH_TRSTRCY_MS  10u            /* E3: reset recovery (USB 2.0 §7.1.7.5, p.153) */
#define USBH_SETADDR_MS  2u             /* E7: SetAddress recovery (USB 2.0 §9.2.6.3, p.273) */
#define USBH_PP_MS       20u            /* W12: after PP (p.371) */
#define USBH_DROP_MS     1000u          /* E15: a disconnect within 1 s of the report request (D11.4; behind a TT a STALL waits too: A2.1 rule 2) */
#define USBH_EPST_S      60u            /* the epst snapshots: at core 3's 60 s, 120 s, ... (A2.4 (2), THE SESSION'S CHOICE (A2-iii)) */
#define USBH_EPST_N      10u            /* ten snapshots, to 600 s */
#define USBH_HUB_STAGE_MS 50u           /* per hub packet (USB 2.0 §11.24.1, p.447) */
#define USBH_DEV_DATA_MS 500u           /* per data packet to a device (§9.2.6.4, p.274) */
#define USBH_STATUS_MS   50u
#define USBH_XFER_CAP_MS 10000u         /* the cap of every control bound (revision 4, Gate 2 C3-1) [CONV] */
#define USBH_TTQ_STEP_US 10u            /* the TT quirk: 10 us steps, at most 200 us, in-step (D7.6) */
#define USBH_TTQ_MAX_US  200u
#define USBH_TT_W50      0x000138C0u    /* VLI_HUB_TT_QUIRK selector [HYP] (rpi-6.12.y xhci-pci.c:30; H27) */
#define USBH_RESET_WIN_MS 10000u        /* more than 3 resets of one endpoint in 10 s: disarmed (spec 6.11) */
#define USBH_RESET_MAX   3u

/* ---- the private state (spec 4.2; core 3 only; _Alignas(128), size a multiple of 128) ------------------------------------------ */
#define USBH_NONE8       0xFFu
#define USBH_RPORTS      16u            /* root ports handled (the VL805 reports 5 [P2:H11]); higher ones are ignored [CONV] */
#define USBH_HPORTS      16u            /* hub ports per hub held (a hub of more than 14 is not enumerated below, H2) */
#define USBH_JOBS        48u
#define USBH_DROPPED     8u
#define USBH_PREF_HUB    0x8000u        /* a port reference: root port p = p; hub port = 0x8000 | worker slot << 8 | p */

typedef struct {                        /* a ring in usbh_dma: its page and the producer's (or consumer's) state */
    uint16_t pg;
    uint8_t  idx;                       /* the enqueue (producer) or dequeue (consumer) index, 0..126 */
    uint8_t  cyc;                       /* the producer cycle, or the consumer cycle */
} usbh_ring_t;

typedef struct {                        /* an interrupt-IN pipe (ring A, B, C or D: A2.3) */
    uint8_t  dci, epaddr, ifn, armed;   /* armed: a Normal TRB is outstanding */
    uint8_t  disarmed, nreset, cls[3], hid, cc;   /* cc: the last completion code (A2.4, epst) */
    uint16_t rdlen;
    uint8_t  bint, ival;
#ifdef AM_CORES_USB_KBD
    uint8_t  kbd, held;                 /* R0573 (KB-6.3, KB-6.9): a keyboard pipe; armed later, the ring having no room for a worst report */
#ifdef AM_CORES_USB_PTR
    uint8_t  pk;                        /* R0574 (MJ-2): 0 none, 1 a mouse pipe, 2 the pad pipe; shares R0573's held flag */
#ifdef AM_CORES_USB_PAD
    uint8_t  pm;                        /* R0576 (SPEC OP-6.4): the pipe's pad slot, 0 none, n = slot + 1 (set at E15 by usbh_ptr_pad_walk, or at E16 for the named device) */
#endif
#endif
#endif
    uint16_t mps;
    uint32_t len;                       /* the last report's length */
    uint32_t n;                         /* the completions (Success, Short Packet) since its configuration (A2.4, epst) */
    uint64_t reset_t[USBH_RESET_MAX];   /* the times of the last resets (spec 6.11) */
    usbh_ring_t r;
} usbh_pipe_t;

typedef struct {                        /* an alternate-0 interface not armed, logged by an ifx record at E16 (A2.4 (1)) */
    uint8_t  ifn, neps, ep, attr, bint, cls[3];
    uint16_t mps;
} usbh_ifx_t;

typedef struct {                        /* one hub port's view */
    uint8_t  conn;                      /* connected as last seen */
    uint8_t  child;                     /* the worker slot below it, USBH_NONE8 none */
    uint8_t  queued;                    /* an enumeration job is queued or running for it */
    uint8_t  deb;                       /* a debounce is running */
    uint64_t deb_end;
} usbh_hport_t;

typedef struct {
    uint8_t  used, id, cls, sctx;       /* id: the xHC's Slot ID; cls: USBH_SPD_*; sctx: the Slot Context Speed written at E5 */
    uint8_t  addr, parent, pport, root; /* parent: worker slot of the parent hub (USBH_NONE8: a root port); pport: its port */
    uint8_t  depth, tt_id, tt_port, tt_ws;   /* depth: hub tier; tt_*: the HS hub isolating a LS/FS device (D10.5) */
    uint8_t  is_hub, configured, cfg_failed, removing;
    uint8_t  mps0, cfgval, dclass[3];
    uint8_t  rd_kind, rd_if, counted, rsv1;
    uint8_t  rule1;                     /* its removal was queued by rule 1 (A2.1: the slot-free J_ENUM and the late drop act only then) */
    uint8_t  rdstall;                   /* "rd=stall seen": its enumeration ended rd=stall on some interface (the late drop's input, A2.1) */
    uint8_t  nifx, rsv2;                /* the ifx entries held */
    uint32_t xfer;
    uint32_t route;
    uint16_t vid, pid, bcd, cfglen;
    uint64_t rd_t;                      /* when the report descriptor was asked (E15's 1 s rule) */
    usbh_ring_t ep0;
    usbh_pipe_t p[USBH_PIPES];          /* rings A-D (A2.3) */
    usbh_ifx_t ifx[USBH_IFX];
    /* the hub's own (H1-H14) */
    uint8_t  nports, ttt, proto, p2pg;
    uint16_t chars;
    uint16_t pend;                      /* the status-change bitmap not yet processed (bit 0 the hub, bit n port n) */
    uint8_t  hubjob, hcfg_cc, hce_cc, rsv0;
    usbh_hport_t hp[USBH_HPORTS + 1u];
} usbh_slot_t;

typedef struct {                        /* one pending operation of the current job (the op engine, usb_enum.c) */
    uint8_t  kind;                      /* OP_NONE, OP_CMD, OP_XFER, OP_TIMER, OP_RRESET (a root-port reset), OP_HUBBIT (a hub bit) */
    uint8_t  phase;                     /* OP_XFER's recovery sub-phase (X_*) */
    uint8_t  ws;                        /* the worker slot of the transfer; for OP_HUBBIT the hub */
    uint8_t  done;
    uint8_t  code;                      /* the result's completion code (CC_TIMEOUT for a bound) */
    uint8_t  fail_dir;                  /* the direction of the stage whose transaction failed (H12) */
    uint8_t  cmdwait;                   /* waiting on the pending command */
#ifdef AM_CORES_USB_KBD
    uint8_t  has_data, port, dout, rsv1, rsv2;   /* dout (KB-7.6): the data stage is OUT; stored 0 by usbh_ctl_begin, 1 by usbh_ctl_begin_out */
#else
    uint8_t  has_data, port, rsv0, rsv1, rsv2;
#endif
    uint32_t dresid;                    /* the Data TRB's residual (a Short Packet) */
    uint32_t wlen;
    uint32_t slot_ret;                  /* a command completion's Slot ID */
    uint32_t val;                       /* OP_RRESET: PORTSC at the PRC */
    uint64_t deadline;
    uint64_t setup_pa, data_pa, status_pa;
} usbh_op_t;

typedef struct {
    uint8_t  kind, phase, try_, abort;  /* J_ENUM, J_HUBCHG, J_REMOVE, J_EPRESET */
    uint8_t  ws, pipe, reason, bit;     /* the worker slot it acts on; J_HUBCHG: the bit being processed */
    uint16_t pref;                      /* J_ENUM: the port */
    uint16_t wps, wpc;                  /* the last wPortStatus / wPortChange read */
    uint8_t  cls, sctx, step, hcf;      /* step: the E/H step a retry names; hcf: the C_ bit being cleared */
    uint8_t  rq_rt, rq_req, ifi, ab_up; /* the request a retry repeats; ifi: E15's interface index; ab_up: an escalated disable */
    uint8_t  ntries, rdcc, rsv3, rsv4;  /* E6's one retry taken; rdcc: the report request's completion code during E15's wait (A2.1) */
    uint16_t rq_val, rq_idx, rq_len, ab_ws;
    uint32_t aux, aux2;
    uint64_t t_ref;
} usbh_job_t;

#ifdef AM_CORES_USB_KBD
typedef struct {                        /* R0573 (KB-6.1): the glue's state, inside usbh_state (K4: the units and usb_kbd.o have no static storage) */
    am_hid_report_t rep;
    am_hid_mount_t  mnt;
    am_kbd_mcu_t    mcu;
    am_packetizer_t pk;
    uint8_t         stage[128];
    uint32_t        stage_n, stage_fr, kb_wr;
    uint8_t         stage_over, led_want, led_on, led_sent, enabled, rsv[3];
    am_hid_key_fn   key_fn;
    am_hid_host_sink_t hostsink;
    uint32_t        kb[USB_KB_N];       /* the counters; copied into stat.kb at each publication */
    uint64_t        rsv8;
} usbh_kbd_t;
#ifdef AM_CORES_USB_PTR
typedef struct {                        /* R0574 (MJ-4.8): the pointing glue's state (K4: usb_ptr.o and the two units have no static storage) */
    am_mouse_report_t mouse;
    am_hid_mount_t  mmnt, pmnt;         /* the mouse tracker and the pad tracker: second and third instances of R0573's type */
    am_pad_map_t    map;                /* the pad's map, copied from ptt at init (MJ-4.6) */
    am_mouse_out_fn cb;                 /* usbh_ptr_cb_mout, formed in usbh_ptr_init and nowhere else (K3) */
    uint64_t        next_floor, next_stat, floor_period, stat_period;
    uint32_t        pad_sw_last;
    uint32_t        pt[USB_PT_N];       /* the counters; copied into stat.pt at each publication */
    uint8_t         pend[8];            /* the mouse's pending slot (MJ-8.10) */
    uint8_t         pend_len;
    uint8_t         enabled, first, pad_off;   /* pad_off: ptt rejected at init (magic or maplen): the pad is disabled and the named skip not consulted */
    uint8_t         rsv[4];
#ifdef AM_CORES_USB_PAD
    /* R0576 (SPEC OP-6.4, OP-6.5, OP-7.5; ADR-0093 A2.1, A2.3): the pad pool, the combined word, the deferral, the selection's buffers; K4: no static storage in the glue */
    struct {
        am_pad_map_t map;               /* the pad's map: from the walk of its projection (a generic pad) or the template P.map (the named device) */
        uint8_t      sw;                /* the pad's last decoded switch word */
        uint8_t      used;
#ifdef AM_CORES_USB_PAD2
        uint8_t      dev;               /* R0578 (TP-7.2, TP-7.10): the worker slot ws of the pad's DEVICE (a player is a device), set at the mount */
        uint8_t      rsv[1];
        uint32_t     ord;               /* R0578: the order of the pipe's MOUNT (pd_ord's value then), 0 = not mounted (not ranked); cleared at the slot's free */
#else
        uint8_t      rsv[2];
#endif
    } ps[AM_HID_MOUNT_SLOTS];           /* 8 slots: the pad tracker's own bound (am_hid_mount.h:32) */
    uint8_t         pd_comb, pd_sent, pd_dirty, pd_rsv;   /* the OR of the slots' words; the last word published; a word waits for room (OP-7.5) */
#ifdef AM_CORES_USB_PAD2
    /* R0578 (ADR-0090 A7.3, ADR-0093 A3; specs/usb_two_players.txt TP-7.2, TP-7.5, TP-7.10, TP-7.12): the assignment's state. pd_comb is player 1's target T1.
     * p2_on: what core 3 has sent of player 2's presence: 0, 1 or P2ON_UNKNOWN; p2_sent: player 2's last word sent, or P2SENT_UNKNOWN.
     * pl_m, pl_on, pl_d0, pl_d1: the tuple of the last USBH_NOTE_PLAYERS written (M, p2_on, D0's device + 1, D1's device + 1; 0 = none). Zeroed by init and DEAD. */
    uint32_t        pd_ord;             /* the mount counter (never 0 after a wrap) */
    uint8_t         p2_on, p2_sent;
    uint8_t         pl_m, pl_on, pl_d0, pl_d1;
#endif
    uint32_t        px[USB_PX_N];       /* the counters; copied into stat.px at each publication (OP-11.2) */
    uint8_t         src[AM_HID_SEL_DESC_MAX];             /* the descriptor copied from the control buffer (OP-6.2 (2), N-1: kept) */
    union {
        uint8_t     proj[AM_HID_SEL_DESC_MAX];            /* the projection of one candidate */
        uint16_t    replen[256];        /* pass 1's report-length table, a TYPED member (C3-2); dead before the call's first projection */
    } pj;
#endif
} usbh_ptr_t;
#ifdef AM_CORES_USB_PAD2
#define P2ON_UNKNOWN   2u               /* R0578 (TP-7.5, TP-7.10, R3-8): p2_on's third value - core 3 does not know what the model holds; a #define, never a static object (K4) */
#define P2SENT_UNKNOWN 0xFFu            /* R0578: p2_sent beside P2ON_UNKNOWN - a word no six-bit target equals, so the next reconcile resends player 2's word */
#endif
typedef struct { uint32_t published; uint32_t dropped; } usbh_pub_t;   /* MJ-8.3 (1): returned in x0 and x1 under AAPCS64 */
#ifdef AM_CORES_USB_PAD
typedef struct {                        /* R0576 (SPEC OP-6.2 (6), C-6): what usbh_ptr_pad_walk found, for usb_enum.c's PADCLS record (OP-11.1's table) */
    uint32_t verdict;                   /* AM_HID_SEL_* */
    uint32_t app;                       /* page << 16 | usage, or AM_HID_SEL_NOAPP */
    uint32_t ncoll, rid, ncand;
    uint32_t slen, plen;                /* the descriptor's length; the winning projection's length (0 when there is none) */
    uint32_t f;                         /* the winning map's fields: 1 hat, 2 X, 4 Y, 8 button 0, 16 button 1 */
    uint32_t mps;                       /* p->mps, the value the TDs are armed with (N2-2) */
    uint32_t prj;                       /* 1: a projection of this call rewrote something (px_prj, N3-2) */
} usbh_padres_t;
#endif
#endif
#endif

typedef struct {
    _Alignas(128) usb_cells_t *cells;   /* the argument pointer, kept per step (U10: the shared block only through it) */
    uint64_t freq, t0, last_poll, last_sec, now;
    uint32_t phase;                     /* USB_ST_* */
    uint32_t dead_why, guard;           /* a failed seam guard (spec 5.1) */
    uint64_t xb, xb_end, op, rt, db, ir;
    uint32_t caplen, hciver, hcs1, hcs2, hcc1, maxports, slots_hw, spb, csz, ppc, ctxsz;
    uint32_t u2_first, u2_last, u3_first, u3_last, stype, psic;
    uint32_t spd_hs, spd_fs, spd_ls;    /* the USB 2 Speed IDs (W5, A1.3) */
    uint32_t polls, events, commands, errors, late, ttq, ndev, nhub, lost_seen;
    uint32_t seq;                       /* the next record's sequence number */
    uint32_t erdp_writes;
    usbh_ring_t cr, er;                 /* the command ring's producer, the event ring's consumer */
    uint8_t  cmd_busy, abort_on;        /* a command pending; an abort asserted */
    uint8_t  token;                     /* the default-address token held (the current job's) */
    uint8_t  started;
    uint64_t cmd_pa, cmd_deadline, abort_t;
    uint8_t  idmap[256];                /* xHC Slot ID -> worker slot (USBH_NONE8 none) */
    usbh_slot_t s[USBH_SLOTS];
    usbh_hport_t rp[USBH_RPORTS + 1u];  /* root ports 1..16 */
    usbh_op_t o[2];                     /* the op engine: [0] the job's, [1] the inner ClearTTBuffer */
    usbh_job_t cur;                     /* the running job (kind 0: none) */
    usbh_job_t q[USBH_JOBS];            /* the job queue (FIFO) */
    uint32_t qh, qn;
    uint32_t ndrop;
    uint32_t dropped[USBH_DROPPED];     /* VID << 16 | PID */
    uint32_t epst_k;                    /* the epst snapshots taken (A2.4 (2)) */
#ifdef AM_CORES_USB_KBD
    usbh_kbd_t kb;                      /* R0573 (KB-4.7) */
#ifdef AM_CORES_USB_PTR
    usbh_ptr_t ptr;                     /* R0574 (MJ-4.8) */
#endif
#endif
    uint8_t  pad[128];
} usbh_state_t;

extern usbh_state_t usbh_state;

/* ---- the encoders and pure functions (T-ENC-U, T-INTV check each against the spec's hand-derived literals) ------------------- */
void     usbh_trb_setup(uint32_t t[4], uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, uint32_t wlen, uint32_t cyc);
void     usbh_trb_data(uint32_t t[4], uint64_t pa, uint32_t len, uint32_t cyc);
void     usbh_trb_status(uint32_t t[4], int data_in, uint32_t cyc);
#ifdef AM_CORES_USB_KBD
void     usbh_trb_setup_out(uint32_t t[4], uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, uint32_t wlen, uint32_t cyc);   /* KB-7.6 */
void     usbh_trb_data_imm(uint32_t t[4], const uint8_t *data8, uint32_t len, uint32_t cyc);                                           /* KB-7.6 */
#endif
void     usbh_trb_link(uint32_t t[4], uint64_t pa, uint32_t cyc);
void     usbh_trb_normal(uint32_t t[4], uint64_t pa, uint32_t len, uint32_t cyc);
void     usbh_trb_cmd(uint32_t t[4], uint32_t type, uint64_t pa, uint32_t slot, uint32_t ep, uint32_t extra, uint32_t cyc);
uint32_t usbh_slot_dw0(uint32_t route, uint32_t speed, uint32_t hub, uint32_t mtt, uint32_t entries);
uint32_t usbh_slot_dw1(uint32_t root, uint32_t nports);
uint32_t usbh_slot_dw2(uint32_t ptt_slot, uint32_t ptt_port, uint32_t ttt);
void     usbh_ep_ctx(uint32_t e[5], uint32_t type, uint32_t mps, uint32_t interval, uint64_t deq, uint32_t dcs, uint32_t avg);
uint32_t usbh_ctt_wvalue(uint32_t ep, uint32_t addr, uint32_t type, uint32_t dir_in);
int      usbh_mfindex_ok(uint32_t mfindex);
uint32_t usbh_cntkctl(uint32_t read);
uint32_t usbh_ctl_bound_ms(int to_hub, uint32_t wlen, uint32_t mps);
uint32_t usbh_ival(uint32_t cls, uint32_t binterval, int hub_status);
uint64_t usbh_psi_rate(uint32_t dw);
uint32_t usbh_route(uint32_t parent_route, uint32_t parent_depth, uint32_t port);

typedef struct {                        /* W5's selection (A1.3; the dated change, his N-9 b; C-7 fix (a)) */
    uint32_t why;                       /* 0 a reading selected; USBH_WHY_PSIC; USBH_WHY_XECP */
    uint32_t hs, at;                    /* the HS PSIV; 10 or 14: the reading it came from */
    uint32_t nlog, haspast, past;
    uint32_t d[4];                      /* the logged dwords (the 10h set, at most four) */
} usbh_psisel_t;
/* d10[] the PSIC dwords read from 10h; past: the witness (valid if haspast); the selection only - no MMIO */
void     usbh_psi_select(uint32_t psic, const uint32_t *d10, uint32_t haspast, uint32_t past, uint32_t next_nonzero, usbh_psisel_t *o);

/* ---- the units' entry points ---------------------------------------------------------------------------------------------- */
uint32_t usbh_worker_step(usb_cells_t *c);                  /* usb_worker.c: 0 = call again, 1 = idle for ever */
void     usbh_log(uint32_t type, uint32_t slot, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f);
void     usbh_publish(void);
void     usbh_dead(uint32_t why);
uint64_t usbh_ms(uint32_t ms);                               /* counter ticks of ms milliseconds */
uint64_t usbh_us(uint32_t us);
void     usbh_job_push(uint32_t kind, uint32_t ws, uint32_t pref, uint32_t aux);
int      usbh_job_queued(uint32_t kind, uint32_t ws, uint32_t pref);
void     usbh_job_purge(uint32_t ws);                       /* the queue's jobs naming a slot being freed dropped (G3-F7) */

/* usb_xhci.c: the controller */
int      usbh_xhci_start(void);                              /* W0-W14; 0 = DEAD declared */
void     usbh_xhci_events(void);                             /* 6.3's event pass */
void     usbh_xhci_second(void);                             /* once a second: USBSTS (6.12) */
void     usbh_xhci_dead_rs(void);                            /* DEAD's R/S guard (6.12) */
uint32_t usbh_rd(uint64_t off);                              /* XB-relative MMIO through the seam */
void     usbh_wr(uint64_t off, uint32_t v);
volatile uint32_t *usbh_pg(uint32_t pg);
uint64_t usbh_pg_pa(uint32_t pg);
void     usbh_zero_pages(uint32_t pg, uint32_t n);
void     usbh_ring_init(usbh_ring_t *r, uint32_t pg);
uint64_t usbh_ring_put(usbh_ring_t *r, const uint32_t t[4], int defer, uint32_t *def_idx);
void     usbh_ring_commit(usbh_ring_t *r, uint32_t idx);
uint64_t usbh_ring_enq_pa(const usbh_ring_t *r);
int      usbh_cmd_issue(const uint32_t t[4]);               /* 0: one is pending */
void     usbh_doorbell(uint32_t slot_id, uint32_t target);
void     usbh_portsc_write(uint32_t port, uint32_t intended);  /* (read & PRESERVE) | intended */
uint32_t usbh_portsc(uint32_t port);
void     usbh_slot_ctx_out(uint32_t ws, uint32_t *dw0, uint32_t *dw3);
volatile uint32_t *usbh_ctx(uint32_t ws, uint32_t in, uint32_t dci);   /* a context's first dword (in: 1 = Input Context, ICC at -1) */

/* usb_enum.c: chapter 9 */
void     usbh_enum_run(void);                                /* the job machine: one resume of the current job */
void     usbh_enum_xfer_event(uint32_t ws, uint32_t dci, uint32_t cc, uint32_t resid, uint64_t trb_pa);
void     usbh_enum_cce(uint32_t cc, uint32_t slot_id, uint64_t trb_pa);
void     usbh_enum_timers(void);
void     usbh_ctl_begin(uint32_t i, uint32_t ws, uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, uint32_t wlen);
#ifdef AM_CORES_USB_KBD
void     usbh_ctl_begin_out(uint32_t i, uint32_t ws, uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, const uint8_t *data8, uint32_t wlen);   /* KB-7.6 */
#endif
void     usbh_pipe_arm(uint32_t ws, uint32_t pi);
void     usbh_remove_now(uint32_t ws, uint32_t reason);
void     usbh_port_change(uint32_t pref, uint32_t connected, uint32_t enabled, uint32_t st, uint32_t ch);   /* enabled: A2.1 rule 1 */
void     usbh_e15_wait_end(uint32_t ws);                     /* E15's wait reached its bound with no disconnect (A2.1 rule 2) */
void     usbh_epst_snapshot(void);                           /* one epst snapshot (A2.4 (2)) */
void     usbh_cfg_ep(uint32_t ws, uint32_t hubf);
usbh_hport_t *usbh_hport(uint32_t pref);

/* usb_hub.c: chapter 11 */
int      usbh_hub_run(void);                                 /* the hub phases of J_ENUM and J_HUBCHG; 1 = handled */
void     usbh_hub_int(uint32_t ws, uint32_t bitmap);
void     usbh_hub_timers(void);

/* job kinds, op kinds */
enum { J_NONE = 0, J_ENUM, J_HUBCHG, J_REMOVE, J_EPRESET
#ifdef AM_CORES_USB_KBD
       , J_KBDLED                       /* R0573 (KB-8.2): SET_REPORT(Output) for the Caps Lock LED */
#endif
};
enum { OP_NONE = 0, OP_CMD, OP_XFER, OP_TIMER, OP_RRESET, OP_HUBBIT };
enum { X_RUN = 1, X_RESETEP, X_CTT, X_STOP, X_SETDQ };
/* J_ENUM's phases (usb_enum.c; the hub's, usb_hub.c) */
enum {
    EN_BEGIN = 0, EN_RRESET, EN_E3, EN_E4, EN_E4R, EN_E6, EN_E6D, EN_E6E, EN_E7, EN_E9, EN_E9E, EN_E10, EN_E11A, EN_E11B,
    EN_E13, EN_E14, EN_E15, EN_E15W, EN_E16,
#ifdef AM_CORES_USB_KBD
    EN_E17 = 20, EN_E18,                 /* R0573 (KB-7.1, KB-7.9): SET_IDLE, SET_PROTOCOL(boot), before E16 */
#endif
    HR_SET = 30, HR_WAIT, HR_GPS, HR_CLR,
    HB_H1 = 40, HB_H2, HB_H3, HB_H5, HB_H5T, HB_W_GPS, HB_W_CLR,
    AB_DIS = 60, AB_DONE
};
enum { HC_NEXT = 0, HC_GS, HC_CLR };
enum { RM_PICK = 0, RM_STOP, RM_DIS };
enum { EP_BEGIN = 0, EP_RESET, EP_CF, EP_DQ };
#ifdef AM_CORES_USB_KBD
/* usb_kbd.c (R0573, KB-2, KB-5.3): the keyboard glue's eight entry points (K range) and the worker's calls into it */
void     usbh_kbd_init(void);
void     usbh_kbd_mount(uint32_t ws, uint32_t pi);
void     usbh_kbd_unmount(uint32_t ws, uint32_t pi);
void     usbh_kbd_report(uint32_t ws, uint32_t pi, uint32_t len);
void     usbh_kbd_dead(void);
int      usbh_kbd_arm_ok(uint32_t ws, uint32_t pi);          /* 1: the room test passed (arm); 0: held (KB-6.9) */
void     usbh_kbd_hold_poll(void);
uint32_t usbh_kbd_led_byte(void);                            /* the LED report's byte, read when the job starts (KB-8.2) */
#ifdef AM_CORES_USB_PTR
/* usb_kbd.c, R0574 (MJ-8.3, MJ-5.2): three extern helpers in the K range, NOT entry points: the worker never calls them */
usbh_pub_t usbh_kbd_publish(void);                           /* publishes the stage as one group; returns {published, dropped} frame counts */
uint32_t usbh_kbd_free(void);                                /* the ring's free bytes (one ldar of rd) */
uint32_t usbh_kbd_stage_guard(void);                         /* an overrun stage reset WITHOUT the keyboard's unit; returns the stage_n reached, else 0 */
/* usb_ptr.c, R0574 (MJ-5.2): the pointing glue's eight entry points (K range) */
void     usbh_ptr_init(uint64_t floor_period, uint64_t stat_period);
void     usbh_ptr_mount(uint32_t ws, uint32_t pi);
void     usbh_ptr_unmount(uint32_t ws, uint32_t pi);
void     usbh_ptr_report(uint32_t ws, uint32_t pi, uint32_t len);
void     usbh_ptr_dead(void);
int      usbh_ptr_arm_ok(uint32_t ws, uint32_t pi);          /* 1: the arm test passed; 0: held (every refusal sets the held flag) or, for a refused pad, never armed */
void     usbh_ptr_hold_poll(void);
void     usbh_ptr_tick(uint64_t now);
#ifdef AM_CORES_USB_PAD
/* usb_ptr.c, R0576 (SPEC OP-6.2; ADR-0090 A5.3): the NINTH entry point of the glue - the selection of a class 3/0/0 interface at E15's completion; returns the verdict, writes no record, calls no clock */
uint32_t usbh_ptr_pad_walk(uint32_t ws, uint32_t ifi, uint32_t len, usbh_padres_t *res);
#endif
#endif
#endif
/* shared between usb_enum.c and usb_hub.c */
void     usbh_op_cmd(uint32_t i, const uint32_t t[4]);
void     usbh_op_timer(uint32_t i, uint32_t ms);
void     usbh_abandon(uint32_t step, uint32_t cc, uint32_t try_);
void     usbh_enum_after_reset(uint32_t cls, uint32_t sctx);
void     usbh_enum_finish(void);
uint32_t usbh_buf8(uint32_t ws, uint32_t off);
void     usbh_dev_records(uint32_t ws);
int      usbh_ctl_result_retry(uint32_t step);

#endif /* AMINDS_HAL_RPI4_USB_HOST_H */
