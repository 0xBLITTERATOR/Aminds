/*
 * test_games_c_chip_repeat.c - R0565 C (Toki): with 512 KB of chip RAM a CPU access in $080000-$1FFFFF is a chip RAM
 * access at (address AND $7FFFF), class ARBITRATED; the reset overlay stays at $000000-$03FFFF (ADR-0016 Amendment A1,
 * CC-46, RATIFIED 2026-11-22; releases/R0565_Games_Corrections/specs/spec.md section C).
 *
 * A bench memory (no bus) for T-C1, T-C3, T-C4, T-C5, with a SYNTHETIC ROM image (a counting pattern; never the real ROM);
 * two composed machines for T-C2, the timed access under bitplane DMA.
 *
 * Fail-first: T-C1..T-C4 FAIL on the base (the range is UNMAPPED there); T-C5 is a regression guard.
 */
#include "r0565_common.h"

static unsigned char g_rom[AM_MEMORY_ROM_SIZE];

static void synth_rom(void)
{
    size_t i;

    for (i = 0u; i < sizeof(g_rom); i++) {
        g_rom[i] = (unsigned char)((i * 7u + 0x35u) & 0xFFu);
    }
}

static uint16_t rd16(am_memory_t *m, uint32_t a)
{
    uint16_t v = 0xEEEEu;

    if (am_memory_read16(m, a, &v) != AM_OK) {
        return 0xEEEEu;
    }
    return v;
}

static void t_c1(void)
{
    am_memory_t mem;
    uint32_t l = 0u;

    printf("T-C1: the repeat, through the timed accessors\n");
    (void)am_memory_init(&mem);
    (void)am_memory_set_overlay(&mem, 0);
    CHECK(am_memory_write16(&mem, 0x080000u, 0x1234u) == AM_OK && rd16(&mem, 0x000000u) == 0x1234u,
          "*** T-C1: write16 $1234 at $080000 reads back at $000000 (read $%04X)", rd16(&mem, 0x000000u));
    (void)am_memory_write16(&mem, 0x0F0000u, 0xABCDu);
    CHECK(rd16(&mem, 0x070000u) == 0xABCDu, "*** T-C1: $ABCD at $0F0000 reads at $070000 ($%04X)", rd16(&mem, 0x070000u));
    (void)am_memory_write16(&mem, 0x100000u, 0x5A5Au);
    CHECK(rd16(&mem, 0x000000u) == 0x5A5Au, "*** T-C1: $5A5A at $100000 reads at $000000 ($%04X)", rd16(&mem, 0x000000u));
    (void)am_memory_write16(&mem, 0x1FFFFEu, 0xC3C3u);
    CHECK(rd16(&mem, 0x07FFFEu) == 0xC3C3u, "*** T-C1: $C3C3 at $1FFFFE reads at $07FFFE ($%04X)", rd16(&mem, 0x07FFFEu));
    (void)am_memory_write32(&mem, 0x17FFFEu, 0x11223344u);
    CHECK(rd16(&mem, 0x07FFFEu) == 0x1122u && rd16(&mem, 0x000000u) == 0x3344u,
          "*** T-C1: a long at $17FFFE splits across $07FFFE / $000000, each 16-bit cycle resolving alone (U1)");
    CHECK(am_memory_read32(&mem, 0x0FFFFEu, &l) == AM_OK && l == 0x11223344u,
          "*** T-C1: and the same long reads back at $0FFFFE ($%08X)", (unsigned)l);
}

/* T-C2: the same timed read, at the same CCK phase under the same bitplane claim, at $0F0000 and at $070000. */
static void configure_hires4(am_machine_t *m)
{
    park_copper(m);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_DIWSTRT, 0x0081u);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_DDFSTRT, 0x003Cu);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D4u);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)(0x8000u | (4u << 12)));
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | 0x0200u | 0x0100u));
}

static int to_hpos(am_machine_t *m, uint16_t v, uint16_t h)
{
    uint32_t guard = 2u * 71051u;

    while (!(m->timing.vpos == v && m->timing.hpos == h)) {
        if (guard-- == 0u || !elapse(m, 1u)) {
            return 0;
        }
    }
    return 1;
}

