/*
 * test_usbk_encode.c - R0573 Gate 3, T-ENC-K (spec revision 5, KB-14.1, KB-7.6, KB-7.7): the three control-OUT encoders
 * (usbh_trb_setup_out, usbh_trb_data_imm, usbh_trb_status) against the hand-derived literals of KB-7.7, TYPED IN THIS FILE: not one
 * expected value is formed from an encoder constant, a macro of usb_host.h or a shift of the code under test. The TRB fields are
 * read off xHCI Tables 6-26 to 6-29 as the spec does: dw0 = bmRequestType | bRequest << 8 | wValue << 16; dw1 = wIndex | wLength << 16;
 * dw2 = 8; dw3 = cycle | IDT 0x40 | type << 10 | TRT << 16 (Setup type 2: 0x800; Data type 3: 0xC00; Status type 4: 0x1000;
 * IOC 0x20; ISP 0x04; DIR IN 0x10000).
 * The existing encoders' goldens (T-ENC-U, R0568) are re-asserted unchanged: usbh_trb_setup for wLength 0 and != 0, usbh_trb_data,
 * usbh_trb_status. Built -DUSBH_HOST_FAKE -DAM_CORES_USB_KBD with the four worker units and R0568's fake (for the seam's symbols).
 */
#include "usb_host.h"
#include <stdio.h>
#include <string.h>

static int fails, passes;
#define EQ(name, got, want) do { unsigned long long g_ = (unsigned long long)(got), w_ = (unsigned long long)(want); \
    if (g_ != w_) { printf("[FAIL] %s: 0x%llx, want 0x%llx\n", name, g_, w_); fails++; } else passes++; } while (0)

static void trb4(const char *n, const uint32_t *t, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    char k[96];
    snprintf(k, sizeof k, "%s dw0", n); EQ(k, t[0], a);
    snprintf(k, sizeof k, "%s dw1", n); EQ(k, t[1], b);
    snprintf(k, sizeof k, "%s dw2", n); EQ(k, t[2], c);
    snprintf(k, sizeof k, "%s dw3", n); EQ(k, t[3], d);
}

/* One request, one interface, one cycle bit: the whole TD as KB-7.7 lists it. */
static void idle(uint32_t itf, uint32_t cyc)
{
    uint32_t t[4];
    char n[96];
    usbh_trb_setup_out(t, 0x21u, 0x0Au, 0x0000u, itf, 0u, cyc);
    snprintf(n, sizeof n, "SET_IDLE(0) if%u cyc%u Setup", itf, cyc);
    trb4(n, t, 0x00000A21u, itf, 0x00000008u, 0x00000840u | cyc);
    usbh_trb_status(t, 0, cyc);
    snprintf(n, sizeof n, "SET_IDLE(0) if%u cyc%u Status", itf, cyc);
    trb4(n, t, 0u, 0u, 0u, 0x00011020u | cyc);
}

static void proto(uint32_t itf, uint32_t cyc)
{
    uint32_t t[4];
    char n[96];
    usbh_trb_setup_out(t, 0x21u, 0x0Bu, 0x0000u, itf, 0u, cyc);
    snprintf(n, sizeof n, "SET_PROTOCOL(boot) if%u cyc%u Setup", itf, cyc);
    trb4(n, t, 0x00000B21u, itf, 0x00000008u, 0x00000840u | cyc);
    usbh_trb_status(t, 0, cyc);
    snprintf(n, sizeof n, "SET_PROTOCOL(boot) if%u cyc%u Status", itf, cyc);
    trb4(n, t, 0u, 0u, 0u, 0x00011020u | cyc);
}

