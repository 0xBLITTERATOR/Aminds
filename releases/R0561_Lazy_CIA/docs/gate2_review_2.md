# R0561 Gate 2 - Architecture Review, attempt 2 (blind)

**Under review:** ADR-0022 Amendment A1, draft revision 2 (`releases/R0561_Lazy_CIA/docs/adr_0022_a1_draft.md`), with the response to attempt 1 (`docs/gate2_response_1.md`), the Release Document, the Gate 0 findings and evidence (`docs/research/r0561_lazy_cia/`, including `evidence/diff_harness_result_rev2.txt`, `mutants_rev2.txt`, `tools/cia_diff.c` revision 2) and the questions (`docs/domande_ratifica.md`).

**Trees read:**
- R0561: `/home/francesco/aminds-build/r0561-wt`, branch `r0561-gate0`, head `293751d1`. `git diff --stat ea11ce18 HEAD -- src include tests tools` is empty, so its code is `ea11ce18`'s.
- R0559: `/home/francesco/aminds-build/r0559-wt`, branch `r0559-gate0`, head **`e106a949`**. `git diff --stat 7bb9df81 e106a949 -- src include` is empty. **R0559's Gate 3 is still open:** the worktree has uncommitted edits to `releases/R0536_Barrier_Instrument/tests/host/mutate_smp_bar.sh` and `releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh`, plus untracked `gate3_evidence/` and `gate3_implementation_notes.md` (R2-C9). Every R0559 line number below is at `e106a949`.

**Reviewer:** `gate-architecture-review` on Opus 5.5, the Gate Model Policy's escalation model. The Machine Timing override does not apply. The effort level cannot be observed from inside the subagent.
**Method:** reading only. Nothing was built or run, no scratch directory was used, and no ROM or ADF byte was read. `draft:N` means the draft at line N, `F:N` the findings, `R:N` the Release Document, `Q:N` the domande.
**Authority:** this is a recommendation to Francesco. Gate 2 approval is his.

---

## 1. Verdict

**BLOCKED.** There are two blocking findings (R2-B1, R2-B2) and fourteen non-blocking ones (R2-C1 to R2-C14). Each blocking finding is a text fix of a few sentences, and neither changes the design.

**What attempt 1 required is done.** I checked each item against the tree and the code, not against the response's wording:
- **B2 is resolved in full.** Invariant 5 is restated as a property the design has. The harness checks it with its own counter. Invariant 1 is checked across `am_machine_reset` against (3, 252). The evidence sentences say what each run measured.
- **B3 and B4 are resolved in full.** Every figure I traced matches its evidence file, and his words are quoted verbatim with their source.
- **B1 is resolved in the ADR's decisions.** The stacked `am_chipset_state_equal`, the adjacency assertion and R0559's script counts are all right. Two pieces remain:
  - its "drop the alone form" half is left standing in the binding text (R2-B2);
  - the stacked form now falsifies two sentences of ratified ADR-0041 A1, which the draft says it does not contradict (R2-B1).

**The mechanism is exact by everything I could trace, now on R0559's real code too** (section 4). The observation set in `src/` is closed at `e106a949`. Invariant 2's independent H is computed correctly by the harness. M2 and M19 now violate invariant 2 itself.

---

## 2. What is genuinely new (unchanged from attempt 1, re-checked)

1. A second deferred state in the bus process. Unlike R0559's, its deferred quantity can be read by software: the counters (node0133), the one-shot START bit (0146/0148), PB6/PB7 under PBON (0135/0136) and the ICR data bits (0142).
2. **Deferred events.** A disabled source's underflow is deferred together with all of its effects. Draft:27 now names this as the departure from ADR-0041 A1.5 (1) and carries R-LC-TIMER-OUT's trigger. That resolves attempt 1's C1.
3. A changed access path, memory -> chipset (pay) -> CIA, put to him as Q2.
4. A non-mutating exact view of a whole sub-struct (`am_chipset_cia_exact`).
5. **New in revision 2's framing:** a second deferred state that **shares one struct tail and one comparison function with a ratified one**. This is the first time one amendment's representation has had to be restated inside another's ratified text, and that is where R2-B1 sits.

## 3. Priority order and boundaries

