# R0456 — Gate 2 Architecture Review, attempt 1 (blind): ADR-0052 Amendment A1

- **Model:** Opus 5 (`claude-opus-5`), running as the `gate-architecture-review`
  subagent (frontmatter `model: opus`).
  - **Effort:** neither settings file sets it. The repository's
    `.claude/settings.json` holds only a `permissions` block. The user-level
    `~/.claude/settings.json` has no `effortLevel` key; its `model` key pins
    the interactive session, not this subagent.
  - The Machine Timing design-phase override does not apply here: this is
    the Historical Boot milestone. No fallback was observed.
- **Date:** 2026-09-11.
- **Object:** `docs/adr/0052-real-time-governor.md`, from "## Amendment A1"
  (line 243) to the end, as committed at `80cabcb9`.
  - Main has since moved to `cac07a11`. `git diff 80cabcb9 HEAD` touches
    only R0454's folder, ADR-0056 and the state file. ADR-0052 is unchanged.
- **Posture:** read-only. No commits, no branch switch. This file is the only
  one written. Scratch work lived under the session scratchpad's `r0456_g2/`
  and was removed.
- **Authority:** this is a recommendation to Francesco. It passes nothing
  forward: Gate 2 approval and the amendment's ratification are his.

---

## VERDICT: **FAIL (bounded) — the mechanism is endorsed; the record and the pre-declared reading are not ready**

One finding is blocking, and its repairs touch the record only. There are
also seven conditions and thirteen minors. The engineering is right: cleaning
the drawn half to the PoC, then a DSB, then the mailbox flip, is correct and
sufficient on its side of the bus. Cleaning only the back half is sufficient,
by an invariant the code keeps. A cleared, cleaned double buffer at the start
of each stage does answer G4T-F2. Attempt 2 can be closure-scoped.

**Must change before attempt 2:**
- **B-1:** three citations that do not carry their claims.
- **C-1:** the clean is a new core interval that never feeds the audio FIFO.
  It fires the polled-delivery register row and ADR-0046 D5's standing
  rule, and the only cost evidence came from a stage with nothing drawn.
- **C-2:** the cost bar has three gaps:
  - D5's "same statement" equivalence no longer holds at a 1.29× baseline;
  - A1.3 and ADR-0056 read D5 differently;
  - the failure branch leaves R0456 and R0449 with no disposition.
- **C-3:** the reading's validity and images:
  - boot 2's image provenance is not pinned;
  - no workload-identity rule;
  - no image carries the Kickstart criterion;
  - the target sessions are not counted.
- **C-4:** A1 has no ground-truth line for its ARM/SoC facts. The
  dependency on the uncached alias is not registered.
- **C-5:** A1.2's "any later one" relies on each future stage remembering
  the call. Where the clear sits in each stage is not specified.
- **C-6:** the on-screen expectations per stage are not pre-declared
  (Francesco's freeze rule).
- **C-7:** the Amends list and the register rows are incomplete. Owners are
  missing.

---

## 1. What is genuinely new

Gate 0 recorded "no new architecture" (`research_gate0.md:3-5`). In
substance I agree: A1 adds no CPU state, no model state and no boundary. What
it does establish for the first time:

1. **Explicit cache maintenance in the continuous present path.** Before
   A1, `am_fb_rpi4_flush` ran once, after R0436's one-shot band draw
   (`main.c:916`).
   - With A1, the governor's per-field present runs a synchronous clean of
     one half: 17,841 `dc cvac`, not 17,836 (m-1).
   - This settles the continuous-display coherency choice deferred since
     R0436: a per-frame clean or a non-cacheable mapping (commit
     `3b7e5295`, `am_fb_rpi4.c:505-507`).
   - The clean's cost is now charged to the governor's own overhead.
2. **A defined initial state for both halves.** A new public entry,
   `am_fb_rpi4_clear`, fills both halves with XRGB word 0. It brings a new
   Platform Output convention, C-PC1: whatever is outside the model's
   output shows as black.

Neither is a new architectural surface. The vehicle is therefore an
amendment of the ratified present policy (ADR-0052 D2), not a new ADR (§7).

## 2. What I verified, and how

- **The object and the release artifacts, line by line.**
  - ADR-0052 A1.
  - The release document.
  - `research_gate0.md` (F-PC1…F-PC7).
  - The folder's READMEs.
  - The two commits `041d01cf` and `80cabcb9` (`git show --stat`).
- **Every cited passage, opened:**
  - commit `3b7e5295`'s diff and message, and the flush comment it
    added;
  - R0444's `specs/pacing_governor.md` §1.3 and §3, and
    `docs/gate5_reading.md:3-5`;
  - R0436's `tests/host/validation_report.md:85-99` (F-TGT2);
  - ADR-0044 in full, searched for "cache", "coheren", "flush",
    "clean" and "pacing release";
  - ADR-0046's R1 and its D5 annotation (the standing 144 µs rule,
    `0046:160-164`);
  - ADR-0048's Status and Ground-truth lines, and its alternatives (B) and
    (J);
  - ADR-0050's Status and D3;
  - ADR-0056 rev 2: Amends, reading item 6, item 8;
  - R0454's Gate 2 attempt 1, C-6 (the 64-word FIFO, ≈ 577 µs);
  - Manifest §6.4, §6.5, §7.2, §7.3, §14.2–14.4, §15.6, §16.2, §16.3,
    §21.3, §24.1–24.3 and §28.3–28.5, read in the file.
