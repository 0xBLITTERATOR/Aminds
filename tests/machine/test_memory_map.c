/*
 * test_memory_map.c
 *
 * Host-Side Automated Validation for R0355 - Memory System: The
 * Historical Map (ADR-0016, Accepted subject to ratification).
 * Binding spec: releases/R0355_Memory_System_Historical_Map/specs/
 * historical_map_semantics.md, Sec 7 - the eight groups below follow
 * its numbering.
 *
 * This suite is a MEMFAULT_SUITES member: it links memfault.c with
 * -Wl,--wrap on the six timed accessors, both to self-test the harness
 * (group 6) and to prove the wrappers are transparent when disarmed
 * (every other group runs through them).
 *
 * FRAME BUDGET (spec Sec 7.7): the largest frames here hold one
 * am_memory_t (~768 KiB) or one am_machine_t (~768 KiB + subsystems),
 * well under the -Wframe-larger-than=4500000 guard; the host stack
 * must be >= 8 MiB (the Linux default). On the bare-metal target
 * (16 KiB stack, link.ld) instances of these types are static/.bss
 * ONLY - this suite is host-side and keeps them on the stack
 * deliberately, as every prior suite does.
 */
#include "aminds/am_memory.h"
#include "aminds/am_machine.h"
#include "aminds/am_cpu.h" /* R0357: the RESET-instruction overlay test */
#include "aminds/am_bus.h"
#include "aminds/am_timing.h"
#include "memfault.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

/*
 * A deterministic 256 KiB ROM image, static so no frame carries it.
 * The pattern is arbitrary but position-dependent, so a word read at
 * the wrong offset cannot accidentally match.
 */
static unsigned char g_rom_image[AM_MEMORY_ROM_SIZE];

static void fill_rom_pattern(void)
{
    uint32_t i;
    for (i = 0u; i < AM_MEMORY_ROM_SIZE; i++) {
        g_rom_image[i] = (unsigned char)((i * 7u) ^ (i >> 8) ^ 0xA5u);
    }
}

static uint16_t rom_word_at(uint32_t offset)
{
    return (uint16_t)(((uint16_t)g_rom_image[offset] << 8)
                    | (uint16_t)g_rom_image[offset + 1u]);
}

/* ------------------------------------------------------------------ */
/* Group 1 - window decode: one probe per normative-table row         */
/* (ADR-0016 Decision 1; AHRM node00D3 via F-M1). DEVICE and UNMAPPED */
/* behave identically THIS release (the class arrives at R0356, the   */
/* owners later); each probe cites the row and kind the table assigns.*/
/* ------------------------------------------------------------------ */
static void test_window_decode_one_probe_per_normative_row(void)
{
    am_memory_t mem;
    uint16_t w = 0xFFFFu;
    uint8_t b = 0xFFu;

    printf("test_window_decode_one_probe_per_normative_row\n");

    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");
    fill_rom_pattern();
    CHECK(am_memory_load_rom(&mem, g_rom_image, AM_MEMORY_ROM_SIZE) == AM_OK,
          "full-size ROM image loads");

    /* $000000-$07FFFF CHIP (rows 1-2: 512K chip RAM, reference config) */
    CHECK(am_memory_storage_write16(&mem, 0x000000u, 0x1234u) == AM_OK,
          "row $000000 CHIP: storage write at first word");
    CHECK(am_memory_storage_write16(&mem, 0x07FFFEu, 0x5678u) == AM_OK,
          "row $000000 CHIP: storage write at last word $07FFFE");
    CHECK(am_memory_read16(&mem, 0x000000u, &w) == AM_OK && w == 0x1234u,
          "row $000000 CHIP: timed read returns the stored word");
    CHECK(am_memory_read16(&mem, 0x07FFFEu, &w) == AM_OK && w == 0x5678u,
          "row $000000 CHIP: timed read at $07FFFE returns the stored word");

    /* $080000-$1FFFFF UNMAPPED (extended chip absent - D1)
     * [R0565 ADR-0016 A1 (CC-46, RATIFIED 2026-11-22): amended where it
     * lives - the range is chip RAM repeated at address AND $7FFFF, so
     * $080000 reads chip[0] ($1234, written above) and $1FFFFE reads
     * $07FFFE ($5678). Was: both read $0000 (H-M1).] */
    CHECK(am_memory_read16(&mem, 0x080000u, &w) == AM_OK && w == 0x1234u,
          "row $080000 CHIP repeat (R0565 ADR-0016 A1): reads $000000's word");
    CHECK(am_memory_read16(&mem, 0x1FFFFEu, &w) == AM_OK && w == 0x5678u,
          "row $080000 CHIP repeat (R0565 ADR-0016 A1): last word $1FFFFE reads $07FFFE's word");

    /* $200000-$9FFFFF DEVICE (primary auto-config space - F-M1) */
    CHECK(am_memory_read16(&mem, 0x200000u, &w) == AM_OK && w == 0x0000u,
          "row $200000 DEVICE autoconfig: reads $0000 (H-M3)");

    /* $A00000-$BEFFFF UNMAPPED (reserved - H-M1) */
    CHECK(am_memory_read16(&mem, 0xA00000u, &w) == AM_OK && w == 0x0000u,
          "row $A00000 UNMAPPED: reads $0000");

    /* $BF0000-$BFCFFF UNMAPPED - the range node00D3 names in NO row
     * (ADR-0016 D1 note c): decoded by fall-through, disclosed. */
    CHECK(am_memory_read16(&mem, 0xBF0000u, &w) == AM_OK && w == 0x0000u,
          "row $BF0000 UNMAPPED (no source row - D1 note c): reads $0000");

    /* $BFD000-$BFDFFF DEVICE CIA-B (full-page bound is a convention
     * beyond the printed BFD000-BFDF00 - D1 note b) */
    CHECK(am_memory_read8(&mem, 0xBFD000u, &b) == AM_OK && b == 0x00u,
          "row $BFD000 DEVICE CIA-B: reads $00");

    /* $BFE000-$BFEFFF DEVICE CIA-A ($BFE001 is PRA, the OVL bit's own
     * address - node012E) */
    CHECK(am_memory_read8(&mem, 0xBFE001u, &b) == AM_OK && b == 0x00u,
          "row $BFE000 DEVICE CIA-A: PRA $BFE001 reads $00");

    /* $BFF000-$BFFFFF UNMAPPED */
    CHECK(am_memory_read16(&mem, 0xBFF000u, &w) == AM_OK && w == 0x0000u,
          "row $BFF000 UNMAPPED: reads $0000");

    /* $C00000-$C7FFFF SLOW storage (R0358). R0355 probed this row as
     * UNMAPPED, "slow RAM absent in the reference configuration";
     * Francesco's written ratification of 2026-08-24 configured the
     * A501 trapdoor window through ADR-0016 D1/D7's own "when
     * configured" provision, and this probe expired with it. */
    CHECK(am_memory_storage_write16(&mem, 0xC00000u, 0x510Bu) == AM_OK
              && am_memory_read16(&mem, 0xC00000u, &w) == AM_OK && w == 0x510Bu,
          "row $C00000 SLOW storage (R0358, ratified config): round-trips");
    CHECK(am_memory_read16(&mem, 0xC80000u, &w) == AM_OK && w == 0x0000u,
          "row $C80000 UNMAPPED: the unpopulated rest of the slow window reads $0000");

    /* $D80000-$DBFFFF UNMAPPED */
    CHECK(am_memory_read16(&mem, 0xD80000u, &w) == AM_OK && w == 0x0000u,
          "row $D80000 UNMAPPED: reads $0000");

    /* $DC0000-$DCFFFF DEVICE (real time clock, absent) */
    CHECK(am_memory_read16(&mem, 0xDC0000u, &w) == AM_OK && w == 0x0000u,
          "row $DC0000 DEVICE RTC: reads $0000");

    /* $DD0000-$DEFFFF UNMAPPED; $DF0000-$DFEFFF - UNMAPPED until R0591 - is the custom-register bank's DEVICE placeholder with no chipset attached (R0591 ADR-0016 A3, CC-52,
     * RATIFIED 2026-12-14: amended where it lives; with a chipset the registers repeat here, releases/R0591_Custom_Mirror/tests/host/test_custom_mirror.c T-M1..T-M10). Both read $0000 here. */
    CHECK(am_memory_read16(&mem, 0xDD0000u, &w) == AM_OK && w == 0x0000u,
          "row $DD0000 UNMAPPED: reads $0000");
    CHECK(am_memory_read16(&mem, 0xDF0000u, &w) == AM_OK && w == 0x0000u,
          "row $DF0000 DEVICE placeholder (bench posture; R0591 ADR-0016 A3, was UNMAPPED): reads $0000");

    /* $DFF000-$DFFFFF DEVICE (custom chip registers; the Custom
     * Chipset milestone claims it - probe DMACONR's own $DFF002) */
    CHECK(am_memory_read16(&mem, 0xDFF002u, &w) == AM_OK && w == 0x0000u,
          "row $DFF000 DEVICE custom registers: reads $0000");

    /* $E00000-$E7FFFF UNMAPPED */
    CHECK(am_memory_read16(&mem, 0xE00000u, &w) == AM_OK && w == 0x0000u,
          "row $E00000 UNMAPPED: reads $0000");

    /* $E80000-$E8FFFF and $E90000-$EFFFFF DEVICE (auto-config) */
    CHECK(am_memory_read16(&mem, 0xE80000u, &w) == AM_OK && w == 0x0000u,
          "row $E80000 DEVICE autoconfig: reads $0000");
    CHECK(am_memory_read16(&mem, 0xE90000u, &w) == AM_OK && w == 0x0000u,
          "row $E90000 DEVICE autoconfig: reads $0000");

    /* $F00000-$FBFFFF UNMAPPED */
    CHECK(am_memory_read16(&mem, 0xF00000u, &w) == AM_OK && w == 0x0000u,
          "row $F00000 UNMAPPED: reads $0000");

    /* $FC0000-$FFFFFF ROM (256K System ROM - F-M1) */
    CHECK(am_memory_read16(&mem, AM_MEMORY_ROM_BASE, &w) == AM_OK
              && w == rom_word_at(0u),
          "row $FC0000 ROM: timed read returns the image's first word");
    CHECK(am_memory_read16(&mem, 0xFFFFFEu, &w) == AM_OK
              && w == rom_word_at(AM_MEMORY_ROM_SIZE - 2u),
          "row $FC0000 ROM: timed read at $FFFFFE returns the image's last word");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE, &w) == AM_OK
              && w == rom_word_at(0u),
          "row $FC0000 ROM: storage read works (ROM is readable storage)");
}

