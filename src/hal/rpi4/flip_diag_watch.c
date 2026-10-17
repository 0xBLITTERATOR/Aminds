/*
 * flip_diag_watch.c - R0546 GATE 4 FINDING B1-HANG, OPTION A, KERNEL D7 (Francesco, 2026-10-17: "a"; flip_diag_watch.h holds the design and the
 * area's layout). A DIAGNOSTIC kernel only, never a product: compiled only by -DAMINDS_FLIP_DIAG=D7, WITHOUT LTO and with -Os
 * (CMakeLists.txt), and nothing is judged on it (releases/R0546_Flip_Core/docs/gate4_diag3_kernels.md).
 *
 * WHERE THE BYTES GO, so that nothing D2 places moves: the recorder, core 3's entry, the strings and the larger functions live in .text.boot
 * (FDW_SEC), which link.ld places at 0x80000 before .text, and .text is 2,048-aligned at 0x80800, so they fill the gap after boot.S's _start;
 * the small printing helpers (FDW_TXT) live in plain .text, which link.ld's `*(.text) *(.text.*)` places after every other unit's .text and
 * before smp_entry.S's .text.smp, in the gap before the 2,048-aligned vectors. .rodata, .data and .bss therefore start where D2's do, and the
 * build compares every data symbol of D7 with D2's by nm. This unit defines NO data object (no .data, .bss or .rodata: the build checks the
 * object's sections): core 0's records live in the area at FDW_BASE, core 3's state in its registers and on its stack in the area's second
 * page.
 *
 * Core 0's side: am_fdw_reset (kernel_main, before the release), am_fdw_arm (fc_start) and the recorder am_fdw_crumb / am_fdw_crumb_step,
 * reached by the FDW_CRUMB* macros' one `bl am_fdw_crumb_<id>`, whose entry puts the id in x16.
 * Core 3's side: am_fdw_core3 (from smp_idle, smp_entry.S) and the watchdog am_fdw_watch_main. Its only stores are to its own stack and to the
 * PL011's data register (fdw_putc, the one store not on sp); it reads core 0's objects only through the pointers core 0 put in the area, and
 * only inside [0x80000, FDW_BASE). Core 0's PC/ELR is NOT read: no architectural register of one core is readable by another, and the
 * external-debug PC sample register's BCM2711 address and access conditions are in none of the Authorized Ground Truth, so it is not tried.
 * The PL011 is written only after 500 ms without a crumb (core 0 stopped); the residual risk of interleaving with core 0's own output is
 * docs/gate4_diag3_kernels.md's.
 */
#include <stdint.h>
#include <stddef.h>
#include "flip_diag_watch.h"
#include "smp_flip_cells.h"   /* fc0_t, fc_pub_t, fc_shared_t: offsets only */
#include "smp_flip_ctx.h"
#ifdef AM_CORES_FLIP_DIAG_HOOK
#include "am_audio_rpi4.h"     /* D10: offsetof(am_audio_rpi4_t, head), sizeof: offsets only, no code */
#include "am_pwm_dma_rpi4.h"   /* D10: the chain's and the store's layout (am_pwm_dma_chain_t, am_pwm_dma_store_t, AM_PWM_DMA_NCB): offsets only */
#endif

#define FDW_SEC  __attribute__((section(".text.boot")))   /* the gap before .text (link.ld: .text is 2,048-aligned at 0x80800) */
#define FDW_TXT  __attribute__((noinline))               /* plain .text: this object is the last of the link, so its .text lands after every other
                                                            unit's .text and before smp_entry.S's .text.smp, in the gap before the 2,048-aligned
                                                            vectors (smp_vectors_el2); nothing after them moves */
#define FDW_RD(off) (*(volatile const uint64_t *)(uintptr_t)(FDW_BASE + (off)))

