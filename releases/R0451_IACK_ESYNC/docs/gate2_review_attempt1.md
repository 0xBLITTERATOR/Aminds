# R0451 Gate 2 — Architecture Review, attempt 1 (blind): ADR-0024 Amendment A1, the autovectored interrupt acknowledge as an E-synchronized cycle

**Reviewer:** `gate-architecture-review` subagent, invoked by the R0451
session, 2026-09-10/11. **Blind:** no expected verdict was given.

**Model and effort (rule 14, §7.2), stated before anything else.** This
Gate ran on the subagent's frontmatter default, **Opus** (the serving
model identifies as `claude-opus-5`). The Machine Timing design-phase
override does not apply: that phase closed 2026-08-24 (`CLAUDE.md`), and
`HISTORICAL_BOOT_MILESTONE_STATE.md` ("Model policy") gives this
milestone no pin. No Fable→Opus substitution happened, and none was
needed. Effort: neither settings file in force has an `effortLevel` key.
The repository's `.claude/settings.json` holds only `permissions`. The
user-level file holds `permissions`, `model`
(`claude-fable-5-1[1m]`, the main session's) and a notification flag.
So the effort actually applied cannot be read from the settings, and it
is not asserted here. Escalation basis: Gate 0 §5 (rule 13: a new
bus-cycle kind on the timed bus path; a ratified convention overturned).
Per this Gate's charter, that finding is not re-litigated.

**Scope reviewed.** `docs/adr/0024-e-synchronized-access.md`
lines 277–416 (Amendment A1) and the in-place D5 correction
(lines 149–155), read against the rest of ADR-0024 as ratified context.
Also read: the R0451 release document; `docs/research_gate0.md`,
`docs/blast_radius.md` and `docs/evidence/` (scratch diff, verify
summaries, boundary-poll probe, exposure counts, Kickstart outputs,
sweeps); ADR-0012, 0013, 0014, 0015, 0016, 0022, 0023 and 0035 at the
passages named below; `src/machine/am_bus.c`, `am_memory.c`,
`am_cpu.c` and `am_machine.c`; `tests/check_bus_discipline.sh`;
`tests/machine/test_machine_boundary_poll.c` and its git history;
R0353's frozen `tests/README.md`; the Manifest v1.3 (§7.3, §7.5, §11.2,
§14.2–14.4, §15.6, §16.2–16.3, §17.6, §24.2–24.3, §36.2); and the
Gate 0 research protocol.

**Primary sources, re-obtained rather than trusted.**
`docs/evidence/folio_um.txt` is a physical-page → folio map, not the
manual's text, so quotations cannot be checked from the repository alone.
I re-fetched both manuals from `cache.nxp.com`. The hashes match the
Gate 0 record: UM `MC68000UM.pdf` sha256 `89b690b1…efda18e1`, 2,318,145
bytes; PRM `M68000PRM.pdf` `06e4864b…9914661f`, 4,725,896 bytes. I
extracted both with the Gate 0's own committed tools (`pdftext.py`,
`split_pages.py`, `pdfdecrypt.py`; the PRM's empty user password verified
OK). I decoded the UM's scanned Appendix B (image objects 685/689/693 =
pp. B-3/B-4/B-5) with R0408's committed `g4dec.py`, read the pages as
images, and re-rendered Figure 5-11 with `pdfdraw.py`. All of this
happened in my scratchpad; nothing was added to the repository except
this file.

---

## 1. Verdict

**FAIL, bounded remediation.** This is a recommendation to Francesco;
final approval is his (Manifest, *Human and AI Collaboration*; Roadmap
§3).

**The engineering is right, and I endorse its direction.**
- The mechanism works as claimed. Performing the acknowledge as one
  granted ESYNC word cycle, with D4's accounting untouched, yields
  exactly `20 + dur + slot wait` CCK, the manual's `40 + L` clocks. I
  re-derived this from the code (§5.B), and all nine measured values in
  `blast_radius.md` §2 reproduce from the rule by hand, as do three of
  the P1 values.
- Every source quotation is carried by the page it cites, apart from one
  non-verbatim fragment (M-1).
- The D5 correction (PRM → UM) is correct. The PRM has no Table 8-14 and
  no execution-time tables at all; the UM prints the table at p. 8-11.
- The "40 + L" composition is a fair reading.
- The new entry point is correctly layered and bounded.
- "No new ADR" is the right conclusion.
- The measured blast radius is honest as far as it goes: 1 of 167
  commands moves, no golden moves, Kickstart 1.3's hand is
  pixel-identical.

**The amendment cannot go to ratification as written.**
- **One blocking defect (B-1):** A1.2.6 cites Manifest §11.2 for a
  claim §11.2 does not carry. Under Francesco's standing ruling of
  2026-09-06 this is blocking whatever its weight.
- **Eight conditions (C-1…C-8):**
  - **C-1:** the approval Francesco is asked to give is understated. At
    least eleven assertions must change, not nine: two pass today only
    by comparing constants that A1 makes false.
  - **C-2:** HYP-VPA1's impact statement is wrong in shape.
  - **C-3:** C-IA1 is labelled a convention over a silence, but both
    layers of Figure 5-11 show a non-zero step before the acknowledge,
    and P0 collapses it.
  - **C-4:** keeping X-C7 as CONVENTION rests on a ground ADR-0014 does
    not recognise.
  - **C-5:** the bus-discipline guard passes "unchanged" because it
    cannot see the new timed entry point.
  - **C-6:** several ratified passages that A1 contradicts are not
    named.
  - **C-7:** A1 has no Future implications section (§7.5).
  - **C-8:** the purpose-built acceptance tests are not specified.

