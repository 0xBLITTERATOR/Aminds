/*
 * pcie_rpi4.h - R0567 (ADR-0089 D1, D5; RATIFIED by Francesco 2026-11-23, "a: ratifico (D1 a) (Recommended)"): the BCM2711 PCIe
 * root complex, as the USB board probe uses it. Built only with AMINDS_USB_PROBE (src/hal/rpi4/CMakeLists.txt); no default image
 * includes this header (ADR-0089 D2.3).
 *
 * THE ONE DEFINITION of every address of the path (ADR-0089 D1.1; Gate 2 C-4; Manifest 16.3, 7.2): mmu.c's two block addresses
 * (under #ifdef AM_USB_PROBE), the controller's CPU address XB and the window registers' values are DERIVED from the seven
 * PCIE_RPI4_* constants below and spelled nowhere else (releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh (f)).
 *
 * Grades (ADR-0089, "Citation forms"): every register offset, bit and value of the root complex is [HYP], one witness (ADR-0088
 * S2), read at the pin and never copied: Linux drivers/pci/controller/pcie-brcmstb.c at adc21867 ("Linux :n"), U-Boot
 * drivers/pci/pcie_brcmstb.c at 55084065 ("U-Boot :n"). The address map is the BCM2711 ARM Peripherals' [PRIMARY]. The PCI
 * configuration header's field positions are [S4-HYP] (ADR-0088 S4: Intel 615212-003 Table 14-1).
 */
#ifndef AMINDS_HAL_RPI4_PCIE_RPI4_H
#define AMINDS_HAL_RPI4_PCIE_RPI4_H

#include <stdint.h>

/* ---- The addresses of the path (spec 3) ---------------------------------------------------------------------------------- */
#define PCIE_RPI4_RC_BASE   0xFD500000ull   /* the root complex's block: Linux bcm2711.dtsi:555-557 (0x7d500000) through the
                                             * BCM2711 ARM Peripherals 1.2.4's legacy-to-low-peripheral rule [HYP offset] (H1) */
#define PCIE_RPI4_RC_SIZE   0x9310ull       /* the same device-tree reg */
#define PCIE_RPI4_OUT_CPU   0x600000000ull  /* the outbound window's CPU base: BCM2711 ARM Peripherals Figure 1 (PCIe in the
                                             * ARM's view); the DT ranges, bcm2711.dtsi:577-578 */
#define PCIE_RPI4_OUT_PCIE  0xF8000000ull   /* its PCIe base (the DT ranges); BAR0 is placed here (spec S8) */
#define PCIE_RPI4_OUT_SIZE  0x04000000ull   /* 64 MB (the DT ranges) */
#define PCIE_RPI4_IN_SIZE   0x100000000ull  /* the inbound window, 4 GiB at PCIe 0 -> CPU 0 (ADR-0089 D5.3, the session's choice
                                             * under his instruction, ratified) */
#define PCIE_RPI4_DMA_LIMIT 0xC0000000ull   /* the DT dma-ranges, 3 GB (bcm2711.dtsi:584-585; ADR-0089 D4.4): the probe's DMA
                                             * block must lie wholly below it */

