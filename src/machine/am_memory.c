/*
 * am_memory.c
 *
 * R0003 established the interim 1 KB store this file carried through
 * R0354. R0355 (ADR-0016, Accepted subject to ratification) retires it:
 * am_memory_t is now the HISTORICAL ADDRESS MAP of the reference A500 -
 * a per-cycle region decode over the 24-bit space (F-M5), chip RAM and
 * System ROM as storage, and the documented device windows as named
 * placeholders whose behaviour belongs to their own future milestones.
 *
 * R0352 (ADR-0015) made the six public accessors the CPU's TIMED
 * bus-cycle path when a bus is attached; that contract is unchanged
 * here - each 16-bit cycle still obtains its grant before its own
 * transfer. R0358 activates the ratified configuration's slow-RAM
 * window ($C00000-$C7FFFF, ADR-0016 D1/D7's "when configured"
 * provision). R0356 delivered ADR-0016 Decision 3's access class: each
 * cycle now carries its window's class to the bus (chip and the
 * custom-register window ARBITRATED; ROM, CIA, placeholder devices
 * and unmapped space UNCONDITIONED), closing R0355's disclosed
 * ARBITRATED-everywhere interim.
 */
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include <stddef.h>
#include <string.h>

/*
 * The normative window table - ADR-0016 Decision 1, row for row, each
 * entry commented with the source row it transcribes (AHRM Appendix D,
 * node00D3, via F-M1; conventions marked). Ordered, non-overlapping,
 * covering the full 16 MB once the UNMAPPED default is counted: the
 * resolver falls through to UNMAPPED for any address no row claims,
 * which is itself ADR-0016's H-M1 posture for node00D3's "Reserved.
 * Do not use." space and for the $BF0000-$BFCFFF range the source
 * names not at all (D1 note c).
 */
typedef enum am_memory_region_kind {
    AM_MEMORY_REGION_CHIP,     /* storage: chip[]                                */
    AM_MEMORY_REGION_ROM,      /* storage: rom[]; read-only on the timed path    */
    AM_MEMORY_REGION_SLOW,     /* storage: slow[] (R0358, the ratified config)   */
    AM_MEMORY_REGION_DEVICE,   /* named placeholder: reads $0000, writes ignored */
    AM_MEMORY_REGION_UNMAPPED  /* H-M1: reads $0000, writes ignored              */
} am_memory_region_kind_t;

typedef struct region_row {
    uint32_t base;        /* first byte address, inclusive  */
    uint32_t limit;       /* last byte address, inclusive   */
    am_memory_region_kind_t kind;
    am_bus_access_class_t cls;   /* R0356: ADR-0016 D1's timing-class column */
} region_row_t;