static uint64_t timed_read_cost(uint32_t address, uint16_t *steal)
{
    am_machine_t *m = new_machine();
    am_bus_trace_record_t rec[8];
    am_bus_trace_t tr;
    uint64_t before;
    uint64_t spent;
    uint16_t v;

    configure_hires4(m);
    if (!to_hpos(m, 0x40u, 0x60u)) {
        free(m);
        return 0u;
    }
    memset(&tr, 0, sizeof(tr));
    (void)am_bus_trace_attach(&m->bus, &tr, rec, 8u);
    before = m->timing.cck;
    (void)am_memory_read16(&m->memory, address, &v);
    (void)am_bus_settle(&m->bus, &m->memory);
    spent = m->timing.cck - before;
    (void)am_bus_trace_detach(&m->bus);
    *steal = (tr.count > 0u) ? rec[0].steal_wait : 0xFFFFu;
    free(m);
    return spent;
}

static void t_c2(void)
{
    uint16_t steal_hi = 0u;
    uint16_t steal_lo = 0u;
    uint64_t hi;
    uint64_t lo;

    printf("T-C2: a timed read at $0F0000 is ARBITRATED: the same wait as at $070000 under hires 4-plane DMA\n");
    hi = timed_read_cost(0x0F0000u, &steal_hi);
    lo = timed_read_cost(0x070000u, &steal_lo);
    CHECK(lo > 4u && steal_lo > 0u, "the $070000 read is held off by the bitplane claim (%llu CCK, steal %u)",
          (unsigned long long)lo, steal_lo);
    CHECK(hi == lo && steal_hi == steal_lo,
          "*** T-C2: $0F0000 costs the same (%llu CCK, steal %u) as $070000 (%llu, %u): class ARBITRATED",
          (unsigned long long)hi, steal_hi, (unsigned long long)lo, steal_lo);
}

static void t_c3(void)
{
    am_memory_t mem;

    printf("T-C3 (CC-46): with OVL asserted, $000000 is the ROM image and $080000 is chip RAM\n");
    synth_rom();
    (void)am_memory_init(&mem);
    (void)am_memory_load_rom(&mem, g_rom, sizeof(g_rom));
    (void)am_memory_storage_write16(&mem, 0x000000u, 0x7E57u);   /* chip[0], under the overlay */
    (void)am_memory_set_overlay(&mem, 1);
    CHECK(rd16(&mem, 0x000000u) == (uint16_t)((g_rom[0] << 8) | g_rom[1]), "$000000 reads the ROM image's word 0 ($%04X)",
          rd16(&mem, 0x000000u));
    CHECK(rd16(&mem, 0x080000u) == 0x7E57u, "*** T-C3: $080000 reads chip[0] ($%04X), not the ROM (the overlay is not repeated)",
          rd16(&mem, 0x080000u));
}

static void t_c4(void)
{
    am_memory_t mem;
    uint16_t s = 0u;

    printf("T-C4 (A1.2 item 2): the storage helpers share the decode\n");
    (void)am_memory_init(&mem);
    (void)am_memory_set_overlay(&mem, 0);
    CHECK(am_memory_storage_write16(&mem, 0x0F0000u, 0x9876u) == AM_OK, "*** T-C4: a storage write at $0F0000 is accepted");
    CHECK(rd16(&mem, 0x070000u) == 0x9876u, "*** T-C4: am_memory_read16 at $070000 sees it ($%04X)", rd16(&mem, 0x070000u));
    CHECK(am_memory_storage_read16(&mem, 0x0F0000u, &s) == AM_OK && s == rd16(&mem, 0x0F0000u),
          "*** T-C4: the storage read at $0F0000 equals the CPU's read ($%04X)", s);
}

static void t_c5(void)
{
    am_memory_t mem;

    printf("T-C5 (guard): $200000 DEVICE and $C80000 UNMAPPED are unchanged\n");
    (void)am_memory_init(&mem);
    (void)am_memory_set_overlay(&mem, 0);
    (void)am_memory_write16(&mem, 0x200000u, 0x1111u);
    (void)am_memory_write16(&mem, 0xC80000u, 0x2222u);
    CHECK(rd16(&mem, 0x200000u) == 0x0000u && rd16(&mem, 0xC80000u) == 0x0000u && rd16(&mem, 0x000000u) == 0x0000u,
          "T-C5: both read $0000, writes ignored, chip RAM untouched");
}

int main(void)
{
    printf("R0565 C - chip RAM repeated through $1FFFFF (ADR-0016 A1, CC-46), %s\n", TREE_NAME);
    t_c1();
    t_c2();
    t_c3();
    t_c4();
    t_c5();
    return r0565_finish("test_games_c_chip_repeat");
}