/* ------------------------------------------------------------------ */
/* Group 2 - masking and wrap (F-M5, U1): every cycle masks to the    */
/* physical 24 bits and resolves independently.                       */
/* ------------------------------------------------------------------ */
static void test_masking_and_the_24_bit_wrap(void)
{
    am_memory_t mem;
    uint16_t w = 0u;
    uint32_t l = 0u;

    printf("test_masking_and_the_24_bit_wrap\n");

    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");
    fill_rom_pattern();
    CHECK(am_memory_load_rom(&mem, g_rom_image, AM_MEMORY_ROM_SIZE) == AM_OK,
          "ROM image loads");

    /* Masking: A31-A24 do not exist on the pins (F-M5). */
    CHECK(am_memory_storage_write16(&mem, 0x000100u, 0xABCDu) == AM_OK,
          "chip $000100 seeded");
    CHECK(am_memory_read16(&mem, 0x01000100u, &w) == AM_OK && w == 0xABCDu,
          "timed read16 at $1000100 equals chip $000100 (spec Sec 7.2)");
    CHECK(am_memory_write16(&mem, 0xFF000102u, 0x4321u) == AM_OK,
          "timed write16 at $FF000102 is accepted");
    CHECK(am_memory_storage_read16(&mem, 0x000102u, &w) == AM_OK && w == 0x4321u,
          "...and lands at chip $000102");

    /* Wrap: a 32-bit access at $FFFFFE straddles ROM-end and
     * chip-start - each word cycle resolves its own window (U1). */
    CHECK(am_memory_storage_write16(&mem, 0x000000u, 0x9ABCu) == AM_OK,
          "chip $000000 seeded for the wrap probe");
    CHECK(am_memory_read32(&mem, 0xFFFFFEu, &l) == AM_OK,
          "timed read32 at $FFFFFE succeeds");
    CHECK((l >> 16) == (uint32_t)rom_word_at(AM_MEMORY_ROM_SIZE - 2u),
          "wrap read32: high word is ROM's last word");
    CHECK((l & 0xFFFFu) == 0x9ABCu,
          "wrap read32: low word wraps to chip $000000");

    /* The write side of the same straddle: the ROM word cycle is
     * silently ignored (H-M5) while the chip word cycle STORES -
     * per-cycle independence, not whole-call behaviour. */
    CHECK(am_memory_write32(&mem, 0xFFFFFEu, 0xDEADBEEFu) == AM_OK,
          "timed write32 at $FFFFFE returns AM_OK");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE + AM_MEMORY_ROM_SIZE - 2u,
                                   &w) == AM_OK
              && w == rom_word_at(AM_MEMORY_ROM_SIZE - 2u),
          "wrap write32: the ROM word is untouched (H-M5)");
    CHECK(am_memory_storage_read16(&mem, 0x000000u, &w) == AM_OK && w == 0xBEEFu,
          "wrap write32: the chip word took the low word");
}

