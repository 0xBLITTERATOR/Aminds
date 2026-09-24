# R0498 — blind Gate 2 of ADR-0045 Amendment A1

## Attempt 1 — A1 as drafted (2026-09-24, blind Opus 5) — FAIL

Verdict: FAIL, with two blocking findings the session **verified itself at
source and confirmed**, and one it had already found independently at
Gate 3. The reviewer recommends a new ADR rather than an amendment, and
sends the release back to Gate 0 (the sweep, the /LED evidence) and Gate 1
(placement, rate, arithmetic). Francesco ratified A1 while the review ran;
the findings are therefore carried to him rather than applied silently —
two of them change what he ratified.

| # | finding | the session's own verification | disposition |
|---|---|---|---|
| **B-1** | under C-AU1 the filter is bypassed for this demo, so A1 changes nothing audible here, and the Gate 0 record omitted the /LED evidence its own register row carried | **CONFIRMED before the review returned**: a host probe traces the guest driving PA1 → 1 at frame 556 (t ≈ 11.1 s) and leaving it there, while the music starts at t ≈ 19 s; measured, A1 as ratified leaves the demo's 11,272/2,965 steps exactly as they were, and forcing the filter engaged gives 0/0 | recorded in **A1.6** (written at Gate 3, before the review) and now in the record; **it is one of the two things put to Francesco** |
| **B-2** | "Figure 5-5: −30 dB by ≈ 10 kHz ⇒ 30 dB/octave ⇒ five poles" is not carried by the figure | **CONFIRMED**: calibrated the axis from the figure's own tick columns (17, 27, 37 = 5, 10, 15 kHz ⇒ 2 columns/kHz, origin at the y-axis), cross-checked against Figure 5-6's "4kHz" marker; the 0 dB top ends at ≈ 4 kHz and the diagonal meets the −30 dB **floor** at ≈ 7 kHz, and its run is six columns because there are six text rows. The figure states no order | §3b of the record rewritten; **A1.D2's derivation is withdrawn and the order goes to Francesco's ear as a convention** |
| **B-3** | the Gate 0 sweep searched "low-pass" and missed `node0117` (*"audio filter control (A500 & A2000)"* — C-AU1's real primary node), `node00F0` (*"the Amiga's 7 KHz cut-off filter"*), `node00F2` (bypass leaves the path open) and node00EE's closing sentence (*"an external filter … may be required"*) | **CONFIRMED**: a plain `filter` sweep returns nine nodes, not five | §3a added with a per-node disposition; the citation corrected from node014A to node0117 |
| B-4 | A1 did not state the placement, the rate, or the arithmetic | the implementation answers it: post-mix, at ADR-0046 D2's cadence, run **unconditionally** so attached and unattached runs stay bit-identical, the accessor left `const` and pure, the state last in the struct so no asserted offset moves | to be written into the decision text; the reviewer's §14.3 objection — a machine filter parameterised by a Platform Output tap constant — stands and is answered in the redraft |
| C-2 | the one-pole alternative was rejected "because the corpus does not carry it" while the adopted shape is not carried either | **CONFIRMED by B-2**: the asymmetry is real | both shapes become candidates under one convention, chosen by ear |
| C-6 | node00EE's bypass exists only on *"later A500 models"*, and the reference machine names no board revision | **CONFIRMED at source** | **the second thing put to Francesco**, and it may resolve B-1 entirely |
| C-4 | DDRA is 0 after reset, so PA1 reads 1 (pulled up) and a freshly reset machine boots **bypassed** | **CONFIRMED** (`am_cia.c`'s `port_read`) | to be stated in the redraft |
| C-1 | the Platform Output reconstruction question is a separate row, not a rejected alternative | — | attempt 2 C-10: row **R-AU3** added |
| C-3 | ADR-0045 D3's held-byte residual is undispositioned, and a filter smooths it rather than resolving it | — | attempt 2 C-9: row **R-AU2** added and disclosed in A1.D5 |
| C-5 | the fixed-point contract is absent (width, structure, rounding, coefficient derivation, headroom) | — | answered by the implementation: Q30/Q12, two biquads + a real pole, round-to-nearest, numerators derived for unity DC, the ℓ¹ headroom stated |
| C-6 | node00EE's bypass is conditioned on "later A500 models" and the reference machine names no revision | source read | **the question that resolved the release** — Francesco: early A500 |
| C-7 | the instrument taps the post-mix pair through the tap contract, not "the machine's own stream, no HAL" | — | the record's Instruments and §2 corrected |
| C-8 | the state's owner is unnamed, and the byte-identity regression is weaker than the bypass-identity one | — | attempt 2 C-4: owner named in A1.D4; the bypass-identity form is impossible (no bypass) and its real equivalent — R0437's golden reproducing byte-for-byte — passes |
| M-1 | the plateau orderings in the record are slightly wrong | recounted | corrected |
| M-2 | A1.4 and A1.D2 are in tension (his ear vs the figure's shape) | — | resolved by the re-decision: C-AU2 is his ear |
| M-3 | Gate 4's performance line should name its bar | — | ADR-0052's busy+output ≥ 1.15× named in A1.5 |
| M-4 | a five-pole 5 kHz filter's group delay against ADR-0056 C-AD1's ≈ 22 ms A/V offset | sub-millisecond | stated here: the cascade's group delay at DC is 0.10 ms (computed from the shipped coefficients), three orders below C-AD1's offset and inside its own disclosed variation; no row owed |

**What the session did NOT do:** apply B-2 and C-6 to the ratified text by
itself. A1.D2's shape and C-AU1's applicability are what Francesco
ratified, and B-2 says the shape rests on a reading the source does not
support while C-6 says the switch may not exist on the machine he owns.
Those go back to him.

## Attempt 2 — A1 after the re-decision (2026-09-24, blind Opus 5) — FAIL

*"The engineering is sound — the filter is correctly derived, correctly
implemented, deterministic, and I reproduced every number in it
independently."* The reviewer re-derived every Q30 literal from `w0` and
the two Q values, reproduced the step and impulse literals, measured the
real settling (60 taps) and the step overshoot (18,588, +13.45%), and
re-read Figure 5-5's geometry independently — confirming attempt 1's B-2
and, this time, cross-checking the axis against Figure 5-6's four markers.
The FAIL is the record: the refuted figure reading and the withdrawn
switch survived in seven places, including the shipped function's own
"why" comment. **He also withdrew attempt 1's recommendation of a new ADR:
with the switch gone the stage is one linear function of the mixed pair,
completing a deferral ADR-0045 wrote about itself three times, so an
amendment is correct.**

| # | finding | verified | applied |
|---|---|---|---|
| B-1 | `am_chipset.c`'s "WHY FIVE POLES" paragraph still derived the order from "−30 dB at 10 kHz" | read | replaced: the corpus's knee and cut-off, and the order as C-AU2 with owner and trigger |
| B-2 | `am_chipset.h` declared a /LED switch the function does not have, and repeated the figure claim | read | both replaced; the overshoot stated |
| B-3 | ADR-0045's Status line still said "switched by CIA-A PRA bit 1" | read | "always in circuit… no bypass bit" |
| B-4 | the machine's coefficients are tuned to ADR-0046 D2's tap constant, undeclared and unguarded | read | `AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK` names it once, the bus taps on that name, a `_Static_assert` beside the coefficient table pins the pair, A1.D1 owns the coupling and the D2 annotation says K is no longer Platform Output's alone |
| C-1 | A1.5's "nothing else in `src/`" was exceeded by `am_bus.c` | read | the file added and the deviation recorded (rule 14) |
| C-2 | A1.5/A1.6 owed impossible obligations (the switch "both ways") | read | replaced with what shipped |
| C-3 | three more sentences the re-decision falsified | read | corrected |
| C-4 | A1.D4 misplaced the state and named no owner | read | the real placement, its reason, and the owner |
| C-5 | the evidence table said 15 checks and described the switch | ran it: 17 | corrected in the release document and the register |
| C-6 | the release document, the record and the register still cited the figure as stating the shape | read | all three corrected |
| C-7 | "the reference machine profile gains a line" was applied nowhere | swept | **ADR-0020's element table annotated in place** |
| C-8 | C-AU2 and R-AU1 had no register rows | read | both added, with owner and trigger |
| C-9 | attempt 1's C-3, now load-bearing: unity DC gain preserves D3's held byte forever | read | **R-AU2** opened, disclosed in A1.D5, and the test's dependence on it named |
| C-10 | attempt 1's C-1: the Platform Output reconstruction question | read | **R-AU3** opened |
| C-11 | C3's assertion is now checked only on a DC plateau | read | the mock runs a SCRATCH chipset's output stage per tap and requires equality at every tap; the settled check stays as the DC cross-check |
| C-12 | the 256-tap threshold cited a settling figure the suite does not measure | the reviewer measured 60 | the comment cites 60 and calls 256 the margin |
| C-13 | the new MUTATING function had no call-site discipline | ran the script | **check (7)** added to `check_bus_discipline.sh`: exactly one caller, `am_bus.c` |
| C-14 | the filtered pair exceeds D2/C1's published ±16,384 | the reviewer measured 18,588 | stated in A1.D1, the header and the D2 annotation |
| M-1…M-3 | the verify echo, `ok` not re-initialised, `set_led` driving OVL | read | all three |
| M-4 | the figure was abridged in the record whose §3b argues from its row count | read | transcribed whole |
| M-5 | 2,748 (offline float) vs 2,716/3,236 (shipped fixed point) unreconciled | read | both named, each labelled |
| M-6 | the overflow margin was computed from the input bound, not the intermediate node's ℓ¹ | the reviewer computed 1.14e8 / 1.8e17 | the real derivation |
| M-7 | ADR-0046's Status did not record the annotation, and D2's "mutates no model state" is now false of that block | read | both |
| M-8 | attempt 1's log compressed nine findings into one row, so three could not be checked | read | the row expanded to one per finding, above |
| M-9 | two 85k-line build logs were committed | `git show` | removed from the index and `build-*.log` added to `.gitignore` |

Attempt 3 follows.

## Attempt 3 — after attempt 2's repairs (2026-09-24, blind Opus 5) — FAIL

Everything the reviewer re-derived, re-measured or mutation-tested came
out sound for the third independent time; the FAIL is two surviving
§6.4 misattributions of the refuted figure reading, plus a defect the
session itself had introduced.

| # | finding | verified | applied |
|---|---|---|---|
| B-1 | A1.1 item 1 still said *"Figure 5-5 gives its response — flat to about 5 kHz, −30 dB by about 10 kHz"*, contradicting A1.D2 forty lines below | read | replaced with the caption and the three sourced statements; the order pointed at C-AU2 |
| B-2 | the shipped comment's closing sentence still paired 10 kHz with the figure's −30 dB and counted it among "the manual's FOUR statements" — and it is arithmetically impossible on the comment's own reading | read | "three statements", the parenthetical deleted, "nothing here is derived from the figure" |
| C-1 | the record's §5 still said *"the shape comes from Figure 5-5 or it is not asserted"* | read | the shape is C-AU2, not a source |
| C-2 | `am_audio_sink.h`, `am_bus.h`'s attach contract and `am_bus.h`'s off-path cost still published the pre-A1 contract and the ±16,384 bound | read; the ℓ¹ bound ±23,358 recomputed | all three annotated in place |
| C-3 | A1.5's file list was still short: the struct grew, so `main.c`, `mmu.h` and `test_disk_drive.c` changed too | read | added, with ADR-0054 D5 as the reason |
| **C-4** | **the new check reused `CHECK7_FAIL` and the number (7), which the ADR-0024 interrupt-acknowledge guard already owns — mutation-tested, the audio check FAILs and the interrupt guard then prints its header and NOTHING** | **reproduced** | renumbered **(8)**, `CHECK8_FAIL`, with the reason in the header comment |
| C-5 | the bench sheet's R-PO row was the R0496-era one: *optional*, "not owed", pointing at an image built before the filter existed | read | replaced with an **owed** `r0498-stage` ladder read, the 1.15× bar named and the build command given |
| C-6 | `test_audio_sink.c`'s PASS text still said the tap "mutates nothing" | read | restated: identity holds because the stage advances in BOTH |
| **M-1** | **the new check counted matching LINES: two calls on one line would have passed it** | **reproduced, then re-tested after the fix — it now FAILs** | counts calls |
| M-2 | the register said host `verify` 29,663 | ran it: 29,666 | corrected |
| M-3 | ADR-0020's Status did not record its annotation | read | added |
| M-4 | the header said "deliberately not clamped" while the code clamps | read | the header says not clamped to the mix's bound; the code's saturation documented as a guard the ℓ¹ bound shows cannot fire |
| M-5 | two more build logs still tracked from Gate 3's commit | `git ls-files` | removed from the index |
| M-6 | the record carried both the pre- and post-repair lead-in to the figure | read | one |
| M-7 | two HAL constants derive the same rate | read | named beside the cadence macro as consumers |
| M-8 | "a 24,000-peak square wave" is peak-to-peak | read | "±12,000" |

The reviewer also confirmed, independently and by mutation, that the
scratch-output-stage check fires at moving taps and catches a wrong
delivered value; that the `_Static_assert` fires when the cadence moves;
and that the 256/60 settling justification is correct (a step is
permanently exact from tap 60, an impulse from tap 56). Attempt 4
follows.

## Attempt 4 — after attempt 3's repairs (2026-09-24, blind Opus 5) — PASS WITH CONDITIONS

The first non-FAIL, at the fourth attempt. *"The engineering reproduces
for the fourth independent time — I re-derived every coefficient, the
magnitude table, the step/impulse literals, the settling tap and the group
delay from scratch, and all of them are exact."* Five conditions and two
minors, **two of them defects the previous round's repairs introduced**.
All applied; the reviewer's own recommendation was that a fifth full
attempt is not warranted by findings of this size.

| # | finding | the session's own verification | applied |
|---|---|---|---|
| **C-1** | the ℓ¹ figure `1.4257` and the bound `±23,358`, published at four sites, cannot be re-derived: the norm is **1.425947011** and the bound **±23,363** — and it is ATTAINED | **reproduced**: the ℓ¹ norm computed from the shipped Q30 coefficients is 1.425947011 → 23,362.716, and an input of 16,384 × sign(h[N−1−k]) drives the shipped integer code to **23,363**; under C1's real asymmetric −16,384..+16,256 the extremes are **+23,207 / −23,335** | all four sites corrected, the bound described as attained, the asymmetric extremes added |
| C-2 | ADR-0046's Status annotation published the step PEAK (±18,600) as the bound, 25 % narrower than the three headers | read | both figures given: 18,588 for a step, ±23,363 as the ℓ¹ bound |
| **C-3** | **check (8) had no strip guard — the branch every other check carries — so a TU that fails to strip is SKIPPED, and a second caller planted in it reports a PASS** | **reproduced** with a stripper that fails on `am_cia.c` only, then re-tested after the fix: it now prints `[FAIL] could not strip comments from src/machine/am_cia.c` | the guard added, with R0387's reason and the mutation in the comment |
| C-4 | two live cross-references still sent the reader to "check (7)", which is the interrupt-acknowledge guard | read | both → (8) |
| C-5 | A1.5's file list, corrected once, was still short by the two headers its own C-2 repair had changed **in the same commit that declared it complete**, plus `CMakeLists.txt` | `git diff` over R0498's commits | six files, three reasons, and the lesson written into the note |
| M-1 | the cadence paragraph called the HAL figures "consumers, not second definitions" — they are hardcoded duplicates that nothing pins, and `PWM_RANGE` was unnamed | read | three figures named, and what the assertion does and does not guarantee |
| M-2 | "the four `sizeof` assertions" — there are three, plus one prose figure | read | corrected |

The reviewer also verified independently, by mutation, that check (8)
bites on a second caller in another TU, on two calls on two lines and on
**two calls on one line**; that the interrupt-acknowledge guard reports
its own result when check (8) fails; that the Figure 5-5 sweep is clean
(the one surviving "/LED bypasses" line is inside R-AUD1's dated fourth
reading, superseded in the same cell by the fifth — history, and it
stays); and that the bench sheet's R-PO row is actionable, because the
stage is excluded by `AMINDS_KICKSTART`/`AM_ENGINE_PROFILE` and **not** by
R0497's `AMINDS_BRINGUP_STAGES`.

**Gate 2 is Francesco's to pass.** R0498's Gate 5 waits on his board
listen; these errata are applied before it, on the ADR-0036 A2 precedent.

