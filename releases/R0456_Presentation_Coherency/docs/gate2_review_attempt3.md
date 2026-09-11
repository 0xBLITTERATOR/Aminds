# R0456 — Gate 2 Architecture Review, attempt 3 (bounded verification pass): ADR-0052 Amendment A1, revision 3

- **Model:** Opus 5 (`claude-opus-5`), as the `gate-architecture-review`
  subagent (frontmatter `model: opus`).
  - Effort is not set by either settings file.
  - The Machine Timing override does not apply. No fallback was observed.
- **Date:** 2026-09-11.
- **Object:** revision 3 at `912de17e`:
  - `docs/adr/0052-real-time-governor.md:243-535`;
  - the release document, the four READMEs and `research_gate0.md`;
  - R0449's `gate4_target_boot1.md`;
  - the R0456 ledger row (`HISTORICAL_BOOT_MILESTONE_STATE.md:317`).
  - `git diff 1de63a2f 912de17e` touches no code, and nothing under
    `src/`, `include/` or `tools/`.
- **Scope:**
  - the disposition of each attempt-2 finding (B-2 a–b, N-1…N-5,
    M-1…M-16);
  - every passage revision 3 newly cites, each opened;
  - anything new.
- **Posture:** read-only on `main`. No commits, no branch switch. Only
  this file is written. No scratch files were needed.
- **Authority:** a recommendation to Francesco. The binding cost bar is
  deliberately his (A1.7) and is not judged here.

---

## VERDICT: **PASS WITH CONDITIONS** — one condition, apply before ratification; minors to apply or record

- **Every blocking finding of attempts 1 and 2 is disposed.** Every
  passage revision 3 newly cites carries its claim (§2).
- **The design stands.** The driver-level clean in `am_fb_rpi4_flip` now
  runs before any early return, keyed on its `parity` argument. The clear
  in `am_fb_rpi4_init` gives every stage a clean slate by construction.
- **The reading is pre-declared** with:
  - a validity rule, and a pinned baseline I reproduced bit for bit in
    attempt 2;
  - in-image attribution of the clean's share;
  - FIFO-starvation counters on a drawing stage;
  - the expected picture for each stage.

**The one condition — N-6, new.** A1.3 says the paced R-PO run "arms"
the `fifo_empty_drains` / `max_drain_gap_us` instrument already. In the
R-PO image it does not. The instrument is armed once, 1 s into the scale,
and nothing re-arms it before the R-PO paced run. That run's counters
therefore cover its start-up, which the instrument was designed to
exclude. This is a one-line fix at Gate 3, plus one sentence in the ADR.

## 1. Disposition of the attempt-2 findings

| # | Attempt-2 finding | Revision 3 | Disposition |
|---|---|---|---|
| B-2a | A1.4(c): R0440 "measured" a per-line clean | `:449-459`: (c)'s own reasons (the sink's draw path changes the pinned R-PO figures, per D6; it cleans in the non-presenting stages; its cost is unmeasured). R0440 stated as measuring its path "as a whole, as a regression", the per-line clean "only as a likely cause ('analysis, not measured')" | **DISPOSED.** Carries (§2) |
| B-2b | 0x3E9C0000 attributed to R0436 | `:271-277`: 2× allocation, first captured in R0444's log `:22`; R0436's single-height allocation read `0x3EADD000` (`validation_report.md:81`) | **DISPOSED.** Both carry (§2) |
| N-1 | fallback loses the per-field clean | `:320-328`: the clean runs first, before any early return, keyed on `parity` and never on `fb->back_parity`; the fallback cleans the one buffer and skips only the mailbox. The check clause covers both (`:476-480`) | **DISPOSED** |
| N-2 | audio reading; the rule asserted; 82 µs; the polled row | R-PO paced run: `fifo_empty_drains` = 0 and `max_drain_gap_us` < 144, printed (`:402-404`). The rule "designed to hold … read, not assumed" (`:342-346`). 82 µs qualified as a floor in `research_gate0.md:36`, release document `:83-86` and ledger `:317`. The polled row dispositioned (`:518-521`) | **DISPOSED**, except the arming claim. See **N-6** |
| N-3 | attribution across LTO layouts; boot 4 | In-image overhead delta, with `none` ±1 of 137 and busy+output ±1 of 129, else "not attributable" (`:390-398`). Boot 4 is preliminary and runs first if run (`:416-421`) | **DISPOSED.** M-a: R0452's −0.7 … −2.2 % are *host* figures (register `:238`); say so |
| N-4 | release document and READMEs on revision 1 | Release document Scope, OUT, Evidence and Gates rewritten (`:58-106`). Gate 4 defers to A1.3 "which is authoritative here". `specs/`, `src/`, `tests/host/` and `tests/target/` READMEs aligned | **DISPOSED.** M-b: the Status block (`:7-15`) still stops at "Revision 2 applies it" |
| N-5 | step-boundary bound | `:508-517`: one line in steady state (97 < 227); about 300 rows for a 68,241-CCK G3-F1 step; triggers tied to G3-F1's owners | **DISPOSED.** M-c: "It went unseen because that phase's screens are uniform" is an inference; say "likely" |
| M-1 | NC blocks only if nothing else of the ARM's | `:440-443` (§1.2.3; "Get VC memory" 0x00010006) | **DISPOSED** |
| M-2 | §28.3 blast radius | `gate4_target_boot1.md:43-46` annotated. The R0453 hits (frozen release document `:10-12`, ledger `:313`) not recorded | **PARTIAL.** M-d, record-only |
| M-3 | at-the-line rule | `:388-389` | **DISPOSED** |
| M-4 | what the datasheet states (A-v) | `:263-270`, two §1.2.3 quotations | **DISPOSED.** M-e on the alias sentence |
| M-5 | the dependency's observable | `:279-281`, `:503-507`: the printed allocate word plus an init check that the alias bits read 0b11 | **DISPOSED.** M-f: say what the check does when it fails |
| M-6 | on-screen expectations | `:405-415` | **DISPOSED** |
| M-7 | A1.4(b) trigger | `:446-448`: "attributed share above 0.02×" | **PARTIAL.** M-g: A1.6 `:501-502` still has "a later presentation measurement asking for it" |
| M-8 | header comments | `:481-483` | **DISPOSED** |
| M-9 | mutation pair | `:478-480` | **DISPOSED** |
| M-10 | range walked vs bytes written back | `:329-331` | **DISPOSED** |
| M-11 | G4T-F2 as D4(a) evidence | `:486-488` | **DISPOSED.** Carries (§2). Add the path |
| M-12 | "write-combining" | `:444-445` | **DISPOSED.** The (b) heading `:431` keeps the phrase; the clarification suffices |
| M-13 | Gate model record | `:251-253` | **DISPOSED.** M-h: "the main session" should name the model (rule 10) |
| M-14 | first field into the half on screen | `:332-338`: bounded; Gate 3 records the last flipped parity and `gov_prime` starts on the other half | **DISPOSED.** M-i on re-init |
| M-15 | clear's init-to-drain path | `:362-365` | **DISPOSED** |
| M-16 | host verify recompiles the driver | `:484-485` | **DISPOSED.** M-j: `:489` still says "the model and host `verify` are unchanged" two bullets later; reconcile |