/* ------------------------------------------------------------------ */
/* Group 3 - the ROM contract: am_memory_load_rom is the ONLY way in  */
/* (ADR-0016 C7), the timed path keeps hardware's silence (H-M5), the */
/* storage path reports (U6).                                         */
/* ------------------------------------------------------------------ */
static void test_rom_loading_and_write_posture(void)
{
    am_memory_t mem;
    unsigned char four[4] = { 0x11u, 0x22u, 0x33u, 0x44u };
    uint16_t w = 0u;

    printf("test_rom_loading_and_write_posture\n");

    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");
    fill_rom_pattern();

    /* Contract probes against NULL/uninitialized. */
    CHECK(am_memory_load_rom(NULL, g_rom_image, 4u) == AM_ERROR_INVALID_ARGUMENT,
          "load_rom rejects NULL memory");
    CHECK(am_memory_load_rom(&mem, NULL, 4u) == AM_ERROR_INVALID_ARGUMENT,
          "load_rom rejects NULL data with size > 0");

    /* Full-size image. */
    CHECK(am_memory_load_rom(&mem, g_rom_image, AM_MEMORY_ROM_SIZE) == AM_OK,
          "full 256 KiB image loads");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE, &w) == AM_OK
              && w == rom_word_at(0u),
          "first ROM word matches the image");
    CHECK(am_memory_storage_read16(&mem, 0xFFFFFEu, &w) == AM_OK
              && w == rom_word_at(AM_MEMORY_ROM_SIZE - 2u),
          "last ROM word matches the image");

    /* Oversize: REJECTED, never truncated (C7) - and the previously
     * loaded image is intact, because rejection precedes mutation. */
    CHECK(am_memory_load_rom(&mem, g_rom_image, AM_MEMORY_ROM_SIZE + 1u)
              == AM_ERROR_INVALID_ARGUMENT,
          "oversize image is rejected, not truncated");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE, &w) == AM_OK
              && w == rom_word_at(0u),
          "...and the prior image is intact after the rejection");

    /* Short image: copied, remainder zero-filled. */
    CHECK(am_memory_load_rom(&mem, four, 4u) == AM_OK, "4-byte image loads");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE, &w) == AM_OK
              && w == 0x1122u,
          "short image: first word copied");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE + 2u, &w) == AM_OK
              && w == 0x3344u,
          "short image: second word copied");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE + 4u, &w) == AM_OK
              && w == 0x0000u,
          "short image: remainder zero-filled");

    /* Size 0 clears; NULL data is then legal. */
    CHECK(am_memory_load_rom(&mem, NULL, 0u) == AM_OK, "size 0 with NULL data is legal");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE, &w) == AM_OK
              && w == 0x0000u,
          "size 0 cleared the window");

    /* Write posture, both paths. */
    CHECK(am_memory_load_rom(&mem, four, 4u) == AM_OK, "reload the 4-byte image");
    CHECK(am_memory_write16(&mem, AM_MEMORY_ROM_BASE, 0xFFFFu) == AM_OK,
          "timed ROM write returns AM_OK (hardware's silence - H-M5)");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE, &w) == AM_OK
              && w == 0x1122u,
          "...and stored nothing");
    CHECK(am_memory_storage_write16(&mem, AM_MEMORY_ROM_BASE, 0xFFFFu)
              == AM_ERROR_INVALID_ARGUMENT,
          "storage ROM write is REPORTED (U6 - a discarded seed proves nothing)");
    CHECK(am_memory_storage_read16(&mem, AM_MEMORY_ROM_BASE, &w) == AM_OK
              && w == 0x1122u,
          "...and stored nothing either");
}

/* ------------------------------------------------------------------ */
/* Group 4 - the conventions at representative windows: DEVICE and    */
/* UNMAPPED read $0000 and swallow writes with AM_OK on the timed     */
/* path (H-M1/H-M3), and nothing lands in any storage.                */
/* ------------------------------------------------------------------ */
static void test_device_and_unmapped_conventions(void)
{
    am_memory_t mem;
    uint16_t w = 0u;
    uint8_t b = 0u;

    printf("test_device_and_unmapped_conventions\n");

    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");
    CHECK(am_memory_storage_write16(&mem, 0x000000u, 0x1111u) == AM_OK,
          "chip sentinel seeded at $000000");

    CHECK(am_memory_write8(&mem, 0xBFE001u, 0xFFu) == AM_OK,
          "CIA-A PRA write is AM_OK (H-M3)");
    CHECK(am_memory_read8(&mem, 0xBFE001u, &b) == AM_OK && b == 0x00u,
          "CIA-A PRA still reads $00 - nothing stored");

    CHECK(am_memory_write16(&mem, 0xDFF096u, 0x8210u) == AM_OK,
          "custom-register DMACON write is AM_OK (H-M3; owner arrives later)");
    CHECK(am_memory_read16(&mem, 0xDFF096u, &w) == AM_OK && w == 0x0000u,
          "DMACON still reads $0000 - nothing stored");

    CHECK(am_memory_write16(&mem, 0xBF0000u, 0xAAAAu) == AM_OK,
          "the $BF0000 gap swallows a write with AM_OK (H-M1)");
    CHECK(am_memory_read16(&mem, 0xBF0000u, &w) == AM_OK && w == 0x0000u,
          "the $BF0000 gap still reads $0000");

    CHECK(am_memory_write32(&mem, 0xE80000u, 0x12345678u) == AM_OK,
          "autoconfig write32 is AM_OK");
    CHECK(am_memory_read16(&mem, 0xE80000u, &w) == AM_OK && w == 0x0000u,
          "autoconfig still reads $0000");

    CHECK(am_memory_storage_read16(&mem, 0x000000u, &w) == AM_OK && w == 0x1111u,
          "the chip sentinel is untouched - no convention write leaked anywhere");
}

/* ------------------------------------------------------------------ */
/* Group 5 - the storage sextet is a host API (U6): non-storage       */
/* targets are reported, and seeding through it costs zero machine    */
/* time even with a bus attached (re-assertion of ADR-0015 D3).       */
/* ------------------------------------------------------------------ */
static void test_storage_sextet_host_api_and_zero_cost(void)
{
    am_machine_t m = {0};
    uint64_t cck_before;
    uint32_t words_before;
    uint16_t w = 0u;
    uint32_t l = 0u;

    printf("test_storage_sextet_host_api_and_zero_cost\n");

    CHECK(am_machine_init(&m) == AM_OK, "composed machine initializes");
    fill_rom_pattern();
    CHECK(am_memory_load_rom(&m.memory, g_rom_image, AM_MEMORY_ROM_SIZE) == AM_OK,
          "ROM image loads into the composed machine");

    cck_before = m.timing.cck;
    words_before = m.bus.cpu_word_cycles;

    CHECK(am_memory_storage_write16(&m.memory, 0x000200u, 0xC0DEu) == AM_OK,
          "seeding chip through the sextet succeeds");
    CHECK(am_memory_storage_read16(&m.memory, 0x000200u, &w) == AM_OK && w == 0xC0DEu,
          "...and reads back");
    CHECK(m.timing.cck == cck_before && m.bus.cpu_word_cycles == words_before
              && m.bus.cycle_cck_debt == 0u,
          "sextet traffic with a bus attached costs 0 CCK and 0 word cycles");

    CHECK(am_memory_storage_read16(&m.memory, 0xDFF000u, &w)
              == AM_ERROR_INVALID_ARGUMENT,
          "sextet read of a DEVICE window is reported (U6)");
    CHECK(am_memory_storage_write16(&m.memory, 0xBFE000u, 0x0001u)
              == AM_ERROR_INVALID_ARGUMENT,
          "sextet write to a DEVICE window is reported");
    /* [R0565 ADR-0016 A1 (CC-46): amended where it lives - $080000 is now
     * chip RAM for the storage helpers too (A1.2 item 2), so the UNMAPPED
     * probe moves to $C80000, still unmapped. Was: a storage write at
     * $080000 reported AM_ERROR_INVALID_ARGUMENT.] */
    CHECK(am_memory_storage_write16(&m.memory, 0xC80000u, 0x0001u)
              == AM_ERROR_INVALID_ARGUMENT,
          "sextet write to an UNMAPPED window is reported");
    CHECK(am_memory_storage_read16(&m.memory, 0xBF0000u, &w)
              == AM_ERROR_INVALID_ARGUMENT,
          "sextet read of the $BF0000 gap is reported");

    /* The straddle rules fall out of per-cycle resolution: reading
     * ROM-end/chip-start is two READABLE windows (legal); writing the
     * same straddle aims a word at ROM, which the host path rejects
     * whole-call - nothing stored. */
    CHECK(am_memory_storage_read32(&m.memory, 0xFFFFFEu, &l) == AM_OK
              && (l >> 16) == (uint32_t)rom_word_at(AM_MEMORY_ROM_SIZE - 2u),
          "sextet read32 across the wrap is legal (both windows readable)");
    CHECK(am_memory_storage_write32(&m.memory, 0xFFFFFEu, 0x55556666u)
              == AM_ERROR_INVALID_ARGUMENT,
          "sextet write32 across the wrap is rejected whole-call");
    CHECK(am_memory_storage_read16(&m.memory, 0x000000u, &w) == AM_OK
              && w == 0x0000u,
          "...and chip $000000 stored nothing");
}