/* the PL011's two registers this unit touches, as uart0.c defines them (UART0_BASE 0xFE201000, DR +0x00, FR +0x18, FR.TXFF bit 5) */
#define FDW_PL011_DR    0xFE201000u
#define FDW_PL011_FR    0xFE201018u
#define FDW_FR_TXFF     (1u << 5)
#define FDW_IMG_LO      0x80000u          /* the image's first byte (link.ld): a pointer from the area is followed only inside [FDW_IMG_LO, FDW_BASE) */
#ifdef AM_CORES_FLIP_DIAG_HOOK
#define FDW_SEC10 FDW_TXT   /* D10: what .text.boot (2,048 bytes less boot.S's 216) cannot hold joins the small helpers in the gap before the vectors */
/* D10's probes, read by core 3; each address checked against the code and the datasheet extracts (docs/gate4_diag5_kernels.md section 4.4):
 *   the PL011's FR: uart0.c's UART0_FR = UART0_BASE 0xFE201000 + 0x18 (FDW_PL011_FR above; PL011 TRM via R0474's extract: RO flags);
 *   PWM1: am_audio_rpi4.c's PWM_BASE = PERIPHERAL_BASE 0xFE000000 + 0x20C800 (BCM2711 ARM Peripherals 8.6: "the PWM1 register base address is
 *   0x7e20c800", Table 152: CTL 0x00, STA 0x04, DMAC 0x08; STA's flags RO or W1C, CTL and DMAC RW: a read has no side effect);
 *   the DMA channel: am_pwm_dma_rpi4.c's ch_reg() = 0xFE007000 + 0x100 x channel + {CS 0x00, CONBLK_AD 0x04, TXFR_LEN 0x14, DEBUG 0x20}
 *   (ch. 4.2: "Channel 0 ... 0x7e007000 ... adjacent DMA Channels are offset by 0x100", Table 37); the channel read from the chain
 *   (g_chain.channel, pick_channel's 0-10) and refused outside 0..10, so no DMA4 channel (11-14, whose DEBUG errors clear on a read) is read;
 *   on channels 0-10 DEBUG's error bits are W1C (Table 49), CS's RO bits are read without effect. */
#define FDW_PWM_CTL     0xFE20C800u
#define FDW_PWM_STA     0xFE20C804u
#define FDW_PWM_DMAC    0xFE20C808u
#define FDW_DMA_CH0     0xFE007000u
#endif

/* the literal numbers the assembly below uses, tied to the header's names */
_Static_assert(FDW_BASE == 0x01000000u, "D7: the assembly's movz #0x100, lsl #16");
_Static_assert(FDW_MAGIC_OFF == 0x000u && FDW_FRAMEP_OFF == 0x008u && FDW_COUNT_OFF == 0x080u, "D7: the recorder's offsets");
#ifndef AM_CORES_FLIP_DIAG_HOOK
_Static_assert(FDW_RING_OFF == 0x100u && FDW_RING_N == 64u && FDW_LAST_OFF == 0x500u && FDW_LAST_N == 16u, "D7: the ring and the table");
#define FDW_S_LAST  "0x500"   /* the asm's FDW_LAST_OFF */
#define FDW_S_RMASK "63"      /* the asm's FDW_RING_N - 1 */
#define FDW_S_L5    ""
#else
_Static_assert(FDW_RING_OFF == 0x100u && FDW_RING_N == 128u && FDW_LAST_OFF == 0x900u && FDW_LAST_N == 16u, "D10: the ring and the table");
_Static_assert(FDW_CHAIN_OFF + 8u <= FDW_RING_OFF && FDW_STRIDEP_OFF >= FDW_COUNT_OFF + 64u, "D10: the pointers sit between the count's line and the ring");
#define FDW_S_LAST  "0x900"
#define FDW_S_RMASK "127"
#define FDW_S_L5    "5:"      /* am_fdw_pcv joins the recorder here, with x0 = the value */
#endif
_Static_assert(FDW_RING_OFF + 16u * FDW_RING_N <= FDW_LAST_OFF && FDW_LAST_OFF + 16u * FDW_LAST_N <= 0x1000u, "D7: page 0 holds the records");
_Static_assert(FDW_STACK_TOP == 0x2000u && FDW_SIZE == 0x2000u, "D7: core 3's stack is page 1");
_Static_assert(FDW_EV_STEP_OUT < FDW_LAST_N, "D7: every id indexes the table");

