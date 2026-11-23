/*
 * fake_xhc.h - R0567 Gate 3 (spec 11, T-SEQ): the scripted fake behind usb_probe_hw.h's seam. Model in force: Opus 5.5.
 *
 * It models, from the spec's own statements (never from an S2 source): the root complex's register file with per-register write
 * masks, PERST# and a link that comes up after a scripted delay, the MDIO port, bus-1 configuration space behind EXT_CFG_INDEX/DATA,
 * the VideoCore's answer to each property tag, a VL805 whose word 0x50 changes only after a recognised notify of a scripted form, the
 * xHCI's capability, operational, runtime and doorbell registers with the CNR and HCRST rules (xHCI 1.2c p.360, p.365), the command
 * and event rings, and a NON-COHERENT DMA model: the controller reads only what usbp_hw_clean or usbp_hw_civac pushed to its "DRAM"
 * image, and its writes reach the CPU only through usbp_hw_civac of the line. Every protocol rule the spec names is a recorded
 * VIOLATION (fake_violations), and the test fails on any.
 *
 * Revision 5 (ADR-0089 Amendment A1, RATIFIED by Francesco 2026-11-23; spec revision 5, A1.9 / T-SEQ), every value from S1's capture C2
 * [OBS]: SW_INIT_1 = 0x00000003 at the start; a VIOLATION on any read or write of a root-complex offset other than SW_INIT_1 (0x9210)
 * while its bit 1 (the bridge reset) is set, checked FIRST in the root complex's branches of usbp_hw_rd32 and usbp_hw_wr32 (before the
 * STATUS, MDIO and EXT_CFG special cases), such a read returning 0 and setting the fake's ISR_EL1.A (a model of C2's association
 * [INF], not a fact); a VIOLATION on any write of SW_INIT_1 that sets bit 1 after the guard read (a read showing bit 1 = 0 after a write
 * clearing it; A1.2 (ii)); the Status half's bit 20 read-only 1 at RC + 0x04; the VL805's Command = 0x00000146 after a recognised
 * notify; port 1 after Run 0x400202E1 with one type 34 event for port 1 (code 1); under A1.11 (a), a VIOLATION "BAR sized with memory
 * decode on" on a write of all-ones to the device's 0x10/0x14 while its Command bit 1 is set; and the end-of-scenario rule of (a).
 */
#ifndef R0567_FAKE_XHC_H
#define R0567_FAKE_XHC_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    int dma_bad;                 /* usbp_hw_dma_ok answers 0 */
    uint32_t rc_stuck_off;       /* a root-complex register whose bits rc_stuck_bits ignore writes (0 = none) */
    uint32_t rc_stuck_bits;
    int endpoint;                /* STATUS bit 7 clear */
    int64_t link_delay_us;       /* the link comes up this long after PERST# release; -1 never */
    int mdio_timeout;            /* MDIO writes never complete */
    int64_t id_delay_us;         /* the device ID reads all-ones this long after the link came up; -1 forever */
    int link_lost_after_notify;  /* the link drops at the notify's reply and stays down */
    int link_bounce;             /* the link drops for 300 us inside the 1 ms watch */
    int handler_base_limit;      /* the notify's handler rewrites BASE_LIMIT */
    char fw_form;                /* the form whose (recognised) notify loads the firmware: 'A', 'B', or 0 (none) */
    int unrecognised_a;          /* form A's tag is not recognised (the response bit stays clear) */
    int w50_still;               /* the word 0x50 does not change on the load */
    uint32_t w50_pre, w50_post;  /* the word before and after the load */
    int fw_preloaded;            /* the firmware is already loaded before any notify (with w50_pre >= the threshold: pre=1) */
    int ones_after_a;            /* after form A, the device's id and w50 read all-ones until form B */
    int bar_type;                /* 0 32-bit, 1 type 1, 2 64-bit (default 2) */
    uint32_t bar_size;           /* default 0x10000 */
    int bar_4g;                  /* a 64-bit BAR of 4 GB or more */
    uint32_t cap0;               /* XB + 0x00 (CAPLENGTH, HCIVERSION); default 0x01000020 */
    int sts_ones;                /* USBSTS always reads all-ones (the controller silent) */
    int cnr_stuck;               /* CNR never clears after the load */
    int link_lost_at_cmd;        /* the link drops when the device's Command register is written with memory space on */
    int hch0_before_reset;       /* the controller runs (HCH = 0) when the probe arrives */
    int hcrst_stuck;             /* HCRST never clears (CNR reads 0) */
    int hcrst_cnr_stuck;         /* HCRST clears, CNR stays 1 */
    uint32_t hcs1, hcs2, hcc1, dboff, rtsoff, pagesize;   /* 0 = the default */
    int pagesize_zero;
    int xecp_chain;              /* N entries of id 1 (0 = the default three-entry chain) */
    int run_stuck;               /* HCH never clears after Run */
    int psc_events;              /* Port Status Change Events emitted at Run */
    int torn_once;               /* the first event is read torn once */
    int dram_corrupt;            /* the ERST entry is changed in DRAM at the block's clean */
    int noop_ignore;             /* the doorbell is not answered */
    uint32_t noop_code, enslot_code;   /* default 1 */
    int stop_stuck;              /* HCH never sets after Stop */
    int sts_ones_after_stop;     /* USBSTS reads all-ones after any write clearing R/S while running */
    int isr_at_l0, isr_at_run;   /* ISR_EL1.A reads 1 from the start, or from the Run write */
    /* revision 5 (ADR-0089 Amendment A1, A1.9; every default value from S1's capture C2 [OBS]) */
    int swinit0_zero;            /* SW_INIT_1 reads 0 at the start (the default is C2's 0x00000003: bridge reset and PERST# asserted) */
    int bridge_stuck;            /* SW_INIT_1 bit 1 ignores a write that clears it */
    int isr_at_mbox;             /* ISR_EL1.A becomes 1 at the first mailbox call (an SError pending by L1) */
    int isr_at_swinit;           /* ISR_EL1.A becomes 1 at the first SW_INIT_1 read (pending by L2) */
} fake_script_t;

void fake_reset(const fake_script_t *s);
const char *fake_transcript(void);
const char *fake_violations(void);          /* "" if none */
int fake_end_check(char *why, size_t n);     /* the end-of-scenario rule: 1 holds */
int fake_dcbaap_written(void);
int fake_xb_accesses(void);
int fake_usbcmd_reads_after_fail(void);      /* USBCMD reads after the last FAIL line was printed */
int fake_usbsts_reads_after_fail(void);
uint32_t fake_mbox_count(void);
uint32_t fake_mbox_tag(uint32_t i);
uint32_t fake_mbox_req(uint32_t i);

#endif
