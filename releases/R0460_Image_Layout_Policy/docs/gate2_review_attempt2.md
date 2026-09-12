# R0460 / ADR-0057 revision 2 — Gate 2 Architecture Review, attempt 2 (blind, independent)

**Model, as configured (§7.2; Gate Model Policy rule 14).** Opus 5, at this
subagent's frontmatter default (`.claude/agents/gate-architecture-review.md`,
`model: opus`). No milestone override applies: the Machine Timing
design-phase pin closed 2026-08-24 (`CLAUDE.md`), so this Gate runs on the
ordinary rule-13 escalation default. Settings actually read, not assumed:
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and no model pin; `~/.claude/settings.json` carries
`"model": "claude-fable-5-1[1m]"` for the *session* and no `effortLevel`
key and no `fallbackModel`. The subagent frontmatter takes precedence over
the session model, which is why this review is Opus. No fallback was
observed during this review. Effort: the maximum available to this
invocation.

**Basis.** The repository at `main` `3e243abd`, read blind: ADR-0057
revision 2, the release document, `docs/research_gate0.md` revision 2,
`specs/pmu_instrument.md`, `specs/image_layout_policy.md`, `docs/sources/`
(all seven excerpts, the README and `verify_quotes.sh`), `docs/evidence/`
(the script, its output, the three `nm` dumps and `SHA256SUMS.txt`),
`docs/gate2_review_attempt1.md`, `research/Target_Speed_Variance/`
(plan, reading, the seven captures), `research/RealTime_Fidelity_Recovery/attribution.md`,
`src/hal/rpi4/` (`am_pmu_rpi4.c/.h`, `boot.S`, `guest.c`, `main.c`,
`link.ld`, `CMakeLists.txt`), commit `77acada7` and its parent,
`tests/execution/rulez.c`, `tools/`, ADR-0008, ADR-0056 A3.5,
`HISTORICAL_BOOT_MILESTONE_STATE.md`, the Manifest and Roadmap v1.4.

Everything numeric below was re-derived or re-run here. In particular I ran
`verify_quotes.sh`, re-ran `nm` against the three analysed ELFs and
diffed the result against the committed dumps, re-implemented and re-ran the
set-occupancy analysis independently, re-computed the sha256 of the three
ELFs *and* of the four `kernel8.img` files the sitting measured, and re-ran
`aarch64-none-elf-gcc 15.2.1 -Q --help=optimizers -O3 -mcpu=cortex-a72`.
Nothing was run on hardware. No ROM was read.

---

## 0. Verdict

**PASS WITH CONDITIONS.**

Revision 2 disposes of all six of attempt 1's blocking findings, and of
eleven of the thirteen conditions and six of the seven minors, in
substance rather than in form. I checked each one against the artifact
rather than against the changelog, and I re-derived the evidence rather
than accepting it: the excerpts now carry their quotations, the static
analysis is reproducible from the repository to the byte, the instrument
is built on the project's own repaired prior art, the `boot.S` amendment
and the link-time contract are named to Francesco under §6.3, and the
matrix and the rule now say which candidates the rule may choose.

What remains is a set of nineteen conditions and ten minors, none of which
requires new research and all of which are discharged by editing the two
specifications and the ADR before ratification. Three of them protect the
sitting itself and should be treated as the operative ones:

- **N-3**, the probe's expected-advance set is not named — an implementer
  who reads "every enabled counter that is expected to advance" as "all
  six" voids every boot on a healthy board;
- **N-5**, C5 is labelled *selectable* while rule 2 cannot be evaluated for
  it, which is attempt 1's B-5 in a new place and which, on one reading of
  the rule as written, can elect "C4 plus a kilobyte of junk" as the
  project's declared layout policy;
- **N-10/N-11**, the sitting does not pre-declare the one-tree base commit,
  the per-image sha256, or the cross-image `INST_RETIRED` comparison that
  tests the release's own premise that the images differ only in layout.

**No new blocking finding.** The one place where I considered a blocking
grade — the residual citation gap, N-1 — is argued explicitly in §3.1,
including the reading under which Francesco could grade it blocking
himself.

---

## 1. What is genuinely new, restated for revision 2

Unchanged from attempt 1 in substance, and I re-confirm it:

- **A declared build-layout policy.** The relative placement of compiled
  code becomes a project decision for the first time. Today it is the
  AArch64 backend's default — I re-ran the toolchain and got exactly
  `-falign-functions=16`, `-falign-loops=8`, `-falign-jumps=4`,
  `-falign-labels` unset, on `aarch64-none-elf-gcc 15.2.1 (Arm GNU
  Toolchain 15.2.Rel1, Build arm-15.86)` — and it is worth up to 7 % of the
  machine's speed, which Francesco ruled is Historical Fidelity.
- **A PMU event-counter instrument that ships in every image**, permanently
  and unconditionally, including the Kickstart images. New as *shipped*;
  every prior PMU instrument was research-only and behind a build switch.
- **A link-time ordering contract between the platform build and the
  model's LTO-generated symbol names** (C4). Still the genuinely new
  coupling, and still the one thing here a future release can break
  silently.
- **New in revision 2, and it should be named as new:** the bootstrap now
  clears `MDCR_EL2.TPM`/`TPMCR` in *every* build, which makes an EL2
  configuration step part of the shipped machine rather than of a research
  image. That is an ADR-0008 amendment, and revision 2 names it as one.

**No new CPU state. Nothing in `src/machine`.** Confirmed again.

**Milestone scope.** The active milestone is Historical Boot
(`CLAUDE.md`; `HISTORICAL_BOOT_MILESTONE_STATE.md`). R0460 is labelled
"Milestone: Historical Boot" in the release document and "(Platform
Output)" in the ADR and both specs. That dual labelling is consistent with
the milestone's own precedent — R0454, R0456, R0458 and R0459 are all
Platform-Output-domain releases executed inside Historical Boot — and the
release is *required* by a Historical Boot item (ADR-0056 A3.5 blocks the
A3 Kickstart images on it). **In scope. No Roadmap issue.**

---

## 2. Disposition of attempt 1's findings

Every finding, with the line that disposes of it, and an explicit note
where the application is partial or different from what attempt 1 asked
for.

### 2.1 Blocking findings