The attempt-1 sections 3 and 4 stand. I re-verified them against R0559's code:
- **Scanline determinism.** The debt counts calls, and no clock value is read.
- **No Leakage.** The new entries take `unsigned which` (draft:69-70). There is no raw CIA pointer beside its owner.
- **ADR-0022 D2.** No pointer enters `am_chipset_t`; the two fields are `uint32_t`.
- **ADR-0022 D3.** The dependency direction is legal (`am_memory.c:601-602`).
- **Component Isolation.** Grep finds no CIA name in `am_denise.c`, `am_paula.c` or `src/hal/rpi4/smp_*`.
- **Board images.** The F image never runs `line_barrier`: `am_machine_line_barriers` is called only from `guest.c:1076` under `AMINDS_BOARD_HASH`. Risk 6, that the exact view costs only in H and W, is therefore true.

## 4. Is the observation set closed against R0559's real code (`e106a949`)?

I grepped `cia_a`, `cia_b`, every `am_cia_*` entry and every deferred member name over `src/`, `include/` and `tools/`, and read each site.

**`src/` is closed.** R0559 adds no reader or writer of CIA state. Its edits move the anchors only:
- `am_chipset_reset`: `:989/:993`
- the INTREQ write tail: `:2550-2551`
- `am_chipset_disk_sense`: `:3456/:3464`
- `am_chipset_disk_drive_pins`: `:3492-3504`
- `am_chipset_disk_index`: `:3532`
- `am_chipset_fire_pins`: `:3763`
- the CIA block: `:7980-7991`
- the INTREQ latch: `:8291-8301`
- `line_barrier` group 4: `am_machine.c:1307-1310`
- `main.c:2336`

**The deferred members are attributed as draft:95 says.** Outside `am_cia.c`, `ta`, `tb`, `cra`, `crb`, `icr_data` and `icr_mask` are named in `src/` only in `hash_cia` (`am_machine.c:1225-1230`).

**Commutation holds:**
- `am_cia_serial_input` reads `cra` bit 6 only (`am_cia.c:347`).
- `serial_shift_bit` reaches `icr_raise(SP)`, which commutes with a deferred TA/TB bit (`am_cia.c:77-85`).
- `sp_pulse` and `sp_drive_low` are written only by a CRA write (`am_cia.c:754-757`), never by an underflow.
- `prb_read` overrides only bits 6/7 (`:243-258`), so PB3 is exact on the stored view.

**`tests/` is not closed by the survey:** R0559's own T5 tool reads the stored CIAs (R2-C5). D6 (a)'s rule would catch it, but the list should name it.

---

## 5. Attempt-1 findings, verified against the tree

| item | verified at | state |
|---|---|---|
| **B1** stacked `state_equal` | draft:85. Its ranges `[0, aud_percnt_stored)`, `[after it, cia_a)`, `[after cia_b, den_rec)` and `[after den_rec, aud_lazy_debt)` are in the right order on R0559's header: `aud_percnt_stored` `am_chipset.h:1885` < `cia_a` `:2396` < `cia_b` `:2397` < `den_rec` `:2808` < `aud_lazy_debt` `:2921`. `cia_b` follows `cia_a` with no gap, so nothing is skipped. R0559's level (a) counts stay true (`check_audio_lazy_structure.sh:156-159`). The (d) row `am_chipset_state_equal 3 E` (`:293`) is the one that changes. The adjacency assertion (draft:33) closes the insertion hole. The stacked M15 positive case is bound (draft:122). T4 (o) and (p) are added. | **Resolved in the decisions; two residues: R2-B1, R2-B2** |
| **B2** invariant 5 | draft:45, :49 and T2 draft:121 against `cia_diff.c` rev 2. The harness has a separate counter for invariant 5, `vi[4]` (`:87-94`), checked after a bare `am_chipset_reset` (kind 3) and after `am_machine_init` (kind 6): 26,806 checks = 26,406 + 400 ✓. Its kind 5 checks `am_machine_reset` against `(e-1, CAP-(e-1))` with `e = cck/5 = 4`, i.e. (3, 252) (`:95-102`), which I confirmed from `am_machine.c:214-271` and `am_timing.c` (cck, hpos and vpos are set to 0 at reset). M12 is attributed to I5 4,720 and I1 8,279 (`mutants_rev2.txt:3`); 8,279 − 4,720 = 3,559, as F:237 says. Disposition (iii-CIA) is restated with (3, 252)/(43, 212): 200 colour clocks = 40 E ticks ✓. | **Resolved.** One precision item: R2-C4 |
| **B3** figures | (a) Q:5, Q:7: +2.3/+2.1/−1.4/+2.1 % (`ab_summary.txt`, c1 rows) ✓; 0.7-2.9 points (e2c − e2: 0.7, 1.6, 1.0, 2.9) ✓; −4.4/−5.7 % labelled as R0545's P1 (`r0545 01_findings.md:279`) ✓. (b) draft:137 cites 5.6 ✓. (c) F:291 ✓. (d) 40.9 = (120,532 + 2,234)/3,000 (`counters.txt:4`) ✓, at draft:149, F:42, :188, :297. (e) F:183 five, matching the `ab2_summary.txt` header ✓. (f) F:181 ✓. (g) F:253 ✓. (h) R:45 ✓. (i) F:297 and F:308 ✓. Also checked: domande:7's 44 → 8 instructions, ~7.2 a clock, 1.6 k a line, 1.0 % of 151-156 k, 1.0 k at IPC 1.55, 0.5 k at width 3, deficits 3.6 k and ~1 k ✓; draft:15's −8.8 % and 6.5-12.5 k (R0559 F:13, :15) ✓; draft:145's −1.2/−3.1 % (`ab2_summary.txt`) ✓; R0545's variant A −0.9…+0.2 (`01_findings.md:164`) ✓. | **Resolved.** A residue in the research record only: R2-C13 |
| **B4** his words | draft:8, R:17 and Q:11 quote *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"* (r0559 `domande_ratifica.md:52`) and option b verbatim, *"Ti porto i numeri della seduta e decidi tu cosa viene dopo (CIA, governatore, altro)."* (`:43`), labelled as the session's text chosen by his letter. The paraphrase is gone (grep). Q1 is framed as his decision and does not argue against his words. | **Resolved.** One related nit: R2-C11 |
| C1-C17 | Applied as the response says. Residues: C8's class reappears in D6 (c) (R2-C3); C6's list misses the declared-directory layer mechanism (R2-C9). | applied |