/* ------------------------------------------------------------------ */
/* Group 6 - harness self-test (spec Sec 7.6): the armed address      */
/* fails exactly the targeted call, whole-call for 32-bit accesses,   */
/* the real path is untouched before and beside it, and disarming     */
/* restores everything.                                               */
/* ------------------------------------------------------------------ */
static void test_memfault_harness_self_test(void)
{
    am_memory_t mem;
    uint16_t w = 0u;
    uint32_t l = 0u;

    printf("test_memfault_harness_self_test\n");

    memfault_reset();
    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");
    CHECK(am_memory_storage_write16(&mem, 0x000100u, 0xAAAAu) == AM_OK
              && am_memory_storage_write16(&mem, 0x000102u, 0xBBBBu) == AM_OK
              && am_memory_storage_write16(&mem, 0x000200u, 0x1111u) == AM_OK
              && am_memory_storage_write16(&mem, 0x000202u, 0x2222u) == AM_OK,
          "probe words seeded through the (unwrapped) sextet");

    /* Address mode: persistent, exact-cycle, masked comparison. */
    memfault_fail_address(0x000100u);
    CHECK(am_memory_read16(&mem, 0x000100u, &w) == AM_ERROR_INVALID_ARGUMENT,
          "armed address fails the targeted timed read");
    CHECK(am_memory_read16(&mem, 0x000102u, &w) == AM_OK && w == 0xBBBBu,
          "the neighbouring word is untouched by the armed fault");
    CHECK(am_memory_read16(&mem, 0x01000100u, &w) == AM_ERROR_INVALID_ARGUMENT,
          "the comparison is on the MASKED address (F-M5)");
    CHECK(am_memory_read16(&mem, 0x000100u, &w) == AM_ERROR_INVALID_ARGUMENT,
          "the address fault is persistent until disarmed (like the range check it replaces)");

    /* Whole-call semantics for 32-bit accesses: the retired range
     * check failed whole-call, and the migrated atomicity tests
     * depend on that shape. */
    w = 0xFFFFu;
    l = 0xFFFFFFFFu;
    memfault_fail_address(0x000202u);
    CHECK(am_memory_read32(&mem, 0x000200u, &l) == AM_ERROR_INVALID_ARGUMENT
              && l == 0xFFFFFFFFu,
          "read32 whose SECOND word is armed fails whole-call, out untouched");
    CHECK(am_memory_write32(&mem, 0x000200u, 0xDEADBEEFu)
              == AM_ERROR_INVALID_ARGUMENT,
          "write32 whose SECOND word is armed fails whole-call");
    CHECK(am_memory_storage_read16(&mem, 0x000200u, &w) == AM_OK && w == 0x1111u,
          "...and the FIRST word stored nothing (atomicity preserved)");

    /* Disarm restores the real path. */
    memfault_reset();
    CHECK(am_memory_read16(&mem, 0x000100u, &w) == AM_OK && w == 0xAAAAu,
          "disarming restores the real path");

    /* Nth-call mode: 1-based, counted from arming, fires once. */
    memfault_fail_nth_access(2u);
    CHECK(am_memory_read16(&mem, 0x000100u, &w) == AM_OK,
          "nth mode: call 1 passes");
    CHECK(am_memory_read16(&mem, 0x000100u, &w) == AM_ERROR_INVALID_ARGUMENT,
          "nth mode: call 2 fails");
    CHECK(am_memory_read16(&mem, 0x000100u, &w) == AM_OK && w == 0xAAAAu,
          "nth mode: call 3 passes - the counter fault fires once");
    memfault_reset();
}

/* ------------------------------------------------------------------ */
/* Group 7 - the size note (spec Sec 7.7, ADR-0016 B2/C10).           */
/* ------------------------------------------------------------------ */
static void test_am_memory_t_size_is_what_the_docs_claim(void)
{
    printf("test_am_memory_t_size_is_what_the_docs_claim\n");

    CHECK(sizeof(((am_memory_t *)0)->chip) == AM_MEMORY_CHIP_SIZE,
          "chip window is exactly 512 KiB (node00D3 rows 1-2)");
    CHECK(sizeof(((am_memory_t *)0)->rom) == AM_MEMORY_ROM_SIZE,
          "ROM window is exactly 256 KiB (node00D3's 256K System ROM)");
    CHECK(sizeof(((am_memory_t *)0)->slow) == AM_MEMORY_SLOW_SIZE,
          "slow window is exactly 512 KiB (R0358, the ratified A501 trapdoor)");
    CHECK(sizeof(am_memory_t) >= AM_MEMORY_CHIP_SIZE + AM_MEMORY_ROM_SIZE
              + AM_MEMORY_SLOW_SIZE,
          "am_memory_t carries all three storage windows (R0358)");
    CHECK(sizeof(am_memory_t) <= AM_MEMORY_CHIP_SIZE + AM_MEMORY_ROM_SIZE
              + AM_MEMORY_SLOW_SIZE + 64u,
          "~1.25 MiB total: header fields and padding stay under 64 bytes "
          "(host stacks hold it; the 16 KiB target stack does NOT - "
          "target instances are static/.bss only, ADR-0016 C10)");
}

