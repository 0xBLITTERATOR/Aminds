# R0460 / ADR-0057 revision 3 — Gate 2, attempt 3 (blind verification pass)

**Model, as configured (§7.2; Gate Model Policy rule 14).** Opus 5, at this
subagent's frontmatter default (`.claude/agents/gate-architecture-review.md`,
`model: opus`). No milestone override applies — the Machine Timing
design-phase pin closed 2026-08-24 (`CLAUDE.md`). Settings read, not
assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and no model pin; `~/.claude/settings.json:21` carries
`"model": "claude-fable-5-1[1m]"` for the *session* only, with no
`effortLevel` and no `fallbackModel`. Subagent frontmatter takes precedence
over the session model, which is why this review is Opus. No fallback
observed. Effort: the maximum available to this invocation.

**Scope.** A **mechanical verification pass**, not a fresh review. Attempt
2's direction, scope, ADR necessity and boundary analysis are settled and
are not re-argued. I checked (1) whether each of attempt 2's N-1…N-19 and
m-A…m-J is applied to the letter, (2) every fact, figure and citation new or
changed since attempt 2 read the tree, (3) internal consistency after the
edits, against the two specs, the live register and ADR-0056 A3.5.

**Basis, and a note on the moving tree.** I began at `main` `bd015ac6`, the
commit named in the brief. Commit **`45205753`** landed mid-review (10:34),
changing `docs/research_gate0.md`, `specs/pmu_instrument.md`,
`docs/sources/a72_trm_r0p3_pmcr_el0_lc.txt` and `verify_quotes.sh`. **All
findings and line numbers below are against `45205753`**, and §2.1 records
what that commit changed and what it costs. Diffed `3e243abd..45205753` and
read every changed hunk. Re-ran `verify_quotes.sh` (42 checks, exit 0).
Re-ran `aarch64-none-elf-gcc -Q --help=optimizers -O3 -mcpu=cortex-a72`.
Re-derived every arithmetic claim. Read `main.c`, `guest.c`,
`guest_image_valkyries.h`, `am_pmu_rpi4.c`, `CMakeLists.txt`, `plan.md`,
`reading.md`, Manifest §4.3.1, ADR-0056 A3.5 and the live register.
Nothing on hardware. No ROM read.

---

## 0. Verdict

**PASS WITH CONDITIONS.** Twelve conditions, ten minors.

Seventeen of nineteen conditions and nine of ten minors are applied to the
letter, and I verified the substance rather than the changelog: the probe's
must-advance set is exactly the set attempt 2 named; the cross-image
`INST_RETIRED` check, the one-tree/sha256 clause, the source-level
confinement check, the mailbox owner, the bracket placement and the
post-probe re-zero are present and correct; the corrected PMCEID0 bit list
expands right; the worst-case poll margin re-derives exactly; the committed
toolchain output reproduces byte for byte, banner included. And commit
`45205753` found, unprompted, a real Gate 0 defect no reviewer had raised —
the record had **misdescribed the Manifest**, saying §4.3.1 "has nothing to
say here" when §4.3.1 has carried a normative host-platform group since
2026-08-25. I checked the correction against the Manifest: it quotes it
verbatim, and B-6 disposes of the consequences honestly, residue named.
That is the best single change in this revision.

What blocks ratification is **not design and not research — it is edit
propagation, one mis-cut citation, and one over-read one.** Revision 3 took
attempt 2's suggestion to spend boot 7 on C5 and did not carry it through
three sentences that still describe the old matrix, one of which (the
control-spread anchor) would void nearly every counter's attribution on the
day. The remedy for N-1 was applied with the wrong table row, in a way that
makes `verify_quotes.sh` report **PASS on its own header comment**. And
`45205753`'s `LC` repair, right in its instinct, states a conclusion its own
quotation does not carry and adds a wrap correction that can corrupt the
cycle count in precisely the case it exists to protect.

**The amendment is not yet fit to go to Francesco.** Every condition below
is a one-line to one-paragraph edit; none needs target time, new research or
a redesign. A mechanical re-check suffices — no fourth blind review.

---

## 1. Disposition of attempt 2's findings

### 1.1 Conditions N-1 … N-19

