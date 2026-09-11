# R0456 — Gate 2 Architecture Review, attempt 2 (bounded verification pass): ADR-0052 Amendment A1, revision 2

- **Model:** Opus 5 (`claude-opus-5`), as the `gate-architecture-review`
  subagent (frontmatter `model: opus`).
  - Effort is not set by either settings file (unchanged since attempt 1).
  - The Machine Timing override does not apply. No fallback was observed.
- **Date:** 2026-09-11.
- **Object:** revision 2 at `1de63a2f`:
  - `docs/adr/0052-real-time-governor.md:243-444`;
  - the release document;
  - the two corrections in `research_gate0.md`;
  - the image line added to R0449's `gate4_target_boot2.md`.
- **Scope:**
  - the disposition of every attempt-1 finding (B-1 a–c, C-1…C-7,
    m-1…m-13);
  - every citation revision 2 makes, each passage opened;
  - the new driver-level form: the clean inside `am_fb_rpi4_flip` with the
    wait hook every 1,024 lines, and the clear inside `am_fb_rpi4_init`.
- **Posture:** read-only on `main`. No commits, no branch switch. Only
  this file is written.
  - Image rebuilds were made from `git archive` exports in the scratchpad's
    `r0456_g2/`, which has been removed. No git worktree was created.
- **Authority:** a recommendation to Francesco.

---

## VERDICT: **FAIL (bounded)** — two citations that do not carry their claims; the design is endorsed

Revision 2 applies attempt 1 substantially:
- all three B-1 citations are repaired;
- the driver-level form is correct and removes the call-site coupling;
- the clear in `am_fb_rpi4_init` makes the clean slate hold by
  construction;
- the ground truth is stated;
- the pinned baseline is exact: I rebuilt `fb2f4d26` and got the recorded
  sha256 `d2f08964…` bit for bit.

Two new citations do not carry their claims (**B-2**). Under Francesco's
rule that alone keeps Gate 2 closed. Both need a one-sentence fix. Five
conditions remain, two of them new with the driver-level form. Attempt 3
can be limited to those items.

**Must change before attempt 3:**
- **B-2**, two citations:
  - (a) A1.4(c) says R0440 *measured* a per-line clean as a net loss;
  - (b) the value 0x3E9C0000 is attributed to R0436.
- **N-1:** the single-buffer fallback loses the per-field clean when it
  moves into `am_fb_rpi4_flip`.
- **N-2:** the audio reading on a drawing stage uses the wrong counter on
  R-PO. "ADR-0046 D5's rule therefore holds" is asserted, not read. The
  82 µs evidence text is not qualified.
- **N-3:** the clean's own share is attributed across images that LTO
  laid out differently (measured here). Boot 4's role is undefined.
- **N-4:** the release document and three READMEs still specify
  revision 1. The release document outranks the ADR (§11.1).
- **N-5:** the step-boundary register row says "at most … a one-line
  tear". The project's own capture shows steps of 68,241 CCK.

---

## 1. What I verified, and how

- **Every citation revision 2 makes, opened (§3 has the list).**
- **The pinned baseline, reproduced.**
  - `git archive fb2f4d26`, configured with
    `tools/rpi4-baremetal.toolchain.cmake` and built, gives
    `kernel8.img` = **530,640 B, sha256 `d2f08964…be7f`**. That is
    identical to `~/aminds-target-images/kernel8-r0449-main-rpo.img` and
    to the new line in `gate4_target_boot2.md:3-7`.
  - The ancestry claims hold: R0450 (`b4b198df`), R0452 (`4aa494d7`) and
    R0453 (`bb54b99b`) are ancestors of `fb2f4d26`. R0451 (`e06e3b2a`) is
    not.
- **The boot-4 diagnostic, reproduced.** `git archive b8738ce7` builds to
  **530,448 B, sha256 `331528ce…`**, identical to the staged
  `kernel8-r0456-diag-rpo-clean.img`.
  - Its source differs from `fb2f4d26` only in the diagnostic: 31 lines in
    `am_fb_rpi4.c/.h` and `main.c` (`git diff --stat`).
  - The image is nevertheless **192 B smaller**. A symbol diff of the two
    ELFs shows LTO re-decided code outside the diagnostic:
    `handle_ori_w_dn` goes from 720 to 160 B, `handle_jsr_ix` from 440 to
    472 B, and `handle_pea_ix` from 424 to 456 B.
  - Every hot function (`am_chipset_tick`, `den_tick`, `den_flush`, …)
    shifts by 192–208 B, and `handle_move_generic` changes its 64-byte
    alignment (48 → 0). This matters for N-3.
