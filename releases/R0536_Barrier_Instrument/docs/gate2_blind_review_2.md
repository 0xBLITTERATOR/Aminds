# ADR-0075 (R0536) — blind Gate 2, attempt 2

Reviewer: the `gate-architecture-review` subagent on **Opus 5.5** (rule 13), blind, on 2026-10-10 against revision 2 at `a9a2a9c7`. Recorded verbatim (the reviewer has no Write tool).

---

**Model in force: Opus (Opus 5.5, `claude-opus-5-5`)**, under Gate Model Policy rule 13. I read the settings rather than assuming them:
- `/home/francesco/projects/Aminds/.claude/settings.json` holds only a `permissions` block.
- `~/.claude/settings.json` holds `modelSettings: {claude-opus-5-5: {effortLevel: high}}` and no `model`, `fallbackModel` or `effortLevel` key.
- The subagent frontmatter is `model: opus`.

The Machine Timing override is closed and does not apply. I observed no fallback. This is a blind review of `main` at `a9a2a9c7` (revision 2). It is a recommendation for Francesco's approval, not a gate-pass.

# Gate 2 Architecture Review, attempt 2: R0536 Barrier Instrument (ADR-0075, PROPOSED, revision 2)

## Verdict: PASS WITH CONDITIONS (recommended)

All three blocking findings are closed in design:
- **BL-1:** the O8 proof chain is sound. I checked it clause by clause on the PDF and against every interleaving, and reproduced the before/after numbers.
- **BL-3:** B18 is real. It passes on the real K-BAR object and kills M54 and M55.
- **BL-2:** closed as text.

C1–C9 and m1–m8 are applied and true.

One new defect sits on the blocking line: **T11's payload-consistency oracle cannot see the one failure the parity design adds**, which is the next payload of the same parity (s+2) being read in round s. The ADR and SPEC therefore overstate what the harness shows. I measured this.

I grade it a binding pre-ratification condition, not a block, for three reasons:
- O8's normative claim rests on the [read]/[inferred] chain, which holds. Only the supplementary [prototype] sentence overstates.
- The fix is fully specified below, and I have shown that it works.
- Once it is a mutant, the mutation runner and A2 enforce it mechanically.

If Francesco prefers the stricter reading (a claim its evidence does not carry is BLOCKING), the same three items become a narrow attempt 3.

## What I ran

All work is in my own scratch directory `…/scratchpad/g2a2/`. Nothing in the repository was edited.

**Trees and listings**
- `git archive a9a2a9c7` gave two copies, `base` and `tree`. The regenerated patch applied to `tree`: 11 files, 1,024 insertions, no deletions.
- SPEC §2.2–§2.4 extracted: byte-identical to the patch's three new files.
- SPEC §2.5/§2.6 added lines: equal to the patch's, as multisets, for all 8 files.
- B11 (b): stripping the gated blocks from the 7 C/header/asm files gives files equal to base.

**Builds**

| image | kernel8.img | ELF | size |
|---|---|---|---|
| K-BAR, base vs tree | `092ccf4b107fb463…` | `254d6b45…` | 941,220 B |
| K-SMP, base vs tree | `697d1c3b…` equal | `7726316c…` | — |
| K-SMP with the *State of the Art* disk | `cf6abf53…` | — | — |

All match SPEC §4.2. The difference 941,220 − 915,156 = 26,064 B, as stated.

**Existing checks**
- `tests/check_smp_release.sh` on K-BAR and on K-SMP: **30 checked, 0 failed** on both.
- `check_component_observation.sh` on the tree: rc 0.
- `check_pmu_confinement.sh`: PASS.
- `verify_quotes.sh`: 228 checks, ALL PRESENT.

**Live harness** (this aarch64 host): `live_pipelined.c` on revision 1 code (the 85094a87 patch) and on revision 2. I also ran my own extensions:
- `lp2.c`: lag-k waits plus a period-4 oracle.
- `lp3.c`: drives the real `bar_shadow` through `smp_bar_boundary`.
- Mutants U13, U14, U15, the equivalent mutant, an alias probe, and a live U18.