- **The code.**
  - `am_fb_rpi4.c/.h` in full: flush, flip, `mbox_call` and its two
    `mbox_buf_clean_invalidate` barriers, and init resetting `back_parity`.
  - `main.c` at `gov_prime` / `gov_present_and_track` / `gov_field_*`, and
    every stage from R0436 to R-PO +pacing.
  - `guest.c`: `guest_measure_busy`, `guest_measure_pacing`,
    `guest_play_scale`.
  - `mmu.c` in full.
  - `tools/check_rpi4_boot_image.sh`.
  - R0449's Kickstart stage and `ks_on_start` at `e263ef84`.
- **The diagnostics.**
  - `git show 7c1e25f4` (`research/r0456-diag-clean-ks`) and `b8738ce7`
    (`research/r0456-diag-clean-rpo`).
  - Their driver halves are identical: `git diff 7c1e25f4 b8738ce7` on
    `am_fb_rpi4.c/.h` is empty.
  - Their bases differ: `e263ef84` (R0449) and `6e9d8189` (main).
- **The target evidence.**
  - Raw UART captures 01, 02 and 03, read in full.
  - Capture 03 ends at the `[R0456-DIAG]` line (`03-…log:96`). It holds
    no Kickstart-stage line with the clean on.
  - The boot-3 photograph, inspected: no streak anywhere, and the hand,
    floppy and label match the host frame's shapes and colours.
  - The host frame, decoded with a dependency-free PNG reader. It is
    912 × 312 RGB. Columns 908–911 are exactly black on every sampled row
    (0, 1, 50, 150, 311), and column 907 is white.
- **The BCM2711 datasheet.**
  - The PDF's sha256 is `d6e16ea0…`, matching R0440's recorded hash.
    I extracted its text with R0454's stored extractor.
  - A flattened full-text sweep found 0 hits for "coheren", "snoop",
    "write-combin", "non-cacheable", "framebuffer" and "scan-out". "HVS"
    appears once, as an IRQ name.
  - §1.2.2 and §1.2.3 are read in C-4.
- **ARM architecture facts (DDI 0487).** DDI 0487 is Authorized Ground
  Truth (§4.3.1 as amended), but no copy exists in the repository or the
  scratchpad. I rely on the following from the Architecture Reference
  Manual, **as recalled, not re-opened in this review**:
  - DC CVAC cleans by VA to the Point of Coherency.
  - A DSB completes every earlier cache-maintenance instruction before any
    later instruction executes, the later Device store included.
  - Normal Non-cacheable is the AArch64 memory type that permits write
    gathering.
  - Changing a live block descriptor requires break-before-make and TLB
    maintenance.

  The project already relies on the first two facts, cited to DDI 0487 in
  ADR-0048's ground-truth line (`0048:62-83`). The last two are marked in
  the text where I use them.

## 3. The engineering, examined

### 3.1 Clean, then DSB, then the mailbox flip: correct, and sufficient on the ARM side

`am_fb_rpi4_flush` (`am_fb_rpi4.c:509-532`) runs these steps in order:
1. `dsb sy`, which orders the field's pixel stores before the cleans;
2. `dc cvac` over `height × pitch` from the back half's base;
3. `dsb sy` again, which completes every clean.

`am_fb_rpi4_flip` then posts the tag through `mbox_call`
(`:124-155`). `mbox_call` opens with a third `dsb sy`
(`mbox_buf_clean_invalidate`, `:101`) before the Device-memory store to
`MBOX_WRITE`. So the store that tells the VideoCore to move the scan-out
cannot issue before every line of the half has reached the PoC. The HVS
reads the new offset's lines only after the firmware has serviced that
store.

The ordering is also doubly assured. If a later refactor dropped the
flush's trailing DSB, `mbox_call`'s leading one would still complete the
cleans. A1 should still keep the trailing DSB as part of the flush contract.

**The one assumption that is not an ARM fact:** the scan-out must observe
memory at or beyond the A72's PoC. The datasheet says nothing about ARM
cache coherency (0 hits). What it does say nearby is consistent with the
assumption:
- the ARM's `0x0_…` SDRAM range is not one of the two system-L2 aliases
  (§1.2.2: "two L2 cache aliases … which cache (only) the first 1GB");
- the VideoCore's RAM window is "the uncached bus address range" (§1.2.3);
- the firmware returned the framebuffer through that uncached alias
  (`base=0xFE9C0000`, captures 01–03).

