# t = 10 on Spooky Town with R0559 - findings (Roadmap section 6 research; no release changed, nothing merged)

Model: Sonnet 5.5. Date 2026-11-15. Base of the study: `r0559-gate0` `b329a372` (line numbers below are its `src/machine/am_chipset.c`); unchanged machine `66f718b9` for comparison. Branch `research-t10` carries host-only counters (`t10_c[]` in `aud_tick` and the two write sites) and the harness `tools/research/t10/t10_counts.c` (adapted from R0559's `bus_trace_r0559.c`); the counters change no state (the state digests below equal the clean tree's).

## 1. What happens at t = 10

On the host (Kickstart 1.3 + `spooky_town_fixed.adf`, the machine as R0559 builds it), fields 314-392 (79 fields) of the 250-500 window are a state the other windows do not have:
all four audio channels are non-quiet (`q=00`), DMACON audio DMA on (`dm=028f/029f`), **AUDxPER = 1 on all four channels**, channel states alternating 2/3 (OUT_HI / OUT_LO) from line to line, 4 AUDx writes a line (`aw=4`). (`fields_250_700_counts.txt`, columns after `F n`: c0 calls, c1 all-quiet returns, c2 skipped, c3 evaluated, c4 evaluated with debt, c5 horizon 0 after evaluation, c6 horizon > 0, c7 evaluated in the slot window, c8 AUDx writes, c9 DMACON writes, c10/c11 horizon 0 because not-OUT / counter 0.)

Field census of 250-500: 63 quiet (all-quiet return), **79 of this per = 1 state**, 101 normal music (skip-dominant), 8 other.

## 2. The per-line counts that differ

| state | skipped clocks a field | evaluated clocks a field | horizon = 0 after the evaluation |
|---|---|---|---|
| music, fields 405-700 (typical) | about 67,600 | about 3,000-3,300 | 30-50 (rare) |
| **per = 1, fields 314-392** | **0** | **about 70,820 (every clock: 227 a line, 7 of them in the slot window)** | **every one of them** |

Per line (`lines_f320_f321.txt`): `skip=0 eval=227 h0=227 pay=0`. `aud_lazy_pay` is never paid with debt there (c4 = 0): the closed-form payment is not involved, as the brief said. Over the whole window: 5,959,653 evaluated, 6,846,410 skipped, 5,643,024 horizon-0 recomputations, 95 % of them in these 79 fields.

## 3. Cause (best explanation, with its limits)

With period 1 the counter is always 1, so the horizon `min(counter) - 1` is always 0 (`am_chipset.c:5979-5996`; R0481's fast path is also excluded at counter 1, `:5965`), and `aud_arc` runs for each of 4 channels every clock exactly as in the unchanged machine (`:5970`). R0559 skips nothing here, and **adds to every one of those 70,820 clocks** what the unchanged machine does not do: the `aud_lazy_pay` call (returns at once, debt 0, `:5912`), the slot-window test, and the second pass over the four channels that recomputes a horizon which is 0 again (`:5979-5996`). So in this state R0559 is the old work plus overhead, with nothing to save; everywhere else it saves.

Evidence it is the board's t = 10 (the board runs the same program; the match is on counts, not a proof of the same phase):
- 79 host fields in this state against `late=77` (R0559 F), 75 (R0559 + R0562 A) on the board; the S1 `tmaxf` is 337 (R0558) / 338 (R0559), inside host fields 314-392. Same field in both boots.
- S1 at t = 10 (R0558 -> R0559): mean O_P 82,768 -> 81,149; inst/line 144,423 -> 140,161; IPC 1.50 -> 1.45; L2D refill/line 118.7 -> 117.8; `nb` 45 -> 46; `tmax` 100,817 -> 106,510. Decomposition, assuming the window's 101 music fields save what the pure-music window t = 15 saves (7,522 cycles, 18,025 instructions a line) and the other fields are unchanged: the 79 per = 1 fields cost **about +4,500 cycles and +9,500 instructions a line more** with R0559 (about 20 cycles and 42 instructions per evaluated clock). With the 63/101/79 split as the host counts it (board split unverified). The `tmax` rise of 5,693 cycles is of the same size. A four-channel scan plus a call and test per clock is of that order of instructions; I did not count the board binary's instructions.
- The instruction count fell (a layout or I-cache cause would raise cycles with instructions equal or lower IPC; here IPC falls by 3 % while instructions fall 3 %, and L2 refills do not rise). Nothing in the S1 columns points to a cache effect. It is a mix: fewer instructions in the music fields, more in these.

## 4. What the host cannot see

Wall time (7 runs each, `flock`, load 0.5-0.7, median): fields 312-392: unchanged 0.230 s, R0559 0.219 s; fields 392-520: 0.458 vs 0.436 s. R0559 is **not slower on the host in the per = 1 fields**: the host core (arm64 VM, -O2/-O3) absorbs the extra scan; the board's Cortex-A72 at its pace does not. The deterministic count shows the work is added; its cost is only visible on the board, so the host cannot confirm the magnitude (and I did not build a board-compiler instruction counter).

## 5. Candidates, ranked

1. **(supported by counts and S1 arithmetic)** Per-clock overhead of the evaluated path in a state with horizon 0 permanently (period 1 on every channel, 79 fields). Confirm on the board: an S1-like image with `aud_tick`'s horizon pass compiled out for horizon-0 states (P1 below), or a per-line cycle bracket on `aud_tick` (R0562's probe); expect `tmax` at t = 10 to return to about 100-101 k.
2. Code-layout / I-cache of the F image: not supported (L2 refills and IPC as above); distinguishable by building R0559's image with `aud_tick`'s horizon pass identical but the function moved.
3. A host/board divergence in the state (the board's boot reaching the per = 1 phase differently): excluded in part by the equal late-field count; not excluded fully (no board dump of AUDxPER).

## 6. Proposed fix (not applied; a proposal)

**P1** (`p1_horizon_break.patch`): in the horizon loop, break as soon as `horizon == 0` (0 is the floor; the remaining channels cannot lower it). In this state the scan drops from four iterations to one. Equivalence: `aud_lazy_left` is 0 either way; the state digests over 2,500 fields of Spooky Town are equal to the clean R0559 tree (`state 84fea8b79a9c8328 stream 6751b87ee2ee0197`, both). It saves part of the overhead, not necessarily all (the `aud_lazy_pay` call and the window test remain). **P2** (larger, needs its own Gate): fold the horizon into the channel loop (one pass), or keep a flag "horizon is 0 by period <= 1" set at the AUDxPER write and cleared at the next AUDxPER/DMACON write, so the evaluated path in this state is the unchanged machine's code exactly. Either touches ADR-0041 A1's structure checks (`check_audio_lazy_structure.sh` counts `aud_tick` shape), so it is a release, not a patch. Neither was measured on the board.

## 7. Not established

- The board's instruction/cycle cost of the overhead (host binary differs; no board run possible here).
- Who performs the 4 AUDx writes a line (CPU, Copper or the audio DMA reload path) and what Spooky Town does there (a loader's audio trick or a music player's init): not traced.
- The unit of S1's `nb`/`tmax` intervals (lines or groups); the number of fields the board spends in each state (assumed equal to the host's).
- Whether t = 120's lateness (-7,478 us on R0559) has the same cause: not looked at (the host table is there to look: `fields_250_700_counts.txt` only reaches field 700).