/* ------------------------------------------------------------------ */
/* Group 8 - the per-window timing class (ADR-0016 Decision 3, and    */
/* ADR-0024 Decision 1 for the third class).                          */
/* R0355 shipped this group as the disclosed ARBITRATED-everywhere    */
/* interim, naming its two odd-slot parity assertions as scheduled    */
/* expiries for R0356 - which arrived and updated them: ROM and CIA   */
/* cycles became UNCONDITIONED (no slot-eligibility wait, 2 CCK from  */
/* any slot, still counted in cpu_word_cycles per U5), while chip and */
/* the custom-register window (inference H-M7) still pay the H-3      */
/* parity wait. R0408 is the CIA half's OWN scheduled expiry, and it  */
/* arrived: the two CIA windows are ESYNC, costing 5..9 CCK by the E  */
/* phase they start at, so this group's CIA probe now states its      */
/* phase instead of only its slot parity. ROM stays UNCONDITIONED and */
/* chip stays ARBITRATED, both unchanged. The R0355 comments are kept */
/* beneath their updates, the way R0326's quarantine trail is kept.   */
/* ------------------------------------------------------------------ */
static void test_interim_timing_every_window_arbitrated(void)
{
    am_machine_t m = {0};
    uint64_t before;
    uint32_t words_before;
    uint16_t w = 0u;

    printf("test_interim_timing_every_window_arbitrated\n");

    CHECK(am_machine_init(&m) == AM_OK, "composed machine initializes");
    fill_rom_pattern();
    CHECK(am_memory_load_rom(&m.memory, g_rom_image, AM_MEMORY_ROM_SIZE) == AM_OK,
          "ROM image loads");
    CHECK(m.timing.hpos % 2u == 0u,
          "precondition: the machine starts on an even slot");

    /* Chip from an even slot: grant immediately, 2 CCK. */
    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, 0x000000u, &w) == AM_OK,
          "chip read16 is granted");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "chip word cycle from an even slot costs 2 CCK");

    /* ROM from an even slot: 2 CCK - and the grant COUNTS (U5). */
    before = m.timing.cck;
    words_before = m.bus.cpu_word_cycles;
    CHECK(am_memory_read16(&m.memory, AM_MEMORY_ROM_BASE, &w) == AM_OK
              && w == rom_word_at(0u),
          "ROM read16 is granted and returns the image");
    CHECK(m.bus.cpu_word_cycles == words_before + 1u,
          "an UNCONDITIONED grant increments cpu_word_cycles exactly as an "
          "ARBITRATED one (U5) - the boundary charge counts GRANTED word "
          "cycles, and a class that did not count would double-charge every "
          "ROM-resident instruction");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "ROM word cycle from an even slot costs 2 CCK");

    /* Force an ODD slot. R0355 asserted 3 CCK here and named R0356 as
     * this line's scheduled expiry; R0356 delivered the class, and an
     * UNCONDITIONED cycle no longer waits for the even slot. */
    CHECK(am_timing_tick(&m.timing) == AM_OK && m.timing.hpos % 2u == 1u,
          "one manual tick lands the beam on an odd slot");
    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, AM_MEMORY_ROM_BASE, &w) == AM_OK,
          "ROM read16 from an odd slot is granted");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "ROM from an odd slot costs 2 CCK - UNCONDITIONED skips the "
          "eligibility wait (R0356, ADR-0016 D3; was 3 under R0355's "
          "disclosed interim)");

    /* The beam is now back on an odd slot (2 CCK from odd lands odd). */
    CHECK(m.timing.hpos % 2u == 1u,
          "an UNCONDITIONED cycle can END on an odd slot - nothing re-phases it");

    /*
     * R0408 (ADR-0024): the CIA windows are ESYNC now, so this probe's
     * cost is a function of the E PHASE it starts at, not a constant -
     * 5, 9, 8, 7 or 6 CCK from phases 0, 1, 2, 3, 4. A probe whose
     * phase is INHERITED from whatever the lines above happened to
     * cost is a figure that would change for reasons its own assertion
     * does not name, so the phase is DRIVEN here and stated: this
     * suite arrives at phase 2, and phase 2 costs 8.
     *
     * The drive is written as arithmetic rather than a bare assertion
     * because it must hold TWO invariants at once, and the second is
     * what the two neighbours below rest on: the target E phase, and
     * the ODD hpos they assert. Advancing by 5 would preserve the phase
     * but flip slot parity, so an odd correction takes one more whole E
     * period. Today `drive` computes to zero - the lines above land on
     * phase 2 by construction - and that is the point: it makes the 8
     * below a consequence of a stated phase rather than an accident of
     * arithmetic performed elsewhere in the function.
     */
    {
        uint32_t phase = (uint32_t)(m.timing.cck % AM_TIMING_E_PERIOD_CCK);
        uint32_t drive = (2u + AM_TIMING_E_PERIOD_CCK - phase)
                         % AM_TIMING_E_PERIOD_CCK;

        if ((drive & 1u) != 0u) {
            drive += AM_TIMING_E_PERIOD_CCK;
        }
        CHECK(am_bus_elapse(&m.bus, drive, &m.memory) == AM_OK,
              "the machine is driven to E phase 2 deliberately, preserving the odd "
              "slot the two probes after this one depend on");
    }
    CHECK(m.timing.cck % AM_TIMING_E_PERIOD_CCK == 2u && m.timing.hpos % 2u == 1u,
          "precondition, STATED: E phase 2, odd slot");

    before = m.timing.cck;
    CHECK(am_memory_read8(&m.memory, 0xBFE001u, (uint8_t *)&w) == AM_OK,
          "CIA-A read8 from an odd slot is granted");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 8u,
          "*** the CIA window from E PHASE 2 costs 8 CCK - ESYNC, the cycle "
          "completing at the next E anchor (R0408, ADR-0024 D1/D2). H-M4 is "
          "DISCHARGED: this row read 2 under R0356's UNCONDITIONED interim and 3 "
          "under R0355's, and both were the disclosed fidelity debt this figure "
          "repays");

    /* ARBITRATED still waits - pinned beside the class that does not.
     * Chip from this odd slot: 1 CCK eligibility wait + 2 CCK cycle.
     * R0408: the ESYNC probe above ended on an E anchor, and 8 is even,
     * so the slot parity this probe needs survived it - PINNED rather
     * than assumed, because it is exactly the kind of order dependency
     * a class change breaks silently. */
    CHECK(m.timing.hpos % 2u == 1u, "still on an odd slot for the chip probe");
    CHECK(m.timing.cck % AM_TIMING_E_PERIOD_CCK == 0u,
          "and on an E anchor, because the ESYNC cycle before it ended on one");
    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, 0x000000u, &w) == AM_OK,
          "chip read16 from an odd slot is granted");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "chip from an odd slot costs 2 CCK - R0506: ARBITRATED takes the first open "
          "slot of either parity; H-3's even-slot wait is retired");

    /* The custom-register window is ARBITRATED by inference H-M7 (not
     * by F-M4 - ADR-0016 C8): pinned test-visibly so the inference has
     * an observable to expire against if the Custom Chipset milestone
     * ever proves otherwise. After chip's 3 CCK the beam is even; one
     * tick makes it odd again.
     *
     * DOCUMENTARY CASUALTY, REWORDED AT R0409 (the R0400 precedent).
     * The probe address $DFF002 was a PLACEHOLDER when this group was
     * written and is DMACONR now (ADR-0025 D1), so "reads $0000" needed
     * to say why. It still reads $0000 - dmacon resets to 0 (CC-13) -
     * and both figures below are unchanged, which was verified by
     * running this suite against the R0409 implementation with its
     * pre-R0409 wording still in place before a word was touched. The
     * timing claim is untouched in substance and is now stronger: H-M7
     * is no longer an inference about a placeholder but the live class
     * of eight responding registers, three of which compose their value
     * from the beam at the granted CCK. */
    while (m.timing.hpos % 2u == 0u) { (void)am_timing_tick(&m.timing); }   /* R0506: the chip probe now costs 2, so one tick is not always enough */
    CHECK(m.timing.hpos % 2u == 1u,
          "back onto an odd slot for the custom-register probe");
    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, 0xDFF002u, &w) == AM_OK && w == 0x0000u,
          "custom-register read16 from an odd slot is granted (DMACONR, reading its "
          "own reset value $0000 since R0409)");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "the custom-register window from an odd slot costs 2 CCK - "
          "ARBITRATED by inference H-M7 (R0356, ADR-0016 C8), granted where it stands (R0506)");
}

