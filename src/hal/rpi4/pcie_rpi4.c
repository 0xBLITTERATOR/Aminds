/*
 * pcie_rpi4.c - R0567 (ADR-0089 D1, D5; RATIFIED by Francesco 2026-11-23, "a: ratifico (D1 a) (Recommended)"; spec 6, S1-S5): the
 * BCM2711 PCIe root complex for the USB board probe - its register block, the reset, the windows, the link, the spread spectrum,
 * the bridge header and configuration access to bus 1. No xHCI knowledge; no printing (usb_probe.c prints every line). Built only
 * with AMINDS_USB_PROBE. Every hardware touch goes through usb_probe_hw.h.
 *
 * Every register fact is [HYP], one witness (ADR-0088 S2), cited at the pin in pcie_rpi4.h and in spec 6; nothing here is copied,
 * translated or paraphrased from an S2 source line by line ("decisione b"): the spec states each fact in its own words and this file
 * is written from the spec. Configuration accesses are 32-bit only, read-modify-write where a field shares a dword (ADR-0089 D5.3).
 */
#include "pcie_rpi4.h"
#include "usb_probe_hw.h"

#define PCIE_RPI4_BAR_MIN_LOG2   15u       /* the size encoding: log2(size) - 15 (Linux :305-317) */
#define PCIE_RPI4_MB_SHIFT       20u
#define PCIE_RPI4_LOW12          0xFFFu
#define PCIE_RPI4_BRIDGE_SHIFT   16u       /* the Type 1 memory base/limit hold address bits 31:20 in 15:4 and 31:20 */
#define PCIE_RPI4_BRIDGE_FIELD   0xFFF0u
#define PCIE_RPI4_US_PER_S       1000000ull

/* the waits of S1-S4 (ADR-0089, "Conventions declared") */
#define PCIE_RPI4_RESET_WAIT_US  200u      /* S1: the top of Linux's usleep_range(100, 200) */
#define PCIE_RPI4_PERST_WAIT_US  100000u   /* S3: 100 ms after PERST# release */
#define PCIE_RPI4_LINK_POLL_US   1000u     /* S3: 1 ms polls */
#define PCIE_RPI4_LINK_MORE_US   1000000u  /* S3: up to 1,000 ms more */
#define PCIE_RPI4_MDIO_POLL_US   10u       /* S4: every 10 us */
#define PCIE_RPI4_MDIO_MAX_US    100u      /* S4: up to 100 us */
#define PCIE_RPI4_SSC_WAIT_US    2000u     /* S4: the top of Linux's usleep_range(1000, 2000) */
#define PCIE_RPI4_BUS1           1u

/* ---- encoders ------------------------------------------------------------------------------------------------------------ */

static uint32_t pcie_rpi4_log2(uint64_t v)
{
    uint32_t n = 0u;

    while (v > 1ull) {
        v >>= 1;
        n++;
    }
    return n;
}

uint32_t pcie_rpi4_bar_size_code(uint64_t size)
{
    return (pcie_rpi4_log2(size) - PCIE_RPI4_BAR_MIN_LOG2) & PCIE_RPI4_RC_BAR_SIZE;
}

uint32_t pcie_rpi4_misc_ctrl_mask(void)
{
    return PCIE_RPI4_MISC_SCB0_MASK | PCIE_RPI4_MISC_MAX_BURST | PCIE_RPI4_MISC_CFG_UR | PCIE_RPI4_MISC_SCB_ACCESS
         | PCIE_RPI4_MISC_RCB_MPS | PCIE_RPI4_MISC_RCB_64B;
}

uint32_t pcie_rpi4_misc_ctrl_value(uint64_t inbound_size)
{
    /* SCB0_SIZE = ilog2(size) - 15 (Linux :1106-1110); MAX_BURST 0; the four mode bits set (Linux :1085-1114; ADR-0089 D5.3) */
    return (pcie_rpi4_bar_size_code(inbound_size) << PCIE_RPI4_MISC_SCB0_SHIFT) | PCIE_RPI4_MISC_CFG_UR
         | PCIE_RPI4_MISC_SCB_ACCESS | PCIE_RPI4_MISC_RCB_MPS | PCIE_RPI4_MISC_RCB_64B;
}