## 2. Passages revision 3 newly cites, opened

| Citation | Opened | Carries? |
|---|---|---|
| "`0x3E9C0000` … first captured in `…/01-R0444_target.log:22`, and in every capture since" (`:273-275`) | `01-R0444_target.log:22`: `[R0436] … base=0x000000003E9C0000 pitch=3648 912x313@32bpp`. A repository sweep for `3E9C0000` finds only R0444's and later captures (R0446, R0447, R0449 01–03) plus R0456's own documents | **Yes** |
| "R0436's single-height allocation read `0x3EADD000` (`validation_report.md:81`)" (`:276-277`) | `R0436…/tests/host/validation_report.md:81`: "`mailbox init OK (attempt 1) base=0x3EADD000 pitch=3648`" | **Yes** |
| §1.2.3 quotations, "R0440's stored extract" (`:263-267`) | `R0440…/docs/sources/bcm2711_1.2.3_arm_physical_addresses.txt`: "The VideoCore section of the RAM is mapped in from 0x0_4000_0000 downwards" and "The bus addresses for RAM are set up to map onto the uncached bus address range on the VideoCore starting at 0x0_0000_0000" | **Yes**, verbatim |
| A1.4(c) on R0440/ADR-0048 (`:456-459`) | ADR-0048 Status `:18-34`: "the numbers are a REGRESSION … Likely cause (analysis, not measured): … a synchronous per-line `dc cvac` drain … and the engine then re-reads staging from DRAM" | **Yes** |
| "the firmware says the read-back 'may be the previous offset or 0 for unsupported'" (`:487-488`) | `R0440…/docs/sources/firmware_mailbox_property_interface.md:969`: "May be the previous offset or 0 for unsupported." | **Yes** (M-11: add the path) |
| "LTO re-lays out … `b8738ce7` rebuilt against `fb2f4d26`, and R0452's −0.7 … −2.2 %" (`:391-392`) | Attempt 2 §1 (the rebuild and symbol diff); register `:238` "busy_real −0.7 %, rulez −2.2 %" (host) | **Yes** (M-a: host) |
| "(the fallback printed as 'SINGLE-BUFFER FALLBACK')" (`:325`) | `main.c:1380` | **Yes** |
| "`[R0436] D4: … base=`, printed every boot" (`:504-505`) | `main.c:826-829` | **Yes** |
| "R0454's Gate 2 finding, unratified" (`:345-346`) | `R0454…/gate2_review_attempt1.md:598-645`; ADR-0056 still PROPOSED | **Yes** |
| Release document: "82 µs … a floor" (`:83-86`) | `03-…log:94`, `02-…log:94`; the scale attaches no display sink (`guest.c:573-575`) | **Yes** |

**No citation in revision 3 fails to carry its claim.**

