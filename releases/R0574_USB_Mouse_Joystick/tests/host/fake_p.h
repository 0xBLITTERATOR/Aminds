/*
 * fake_k.h - R0573 Gate 3 (T-KBD): a COPY of R0568's fake_u.h (releases/R0568_USB_Enumeration/tests/host, not edited), extended with the boot
 * keyboard device model, the OUT data stage of the control model, the TT's Clear_TT_Buffer log and the harness hooks (the block at the end).
 * Original header (as fake_u.h): R0568 Gate 3 (spec revision 5, 11.1, 11.1a; revision 6, 11.1b, ADR-0090 A2.8: the models F1-F5, the interrupt Output
 * Endpoint Context write-back, DK_RECV, DK_HID5, DK_HIDBIG): the worker's fake - an xHCI controller (fake_xhc_u.c), a hub model with its
 * TT (fake_hub_u.c) and device models (fake_dev_u.c) - behind usb_host_hw.h's seam. Model in force: Opus 5.5. Every value is the spec's
 * statement or a convention of the fake itself (named), never an S2 source; the VL805's observed values are S1b's [OBS] where named.
 * Every protocol rule the spec lists is a recorded VIOLATION (fu_vio), and T-ENUM fails a scenario on any.
 */
#ifndef R0574_FAKE_P_H
#define R0574_FAKE_P_H

#include <stdint.h>
#include <stddef.h>
#include "usb_cells.h"

#define FU_TICK_HZ     54000000ull     /* the fake counter (spec 11.1) */
#define FU_WAKE        4096u           /* the event stream's period in ticks */
#define FU_XB          0x600000000ull  /* the controller's CPU base given in ctl (as core 0 fills it) */
#define FU_BAR         0x10000u
#define FU_PA          0x00400000ull   /* where the fake says usbh_dma lies */
#define FU_MS(n)       ((uint64_t)(n) * 54000ull)
#define FU_MAXDEV      24
#define FU_MAXHUB      8

/* the device kinds (spec 11.1's device models) */
enum { DK_NONE = 0, DK_HUB_HS, DK_HUB_FS, DK_KBD, DK_MOUSE, DK_PRO, DK_IAD, DK_SHORT, DK_MPS7, DK_CFG3000, DK_KBD3,
       DK_RECV, DK_HID5, DK_HIDBIG };   /* revision 6 (B9): the FS receiver (F4), five HID interfaces (N40), a HS 1,024-byte endpoint (N46) */
enum { SPD_LS = 2, SPD_FS = 1, SPD_HS = 3 };   /* the models' own classes */

typedef struct {
    int kind;
    int parent;          /* the hub model index (-1: a root port) */
    int port;            /* the root port or the hub port */
    int at_ms;           /* connect at this time (ms) */
    int detach_ms;       /* detach at this time (0 never) */
    int pro_variant_d;   /* the Competition Pro drops off at its report request */
    int reconnect_ms;    /* re-connect this long after a drop (0 never) */
    int cycle_ms;        /* plugged for this long, then unplugged for 100 ms, for ever (N19's command-ring wrap, N26) */
    /* revision 6 (B9) */
    int fold_at_ms;      /* F2: at this time the device departs; it is back fold_ms later, the detach and the attach folded into one hub
                          * status period (the port reads conn 1, en 0, c_conn 1; the device in the Default state) */
    int fold_ms;         /* F2's length; with pro_variant_d the drop itself is folded: back fold_ms after its departure */
    int drop_every;      /* the Competition Pro drops at its report-descriptor request at EVERY attach (S2's #39-#48 repeated #28-#35) */
    int keys_if;         /* F4: the interface carrying the keys, plus 1 (0: none) */
    int nak_all;         /* F4's NAK variant: every IN NAKed */
    int fold_us;         /* F2: microseconds added to fold_ms (N43 places the return inside a 1 ms window) */
} fu_devspec_t;