/* ---- The root complex's registers, offsets from PCIE_RPI4_RC_BASE (spec 6.2; every one [HYP], H2) ------------------------- */
#define PCIE_RPI4_REVISION        0x406Cu   /* Linux :109 */
#define PCIE_RPI4_STATUS          0x4068u   /* Linux :103-107 */
#define PCIE_RPI4_STATUS_PORT     0x00000080u   /* bit 7: root-complex mode (Linux :684-692) */
#define PCIE_RPI4_STATUS_LINK     0x00000030u   /* bits 5 (DL_ACTIVE) and 4 (PHYLINKUP): the link is up when both are set (H4) */
#define PCIE_RPI4_SW_INIT_1       0x9210u   /* Linux :1661, pcie_offsets[RGR1_SW_INIT_1] (bcm2711_cfg, :1699-1705) */
#define PCIE_RPI4_SW_INIT_PERST   0x00000001u   /* bit 0: PERST# asserted (Linux :152) (H3) */
#define PCIE_RPI4_SW_INIT_BRIDGE  0x00000002u   /* bit 1: the bridge reset (Linux :155) (H3) */
#define PCIE_RPI4_HARD_DEBUG      0x4204u   /* Linux :1664 */
#define PCIE_RPI4_HARD_DEBUG_IDDQ 0x08000000u   /* SERDES_IDDQ, bit 27 (Linux :131) */
#define PCIE_RPI4_MISC_CTRL       0x4008u   /* Linux :58-65 */
#define PCIE_RPI4_MISC_RCB_64B    0x00000080u
#define PCIE_RPI4_MISC_RCB_MPS    0x00000400u
#define PCIE_RPI4_MISC_SCB_ACCESS 0x00001000u
#define PCIE_RPI4_MISC_CFG_UR     0x00002000u   /* CFG_READ_UR_MODE: an unsupported configuration read answers all-ones [HYP, :62] */
#define PCIE_RPI4_MISC_MAX_BURST  0x00300000u   /* written 0 = 128 bytes on BCM2711 (Linux :1076) */
#define PCIE_RPI4_MISC_SCB0_SHIFT 27u
#define PCIE_RPI4_MISC_SCB0_MASK  (0x1Fu << PCIE_RPI4_MISC_SCB0_SHIFT)
#define PCIE_RPI4_RC_BAR1_LO      0x402Cu   /* brcm_bar_reg_offset, 0x402C + 8 * (bar - 1) (Linux :971-977); size 4:0 (:86-87) */
#define PCIE_RPI4_RC_BAR2_LO      0x4034u
#define PCIE_RPI4_RC_BAR2_HI      0x4038u
#define PCIE_RPI4_RC_BAR3_LO      0x403Cu
#define PCIE_RPI4_RC_BAR_SIZE     0x0000001Fu   /* the size field, log2(size) - 15 for 64 KB .. 32 GB (Linux :305-317) */
#define PCIE_RPI4_PRIV1_ID_VAL3   0x043Cu   /* class, 23:0 (Linux :45-46) */
#define PCIE_RPI4_ID_VAL3_CLASS   0x00FFFFFFu
#define PCIE_RPI4_CLASS_BRIDGE    0x00060400u   /* PCI-to-PCI bridge (Linux :1140-1148) */
#define PCIE_RPI4_PRIV1_LINK_CAP  0x04DCu   /* ASPM support, 11:10 (Linux :48-49) */
#define PCIE_RPI4_LINK_CAP_ASPM   0x00000C00u
#define PCIE_RPI4_VENDOR_REG1     0x0188u   /* the inbound endian mode, 3:2 (Linux :41-43) */
#define PCIE_RPI4_VENDOR_ENDIAN   0x0000000Cu
#define PCIE_RPI4_WIN0_LO         0x400Cu   /* the outbound window 0's PCIe address (Linux :70-75) */
#define PCIE_RPI4_WIN0_HI         0x4010u
#define PCIE_RPI4_BASE_LIMIT      0x4070u   /* limit 31:20, base 15:4, in MB (Linux :113-115) */
#define PCIE_RPI4_BASE_LIMIT_MASK 0xFFF0FFF0u
#define PCIE_RPI4_BASE_HI         0x4080u   /* 7:0 (Linux :119-126) */
#define PCIE_RPI4_LIMIT_HI        0x4084u
#define PCIE_RPI4_HI_MASK         0x000000FFu
#define PCIE_RPI4_MDIO_ADDR       0x1100u   /* Linux :54-56; the packet :174-183 */
#define PCIE_RPI4_MDIO_WR         0x1104u
#define PCIE_RPI4_MDIO_RD         0x1108u
#define PCIE_RPI4_MDIO_DONE       0x80000000u   /* bit 31 */
#define PCIE_RPI4_MDIO_DATA       0x7FFFFFFFu
#define PCIE_RPI4_MDIO_CMD_READ   1u
#define PCIE_RPI4_MDIO_CMD_WRITE  0u
#define PCIE_RPI4_SSC_REGS_ADDR   0x1Fu     /* SSC: Linux :184-191, :367-401; U-Boot :376-411 */
#define PCIE_RPI4_SSC_REGS_VALUE  0x1100u
#define PCIE_RPI4_SSC_CNTL        0x2u
#define PCIE_RPI4_SSC_CNTL_EN     0xC000u   /* OVRD_EN | OVRD_VAL */
#define PCIE_RPI4_SSC_STATUS      0x1u
#define PCIE_RPI4_SSC_STATUS_SSC  10u       /* bit 10 */
#define PCIE_RPI4_SSC_STATUS_PLL  11u       /* bit 11 */
#define PCIE_RPI4_LNKSTA_DWORD    0x00BCu   /* the PCIe capability at 0xAC (Linux :38); Link Status at +0x12 = 31:16 of this dword
                                             * [HYP, H17] */
