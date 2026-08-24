# R0369 — MCL68 as a Standing Integration Instrument

**Status:** FROZEN — **Date:** 2026-08-25
**Model / effort:** Fable, effort Max (read from the settings in force).
**New ADR:** none — see `docs/README.md`.

## 1. Purpose

Francesco: *"ok includiamo MCL68 per le verifiche."* This release adopts
MicroCoreLabs' MCL68 opcode suite as a permanent part of `verify`.

Until R0367 every test in this repository shared an author with the code
it tested. R0367 added a second opinion — vectors generated from MAME.
This release adds a **third, and differently-shaped** one.

## 2. What it adds that the vectors structurally cannot

| | R0367 vectors | MCL68 |
|---|---|---|
| shape | 300,000 isolated single instructions | one 6,730-line program |
| oracle | MAME's microcoded core | the manual, cross-checked on Easy68K |
| independence | — | **independent of MAME** |
| cycle counts | yes | no |
| sequences, stack, subroutines | none | yes |
| exception vector table | not exercised | populated and used |
| committed | no (~138 MB) | **yes (61,480 bytes, MIT)** |

The oracles are genuinely uncorrelated: one is a second emulator's
behaviour, the other a human reading of Motorola's documentation. A
defect would have to fool both independently to survive.

MCL68 is blind to timing, which is precisely the column the vectors
supply. The two instruments are complementary by construction, and
neither replaces the other.

## 3. Honest calibration, recorded rather than discovered later

MCL68's own author, having passed this suite, later used the Tom Harte
vectors to find subtle errors it had missed. **Passing MCL68 is a weaker
per-instruction statement than passing the vectors.** That is why this
project runs both, on different axes, and why this release does not
present MCL68 as a stronger instrument than it is.

Neither oracle is an Authorized Technical Ground Truth source (§4.3.1),
and R0367's specification **S-6 governs both**: a disagreement is a
question, not a verdict.

## 4. Why this one is vendored when the vectors are not

R0367 deliberately does not commit its corpus: ~138 MB of third-party
data with its own upstream and version. This binary is **61,480 bytes**,
MIT-licensed, and unchanged since 2020. Vendoring it costs nothing,
keeps `verify` runnable from a clean checkout with no network, and pins
the exact artefact every recorded result here was measured against.
Licence and provenance: `tests/mcl68/PROVENANCE.md`.

## 5. Flat memory, and why

The suite writes to `$000F0100` to exercise absolute long addressing —
outside this machine's 512 KB of chip RAM. On the ratified map it
therefore stops after **181 instructions**, which is R0367's finding
F-V4 recurring: a map artefact, not a CPU defect. Verified directly,
not assumed — the storage sextet returns a non-OK status for that
address.

The runner therefore interposes the six `am_memory_*` accessors onto a
flat array through GNU ld `--wrap`, reusing R0355's lever and R0367's
`vecmem`. **Nothing under `src/` knows this harness exists** (§15.7),
and the machine's own address map keeps its own suites and its own
authority (ADR-0016).

Enlarging chip RAM to reach `$0F0100` was **not** considered an option:
the 1 MB Fat Agnus was deliberately rejected in Francesco's ratified
machine configuration, because 1.3-era software assumes 512 KB.

## 6. The ratchet — how an incomplete instrument still guards

This CPU does not yet pass the whole suite. Keeping the instrument out
of `verify` until it did would leave every intervening fix unguarded,
so the runner instead asserts a **frontier**: the suite must reach at
least `MCL68_EXPECTED_MIN_STEPS` instructions.

- Reaching **fewer** is a regression, and fails the build.
- Reaching **more** is progress; the release that achieves it raises
  the constant.
- Reaching `SIMHALT` is the full pass, reported as such.

**The frontier only ever moves forward.** The current value, **334,880**,
is the ABCD failure this release inherits from R0368.

The runner is loud about this being a known, open state rather than
quietly green: the failure is printed with its name every run.

## 7. Diagnosis: failures name themselves

MCL68 signals failure by branching to itself, which locates a failure
but does not name it. `tools/mcl68_sites.py` reads the suite's **own
assembler listing** and generates `tests/mcl68/assertion_sites.h`,
mapping all **1,106** self-loop addresses to the assertion that owns
them, prefixed by the opcode section.

A failure therefore reports `ABCD: after ABCD_NO_C2` rather than
`pc=0x002D86`. The header is generated, never hand-written, so it cannot
drift from the binary it describes.

## 8. Verification

- `cmake --build build --target verify` — **25,415 PASS, zero FAIL**,
  MCL68 included.
- Release configuration: builds and runs clean, zero warnings.
- `git diff` on `src/` and `include/`: **empty**. This release adds an
  instrument; it changes no behaviour.

## 9. Registered, not chased

The suite's current finding — ABCD's exhaustive test, where the carry
count is exact and the sum of results is not — is R0370's subject.