The inference is verified on the board twice: R0436 D4, and R0449 boots 1
and 3, where the streaks were present without the clean and absent with it.
A1 states none of this (C-4).

### 3.2 Cleaning only the back half is sufficient

The invariant runs as follows:
1. When half *H* is flipped in, every line of *H* has just been cleaned.
2. While *H* is the front half, nothing writes to it:
   - `fb_on_line` writes only the `back_parity` half (`:460-465`);
   - the governor toggles `back_parity` after the flip (`main.c:459-460`);
   - no other writer runs during a governor stage.
3. A clean line that is later evicted is not written back.

RAM therefore holds *H* exactly as drawn for as long as it is displayed.

The invariant would break if something wrote the front half:
- the R-PO sinks `efficient_on_line` and `lut_on_line` write `fb->base +
  vpos × pitch`, half 0, whatever the parity (`main.c:253-254, 302-303`).
  They run only in the R-PO stage, never under the governor;
- a stage-start clear left uncleaned would break it too. A1.2 cleans.

A1 should state the invariant and name the R-PO sinks as outside it
(C-7, m-8).

The flip's timing is still not documented: the firmware page says only that
the response "may be the previous offset or 0 for unsupported"
(`firmware_mailbox_property_interface.md:969`). The first field drawn into
the half just released can therefore tear against a scan-out that has not
yet switched. That is D2's accepted residual tear, not staleness, and A1
does not change it.

### 3.3 The clear's coverage

- **Both halves.** The diagnostic clears `2 × height` rows when
  double-buffered and `height` rows otherwise (`7c1e25f4`). That matches
  the allocation `double_buffered` guarantees (`virt_height ≥ 2 × height`,
  `am_fb_rpi4.c:383`). Pitch is 3,648 = 912 × 4, so there is no padding.
- **Stage starts and re-init.**
  - Every stage calls `am_fb_rpi4_init` again (`main.c:1151, 1200, 1360`;
    R0449 `e263ef84:1267`), which resets `back_parity` to 0 (`:295, :384`).
  - Every governor run then calls `gov_prime`: the scale, the capacity and
    paced runs (`main.c:1162, 1394, 1404`), and Kickstart through
    `ks_on_start` (`e263ef84:536-543`).
  - A clear placed "at the stage's start" must therefore follow the init,
    whatever buffer the firmware returns. Where it goes inside R-PO
    +pacing is unspecified: before `r_busyout` (`main.c:1388`), or before
    `gov_prime`. A1.2 does not say (C-5).
- **Single-buffer fallback.** The flip is a no-op, and the flush cleans the
  one displayed buffer every field. That is correct, at identical cost.
  A1 does not state that A1.1 and A1.2 apply unchanged there (C-5).
- **Where G4T-F2 comes from, confirmed.** `guest_play_scale` attaches only
  the audio sink (`guest.c:573-575`; call `main.c:1163`): the scale draws
  nothing. The flips alternate R0436's band half with an untouched half.
  With A1, the scale's per-field clean walks a cleared, clean half. This is
  also why boot 3's 82 µs is not the clean's cost on a drawing stage (C-1).

### 3.4 Cost accounting and the pre-declared reading

The clean runs inside `gov_present_and_track`, so the capacity run charges
it (`gov_field_measure`, `main.c:471-478`). `r_busyout` has no present
(`:1388`). The in-session overhead, busy+output − capacity, therefore
includes the clean. The accounting is right.

The difficulties are elsewhere:
- **The cost evidence.** The only on-board figure, 82 µs against 22–23 µs,
  comes from the scale, which has no display sink. The clean walked lines
  never written in that field: the cost floor of issuing 17,841
  maintenance operations (≈ 60 µs), with nothing dirty to write back.
  - F-PC5 and the release document (`:70-72`) present it as a first sight
    of the clean's cost. The ledger row (`HISTORICAL_BOOT_MILESTONE_STATE.md:317`)
    calls it "first cost sight".
  - For a drawing stage it is a lower bound only (C-1).
- **The margin.** Boot 2 read busy+output 129 (29,334 ms) and capacity 127
  (29,867 ms), over 1,900 fields.
  - The governor today costs ≈ 280 µs per field.
  - Overhead ≤ 0.03× means capacity ≥ 126, that is wall ≤ 30,158 ms. That
    leaves ≈ 150 µs per field for the clean if busy+output stays at 129.
  - The ratio is an integer; each ±1 in either run moves the overhead by
    0.01×.
  - With a 60 µs floor and an unmeasured write-back on top, the reading
    may land on the line (C-2).
- **The bar itself.**
  - D5 wrote "Acceptance and cost are the SAME statement: overhead ≤ 0.03×
    ⇔ capacity ≥ 1.15×" (`0052:160-161`). That was true only at busy+output
    1.18×. At 1.29×, capacity ≥ 115 allows an overhead up to 0.14×.
  - A1.3 applies both bars together. ADR-0056's reading (item 6,
    `0056:332-336`) applies the capacity floor only.
  - A1.3 then pre-declares that the correctness fix does not ship if only
    the performance bar fails. That puts §7.3's fifth priority over its
    second, which may be right under Francesco's own mandate but has to be
    his explicit call (C-2).