uint32_t pcie_rpi4_win_base_limit(uint64_t cpu, uint64_t size)
{
    uint32_t base_mb = (uint32_t)(cpu >> PCIE_RPI4_MB_SHIFT);
    uint32_t limit_mb = (uint32_t)((cpu + size - 1ull) >> PCIE_RPI4_MB_SHIFT);

    return ((limit_mb & PCIE_RPI4_LOW12) << 20) | ((base_mb & PCIE_RPI4_LOW12) << 4);   /* Linux :424-433 */
}

uint32_t pcie_rpi4_win_base_hi(uint64_t cpu)
{
    return (uint32_t)(cpu >> PCIE_RPI4_MB_SHIFT) >> 12;   /* Linux :438-446 */
}

uint32_t pcie_rpi4_win_limit_hi(uint64_t cpu, uint64_t size)
{
    return (uint32_t)((cpu + size - 1ull) >> PCIE_RPI4_MB_SHIFT) >> 12;   /* Linux :447-456 */
}

uint32_t pcie_rpi4_bridge_mem(uint64_t pcie, uint64_t size)
{
    uint32_t base = (uint32_t)(pcie >> PCIE_RPI4_BRIDGE_SHIFT) & PCIE_RPI4_BRIDGE_FIELD;
    uint32_t limit = (uint32_t)((pcie + size - 1ull) >> PCIE_RPI4_BRIDGE_SHIFT) & PCIE_RPI4_BRIDGE_FIELD;

    return (limit << 16) | base;
}

uint32_t pcie_rpi4_bridge_bus(uint32_t primary, uint32_t secondary, uint32_t subordinate)
{
    return (primary & 0xFFu) | ((secondary & 0xFFu) << 8) | ((subordinate & 0xFFu) << 16);
}

uint32_t pcie_rpi4_cfg_index(uint32_t bus, uint32_t dev, uint32_t fn)
{
    return (bus << 20) | (((dev << 3) | fn) << 12);   /* bus << 20 | devfn << 12 (include/linux/pci-ecam.h:23-34) */
}

uint32_t pcie_rpi4_mdio_pkt(uint32_t port, uint32_t regad, uint32_t cmd)
{
    return (cmd << 20) | (port << 16) | (regad & 0xFFFFu);   /* Linux :174-183 */
}

uint32_t pcie_rpi4_ssc_cntl_data(uint32_t c)
{
    return (c | PCIE_RPI4_SSC_CNTL_EN) & 0xFFFFu;   /* the write takes a 16-bit value (Linux :347-348; Gate 2 N-2) */
}

/* ---- accesses ------------------------------------------------------------------------------------------------------------ */

uint32_t pcie_rpi4_rd(uint32_t off)
{
    return usbp_hw_rd32(PCIE_RPI4_RC_BASE + off);
}

void pcie_rpi4_wr(uint32_t off, uint32_t v)
{
    usbp_hw_wr32(PCIE_RPI4_RC_BASE + off, v);
}

void pcie_rpi4_rmw(uint32_t off, uint32_t mask, uint32_t val, uint32_t *w, uint32_t *r)
{
    uint32_t x = (pcie_rpi4_rd(off) & ~mask) | (val & mask);

    pcie_rpi4_wr(off, x);
    *w = x;
    *r = pcie_rpi4_rd(off);
}

void pcie_rpi4_wrr(uint32_t off, uint32_t v, uint32_t *w, uint32_t *r)
{
    pcie_rpi4_wr(off, v);
    *w = v;
    *r = pcie_rpi4_rd(off);
}

int pcie_rpi4_link_up(void)
{
    return (pcie_rpi4_rd(PCIE_RPI4_STATUS) & PCIE_RPI4_STATUS_LINK) == PCIE_RPI4_STATUS_LINK;
}

/* "An access to our HW w/o link-up will cause a CPU Abort" (Linux :714): the link is checked BEFORE EVERY bus-1 access */
int pcie_rpi4_cfg1_rd(uint32_t off, uint32_t *v)
{
    if (!pcie_rpi4_link_up()) {
        return 0;
    }
    pcie_rpi4_wr(PCIE_RPI4_EXT_CFG_INDEX, pcie_rpi4_cfg_index(PCIE_RPI4_BUS1, 0u, 0u));
    *v = pcie_rpi4_rd(PCIE_RPI4_EXT_CFG_DATA + off);
    return 1;
}

