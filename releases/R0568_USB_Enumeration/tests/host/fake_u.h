/*
 * fake_u.h - R0568 Gate 3 (spec revision 5, 11.1, 11.1a): the worker's fake - an xHCI controller (fake_xhc_u.c), a hub model with its
 * TT (fake_hub_u.c) and device models (fake_dev_u.c) - behind usb_host_hw.h's seam. Model in force: Opus 5.5. Every value is the spec's
 * statement or a convention of the fake itself (named), never an S2 source; the VL805's observed values are S1b's [OBS] where named.
 * Every protocol rule the spec lists is a recorded VIOLATION (fu_vio), and T-ENUM fails a scenario on any.
 */
#ifndef R0568_FAKE_U_H
#define R0568_FAKE_U_H

#include <stdint.h>
#include <stddef.h>

#define FU_TICK_HZ     54000000ull     /* the fake counter (spec 11.1) */
#define FU_WAKE        4096u           /* the event stream's period in ticks */
#define FU_XB          0x600000000ull  /* the controller's CPU base given in ctl (as core 0 fills it) */
#define FU_BAR         0x10000u
#define FU_PA          0x00400000ull   /* where the fake says usbh_dma lies */
#define FU_MS(n)       ((uint64_t)(n) * 54000ull)
#define FU_MAXDEV      24
#define FU_MAXHUB      8

/* the device kinds (spec 11.1's device models) */
enum { DK_NONE = 0, DK_HUB_HS, DK_HUB_FS, DK_KBD, DK_MOUSE, DK_PRO, DK_IAD, DK_SHORT, DK_MPS7, DK_CFG3000, DK_KBD3 };
enum { SPD_LS = 2, SPD_FS = 1, SPD_HS = 3 };   /* the models' own classes */

typedef struct {
    int kind;
    int parent;          /* the hub model index (-1: a root port) */
    int port;            /* the root port or the hub port */
    int at_ms;           /* connect at this time (ms) */
    int detach_ms;       /* detach at this time (0 never) */
    int pro_variant_d;   /* the Competition Pro drops off at its report request */
    int reconnect_ms;    /* re-connect this long after a drop (0 never) */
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
} fu_scenario_t;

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
    uint64_t gone_at;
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

#endif