---

## 6. Blocking findings

### R2-B1 - The stacked form falsifies two sentences of ratified ADR-0041 A1, while draft:158 says it does not contradict it, and the Amends list omits them (§6.3; §6.4: a citation that does not carry its claim)

**The claim.** Draft:158 reads: *"ADR-0041 A1's D5 O4/O5 (the barrier's reads and `am_chipset_state_equal`) are **extended, not contradicted**."* The Amends bullet (draft:5) lists ADR-0022 sentences and one source comment, and nothing of ADR-0041 A1.

**What ratified ADR-0041 A1 says** (`r0559-wt/releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md`; ADR-0041 itself points to this file as the amendment's text, `docs/adr/0041-audio-quiescence-gate.md:206`):
- **D2, `:32`:** the two fields are *"at the end of the struct, after its last member"*. After R0561 they are not: `cia_lazy_debt` and `cia_lazy_left` follow them (draft:33).
- **D5 O5, `:82`:** `am_chipset_state_equal` *"compares every byte of the chipset except those of `aud_percnt_stored`, `aud_lazy_debt` and `aud_lazy_left` (and `den_rec`, as today) by `memcmp`"*. After R0561 it no longer compares `cia_a`, `cia_b`, `cia_lazy_debt` or `cia_lazy_left` by `memcmp` (draft:85).
- **R0559's code states the same premise:**
  - the `_Static_assert` message *"aud_lazy_debt and aud_lazy_left must be am_chipset_t's last bytes (ADR-0041 A1 D5 O5)"* (`r0559-wt/src/machine/am_chipset.c:5791-5798`);
  - the `state_equal` comment, *"the two representation fields are the struct's last bytes"* (`am_machine.c:1588-1596`).
  
  Draft:33 replaces the assertion. Its sentence *"R0559's own pin is not rewritten by this amendment: it is replaced by the restated assertion, which implies it"* is self-contradictory, and the restated assertion implies the **negation** of R0559's pin. R0559's pin says `aud_lazy_left` ends the struct; the new assertion says `cia_lazy_left` does.

**Why it blocks.** Ratifying this text would change two ratified sentences of another amendment without listing them. The project's convention is an in-place annotation wherever a ratified sentence changes (`docs/adr/0041-audio-quiescence-gate.md:206` is R0559's own example), and §6.3 reserves such changes to him, explicitly. The citation at draft:158 does not carry its claim.

**Required:**
1. Add ADR-0041 A1 D2's "at the end of the struct, after its last member" and D5 O5's byte-exception sentence to the Amends bullet (draft:5). Each gets an in-place annotation at Gate 3, and so do R0559's assertion message and `state_equal` comment.
2. Reword draft:158. For example: "O4 is extended; O5 and D2 are amended as the Amends bullet says."
3. Fix draft:33's sentence. R0559's pin is superseded, not implied.