int pcie_rpi4_cfg1_wr(uint32_t off, uint32_t v)
{
    if (!pcie_rpi4_link_up()) {
        return 0;
    }
    pcie_rpi4_wr(PCIE_RPI4_EXT_CFG_INDEX, pcie_rpi4_cfg_index(PCIE_RPI4_BUS1, 0u, 0u));
    pcie_rpi4_wr(PCIE_RPI4_EXT_CFG_DATA + off, v);
    return 1;
}

uint64_t pcie_rpi4_us_since(uint64_t t0)
{
    return (usbp_hw_now() - t0) * PCIE_RPI4_US_PER_S / usbp_hw_freq();   /* no frequency constant (main.c ks_on_status) */
}

void pcie_rpi4_wait_us(uint64_t us)
{
    uint64_t t0 = usbp_hw_now();

    while (pcie_rpi4_us_since(t0) < us) {
    }
}

/* ---- S1: the reset (R1.1 S1-S2) ------------------------------------------------------------------------------------------- */
void pcie_rpi4_reset(pcie_rpi4_reset_t *o)
{
    uint32_t w;

    /* the bridge reset and PERST# asserted (Linux asserts PERST# explicitly on BCM2711, :1043-1050) */
    pcie_rpi4_rmw(PCIE_RPI4_SW_INIT_1, PCIE_RPI4_SW_INIT_BRIDGE | PCIE_RPI4_SW_INIT_PERST,
                  PCIE_RPI4_SW_INIT_BRIDGE | PCIE_RPI4_SW_INIT_PERST, &w, &o->swinit);
    pcie_rpi4_wait_us(PCIE_RPI4_RESET_WAIT_US);
    /* the bridge reset released, PERST# still asserted; SERDES_IDDQ cleared (Linux :1052-1066; U-Boot :605-625) */
    pcie_rpi4_rmw(PCIE_RPI4_SW_INIT_1, PCIE_RPI4_SW_INIT_BRIDGE, 0u, &w, &o->swinit);
    /* revision 5 (ADR-0089 Amendment A1, A1.2, A1.3 [CONV]; RATIFIED by Francesco 2026-11-23): THE BRIDGE-RESET RULE - no root-complex
     * offset other than SW_INIT_1 is accessed while its bit 1 may be set. The release's own readback is tested BEFORE HARD_DEBUG is
     * touched: bit 1 still 1 = the release did not take, and nothing else of the block is accessed (the probe FAILs S1 "bridge reset").
     * The rule's reason is the lineage's order (every access before the release is to SW_INIT_1; Linux :1584-1588 states it for
     * HARD_DEBUG); no source read names which offsets answer in reset (R-USBP-RCRESET). */
    o->released = (o->swinit & PCIE_RPI4_SW_INIT_BRIDGE) == 0u;
    o->hdbg = 0u;
    if (!o->released) {
        return;
    }
    pcie_rpi4_rmw(PCIE_RPI4_HARD_DEBUG, PCIE_RPI4_HARD_DEBUG_IDDQ, 0u, &w, &o->hdbg);
    pcie_rpi4_wait_us(PCIE_RPI4_RESET_WAIT_US);
}