| # | disposition | evidence |
|---|---|---|
| **B-1** — the committed excerpts do not carry the quoted passages | **DISPOSED, verified independently** | Seven excerpts re-cut anchored to the quotations, each with a header naming its section. `docs/sources/verify_quotes.sh:1-45` greps 33 load-bearing strings with `LC_ALL=C /bin/grep -a -q -F`; I ran it: **33 PASS, "ALL QUOTATIONS PRESENT", exit 0**. I then read all seven files in full and confirmed the passages are genuinely there and in their proper context — e.g. `a72_trm_r0p3_L1_memory_system.txt:12-30` carries the 48 KB/3-way, 64-byte, PIPT, LRU and 32 KB/2-way bullets that attempt 1 found absent, and `a72_trm_r0p3_pmcr_el0_accessibility.txt:6-11` carries the accessibility table that was missing entirely. **Partial in one respect: see N-1** — three claims and two S4 quotations still have no committed excerpt, and the script does not cover them. |
| **B-2** — 0x17 unsourced; no B-i cross-check for the event table | **DISPOSED** | `a72_trm_r0p3_pmu_events.txt` now carries Table 11-24 with 0x17 present (`verify_quotes.sh` checks it; the file's own header warns that the columns extract as separate runs). I reconstructed the column mapping by hand from the two runs and it is correct throughout: 0x01 L1I_CACHE_REFILL … 0x08 INST_RETIRED … 0x11 CPU_CYCLES, 0x12 BR_PRED, 0x14 L1I_CACHE, **0x17 L2D_CACHE_REFILL**, and it agrees with PMUv3's architectural numbering. The B-i cross-check is now `research_gate0.md:143-145` and B-0 at `:238-242`: the board's own `PMCEID0_EL0 = 0x7FFF0F3F` and `PMCR_EL0.N = 6`, which I verified verbatim at `attribution.md` §7.4. **Partial: N-2** — the bit list quoted alongside it is revision 1's event set, not revision 2's. |
| **B-3** — the instrument reproduces the project's own 32-bit wrap defect and forbids its committed repair | **DISPOSED, and well** | `specs/pmu_instrument.md:46` puts cycles on the 64-bit `PMCCNTR_EL0` (freeing a counter, exactly as attempt 1 asked); `:79-86` polls `PMOVSCLR_EL0` at the guest's twenty line boundaries with the margin derived; `:26` latches `counter + (wraps << 32)`; `:103-104` makes a counter printed without its wrap count unreadable; `:49,51` spend the freed counter on the two denominators `L1I_CACHE` and `BR_PRED`. ADR-0057 D2.2 (`:96-107`) states the whole thing and cites `attribution.md` §7.4 and commit `77acada7`, both of which I checked verbatim. The prohibition that made the repair impossible is gone and is replaced by "no poll inside the model's step loop", which the twenty line boundaries satisfy. |
| **B-4** — "no EL2 work" contradicts `boot.S`; the implied bootstrap change is unnamed | **DISPOSED** | ADR-0057 D2.5 (`:120-127`) names the change, calls it an ADR-0008 amendment and puts it to Francesco under §6.3; `specs/pmu_instrument.md:121-125` repeats it as spec content; the ADR header line 14 says "Amends ADR-0008 in one place"; "Decisions for Francesco" item 2 (`:255-259`) puts it to him by name. The advancing probe is a pre-declared void condition (`specs/pmu_instrument.md:20-22, 74-76`; `:136-137`). HPMN is swept at `research_gate0.md:61`. **Partial: m-H** — HPMN is swept but the free discharge is not stated, and **N-3** — the probe's expected-advance set is still undefined. |
| **B-5** — the rule cannot select three of five candidates; three boots buy nothing | **DISPOSED in shape, reintroduced in one place** | `specs/image_layout_policy.md:12-19` declares C1/C2/C3 non-selectable and adds C5; `:20-24` states the change and why. The freed boots buy C5, which is what attempt 1 recommended. **But: N-4** — C1 and C3 now get *no boot at all* while remaining in the candidate table as "attribution only", which they cannot provide, and release acceptance 2 says every candidate is read; and **N-5** — C5 is labelled selectable while rule 2 cannot be evaluated for it, which is B-5's own shape in a new place. |
| **B-6** — attribution with no magnitude test | **DISPOSED** | `specs/image_layout_policy.md:86-97`: a counter attributes only if its rate moves >10 % **and** Δevents × a stated cost ≥ half of Δcycles, with the costs pre-declared; `:99-105` the honest-failure branch anchored to the 3 % / 300× floor; ADR D4 (`:172-179`) states both. **Partial: N-7, N-8** — the cost constants are unanchored and the counter that would verify the "served by L2" assumption is the one dropped; the 10 % threshold is anchored to a spread the sitting itself measures, with no guard if the measured spread exceeds it. |

### 2.2 Conditions

| # | disposition | evidence |
|---|---|---|
| **C-1** — no Gate 1, State line stale | **DISPOSED** | Both specs exist; `R0460_Image_Layout_Policy.md:80-86` now reads "Gate 0 DONE (revision 2) … Gate 1 DONE … Gate 2: attempt 1 FAIL, attempt 2 pending". The specs carry §28.4's five elements (behaviour, constraints, interfaces, acceptance, validation) — I checked each. |
| **C-2** — chosen on the idle guest, binding items read on the busy one | **DISPOSED** | `specs/image_layout_policy.md:45-60`: boots 1, 3 and 5 continue to the R-PO capacity line, ~40 s each, no extra boot; rule 6 (`:122-123`) refuses a policy that reads capacity < 115; ADR D4 first bullet and D6.3. **Partial: N-18** — release acceptance 5 also names RTF-3's busy+output ≥ 1.15×, which the spec never mentions. |
| **C-3** — C4's link-time coupling to LTO symbol names | **DISPOSED** | ADR D3 (`:148-156`) declares the coupling, requires pattern matching and a Gate 3 build-time assertion, and names it the second §6.3 item; `specs/image_layout_policy.md:26-39` is the spec content. The LTO names quoted are real: I read them out of the committed dumps — `am_machine_step.constprop.0`, `handle_bne.lto_priv.0`, `am_memory_storage_read16.isra.0`, and `am_chipset_tick` is a local (`t`) symbol. **Partial: N-13** — the confinement check as written cannot be an image-level check under `-flto`. |
| **C-4** — the analysed hot set is not R0375's hot set | **DISPOSED, verified** | `docs/evidence/icache_sets.py:20-32` now uses `handle_subq_l_dn`/`handle_bne` and drops `handle_move_generic`, with the correction annotated in the script and at `research_gate0.md:194-197`. The derivation is cited to `rulez.c:63-64`, which I read: the inner loop is exactly `subq.l #1,%0 ; bne 1b`. |
| **C-5** — the static evidence is not reproducible | **DISPOSED, verified to the byte** | `docs/evidence/nm/SHA256SUMS.txt` and three `nm -S -t d` dumps. I recomputed all three ELF hashes: **identical**. I re-ran `nm -S -t d` and diffed against the committed dumps: **identical, all three**. I wrote my own set-occupancy script against the committed dumps and reproduced the published table exactly (207/154/3/2/0, 206/157/3/11/0, 204/173/2/0/0). I went further than the condition asked and verified the *identification*: `x-r0459-rpo`'s ELF is byte-identical to `lay-v0`'s, and its `kernel8.img` hashes to `1f1c231ba953a788`, 538,364 B — exactly what `plan.md` records for the image Francesco booted; likewise `lay-v3-align64` → `d3f81f0968cbfcae`, 567,372 B, and `x-r0459-ks` → `3598faa0e6fe1259`. **The static table is now anchored to the measured images, not merely to a build.** |
| **C-6** — the refutation is stated more broadly than the test supports | **DISPOSED** | `research_gate0.md:204-211` bounds it to "between these eight functions" and states what it does *not* refute; the register row at `HISTORICAL_BOOT_MILESTONE_STATE.md:368` now says "between the guest's own hot functions … bounded to that"; the ADR Context (`:57-60`) was already bounded. |
| **C-7** — "INST_RETIRED identical" is unachievable | **DISPOSED** | `specs/pmu_instrument.md:139-143` and `specs/image_layout_policy.md:73-74`: ±0.5 % between boots of one image, with the UART busy-wait reason stated; identity kept where it belongs, on step and CCK. **Partial: N-10** — the clause is vacuous for the five images that get one boot. |
| **C-8** — the counter programming is unspecified | **LARGELY DISPOSED** | `specs/pmu_instrument.md:61-88` gives the sequence: filter bits P=U=0 with the reason, `PMCCFILTR_EL0 = 0`, `PMOVSCLR_EL0 = 0xFFFFFFFF`, `PMCNTENSET_EL0 = 0x8000003F`, `PMCR_EL0 |= E|P|C|LC`, `isb`, the probe, then `PMCR_EL0.N`, `PMCEID0/1`, `MIDR_EL1`, `CNTFRQ_EL0`. I checked every value against the prior art in `77acada7` and they agree. **Partial: N-3** (probe set), **N-15** (bracket placement relative to R0375's `CNTPCT` pair, and no re-zero after the probe), **m-B** (`PMSELR` mixed with direct `PMEVTYPERn`), **m-C** (`LC` still unsourced). |
| **C-9** — the captures' provenance is in `data/README.md`, not in the ADR | **DISPOSED** | ADR Context `:33-36` carries the clause, including that the ratios are derived and that the images print two decimals. |
| **C-10** — §21.4 miscited | **DISPOSED** | `R0460_Image_Layout_Policy.md:16-19` annotates the correction in place and rests the criterion on the first bullet plus Francesco's ruling. I re-checked the Manifest: §21.4 is indeed *Audio Pipeline Architecture* (line 2328). **See m-F** — a better §28.3 criterion is available and unused. |
| **C-11** — the held build reserve, and the toolchain pin | **DISPOSED in the ADR, unfulfilled in the spec** | ADR D1 `:82-86` states the relationship to the reserve and pins the toolchain as §30.11 does for `-mcpu`; `specs/image_layout_policy.md:135-138` carries the toolchain version into acceptance. **N-17**: D1 promises "the release states whether each candidate sits inside that reserve or beside it" and the candidate table does not. |
| **C-12** — register hygiene | **PARTIALLY DISPOSED** | (b) is done: D5's row 1 (`:192-195`) carries owner *and* trigger. (a) is *promised*: D5 row 2 says R0460 "inherits that instrument and closes the row", but `HISTORICAL_BOOT_MILESTONE_STATE.md:307` still reads "the repaired images unrun" today. Acceptable as a release deliverable; noted so it is not lost at Gate 5. |
| **C-13** — the escalation finding is not recorded at Gate 0 | **DISPOSED** | `research_gate0.md:11-21`: the rule-13 escalation finding stated explicitly, and the Gate 0/1 Sonnet deviation recorded with its reason under rule 14. Exactly the right shape. |

### 2.3 Minors

| # | disposition |
|---|---|
| **m-1** — "up to 6.9 %" understates the widest pair | **DISPOSED**: ADR `:20-22` now says 7.7 %, names 11.058 s against 11.913 s as the widest pair, and distinguishes the widest *same-source* pair at 6.90 %. I re-derived both from `reading.md`. |
| **m-2** — cite ±0.02× to `plan.md` | **DISPOSED**: `specs/image_layout_policy.md:69-71`. |
| **m-3** — R0449 refuses the profile switch with Kickstart | **DISPOSED**: ADR D6.5 (`:216-218`). I verified the refusal at `src/hal/rpi4/CMakeLists.txt:153-157`. |
| **m-4** — `CNTFRQ_EL0` re-printed | **DISPOSED**: in the reading struct (`specs/pmu_instrument.md:32`) and in the print block (`:96`). |
| **m-5** — `throttled` must be printed on the Kickstart boots too | **DISPOSED in requirement**: `specs/image_layout_policy.md:76-78` says so explicitly and `:100` prints it. **See N-14**: it is absent from the reading struct and the mailbox query's ownership is unnamed. |
| **m-6** — settle `PMCR_EL0.LC` from the TRM | **NOT DISPOSED**: the spec still sets `LC` (`:73`) with no source, and PMCR_EL0's *bit table* was never excerpted — only its accessibility table. See m-C; the design does not depend on it, which is why this stays minor. |
| **m-7** — say that the shipped and measured images share a layout | **DISPOSED**: ADR D6.1 (`:200-205`), alternative (F) (`:234-236`) and `specs/pmu_instrument.md:113-117`. I verified the premise this claim rests on: **no `src/` or `include/` commit on `main` since `eb28cae8`**, the tree `lay-v0` was built from, so boot 1 against 3.410× really is a single-variable reading — provided the matrix declares it (N-11). |

**Summary: 6 of 6 blocking disposed; 11 of 13 conditions disposed and 2
partially (C-11, C-12); 6 of 7 minors disposed, m-6 not.** Nothing was
applied in a way that misrepresents what attempt 1 asked; the three
"different" applications (C1/C3 dropped rather than justified, C5 added as
a candidate rather than as evidence, the confinement check placed at image
level) are all improvements in intent that need one more editing pass.

---

## 3. New findings

### 3.1 Citation integrity, re-checked from scratch

I ran `verify_quotes.sh` (33 PASS, exit 0) and then did **not** stop there:
I read every excerpt, re-derived the Table 11-24 column mapping by hand,
and checked every figure the ADR, the Gate 0 record and both specs use
against its stated source. Results:

**Verified correct and carried by a committed excerpt:** the L1I 48 KB /
3-way / 64 B / PIPT / LRU bullets; the L1D 32 KB / 2-way bullets; the fetch
unit's "up to three instructions per cycle"; §6.5's five prediction
structures; "The processor PMU provides six counters"; PMCR_EL0's
accessibility header; MDCR_EL2.TPM's "This is the reset value"; and every
event number the release uses, 0x17 included.

**Verified correct against the project's own prior art, quotation by
quotation:** `attribution.md` §7.4's *"The six event counters are unusable:
they wrapped"* and the residues-modulo-2³² sentence; `PMCR_EL0.N = 6` and
`PMCEID0_EL0 = 7FFF0F3F`; §9.3's IPC 2.16, misprediction 0.83 %, L1I
refills 245, L1D 3,806, L2D 185; commit `77acada7`'s content (I read the
diff: `k_pmu_events[6]`, `PMCNTENSET_EL0 = 0x8000003F`, `PMCR_EL0` E|P|C|LC,
the `PMOVSCLR_EL0` poll, the software high word, the mailbox clock/throttle
queries); `boot.S:65-77`'s *"a fact to establish, not assume"* passage, word
for word; `am_pmu_rpi4.c:60-66`'s advancing probe; ADR-0056 A3.5's *"the
layout remedy is its own release, merged before the A3 images are built"*
and *"boot B read 122"*; the live register's instrument row at line 307 and
the layout row at line 280. **Every one of them carries the claim made of
it.**

**Verified numerically:** all seven wall clocks and ratios in `reading.md`;
6.90 %, 6.16 %, 7.73 % and the 0.004× displacement spread; 48 KB/3/64 = 256
sets and index bits [13:6]; 2³²/(2.16 × 1.5 GHz) = 1.33 s and 11 s / 1.33 s
≈ 8 wraps; 122 against 115 = a 6.1 % margin; the toolchain's 16/8/4.

**Two gaps remain, and one is a condition.**

**N-1 — CONDITION (the one that could be read as blocking).**
`research_gate0.md:61` makes three claims of S1 for which **no excerpt is
committed and which `verify_quotes.sh` therefore does not check**, contrary
to the script's own stated contract at its line 2 (*"every passage the Gate
0 record quotes must live in a committed excerpt that CONTAINS it"*):

- *"`PMOVSCLR_EL0` is listed as a **32-bit** register in the PMU register
  summary, and so are the event counters"* — this is the architectural fact
  D2.2's entire design exists to handle;
- `MDCR_EL2.HPMN` *"Defines the number of Performance Monitors counters
  that are accessible from Non-secure EL1"* — a verbatim quotation, in
  quotation marks, with no excerpt;
- `PMCEID0_EL0` is the implemented-event bitmap.

The same class applies to S4: `research_gate0.md:122-123` quotes the GCC
manual twice, verbatim (*"Align the start of functions to the next
power-of-two greater than or equal to n, skipping up to m-1 bytes"* and
`-freorder-functions` *"is implemented by using special subsections
`.text.hot` … and `.text.unlikely`"*), and no excerpt is committed. No GCC
manual is installed on this machine, so I could not verify them locally;
from my own knowledge they match GCC's text, which is not a substitute for
a committed excerpt.

*Why I grade this a condition and not a blocker, stated so Francesco can
overrule me.* Attempt 1's B-1 was blocking because committed excerpts
**contradicted** the record — a reader could check and would be misled.
Here the excerpts are simply absent, and the one claim that is
design-load-bearing (32-bit event counters) is independently established by
something stronger than the manual: the project's own measurement of these
counters wrapping on this board, quoted, committed and verified above. No
decision in the ADR rests on an uncorroborated missing citation. A reader
applying Francesco's ADR-0047 ruling at its strictest — *a citation to a
document that does not carry the claim is BLOCKING* — could reasonably say
that a citation to a document that is not committed at all is no better,
and grade it blocking. That call is his.

*Remedy (about ten minutes).* Cut three more excerpts — the PMU register
summary rows showing the widths, MDCR_EL2.HPMN's description, and
PMCEID0_EL0's description — plus one from the GCC 15.2 "Optimize Options"
page; add all five strings to `verify_quotes.sh`; and commit the raw output
of `aarch64-none-elf-gcc -Q --help=optimizers -O3 -mcpu=cortex-a72` as S3's
own excerpt (I reproduced it exactly, so it will verify).

**N-2 — CONDITION.** `research_gate0.md:145` states that
`PMCEID0_EL0 = 0x7FFF0F3F` *"covers every event R0460 uses (bits 1, 3, 8,
16, 17, 23)"*. **That is revision 1's event set**: bit 17 is 0x11
CPU_CYCLES (now on `PMCCNTR_EL0`, not an event counter) and bit 23 is 0x17
L2D_CACHE_REFILL (now dropped). Revision 2's set is 0x01, 0x03, 0x08, 0x10,
0x12, 0x14 → **bits 1, 3, 8, 16, 18, 20**. The conclusion survives — I
expanded 0x7FFF0F3F myself (bits 0–5, 8–11, 16–30) and both sets are
covered — but the check as written checks the wrong list, and this is the
one cross-check the record leans on hardest (B-0 says it *outranks* the
manual). *Remedy: correct the bit list to 1, 3, 8, 16, 18, 20.*

**N-16 — CONDITION (Family A completeness, A-i).** The committed Table
11-24 excerpt stops at `0x1B INST_SPEC`, but this board's own
`PMCEID0_EL0 = 0x7FFF0F3F` reports events implemented **through 0x1E**, so
the table demonstrably continues past the excerpt, and **`PMCEID1_EL0`
(events 0x20–0x3F) has never been read on this board** — the record cites
PMCEID0 only. This matters beyond hygiene: the mechanism Gate 0's own §2.5
warning says is most likely (a front-end fetch effect) is invisible to all
six chosen events, and if any event could see it, it would live in the rows
the record never enumerated. *Remedy: state where Table 11-24 ends and
dispose of the rows past 0x1B (A-i requires the whole node's disposition,
not only the rows used); and print `PMCEID1_EL0`, which the instrument
already reads (N-14), so that a future sitting knows what else this silicon
offers.*

### 3.2 The instrument — would it produce valid numbers on an 11-second run?

**Broadly, yes.** The sequence is correct for this core and this kernel,
and I checked it register by register against both the architecture and the
project's own working prior art in `77acada7`: `PMCCFILTR_EL0 = 0`;
`PMEVTYPERn_EL0` written with the event value alone, which zeroes P, U and
the NSK/NSU/NSH filters together (the spec's "P = U = 0" is right, and the
reason it gives — the reset value is not architecturally guaranteed — is
the correct reason); `PMCNTENSET_EL0 = 0x8000003F` = bit 31 plus counters
0–5; `PMCR_EL0` E|P|C, then `isb`; `PMOVSCLR_EL0 = 0xFFFFFFFF` to clear
stale flags; write-1-to-clear semantics on the poll; totals as
`counter + (wraps << 32)`. `PMCCNTR_EL0` is 64-bit in AArch64 and cannot
wrap over eleven seconds, and it does not consume an event counter. The
guest's line-boundary hook the poll attaches to genuinely exists
(`src/hal/rpi4/guest.c:170`). The `boot.S` clear is real and is the right
precondition. The IPC plausibility check (0.5–3.0 on a 3-issue core) is the
right catch for a lost wrap, and it is exactly the check the 2026-09-04
session lacked.

**Five things would improve it, and the first would void a sitting.**

**N-3 — CONDITION (protects the sitting).**
`specs/pmu_instrument.md:74-76`: *"Every enabled counter that is expected to
advance must have advanced."* **Which counters are expected to advance is
never said.** Over a short compiler-proof spin on a healthy board,
`L1I_CACHE_REFILL`, `BR_MIS_PRED` and `L1D_CACHE_REFILL` may all legitimately
read zero. An implementer who reads this as "all six" — the plain reading of
"every enabled counter" — produces `probe=fail` on every boot of a
perfectly good board, and §4's own rule then **voids the entire sitting**.
The existing prior art probes only `PMCCNTR_EL0`
(`src/hal/rpi4/am_pmu_rpi4.c:60-66`), which is the opposite failure: it
would pass even if no event counter were programmed. *Remedy: name the set.
`PMCCNTR_EL0`, `INST_RETIRED`, `L1I_CACHE` and `BR_PRED` must advance; a
zero on `L1I_CACHE_REFILL`, `BR_MIS_PRED` or `L1D_CACHE_REFILL` is a valid
reading and not a probe failure.*

**N-15 — CONDITION.** Two placement questions the spec leaves open. (a)
Where the PMU bracket sits relative to R0375's own `CNTPCT` bracket. §4 says
"before the timed run" and "after the run", which is nearly right, but the
rule's arithmetic divides Δcycles by nothing and compares it against Δevents
and against the wall clock; if the enable-to-stop interval includes a
variable amount of setup, the cycle count and the wall clock measure
different intervals. *Remedy: state that `am_pmu_rpi4_begin()` completes
immediately before R0375's `CNTPCT` start read and `am_pmu_rpi4_end()` runs
immediately after its stop read, so the two brackets coincide to within the
instrument's own cost.* (b) The counters are reset by `PMCR_EL0.P|C` at step
6 and the probe at step 7 then spins **inside the counted interval**, so the
probe's own counts are in the totals. The magnitude is negligible (~10⁴
iterations against 1.7 × 10¹⁰ cycles) and identical across images, but it is
an unexplained inclusion under §7.2. *Remedy: re-issue `PMCR_EL0.P|C` after
a successful probe, and say so.*

