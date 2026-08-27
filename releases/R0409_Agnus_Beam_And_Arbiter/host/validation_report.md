# R0409 host validation

Gate 3 (Acceptance Test Definition + Implementation), run on Opus via
`gate-new-mechanism-implementation` per the Gate Model Policy's rule 13
— the escalation ADR-0025's own header records ("Gate 3 on Opus per rule
13 — new chipset state and a new memory attach"), decided at Gate 0 and
carried by all three Gate 2 attempts. Model and effort are stated per
rule 14's no-silent-escalation discipline: the repository's
`.claude/settings.json` carries a `permissions` block and **no model
pin** (the Machine Timing design-phase pin closed 2026-08-24), and the
user-level `~/.claude/settings.json` likewise carries no model key, so
the subagent's own frontmatter (`model: opus`) governs. No fallback was
observed in this session; a session-level fallback only Francesco can
see remains his to flag.

**Host-Side Automated Validation only.** Bare-Metal Target Validation
was NOT performed, NOT simulated, and is NOT claimed anywhere in this
release. See §8 for what it will eventually need to cover.

Acceptance tests were written **before** the implementation existed
(Manifest §5.1/§5.5): `tests/machine/test_agnus_skeleton.c` was authored
in full against `../specs/agnus_skeleton_implementation.md` S-5 and the
design's §5 — all six groups — and written to disk before
`am_chipset_beam_read`, `am_memory_attach_timing`, `am_chipset_t.dmacon`
or `AM_CHIPSET_INT_VERTB` existed. It did not compile until the
implementation caught up with it, which is the point.

**Nothing is committed and nothing is frozen.** Gate 5 remains a
separate, explicit step and is not this Gate's to take.

---

## 1. Build and verify

```
cmake --build build --target verify      ->  exit 0
```

| | before R0409 | after R0409 | delta |
|---|---|---|---|
| `verify` `[PASS]` lines | **26,040** | **26,151** | **+111** |
| `verify` `[FAIL]` lines | 0 | **0** | 0 |
| suites reporting a failure | none | **none** | — |

The "before" figure is **measured, not inherited**: the pristine tree
(HEAD `067fe6b`, working tree clean) was run through the same `verify`
target before any edit and gave 26,040 / 0, which agrees with R0408's
own report.

The delta decomposes exactly, with nothing unaccounted for:

| source | checks |
|---|---|
| `test_agnus_skeleton` (new) | **+111** |
| every other suite | **0** |
| **total** | **+111** |

26,040 + 111 = 26,151. A per-suite `[PASS]`-count diff of the two full
logs shows **exactly one** suite changed — the new one — and no other.
That is a stronger result than R0408's and it was *predicted* by
ADR-0025's Consequences: all four enumerated casualty sites survive
NUMERICALLY, and the three that had to change changed only their words.

**The frozen R0405 chip core is untouched.** `include/aminds/am_cia.h`,
`src/machine/am_cia.c` and `tests/machine/test_cia_core.c` do not appear
in this release's diff (`git status --porcelain` on those three paths is
empty), and the standalone check is unchanged:

```
build/test_cia_core   ->  ALL TESTS PASSED, 88 [PASS] / 0 [FAIL], exit 0
```

**88/88**, unchanged.

Release-mode compilation was checked separately for every changed
translation unit — the three production files, the new suite and the
eight touched suites — at `-O2 -Wall -Wextra -Werror
-Wframe-larger-than=4500000`: all twelve clean. R0364 exists because a
warning that appeared only in Release went unnoticed while `verify` — a
Debug build — stayed green.

No performance bench this release, and the reason is stated rather than
omitted: R0409 adds to the per-CCK loop exactly **one comparison and one
bitwise OR**, inside a branch (`hpos == 0 && vpos == 0`) the tick
already evaluated for CIA-A's TOD. There is no new iteration, no new
call and no new allocation anywhere; a host measurement of that would be
noise.

## 2. The casualty sweep, executed against THIS implementation

The R0408 S-7 discipline, and R0409's S-6 requirement: the sweep is
**run**, not asserted. Method, and its attribution:

1. The implementation was completed and the new suite registered, with
   the three documentary casualties' text **still at its pre-R0409
   wording**. Full `verify` at that point: **26,151 / 0** (log
   `casualty_sweep_pre_rework.log`).
