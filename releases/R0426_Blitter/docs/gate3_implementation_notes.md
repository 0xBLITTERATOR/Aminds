# R0426 — Gate 3 implementation notes (Blitter)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the
Aminds Development Manifest v1.3 §5.1, §5.5, §6.5.
**Branch:** `release/r0426-blitter`.
**Authority followed:** Manifest → `R0426_Blitter.md` → **ADR-0036,
RATIFIED by Francesco 2026-09-02** → the acceptance tests → the code
(§11.1). The ADR is the specification; nothing below overrides it, and
where it could not be followed literally the departure is named here.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0426,
decided once at Gate 0. No model pin exists in this repository's
`.claude/settings.json` (a `permissions` block only); the user-level
`~/.claude/settings.json` carries `"model": "opus"`. **Neither settings
file contains an `effortLevel` key**, so the effort actually applied
cannot be observed from inside the session and is recorded as unobserved
rather than claimed. No fallback was observed.

**Authority boundary observed.** Host-testing layer only. **No
Bare-Metal Target Validation was performed or simulated** — that step is
Francesco's alone — and **the release is NOT declared frozen**: Gate 4
and Gate 5 remain separate, explicit steps for the orchestrating
session. This branch is not merged.

---

## 1. Order of work (§4.1, §5.1)

1. **Specification first**, before any implementation code:
   `releases/R0426_Blitter/specs/blitter_implementation.md` (commit
   `203e995`). It restates ADR-0036 D1–D8 by D-number and adds only the
   code-level rendering; the three places where the ADR needed a reading
   to compile at all are marked **[READING]** there and repeated in §4
   below.
2. **Acceptance tests defined** in that specification's §S-8, which maps
   each of D11's seven Gate 4 obligations onto a named group.
3. **Implementation** (commit `452bf6d`), inside D11's bounds.
4. **Tests written and run** (commit `7cf1017`), then the full `verify`.
5. These notes.

---

## 2. What was implemented, decision by decision