**Object rules**
- My own B18 and B19 checkers (`tools/b18.py`, `tools/b19.py`), on the real K-BAR objects.
- M54 and M55 assembled and checked.
- C1: `nm -u` on the real object, and M21/M22 compiled.

**PDF:** DDI 0487 M.d (sha256 `80d589a4…`, matching the excerpts), pdfminer under `python3 -I`, indices 277–282.

**Schedule:** a property script and an exhaustive search.

**Also run:** T10's prototype on revision 2 code.

**Not run:** host `verify`, Debug, the plain/KS/K-SMP-FAULT OFF hashes (text-level B11 only), and anything on the board.

## 1. What is genuinely new in revision 2

1. **O8, payload reuse.** Two 32-byte payload buffers in control line 1, selected by sequence parity. All payload words are loaded at `bw_got`.
2. **A new instrument class.** The *concurrent record observer* amends ADR-0072 D9's class (I) definition.
3. **Two new structural rules:** B18 (the K-BAR `smp_idle`) and B19 (where payload loads happen).
4. **A period-32 measurement schedule** with `BAR_TAINT` 32.

Revision 1's novelties stand as attempt 1 described them.

## 2. Priority order (§7.3; scanline determinism above it)

- **Determinism / Historical Fidelity:** unchanged. No model file is touched, and B18 now closes the `smp_idle` hole in the structural proof.
- **Architectural Correctness:** BL-1 is fixed in the primitive itself, not in the instrument's reading of it.
- **Performance:** three worker instructions. Both buffers share line 1, so line traffic is the same as revision 1 [inferred, stated].
- **Maintainability:** the parity is pinned by B6 (source) and B19 (object). Widths and the slot count are `_Static_assert`ed (C6).
- No convenience-driven choice was found.

## 3. Boundaries

| boundary | status |
|---|---|
| §14.2 | Touched, and now **named** (D12.3, A-Q1). |
| §16.3 | Touched. The two-slot coupling is recorded as R-BAR-RING2. `am_bus_den_defer` has no non-test caller (I grepped). |
| §14.3, §14.4, §15.6, §16.2 | Not touched. The worker only reads, B3 confines its stores, and its new loads are its own control cell. |

## 4. ADR determination

ADR-0075 remains the vehicle and no additional ADR is needed. It now amends ADR-0072 D9's definition, named as an amendment and put to Francesco under §6.3 (Amends item 8, A-Q1). Project precedent (ADR-0074's Amends list) supports carrying a named amendment inside the deciding ADR.

## 5. The re-review checks (C9 scope)

### BL-1: closed in design

**Proof chain, checked on the PDF.**
- Indices 277–279 hold the Barrier-ordered-before clauses: DMB FULL, Release ("E2 is an Explicit Memory Write Effect with Release semantics"), and Acquire.
- Barrier-ordered-before is a member of Locally-ordered-before, which feeds Locally-hardware-required-ordered-before and then Hardware-required-ordered-before (idx 279).
- Explicit-Observed-by has a Reads-from-memory clause requiring "different Processing Elements" (idx 280).
- Observed-by is defined at idx 282.
- B2.3.9 (idx 282): Ordered-before ⊇ Hardware-required-ordered-before ∪ Observed-by. "for an Effect E1 that is Ordered-before an Effect E2 … E2 is not Observed-by E1".

The chain:
1. The worker's payload load R is Barrier-ordered-before its STLR (or DMB;STR) of ack s, or of any later ack.
2. That store is Observed-by core 0's acquiring load (or LDR followed by DMB).
3. That load is Barrier-ordered-before core 0's store W for s+2.
4. So R is Ordered-before W, and R cannot read W.

The excerpts are verbatim. The citations carry the claim.