2. A per-suite `[PASS]`-count diff against the pristine baseline showed
   **one** changed suite (the new one, +111) and zero changes anywhere
   else.
3. Only then were the three casualties reworded. Full `verify` again:
   **26,151 / 0**, per-suite counts identical to step 1.

So the attribution is exact and is not a claim: **every numeric
assertion at the four enumerated sites passed against the R0409
implementation before any test text was edited.** The rework that
followed changed words only, and could not have changed a result.

| site | claimed by R0409? | value | text |
|---|---|---|---|
| `test_machine_interrupts.c:79` (was `REG_UNCLAIMED_R $DFF002`) | yes, DMACONR | survives ($0000) | **reworded** — the block called $DFF002 a register that "really does not exist here yet" |
| `test_machine_interrupts.c:457` | yes, DMACONR | survives ($0000) | **reworded** — "an UNCLAIMED window address … four registers were claimed" went stale in both halves |
| `test_memory_map.c:634` area | yes, DMACONR | survives ($0000, and both 3-CCK figures) | **reworded** — the probe address is no longer a placeholder |
| `test_memory_map.c:155` | no — **bench memory** | survives | **left alone**, verified |
| `test_memory_map.c:333` | no — **bench memory** | survives | **left alone**, verified |

The last two rows are a Gate 3 verification, not an omission: both sites
sit in functions that construct a `am_memory_t` with **no chipset
attached** (`test_window_decode_one_probe_per_normative_row` and
`test_device_and_unmapped_conventions`, each opening with "bench memory
initializes"). With no chipset the whole $DFF000 window is still the
DEVICE placeholder, so their words are still true and rewriting them
would have made them false. This confirms the binding spec's narrowing
from the ADR's four text-bearing sites to **three**.

`test_machine_cia.c` is byte-unchanged in its assertions, as ADR-0025
predicted: its full-frame elapse now latches INTREQ bit 5, but it
asserts only TOD and never enables an interrupt. Verified by
measurement — its `[PASS]` count is identical before and after.

## 3. The new suite

`tests/machine/test_agnus_skeleton.c` — **111 checks**, six groups,
registered in `CMakeLists.txt` as target `test_agnus_skeleton`, as CTest
`agnus_skeleton`, and in the `verify` command list and its `DEPENDS`.

```
build/test_agnus_skeleton   ->  ALL TESTS PASSED, 111 [PASS] / 0 [FAIL]
```

The suite-to-spec map is in `../tests/README.md`.

### 3.1 It is not vacuous — five mutation checks

Each mutation was applied to the implementation alone, the suite rebuilt
and run, then the mutation reverted:

| # | mutation | `[FAIL]` |
|---|---|---|
| M1 | `LOF` composed as 1 instead of 0 (I-6 reversed, as revision 1 of the ADR had it) | **4** |
| M2 | NTSC chip ID composed as $00 (I-8's per-profile derivation removed) | **1** |
| M3 | the VERTB set removed from the tick | **9** |
| M4 | `AM_CHIPSET_DMACON_MASK` widened to $0FFF | **7** |
| M5 | the beam decode's clock-attach guard disabled | **0** |

**M5 is disclosed, not hidden** — see §6, rule-14 item 5. It is a real
finding about the guard, not about the suite.

### 3.2 Per-profile VPOSR verification (design §5.1, ADR-0025 D2 / I-8)

The one value that differs between the two shipped machine profiles, and
the reason the beam attach carries the video *standard* as well as the
counters (§16.3, disclosed in ADR-0025 D2):

| profile | source (F-AG16, node00A2) | VPOSR at vpos < 256 | VPOSR at vpos ≥ 256 | asserted |
|---|---|---|---|---|
| PAL (`am_machine_profile_a500_pal`) | "8367 (regular PAL) or 8371 (fat PAL) = **00** for PAL Agnus" | **$0000** | **$0001** (vpos 261, V8) | yes, both |
| NTSC (`am_machine_profile_a500_ntsc`) | "8361 (regular NTSC) or 8370 (fat NTSC) = **10** for NTSC Agnus" | **$1000** | ($1001 by composition; NTSC has 262 lines, so vpos ≥ 256 is reachable but not separately probed) | yes, the $1000 |

PAL's $0000 at vpos < 256 is **byte-identical to the placeholder it
replaced**, which is why liveness is not proven there. It is proven
three other ways, each an assertion that can fail:

- **VPOSR $0001 at vpos 261** — a value the placeholder could not
  produce, and node018A's own worked example ($10500 ⇒ V = 261)
  reproduces under this release's composition.
- **VHPOSR moves** — eight rounds in which the composed machine's
  VHPOSR was never $0000 while a bench memory's was $0000 every time.
  The bench/live contrast is asserted as a CONTRAST, exactly as design
  §5.1 (NF-4) requires.
- **NTSC $1000** — a whole profile's worth of difference.

The 8368/8372 hi-res Agnus values ($20/$30) are deliberately not
modelled: the reference machine ships two profiles and a third would be
a configuration nobody asked for (§6.5). Recorded in the code.

### 3.3 The even-hpos observable (design §5.1, F-AG3)

The emergent, historically faithful consequence of the R0356 parity rule
— *"The 68000 uses only the even-numbered memory access cycles"* — now
that a register's VALUE depends on when its cycle is granted:

> **Every CPU-visible beam read lands on an even hpos.**

Asserted as a property, not as one sample: twenty-four reads issued from
walking start positions (both slot parities, all five E phases) all
landed on an even `hpos` **and** all composed correctly against the
counters at that instant. Its sharpest corollary is asserted too: the
NTSC long line's slot **227 is odd and therefore unreachable through the
bus**, so the 227 case is exercised by calling `am_chipset_beam_read`
directly, and the through-the-bus read of the same instant is asserted
to return something *different*.

That long-line test derives "this is a long line" from the public
`am_timing_line_length()` — **H-1's phase is never asserted as fact**
anywhere in the suite, per ADR-0025 D7's disposition. The static
`current_line_length()` that holds the convention is unreachable from a
test TU, deliberately.

## 4. What the implementation is, stated in the project's own terms

The Gate 3 documentation conventions of `CPU_MILESTONE_STATE.md` are
written for *instruction* releases. Three of them have no subject here
and saying so is the honest form; the other three have exact analogues,
given below rather than skipped.

### 4.1 Decode derivation (the MASK/MATCH analogue), explicit

There is no opcode row and therefore no MASK/MATCH pair. The analogue is
the **address decode**, and it is derived here in full:

```
input:  masked  = address & 0x00FFFFFF        (the 24-bit physical bus, F-M5)
select: masked & 0x00FFFFFE                   (the WORD CONTAINING the byte,
                                               so an odd byte resolves to its
                                               register's low lane)
```

| word select | register | direction (`writable`) | entry point |
|---|---|---|---|
| `0x00DFF002` | DMACONR | 0 (read) | `am_chipset_custom_read` |
| `0x00DFF004` | VPOSR | 0 (read) | `am_chipset_beam_read` |
| `0x00DFF006` | VHPOSR | 0 (read) | `am_chipset_beam_read` |
| `0x00DFF096` | DMACON | 1 (write) | `am_chipset_custom_write` |
| `0x00DFF01C/1E/9A/9C` | R0407's four | unchanged | unchanged |
| anything else in $DFF000-$DFFFFF | — | — | **placeholder** (H-M2) |

Two guards complete it, and both are decisions rather than fall-through:
`is_write != writable` → placeholder (H-M2 applied to direction), and
`custom_reg_is_beam(reg) && memory->timing == NULL` → placeholder (the
beam needs BOTH attachments — S-3). $DFF02A/$DFF02C are **absent from
the switch on purpose** (ADR-0025 D4).

### 4.2 Composition formulas, and where each comes from

The CCR-formula analogue. Each is stated with its origin — reused or
newly derived — as the convention requires.

| formula | origin |
|---|---|
| `VHPOSR = ((vpos & $FF) << 8) \| (hpos & $FF)` | **newly derived** (R0409) from F-AG7's bit layout; H8-H1 = the CCK index, triple-sourced for the 280 ns unit (F-AG7, F-AG10, node012B) |
| `VPOSR = (LOF << 15) \| (chip_id << 8) \| ((vpos >> 8) & 1)` | **newly derived** (R0409) from F-AG7 + F-AG16/node00A2; LOF = 0 is interpretation **I-6**, chip_id is interpretation **I-8**, bits 7-1 = 0 is a **convention** inside I-8's residual |
| `DMACONR = dmacon` (bits 15, 14, 13, 12-11 all read 0) | **reused**: convention CC-8's precedent, satisfied by the write mask exactly as INTENAR's read is. Bits 14/13 are interpretation **I-7**, now sourced (node0123/node0126) |
| the SET/CLR write (bit 15 decides; 1-bits set or cleared; 0-bits untouched; mask on the SET path only) | **reused verbatim from R0407** — node0166 defines ONE protocol for both register families, so `AM_CHIPSET_INT_SETCLR` is shared deliberately and no second transcription exists |
| the byte LANE rule (even byte = D15-8, odd = D7-0) | **reused** from ADR-0023 D2 — and R0409 gives it a primary-source *consumer* for the first time: node02D3's `MOVE.B VHPOSR(a0),d6` |
| byte writes to a claimed register ignored | **reused**: convention CC-7 |

`am_chipset_custom_read` returns the stored `dmacon` where the spec
writes `dmacon | 0`; see §6, rule-14 item 1.

### 4.3 Fallible-operation count

The tick-path infallibility rule (design §3, restated by ADR-0023 and
inherited here) is the live version of this convention:

| site | new failure modes | note |
|---|---|---|
| `am_chipset_tick`'s VERTB work | **0** | one comparison, one bitwise OR on the struct's own field; no call that can fail |
| `am_chipset_beam_read` | **2**, both host-API misuse | `AM_ERROR_INVALID_ARGUMENT` (NULL chipset/timing/out, or a select it does not own), `AM_ERROR_NOT_INITIALIZED`. **Zero fallible operations inside**: no calls, pure arithmetic |
| `am_chipset_custom_read/write`'s DMACON cases | **0** | the existing two failure modes cover them |
| `am_memory_attach_timing` | **2**, both host-API misuse | identical in shape to the two attaches before it |
| `am_machine_init` | **1 new fallible call** | the third of three attaches, on the same early-return path |
| the memory decode/dispatch (`custom_read_word`) | **0** | the status is discarded on the standing structural argument; on any impossible failure `word` stays $0000 — the window's own placeholder, so no invented datum can reach the program |

### 4.4 The three that do not apply

- **A7 aliasing** — no subject. R0409 defines no addressing mode and no
  instruction; nothing in it touches a register file.
- **PC advancement** — no subject, for the same reason. The CPU-side
  behaviour this release *reaches* (the level-3 autovector entry at
  $06C) is ADR-0012's exception entry, unmodified, and the suite asserts
  that it is unmodified (6-byte Group 1 frame, mask raised to 3).
- **CCR formula** — no subject; §4.2 gives the register-composition
  analogue in its place.

## 5. What this release does NOT claim

Stated here because ADR-0025 D3 requires it to be stated somewhere a
reader will find it, and because a register that looks like machinery
but gates nothing is the shape §7.2 exists to prevent:

- **No DMA enable bit gates anything.** DMACON is stored, masked and
  readable; `DMAEN` and every channel bit are inert this release,
  and the suite asserts it (a chip-RAM access costs what it always
  cost with DMAEN set). They become load-bearing as each channel
  arrives.
- **The arbiter is CONFIRMED, not modified** (ADR-0025 D6). No line of
  `am_chipset_slot_class`, `AM_SLOT_CPU_ELIGIBLE` or `am_bus.c` changed.
- **VPOSW/VHPOSW are not claimed** (D4), and the suite asserts that
  writing them moves neither counter.
- **The light-pen latch is deferred** (F-AG10/F-AG13), with BPLCON0 as
  its trigger. `am_chipset_beam_read`'s `chipset` argument is the
  forward provision for it, and does nothing else today — said in the
  header, and asserted by the uninitialized-chipset rejection.
- **H-M7 remains an inference** and is now the substrate of every beam
  value. No assertion in the new suite rests on a colour-clock total.
- **H-1's NTSC long-line phase remains conventional** and is never
  asserted.

## 6. Rule-14 items — every deviation and every wrong expectation

1. **S-1's `dmacon | 0` is implemented as `chipset->dmacon`.** The OR's
   operand is zero, so the two are the same expression; every bit the
   composition would contribute (15, 14, 13, 12-11) is already zero by
   the write path's `AM_CHIPSET_DMACON_MASK`. Writing the OR literally
   would have put a second mask where the codebase deliberately keeps
   ONE place responsible for what a register can hold — the exact idiom
   `am_chipset_custom_read`'s INTENAR case already states for CC-8. The
   four zeros and their four separate sources are enumerated in the
   code. **A spelling deviation, no behavioural one.**

2. **The beam selects were placed in the existing
   `AM_CHIPSET_CUSTOM_*` enumeration**, not in a second enum. The spec
   named the entry point and its signature but not the select
   constants. One select space means a beam select handed to
   `am_chipset_custom_read`, or an interrupt select handed to
   `am_chipset_beam_read`, is **detected** rather than silently
   answering a different register; two overlapping spaces would have
   made those mistakes indistinguishable from correct calls. Both
   rejections are asserted. **An implementation choice inside the
   spec's silence, recorded.**

3. **Design §5's group 6 ("existing suites") is discharged outside the
   new file.** The new suite's sixth group covers a complementary
   scope — the eight claimed addresses as one set, the bench posture,
   the mixed wiring state, and the new API's argument contract — while
   the existing-suite work lives in `test_machine_interrupts.c`,
   `test_memory_map.c` and the seven wiring helpers. The file's own
   header says so, so a reader is not left counting six groups against
   a different six.

4. **The stale helper-count comments were replaced by the obligation,
   not by a new number.** S-5 asked for the stale "four"/"five" counts
   to be fixed in the files touched. Those counts had already gone
   stale twice (R0406 wrote "four" when there were five; R0407 wrote
   "five" when R0408 was about to make it seven). The wording now
   states the predicate ADR-0025 itself uses — *every file defining
   this helper* — and gives the current count only where it is
   load-bearing. `src/machine/am_chipset.c`'s own "five test files"
   memcmp comment was stale for the same reason and is corrected to
   eight, with the correction history kept in place. Two stale
   four-register counts in `am_memory.h`'s prose were corrected the
   same way. **A deviation in form from "fix the count", chosen because
   fixing the count is what produced three stale counts already.**

5. **The S-3 clock guard has no distinguishing observable — disclosed.**
   Mutation M5 disabled `custom_reg_is_beam(reg) && memory->timing ==
   NULL` in the decode and the suite still passed 111/111. The reason is
   real and worth recording: without the guard the decode resolves the
   beam select, `am_chipset_beam_read` rejects the NULL clock, and
   `custom_read_word`'s `word` stays $0000 — **the same byte the
   placeholder produces**. The two paths are value-identical through
   every public accessor, so no test can separate them. The guard is
   kept anyway, because S-3 requires the decode to *decide* and because
   §7.2 does not accept correct output reached by an error path. It is
   pinned by inspection and by the spec, **not** by a test, and this
   sentence is that admission.

6. **Three test-authoring bugs, found and fixed, recorded rather than
   silently corrected:**

   a. **The evaluation-order bug — the serious one.** Five checks
      composed a bus read and the counters its expectation is built
      from as the two operands of ONE expression, e.g.

      ```c
      CHECK(bus_read16(&m, REG_VHPOSR)
                == expected_vhposr(m.timing.vpos, m.timing.hpos), ...);
      ```

      C leaves the evaluation order of those two operands unspecified,
      and **the read itself moves the counters** (the ARBITRATED grant
      advances `hpos` to the next even slot). At least one of the five
      would have FAILED under the opposite order — the VHPOSR companion
      read at vpos 261, where the pre-read `hpos` was 8 and the granted
      one 10 — and passed only because this GCC evaluated left to
      right. An assertion whose truth depends on which operand the
      compiler evaluated first is an assertion about the compiler. All
      five were rewritten to read into a NAMED LOCAL first, which is
      the same discipline `am_memory.c`'s own word path states for its
      two byte reads, and the rule is now written into the suite's
      header. Check count 110 → **111** (one check split into two by
      the rewrite). **Found by inspection during Gate 3, not by a
      failure.**

   b. `before_hpos` was set and never used (caught by `-Werror`): the
      check it belonged to had been written as a weak
      `hpos != 0xFF` instead of the real property. Replaced with the
      assertion actually intended — the beam is *further along the same
      line*, `hpos > before_hpos && vpos == before_vpos`.

   c. A local `word` in `path_word_read` became unused when clause (1)
      was refactored to return `custom_read_word(...)` directly (caught
      by `-Werror`). Removed.

7. **The spec's "seven expected" wiring-helper files is confirmed
   exact.** `grep` finds seven existing definitions of
   `machine_wiring_is_sound`; all seven learned the identity clause,
   and the new suite defines the eighth. No file was missed and none
   was invented.

8. **No unresolved MC68000 or Amiga-hardware question arose during
   implementation.** Every value this release composes traces to a
   quoted node in `../docs/research_agnus_ground_truth.md`, and the
   three that do not (LOF's polarity mapping, the ID field's hex
   reading, bits 7-1's rendering) were already numbered as I-6, I-8 and
   I-8's residual by ADR-0025 before Gate 3 began. Gate 3 introduced no
   new interpretation and needed none.

## 7. Diff scope

Fourteen files modified, one added — **zero outside the spec's named
files**:

```
 M CMakeLists.txt
 M include/aminds/am_chipset.h
 M include/aminds/am_memory.h
 M src/machine/am_chipset.c
 M src/machine/am_machine.c
 M src/machine/am_memory.c
 M tests/machine/test_esync_access.c              (wiring clause + count)
 M tests/machine/test_machine_boundary_poll.c     (wiring clause + count)
 M tests/machine/test_machine_cia.c               (wiring clause + count)
 M tests/machine/test_machine_interrupts.c        (wiring clause, count, 2 casualties)
 M tests/machine/test_machine_skeleton.c          (wiring clause + count)
 M tests/machine/test_machine_timed_bus.c         (wiring clause + count)
 M tests/machine/test_memory_map.c                (1 casualty)
 M tests/machine/test_timing_master_clock.c       (wiring clause + count)
?? tests/machine/test_agnus_skeleton.c            (new)
```

No incidental refactoring (§6.5). The one structural change to existing
code — hoisting `changed` in `am_chipset_tick` from block scope to
function scope — is required by ADR-0025 D5 ("one derivation per CCK")
and is named in the design as "a small real restructuring"; nothing else
in that block moved.

## 8. Target Validation — NAMED, NOT PERFORMED

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone. Nothing in this Gate reached that step,
nothing simulates having reached it, and this section names what it will
eventually need rather than reporting anything.**

`../target/NOT_APPLICABLE.md` records that R0409 is a host-side release.
What a future bring-up will owe on this release's account:

1. **The per-CCK loop cost on ARM64.** R0409 adds one comparison and one
   bitwise OR inside an already-evaluated branch. The host cannot
   measure that meaningfully; the target can, and it is the figure that
   matters for the 3.55 MHz budget.
2. **Struct growth.** `am_memory_t` gains one pointer and `am_chipset_t`
   one `uint16_t`. On the target, machine instances live in static
   storage or `.bss` ONLY — never on the 16 KiB stack in `link.ld` —
   and that constraint should be re-checked, not assumed, once
   `am_machine_t` next changes size.
3. **The 64-bit read of `timing->cck` / 16-bit counters on ARM64.** The
   beam composition reads two `uint16_t` fields through a const pointer
   in a different translation unit; nothing here is endianness- or
   alignment-sensitive by inspection, but "by inspection" is a host
   claim.
4. **Determinism across the two toolchains.** The suite's byte-identical
   two-machine comparison is a host result. The same comparison on the
   bare-metal build is the one that would catch a padding or
   struct-layout difference in `am_chipset_t` — the property the
   whole-struct `memcmp` depends on and which R0409's new `dmacon`
   field now rides on.

None of the four was attempted.

## 9. Status

Gate 3 complete at the host-testing layer. ADR-0025 remains **Accepted
subject to ratification**; ratification is Francesco's, and nothing in
this Gate presumes it. **Gate 4 next; Gate 5 (Freeze) is a separate,
explicit step and has not been taken.** Nothing was committed.


## Gate 4 — orchestrating session's independent confirmation (2026-08-28)

Re-run independently: `verify` = **26,151 [PASS] / 0 [FAIL]**
(matches; +111 = the new suite exactly); standalone CIA core
**88/88**; the three frozen files zero-diff; the diff's file list
matches the spec's sites. Key sites read at Gate 4: the per-profile
chip-ID derivation from `timing->standard`, the composed VPOSR
formula (LOF=0 | chip_id<<8 | V8), the VERTB set folded into the
hoisted `changed` flag, the third attach. All eight rule-14 items
reviewed and accepted — item 5 (the clock guard with no
distinguishing observable) is the correct §7.2 posture, stated
rather than papered over; item 6's evaluation-order fix is exactly
the honesty pattern the project wants in its test code.
