/*
 * usb_host_hw.h - R0568 (ADR-0090 D1.1, D4; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; spec 5.1): THE SEAM between
 * the four worker units (usb_worker.c, usb_xhci.c, usb_enum.c, usb_hub.c) and the hardware. Every hardware touch of those units goes
 * through these names and nothing else (T-STRUCT-U (b)).
 *
 * On the board (USBH_HOST_FAKE undefined): usbh_hw_now, usbh_hw_freq, usbh_hw_dma_ok and usbh_hw_pa are static inline functions here;
 * the two MMIO accessors and the two maintenance helpers are `static __attribute__((noinline))` functions in usb_xhci.c instead
 * (declared below for the other three units as ordinary externs, since a static function is visible in its own unit only), so U7's
 * "dc only inside the two helpers" is checkable on the ELF and the runtime guard (ADR-0090 D4, after U12) runs once per call: an
 * address outside usbh_dma or the controller's window sets DEAD "guard" and the access is not made.
 * With -DUSBH_HOST_FAKE this header only declares them all, and the host test's fake (releases/R0568_USB_Enumeration/tests/host/
 * fake_xhc_u.c) defines them, so the sequence the board runs is the sequence the host proves.
 * Nothing here unmasks anything; no system register other than CNTPCT_EL0 and CNTFRQ_EL0 is read (U5).
 */
#ifndef AMINDS_HAL_RPI4_USB_HOST_HW_H
#define AMINDS_HAL_RPI4_USB_HOST_HW_H

#include <stdint.h>

uint32_t usbh_hw_rd32(uint64_t pa);                              /* volatile 32-bit load; guard: inside the controller's window */
void     usbh_hw_wr32(uint64_t pa, uint32_t v);                  /* volatile 32-bit store; same guard */
void     usbh_hw_clean(const volatile void *p, uint32_t n);      /* dc cvac per 64-byte line of [p, p+n); dsb sy; guard: usbh_dma */
void     usbh_hw_civac(const volatile void *p, uint32_t n);      /* dc civac per line; dsb sy; same guard */

#ifdef USBH_HOST_FAKE

uint64_t usbh_hw_now(void);
uint64_t usbh_hw_freq(void);
int      usbh_hw_dma_ok(uint64_t pa, uint64_t len);
uint64_t usbh_hw_pa(const volatile void *p);

#else

#include "pcie_rpi4.h"   /* PCIE_RPI4_DMA_LIMIT only: the path's literals come from that one definition (T-STRUCT-U (f)); the
                            * worker units themselves never name it (U4) */

static inline uint64_t usbh_hw_now(void)                         /* isb; mrs CNTPCT_EL0 (the repository's form, board_cores.c) */
{
    uint64_t v;
    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(v) :: "memory");
    return v;
}

static inline uint64_t usbh_hw_freq(void)
{
    uint64_t v;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

static inline int usbh_hw_dma_ok(uint64_t pa, uint64_t len)       /* ADR-0089 D4.4: wholly below the 3 GB DMA range */
{
    return pa + len <= PCIE_RPI4_DMA_LIMIT;
}

static inline uint64_t usbh_hw_pa(const volatile void *p)        /* the identity (ADR-0089 D4.4) [P2:H13] (Gate 2 N-8) */
{
    return (uint64_t)(uintptr_t)p;
}

#endif /* USBH_HOST_FAKE */

#endif /* AMINDS_HAL_RPI4_USB_HOST_HW_H */