/*
 * THE RECORDER (core 0) and CORE 3'S ENTRY, in assembly so that a call site costs one `bl` and clobbers x16, x17, x30 only.
 *   entry = { (id << 32) | *(uint32_t *)frame_ptr, CNTPCT } written at ring[count % 64] (and at last[id] for am_fdw_crumb), then count + 1.
 *   While the magic word is 0 (before fc_start arms it) the recorder returns at once.
 */
__asm__(
    ".pushsection .text.boot, \"ax\", %progbits\n"
    "    .balign 4\n"
    /* the fourteen entries: the id in x16, then the recorder (ids 1-12: am_fdw_crumb; 13-14, the step: am_fdw_crumb_step) */
    "    .global am_fdw_crumb_1\n"
    "am_fdw_crumb_1:\n"
    "    mov  x16, #1\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_2\n"
    "am_fdw_crumb_2:\n"
    "    mov  x16, #2\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_3\n"
    "am_fdw_crumb_3:\n"
    "    mov  x16, #3\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_4\n"
    "am_fdw_crumb_4:\n"
    "    mov  x16, #4\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_5\n"
    "am_fdw_crumb_5:\n"
    "    mov  x16, #5\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_6\n"
    "am_fdw_crumb_6:\n"
    "    mov  x16, #6\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_7\n"
    "am_fdw_crumb_7:\n"
    "    mov  x16, #7\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_8\n"
    "am_fdw_crumb_8:\n"
    "    mov  x16, #8\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_9\n"
    "am_fdw_crumb_9:\n"
    "    mov  x16, #9\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_10\n"
    "am_fdw_crumb_10:\n"
    "    mov  x16, #10\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_11\n"
    "am_fdw_crumb_11:\n"
    "    mov  x16, #11\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_12\n"
    "am_fdw_crumb_12:\n"
    "    mov  x16, #12\n"
    "    b    am_fdw_crumb\n"
    "    .global am_fdw_crumb_13\n"
    "am_fdw_crumb_13:\n"
    "    mov  x16, #13\n"
    "    b    am_fdw_crumb_step\n"
    "    .global am_fdw_crumb_14\n"
    "am_fdw_crumb_14:\n"
    "    mov  x16, #14\n"
    "    b    am_fdw_crumb_step\n"

    "    .global am_fdw_crumb_step\n"
    "    .type am_fdw_crumb_step, %function\n"
    "am_fdw_crumb_step:\n"
    "    stp  x0, x1, [sp, #-32]!\n"
    "    stp  x2, x3, [sp, #16]\n"
    "    mov  x2, #0\n"                        /* the step events: the ring only */
    "    b    1f\n"
    "    .size am_fdw_crumb_step, . - am_fdw_crumb_step\n"
    "    .global am_fdw_crumb\n"
    "    .type am_fdw_crumb, %function\n"
    "am_fdw_crumb:\n"
    "    stp  x0, x1, [sp, #-32]!\n"
    "    stp  x2, x3, [sp, #16]\n"
    "    mov  x2, #1\n"
    "1:  movz x17, #0x100, lsl #16\n"           /* FDW_BASE */
    "    ldr  x0, [x17, #0x000]\n"              /* the magic: 0 = not armed */
    "    cbz  x0, 3f\n"
    "    ldr  x0, [x17, #0x008]\n"              /* &g_machine.timing.frame */
    "    ldr  w0, [x0]\n"
    FDW_S_L5
    "    orr  x0, x0, x16, lsl #32\n"           /* (id << 32) | field */
    "    mrs  x1, cntpct_el0\n"
    "    cbz  x2, 2f\n"
    "    add  x3, x17, #" FDW_S_LAST "\n"                /* FDW_LAST_OFF */
    "    add  x3, x3, x16, lsl #4\n"
    "    stp  x0, x1, [x3]\n"
    "2:  ldr  x3, [x17, #0x080]\n"              /* the count */
    "    and  x2, x3, #" FDW_S_RMASK "\n"
    "    add  x2, x17, x2, lsl #4\n"
    "    stp  x0, x1, [x2, #0x100]\n"           /* FDW_RING_OFF */
    "    add  x3, x3, #1\n"
    "    str  x3, [x17, #0x080]\n"
    "3:  ldp  x2, x3, [sp, #16]\n"
    "    ldp  x0, x1, [sp], #32\n"
    "    ret\n"
    "    .size am_fdw_crumb, . - am_fdw_crumb\n"
#ifdef AM_CORES_FLIP_DIAG_HOOK
    /* D10: the pc crumbs. Site `bl am_fdw_pc`: the id is the return address (x30), the ring only; site `mov x15, <v>; bl am_fdw_pcv`: the id
     * is the return address with bit 31 set (the image lies below 16 MiB, so bit 31 marks a value crumb), and the value's low 32 bits take the
     * field's place. Both save as am_fdw_crumb does and join it (1: the magic test; 5: the record) */
    "    .global am_fdw_pc\n"
    "    .type am_fdw_pc, %function\n"
    "am_fdw_pc:\n"
    "    stp  x0, x1, [sp, #-32]!\n"
    "    stp  x2, x3, [sp, #16]\n"
    "    mov  x16, x30\n"
    "    mov  x2, #0\n"
    "    b    1b\n"
    "    .size am_fdw_pc, . - am_fdw_pc\n"
    "    .global am_fdw_pcv\n"
    "    .type am_fdw_pcv, %function\n"
    "am_fdw_pcv:\n"
    "    stp  x0, x1, [sp, #-32]!\n"
    "    stp  x2, x3, [sp, #16]\n"
    "    orr  x16, x30, #0x80000000\n"
    "    mov  x2, #0\n"
    "    movz x17, #0x100, lsl #16\n"
    "    ldr  x0, [x17, #0x000]\n"
    "    cbz  x0, 3b\n"
    "    mov  w0, w15\n"
    "    b    5b\n"
    "    .size am_fdw_pcv, . - am_fdw_pcv\n"
#endif
    "    .global am_fdw_core3\n"
    "    .type am_fdw_core3, %function\n"
    "am_fdw_core3:\n"                           /* core 3, from smp_idle: its own stack, page 1 of the area */
    "    movz x0, #0x100, lsl #16\n"
    "    add  x0, x0, #0x2000\n"
    "    mov  sp, x0\n"
    "    bl   am_fdw_watch_main\n"
    "4:  yield\n"
    "    b    4b\n"
    "    .size am_fdw_core3, . - am_fdw_core3\n"
    /* the strings: in .text.boot too, so that no .rodata byte is added */
    "fdw_s_hdr:   .asciz \"\\r\\n[R0546 WD] stall ms=\"\n"
    "fdw_s_pc:    .asciz \"\\r\\n[R0546 WD] pc: not readable\\r\\n\"\n"
    "fdw_s_tag:   .asciz \"[R0546 WD] \"\n"
#ifndef AM_CORES_FLIP_DIAG_HOOK
    "fdw_s_words: .asciz \"fc_active=\", \"mbox_closed=\", \"last_tail=\", \"stall_fields=\", \"fstall=\", \"said_stall=\"\n"
#endif
    "fdw_s_bad:   .asciz \" bad pointer\"\n"
    "fdw_s_end:   .asciz \"end dump\"\n"
    "    .balign 4\n"
    ".popsection\n");