| ADR-0036 | where it landed |
|---|---|
| **D1** state | 28 scalars + `dma_slot_taken` in `am_chipset_t`, each with its own line in `am_chipset_reset`. No allocation, no pointer, so the existing cross-instance memcmp determinism suites cover the whole block for nothing. `am_chipset_t` 556 bytes; `am_machine_t` 1,311,416 → 1,311,496. |
| **D2** decode | 20 `CLASS_WRITE` rows at $040–$058, $060–$066, $070–$074 (13 + 4 + 3), selects 131–150, in the table's own explicit-row idiom. The map's C,B,A,D order is crossed to the model's A,B,C,D **once**, in the write cases. $05A/$05C/$05E (ECS) and $000 (BLTDDAT) untouched; no READ rows added, so C-BL10 holds. |
| **D3** AREA datapath | `blt_area_word` — masks before the shifter, the 32-bit {old,new} window in both directions, the per-channel immediate-data model (A re-derived per word whether or not USEA; B presented as loaded), the minterm, node0122's fill loop, zero detect on the fill output, the one-word destination latch, per-channel pointer advance with modulo at the row's last word. |
| **D4** LINE datapath | `blt_line_pixel` — START's pixel bit in `blt_a_hold`, the single texture bit replicated, ONEDOT suppressing the write and not the slot, the Bresenham stepper with SIGN recomputed from `blt_pt[0]`'s low word and written back into BLTCON1, the octant decoding from SUD/SUL/AUL, word wrap on a horizontal carry, `blt_line_dot_done` cleared by a vertical step. |
| **D5** cycle engine | `blt_build_sequence` (the template, N = 2 + [B] + [C∧D], and LINE's fixed four slots), `blt_step` (one step per obtained slot, the flush, the end instant), `blt_start` (the BLTSIZE write), the BLTEN/DMAEN pause. |
| **D6** slot model | `blt_tick` LAST in `am_chipset_tick`; the three open-slot tests in order (REFRESH, `dma_slot_taken`, `bpl_claimed`/`cop_claimed`); `blt_claimed` cleared at the head and set in exactly one place; `am_chipset_blitter_claims` read by `cpu_slot_is_eligible` after the Copper's test. |
| **D7** nasty | the monitor at CPU-eligible colour clocks only, `am_chipset_note_cpu_denied` called from the `steal_wait++` branch and nowhere else. |
| **D8** status | DMACONR composed at read time; BBUSY/BZERO; `AM_CHIPSET_INT_BLIT` latched and presented in the end-instant colour clock, which is what the derive block's move to the tail buys; BFD gating WAIT **and** SKIP by one rule. |

Comment-only items D11 lists, all applied: `check_bus_discipline.sh`
check (4)'s PASS text; the disk channel's "only call" comment; the
no-`spr_claimed` header comment; the stale sprite slot-map prose
($19+4n → $15+4n, ($35,$37) → ($31,$33) — attempt-2 condition C5). The
five ADRs are annotated in place, never rewritten: ADR-0023, ADR-0025,
ADR-0027, ADR-0028, ADR-0031.

---

## 3. THE FINDING GATE 4 MUST ACT ON

### F-1 — C-BL18's Copper half is unreachable as ADR-0036 states it

**ADR-0036 D5 ("Start instant") and C-BL18 say:** "For a Copper MOVE it
is the SAME colour clock: `cop_execute` dispatches the MOVE through the
custom write path inside `cop_tick`, which D6 places before `blt_tick`
in the same tick, **so a Copper-started blit takes its first step in the
write's own CCK**."

**ADR-0036 D6 rule 3 says:** the blitter may take a slot only if
`bpl_claimed = 0` **and `cop_claimed = 0`**.

**The two cannot both hold.** `cop_execute` is reached only from
`cop_tick`'s IR2 fetch path, and that path sets `cop_claimed = 1`
*before* dispatching the MOVE (`am_chipset.c`, the fetch/execute tail).
So the colour clock in which a Copper MOVE writes BLTSIZE is, by
construction, always a Copper-claimed colour clock, and D6 rule 3
forbids the blitter from stepping in it.

**What the implementation does, and why.** It follows **D6** — the
reading that invents nothing, and the one whose violation would be a
priority inversion (a blitter outranking the Copper, against node012B).
So on the Copper path the blit is **live** in the MOVE's own colour
clock (`blt_busy` is set, `blt_tick` runs, the monitor ticks, DMACONR
reads BBUSY as 1) and its first **step** is the next open slot. The
observable difference between the two writer paths is therefore *not*
the first step's instant; it is whether `blt_tick` sees the blit at all
in the write's own colour clock — on the Copper path it does, on the CPU
path it does not.

**Status: OPEN ITEM FOR GATE 4.** ADR-0036 is ratified, so amending its
sentence is not this Gate's to do. The acceptance suite asserts the
model's actual behaviour *and names the contradiction in the assertion
message*, so the divergence is visible in the test output and not only
here (`test_group5_status`, the Copper start-instant block). The C-BL18
row's trigger — "a hardware trace of the start instant on either path" —
is unaffected; what needs correcting is the ADR's internal consistency,
not its convention.

---

## 4. Renderings the ADR did not fix, and the choice made (§6.4)

Each of these had to be decided to compile at all. In every case the
rendering with the **least invented state** was taken, and each is
carried in the specification and in a code comment.

**R-1 — when the word's datapath runs inside its cycle (spec S-4.3).**
D5's C3 paragraph fixes the *behaviour* correctly (the D-slot writes the
previous word's result when any source is enabled, this word's when none
is) but its two sentences about *where* the datapath runs contradict each
other: "the datapath runs in the word's last fetch slot" puts step 8
before the D-slot, while "steps 1–8 … are evaluated AFTER word w's
D-slot has written the pending value from word w−1" puts it after. The
behaviour clause is the one that reproduces node0127's row F, so it
governs. **Chosen:** the datapath runs at the END of the word's cycle,
after the last slot's own action — except when no source channel is
enabled *and* USED is set, when it runs in the D-slot before that slot's
write. Neither case needs new state. Asserted by all sixteen rows of
group 2.

**R-2 — `blt_step_kind` records the TRANSFER, not the template entry.**
D1 calls it "the step performed this CCK". A D-slot that finds nothing
pending (word 0 of any sourced blit) and a LINE D-slot whose write
ONEDOT suppressed both HOLD the slot (C-BL1) but move no word, and
Table 6-2 draws both as "-". **Chosen:** those record `IDLE`. This is
what makes group 2's sequences literally comparable to node0127 as
printed; the slot is claimed either way, which is the fact the arbiter
cares about.

**R-3 — the deny count saturates at 3.** D7 defines the monitor but no
upper bound. With BLTPRI = 1 an unbounded `uint8_t` wraps at 255, which
would make the yield instant after a mid-blit BLTPRI clear depend on an
arbitrary wrap phase — a constant nobody could trace (§7.2). **Chosen:**
saturate at the threshold, so that case yields at the next eligible
colour clock. No number is invented.

