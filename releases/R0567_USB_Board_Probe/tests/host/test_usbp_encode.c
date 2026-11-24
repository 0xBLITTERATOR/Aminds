/*
 * test_usbp_encode.c - R0567 Gate 3, T-ENC (spec 11; AT-4). Model in force: Opus 5.5.
 *
 * The values of spec 6 computed by the units' OWN encoders, against the literals the spec derives by hand. pcie_rpi4.c's encoders are
 * linked; usb_probe.c's are static (tests/check_flip_mbox.sh M9 (e): every function of usb_probe.c but usb_probe_run and usbp_prop is
 * static), so this file includes usb_probe.c itself, built with -DUSBP_HOST_FAKE, and fake_xhc.c supplies the seam.
 */
#include "../../../../src/hal/rpi4/usb_probe.c"

#include <stdio.h>

static int g_bad, g_n;
#define EQ(what, got, want) do { unsigned long long g_ = (unsigned long long)(got), w_ = (unsigned long long)(want); g_n++; \
    if (g_ != w_) { printf("  [FAIL] %s = 0x%llx, want 0x%llx\n", what, g_, w_); g_bad++; } else printf("  [PASS] %s = 0x%llx\n", what, g_); } while (0)

int main(void)
{
    usbp_caps_t c;
    usbp_proto_t p;
    usbp_cce_t e;

    printf("=== R0567 T-ENC: spec 6's values from the units' own encoders ===\n");
    /* S2 (Gate 2 B-1: 4 GiB, SCB0 17) */
    EQ("MISC_CTRL mask", pcie_rpi4_misc_ctrl_mask(), 0xF8303480u);
    EQ("MISC_CTRL value (SCB0_SIZE 17)", pcie_rpi4_misc_ctrl_value(PCIE_RPI4_IN_SIZE), 0x88003480u);
    EQ("RC_BAR2_LO (PCIe 0, 4 GiB: 32 - 15 = 0x11)", pcie_rpi4_bar_size_code(PCIE_RPI4_IN_SIZE), 0x00000011u);
    EQ("WIN0_LO", (uint32_t)PCIE_RPI4_OUT_PCIE, 0xF8000000u);
    EQ("WIN0_HI", (uint32_t)(PCIE_RPI4_OUT_PCIE >> 32), 0u);
    EQ("BASE_LIMIT field (from OUT_CPU, OUT_SIZE)", pcie_rpi4_win_base_limit(PCIE_RPI4_OUT_CPU, PCIE_RPI4_OUT_SIZE), 0x03F00000u);
    EQ("BASE_HI", pcie_rpi4_win_base_hi(PCIE_RPI4_OUT_CPU), 6u);
    EQ("LIMIT_HI", pcie_rpi4_win_limit_hi(PCIE_RPI4_OUT_CPU, PCIE_RPI4_OUT_SIZE), 6u);
    /* S5 */
    EQ("bridge bus numbers (0, 1, 1)", pcie_rpi4_bridge_bus(0u, 1u, 1u), 0x00010100u);
    EQ("bridge memory dword (from OUT_PCIE, OUT_SIZE)", pcie_rpi4_bridge_mem(PCIE_RPI4_OUT_PCIE, PCIE_RPI4_OUT_SIZE), 0xFBF0F800u);
    /* configuration access and the notify's device address */
    EQ("config index bus 1 dev 0 fn 0", pcie_rpi4_cfg_index(1u, 0u, 0u), 0x00100000u);
    /* S4 */
    EQ("MDIO write packet regad 0x1F", pcie_rpi4_mdio_pkt(0u, 0x1Fu, PCIE_RPI4_MDIO_CMD_WRITE), 0x0000001Fu);
    EQ("MDIO read packet regad 0x2", pcie_rpi4_mdio_pkt(0u, 0x2u, PCIE_RPI4_MDIO_CMD_READ), 0x00100002u);
    EQ("MDIO read packet regad 0x1", pcie_rpi4_mdio_pkt(0u, 0x1u, PCIE_RPI4_MDIO_CMD_READ), 0x00100001u);
    EQ("MDIO write data 0x1100", PCIE_RPI4_MDIO_DONE | PCIE_RPI4_SSC_REGS_VALUE, 0x80001100u);
    EQ("SSC_CNTL write data for c = 0x7FFF1234 (Gate 2 N-2)", pcie_rpi4_ssc_cntl_data(0x7FFF0000u | 0x1234u), 0xD234u);
    /* S7's evidence rule (ADR-0089 D6.2; Gate 2 C-18) */
    EQ("evidence (0, 0)", usbp_evidence(0u, 0x34831106u, 0u), 0);
    EQ("evidence (0, 0x138C0)", usbp_evidence(0u, 0x34831106u, 0x138C0u), 1);
    EQ("evidence (5, 5)", usbp_evidence(5u, 0x34831106u, 5u), 0);
    EQ("evidence (0x138C0, 0x138C0)", usbp_evidence(0x138C0u, 0x34831106u, 0x138C0u), 1);
    EQ("evidence (0, 0xFFFFFFFF): all-ones is never evidence", usbp_evidence(0u, 0x34831106u, 0xFFFFFFFFu), 0);
    EQ("evidence with id 0xFFFFFFFF, w50 0x138C0", usbp_evidence(0u, 0xFFFFFFFFu, 0x138C0u), 0);
    EQ("pre (0x138C0)", usbp_pre(0x138C0u), 1);
    EQ("pre (0xFFFFFFFF)", usbp_pre(0xFFFFFFFFu), 0);
    EQ("pre (0x138BF)", usbp_pre(0x138BFu), 0);
    /* the notify's two forms (ADR-0089 D6.2): form A writes 0 in the tag's third word, form B 4; A is sent first */
    EQ("form A request word", USBP_REQ_A, 0u);
    EQ("form B request word", USBP_REQ_B, 4u);
    EQ("the notify tag", USBP_TAG_NOTIFY, 0x00030058u);
    /* TRBs, ERST, CRCR, ERDP */
    EQ("No Op TRB dword 3", usbp_noop_dw3(), 0x00005C01u);
    EQ("Enable Slot TRB dword 3, slot type 0", usbp_enslot_dw3(0u), 0x00002401u);
    EQ("Enable Slot TRB dword 3, slot type 3", usbp_enslot_dw3(3u), 0x00002401u | (3u << 16));
    EQ("Link TRB dword 3 (TC 1, cycle 0)", usbp_link_dw3(), 0x00001802u);
    EQ("ERST entry size", USBP_ER_TRBS, 64u);
    EQ("CRCR low |1", usbp_crcr_lo(0x00203000ull), 0x00203001u);
    EQ("ERDP low |8", usbp_erdp_lo(0x00204010ull), 0x00204018u);
    /* the decoders, on hand-made words */
    usbp_decode_caps(0x05000120u, 0x200000F1u, 0x01400009u, &c);
    EQ("HCSPARAMS1 slots", c.slots, 32u); EQ("HCSPARAMS1 intrs", c.intrs, 1u); EQ("HCSPARAMS1 ports", c.ports, 5u);
    EQ("HCSPARAMS2 ist", c.ist, 1u); EQ("HCSPARAMS2 erstmax", c.erstmax, 15u); EQ("HCSPARAMS2 spb (31:27 = 4)", c.spb, 4u); EQ("HCSPARAMS2 spr", c.spr, 0u);
    EQ("HCCPARAMS1 ac64", c.ac64, 1u); EQ("HCCPARAMS1 csz", c.csz, 0u); EQ("HCCPARAMS1 ppc", c.ppc, 1u); EQ("HCCPARAMS1 xecp", c.xecp, 0x140u);
    usbp_decode_caps(0u, 0x088000F1u, 0x00000004u, &c);
    EQ("HCSPARAMS2 spb 129 (hi 25:21 = 4, lo 31:27 = 1)", c.spb, 129u); EQ("HCCPARAMS1 csz", c.csz, 1u);
    usbp_decode_caps(0u, 0x04000000u, 0u, &c);
    EQ("HCSPARAMS2 spr (bit 26)", c.spr, 1u);
    usbp_decode_proto(0x02000802u, 0x20425355u, 0x000E0101u, 0x00000003u, &p);
    EQ("Supported Protocol major", p.major, 2u); EQ("minor", p.minor, 0u); EQ("name 'USB '", p.name[0] == 'U' && p.name[1] == 'S' && p.name[2] == 'B' && p.name[3] == ' ', 1);
    EQ("port offset", p.port, 1u); EQ("count", p.count, 1u); EQ("hso", p.hso, 1u); EQ("ihi", p.ihi, 1u); EQ("hlc", p.hlc, 1u); EQ("blc", p.blc, 0u);
    EQ("psic", p.psic, 0u); EQ("slot type", p.slottype, 3u);
    usbp_decode_proto(0x03100002u, 0x20425355u, 0x30100402u, 0u, &p);
    EQ("major 3", p.major, 3u); EQ("minor 0x10", p.minor, 0x10u); EQ("port 2", p.port, 2u); EQ("count 4", p.count, 4u); EQ("blc", p.blc, 1u); EQ("psic 3", p.psic, 3u);
    usbp_decode_cce(0x00203010u, 0x00000000u, 0x01000000u, 0x01008401u, &e);
    EQ("CCE code", e.code, 1u); EQ("CCE slot", e.slot, 1u); EQ("CCE ptr", e.ptr, 0x00203010ull);
    usbp_decode_cce(0x0020301Fu, 0x00000001u, 0x09000000u, 0x00008401u, &e);
    EQ("CCE ptr masked (& ~0xF)", e.ptr, 0x100203010ull); EQ("CCE code 9", e.code, 9u); EQ("CCE slot 0", e.slot, 0u);
    /* the derived constants of mmu.c's block come from these (T-MMU checks the descriptors themselves) */
    EQ("XB = OUT_CPU", USBP_XB, 0x600000000ull);
    printf("T-ENC: %d checks, %d failures\n", g_n, g_bad);
    return g_bad ? 1 : 0;
}