**N-14 — CONDITION.** `specs/image_layout_policy.md:76-78` makes
`throttled` 0x0 a validity condition on **every** boot including the
Kickstart ones, and `:100` prints `throttled=` and `temp=`. But
`am_pmu_rpi4_reading_t` (`specs/pmu_instrument.md:30-32`) does not carry
them, and the throttle/temperature figures come from the **VideoCore
mailbox**, not from a PMU register — a different piece of hardware, with a
cache-maintenance protocol and a bounded-poll failure mode (`77acada7`), and
today its only implementation lives in the R-PO stage of `main.c:313-330`,
which three of the eight boots never reach. Under §15.6 the new state and
the new responsibility need an owner. *Remedy: add `throttled`, `temp` and
their "no reply" case to the reading; name where the mailbox query lives
(the prior art's `mbox_query` recovered into a HAL unit of its own is the
obvious answer) and state that a "no reply" is a validity failure, not a
blank. Also print `PMCEID1_EL0`, which is read (`:31`) and never printed
(`:96`).*

**N-12 — CONDITION.** The spec says the instrument is
`src/hal/rpi4/am_pmu_rpi4.c/.h` "extended (not duplicated)". That unit is
**entirely inside `#ifdef AM_ENGINE_PROFILE`** (`am_pmu_rpi4.c:20`, `#endif` at `:69`) and its header states in its own contract *"Compiled only
into the research build (-DAMINDS_ENGINE_PROFILE=ON), never the shipped
kernel"* (`am_pmu_rpi4.h:6-7`). Shipping it (D5) contradicts both, and §7's
"what changes outside this unit" does not list the unit's own guard or its
header contract. There is a second-order hazard: the same file defines
`am_engine_prof_now()`, the model's profile cycle source, which must **not**
ship with it. *Remedy: name the guard removal and the header-contract change
in §7; state explicitly that `am_engine_prof_now()` and the engine-profile
hooks remain behind `AM_ENGINE_PROFILE` while the measurement API ships;
and state that the wrap logic is recovered from `77acada7` — which is worth
saying because **that commit is not an ancestor of `main`** (I checked) and
its code is not in the working tree.*