/* ------------------------------------------------------------------ */
/* Group 9 (R0356) - the U5 observable at the machine level: one      */
/* am_machine_step of a NOP FETCHED FROM ROM costs exactly 2 CCK.     */
/* The step zeroes cpu_word_cycles, the fetch grants one word cycle   */
/* (2 CCK debt), and the boundary charges published 4/2 minus         */
/* 2*granted = 0. A class that failed to count would leave granted    */
/* at 0 and charge the full remainder AGAIN: 4 CCK per step, every    */
/* ROM-resident instruction double-charged - exactly the defect U5    */
/* exists to make impossible.                                         */
/* ------------------------------------------------------------------ */
static void test_a_nop_step_fetched_from_rom_costs_two_cck(void)
{
    am_machine_t m = {0};
    unsigned char nop_image[2];
    uint64_t before;

    printf("test_a_nop_step_fetched_from_rom_costs_two_cck\n");

    CHECK(am_machine_init(&m) == AM_OK, "composed machine initializes");
    nop_image[0] = 0x4Eu; /* NOP, big-endian */
    nop_image[1] = 0x71u;
    CHECK(am_memory_load_rom(&m.memory, nop_image, 2u) == AM_OK,
          "a two-byte NOP image loads at the base of the ROM window");
    m.cpu.pc = AM_MEMORY_ROM_BASE;
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.hpos % 2u == 0u,
          "precondition: settled, on an even slot");

    before = m.timing.cck;
    CHECK(am_machine_step(&m) == AM_OK, "one step of the NOP-from-ROM machine");
    CHECK(m.timing.cck - before == 2u,
          "the step costs exactly 2 CCK: fetch grant 2 + boundary charge "
          "4/2 - 2*1 = 0. If UNCONDITIONED did not count word cycles the "
          "boundary would charge 2 more - 4 CCK per step, every ROM-resident "
          "instruction double-charged (U5/C4, ADR-0016 D3)");
    CHECK(m.cpu.pc == AM_MEMORY_ROM_BASE + 2u, "NOP advanced pc within the ROM window");
}

/* ------------------------------------------------------------------ */
/* Group 10 (R0357) - the reset ROM overlay (ADR-0016 Decisions 4/5;  */
/* AHRM node0171 via F-M2). Spec Sec 5 items 1-7.                     */
/* ------------------------------------------------------------------ */
static void test_reset_overlay_decode_and_scope(void)
{
    am_memory_t mem;
    uint16_t w = 0u;

    printf("test_reset_overlay_decode_and_scope\n");

    /* 1. Defaults and validation. */
    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");
    CHECK(mem.overlay == 0,
          "init leaves the overlay OFF - the overlay belongs to RESET, not construction");
    CHECK(am_memory_set_overlay(NULL, 1) == AM_ERROR_INVALID_ARGUMENT,
          "set_overlay rejects NULL");
    {
        static am_memory_t uninit; /* zero-initialized, never am_memory_init'd */
        CHECK(am_memory_set_overlay(&uninit, 1) == AM_ERROR_NOT_INITIALIZED,
              "set_overlay rejects an uninitialized memory");
    }

    /* 2. The redirect, and U10's scope, asserted BOTH ways. */
    fill_rom_pattern();
    CHECK(am_memory_load_rom(&mem, g_rom_image, AM_MEMORY_ROM_SIZE) == AM_OK,
          "ROM image loads");
    CHECK(am_memory_storage_write16(&mem, 0x000000u, 0xC1AAu) == AM_OK,
          "chip $000000 seeded through the sextet");
    CHECK(am_memory_set_overlay(&mem, 1) == AM_OK, "overlay asserted");
    CHECK(am_memory_read16(&mem, 0x000000u, &w) == AM_OK && w == rom_word_at(0u),
          "timed read16($0) returns the ROM image while the overlay is on "
          "(node0171: the ROM responds at $000000)");
    CHECK(am_memory_write16(&mem, 0x000000u, 0xFFFFu) == AM_OK,
          "timed write16($0) is silently ignored under the overlay (F-M2: "
          "\"must assume that memory is not available\")");
    CHECK(am_memory_storage_read16(&mem, 0x000000u, &w) == AM_OK && w == 0xC1AAu,
          "THE SEXTET STILL READS THE CHIP UNDERNEATH - the overlay is timed-path "
          "decode only (U10), so seeding and observation stay honest");
    CHECK(am_memory_storage_write16(&mem, 0x000002u, 0xBEEFu) == AM_OK,
          "...and the sextet still writes chip under the overlay (U10)");
    /* The memfault harness sits ABOVE the decode (it compares CALL
     * addresses), so the overlay changes nothing about injection. */
    memfault_fail_address(0x000000u);
    CHECK(am_memory_read16(&mem, 0x000000u, &w) == AM_ERROR_INVALID_ARGUMENT,
          "an armed fault still fires on an overlay-redirected address - the "
          "harness is upstream of the decode (R0357)");
    memfault_reset();

    CHECK(am_memory_set_overlay(&mem, 0) == AM_OK, "overlay dismissed");
    CHECK(am_memory_read16(&mem, 0x000000u, &w) == AM_OK && w == 0xC1AAu,
          "dismissal restores the chip decode - the software's own step on real "
          "hardware (CIAA PRA - the CIA milestone's future write path)");

    /* 3. Boundaries: one image, no repetition (H-M6). */
    CHECK(am_memory_set_overlay(&mem, 1) == AM_OK, "overlay re-asserted for the boundary probes");
    CHECK(am_memory_read16(&mem, 0x03FFFEu, &w) == AM_OK
              && w == rom_word_at(AM_MEMORY_ROM_SIZE - 2u),
          "$03FFFE reads the image's LAST word - window and image are both 256 KiB");
    CHECK(am_memory_storage_write16(&mem, 0x040000u, 0x5150u) == AM_OK
              && am_memory_read16(&mem, 0x040000u, &w) == AM_OK && w == 0x5150u,
          "$040000 is chip even with the overlay ON - one image, no repetition (H-M6)");

    /* 4. am_memory_reset asserts it; contents preserved. */
    CHECK(am_memory_set_overlay(&mem, 0) == AM_OK
              && am_memory_reset(&mem) == AM_OK && mem.overlay == 1,
          "am_memory_reset ASSERTS the overlay - power-on is a reset (ADR-0016 D4)");
    CHECK(am_memory_storage_read16(&mem, 0x000000u, &w) == AM_OK && w == 0xC1AAu,
          "reset still preserves the chip contents underneath");
}

