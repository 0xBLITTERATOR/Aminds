# R0410 host validation

Gate 3 (Acceptance Test Definition + Implementation), run on Opus via
`gate-new-mechanism-implementation` per the Gate Model Policy's rule 13
— the escalation ADR-0026's own header records ("Gate 3 on Opus per rule
13 — the bus API changes shape and the hottest loop gains real work"),
decided at Gate 0 and carried by all four Gate 2 attempts.

**Model and effort, stated per rule 14's no-silent-escalation
discipline, read from the settings actually in force rather than
assumed.** The repository's `.claude/settings.json` carries a
`permissions` block and **no model key and no effort key** — the Machine
Timing design-phase pin closed on 2026-08-24 and its removal is
recorded in `CLAUDE.md`. The user-level `~/.claude/settings.json`
carries `"model": "claude-fable-5[1m]"` and `"effortLevel": "xhigh"`,
which govern *session* selection; a subagent's own frontmatter takes
precedence over both, and this subagent's frontmatter is `model: opus`.
So the step was **configured to run on Opus**, which is what rule 13
asks for, and it did. No fallback was observable in this session; a
session-level fallback only Francesco can see remains his to flag.

**Host-Side Automated Validation only.** Bare-Metal Target Validation
was NOT performed, NOT simulated, and is NOT claimed anywhere in this
release. See §9 for what it will eventually have to cover — that step
is Francesco's alone.

Acceptance tests were written **before** the implementation existed
(Manifest §5.1/§5.5): `tests/machine/test_bitplane_dma.c` was authored
in full against `../specs/bitplane_dma_implementation.md` (S-1…S-8) and
the design's §7 — all ten groups — and written to disk before the
twenty-five register selects, the eleven new chipset fields,
`am_chipset_bitplane_claims`, the threaded `storage` argument or the
trace record's `steal_wait` field existed. It did not compile until the
implementation caught up with it, which is the point.

**Nothing is committed and nothing is frozen.** Gate 5 remains a
separate, explicit step and is not this Gate's to take.

---

## 1. Build and verify

```
cmake --build build --target verify      ->  exit 0
ctest (build/)                           ->  127/127 passed
```

| | before R0410 | after R0410 | delta |
|---|---|---|---|
| `verify` `[PASS]` lines | **26,151** | **26,299** | **+148** |
| `verify` `[FAIL]` lines | 0 | **0** | 0 |
| suites reporting a failure | none | **none** | — |

The "before" figure is **measured, not inherited** (S-8): the pristine
tree — working tree clean, no edit made — was run through the same
`verify` target first and gave **26,151 / 0**, which is exactly the
figure `CUSTOM_CHIPSET_MILESTONE_STATE.md` §4 carries for R0409.

The delta decomposes exactly, with nothing unaccounted for:

| source | checks |
|---|---|
| `test_bitplane_dma` (new suite, ten groups) | **+146** |
| `check_bus_discipline.sh`'s new THIRD check (two participant TUs, one `[PASS]` line each) | **+2** |
| every other suite and script | **0** |
| **total** | **+148** |

26,151 + 148 = 26,299.

Release-mode compilation was checked separately for every changed
translation unit — the four production files, the new suite and the nine
mechanically-threaded suites — at
`-std=c17 -O2 -Wall -Wextra -Werror -Wframe-larger-than=4500000`: all
fourteen clean. R0364 exists because a warning that appeared only in
Release went unnoticed while `verify` — a Debug build — stayed green.

No performance bench this release, and the reason is stated rather than
omitted. The per-CCK cost this release adds to a machine with bitplane
DMA **off** is three scalar tests and an early return (`bpl_tick`'s
quiet-clock guard: the enable AND, the BPU range, and `bpl_fetched`);
the cost it adds to the arbiter's denial loop is **one scalar read**.
ADR-0026 D3 schedules the per-CCK delta as a **Gate 4** measurement,
which is where it belongs — a host measurement of three predictable
branches would be noise.

## 2. The casualty sweep, executed against THIS implementation

The R0408/R0409 discipline, and S-8's requirement: the sweep is **run**
against this implementation, not asserted, and **attributed**.

Method: the two full `verify` logs (pristine baseline and final) were
segmented by their own `Running …` banner lines and the `[PASS]` count
of every segment compared. **Exactly two segments differ**, and both
differ by construction:

| segment | before | after | attribution |
|---|---|---|---|
| `Custom Chipset - bitplane DMA …` | *(absent)* | **146** | the new suite |
| `R0352 bus-path structural check` | 3 | **5** | the new third check, one `[PASS]` per participant TU |
| **every other segment** (125 suites + 4 scripts) | — | **identical** | untouched |