**N-13 — CONDITION.** `specs/pmu_instrument.md:129-130` adds to
`tools/check_rpi4_boot_image.sh` "a clause that the `mrs`/`msr` of the PMU
appear only in `am_pmu_rpi4.c` and `boot.S`". That script works on the
linked ELF (`RPI4_NM`, `RPI4_OBJDUMP`), and under `-flto` an inlined
`am_pmu_rpi4_poll()` has no symbol to attribute its `mrs` to — the project
has met this exact problem before and recorded it (`src/hal/rpi4/CMakeLists.txt`
R0435 D3: LTO "makes three of check_rpi4_boot_image.sh's symbol checks
vacuous by inlining"). *Remedy: make the confinement check source-level, in
the style of `tests/check_bus_discipline.sh`'s per-translation-unit sweep,
and keep the image-level script for what it can actually see.*

**m-A — MINOR (the margin arithmetic).** The twenty line boundaries bound
**nineteen** intervals, so the spacing is 11.058/19 = **0.582 s**, not
11.058/20 = 0.553 s, and the worst case is the *slowest* image:
11.913/19 = **0.627 s**. Against `INST_RETIRED`'s 1.33 s wrap period at the
measured IPC that is a **2.1×** margin, not 2.4×; at the A72's 3-issue
ceiling it is ~1.5×. The design is still safe — comfortably — but the spec
should state the worst case rather than the best, since the margin is the
whole argument. (The prints are evenly spaced in modelled time: `rulez.c`
prints then delays `DELAY_ITERATIONS` identically each iteration.)

**m-B — MINOR.** §4 step 2 writes `PMSELR_EL0 = n` *and* `PMEVTYPERn_EL0`.
`PMSELR_EL0` selects for `PMXEVTYPER_EL0`; writing `PMEVTYPERn_EL0` directly
does not need it. Harmless, but it is an unexplained register write (§7.2),
and the prior art (`77acada7^`, `pmu_set_type`) uses a switch on
`PMEVTYPERn_EL0` with no `PMSELR`. Pick one.

**m-C — MINOR (attempt 1's m-6, still open).** §4 step 6 sets `PMCR_EL0.LC`
with no source, and PMCR_EL0's **bit table** is still not excerpted — only
its accessibility table is. Nothing depends on it here (cycles are read as a
64-bit `PMCCNTR_EL0` and its overflow flag is never used), which is why it
stays minor; but the honest one-line fix is to say exactly that, rather than
inherit `am_pmu_rpi4.c:11-12`'s comment.

**m-H — MINOR, and a free strengthening.** `MDCR_EL2.HPMN` is swept at Gate
0 and then never mentioned again. It does not need to be: at Non-secure EL1
with EL2 implemented, `PMCR_EL0.N` reads back **HPMN**, so
`specs/pmu_instrument.md:136`'s acceptance `n=6` *is* the HPMN check,
performed on the board and printed. Say so — it converts an unstated
assumption into a discharged one at zero cost, which is exactly what B-4
asked for.

### 3.3 The matrix and the rule

**Internally consistent?** Much more so than revision 1, and the two
structural defects that remain are the same defect wearing new clothes.

**N-4 — CONDITION.** `specs/image_layout_policy.md:14,16` list **C1
(`-falign-functions=32`)** and **C3 (`-falign-loops=32`)** as candidates,
"attribution only". The matrix at §2 boots C0 four times (1, 2, 7, 8), C4
twice (3, 4), C5 once (5) and C2 once (6). **C1 and C3 are never built and
never booted**, so they cannot provide attribution or anything else, and
the release document's own acceptance clause 2 — *"The sitting reads, for
each candidate, R0375's wall clock and the PMU counters"* — cannot be
satisfied as written. *Remedy: either drop C1/C3 from the candidate table
and record them in the ADR's alternatives as considered-and-not-measured
(with the reason: Gate 0's static test found no support for an alignment
mechanism), or amend acceptance 2 to "each candidate in the matrix". The
first is the honest one.*

**N-5 — CONDITION (attempt 1's B-5, reappearing).** C5 is marked
**selectable: yes** (`:18`; ADR D3 `:140`) and is in the survivor set of
rule 4 (`:107-118`). But C5 has **one** image (boot 5), so rule 2 — reject a
candidate whose two same-source images differ by more than 1 % — is
**unevaluable** for it, exactly as it was for C1/C2/C3 in revision 1. Two
readings follow, and the spec does not say which: either C5 is rejected for
unmeasurability, or the clause is vacuous and C5 survives — in which case
rule 4 ("among the survivors, the fastest wins") can elect **"C4 plus a
kilobyte of unrelated code"** as the project's declared layout policy, which
nobody intends to ship. A pre-declared rule that is meant to be applied
mechanically after a one-shot sitting cannot carry that ambiguity. *Remedy:
mark C5 **not selectable — C4's stability evidence**, remove it from rule
4's survivor set, and keep it exactly where it belongs, in rule 3 as the
gate on C4.*

**N-6 — CONDITION (C5 is not defined well enough to build reproducibly, and
as described it may test the wrong thing).** `:18` defines C5 as *"C4's
build with a kilobyte of unrelated code added, the literal event that cost
6 % when R0459's music stage landed"*. Nothing says **what** code, **where**
it lands in the link order, how it is kept from being dead-stripped, or
whether it executes. Two consequences:

1. **Reproducibility (§7.3 #4).** Two people would build two different C5s.
2. **It probably is not the disease.** The sitting already measured a
   uniform 1 KiB displacement — `lay-v1-shift1k`, a pad after `.text.boot` —
   and it cost **nothing** (3.410× → 3.406×). If C5 is built the same way it
   replicates a known-neutral experiment. R0459's music stage was not a
   uniform displacement: it was real code that **re-arranged** the
   non-pinned text and could change LTO suffixes. Under C4 the pinned
   functions are pinned *by construction*, so a pad placed after them cannot
   move them relative to each other and C5 passes tautologically.

*Remedy: define C5 concretely — the most faithful version is C4 rebuilt with
the R0459 music-stage delta (or an equivalent kilobyte of real,
non-strippable, non-executed functions) placed among the **non-pinned**
code, so that the LTO backend re-partitions and the suffixes can move —
and pre-declare what result would falsify C4 (not merely a wall-clock
delta, but a build-time assertion failure, which is the failure C4's
contract actually fears).*

**N-7 — CONDITION (the pay-the-bill constants, and the counter that was
dropped).** `:91-93` names 15 cycles for an L1I/L1D refill "served by L2"
and 10 cycles for a mispredict, "order-of-magnitude figures". Two problems.
(a) They are unanchored (§7.2) and both look low for this core — an A72
mispredict penalty is usually quoted around 15 cycles, and an L2-served
refill costs more than 15 — and **understating them biases the rule towards
"cannot pay the bill", i.e. towards attribution failure**, which is the
branch the ADR already thinks is likely. (b) The clause says "served by L2",
and `L2D_CACHE_REFILL` — the only counter that could confirm the refills
were served by L2 rather than by DRAM, at 4–8× the cost — is precisely the
one dropped. *Remedy: anchor the two constants to a citable source (the
Cortex-A72 Software Optimization Guide is the natural one, and it would need
its own excerpt under N-1's discipline) or to the project's own measurement;
state them as a **range** and require the record to show the arithmetic at
both ends; and pre-declare that if L1I or L1D refills are the mover, a
follow-up boot substituting `L2D_CACHE_REFILL` is required before the cost
is fixed.*

I also note, as analysis rather than a finding, that **the 10 % rate clause
is subsumed by the bill clause** at every plausible magnitude. Working the
arithmetic: Δcycles for a 6.9 % loss is ≈1.1 × 10⁹; paying half of it with
mispredicts at 10 cycles needs ≈5.7 × 10⁷ extra mispredicts, which against a
0.83 % baseline is roughly a **doubling** of the misprediction rate — a
+100 % move, ten times the 10 % gate. For L1I refills at a 245/run baseline
the required move is five orders of magnitude. The rule is therefore
conservative and correct, and the honest-failure branch is the likely
outcome; the ADR says so, which is to its credit.

**N-8 — CONDITION.** `:88-89` anchors the 10 % threshold to "the counters'
own boot-to-boot spread, **which boots 1, 7 and 8 measure**" — a quantity
the sitting itself produces. A pre-declared threshold anchored to a
post-declaration measurement is not anchored (§7.2), and Francesco's
condition-trigger discipline requires a written condition to be able to fire
honestly. *Remedy: pre-declare the guard — if the measured control spread of
any counter's rate exceeds, say, a third of 10 %, that counter's attribution
is void for this sitting and is reported as such, rather than the threshold
being reinterpreted afterwards.*

**N-9 — CONDITION (which number the rule reads, and where 1 % comes from).**
Three quantities are in play and the spec mixes them: the wall clock in
milliseconds (repeatability 0.01 %, the strongest datum the project has),
the printed ratio at **two decimals** (quantisation 0.01× ≈ **0.29 %** at
3.4×), and the ±0.02× validity tolerance (≈ **0.59 %**). The decision
threshold is **1 %** — under twice the accepted validity tolerance and only
3.4 quantisation steps. *Remedy (two lines): state that every comparison in
§4 is computed from the wall clock in milliseconds, with the ratio derived
for reporting only.* And restate 1 %'s basis honestly: `:113-114` says it is
*"the largest spread that leaves ADR-0056 D8.6's 6 % margin intact"*, which
is not what the arithmetic says — 122 against 115 is a 6.1 % margin, so the
largest spread that leaves it intact is ~6 %, not 1 %. The defensible
statement is "one sixth of the binding margin, chosen so the residual image
spread cannot plausibly consume it", which is a choice and should read as
one.

**N-10 — CONDITION, and the most valuable single addition available.** The
release's premise is that the images differ **only** in layout. Step and CCK
identity proves the *guest's* work is identical; it says nothing about the
*host's*. `INST_RETIRED` is counted on every boot and would settle it — yet
the rule uses it only as a denominator and the validity clause compares it
only "within the same image's other boots" (`:73-74`), which is **vacuous
for boots 3, 4, 5 and 6**, the four images that get one boot each. If
`-ffunction-sections` (C4) or `-falign-functions=64` (C2) changed the retired
instruction count materially, a candidate could win or lose for a reason
that is not layout at all, and the pre-declared rule would not notice.
*Remedy: pre-declare a cross-image `INST_RETIRED` comparison against boot 1,
with a stated tolerance and a stated consequence — outside it, the candidate
is not a layout variant and the rule does not apply to it. Also state what
carries validity for the four single-boot images (IPC plausibility, wrap
counts present, `probe=ok`, step/CCK identity), since the ±0.5 % clause
cannot.*

**N-11 — CONDITION (§30.11, reproducibility).** The matrix does not
pre-declare that all eight images are built **from one tree at a named
commit**, and it records **no sha256 per image** — both of which the
research sitting it descends from did (`plan.md`'s image table, with size
and hash, is why I was able to verify the static analysis against the
measured images at all). This is also the precondition of D6.1's claim that
boot 1 against 3.410× measures the instrument's own displacement: that claim
is currently clean — I verified there has been **no `src/` or `include/`
commit on `main` since `eb28cae8`**, the tree `lay-v0` was built from — but
nothing in the spec keeps it clean. *Remedy: name the base commit, require
one tree for all eight images, and record each image's size and sha256 in
the sitting record.*

**Is eight boots the right use of the scarcest resource?** Mostly yes, and
the three capacity readings are the right answer to C-2. Two observations,
offered as analysis:

- The matrix spends **four of eight boots on the control** (1, 2, 7, 8)
  while the decision-critical comparison — C4's pair, boots 3 and 4 — rests
  on one boot each. That is defensible *because* the board's repeatability
  is a board property measured at 0.01 %, but the spec relies on that
  transfer without stating it. **Say it**: boot-to-boot repeatability is
  measured on C0 in both configurations and assumed to transfer to
  C4/C5/C2. Otherwise the 1 % rule is applied to C4 on an unstated premise.
- Given that transfer, **boot 7 is the weakest slot in the matrix** — a
  second C0 Kickstart boot, measuring a repeatability boots 1 and 8 already
  measure. A C5 Kickstart image (giving C5 the pair that N-5 says it lacks)
  or C1 (currently a candidate with no measurement at all, N-4) would buy
  more. This is Francesco's trade to make, not mine; I record it because
  the sitting is one-shot.

**Does the rule reach a defensible decision in every branch?** Yes — I
walked every branch, including the one that is easy to miss: C0's own pair
(boots 1 and 2) is an R-PO image against a Kickstart image of the same
source, i.e. **the 6.16 % gap the release exists to explain**, so rule 2
*rejects the control*, and rule 5 then makes C0 the policy anyway, "declared
rather than inherited". That is coherent and even elegant, but it reads as a
contradiction on first pass and should be stated in one sentence so nobody
applying the rule after the sitting thinks it has broken. The honest-failure
branch (attribution failed, policy on the wall clock, mechanism to a
residual with an owner) is present, is genuinely reachable, and is the right
design.

### 3.4 Boundaries and authority

**The two §6.3 items are correctly identified and correctly treated.** The
unconditional `boot.S` `MDCR_EL2.TPM`/`TPMCR` clear is a change to the
bare-metal bootstrap, which is ADR-0008's boundary and §6.3's "never
modified unilaterally" list; naming it in D2.5, annotating ADR-0008, and
putting it to Francesco by name in "Decisions for Francesco" is exactly the
right treatment — it is the difference between an architectural amendment
and a line that arrives inside a Gate 3 diff. Likewise C4's link-time
contract under §16.3. I checked the mechanics and found no hazard the ADR
missed: `link.ld:40-41` places `.text.boot` in its **own output section
before** `.text`, so "an explicit order at the head of `.text`" cannot
displace the entry point at 0x80000.

**Two more items I would name to him, and one I would not.**

**N-19 — CONDITION.** Francesco's standing rule is that Platform Output /
HAL presentation choices are **classified and recorded as Platform Output
conventions, explicitly**. D6 is headed "Conventions and disclosed limits"
and never uses the term. More concretely: D5 makes **every image the project
ships from now on, Kickstart included, print a `[PMU]` block on its console**
— a permanent, user-visible change to what the reconstructed machine emits,
decided here for measurement reasons. That is a Platform Output convention
in his sense and belongs in the list he ratifies, alongside the two §6.3
items. *Remedy: classify D6.1–D6.5 as Platform Output conventions in terms,
and add the permanent print to "Decisions for Francesco" — even if the
answer is an easy yes.*

**N-17 — CONDITION.** D1 promises that "the release states whether each
candidate sits inside that reserve or beside it" (the held build reserve,
`-O3 -mcpu=cortex-a72 -flto`, Francesco's one-shot decision, spent at R0435).
`specs/image_layout_policy.md`'s candidate table has a "build" column and no
such statement. Whether a layout flag is a *second* build-level lever or an
adjustment inside the one already spent is a Roadmap-level question that is
his. *Remedy: one column, or one sentence per candidate.*

**Not to him:** the instrument itself. It is a HAL responsibility under
§14.4 (hardware measurement apparatus), it is confined to `src/hal/rpi4/`,
it touches no model state, and D5's decision to ship it rather than hide it
behind a switch is well argued in D6.1 and alternative (F) and is the right
call on §7.3 grounds. Ratifying the ADR ratifies it; it does not need its
own §6.3 question.

**Boundaries touched, and how:**

| boundary | touched? | assessment |
|---|---|---|
| **§14.2 Layer Responsibility** | yes | The instrument is HAL work and stays there. The strain is C4's link script acquiring knowledge of model symbol names — a build artifact reaching into the model's internals. Legitimate **because** declared and asserted (D3), which is the distinction §16.3 draws. |
| **§14.3 No Leakage** | yes, and clean | Every `mrs`/`msr` in `am_pmu_rpi4.c` (`specs/pmu_instrument.md:39-40`); nothing added to `src/machine`; the wrap poll sits at the guest harness's line boundary, not in the step loop. The one weakness is the *enforcement* mechanism, not the rule — N-13. |
| **§14.4 HAL boundaries** | yes | A new permanent HAL surface **and** an amendment to the bootstrap. Both named, both put to Francesco. Correct. |
| **§15.6 State Ownership** | yes, improved | The wrap high words and the snapshot belong to one unit, explicitly refusing the prior art's split between `g_pmu_wraps` in `guest.c` and the reads in `am_pmu_rpi4.c` (`:34-37`). Exactly what attempt 1 asked. The gap is the mailbox throttle/temperature state, which has no named owner — N-14. |
| **§16.2 Component Isolation** | yes, enforced | Identical step and CCK counts in every image, as an acceptance clause in both the release document and the spec, not an assumption. |
| **§16.3 No Hidden Coupling** | yes — still the principal architectural finding | C4's coupling to LTO-generated names is now declared, pattern-matched and assertion-checked at build time. That converts a hidden coupling into a checked one, which is the whole of §16.3's demand. |

### 3.5 What revision 2 introduces that is new

**Dropping `L2D_CACHE_REFILL` for the two denominators — sound, with one
caveat.** The argument (`specs/pmu_instrument.md:54-59`) is right in its
main line: with six event counters and `PMCCNTR_EL0` free, the choice is
between a third-level miss counter that measured 185 events in an entire run
and two denominators that turn a front-end change into a *rate*. At 185
events even a DRAM-latency cost cannot pay any part of a 1.1 × 10⁹-cycle
bill, and rates are what the rule reads. The choice is recorded as
reversible, which is the right form. The caveat is N-7's: the pay-the-bill
constant says "served by L2", and the counter that would test that is the one
dropped — so if L1I or L1D refills do become the mover, the cost per event
becomes unknown at exactly the moment it matters. That is a condition on the
rule, not a reason to keep the counter.

**The C5 perturbation candidate — not yet well enough defined to build
reproducibly.** N-6.

**C4 changes two things at once — worth one line.** `-ffunction-sections` is
itself a substantial layout perturbation (it removes the
translation-unit grouping of `.text`) and is applied together with the
explicit order. If C4 wins, the record cannot say which half won. That does
not matter for choosing a *policy* — the policy is the pair — but the ADR
should say it, so that a future release does not cite C4's win as evidence
for pinning alone.

**m-D — MINOR.** ADR D2.5 says "ADR-0008 is annotated in place" in the
present tense; it is not (I checked: no R0460 or MDCR mention in
`docs/adr/0008-*.md`), and `specs/pmu_instrument.md:124-125` correctly defers
it to Gate 3. Align the tense.

**m-E — MINOR.** D2.3's "three pairs, not six singletons" describes two
pairs and two singletons.

**m-F — MINOR.** §28.3 offers a criterion the release document does not
use and that fits better than the fidelity gloss it now rests on: *"an
architectural decision modifies existing boundaries"* — which the ADR-0008
amendment and the link-time contract plainly do. Citing it would make the
§28.3 case unarguable.

**m-G — MINOR.** Rules 1 and 4 say "fastest on **boot 1's image**"; boot 1's
image is C0's specific R-PO image, so the phrase is meaningless for another
candidate. They mean the R-PO *configuration*. Rule 6's "boot 1's stage" is
the right word. Fix the three occurrences and acceptance 4.

**m-I — MINOR.** `specs/image_layout_policy.md` never states that the sitting
record itself is a Gate 4 deliverable under `docs/`, though ADR D5 does. One
cross-reference.

**m-J — MINOR.** Release acceptance 5 and spec §4 rule 6 should use the same
words for the same bar; today one says "RTF-3's operational criterion
(busy+output ≥ 1.15×) and D8.6's capacity ≥ 115" and the other says only
"capacity ≥ 115" (N-18).

---

## 4. §7.3, applied in order

1. **Historical Fidelity.** Correctly first, and revision 2 strengthens the
   case: a 7 % image-level variance is a fidelity defect because Francesco
   ruled that holding real Amiga speed is fidelity, and because two binding
   fidelity items are read on images whose layout varies by more than the
   margin one of them has (122 against 115). Attempt 1's mismatch — chosen on
   the idle guest, binding on the busy one — is answered by the three capacity
   boots. The residue is N-10: the release does not yet test its own premise
   that the images differ only in layout.
2. **Architectural Correctness.** Served. The instrument sits where ADR-0008
   says it must; the two boundary changes are named and escalated to
   Francesco rather than absorbed; state ownership is consolidated rather
   than split. Debts: N-12 (the unit's own guard and header contract),
   N-13 (an enforcement mechanism that LTO defeats), N-14 (the mailbox
   state's owner).
3. **Maintainability.** C4 remains the price of this release: a permanent,
   silent-rot-prone constraint on an LTO build. The price is worth paying —
   it is the only candidate that addresses the failure the register row
   actually recorded — and revision 2 pays it explicitly with the build-time
   assertion. The one place maintainability is under-served is C5's
   definition (N-6): an under-specified perturbation build is a maintenance
   liability the moment someone tries to reproduce it.
4. **Reproducibility.** Transformed, and this is revision 2's best work.
   Attempt 1 called it the weakest axis; it is now among the strongest. The
   excerpts verify mechanically, the static analysis reproduces from the
   repository to the byte, the analysed ELFs are provably the measured
   images, and the declared policy pins its toolchain. The remaining gaps
   are N-1 (five uncommitted quotations), N-11 (no base commit, no image
   hashes) and N-6.
5. **Performance.** The object of the release and correctly not its
   justification: the ADR reaches it through fidelity, and alternative (E)
   ("make the model faster instead") is refused on scope and on logic.
6. **Development Convenience.** Nothing is decided for it. The eight-boot
   matrix is respect for the scarcest resource, and after revision 2 seven of
   the eight boots earn their place (boot 7 is the marginal one).

---

## 5. Does this need a new ADR? (§7.5)

**Yes, and ADR-0057 remains the right instrument.** Unchanged from attempt
1, and re-checked: three of §28.3's criteria are met independently (new
technical specifications; a new permanent HAL surface; an architectural
decision that modifies existing boundaries — the bootstrap's EL2 handling
and the link-time contract). There is no prior ADR on build layout; I
checked all 58 files in `docs/adr/`. "No new ADR" is not available here.

§7.5's five required elements are all present in revision 2: the problem
(Context, with the measurement behind it), alternatives actually considered
(A–F, and (F) is new in revision 2 and is a real alternative honestly
disposed of), the chosen solution (D1–D5), technical consequences
(Consequences, including the `boot.S` line), and future implications (D6.3's
workload trigger and D5's two register rows with owners and triggers).

The ADR's *shape* — ratifying a **method** before the measurement, with the
policy landing by amendment afterwards — is the discipline ADR-0056 D8/A3.5
established and Francesco ratified, and it is used correctly here.

---

## 6. Should this go backward to Gate 0 or Gate 1?

- **Not back to Gate 0**, with one exception that is clerical rather than
  investigative: N-1's five excerpts and N-2's bit list are cut-and-verify
  work, and N-16's disposition of Table 11-24's remaining rows is a
  re-read of a document already in hand. No new research question is open.
- **Back to Gate 1 for editing, not for redesign.** Every remaining
  condition is discharged by editing `specs/pmu_instrument.md`,
  `specs/image_layout_policy.md` and ADR-0057. No condition requires target
  time, a new candidate, or a new mechanism.
- **Not back to scope.** The release's scope is right and its dependency
  chain is verified: ADR-0056 A3.5 requires exactly this release before
  R0454's A3 images; the register row it owns is correctly identified; the
  milestone is correct. Nothing here argues for folding R0460 into another
  release or for widening it.

---

## 7. What is right, recorded so it survives the next edit

- **The repairs are real, not cosmetic.** I checked each one against the
  artifact and re-derived the evidence independently. The excerpts carry
  their quotations; the static analysis reproduces byte-for-byte and is
  anchored to the exact images Francesco booted; the instrument is now the
  project's own repaired instrument rather than a fresh reinvention of a
  known-broken one.
- **The Gate 0 S7 sweep is the single best change.** Adding the project's
  own prior art as a primary corpus node — and saying plainly that its
  absence in attempt 1 was Family A's reading-selection failure at
  repository scale — is the kind of finding that prevents a class of future
  defects, not just this one.
- **The honest-failure branch, and the warning that precedes it.** Gate 0
  §2.5 tells Gate 1 that the sitting may well read "nothing moved", and the
  rule is built so that a null is a recorded outcome with an owner rather
  than a wasted session. That is the right way to spend a one-shot resource.
- **The calibration boot (C2)** remains the most valuable boot in the
  matrix: the only image whose answer is known in advance, and therefore
  the only check the instrument itself gets. It should survive any trimming.
- **`PMCCNTR_EL0` for cycles** is not just a fix — it frees a scarce counter
  and buys both denominators. Revision 2 spent that dividend well.
- **The `boot.S` amendment named to Francesco rather than shipped inside a
  diff** is precisely the §6.3 discipline this project exists to keep.

---

## 8. Gate 2 verdict — a recommendation for Francesco

**PASS WITH CONDITIONS.**

The conditions, in the order I would discharge them:

1. **N-3** — name the probe's expected-advance set. This one protects the
   sitting from being voided by its own validity clause.
2. **N-5, N-4** — C5 declared not selectable and removed from rule 4's
   survivor set; C1 and C3 either dropped from the candidate table or
   acceptance 2 amended to match.
3. **N-6** — C5 defined concretely enough to build twice and get the same
   image, and defined so that it perturbs the non-pinned text rather than
   replicating the already-measured neutral 1 KiB displacement.
4. **N-10, N-11** — the cross-image `INST_RETIRED` check, the one-tree base
   commit, and per-image sha256.
5. **N-1, N-2, N-16** — the five missing excerpts cut and added to
   `verify_quotes.sh`; the PMCEID0 bit list corrected to 1, 3, 8, 16, 18,
   20; Table 11-24's tail dispositioned and `PMCEID1_EL0` printed.
6. **N-7, N-8, N-9** — the cost constants anchored or stated as a range with
   the arithmetic shown at both ends; a guard if the measured control spread
   exceeds the 10 % gate; every comparison computed from the wall clock in
   milliseconds; 1 %'s basis restated honestly.
7. **N-12, N-13, N-14, N-15** — the unit's guard and header contract; a
   source-level confinement check; the mailbox state given an owner and put
   in the reading; the PMU bracket placed against R0375's `CNTPCT` bracket
   and the counters re-zeroed after the probe.
8. **N-17, N-18, N-19** — the per-candidate build-reserve statement; RTF-3's
   busy+output carried into the spec; the Platform Output conventions
   classified as such and the permanent `[PMU]` print named to Francesco.
9. The minors **m-A** to **m-J**, of which **m-A** (the poll interval is
   /19, not /20, and the worst case is the slowest image) and **m-H** (the
   `n=6` acceptance *is* the HPMN check — say so) are the two worth the ink.

**I cannot and do not pass this Gate.** Final approval of Gate 2, and
ratification of ADR-0057 in whatever revision follows, rest with Francesco
(Manifest, *Human and AI Collaboration*; Roadmap §3). Three items are his
rather than the author's, and revision 2 is right to put the first two to
him by name:

- **the bootstrap change** — `boot.S` clears `MDCR_EL2.TPM`/`TPMCR` in every
  build, an ADR-0008 amendment (§6.3);
- **the link-time contract** — C4 couples the platform's link script to the
  model's LTO-generated symbol names, checked by a build-time assertion
  (§16.3);
- **and one this review adds** — the permanent `[PMU]` print in every
  shipped image, Kickstart included, which is a Platform Output convention
  under his standing rule and should be ratified as one rather than arrive
  as a consequence of D5.

One further matter is his and not mine: **whether N-1 is a condition or a
blocker.** I graded it a condition, for the reasons argued in §3.1 — the
excerpts are absent rather than contradictory, and the one design-bearing
claim among them is independently established by the project's own measured
prior art. A strict reading of his ADR-0047 ruling would grade it blocking.
I record the choice rather than making it silently.