**Every interleaving (traced in `smp_bar.c`):**
- **Shadow:** publish p+1 comes after the wait for p−1 at the previous boundary, so core 0 holds ack ≥ (p+1)−2. This holds per worker, also when the K1 worker changes after a death.
- **First rounds:** s=1 and s=2 need ack ≥ −1 and ack ≥ 0, which hold trivially. The worker's initial `x27=0` means it waits for a sequence other than 0.
- **Part A and MODE switches:** each waits for s itself. That covers the into-switch, the back-switch, and the DMB discipline (LDR+DMB on core 0, DMB+STR on the worker: the DMB FULL clause).
- **Part A → Part B:** the last Part A wait was for s itself.
- **Timeouts:** every timeout path sets `dead` (shadow, `bar_set_mode`, variant rounds). No path publishes to a dead worker (the `wm` mask, the `w_ok` gate, the back-loop test).
- **Dead but slow worker:** its buffer is never rewritten.
- **Worker skipping p:** it reads buffer (p+1) mod 2, which is consistent.
- **Coherence:** the worker's acquired sequences are monotonic (CoRR), so it cannot ack ≥ s while in round s.

**Before/after reproduced** (`lp_rev1` / `lp_rev2`, 200,000 rounds):

| code | pipelined `x_d`=0 | consistency (pipelined), inconsistent |
|---|---|---|
| revision 1 | 199,821 of 199,937 | 70,162 of 190,896 |
| revision 2 | 0 of 199,909 | 0 of 186,437 |

**T10 prototype on revision 2:** 18 variant lines, `chk=0` on all 16 ECHO variants, `to=0` everywhere, `dead=0x0`.

**Live mutants:**

| mutant | T11 (i) `x_d`=0 | T11 (ii) inconsistent | killed by |
|---|---|---|---|
| U13 | 0 | 81,635 | (ii) only, as claimed |
| U14 | 199,804 | 77,411 | both |
| U15 | — | 168,044 of 168,044 (also non-pipelined) | (ii) |
| equivalent (TPUB moved back, parity kept) | 0 | 0 (my stronger oracle too) | truly equivalent for live tests; my B19 checker FAILs it (bw_got has two loads), so M56 is killed |

The claim is confirmed.

**B19 on the real object:** PASS.

### BL-3: closed

My independent B18 on the real K-BAR `smp_entry.S` (cpp `-DAMINDS_SMP_BARRIER=1`, plus the real `smp_entry.S.obj`):

| case | (a) | (b) | (c) | (d) | (e) |
|---|---|---|---|---|---|
| real K-BAR object | PASS | PASS | PASS | PASS | PASS (one CALL26 smp_core0_fatal, one JUMP26 smp_bar_worker; `smp_idle` is one relocated `b`) |
| K-SMP object | — | — | — | — | FAILs, so the rule discriminates |
| **M54** (`bl`) | FAIL | FAIL | — | — | FAIL |
| **M55** (`str x0,[x9]`) | FAIL | — | FAIL | — | FAIL |

Both mutants are killed. On M55 the stated set also includes (b); that holds only for the prototype's positional clause (m6).

R0535's 30 rules pass on K-BAR (0 failed). `tests/check_smp_release.sh:286` loops over plain and fault only, so the corrected wording ("blind to K-BAR's `smp_idle`") is true. The overstatements in 0.11, §4.2 item 3 and Amends item 9 are corrected.

### BL-2, C1–C9, m1–m8: verified as text (with spot experiments)

- **BL-2 (a).**
  - D12.3 now defines the observer and concedes that it misses "at a step boundary" (`0072…:41` quoted correctly).
  - Item 8 is an amendment named as such, and the header is corrected.
  - §14.2 is quoted verbatim (Manifest v2.1:1632).
  - R-PRES-INSTR-CORES (`:110`) is named with a disposition, and the question is put to Francesco in A-Q1.
- **BL-2 (b).**
  - Context 11 is conditioned on LACE, citing `0040…:71-72` and `:74-75`, both of which check out.
  - 115,500 × 312.5/312 ≈ 115,685, so "≈ 115,700" is correct.
