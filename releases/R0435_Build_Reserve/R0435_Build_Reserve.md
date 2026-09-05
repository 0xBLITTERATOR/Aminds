# R0435 — The build reserve: -O3 -mcpu=cortex-a72 -flto (RTF-2)

**Status:** **FROZEN (Gate 5), 2026-09-05.** The build reserve is spent:
`src/hal/rpi4/CMakeLists.txt` carries `-O3 -mcpu=cortex-a72 -flto`, the
three LTO-vacuous symbol checks are re-based (`tools/check_rpi4_boot_image.sh`),
`guest.c`'s configuration string is corrected. Cross build 14/14, host
`verify` 28,567/0 unchanged, `src/machine/` untouched. Target-validated
by Francesco's own captures (session 3 idle 2.11×, session 5 busy 1.30×,
golden byte-identical). No new ADR (build-configuration release; §30.11
record in `tests/host/validation_report.md`). The one-shot reserve is
now spent; the RTF-3-closure condition (`attribution.md` §12) stands. **Milestone:** Real-Time Fidelity Recovery, RTF-2.
**Vehicle:** build-configuration release (no `src/machine/` change, no
new ADR — the §30.11 record is the Gate 2 artifact; the decision to
spend the one-shot reserve is Francesco's, 2026-09-05). **Accepted by
Francesco 2026-09-05 with the RTF-3-closure condition** (Platform Output
measured before RTF-3 closes; if it erodes the machine below 1.25×,
RTF-3 closure suspends and E1's evaluation opens — `attribution.md`
§12). Gate 0 record: `docs/research_gate0.md`.

## Objective

Spend the R0374 §8 build reserve — adopt `-O3 -mcpu=cortex-a72 -flto`
for the bare-metal image — which the Real-Time Fidelity Research
measured recovers the busy machine from 0.81× to 1.30× on the reference
target, above the 1.25× criterion, with the R0375 golden byte-identical.

## Scope

IN: the flag change in `src/hal/rpi4/CMakeLists.txt`; the §30.11
reproducibility declaration (the flags, the A72 binding); the re-basing
of the three LTO-vacuous symbol checks in
`tools/check_rpi4_boot_image.sh`; `guest.c`'s build-configuration string;
the validation report recording the session-5 figures.

## Exclusions

Any `src/machine/` change; the host build and suites (they keep their
own flags); E1 and Platform Output (their own work); the RP2040 tree.

## Constraints

§30.11 (reproducibility), §6.5 (smallest correct change — HAL build and
one check script only), §34.8 (the re-based checks must not weaken the
guarantee), bit-exactness as the floor (the golden held at session 5).

## Expected behaviour

The cross build produces a `-O3 -mcpu=cortex-a72 -flto` `kernel8.img`;
its build-time checks read 14/14 (the three symbol checks re-based for
inlining); the embedded R0375 guest runs byte-identically; on the
target the busy machine runs at 1.30× (measured, session 5).

## Completion criteria

Gate 0 (complete); the flag change and the check re-basing; Gate 4 (the
cross build 14/14, host `verify` unchanged, the session-5 target figure
recorded as the bare-metal validation); Gate 5 freeze with the §30.11
record.

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-05, complete):** `docs/research_gate0.md`.
- **Gate 2:** a review of the §30.11 reproducibility record (no ADR).
- **Gate 3/4:** the flag change, the check re-basing, the cross build
  14/14, host `verify` unchanged; the target figure is session 5's
  (Francesco's capture), recorded in `tests/host/validation_report.md`.
- **Gate 4 (2026-09-05, complete):** cross build 14/14, host verify
  28,567/0, src/machine untouched; target figures are Francesco's
  session-3/5 captures. Report: `tests/host/validation_report.md`.
- **Gate 5 (2026-09-05):** FROZEN. State file updated (§3d, ledger,
  opener); the RTF-3-closure condition stands.