| # | applied? | evidence |
|---|---|---|
| **N-1** five missing excerpts + toolchain output | **PARTIAL — one defect** | Three TRM excerpts cut (`a72_trm_r0p3_pmu_register_widths.txt`, `…_mdcr_el2_hpmn.txt`, `…_pmceid.txt`), the GCC passages transcribed with an explicit provenance statement, S3's raw `-Q` output committed as `toolchain_alignment_defaults.txt`, and the verifier grown 33 → 42 checks, exit 0. I re-ran the compiler: the committed file reproduces **exactly**, banner included (`aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203`). HPMN's quotation is carried word for word (`…mdcr_el2_hpmn.txt:5-7`). **But the `PMOVSCLR_EL0` quotation is carried by nothing — C-2.** |
| **N-2** PMCEID0 bit list | **APPLIED, to the letter** | `research_gate0.md:177-184`: bits **1, 3, 8, 16, 18, 20**, with the correction annotated in place. I expanded `0x7FFF0F3F` independently — bits 0–5, 8–11, 16–30 — and all six are set. |
| **N-3** the probe's must-advance set | **APPLIED, to the letter** | `specs/pmu_instrument.md:34-38` (in the interface contract) and `:120-129`: must advance `PMCCNTR_EL0`, `INST_RETIRED`, `L1I_CACHE`, `BR_PRED`; a zero on `L1I_CACHE_REFILL`, `BR_MIS_PRED`, `L1D_CACHE_REFILL` is "a reading, not a failure". Exactly the set attempt 2 named. |
| **N-4** C1/C3 with no boot | **APPLIED — both halves, the honest option first** | `specs/image_layout_policy.md:11-16` (dropped from the table) and `:18-29`; ADR `:145-154`; and release acceptance 2 amended anyway (`R0460_Image_Layout_Policy.md:73-77`). |
| **N-5** C5 declared selectable | **APPLIED in the table, CONTRADICTED in the rule** | `specs/image_layout_policy.md:16` and ADR `:144` say "not selectable". `specs/image_layout_policy.md:180-181` heads rule 2 with "Among the **selectable** candidates (C0, C4, C5 as C4's stability evidence)". **C-1.** |
| **N-6** C5 not buildable twice | **APPLIED, three residuals** | `specs/image_layout_policy.md:31-52` defines C5 as C4's tree with the R0459 music-stage delta **removed** — the option attempt 2 itself named as most faithful — plus a falsification set that is not only a wall clock. Residuals: m-a (the delta is ~95 % `.rodata`), m-b ("from the R-PO image"), C-10 (the CMake option does not exist). |
| **N-7** cost constants | **PARTIAL** | Ranges applied (`:157-159`: 15–30 / 100–200 / 10–20), arithmetic required at **both ends**, an "undetermined" verdict where the ends disagree, and the `L2D_CACHE_REFILL` follow-up boot pre-declared (`:161-166`) — all to the letter. **The anchoring half was not applied.** **C-5.** |
| **N-8** the 10 % anchor | **APPLIED in form, wrong anchor set** | The guard is pre-declared at `:149-153` exactly as asked ("a third of 10 % … reported as void"). But the control set became **boots 1, 2 and 8**, and boot 2 is C0 *Kickstart*. **C-4.** |
| **N-9** which number the rule reads; 1 %'s basis | **APPLIED, to the letter, both halves** | `:98-101` — every §4 comparison from the wall clock in ms, the ratio derived for reporting only, quantisation stated at 0.29 %. `:186-193` — 1 % restated as "a sixth of" the 6.1 % margin, "a choice, and this is the choice", revision 2's wrong claim annotated. Re-derived: (122−115)/115 = 6.087 %; /6 = 1.01 %; 0.02/3.41 = 0.587 %; 0.01/3.41 = 0.293 %. All correct. |
| **N-10** cross-image `INST_RETIRED` | **APPLIED** | `:130-135`: ±2 % of boot 1 across images, the consequence stated ("not a layout variant at all"), the basis stated (4× the within-image tolerance), and what carries validity for the single-boot images enumerated. Release acceptance 1 carries it. One gap: C-12. |
| **N-11** one tree, per-image sha256 | **APPLIED, to the letter** | `:103-109`, including why (D6.1's claim is uncheckable otherwise). |
| **N-12** the unit's guard and header contract | **APPLIED, placed differently** | `specs/pmu_instrument.md:17-28`: the `#ifdef AM_ENGINE_PROFILE` guard and the header sentence named as contracts; `am_engine_prof_now()` explicitly stays behind the switch; the wrap logic explicitly *ported* from `77acada7`, "not an ancestor of `main`". Attempt 2 asked for this in §7; it landed in §2, which is the correct home for changes *inside* the unit. Accepted. |
| **N-13** source-level confinement | **APPLIED, to the letter** | `specs/pmu_instrument.md:201-208`, with R0435 D3's LTO precedent as the reason. |
| **N-14** the mailbox state's owner | **APPLIED, to the letter** | `specs/pmu_instrument.md:47-60`: `throttled` and `temp` in the reading with an explicit "no reply" case; `mbox_query` recovered into `am_board_rpi4` as its owner (§15.6); "no reply" declared a validity failure, not a blank. `PMCEID1_EL0` now printed (`:168`). |
| **N-15** bracket placement; re-zero | **APPLIED, to the letter, both halves** | `:138-142` (begin/end immediately around R0375's `CNTPCT` reads) and `:130-131` (step 8 re-zeroes `P|C` after the probe). |
| **N-16** Table 11-24's tail | **APPLIED, its own content uncited** | `research_gate0.md:94` dispositions the rows past `0x1B` and the `0x4x` block, and `PMCEID1_EL0` is printed. The committed excerpt still stops at `0x1B INST_SPEC`. **C-6.** |
| **N-17** the reserve column | **APPLIED, to the letter** | `specs/image_layout_policy.md:11-16`, a per-candidate column; C0 correctly identified as *being* the reserve's build. |
| **N-18** RTF-3 into the spec | **APPLIED, to the letter** | `:204-207` (rule 6), spec acceptance 4 `:224-225`. |
| **N-19** Platform Output conventions | **APPLIED, to the letter** | ADR `:214-225` classifies D6 in terms and adds D6.0, the permanent `[PMU]` print; ADR `:287-290` puts it to Francesco as the third item, crediting the reviewer. |

### 1.2 Minors m-A … m-J

| # | applied? | evidence |
|---|---|---|
| **m-A** /19, worst case | **APPLIED in the spec, NOT in the ADR** | `specs/pmu_instrument.md:150-157` derives 11.913/19 = 0.627 s, 2.1×, 1.5× at the 3-issue ceiling. Re-derived: 0.62700 s; 2³²/(2.16 × 1.5 GHz) = 1.3256 s → 2.114×; 2³²/4.5 × 10⁹ = 0.954 s → 1.522×. Exact. *(And conservative in a way the spec does not claim: the head and tail intervals are each ≤ T/20 under even print spacing, so /19 bounds them too.)* ADR `:107-109` still says "0.55 s apart, a 2.4× margin". **m-d.** |
| **m-B** `PMSELR` | **APPLIED, to the letter** | `specs/pmu_instrument.md:97-99`, with the reason and the prior art cited. |
| **m-C** `LC` | **REVERSED by `45205753`, and now over-read** | Revision 3 first resolved m-C by saying nothing depends on `LC`; `45205753` reversed that, cut and cited the TRM's LC text, and added it to the verifier. The instinct is right and the reversal is honest (`:113-116` annotates it). But the conclusion drawn exceeds the quotation, and the belt-and-braces repair introduces a new failure mode. **C-7, C-8.** |
| **m-D** ADR-0008 tense | **APPLIED** | ADR `:132`, "annotated in place **at Gate 3**". Confirmed no R0460/MDCR mention exists in `docs/adr/0008-*.md` yet — correct as written. |
| **m-E** "three pairs" | **APPLIED** | ADR `:113-116`: "two measured pairs and two singletons", and the list matches. |
| **m-F** §28.3's boundary criterion | **APPLIED in the ADR, NOT in the release document** | ADR `:10-13`. `R0460_Image_Layout_Policy.md:9-19` still rests on the two old bullets. **m-e.** |
| **m-G** "boot 1's image" | **APPLIED** | `:198-200` (rule 4 → "in the R-PO configuration"). Rule 1 at `:182` retains the phrase, but there it correctly names *C0's own* reading, which is on boot 1's image. No change needed. |
| **m-H** HPMN discharged free | **APPLIED, to the letter** | `specs/pmu_instrument.md:132-136`: `PMCR_EL0.N` at NS-EL1 reads back HPMN, so `n=6` **is** the check, performed and printed. |
| **m-I** the sitting record as a deliverable | **APPLIED** | spec acceptance 5, `:227-229`. |
| **m-J** one wording for one bar | **APPLIED** | Spec rule 6 `:204-207`, spec acceptance 4 and release acceptance 5 now all name both bars. |

**Tally: 17 of 19 conditions applied to the letter; 2 partial (N-1, N-7); 1
applied-but-contradicted (N-5); 1 applied-with-a-wrong-anchor (N-8). 9 of 10
minors applied; m-A in one artifact of two; m-C reversed on new evidence.**

Attempt 1's C-12(a) remains a Gate 5 deliverable, not a defect:
`HISTORICAL_BOOT_MILESTONE_STATE.md:307` still reads "the repaired images
unrun", and ADR D5 row 2 promises its closure. Noted so it is not lost.

---

## 2. New findings

### 2.1 What commit `45205753` changed, verified

**The Manifest §4.3.1 correction — verified verbatim, and it is the right
call.** `research_gate0.md:28-60` replaces the old claim that §4.3.1 "has
nothing to say here". I read the Manifest: §4.3.1 does carry a second,
normative group — *"Arm Architecture Reference Manual for A-profile
architecture (ARM DDI 0487); BCM2711 ARM Peripherals"* — added 2026-08-25 on
Francesco's approval when R0374 first depended on an AArch64 statement, with
the boundary declared normative and the clause *"Additional information
sources may be considered only when their reliability is evaluated."* Every
word the record quotes is there. Reclassifying the Cortex-A72 TRM as an
*additional* source with its reliability evaluated is correct, and B-6
(`:283-305`) discharges the three architectural leans honestly — including
admitting that DDI 0487 was **not** consulted and naming the residue. This
is Family-B work of the kind the Gate 0 protocol exists to produce, and it
was self-found. It should survive the next edit.

**The `LC` reversal — right instinct, two defects.** See C-7 and C-8.

**The verifier** now runs 42 checks, exit 0; the two new `LC` checks match
genuine TRM text in `a72_trm_r0p3_pmcr_el0_lc.txt`. My earlier concern that
that file was committed, uncited and unchecked while its header claimed
otherwise is **discharged** by this commit.

### 2.2 CONDITIONS

**C-1 — the rule still admits C5 as a selectable candidate.** Attempt 1's
B-5 and attempt 2's N-5 in their third location, now in the operative
sentence. `specs/image_layout_policy.md:180-181`:

> **Step 2 — the policy.** Among the **selectable** candidates (C0, C4, C5 as
> C4's stability evidence):

`:16` and ADR `:144` both declare C5 **not selectable**, and `:26` says
leaving it selectable "would let rule 4 elect 'C4 plus a kilobyte of junk'
as the project's declared policy". Rule 4 (`:198-200`) elects the fastest
among the survivors of a set this line says contains C5 — a build with
R0459's music stage deleted. Release acceptance 3 requires the rule to be
"applied as written", after a one-shot sitting.
*Remedy: `Among the **selectable** candidates (C0 and C4):`. C5's only role
is rule 3, which already states it.*

**C-2 — the `PMOVSCLR_EL0` citation is not carried, and the verifier reports
PASS on its own comment.** `research_gate0.md:93` quotes S1:

> the PMU register summary gives `PMEVCNTRn_EL0` as *"RW 32-bit Performance
> Monitors Event Count Registers"* and `PMOVSCLR_EL0` as *"RW 32-bit"*

The first half is carried (`a72_trm_r0p3_pmu_register_widths.txt:10`, with
the six `PMEVCNTRn_EL0` rows around it — the design-bearing fact, and it is
genuinely there). The second is not. The only overflow row in the excerpt is
`:6`, *"RW 32-bit Performance Monitors Overflow Flag Status **Set**
Register"* — that is `PMOVSSET_EL0`, a different register at a different
offset. `grep -a "PMOVS"` over the file returns **one** hit: line 2, the
file's own human-written header comment. And `verify_quotes.sh:40` checks
the bare string `"PMOVSCLR_EL0"`, so it matches that comment and prints
`[PASS]`.

That is worse than the gap it replaced: the excerpt now carries a machine
attestation that a citation exists when it does not, which is exactly what
the script's own contract (`:2-6`) exists to prevent, and it is attempt 1's
B-1 in miniature. I grade it a **condition**, not a blocker, for two reasons
stated so Francesco can overrule me: the fact is true and independently
established (the design rests on the *event counters'* 32-bit width, which
**is** carried and verified, and on the project's own measured wrap), and
PMOVSCLR's own width is load-bearing for nothing — the instrument writes
`0xFFFFFFFF` to it and reads its flags. A strict application of his ADR-0047
ruling would grade it blocking.
*Remedy: re-cut the summary so PMOVSCLR_EL0's own row is in the excerpt; and
make `check()` strip comment lines (`/bin/grep -a -v '^#'`) before matching,
so no check can ever pass on an annotation. Re-run.*

**C-3 — boot 7's reassignment was not propagated.** Revision 3 moved boot 7
from C0-Kickstart to C5-Kickstart (`:79`, note at `:82-84`). Two statements
still describe the old matrix:

- `:111-112`: *"Boots 1, 7 and 8 measure it; C4, C5 and C2 get one boot
  each and inherit that figure."* Boot 7 is no longer C0, and C4 and C5 now
  have **two** boots each. Should read: boots 1 and 8 measure it; C2 gets one
  boot; C4 and C5 one boot per configuration.
- `:26`: *"C5 is likewise **not selectable**: it has one image, so the 1 %
  pair rule cannot be evaluated for it."* C5 now has two images and rule 3
  (`:194-196`) explicitly evaluates both pairs (5 against 3, 7 against 4).
  The stated reason is false. *The true reason is stronger and should be
  given: C5 deletes R0459's music stage, so it is not a shippable
  configuration at all — it is a perturbation probe.*

**C-4 — the control-spread anchor now mixes build configurations, and would
void the attribution it guards.** `:149`: *"the control's own spread, which
boots **1, 2 and 8** measure"*. Boot 2 is C0 **Kickstart** (`:74`), and the
boot-1-against-boot-2 difference **is** the 6.16 % phenomenon the release
exists to explain (`:210-214` says so in as many words). Feeding it into a
guard that voids any counter whose control spread exceeds 3.3 % will void
essentially every counter's attribution on the day.
*Remedy: "which boots 1 and 8 measure" — the only same-image repeat left in
the matrix — and say the guard rests on two readings, which is the price of
spending boot 7 on C5.*

**C-5 — the three cost ranges are still unanchored (§7.2).** `:157-159`
pre-declares 15–30, 100–200 and 10–20 cycles with no source. N-7 asked for
anchoring *and* ranges; only ranges arrived. The values are plausible for an
A72 and the "undetermined" branch (`:159-160`) limits the damage, which is
why this is small — but three constants that gate the release's central
conclusion cannot be uncited.
*Remedy: cite the Cortex-A72 Software Optimization Guide (with its own
excerpt under N-1's discipline) or the project's own measurement; or state
explicitly that they are uncited engineering estimates, that the ranges are
wide because of it, and that "undetermined" is the guard.*

**C-6 — the Table 11-24 disposition asserts S1 content no excerpt carries.**
`research_gate0.md:94` states the table "runs `0x00`–`0x1E` and then jumps
to the ARMv8 optional block `0x40`, `0x41` …" and names `0x1C
TTBR_WRITE_RETIRED`, `0x1D BUS_CYCLES`, `0x1E CHAIN`. The committed excerpt
stops at `0x1B INST_SPEC` (`a72_trm_r0p3_pmu_events.txt:111,133`; `grep`
finds no `0x1C`/`0x1D`/`0x1E`/`0x40`). The claims are correct against the
architecture, and the disposition is the right answer to N-16 — but N-1's
discipline applies to it too.
*Remedy: extend the excerpt to the end of Table 11-24 and add checks for
`CHAIN`, `BUS_CYCLES`, `TTBR_WRITE_RETIRED` and one `0x4x` mnemonic.*

**C-7 — the new `LC` conclusion exceeds the text it cites, and B-6's own
rule forbids exactly that.** `specs/pmu_instrument.md:105-116` quotes the
TRM correctly:

> *"Long cycle count enable. **Selects which PMCCNTR_EL0 bit generates an
> overflow recorded in PMOVSR[31]**: 0 Overflow on increment that changes
> PMCCNTR_EL0[31] from 1 to 0. 1 … PMCCNTR_EL0[63] …"*

and then concludes *"the cycle count is free of wrapping **because LC is
set**, not by nature"*. The quotation is about **which bit sets the overflow
flag**; the conclusion is about **whether the counter counts past 2³²**.
Those are different statements, and the second is an *architectural* fact
about `PMCCNTR_EL0` in AArch64 — precisely the class B-6 (`:283-305`) has
just declared belongs to DDI 0487 and admits the record has not consulted.
Under §6.4 the release must not decide it by inference. (The excerpt's own
header, `a72_trm_r0p3_pmcr_el0_lc.txt:2-3`, repeats the same over-claim.)
*Remedy: state what the quotation carries — `LC = 1` moves the cycle
counter's overflow flag from bit 31 to bit 63 — and record the counter-width
question as an open architectural fact belonging to DDI 0487, discharged
operationally by C-8's fix and by the IPC plausibility check. Two lines, and
it makes the m-C reversal airtight instead of arguable.*

**C-8 — the belt-and-braces cycle-wrap correction can corrupt the reading in
exactly the case it exists for, and its wrap count is not printed.**
`:144-149` now has the poll accumulate a high word "**for bit 31, the cycle
counter's own overflow flag**". But `:43` states the latch uniformly:

> `/* Stop counting and latch: 64-bit totals = counter + (wraps << 32). */`

If `LC` were 0 *and* `PMCCNTR_EL0` nonetheless counts 64 bits — the reading
C-7 says the release has not established — bit 31 fires about four times in
an eleven-second run and the formula adds ~1.7 × 10¹⁰ spurious cycles to an
already-correct value, giving an IPC near 0.4 that would still pass the
0.5–3.0 plausibility check's lower neighbourhood. The safeguard becomes a
corruption path. Separately, `:169` prints `cycles=…` with **no** `(w=…)`,
which contradicts `:175`'s own rule that a counter printed without its wrap
count is unreadable.
*Remedy: state that the cycle total is the raw 64-bit `PMCCNTR_EL0` read;
that the bit-31 count is a **diagnostic** which must read 0 when `LC = 1`
and which voids the reading if it does not; and print it —
`cycles=…(w31=…)`. That keeps the belt and braces without letting them add
to the total.*

**C-9 — the ratification question names the wrong revision.** ADR `:277`:
*"**Ratify ADR-0057 revision 2**"*, in a document headed *"revision 3"*
(`:3`). `R0460_Image_Layout_Policy.md:87` likewise still says "ADR-0057
revision 2 PROPOSED" while `:90` says revision 3. Direct precedent:
ADR-0056's attempt-4 condition c-3 was this same defect.
*Remedy: revision 3 in both places.*

**C-10 — C5's build switch does not exist, and its creation is unscoped.**
`:47` says C5 "is built from the same commit as every other image, **with
one CMake option**". There is no such option: the music stage
(`src/hal/rpi4/main.c:1257-1308`) is guarded only by `#ifndef
AM_ENGINE_PROFILE`, deliberately outside the Kickstart-only block (ADR-0056
A3.5 says so: *"Both images carry R0459's music stage, which lies outside
the Kickstart-only block"*), and `grep valkyries` finds no switch in the
build files. Gate 3 must therefore **add** a build option to the shipped
build system for a measurement image, which no artifact names.
*Remedy: name the option, state that this release adds it for the
perturbation image only and that it is not a shipped configuration, and
require evidence that the delta actually left — the 6,640-byte
`k_guest_image_valkyries` array (`src/hal/rpi4/guest_image_valkyries.h:15`)
plus the `main.c` block — via the image size and sha256 the matrix already
records.*

**C-11 — boot 5's capacity reading is not comparable with boots 1 and 3.**
`:77` sends boot 5 (C5, R-PO) to the R-PO capacity line. But C5 removes the
30-second music stage that boots 1 and 3 run **immediately before** the R-PO
stages (`main.c:1257-1308`, then `:1341` R-PO and `:1481` R-PO +pacing), so
boot 5 arrives from a different thermal and delivery history — on a stage
whose own code compares configurations "thermal-matched" (`main.c:1460`).
C5 is not selectable, so no rule reads this number.
*Remedy: either drop the capacity line from boot 5 (returning ~40 s to the
sitting), or state that boot 5's capacity is reported, used by no rule, and
why it is not comparable.*

**C-12 — the ±2 % cross-image clause has no stated consequence for a
Kickstart boot.** `:130-135` applies the check to *every* boot against boot
1 (C0, R-PO), and declares that a boot outside it "is not a layout variant
at all — the rule does not apply to it". Boots 2, 4 and 7 are Kickstart
images, whose host path differs from R-PO's by more than layout. If boot 4
falls outside ±2 %, C4's rule-2 pair — **the decision** (`:76`) — cannot be
formed, and the spec does not say what then happens.
*Remedy: compare each boot against the boot-1 value **of its own
configuration** (R-PO boots against boot 1, Kickstart boots against boot 2),
or state explicitly what the sitting does if a Kickstart boot fails it.*

### 2.3 MINORS

- **m-a** — `:41-44` calls the C5 delta "about 7 KiB of real, reachable,
  non-strippable code **and data**". Measured: 6,640 B is the embedded 68k
  guest image in `.rodata` (`guest_image_valkyries.h:15`), leaving well
  under 1 KiB of `.text` (the `main.c` block and `guest_play_music`). The
  `.text` share is the order the sitting already measured as neutral. The
  experiment is still the right one — it is the literal reverse of a
  measured event — but state the split, so nobody reads C5 as a 7 KiB text
  perturbation.
- **m-b** — `:43` says the delta is removed "from the R-PO image". C5 now
  has two images (boots 5 and 7).
- **m-c** — `:36-39`'s *"The event that actually cost 6 %"* is **true and
  uncited**. The evidence is `research/Target_Speed_Variance/plan.md`'s
  2026-09-11 table: `kernel8-r0454a2-ks` 3.40× → `kernel8-r0459-ks` 3.21×,
  same configuration, R0459's delta the only change. Cite it — the ADR's own
  6.16 % figure is a *different* comparison (R-PO against Kickstart) and a
  reader will conflate them.
- **m-d** — m-A applied in the spec only; ADR `:107-109` still says "0.55 s
  apart, a 2.4× margin". Two artifacts, two margins.
- **m-e** — m-F applied in the ADR only; the release document's §28.3
  section (`:9-19`) still rests on the two old bullets.
- **m-f** — `research_gate0.md:3` is still headed "**Revision 2**" though it
  now carries two further rounds of edits (N-2 at `:180-184`, N-16 at `:94`,
  and `45205753`'s corpus correction and B-6).
- **m-g** — `verify_quotes.sh:45` checks `toolchain_alignment_defaults.txt`
  for the bare string `"16"`. Match the whole option line instead.
- **m-h** — `a72_trm_r0p3_pmceid.txt` carries the register-summary *row* for
  `PMCEID0_EL0`, not §11.4.2's statement that bit *n* corresponds to event
  *n* — which is what B-0 (`research_gate0.md:277-282`) and N-2's corrected
  bit list actually rest on. One more cut.
- **m-i** — ADR D4's rule summary (`:195-198`) omits RTF-3's busy+output,
  which spec rule 6 now carries (N-18), and D4's validity bullet omits the
  ±2 % cross-image clause (N-10). Align the summary with the normative spec.
- **m-j** — `specs/image_layout_policy.md:18-29` says C1/C3 are "recorded in
  ADR-0057's **alternatives**"; they are recorded in D3 (`:145-154`). Fix the
  pointer or move the record.

---

## 3. Facts, figures and citations verified (new or changed)

**Verified correct.**

- `verify_quotes.sh`: 42 checks, `ALL QUOTATIONS PRESENT`, exit 0 — with the
  one false PASS of C-2 and the weak check of m-g.
- **The toolchain output**: re-ran the query; the committed file reproduces
  byte for byte, version banner included. S3 is genuinely primary and
  genuinely reproducible.
- **The event counters' 32-bit width**: carried,
  `…pmu_register_widths.txt:10`, with the six `PMEVCNTRn_EL0` rows. The one
  that matters.
- **MDCR_EL2.HPMN**: carried verbatim, `…mdcr_el2_hpmn.txt:5-7`; the
  quotation at `research_gate0.md:93` matches word for word.
- **PMCEID0**: `0x7FFF0F3F` = bits 0–5, 8–11, 16–30; events
  `0x01,0x03,0x08,0x10,0x12,0x14` = bits 1, 3, 8, 16, 18, 20; all set.
- **The worst-case poll margin**: 11.913/19 = 0.62700 s;
  2³²/(2.16 × 1.5 GHz) = 1.3256 s → **2.11×**; at 3 issue/cycle → 0.954 s →
  **1.52×**. As stated. 11.913 s is genuinely the slowest image *in the
  matrix* (C2), and the "double wrap" framing is the correct safety
  condition (a second wrap in one interval needs T > W; T/W = 0.47).
- **1 %'s basis**: 6.087 % margin; a sixth is 1.01 %; against 0.587 %
  (±0.02× at 3.41×) and 0.293 % (one print step). Honest, and revision 2's
  wrong claim is annotated rather than quietly replaced.
- **±2 %** = 4 × the ±0.5 % within-image tolerance. **3 %** = 300 × 0.01 %.
- **The GCC transcription's provenance**:
  `gcc_optimize_options_quotations.txt:3-11` states plainly that it is a
  *transcription* of the online manual, that no GCC manual is installed, and
  that S4 is weighted secondary behind S3. That is the honest form. Two
  notes, neither a finding: the URL is the **14.2.0** manual against a
  **15.2.1** toolchain (consistent with the S4 corpus row at
  `research_gate0.md:78`, and S3 carries what is in force), and because the
  file is a transcription its two verifier checks are necessarily
  self-referential — declared, so acceptable.
- **Manifest §4.3.1's host group**: quoted verbatim, including the
  2026-08-25 provenance and the "reliability is evaluated" clause.
- **The prior art's `LC` comment** (`src/hal/rpi4/am_pmu_rpi4.c:10-12`): the
  spec's compressed quotation is faithful.
- **ADR-0056 A3.5**: the quotation in `R0460_Image_Layout_Policy.md:22-24` is
  verbatim (`docs/adr/0056-*.md:1950-1951`), and A3.5's own *"Both images
  carry R0459's music stage, which lies outside the Kickstart-only block"*
  (`:1955-1956`) independently confirms C5's premise and boot 7's
  feasibility.
- **The live register**: rows 280, 307 and 368 all agree with the artifacts;
  368 is current through revision 3.

**Not verified / uncited**: C-2 (PMOVSCLR), C-5 (the three cost ranges),
C-6 (Table 11-24's tail), C-7 (the counter-width inference), m-c (the R0459
6 %), m-h (PMCEID0's bit↔event mapping).

---

## 4. Internal consistency after the edits

Walked every branch of §4's rule against the new candidate set (C0, C2, C4,
C5) and the new boot 7:

- **Rule 1** — C4 (boot 3) against C0 (boot 1), both R-PO. Sound; the "boot
  1's image" phrasing is correct here because it names C0's own reading.
- **Rule 2** — C4: boots 3 vs 4. C0: boots 1 vs 2, which *is* the 6.16 %
  gap, so the control is rejected; `:209-214` keeps the paragraph explaining
  that this is intended and that rule 5 is the fallback. Coherent.
- **Rule 3** — C5 against C4 in both configurations (5 vs 3, 7 vs 4) plus the
  build-time assertion. Boot 7's reassignment genuinely strengthens this; it
  is the best structural change in revision 3.
- **Rule 4** — survivors, fastest in R-PO. **Broken by C-1**: the survivor set
  as written may contain C5.
- **Rule 5** — C0 declared. Reachable and correct.
- **Rule 6** — capacity ≥ 115 and busy+output ≥ 1.15×, read on boots 1, 3, 5.
  Whichever of C0 or C4 becomes the policy, its R-PO boot carries both
  numbers (`main.c:1557,1560`). Sound. (Boot 5's copy is C-11.)

Contradictions found, all listed above: C-1 (rule vs table vs ADR), C-3 (two
stale matrix statements), C-4 (the anchor), C-7/C-8 (the LC passage against
its own citation and against the latch rule), C-9 (revision number), m-b,
m-d, m-e, m-j. Nothing contradicts the live register or ADR-0056 A3.5.

**§7.3, spot-checked where revision 3 moved.** *Historical Fidelity* better
served: RTF-3 is inside the rule, and the premise that the images differ
only in layout is under test (N-10). *Architectural Correctness* unchanged
and sound — the instrument stays in the HAL, the two §6.3 items are named
and escalated, and the third (the permanent `[PMU]` print) is classified as
a Platform Output convention, which is what Francesco's standing rule
requires. *Reproducibility* better served everywhere except C-2, C-6 and
C-10. No boundary assessment from attempt 2 changes; no new boundary is
touched.

**Does this go backward?** No. Not to Gate 0 — C-2 and C-6 are cut-and-check
work on a document in hand, and C-7 is a restatement, not a new question.
Not to scope. Back to Gate 1 for editing, exactly as attempt 2 concluded.

---

## 5. Gate 2 verdict — a recommendation for Francesco

**PASS WITH CONDITIONS.** The twelve conditions, in the order I would
discharge them:

1. **C-1** — strike C5 from rule 2's selectable set. One line; third
   appearance of this defect, and it sits in the sentence that chooses the
   project's layout policy.
2. **C-3, C-4** — propagate boot 7's reassignment (`:111-112`, `:26`, `:149`).
   C-4 is the one that would damage the sitting itself.
3. **C-8, C-7** — the cycle total stated as the raw 64-bit read with the
   bit-31 count as a printed diagnostic, and the `LC` claim brought back
   inside its quotation. C-8 protects the reading; C-7 protects the record.
4. **C-2, C-6, m-h** — the citation work: re-cut PMOVSCLR's row, extend
   Table 11-24, cut PMCEID0's bit↔event statement, and make `check()`
   incapable of matching a comment line.
5. **C-9** — the revision number in the ratification question.
6. **C-10, C-11, C-12** — C5's build option named and scoped, boot 5's
   capacity reading dispositioned, the ±2 % clause made
   configuration-aware.
7. **C-5** — the cost ranges anchored or declared uncited.
8. The minors, of which **m-c** (cite the 6 % to `plan.md`'s 2026-09-11
   table) and **m-d** (the ADR still carries the best-case margin) are the
   two worth the ink.

**Is the amendment fit to go to Francesco?** **Not yet.** C-1, C-3, C-4 and
C-8 would change what happens on the board or what the board's numbers mean;
C-2, C-7 and C-9 would change what he is being asked to ratify and on what
evidence. All are edits. Once applied, a mechanical re-check is sufficient —
I see no reason for a fourth blind review.

**I cannot and do not pass this Gate.** Final approval of Gate 2 and
ratification of ADR-0057 rest with Francesco (Manifest, *Human and AI
Collaboration*; Roadmap §3). Three items remain his rather than the
author's, and revision 3 puts all three to him by name (ADR `:280-290`): the
`boot.S` bootstrap change (§6.3), C4's link-time contract (§16.3), and the
permanent `[PMU]` print as a Platform Output convention.

One call is his and not mine: **whether C-2 is a condition or a blocker.** I
graded it a condition — the mis-cut concerns a register width no decision
rests on, and the design-bearing width is carried and verified. A strict
reading of his ADR-0047 ruling, applied to a verifier that now reports PASS
on its own comment, would grade it blocking. I record the choice rather than
making it silently.