- **Comparability with boot 2.**
  - Boot 2's image is identified only as "merged `main`", with no commit
    and no sha (`gate4_target_boot2.md:1-6`).
  - Main now carries R0451, a model change that leaves the busy guest at
    26,885,971 steps and 134,784,170 CCK (`R0451…/blast_radius.md:195-196`)
    but changes code layout. R0452 measured layout effects of −0.7 % to
    −2.2 % on the host.
  - ADR-0056 pins its own reading to the same boot 2.
  - "The same image family" (`0052:303`) is not a validity rule (C-3).
- **No image carries the Kickstart criterion.** A1.3's first bar is "the
  Kickstart hand screen matches the host frame". But main has no Kickstart
  stage: it lives on `release/r0449-kickstart-cold-start`, unmerged, and
  A1.5 says R0456 merges first. ADR-0056 names its Kickstart image
  (item 8, `0056:339`); A1 does not (C-3).

### 3.5 Alternatives

- (a) and (d) are rightly rejected.
- (c) is rightly deferred.
- (b) is weighed on a false premise about `mmu.c` (B-1(a)).
  - The framebuffer lies in the first 1 GiB, which `mmu.c` maps with a
    single 1 GiB Normal block (`mmu.c:74-80, 108-111`).
  - An NC mapping therefore means splitting that block into a level-2
    table, and changing a live descriptor needs break-before-make
    (DDI 0487, recalled).
  - "Page-granular" is not argued. §1.2.3 places the granted region inside
    "the VideoCore section of the RAM … mapped in from 0x0_4000_0000
    downwards", whose extent the firmware reports ("Get VC memory",
    0x00010006). A 2 MiB-block NC mapping of the blocks the region spans
    is a candidate the text does not weigh.
  - "Write-combining" is not an AArch64 memory type. The behaviour belongs
    to Normal Non-cacheable (m-10).
- Two alternatives are missing:
  - **(e) A driver-level present** (flush + flip + parity swap inside
    `am_fb_rpi4.c`). It removes the ordering coupling across modules that
    A1.5's check clause exists to police (§16.3). It also matches ADR-0052's
    own N4: board-specific present, board-agnostic pacing policy.
  - **(f) Clean each row as it is drawn** in `fb_on_line`. There is no
    per-field burst, which matters for C-1, and no wasted walk over the
    scale's empty half. It would change the pinned RTF-3 R-PO rows
    (`+fb`, `+lut`) and ADR-0052 D6's "shipped draw path unchanged" bound,
    and that is its reason not to be taken (m-5).

### 3.6 Ratified text and register rows the amendment touches without saying so

- **ADR-0046 D5's standing rule** (`0046:162-164`): "under polled delivery
  no wait on the core may exceed the FIFO's 144 µs".
  - The per-field clean is a core interval that does not feed the FIFO,
    and its length on a drawing stage is unmeasured.
  - A1 does not mention the rule (C-1).
- **The register row "Polled audio delivery"**
  (`HISTORICAL_BOOT_MILESTONE_STATE.md:234`). Its trigger is "the first
  stage or driver that adds a core wait". A1 fires it by construction and
  does not disposition it (C-1, C-7).
- **ADR-0052 D2's "The flip is O(1) — one mailbox message per field"**
  (`0052:66`). With A1, the present walks the frame. The ARM still copies
  nothing, and DRAM traffic is what natural eviction already caused, but
  the sentence is stale (C-7).
- **ADR-0052 D5's "SAME statement"** (`0052:160-161`): stale, see §3.4 (C-2).
- **R0444's `gate5_reading.md:4-5`**: "the double-buffered path presents
  coherently". That was read from the bands stage, which flushes. G4T-F1
  shows the claim was an over-reading. The document is frozen, so the
  correction belongs in A1 and the register (C-7).
- **R0436's F-TGT2** (`validation_report.md:92-99`): "Owner: the pacing
  release decides continuous-display coherency …; trigger: the first
  release that updates the display every field".
  - The trigger fired at R0444 and was not dispositioned.
  - The residual never reached a live-register row: it sat in a
    validation report and a narrative paragraph
    (`CUSTOM_CHIPSET_MILESTONE_STATE.md:138-140`).
  - This is the process gap behind G4T-F1, and exactly the case of
    Francesco's rule that residuals live in the live register. A1 should
    record it (C-7).

## 4. Priority order (§7.3)

1. **Historical Fidelity.**
   - The objective is presentation fidelity: the Pi shows the frame the
     model computed. A1 restores it, as photographed.
   - The clean's cost reaches real-time fidelity (Francesco's ruling)
     through two channels:
     - capacity, which A1.3 measures;
     - audio delivery during drawing stages, which nothing measures (C-1).