typedef struct {
    const char *name;
    /* the controller */
    int psic;                       /* the USB 2 capability's PSIC (default 1, A27) */
    uint32_t psi[6];                /* the dwords from 10h on (psi[0] = 10h, psi[1] = 14h, ...) */
    int psi_set;                    /* psi[] given (else A27's: 10h 0x01E00023, 14h 0) */
    int next_dw;                    /* the USB 2 capability's Next in dwords (default 8; 0 makes it the last) */
    int fail_14h_read;              /* N33 (l): any read of the capability's 14h is a violation */
    int ppc, pp0;                   /* HCCPARAMS1.PPC; port 1's PP = 0 at Run */
    int csz;
    uint32_t cap0;                  /* XB + 0 (default 0x01000020) */
    int cnr_stuck, hch0, hch_stuck, hcrst_stuck, pagesize_bad, slots4, spb129, xecp33, no_usb2, mem_bad, run_stuck;
    int ones_after_ms;              /* every MMIO read all-ones from this time (N24) */
    int hse_at_ms;
    int cmd_ignore_at_ms;           /* commands from this time are not executed (a timeout) */
    int crr_stuck;                  /* CRR never clears after the abort */
    int abort_race;                 /* the command's own Success completion after CA */
    int plant_guard_ms;             /* the harness calls usbh_hw_clean outside usbh_dma at this time */
    int root_speed;                 /* port 1's PORTSC speed after the reset (default 3) */
    int lsfs_refuse;                /* B2: every LS/FS Address Device answers 17 */
    int addr_fail;                  /* the first n Address Devices of LS/FS devices fail with code 4 */
    int w50;                        /* ctl.w50 (default 0x000138C0) */
    int torn;                       /* the torn event (N28) */
    int erf_burst_ms;               /* N18 */
    int no_drain;                   /* N26: core 0 not draining */
    int start2;                     /* N25 */
    /* the hub model at root port 1 */
    int hub_ports, hub_proto, hub_bint, hub_nports_desc;
    int hub_cfg_fail;               /* N31 */
    int hub_stall_once;             /* N11: a class request STALLs (twice: the hub abandoned) */
    int hub_disable_stall;          /* N13 C3-5 */
    int ped_stuck;                  /* N13 C3-5: a root port's PED reads 1 after the write */
    int no_hub;                     /* root port 1 carries a device directly */
    int root_dev_kind;
    /* the devices behind it */
    int ndev;
    fu_devspec_t dev[FU_MAXDEV];
    int run_ms;                     /* the scenario's length */
    /* Gate 3's second batch (spec 11.3 N4-N32), each a mechanism of 11.1 */
    int rd_stall_kind;              /* N11, N29: this kind's GET_DESCRIPTOR(HID report) STALLs */
    int tt_fail_kind;               /* N29: this kind's first GET_DESCRIPTOR(configuration) fails through the TT at its IN data stage */
    int int_miss_kind, int_miss_ms;        /* R0574 Gate 3 (mutant Q46): this kind's interrupt IN completes ONCE with CC_MISSED (Missed Service Error, 23) from int_miss_ms: counted only, no halt (usb_enum.c) */
    int int_err_kind, int_err_n, int_err_ms;   /* N12, N30: this kind's interrupt IN ends with a Transaction Error n times from int_err_ms */
    int oc_ms, oc_port;             /* N17: over-current on the internal hub's port at this time */
    int hub_detach_ms, hub_reattach_ms;        /* N21: the internal hub leaves root port 1, and returns */
    int ss_ms;                      /* N22: a USB 3 root port (port 2) connects */
    int late_ev;                    /* N20: a Transfer Event naming a slot just disabled */
    int wake_ticks;                 /* K23: the harness calls the step this often (spurious wakes; default FU_WAKE) */
    int int_err_idx;                /* K14: a Transaction Error on the TD at this index of a ring page (126: the TRB before the Link) */
    /* revision 6 (B9) */
    int fs_periodic_dead;           /* F5: FS periodic TDs behind the TT never completed [CONV, not a model of a mechanism]; T-READ2 (p3) only */
    int cconn_reset_kind;           /* N47: the hub raises C_PORT_CONNECTION at the start of this kind's port reset (once) */
    int root_fold_at_ms, root_fold_ms;   /* F2's root-port form (N44, N48): CCS 1, PED 0, CSC 1 and a Port Status Change Event */
    int root_fold2_on_stop;         /* N48: a second folded change raised when the first removal's Stop Endpoint or Disable Slot arrives */
    /* R0573 (T-KBD): the keyboard devices' class requests; index 0 SET_IDLE, 1 SET_PROTOCOL, 2 SET_REPORT */
    int kreq_mode[3];               /* FK_OK, FK_STALL, FK_TIMEOUT (no completion), FK_ERR (Transaction Error) */
    int kreq_stage[3];              /* where a failure lands: 1 the Data stage (SET_REPORT only), 2 the Status stage (the default) */
    int kreq_n[3];                  /* the first n attempts fail (0: every attempt) */
    int kreq_if;                    /* the failures apply to this interface only, when kreq_if_set */
    int kreq_if_set;
    int kreq_delay_ms;              /* FK_SLOW's answer time */
    /* R0574 */
    int kreq_mouse;                 /* the kreq_* answers apply to the mouse kinds (DK_MOUSE, DK_MOUSE8) instead of the keyboards */
    int gen_rdlen;                  /* DK_GEN3's report descriptor length */
    uint64_t cnt_off;               /* added to the counter the worker reads (a start near the 64-bit wrap) */
    /* R0574 N-4 (R-USB-EPRESET-IDX): a Transaction Error on ONE endpoint (ep_err_ep, the endpoint NUMBER 1..15) of this kind, ep_err_n times from ep_err_ms; the device is left at DATA1 as int_err_kind's */
    int ep_err_kind, ep_err_ep, ep_err_n, ep_err_ms;
} fu_scenario_t;

