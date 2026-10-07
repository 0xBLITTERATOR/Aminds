# R0532 — specification (revision 2): the presentation log's copy range, the board's alignment-respecting tiered `memcpy`, the check's additions, the tests and the Gate 4 acceptance (against ADR-0072 Amendment A1, PROPOSED)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; the Gate Model Policy's default). Gate 1, 2026-10-07. **Revision 2, 2026-10-07**: the blind Gate 2 (attempt 1, `docs/gate2_blind_review_1.md`) returned PASS WITH CONDITIONS C1–C6; this file follows A1 revision 2 (the tiered `memcpy`, §1.6, §2.4, §5, §6; the image-check patterns of §2.4; the sitting's build provenance, §9). Revision 1 (commit `84aff8d2`) is in git history.

The authority is Manifest v2.1, then ADR-0072 (`docs/adr/0072-presentation-detached.md`, ratified 2026-10-06), then **its Amendment A1** (`releases/R0532_Window_Copy/docs/adr_0072_a1.md`, **Proposed — not ratified; Francesco's**), then the Release Document, then this file (Manifest §11.1). If A1 is changed before ratification, this file follows it. This file fixes names, places, texts and tests so that Gate 3 implements one reading. A clause here that disagrees with A1 or the Release Document is a defect of this file, to be repaired here. Every quotation and `file:line` below is checked by `docs/check_citations.py` (`python3 releases/R0532_Window_Copy/docs/check_citations.py` from the repository root; exit 0), which also recomputes the sweeps and figures this file states. Measurements cited as **M1–M7** are `docs/gate1_measurements.txt`; research as **S1–S6** is `docs/gate0_research.md`.

## 1. Data and function changes

### 1.1 `include/aminds/am_present.h`

`am_present_log_t` gains, **after `field_lof` and as the struct's last members**:

```c
    uint16_t win_line0, win_lines, win_per0, win_pers;   /* the declared copy range (ADR-0072 A1.D1): written only by am_bus_present_window;
                                                            win_pers == 0: none declared, the whole row of every line */
```

`sizeof(am_present_log_t)` 962,600 → **962,608**; `sizeof(am_machine_t)` stays 1,486,008 (the log is the caller's; M3). No size guard in `tests/` names the log's size (`tests/machine/test_disk_drive.c:1405` pins the machine's, which does not move); Gate 3 re-reads both with the compiler. The header's "WHO WRITES WHAT" paragraph gains: "the attach (am_bus_present_start) zeroes the whole log; **am_bus_present_window** owns `win_line0`, `win_lines`, `win_per0`, `win_pers`." The header gains the contract sentence of §1.4.

### 1.2 The setter

`include/aminds/am_machine.h`, beside `am_machine_present_start`:

```c
am_status_t am_machine_present_window(am_machine_t *machine, unsigned first_line, unsigned lines,
                                      unsigned first_period, unsigned periods);
```

`include/aminds/am_bus.h`, beside `am_bus_present_start`: `am_status_t am_bus_present_window(am_bus_t *bus, unsigned first_line, unsigned lines, unsigned first_period, unsigned periods);`

`am_machine_present_window` (`src/machine/am_machine.c`, beside `am_machine_present_start`): NULL machine → `AM_ERROR_INVALID_ARGUMENT`; not composed → `AM_ERROR_NOT_INITIALIZED`; otherwise `am_bus_present_window(&machine->bus, ...)`.

`am_bus_present_window` (`src/machine/am_bus.c`, beside `am_bus_present_start`), in this order, each refusal returning `AM_ERROR_INVALID_ARGUMENT` **and changing nothing**: (1) NULL bus, bus not initialised, or `bus->pres == NULL`; (2) `log->draining` (a call from inside a sink callback — ADR-0072 D4's rule for every machine entry) or `log->row_w != log->row_r` (rows pending: none is ever read under a range other than the one it was copied under); (3) `lines == 0`, `periods == 0`, `first_line + lines > 65535`, `first_period + periods > 912`. Otherwise it stores the four values and returns `AM_OK`. It may be called again while the log is empty; the last call wins. There is no call that clears a range except a new `am_machine_present_start`, which zeroes the log (a log is attached once, ADR-0072 D1, so in practice: never).

The attach order a driver follows: sinks attached, `am_machine_present_start`, `am_machine_present_window`, first step.

### 1.3 `bus_pres_push_row` (`src/machine/am_bus.c:1410`)

Everything before the copy is unchanged: the room check, the slot, `n = min(units, 912)`, `serial`, `frame`, `vpos`, `units = n`, `flags`, the marker and its parity, the RESET stamp. The single statement `memcpy(slot->colour, line->colour, (size_t)n * sizeof(uint16_t));` (`src/machine/am_bus.c:1427`) becomes:

```c
    {
        unsigned first = 0u, end = n;                     /* the periods to copy: [first, end) */
        if (log->win_pers != 0u) {                        /* a range is declared (A1.D1) */
            if (line->vpos < log->win_line0 ||
                (uint32_t)line->vpos >= (uint32_t)log->win_line0 + log->win_lines) {
                end = 0u;                                 /* outside the declared lines: appended header-only, no colour */
            } else {
                first = log->win_per0;
                if (end > first + log->win_pers) end = first + log->win_pers;
                if (first > end) first = end;             /* a short row: nothing to copy */
            }
        }
        memcpy(slot->colour + first, line->colour + first, (size_t)(end - first) * sizeof(uint16_t));
    }
```

`end - first` is zero for a header-only row (`first = 0`, `end = 0`) and for a short row; `memcpy` with a zero length is a no-op on the host and in A1.D4's form. The row is **appended in every case**: `row_w` advances, the marker and the RESET stamp are present, and the drain delivers `units`. The writers are the same function, so R17's by-object rule needs no new exception for the slot (§2.1).

### 1.4 The contract sentence

In `include/aminds/am_display_sink.h` after the existing log paragraph (`include/aminds/am_display_sink.h:50-57` is the borrowed-pointer paragraph; the log paragraph that follows is `include/aminds/am_display_sink.h:58-71` and names `am_machine_present_start`), and in `include/aminds/am_present.h`: "With a copy range declared (am_machine_present_window), `colour[]` is valid only for the declared periods of a row whose `vpos` lies in the declared lines; every other word of `colour[]`, and all of it for a row outside the declared lines, is unspecified (the slot's earlier content). A machine with no range declared delivers the whole row."

### 1.5 The board declares its range (A1.D3)

- `src/hal/rpi4/guest.h` / `guest.c`, beside `guest_set_present_log` (`src/hal/rpi4/guest.c:60-63`): `void guest_set_present_window(unsigned first_line, unsigned lines, unsigned first_period, unsigned periods);` storing four file-scope statics (default 0: none). `guest_run_kickstart` — right after the existing `am_machine_present_start` (`src/hal/rpi4/guest.c:898`) and only if a log and a non-zero window were installed — calls `am_machine_present_window(m, ...)`; on a non-`AM_OK` return it prints `"[R0532 KS] [FAIL] am_machine_present_window\n"`, `am_machine_shutdown(m)` and returns 4, as the present-start failure does.
- `src/hal/rpi4/main.c`, at the existing `guest_set_present_log(&g_pres_log);` (`src/hal/rpi4/main.c:3563`): one call `guest_set_present_window(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, AM_CHIPSET_PAL_STD_WINDOW_LINES, AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD, AM_CHIPSET_PAL_STD_WINDOW_PERIODS);` preceded by `_Static_assert(AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD + AM_CHIPSET_PAL_STD_WINDOW_PERIODS <= 912u, "...")` and `_Static_assert(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE + AM_CHIPSET_PAL_STD_WINDOW_LINES <= 313u, "...")`; `main.c` includes `aminds/am_chipset.h` if it does not already. The four constants are spelled once, in `include/aminds/am_chipset.h:1398-1401`, and are the ones `fb_on_line` reads. `guest_run_kickstart`'s signature does not change (the reason `guest_set_present_log` is a setter, `guest.h`).
- The other in-clock stages and the exporter declare nothing.

### 1.6 `memcpy` in `src/hal/rpi4/freestanding.c` (A1.D4, revision 2)

Replace the body at `src/hal/rpi4/freestanding.c:74-87` (the function's declaration at `:36` is unchanged) with the tiered form (M8–M10):

```c
/* R0532 (ADR-0072 A1.D4, revision 2): the log's row copy (1,816 bytes a row, 15,650 rows a second on State of the Art) was this
 * function's byte loop - five instructions a byte in the shipped image. A tiered copy that only ever makes ALIGNED accesses:
 * n < 16: bytes. Otherwise, with x = dest ^ src: x & 7 == 0 - bytes until dest is 8-byte aligned (src then is too), 8-byte
 * words, bytes; else x & 3 == 0 - the same with 4-byte words; else bytes. The word types are may_alias (strict aliasing) and
 * NOT aligned(1): every explicit access is at its natural alignment, so this function needs no unaligned-access support, no
 * SCTLR_EL1 bit, no memory type and no MMU state - and a sanitizer can check that claim (section 5, T-MEMCPY). The regions do
 * not overlap (all memcpy promises). Nothing here can generate a call: the accesses are plain loads and stores. */
typedef uint64_t am_u64 __attribute__((may_alias));
typedef uint32_t am_u32 __attribute__((may_alias));

void *memcpy(void *dest, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;
    size_t i = 0u;

    if (n >= 16u) {
        uintptr_t x = (uintptr_t)d ^ (uintptr_t)s;
        if ((x & 7u) == 0u) {
            while ((((uintptr_t)(d + i)) & 7u) != 0u) {
                d[i] = s[i];
                i++;
            }
            while (n - i >= 8u) {
                *(am_u64 *)(void *)(d + i) = *(const am_u64 *)(const void *)(s + i);
                i += 8u;
            }
        } else if ((x & 3u) == 0u) {
            while ((((uintptr_t)(d + i)) & 3u) != 0u) {
                d[i] = s[i];
                i++;
            }
            while (n - i >= 4u) {
                *(am_u32 *)(void *)(d + i) = *(const am_u32 *)(const void *)(s + i);
                i += 4u;
            }
        }
    }
    while (i < n) {
        d[i] = s[i];
        i++;
    }
    return dest;
}
```

The comment at `src/hal/rpi4/freestanding.c:80-82` ("The model's only memcpy is am_memory_load_rom, copying at most 256 KiB into an aligned array. Plain forward byte copy is correct for every non-overlapping case, which is all memcpy promises.") is deleted with the body it described. **The log's copy takes the 4-byte tier**: its destination (`am_pres_row_t.colour`, offset 20) and source (`am_den_row_t.colour`, offset 16) differ by 4 modulo 8, in every slot and with any window start (both shift by the same `first`), because both structs' sizes are multiples of 8 (1,848 and 3,672; M3). **Compiled with the board's flags** (M10) that tier is `ldr w / str w / add / cmp / b.ne`, five instructions per 4 bytes (1.25 per byte, against five per byte today); the 8-byte tier is five per 8 bytes (0.625 per byte), or four per 16 behind a runtime test that both pointers are 16-byte aligned. The instruction counts are the compiler's and Gate 3 re-reads them. `memset` (already 8-byte stores after an aligned head, `src/hal/rpi4/freestanding.c:52-70`), `memcmp`, `strchr` and `snprintf` are not touched; `memmove` is not defined on the board (`src/hal/am_input_bridge.c:177-178`). **No other file changes for this function**: in particular no comment is required at `boot.S`'s `SCTLR_EL1` constant or at `mmu.c`, because this form depends on neither (A1.D4).

### 1.7 Who calls `memcpy` (the sweep; since revision 2 information, no longer a precondition of A1.D4)

By source (recomputed by the check, §4): `src/machine/am_memory.c:992` (the ROM load, 256 KiB into `memory->rom`), `src/machine/am_denise.c:2169-2171` (three row copies), `src/machine/am_bus.c:1427` (the log), and `third_party/fatfs/ff.c` (sector, directory and buffer copies, `third_party/fatfs/ff.c:2027` to `third_party/fatfs/ff.c:6463`); `src/hal/am_input_bridge.c` and `src/hal/am_disk_io.c` name `memcpy` only in comments. **None copies to or from the peripheral window** (not a precondition of the tiered form; kept as the record; every destination and source above is a machine array, the log, a FatFs window or a caller's RAM buffer); the framebuffer is written by `volatile` stores in `fb_on_line`, never by `memcpy`. By image (M7, revision 1's prototype scratch board image; the tiered form's is Gate 3's to measure): `memcpy` is out of line as `memcpy.isra.0` with five direct calls — `am_storage_writeback` (1), `kernel_main` (2), `am_storage_load.part.0` (2); the two in `kernel_main` lie after the write of `SCTLR_EL1` in the same function (`0x8e0b8`, `0x8e4f4` against `0x8de60`); every other copy is inlined (the compiler also expands struct assignments itself, which is why Gate 3 reads the image and not only the source). **Gate 3 repeats this on the real image** (`aarch64-none-elf-objdump -d`, `nm`, no undefined symbol) and records which calls exist and where the image's size and call structure moved (M7's figures were revision 1's). A pre-`mmu_enable` call is no longer a finding: the tiered form makes no access that needs the MMU, but the record states it.

### 1.8 What stays untouched

The Frozen Reference, `reference/`, the golden, Denise's ring and its three row copies' source, the drain, the producer's order, the room check, the barrier hash, `am_input_port`, `am_disk_io`, `am_drive.c` and `am_disk_io.c` (R0531's), the exporter (`tools/refexport/refexport.c`), `fb_on_line`.

## 2. The check: `tests/check_component_observation.sh`, row (17), amended

(The amendments are Gate 3's; this section fixes their content.)

### 2.1 R17 — writers

`%R17_OWN_LOG` gains `win_line0`, `win_lines`, `win_per0`, `win_pers` → `am_bus_present_window`. The by-object rule (a write is `=`, a compound assignment, `++`, `--`, `memset(`, `memcpy(` rooted at a log pointer) resolves the setter's writes; the vacuity guard that lists the functions the resolver must have seen at least once (`for my $own (qw(bus_pres_push_row ... den_apply_entry))`) gains `am_bus_present_window`. The slot rule is unchanged (`bus_pres_push_row` only), and the `memcpy(slot->colour + first, ...)` target is rooted at the slot pointer.

### 2.2 R17 (e) — the window's pins (new)

(1) `am_machine_present_window(` is called from `src/hal/rpi4/guest.c` (inside `guest_run_kickstart`) and from the tests, and from **no** other file of `src/` or `tools/` (the exporter must keep whole rows); (2) `main.c` calls `guest_set_present_window(` exactly once, with the four arguments being the identifiers `AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE`, `_LINES`, `_FIRST_PERIOD`, `_PERIODS`, in that order (a literal fails); (3) `am_fb_rpi4.c` indexes `colour[` only as `line->colour[x + AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD]`, exactly at the two sites of `fb_on_line` (`src/hal/rpi4/am_fb_rpi4.c:682`, `src/hal/rpi4/am_fb_rpi4.c:701`), and its first-line and line-count guards use `AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE` and `_LINES` (`src/hal/rpi4/am_fb_rpi4.c:633`, `src/hal/rpi4/am_fb_rpi4.c:637`); (4) `src/hal` and `tools/` still name the log's members only in `ks_on_status` and `ks_field` (the existing pin): the window words are named by no HAL function. These pins are the mechanical half of R-WINDOW-COUPLING; T-PICT's poison is the other.

### 2.3 R14 and R16

R14 (a)'s token order in `am_bus_deliver_rows` is unchanged (`peek push release on_line release on_frame`; the new code is inside `bus_pres_push_row`). R16 (c)'s single caller of `bus_pres_make_room` per producer and R16 (f)'s refusals are unchanged. R18 (the driver's reads of the machine) is expected unchanged — `guest_run_kickstart` gains a call that passes `m` and reads no machine word; Gate 3 re-reads the figure.

### 2.4 R19 — the `memcpy` pins (new, revision 2)

(1) `freestanding.c` defines `memcpy` (the existing check, `tests/check_fatfs_vendoring.sh:175-196`, compiles the file with the kernel's flags and fails if any of `memcmp`, `memcpy`, `memset`, `strchr` calls itself); **(1a, C2) the image check's patterns are extended to cover the LTO clone**: under `-flto` the out-of-line `memcpy` is `memcpy.isra.0` (M7), which `tools/check_rpi4_boot_image.sh:209-231` does not match today (it greps `[Tt] memcpy$` and awks `<memcpy>:`), so its "resolves to a local definition", "inlined away" and "does not call itself" passes are vacuous for the clone. Gate 3 changes `tools/check_rpi4_boot_image.sh` so that the symbol pattern is `memcpy(\.[A-Za-z0-9_.]+)?` (for `nm`, `awk`'s `<...>:` header and the `bl` search), the check asserts that **the clone's body contains no `bl` to itself or to any `memcpy` variant**, and "inlined away" is reported only when no symbol of that family exists. The same extension applies to `memset`, `memcmp` and `strchr` (the same blindness; their clones would be `*.isra.0`, `*.constprop.0` or `*.part.0`). (2) The new `memcpy`'s body contains no call of any function (no `bl` in a non-LTO object's `memcpy`, same disassembly) and the typedef pair of §1.6 (`am_u64`, `am_u32`) is `may_alias` and **not** `aligned(1)` — a deletion of `may_alias` fails; the appearance of `aligned(` in the pair fails (it is revision 1's unaligned form). (3) `memcpy(` occurs only in the files of §1.7 (a new caller is a question for the sweep, not a precondition any more). The revision-1 pin on `boot.S`'s `SCTLR_EL1` constant and `mmu.c`'s bits is **withdrawn**: nothing depends on them (A1.D4). These are structural pins, not proofs; what they do not see is stated in §2.5.

### 2.5 What none of this enforces (stated, not hidden)

The image's inlining decisions (a copy inlined by LTO somewhere the host test never sees: Gate 3's disassembly, §1.7, and the boot at the sitting); the accesses the **compiler** chooses for the byte head and tail (it widens them into `ldp`/`stp` behind runtime alignment tests, M10; those are the compiler's decisions under the image's flags, as for every function, and Gate 3 reads them in the disassembly); the cache behaviour of a write-back mapping under DMA (unchanged by this release). The host tests run in user space and cannot show what the MMU-off or Device mappings do; the tiered form does not ask them to, because every access it writes is naturally aligned (checked by the alignment sanitizer, §5).

### 2.6 Mutants of the check (this release's runner `tests/host/mutate_window_check.sh`; each must make the check FAIL with the row and rule named)

| mutant | rule |
|---|---|
| **P36** `log->win_pers = 0u;` injected in `am_bus_present` (a second writer) | R17 (writers) |
| **P37** `am_machine_present_window(&s->m, 44u, 256u, 258u, 640u);` injected in `rx_run` (the exporter declares) | R17 (e) (1) |
| **P38** `main.c` passes `44u` for the first line | R17 (e) (2) |
| **P39** `fb_on_line` reads `line->colour[x + 257u]` at one site | R17 (e) (3) |
| **P40** `may_alias` removed from one word type | R19 (2) |
| **P41** a `bl memcpy` injected into `memcpy`'s body (`__builtin_memcpy(d, s, 8u)` expanded as a call) | R19 (1)/(2) |
| **P42** *(revision 1's `0x30D00802` in `boot.S`)* — **withdrawn** in revision 2, the dependency is gone; the number is not reused | — |
| **P43** (C2) the **clone case**: the check is run on an image whose out-of-line function is `memcpy.isra.0` and whose body (the check's disassembly input) contains `bl <memcpy.isra.0>`, and on one where the clone is called from `kernel_main` but undefined | R19 (1a) — the check must FAIL "memcpy.isra.0 calls itself" / "undefined"; **specified here, built by Gate 3** with `tools/check_rpi4_boot_image.sh`'s change |
| **P44** `aligned(1)` added to one word type (revision 1's form) | R19 (2) |
| controls **PN3, PN4, PN5**: a comment that names `win_pers`; a second `memcpy(` call in a file of §1.7; an image in which `memcpy` is entirely inlined (no symbol of the family) and one with a clean `memcpy.isra.0` | pass |

## 3. Corrections to the record

- **Gate 0 S1.5** states Denise's row copy is the same byte loop as the log's. The shipped image shows 16-byte loops at the three sites (M7). Gate 0's record is not edited; A1 (Context 5) and the Release Document carry the correction.
- **The Release Document's *Gate 0's three questions, decided*, 2** gave "would also speed Denise's own row copy" as a reason; the Release Document is updated to Francesco's answers and says the reason did not hold.
- **ADR-0072's "−43 %"** is −42.4 % (S2; recomputed by the check).

## 4. Sweeps and figures the check recomputes

`docs/check_citations.py` recomputes, from the tree and the records: the window constants (44, 256, 258, 640) and that they fit 313 and 912; the −42.4 % and the bytes a field; the board arithmetic (28.4 MB/s, 142 M instructions/s, 3.2 %) and A1's after-figures; the four `fb_on_line` window sites; that `colour[` is indexed only there in `am_fb_rpi4.c`; the `memcpy` call sites of §1.7; the tiered `memcpy` of §1.6 compiled and run against a byte reference over the exhaustive space, and again under the alignment sanitizer; the two struct layouts (`am_pres_row_t`, `am_den_row_t`) and the log's present size from the headers with the compiler; the figures of `docs/gate1_measurements.txt` that A1 and this file quote; `git diff --stat` of `src include tools tests` against the Gate 1 tree (HEAD `8fd450e2`) is empty (Gate 1 writes nothing outside the release folder).

## 5. The tests (`releases/R0532_Window_Copy/tests/host/`)

Reuse by inclusion or by calling the older release's script; never append to R0528's files. Static storage for machines and logs (the frame limit, R0528 spec §5).

- **T-DIFF** (calls R0528's `build_tree.sh` and `diff_titles.sh` unchanged, with `BASE_COMMIT` of the Gate 3 base). The tree before the change against the changed tree, three titles at full length, `cmp` on manifest, rows, raw audio and barrier file with groups; plus case (c) with R0522's script. **Expect byte-identical**: the exporter declares nothing, the host never compiles `freestanding.c`. Run to show it, not assumed.
- **T-PICT-W** (`pict_window.c`, `pict_window_run.sh`). `pict_window.c` defines `r0532_start()` — `am_machine_present_start`, then `am_machine_present_window(...)` with the four `AM_CHIPSET_PAL_STD_WINDOW_*` constants (overridable by `-DW_L0=`, `-DW_NL=`, `-DW_P0=`, `-DW_NP=` for the mutants), then **every slot's `colour` words set to `0xA5A5`** — and `#define am_machine_present_start(m, l) r0532_start((m), (l))` before `#include`-ing R0528's `pict.c` by path. HEAD's wiring is R0528's `pict.c` built `-DMODE_HEAD` against the base tree; the changed wiring is `pict_window.c` built `-DMODE_FORMH`. `compare_flips.py` is R0528's. **Expected, measured at Gate 1 on the specified form (M1) and re-derived by Gate 3 on the real code:** *State of the Art* 12,800 flips `4be2baf2c4716c47`; *Capricorn One* 11,265 flips `864df0cdceb7dd1d`; *Workbench 1.3* 6,000 flips `94c8e9d2640d11e7`; **0 differing flips, 0 differing rows**; R0528's dependency assertions (markers = `fields_closed`, a marker before every FIELD hook, `sink.on_frame != NULL`) hold. **The poison is what makes the equality mean "nothing outside the window is read"**: without it, a stale word that happens to equal the right colour would hide a read outside.
- **T-WIN** (`test_window_copy.c`; includes `src/machine/am_bus.c` textually, as `tests/machine/test_cpu_dispatch_index.c` includes `am_cpu.c`, and links `aminds_machine` — the archive's `am_bus.o` is then not pulled, all its symbols being defined by the test's translation unit; Gate 3 confirms this against the library's flags, or builds the test against a copy of the object list). (a) **Setter**: every refusal of §1.2 returns `AM_ERROR_INVALID_ARGUMENT` and leaves the log byte-identical (`memcmp` of the whole log before and after); the success case stores the four words; `win_pers == 0` after `am_machine_present_start`; called from inside `on_line` of a logged machine it is refused (`draining`); called with rows pending it is refused; `first_period + periods` of 912 accepted, 913 refused; `lines` 0, `periods` 0 refused. (b) **`bus_pres_push_row` directly** on a hand-built `am_bus_t` (log, timing, display with `on_frame`, chipset pointers) with a poisoned slot and a source row of distinct words (`colour[p] = p + 1`): for `units` in {0, 1, 7, 8, 9, 15, 16, 17, 257, 258, 259, 897, 898, 899, 908, 912, 913}, for ranges {none; (44,256,258,640); (0,1,0,1); (0,65535,0,912); (44,256,897,1)} and for the source pointer offset by 0..3 words: the slot's `colour[p]` equals the source for `p` in `[first, end)` and is the poison for every other `p`; `serial`, `frame`, `vpos`, `units` (= `min(units, 912)`), `flags`, the marker and its parity and the RESET stamp are those of an unwindowed push; a row outside the vertical range changes **no** `colour` word (`memcmp` of the slot's colour before and after) and still advances `row_w`; a row at `vpos` 0 with `hpos` 0 and `on_frame` set still carries END_OF_FIELD and the parity although it has no colour. (c) **Real machine, real rows** (R0528's `synth_rom.h` by inclusion, with a ROM that sets `COLOR00` to a non-zero value): two machines on the same ROM, one with the window, one without; a recording sink on each copies every row inside its `on_line`; the windowed machine's row equals the other's over the declared range for rows in the declared lines, and every period outside `[258, 898)` is the poison in **every** row of the windowed machine; the two machines deliver the same `vpos` and `units` sequence. (d) **Defaults**: a log with no window delivers whole rows identical to a machine without the call.
- **T-MEMCPY** (`test_freestanding_memcpy.c`). Compiles `src/hal/rpi4/freestanding.c` itself — `-Dmemcpy=fs_memcpy -Dmemset=fs_memset -Dmemcmp=fs_memcmp -Dstrchr=fs_strchr -Dsnprintf=fs_snprintf`, `-ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns -O3`, and `-mgeneral-regs-only` where the host compiler accepts it — and calls `fs_memcpy` against a byte reference (`libc` `memcpy` of a separate buffer). **For every source offset 0..15 and destination offset 0..15 (256 pairs) and every length 0..80 and in {912, 1280, 1816, 1824, 3648, 4095, 4096, 4097, 65537, 262144, 524287}** (23,552 cases): the returned pointer is `dest`; the destination region equals the reference; **64 guard bytes before and after the destination are unchanged**; the source is unchanged. Never overlapping (the contract). **Two runs of the same test**: (a) as above; (b) **with `-fsanitize=alignment -fno-sanitize-recover=alignment`** on the host compiler, which traps any load or store through `am_u64`/`am_u32` at an address that is not naturally aligned — this is what makes "only aligned accesses" a tested claim and kills the head-loop and tier-mask mutants (M-1, M-6). Gate 1 measured both on the specified form (M8: 23,552 cases and 0 failures in each, and the mutants killed as §6 lists), and (a) also with the **board's cross-compiler** (`aarch64-none-elf-gcc`, `-O3 -mcpu=cortex-a72 -flto -ffat-lto-objects -mgeneral-regs-only`, LTO sections stripped, linked into the host test) — Gate 3 repeats that cross-compiled run (a host `gcc` is not the board's compiler). `fs_memset` is exercised the same way (it is in the same object and was not changed; this guards the rename harness, not the change). Registered in `CMakeLists.txt` beside R0528's block; on a host whose compiler rejects `-mgeneral-regs-only` or `-fsanitize=alignment` that run is omitted and the omission is printed.
- **The check and its mutants**: `check_component_observation.sh` (row (17) with §2), `check_bus_discipline.sh` 19/19, `check_denise_process_structure.sh` 17/17, `check_interlace_gating.sh` 8/8, `check_input_integration.sh`, `check_fatfs_vendoring.sh`, `check_hash_coverage.sh` (the figures R0528 stated; Gate 3 re-reads them); this release's `mutate_window_check.sh` kills P36–P41 and P43–P44 and passes PN3–PN5; R0524–R0528's mutation runners rerun.

## 6. Code mutants (this release's `tests/host/mutate_window_code.sh`)

| mutant | killed by |
|---|---|
| **W1** window one column narrower (`periods` 639) | T-PICT-W — **measured at Gate 1: differs on all three titles, every flip** (M2) |
| **W2** window one line shorter (`lines` 255) | T-PICT-W — measured: 11,701 / 7,805 / 5,474 differing flips (M2) |
| **W3** first line one later (45, 255 lines) | T-PICT-W — measured: 11,918 / 9,634 / 5,485 (M2) |
| **W4** first column one later (259, 639) | T-PICT-W — measured: every flip (M2) |
| **W5** the vertical test removed (every row gets its columns) | **not killed by T-PICT-W** (an equivalent mutant for the board's picture: `fb_on_line` never reads a row outside the lines); killed by T-WIN (b) (a row outside the lines changes colour) |
| **W6** rows outside the lines not appended (instead of header-only) | T-PICT-W's marker assertions (`vpos` 0 is outside the lines: the marker would be lost) and T-WIN (b) |
| **W7** `end` not clamped to `units` (a short row copies past its length) | T-WIN (b) (the source buffer is poisoned beyond `units`, and the slot compared) |
| **W8** `first > end` not handled (a short row, `end - first` wraps) | T-WIN (b) at `units` 7, 8, 9 with `win_per0` 258 |
| **W9** the window not cleared by `am_machine_present_start` | T-WIN (a) (`win_pers == 0` after a start on a dirty log) |
| **W10** the setter accepts rows pending / during a drain / `periods` over 912 / zero | T-WIN (a) |
| **W11** the setter's `first_line + lines` computed in 16 bits (wraps) | T-WIN (a) at `first_line` 65535 |
| **W12** the board declares the window with a literal that is one column short | **R17 (e) (2)** (P38); T-PICT-W would only see it if the harness used the same literal — the harness uses the constants, so the check is the guard (R-WINDOW-COUPLING) |
| **M-1** a head loop omitted (8-byte or 4-byte tier) | T-MEMCPY (b), the alignment sanitizer — **measured at Gate 1 (M8)**: runtime error, misaligned `am_u64`. Output alone does not kill it (the host allows unaligned access in user space) |
| **M-2** the body's trip count one word too many / too few | T-MEMCPY (guard bytes / reference) |
| **M-3** the tail omitted or one short | T-MEMCPY (lengths not a multiple of the word) — **measured: 22,384 failures** |
| **M-4** the threshold `16u` changed to `8u` | **equivalent**: a head of up to 7 bytes then a body of one word is still correct for `n >= 8 + head`; the `n - i` guard protects. T-MEMCPY passes — declared, not killed |
| **M-5** `may_alias` removed | **not killed by any output** (an optimisation-dependent defect): R19 (2) (P40) |
| **M-6** the tier mask wrong (`x & 3u` selecting the 8-byte tier) | T-MEMCPY (b) — **measured: runtime error, misaligned `am_u64`**; not killed by output alone |
| **M-7** the sub-word cases of an LTO-inlined copy | **declared, not testable on the host**: `freestanding.c` is compiled as its own object by T-MEMCPY, and the board inlines it |
| **M-8** the 4-byte loop's bound `n - i >= 5u` instead of `4u` | **equivalent** (the byte tail finishes the remainder): T-MEMCPY passes — declared, not killed (measured: 0 failures) |

## 7. Gate 4 acceptance (host, on the committed tree)

1. **The Oracle at ε = 0** on the three titles: `releases/R0517_Line_Loop/tests/host/acceptance.sh` — frames and progress ε = 0, the audio hash and count per F line equal to the golden's, two runs identical at every barrier (as R0528's §7 item 1).
2. T-DIFF byte-identical (a)–(c); **T-PICT-W** equal on all three titles, 0 differing flips and rows, and W1–W4 differing; T-WIN, T-MEMCPY pass.
3. `verify` 0 `[FAIL]`; the structural runners of §5; this release's check-mutant runner kills P36–P41 and P43–P44, passes PN3–PN5; the code-mutant runner kills W1–W4, W6–W11 and reports W5, W12, M-4, M-5, M-7, M-8 as declared.
4. `docs/check_citations.py` exit 0 after the final text.
5. **Images:** `r0532-hash`, `r0532-bench` (disk `State of the Art (Spaceballs).adf`) and `r0532-wb` (disk `wbtest.adf`), built from the clean commit, the boot check `tools/check_rpi4_boot_image.sh` **40/0** on each (it includes the no-undefined-symbol and the no-self-call checks, `tools/check_rpi4_boot_image.sh:209-231`, **extended in Gate 3 to the `memcpy.isra.0` family, §2.4 (1a)**); §1.7's image sweep repeated on `r0532-bench`.
6. **Cost on the host:** R0528's `timeit.sh` (called, not copied): the base against the changed exporter, two titles, 2,000 fields, four rounds. Expected: no measurable cost (the window skips 42 % of the colour bytes; Gate 0: −1.2 % to −0.4 %, inside a 4 % spread); **above +1 % is a finding**.
7. The sitting (§9), Francesco's; the freeze (Gate 5) waits for it.

## 8. What stays untouched

See §1.8.

## 9. The board sitting (Francesco's; about 50 minutes, four parts and an optional fifth; four kernels and an optional fifth)

**Owed**, because the remedy's purpose is the board's `ratio`, because `freestanding.c`'s `memcpy` is a primitive every board path uses, and because no automated comparison sees the board's picture. Bare-Metal Target Validation is Francesco's alone. Batchable with R0531's sitting (that release is not touched by this one). The run sheet (in Italian, in `NEXT_BENCH_SITTING.md`, as every sitting's) is written at Gate 4 from this section; what must be observed and the preconditions are fixed here.

**What it can read, and the control.** `r0530-bench` is **no longer a like control** (Francesco, relayed 2026-10-07: "accetto di invalidare r0530-bench"): A1.D4 changes the image's `memcpy`. The comparison is **`r0528-bench` (byte-loop `memcpy`, whole-row copy: `build-r0528-bench-rpi4/kernel8.img`, 891,420 bytes, sha256 `e67a2ebcb9220751…`) against `r0532-bench`**, both started from power-on on *State of the Art* and read at the same `t=` (24 status lines, t = 5–120 s). Part 1 is run on the same day as Part 2; `logs/r0528_P2.log` (the same kernel, from power-on, 2026-10-07) is a second run of `r0528-bench` and gives the run-to-run spread without another capture. `r0530-bench` (unlike) is an optional reference (Part 5) — `logs/r0528_P1.log` already holds an approximate run of it.

**Every sitting's standing preconditions, each with its gesture** (as `NEXT_BENCH_SITTING.md` states them): the **Pico's GP0 (pin 1) to the Pi's GPIO15 (pin 10)**; **common grounds** — Pico pin 3, Pi pin 6 and the adapter's ground wired together (without them the keyboard link has no reference and the console shows garbage); the **adapter's RX on the Pi's GPIO14 (pin 8)** (no console without it); the **Pi powered from its own supply and the Pico from the Pi**; the **keyboard plugged into the Pico before power** (the Pico enumerates it only at its own power-up); each capture opened **before** power-on and kept open to the end of its part, including the power-off: `stty -F /dev/ttyUSB0 115200 raw -echo` then `cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0532_P1.log` (`r0532_P2.log`, `_P3`, `_P4`, `_P5` for the others). **The card, prepared once on the PC before Part 1:** `/aminds/disks/` holds **exactly two disks, both copies** — `State of the Art (Spaceballs).adf` (the name the `-bench` kernels are built with, `-DAMINDS_DISK_IMAGE`) and `wbtest.adf` (a fresh copy of `Wb13_1.adf`, which `r0532-wb` writes into); every other `.adf` is moved into a subfolder first (folders are ignored: no disk of his can be touched). For Part 5 the card needs `wbtest.adf` to be a copy of *State of the Art* instead — a second preparation, which is why Part 5 is last and optional.

**Between the parts (each with its gesture).** (1) Power the Pi off (its supply). (2) Take the SD card out. (3) On the PC: copy the next part's `kernel8.img` over `kernel8.img` on the boot partition (the Gate 4 run sheet gives each path, byte count and sha256), and, after Part 4, **overwrite `wbtest.adf` with a fresh copy of `Wb13_1.adf`** (Part 4 wrote into it). (4) Card back in the Pi. (5) Open the next capture before the supply goes on. The console banner (`r0528-bench … disk=…`, `r0532-bench … disk=…`) is read before anything else; a wrong banner stops the part. **Build provenance (C6):** the Gate 4 run sheet records, for the `r0528-bench` and `r0532-bench` build trees, the output of `git diff --stat <r0528-bench commit> <r0532-bench commit> -- src include` (R0531's drive-model change, if it freezes first, is the likely confounder: the two kernels must differ by R0532 alone, or the run sheet says by what else) and each tree's commit hash.

- **Part 1 — `r0528-bench`, `r0532_P1.log`:** *State of the Art* from power-on, 120 seconds, his look and listen; power off, close the capture.
- **Part 2 — `r0532-bench`, `r0532_P2.log`:** the same, 120 seconds. He looks and listens for what the previous kernel did not do: tearing, a band unlike R0510-A's stationary band, audio gaps or crackle, anything that moves when a long step passes (about one field in twelve), and the picture's edges (nothing outside the window is drawn by the board; nothing should change).
- **Part 3 — `r0532-hash`, `r0532_P3.log`:** `tools/board_compare.sh`, expecting `PASS over n fields` (as R0522's did over 17,702). It compares the board's barrier hash with the host's run and so exercises `memcpy` in the ROM load, Denise and the log on the board.
- **Part 4 — `r0532-wb`, `r0532_P4.log`:** R0530's write-then-reboot repeat as `NEXT_BENCH_SITTING.md` states it: Workbench boots; open a Shell; `makedir df0:A`, wait for the drive light to go off and 10 more seconds, `makedir df0:B`, the same; **power off and on**; Workbench must reach the desktop; `dir df0:` shows **A and B**. It exercises FatFs's sector copies and the storage path through the new `memcpy`, which nothing on the host can.
- **Part 5 (optional, +6 minutes) — `r0530-bench`, `r0532_P5.log`:** *State of the Art* from power-on, 120 seconds, as a reference; recorded as **unlike**.
- **From the captures, read by me:** `ratio` at the same `t=` (30, 60, 90 and 120 s and the 24-line mean and steady-state means, as the R0528 record gave them); `aw:` (`fill_min`, `lead_min_us`, `late`); `fifo_empty_drains`; `max_drain_gap_us`; `max_step_cck`; `vs:`; and `pres_inline` (must be 0) and `pres_peak`.
- **Passing.** Nothing new to see or hear against Part 1; `pres_inline = 0`; `aw:` and `fifo_empty_drains` no worse; Part 3 `PASS`; Part 4 shows A and B. **`ratio`:** R-PRES-COPY's trigger was "one point or more below the control"; the control is now unlike, so the closing text is: `r0532-bench`'s `ratio` is **at or above** `r0528-bench`'s by more than the spread between Part 1 and `logs/r0528_P2.log`, **and** not more than one point below `logs/r0528_P1.log` (the approximate `r0530-bench` control) at the same `t=`. The expected result is a gain over `r0528-bench` of about 1.9 to 2.3 points (the observed 2.2–2.6 less the roughly 0.35 the tiered copy leaves with the window) [inferred, A1 Consequences]. **If the sitting leaves `r0532-bench` one point or more below the control, or not above `r0528-bench` by more than the spread, the next remedy is the unaligned 8-byte form (A1 Alternative 6) — it needs its Arm ARM citations first — and is registered as R-MEMCPY-UNALIGNED.** A `ratio` below `r0528-bench`'s by one point or more, a boot that does not reach the title, a hang in Part 4, or a Part 3 mismatch returns to Gate 3.
- **Part 5's use.** If `r0532-bench` is below Part 1 of the previous sitting (`r0530-bench`) the record says so with the unlike-control caveat; it does not by itself fail the release.

## 10. Limits, stated

The host micro-benchmark and the host user-time are an aarch64 VM, not a Cortex-A72; the board estimate is arithmetic [inferred] until the sitting. The prototype of Gate 1 had `main.c` and `guest.c` unchanged (the window was declared by the harness): the real wiring is Gate 3's and is checked by R17 (e). T-PICT-W models the board's sink with the real `fb_on_line` over a host framebuffer and does not run the governor (R0528 spec §10). The tiered form depends on no fact about `boot.S`, `mmu.c` or the memory type (A1.D4); what the host cannot see is stated in §2.5.

## 11. Gate 3 findings

(Empty: Gate 3 records here where the implementation read this file differently or found it short.)