2. **Architectural Correctness.**
   - The clean → DSB → flip order is correct (§3.1), and the back-half
     clean suffices (§3.2).
   - Where the clear sits and how it is enforced are not yet specified
     well enough to call correct "for any later stage" (C-5).
3. **Maintainability.**
   - The flush must run before the parity swap, across two files. The
     check clause names that coupling; alternative (e) would remove it
     (m-4).
4. **Reproducibility.** The cost reading is not yet made comparable (C-3).
5. **Performance.** Unknown until boot 4 or Gate 4. The bar's meaning is
   Francesco's decision (C-2).
6. **Development Convenience.** Reusing the diagnostic's form is
   convenient and also the smallest correct change (§6.5). It is not the
   deciding reason, and A1 does not use it as one.

## 5. Boundaries

| Boundary | Touched? | How |
|---|---|---|
| §14.2 Layer Responsibility | yes, within the HAL | the governor (`main.c`) and the framebuffer driver, both in `src/hal/rpi4/` |
| §14.3 No Leakage | no | the clear writes a HAL constant, the XRGB word 0, with no model palette in between. A1.2's wording suggests otherwise (m-2) |
| §14.4 HAL boundaries | yes, board-specific | `am_fb_rpi4_clear` is a new entry on the concrete Pi 4 driver. `am_display_sink.h` is untouched |
| §15.6 State Ownership | unchanged | `back_parity` lives in `am_fb_rpi4_t` and is written by `main.c` (since R0444). A1 adds no state |
| §16.2 Component Isolation | no | the model and `sizeof(am_machine_t)` are unchanged |
| §16.3 No Hidden Coupling | yes | the flush must precede the flip and the parity swap in `main.c`, or it cleans the wrong half. A1.5's check clause makes the coupling visible; (e) would remove it |
| §21.3 Display pipeline | yes, by convention | the clear puts pixels on screen that the Display Representation did not produce: columns 908–911, never-written rows, and stages with no sink. That is legitimate only as a classified Platform Output convention, which C-PC1 provides |

## 6. Is a new ADR required?

**No.** An amendment of ADR-0052 is the right vehicle:
- A1 decides a choice ADR-0052's own release inherited and left undecided:
  the continuous-display coherency deferred "to the pacing release".
- It changes the text of one ratified decision (D2) and adds one convention.
- It creates no new boundary, component, or CPU or model state.

The amendment must still meet the classification and ground-truth discipline
of a Platform Output ADR (C-4, C-7). It follows the precedent of ADR-0056's
Amends (§24.2 by analogy).

## 7. Findings

### BLOCKING

**B-1 — Three citations that do not carry their claims (§6.4; Francesco's
rule, blocking whatever their weight).** Each repair is a one-line
correction, and none changes the decision.

- **(a) `mmu.c` "has only two attributes and 2 MB blocks today."**
  - Where it appears: `research_gate0.md:58-59`, and in weaker form in
    A1.4(b), `0052:313-316`.
  - `mmu.c` maps 0x0–0xBFFF_FFFF with three **1 GiB** blocks
    (`mmu.c:74-80, 108-111`). 2 MiB blocks exist only in the fourth GiB
    (`:113-124`). The framebuffer at 0x3E9C_0000 is under `g_level1[0]`.
  - **Repair:** state the actual mapping. Restate (b)'s cost:
    - split the first GiB into a level-2 table, with break-before-make
      (DDI 0487, recalled; mark it so);
    - map the 2 MiB blocks that cover the granted region Normal-NC. That
      is block-granular if they lie wholly in the VideoCore carve-out
      (§1.2.3; extent from "Get VC memory", 0x00010006), page-granular
      otherwise.
- **(b) "Why a release (Manifest §28.3): a validated Platform Output
  behaviour changes"** (release document `:13-15`).
  - §28.3's criterion reads "a validated **machine** behavior changes"
    (Manifest `:2672-2679`).
  - The project's own classification (ADR-0046 R1) keeps Platform Output
    behaviour and machine behaviour apart. A1 itself (`0052:253-254`) and
    ADR-0056 (`0056:18`) correctly write "§24.2, by analogy".
  - **Repair:** cite what §28.3 literally carries: "new technical
    specifications are required" (A1) and "new acceptance tests are
    required" (A1.3 and the check clause). Add the machine-behaviour
    criterion *by analogy* (ADR-0046 R1).
  - **Blast radius** (for the author to disposition, not part of this
    blocking finding):
    - R0449 `gate4_target_boot1.md:42-43`, not frozen;
    - R0453's release document `:10-12`, past Gate 5. It also cites a
      literal criterion ("new acceptance criteria are required"), so it is
      only partly defective;
    - the R0453 ledger row, `HISTORICAL_BOOT_MILESTONE_STATE.md:313`.