/* ---- S2: the root complex's own block, no link needed (R1.1 S3-S8) --------------------------------------------------------- */
void pcie_rpi4_configure(pcie_rpi4_cfg_t *o)
{
    /* ONE write of MISC_CTRL before the windows: U-Boot's order (:642-665), the variant chosen (ADR-0089 D5.3) */
    pcie_rpi4_rmw(PCIE_RPI4_MISC_CTRL, pcie_rpi4_misc_ctrl_mask(), pcie_rpi4_misc_ctrl_value(PCIE_RPI4_IN_SIZE), &o->w[0], &o->r[0]);
    pcie_rpi4_rmw(PCIE_RPI4_RC_BAR1_LO, PCIE_RPI4_RC_BAR_SIZE, 0u, &o->w[1], &o->r[1]);             /* disabled (U-Boot :691-693) */
    /* PCIe offset 0 -> CPU 0, size 4 GiB (Linux set_inbound_win_registers :987-1006) */
    pcie_rpi4_wrr(PCIE_RPI4_RC_BAR2_LO, pcie_rpi4_bar_size_code(PCIE_RPI4_IN_SIZE), &o->w[2], &o->r[2]);
    pcie_rpi4_wrr(PCIE_RPI4_RC_BAR2_HI, 0u, &o->w[3], &o->r[3]);
    pcie_rpi4_rmw(PCIE_RPI4_RC_BAR3_LO, PCIE_RPI4_RC_BAR_SIZE, 0u, &o->w[4], &o->r[4]);             /* disabled (U-Boot :695-697) */
    pcie_rpi4_rmw(PCIE_RPI4_PRIV1_LINK_CAP, PCIE_RPI4_LINK_CAP_ASPM, 0u, &o->w[5], &o->r[5]);       /* ASPM unadvertised */
    pcie_rpi4_rmw(PCIE_RPI4_PRIV1_ID_VAL3, PCIE_RPI4_ID_VAL3_CLASS, PCIE_RPI4_CLASS_BRIDGE, &o->w[6], &o->r[6]);
    /* the outbound window 0: CPU OUT_CPU -> PCIe OUT_PCIE, OUT_SIZE (Linux :415-457) */
    pcie_rpi4_wrr(PCIE_RPI4_WIN0_LO, (uint32_t)PCIE_RPI4_OUT_PCIE, &o->w[7], &o->r[7]);
    pcie_rpi4_wrr(PCIE_RPI4_WIN0_HI, (uint32_t)(PCIE_RPI4_OUT_PCIE >> 32), &o->w[8], &o->r[8]);
    pcie_rpi4_rmw(PCIE_RPI4_BASE_LIMIT, PCIE_RPI4_BASE_LIMIT_MASK, pcie_rpi4_win_base_limit(PCIE_RPI4_OUT_CPU, PCIE_RPI4_OUT_SIZE),
                  &o->w[9], &o->r[9]);
    pcie_rpi4_rmw(PCIE_RPI4_BASE_HI, PCIE_RPI4_HI_MASK, pcie_rpi4_win_base_hi(PCIE_RPI4_OUT_CPU), &o->w[10], &o->r[10]);
    pcie_rpi4_rmw(PCIE_RPI4_LIMIT_HI, PCIE_RPI4_HI_MASK, pcie_rpi4_win_limit_hi(PCIE_RPI4_OUT_CPU, PCIE_RPI4_OUT_SIZE),
                  &o->w[11], &o->r[11]);
    pcie_rpi4_rmw(PCIE_RPI4_VENDOR_REG1, PCIE_RPI4_VENDOR_ENDIAN, 0u, &o->w[12], &o->r[12]);        /* inbound little endian */
    o->status = pcie_rpi4_rd(PCIE_RPI4_STATUS);   /* rc iff bit 7 (Linux :684-692) */
}

/* ---- S3: the link (R1.1 S9) ------------------------------------------------------------------------------------------------ */
void pcie_rpi4_perst_release(pcie_rpi4_link_t *o)
{
    uint32_t w, r;
    uint64_t t0, first;

    pcie_rpi4_rmw(PCIE_RPI4_SW_INIT_1, PCIE_RPI4_SW_INIT_PERST, 0u, &w, &r);
    t0 = usbp_hw_now();
    pcie_rpi4_wait_us(PCIE_RPI4_PERST_WAIT_US);
    first = usbp_hw_now();
    for (;;) {
        o->status = pcie_rpi4_rd(PCIE_RPI4_STATUS);
        o->t_us = pcie_rpi4_us_since(t0);
        o->up = (o->status & PCIE_RPI4_STATUS_LINK) == PCIE_RPI4_STATUS_LINK;
        if (o->up || pcie_rpi4_us_since(first) >= PCIE_RPI4_LINK_MORE_US) {
            return;
        }
        pcie_rpi4_wait_us(PCIE_RPI4_LINK_POLL_US);
    }
}

/* ---- S4: spread spectrum (non-fatal) and the link status (R1.1 S10-S11) -------------------------------------------------------- */
static int pcie_rpi4_mdio_poll(uint32_t reg, uint32_t done_set, uint32_t *v)
{
    uint64_t first = usbp_hw_now();

    for (;;) {
        *v = pcie_rpi4_rd(reg);
        if (((*v & PCIE_RPI4_MDIO_DONE) != 0u) == (done_set != 0u)) {
            return 1;
        }
        if (pcie_rpi4_us_since(first) >= PCIE_RPI4_MDIO_MAX_US) {
            return 0;
        }
        pcie_rpi4_wait_us(PCIE_RPI4_MDIO_POLL_US);
    }
}

