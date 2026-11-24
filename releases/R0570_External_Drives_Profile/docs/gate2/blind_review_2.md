# R0570: blind Gate 2 review of ADR-0091 draft 2 and spec revision 2, attempt 2 (narrow)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5); no fallback observed.
- **Input:** `r0570-gate0` at `d6309254` (`git archive` into `/home/francesco/aminds-build/r0570-review2/tree/`); the change read is `e5b46df5..d6309254`. Every new code anchor, the build and check scripts, ADR-0061's E-DT1/CONV-DT1 and closure table, ADR-0055's SRC-DK1, `r0561-gate3:src/machine/am_chipset.c`, and the AHRM nodes 0003, 00FB, 0110, 0111, 0112, 0135, 0136, 0146, 0147, 01AA, 01AB at their lines; the three new pins re-hashed; the N-1 sweeps re-run. Read-only (grep, `git show`/`diff`, `sha256sum`, `readelf -n` on an existing artifact); nothing built.
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-24.

**Recommendation: BLOCKED.** Two blocking findings and nine conditions. Return to Gate 1 for B2-1 and B2-2 and apply C2-1..C2-9 in the same revision; a mechanical check of the changed lines should then suffice. This is a recommendation for Francesco's approval, not a gate pass.

Most of attempt 1 is resolved: B-2, C-1, C-5, C-7, C-8 except one pass condition, and N-1..N-11. D-PBON (b) has the right shape: no cost per colour clock, and the PB6 watch kept as Annex A. Two things are not achieved: C-3's "fails loudly", and the claim that (b) is "sound without the event".

## BLOCKING

**B2-1. D4.7's refusal is cited to a path that does not exist, and it is discarded on the pins-event path. C-3 is therefore not achieved.**
- The cite: `adr_0091_draft.txt:81` and spec `:66` say the refusal is "propagated out of enter_one_cck as I-4's refusal is today, am_bus.c:163-166". Those lines hold I-4's equality rule, and I-4 has no refusal. What propagates today is the drive's own refusal (I-1), at `am_bus.c:170-182`.
- The recompute after `am_bus_drive_pins_event` runs inside site A, which discards the status: `(void)am_bus_drive_pins_event(memory->bus);` (`am_memory.c:757`). The justification at `:750-753` says the entry is "total". Under XD the entry is no longer total, so a stale merged word found at a pins event fails silently. Site B (`am_machine.c:829`) and the insert/eject entries do propagate.
- Fix:
  - cite `:170-182`;
  - give site A a loud path at zero per-CCK cost (on a refusing recompute, set `drv_next = cck + 1`, so the next `enter_one_cck` matches and its match-time check refuses);
  - amend `am_memory.c:746-753`'s justification where it lives;
  - add a 12.6 case: a refusal raised at site A surfaces from `enter_one_cck` within one colour clock.

**B2-2. D-PBON (b) as written misstates its own consequences, and DF3's work gate is not sound without the event. He chose on that statement.**
- `adr:76` says "only the motor latch on a PBON-made falling edge is not modelled"; `domande.md:16` and `risposte.md` are similar. What the code would actually do (`am_drive.c:792-866`, `:952`; spec 5.5b.1-5.5b.2):
  1. **The motor latch is late or lost.** `prev_pins` keeps the select from the last event. At the next PRB/DDRB write the drive sees a falling edge that happened earlier, and latches MTRXD* as it is at that write. If PBON raises SEL3* again before any write, the edge is lost.
  2. **The run end on deselect is late.** D5.2's end on a select rise lives only in the pins event (`:870-872`). A PBON-made SEL3* rise during a write leaves `recording` set until the next event; site B was added to prevent exactly this (`am_machine.c:816-820`).
  3. **A run with a gap decodes wrong sectors.** If DF3 is deselected and then reselected inside one write, the live gate skips the stores, but `wspan_len` keeps counting from `wspan_first` (`:535-547`). `span_inside_run` and `decode_run` (`:409-470`) then treat the unwritten gap as part of the run.
- Fix:
  - in 5.5b.2, at a DF3 boundary whose live SEL3* is high, call `end_run` (this also removes item 3);
  - restate the [CONV] with items 1 and 2 as its declared consequences;
  - amend 12.5: "does not latch until the next PRB/DDRB/RESET event; latched then on the live MTRXD*", with a run-end case and a gap case;
  - present the restated consequences to him at ratification (C2-9).

## CONDITIONS

