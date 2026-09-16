# R0464 — Specification: the disk controller FIFO and the write serializer clock (Gate 1)

**Gate 1 (Manifest §31.3): specifications exist, requirements are clear,
validation criteria are defined.**

- **Design source.** ADR-0031 **Amendment A1, revision 6, RATIFIED
  2026-09-16** (`docs/adr/0031-disk-dma.md`, end of file). This file
  specifies what A1 decides and settles what A1 leaves to Gate 1.
- **Authority.** Where this file and A1 (or ratified ADR-0031) disagree, the
  ADR wins (§11.1), and the disagreement is a defect here.
- **Scope.** The controller only. No drive, no medium, no track: those are
  R0462 (ADR-0061), integrated after this release.
- **Line anchors** in this file are at commit `7468bed9`.

---

## 1. Units and interfaces

Everything lives in the existing translation unit `src/machine/am_chipset.c`
and its header. **No new file, no new module**: the FIFO and the clock are
state and rules inside the ratified disk controller (§15.6).

### 1.1 State added to `am_chipset_t` (A1.2 item 1)

| field | type | meaning |
|---|---|---|
| `dsk_fifo[3]` | `uint16_t` | the queue, oldest first |
| `dsk_fifo_n` | `uint8_t` | 0–3, how many entries are occupied |
| `dsk_wstarted` | `uint8_t` | the write serializer has started |
| `dsk_wser_cck` | `uint8_t` | 0–111, the serializer clock's phase |
| `dsk_wser_run` | `uint8_t` | the clock is running |
| `dsk_wout` | `uint16_t` | the word presented to the drive |
| `dsk_wout_valid` | `uint8_t` | a word is presented |
| `dsk_overflows` | `uint16_t` | C-F1, saturating |
| `dsk_underruns` | `uint16_t` | C-F2, saturating |

- **Retired:** `dsk_datpend` (`am_chipset.h:2016`), with every reference
  dispositioned.
- **Widened:** `dsk_lencnt` from `uint16_t` to `uint32_t`, so LENGTH 0 keeps
  its ratified 65,536-word meaning (A1.2 item 5).
- **Order and layout.** The whole disk block is declared in the order above,
  after the ratified scalars, and asserted with `offsetof` and
  `_Static_assert` beside the `sizeof(am_machine_t)` assertion
  (`src/hal/rpi4/main.c:150`). The ratified block already carries one
  padding byte (`dsk_datpend` at 380, `ser_per` at 382); Gate 3 records the
  new offsets in the same place.
