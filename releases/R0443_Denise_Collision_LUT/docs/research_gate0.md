# R0443 (Denise collision LUT) — Gate 0 research record

**Status:** COMPLETE 2026-09-08. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. This release decides **no new Amiga
hardware behaviour**: the collision semantics (ADR-0039, and the R0433 window
rule) are ratified and **unchanged**. It replaces the *implementation* of
`den_collide` — a per-pixel branchy computation — with a precomputed lookup,
producing a **bit-identical CLXDAT every colour clock**. This is Q-DN-COST
(ADR-0047 D4 / ADR-0049 D6 — Lever B), opened to code under Francesco's
one-time recorded exception to D6's target-gate (2026-09-08). **Model in
force:** the session on Opus 4.8 (Gates 0/1); Gate 2 blind on Opus (a
performance restructure of ratified collision logic — rule-13).

## Why this release exists (the measured hotspot)

The host function-profile (`research/Host_Function_Profile/findings.md`) found
**`den_collide` (collision detection) is ~47-50% of the entire model run**, on
both the uniform busy guest and the representative `busy_real` — cross-checked
against the fully-inlined `am_chipset_tick` (68.8%/70.7%). It is the single
concentrated compute opportunity in the whole model. The PMU "Denise 42.6%" is,
in the main, this. (The target Image B/C of the single-session plan will
confirm the split on the A72; the exception lets the code proceed on the host
proxy meanwhile, because the lever is exact and host-verifiable — F-CL5.)

## What `den_collide` computes (the exact domain, `am_chipset.c:7310-7466`)

Per display period, **in-window only** (`if (!in_window) return;` — the R0433
convention C-CX1), it computes `hits` and does `chipset->clxdat |= hits`:

- **Inputs that vary per pixel:** `code` (6-bit BPU-masked planar code, 0-63)
  and `present` (8-bit sprite presence: even/odd of four sprite pairs).
- **Inputs stable between register writes:** `clxcon` (ENSP nibble at bit 12,
  ENBP 6 bits at bit 6, MVBP 6-bit match at mask 0x3F). `clxcon` is written
  ONLY at reset and on a register write (`am_chipset.c:1508`) — rare.
- **Output:** `hits`, up to 15 CLXDAT bits, then OR-accumulated into `clxdat`.