- **C2-1. The identity proof cannot pass as written.**
  - `refexport` and `refexport_new` embed `AM_BUILD_ID` (`CMakeLists.txt:2182-2212`, `tools/build_identity.cmake`), and so does the board-hash banner (`src/hal/rpi4/CMakeLists.txt:1052-1060`).
  - The host binaries carry `.note.gnu.build-id`, which `--strip-debug` keeps; it is very likely computed over the moving DWARF (inferred).
  - "2b1a3c27's" will have moved by Gate 3.
  - Fix: adopt R0566/R0567's differential method by citation (B = the main commit R0570 is built on, against R; both git-archived outside any repository into the same paths; `SOURCE_DATE_EPOCH`; the `build_identity_r0567.sh` header). Compare after `--strip-debug -R .note.gnu.build-id`.
- **C2-2. `AM_EXT_DRIVES` must reach every unit.**
  - `am_machine_t`, `am_bus_t`, `am_drive_t` and `am_machine_profile_t` change layout under it, and the HAL uses `am_machine_t` (`guest.c:140`, `main.c`): that gives two layouts in one image.
  - Precedent: on the board AM_CORES is set "on every unit" (`src/hal/rpi4/CMakeLists.txt:843-847`), and on the host the definitions are PUBLIC (`CMakeLists.txt:77-81`).
  - Fix: `add_compile_definitions` inside `if(AMINDS_EXT_DRIVES)`; `aminds_machine_xd` and `_cores_xd` definitions PUBLIC; say "one option and its definition block" wherever the texts say "one line" (ADR `:22`, `:65`, `:112`; spec `:21`, `:100`; Release Document `:29`, `:57`).
- **C2-3. `twosel` counts too much.** As written it counts every boundary with `deliver = 0`, including a lower unit that is spinning but deselected while DF0 serves. Fix: count only when unit u is itself serving and `deliver_u = 0`; for DF3, serving uses the live SEL3*.
- **C2-4. The trigger counters have no reader.** `pbon_sel3` and `twosel` are only hashed. Fix: a footer line in `refexport_xd` (spec 10), recorded in 12.7; the board log line made an obligation carried to P3.
- **C2-5. Two of 12.7's pass conditions cannot be met.**
  - "A unit that does not answer … barrier-identical" has no case, because every attached unit answers (D4.3). Restate it: the unattached lines of a profile are selected only in the identification burst.
  - "R-XD-NUMBERS closes here" includes a host cost that nothing re-measures. Either add the timed re-measure under the lock (base, the XD DF0 profile and `_df1_df3`, three runs each) or leave the cost half open.
- **C2-6. R0561's obligation is understated.** R0561 rewrites the same function (`r0561-gate3:am_chipset.c:3497-3530`, the exact copy of CIA-B), and XD adds PB4-PB6 plus two new per-run callers (5.2, 5.5b.2). Fix: whichever release lands second carries PB4-PB6 into R0561's version and measures the exact-copy cost at both sites, or reads PB3-PB5 from the stored CIA and only PB6 exactly. Annotate R0561's register row.
- **C2-7. Amend E-DT1 and CONV-DT1.** Both are missing from the amends table (`0061:1416`, `:1560`, `:1309`, `:1566`). The licence becomes PB0-PB5 through P1-P3, with PB6 and PB7 read live. Fix: add both to ADR-0061 A3's row and update the header of `check_drive_event_closure.sh:14-21`.
- **C2-8. The hash: `external` and the perturbation test.**
  - Spec 8.4 lists `sel_pin` (hashed) and `external` (not hashed) together, and check (1) rejects a member that is both or neither. Decide `external`: hashed, or excluded with a reason.
  - The perturbation test cannot pass for `trk` and `medium`, which are excluded by name (`am_machine.c:63-64`). Word it as "each member that check (1) counts as hashed".
- **C2-9. The D-PBON record and the questions.**
  - `risposte.md:7-11` says the wording of the question shown was not relayed, yet the ADR states "he chose (b)" and "the evidence on which he chose" (`:74`, `:80`) as established. Record the question exactly as shown, or say that it is not available.
  - "None open" (`:177`) is no longer true after B2-2. The ratification sheet presents D-PBON in `domande.md`'s full neutral form, both options with their costs and B2-2's restated consequences, for his confirmation.

## NOTES