- **C1.** `nm -u smp_bar.c.obj` gives exactly the four allowed symbols. M21 and M22 pull in `__aarch64_ldadd4_acq_rel` and `__aarch64_swp4_acq_rel`, so the pin kills them.
- **C2.** `x10` is a destination only in the prologue's three instructions, and `x26` never is. Five stores: two with base `x26`, three with base `x10`.
- **C3.** Schedule properties checked by script:
  - every class once per residue mod 8 (and so mod 2 and mod 4);
  - all 16 ordered pairs exactly twice (cyclic);
  - positions match SPEC;
  - A and B hold different residue sets mod 16;
  - revision 1 mod 4 was {A,B},{A,B},{1,3},{1,3}.

  Exhaustive search:
  - period 16 with mod-4 balance and every pair once: **0 solutions**;
  - period 16, mod 2: 32,256 solutions;
  - period 16, mod 1: 331,776 solutions;
  - period 32 with the extra "one OFF and one ON per residue mod 16": no solution (363 M nodes, first symbol fixed to A, which is valid under the A↔B and OFF↔ON symmetries).

  All claims are true.
- **C4.** `ms` and `rd` are committed only for counted fields, the same set as `nbv`. The new cause and the undetected mid-stream case are stated.
- **C5.** I6 (`secondary_release.md:71`), R-IC-OBS-X (i)(v)/(i)(viii) (state file `:228`) and R-PRES-INSTR-CORES are all named with dispositions.
- **C6.** Four `_Static_assert`s are in the hunk, and K-BAR compiles with them. B15 ties them to two `ldrh w0,[x14,x0]` and two `ldr x3,[x14,x16]`, which I confirmed in the object.
- **C7.** Code and table agree: into-timeout prints `timeout`, back-timeout goes into `to`.
- **C8.** B2.12.2's memory-type sentence, B2.12.5's "pair" and "single outstanding" sentences, K11.3.4's `LDAXR`/`CBNZ W5, Loop`, and D1.7.1.5 are all in the excerpts. `mmu.c:23,41` is cited.
- **m1:** one `bar_sev_publish` symbol, and the `.constprop` clones of `bar_a_variant` exist, as stated.
- **m4:** the neighbours from `nm -n` are as stated.
- **Counts:** 19 rules; 58 structural mutants (counted from the table); 18 unit/live; 76 in all. True.

**Rule-14 deviation.** Revision 2 ran Gate 1 on Opus. This is recorded honestly in all three documents, quoting rule 13 (`CONCURRENT_RELEASE_PROTOCOL.md:153`) and saying explicitly that it is a deviation, not the rule. No ratification is overstated: Status says "Not ratified", and the item markers are `<date>` placeholders.

## BLOCKING findings

None (see the verdict for the one finding graded as a condition rather than a block).

## Conditions (binding; apply in the Gate 1 text before ratification)

**C-A: T11's oracle cannot see a same-parity reuse, and the evidence claims overstate it.**

T11 (ii) makes a round's argument hit when p is even and miss when p is odd. Rounds s and s+2 therefore expect the same acknowledgement. Reading s+2's payload in round s, which is exactly what O8's precondition forbids, is invisible to it.

Measured in my `lp2.c`, revision 2 code, with core 0's wait lagged to p−k (k ≥ 2 breaks O8's precondition):

| lag | prototype's check (miss bit = parity) | period-4 oracle |
|---|---|---|
| k=1 (correct) | 0 | 0 (4 runs: 160,470 / 182,167 / 181,915 / 154,045 sampled) |
| k=2 | 0 | 11, 9, 23, 24 (4 runs) |
| k=3 | 0 | 18 |
| k=8 | 0 | 143 |

`x_d`=0 stays under 1 % at k=2 and k=3, so T11 (i) does not catch the break either.

So these claims overstate: ADR O8 "Shown, not only argued … 0 and 0", SPEC §4.2 item 7 "This is evidence for O8", the T11 row, and the release document's bullet. What the original oracle shows is that the single-buffer race is closed and the parity is wired.

**Fix:**
1. Change T11 (ii)'s ring to slot 0 serial 1000 with n = n_words = 320, and slot 1 serial 1001 with n = n_words = 10.
2. Set round p's A0 by p mod 4: 0 → 1000, 1 → miss, 2 → 1001, 3 → miss.
3. Assert that the miss bit equals s & 1, and for even s that the lines read equal the value learned for s mod 4 in a non-pipelined warm-up.
4. Add a positive control, **U19** ("the harness's wait lagged to p−2"), which T11 must flag.
5. Reword the three claims, or re-run and cite the new numbers.