static int pcie_rpi4_mdio_write(uint32_t regad, uint32_t data)
{
    uint32_t v;

    pcie_rpi4_wr(PCIE_RPI4_MDIO_ADDR, pcie_rpi4_mdio_pkt(0u, regad, PCIE_RPI4_MDIO_CMD_WRITE));
    (void)pcie_rpi4_rd(PCIE_RPI4_MDIO_ADDR);
    pcie_rpi4_wr(PCIE_RPI4_MDIO_WR, PCIE_RPI4_MDIO_DONE | data);
    return pcie_rpi4_mdio_poll(PCIE_RPI4_MDIO_WR, 0u, &v);
}

static int pcie_rpi4_mdio_read(uint32_t regad, uint32_t *data)
{
    uint32_t v;

    pcie_rpi4_wr(PCIE_RPI4_MDIO_ADDR, pcie_rpi4_mdio_pkt(0u, regad, PCIE_RPI4_MDIO_CMD_READ));
    (void)pcie_rpi4_rd(PCIE_RPI4_MDIO_ADDR);
    if (!pcie_rpi4_mdio_poll(PCIE_RPI4_MDIO_RD, 1u, &v)) {
        return 0;
    }
    *data = v & PCIE_RPI4_MDIO_DATA;
    return 1;
}

void pcie_rpi4_ssc(pcie_rpi4_ssc_t *o)
{
    uint32_t c = 0u, s = 0u;

    o->err = 0;
    o->ssc = 0u;
    o->pll = 0u;
    if (!pcie_rpi4_mdio_write(PCIE_RPI4_SSC_REGS_ADDR, PCIE_RPI4_SSC_REGS_VALUE)
        || !pcie_rpi4_mdio_read(PCIE_RPI4_SSC_CNTL, &c)
        || !pcie_rpi4_mdio_write(PCIE_RPI4_SSC_CNTL, pcie_rpi4_ssc_cntl_data(c))) {
        o->err = 1;
    } else {
        pcie_rpi4_wait_us(PCIE_RPI4_SSC_WAIT_US);
        if (!pcie_rpi4_mdio_read(PCIE_RPI4_SSC_STATUS, &s)) {
            o->err = 1;
        } else {
            o->ssc = (s >> PCIE_RPI4_SSC_STATUS_SSC) & 1u;
            o->pll = (s >> PCIE_RPI4_SSC_STATUS_PLL) & 1u;
        }
    }
    o->lnksta = pcie_rpi4_rd(PCIE_RPI4_LNKSTA_DWORD) >> 16;   /* printed raw; decoded only by the reader (H17) */
}

/* ---- S5: the bridge header (bus 0, Type 1) ------------------------------------------------------------------------------------- */
void pcie_rpi4_bridge(pcie_rpi4_bridge_t *o)
{
    uint32_t c;

    o->id = pcie_rpi4_rd(PCIE_RPI4_CFG_ID);
    o->cls = pcie_rpi4_rd(PCIE_RPI4_CFG_CLASS);
    o->hdr = pcie_rpi4_rd(PCIE_RPI4_CFG_HDR);
    pcie_rpi4_rmw(PCIE_RPI4_CFG_BUS, PCIE_RPI4_CFG_BUS_MASK, pcie_rpi4_bridge_bus(0u, 1u, 1u), &o->bus_w, &o->bus_r);
    pcie_rpi4_wrr(PCIE_RPI4_CFG_MEM, pcie_rpi4_bridge_mem(PCIE_RPI4_OUT_PCIE, PCIE_RPI4_OUT_SIZE), &o->mem_w, &o->mem_r);
    /* memory space and bus master; the Status half written 0, so that no status bit is cleared whatever its kind [CONV] */
    c = pcie_rpi4_rd(PCIE_RPI4_CFG_CMD);
    pcie_rpi4_wrr(PCIE_RPI4_CFG_CMD, (c & PCIE_RPI4_CMD_HALF) | PCIE_RPI4_CMD_MEM_MASTER, &o->cmd_w, &o->cmd_r);
}