- **(c) A1's Amends list names "ADR-0044 D3" as a passage to annotate "as
  decided here"** (`0052:260-262`), next to the flush comment's coherency
  deferral.
  - ADR-0044 contains no cache, coherency, flush or clean text at all.
  - D3's only deferral to the pacing release was double-buffering and
    swap. It is already annotated as resolved by ADR-0052
    (`0044:122-126, 138-140`).
  - The deferral A1 decides lives in these places:
    - `am_fb_rpi4.c:505-507`, quoted correctly;
    - commit `3b7e5295`'s message;
    - R0436's `validation_report.md:96-99`;
    - `CUSTOM_CHIPSET_MILESTONE_STATE.md:138-140`.
  - **Repair:** name the ADR-0044 D3 sentence to annotate and what the
    annotation says, or drop the entry. List the real carriers instead
    (C-7).

### CONDITIONS

**C-1 — The clean is a new core interval that never feeds the audio FIFO.
Protect the standing rule by construction, pre-declare its reading, and
correct the cost evidence.**
- **The problem.**
  - The clean runs in `gov_present_and_track` with no audio drain.
  - On a drawing stage it writes back whatever dirty lines of the
    1.14 MB half are still cached. That length is bounded by the cache
    capacity, which is not in the project's ground truth, and is
    unmeasured.
  - ADR-0046 D5's standing rule caps any core interval under polled
    delivery at 144 µs (conservatively; 577 µs at the datasheet depth,
    R0454 C-6).
  - The only figure A1 has is the ≈ 60 µs floor, measured where nothing
    was drawn (§3.4).
  - Boot 3's capture ends before the Kickstart stage
    (`03-…log:96`), so no `fifo_empty_drains` exists with the clean on a
    drawing stage.
- **Repair.**
  1. **By construction (recommended).** `am_fb_rpi4_flush` runs the
     installed wait hook (`g_wait_hook`, `am_fb_rpi4.c:115-122`) every *K*
     cache lines. The mailbox wait (R0447 boot 10) and the UART
     (R0453) already work this way.
     - The hook is NULL in the R0436 stage (it is installed at
       `main.c:964`), so the one-shot flush stays a no-op for it.
     - The trailing DSB still completes every clean before the mailbox.
     - State *K*, and the hook's cost as a governor cost.
  2. **Pre-declare the audio reading for a drawing stage.**
     - Add `fifo_empty_drains` and `max_drain_gap_us`, armed 1 s in, to
       the R-PO paced line (`main.c:1428-1447`). That line prints neither
       today.
     - Read `max_drain_gap_us` < 144 µs and `fifo_empty_drains` = 0 in
       the paced R-PO run.
     - Read the Kickstart stage's `fifo_empty_drains` flat from t = 15 s
       (R0449 acceptance 7) with the clean on.
     - Kickstart's own `max_drain_gap_us` cannot serve: it is a running
       maximum polluted by the 11,216 µs Copper-held steps.
  3. **Correct the evidence text.** Qualify F-PC5 (`research_gate0.md:34-40`),
     the release document (`:70-72`) and the ledger row (`:317`): the
     82 µs came from a stage with no display sink, so it is a floor, not
     the cost.
  4. **Disposition the polled-delivery row** (`:234`). Its trigger fires
     here. Record that R0454 (DMA delivery) would make the question moot,
     and what applies if R0456 ships first.

**C-2 — The cost bar: Francesco's decision, pre-declared before boot 4 is
read.**
- At busy+output 1.29×, D5's two bars are no longer one statement
  (`0052:160-161`).
- A1.3 applies both. ADR-0056 applies the capacity floor only
  (`0056:335`). Two concurrent releases cannot read the same ratified D5
  two ways.
- **Repair.**
  1. Put the question to Francesco: does the 0.03× overhead mandate still
     bind by itself, or does the 1.15× capacity floor alone now carry D5?
     Annotate D5's "SAME statement" sentence with the answer.
  2. Complete the failure branch. If the overhead exceeds 0.03× but
     capacity is ≥ 115, say what R0456 ships:
     - nothing;
     - A1.2 only, with G4T-F1 unrepaired;
     - or the clean under a recorded one-time exception.

     Say also what happens to R0449's freeze in each case. Name the
     §7.3 tension: a correctness fix held back by a performance bar.
  3. Pre-declare an at-the-line rule. The ratio is an integer, so noise
     of ±1 in either run is ±0.01×.
  4. Pre-declare the per-field cost of the clean as Δwall_ms ÷ fields,
     from the printed `[pacing run] wall_ms`, rather than from the rounded
     ratio.

**C-3 — The reading's validity, its images, and the session count.**
- **Pin the reference.** Record boot 2's image commit and sha in
  `gate4_target_boot2.md`. Require the R0456 image to show the same
  `steps=26885971 cck=134784170`, otherwise the boot-2 comparison is void.
  List what differs between the images: R0451, and R0455 part B, whose
  code diff is comments only.
- **Keep the verdict in-session.** State that the bars are read in-session
  (busy+output and capacity from the same boot), as D5 does, and that the
  boot-2 figures are context only. If R0454 merges first, name the new
  reference.