#define PCIE_RPI4_EXT_CFG_INDEX   0x9000u   /* Linux :149-150; brcm_pcie_map_bus :703-722 */
#define PCIE_RPI4_EXT_CFG_DATA    0x8000u

/* ---- The PCI configuration header (bus 0 = the root port at RC + 0; bus 1 = the device) [S4-HYP] ----------------------------- */
#define PCIE_RPI4_CFG_ID          0x00u
#define PCIE_RPI4_CFG_CMD         0x04u     /* Command 15:0 (memory space bit 1, bus master bit 2), Status 31:16 */
#define PCIE_RPI4_CFG_CLASS       0x08u
#define PCIE_RPI4_CFG_HDR         0x0Cu     /* header type 23:16 */
#define PCIE_RPI4_CFG_BAR0        0x10u
#define PCIE_RPI4_CFG_BAR1        0x14u
#define PCIE_RPI4_CFG_BUS         0x18u     /* Type 1: primary 7:0, secondary 15:8, subordinate 23:16 */
#define PCIE_RPI4_CFG_BUS_MASK    0x00FFFFFFu
#define PCIE_RPI4_CFG_MEM         0x20u     /* Type 1: memory base 15:4, limit 31:20 (address bits 31:20) */
#define PCIE_RPI4_CMD_MEM_MASTER  0x00000006u   /* memory space | bus master */
#define PCIE_RPI4_CMD_HALF        0x0000FFFFu   /* the Command register, bits 15:0 of the dword at 04h; bits 31:16 are Status.
                                             * Type 1 (the root port): "4h 2 PCI Command (PCICMD)", "6h 2 PCI Status (PCISTS)" -
                                             * Intel 615212-003 Table 14-1, PDF p.336 [VENDOR; ADR-0088 S3: offsets and bit positions
                                             * of standard header fields]; Type 0 (the VL805, the same layout): "Status | Command" at
                                             * 04h - xHCI 1.2c §5.2.1, Figure 5-1, p.340 [PRIMARY, ADR-0088 S1]. Used by S5's write
                                             * (keep Command, write Status 0) and, from revision 5, by S5's check, which compares this
                                             * half only (ADR-0089 Amendment A1, A1.5; the access types of the Status bits are not
                                             * used) */
#define PCIE_RPI4_ALL_ONES        0xFFFFFFFFu   /* an unsupported-request answer */

