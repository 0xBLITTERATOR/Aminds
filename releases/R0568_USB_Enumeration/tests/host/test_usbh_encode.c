/*
 * test_usbh_encode.c - R0568 Gate 3, T-ENC-U (spec revision 5, 11.2 and 11.2a B4): the worker's encoders and pure functions against
 * the spec's hand-derived literals. Model in force: Opus 5.5. Linked with the four worker units built -DUSBH_HOST_FAKE and the fake
 * (for the seam's symbols only; no scenario runs).
 */
#include "usb_host.h"
#include "usb_cells.h"

#include <stdio.h>
#include <string.h>

static int fails;
#define EQ(name, got, want) do { unsigned long long g_ = (unsigned long long)(got), w_ = (unsigned long long)(want); \
    if (g_ != w_) { printf("[FAIL] %s: 0x%llx, want 0x%llx\n", name, g_, w_); fails++; } else printf("[PASS] %s\n", name); } while (0)

static void trb4(const char *n, const uint32_t *t, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    char k[96];
    snprintf(k, sizeof k, "%s dw0", n); EQ(k, t[0], a);
    snprintf(k, sizeof k, "%s dw1", n); EQ(k, t[1], b);
    snprintf(k, sizeof k, "%s dw2", n); EQ(k, t[2], c);
    snprintf(k, sizeof k, "%s dw3", n); EQ(k, t[3], d);
}

static void sel(const char *n, uint32_t psic, uint32_t a, uint32_t b, uint32_t c, uint32_t haspast, uint32_t past, uint32_t nx,
                uint32_t want_why, uint32_t want_hs, uint32_t want_at)
{
    uint32_t d[4] = { a, b, c, 0u };
    usbh_psisel_t o;
    char k[96];

    usbh_psi_select(psic, d, haspast, past, nx, &o);
    snprintf(k, sizeof k, "select %s why", n); EQ(k, o.why, want_why);
    snprintf(k, sizeof k, "select %s hs", n); EQ(k, o.hs, want_hs);
    snprintf(k, sizeof k, "select %s at", n); EQ(k, o.at, want_at);
}

