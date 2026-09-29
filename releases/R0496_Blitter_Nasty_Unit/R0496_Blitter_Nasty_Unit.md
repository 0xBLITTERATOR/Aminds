# R0496 — The nasty-off release rule at node012B's own unit (ADR-0036 A2)

**OPENED and IMPLEMENTED 2026-09-23**, on the ratification of **ADR-0036
Amendment A2** (Francesco, 2026-09-23: "Ok ratifico ADR-0036, confermo che
su Amiga 500 i buchi non ci sono e si sente tutto alla perfezione"), out of
R0495's investigation. Owner: Custom Chipset erratum (recorded in the active
state file). A `src/` change outside the DTP research track, which touches
nothing here.

## Gate 0 — dependency analysis

R0495's record is this release's Gate 0 (`releases/R0495_Demo_Audio_Gaps/docs/gate0_research.md`):
the source (node012B: a memory cycle is one 280 ns colour clock), the
defect (D7 counted three CPU-eligible slots — 8 CCK per 68000 access
against a nasty-off blit), the demo's replayer that cannot meet its CIA
timer under it, the two host variants, the cross-check. **No new
architecture, no new CPU state**: a ratified convention re-decided by an
amendment already ratified; one new per-clock scalar in the pattern of
`blt_claimed`. Gate Model Policy: the common case — main session. *(Model in
force: Fable; rule 14.)*

## Gate 1 — specification

`specs/blitter_nasty_unit.md`: the count in colour clocks, the release at the
next open slot at either parity recorded in `blt_released`, the bus's
odd-slot admission on that scalar alone, the release decision below the
BLTEN/DMAEN gate, the seven test cases, the acceptance. One consequence
recorded there: inside a running blit a Copper MOVE run no longer starves
the 68000 totally (it takes released odd slots); without a blit nothing
changes.

## Gate 2

The amendment's blind Gate 2 (Opus, `gate-architecture-review`) was running
when Francesco ratified; its verdict lands in
`releases/R0495_Demo_Audio_Gaps/docs/gate2_blind_review.md` and any finding
is applied here as a rule-14 annotation. The specification was reviewed on
the main session against A2's three decisions: each maps to one clause of
§3–§4 and one test.

## Gate 3 — implementation

- `include/aminds/am_chipset.h`: `blt_released` (u8) after `blt_deny_count`;
  the D7 comment rewritten for A2; `am_chipset_blitter_released()` inline.
- `src/machine/am_chipset.c`: reset clears the scalar; `blt_tick` — clear at
  the head; the monitor at EVERY colour clock (count saturating at 3, flag
  cleared); the pause gate; D6's open test; then the release (BLTPRI = 0 and
  count ≥ 3 → count := 0, `blt_released` := 1, no claim, no step); then the
  claim. The unused `eligible` local removed.
- `src/machine/am_bus.c`: `cpu_slot_is_eligible` admits an odd slot when
  `am_chipset_blitter_released`; the `waits++` branch also calls
  `am_chipset_note_cpu_denied`; the R0426 comment that declared that branch
  "deliberately untouched" replaced, not kept beside its contradiction.
- `tests/machine/test_blitter.c:1454–1495`: group 6(b) amended where it
  lives — spent 3, `steal_wait 2 / waits 1`.
- `releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c`:
  the seven cases of spec §5 (43 checks). Two of my first expectations were
  wrong and the model right: case 4 must pay the first cycle's two clocks
  of debt (ADR-0015 D6, settled at the next cycle's head — 5 clocks, not
  3); case 7 must stand past the clock the blitter claimed before the pause
  write. Both recorded in the test's comments.
- `CMakeLists.txt`: executable, `add_test`, the `verify` step, the
  dependency.
- `tests/check_blitter_structure.sh` (added at the errata, A2's blind
  attempt 4 C-2): check (2b) for `blt_released`'s two assignment sites and
  the field in check (4)'s reset list — 8 checks, all PASS.

## Gate 3 annotations (rule 14) — the errata of A2's blind Gate 2, applied here

A2's blind review (attempt 1, Opus) returned after the ratification and
after this release's Gate 3: **FAIL on the supporting text, the unit
(A2.1) endorsed.** Every finding was verified at source by the session and
applied 2026-09-23 as errata marked *[E-n]* in the ratified A2 text, in
R0495's record, and in this tree:

- **E-B5** — the three clauses Gate 3 had rendered in the spec (release
  below the pause gate; the count holds at a closed slot; D6's open test
  before the release) lifted into D7-A2.2, plus the NULL-storage posture
  decided (monitor and release run, the step does not — what the code
  does).
- **E-B4** — A2.3 now quotes F-6 and Figure 6-10, names its deviation as
  **convention C-BL22** (D10) with owner and trigger, and names the
  amendment of **ADR-0015 D4** (a note placed there). The corpus sweep
  (R0495 §4a) found node002A's second statement of the unit and the
  manual's inconsistent parity labels (F-13).