## 3. New findings

### CONDITION

**N-6 — A1.3's "The paced run arms them already" (`:403-404`) is untrue in
the R-PO image.**
- **How the instrument is armed.** `gov_arm_instrument` zeroes
  `fifo_empty_drains` and `max_drain_gap` once, 1 s into a run, only while
  `g_gapo_armed` is 0 (`main.c:489-497`). Its comment reads "start-up
  gaps excluded".
- **Where `g_gapo_armed` is reset.** It is set to 0 only before the scale
  (`main.c:1160`) and in R0449's `ks_on_start` (`e263ef84:541`).
- **In the R-PO image,** the scale's run arms it and leaves it at 1. When
  the R-PO paced run calls `gov_field_paced` → `gov_arm_instrument`
  (`main.c:505`), the call is a no-op.
- **What the two counters then cover.** They hold only what
  `am_audio_rpi4_reset_counters` (`main.c:1403`) zeroed before
  `gov_prime` and the guest's init and load. So they cover the run from
  its very start:
  - `max_drain_gap` still skips the pre-loop time, because the reset
    zeroes `last_drain_t`;
  - `fifo_empty_drains` does not: its first drain can find the FIFO
    emptied during the machine's init and load (`am_audio_rpi4.c:313-316`).
- **Effect.** The pre-declared `fifo_empty_drains` = 0 can fail on start-up
  alone, not on the clean. Whether it does depends on whether that pre-loop
  interval exceeds the FIFO's depth, which I did not measure.
- **Repair.**
  - At Gate 3, set `g_gapo_armed = 0` before the R-PO paced run, as the
    scale and `ks_on_start` do, so both counters are cleared 1 s in.
  - Change A1.3 `:403-404` to "the print, and the re-arm before the paced
    run, are added at Gate 3".
  - Add the re-arm to the release document's Scope (`:70-71`) and
    `src/README.md:8-9`.

### MINOR (apply or record; none blocks)

- **M-a** `:392`: R0452's −0.7 … −2.2 % were measured on the host (register
  `:238`). Say so.
- **M-b** Release document Status (`:7-15`) stops at "Revision 2 applies
  it". Add attempt 2 and revision 3; the Gates section `:93-95` already
  has them.
- **M-c** `:514`: "It went unseen because that phase's screens are
  uniform" is an inference from Francesco's boot-3 report ("no colour
  flicker before the hand"). Say "likely".
- **M-d** B-1b's blast radius: record the R0453 hits (frozen release
  document `:10-12`, ledger `:313`) in the register or ledger. Note that
  R0453's release document also cites a literal criterion, "new acceptance
  criteria are required".
- **M-e** `:279`: "The bus word returned is the uncached alias
  (`0xFE9C0000`)" is not carried by the §1.2.3 quotations above it. They
  describe the 35-bit view "starting at 0x0_0000_0000".
  - The 0xC… window is the *legacy* view: §1.2.4, "Software accessing RAM
    using the DMA engines must use legacy addresses (between 0xC000_0000
    and 0xFFFF_FFFF)"; chapter 4, "the 1G uncached range
    C000_0000->ffff_ffff". Both are in R0440's stored extracts.
  - Cite those. Note, as ADR-0048 did, that they speak of the VideoCore's
    caches and the DMA engines, which is why the row stays a dependency.
- **M-f** `:279-281`: "an init check that the alias bits read 0b11 …, so
  it holds by construction". The check detects the condition; say what it
  does on failure (print and refuse the per-field present, or fall back).
  Otherwise it is an instrument, not a guarantee.
- **M-g** A1.6 `:501-502`: align A1.4(b)'s trigger with `:446-448` ("the
  clean's attributed share above 0.02×").
- **M-h** `:253` and release document `:98`: "Gate 3 runs on the main
  session". Name the model (rule 10).
- **M-i** `:337-338`: the recorded last-flipped parity must survive, or be
  re-established by, `am_fb_rpi4_init`. Re-allocation's effect on the
  scan-out offset is undocumented. One way is for init to set the offset
  explicitly after the clear, so the front half is known. The effect is at
  most one field, onto a cleared half.
- **M-j** A1.5 `:489` "The model and host `verify` are unchanged" against
  `:484-485`. Say "host `verify`'s content is unchanged".

## 4. Francesco's decisions (A1.7, unchanged, plus one carried from attempt 2)

1. **The binding cost bar, before boot 4 is read:**
   - (i) capacity ≥ 115 alone, with the overhead reported (recommended);
   - or (ii) both bars.
   - Carried from attempt 2: the same choice fixes how ADR-0056 (R0454,
     item 6, `0056:335`) reads D5. It reads capacity only today. One
     reading for both releases.
2. **What ships if the binding bar fails:** the clear only (recommended).
3. **C-PC1:** black for everything outside the model's output.
4. **Whether boot 4 runs,** as the preliminary dimensioning capture, first
   in the sitting (A1.3 `:416-421`).
5. **Ratification of the amendment,** once N-6 is applied.
