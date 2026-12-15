# R0449 — Kickstart 1.3 cold start: the real System ROM executed from reset on the target, its first screen on the Pi's display

> **SPLIT 2026-09-10 under Manifest §28.3** (Francesco: "perché non hai
> aperto una nuova release?" … "è fondamentale seguire Manifest"). This
> release bundled three changes that each require their own release: the
> disk sense lines (ADR-0055 — a validated machine behaviour changes, new
> specifications and tests, ADR-0031/0022 amended) → **R0452**; the UART
> wait hook (a Platform Output behaviour change with a new acceptance
> criterion) → **R0453**; and its own objective — the ROM loading path,
> the Kickstart runner and the target session — which **stays R0449**. The
> scope items 1 (the model) and 4's UART hook below are superseded by
> those two releases; the Gate 0–2 records in this folder remain the
> record for ADR-0055 (R0452 points here). R0449 now depends on R0450,
> R0452 and R0453 being merged first.


**Status: FROZEN 2026-09-11 (Gate 5).** Merged to `main` as `c31130ce`.

**The target acceptance, read across three sittings (Francesco):**
- **R0449's own session.** Boot 1 showed the hand, with stale streaks
  (G4T-F1, fixed by R0456). Boot 2's R-PO showed no regression (`none` 137
  ≥ 134).
- **R0456 boot 1.** The hand is clean on screen.
- **The final session, boot A**
  (`../R0454_Audio_DMA_Delivery/docs/gate4_target_bootA_final.md`):
  - acceptance 4: the scale is clean;
  - acceptance 5: the banner and the LED, ≥ 60 s at `ratio=100`,
    `throttled=0x0`, no failing step;
  - acceptance 6: the hand screen is clean, photographed;
  - acceptance 7: `fifo_empty_drains` is 0 on every line;
  - after R0458, the pre-hand screens are clean too, which met
    Francesco's freeze condition.

**After the merge:**
- `verify` exit 0;
- the default and Kickstart cross builds show the four known warnings;
- the boot-image check gives 16 PASS and 0 FAIL on both.

Nothing of the ROM is in the tree. It is read in place at configure
time, from a build directory outside every work tree.

The status below is the release's history as written.

**Earlier status (2026-09-11, R0455):**
- Gates 0–4 (host) are done on branch
  `release/r0449-kickstart-cold-start` (`e263ef84`: `docs/gate3_notes.md`,
  `docs/gate4_result.md`).
- The two target images are staged locally on Francesco's machine and are
  never pushed (L1-d).
- It **waits on Francesco's target session**: boot 1
  `kernel8-r0449-kickstart.img` (the scale, the hand, a photo, ≥ 60 s, the
  UART log), then boot 2 `kernel8-r0449-main-rpo.img` (R-PO `none` ≥ 134).
- Then Gate 5: merge, ADR history, register.

The status history below is kept as written.