extern const char fdw_s_hdr[], fdw_s_pc[], fdw_s_tag[], fdw_s_words[], fdw_s_bad[], fdw_s_end[];

void am_fdw_watch_main(void);

/* ---- core 0 -------------------------------------------------------------------------------------------------------------------------- */

/* kernel_main, before the release: page 0 zeroed, so the recorder is off and core 3 waits, whatever the RAM held at power-on */
FDW_SEC void am_fdw_reset(void)
{
    uint32_t off;

    for (off = 0u; off < 0x1000u; off += 8u) {
        *(volatile uint64_t *)(uintptr_t)(FDW_BASE + off) = 0u;
    }
}

/* fc_start, once the flip core is started: the time of the arm, then the magic, ordered after every earlier store of page 0 */
FDW_SEC void am_fdw_arm(void)
{
    uint64_t t;

    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(t) :: "memory");
    *(volatile uint64_t *)(uintptr_t)(FDW_BASE + FDW_ARMT_OFF) = t;
    __asm__ volatile("dmb ish" ::: "memory");
    *(volatile uint64_t *)(uintptr_t)(FDW_BASE + FDW_MAGIC_OFF) = FDW_MAGIC;
}

/* ---- core 3 -------------------------------------------------------------------------------------------------------------------------- */

static inline __attribute__((always_inline)) uint64_t fdw_now(void)
{
    uint64_t v;

    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(v) :: "memory");
    return v;
}