int main(void)
{
    uint32_t t[4], e[5];
    const uint64_t buf = 0x0000000123456000ull;

    /* GET_DESCRIPTOR(device, 8) (spec 11.2) */
    usbh_trb_setup(t, 0x80u, 6u, 0x0100u, 0u, 8u, 1u);
    trb4("setup GET_DESCRIPTOR(device,8)", t, 0x01000680u, 0x00080000u, 8u, 1u | 0x40u | 2u << 10 | 3u << 16);
    usbh_trb_data(t, buf, 8u, 1u);
    trb4("data IN 8", t, 0x23456000u, 0x00000001u, 8u, 1u | 0x4u | 3u << 10 | 1u << 16);
    usbh_trb_status(t, 1, 1u);
    trb4("status after IN data", t, 0u, 0u, 0u, 1u | 0x20u | 4u << 10);
    usbh_trb_setup(t, 0x00u, 9u, 1u, 0u, 0u, 1u);
    EQ("setup no-data TRT 0", t[3], 1u | 0x40u | 2u << 10);
    usbh_trb_status(t, 0, 1u);
    EQ("status no-data DIR IN", t[3], 1u | 0x20u | 4u << 10 | 1u << 16);
    usbh_trb_link(t, buf, 1u);
    trb4("link", t, 0x23456000u, 1u, 0u, 6u << 10 | 0x2u | 1u);
    usbh_trb_cmd(t, T_ENSLOT, 0u, 0u, 0u, 0u, 1u);
    EQ("enable slot type 0", t[3], 9u << 10 | 1u);
    usbh_trb_cmd(t, T_ENSLOT, 0u, 0u, 3u, 0u, 1u);
    EQ("enable slot type 3", t[3], 9u << 10 | 3u << 16 | 1u);
    usbh_trb_cmd(t, T_ADDRDEV, buf, 2u, 0u, 0u, 1u);
    trb4("address device BSR 0", t, 0x23456000u, 1u, 0u, 11u << 10 | 2u << 24 | 1u);
    usbh_trb_cmd(t, T_CFGEP, buf, 2u, 0u, 0u, 1u);
    EQ("configure endpoint", t[3], 12u << 10 | 2u << 24 | 1u);
    usbh_trb_normal(t, buf, 8u, 1u);
    trb4("normal", t, 0x23456000u, 1u, 8u, 1u | 0x4u | 0x20u | 1u << 10);
    /* Slot Contexts (D10; B4) */
    EQ("slot dw0 LS kbd internal port 3", usbh_slot_dw0(usbh_route(0u, 0u, 3u), 2u, 0u, 0u, 1u), 0x08200003u);
    EQ("slot dw0 FS joystick port 3", usbh_slot_dw0(usbh_route(0u, 0u, 3u), 1u, 0u, 0u, 1u), 0x08100003u);
    EQ("slot dw0 hub root 1", usbh_slot_dw0(0u, 3u, 0u, 0u, 1u), 0x08300000u);
    EQ("slot dw1 root 1", usbh_slot_dw1(1u, 0u), 0x00010000u);
    EQ("slot dw2 parent 1.3", usbh_slot_dw2(1u, 3u, 0u), 0x00000301u);
    EQ("route port 2 of an external hub on port 4", usbh_route(usbh_route(0u, 0u, 4u), 1u, 2u), 0x00024u);
    EQ("hub slot dw0 (Hub 1, entries 3)", usbh_slot_dw0(0u, 3u, 1u, 0u, 3u), 0x1C300000u);
    EQ("hub slot dw1 (ports 4)", usbh_slot_dw1(1u, 4u), 0x04010000u);
    EQ("hub slot dw2 (TTT 1)", usbh_slot_dw2(0u, 0u, 1u), 0x00010000u);
    usbh_ep_ctx(e, EP_TYPE_INT_IN, 8u, 6u, buf, 1u, 8u);
    EQ("ep ctx interrupt IN dw0 (Interval 6)", e[0], 0x00060000u);
    EQ("ep ctx interrupt IN dw1 (CErr 3, type 7, MPS 8)", e[1], 0x0008003Eu);
    EQ("ep ctx dw2 (deq | DCS)", e[2], 0x23456001u);
    EQ("ep ctx dw4 (avg 8, ESIT 8)", e[4], 0x00080008u);
    EQ("ClearTTBuffer wValue addr 5 IN data", usbh_ctt_wvalue(0u, 5u, 0u, 1u), 0x8050u);
    EQ("ClearTTBuffer wValue addr 5 setup", usbh_ctt_wvalue(0u, 5u, 0u, 0u), 0x0050u);
    EQ("MFINDEX & 7 == 0 waits", usbh_mfindex_ok(8u), 0u);
    EQ("MFINDEX & 7 != 0 goes", usbh_mfindex_ok(9u), 1u);
    EQ("CNTKCTL from 0xFFFFFFFF", usbh_cntkctl(0xFFFFFFFFu), 0xFFFDFFB7u);
    EQ("CNTKCTL from 0x00020000", usbh_cntkctl(0x00020000u), 0x000000B4u);
    EQ("usb_cells.h CLR_LO", USB_CNTKCTL_CLR_LO, 0xfcu);
    EQ("usb_cells.h CLR_EVNTIS", USB_CNTKCTL_CLR_EVNTIS, 0x20000u);
    EQ("usb_cells.h SET", USB_CNTKCTL_SET, 0xb4u);
    EQ("bound hub (9, 8)", usbh_ctl_bound_ms(1, 9u, 8u), 150u);
    EQ("bound std (9, 8)", usbh_ctl_bound_ms(0, 9u, 8u), 1050u);
    EQ("bound hub (18, 64)", usbh_ctl_bound_ms(1, 18u, 64u), 100u);
    EQ("bound std (18, 64)", usbh_ctl_bound_ms(0, 18u, 64u), 550u);
    EQ("bound no data", usbh_ctl_bound_ms(0, 0u, 8u), 50u);
    EQ("bound cap (2048 at 8)", usbh_ctl_bound_ms(0, 2048u, 8u), 10000u);
    /* the PSI decoder (B4) */
    EQ("PSI 0x01E00023 PSIV", PSI_PSIV(0x01E00023u), 3u);
    EQ("PSI 0x01E00023 PLT", PSI_PLT(0x01E00023u), 0u);
    EQ("PSI 0x01E00023 rate", usbh_psi_rate(0x01E00023u), 480000000ull);
    EQ("PSI 0x000C0021 PSIV", PSI_PSIV(0x000C0021u), 1u);
    EQ("PSI 0x000C0021 PSIE", PSI_PSIE(0x000C0021u), 2u);
    EQ("PSI 0x000C0021 PSIM", PSI_PSIM(0x000C0021u), 12u);
    EQ("PSI 0x000C0021 rate", usbh_psi_rate(0x000C0021u), 12000000ull);
    EQ("PSI 0x05DC0012 PSIV", PSI_PSIV(0x05DC0012u), 2u);
    EQ("PSI 0x05DC0012 PSIE", PSI_PSIE(0x05DC0012u), 1u);
    EQ("PSI 0x05DC0012 PSIM", PSI_PSIM(0x05DC0012u), 1500u);
    EQ("PSI 0x05DC0012 rate", usbh_psi_rate(0x05DC0012u), 1500000ull);
    EQ("PSI 0x01E000A3 PLT", PSI_PLT(0x01E000A3u), 2u);
    EQ("PSI 0 PSIV", PSI_PSIV(0u), 0u);
    EQ("PSI 0x01E00021 PSIV", PSI_PSIV(0x01E00021u), 1u);
    EQ("PSI 0x00050032 PSIV", PSI_PSIV(0x00050032u), 2u);
    EQ("PSI 0x00050032 rate", usbh_psi_rate(0x00050032u), 5000000000ull);
    /* the selector over N33's sets (A1.3.2, his N-9 b, C-7 fix (a)) */
    sel("N1", 1u, 0x01E00023u, 0u, 0u, 1u, 0u, 1u, 0u, 3u, 10u);
    sel("(a)", 2u, 0x00050034u, 0x000A0035u, 0u, 1u, 0u, 1u, USBH_WHY_PSIC, 0u, 0u);
    sel("(b)", 1u, 0x01E000A3u, 0u, 0u, 1u, 0u, 1u, USBH_WHY_PSIC, 0u, 0u);
    sel("(c)", 1u, 0u, 0u, 0u, 1u, 0x01E00023u, 1u, 0u, 3u, 14u);
    sel("(d)", 3u, 0x05DC0015u, 0x000C0026u, 0x01E00023u, 1u, 0u, 1u, USBH_WHY_PSIC, 0u, 0u);
    sel("(f)", 2u, 0x01E00023u, 0x01E00024u, 0u, 1u, 0u, 1u, USBH_WHY_PSIC, 0u, 0u);
    sel("(h)", 1u, 0x01E00021u, 0u, 0u, 1u, 0u, 1u, USBH_WHY_PSIC, 0u, 0u);
    sel("(i)", 2u, 0x01E00023u, 0x00050032u, 0u, 1u, 0u, 1u, USBH_WHY_PSIC, 0u, 0u);
    sel("(j)", 1u, 0x01E00023u, 0u, 0u, 0u, 0u, 0u, 0u, 3u, 10u);
    sel("(k)", 1u, 0u, 0u, 0u, 1u, 0u, 1u, USBH_WHY_PSIC, 0u, 0u);
    sel("(l)", 1u, 0u, 0u, 0u, 0u, 0u, 0u, USBH_WHY_PSIC, 0u, 0u);
    sel("(m)", 1u, 0u, 0u, 0u, 1u, 0x01E00021u, 1u, USBH_WHY_PSIC, 0u, 0u);
    sel("(n)", 1u, 0x00050031u, 0u, 0u, 1u, 0x01E00023u, 1u, 0u, 3u, 14u);
    sel("(o) as placed (G3-F2)", 2u, 0u, 0x000C0026u, 0u, 1u, 0x01E00023u, 1u, USBH_WHY_PSIC, 0u, 0u);
    sel("(o) as the spec wrote it: selected at 10h", 2u, 0u, 0x01E00023u, 0u, 1u, 0x000C0026u, 1u, 0u, 3u, 10u);
    printf("T-ENC-U: %d failures\n", fails);
    return fails == 0 ? 0 : 1;
}