- **N2-1.** Release Document `:27` still says `--profile`; it should be `--machine-profile`.
- **N2-2.** Stale cross-references: Release Document `:67` should say 12.9 and `:69` should say 12.7; spec `:21` should say 12.9.
- **N2-3.** Anchor drift (the quotes are verbatim):
  - node0111: labels `:31-32`, sequence `:17-27`;
  - node01AB: "Amiga standard" at `:52`;
  - `am_machine.h`: the profile at `:54-76`.
- **N2-4.** disk.h's `DRT_37422D2S (0x55555555)` matches the $5555 5555 label of both nodes without inversion, so disk.h supports node0111's inversion only for the $0000/$FFFF pair. State that limit in SRC-DK1's restated row and carry it to R-XD-525.
- **N2-5.** "Kickstart 1.3's boot ... writes CIA-B CRA NEVER" should be scoped "in this run (DF0 only, no input, 6,000 fields)". Also, `run.sh.txt` contains no flock although `response_1.md:58-59` cites it for one; the counts do not depend on timing.
- **N2-6.** `check_bus_discipline.sh` (8)(c)'s pattern `am_drive_word_boundary\(` (`:437`) does not match `_ex(`, so the XD call is invisible to the check. Add the amendment to 12.10.
- **N2-7.** Annotate ADR-0080 D3.3 (`ext[3]` placed between drive and Denise, `am_machine.h:137`) and ADR-0068 D1 (two new process-wide unit taps), or say why not.
- **N2-8.** The G1 option text ("kept as put") was changed from ADR-0090 to ADR-0091 (`gate0_research.md:324`, `gate0_sintesi.txt:18`). Use a dated note instead: the sheet he read said ADR-0090.
- **N2-9.** Spec 6.3's DF0-alone invariant should be an explicit assertion, not a pointer to 12.3.
- **N2-10.** How a drive passes its unit number to the unit-tap callbacks is unstated ([DECIDE-G3] at most).
- **N2-11.** Align `_ex`'s signature between spec 4.4 and 5.5b.2.
- **N2-12.** D3.2's `__LINE__`/`__FILE__` grep should also cover `tools/refexport`; it holds at `d6309254`.

## Checks that passed

- **Attempt 1's dispositions** hold except where a finding says otherwise: B-2; C-1 (the bus decides, the drive gains no bus pointer, writes are not suppressed, node01AA `:76-78`); C-2's fold; C-5; C-7 except C2-7 and N2-7; N-1..N-11.
- **The sweeps and the pins.**
  - The N-1 sweep re-run with `LC_ALL=C /bin/grep -a` gives exactly the listed sets.
  - The pins of nodes 0146, 0147 and 0136 match.
  - The cited lines carry their claims: node0146 `:23`, node0147 `:18-21`, node0136 `:17-20`, node0135 `:17-19`, node00FB `:20` and `:35-36`, node0003 `:36-38`, node0112 `:19`, node01AA `:33-36`, `:76-78` and `:89`, node0110 `:65`.
- **The code anchors** are where the drafts say: `am_cia.c:99-123`, `:138-139`, `:610-628`, `:753-757`; `am_chipset.c:8268-8269`. CRA is assigned only at `:119`, `:612` and `:757`, the first two only clearing or setting START, so the probe's completeness holds. `am_cia_write` has one caller (`am_memory.c:724`).
- **D-PBON (b)'s cost** is zero per colour clock. DF0-DF2's `prev_pins` reads are exact (no timer moves PB3-PB5). DF3 is never the lower unit in another unit's deliver test.
- **The merged word.** The invariant is sound on the match path, and a recompute at a pins event cannot see a falsely due unit (the event anchors at `now + 1`).
- **The PBON probe.** The method holds and its limits are stated; the "no" is scoped to the runs everywhere except N2-5.
- **No `__LINE__`, `__FILE__` or `assert()`** in `src/machine`, `include/aminds` or `tools/refexport`. The renumbering to ADR-0091 is correct, Annex A keeps option (a) whole, and Gate 4 on Sonnet follows rule 13's bullets.

## Not verified

- That ld's build-id covers `.debug_*` (one build pair at Gate 3 settles it).
- The cost of R0561's exact copy at the new sites.
- What Kickstart or trackdisk does with CIA-B CRA once DF1-DF3 are attached.
- R0565's game survey for CIA-B PBON.
- The exact question shown to Francesco.
- The 2026-11-16 host figures.
- `refexport.c:97-99`, `:270-288` and `refexport_main.c:12`, `:30` beyond attempt 1.