**Status:** **Gate 0 COMPLETE** (`docs/research_gate0.md` F-KS1–F-KS6,
repaired per Gate 2 attempt 1 C-8; `docs/gate0_hand_investigation.md`).
**Gate 1 COMPLETE 2026-09-10** (this document, scope and acceptance fixed
— Gate 2 attempt 1's C-7; ADR-0055 revision 2). **Gate 2:** attempt 1
(blind Opus) FAIL — applied in ADR-0055 rev 2; attempt 2 (blind Opus)
FAIL — B-1 (sweeps listed from memory; node01AB unread), B-2 (a timing
citation), C-1…C-7, m-1…m-13 — applied in ADR-0055 rev 3 and in this
document (`docs/gate2_review_attempt1.md`, `…attempt2.md`); attempt 3
(blind Opus, closure-scoped) PASS WITH CONDITIONS — C-1…C-4, m-1…m-13
applied (`…attempt3.md`); **RATIFIED by Francesco 2026-09-10 ("ratifico"), D1's configuration included. Gate 3 (Opus) opens after R0450 merges.**
Ratification Francesco's — **together with R0450's ADR-0036 Amendment
A1, on which this release's visible outcome depends.** Opened with the
Historical Boot milestone by Francesco's instruction, 2026-09-10.
**Milestone:** Historical Boot (Roadmap v1.4, approved 2026-09-10).
**Design owners:** ADR-0055 (new — the disk sense lines, DF0 present and
empty), ADR-0031 (disk DMA, amended in place by ADR-0055), ADR-0022
(CIAs, idem), ADR-0016 (memory map, overlay — unchanged), ADR-0044/0052
(display path, governor — unchanged), ADR-0008 (HAL boundary — the ROM
loading path and the runner stay HAL-side), ADR-0046/C-AO-R1 (audio
delivery — the UART wait hook). **Model policy (decided at Gate 1, per
Gate 2 attempt 1 §8):** Gate 2 by `gate-architecture-review` (Opus);
**Gate 3 by `gate-new-mechanism-implementation` (Opus)**; Gate 4 main
session; no Fable escalation. **Ground truth:** AHRM node0171, node02E3,
node00D3, node00FB, node0110, node0111, node0112, node0114, node0117,
node014A, node018F, node01A9, node01AA, node01AB, node0135; the MC68000 PRM; the ROM's behaviour on the host
model as evidence (milestone rule 2).

## Findings recorded after the split (2026-09-10, from the stopped Gate 3's orientation) — decisions for R0449's own Gate 3

1. **No keyboard in the Kickstart runner.** `am_machine` has attach calls
   for display and audio only; binding the keyboard model to a running
   machine (CIA-A binding, tick, poll site, event delivery) is the Input
   milestone's R-e, not opened — a new capability under §28.3, not
   R0449's. The runner attaches display and audio only; the host
   evidence ran without a keyboard too, so the target sees what the host
   saw. Recorded as a scope correction of the Gate 1 text ("display,
   audio and keyboard sinks attached" → display and audio).
2. **Staging is allowed; pushing is not.** Staging the built image in
   `~/aminds-target-images/` keeps it on Francesco's machine (L1-d's
   trigger is ROM bytes about to LEAVE the machine); acceptance 3 stands;
   the Gate 3 brief's "do not copy it there" was over-cautious and is
   withdrawn.
3. **Fail-closed, refined:** `git rev-parse` returns 128 both outside any
   repository and on errors (e.g. "dubious ownership"), so the check first
   looks for a `.git` in any parent of the build directory: none → allowed
   (outside every work tree); one → `git check-ignore -q "<dir>/"` must
   return 0, anything else refused.
4. **`AMINDS_KICKSTART_ROM` with `AMINDS_ENGINE_PROFILE=ON` is refused at
   configure time** (the paced governor is compiled out of the profile
   image).
5. **The "no Kickstart symbols" check uses a banner string, not `nm`:**
   under `-flto` the runner may be inlined away, so the positive control
   could lack the symbol too; the check is the Kickstart stage's unique
   UART banner string present in the image built with the ROM and absent
   from the one built without it (both sides checked).

## Objective

The Raspberry Pi 4 executes Kickstart 1.3 rev 34.5 from reset under the
shipped governor, and the "insert Workbench" hand screen the ROM draws
reaches the Pi's display — demonstrated on the host model already
(`tests/host/ks13_gated_lineFix_fr700_hand.png`: ADR-0055 rev 2's gated
sense lines + R0450's LINE correction, frame ≈ 394 ≈ 7.9 s after reset,
four colours). On the target it is Francesco's capture that decides.

## Scope (fixed at Gate 1)

IN:
1. **The model — ADR-0055:** `am_chipset_disk_sense` (DF0 present and
   empty; derived from CIA-B PB3's pin at every CIA-A PRA read), the two
   public CIA entries `am_cia_port_b_pin` and `am_cia_port_a_input_bits`,
   the one call in `am_memory.c`'s CIA read dispatch,
   `tests/machine/test_disk_sense.c` (ADR-0055 D5's eleven cases), the
   structural clause, the in-place annotations (ADR-0031 Context / D2 /
   D9, ADR-0022 D1 + `am_cia.h`'s field comment, D5).
2. **The ROM loading path (F-KS5 option A, decided):** a CMake cache
   variable `AMINDS_KICKSTART_ROM=<absolute path outside the tree>` in
   `src/hal/rpi4/CMakeLists.txt`. When set, configure time (a) checks the
   file is exactly 262,144 bytes and its sha256 is
   `ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53`
   (Kickstart 1.3 rev 34.5 — any other file is REFUSED with the reason;
   a different ROM is a different release's decision), and (b) generates
   `${CMAKE_BINARY_DIR}/kickstart_image.h` (a `static const unsigned
   char k_kickstart_rom[262144]`) **with CMake's own `file(SHA256 …)` and
   `file(READ … HEX)`** — no new tool and no Python dependency in the
   cross configure (C-6: `tools/embed_guest.py` hard-codes the guest's
   name, comment and symbol). **Milestone rule 1, built, not claimed
   (C-6):** the Kickstart image is configured ONLY in the build directory
   `build-rpi4-kickstart/`; `.gitignore` names it and `kickstart_image.h`
   explicitly (added at Gate 1, in this commit); and the configure step
   REFUSES, with the reason, **before `kickstart_image.h` is written**,
   and **fails closed** (C-3): when `AMINDS_KICKSTART_ROM` is set, git is
   a configure-time dependency; git unavailable → refuse; `CMAKE_BINARY_DIR`
   inside a work tree and `git check-ignore -q "<dir>/"` (trailing slash)
   returning anything but 0 — 128 included → refuse; allowed only when git
   positively reports the directory ignored, or outside every work tree. The linked `.elf` and `kernel8.img` therefore
   exist only in an ignored directory and in the staged copy on
   Francesco's machine; L1-d's trigger (ROM bytes about to leave the
   machine) is not reached by anything this release does.
   > **[Superseded by ADR-0097, R0592, RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"); placed 2026-12-15.]** F-KS5 option A (the ROM embedded through `AMINDS_KICKSTART_ROM=<path>` and a generated `kickstart_image.h`) is replaced: no image embeds the ROM; the option is a boolean and the ROM is read from `/aminds/ROM/Kickstart_A500.ROM` on the card. The text above is history and is not rewritten.
3. **The runner:** `guest_run_kickstart` in `src/hal/rpi4/guest.c` —
   `am_memory_load_rom(k_kickstart_rom, 262144)`, reset, step under the
   paced governor (`gov_field_paced`, with the flip and the audio drain
   in the mailbox wait) with the display, audio and keyboard sinks
   attached, **no guest seed, no HOSTSTUB stop, no step cap** (the ROM
   runs until power-off); a failing step prints its PC and halts.
   `main.c`: when `AMINDS_KICKSTART_ROM` is set, the image runs the
   bring-up stages, the R0447 scale (the standing first test), then the
   Kickstart stage for ever — the R-PO measurement stages are compiled
   out of that image (they are in every other image).
4. **Diagnostics on the Pi UART:** (a) the CIA-A PA1 (power LED)
   transitions, (b) a status line every 5 s of Amiga time (frame, PC,
   DMACON, BPLCON0, COLOR00, the governor's paced ratio,
   `fifo_empty_drains`, `max_drain_gap_us`); (the Paula TXD decoder of revision 1 is DROPPED — C-5: no
   criterion needed it, and a per-step sampler costs pacing; G8 stays in
   the register with its owner). **The polled UART's TX-FIFO wait gets
   the audio drain as its wait hook** (`uart0_set_wait_hook`, the
   `am_fb_rpi4_set_wait_hook` shape of R0447). This REPLACES, for the
   Kickstart stage, R0447's practice "no UART inside a paced audio run"
   with the other half of the ratified rule — C-AO-R1's companion rule
   "every core wait feeds the FIFO" (C-4: the quotation is C-AO-R1's
   row, not the residual's). **Invariant, new:** the drain callback never
   prints (a print inside it would recurse through the hook);
   `am_audio_rpi4_drain` does not print today and a structural check
   pins it — HAL-side, so in the cross checks (a clause in
   `tools/check_rpi4_boot_image.sh`: no `uart0_` call inside
   `am_audio_rpi4.c`), run at every cross Gate 4 (m-7). Classified as Platform Output behaviour (Francesco's ADR-0046
   classification rule). The polled-delivery residual's trigger ("the
   first stage … that adds a core wait") FIRES with this release; its
   disposition: the UART TX wait is fed; the row stays open, owner
   unchanged (DMA delivery, its own ADR), for waits the HAL does not own
   and for the cost of polling.

OUT: the drive/ADF layer (release 2), mouse, autoconfig, RTC, serial
input, any Workbench-era work; H-6 (carried as R0451, F-KS6); the
blitter LINE correction (R0450 — a dependency, merged first).

## Acceptance (pre-declared at Gate 1)

Host (Gate 4):
1. `verify` green in both configurations (default and Release); the new
   suite and the structural clause in it; every golden and frozen guest
   bit-identical; `sizeof(am_machine_t)` unchanged.
2. The readiness instrument, UNMODIFIED, on the merged library: ADR-0055
   D6's GO (frame 500: `stopped=0 dsk_len=4000 bplcon0=0302
   diwstrt=0581 pra=FC`); with R0450 merged, the frame-400 status line
   shows `dmacon=03D0` and `color1=000`, and the last-frame PPM is the
   hand (committed as PNG). (The instrument prints status every 25
   frames and dumps only the first and last frames, so "frame ≈ 394" is
   the Gate 0 investigation's figure, not this criterion's — m-11.)
3. Both cross builds clean, warning sets identical to main's, in both
   configurations. **WITHOUT the ROM variable** (C-3 — byte identity is
   impossible: the image links the model sources this release changes):
   the `.elf` has no `k_kickstart_rom` and no `guest_run_kickstart`
   symbol (`nm`); the image differs from main's only through ADR-0055's
   model change and the UART hook, each named in the Gate 4 record; and
   **"every existing target stage is unchanged in behaviour" is a
   reasoned claim with named evidence (C-4 (a)):** ADR-0055's derivation
   changes a CIA-A PRA read only while CIA-B PB3 is an output driven low;
   host `verify`'s goldens and frozen guests — which include the target
   stages' guests — are bit-identical (acceptance 1); no existing stage's
   guest drives PB3 low (the Gate 4 record says how that was checked: a
   grep of the guests' sources for `$BFD100`/`$BFD300` writes and a host
   run of each with a PB3 watch). **WITH the variable:**
   the image builds in `build-rpi4-kickstart/`, passes
   `tools/check_rpi4_boot_image.sh` including its 1 MiB ceiling (≈ 528 KB
   + 256 KB), is staged as
   `~/aminds-target-images/kernel8-r0449-kickstart.img` (size and sha
   recorded here; never pushed); a configure with the variable into an
   UN-ignored scratch directory inside the work tree (a name not on the
   ignore list, deleted afterwards) is **refused, with the reason, and no
   header is written** (C-3); and a file with one byte changed is
   refused at configure time — the tampered copy made OUTSIDE every git
   work tree, at `/home/francesco/Amiga_ROM/.tamper-test.rom`, and
   deleted after the run (m-12).

Target (Gate 4, Francesco's alone):
4. The scale plays clean (the standing first test).
5. The Kickstart stage: the runner's opening line (ROM size, sha
   prefix, reset PC — the SSP/header words are NOT printed until
   Francesco rules on identification words, §3 of the state file, m-13)
   and the LED transition; ≥ 60 s of Amiga time
   paced at 1.00× (the status lines' ratio 100) with `throttled = 0x0`;
   no failing step.
6. **The hand screen on the Pi's display**, photographed by Francesco and
   scrutinised by him pixel-wise against the host frame before any claim
   (the standing rule for visual captures); its appearance ≈ 8 s after
   the Kickstart stage starts (informational, not a pass/fail band —
   m-8). **What a match proves (C-7):** that the
   Platform Output path (governor, framebuffer, flip) presents what the
   model computes. It does NOT prove the image historically correct —
   the target runs the same model. In particular the disk label's text,
   rotated 180° in the host frame while "V1.3" beside it is upright, is
   a register row with an owner (R0450's Gate 2: the ROM's blit programs
   are there to check against — a question, not a claim) and a second
   trigger: hardware evidence Francesco chooses to admit.
7. **AMENDED 2026-09-11, BEFORE ANY TARGET READING (G3-F1, the host Gate 4
   finding):** `fifo_empty_drains` does **not increase between the t=15 s
   status line and the last status line** (≥ t=60 s) — i.e. across the
   stretch where the ROM's display is on and every step is short (host:
   `max_step_cck` = 97 from t=15 s). `max_drain_gap_us` is informational
   (a running maximum since the stage start). **Why amended, and why now:**
   between ≈ 2 and 7 s after reset the model's Copper walks memory past its
   list (intuition's view with a NULL LOF list, COP2LC → `$276`) and holds
   the chip bus for up to 68,241 CCK (≈ 19 ms) inside ONE CPU step; no
   HAL drain can run inside a model step, so the FIFO empties there by
   construction — a wait the HAL does not own (the polled-delivery
   residual's own clause), predicted from the host, not a defect of R0449's
   own scope. The criterion as first written would fail for that reason
   alone and measure nothing R0449 changes; it is re-scoped to the stretch
   it can judge, recorded before the reading (condition-trigger
   discipline: a pre-declared number may be amended with its reason BEFORE
   the reading, never after). The guest makes no tone (AUD0–3EN clear;
   one DC step at ≈ 6.4 s, possibly one click on the jack).

## Gate plan

- **Gate 0 (complete):** `docs/research_gate0.md`, `docs/gate0_hand_investigation.md`.
- **Gate 1 (complete 2026-09-10):** this document; ADR-0055 rev 3.
- **Gate 2 (complete):** attempts 1 and 2 FAIL (applied); attempt 3 PASS
  WITH CONDITIONS (applied).
- **Ratification:** Francesco's — ADR-0055 (with D1's configuration
  statement) and R0450's ADR-0036 Amendment A1 together.
- **Gate 3 (Opus):** after R0450 is merged, on
  `release/r0449-kickstart-cold-start`.
- **Gate 4:** host criteria 1–3; the target session 4–7 (hand-off).
- **Gate 5:** `--no-ff` merge; the CLEAN ADR-0055 text (decisions,
  alternatives, consequences) with the Gate 2 attempt history moved to
  `docs/adr_history.md` (the standing rule; revision 3 still carries
  history markers); register rows C-DK1, C-DK2, SRC-DK1 and D1's
  configuration from PROPOSED to their final status; the polled-delivery
  residual's firing and disposition recorded (C-4).
- **The target session (scarcest-resource rule, m-10):** ONE session,
  ONE image (`kernel8-r0449-kickstart.img`, R0450 merged first). Run
  sheet: power on → the R0447 scale plays (listen; the standing first
  test) → the Kickstart stage starts (the UART opening line, the LED
  transition) → the hand appears ≈ 8 s later (photograph it) → let it
  run ≥ 60 s of Amiga time (status lines with ratio 100; `fifo_empty_drains`
  flat from the t=15 s line on — acceptance 7 as amended) → paste the whole UART.
  **Then ONE extra ordinary boot** of the main image built WITHOUT the
  ROM (the R-PO stage runs): the A72 real-time reading owed by R0450,
  R0452 and R0453 together — the `none` ratio on busy_real against the
  R0446 second reading's 135, pre-declared ≥ 134 = no regression
  (`../R0452_Disk_Sense_Lines/docs/gate5_timing.md`).