- **Boot 4.** Declare whether boot 4 (`b8738ce7`) is the cost reading or
  a preview. Its gov path is A1.1's exact form, and its base differs from
  boot 2's by documentation only.
- **The Kickstart image.** Name the image that carries the hand-screen
  criterion: a local R0449 + R0456 merge, never pushed, with the ROM
  outside the tree (as `0056:339` does). Or move that criterion to
  R0449's re-read and make R0456's freeze depend on it.
- **Sessions.** State how many target sessions the reading costs and the
  order of the images. Put the dimensioning capture (the R-PO cost) first
  (Francesco's rule for his scarcest resource).

**C-4 — Ground-truth line, alias dependency, line stride.** Add a
ground-truth line to A1, following ADR-0048's:
- the DDI 0487 facts used: DC CVAC to the PoC, and DSB completion before
  a later Device store;
- the datasheet sweep: nothing on ARM coherency, and what it says nearby
  (§1.2.2's L2 aliases, §1.2.3's uncached VideoCore window and the
  VideoCore RAM section);
- the scan-out's independence from the ARM caches, stated as an inference
  verified on the board (R0436 D4; R0449 boots 1 and 3);
- **the dependency on the firmware returning the uncached alias**
  (0xC… as observed, `base=0xFE9C0000`). If it ever returns an
  L2-cached alias, the ARM clean is not enough. Register it with an owner
  and a trigger ("an allocate response whose top bits are not 0xC"),
  like C-PO-DMA1;
- the 64-byte stride (`am_fb_rpi4.c:528`) is a Cortex-A72 fact that is not
  in the ground-truth corpus (ADR-0048 said the same of the L1 size).
  Either cite a source, or derive the stride at run time from
  `CTR_EL0.DminLine` (DDI 0487), the way `CNTFRQ_EL0` is read rather than
  hard-coded (No Magic).

**C-5 — A1.2 must hold for "any later one" by construction, and its
placement must be specified.**
- **Enforcement.** Either put the clear where every governor run passes
  (`gov_prime`, or the driver's init), or add a check clause that every
  governor stage clears. "Any later one" should not rest on memory.
- **Placement.** Specify where the clear sits in each stage. In R-PO
  +pacing: before `r_busyout`, before the first `gov_prime`, or both.
- **The fallback.** State that A1.1 and A1.2 apply unchanged in the
  single-buffer fallback (the flush then cleans the displayed buffer).
- **Audio.** State that the clear, 2.28 MB of stores plus a clean, runs
  before the stage's audio is live (true in the diagnostic), or runs the
  hook (C-1).
- **Coverage.** The clear keys on `double_buffered`, not on
  `virt_height`, as the diagnostic does.

**C-6 — Pre-declare what each stage shows on screen (Francesco's freeze
rule).** After A1, the expected picture is:
- R0436's bands visible only through R0438's ≈ 3 s tone, then black
  during the scale;
- R-PO's measurement draws and +pacing's busy+output run: no present, so
  natural-eviction streaks are expected there and are not an acceptance
  item;
- coherent content only in governor runs.

Two limits of the photograph as an instrument should be recorded:
- **Columns 908–911.** The host frame has exactly four black columns,
  908–911. In a photograph they cannot be told from the TV's black
  surround. Boot 3's "overscan can crop them" is one hypothesis, and the
  adjacency is another. The photograph discharges neither, and A1.2 should
  not claim it does.
- **Row count.** The host frame has 312 rows against the framebuffer's
  313.

**C-7 — Amends list and register completeness, owners included.**
- **Amends, add:**
  - D2's "O(1)" sentence (`0052:66`);
  - D5's "SAME statement" (C-2);
  - the ADR-0046 D5 standing rule (C-1);
  - `main.c:1452-1454`, whose printed rule states the stale equivalence
    and "SHIP + RTF-3 CLOSES". It becomes A1.3's rule (Gate 3 scope);
  - the flush contract in `am_fb_rpi4.h:127-134`.
- **Record without editing frozen text:**
  - R0444 `gate5_reading.md:4-5`'s over-reading;
  - R0436's F-TGT2, whose trigger fired at R0444 and was missed. It was
    never a live-register row, and that is the lesson.
- **Register rows, each with an owner:**
  - C-PC1. Its trigger should be concrete: the interlace field-to-rows
    hand-off (ADR-0052 D6), a change to ADR-0044 D5's geometry, or a
    stage that needs COLOR00 instead;
  - A1.4(b). Its trigger, "a later presentation measurement asks for
    it", should be concrete;
  - the alias dependency (C-4);
  - the polled-delivery disposition (C-1).

### MINOR

- **m-1 Arithmetic.** 912 × 313 × 4 = 1,141,824 B = **17,841** lines of
  64 B, not 17,836 (`research_gate0.md:46-47`, `0052:276`).
- **m-2 Clear colour wording.** "Zero, which `g_xrgb_lut` renders as
  black" (`0052:292`). The clear writes the XRGB8888 word 0 directly. It
  equals `g_xrgb_lut[$000]` but does not go through the table.
- **m-3 Check clause.** `gov_present_and_track` is inlined under LTO, so
  the A1.5 clause must be a source-level check, like R0453's `uart0_`
  clause (`check_rpi4_boot_image.sh:158-162`). It needs a mutation pair:
  flush removed → FAIL; flush after the flip or after the parity swap →
  FAIL.
- **m-4 Alternative (e).** Weigh the driver-level present (§3.5) and
  record it, even if not taken (§6.5).
- **m-5 Alternative (f).** Weigh the per-row clean in `fb_on_line` and
  record why it is not taken (§3.5).
- **m-6 Value of the cost text.** A1.1 says "One clean of 1.14 MB". That
  is the range walked. The bytes written back are only the dirty lines
  still cached, and no DRAM traffic is added over natural eviction: it
  becomes synchronous (ADR-0048's R0440 analysis). Say so.
- **m-7 D4(a) evidence.** G4T-F2 is the first visual proof that the flip
  pages the scan-out (ADR-0052 D4(a)). The readback `resp=0x80000000
  yoff=0` could not show it. Record it.
- **m-8 Step-granular field boundary.** `guest.c:481-485` detects the
  field wrap after a whole `am_machine_step`. Lines of the next field
  emitted inside the step that crosses the wrap land in the half about to
  be presented.
  - Normally that is at most one line (`max_step_cck` = 97 < 227).
  - During G3-F1's 68,241-CCK steps it can be about 300 lines.
  - This predates A1, which neither causes nor fixes it.
  - Bound the release objective's "exactly what the model computed" and
    register the residual (owner: G3-F1's row, or Platform Output).
- **m-9 OUT line.** "ADR-0044 D3's free-running single-buffer stages"
  (`:62-63`): that clause is superseded. The stages that draw without a
  present are R0436's bands and the R-PO measurement runs. Name them.
- **m-10 Terminology.** On AArch64 "write-combining" is not a type; name
  Normal Non-cacheable.
- **m-11 Gate model record.** The Gate 0 record says "no new architecture"
  and records no rule-10 model decision. The release document gives the
  Opus Gate 2 a reason other than rule 13's ("an amendment to a ratified
  Platform Output decision"). Record it as a documented choice (rule 14),
  and state Gate 3's model. By rule 11, Sonnet fits the diagnostic's
  form, even with C-1's hook added.
- **m-12 First field.** After `gov_prime`, the first field draws into
  half 0. If the firmware resets the virtual offset on re-allocation
  (undocumented), that half is the one on screen. Flipping to half 1
  after the clear would make every field off-screen from the first.
  Optional.
- **m-13 Evidence line.** A1's evidence line says "boot 4 (the cost,
  pending)". Once boot 4 is read, record whether its rule was the one
  fixed in C-2.

## 8. What should go back to Gate 0 or Gate 1

- **Gate 0 (record only; the scope is unchanged):**
  - F-PC5's weighting (C-1);
  - F-PC7's arithmetic (m-1);
  - alternative 2's `mmu.c` premise (B-1(a));
  - the ground-truth line and the datasheet sweep (C-4). Checklist A-v
    applies: say what the source does state next to its silence.
- **Gate 1 (A1 and the release document):**
  - B-1(b) and B-1(c);
  - C-2 through C-7;
  - the release document's Gate 4 list (`:85-89`) must match A1.3 once
    C-1, C-2 and C-3 are applied.
- **Scope.** R0456's scope is unchanged, with two additions:
  - C-1's hook inside the clean, or its measured substitute;
  - C-7's instrument print (`main.c:1452-1454`) and the new R-PO audio
    counters.

  Both are in `src/hal/rpi4/`, inside ADR-0052 D6's bounds.

## 9. Decisions that are Francesco's

1. **What D5 means at a 1.29× baseline** (C-2). Either the 0.03× overhead
   mandate binds by itself, or the 1.15× capacity floor alone carries it.
   Then, if only the overhead bar fails: R0456 ships nothing, ships A1.2
   only, or ships the clean under a recorded one-time exception. This
   should be fixed before boot 4 is read. It also settles the reading
   R0454 (ADR-0056) uses.
2. **C-PC1** (black outside the model's output, and during stages with no
   display sink) as a Platform Output convention.
3. **The target session plan** (C-3): which images, in what order, and
   whether R0456's Kickstart criterion is read on a local R0449 + R0456
   image in R0449's re-read session.
4. **The ratification of Amendment A1**, after attempt 2.

## 10. Outside the object (observations only)

- `CLAUDE.md` still names `CUSTOM_CHIPSET_MILESTONE_STATE.md` as the active
  state file. `HISTORICAL_BOOT_MILESTONE_STATE.md` says it is the
  resumption point, opened 2026-09-10.
- `am_fb_rpi4.h:16-21` assigns "the cache and bus-address coherency" VERIFY
  to ADR-0044 D4. ADR-0044's D4 text does not list it. This predates A1;
  it is for the author's blast-radius sweep under B-1(c).
