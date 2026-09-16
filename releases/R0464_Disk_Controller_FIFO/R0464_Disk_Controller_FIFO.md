# R0464 — The disk controller FIFO: Paula holds words between the serializer and the DMA slots

**OPENED 2026-09-15** under Manifest §28.3: *"a validated machine behavior
changes"*. It follows Francesco's standing ruling of 2026-09-10: such a
change gets its own release and is never bundled into a release opened for
another objective. R0450 is the precedent.

**Why it exists.** ADR-0061's blind Gate 2 attempt 1 (`releases/R0462_Drive_And_Medium/docs/gate2_review_attempt1.md`,
**B-4**) found that ADR-0061 amended ratified ADR-0031's validated
controller from inside R0462. This release takes that amendment out.

## What was found, and how

**The defect.** The shipped controller (R0416, ADR-0031) cannot sustain a
drive's word rate.
- It overwrites a one-word buffer when a word arrives before the previous
  one has moved (`am_chipset.c:3155-3161`, convention CC-26).
- It moves words only at the three disk DMA slots, hpos `$07`/`$09`/`$0B`
  (`am_chipset.c:5506-5510`), on a 227/228-CCK line.
- At the admitted rate of one word per 112 CCK (ADR-0060 S6, G2b), a script
  of those rules loses **48.9 % of read words and 65.5 % of write words**.

**Gate 0 already exists.** It is R0462's Gate 0 addendum 2
(`releases/R0462_Drive_And_Medium/docs/research_gate0.md:448-510`, evidence
`releases/R0462_Drive_And_Medium/docs/sources/paula_disk_data_path_g5.txt`).

- **Primary sources.** They entail that Paula holds **at least two words**
  and that **flow control is Paula's**: 2 µs cells, three disk slots per
  line, no drive handshake, and DMAL as the request line to Agnus (that
  Paula drives it, and that the internal drive also lacks a handshake, are
  inferences).
- **Emulator evidence (hypothesis grade, ADR-0027 A1.6(2)).** WinUAE and
  vAmiga both model a **three-word FIFO**.
- **Dissents recorded:** request sampling, overflow policy, and the
  write-side DSKBLK instant.

**FROZEN 2026-09-16.** Opened, researched, reviewed five times blind,
ratified, specified, implemented, host-checked and Gate 4-measured; it needs
no board step of its own, because it changes no image behaviour until a drive
exists (R0462).

## Status at freeze

| gate | outcome |
|---|---|
| 0 — research | `docs/research_gate0.md` with supersession notes; evidence `docs/sources/fifo_rules_emulators.txt` (six sections, every emulator line re-hashed at its pin) |
| 1 — specification | `specs/disk_controller_fifo.md`, amended after Gate 3's three findings |
| 2 — review | five blind Opus passes: FAIL, FAIL, PASS WITH CONDITIONS, FAIL, PASS WITH CONDITIONS. All conditions applied; history in `docs/adr_history.md` |
| ratification | Francesco, 2026-09-16, *"Ratifico A1 rev 6"* |
| 3 — implementation | the FIFO, the controller-clocked serializer and the two queries; `tests/machine/test_disk_fifo.c` (68 checks, its own oracle) in `verify` at **43.2 s of the 60 s budget with nothing cut**; R0416's suite re-derived with no assertion weakened; `verify` 29,102 PASS / 0 FAIL |
| 4 — acceptance | `docs/gate4_full_matrix.txt`: **6,607,216 cases** over 100–120 CCK per word on both line models, matched case by case, no counter moving |
| 5 — freeze | this block; the Register rows move to `PLATFORM_INPUT_MILESTONE_STATE.md`; A1's history moves to `docs/adr_history.md`, which carries the two Gate 5 annotations |
| board | none of its own; the hardware evidence arrives with R0462, and that run is Francesco's alone |

## History (2026-09-15)

**Gate 0 COMPLETE** (`docs/research_gate0.md`). **ADR-0031 Amendment A1, revision 6**
(`docs/adr/0031-disk-dma.md`, end of file). Gate 2:
- attempt 1 FAIL (four blockers);
- attempt 2 FAIL on one narrow evidence blocker, with the rules confirmed
  sound by an independent model;
- attempt 3 PASS WITH CONDITIONS on revision 3.