/* R0573 (T-KBD) ---------------------------------------------------------------------------------------------------------------- */
enum { FK_OK = 0, FK_STALL, FK_TIMEOUT, FK_ERR, FK_SLOW };   /* FK_SLOW: success after kreq_delay_ms */
typedef struct { uint8_t bytes[64]; int len; } fk_rep_t;   /* R0574: 64 bytes (the pad's report is 9, mps 64) */
#define DK_MOUSE8 21                /* R0574: a LS boot mouse with an 8-byte interrupt endpoint (a 4- or 5-byte report fits; DK_MOUSE has mps 4, S2b #17) */
#define DK_MOUSE2 23                /* R0574: a LS boot mouse with TWO boot mouse interfaces (3/1/2 both; endpoints 0x81, 0x82), R-USB-PTR-MULTI */
#define DK_GEN3 22                  /* R0574: a FS device with ONE HID interface 3/0/0 whose report descriptor length is the scenario's gen_rdlen (the descriptor dump, MJ-9) */
#define DK_MIXKP 24                 /* R0574 N-4: a FS device with FOUR HID interfaces 3/0/0, 3/0/0, 3/1/1, 3/1/2 (endpoints 0x81..0x84): the keyboard is pipe 2, the mouse pipe 3 */
#define DK_MIXPK 25                 /* R0574 N-4: the same with the mouse at pipe 2 (3/1/2) and the keyboard at pipe 3 (3/1/1) */
#define DK_KBD2 20                  /* a LS keyboard with TWO boot interfaces (3/1/1 both; endpoints 0x81, 0x82) */
typedef struct {                    /* one class request the keyboard device model received */
    uint32_t rt, rq, wv, wi, wl;
    int data;                       /* the OUT data byte (the TRB's immediate data), -1 without a data stage */
    int attempt;                    /* 1-based count for this request kind */
    int outcome;                    /* FK_* */
    uint32_t trb[3][4];             /* the Setup, Data and Status TRBs as the controller read them from DRAM (the Data one zero without a data stage) */
    uint64_t ms;
} fk_req_t;
typedef struct { uint32_t wv; int tt_busy; uint32_t expect; uint64_t ms; } fk_ctt_t;
extern void (*fk_hook)(uint64_t ms);                    /* called every step of the harness's loop, before the worker's step */
extern void (*fk_prestart)(usb_cells_t *c);             /* called with the cells before ctl.start is set (core 0's tables) */
usb_cells_t *fk_cells(void);
int  fk_dev_class(int d, fk_req_t *q, int *outcome, int *stage);
int  fk_nreq(void);
const fk_req_t *fk_req(int i);
int  fk_nctt(void);
const fk_ctt_t *fk_ctt(int i);
void fk_report(int spec, int ep, const uint8_t *b, int len);   /* queue a report of spec device `spec`'s endpoint ep (the device NAKs until a TD is armed) */
int  fk_pending(int spec, int ep);                             /* reports queued and not yet taken */
void fk_unplug(int spec);
int  fk_nclass(void);                                          /* R0574: every class request (bmRequestType 0x21) of ANY device kind, in order (fk_req holds those of the scripted kinds) */
const fk_req_t *fk_class(int i);
int  fk_class_kind(int i);                                     /* the device kind that received it */
void fk_reset(void);