### R2-B2 - B1's "drop the alone form" is not carried into the binding text: the Release Document and T5 still require proofs on a build the amendment no longer defines

**The decision** (draft:3): *"R0561 is integrated only on top of R0559's code ... this amendment states no form for a tree without it."* Its consequence is that `am_chipset_state_equal`, the tail assertion and R0559's script rows exist only in their stacked form (draft:33, :85, :114).

**What still requires the alone form:**
- **R:52, completion criterion 4:** *"identical to the unchanged machine's on the four titles, serial and the cores schedule (both delay seeds), **alone and stacked on R0559**."*
- **R:45, expected behaviour:** *"on the four titles, **alone and stacked on R0559**."*
- **Draft:124, T5:** after the list of proofs, *"Stacked on R0559's code the same with both"*. That reads as a second, stacked set beside a first set that is alone.

**Why it blocks.** Under §11.1 the Release Document outranks the specification. A Gate 3 that follows it must build R0561 without R0559, which means writing an alone `state_equal`, an alone tail assertion and alone script rows. Those are exactly the forms attempt 1's B1 (2) asked to be either stated or dropped, and revision 2 dropped them. This is a residue of a blocking finding, and the R0559 precedent (attempt 2's R2-B2) blocked on that class.

**Required:**
- R:45, R:52 and draft:124: say the proofs run on R0559's code plus R0561, against R0559's machine as the unchanged machine.
- The prototype's alone runs are Gate 0 evidence only. R:66 and F:12 may keep describing them as such.

---

## 7. Non-blocking findings

**Fix before ratification:** R2-C1, R2-C2, R2-C3, R2-C6, R2-C8, R2-C10.
**Fix before he answers:** R2-C12.
**The rest are record and precision.**

- **R2-C1 - "Pure" has two meanings in D1.**
  - Draft:23 defines a pure tick as one on which *"no running timer underflows **whose underflow could be seen**"*, so disabled underflows count as pure. The next sentence then says: *"On a pure tick the reference does exactly this and nothing else: clear both `pb_pulse`; decrement ...; and when a counter is non-zero it does no more."*
  - That second sentence is false for a pure tick with a disabled underflow. On such a tick the reference also does `icr_raise`, the reload, the toggle, the pulse and the one-shot stop (`am_cia.c:107-121`). D2's table (draft:37, "pure application") and invariant 2 (draft:46) use the first meaning; D3's `am_cia_advance` (draft:59) uses "no underflow".
  - Fix: write "On a tick with **no underflow** the reference does ...", and keep "pure" for the first meaning only.
- **R2-C2 - Invariant 2's gloss** (draft:46): *"the next `left` E ticks are pure, **and the one after is the event tick**"*. That holds only when `left = H − 1`. When the cap binds, the tick after is a cap evaluation. Say "and the one after is evaluated (the event tick when `left = H − 1`)".
- **R2-C3 - D6 (c)'s writer lists fail on today's tree** (draft:99). This is attempt 1's C3/C4/C8 class.
  - *"the latches only in `am_cia_write` and `am_cia_init`"*: `timer_write_high` assigns `t->latch` (`am_cia.c:590`).
  - `am_cia_init` assigns `icr_mask`, `cra`, `crb` and the counters only through its `memset` (`am_cia.c:20`). By name it assigns only the two latches (`:36-37`).
  - The counter writes in the helpers are spelled `t->counter` (`timer_step` `:104, :109`; `timer_write_high` `:593, :596`), not `ta.counter`.
  - State what is counted (member names through `t->`, `memset` init) for the form the script greps.
- **R2-C4 - Invariant 5's TOD parenthesis** (draft:49): *"the CIAs are the reset state advanced by those four E ticks and the TOD ticks of the sequence (CIA-A's TOD runs from reset, `am_cia.c:38`)"*.
  - The 20-colour-clock reset sequence contains **no TOD tick**. TOD ticks at post-tick `hpos == 0` (`am_chipset.c:7807`); `am_timing_reset` sets `hpos = 0`; the sequence ends at `cck` 20, `hpos` 20.
  - Four E ticks on stopped timers with both pulses 0 are the identity.
  - So after `am_machine_reset` the exact CIAs **do** equal `am_cia_init`'s state. Only the two fields are not (0, 0). `tod_running = 1` is part of the init state, not a difference.
  - The point came from attempt 1's own B2 item 6, which was wrong on this detail. Restate: "only the fields differ from the reset state".