None of these moves the design. All are repairable in one revision of
the amendment text plus one re-read of the Gate 0 casualty inventory.
No re-measurement is required unless C-4 is resolved toward EXACT (then
one `verify` re-run confirms the three extra casualties).

---

## 2. What is genuinely new

1. **The first timed bus cycle that is not a memory access.** It is a
   CPU-space cycle (FC2–FC0 = 111), issued outside ADR-0016's window
   table, with no storage transfer, through a thirteenth memory-module
   entry point (`am_memory_iack_cycle`). Every earlier timed cycle
   resolved its class from the address (`resolve_timed_cycle`,
   `am_memory.c:179-191`).
2. **The ESYNC class reached by something other than a window.**
   ADR-0024 D1 (`:73-77`) defined ESYNC's membership as "the two CIA
   windows".
3. **A phase-sensitive cycle inside the exception entry.** Until now the
   entry's internal cycle order was a placement matter with "totals
   unaffected" (ADR-0015 Future Implications, `:472-475`). From A1 on,
   the placement chooses the acknowledge's E phase, so it moves the
   entry's total.
4. **A ratified convention's meaning overturned.** X-C7 changes from
   "the printed figure as the whole cost, its footnote unsatisfied" to
   "the printed figure with its footnote's condition composed".
5. **An implicit premise numbered.** HYP-VPA1 is the premise every CIA
   access has rested on since R0408.

**Not new:** CPU state (none); machine state (none, since the cost is
computed from `cck`, as D2 already does); HAL surface (none);
accounting (D4 unchanged); cost function and parity (D2, D3/CC-11
unchanged).

---

## 3. Priority order (§7.3) and the boundaries in force

**§7.3, in order:**
- **Historical Fidelity: gain.** A one-sided bias of 3..7.5 CCK per
  autovectored entry is removed. Kickstart 1.3 takes 1,064 entries in
  20 s (measured). The entry's total becomes the manual's `40 + L`.
  Residual fidelity items, all numbered or to be numbered: C-IA1
  (placement), HYP-VPA1 (VPA timing), CC-11 (parity), and X-P16's
  remainder (the handler-prefetch pair).
- **Architectural Correctness: the layering is right, with defects.**
  - The CPU decides that it acknowledges and at which level (its own
    pins: FC, A3–A1).
  - The board, which is the memory module as owner of the A500 decode,
    supplies the A500's answer: VPA terminates the cycle, hence ESYNC.
  - The bus sees one ESYNC word cycle and learns nothing about
    interrupts.
  - The defects are in the record around it: C-4 (kind), C-5 (guard),
    C-6 (unnamed ratified passages).
- **Maintainability: good.** One function, one call site, no state. P0
  also avoids the hidden static that the P1 probe needed
  (`g_r0451_iack_level` in `scratch_iack.diff`). That is a §15.6/§16.3
  argument in P0's favour which the amendment does not make.
- **Reproducibility: unchanged.** The cost is a function of `cck`, and
  there is no new state. All 66 golden files are unchanged, and so are
  the three frozen guests and `execution68k` (measured, zero
  acknowledges).
- **Performance: no measurable host effect** (5 alternating runs, noise).
  Host-only is defensible: the path runs about 53 times per second of
  Amiga time.
- **Development Convenience:** not invoked as a reason. The one place
  something like it appears is P0's "smallest change" (C-3), which is a
  Maintainability argument and sits below Fidelity.

**Boundaries:**

| boundary | touched? | how |
|---|---|---|
| §14.2 Layer Responsibility | yes, respected | the acknowledge decision stays in the CPU (`am_cpu_request_autovector_interrupt`); the A500's VPA answer lives in the board decode (memory module); the bus stays interrupt-agnostic |
| §14.3 No Leakage | respected | no CPU knowledge of E; no bus knowledge of interrupts; the class is fixed where the board is modelled |
| §14.4 HAL | untouched | host-only; no target-visible effect found (`blast_radius.md` §6) |
| §15.6 State Ownership | respected | P0 adds no state; the scratch's static exists only for the P1 probe and must not ship |
| §16.2 Component Isolation | respected | no new edges or includes: CPU → Memory → Bus already exist |
| §16.3 No Hidden Coupling | **two couplings** | (a) the trace identification pair (address `$FFFFFx`, class ESYNC) depends on ADR-0016's class column; A1.2.8 states it, and the map is frozen (ADR-0016 `:122-141`); (b) **the participant guard cannot see the new timed entry point — C-5** |
| ADR-0015 D13 | respected | (i) `am_cpu.c` still makes zero storage-sextet calls (the new function is not in the sextet); participants still cannot reach the CPU; ADR-0012's mask-update invariant is untouched (P0 sits before `am_cpu_raise_exception`, `am_cpu.c:2012-2023`) |
| ADR-0015 D6 (failure) | respected | an acknowledge that fails mid-wait leaves its grant charged, charges no remainder, updates no mask and publishes nothing; `am_machine.c:301-314` applies unchanged |

---

## 4. Is a new ADR required (§7.5)?

**No. The amendment is the right shape, and the conclusion is justified
as follows:**
- D5 (`:173-174`) named this exact resolution: "a dedicated release makes
  the entry's IACK cycle ESYNC, reusing this mechanism unchanged".