/*
 * R0406 REWORKED THIS TEST, and the rework is the ONE existing-test
 * casualty ADR-0022 named in advance (its Consequences; spec S-5).
 *
 * R0357 asserted here that the RESET instruction re-asserts the ROM
 * overlay, because ADR-0016 Decision 5 had `handle_reset` call
 * am_memory_set_overlay directly - disclosed at the time as a shortcut
 * across a component that did not exist yet. ADR-0022 Decision 6
 * DISCHARGES that decision: the direct call is gone, RESET latches
 * `am_cpu_t::reset_line`, and the MACHINE consumes the pulse by
 * resetting both CIAs and re-deriving the overlay from CIA-A.
 *
 * So the machine-level behaviour moves to test_machine_cia.c, and what
 * remains true HERE is the disclosed BENCH DIVERGENCE: on a bench
 * memory - no machine, no chipset, no peripherals - RESET's peripheral
 * half simply does not exist, and the overlay is untouched. That is the
 * same disclosed-bypass note that already covers the harnesses' direct
 * am_memory_set_overlay calls, asserted rather than assumed.
 *
 * The four placeholder assertions elsewhere in this file (the CIA rows
 * at lines ~116 and ~121, the device-convention probes, and the
 * composed-machine CIA timing probe) are NOT affected and do not
 * change: three run on bench memories where ADR-0022 D3's stated
 * posture keeps the DEVICE placeholder, and the fourth asserts a
 * timing class this Release deliberately leaves alone.
 */
static void test_reset_instruction_no_longer_touches_a_bench_overlay(void)
{
    am_cpu_t cpu = {0};
    am_memory_t mem;
    uint16_t w = 0u;

    printf("test_reset_instruction_no_longer_touches_a_bench_overlay\n");

    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");
    CHECK(mem.chipset == NULL,
          "...with no chipset attached - the bench posture (ADR-0022 D3)");
    fill_rom_pattern();
    CHECK(am_memory_load_rom(&mem, g_rom_image, AM_MEMORY_ROM_SIZE) == AM_OK,
          "ROM image loads");
    am_cpu_init(&cpu);
    CHECK(am_memory_storage_write16(&mem, 0x000100u, 0x4E70u) == AM_OK,
          "RESET opcode seeded at $000100");
    CHECK(am_memory_storage_write16(&mem, 0x000102u, 0x4E71u) == AM_OK,
          "and a NOP after it");
    cpu.pc = 0x000100u;
    cpu.sr = 0x2000u; /* supervisor - RESET is privileged */
    CHECK(am_cpu_execute_instruction(&cpu, &mem) == AM_OK,
          "RESET executes in supervisor mode");
    CHECK(mem.overlay == 0,
          "*** the RESET instruction NO LONGER touches the overlay (ADR-0022 D6 "
          "re-routes it through CIA-A; ADR-0016 D5 discharged) - and on a bench "
          "memory there is no chipset to re-derive it from, the disclosed divergence");
    CHECK(cpu.reset_line == 1,
          "*** what it latches instead is the CPU-visible RESET pulse, which a "
          "composed machine consumes and a bench memory has nothing to consume with");
    CHECK(am_memory_read16(&mem, 0x000000u, &w) == AM_OK && w == 0x0000u,
          "...so a bench read at $0 still sees the chip RAM underneath, not ROM");
    CHECK(cpu.pc == 0x000102u, "pc advanced past the RESET opcode");

    CHECK(am_cpu_execute_instruction(&cpu, &mem) == AM_OK, "the NOP executes");
    CHECK(cpu.reset_line == 0,
          "and the pulse was cleared at the top of that execution - a pulse, not a "
          "level (ADR-0022 D6's writer discipline)");

    /* U9's ordering, unchanged in shape and re-aimed at the flag the
     * overlay call was replaced by: a user-mode RESET raises Privilege
     * Violation, and the pulse is latched AFTER that check, so a
     * privilege failure leaves the cpu untouched. */
    CHECK(am_memory_storage_write32(&mem, 32u, 0x00000200u) == AM_OK,
          "vector 8 (Privilege Violation) seeded");
    CHECK(am_memory_storage_write32(&mem, 0u, 0x00000400u) == AM_OK,
          "a stack for the exception frame");
    cpu.pc = 0x000100u;
    cpu.sr = 0x0000u; /* user mode */
    cpu.usp = 0x00000380u;
    cpu.ssp = 0x00000380u;
    CHECK(am_cpu_execute_instruction(&cpu, &mem) == AM_OK,
          "a user-mode RESET raises Privilege Violation (the exception entry succeeds)");
    CHECK(cpu.reset_line == 0,
          "...and the pulse is NOT latched - the privilege check precedes it (U9's "
          "ordering, from the other side)");
    CHECK(mem.overlay == 0, "the overlay is untouched either way");
}

static void test_machine_reset_performs_the_historical_sequence(void)
{
    am_machine_t m = {0};
    unsigned char image[8];
    uint64_t before;
    uint16_t w = 0u;

    printf("test_machine_reset_performs_the_historical_sequence\n");

    /* 6. Vectors from the image, overlay on, dismissal restores chip. */
    CHECK(am_machine_init(&m) == AM_OK, "composed machine initializes");
    image[0] = 0x00u; image[1] = 0x00u; image[2] = 0x03u; image[3] = 0x00u; /* SSP $000300 */
    image[4] = 0x00u; image[5] = 0x00u; image[6] = 0x01u; image[7] = 0x00u; /* PC  $000100 */
    CHECK(am_memory_load_rom(&m.memory, image, 8u) == AM_OK,
          "a synthetic vector image loads (even SSP/PC - P1-R3)");
    CHECK(am_memory_storage_write16(&m.memory, 0x000000u, 0xAAAAu) == AM_OK,
          "chip $0 seeded UNDER the future overlay");
    CHECK(am_machine_reset(&m) == AM_OK, "am_machine_reset returns AM_OK");
    CHECK(m.memory.overlay == 1, "the composed reset asserted the overlay (D4)");
    CHECK(m.cpu.ssp == 0x00000300u && m.cpu.pc == 0x00000100u,
          "*** ssp and pc came FROM THE ROM IMAGE through the timed path - the "
          "historical reset sequence, with no extra step in am_machine_reset");
    CHECK(am_memory_set_overlay(&m.memory, 0) == AM_OK, "software dismissal");
    CHECK(am_memory_read16(&m.memory, 0x000000u, &w) == AM_OK && w == 0xAAAAu,
          "the chip RAM is visible again after dismissal");

    /* 7. Class consistency at an odd slot: overlay-redirected cycles
     * carry ROM's UNCONDITIONED class (D3 consistency). */
    CHECK(am_memory_set_overlay(&m.memory, 1) == AM_OK, "overlay back on for the class probe");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK, "debt settled before the parity probes");
    if (m.timing.hpos % 2u == 0u) {
        CHECK(am_timing_tick(&m.timing) == AM_OK, "tick onto an odd slot");
    }
    CHECK(m.timing.hpos % 2u == 1u, "precondition: an odd slot");
    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, 0x000000u, &w) == AM_OK && w == 0x0000u,
          "an overlay-redirected read at $0 is granted and returns the synthetic "
          "image's own first word (the SSP's high half)");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "overlay-redirected cycle from an odd slot costs 2 CCK - it is physically "
          "a ROM access and carries ROM's UNCONDITIONED class (R0357, D3 consistency)");
    CHECK(am_memory_set_overlay(&m.memory, 0) == AM_OK, "overlay off");
    CHECK(m.timing.hpos % 2u == 1u, "still on an odd slot (2 CCK from odd lands odd)");
    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, 0x000000u, &w) == AM_OK && w == 0xAAAAu,
          "the same address with the overlay OFF reads chip");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "...and costs 2 CCK from the odd slot too (R0506) - chip is ARBITRATED: the "
          "class followed the DECODE, not the address, and both classes now cost the same on an open bus");
}