So the attribution is exact and is not a claim: **no existing suite's
result changed, numerically, anywhere.** That is the strongest form this
sweep has taken in the milestone, and it was *predicted* by ADR-0026's
Consequences — "the argument is threaded, so no test's semantics move
EXCEPT the one Amends names".

The ADR's exception was **one short**, and that is disclosed as rule-14
item 1 below: there were **two** `reserved`-field assertions in the
tree, not one. Both were reworked; both still pass; neither changed a
count.

**The frozen R0405 chip core is untouched.** `include/aminds/am_cia.h`,
`src/machine/am_cia.c` and `tests/machine/test_cia_core.c` do not appear
in this release's diff (`git status --porcelain` on those three paths is
empty), and the standalone check is unchanged:

```
build/test_cia_core   ->  ALL TESTS PASSED, 88 [PASS] / 0 [FAIL], exit 0
```

**88/88**, unchanged.

**Diff scope.** Eighteen modified files and one new file, and every one
of them is named in the spec:

| file | why |
|---|---|
| `include/aminds/am_chipset.h` | 25 selects, 11 fields, 5 constants, the claim inline, the tick's third parameter, `struct am_memory;` |
| `src/machine/am_chipset.c` | the fetch engine, the direct-register class, the reset lines, the contracted I-6 correction |
| `include/aminds/am_bus.h` | 4 signatures, `steal_wait`, `struct am_memory;`, the amended structural sentence |
| `src/machine/am_bus.c` | the threading, the arbiter consultation, the two-counter denial loop |
| `include/aminds/am_memory.h` | the two amended sentences (line 127's narrowed; the sextet's) |
| `src/machine/am_memory.c` | 25 decode cases, `bus_cycle` passes itself |
| `src/machine/am_machine.c` | the eight call sites |
| `tests/check_bus_discipline.sh` | the third check |
| `tests/machine/test_bus_trace.c` | signature threading **+ the named reserved-assertion change** |
| `tests/machine/test_esync_access.c` | signature threading **+ the second, unnamed reserved assertion** (rule-14 item 1) |
| `tests/bench/bench_trace_hook_cost.c`, `test_agnus_skeleton.c`, `test_machine_boundary_poll.c`, `test_machine_cia.c`, `test_machine_interrupts.c`, `test_machine_timed_bus.c`, `test_memory_map.c` | signature threading ONLY — mechanical, 91 call sites in nine files plus 8 `am_chipset_tick` calls in four |
| `tests/machine/test_bitplane_dma.c` | **new** |
| `CMakeLists.txt` | target, CTest entry, `verify` command, `DEPENDS` |

Nothing outside that set is modified.

## 3. The new suite

`tests/machine/test_bitplane_dma.c` — **146 checks**, ten groups,
registered in `CMakeLists.txt` as target `test_bitplane_dma`, as CTest
`bitplane_dma`, and in the `verify` command list and its `DEPENDS`.

