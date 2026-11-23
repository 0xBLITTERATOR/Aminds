/*
 * usb_probe_hw.h - R0567 (ADR-0089 D1.1; spec 5.1): THE ONE SEAM between the probe's two units (pcie_rpi4.c, usb_probe.c) and the
 * hardware. Every register access, counter read, cache maintenance, ISR_EL1 read, property-mailbox call and console write of the two
 * units goes through these names and nothing else (releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh (b)).
 *
 * On the board (USBP_HOST_FAKE undefined) each name is a static inline function on the register, instruction or call named, EXCEPT
 * usbp_prop, which this header only declares: it is defined in usb_probe.c's board branch as a call of am_fb_rpi4_probe_property, so
 * that tests/check_flip_mbox.sh M2/M3/M9, which read calls in .c files, see the one caller (spec 10.3; Gate 2 N-7: one name). With
 * -DUSBP_HOST_FAKE the header only declares them all, and the host test's fake controller (releases/R0567_USB_Board_Probe/tests/host/
 * fake_xhc.c) defines them, so the sequence the board runs is the sequence the host proves.
 *
 * Nothing here unmasks anything: ISR_EL1 is read, never written; DAIF is not touched (ADR-0089 D7.2, D8.3; check (c)).
 */
#ifndef AMINDS_HAL_RPI4_USB_PROBE_HW_H
#define AMINDS_HAL_RPI4_USB_PROBE_HW_H

#include <stdint.h>

/* the one mailbox binding (spec 5.1, 5.2): returns 0 only if the transport refused; the code, the tag's third word and the value
 * are copied out whether or not the firmware reported success */
int usbp_prop(uint32_t tag, uint32_t req_word, uint32_t value_in, uint32_t *code, uint32_t *tag_word, uint32_t *value_out);

#ifdef USBP_HOST_FAKE

uint32_t usbp_hw_rd32(uint64_t pa);
void     usbp_hw_wr32(uint64_t pa, uint32_t v);
uint64_t usbp_hw_now(void);
uint64_t usbp_hw_freq(void);
uint32_t usbp_hw_isr(void);
void     usbp_hw_clean(const volatile void *p, uint32_t n);
void     usbp_hw_civac(const volatile void *p, uint32_t n);
int      usbp_hw_dma_ok(uint64_t pa, uint64_t len);
void     usbp_hw_puts(const char *s);
void     usbp_hw_flush(void);
uint64_t usbp_hw_pa(const volatile void *p);

#else

#include "uart0.h"
#include "pcie_rpi4.h"

#define USBP_HW_LINE 64u   /* the Cortex-A72's data cache line, as every existing sweep of this directory takes it
                            * (am_fb_rpi4.c, "64-byte cache line, Cortex-A72"; ADR-0089 D4.3) */

/* a volatile 32-bit load / store: the peripheral window and the outbound window are Device-nGnRnE (mmu.c; ADR-0089 D3) */
static inline uint32_t usbp_hw_rd32(uint64_t pa)
{
    return *(volatile uint32_t *)(uintptr_t)pa;
}

static inline void usbp_hw_wr32(uint64_t pa, uint32_t v)
{
    *(volatile uint32_t *)(uintptr_t)pa = v;
}

/* the generic counter (the repository reads it the same way: board_cores.c, am_fb_rpi4.c) */
static inline uint64_t usbp_hw_now(void)
{
    uint64_t v;
    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(v) :: "memory");
    return v;
}

static inline uint64_t usbp_hw_freq(void)
{
    uint64_t v;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

/* ISR_EL1, read only (DDI 0487 M.d D24.2.117, E21): bit 8, A, "Indicates whether an SError exception is pending" */
static inline uint32_t usbp_hw_isr(void)
{
    uint64_t v;
    __asm__ volatile("mrs %0, isr_el1" : "=r"(v));
    return (uint32_t)v;
}

/* CPU wrote -> the controller reads: dc cvac over every 64-byte line of [p, p + n), then dsb sy (ADR-0089 D4.3; DDI 0487 B2.11) */
static inline void usbp_hw_clean(const volatile void *p, uint32_t n)
{
    uintptr_t a = (uintptr_t)p & ~(uintptr_t)(USBP_HW_LINE - 1u);
    uintptr_t e = (uintptr_t)p + n;

    __asm__ volatile("dsb sy" ::: "memory");
    for (; a < e; a += USBP_HW_LINE) {
        __asm__ volatile("dc cvac, %0" :: "r"(a) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

/* the controller wrote -> the CPU reads: dc civac over every line, then dsb sy (ADR-0089 D4.3) */
static inline void usbp_hw_civac(const volatile void *p, uint32_t n)
{
    uintptr_t a = (uintptr_t)p & ~(uintptr_t)(USBP_HW_LINE - 1u);
    uintptr_t e = (uintptr_t)p + n;

    __asm__ volatile("dsb sy" ::: "memory");
    for (; a < e; a += USBP_HW_LINE) {
        __asm__ volatile("dc civac, %0" :: "r"(a) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

/* ADR-0089 D4.4: the block must lie wholly below the device tree's 3 GB DMA range */
static inline int usbp_hw_dma_ok(uint64_t pa, uint64_t len)
{
    return pa + len <= PCIE_RPI4_DMA_LIMIT;
}

static inline void usbp_hw_puts(const char *s)
{
    uart0_puts(s);
}

static inline void usbp_hw_flush(void)
{
    uart0_tx_flush();
}

/* the map is the identity (mmu.c, ADR-0089 D4.4): the address written into the controller is the structure's own */
static inline uint64_t usbp_hw_pa(const volatile void *p)
{
    return (uint64_t)(uintptr_t)p;
}

#endif /* USBP_HOST_FAKE */

#endif /* AMINDS_HAL_RPI4_USB_PROBE_HW_H */