**R-4 — the monitor runs while the BLTEN/DMAEN gate is shut.** D5's
pause is written about *steps*; D7's monitor about *CPU-eligible colour
clocks*. **Chosen:** the monitor runs regardless while a blit exists, so
the denial flag cannot survive a pause as stale state. It claims nothing
either way.

**R-5 — a NULL storage view claims nothing and steps nothing.** Not
stated in ADR-0036. **Chosen:** `bpl_tick`'s and `cop_tick`'s own bench
posture, applied again — the blit stalls where it stands and BBUSY holds.

**R-6 — LINE rebuilds its four-slot sequence per pixel** rather than
reusing it, so that a mid-blit BLTCON0 write lands per C-BL6. Behaviour
is identical unless BLTCON0 changes mid-blit, which C-BL6 governs.

---

## 5. Deviations from D11's bounds, with reasons

**D-1 — `src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h` were edited, and
D11 does not list them.** They carry
`_Static_assert(sizeof(am_machine_t) == …)` and the figure in prose. D1's
scalars grow the struct by 80 bytes, so the assertion had to move or the
freestanding check inside `verify` (`tools/check_rpi4_driver_syntax.sh`)
fails. 1,311,416 → **1,311,496**. This is not a bounds violation so much
as the R0398/2026-09-02 erratum's own remedy working as designed: a
release that grows the struct is *made* to notice. Recorded here, and in
a comment at the assertion itself.