static void report(uint8_t byte, uint32_t itf, uint32_t cyc)
{
    uint32_t t[4];
    uint8_t d8[8] = { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u };
    char n[96];
    d8[0] = byte;
    usbh_trb_setup_out(t, 0x21u, 0x09u, 0x0200u, itf, 1u, cyc);
    snprintf(n, sizeof n, "SET_REPORT(Output,0x%02x) if%u cyc%u Setup", byte, itf, cyc);
    trb4(n, t, 0x02000921u, 0x00010000u | itf, 0x00000008u, 0x00020840u | cyc);
    usbh_trb_data_imm(t, d8, 1u, cyc);
    snprintf(n, sizeof n, "SET_REPORT(Output,0x%02x) if%u cyc%u Data", byte, itf, cyc);
    trb4(n, t, (uint32_t)byte, 0x00000000u, 0x00000001u, 0x00000C40u | cyc);
    usbh_trb_status(t, 0, cyc);
    snprintf(n, sizeof n, "SET_REPORT(Output,0x%02x) if%u cyc%u Status", byte, itf, cyc);
    trb4(n, t, 0u, 0u, 0u, 0x00011020u | cyc);
}

int main(void)
{
    uint32_t t[4], itf, cyc;
    uint8_t d8[8];
    static const uint32_t itfs[] = { 0u, 1u, 2u, 7u };

    printf("=== R0573 T-ENC-K: the control-OUT encoders against KB-7.7's literals ===\n");

    /* the first-order check of KB-7.8: SET_REPORT and SET_CONFIGURATION are both request 9 (different bmRequestType: no confusion) */
    EQ("RQ_SET_REPORT value", RQ_SET_REPORT, 9u);
    EQ("RQ_SET_IDLE value", RQ_SET_IDLE, 0x0Au);
    EQ("RQ_SET_PROTOCOL value", RQ_SET_PROTOCOL, 0x0Bu);
    EQ("RT_H2D_CLS_IF value", RT_H2D_CLS_IF, 0x21u);
    EQ("TRB_TRT_OUT value", TRB_TRT_OUT, 2u);

    /* the three requests, interface 0 and interface n, cycle 0 and 1 */
    for (cyc = 0u; cyc < 2u; cyc++) {
        unsigned k;
        for (k = 0u; k < sizeof itfs / sizeof itfs[0]; k++) {
            itf = itfs[k];
            idle(itf, cyc);
            proto(itf, cyc);
            report(0x02u, itf, cyc);
            report(0x00u, itf, cyc);
        }
    }

    /* the headline literals once more, spelled out in full (KB-7.7's table, no helper) */
    usbh_trb_setup_out(t, 0x21u, 0x0Au, 0u, 0u, 0u, 1u);
    trb4("KB-7.7 SET_IDLE if0 cyc1", t, 0x00000A21u, 0x00000000u, 0x00000008u, 0x00000841u);
    usbh_trb_setup_out(t, 0x21u, 0x0Bu, 0u, 0u, 0u, 0u);
    trb4("KB-7.7 SET_PROTOCOL if0 cyc0", t, 0x00000B21u, 0x00000000u, 0x00000008u, 0x00000840u);
    usbh_trb_setup_out(t, 0x21u, 0x09u, 0x0200u, 0u, 1u, 1u);
    trb4("KB-7.7 SET_REPORT Setup if0 cyc1", t, 0x02000921u, 0x00010000u, 0x00000008u, 0x00020841u);
    d8[0] = 0x02u; d8[1] = d8[2] = d8[3] = d8[4] = d8[5] = d8[6] = d8[7] = 0u;
    usbh_trb_data_imm(t, d8, 1u, 1u);
    trb4("KB-7.7 SET_REPORT Data 0x02 cyc1", t, 0x00000002u, 0x00000000u, 0x00000001u, 0x00000C41u);
    usbh_trb_status(t, 0, 1u);
    trb4("KB-7.7 Status cyc1", t, 0u, 0u, 0u, 0x00011021u);

    /* the immediate data: bytes 0-3 in dw0, 4-7 in dw1 (little-endian), Length = len, TD Size 0, no ISP, no IOC, no chain */
    {
        static const uint8_t p[8] = { 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u, 0x08u };
        usbh_trb_data_imm(t, p, 8u, 0u);
        trb4("data_imm 8 bytes", t, 0x04030201u, 0x08070605u, 0x00000008u, 0x00000C40u);
        usbh_trb_data_imm(t, p, 4u, 1u);
        trb4("data_imm 4 bytes", t, 0x04030201u, 0x00000000u, 0x00000004u, 0x00000C41u);
        usbh_trb_data_imm(t, p, 5u, 0u);
        trb4("data_imm 5 bytes", t, 0x04030201u, 0x00000005u, 0x00000005u, 0x00000C40u);
        usbh_trb_data_imm(t, p, 1u, 0u);
        trb4("data_imm 1 byte (the bytes beyond Length are not in the TRB)", t, 0x00000001u, 0x00000000u, 0x00000001u, 0x00000C40u);
    }

    /* setup_out with a data stage is TRT 2 (OUT), without one TRT 0; the existing usbh_trb_setup is TRT 3 with a data stage (the frozen difference) */
    usbh_trb_setup_out(t, 0x21u, 0x09u, 0x0200u, 3u, 1u, 0u);
    EQ("setup_out wlen 1: TRT field", (t[3] >> 16) & 3u, 2u);
    usbh_trb_setup(t, 0x21u, 0x09u, 0x0200u, 3u, 1u, 0u);
    EQ("existing setup wlen 1: TRT field stays 3 (IN)", (t[3] >> 16) & 3u, 3u);
    usbh_trb_setup_out(t, 0x21u, 0x0Au, 0u, 3u, 0u, 0u);
    EQ("setup_out wlen 0: TRT field", (t[3] >> 16) & 3u, 0u);

    /* THE EXISTING ENCODERS, unchanged (T-ENC-U goldens, R0568 spec 11.2): GET_DESCRIPTOR(device, 8) and SET_CONFIGURATION(1) */
    {
        const uint64_t buf = 0x0000000123456000ull;
        usbh_trb_setup(t, 0x80u, 6u, 0x0100u, 0u, 8u, 1u);
        trb4("existing setup GET_DESCRIPTOR(device,8)", t, 0x01000680u, 0x00080000u, 0x00000008u, 0x00030841u);
        usbh_trb_data(t, buf, 8u, 1u);
        trb4("existing data IN 8", t, 0x23456000u, 0x00000001u, 0x00000008u, 0x00010C05u);
        usbh_trb_status(t, 1, 1u);
        trb4("existing status after IN data", t, 0u, 0u, 0u, 0x00001021u);
        usbh_trb_setup(t, 0x00u, 9u, 1u, 0u, 0u, 1u);
        trb4("existing setup SET_CONFIGURATION(1), wLength 0", t, 0x00010900u, 0x00000000u, 0x00000008u, 0x00000841u);
        usbh_trb_status(t, 0, 1u);
        trb4("existing status with no data stage", t, 0u, 0u, 0u, 0x00011021u);
        usbh_trb_setup(t, 0x00u, 9u, 1u, 0u, 0u, 0u);
        trb4("existing setup wLength 0 cyc0", t, 0x00010900u, 0x00000000u, 0x00000008u, 0x00000840u);
        usbh_trb_setup(t, 0x80u, 6u, 0x0100u, 0u, 18u, 0u);
        trb4("existing setup wLength 18 cyc0", t, 0x01000680u, 0x00120000u, 0x00000008u, 0x00030840u);
        usbh_trb_data(t, 0x00000000deadb000ull, 18u, 0u);
        trb4("existing data IN 18 cyc0", t, 0xdeadb000u, 0x00000000u, 0x00000012u, 0x00010C04u);
    }

    printf("T-ENC-K: %d checks, %d PASS, %d FAIL\n", passes + fails, passes, fails);
    printf("[%s] T-ENC-K\n", fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