- **Reset.** Every field has its own line in `am_chipset_reset`
  (`am_chipset.c:396-406`'s rule). All reset to 0, including both counters,
  which reset **only** there.
- **No pointer** enters `am_chipset_t` (the standing constraint in its own
  header block).

### 1.2 The drive boundary (A1.2 items 4 and 6)

Three entries. The first is ratified and unchanged in signature; the second
becomes `const`; the third is new.

```c
am_status_t am_chipset_disk_input(am_chipset_t *chipset, uint16_t word);
am_status_t am_chipset_disk_output(const am_chipset_t *chipset,
                                   uint16_t *out_word, int *out_present);
am_status_t am_chipset_disk_write_state(const am_chipset_t *chipset,
                                        int *out_writing, int *out_pending);
```

- **`am_chipset_disk_input`** keeps its ratified contract and adds admission
  (§4.1). Its NULL and `initialized` checks are unchanged.
- **`am_chipset_disk_output`** becomes a **query**: it consumes nothing and
  mutates nothing.
  - `*out_present` = 1 and `*out_word` = `dsk_wout` while
    `dsk_wout_valid` is set;
  - otherwise `*out_present` = 0 and **`*out_word` is untouched**, as
    ratified (`am_chipset.c:3210-3222`).
  - Its header contract is rewritten at Gate 3: the ratified text says the
    drive *takes* the word, which A1 replaces with presenting it for one
    serializer period.
- **`am_chipset_disk_write_state`** reports:
  - `*out_writing` = 1 when (`dsk_active` and DSKLEN bit 14) or
    `dsk_wout_valid`;
  - `*out_pending` = `*out_writing` (A1.2 item 6: no write word can be
    queued while `writing` is 0). Both outputs are mandatory; NULL gives
    `AM_ERROR_INVALID_ARGUMENT`.
- **Both queries take a `const` chipset** and are callable while the drive
  layer holds no other state.

---

## 2. Constraints

1. **Determinism (§4.4).** Integer arithmetic on the master clock only. No
   host time, no randomness.
2. **§16.3.** No drive call mutates `intreq`, `dsk_active`, `dsk_synced` or
   any counter. Every DSKBLK is raised inside `am_chipset_tick`, so
   ADR-0023 D3 gains no derivation point.
3. **ADR-0036 D6/D11.7.** `dma_slot_taken` keeps exactly **one** set site in
   `dsk_tick`, after either a read move or a write fetch, so
   `tests/check_blitter_structure.sh` check (3) still counts four writers
   (`:139-155`).
4. **Order inside `am_chipset_tick`** (A1.2 item 6): the **slot step
   precedes the boundary step**, so a start made by a slot's fetch has its
   first boundary in the same colour clock.
5. **The early returns.** The ratified `dsk_tick` returns early when
   disarmed, suspended, off-slot or with a NULL storage view
   (`am_chipset.c:5503-5513`). Gate 3 restructures it so that **the
   serializer clock and the completion step still run** when the transfer is
   armed in the write direction, without adding a `dma_slot_taken` writer
   and without moving any ratified behaviour.
6. **Bench posture.** With a NULL storage view nothing is fetched, so on a
   write the serializer never starts and `writing` stays 1 while the write
   is armed; on a read, admission stays live and `dsk_overflows` climbs.
7. **M-6 stays the only ungated path.** The serializer-side effects of an
   arriving word (DSKBYT/DATA, `dsk_dat`, WORDEQUAL, DSKSYN) are unchanged
   and ungated (`0031:147-152`).

---

## 3. The read direction (A1.2 item 4)

1. **Admission.** An arriving word enters the FIFO when **all** hold:
   `dsk_active`; the read direction (DSKLEN bit 14 clear); DMACON DMAEN and
   DSKEN both set; the ratified WORDSYNC `accepted` test
   (`am_chipset.c:3147-3152`); and `dsk_lencnt > 0`.
   - With room: push, then `dsk_lencnt--`.
   - Full: `dsk_overflows++` (**C-F1**), and the word is not admitted.
2. **A read slot** at hpos `$07`, `$09`, `$0B` (`AM_CHIPSET_DSK_SLOT0 + 2n`)
   moves the **oldest** queued word to chip RAM, then `dsk_pt += 2` masked
   with `AM_CHIPSET_BPL_PT_MASK`. An empty FIFO leaves the slot open.
3. **Completion.** When a slot empties the FIFO with `dsk_lencnt == 0`:
   raise DSKBLK (`AM_CHIPSET_INT_DSKBLK`), clear `dsk_active` and
   `dsk_synced`.
4. **Suspend (M-11, changed).** While DMAEN or DSKEN is clear, arrivals are
   not admitted and are lost; queued words stay and move when the bits
   return.
5. **The read rate is the drive's.** Words arrive only through
   `am_chipset_disk_input`. What a deselected, stopped or empty drive
   delivers is ADR-0061's (its I-DM5).

---

## 4. The write direction (A1.2 item 6)

1. **A write slot** fetches, under the same DMACON gate, when
   `dsk_lencnt > 0` and the FIFO has room: read the RAM word, set `dsk_dat`
   (as ratified, `am_chipset.c:5524-5525`), push it, `dsk_pt += 2`,
   `dsk_lencnt--`.
2. **The start.** After a fetch, the serializer starts when the FIFO holds
   **three** words, or holds **every remaining word** (`dsk_lencnt == 0` and
   the count > 0). Then `dsk_wstarted = 1`.
3. **The clock.**
   - A start that finds the clock **stopped** starts it with a boundary at
     that instant (`dsk_wser_run = 1`, `dsk_wser_cck = 0`).
   - A start that finds it **running** leaves the phase alone.
   - Arming alone never starts it.
   - It continues while (`dsk_active` and the write direction) or
     `dsk_wout_valid`; otherwise it stops (`dsk_wser_run = 0`).
   - The period is **112 CCK** (§6, C-F3).
4. **At each boundary**, in this order:
   1. `dsk_wout_valid = 0` — the presented word has finished.
   2. **Completion:** if `dsk_active`, the write direction and
      `dsk_wstarted` hold, the FIFO is empty and `dsk_lencnt == 0`: raise
      DSKBLK, clear `dsk_active` and `dsk_synced`. Not gated by DMACON.
   3. **Otherwise the take**, only when `dsk_active`, the write direction,
      the DMACON gate and `dsk_wstarted` all hold:
      - a queued word: pop the oldest into `dsk_wout`, `dsk_wout_valid = 1`;
      - an empty FIFO with `dsk_lencnt > 0`: present nothing,
        `dsk_underruns++` (**C-F2**).

      If any condition fails, the boundary presents nothing and counts
      nothing.
5. **Arming and disarming** (A1.2 item 3). At every arming (DSKLEN bit 15
   set with the previous write's bit 15 set, `am_chipset.c:2038-2042`) and
   at every bit-15-clear write (`:2043-2046`): `dsk_fifo_n = 0`,
   `dsk_wstarted = 0`, the counter is re-latched as ratified. **Not
   touched:** `dsk_synced`, `dsk_wout`, `dsk_wout_valid` and the clock — a
   presented word finishes its period.
6. **LENGTH 0** latches `dsk_lencnt = 65536` in both directions; every
   `> 0` test then gives the ratified count.
7. **`dsk_dat`** is written at the fetch, by an arriving word, and by a CPU
   write to DSKDAT `$026` (`:2058`) — the ratified sites, unchanged. The
   take does not touch it. During writes it leads the presented word by up
   to three, which DSKDATR (CC-27) and WORDEQUAL (M-8) follow.

---

## 5. Observables

- **DSKBYTR** composes as ratified. DMAON keeps its three-way rule.
- **A write slot is open to the blitter** when the FIFO is full or nothing
  remains to fetch (ADR-0036 D6's consequence, not an amendment).
- **The counters** saturate at `0xFFFF` and are visible only to tests.

---

## 6. Rates and their sources

- **Serializer period:** ADKCON FAST's 2 µs bit cell
  (`releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt:433-435`),
  quantised at 7 CCK per cell (G2b, ADR-0060 S6) = **112 CCK per word**.
- **ADKCON FAST = 0** (4 µs, GCR) is **not modelled**: the serializer runs
  at 112 CCK whatever FAST holds (**C-F3**).
- **The drive's word period must equal it** (ADR-0061's invariant); at 111
  CCK words duplicate and at 113 CCK they drop.

---

## 7. Tests

### 7.1 Targets

- **`test_disk_fifo`** — `tests/machine/test_disk_fifo.c`, declared with
  `add_executable` and run from the `verify` target like every other suite
  (`CMakeLists.txt`, the `add_custom_target(verify …)` list). Budget: the
  `verify` matrix below, **≈ 43 s** on the development host, measured and
  recorded at Gate 3 against the 60 s budget A1.5 sets.
- **`test_disk_fifo_full`** — the same source with
  `-DAM_DISK_FIFO_FULL_MATRIX`, declared but **not** in `verify`, run at
  Gate 4.

### 7.2 The oracle

An event model of A1's rules lives in the test source, reporting per case;
the unit under test must match it case by case. The analysis sweeps
(`docs/analysis/fifo_rule_sweep_rev4.c`, `fifo_rule_sweep_rev5.c`) stay the
record and are not test code.

### 7.3 The `verify` matrix (A1.5, pre-declared)

| part | grid | cases | cost |
|---|---|---|---|
| PAL at 112 CCK | every arming CCK over **one line (227)** × every phase (112) × lengths 1–3 and 12 × both same-CCK orders × both directions | ≈ 4.1×10⁵ | ≈ 14 s |
| PAL 100/120 and NTSC (both parities) 100/112/120 | every seventh arming CCK and phase; **writes only at 112 CCK** (C-F3), reads at every listed period | ≈ 1.0×10⁵ | ≈ 4 s |
| lengths 4–7 | PAL 112 CCK, every seventh arming CCK and phase | ≈ 1.7×10⁴ | ≈ 0.6 s |
| write re-armed while active | 33 arming CCKs × 24 offsets × 16 phases × 3 lengths × 2 orders | ≈ 7.6×10⁴ | ≈ 5 s |
| disarm, then arm a write | 33 × 6 offsets × 8 gaps × 16 × 3 × 2 | **1.5×10⁵** | ≈ 10 s |

**Why PAL sweeps 227 and not 454** (Gate 3's finding): on PAL every line is
227 CCK, so arming at X and at X + 227 is the same configuration. A1.5's
"over one line pair" doubles the work without adding a case. NTSC keeps 454,
because its lines alternate 228/227 and the two halves differ.

**The disarm-then-arm row is 1.5×10⁵, not the ≈ 7.6×10⁴ A1.5 states** — its
own enumeration multiplies to 152,064. A1 is ratified text, so the figure
stands there and is corrected here, with an erratum recorded for A1's Gate 5.
Neither correction changes a rule or a case.

If Gate 3 measures over budget, cases leave `verify` in this order, each
move recorded: NTSC, then PAL 100/120, then lengths 4–7. **PAL 112 and the
re-arm scenarios never leave.**

### 7.4 Cases

- **Read:** with and without WORDSYNC; resync mid-read; re-arming without
  `$4000`; LENGTH 0 counting 65,536 words. Every admitted word reaches RAM
  in order; peak occupancy ≤ 3; `dsk_overflows` = 0; DSKBLK at the slot that
  moves the last word.
- **Write:** words taken in order; `dsk_underruns` = 0 in every unsuspended
  case; DSKBLK at the boundary after the last take; **a write with no drive
  call at all still completes**; a bench drive sampling
  `am_chipset_disk_output` every 112 CCK at every phase stores each word
  once, contiguously (outside re-arms) and before DSKBLK.
- **The clock:** a start that finds it running keeps the phase (no presented
  word lost); a write re-armed as a read stops it after the presented word;
  `writing` and `pending` at every stage (armed before the start, running,
  last word presented, after DSKBLK).
- **Re-arm and disarm:** queued words discarded; the presented word
  finishing; the pre-start gap that follows a re-arm (ADR-0061 decides what
  the drive does with it).
- **Suspend:** DMACON windows across the slot grid, with the oracle
  predicting each counter's sign.
- **Arming during a suspend.**
- **Serializer unchanged:** DSKBYT, WORDEQUAL and DSKSYN identical with the
  FIFO full, empty and idle; `dsk_dat` at its three ratified sites.
- **Blitter:** a write slot with a full FIFO is open; check (3) still counts
  four writers.
- **State:** every new field resets; a two-machine `memcmp`; counter
  saturation; the `offsetof` assertions.

### 7.5 The ratified suite, re-derived by behaviour

`tests/machine/test_disk_dma.c` groups 3 (`:820`), 6 (`:1070`, whose harness
drains the output at every fetch, `:381-393`), **7** (decision 5's bug 1
delivery, found at Gate 3: A1 changes the instant, so its assertion is
re-derived too) and 9 (`:1274`, whose resume assertion `:1341-1344` changes
with M-11 — under A1 **both** suspended arrivals are lost, not only the
first). Group 3 needs no change. Every changed assertion is listed with its
reason at Gate 3.

*(A1.5 lists groups 3, 6 and 9; group 7 is this file's Gate 1 addition, found
when Gate 3 re-derived by behaviour. It weakens no assertion: it follows a
behaviour A1 changes.)*

---

## 8. Validation criteria

1. **Host, `verify`-registered:** §7.3 and §7.4 pass; the ratified suite
   passes re-derived; the three structure checks pass; the `verify` cost is
   measured and recorded.
2. **`test_disk_fifo_full`** passes at Gate 4 over the full period grid.
3. **Integration (after R0462):** Kickstart 1.3 reads and writes a
   synthesised track through the drive layer with no lost word. This
   release does not run it.
4. **No board step of its own.** R0464 changes no image behaviour until a
   drive exists.

---

## 9. Register (moves to the milestone state file at Gate 5)

| item | class | owner | trigger |
|---|---|---|---|
| Serializer start rule and keep-phase clock | conventions (this model's) | Platform Input | a write failure traced to the start instant or a re-arm; hardware evidence |
| Write DSKBLK one period after the last take | convention (WinUAE at the take; vAmiga at the fetch) | Platform Input | a trackdisk write failure traced to it |
| Completion not gated by DMACON | convention | Platform Input | software suspending during the last word and expecting DSKBLK to wait |
| C-F1, C-F2 | disclosures | Platform Input | a counter > 0 without a DMACON suspend covering a slot, at ≥ 76 CCK per word |
| C-F3: ADKCON FAST = 0 not modelled | convention | Platform Input | software writing with FAST = 0 |
| M-11 changed; the stale-word change; re-arm discards | changed behaviours | Platform Input | software relying on the ratified behaviour |
| A re-arm's pre-start gap leaves disk positions unwritten | disclosure | R0462 | a guest re-arm mid-track losing a sector |
| The serializer period equals the drive's word period | invariant | R0464 / R0462 | any change to either figure |
| `verify` cost measured at Gate 3 (budget 60 s) | owed | R0464 Gate 3 | a measured run over budget |
| Disk block layout asserted with `offsetof` | owed | R0464 Gate 3 | Gate 3 |