Driving the real `bar_shadow` through `smp_bar_boundary` (my `lp3.c`) gives 0 bad on revision 2 in 3 runs. A live U18 there gave 1, 0 and 5 bad, so it is not a reliable live kill. U18 stays T12's (see C-C).

**C-B: B19 does not enforce D8.2's "no other instruction loads the control cell but the four sequence loads".**

A copy of `x9` evades it. Probe: `mov x3, x9; ldr x7, [x3, #(BAR_C_PAY+BAR_P_TPUB)]` in `bw_ack` passes B19 as specified. I confirmed this on the assembled object. It is the same class as attempt 1's C2.

**Fix:**
- Pin `x9` as a destination only of its three-instruction prologue.
- Pin `x9` as a source only of the four sequence loads and `add x8, x9, #0x40`.
- Add the alias mutant (M59).

**C-C: T12's kill of U18 depends on a worker script the spec does not name.**

With a fake worker that acknowledges on its first poll, U18 never produces a publish holding less than s−2. A worker that acknowledges only after three or more polls does.

**Fix:** name that run in T12, and tie U18 to it.

Under C-A to C-C, update every count consistently: 59 structural mutants, 19 unit/live, 78 in all (R0535 C2's lesson).

## Minor notes

- **m1.** The SPEC Contents still say "B1-B17" and "six existing files".
- **m2.** D7.5 (b) and R-BAR-SERIAL size the ON-only cost at "about one bracket per ON boundary … computable from printed numbers". The post-bracket statistics loop (up to three workers, two `hist_add` calls each, plus bookkeeping) is outside both. State it as a lower bound, or add an ON-k=0 class.
- **m3.** The rule-14 deviation is honest, but the policy has no provision that grants it. Francesco should acknowledge it explicitly. It does not affect the technical verdict.
- **m4.** The release document's revision-1 "Gate 1" section keeps revision 1's counts (17/49, O1–O7, period 8). Mark it superseded.
- **m5.** R-BAR-SPACING's neighbour list omits `g_bar_ctl` → `g_bar_ack` (`0x6a4900` + 0x180 = `0x6a4a80`): ctl[2] line 1 sits next to ack[0] line 0, which have different writers.
- **m6.** M55's stated failure of B18 (b) relies on the prototype's positional clause ("`ext[0]` at `smp_idle`+1"). Gate 3 must keep that clause, or else state M55's kill as (a), (c), (e).
- **m7.** T11 reimplements the pipelined wait rather than running `bar_shadow`. Optionally, also run T11's oracle through `smp_bar_boundary` (feasible, as `lp3.c` shows).

## Recommendation to Francesco

**PASS WITH CONDITIONS C-A to C-C, applied in the Gate 1 text before you ratify ADR-0075.** The primitive's payload handling is now correct and proven from the cited clauses. The K-BAR `smp_idle` is pinned. The observer classification is put to you as what it is: an amendment of ADR-0072 D9 that touches §14.2.

What remains is one test oracle, one rule pin and one test script. All three are specified, and none changes the design. A-Q2 (a) remains reasonable.

**Files**
- Release documents:
  - `/home/francesco/projects/Aminds/releases/R0536_Barrier_Instrument/docs/adr_0075.md`
  - `/home/francesco/projects/Aminds/releases/R0536_Barrier_Instrument/specs/barrier_instrument.md`
  - `/home/francesco/projects/Aminds/releases/R0536_Barrier_Instrument/R0536_Barrier_Instrument.md`
- Prototype and sources:
  - `/home/francesco/projects/Aminds/releases/R0536_Barrier_Instrument/docs/prototype/live_pipelined.c`
  - `/home/francesco/projects/Aminds/releases/R0536_Barrier_Instrument/docs/sources/ddi0487_md_b2_3_7_b2_3_8_hwreq_observed_by.txt`
- Scratch evidence, all under `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2a2/`:
  - `live/`: `lp2.c`, `lp3.c`, mutant binaries
  - `tools/b18.py`, `tools/b19.py`, `tools/sched.py`, `tools/sched32.py`
  - `mut_*`, `b18_M54`, `b18_M55`
  - `kbar-id/`, `ksmp-*`: builds
  - `r0535_*.out`
  - `pdf/`