- **R2-C5 - A test reader of the stored CIAs in R0559's real tree, not in the survey.**
  - The end-state digest of `r0559-wt/releases/R0559_Lazy_Audio/tests/host/bus_trace_r0559.c:122-126` hashes `g_m.chipset.cia_a.ta`, `.tb` and `.icr_data` directly, without paying.
  - Stacked, the unchanged and R0561 builds would digest different stored bytes for equal exact states, which is a false FAIL.
  - R0561's own T5 end-state and bus-trace proof (draft:124) is the natural reuse of this tool.
  - Name it in T1's list (draft:120) and in D7.5. It moves to `am_chipset_cia_exact` where it lives, as D6 (a)'s test rule says. The Gate 0 `bench_bus.c:79-80` paid first through a mutating flush, which is acceptable for Gate 0 and not for the release.
- **R2-C6 - A short range** (draft:112): "the CIA block runs before `aud_tick`, the drive, `ser_tick`, the INTREQ latch, `bpl_tick`, `cop_tick`, `spr_tick`, `blt_tick` (`am_chipset.c:7798-8100`)".
  - The claim is true. The range stops short: the INTREQ latch is at `:8114`, `bpl_tick` `:8146`, `cop_tick` `:8166`, `spr_tick` `:8196`, `blt_tick` `:8204`.
  - Not blocking, because the cited file carries the claim and only the range is short. Use `:7791-8204`.
- **R2-C7 - Anchor basis.** Draft:3 says R0559 sites are at R0559's code; D5's header (draft:78) says base `ea11ce18`. D6 (a) mixes them: it gives `main.c:2334`, which is `:2336` on R0559's code, and `am_chipset.c` anchors at `ea11ce18`. State once that every non-R0559 anchor is at `ea11ce18`.
- **R2-C8 - A missing invalidation trigger: CNT *into* a timer.**
  - `am_cia_e_tick` ignores CNT for Timer A INMODE 1, Timer B INMODE 01, and INMODE 11's level gate. The comment says mode 11 *"fires exactly as mode 10 until a CNT driver exists"* (`am_cia.c:175-186`).
  - A CNT driver now exists: `am_cia_serial_input` sets `cnt_ext` (`:328-332`).
  - Correcting that model divergence (D11 draft:141) would make the keyboard seam a horizon-premise writer and an observation point that must pay first. It is not a payment point today.
  - R-LC-TIMER-OUT (draft:159) covers only a timer's effect going *outward*. Add the inward direction to R-LC-TIMER-OUT or R-LC-OBS, and qualify D11's "nothing here forecloses them".
- **R2-C9 - The base is still moving, and two places are not named.**
  - (a) R0559 is not frozen; its Gate 3 has uncommitted edits (see the header). Draft:3 pins `7bb9df81`. Bind Gate 3 to re-verify the stacked forms (R2-B1's sentences, O6's ranges, the (d) rows) on R0559's code **as frozen**.
  - (b) R0559's uncommitted edits add its `tests/host/declared` directory as an "eighth layer" to R0536's `mutate_smp_bar.sh` and R0543's `mutate_default_flip.sh`. If R0561 edits `main.c` or `mmu.h`, it needs a ninth layer. This mechanism is not in D7.5 (v) (draft:114), which names only R0543's patterns. "Unchanged" is still possible, since `sizeof(am_machine_t)` may stay at 1,486,048.
  - (c) D10 stacks image (3) on R0560 (draft:137), but D7 names no R0560 dependency. Both edit `am_chipset.c`: B12's sha256 pin, and `link.ld:66`'s placement of `.text.am_chipset_tick`. State the order, and that the last to land restates.