- The cost, parity, anchor and accounting are ADR-0024's and are reused
  unchanged (Gate 0 §3's table, verified in §5.B).
- The one new interface exists only to reach D2 from a cycle that has no
  window.
- ADR-0024 itself set the precedent: one ADR amending ADR-0016 D1/D3 and
  ADR-0015 D4 as named §24.2 redefinitions.

**Two conditions on the shape:**
- **C-6:** A1 must carry the explicit *Amends:* list that ADR-0024's own
  header carried (`:24-49`).
- **C-7:** §7.5 requires "future implications", and A1 has no such
  section.

---

## 5. The six questions, answered

### A. Sources

**Every A1 quotation, checked against the page it cites** (physical page
→ folio per `folio_um.txt`):

| A1 claim | cited | what the page carries | result |
|---|---|---|---|
| a CPU-space read (A1.1) | UM p. 5-9 | "A CPU space cycle, indicated when the function codes are all high, is a special processor cycle. … Only the interrupt acknowledge cycle, in which A16–A19 are high, applies to all the microprocessors described in this manual." | carried |
| word-strobed; VPA instead of DTACK; vector generated internally (A1.1, A1.2.1) | UM p. 5-10 | "the interrupting device asserts VPA instead of DTACK"; "This is generated internally by the microprocessor when VPA (or AVEC) is asserted"; "both data strobes are asserted due to the microcode used for exception processing" | carried, verbatim |
| an M6800 read cycle (A1.1) | UM p. B-4 (scan) | §B.2: "VPA is asserted, and the processor (or external circuitry) asserts VMA and completes a normal M6800 read cycle as shown in Figure B-6." | carried |
| 10..19 clocks by VPA against E (A1.1) | Figures B-4/B-5 (p. B-3, scan) | axes read from the decoded image: B-4 `S0 S2 S4` + 6 `w` + `S6` = 10; B-5 `S0 S2 S4` + 15 `w` + `S6` = 19 | carried |
| B-6 draws one 14-clock instance | Figure B-6 (p. B-5, scan) | `S0 S2 S4 S6` (NORMAL CYCLE), then `S0 S2 S4` + 10 `w` + `S6` (AUTOVECTOR OPERATION) = 14 | carried |
| Table 8-14 `44(5/3)` and footnote (A1.1, D5 bracket) | UM §8.12, p. 8-11 | "Interrupt 44 (5/3)*"; "* The interrupt acknowledge cycle is assumed to take four clock periods." | carried, verbatim |
| §8's opening rule (A1.1) | UM p. 8-1 | "In this data, it is assumed that both memory read and write cycles consist of four clock periods. A longer memory cycle causes the generation of wait states that must be added to the total instruction times." | carried; A1's paraphrase drops "memory" (M-2) |
| the address (A1.2.1) | UM p. 5-10, p. 3-4 | p. 5-10 "places the level … on address bits A3–A1 and drives all other address lines high"; p. 3-4 "address lines A1, A2, and A3 provide the level number … and address lines A23–A4 and A0 are driven to logic high" | carried; the "no A0 pin" half is sourced by Figure 3-1 (p. 3-1, "ADDRESS BUS A23–A1"), which A1 does not cite (M-3) |
| CIA select (A1.2.2) | AHRM node014B | "The system hardware selects the CIAs when the upper three address bits are 101." | carried (read in the session's node cache) |
| VMA caution (A1.2.2) | UM p. B-5 (scan) | "Since VMA is asserted during an autovector operation, care should be taken to prevent an unintended access to the device." | carried |
| the ASAP premise (A1.2.5) | UM p. B-4 (scan) | "When external circuitry asserts VPA as soon as possible following the assertion of AS, the assertion of VPA is recognized on the falling edge of S4. In this case, no extra wait states are inserted (waiting for the assertion of VPA). The only wait states inserted are those required to synchronize with the E clock." | carried; **one fragment inside quotation marks is not verbatim**: A1 writes "it is recognized", the page "the assertion of VPA is recognized" (M-1) |
| Figure 5-11's order (A1.2.4) | UM p. 5-10 | brackets from the text layer: "LAST BUS CYCLE OF INSTRUCTION (READ OR WRITE)", "STACK PCL (SSP)", "IACK CYCLE (VECTOR NUMBER ACQUISITION)", "STACK AND VECTOR FETCH"; re-rendered line art: AS negated under "STACK PCL" | carried; what it implies for the offset is C-3 |
| H-6's trigger (A1.1) | milestone register | `CUSTOM_CHIPSET_MILESTONE_STATE.md:579`: "no later than the Historical Boot milestone opens" | carried, verbatim |
| **Manifest §11.2 (A1.2.6)** | Manifest `:1294-1307` | a five-item source-of-truth order after freeze; nothing about editing frozen artifacts or about approval | **NOT carried — B-1** |
| ADR-0024's casualty precedent (A1.2.6) | ADR-0024 `:218-221` | real; R0408's commit `8842a58c` edits R0355's `test_memory_map.c` and makes the probe "state its phase" | real |

**The D5 correction (PRM → UM) is correct.**
- I extracted the PRM myself: 646 pages, 644 with a text layer.
- Its Section 8 is "INSTRUCTION FORMAT SUMMARY" (physical pp. 557–596).
  The only `Table 8-n` captions in the whole text layer are Table 8-1
  (Conditional Predicate Field Encoding) and Table 8-2 (Operation Code
  Map).
- `Table 8-14`, `Table 8-1[0-9]`, `execution times?` and `44 ?\(5/3\)`
  each match zero pages.
- So the PRM has no Table 8-14 and no execution-time tables. The UM
  carries Table 8-14 at physical p. 127 = p. 8-11, with §8.12's header
  on p. 8-10.
- The Gate 0's repository sweep (`sweep_prm_table_8_14.txt`: two
  patterns, the same two files) agrees with my read.
- The bracket's second clause is also right. Table 8-14 and Appendix B
  are the same manual, so "two authorized sources … in tension" was
  never the situation; a conditional figure and its condition compose.

**"40 + L" is a fair reading.**
- The footnote fixes the acknowledge's assumed length (4 clocks) inside
  the 44.
- p. 8-1's rule says wait states from a longer cycle are added to the
  total.
- So the entry is 44 − 4 + L = 40 + L.
- The one bridge the text should state (M-2): p. 8-1 speaks of "memory"
  cycles, and the acknowledge is a CPU-space cycle. The table itself
  supplies the bridge, because it counts the acknowledge among its five
  reads. The Gate 0's decomposition shows this: (5/3) = 32 bus clocks +
  12 internal; the MC68008's Table 7-15 "Interrupt 72 (9/6)*" = 60 + the
  same 12 (p. 7-11, verified); the MC68010's Table 9-19 "Interrupt* 46
  (5/4)" with "The interrupt acknowledge and breakpoint cycles are
  assumed to take four clock periods" (p. 9-13, verified).
- I also confirmed F-IA3's side note: Table 7-15's single-asterisk
  footnote is not printed on p. 7-11.

### B. Mechanism: does one granted ESYNC word cycle, with D4 unchanged, yield 20 + dur (+ slot wait)?

**Yes. Derived from the code:**
- `am_machine_step` zeroes `cpu_word_cycles` at the step's start
  (`am_machine.c:209`). The previous boundary has already settled all
  debt (`am_bus.c:849`).
- The acknowledge (P0) enters `am_bus_cpu_cycle`. `settle_debt` finds
  nothing (`:441`). ESYNC skips the eligibility loop (`:463`). The cycle
  is counted before any wait (`cpu_word_cycles++`, `:564`). The whole
  duration `dur = 5 + ((5 − cck%5)%5)` is elapsed before return
  (`:587-613`). No debt is left, and the step is now at the anchor.
- `am_cpu_raise_exception` then performs:
  - the vector `read32` (`am_cpu.c:1874`): two chip-RAM word cycles,
    ARBITRATED, so an odd anchor hpos costs one H-3 parity CCK before
    the first;
  - the PC `write32` and the SR `write16` (`:1884-1893`): three more
    cycles, back to back on alternate slots.
  - That is 5 cycles × 2 CCK = 10 CCK, plus that parity wait.
- The boundary charges `22 − 2·6 = 10` CCK (`am_bus.c:864-883`).
- Total: `dur + w + 10 + 10 = 20 + dur + w`. In clocks this is
  40 + 2·dur, with 2·dur = L ∈ {10, 12, 14, 16, 18}: the manual's 40 + L
  under CC-11.
- ADR-0015 D5(iii)'s invariants hold: 4·(5+3) = 32 ≤ 44, and 6 real
  cycles ≤ r + w = 8.

**The nine measured values, recomputed independently** (hpos = cck in
these line-0 tests):

| check (line) | boundary (mod 5) | dur | anchor | parity CCK | 20 + dur + w | measured P0 |
|---|---|---|---|---|---|---|
| :471 | 28 (3) | 7 | 35 odd | 1 | 28 | 28 ✓ |
| :495 | — | — | — | — | 6 cycles | 6 ✓ |
| :500 | 28 (3) | 7 | 35 | 1 | 7+1+10 = 18 real bus | 18 ✓ |
| :551 | — | — | — | — | 6 | 6 ✓ |
| :689 | 23 (3) | 7 | 30 even | 0 | 27 | 27 ✓ |
| :740 | 20 (0) | 5 | 25 odd | 1 | 26 | 26 ✓ |
| :765 | 52 (2) | 8 | 60 even | 0 | 28 | 28 ✓ |
| :786 | 28 (3) | 7 | 35 odd | 1 | 28 | 28 ✓ |
| :796 | 64 (4) | 6 | 70 even | 0 | 26 | 26 ✓ |

- P1 spot-checks reproduce as well: :689 → 29, :765 → 30, :796 → 28.
- The Kickstart histogram sums to 1,064, with mean
  7,361 / 1,064 = 6.92 CCK, as recorded.
- A scope note for C-8: A1.1's "a slot-parity CCK when the anchor falls
  odd" is the uncontended, chip-RAM-vector case. With the overlay
  asserted, the vector read is UNCONDITIONED and there is no parity CCK;
  under DMA load `steal_wait` adds more. A1.2.3's "(+ any slot wait)"
  covers both cases.

### C. The new entry point

- **Bypassing the window table is correct.** `$FFFFF0 | L<<1` falls in
  ADR-0016's ROM row (`am_memory.c:126`, UNCONDITIONED). Through the map
  it would be a 2-CCK ROM read, the silently wrong class (§7.2). The
  class belongs to the cycle's termination (VPA), not to its address.
- **It is sufficiently bounded:**
  - no transfer, because the vector is internal (p. 5-10);
  - the class is fixed where the board is modelled;
  - the bench posture is the same no-op every accessor already has
    (`bus_cycle`, `am_memory.c:799-801`);
  - the accessors' failure contract applies, with one gap: the scratch
    masks the level (`level & 7u`) where the contract requires rejection
    before time moves (M-4).
- **ADR-0015 D13 holds** (§3).
- **The bus-discipline checks pass, but for the wrong reason.** Check
  (3) guards the Memory → Bus → Chipset → Memory chain's termination by
  forbidding participants to call a *timed* accessor, with the pattern
  `am_memory_(read|write)(8|16|32)[[:space:]]*\(|am_bus_…`
  (`tests/check_bus_discipline.sh:128`). `am_memory_iack_cycle` is a
  timed accessor, since it calls `am_bus_cpu_cycle`, and the pattern
  cannot match it. "Passes unchanged (measured)" therefore shows a blind
  spot, not compliance. **C-5.**
- **"CPU space is not a window" is right in substance.** ADR-0016's table
  decodes by address alone because the model carries no function code,
  and the A500's one CPU-space cycle is issued outside it. As a one-line
  extension it must be anchored to what it limits: D1's U1 sentence
  "each cycle resolves its own masked address against the table"
  (ADR-0016 `:155-163`) and D2's "One shared resolver feeds all twelve
  accessors … timing class, per 16-bit cycle" (`:165-167`). It must also
  say that the map's rows, frozen by Francesco on 2026-09-02
  (`:122-141`), are untouched. **Part of C-6.**

### D. Conventions

**C-IA1 is honestly disclosed, but mislabelled.**
- Re-rendering Figure 5-11 confirms the Gate 0's description. Under
  "STACK PCL (SSP)" the line art keeps AS negated, an interval of about
  two clocks by the drawn clock. The text-layer axis instead has a
  second full `S0…S7` run before `S0 S1 S2 S3 S4 w w w w S5 S6`.
- The layers disagree about **what** precedes the acknowledge: idle time
  or a bus cycle. They agree that **something of non-zero length**
  does. P0's offset is zero, which neither layer shows.
- By B-iii, two layers that agree on "non-zero" are not abstentions on
  that question. So C-IA1 departs from the figure; it is not a
  convention over a silence.
- The honest argument exists, and the amendment does not make it. The
  model front-loads each step's bus cycles and elapses internal time at
  the end (`am_bus.c:876-883`; H-2's standing convention). ADR-0015
  already records the entry's push-order deviation (`:472-475`). Under
  those two, P0 is H-2 applied to the acknowledge. **C-3.**
- The trigger and owner are sound in substance; only the owner's name
  needs fixing (M-6).

**P0 really is the smaller change.**
- One call is added before `am_cpu_raise_exception`, the primitive every
  exception shares. It sits outside the ADR-0012 window between that
  call's AM_OK and the mask update.
- P1 would need either a flag or a signature change inside the shared
  primitive. The scratch used a static global to do it.

**HYP-VPA1's scope claim is true of the code.**
- Both CIA rows are ESYNC (`am_memory.c:117-118`).
- Every ESYNC cycle's cost (`am_bus.c:587-590`) is the
  VPA-recognised-at-S4 case, which is also the 5-CCK second cycle of a
  long access.
- So the premise does cover every CIA access since R0408.
- **Its impact statement is wrong in shape. C-2.**

**Keeping X-C7 as CONVENTION is not coherent on the ground given. C-4.**

### E. The named casualty

- **The ADR-0024 precedent is real.** ADR-0024 `:218-221`; R0408's
  commit `8842a58c` edited R0355's `test_memory_map.c` and made its
  probe state the phase derived from the rule. A closer precedent
  exists: R0425/ADR-0035 edited **this same file** (`4e4bda22`), moving
  exact-CCK assertions resting on a convention its ADR discharged.
  `STOP_STEP_CCK` went 4 → 2 and X-C1 went CONVENTION → EXACT, under
  ADR-0035's "declared, expected churn" (`:274-279`).
- **The "re-derive from the rule, not from output" obligation is right in
  principle but incomplete:**
  - The casualty set was taken from the failing checks. Two
    passing-but-false assertions are missing (C-1).
  - Two of the nine sit at boundaries that moved because earlier entries
    in the same test grew: :765 (48 → 52) and :796 (58 → 64). Their
    re-derivation must chain through those earlier entries (C-8).
  - The expected values should be computed from the rule in the test,
    not copied as literals (C-8).
- **The approval request is misattributed (B-1), and its framing is
  inconsistent with the file's history (C-1).**
  - The nine assertions live in the live `verify` file, which R0353
    contributed. R0353's frozen record names it (its `tests/README.md`,
    "135 checks"; freeze commit `36fb127a`).
  - Eight later releases have edited that file without a frozen-suite
    approval: R0355, R0357, R0358, R0406, R0407, R0409, R0410 and R0425.
  - Asking Francesco explicitly is good practice. The rule it rests on
    is §36.2, not §11.2, and A1 must state which reading of it governs.

### F. Completeness, X-P16, §6.5, §7.5

- **Ratified passages contradicted and unnamed:** ADR-0013 D3's accuracy
  classification; ADR-0015 D3, its Consequences' accuracy line and its
  Future Implications; ADR-0016 D1/D2; ADR-0014 D2 and its Consequences;
  ADR-0012's scope sentence; ADR-0024 D1, its Alternative (C) and D5's
  H-6 disposition. A1.4 covers them only by a range ("ADRs 0012–0016")
  without saying which passages move or what each annotation will say.
  **C-6.**
- **Code-comment sweep.** `blast_radius.md` §7 is adequate, with two
  function-header sites added: `am_memory.c`'s file header (`:11-37`,
  "the six public accessors … the CPU's TIMED bus-cycle path"; "Both CIA
  rows carry the third access class", no longer ESYNC's only members)
  and `am_machine.c:317-319` ("Its frame pushes and vector read already
  ran as timed bus cycles through the six accessors").
- **The X-P16 remainder is stated correctly, measured against the code.**
  - `am_cpu_raise_exception` performs two reads (`read32`, `:1874`) and
    three writes (`:1884-1893`).
  - The interrupt entry is not reached through
    `am_cpu_execute_instruction`, so the tail fetch-ahead
    (`am_cpu.c:55971-55990`) never follows it.
  - The suite's constants agree: `ENTRY_REAL_READS 2u`,
    `ENTRY_REAL_WRITES 3u` (`:114-115`).
  - With the acknowledge the entry is (3/3). The handler-prefetch pair
    is the remainder, and ADR-0035's "(4/3)" (`:155-160, 175-176`) is
    wrong for the interrupt entry. A1.2.7 annotates it from the
    measurement, which is the right repair.
- **§6.5: minimal.** One function, one call site, the X-C7 cell
  unchanged, no state. C-4's EXACT option is also small.
- **§7.5: right shape** (an amendment), but it lacks Future implications
  (C-7) and an Amends list (C-6).

---

## 6. Findings

### BLOCKING

**B-1. A1.2.6 cites Manifest §11.2 for a claim §11.2 does not carry.**

ADR-0024 `:375-376`: "Editing a frozen release's suite requires
Francesco's explicit approval (Manifest §11.2)".

What §11.2 actually contains (Manifest `:1294-1307`, "Authority After
Release Freeze"): a source-of-truth order (frozen Manifest, frozen
release documentation, approved specifications, validation evidence,
implementation state) and one sentence on reading implementation through
documented intent. It says nothing about editing frozen artifacts and
nothing about approval.

The rule the amendment needs is **§36.2** (Manifest `:3676-3697`):
"Future releases must preserve previous validated baselines unless
intentional architectural evolution is approved. Breaking a validated
baseline requires documentation of reason, expected impact, migration
strategy and validation approach. Frozen releases must remain immutable.
The following artifacts must not be modified: … Acceptance Tests …".
§24.2 (`:2447-2451`, "explicitly redefine it through a controlled
release") is the other half.

Under Francesco's ruling of 2026-09-06 this is blocking regardless of
weight, and precedent does not downgrade it.

**The same defect in the documents under review:**
- `research_gate0.md:46` "(frozen, §11.2)" and `blast_radius.md:241`
  "never edited, §11.2": live documents of this release, to be corrected
  in place.
- The ratified ADR-0024 D5 `:180-181`, "(the frozen R0353 folder is not
  edited, §11.2)". This is the same D5 the amendment already annotates
  for F-IA4, so it can be annotated the same way.

**Beyond this Gate's scope, for the register.** The same shorthand
appears in **58 tracked files**. My sweep: pattern
`(§|Sec\.? ?|Section )11\.2`, `LC_ALL=C /bin/grep -a`, a per-file
count. The hits include the live `src/machine/am_cpu.c:11833` and
`HISTORICAL_BOOT_MILESTONE_STATE.md:29`. Frozen and closed files are
not edited. The live ones need a register row with an owner and a
trigger, such as a housekeeping sweep. Each hit is flagged by pattern
and belongs to the same class; I did not read all 58.

### CONDITIONS (apply in the same revision)

**C-1. The approval scope is understated, and its framing is inconsistent with the file's history.**

*(a) The count.* Francesco is asked to approve "nine assertions"
(`:282-284`, `:365-378`). Reading the suite, **eleven** assertions
encode the entry shape A1 changes: `test_machine_boundary_poll.c` :471,
:495, :500, :503, :551, :556, :689, :740, :765, :786 and :796. Nine fail
on the scratch. Two pass only because they compare constants:
- **:503**, `X_C7_TOTAL_CCK - ENTRY_GRANTED_CCK == ENTRY_REMAINDER_CCK`,
  is the five-cycle split 22 − 10 = 12. Under A1 the nominal split is
  six cycles, 12 CCK, remainder 10.
- **:556**, `r == ENTRY_REAL_READS + 3u`, carries the narration "THREE
  fewer read cycles … the interrupt-acknowledge cycle this model does not
  perform at all (-1, …; H-6 open)". That is false under A1. Once
  `ENTRY_REAL_READS` (:114) is corrected to 3, which :551's revision
  requires, the expression fails (5 ≠ 6) and must become `+ 2u`.

`blast_radius.md` §2/§7 filed these as narration. They are assertions.
The protocol's Family A corollary (b) says a blast-radius inventory is
itself a completeness problem; taking it from the failing set alone is
the A3 mechanism again.

Repair:
- Correct `blast_radius.md` §2/§7. This sends one Gate 0 item back: a
  re-read, not a re-measurement.
- Name the true set in A1.2.6: at least 11 assertions, plus the
  constants at :96–115.
- State that number in the approval request.

*(b) The framing.* The file is the live regression suite R0353
contributed. R0353's frozen record, its folder (`tests/README.md`) and
its freeze commit `36fb127a` are what stay immutable, and they are not
touched. The live file has since been edited by eight releases:
`a7acd779` R0355, `b737ca83` R0357, `e4e32ac3` R0358, `446fae23`
R0406, `819a02bc` R0407, `f282637e` R0409, `120a1743` R0410 and
`4e4bda22` R0425. The last of these changed exact-CCK assertions under
ADR-0035 with no separate approval.

A1 must say which reading governs:
- **(i)** The project's practice. A later release may re-derive the live
  suite's assertions as named casualties of a ratified ADR, and
  ratification supplies §36.2's "approved evolution". The closest
  precedent is ADR-0035/R0425: the same file and the same kind of edit.
- **(ii)** A stricter reading. Then the eight earlier edits were
  unrecorded deviations, and A1 must name them.

The explicit ask to Francesco can stay under either reading.

**C-2. HYP-VPA1's impact is wrong in shape.**

A1.2.5 (`:362-363`) says "a later VPA would lengthen every ESYNC cycle
by the same delay"; F-IA2 (`research_gate0.md:139-143`) says the same.

Under D2's own rule (`am_bus.c:587-590`), the cycle ends at the first
anchor at or after start + 5 CCK. A VPA recognised d CCK late raises
that minimum to start + 5 + d, and the cycle still ends on an anchor.
Each cycle is therefore either unchanged or exactly one E period (5 CCK
= 10 clocks) longer, depending on its start phase. Only the **mean**
over uniformly distributed phases equals d. Computed by start phase
0..4:

| delay d | increase by phase 0..4 | mean |
|---|---|---|
| 1 | [+5, 0, 0, 0, 0] | 1 CCK |
| 2 | [+5, 0, 0, 0, +5] | 2 CCK |
| 5 | +5 at every phase | 5 CCK |

The clock-level form of p. B-4's rule gives the same result: VPA must
be recognised at least three clocks before E rises, and that rule
reproduces 10..19. A 2-clock delay adds +10 clocks at 2 of the 10
phases and nothing at the rest. "One-sided" stands, since a late VPA
never shortens a cycle.

Repair: restate the §24.3 impact as phase-dependent, 0 or +1 E period
per cycle, mean equal to the delay, one-sided, and applying to every
CIA access and to the acknowledge. Correct F-IA2 too.

**C-3. C-IA1 must be labelled and argued from what Figure 5-11 shows.**

A1.2.4 (`:340-353`) says the figure's two layers "disagree about the
interval before the acknowledge, so the OFFSET is not sourced". Both
layers do place a non-zero step there: an idle interval in the line art,
a bus cycle on the text-layer axis (§5.D). P0 collapses it.

Repair:
- **(i)** Restate C-IA1 as H-2's convention applied to the entry.
  Internal time is elapsed at the end (`am_bus.c:876-883`), and pushes
  follow the vector read per ADR-0015's recorded deviation (`:472-475`).
  State explicitly that both layers show a pre-acknowledge step that P0
  collapses.
- **(ii)** Give the §24.3 impact with its sign: the acknowledge's E
  phase is reassigned per entry (up to ±4 CCK of E wait, plus parity),
  unbiased in the mean. Measured magnitude from `blast_radius.md` §5: P0
  vs P1 moves Kickstart 1.3's display-enable 394 → 395 and the first
  bitplane-DMA switch-off 326 → 321.
- **(iii)** In A1.3, weigh the placement that matches the figure's text
  layer (the acknowledge after the first push word). "Smallest change"
  is a Maintainability argument and ranks below Fidelity under §7.3, so
  any rejection must rest on the H-2 argument, not on size.
- **(iv)** Annotate ADR-0015's Future Implications (`:472-475`). "Totals
  unaffected" is no longer true of the interrupt entry.

**C-4. X-C7's kind: the ground for keeping CONVENTION is not one ADR-0014 recognises.**

A1.2.3 (`:336-339`) keeps CONVENTION "while the acknowledge's placement
… is itself a convention". ADR-0014 D1 (`:140-143`) defines the kinds:
EXACT = "the documented cell or formula"; CONVENTION = "values fixed by
a numbered, disclosed per-form convention".

After A1:
- The published values are Table 8-14's cell exactly.
- The charged total composes the E wait on top by D4. That is the same
  composition every CIA-accessing instruction has had since R0408, and
  those forms publish EXACT.
- H-2's placement conventions sit under every EXACT form, including the
  CIA-accessing ones whose totals they move. They have never made a cell
  CONVENTION.
- X-P16's remainder is not a ground either. ADR-0014 D5 (`:200-204`)
  publishes P-class forms EXACT, "totals unaffected".
- The ground X-C7 actually had was "the printed cell carries a footnote
  this machine does not satisfy" (`am_cpu.c:1422-1424`). That is exactly
  the ground A1 removes.

Repair, either:
- **(a)** Publish EXACT and discharge X-C7, on R0425's X-C1 precedent
  (ADR-0035 `:168`). Name the three extra casualties: the R0353 suite's
  two X-C7 kind checks (`test_machine_boundary_poll.c:464` and `:694`)
  and `test_cpu_timing_exposure.c`'s
  `test_the_interrupt_primitive_publishes_convention_x_c7` (`:756`),
  which `blast_radius.md` §4 already predicted. Then re-run `verify`
  once.
- **(b)** Keep CONVENTION as a §24.3 item that states its disagreement
  with ADR-0014 D1, with an owner and a trigger.

This review recommends (a). The choice is the author's, subject to
Francesco's ratification.

**C-5. The participant guard cannot see the new timed entry point.**

Check (3) (`tests/check_bus_discipline.sh:95-138`, pattern at `:128`)
must learn `am_memory_iack_cycle`, or a chipset participant could call
it, re-enter the bus and pass. R0425 set the precedent of encoding a new
memory entry point in this script (ADR-0035 `:269-273`).

Repair:
- Extend check (3)'s pattern.
- Consider confining the call to `am_cpu.c` as a sibling of check (1),
  since there is exactly one legitimate call site.
- Restate A1.2.2's "passes unchanged (measured)" as what it is.

**C-6. Name every ratified passage A1 contradicts or extends, with what each annotation will say.**

Give A1 the §24.2 *Amends:* list ADR-0024's own header used
(`:24-49`). Minimum content:
- **ADR-0013 D3** (`:253-263`) and **ADR-0015 Consequences**
  (`:447-450`): entry duration stays **event-accurate** (§17.6), now
  resting on C-IA1, HYP-VPA1 and CC-11 instead of H-6. Without this,
  A1.4's "H-6 DISCHARGED" could be read as cycle-accuracy.
- **ADR-0015 D3** (`:208-209`): "the six existing accessors … the CPU's
  bus-cycle path". The CPU's timed path gains a seventh entry, one with
  no transfer.
- **ADR-0015 Future Implications** (`:472-475`): see C-3 (iv).
- **ADR-0016 D1 U1** (`:155-163`) and **D2** (`:165-167`): the passages
  "CPU space is not a window" limits. Also state that the table rows,
  frozen on 2026-09-02 (`:122-141`), are untouched.
- **ADR-0014 D2** (`:155-157`) and **Consequences** (`:286-288`): "the
  mapping in Decision 2 is extended there". H-6 resolves, but the
  mapping is not extended, because the entry path keeps publishing X-C7
  itself (R0353). Say so.
- **ADR-0012** (`:388-392`): the acknowledge cycle is "out of scope by
  construction", since its machinery "does not exist". That machinery
  now exists.
- **ADR-0024 D1** (`:73-77`: ESYNC's membership), **Alternative (C)**
  (`:207-210`) and **D5's H-6 disposition** (`:175-181`): mark their
  status.
- **Code-comment sites**, added to `blast_radius.md` §7:
  `am_memory.c:11-37` and `am_machine.c:317-319` (§5.F).

**C-7. Add a Future implications section (§7.5).** Minimum content:
- The bus-trace/Visual68000 track now owns C-IA1 together with H-2 and
  ADR-0015's push order; one trace settles all three.
- HYP-VPA1's trigger reopens every CIA access and the acknowledge at
  once.
- X-P16's remainder (the handler-prefetch pair) needs an owner and a
  trigger.
- The trace pair's uniqueness depends on ADR-0016's class column: an
  ESYNC window at `$FFxxxx` would break it. That is impossible under the
  frozen map; say so.
- A DTACK-terminated (vectored) acknowledge is not an A500 case and
  would need its own class decision.

**C-8. Specify the purpose-built acceptance tests.** ADR-0024's own
Consequences named its tests (`:254-259`); A1 names only the re-derived
casualties. Minimum set:
- The entry total `20 + dur + slot wait` at **all five** boundary
  phases. The nine casualties cover boundary phases 3, 3, 3, 0, 2, 3, 4
  (`boundary_poll_probe.txt`). Phase 1 (dur 9) is taken 2 times by the
  suite (`iack_exposure_per_suite.txt`) but never asserted.
- Both anchor parities.
- An acknowledge followed by an UNCONDITIONED vector read (overlay
  asserted): no parity CCK.
- The trace record: address `$FFFFF0|L<<1`, class ESYNC,
  `e_wait = dur`, `cck` at the anchor, exactly one record per entry.
- The bench no-op: no bus, no time, no record.
- Level validation (M-4).
- Participant failure mid-wait: the grant stays charged, no remainder,
  no mask update, no publication.
- X-P16's real count (3/3).
- The re-derivation clause itself (A1.2.6): expected values computed from
  the rule inside the test, chained through earlier entries for :765 and
  :796.

### MINOR

- **M-1.** A1.2.5's quotation: "it is recognized on the falling edge of
  S4". p. B-4 reads "the assertion of VPA is recognized on the falling
  edge of S4". Quote it verbatim or bracket the substitution.
- **M-2.** A1.1 paraphrases p. 8-1 as adding "a longer cycle's wait
  states"; the page says "A longer memory cycle". State the bridge: the
  table counts the acknowledge among its five reads (F-IA3's
  decomposition, Table 9-19's footnote). F-IA3's "not a model
  convention" slightly overstates a well-supported reading. The same
  applies to the D5 bracket.
- **M-3.** A1.2.1: cite Figure 3-1 (p. 3-1, "ADDRESS BUS A23–A1") for
  "no A0 pin". p. 3-4, which A1 does cite, says A0 is "driven to logic
  high" on the parts that have one. State the representation reason: a
  word-strobed cycle (p. 5-10's note) is represented by its even word
  address, like every word cycle.
- **M-4.** Specify rejection of a level outside 1..7
  (`AM_ERROR_INVALID_ARGUMENT`, before time moves). The scratch masks it
  (`level & 7u`), which is the clamp ADR-0016 D3/C7 forbids.
- **M-5.** A1.3 should record three alternatives that were available: a
  third trace `kind` value instead of the (address, class) pair (the
  record is full, `am_bus.h:361`, but `kind` has spare values); a
  function-code field on the bus/trace path; and the figure-consistent
  placement (C-3 iii). One line each.
- **M-6.** C-IA1's owner is "R0451 / the CPU-validation track". R0451
  will be frozen, so name the CPU-validation track alone.
- **M-7.** A1.4 should add that an intermediate ROM event moves: the
  first bitplane-DMA switch-off goes from frame 321 to 326
  (`blast_radius.md` §5). The hand is unchanged, but this is the
  observable that C-3's placement also moves.
- **M-8.** Optional. The quoted scanned passages and the three figure
  axes can only be checked by re-fetching and re-decoding. Committing
  small crops (as R0408 committed its decoder) would make the quotations
  checkable offline.
- **M-9.** Optional. The D5 bracket interrupts a ratified sentence
  mid-clause. The after-sentence block-quote style (e.g. ADR-0015
  `:182-191`) reads more cleanly.

---

## 7. Gate 2 recommendation

**FAIL, bounded. Recommended to Francesco, not decided.**

**Before re-attempt:**
- apply B-1 and C-1…C-8;
- apply the minors at the author's discretion;
- correct the Gate 0 casualty inventory (C-1a);
- if C-4 goes to EXACT, re-run `verify` once to confirm the three extra
  casualties.

No other re-measurement is needed while P0 stands.

**Endorsed now:**
- the mechanism;
- the D5 correction;
- the "40 + L" reading;
- the entry point's layering and bounds;
- "no new ADR";
- the X-P16 remainder as measured;
- Gate 0's model decision: Gate 3 on Opus, Gates 4–5 host-only.

**Francesco's decisions at ratification:**
1. The amendment itself.
2. The live-suite revision, at its true scope of at least 11 assertions
   in R0353's suite (13 there, plus one in R0326's
   `test_cpu_timing_exposure.c`, if C-4 goes to EXACT), and the
   governing reading of §36.2 (C-1b).
3. X-C7's kind (C-4).