- **The driver-level form, traced in the code.**
  - The callers and their order: `am_fb_rpi4_init` before
    `am_audio_rpi4_init` in every stage (`main.c:1151, 1200, 1360`;
    R0449 `e263ef84:1267`).
  - The hook is installed only in the R0438 stage (`main.c:964`).
  - `am_audio_rpi4_drain` returns unless `ready` (`am_audio_rpi4.c:307`).
  - `am_audio_rpi4_init` zeroes the ring and the ring counters, but not
    `fifo_empty_drains`, `max_drain_gap` or `last_drain_t`
    (`:174-191`). `am_audio_rpi4_reset_counters` does zero them
    (`:392-407`), and every reading stage calls it first (`main.c:1159,
    1403`; R0449 `ks_on_start`).
  - Flip's early return: `am_fb_rpi4.c:551-553`.
  - `gov_prime` sets `back_parity` = 0 unconditionally (`main.c:432-437`).
  - The host test `test_colour_lut` compiles `am_fb_rpi4.c` hosted under
    `-Werror` (`CMakeLists.txt:1115-1126`) but does not call init.

## 2. Disposition of the attempt-1 findings

| # | Finding | Revision 2 | Disposition |
|---|---|---|---|
| B-1a | `mmu.c` "only … 2 MB blocks" | ADR `:378-384` states the 1 GiB block (`mmu.c:108-111`, verified), the level-2 split and break-before-make. `research_gate0.md:58-59` is annotated in place | **DISPOSED.** Residual: (b) now makes "the 2 MiB entries covering the buffer" NC without the condition that those blocks hold nothing else the ARM uses (§1.2.3's VideoCore section). Minor M-1 |
| B-1b | §28.3 "Platform Output behaviour" | Release document `:20-25` quotes "new technical specifications" and "new acceptance tests" (Manifest `:2677-2678`, verified) and gives the machine-behaviour clause "by analogy" | **DISPOSED.** Blast radius not dispositioned: `R0449…/gate4_target_boot1.md:42-43` (not frozen) and R0453's release document and ledger row. Minor M-2 |
| B-1c | ADR-0044 D3 named as a carrier | Dropped (`:302-303`). The real carriers are named: the flush comment, and R0436's F-TGT2 (`validation_report.md:92-99`, verified) | **DISPOSED** |
| C-1 | audio during the clean | (1) the hook every 1,024 lines in both the clean and the clear (A1.1, A1.2). (2) Kickstart `fifo_empty_drains` flat from t = 15 s (A1.3). (3) evidence text: not done. (4) polled-delivery row: not done | **PARTIAL.** See N-2 |
| C-2 | the cost bar | D5's equivalence named and annotated (Amends 2). Binding bar put to Francesco with a recommendation (A1.3, A1.7). Failure branch completed (`:368-372`). At-the-line rule: not done | **DISPOSED**, except the at-the-line rule (M-3). ADR-0056's divergent reading is not mentioned (§5, decision 1) |
| C-3 | validity, images, sessions | Baseline pinned (verified by rebuild). Workload identity required (`:343-346`). Kickstart image named (`:411-413`). One sitting | **PARTIAL.** See N-3: attribution across LTO layouts; boot 4 missing from the plan; order of captures unexplained |
| C-4 | ground truth | Stated (`:253-268`): DDI 0487 inherited as R0440 did (verified), the inference verified twice, `CTR_EL0.DminLine` for the stride, the dependency registered (A1.6) | **DISPOSED**, except (i) the new 0x3E9C0000 attribution (B-2b); (ii) "no coherency statement" without what the datasheet says nearby, Gate 0 checklist A-v (M-4); (iii) the dependency's trigger has no observable (M-5) |
| C-5 | clear by construction, placement | The clear is inside `am_fb_rpi4_init`: every stage, both halves or the single buffer, with the hook | **DISPOSED** for the clear. The move introduces N-1 for the clean |
| C-6 | on-screen expectations | Bands, scale and Kickstart declared. Right-edge columns "not assessed" | **DISPOSED**, with minors: say "black" for the scale, and that R-PO's non-present draws show streaks and are not assessed (M-6) |
| C-7 | Amends, register | D2's O(1), D5, R0444's §3 and Gate 5 reading, the flush comment, F-TGT2 (verified never in a live register), and `main.c:1452` (quote verified) are all amended. Five register rows with owners | **PARTIAL.** The polled-delivery row is missing (N-2). The step-boundary row's bound is wrong (N-5). A1.4(b)'s trigger is still partly vague (M-7). The header comments for flip and flush are not listed (M-8) |
| m-1 | 17,841 | ADR `:282`; research record annotated | **DISPOSED** |
| m-2 | colour via `g_xrgb_lut` | "zero, black" (`:338`) | **DISPOSED** |
| m-3 | source-level check | Stated as source-level (`:406-408`); mutation pair not stated | **PARTIAL** (M-9, with N-1) |
| m-4 | driver-level present | Adopted (A1.1); the call-site form recorded as (f) | **DISPOSED** |
| m-5 | per-row clean | Recorded as (c) with a misattributed reason | **NOT DISPOSED — B-2a** |
| m-6 | bytes written back vs range walked | Not stated | **OPEN** (M-10) |
| m-7 | G4T-F2 as D4(a) evidence | Not stated | **OPEN** (M-11) |
| m-8 | step-granular boundary | Registered, with a wrong bound | **N-5** |
| m-9 | OUT line | Release document `:72-74` unchanged | **OPEN** (within N-4) |
| m-10 | "write-combining" | Still in A1.4(b) (`:377`) | **OPEN** (M-12) |
| m-11 | Gate model record | Release document `:90-94` unchanged; Gate 3's model not stated | **OPEN** (M-13) |
| m-12 | first field into the displayed half | Not addressed. A1.1 now claims "nothing writes to the half on screen during a paced run" (`:314-315`) | **OPEN** (M-14) |
| m-13 | boot-4 evidence line | A1.3 "(before boot 4 is read)" | **DISPOSED** in form. See N-3 for boot 4's role |

## 3. Citations revision 2 makes, each opened

| Citation (ADR `:line`) | Opened | Carries? |
|---|---|---|
| DDI 0487 "cited by `mmu.c:5-8`", "inherited, not re-swept, exactly as R0440's Gate 0 did" (`:254-257`) | `mmu.c:5-8` cites DDI 0487 as the §4.3.1 ground truth (for descriptor and register formats). `R0440…/research_gate0.md:51-56, 128` uses the identical wording ("cited by `src/hal/rpi4/mmu.c:5-8`; they are not re-swept here") | **Yes** |
| 64-byte stride "R0436's code, verified on this board" (`:258-260`) | `am_fb_rpi4.c:528`; F-TGT2 (`validation_report.md:92-96`, bands clean after the flush); R0440's record `:61-62` says the same | **Yes** |
| "the BCM2711 datasheet has no coherency statement" (`:261-262`) | My flattened sweep of the whole PDF (sha `d6e16ea0…`): 0 hits for "coheren" | **Yes** (A-v gap: M-4) |
| inference "verified on the board twice: R0436's F-TGT2 and R0449 boot 3" (`:263-264`) | F-TGT2 `:92-96`; boot 3 `gate4_target_boot3.md:71-74` and the photograph | **Yes** |
| "**`0x3E9C0000` after masking, R0436**" (`:265-266`) | R0436's folder never records 0x3E9C0000. Its validation report records `base=0x3EADD000` (`validation_report.md:81`), from the single-height allocation. 0x3E9C0000 first appears with R0444's 2× allocation (`R0444…/01-R0444_target.log:22`), printed by the R0436 *stage* | **No — B-2b** |
| R0436 F-TGT2 as evidence (`:274`) | `validation_report.md:92-99` | **Yes** |
| D5's equivalence quoted (`:284`) | `0052:160-161` | **Yes** |
| R0444 §3 and Gate 5 "presents coherently" (`:288-291`) | `pacing_governor.md` §3; `gate5_reading.md:4-5` | **Yes** |
| F-TGT2's trigger quoted; "never reached the live register" (`:293-296`) | `validation_report.md:96-99`. Sweep: F-TGT2 and "continuous-display" occur only in `CUSTOM_CHIPSET_MILESTONE_STATE.md:138-140` (narrative), not in any register table | **Yes** |
| `main.c`'s printed rule quoted (`:298-299`) | `main.c:1452` | **Yes** |
| the hook "which the HAL sets to the audio drain (R0447)" (`:317-318`) | `main.c:956-964` | **Yes** |
| "64 words ≈ 577 µs (R0454 Gate 2's finding)" (`:319-320`) | `R0454…/gate2_review_attempt1.md:598-645` (C-6) | **Yes.** The *inference* drawn from it is N-2 |
| baseline "530,640 B, sha256 `d2f08964…`, main `fb2f4d26`'s default image" (`:347-350`) | Rebuilt: identical | **Yes** |
| "R0449's acceptance 7" (`:359`) | `gate4_target_boot1.md:16` | **Yes** |
| "`mmu.c:108-111`", "after the MMU is on" (`:378-384`) | `mmu.c:108-111`; boot order `[BOOT] 3-4` before `[R0436]` in every capture | **Yes** |
| "**R0440 measured a per-line synchronous clean as a net loss (its D5 reading)**" (`:388-389`) | ADR-0048 `:18-34`: R0440 measured the **DMA line-copy path** a regression (+fb 115 against the direct draw's 117). The per-line clean is named as a "Likely cause (**analysis, not measured**)", alongside the engine's re-read of the staging buffer from DRAM. ADR-0052 D2 itself says what R0440 measured: "a DRAM-staging DMA copy is a NET LOSS" (`0052:65`) | **No — B-2a** |
| Release document: §28.3's criteria quoted (`:20-25`) | Manifest `:2672-2679` | **Yes** |

## 4. The driver-level form: what it changes

- **`am_fb_rpi4_init` runs before the audio hook is installed** in exactly
  one place: the R0436 stage, the first init.
  - There `g_wait_hook` is still NULL (static storage). The clear's hook
    calls do nothing, and `g_audio.ready` is 0 anyway, so the drain would
    return (`am_audio_rpi4.c:307`).
  - **No issue.**
- **In every later stage** the clear runs the installed hook against the
  **previous stage's** `g_audio`, because `am_fb_rpi4_init` precedes
  `am_audio_rpi4_init`.
  - The leftover ring (e.g. the scale's ≈ 940 pairs) plays out, then the
    last sample holds. That is the same thing R0453's UART hook already
    does after each stage's prints.
  - The counters it touches are reset before every reading
    (`main.c:1159, 1403`; `ks_on_start`). `am_audio_rpi4_init` zeroes
    `underruns`.
  - **No reading is polluted.** A1.2 should still state the ordering
    dependency, because it is a new coupling from the framebuffer's init
    into the audio drain (§16.3). Minor M-15.
- **R0436's one-shot flush is still correct.**
  - init clears both halves (hook NULL);
  - the stage draws the bands into half 0 (`back_parity` 0 after init)
    and flushes that half;
  - the stage presents through no flip, so the clean inside flip never
    runs for it, and its explicit flush remains its coherency.
  - **No issue.**
- **The clear now also runs before the R-PO (non-governor) stage's `none`
  controls**, the pinned RTF-3 figures.
  - It is one-time and outside every timed interval.
  - Its only trace would be the cache state at n0's start. The `none`
    against boot 2 control in N-3 covers it.
- **Host build.** `test_colour_lut` compiles `am_fb_rpi4.c` hosted under
  `-Werror`. The `CTR_EL0` read and any static helper must keep that TU
  warning-free.
  - A1.5's "host `verify` unchanged" is true of verify's content, but
    verify does recompile the changed driver. Minor M-16.
- **The single-buffer fallback: new, a condition (N-1).**

## 5. Findings

### BLOCKING

**B-2 — Two citations in revision 2 do not carry their claims (§6.4;
blocking whatever their weight).**

- **(a) A1.4(c)** (`0052:387-389`): "R0440 measured a per-line synchronous
  clean as a net loss (its D5 reading)."
  - R0440 measured the DMA line-copy path as a regression.
  - Its record names the per-line clean as a likely cause "(analysis, not
    measured)", confounded with the DMA engine re-reading staging from
    DRAM (ADR-0048 `:18-34`).
  - The mechanism also differs: R0440 cleaned a *staging* buffer that a
    DMA master then re-read. (c) would clean framebuffer rows the scan-out
    reads, replacing lazy eviction's write-backs.
  - **Repair:** state what R0440 measured and what it only inferred. Give
    (c)'s own reasons for not being chosen:
    - it changes the pinned R-PO `+fb`/`+lut` figures, because it lives in
      the sink's draw path (ADR-0052 D6 bounds that path as unchanged);
    - it cleans in the non-present R-PO stages too;
    - its cost is unmeasured.
- **(b) The ground-truth line** (`0052:265-266`): "`0x3E9C0000` after
  masking, R0436."
  - R0436's record carries `base=0x3EADD000` (`validation_report.md:81`),
    from the single-height allocation.
  - 0x3E9C0000 is the 2×-height allocation, first captured under R0444
    (`01-R0444_target.log:22`). It appears in every capture since,
    printed by the `[R0436]` stage.
  - **Repair:** cite the capture, e.g. "`0x3E9C0000`, the 2× allocation,
    `01-R0444_target.log:22` and every later capture; R0436's
    single-height allocation read `0x3EADD000`". The change of address
    between allocations also illustrates the registered dependency.

### CONDITIONS

**N-1 — The single-buffer fallback loses the per-field clean (new with the
driver-level form).**
- `am_fb_rpi4_flip` returns at once when `!fb->double_buffered`
  (`am_fb_rpi4.c:551-553`).
- Revision 1's call-site flush ran in the fallback too.
- If the clean is added after that return, or keyed on the mailbox path,
  the fallback's one displayed buffer is never cleaned. G4T-F1 would come
  back there. That is ADR-0052's recorded alternative (B), printed as
  "SINGLE-BUFFER FALLBACK" (`main.c:1379-1383`).
- A1.1 and A1.5 are silent on this. A1.2 covers the fallback only for the
  clear.
- **Repair:**
  1. A1.1 states that `am_fb_rpi4_flip` cleans before any early return:
     the `parity` half when double-buffered, the one buffer in the
     fallback. It skips only the mailbox in the fallback.
  2. The clean is keyed on the **`parity` argument**, not on
     `fb->back_parity`. Reusing `am_fb_rpi4_flush` as it stands would
     bring back the caller-side coupling A1.1 claims to remove.
  3. The source-level check clause covers the fallback path.

**N-2 — The audio reading on a drawing stage (the rest of C-1).**
- **A1.3's R-PO criterion reads the wrong counter.** It reads
  `underruns` = 0 (`:360`). `underruns` counts an empty *ring*
  (`am_audio_rpi4.c:331-333`), not an empty FIFO.
  - The instrument for FIFO starvation is `fifo_empty_drains`, plus
    `max_drain_gap_us` for the gap (register row `:234`: "`fifo_empty_drains`
    is" the instrument).
  - The paced R-PO run already arms both 1 s in (`gov_arm_instrument`
    through `gov_field_paced`) but does not print them
    (`main.c:1428-1447`).
- **"ADR-0046 D5's rule therefore holds" (`:319-320`) is asserted, not
  read.**
  - The rule's letter is 144 µs (`0046:162-164`); R0454's 577 µs is a
    Gate 2 finding on an unratified ADR.
  - "Never waits longer than one 64 KiB clean" holds by construction. That
    one 64 KiB clean of dirty lines takes under 144 µs is unmeasured.
- **Repair:**
  1. Pre-declare on the paced R-PO line: `fifo_empty_drains` = 0 and
     `max_drain_gap_us` < 144, both printed (a `main.c` print, Gate 3
     scope).
  2. Reword `:319-320` to "is designed to hold; read by …".
  3. Qualify the 82 µs as a floor measured where nothing was drawn:
     F-PC5 (`research_gate0.md:34-40`), the release document (`:80-82`,
     "a first sight of the clean's cost") and the ledger row
     (`HISTORICAL_BOOT_MILESTONE_STATE.md:317`, "first cost sight").
  4. Disposition the polled-delivery row, whose trigger ("the first stage
     or driver that adds a core wait") fires here: add it to A1.6.

**N-3 — Attributing the clean's own share; boot 4's role.**
- A1.3 reports "the clean's own share, capacity(diag) against
  capacity(boot 2)" (`:355`). Two problems:
  1. **"diag" is undefined.** The session plan (`:410-414`) lists the
     Kickstart image and "main plus R0456's R-PO image", not boot 4
     (`b8738ce7`). The release document (`:83-84`) and
     `tests/target/README.md` still list boot 4 as pending.
  2. **Absolute capacities across images carry an LTO layout effect.**
     - Measured here: `b8738ce7` differs from `fb2f4d26` in source only by
       the diagnostic, yet LTO re-decided three CPU handlers and shifted
       every hot function (§1).
     - A "main + R0456" image adds R0451's model code (`am_cpu.c` +114
       lines, and more; `git diff fb2f4d26 1de63a2f`).
     - R0452 recorded layout effects of −0.7 % to −2.2 % on the host.
       That is the same size as the clean's likely share (≈ 1–3 ratio
       points).
- **Repair:**
  1. Attribute the clean's share by the **in-session overhead delta**,
     (busy+output − capacity)_new − 0.02×. Both terms share one image, so
     a uniform layout effect cancels.
  2. Make the attribution valid only if that image's `none` is within ±1
     of boot 2's 137, and its busy+output within ±1 of 129. Otherwise the
     share is "not attributable" and the binding bar alone decides.
  3. Say whether boot 4 is still run and where it sits in the one sitting.
     Record the order's reason (Francesco's rule: dimensioning captures
     first).

**N-4 — The release document and the READMEs still specify revision 1
(authority order, §11.1).** The release document outranks the approved
specification, so as written Gate 3 would be directed to revision 1's
form.
- Release document:
  - Scope IN (`:60-70`): "`am_fb_rpi4_clear`, and the clean in
    `gov_present_and_track`";
  - the clear "at the start of every stage that presents through the
    governor";
  - Gate 3 (`:93-94`): "the diagnostic's two edits generalised";
  - Gate 4 (`:95-99`): "capacity ≥ 115 **and** governor overhead ≤ 0.03×
    (ADR-0052 D5's own bars)". This contradicts A1.3 and A1.7;
  - Evidence (`:80-82`);
  - OUT (`:72-74`, m-9).
- `src/README.md`, `tests/host/README.md` (a check clause on
  `gov_present_and_track`) and `specs/README.md` ("in drafting"):
  revision 1's form.
- `tests/target/README.md` points at "the release document's pre-declared
  Gate 4", which is the stale conjunctive text.
- **Repair:** align all of them with revision 2, A1.3 and A1.7.

**N-5 — The step-boundary register row's bound is wrong** (A1.6,
`:426-430`).
- The row says the effect "shows at most as a one-line tear".
- That holds only while a step is shorter than a line: steady state reads
  `max_step_cck` = 97, under 227.
- R0449 boot 1 measured **68,241-CCK steps**
  (`01-R0449_boot1_kickstart_target.log:130-131`; register row
  `HISTORICAL_BOOT_MILESTONE_STATE.md:235`, G3-F1).
- A step that long can cross the frame boundary and put up to ≈ 300 rows
  of the next field into the half being presented.
- It went unseen in boot 3 because that phase's screens are uniform
  ("no colour flicker before the hand").
- **Repair:** state both bounds, cite G3-F1, and tie the trigger to
  G3-F1's owner (the DMA-delivery and model-step rows) as well as to an
  observed tear.

### MINOR

- **M-1** A1.4(b): NC-mapping "the 2 MiB entries covering the buffer" is
  safe only if those blocks hold nothing else the ARM uses. The
  framebuffer lies in "the VideoCore section of the RAM … mapped in from
  0x0_4000_0000 downwards" (datasheet §1.2.3). Its extent comes from "Get
  VC memory" (0x00010006). State the condition.
- **M-2** B-1b's blast radius: annotate `R0449…/gate4_target_boot1.md:42-43`
  (not frozen). Record the R0453 hits (frozen: register or ledger only).
- **M-3** Under bar (ii), pre-declare the at-the-line rule. The ratio is an
  integer, so noise of ±1 is ±0.01×.
- **M-4** Ground truth: next to "no coherency statement", say what the
  datasheet does state (Gate 0 checklist A-v):
  - §1.2.2: two L2 aliases cache only the first 1 GB;
  - §1.2.3: the RAM bus window is "the uncached bus address range";
  - the returned alias is `0xFE9C0000`.
- **M-5** The dependency row's trigger ("any firmware or `config.txt`
  change … or a streak reappearing") needs an observable. The raw
  allocate word is printed every boot (`[R0436] D4: … base=`). A
  check at init that the alias bits read 0xC would make it hold by
  construction.
- **M-6** On-screen expectations:
  - the scale shows **black**;
  - the bands are visible only until the scale's init clears them (about
    R0438's 3 s tone);
  - R-PO's non-present draws, including +pacing's busy+output run, show
    natural-eviction streaks and are not assessed.
- **M-7** A1.4(b)'s trigger "or a later presentation measurement asking
  for it" should name the event.
- **M-8** Amends: the header comments of `am_fb_rpi4_flip` ("ZERO-COPY …
  O(1)", `am_fb_rpi4.c:534-545`; `.h:104-113`) and `am_fb_rpi4_flush`
  (`.h:127-134`) change with A1.1. List them for Gate 3.
- **M-9** Check clause: a mutation pair, each of which must FAIL —
  clean removed; clean placed after the mailbox post or after the fallback
  return (N-1).
- **M-10** A1.1 or Amends 1: 1,141,824 B is the range walked. Only the
  dirty lines still cached are written back, which is no new DRAM traffic
  over lazy eviction, only made synchronous.
- **M-11** Record G4T-F2 as the first visual evidence that the flip pages
  the scan-out (D4(a)). `yoff=0` could not show it: the firmware page
  says "May be the previous offset or 0 for unsupported".
- **M-12** "Write-combining" is not an AArch64 type (`:377`). Say Normal
  Non-cacheable.
- **M-13** Gate model record: Gate 0 found "no new architecture", and the
  Opus Gate 2's stated reason is not rule 13's. Record it as a documented
  choice (rule 14), and state Gate 3's model.
- **M-14** A1.1's "nothing writes to the half on screen during a paced
  run" (`:314-315`) is untrue for the first field after each `gov_prime`.
  `gov_prime` sets `back_parity` = 0 whichever half is on screen
  (`main.c:436`), for example after the capacity run, or after a re-init
  that keeps the offset. The effect is at most one field.
  - **Repair:** bound the sentence, or let the driver track the front
    half (the parity of the last flip) and let `gov_prime` start on the
    other half.
- **M-15** A1.2: record that the clear runs the wait hook against the
  previous stage's audio state, because fb init precedes audio init. It is
  harmless (counters are reset before every reading) and is a new
  init-to-drain path.
- **M-16** A1.5: host `verify`'s content is unchanged, but it recompiles
  `am_fb_rpi4.c` (`test_colour_lut`, `-Werror`). Gate 3 must keep that TU
  clean.

## 6. Francesco's decisions (as A1.7, with two additions)

1. **The binding cost bar, before boot 4 or the R-PO image is read:**
   (i) capacity ≥ 115 alone, with the overhead reported (the ADR
   recommends it), or (ii) both bars.
   - **Addition:** this also settles how ADR-0056 (R0454) reads the same
     D5. Its item 6 applies capacity only (`0056:335`). One reading for
     both releases.
2. **What ships if the binding bar fails:** the clear only, which is
   recommended.
3. **C-PC1:** black for everything outside the model's output, and for
   stages with no display sink.
4. **Addition — the session plan's order** (N-3): whether boot 4 runs, and
   which capture comes first.
5. **Ratification of the amendment**, after attempt 3.
