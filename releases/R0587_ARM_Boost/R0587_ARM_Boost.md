# R0587 — ARM Boost (arm_boost=1 in the shipped config.txt)

**Status (2026-12-13): RATIFIED (his four "a", `docs/gate1/risposte_ratifica.txt`: ADR-0049 A1, three register rows, the sitting already made counts as the row, the specification revision 3 as written); Gate 3 on Sonnet 5.5 DONE (tests first and fail-first, then the implementation, then the host evidence: `docs/gate3_record.txt`, `docs/gate3/run_sheet_it.txt`); Gate 4 is by script (`tests/target/check_boost_delivery_r0587.sh`), no new sitting (his Q3 "a"); Gate 5, the freeze, is next.** Branch `r0587-gate0` from main `fed1f654`.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), as R0584 and R0585 opened "under this register": a host-platform correction beside the milestone's board work, no Reference change. Opened on his
answer of 2026-12-13, verbatim: *"a: Sì, release prima di R0586 (Recommended)"* (`docs/gate0/risposte.txt`), after the research `lead-20ms` (branch `research-lead-20ms`, `docs/research/lead_20ms/`) and its board
sitting (`logs/r0585_f_spooky_boost.log`).

## Model

- **The model actually in force: Sonnet 5.5** (`claude-sonnet-5-5`, stated by the session; this repository's `.claude/settings.json` carries no model key). Commits carry the trailer the opening brief gave,
  "Co-Authored-By: Claude Opus 5.5", which names the model family the brief chose, not the model that ran; the run was Sonnet.
- **Gate 2 ran on Sonnet 5.5 too** (the main-session model, rule 13), and was NOT blind to Gate 0's conclusions (the brief had the reviewer read the record); the value of a blind read was met by its independent
  re-derivations from code (the readers of the chain, the kernel's independence from `config.txt`, the pwm margin). The review's findings were applied by a Sonnet session; the trailer "Claude Opus 5.5" names the brief's model, not the one that ran.
- **Escalation decided once (rule 13): none.** One configuration line of the host platform; no new architecture, no CPU state, no mechanism; the Frozen Reference is not touched. His option text: "Gate su Sonnet".

## What opens it

R0586 (the 68000 prefetch queue) failed rule L on the board at 1.5 GHz (t=120 -12,739 us). The lead research found that `config.txt` holds the ARM at 1.5 GHz (`force_turbo=1`) and no `arm_boost` line; his Pi 4B
Rev. 1.5 honoured `arm_boost=1`: 1.8 GHz, throttled 0, rule L 77/77, the worst window from +7 to +3,105 us, picture and sound normal. He chose to ship it, in a release of its own, before R0586.

## Scope

**One line** in `src/hal/rpi4/config.txt` (`arm_boost=1`, after `force_turbo=1`, with its comment and the header sentence), plus what keeps the verify true: the declared layer (twenty-sixth, copied also by the two mutation runners) and the amendment of
`check_config_r0581.sh` (a step 0 that reverse-applies R0587's pinned patch, then C1-C6 unchanged; an added line fails C5, and the new header sentence fails C4). **Out, named:** `arm_freq`, `over_voltage*`, a fan, any source edit (the 1.5 GHz conversions and comments are recorded, R-BOOST-CYC), R0586's work.

## What Gate 0 found (`docs/gate0_research.txt`)

- **Number:** R0587 is the next free id (no ref carries it). **Source:** Raspberry Pi's own config.txt documentation, paraphrased and marked "[documentation, summarised]" (the sentences were not verified by exact match: a verification fetch returned a bot-challenge page; `docs/gate0_research.txt` note N1); it is not in the Authorized Technical Ground Truth and need not be: this is host
  configuration, not Amiga behaviour. The page's warranty text and the `force_turbo` entry were not read (stated, not claimed). **[Fixed 2026-12-13, not worked around (question check, new item): the sentences match Raspberry Pi's documentation SOURCE byte for byte at commit `20d5b6f5` (`documentation/asciidoc/computers/config_txt/common.adoc:45,49,51` and `overclocking.adoc:9,60`; raw files read into `/home/francesco/aminds-build/tmp/r0587_rpidoc/` with `python3 -I`, never executed); the file's comment now quotes them with that pin (spec AB-1.2), including the `force_turbo` entry's warranty-bit sentence.]**
- **What depends on the ARM clock:** the `pmu cyc` figures and every cycle-to-time conversion at 1.5 GHz (one diagnostic under `AM_ENGINE_PROFILE`, comments, older records); the two `pwm_delay` loops count
  iterations and shorten by 1.2 (at least 4.5 times the 74 ns required on a pessimistic bound, about 14 times realistically: Gate 2's computation, [inferred], note N3; the sitting's audio was normal); the PMU
  counters' wrap period (1.33 s -> 1.11 s, about 65 times the 17 ms polling gap: no hazard) and ADR-0072's 1.5 GHz figures. **What does not:** Amiga time (CNTFRQ), rule L (microseconds), the Oracle, the Reference, the UART, EMMC2, USB
  (timer-based), `check_cck_structure.sh` (static).
- **What reads `config.txt`:** `check_config_r0581.sh` (in the verify; any added line fails its C5, and C4 fails because R0587 itself rewrites the header sentence), `tests/check_smp_barrier.sh` B12 through `tests/r0542_frozen_view.py` (needs a layer), and the two mutation runners
  `mutate_smp_bar.sh` (R0536) and `mutate_default_flip.sh` (R0543), whose copy lists need R0587's declared directory, the image
  build scripts (copy the file from the built commit: follow it by construction).
- **The kernel does not embed `config.txt`** and carries no commit id outside hash images, so the shipped image's kernel bytes stay `685a583b…`; the delivery is the same bytes with a new config.
- **The sitting evidence** (`docs/gate0_research.txt` 5.2): the made sitting's kernel bytes are the sat F image's (`d4d2844f…`), its option lines equal the release's plus the one line (diff run); it does not cover the
  release's own file text or a run from the release's commit. Put to him as Q3, with what it does not cover: the shipped Workbench 1.3 image at 1.8 GHz (no run of it at 1.8 GHz is planned anywhere unless Q3 adds a row), USB input events (the hub, the receiver, the pad and the keyboard were enumerated at 1.8 GHz and the pad polled all run, 47,058 reports; no keyboard or pointer report, no pad state change: nothing was used), a long session, the delivered file on a card.

## ADRs touched

| ADR | amendment | what | row |
|---|---|---|---|
| 0049 (display 16-bpp; D7 the §4.5.1 ladder) | **A1 (proposed; or a new ADR, Q1)** | the clock rung opened by his decision (not by D7's trigger), in the supported form `arm_boost=1` |
| 0078 (D7.2 / R-FLIP-DECL) | one-line annotation (as R0583), placed with A1 | the twenty-sixth layer is a fire of it | R-ARM-BOOST-REV, R-ARM-BOOST-THERM, R-BOOST-CYC (proposed) |

## Authority

Manifest v2.2 → this document → the ratified amendment → `specs/spec.md` → the tests → the implementation (§11.1). The Manifest is unchanged (§4.5.1 classes real-time execution as Historical Fidelity; §17.2: the host
clock does not define Amiga time; §30.11 reproducibility is the cost declared in R-ARM-BOOST-REV).

## Dependencies

- **Base:** main `fed1f654`. **R0587 integrates before R0586** (his answer; release numbers are one sequence, integration serial, rule 4). **R0586** (branch `r0586-gate0`, Gate 3 reopened on Opus) does not edit
  `config.txt`; it edits `tests/r0542_frozen_view.py`, `tests/check_smp_barrier.sh` and `CMakeLists.txt` as R0587 will, so it rebases mechanically renumbers its frozen-view layer to the twenty-seventh and adds its declared directory to `mutate_smp_bar.sh` and `mutate_default_flip.sh`. After the
  rebase R0586 must: build its images from the rebased commit (their `config.txt` then carries the line; the kernel bytes do not depend on it); read rule L on the boosted machine and say so; compare against the boost
  capture, not R0585's 1.5 GHz capture. The boost's measured gain would put R0586's failed t=120 at about -9,757 us (needs about +4.8 ms of recovery instead of +7.7) and t=10 at about -3,424 us (passes): an estimate.
  A rule L PASS on the boosted machine is not a PASS at 1.5 GHz; this is his option a, recorded here.
- **Not on record:** a run of the shipped image (Workbench 1.3) at 1.8 GHz. *[Fixed 2026-12-13, not worked around (question check item 1): this said "R0586's board run is the first"; R0586's sitting rows are an F Spooky image and an H King's Quest I image, and its Workbench image is "NOT a sitting row" (its `build_r0586_images.sh`). R0586's F row will be the first rule L from a release commit on the boosted machine, with the shipped configuration and another diskette; the Workbench image stays uncovered unless Q3's row c is chosen.]*
- **Rollback:** delete the line or `arm_boost=0` (no rebuild); the card folder `kernel8-r0585-shipped` (same kernel bytes, 1.5 GHz).
- No other release is open besides R0586.

## Specifications, tests, sitting

`specs/spec.md` (AB-1..AB-7); host tests T-AB1..T-AB4 fail-first (`specs/spec.md` §4; T-AB1 with the full-line anchor and fourteen mutants; T-AB4 is the reader flag `--expect-boost`, which **R0586's Gate 4 invokes**: R0586's spec is amended at its rebase); the sitting by his Q3 (`docs/gate0_research.txt` §5). Bare-Metal Target Validation is Francesco's alone: Gate 4 stops and hands off.

## Files

`docs/gate0/risposte.txt` (his words), `docs/gate0_research.txt` (Gate 0), `docs/gate1/adr_amendments.txt`, `docs/gate1/ratification_questions.txt`, `docs/gate1/register_row.txt`, `specs/spec.md`, `docs/gate2/review.txt` and `docs/gate2/applied.txt`.