The computation is three stacked parts (all of it a pure function of
`(code, present, clxcon)`):
1. **Playfield presence** `cpf1`,`cpf2` from `code` vs `MVBP` over ENBP-enabled
   planes (the `i=1..6` loop; node0025's "disabled planes cannot prevent
   collisions" → both start true; C-CX8 per-playfield derivation).
2. **Sprite-group presence** `sp[0..3]` from `present` and ENSP (the `k=0..3`
   loop; C-CX7 "attachment plays no part").
3. **Combination → hits:** `PF1_PF2` iff `cpf1&&cpf2`; `PFx_SPk` iff `sp[k]`
   and the respective `cpfx`; the six `SPi_SPj` iff `sp[i]&&sp[j]`.

The `code==0 && present==0` fast path (R0433, three ops) is simply the
`(0,0)` case of that function.

## Findings

### F-CL1 — `hits = f(code, present)` for a fixed `clxcon` → a lookup

The whole of `hits` depends only on `(code, present, clxcon)`, with `clxcon`
rare-changing. So `hits` is a precomputable table, rebuilt only when `clxcon`
is written. Two exact forms (the ADR/spec pick one):
- **Flat:** `clx_hits[code<<8 | present]` — 64×256 = **16,384 × uint16 = 32 KB**,
  one indexed load per pixel; rebuilt (16,384 iters) on `clxcon` write.
- **Factored (smaller rebuild, ~1 KB):** `cpf_lut[code]` → 2 bits (depends on
  clxcon), `sp_lut[present]` → 4 bits (depends on clxcon), and a **constant**
  `hits_lut[cpf<<4 | sp]` → 15 bits (pure combination, clxcon-independent, built
  once). Per pixel: `hits = hits_lut[(cpf_lut[code]<<4) | sp_lut[present]]`.
  Rebuild on `clxcon` write touches only 64+256 = 320 entries.

Both are **exact and per-pixel** (no batching, no lookahead), so a mid-line CPU
read of CLXDAT ($00E, reads-and-clears) stays exact.

### F-CL2 — Zero fidelity exposure, exhaustively provable ON HOST

`clx_hits` is derived FROM the current `den_collide` logic, so byte-identical by
construction. It is **exhaustively host-testable**: for every `clxcon` field
combination that matters and every `(code, present)` in 64×256, assert
`LUT-path hits == current den_collide hits`. The full cross-product is small
(the meaningful clxcon bits are ENSP 4 + ENBP 6 + MVBP 6 = 16 bits, but MVBP
only matters on enabled planes; a complete sweep over ENSP×ENBP×MVBP×code×present
is bounded and runs on host in seconds). No sampling, no target needed for
correctness. (§7.3: fidelity untouched — nothing the collision result exposes
changes.)

### F-CL3 — The rebuild-on-`clxcon`-write guard (the one real risk)

If a guest rewrote `clxcon` every line (a Copper CLXCON list), a 16,384-entry
rebuild per line could offset the win. Mitigation: **lazy/dirty rebuild** — mark
a dirty flag on `clxcon` write, rebuild (or, factored, rebuild the two small
tables) on the next in-window `den_collide` if dirty. The factored form makes
the worst case cheap (320 entries). Frequency of `clxcon` writes is itself
measurable (a call-count on the write path); in practice it is set once.

### F-CL4 — What does NOT change

The collision SEMANTICS (ADR-0039; the window rule R0433; every convention
C-CX1..C-CX8, F-CX2..F-CX5); the value of CLXDAT at every CCK; `den_sprites`,
`den_colour`, `den_load`, the serialiser, the pixel pipeline; the display
output (collisions are invisible on screen anyway). Only `den_collide`'s
internal computation becomes table-driven. `sizeof(am_chipset_t)` grows by the
static table(s) — recorded (they are chipset state or file-static, no heap,
ADR-0016 C10).

### F-CL5 — Host-measurable win (why the target-gate is liftable here)

Unlike the display levers (R0439-R0442, whose cost is Pi-only), `den_collide`
is pure model code, so the LUT's speed-up is measured on host with the same
gprof method BEFORE any target boot. The target (single-session Image B/C) then
only confirms the A72 magnitude. This is what makes Francesco's one-time
exception to D6 sound: correctness is proven exhaustively on host, the win is
measured on host, and the lever cannot regress the output (it is exact) — the
target confirms magnitude, it is not a safety gate for this lever.

## Sources

- `src/machine/am_chipset.c` — `den_collide` (:7310-7466), the `clxcon` write
  (:1508), the `den_tick` call site (:7772 after the DENCOL wrap).
- `include/aminds/am_chipset.h` — CLXCON fields (:984-986), CLXDAT bits
  (:996-1010).
- `docs/adr/0039-*` (collision detection — this release amends its
  IMPLEMENTATION note, not its decisions); ADR-0047 D4 / ADR-0049 D6
  (Q-DN-COST, Lever B); the profiling findings (`research/Host_Function_Profile`,
  `research/Platform_Output_Cost`).
- Manifest §7.2 (the table derived from stated logic, not magic), §7.3
  (fidelity first — byte-identical), §6.5 (den_collide only), ADR-0016 C10
  (no heap).

## What Gate 1 decides (the ADR)

The table form (flat vs factored, F-CL1), the exhaustive host equivalence proof
(F-CL2), the rebuild guard (F-CL3), the bounds (F-CL4), the D6 one-time
exception's recording, and the acceptance: **host gprof shows `den_collide`
collapse with CLXDAT bit-identical (the golden), the shipped win confirmed on
the A72 in the batched target session.**