static const region_row_t k_window_table[] = {
    { 0x000000u, 0x07FFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED },       /* F-M1 rows 1-2: 512 KB chip (reference config) */
    /* $080000-$0FFFFF Extended chip: deliberately undecoded on the A500
     * reference configuration (ADR-0016 D1) -> UNMAPPED fall-through. */
    { 0x200000u, 0x9FFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: primary auto-config space (unclaimed placeholder) */
    { 0xBFD000u, 0xBFDFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: 8520-B; full-page bound is a CONVENTION beyond the printed BFD000-BFDF00 (D1 note b); class H-M4 until the E clock exists */
    { 0xBFE000u, 0xBFEFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: 8520-A; same bound convention (printed BFE001-BFEF01); class H-M4 */
    { 0xC00000u, 0xC7FFFFu, AM_MEMORY_REGION_SLOW, AM_BUS_ACCESS_ARBITRATED },      /* F-M1: "Internal expansion (slow) memory (on some systems)" - CONFIGURED, per Francesco's written ratification of 2026-08-24, through ADR-0016 D1/D7's own "when configured" provision. ARBITRATED: behind Agnus even though the custom chips cannot use it. */
    /* $C80000-$D7FFFF: the rest of the slow window is NOT populated in
     * the ratified configuration -> UNMAPPED fall-through (R0358). */
    { 0xDC0000u, 0xDCFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: real time clock (absent; placeholder) */
    { 0xDFF000u, 0xDFFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_ARBITRATED },     /* F-M1: custom chip registers (Custom Chipset milestone claims it); ARBITRATED by inference H-M7, NOT by F-M4 - node0005 addresses only chip/slow/ROM/fast (ADR-0016 C8) */
    { 0xE80000u, 0xE8FFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: auto-config space */
    { 0xE90000u, 0xEFFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: secondary auto-config space */
    { 0xFC0000u, 0xFFFFFFu, AM_MEMORY_REGION_ROM, AM_BUS_ACCESS_UNCONDITIONED },     /* F-M1: 256K System ROM; class H-4's convention, settled by ADR-0016 */
};

/*
 * Resolution happens PER 16-BIT CYCLE, never per accessor call
 * (ADR-0016 U1): each cycle masks its own address to the physical
 * 24-bit bus (F-M5) and resolves it independently, so a 32-bit access
 * at $FFFFFE transfers its first word at ROM's last word and its
 * second at chip's first - the wrap a 24-bit bus performs. The
 * resolved window's extent is the array bound; the retired
 * in_range/wrap guards are not replaced (ADR-0016 C6).
 */
typedef struct resolved {
    am_memory_region_kind_t kind;
    uint32_t offset;      /* byte offset into the backing array (storage kinds only) */
    am_bus_access_class_t cls;   /* R0356: the window's ADR-0016 D1 timing class */
} resolved_t;

static resolved_t resolve_cycle(uint32_t address)
{
    resolved_t r;
    uint32_t masked = address & 0x00FFFFFFu;
    size_t i;

    for (i = 0u; i < sizeof(k_window_table) / sizeof(k_window_table[0]); i++) {
        if (masked >= k_window_table[i].base && masked <= k_window_table[i].limit) {
            r.kind = k_window_table[i].kind;
            r.offset = masked - k_window_table[i].base;
            r.cls = k_window_table[i].cls;
            return r;
        }
    }
    r.kind = AM_MEMORY_REGION_UNMAPPED;
    r.offset = 0u;
    r.cls = AM_BUS_ACCESS_UNCONDITIONED; /* H-M1's space never contends (ADR-0016 D1) */
    return r;
}

/*
 * Resolution FOR THE TIMED PATH (R0357, ADR-0016 Decisions 4/5): the
 * reset overlay is a property of the decode the CPU sees, so it lives
 * here and ONLY here - the storage sextet keeps calling resolve_cycle
 * directly and never sees it (U10), which is what keeps seeding and
 * observation honest while the overlay hides the chip RAM from the
 * program. While asserted, $000000-$03FFFF IS the ROM image: same
 * offsets (window and image are both 256 KiB - one image, no
 * repetition, H-M6), ROM's own UNCONDITIONED class (the cycle is
 * physically a ROM access - D3 consistency), writes ignored by the
 * storage helpers' existing non-chip silence (F-M2). R0355's per-byte
 * rule is preserved by construction: every byte of a word transfer
 * arrives here with its own address, so the $03FFFF/$040000 seam
 * splits between image and chip exactly as the map's own seams do.
 */
static resolved_t resolve_timed_cycle(const am_memory_t *memory, uint32_t address)
{
    uint32_t masked = address & 0x00FFFFFFu;
    resolved_t r;

    if (memory->overlay && masked < 0x00040000u) {
        r.kind = AM_MEMORY_REGION_ROM;
        r.offset = masked;
        r.cls = AM_BUS_ACCESS_UNCONDITIONED;
        return r;
    }
    return resolve_cycle(address);
}

static uint8_t storage_byte_read(const am_memory_t *memory, resolved_t r)
{
    if (r.kind == AM_MEMORY_REGION_CHIP) {
        return memory->chip[r.offset];
    }
    if (r.kind == AM_MEMORY_REGION_ROM) {
        return memory->rom[r.offset];
    }
    if (r.kind == AM_MEMORY_REGION_SLOW) {
        return memory->slow[r.offset];
    }
    return 0x00u;
}

static void storage_byte_write(am_memory_t *memory, resolved_t r, uint8_t value)
{
    if (r.kind == AM_MEMORY_REGION_CHIP) {
        memory->chip[r.offset] = value;
    } else if (r.kind == AM_MEMORY_REGION_SLOW) {
        memory->slow[r.offset] = value;
    }
}

/*
 * 16-bit big-endian storage transfers. EACH BYTE resolves its own
 * masked address: a word access never indexes past its window's array,
 * because the second byte is not "offset + 1" - it is its own address,
 * masked and decoded like any other (the same per-address rule U1
 * applies between the two words of a 32-bit access). For every aligned
 * access, and for every unaligned access interior to a window, this is
 * byte-identical to composing p[0]/p[1]; at a window's last byte it is
 * the DEFINED continuation of the deferred odd-address gap (R0003) -
 * real hardware cannot issue a word transfer at an odd address at all
 * (Address Error), so no historical behaviour is being invented here,
 * only an out-of-bounds index being kept impossible.
 */
/* `timed` selects the resolver: the timed path honours the overlay,
 * the storage path never does (R0357, U10). */
static uint16_t path_word_read(const am_memory_t *memory, uint32_t address, int timed)
{
    resolved_t hi = timed ? resolve_timed_cycle(memory, address)
                          : resolve_cycle(address);
    resolved_t lo = timed ? resolve_timed_cycle(memory, address + 1u)
                          : resolve_cycle(address + 1u);
    return (uint16_t)(((uint16_t)storage_byte_read(memory, hi) << 8)
                    | (uint16_t)storage_byte_read(memory, lo));
}

static void path_word_write(am_memory_t *memory, uint32_t address, uint16_t value,
                            int timed)
{
    resolved_t hi = timed ? resolve_timed_cycle(memory, address)
                          : resolve_cycle(address);
    resolved_t lo = timed ? resolve_timed_cycle(memory, address + 1u)
                          : resolve_cycle(address + 1u);
    storage_byte_write(memory, hi, (uint8_t)(value >> 8));
    storage_byte_write(memory, lo, (uint8_t)(value & 0xFFu));
}

/*
 * The timed bus cycle - unchanged from R0352 (ADR-0015): consult the
 * attached bus once per 16-bit cycle, BEFORE that cycle's own storage
 * transfer; no bus attached is the bench posture. The cycle's address
 * is the MASKED address, so the future trace hook sees what the
 * hardware put on its pins (ADR-0016 C6).
 */
static am_status_t bus_cycle(const am_memory_t *memory, uint32_t masked_address,
                             int is_write, am_bus_width_t width,
                             am_bus_access_class_t cls)
{
    if (memory->bus == NULL) {
        return AM_OK;
    }
    return am_bus_cpu_cycle(memory->bus, masked_address, is_write, width, cls);
}

am_status_t am_memory_init(am_memory_t *memory)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(memory, 0, sizeof(*memory));
    memory->initialized = 1;
    return AM_OK;
}

am_status_t am_memory_reset(am_memory_t *memory)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * Deliberately does not clear storage: on real hardware RAM
     * contents survive a reset, and the ROM's contents are the ROM's.
     * The bus attachment survives too (ADR-0015 Decision 9: wiring is
     * identity, not state).
     */
    memory->overlay = 1; /* R0357 (ADR-0016 D4): power-on is a reset, and at
                          * reset the ROM responds at $000000 (node0171) */
    return AM_OK;
}

am_status_t am_memory_set_overlay(am_memory_t *memory, int active)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    memory->overlay = active ? 1 : 0;
    return AM_OK;
}

am_status_t am_memory_attach_bus(am_memory_t *memory, struct am_bus *bus)
{
    if (memory == NULL || bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    memory->bus = bus;
    return AM_OK;
}

am_status_t am_memory_load_rom(am_memory_t *memory,
                               const unsigned char *data, uint32_t size)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (size > AM_MEMORY_ROM_SIZE) {
        return AM_ERROR_INVALID_ARGUMENT; /* rejected, never truncated (ADR-0016 C7) */
    }
    if (data == NULL && size != 0u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(memory->rom, 0, sizeof(memory->rom));
    if (size != 0u) {
        memcpy(memory->rom, data, size);
    }
    return AM_OK;
}

/* ------------------------------------------------------------------ */
/* The six timed accessors - the CPU's bus-cycle path (ADR-0015),      */
/* decoding through the historical map (ADR-0016). Validation is       */
/* complete before any bus cycle: NULL/uninitialised are the only host */
/* errors on this path - the range check is RETIRED (ADR-0016 D1), and */
/* what used to be out-of-range is now a mapped window or the H-M1     */
/* convention.                                                         */
/* ------------------------------------------------------------------ */

am_status_t am_memory_read32(const am_memory_t *memory, uint32_t address,
                              uint32_t *out_value)
{
    am_status_t status;
    uint16_t high;
    uint16_t low;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* Two word cycles, low address (high-order word) first, each
     * masked and resolved INDEPENDENTLY (ADR-0016 U1) - the $FFFFFE
     * case wraps its second word to $000000. */
    status = bus_cycle(memory, address & 0x00FFFFFFu, 0, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    high = path_word_read(memory, address, 1);

    status = bus_cycle(memory, (address + 2u) & 0x00FFFFFFu, 0, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address + 2u).cls);
    if (status != AM_OK) {
        return status;
    }
    low = path_word_read(memory, address + 2u, 1);

    *out_value = ((uint32_t)high << 16) | (uint32_t)low;
    return AM_OK;
}

am_status_t am_memory_write32(am_memory_t *memory, uint32_t address,
                               uint32_t value)
{
    am_status_t status;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = bus_cycle(memory, address & 0x00FFFFFFu, 1, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    path_word_write(memory, address, (uint16_t)((value >> 16) & 0xFFFFu), 1);

    status = bus_cycle(memory, (address + 2u) & 0x00FFFFFFu, 1, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address + 2u).cls);
    if (status != AM_OK) {
        return status; /* first word already transferred at its own grant -
                        * the per-cycle model's honest partial-write case,
                        * exactly as R0352 documented it */
    }
    path_word_write(memory, address + 2u, (uint16_t)(value & 0xFFFFu), 1);
    return AM_OK;
}

am_status_t am_memory_read16(const am_memory_t *memory, uint32_t address,
                              uint16_t *out_value)
{
    am_status_t status;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* One cycle, one grant, one class - the class is the window the
     * CYCLE ADDRESS resolves to; R0355's per-byte seam composition
     * does not split a cycle's class (R0356, disclosed). */
    status = bus_cycle(memory, address & 0x00FFFFFFu, 0, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    *out_value = path_word_read(memory, address, 1);
    return AM_OK;
}

am_status_t am_memory_write16(am_memory_t *memory, uint32_t address,
                               uint16_t value)
{
    am_status_t status;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = bus_cycle(memory, address & 0x00FFFFFFu, 1, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    path_word_write(memory, address, value, 1);
    return AM_OK;
}

am_status_t am_memory_read8(const am_memory_t *memory, uint32_t address,
                             uint8_t *out_value)
{
    am_status_t status;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = bus_cycle(memory, address & 0x00FFFFFFu, 0, AM_BUS_WIDTH_BYTE,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    *out_value = storage_byte_read(memory, resolve_timed_cycle(memory, address));
    return AM_OK;
}

am_status_t am_memory_write8(am_memory_t *memory, uint32_t address,
                              uint8_t value)
{
    am_status_t status;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = bus_cycle(memory, address & 0x00FFFFFFu, 1, AM_BUS_WIDTH_BYTE,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    storage_byte_write(memory, resolve_timed_cycle(memory, address), value);
    return AM_OK;
}

/* ------------------------------------------------------------------ */
/* The storage sextet - the untimed path (ADR-0015 Decision 3), now a  */
/* HOST API with the map underneath (ADR-0016 U6): it resolves through */
/* the same table, but on a non-storage target it does NOT silently    */
/* succeed - a silently discarded seed is a test that proves nothing.  */
/* ROM is writable ONLY through am_memory_load_rom; a storage write    */
/* into the ROM window is a seeding mistake and is reported.           */
/* ------------------------------------------------------------------ */

static int storage_readable(am_memory_region_kind_t k)
{
    return k == AM_MEMORY_REGION_CHIP || k == AM_MEMORY_REGION_ROM
        || k == AM_MEMORY_REGION_SLOW;
}

/* RAM the host path may seed: chip and slow - ROM only through
 * am_memory_load_rom (R0358 keeps R0355's asymmetry intact). */
static int storage_writable(am_memory_region_kind_t k)
{
    return k == AM_MEMORY_REGION_CHIP || k == AM_MEMORY_REGION_SLOW;
}

am_status_t am_memory_storage_read32(const am_memory_t *memory, uint32_t address,
                                      uint32_t *out_value)
{
    resolved_t r_high;
    resolved_t r_low;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r_high = resolve_cycle(address);
    r_low = resolve_cycle(address + 2u);
    if (!storage_readable(r_high.kind) || !storage_readable(r_low.kind)) {
        return AM_ERROR_INVALID_ARGUMENT; /* host API: non-storage read reported (ADR-0016 U6) */
    }
    *out_value = ((uint32_t)path_word_read(memory, address, 0) << 16)
               | (uint32_t)path_word_read(memory, address + 2u, 0);
    return AM_OK;
}

am_status_t am_memory_storage_write32(am_memory_t *memory, uint32_t address,
                                       uint32_t value)
{
    resolved_t r_high;
    resolved_t r_low;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r_high = resolve_cycle(address);
    r_low = resolve_cycle(address + 2u);
    if (!storage_writable(r_high.kind) || !storage_writable(r_low.kind)) {
        return AM_ERROR_INVALID_ARGUMENT; /* seeding outside RAM is a mistake, reported (R0358: chip or slow) */
    }
    path_word_write(memory, address, (uint16_t)((value >> 16) & 0xFFFFu), 0);
    path_word_write(memory, address + 2u, (uint16_t)(value & 0xFFFFu), 0);
    return AM_OK;
}

am_status_t am_memory_storage_read16(const am_memory_t *memory, uint32_t address,
                                      uint16_t *out_value)
{
    resolved_t r;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r = resolve_cycle(address);
    if (!storage_readable(r.kind)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    *out_value = path_word_read(memory, address, 0);
    return AM_OK;
}

am_status_t am_memory_storage_write16(am_memory_t *memory, uint32_t address,
                                       uint16_t value)
{
    resolved_t r;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r = resolve_cycle(address);
    if (!storage_writable(r.kind)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    path_word_write(memory, address, value, 0);
    return AM_OK;
}

am_status_t am_memory_storage_read8(const am_memory_t *memory, uint32_t address,
                                     uint8_t *out_value)
{
    resolved_t r;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r = resolve_cycle(address);
    if (!storage_readable(r.kind)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    *out_value = storage_byte_read(memory, r);
    return AM_OK;
}

am_status_t am_memory_storage_write8(am_memory_t *memory, uint32_t address,
                                      uint8_t value)
{
    resolved_t r;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r = resolve_cycle(address);
    if (!storage_writable(r.kind)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    storage_byte_write(memory, r, value);
    return AM_OK;
}
