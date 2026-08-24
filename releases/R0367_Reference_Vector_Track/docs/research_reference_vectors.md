# R0367 — Gate 0 Research: 68000 Reference Vectors

## F-V1 — The corpus that exists

**SingleStepTests/m68000** (`github.com/SingleStepTests/m68000`, `v1/`):
127 files, ~138 MB compressed, one per mnemonic-and-size, **~2,500 cases
each — on the order of 300,000 cases total**. TomHarte-style JSON,
distributed as `.json.bin` with the repository's own `decode.py`.

Provenance, from the repository's README: *"Generated using the
microcoded core in MAME"*, and *"STATUS: all of the tests except TAS
and TRAPV are verified as good."* It is therefore a **second
implementation's** answer, not the manual's — which is exactly the
independent opinion this project has never had.

Disclosed caveats, carried here so they are not rediscovered:
- **TAS** does not model the 5-cycle read-modify-write timing.
- **TRAPV** is flagged by the author as behaving oddly with the S bit.
- *"Any bugs that exist in MAME's microcoded M68000 emulator will exist
  here too."* This is a cross-check, not an oracle.

## F-V2 — What a case contains

```
name        "000 NOP 4e71"
length      4                      <- CLOCK PERIODS
initial /   d0-d7, a0-a6, usp, ssp, sr, pc,
final       prefetch[2], ram[[addr, byte], ...]
transactions  ['r', 4, 2, 911852, '.w', 12907, 1, 1]
```

Every field Aminds owns is present, and `length` is the same quantity
ADR-0014's `n` publishes.

## F-V3 — The vectors model a prefetch pipeline; Aminds does not

`prefetch` is two words of pipeline state, and the README states that
the recorded `pc` is MAME's `m_au`, *"next prefetch address ... +4 from
where the test starts executing"*. Verified on the NOP corpus: the
instruction word sits at `pc - 4`.

Aminds deliberately does not model prefetch — disclosed simplification
**S-1**, and the documented cause of the entire **X-P1…X-P16**
exception list. So:

- `pc` is comparable **with a constant −4 offset**, confirmed on 2,500
  cases (`final.pc − initial.pc == 2` for every NOP case).
- `prefetch` has no counterpart and is **not comparable**.
- `transactions` count reads that Aminds never performs, and vice
  versa. **This is the opportunity, not the obstacle**: the X-P list
  claims each documented figure exceeds the real one by a stated
  amount *because of* the fetch-ahead. The vectors contain the real
  fetch-ahead, so they can confirm or refute every X-P entry
  individually — something no internal test can do.

## F-V4 — The blocking finding: the historical map hides the vectors

The vectors place code and data anywhere in the address space. Aminds
models an Amiga 500: chip RAM is 512 KB of 16 MB, and everything else
reads `$0000` (ADR-0016 H-M1/H-M3). An opcode fetched from an unmapped
address returns `0x0000`, which is a legal `ORI.B` — so the model
executes a different instruction and disagrees for reasons that have
nothing to do with the CPU.

Measured on NOP's 2,500 cases:

| | agreement |
|---|---|
| all cases, historical map | registers 100%, sr 12%, pc 6%, cycles 6% |
| **only cases landing in chip RAM (74 of 2,500, 3.0%)** | **registers 100%, sr 100%, pc 100%, cycles 100%** |

**The CPU was never the disagreement.** Filtering to chip RAM is not a
viable strategy either — it keeps 3% of the corpus and biases it toward
low addresses.

## F-V5 — The resolution: flat memory through the `--wrap` lever

The harness must present the CPU with flat RAM, and this project
already has the mechanism: GNU ld `--wrap` interposition on the six
`am_memory_*` accessors, introduced by R0355's memfault harness,
test-local, invisible to `src/machine` (§15.7).

A vector harness that wraps the six accessors over a flat 16 MB array
gives the CPU exactly the memory the vectors assume, with **zero
changes to the machine model** and no new configuration in
`am_memory_t`. What it deliberately gives up is the bus-timing path —
which costs nothing here, because `length` is compared against the
value the handler **publishes** (ADR-0014), not against bus activity.

## F-V6 — What this track can and cannot settle

**Can:** every data and address register; every flag in `sr`; `pc`
modulo the −4 prefetch offset; final memory; and **the published cycle
count against a second implementation** — which is the first external
check the timing campaign of R0326–R0351 has ever had.

**Cannot:** prefetch pipeline state; the exact bus-transaction stream
(S-1); TAS's locked cycle (S-2, and the vectors' own caveat); and
anything where MAME itself is wrong — a disagreement is a question to
investigate against §4.3.1 Authorized Technical Ground Truth, never an
automatic verdict against Aminds.

## H-V1 — Hypothesis to be tested by the track itself

That the −4 `pc` offset is exactly constant across every mnemonic. It
is verified on NOP; instructions that write `pc` (branches, jumps,
returns, exception entries) may not preserve it, because their final
`pc` is a computed target rather than a prefetch address. **The first
harness release must measure this per mnemonic rather than assume it**,
and any mnemonic where it does not hold is a finding, not a bug to be
patched around.