/* ---- The encoders (spec 6, S2, S4, S5; T-ENC checks every value against the spec's hand-derived literal) --------------------- */
uint32_t pcie_rpi4_bar_size_code(uint64_t size);           /* log2(size) - 15 */
uint32_t pcie_rpi4_misc_ctrl_mask(void);                    /* 0xF8303480 */
uint32_t pcie_rpi4_misc_ctrl_value(uint64_t inbound_size);  /* 0x88003480 for 4 GiB */
uint32_t pcie_rpi4_win_base_limit(uint64_t cpu, uint64_t size);
uint32_t pcie_rpi4_win_base_hi(uint64_t cpu);
uint32_t pcie_rpi4_win_limit_hi(uint64_t cpu, uint64_t size);
uint32_t pcie_rpi4_bridge_mem(uint64_t pcie, uint64_t size);
uint32_t pcie_rpi4_bridge_bus(uint32_t primary, uint32_t secondary, uint32_t subordinate);
uint32_t pcie_rpi4_cfg_index(uint32_t bus, uint32_t dev, uint32_t fn);
uint32_t pcie_rpi4_mdio_pkt(uint32_t port, uint32_t regad, uint32_t cmd);
uint32_t pcie_rpi4_ssc_cntl_data(uint32_t c);               /* (c | 0xC000) & 0xFFFF */

/* ---- The accesses (every one through usb_probe_hw.h) --------------------------------------------------------------------- */
uint32_t pcie_rpi4_rd(uint32_t off);                        /* a root-complex register */
void     pcie_rpi4_wr(uint32_t off, uint32_t v);
void     pcie_rpi4_rmw(uint32_t off, uint32_t mask, uint32_t val, uint32_t *w, uint32_t *r);
void     pcie_rpi4_wrr(uint32_t off, uint32_t v, uint32_t *w, uint32_t *r);  /* a write, then its readback */
int      pcie_rpi4_link_up(void);                           /* STATUS & 0x30 == 0x30, read now */
int      pcie_rpi4_cfg1_rd(uint32_t off, uint32_t *v);      /* 0 = the link is down: no access was made (Linux :714) */
int      pcie_rpi4_cfg1_wr(uint32_t off, uint32_t v);
void     pcie_rpi4_wait_us(uint64_t us);
uint64_t pcie_rpi4_us_since(uint64_t t0);

/* S1 .. S5's register work (the probe prints; spec 1: pcie_rpi4 holds S0-S5 and configuration access, no xHCI knowledge) */
typedef struct {
    uint32_t swinit, hdbg;                              /* S1: the last readbacks */
    int released;                                       /* revision 5 (A1.3): the release's readback showed bit 1 = 0; if 0,
                                                         * HARD_DEBUG was not touched (hdbg is not meaningful) */
} pcie_rpi4_reset_t;
void pcie_rpi4_reset(pcie_rpi4_reset_t *o);              /* S1 */

enum { PCIE_RPI4_CFG_N = 13 };                            /* S2's pairs, in L4's order */
typedef struct {
    uint32_t w[PCIE_RPI4_CFG_N], r[PCIE_RPI4_CFG_N];
    uint32_t status;
} pcie_rpi4_cfg_t;
void pcie_rpi4_configure(pcie_rpi4_cfg_t *o);            /* S2 */

typedef struct {
    int up;
    uint64_t t_us;
    uint32_t status;
} pcie_rpi4_link_t;
void pcie_rpi4_perst_release(pcie_rpi4_link_t *o);       /* S3 */

typedef struct {
    int err;                                              /* an MDIO timeout */
    uint32_t ssc, pll, lnksta;
} pcie_rpi4_ssc_t;
void pcie_rpi4_ssc(pcie_rpi4_ssc_t *o);                  /* S4 */

typedef struct {
    uint32_t id, cls, hdr;
    uint32_t bus_w, bus_r, mem_w, mem_r, cmd_w, cmd_r;
} pcie_rpi4_bridge_t;
void pcie_rpi4_bridge(pcie_rpi4_bridge_t *o);            /* S5 */

#endif /* AMINDS_HAL_RPI4_PCIE_RPI4_H */