| group | checks | what it pins |
|---|---|---|
| 1 lores slot map, BPU 1-4 | 16 | the map cell by cell; **zero even slots claimed**; the plane order 4,2,3,1 by which pointer moves; **80 claims per line** (node012B's own figure); an even-slot CPU access undelayed |
| 2 the theft, BPU 5-6 | 9 | cell 6 alone at BPU=5, cells 2 and 6 at BPU=6; 120 claims per line; the wait; **`steal_wait` 1 / `waits` 1** discriminated, and the mis-phase-only control |
| 3 hires lockout | 6 | every slot claimed at BPU=4 and **exactly 160 of them**; BPU 1-2 steal nothing; **BPU=3 steals half the even slots** |
| 4 pointers and modulos | 14 | odd/even modulos separately; the negative modulo's 18-bit wrap to `$00078028`; the mode-aware gate **both ways**, including CC-16 at BPU=5 and 6 |
| 5 the seven-case table | 21 | each case twice — the rule against the printed figure, then the machine against the same figure |
| 6 per-slot enables | 10 | BPLEN and DMAEN each cleared mid-line; pointers hold; re-enable rewinds nothing; **the boundary fires anyway** |
| 7 vertical gate and boundary | 16 | both vertical edges; both historical DIWSTOP pairs; a DDFSTOP moved behind hpos fires the add at the next CCK and **only once**; the wrap backstop in both modes |
| 8 conventions and bounds | 17 | CC-14, CC-15, CC-16 at the latches, the mask asymmetry, the clamp both ends, **twelve always-free even slots**, the bounded loop, the `$D8` hires suppression |
| 9 latches and decode | 18 | BPLxDAT contents; **overlay-blindness**; the 25 write-only selects; sign-load; the pointer composition and the long-word idiom; CC-7; BPLCON1/2 unclaimed |
| 10 determinism and API | 19 | byte-identical over a **whole fetch-active PAL frame**; NULL storage accepted and inert; reset zeroes all eleven fields; the claim predicate reads a fact |

The suite-to-spec map is in `../tests/README.md`.

### 3.1 It is not vacuous — sixteen mutation checks

Each mutation was applied to the implementation alone, the suite rebuilt
and run, then the mutation reverted (both production files were
byte-compared against their pre-mutation copies afterwards).

| # | mutation | `[FAIL]` |
|---|---|---|
| M1 | the hires "+1 unit" `$D8` suppression removed | **3** |
| M2 | the modulo plane gate made mode-BLIND (`bpl_plane_has_cell` always true) | **2** |
| M3 | the 18-bit mask dropped from the modulo add | **1** |
| M4 | the arbiter no longer consults the claim (theft invisible) | **3** |
| M5 | CC-14's `bpu != 7` gate removed | **1** |
| M6 | the hardware clamp removed | **8** |
| M7 | the modulo boundary made ENABLE-dependent | **1** |
| M8 | `steal_wait` and `waits` swapped | **1** |
| M9 | the DIWSTOP complement rule dropped | **1** |
| M10 | the lores mask `$F8` widened to `$FC` | **1** *(0 on the first pass — see §7 item 5)* |
| M11 | the lores pattern's planes 5 and 6 exchanged | **1** |
| M12 | BPLxPTL's bit-0 forcing removed | **2** |
| M13 | BPL1MOD stored unsigned instead of sign-loaded | **2** |
| M14 | the fetch's `storage != NULL` guard removed | **1** |

Every mutation is caught. **M10 caught the suite, not the
implementation** — it is reported as a finding in §7, not buried here.

### 3.2 The seven-case DDF table, verified by test

Design §4's table, reproduced twice for each row: once against the
suite's own transcription of the rule (`ddf_units()`), and once against
the machine, by running one whole line at BPU=1 — which puts exactly one
fetch in every unit (lores cell 7, hires cell 3) — and measuring plane
1's pointer advance.

| case | source figure | rule gives | machine fetched | note |
|---|---|---|---|---|
| lores `$38/$D0` | 20 | 20 ✓ | 20 ✓ | F-BP2's normal window |
| hires `$3C/$D4` | 40 | 39 + 1 unit at `$D8` = **40** ✓ | 40 ✓ | the extra unit ALLOWED |
| lores `$18/$D8` | 25 | 25 ✓ | 25 ✓ | F-BP9's lores maximum |
| hires `$18/$D8` | 49 | 49, extra unit at `$DC` **SUPPRESSED** ✓ | 49 ✓ | F-BP9's "only one word is fetched at this limit", mechanical |
| lores `$30/$D0` | 21 | 21 ✓ | 21 ✓ | F-BP6's scroll window |
| hires `$3C/$D0` | 39 | 38 + 1 at `$D4` = **39** ✓ | 39 ✓ | F-BP2's own relation |
| hires scroll `$38/$D4` | 41 | 40 + 1 at `$D8` = **41** ✓ | 41 ✓ | F-BP2 + F-BP13 |

Two further arithmetic cross-checks are asserted, and they are the
*source's* numbers rather than the model's — which is what makes them
worth having:

- **four lores planes over `$38/$D0` claim exactly 80 colour clocks per
  line** — node012B's "80 cycles for bitplane DMA";
- **four hires planes over `$3C/$D4` claim exactly 160** — node012B's
  "all 160 display-time slots".

Both fall out of the unit rule; neither was put in by hand. Six lores
planes give **120** (6 × 20), and node012B's own "160" for that case
stays the recorded outlier (the second source conflict, ADR-0026 §8).

### 3.3 The theft and `steal_wait`, as observables

| situation | `waits` | `steal_wait` | CCK spent |
|---|---|---|---|
| even slot, free cell, four lores planes | 0 | 0 | **0** |
| even slot, cell 2, **six** lores planes | 1 | **1** | 2 |
| odd slot, four lores planes (nothing stolen) | **1** | 0 | 1 |
| ESYNC cycle (no eligibility loop at all) | 0 | **0** | — |

The middle row is the release's central new observable: the access is
denied at the stolen even slot (`steal_wait`), denied again at the odd
slot that follows (`waits`), and granted at the next free even slot. The
two counters are disjoint by construction — a denial is charged to
`steal_wait` iff the slot was CPU-eligible by parity — so H-3's own
observable survives the arrival of a second cause of waiting, exactly as
R0408 preserved it against the E wait.

## 4. What the implementation is, in this project's own terms

`CPU_MILESTONE_STATE.md`'s Gate 3 conventions are written for
*instruction* releases. Three have exact analogues here and are given
below; three have no subject, and saying so is the honest form.

### 4.1 Decode derivation (the MASK/MATCH analogue), explicit

There is no opcode row and therefore no MASK/MATCH pair. The analogue is
the **address decode**, derived here in full:

```
input:  masked  = address & 0x00FFFFFF        (the 24-bit physical bus, F-M5)
select: masked & 0x00FFFFFE                   (the WORD CONTAINING the byte,
                                               so an odd byte resolves to its
                                               register's low lane)
```

R0410 adds **twenty-five** rows to that switch, all `writable = 1`:

| word select(s) | register(s) | count |
|---|---|---|
| `$00DFF08E`, `$00DFF090` | DIWSTRT, DIWSTOP | 2 |
| `$00DFF092`, `$00DFF094` | DDFSTRT, DDFSTOP | 2 |
| `$00DFF100` | BPLCON0 | 1 |
| `$00DFF108`, `$00DFF10A` | BPL1MOD, BPL2MOD | 2 |
| `$00DFF0E0`…`$00DFF0F6` step 2 | BPL1PTH…BPL6PTL | 12 |
| `$00DFF110`…`$00DFF11A` step 2 | BPL1DAT…BPL6DAT | 6 |
| | **total** | **25** |

Thirty-three claimed addresses now (4 + 4 + 25). Three guards complete
the decode and each is a decision, not a fall-through: `is_write !=
writable` → placeholder (H-M2 applied to direction, which is how all
twenty-five reject a **read**); `custom_reg_is_beam(reg) &&
memory->timing == NULL` → placeholder (R0409); `memory->chipset == NULL`
→ placeholder (the bench posture). `$DFF102` BPLCON1 and `$DFF104`
BPLCON2 are **absent from the switch on purpose** (D1) — they sit
between claimed addresses, which is exactly why their absence is stated
rather than left to be noticed.

The **second** decode this release adds is the DDF window, and it is the
one that carries the release's arithmetic. Derived once, in
`bpl_ddf_window()`, and nowhere else:

```
mask   = hires ? $FC : $F8            (F-BP8: "bit H3 only respected in Hires Mode")
start  = max(ddfstrt & mask & $FF, $18)     (F-BP9's leftmost limit)
stop   = min(ddfstop & mask & $FF, $D8)     (F-BP9's rightmost limit)
unit   = hires ? 4 : 8                       (F-BP2's printed unit lengths)
last   = stop, plus one further unit IN HIRES ONLY iff stop + unit <= $D8
end    = last + unit                         (exclusive)
active = stop >= start                       (CC-15)
cell   = (hpos - start) & (unit - 1)
plane  = hires ? [4,2,3,1][cell] : [-,4,6,2,-,3,5,1][cell]
fetch  iff plane != 0 && plane <= BPU
```

Two properties are asserted at the computation because everything else
rests on them: the **even anchor** (`$F8`/`$FC` and both clamp bounds
are even, so cell parity *is* hpos parity — which is what makes the
theft model a parity statement at all) and **no truncation** (both clamp
bounds are multiples of 8, so `stop - start` is always an exact multiple
of the unit, in either mode).

### 4.2 The formulas, and where each comes from

The CCR-formula analogue: each formula stated with its origin — reused
or newly derived — as the convention requires.

| formula | origin |
|---|---|
| the DDF → CCK window above | **newly derived** (R0410), from F-BP8 (mask), F-BP9 (clamp), F-BP2 (unit lengths *and* the 8.5/4.5 lead asymmetry that pins the anchor). The **anchor is a labelled INFERENCE**, not a transcription (ADR-0026 D3); the `+`/`*` marks corroborate its parity only |
| `cell = (hpos - start) & (unit - 1)`; plane from the figures' cells | **newly derived** (R0410) from F-BP12/node012B's Figures 6-11 and 6-12, transcribed as data |
| `pt = (pt + 2) & $0007FFFE` per fetch | **newly derived** (R0410) from node0024's 18-bit counter + F-BP11's "the pointers always contain an even number" |
| `pt = (pt + modulo) & $0007FFFE` at the boundary | **newly derived** (R0410) from F-BP10 (the modulo's definition) + F-BP11 (the boundary is DDFSTOP's, not the line wrap's) |
| `VSTOP = (~V7 << 8) \| V7..V0` | **reused, first consumed here**: F-BP7's complement rule was banked at R0409's research and is applied for the first time by this release. Checked against both historical pairs |
| `VSTART <= vpos < VSTOP` | **newly derived** (R0410) from node002C ("the vertical bitplane DMA timing is identical to the display windows") |
| the PTH/PTL composition (bits 18:16 / 15:1, bit 0 forced) | **newly derived** (R0410) from D1's bit assignment; the long-word idiom **reuses** `am_memory.c`'s existing two-word path unchanged (node0077) |
| the SET/CLR write, the byte LANE rule, byte-writes-ignored (CC-7) | **reused verbatim** from R0407/R0409 — the direct-register class returns *before* the SET/CLR tail, so no second transcription exists |
| `AM_SLOT_CPU_ELIGIBLE(hpos)` | **reused unchanged** from R0396. R0410 does not modify the parity rule; it adds a second, independent term beside it |

### 4.3 Fallible-operation count

The tick-path infallibility rule (design §3, inherited from ADR-0022/23)
is the live version of this convention. **This release adds zero new
failure modes to the real-work path**, and the accounting is:

| site | new failure modes | note |
|---|---|---|
| `bpl_tick` — the whole fetch engine | **0** | one call, `am_memory_storage_read16`, whose three failure modes are all unreachable here: NULL view (tested for explicitly), uninitialized view (the only wiring site is `am_machine_init`), non-storage target (**impossible by the `$0007FFFE` mask** — 2^18 words *is* the chip window). Everything else is arithmetic on this struct's own fields |
| `am_chipset_tick` | **0 new** | the existing two argument rejections are unchanged; `storage` is deliberately NOT validated, because NULL is a posture and not an error |
| `am_chipset_custom_write`'s 25 new cases | **0 new** | the existing two rejections cover them; each case returns before the derive tail |
| `am_bus_cpu_cycle` / `settle` / `elapse` / `instruction_boundary` | **0 new** | `storage` is carried, never consulted, never validated |
| `cpu_slot_is_eligible` | **0** | non-fallible by construction, as it has always been |
| the memory decode's 25 new rows | **0** | the status is discarded on the standing structural argument; on any impossible failure the value stays `$0000`, the window's own placeholder |

**The `$0007FFFE` mask is load-bearing for this count, not for
tidiness.** Without it a negative modulo underflows `uint32` — the suite
exercises exactly this, `$00000028 - $8000` → `$FFFF8028` — and the
fetch would read **ROM**, silently, while the accessor returned `AM_OK`.
Masked, the same case gives `$00078028`, inside chip RAM, and the
"cannot fail" claim is true rather than hopeful.

### 4.4 The three that do not apply

- **A7 aliasing** — no subject. R0410 defines no addressing mode and no
  instruction; nothing in it touches a register file, an effective
  address, or the stack pointer. The closest thing to an aliasing
  question it has is the pointer/latch indexing, which is derived from
  contiguous select values and asserted for all six planes.
- **PC advancement** — no subject, for the same reason. No CPU code path
  changed: `am_cpu.c` is not in this release's diff, and
  `check_bus_discipline.sh`'s first check still reports zero storage-path
  calls from it.
- **CCR formula** — no subject; §4.2 gives the register/geometry
  analogue in its place.

## 5. What this release does NOT claim

- **No pixels.** There is no Denise. BPLxDAT holds real fetched words
  and nothing consumes them; BPLCON1/BPLCON2 and the horizontal DIW half
  are unclaimed or stored-not-consumed, each named.
- **The unit ANCHOR remains a labelled inference** (ADR-0026 D3), and
  SRC-1 — the DDFSTRT-`$30` fetch/sprite discrepancy — remains open and
  **constrains the sprite release**, which is the only place it can
  actually be discharged.
- **H-1's NTSC long-line phase is never touched.** The suite runs on
  PAL, whose 227-CCK line is uniform (70,824 / 312 exactly), and derives
  nothing from a line-length convention.
- **H-M7 remains an inference.** Register writes in the suite that need
  exact colour-clock placement go through `am_chipset_custom_write`
  directly rather than through a bus cycle whose cost rests on H-M7; the
  decode path is exercised separately, in group 9, where timing does not
  matter.
- **LACE is stored and not consumed**, and I-6 therefore STANDS. Its
  discharge is re-anchored to the interlace-timing release, in code, by
  the contracted correction (§7 item 3).
- **The light-pen latch is not implemented**, per ADR-0026 D6's
  disposition: its trigger is a *scope event* (a light-pen device
  entering Roadmap scope), and its owner is Francesco.

## 6. Structural results

```
tests/check_bus_discipline.sh   ->  exit 0, five [PASS] lines
```

- **(1)** `am_cpu.c` calls no `am_memory_storage_*` — unchanged.
- **(2)** neither participant TU references `am_cpu` — unchanged.
- **(3) NEW**: neither `am_chipset.c` nor `am_cia.c` contains a **code**
  call to a timed accessor (`am_memory_read/write8/16/32`) or to any
  `am_bus_*` function; only `am_memory_storage_*` may appear.

Check (3) strips comments with `${CC:-cc} -fpreprocessed -dD -E` before
grepping, and that is not fastidiousness: `am_chipset.c`'s own prose
names `am_bus_reset` four times while explaining why the chipset does
*not* touch the bus's fields, and an unstripped grep would have reported
four failures on documentation. If the stripper is unavailable the check
**fails loudly** rather than passing on unstripped text — a guard that
degrades silently is worse than none (R0387's rule).

The check exists because the property it guards **became breakable in
this release**. The two headers' "makes the Memory → Bus → Chipset →
Memory cycle **impossible**" became "makes it **TERMINATE**", and the
difference is the whole point: an impossible cycle needs no guard, a
terminating one does. `am_memory.h:127`'s amendment is **narrowed** as
the ADR requires — its **type-level half stays TRUE**, and
`am_chipset.h` gains `struct am_memory;` as a forward declaration and
**never** includes `am_memory.h`.

## 7. Rule-14 items — every deviation, and every place the spec's
expectation proved wrong against the code

1. **The ADR's "one named test-semantics change" was one short — there
   were TWO `reserved` assertions, not one.** ADR-0026's Amends record
   and design §5 both name `test_bus_trace.c:46` as *the* site.
   `tests/machine/test_esync_access.c:738` also read
   `tr.records[0].reserved == 0u` ("the remaining half of the reserved
   word is still zero"), and the build caught it — `-Werror` on a struct
   member that no longer exists. **Reported, not quietly patched**: it
   is the ADR's enumeration being incomplete, and the enumeration was
   the basis of the "no test's semantics move" claim. The assertion was
   kept rather than deleted, because the field that replaced `reserved`
   has a real statement to make at that site: an ESYNC cycle runs no
   eligibility loop at all (ADR-0024 D2), so `steal_wait` is
   *structurally* zero for that class. Both sites carry a comment saying
   exactly this. **Two semantic test changes, both disclosed; neither
   changed a check count.**

2. **The threaded parameter is `const struct am_memory *`, where the
   spec writes `struct am_memory *`.** S-5 and design §6 give the
   parameter as non-const. Against the code's reality that is wrong:
   `am_memory_read32`, `am_memory_read16` and `am_memory_read8` all hold
   a **`const am_memory_t *`**, and `am_memory.c`'s internal
   `bus_cycle()` — the single site that would pass memory to itself — is
   const too. A non-const threaded parameter would have forced a
   cast-away-`const` at that site, on a pointer the function received as
   const, in the hottest path in the machine. Const-qualifying the
   parameter instead is not a weakening: the fetch only ever *reads*,
   and `am_memory_storage_read16` is **itself const on `am_memory_t`** —
   a fact design §3 states in its own re-entrancy argument. So the whole
   threaded path is read-only end to end, and **no cast appears
   anywhere**. Everything the spec actually decided — threaded not
   stored, the argument's position last, NULL meaning the bench posture,
   the forward declaration — is unchanged. **A type-qualifier deviation,
   taken because the spec's form could not be written without a cast the
   project would have to explain.**

3. **The contracted I-6 correction was made larger than "reword", and
   deliberately.** S-7 contracts the stale sentence in `am_chipset.c`
   (~line 458) to say "at the interlace-timing release". A bare
   substitution would have left a reader wondering why the anchor moved,
   so the sentence is replaced by a short block that says the carrier
   *did* arrive here, that the timing effect is deferred with its own
   named trigger, and what the impact is until then ("interlaced
   software sees a permanently-short frame and no LOF toggle") — the
   wording ADR-0026 D6 and its state-file row already use. **The
   contracted change plus its reason; no other line of that block
   moved.**

4. **`am_chipset.c`'s "EIGHT test files" memcmp count is corrected to
   NINE.** ADR-0026's Consequences state EIGHT, and that was true at
   Gate 2 — this release's own suite is the ninth, and it is the one
   that most needs the memcmp (eleven new fields). The line already
   carries a correction history (R0406 wrote "four", R0407 corrected it
   to five, R0409 to eight); this is its fourth correction, made in
   place with the history kept, which is the precedent for exactly that
   line. **A number in the ADR that this release's own existence
   invalidates, corrected rather than left wrong.**

5. **A COVERAGE HOLE IN MY OWN SUITE, found by the mutation sweep and
   closed.** Mutation M10 widened the lores DDF mask from `$F8` to
   `$FC` — i.e. made lores respect H3, which F-BP8 says only hires does
   — and the first draft of the suite passed **146/146 unchanged**. The
   reason is real and worth recording: every lores DDF value the suite
   used was already a multiple of 8, so the two masks were
   indistinguishable everywhere. A probe was added (lores DDFSTRT `$3C`
   must anchor at `$38`, so plane 1's first claim lands on `$3F` and the
   line still fetches 20 words), M10 now fails 1, and the check count
   went 144 → **146** (the probe, plus the "a machine composes" line its
   fresh machine needs). The hires half of the same asymmetry was
   already covered by group 3's slot map. **Found by the sweep, not by a
   failure, and reported rather than silently added.**

6. **Two test-authoring bugs, found and fixed, recorded rather than
   silently corrected:**

   a. **The vertical-gate test asked for a VSTOP the hardware cannot
      produce — and the rule is the reason.** The first draft used
      VSTART 100 / VSTOP 102 and failed. F-BP7's complement rule forces
      V8 to the complement of V7, so the reachable 9-bit VSTOP values
      are exactly **[128, 255] ∪ [256, 383]** — verified by enumerating
      all 256 writable V halves. **VSTOP 102 is unreachable by any
      DIWSTOP value.** The test was rewritten around VSTART 100 / VSTOP
      200 (`$C800`: V7 set, so V8 forced to 0), the property is now
      written into the file as a comment, and two further checks were
      added that compose **both historical pairs** through the same
      rule — `$2C81/$2CC1` → lines 44…299 (PAL's own 256) and
      `$2C81/$F4C1` → lines 44…243 (NTSC's own 200). The bug made the
      test *better*: the rule is now checked, not merely applied.

   b. **The overlay-blindness test read the wrong word.** It asserted
      `bpl_dat[0] == $BEEF` after a whole line, but BPLxDAT is a
      **latch** and after a line it holds the *twentieth* word plane 1
      read, while only `$000100` was seeded. Rewritten to stop on the
      first fetch — hpos `$3F`, cell 7 of the first lores unit — where
      the assertion is about the thing it names.

7. **The suite uses `am_chipset_custom_write` for setup and mid-line
   register changes, and `am_memory_write16` for the decode.** The spec
   names neither. The reason is stated in the file's own header: a bus
   write is ARBITRATED, so its *duration* depends on the very theft
   under test, and no test of "what happens at exactly this colour
   clock" could be written through it. The decode path is exercised
   separately and completely in group 9, where timing does not matter.
   **An implementation choice inside the spec's silence, recorded.**

8. **One stale comment observed and DELIBERATELY NOT corrected.**
   `am_bus.h`'s per-CCK-order block still calls `am_chipset_tick` "the
   single no-op hook". That has been false since R0406 and is now
   conspicuously false. It is **not** in S-7's contracted corrections,
   and fixing it would be incidental refactoring inside a feature
   release (§6.5). `am_bus.c`'s own copy of that sentence *was* touched,
   because the function it documents changed signature in this release
   and the sentence sits inside the block being edited; the header's is
   left for whoever contracts it. **Flagged here so it is a known debt
   rather than an oversight.**

9. **No unresolved MC68000 or Amiga-hardware question arose during
   implementation, and none was papered over.** Every value this release
   computes traces to a quoted node in
   `../docs/research_bitplane_dma_ground_truth.md`. The four places the
   sources are silent were already numbered before Gate 3 began —
   **CC-14** (BPU=111), **CC-15** (a window inverted after clamping),
   **CC-16** (hires with BPU=5/6), and **SRC-1** (the DDFSTRT-`$30`
   fetch/sprite conflict, which constrains the sprite release). Gate 3
   introduced no new interpretation and needed none. One edge the spec
   does not name is disclosed in item 10.

10. **One reachable edge the spec does not name, implemented literally
    and pinned by test: BPU written to 7 mid-line, after a fetch and
    before the boundary.** The modulo boundary's plane gate is specified
    as "the planes the ACTIVE PATTERN gives a cell **AND** number ≤
    BPU", and CC-14's `bpu != 7` gate is specified as part of the
    *fetch* gate ("ahead of the `plane <= BPU` test", D3). Applied
    literally, a mid-line BPU 4 → 7 write makes all six lores planes
    satisfy `plane <= 7`, so all six take their modulo at the boundary.
    That is what the code does, and it is the reading **consistent with
    the edge ADR-0026 D2 already settled** — the boundary is evaluated
    independently of the *fetch* gate, because the enables gate fetching
    while the boundary is window geometry. The alternative (extending
    CC-14 to the boundary so BPU=7 behaves "like BPU=000" there too) is
    the reading CC-14's own sentence might suggest, and it is a
    *different* decision that the spec does not make. **Implemented as
    specified, disclosed here, and a candidate for a one-line CC-14
    clarification at ratification.** Nothing in the suite depends on
    which way it is resolved.

## 8. What Gate 4 inherits

- **The per-CCK delta measurement** ADR-0026 D3 schedules. The
  quantities to measure are named in §1: three scalar tests plus an
  early return on a quiet colour clock, one scalar read in the denial
  loop. `tests/bench/bench_trace_hook_cost.c` is the R0408-shaped
  instrument already in the tree.
- **The residual registrations** ADR-0026's Consequences enumerate
  verbatim: CC-14, CC-15, CC-16, SRC-1, the I-6 row, the I-7
  disposition row, the H-2/H-3 appends, the overlap row, and **DS-2's
  disposition** — with `CORRECTNESS_CAMPAIGN_STATE.md` explicitly
  getting **no edit** (closed history).
- **Item 10 above**, if Francesco wants CC-14's scope stated in one more
  sentence.

## 9. Target Validation — NAMED, NOT PERFORMED

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
Francesco's alone. It was not performed, not simulated, and nothing in
this release claims it.** What follows is the *statement of what it will
eventually have to cover*, written so that step starts from a list
rather than from a blank page.

1. **The per-CCK cost on ARM64.** The fetch engine runs on every colour
   clock of every line. On the host it is three predictable branches
   when DMA is off; on the target the quantity that matters is the
   branch predictor's behaviour on the *window* computation when DMA is
   **on**, which runs unconditionally once a fetch is pending. The
   R0375 frozen method is the instrument.
2. **The denial loop's new term.** One extra scalar load per iteration,
   in the machine's hottest loop, on a cache line the loop already
   touches (`am_chipset_t`) — but that is a host-side argument, and the
   target is where it is either true or not.
3. **Determinism across the toolchain boundary.** The whole-frame
   byte-identity of §3's group 10 is a host result. `am_chipset_t` gained
   a `uint32_t[6]` and an `int16_t` pair; the struct's padding is zeroed
   by `am_chipset_init`'s memset on both platforms, but "both platforms"
   is exactly what target validation exists to check.
4. **No new host-only construct was introduced.** No dynamic allocation
   (`check_no_dynamic_allocation.sh` is green), no floating point, no
   libc call on the fetch path, no unaligned access — the pointer mask
   forces even addresses by construction.

This section is a hand-off, not a result.

---

**Gate 3 is complete at the host-testing layer. The release is NOT
frozen; Gate 5 is a separate, explicit step, and Gate 4's independent
confirmation comes first.**


## Gate 4 — orchestrating session's independent confirmation (2026-08-29)

Re-run independently: `verify` = **26,299 [PASS] / 0 [FAIL]**
(matches; +148 = the new suite's 146 + the third structural check's
2); standalone CIA core **88/88**; the three frozen files zero-diff;
`check_bus_discipline.sh`'s third check green. Key sites read at
Gate 4: the single-spelled claim (`bpl_claimed` cleared at the tick's
head, set only on a claim, the arbiter inline READING the fact), the
const threading (`const struct am_memory *` — rule-14 item 2
accepted: it is what the accessors' own signatures want and no cast
exists anywhere), the theft observables (the suite's own words: BPU=5
steals exactly the twenty cell-6 slots; the trace discriminates
steal_wait from waits). All four rule-14 items reviewed and accepted;
item 3 (the mutation sweep finding a hole in the suite's own first
draft) is the discipline working on itself; item 4's mid-line
BPU=7 edge is pinned by test and flagged for a one-line CC-14
clarification at ratification.