**Revision 4 changes a rule, so it is re-reviewed.** ADR-0061's Gate 2
attempt 2 (B-1) showed that revision 3 let the drive's word boundary clock
the write serializer, so a write armed with DF0 deselected, stopped or empty
never completed. Revision 4 gives the controller its own serializer clock and
answers attempt 3's conditions. Its sweep is
`docs/analysis/fifo_rule_sweep_rev4.c`. Attempt 4 FAIL (a false WinUAE citation; the clock's phase at a re-arm; the matrix budget) → revision 5 (keep-phase clock, re-arm sweep `fifo_rule_sweep_rev5.c`). **Attempt 5 PASS WITH CONDITIONS** (text and test plan only) → revision 6 applies them. **RATIFIED by Francesco 2026-09-16** ("Ratifico A1 rev 6"), after ADR-0061's attempt 5 raised no A1 point. **Gate 1 CLOSED 2026-09-16** (`specs/disk_controller_fifo.md`: the state and its layout, the boundary's three entries with `am_chipset_disk_output` as a query, the read and write rules, the clock's phase and run conditions, the order inside the tick, the pre-declared `verify` matrix of ≈ 43 s with its cut order, and the two test targets). **Gate 3 CLOSED 2026-09-16** (Opus, rule 13) — see *Gate 3* below: the
implementation, `tests/machine/test_disk_fifo.c` with its oracle and two
targets, the re-derived R0416 suite, and the measured `verify` cost
(**43.2 s inside `verify`, 35.7 s standalone, of 60**) with **the whole
pre-declared matrix running and nothing cut**. **Gate 4 PASSED 2026-09-16** (`docs/gate4_full_matrix.txt`, run by the main session from a fresh build of `dd5cc236`, outside `verify` as §7.1 requires): `test_disk_fifo_full` exit 0, ALL TESTS PASSED, zero `[FAIL]`; **6,607,216 cases** over the full period grid (100–120 CCK per word, both line models, every arming CCK and phase) matched the oracle case by case, with no counter moving anywhere; 194.1 s for that part and 235.6 s for the whole suite. **Next: Gate 5** (freeze), integrated
before R0462.

**Erratum owed at Gate 5** (found at Gate 3, 2026-09-16): A1.5's
disarm-then-arm row says ≈ 7.6×10⁴ cases where its own enumeration
(33 × 6 × 8 × 16 × 3 × 2) gives **152,064**. A totals-only slip: no rule and
no case changes. The Gate 1 specification carries the corrected figure, and
A1's Gate 5 annotation carries the erratum.

**Owed at Gate 5** (from ADR-0061's Gate 2 attempt 6 sweep): A1's steady-state
paragraphs state contiguity unqualified, while its own Register row discloses
the re-arm gaps. The Gate 5 annotation carries ADR-0061's qualifier, so the
two documents do not read differently in isolation.

## What Gate 0 owed (answered in `docs/research_gate0.md`)

These come from ADR-0061 Gate 2 attempt 1: **B-1, B-2, B-5, C-7**. Each needs
a **Gate 0 addendum** that reads the emulators' rules at their pins, before
the design is written:

1. **Admission.** Which words enter the FIFO:
   - WinUAE pushes only while DMA is enabled, a read is armed and length
     remains (`disk.cpp:4150`, `:4165-4169`);
   - vAmiga pushes ungated and drops the oldest (`DiskController.cpp:249`).

   **Constraint:** ratified ADR-0031 M-6 keeps DSKBYTR, WORDEQUAL and DSKSYN
   ungated (`0031:147-152`). That must stay true of the serializer.
2. **Clear points:**
   - WinUAE clears at `DISK_start` (`:4454-4457`), except on a **read** re-arm
     while active (`:4699-4704`);
   - vAmiga clears at every arm (`DiskControllerRegs.cpp:56`, `:76`, `:85`,
     `:91`) and at the sync that starts a read (`DiskController.cpp:321`).
3. **Where the length counter decrements:** at the push (WinUAE) or at the
   slot (vAmiga), on each side.
4. **Write-side serializer start.** WinUAE starts only after the first push
   (`fifo_filled`, `disk.cpp:3962`, `:5015`, `:4457`); vAmiga's `writeByte`
   does nothing on an empty FIFO (`DiskController.cpp:335-347`). Also the
   fetch cap by remaining length (`disk.cpp:5045-5049`), and the ordering of
   `dsk_active` and DSKBLK.
5. **Interaction with ADR-0036 D6.** A write slot with a full FIFO no longer
   sets `dma_slot_taken`, which the blitter can observe
   (`0036:560-572`).
6. **`dsk_dat`'s update point** under the FIFO: CC-27's DSKDATR read-back,
   and M-8's WORDEQUAL.
7. **The R0416 tests** that assume the one-word buffer: a repository sweep
   for `dsk_datpend` and `dsk_dat`, with a disposition for each.

## Scope

- **The controller FIFO** inside `am_chipset_t`, behind the existing drive
  boundary (`am_chipset_disk_input` / `am_chipset_disk_output`, ADR-0031
  D2), plus the query `am_chipset_disk_write_state`.
- **The controller's own write serializer clock**, so a write completes
  whatever the drive does.
- **An amendment to ADR-0031** (decisions 1–4 and 8, CC-26 and M-11), in the form
  ADR-0036 Amendment A1 used, with dissents recorded against CC-27 and
  decision 5's bug 2.
- **The re-derived R0416 controller tests**, plus new host tests that inject
  words at 100–120 CCK per word with no drive layer. The bench posture from
  ADR-0031 is used.

## What it does NOT do

- **No drive, medium, track synthesis or index.** Those are R0462.
- **No change** to WORDSYNC's sync rules, arming, DSKSYN or the
  suspend-on-DMACON-clear decision, except where the FIFO forces a stated
  restatement.

## Dependencies

- **R0462 depends on this release.** Its drive feeds the FIFO. ADR-0061
  keeps only the drive's use of the seam.
- **Integration order.** R0464 is integrated before R0462
  (`CONCURRENT_RELEASE_PROTOCOL.md`).

## Model

Opus, per rule 13: genuinely new controller state in a ratified mechanism.

## Objective

The disk controller moves every word a drive delivers at the real rate, in
both directions, with no loss and no stale word in any transfer that is not
suspended by DMACON or re-armed mid-way (those cases are disclosed and
counted). A write completes whatever the drive does. This is shown on the
host by bench injection at 100–120 CCK per word, and then by Kickstart 1.3
reading and writing synthesised tracks through R0462.

## Gate 3 — acceptance tests and implementation (2026-09-16)

**The acceptance tests were defined before the implementation was declared
complete** (Manifest §5.1, §5.5), and they are **host-side only**.
**Bare-Metal Target Validation was NOT performed and was not simulated**: it
is Francesco's alone. What this release will eventually owe on hardware is
stated at the end of this section.

### Files changed

| file | what changed |
|---|---|
| `include/aminds/am_chipset.h` | the nine new fields in the specification's table order, `dsk_datpend` retired, `dsk_lencnt` widened to `uint32_t`, and the drive-boundary contract rewritten where A1 made it false (`am_chipset_disk_output` is a `const` query; `am_chipset_disk_write_state` declared) |
| `src/machine/am_chipset.c` | reset lines for every new field; the DSKLEN write path (LENGTH 0 latched as 65,536, the queue and the start flag cleared at every arming and disarm); admission in `am_chipset_disk_input`; `am_chipset_disk_output` as a query and the new `am_chipset_disk_write_state`; `dsk_tick` restructured into a slot step and a serializer boundary step, with the new `dsk_serializer_boundary` |
| `src/hal/rpi4/main.c` | `sizeof(am_machine_t)` 1,320,176 → **1,320,200**, plus the `offsetof` assertions for all eighteen disk fields and `ser_per` |
| `src/hal/rpi4/mmu.h` | the same figure, where the file states it in prose |
| `tests/machine/test_disk_fifo.c` | **new** — the oracle, the named cases and the matrix |
| `tests/machine/test_disk_dma.c` | groups 6, 7 and 9 re-derived by behaviour (below) |
| `CMakeLists.txt` | `test_disk_fifo` (in `verify`, in `add_test`, in the acceptance `DEPENDS` list) and `test_disk_fifo_full` (declared and built, **not** run by `verify`) |

**Layout, measured not predicted.** The ratified block ran 364–380 with one
padding byte before `ser_per` at 382; it now runs 364–401, `ser_per` at 402.
Two holes are recorded rather than removed — 374–375 (`uint32_t dsk_lencnt`
after three `uint16_t` registers) and 397 (`uint16_t dsk_overflows` after
`dsk_wout_valid`) — because the fields are declared in the order the ADR's
own table gives them, which the specification makes binding.

### The new suite

`test_disk_fifo` — **68 checks, 0 failures**. Nine named-case groups (the
beam-model agreement the oracle depends on, read, LENGTH 0 and a full
track, write, the serializer clock, suspend, the unchanged serializer path,
the blitter's open slot, state and determinism) and five matrix parts.
**About 686,000 cases are compared against the oracle**, each one on every
word moved or stored with its colour clock, the DSKBLK instant, both
counters, the peak occupancy and the final armed state.

The oracle is an event model of A1's rules written in the test source from
the ADR's text. It generates its own line model, and
`test_beam_model_agreement` asserts that this model reproduces the
machine's own `hpos` and `long_line` for two whole frames on both
standards — the one thing the oracle takes as given, asserted rather than
assumed.

### The measured `verify` cost (A1.5's 60 s budget, Gate 3's obligation)

**35.69 s standalone, 43.20 s inside `verify`, and NOTHING WAS CUT** — the
whole pre-declared matrix runs, NTSC included. The suite prints the figure
itself on every run, so it cannot age into a quoted number. The two figures
are both reported because they differ by more than measurement noise
usually does on this host (the in-`verify` run follows some 39,000 lines of
other suites); the budget is met either way, and no cause is asserted for
the difference beyond that.

| part | cases | cost (standalone) |
|---|---|---|
| the named cases | — | 0.22 s |
| PAL at 112 CCK | 406,784 | 15.64 s |
| PAL at 100 and 120 CCK | 8,712 | 0.32 s |
| NTSC, both line parities | 33,800 | 1.45 s |
| lengths 4–7 | 8,448 | 0.38 s |
| the re-arm scenarios | 76,032 + 152,064 | 17.69 s |

**How it got there.** Gate 3's first measurement was **80.40 s**, and it
cut NTSC — the first cut the specification's order licenses. That cut is
**restored**: the real cause was that the PAL grids enumerated a whole LINE
PAIR, and on PAL a case armed at X and one armed at X + 227 are the *same
configuration* (every PAL line is 227 CCK, and the drive's phase is
relative to the arming instant). Francesco accepted the finding and amended
the Gate 1 specification's PAL rows to **227 arming colour clocks**; NTSC
keeps its 227 + 228 pair, because its lines alternate and the two halves
genuinely differ. Halving the PAL grids costs no coverage and paid for NTSC
several times over.

**The disarm-then-arm row runs its full enumeration**, 33 × 6 × 8 × 16 × 3
× 2 = **152,064 cases**, which is what its grid multiplies to; the
specification now states that figure. A1's own ≈ 7.6 × 10⁴ is ratified text
and stands, with an erratum recorded for its Gate 5.

For the record, the host runs a colour clock in **37.6 ns** where A1.5
assumed 34.5 ns.

### The ratified suite, re-derived by behaviour

Every changed assertion, with its reason. **Nothing was weakened to pass**:
each one is a behaviour A1 changes explicitly.

| group | assertion | why it changed |
|---|---|---|
| 6 | "each word reached `am_chipset_disk_output` word-exact and in order" | Delivery is no longer at the slot. The ratified harness drained the boundary at every fetch, and that drain *was* the delivery; under A1.2 item 6 the controller shifts words out on its own 112-CCK clock. Re-derived by sampling the boundary every colour clock on a fresh run of the same four words — **same claim, same words, same order** |
| 6 | "DSKBLK fires at lencnt 0 in the write direction too" | A1.2 item 6 / A1.8 item 4: write DSKBLK is **one serializer period (112 CCK) after the last take**, not in the slot's own colour clock. Asserted as exactly 112 CCK from the take, with the last word still presented in the colour clock before DSKBLK |
| 6 | the per-slot address and grid assertion | Kept; its *message* re-derived — a write slot now **fetches into the FIFO**, capped by the room in it and the remaining length. Addresses, order and grid unchanged |
| 7 | bug 1's "the model delivers the last word WHOLE" | Same cause as group 6's: the disclosure must be asserted where the data actually leaves, because **A1 changes the instant of decision 5's bug 1 delivery**. Gate 3 found this group needed re-deriving and reported it; **§7.5 now lists group 7** as the Gate 1 specification's own addition, with that reason |
| 9 | "the word it resumes with is the last one that arrived" | **M-11 changed.** Arrivals during a suspend are no longer admitted, so *nothing* resumes: both are lost, where the ratified buffer kept the last. The assertion now states that, plus a new one that the working counter still stands at three because a read counts its length at admission |
| 9 | "the resumed transfer continues mid-stream without re-syncing" | Still true, re-derived to the new mechanism: the first word admitted after the bits return is moved, and `dsk_synced` still survives |
| 9 | the `dsk_dat == 0x3030` message (CC-26) | The assertion passed, but its stated claim had gone false — CC-26's one-word overrun is retired with the buffer it described. Re-derived: `dsk_dat` holds the last arrival (M-6, ungated, unchanged) while **neither** word was admitted |
| 9 | "the memcmp covers all TEN new disk fields" | Now **eighteen** |

**Group 3 (read DMA) needs no change at all** — every one of its assertions
still holds unmodified, and §7.5 now says so.

### Test-authoring bugs found and fixed (recorded, not silently corrected)

1. **The oracle sampled state that nothing can observe.** It took the FIFO's
   occupancy *between* the slot step and the serializer boundary, where a
   write's queue momentarily holds three words — both steps run inside one
   colour clock, so no caller can ever see it. 813,568 cases "mismatched" on
   the peak alone. The three sampling points are now the three instants a
   drive layer actually has.
2. **A wrong assertion of mine about DSKBLK.** It measured the period from
   the *drive's sample instant* rather than from the take; a bench drive's
   boundary falls anywhere inside the presentation, so the distance is
   anything up to a period. Rewritten to measure from the take.
3. **The blitter scenario was too short.** Two lines never reach a slot with
   nothing left to fetch. Extended to eight, and split into the two distinct
   reasons a write slot declines (a full queue; a spent length).
4. **The re-arm grid**, above.

### Findings against the specification and A1 — all three ACCEPTED and APPLIED

Gate 3 raised three; Francesco accepted all three and amended the Gate 1
specification, and this section records what changed as a result.

- **§7.5's list was incomplete.** It named groups 3, 6 and 9. Group 3 needed
  nothing; **group 7's write case did**, because it shares the ratified
  per-slot drain and A1 moves the instant at which decision 5's bug 1
  delivery happens. **§7.5 now lists group 7**, with that reason, and states
  that group 3 needs no change.
- **PAL sweeps one line, not a line pair.** The PAL grids enumerated 454
  arming colour clocks where 227 is the whole configuration space: on PAL a
  case armed at X and one armed at X + 227 are identical. **The
  specification's PAL rows now read 227** (PAL 112: ≈ 4.1 × 10⁵ cases,
  ≈ 14 s), with the reason stated. **NTSC keeps 454**, because its lines
  alternate 228/227 and the two halves genuinely differ. This is what let
  the NTSC cut be **restored**.
- **The disarm-then-arm row is 152,064 cases**, not ≈ 7.6 × 10⁴: its own
  enumeration (33 × 6 × 8 × 16 × 3 × 2) multiplies to that, and the
  specification now says so with a cost of ≈ 10 s. **A1's figure is ratified
  text and stays**, with an erratum recorded for A1's Gate 5. The full
  enumeration is what runs.

### Verification

- **Host, fresh build directory:** `cmake -S . -B … && cmake --build … -j4
  && cmake --build … --target verify` → **exit 0, zero `[FAIL]` lines across
  the whole run, no suite reporting a failure** (17 suites report ALL TESTS
  PASSED). `test_disk_fifo`: **68 checks**, *"ALL TESTS PASSED"*, with
  *"[cost] THE WHOLE SUITE: 43.20 s (A1.5's `verify` budget is 60 s)"* —
  35.69 s standalone. `test_disk_dma` (re-derived): *"ALL TESTS PASSED"*,
  **with no assertion weakened**: every changed one is a behaviour A1
  changes explicitly, and group 3 is untouched.
- **Structural checks:** `check_blitter_structure.sh` **passes all seven**,
  including check (3) — `dma_slot_taken` still has **exactly four** writers
  in exactly four functions, so ADR-0036 D11.7 is not amended.
  `check_bus_discipline.sh`, `check_disk_sense_structure.sh` and
  `check_denise_structure.sh` all exit 0.
- **Pi 4, fresh build directory:** builds clean. **`kernel8.img` sha256
  CHANGED**, `726c74d5…eb4d` → `8cbab743a9263c1c3c0b96ac6b43f623c6cb2ab3e45f1da4c2386c54bbf8dcbd`.
  **That is expected and is explained, not explained away:** the image links
  the machine model, and this release changes both its size (`am_chipset_t`
  9,216 → 9,240, the machine 1,320,176 → 1,320,200, which moves `g_machine`
  in BSS) and its code (`dsk_tick` restructured, the serializer boundary
  added, admission added). `main.c`'s new assertions are compile-time only
  and contribute no code. The four `freestanding.c` `-Wstringop-overflow`
  warnings are **present identically in the pre-change baseline build** and
  are not this release's.
  - **The specification-amendment pass left the image byte-identical**, at
    `8cbab743…dcbd`, as it should have: it changed only `test_disk_fifo.c`
    and this document, and neither reaches `kernel8.img`. Stated because a
    test-only change that *did* move the image would mean something was
    wrong with the build, not with the test.

### What Bare-Metal Target Validation this release will eventually need

**None of its own, and that is the specification's own §8.4:** R0464 changes
no image behaviour until a drive exists, so there is nothing a board run
could show that the host run does not. The hardware evidence this work is
ultimately answerable to arrives with **R0462**: Kickstart 1.3 reading a
synthesised track and writing one back through the drive layer, on the
Pi 4, with no lost word — **Francesco's run, and his alone**. The image
hash above is recorded so that run starts from a known artefact.