static inline __attribute__((always_inline)) uint64_t fdw_freq(void)
{
    uint64_t v;

    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

FDW_TXT static void fdw_sleep(uint64_t ticks)
{
    uint64_t t0 = fdw_now();

    while (fdw_now() - t0 < ticks) {
        __asm__ volatile("yield");
    }
}

/* the one store of core 3 that is not on its stack: a byte into the PL011's transmit FIFO, after at most 10 ms of TXFF (then the byte is dropped) */
FDW_TXT static void fdw_putc(char c)
{
    uint64_t t0 = fdw_now();
    uint64_t lim = fdw_freq() / 100u;

    while ((*(volatile const uint32_t *)(uintptr_t)FDW_PL011_FR & FDW_FR_TXFF) != 0u) {
        if (fdw_now() - t0 > lim) {
            return;
        }
    }
    *(volatile uint32_t *)(uintptr_t)FDW_PL011_DR = (uint32_t)(uint8_t)c;
}

FDW_TXT static void fdw_puts(const char *s)
{
    while (*s != '\0') {
        fdw_putc(*s++);
    }
}

FDW_TXT static void fdw_hex(uint64_t v)
{
    unsigned nd = 16u;

    while (nd-- > 0u) {
        unsigned d = (unsigned)((v >> (4u * nd)) & 0xFu);
        fdw_putc((char)(d < 10u ? '0' + d : 'a' + d - 10u));
    }
}

FDW_TXT static void fdw_dec(uint64_t v)
{
    uint64_t p = 1u;   /* no digit buffer: core 3's only stores stay its frame's saves (check_core3_watch.py C2) */

    while (v / p >= 10u) {
        p *= 10u;
    }
    do {
        fdw_putc((char)('0' + (v / p) % 10u));
        p /= 10u;
    } while (p != 0u);
}

/* " <ch>=" */
FDW_TXT static void fdw_lbl(char ch)
{
    fdw_putc(' ');
    fdw_putc(ch);
    fdw_putc('=');
}

FDW_TXT static void fdw_nl(void)
{
    fdw_putc('\r');
    fdw_putc('\n');
}

/* "[R0546 WD] <kind>" */
FDW_TXT static void fdw_tag(char kind)
{
    fdw_puts(fdw_s_tag);
    fdw_putc(kind);
}

FDW_SEC static int fdw_ok(uint64_t p, uint64_t len)
{
    return p >= FDW_IMG_LO && p < FDW_BASE && len <= FDW_BASE - p;
}

/* a word of core 0's, through a pointer from the area: 0 if the pointer is outside the image */
#ifdef AM_CORES_FLIP_DIAG_HOOK
FDW_SEC10 static uint64_t fdw_word(uint32_t off, unsigned bytes)
#else
FDW_SEC static uint64_t fdw_word(uint32_t off, unsigned bytes)
#endif
{
    uint64_t p = FDW_RD(off);

    if (!fdw_ok(p, bytes)) {
        return 0u;
    }
    return bytes == 8u ? *(volatile const uint64_t *)(uintptr_t)p : (uint64_t)*(volatile const uint32_t *)(uintptr_t)p;
}

/* "[R0546 WD] <kind> <address>: <8 bytes> <8 bytes>", 16 bytes a line, from a rounded down to 16 */
FDW_SEC static void fdw_mem(char kind, uint64_t a, uint64_t len)
{
    uint64_t e;

    a &= ~(uint64_t)15u;
    if (!fdw_ok(a, len)) {
        fdw_tag(kind);
        fdw_puts(fdw_s_bad);
        fdw_nl();
        return;
    }
    for (e = a + len; a < e; a += 16u) {
        fdw_tag(kind); fdw_putc(' '); fdw_hex(a); fdw_putc(':');
        fdw_putc(' '); fdw_hex(*(volatile const uint64_t *)(uintptr_t)a);
        fdw_putc(' '); fdw_hex(*(volatile const uint64_t *)(uintptr_t)(a + 8u));
        fdw_nl();
    }
}

/* "[R0546 WD] <kind> <n> e=<id> f=<field> c=<CNTPCT>" */
FDW_SEC static void fdw_entry(char kind, uint64_t i, uint32_t off)
{
    uint64_t w0 = FDW_RD(off), w1 = FDW_RD(off + 8u);

    fdw_tag(kind); fdw_putc(' '); fdw_dec(i);
#ifdef AM_CORES_FLIP_DIAG_HOOK
    /* D10: both halves in hex - e below 0x80000 is one of D7's ids (f the field); from 0x80000 up a pc crumb's return address, bit 31 set when
     * f is the value read (am_fdw_pcv), clear when f is the field (am_fdw_pc) */
    fdw_lbl('e'); fdw_hex(w0 >> 32);
    fdw_lbl('f'); fdw_hex(w0 & 0xFFFFFFFFu);
#else
    fdw_lbl('e'); fdw_dec(w0 >> 32);
    fdw_lbl('f'); fdw_dec(w0 & 0xFFFFFFFFu);
#endif
    fdw_lbl('c'); fdw_hex(w1);
    fdw_nl();
}
#ifdef AM_CORES_FLIP_DIAG_HOOK

/* D10: "[R0546 WD] P<kind> <address>=<value>", the label and the address ON THE WIRE BEFORE THE READ: the dsb sy completes the label's writes
 * to the PL011 (its FIFO then sends them on its own), so a read that never completes leaves "P<kind> <address>=" with no value after it */
FDW_TXT static void fdw_probe(char kind, uint64_t a)
{
    fdw_tag('P'); fdw_putc(kind); fdw_putc(' '); fdw_hex(a); fdw_putc('=');
    __asm__ volatile("dsb sy" ::: "memory");
    fdw_hex(*(volatile const uint32_t *)(uintptr_t)a);
    fdw_nl();
}

/* D10: a pointer core 0 put in the area, followed for an 8-byte word: 0 when either is outside the image */
FDW_SEC10 static uint64_t fdw_at(uint64_t p, uint64_t off)
{
    return (p != 0u && fdw_ok(p + off, 8u)) ? *(volatile const uint64_t *)(uintptr_t)(p + off) : 0u;
}
#endif

/*
 * ONE DUMP. The lines, each beginning "[R0546 WD] ":
 *   "stall ms=<ms without a crumb> k=<dump number> n=<crumb count> t=<CNTPCT now> a=<CNTPCT at the arm>", then "pc: not readable";
 *   "r <crumb number> e=<id> f=<field> c=<CNTPCT>"  the last 64 crumbs, oldest first (flip_diag_watch.h names the ids);
 *   "l <id> e=<id> f=<field> c=<CNTPCT>"           the last crumb of each kind that has occurred (not the two step ids);
 *   "w fc_active= mbox_closed= last_tail= stall_fields= fstall= said_stall="   core 0's flip words, decimal;
 *   "D <address>: ..."  the draw-buffer state, g_fb.fc (fc0_t: head, d, closing[6], nclosing, nbuf, cdrop, fcut), 64 bytes;
 *   "K <address>: ..."  back (core 2's word: tail << 32 | busy) and the rest of its 16 bytes;
 *   "A <address>: ..."  g_fc_active's 128-byte cell with the cells before and after it (Addendum 2 B3's 0x164a00 neighbourhood);
 *   "S <address>: ..."  g_flip_shared (pub, back, ctl, stat) with 128 bytes on each side (B3's 0x164d80 neighbourhood after it);
 *   "B <address>: ..."  g_fb with 64 bytes on each side;
 *   "end dump k=<dump number>".
 */
FDW_SEC static void fdw_dump(uint64_t k, uint64_t c, uint64_t stall, uint64_t f)
{
    uint64_t i, n, fb, sh;
    unsigned j;
#ifndef AM_CORES_FLIP_DIAG_HOOK
    const char *s;
#endif

    fdw_puts(fdw_s_hdr); fdw_dec(stall / (f / 1000u));
    fdw_lbl('k'); fdw_dec(k);
    fdw_lbl('n'); fdw_dec(c);
    fdw_lbl('t'); fdw_hex(fdw_now());
    fdw_lbl('a'); fdw_hex(FDW_RD(FDW_ARMT_OFF));
    fdw_puts(fdw_s_pc);
    n = c < FDW_RING_N ? c : FDW_RING_N;
    for (i = c - n; i < c; i++) {
        fdw_entry('r', i, FDW_RING_OFF + 16u * (uint32_t)(i % FDW_RING_N));
    }
    for (j = 1u; j < FDW_LAST_N; j++) {
        if (FDW_RD(FDW_LAST_OFF + 16u * j + 8u) != 0u) {
            fdw_entry('l', j, FDW_LAST_OFF + 16u * j);
        }
    }
#ifndef AM_CORES_FLIP_DIAG_HOOK
    /* the six words: their pointers sit at FDW_ACTIVE_OFF + 8 j, j = 0..5, in fdw_s_words' order; the fifth (g_fc_fstall) is 64-bit
     * [D10: not printed - the same six words are in the "A" and "S" dumps below (D2's layout: g_fc_active alone at 0x164a00, the other five on
     * the line after g_flip_shared), and .text.boot cannot hold both] */
    fdw_tag('w');
    for (j = 0u, s = fdw_s_words; j < 6u; j++) {
        fdw_putc(' ');
        fdw_puts(s);
        while (*s++ != '\0') {
        }
        fdw_dec(fdw_word(FDW_ACTIVE_OFF + 8u * j, j == 4u ? 8u : 4u));
    }
    fdw_nl();
#endif
    fb = FDW_RD(FDW_FB_OFF);
    sh = FDW_RD(FDW_SH_OFF);
    fdw_mem('D', fb + FDW_RD(FDW_FCOFF_OFF), sizeof(fc0_t));
    fdw_mem('K', sh + offsetof(fc_shared_t, back), 16u);
    fdw_mem('A', (FDW_RD(FDW_ACTIVE_OFF) & ~(uint64_t)127u) - 128u, 384u);
    fdw_mem('S', sh - 128u, FDW_RD(FDW_SHSZ_OFF) + 256u);
    fdw_mem('B', fb - 64u, FDW_RD(FDW_FBSZ_OFF) + 128u);
#ifdef AM_CORES_FLIP_DIAG_HOOK
    /* D10, through the pointers core 0 put in the area (fdw_mem and fdw_at follow none outside the image):
     *   "X" .data's neighbourhood, 64 bytes from 32 below g_clean_stride (.data is g_clean_stride and g_fc_virt_req, 8 bytes);
     *   "H" the 16-byte lines holding g_wait_hook and g_wait_hook_ctx;
     *   "G" the chain (am_pwm_dma_chain_t: state, reason, reason_word, seq[], linked[], seen[], tail, next_seq, the counters, the channel);
     *   "U" g_audio from its ring's head to its end (head, tail, last, the counters, ready, rs_frac, rs_step, the dma pointer ...);
     *   "C" the 17 control blocks, 64 bytes each (ti, source_ad, dest_ad, txfr_len, word4, nextconbk, two reserved words, the padding);
     * then THE PROBES, last, because a probe that never returns stops core 3 too. */
    {
        uint64_t ch = FDW_RD(FDW_CHAIN_OFF), au = FDW_RD(FDW_AUDIO_OFF), st, n;

        fdw_mem('X', FDW_RD(FDW_STRIDEP_OFF) - 32u, 64u);
        fdw_mem('H', FDW_RD(FDW_HOOKP_OFF), 16u);
        fdw_mem('H', FDW_RD(FDW_HOOKCP_OFF), 16u);
        fdw_mem('G', ch, sizeof(am_pwm_dma_chain_t));
        fdw_mem('U', au + offsetof(am_audio_rpi4_t, head), sizeof(am_audio_rpi4_t) - offsetof(am_audio_rpi4_t, head));
        st = fdw_at(ch, offsetof(am_pwm_dma_chain_t, st));
        fdw_mem('C', st + offsetof(am_pwm_dma_store_t, cb), sizeof(((am_pwm_dma_store_t *)0)->cb));   /* the 17 blocks, 64 bytes each */
        fdw_probe('F', FDW_PL011_FR);
        fdw_probe('S', FDW_PWM_STA);
        fdw_probe('L', FDW_PWM_CTL);
        fdw_probe('M', FDW_PWM_DMAC);
        n = fdw_at(ch, offsetof(am_pwm_dma_chain_t, channel)) & 0xFFFFFFFFu;   /* int channel, little-endian: the low word */
        if (ch != 0u && n <= 10u) {
            n = FDW_DMA_CH0 + 0x100u * n;
            fdw_probe('C', n);
            fdw_probe('A', n + 0x04u);
            fdw_probe('T', n + 0x14u);
            fdw_probe('D', n + 0x20u);
        } else {
            fdw_tag('P'); fdw_puts(fdw_s_bad); fdw_nl();   /* no chain, or a channel outside 0..10: the DMA probes are not run */
        }
    }
#endif
    fdw_tag(' ');
    fdw_puts(fdw_s_end);
    fdw_lbl('k'); fdw_dec(k);
#ifdef AM_CORES_FLIP_DIAG_HOOK
    fdw_lbl('n'); fdw_dec(FDW_RD(FDW_COUNT_OFF));   /* D10: the count again - moved since the header, core 0 is still recording */
#endif
    fdw_nl();
}

/* the watchdog: wait for the arm; poll the count every 10 ms; 500 ms without a crumb -> dump, then every 10 s while the count stays still; a count
 * that moves again ends the dumps (core 0 runs: core 3 goes silent and watches again) */
#ifdef AM_CORES_FLIP_DIAG_HOOK
#define FDW_PROGRESS() fdw_word(FDW_FRAMEP_OFF, 4u)   /* D10: the machine field (core 0 may keep recording while stuck in a loop) */
#else
#define FDW_PROGRESS() FDW_RD(FDW_COUNT_OFF)          /* D7: the crumb count */
#endif
FDW_SEC void am_fdw_watch_main(void)
{
    const uint64_t f = fdw_freq();
    const uint64_t tick = f / 100u;
    uint64_t last, t_last, k = 0u;

    while (FDW_RD(FDW_MAGIC_OFF) != FDW_MAGIC) {
        fdw_sleep(tick);
    }
    last = FDW_PROGRESS();
    t_last = fdw_now();
    for (;;) {
        uint64_t c, now;

        fdw_sleep(tick);
        c = FDW_PROGRESS();
        now = fdw_now();
        if (c != last) {
            last = c;
            t_last = now;
            continue;
        }
        if (now - t_last < f / 2u) {
            continue;
        }
        for (;;) {
            uint64_t t1;
            int moved = 0;

#ifdef AM_CORES_FLIP_DIAG_HOOK
            fdw_dump(++k, FDW_RD(FDW_COUNT_OFF), now - t_last, f);   /* D10: the ring is indexed by the count; the trigger was the field */
#else
            fdw_dump(++k, c, now - t_last, f);
#endif
            t1 = fdw_now();
            while (fdw_now() - t1 < 10u * f) {
                fdw_sleep(tick);
                if (FDW_PROGRESS() != c) {
                    moved = 1;
                    break;
                }
            }
            if (moved) {
                break;
            }
            now = fdw_now();
        }
        last = FDW_PROGRESS();
        t_last = fdw_now();
    }
}
