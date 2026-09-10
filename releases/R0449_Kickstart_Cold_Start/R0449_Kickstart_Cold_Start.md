# R0449 — Kickstart 1.3 cold start: the real System ROM executed from reset on the target, its first screen on the Pi's display

**Status:** **Gate 0 COMPLETE** (`docs/research_gate0.md` F-KS1–F-KS6,
repaired per Gate 2 attempt 1 C-8; `docs/gate0_hand_investigation.md`).
**Gate 1 COMPLETE 2026-09-10** (this document, scope and acceptance fixed
— Gate 2 attempt 1's C-7; ADR-0055 revision 2). **Gate 2:** attempt 1
(blind Opus) FAIL — B-1…B-3, C-1…C-8, m-1…m-7, all applied in ADR-0055
rev 2 and here (`docs/gate2_review_attempt1.md`); attempt 2 pending.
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
node00D3, node0110, node0111, node0112, node0117, node014A, node018F,
node01AA, node0135; the MC68000 PRM; the ROM's behaviour on the host
model as evidence (milestone rule 2).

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
   `tests/machine/test_disk_sense.c` (ADR-0055 D5's ten cases), the
   structural clause, the in-place annotations (ADR-0031 Context / D2 /
   D9, ADR-0022 D1 + `am_cia.h`'s field comment, D5).
2. **The ROM loading path (F-KS5 option A, decided):** a CMake cache
   variable `AMINDS_KICKSTART_ROM=<absolute path outside the tree>` in
   `src/hal/rpi4/CMakeLists.txt`. When set, configure time (a) checks the
   file is exactly 262,144 bytes and its sha256 is
   `ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53`
   (Kickstart 1.3 rev 34.5 — any other file is REFUSED with the reason;
   a different ROM is a different release's decision), and (b) generates
   `${CMAKE_BINARY_DIR}/kickstart_image.h` with `tools/embed_guest.py`'s
   shape (a `static const unsigned char k_kickstart_rom[262144]`), in the
   BUILD directory only — never under `src/`; `.gitignore` gains
   `kickstart_image.h` so no path can track it. When unset, the build is
   byte-identical to main's (asserted at Gate 4). **Milestone rule 1 by
   construction:** the bytes live in the build directory and in the
   staged image on Francesco's machine; L1-d's trigger (bytes about to
   leave the machine) is not reached by anything this release does.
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
4. **Diagnostics on the Pi UART, inside the R0447 rule:** (a) the CIA-A
   PA1 (power LED) transitions, (b) a status line every 5 s of Amiga
   time (frame, PC, DMACON, BPLCON0, COLOR00, the governor's paced
   ratio, `fifo_empty_drains`), (c) Paula TXD decoded at SERPER's rate
   (the R0417 decoder's logic, as the host instrument has it) printed
   per completed line. **The polled UART's TX-FIFO wait gets the audio
   drain as its wait hook** (`uart0_set_wait_hook`, the
   `am_fb_rpi4_set_wait_hook` shape of R0447): the UART wait is a wait
   the HAL owns, and C-AO-R1's companion rule ("the drain runs in every
   wait the HAL owns") then covers it — the polled-delivery residual's
   UART clause is discharged, not waived.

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
   diwstrt=0581`), and with R0450 merged the hand at frame ≈ 394 (the
   frame committed).
3. Both cross builds clean with warning sets identical to main's, in
   both configurations, WITHOUT the ROM variable: `kernel8.img`
   byte-identical to main's. WITH the variable: the image builds, is
   staged as `~/aminds-target-images/kernel8-r0449-kickstart.img` (size
   and sha recorded in this document; the image itself never pushed),
   and a file with a different sha is refused at configure time
   (asserted by a configure run against a copy with one byte changed,
   made and deleted in the scratchpad).

Target (Gate 4, Francesco's alone):
4. The scale plays clean (the standing first test).
5. The Kickstart stage: the runner's opening line (ROM size, sha
   prefix, reset SSP/PC) and the LED transition; ≥ 60 s of Amiga time
   paced at 1.00× (the status lines' ratio 100) with `throttled = 0x0`;
   no failing step.
6. **The hand screen on the Pi's display**, photographed by Francesco and
   scrutinised by him pixel-wise against the host frame before any claim
   (the standing rule for visual captures); its appearance time ≈ 8 s
   after the Kickstart stage starts (the host's frame 394), within the
   stage's status lines.
7. No audible artefact while the Kickstart stage prints (the UART hook).

## Gate plan

- **Gate 0 (complete):** `docs/research_gate0.md`, `docs/gate0_hand_investigation.md`.
- **Gate 1 (complete 2026-09-10):** this document; ADR-0055 rev 2.
- **Gate 2:** attempt 1 FAIL (applied); attempt 2 pending (blind Opus).
- **Ratification:** Francesco's — ADR-0055 (with D1's configuration
  statement) and R0450's ADR-0036 Amendment A1 together.
- **Gate 3 (Opus):** after R0450 is merged, on
  `release/r0449-kickstart-cold-start`.
- **Gate 4:** host criteria 1–3; the target session 4–7 (hand-off).
- **Gate 5:** `--no-ff` merge; register rows C-DK1, C-DK2 and D1's
  configuration; the polled-delivery residual's UART clause discharged.