/* the harness */
void fu_run(const fu_scenario_t *sc, char *out, size_t cap);   /* runs the scenario; out = the transcript (record lines) */
const char *fu_violations(void);

/* internal: shared between the three fake files */
extern uint64_t fu_t;
void fu_vio(const char *fmt, ...);
uint64_t fu_now_ms(void);

/* the device side, as the controller's transfer engine sees it (fake_dev_u.c / fake_hub_u.c) */
typedef struct {
    int used, kind, speed, addr, at0;      /* at0: at address 0 since its port reset */
    int parent, port, connected, enabled, powered;
    int toggle[16], host_reset[16];
    int pending_drop;
    int next_report_ms;
    int cfg;
    int hubi;                               /* its hub model, for a hub */
    int missed_done;                        /* R0574 Gate 3: the Missed Service Error was given */
    int int_errs;                           /* N12, N30: Transaction Errors given so far */
    uint64_t gone_at;
    int fold_pending;                       /* F2: departed, back at fold_back (ms) */
    uint64_t fold_back;                     /* in fake ticks */
    int next_ep_ms[16];                     /* F4: per-endpoint report times */
    int ident2;                             /* R0574: the Competition Pro came back as 0738:2217 after its drop at the report-descriptor request */
} fu_dev_t;

extern fu_dev_t fu_devs[FU_MAXDEV];
int  fu_dev_control(int d, uint32_t setup0, uint32_t setup1, uint8_t *buf, uint32_t *len, int *stall);
int  fu_dev_report(int d, int ep, uint8_t *buf, uint32_t mps, uint32_t *len);   /* 1 a report now */
void fu_dev_tick(void);
int  fu_dev_find(int parent, int port);
int  fu_hub_bitmap(int hubdev, uint8_t *buf, uint32_t *len);
void fu_hub_reset_models(const fu_scenario_t *sc);
int  fu_hub_control(int d, uint32_t setup0, uint32_t setup1, uint8_t *buf, uint32_t *len, int *stall);
void fu_hub_tick(void);
int  fu_hub_tt_ok(int d, const uint32_t *slotctx, int *busy);
void fu_hub_tt_fail(int d, uint32_t setup0, int dir_in);
int  fu_hub_dev(int h);
int  fu_hub_nports(int h);
uint64_t fu_mmio_reads(void);
extern uint64_t fu_cnt_off;
extern const fu_scenario_t *fu_sc;          /* the running scenario (the device and hub models read their fields) */
uint64_t fu_idle_mmio(void);               /* MMIO reads made in polls that consumed no event, from 4 s on (K24) */
uint64_t fu_polls_per_s(void);             /* the worker's polls per fake second over the run (K23) */
int fu_ctt_count(void);
int fu_torn_done(void);
int fu_hub_tt_of(int d);                   /* the HS hub isolating a LS/FS device (-1: none, no TT) */
int fu_rd_requests(int kind);              /* GET_DESCRIPTOR(HID report) requests devices of this kind received (N45, K93) */
void fu_dev_reset_counts(void);                    /* N28: the torn event was written and its first read straddled it */                    /* ClearTTBuffer requests the hubs received (K43, K50) */

#endif