- **R2-C10 - The write entry's contract** (draft:70). The return type of `am_chipset_cia_write` is not given. `am_memory.c:700-702`'s early return ("no write happened: nothing to re-derive") depends on `am_cia_write`'s status. Say `am_status_t`, and whether the re-arm runs when the write fails (the prototype re-arms regardless, `prototype_c1.diff`). The same totality applies to `which >= 2` in all three entries.
- **R2-C11 - A truncated quotation.** R:15 renders his R0558 order as *"R0558: Q1 b, Q2 audio"*. His words were *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"* (`releases/R0558_Spooky_Core0/R0558_Spooky_Core0.md:51`). It is a faithful prefix, but mark the cut with "...". It is not in the domande.
- **R2-C12 - The domande will be stale once this attempt runs.** Q:3 says *"il tentativo 2 non è ancora eseguito"*. Q1 (c) (Q:15) offers *"nessun Gate 2"* after two attempts have run. Update both before he answers.
- **R2-C13 - Research record only.** F:14 and F:180 say "R0545's -4 to -9 % for P1". That range mixes R0545's serial-run figure (−4.4 … −5.7 %) with its bus-process figure (−7 … −9 %) (`r0545 01_findings.md:252`). The draft and the domande use the serial-run figure correctly.
- **R2-C14 - R0559's check also scans R0561's tests.** R0559's `check_audio_lazy_structure.sh` (d) list scans `releases/*/tests` (`:362-371`; 15 rows). R0561's own new tests (T2's harness, M15, and any `memcmp`/`memcpy` of a chipset or machine) therefore add rows to **R0559's** list, not only R0561's. D7.5 (iii) (draft:114) names only the two `src/` rows. Gate 3's grep covers this; say so.

---

## 8. Citations (§6.4)

Checked and carrying their claims:
- **AHRM:** node0137 (reload and stop), 0139 (Timer B's sources; the latch loaded on any underflow), 014D (02 = E), 0146 (INMODE), and attempt 1's set.
- **ADR-0022:** `:81-86` (D2 (c) and the no-pointer rule), `:96` (D3), `:149-155` (D4, "adds no resettable state", the fast-path sentence).
- **Code:** `am_cia.c:107-109` (a latch of 0 underflows on every tick); `am_bus.c:130`; `am_machine.c:1214-1230, :1297-1300, :1578`; `am_memory.c:250-271, :611, :623, :700, :703-706, :731`; `CMakeLists.txt:2833` (`test_denise_collisions` links `aminds_reference`); `test_timing_master_clock.c:921`; `am_chipset.h:2345-2346, :2754`.
- **R0559's** `:5797` and `:1597-1617`. **R0545's** §3.3, §3.4, §6.4, `:164`, `:279`, `:282`. **R0558's** 100,088 and 103.8 %. **His** R0545 answers (`q_domande.md:3`).

Failing: draft:158 (R2-B1). Imprecise but carried: R2-C6, R2-C7, R2-C13.

## 9. The questions (`domande_ratifica.md`)

- **Accurate on the figures** (section 5, B3).
- **His words quoted verbatim** (B4).
- **Q1 is framed as his decision** under his Q3 b: *"Se il CIA viene dopo è quindi una tua decisione; questa domanda è quella decisione, per la parte che si può preparare prima della seduta"* (Q:11). Option (a) keeps the merge and image (3) behind his numbers, and nothing argues against his words.
- **Q2 is a real §6.3 decision.**
- **Q3's reason is corrected** (C13, Q:36).
- **Carrying "Oracolo no"** from R0559 is disclosed as carried and reversible (Q:40, draft:137), which is acceptable.

One fix before he answers: R2-C12.

## 10. ADR vehicle

An amendment to ADR-0022 remains the right vehicle (attempt 1, Q5). **No new ADR is needed**: the design changes the representation inside ADR-0022's 8520 model and follows ADR-0041 A1.5, which names this amendment as its consumer (`adr_0041_a1_draft.md:176`). R2-B1 adds two annotated sentences of ADR-0041 A1 to what the amendment amends. That is still an amendment, not a new record. The ledger should count the ratified amendment as an architectural decision record.

## 11. Gate 3

**Gate 3 on `gate-new-mechanism-implementation` (Opus), as decided once.** I agree.

Add to the bounds paragraph (draft:127):
- re-verify on R0559's frozen code (R2-C9 (a));
- `bus_trace_r0559.c`'s end-state digest moved to the exact view (R2-C5);
- the declared-directory layer, if `main.c` or `mmu.h` move (R2-C9 (b));
- R0560's integration order (R2-C9 (c)).

## 12. Recommendation to Francesco

**BLOCKED** at attempt 2, on R2-B1 and R2-B2. Both are a few sentences, and neither needs a re-run of anything:
- **R2-B1:** list and annotate the two ADR-0041 A1 sentences the stacked form changes, and stop saying it does not contradict them.
- **R2-B2:** remove "alone" from the Release Document's expected behaviour and completion criteria and from T5.

Attempt 1's four blocking findings are resolved in substance, and the design is exact on everything traced, now against R0559's real code. A re-attempt can be checked by diff. Whether to carry R0561 at all, given about 1 % of core 0, is his Q1, not this Gate's.