/* ------------------------------------------------------------------ */
/* Group 11 (R0358) - the slow RAM configuration: 512 KB of A501      */
/* trapdoor storage at $C00000-$C7FFFF, ARBITRATED, activated by      */
/* Francesco's written ratification of 2026-08-24 through ADR-0016    */
/* D1/D7's "when configured" provision. The CHIP pattern, verbatim.   */
/* ------------------------------------------------------------------ */
static void test_slow_ram_window_and_conventions(void)
{
    am_memory_t mem;
    uint16_t w = 0u;
    uint8_t b = 0u;

    printf("test_slow_ram_window_and_conventions\n");

    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");

    /* Roundtrips at both ends, both paths. */
    CHECK(am_memory_storage_write16(&mem, AM_MEMORY_SLOW_BASE, 0xA501u) == AM_OK
              && am_memory_read16(&mem, AM_MEMORY_SLOW_BASE, &w) == AM_OK
              && w == 0xA501u,
          "slow $C00000: sextet seed, timed read");
    CHECK(am_memory_write16(&mem, 0xC7FFFEu, 0x1A3Cu) == AM_OK
              && am_memory_storage_read16(&mem, 0xC7FFFEu, &w) == AM_OK
              && w == 0x1A3Cu,
          "slow $C7FFFE (last word): timed write, sextet read");

    /* The unpopulated remainder keeps R0355's conventions. */
    CHECK(am_memory_read16(&mem, 0xC80000u, &w) == AM_OK && w == 0x0000u,
          "$C80000 reads $0000 - the rest of the slow window is NOT populated "
          "in the ratified configuration (R0358)");
    CHECK(am_memory_read16(&mem, 0xD7FFFEu, &w) == AM_OK && w == 0x0000u,
          "$D7FFFE reads $0000 - UNMAPPED to the window's documented end");
    CHECK(am_memory_storage_write16(&mem, 0xC80000u, 0xFFFFu)
              == AM_ERROR_INVALID_ARGUMENT,
          "sextet write to the unpopulated remainder is reported (U6)");

    /* Masking (F-M5) reaches slow like every window. */
    CHECK(am_memory_read16(&mem, 0x01C00000u, &w) == AM_OK && w == 0xA501u,
          "timed read16 at $1C00000 equals slow $C00000 - 24-bit masking");

    /* The seam at slow's last byte: per-byte resolution composes
     * slow[last] with $C80000's $00 (the R0355 seam rule). */
    CHECK(am_memory_read16(&mem, 0xC7FFFFu, &w) == AM_OK && w == 0x3C00u,
          "word read at $C7FFFF composes slow's last byte with the "
          "unmapped remainder's $00");

    /* The overlay redirects $000000-$03FFFF only - slow is untouched. */
    CHECK(am_memory_set_overlay(&mem, 1) == AM_OK
              && am_memory_read16(&mem, AM_MEMORY_SLOW_BASE, &w) == AM_OK
              && w == 0xA501u
              && am_memory_set_overlay(&mem, 0) == AM_OK,
          "slow RAM is visible with the overlay ON - the redirect covers "
          "$000000-$03FFFF only (R0357)");
    (void)b;
}

static void test_slow_ram_is_arbitrated_and_seeding_is_free(void)
{
    am_machine_t m = {0};
    uint64_t before;
    uint32_t words_before;
    uint16_t w = 0u;

    printf("test_slow_ram_is_arbitrated_and_seeding_is_free\n");

    CHECK(am_machine_init(&m) == AM_OK, "composed machine initializes");
    before = m.timing.cck;
    words_before = m.bus.cpu_word_cycles;
    CHECK(am_memory_storage_write16(&m.memory, AM_MEMORY_SLOW_BASE, 0xC0DEu) == AM_OK
              && m.timing.cck == before && m.bus.cpu_word_cycles == words_before,
          "seeding slow through the sextet costs 0 CCK and 0 word cycles");

    /* ARBITRATED at an odd slot: 1 CCK eligibility wait + 2 CCK cycle -
     * the same H-3 contention chip pays, because the trapdoor sits
     * behind Agnus even though the custom chips cannot use it
     * (ADR-0016 D1's class column, activated by R0358). */
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK, "settled before the parity probe");
    if (m.timing.hpos % 2u == 0u) {
        CHECK(am_timing_tick(&m.timing) == AM_OK, "tick onto an odd slot");
    }
    CHECK(m.timing.hpos % 2u == 1u, "precondition: an odd slot");
    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, AM_MEMORY_SLOW_BASE, &w) == AM_OK
              && w == 0xC0DEu,
          "slow read16 from an odd slot is granted and returns the seed");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 3u,
          "slow RAM from an odd slot costs 3 CCK - ARBITRATED, exactly like "
          "chip (R0358; ADR-0016 D1/D7)");
}

int main(void)
{
    printf("=== Aminds R0355 Memory System - The Historical Map verification ===\n\n");

    memfault_reset();

    test_window_decode_one_probe_per_normative_row();
    test_masking_and_the_24_bit_wrap();
    test_rom_loading_and_write_posture();
    test_device_and_unmapped_conventions();
    test_storage_sextet_host_api_and_zero_cost();
    test_memfault_harness_self_test();
    test_am_memory_t_size_is_what_the_docs_claim();
    test_interim_timing_every_window_arbitrated();
    test_a_nop_step_fetched_from_rom_costs_two_cck();
    test_reset_overlay_decode_and_scope();
    test_reset_instruction_no_longer_touches_a_bench_overlay();
    test_machine_reset_performs_the_historical_sequence();
    test_slow_ram_window_and_conventions();
    test_slow_ram_is_arbitrated_and_seeding_is_free();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL CHECKS PASSED\n");
        return 0;
    }
    printf("%d CHECK(S) FAILED\n", g_failures);
    return 1;
}