- **E-C6** — three comments that stated the removed bound replaced:
  `am_bus.c` ("the ODD-slot case never reaches here"), `am_chipset.h`
  ("EVEN slots only"; "ONE CALL SITE … not reported … ONLY at
  CPU-eligible"), and `blt_tick`'s block comment items 3 and 4.
- **E-C2** — the rate is one access per **5** CCK at either phase (3
  unsatisfied + the access's 2); spec §1 and §4 corrected.
- **E-C7** — three uncontended-path costs named, not one (spec §6, A2.5).
- **E-M2** — the blit-span probe re-run on the merged code
  (`docs/gate4_blit_spans_3804_3805.md`): the demo's copy now ends at vpos
  280–281 instead of 220–222 — 60 lines longer, still 20 lines before its
  next BLTSIZE at vpos 301. A fidelity observation worth its own line: a
  rule more generous to the 68000 than A2 (WinUAE's) would lengthen it
  further; the margin is C-BL22's trigger territory.
- Register rows appended (E-C4): C-BL2 in two closed state files and D10;
  H-3 in `CORRECTNESS_CAMPAIGN_STATE.md`.

## Evidence

| criterion | result |
|---|---|
| the seven cases | `test_blitter_nasty_unit`: **43 checks, 0 failures** |
| the amended group 6(b) | `test_blitter`: 214 checks, 0 failures (`ALL BLITTER CHECKS PASSED`) |
| the structure check | `tests/check_blitter_structure.sh` inside `verify`: PASS |
| host `verify` (fresh Release build `build-verify-r0496`) | **rc = 0, 29,642 `[PASS]`, 0 `[FAIL]`** (R0489's 29,568 + this suite's lines; a first run died on a `(` in the new echo line, fixed) |
| the demo, frames 3500–5000 (`docs/gate4_audiotap_3500_5000.txt`) | **0 HOLD runs ≥ 20 ms** (R0495 baseline 77, longest 159.7 ms) |
| the demo, frames 7400–9300 (`docs/gate4_audiotap_7400_9300.txt`) | **0 HOLD runs ≥ 20 ms** (baseline 42, longest 319.3 ms) |
| cross build, image `r0496-bench` (Wb13_1.adf) | rc = 0, `kernel8.img` **896,932 bytes** (+256 over R0489's 896,676) |
| boot-image check (cross tools) | **40 PASS, 0 FAIL** |

Determinism: every blitter scalar remains an `am_chipset_t` scalar, so the
cross-instance memcmp suites cover `blt_released` (they ran inside
`verify`).

## Gate 4 — the board (Francesco)

**DONE 2026-09-24** (`docs/board_sitting_2026-09-24/`): *"Adesso non ho più i
problemi riscontrati in precedenza"* — the gaps at t = 75–95 s and
t = 150–185 s are gone; `ratio=100`, `late=0` through both windows. A
residual crackle he hears, mostly early, is R-AUD1's fourth reading in the
state file (not this release's subject). The heavy phase read `ratio` 95
with a sprint to 118 afterwards — recorded there too, with the question
whether A2's larger CPU share moved it.

As written before the sitting:

`NEXT_BENCH_SITTING.md`: boot `r0496-bench`, run the demo, listen at
t = 75–95 s and t = 150–185 s. Owed reading: **gaps or none**. Optional in
the same sitting: the R-PO stage's ladder, to measure A2.5's three
uncontended-path costs (E-C7) rather than assert them. The image was
rebuilt after the errata (comment-only source changes) and is byte-identical.

## Gate 5

After the board: freeze; move A2's Gate 2 history to
`releases/R0495_Demo_Audio_Gaps/docs/adr_history.md` (the ADR keeps clean
text); close the R-AUD1 demo line in the state file (the Workbench-idle
late fields remain a separate item).

---

## Gate 5 — FROZEN 2026-09-24 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

Declared frozen in the register and in commit `d077e3a4` on 2026-09-24; this block was owed to the document. §32.1 functional: ADR-0036 A2 implemented — the nasty-off monitor counts colour clocks at node012B's own unit (commit `b4145f57`; `test_blitter_nasty_unit` 43/0 in its own directory). §32.3 validation: host `verify` green (Gate 3's row); bare-metal 2026-09-24 — `r0498-bench`: **the audio gaps are gone** (the residual crackle attributed to the demo's own material, then to the missing output filter — R0498), and `r0498-stage`: the ladder at identical guest workload (`steps=26885971`, `cck=134784170` on both dates), RTF-3 closing at capacity 131 against the binding 115. Evidence: `docs/gate4_*` here and `releases/R0498_Audio_Output_Filter/docs/board_sitting_2026-09-24/`. The three-point cost of the rule was attributed by R0499-OQ1 (+15.1 % guest `steps` in the heavy phase: correctness, not a defect). §32.4: **C-BL22** in the register.