**D-2 — `dma_slot_taken`'s audio writer is `aud_service`, not
`aud_tick`.** D11.7 names `aud_tick`; `aud_service` is the function
`aud_tick` calls to perform the slot transfer, and it is where the
transfer actually is (D6's own wording: "at the point where each
actually performs its transfer"). The alternative was to change a static
function's signature so that a grep could find the assignment one frame
higher. `tests/check_blitter_structure.sh` names all four writer
functions explicitly, so the writer-set guarantee is unchanged: four
assignments, four named functions, no fifth.

**D-3 — sprites need only ONE assignment, and it is not at a fetch
site.** It sits immediately after `spr_tick`'s WAIT_VSTART block, where
every remaining path goes on to exactly one of the two `if (can_fetch)`
fetches — so the channel transfers in this colour clock **iff**
`can_fetch` is true there. This keeps D11.7's "one set in `spr_tick`"
literally true where two fetch sites would have needed two.

Nothing else in `src/` changed. `am_bus.c` gained exactly the two lines
D11 licenses. `bpl_tick` and the R0425 prefetch path are untouched.

---

## 6. Test-authoring bugs found and fixed

This project records these rather than silently correcting them.

**T-1 — the structural check counted `am_chipset_reset`'s assignments.**
First run: `blt_claimed` "assigned in 3 places, not 2" and
`dma_slot_taken` "5 assignments". Both were correct counts of the wrong
text: ADR-0036 D1 *obliges* reset to assign every scalar on its own line
(which check (4) of the same script asserts), while D6's "exactly two
places" and D11.7's "exactly four places" are statements about the
running engine. Counting reset in both would make D1 and D6 contradict
each other. **Fixed** by stripping `am_chipset_reset`'s body before
checks (2) and (3), with the reason written into the script.

**T-2 — the double-`btst` compatibility probe outlived its own blit.**
The three DMACONR reads go through the historically faithful ARBITRATED
path, so each *costs* colour clocks and contends with the blit it is
probing; against a 4-word (8-slot) blit BBUSY had already cleared by the
third read. **Fixed** by probing a 1024-word blit. A test bug, not a
model one — and a small demonstration of the Consequences paragraph
ADR-0036 wrote about polling DMACONR through an ARBITRATED window.

**T-3 — the display-DMA contention case ran entirely in vertical
blank.** `bpl_denials > 0` was false because the blit started near vpos 0
and DIWSTRT $2C81 opens the vertical window at line 44, so the bitplane
engine never claimed. **Fixed** by driving to vpos 50 first.

**T-4 — the Copper start-instant assertion assumed the next colour clock
is always open.** On that run the MOVE lands at hpos $04, hpos $05 is one
of the model's three REFRESH positions and hpos $06 is the Copper's own
next fetch. **Fixed** with a bounded search for the first step plus the
explanation in the assertion message. (This is also how F-1 above was
found.)

**T-5 — two AREA shifter expectations were miscomputed while authoring**
(ascending word 1 written $F0F0, correct $FFF0; descending word 1
written $000F, correct $F000). Caught by re-deriving both from D3 step 2
before the first run, so they never failed — recorded anyway, because an
expectation that happens to be corrected before it fires is still an
expectation that was wrong.

**Not a bug, but recorded:** the eight `OCTANTn` constants
simpleline.asm uses come from `hardware/blit.i`, which is **not** in the
Authorized Technical Ground Truth (§4.3.1 admits the hardware manual,
the ROM Kernel manuals and the MC68000 manual — not the AmigaOS include
tree). They were therefore **derived** from ADR-0036 D4's octant rule
applied to the listing's own dx/dy classification, not transcribed from
memory; the derivation is written out in the test file. That is exactly
why the oracle for simpleline is the **line's geometry** — endpoints
exact, one pixel per major-axis coordinate, every lit pixel inside the
Bresenham bound — and not a table of register values. (Emu68 was not
consulted at any point.)

---

## 7. Results

**`cmake --build build --target verify` — GREEN.**

| figure | value |
|---|---|
| suites and checks run by `verify` | **150** |
| `[PASS]` assertions | **27,613** |
| `[FAIL]` assertions | **0** |
| `ctest` | **141 / 141 passed** (140 before this release) |
| new suite `test_blitter` | **214** checks, all passing |
| new check `check_blitter_structure.sh` | **5** checks, all passing |

`test_blitter`, group by group: decode 31, Table 6-2 9, AREA datapath
26, area fill 11, status and interrupts 41, contention 18, **the three
listings 67**, invariance and reset 11.

**C-15 invariance (D11.6) holds.** Every one of the 140 pre-R0426 suites
is green and unmodified — not one existing expectation was touched. The
derive-block move is behaviourally invisible by the structural argument
ADR-0036 D8 gives (only `am_chipset_ipl` reads `chipset->ipl`, and its
sole non-test caller is outside the tick); the new arbiter predicate is
invisible without a blit; DMACONR's composition is `dmacon | 0` when
both scalars are 0. Group 8 asserts it directly: two machines,
byte-identical after a whole PAL frame with display DMA, a Copper list
and sprite DMA all live, BLTEN set and no blit ever started.

---

## 8. What Gate 4 should look at

1. **F-1 first.** ADR-0036's C-BL18 Copper clause needs an amendment
   (Gate 4's finding, Francesco's ratification). Nothing else in D5, D6
   or the conventions register depends on it.
2. **The five renderings of §4**, each of which is an ADR silence the
   implementation had to fill: R-1 in particular is a *behavioural*
   rule, and its correctness rests on node0127's row F and row 1, both
   asserted.
3. **Whether `blt_step_kind`'s R-2 rendering should be stated in D1.**
   It changes what the Gate 4 timing assertions mean.
4. **The three C-BL19 / C-BL11 departures**, now measured rather than
   argued: six of Table 6-2's sixteen rows match the model exactly,
   three print the flush one slot late, seven differ in the last word's
   tail. Group 2 counts all three populations, so a future hardware
   bus-trace oracle can be pointed straight at them.
5. **CC-24's cost is now live.** The model's REFRESH class is three
   slots and the fourth is unplaced, so a blit is offered one more open
   odd slot per scan line than the hardware would give it. Every timing
   assertion in the suite is on the model's grid and says so.
6. **Liveness, as ADR-0036 predicted.** With BLTPRI = 1 a maximal blit
   denies every CPU-eligible slot for ~262,000 colour clocks. The suite
   deliberately uses short blits and a step budget for the contention
   group; a Gate 4 reviewer adding a case should do the same.
7. **`am_chipset.c` is now 5,700+ lines and the split is BLOCKED**, not
   merely deferred: `check_bus_discipline.sh` check (4) exempts that
   translation unit by name, so an `am_blitter.c` would trip the guard.
   Worth a row in the milestone's residual register at Gate 5, with an
   owner and a trigger, since it is a constraint and no longer a trend.

## 9. Bare-Metal Target Validation — recorded, NOT performed

R0426 is host-side only and its release document says so. Nothing on a
Raspberry Pi 4 was run, attempted or simulated. If a target step is ever
opened for this release, what it would have to show is: (a) the new
`am_machine_t` size still outside link.ld's 16 KiB stack — the
`_Static_assert` pair, which the cross build evaluates and which
`tools/check_rpi4_driver_syntax.sh` now evaluates on the host inside
`verify`; (b) a blit under the RPi4 HAL producing the same chip RAM as
the host suite from the same reset posture; (c) that `blt_tick`'s
per-colour-clock cost and the arbiter's third predicate do not move the
frame budget the Machine Timing milestone measured. **That step is
Francesco's alone.**
