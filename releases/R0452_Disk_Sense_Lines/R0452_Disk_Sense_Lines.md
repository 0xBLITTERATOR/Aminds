# R0452 — The internal drive, present and empty: the disk sense lines on CIA-A PA2–PA5 (ADR-0055)

> **Status, recorded 2026-09-11 by R0455 (Documentary Consistency):**
> **SHIPPED 2026-09-10** — merged to `main` (`4aa494d7`). `verify` was
> exact (+107 checks), 20 mutations were caught, and D6 was GO. The host
> timing note is `docs/gate5_timing.md`, the ADR history
> `docs/adr_history.md`, and the A72 reading rides on R0449's session.
> The "OPENED" line below is kept as written (§36.2).

**Status:** OPENED 2026-09-10 by splitting R0449 under Manifest §28.3 (a
validated machine behaviour changes, new specifications and acceptance
tests are required, and an architectural decision amends ADR-0031/ADR-0022
— each of which requires its own release). Francesco pointed at the
bundling ("perché non hai aperto una nuova release?" … "è fondamentale
seguire Manifest"). **Gates 0–2 were carried out under R0449 and are this
release's record:** Gate 0 `../R0449_Kickstart_Cold_Start/docs/research_gate0.md`
F-KS3 and `docs/gate0_hand_investigation.md` §4; Gate 1 = ADR-0055; Gate 2
= three blind Opus attempts (`../R0449_Kickstart_Cold_Start/docs/gate2_review_attempt1.md`,
`…attempt2.md`, `…attempt3.md`). **ADR-0055 RATIFIED by Francesco
2026-09-10, including D1's machine configuration (DF0 present and empty,
no external drives).** Gate 3 (Opus) was started on R0449's branch and is
moved here (the model commits, cherry-picked onto
`release/r0452-disk-sense-lines`). **Milestone:** Historical Boot.
**Model policy:** Gate 3 on Opus (decided at R0449's Gate 1, rule 13);
Gate 4 main session.

## Objective

The model answers Kickstart's disk probe as the reference A500 does with
an empty internal drive: with DF0 selected, CIA-A PA2 (DSKCHANGE*) reads 0
and PA3–PA5 read 1; with no drive selected the lines read their pull-ups
— derived from CIA-B PB3's pin before every CIA-A PRA read (ADR-0055 D2,
D3).

## Scope (ADR-0055 D3, D5)

IN: `am_cia_port_b_pin` and `am_cia_port_a_input_bits` (public CIA
entries); `am_chipset_disk_sense`; the one call in `am_memory.c`'s CIA read
dispatch; the header-comment annotations (`am_cia.h` `port_a_input`,
`am_cia_port_a_pin`); `tests/machine/test_disk_sense.c` (the eleven D5
cases) in `verify`; `tests/check_disk_sense_structure.sh` (the D5
structural clause over all of `src/`) in `verify`, mutation-verified.
OUT: the ROM loading path and runner (R0449); the UART wait hook (R0453);
the blitter (R0450); any drive/ADF layer (Historical Boot release 2).

## Acceptance (pre-declared, from ADR-0055 D5/D6 and R0449's criterion 1–2)

1. `verify` green in the default and Release configurations; the new
   suite and structural check in it; every golden and frozen guest
   bit-identical; `sizeof(am_machine_t)` unchanged.
2. The UNMODIFIED readiness instrument
   (`research/Historical_Boot_Readiness/tools/ks_dryrun.c`) on this
   release's library, 500 PAL frames: ADR-0055 D6's GO — `stopped=0
   dsk_len=4000 bplcon0=0302 diwstrt=0581 pra=FC` (outside `verify`; the
   log committed).
3. The C-4 evidence that no existing target stage's guest drives PB3 low
   (grep + host runs with a PB3 watch), recorded.
4. Both cross builds clean, warning sets identical to main's.
Host-only: no target session (the target sees it inside R0449's).

## Gate plan

- Gates 0–2: under R0449 (above). Ratified 2026-09-10.
- Gate 3: the model commits moved from R0449's branch; completed per the
  Gate 3 brief's Part 1 (`../R0449_Kickstart_Cold_Start/docs/gate3_brief.md`).
- Gate 4: `docs/gate4_result.md`. Gate 5: `--no-ff` merge; ADR-0055's
  clean text with its Gate 2 history moved to `docs/adr_history.md`;
  C-DK1, C-DK2, SRC-DK1 and D1's configuration to their final register
  status.
