# R0528 Gate 0 research record — presentation

Model in force for this step: **Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default). Research only: no edit to `src/`, `include/`, `tools/`, `tests/`, `docs/adr/`, `reference/`, `golden/`, the Manifest or the Roadmap; nothing committed. The prototypes ran in **scratch trees outside the repository** (`/home/francesco/scratch_r0528/{base,proto,proto2}`, each a `git archive HEAD`), and their patches, scripts and results are kept in `docs/gate0_scratch/` (X1–X8). Logs: `logs/r0528_*`. Tree: HEAD `f51af04c`; `src/`, `include/`, `tools/` are R0530's `3ebcf283` (`git diff --stat 3ebcf283 HEAD -- src include tools` is empty). The Kickstart ROM and the ADFs were used **in place, by path**, and never printed or copied.

**Revision 2, 2026-10-06 — corrections in place.** Blind Gate 2 attempt 1 found that this record's claims about the board's picture rested on evidence that could not carry them (X4's harness did not run D8's wiring). Each affected statement below is **kept as written and followed by a marked correction** (`[CORRECTED in revision 2 …]`): S0 (5) and (6), S3.4, S5.2, S9 (2) and (the last bullet). The measurements that replace the claim are X10 (the wrap-spanning census on HEAD), X11 (the three wirings' picture chains, row by row) and X12 (the clock carried in the log): `docs/gate0_scratch/x10_wrapspan_head.txt`, `x11_pict_forms.txt`, logs `logs/r0528_rev2_*`.

Every `file:line` below was opened in this session against the tree named above; quotations are exact. Inferences are marked **[inferred]**. The two disciplines of `GATE0_RESEARCH_PROTOCOL.md` are transposed as R0523 did (its S0): a **complete sweep of every reader and caller, never filtered by presumed relevance, with a disposition per hit**; and **the authority of each source weighed** (Manifest and ratified ADR over code comment; the code over an ADR's line citation).

## S0 — Result in nine lines

1. **Presentation is two sinks called from three places inside the bus's clock** (S1.1): `am_bus.c:1383, 1386, 1485` are the only invocations of `on_line`, `on_frame`, `on_sample` in `src/`, `include/` and `tools/`. Everything the sinks do is host work; neither sink file reads machine state (S1.3).
2. **The board's one read of machine state by presentation is `timing.lace`/`timing.lof`** (`main.c:1252-1253`, the only such read outside `src/machine`) plus the governor's clock read (`main.c:1286, 1305, 1317`); both are barrier state (a) read at the boundary. The LED, the status line, `gen=` and `refused` are **instruments** of the driver, not presentation (S4).
3. **A queue is unavoidable, and the 2-slot ring cannot be it.** A single step closes up to **229 lines** (*State of the Art*): in 26.7 % of that title's rows (1,067,885 of 3,993,600) the row is pushed behind another not yet consumed (X1). Consuming rows at the step boundary therefore needs a **copy** into a hand-off of depth ≥ 229 — R0526's Alternative 2 handed exactly this to R0528 (`0066:368`).
4. **The minimal design keeps every machine delivery point where it is** and changes only their *target*: from a sink call to an append into a caller-owned presentation log; the sinks are called by a drain at the step boundary, outside `enter_one_cck`. No Denise or Paula ring, record, hash or barrier moves.
5. **Prototype, three titles at full length: rows, raw audio, complete barrier files with groups and manifests are byte-identical to HEAD** (X2), the board's hosted picture is identical **flip by flip** (X4), and the detached design reproduces the Reference at ε = 0 on a RESET-executing guest, including **case (a)** fields (X5, X6). **[CORRECTED in revision 2, 2026-10-06 (Gate 2 attempt 1, B1): the picture is identical flip by flip **only for the wiring X4 ran** (the field work after the drain, once per step, with the last marker's parity — "Form H" of ADR-0072 D8), which reproduces HEAD by construction. For D8 as drafted (the field work inside `on_frame`, "Form C") it is **not**: on *State of the Art* 1,029 of 12,800 flips differ from HEAD's (chain `6eae654487e52c53` against `4be2baf2c4716c47`); *Capricorn One* and *Workbench 1.3* are equal under both (X11).**]**
6. **R-0069-STAMP closes by a flag** (the row of a line in which a `RESET` instruction executed), **R-PA5 closes by contract** (no sink runs inside a step; a reset from a callback is refused), **C-0069-FLD is restated at the right layer** (not closed): the field work follows the sink's own `on_frame`. **[CORRECTED in revision 2, 2026-10-06 (Gate 2 attempt 1, B1): "C-0069-FLD is restated at the right layer: the field work follows the sink's own `on_frame`" is **Form C's** statement; under Form H the board keeps the HAL's FIELD hook and C-0069-FLD stands as ratified (ADR-0072 D8, Question 7).**]**
7. **A new ADR (ADR-0072) is owed**, not amendments (S6): it changes the sink contract, withdraws a ratified admission (ADR-0067 D3 (iv)) and adds a published structure with a capacity.
8. **A board sitting is owed**, small and batchable with R0530's write-then-reboot repeat (S7). Cost on the host 0–0.9 % within noise; on the board **[inferred]** 0.5–1.4 %, to be measured against R-DN6.
9. **Six questions are Francesco's** (S8); none blocks Gate 1.

## S1 — Inventory: where presentation observes the machine, and when

### S1.1 The sweep of sink invocations (completeness)

`LC_ALL=C grep -rnE -- '->(on_line|on_frame|on_sample)[[:space:]]*\(' src include tools` with comment lines excluded (`logs/r0528_sweeps.log`): **three hits, all in `src/machine/am_bus.c`**.

| site | what | called from | disposition |
|---|---|---|---|
| `am_bus.c:1383` | `bus->display->on_line(ctx, &line)` | `am_bus_deliver_rows`, itself called at the hpos-0 hook (`am_bus.c:207`), at `am_machine_step`'s end (`am_machine.c:340`), in `am_bus_den_wait` (`am_bus.c:1321`) and at the deferred schedule's boundary (`am_machine.c:1301`) | **F1: a sink call inside the bus's clock** |
| `am_bus.c:1386` | `bus->display->on_frame(ctx)`, guarded by `deliver && timing->vpos == 0u && timing->hpos == 0u` | same | F1; the guard reads the live beam |
| `am_bus.c:1485` | `bus->audio->on_sample(ctx, left, right)` | `am_bus_deliver_samples`: the hook (`am_bus.c:204`), the end of every step (`am_machine.c:327` → `am_bus_paula_sync`), reset's end (`am_machine.c:258`), the sink's attach and detach (`am_bus.c:906-910`) | F1 |

The order inside the clock is pinned by `check_bus_discipline.sh:437-439` (`… am_bus_deliver_samples( am_bus_deliver_rows( …`). The delivery points are the Oracle's field partition: ADR-0067 Context fact 3 says it exactly — the exporter "partitions samples into fields by step boundary … Every sample delivered during the step that contains the field wrap belongs to the closing field" (`0067:27-32`).

### S1.2 The sweep of lace/lof readers

`timing\.(lace|lof)|timing->(lace|lof)` over `src/hal`, `tools`, `include`: **two lines**, `main.c:1252` and `:1253` (`gov_present_gated`). The sink's own `fb->lace`/`fb->field_parity` are written only by `am_fb_rpi4_set_field` (`am_fb_rpi4.c:717-723`) and read at `:620` and `:640`.

### S1.3 What the two sinks read

`am_fb_rpi4.c` and `am_audio_rpi4.c` name no `am_machine`, `am_timing`, `am_chipset`, `am_bus` or `g_machine` (sweep C, empty). `fb_on_line` (`am_fb_rpi4.c:595`) reads the row, `fb->lace`, `fb->field_parity`, the framebuffer geometry; `audio_on_sample` (`am_audio_rpi4.c:423`) writes the ring's `head`; the elastic controller (`:768`) reads the queue fill. **Both sinks pass L1** (R0523 S3) without a single machine read; what the audit finds is the **mechanism around them** (F1), their field hand-off (F11) and the board's field work (F12).

### S1.4 The exporter (host driver)

| what | where | when | classification |
|---|---|---|---|
| `on_line` hashes `(vpos, units, colour[units])` per row and keeps the PPM rows | `refexport.c:142-164` (`vpos` from the row at `:143`) | called by the bus inside the clock | presentation proper; reads only its argument |
| `on_frame` sets `field_done` | `refexport.c:166` | inside the clock, at the wrap | presentation proper |
| `on_sample` hashes `(left, right)` and counts | `refexport.c` (`on_sample_raw`) | inside the clock and at every step end | presentation proper |
| the F line is written and the hashes reset | `refexport.c:507-` (`if (s->field_done)`), after `am_machine_line_advance` (`:501`) | **the step boundary** after the step that wrapped | the field partition; machine-facing duty of the driver |
| the event predicate and the `E` line read `timing.vpos`, `timing.cck` | `refexport.c` (events block) | at the boundary | the barrier's machine-facing step (§17.3), allowed |

Nothing the exporter's presentation does falls outside (a)–(d) by **content**. What falls outside is **where it runs** (F1) and, for R-0069-STAMP, one datum it cannot see (S5.3).

### S1.5 The board (Kickstart image)

| what | where | when | classification |
|---|---|---|---|
| the display sink draws rows into the back buffer | `fb_on_line`, `am_fb_rpi4.c:595` | inside the clock (hook), every line | presentation proper |
| the audio sink fills the ring | `audio_on_sample`, `am_audio_rpi4.c:423` | inside the clock | presentation proper |
| field parity to the sink | `gov_present_gated` reads `m->timing.lace`, `m->timing.lof` (`main.c:1252-1253`) and calls `am_fb_rpi4_set_field(&g_fb, lace, lof)` (`:1255`) | in `ks_field` after the step that wrapped (`main.c:2486` → `gov_field_paced`) | **F11**: barrier state (a) but out of band; the row cannot name its field |
| the flip gate `if (!lace \|\| lof)`, the zero-copy flip, the vsync deferral `vs_poll` | `main.c:1249-1267`, `:1154` | in `ks_field`; `vs_poll` also in the drain (`main.c:2238-`) | presentation proper |
| the elastic audio controller | `gov_present_and_track` (`main.c:1271-1272`) | once per field in `ks_field` | presentation proper; reads the ring and the DMA chain |
| the governor's deadline | `gov_deadline(m->timing.cck)` (`main.c:1286, 1317`), the instrument arm (`:1305`) | at the boundary | barrier state (a): the driver's own clock read |
| the throttle busy-wait with the audio drain and `vs_poll` inside | `gov_field_paced`, `main.c:1314-` | in `ks_field` | **F12**: host-time work on the bus process's thread |
| the audio drain, the UART drain, `kbd_input_poll` | `ks_drain`, `main.c:2238-2256` | every 32 steps (`guest.c`'s `DRAIN_EVERY`) | **reads no machine state** (F8); a scheduling dependency |
| the LED | `guest.c:877` (reset), `:1045` (every step): `am_cia_port_a_pin(&m->chipset.cia_a, 1u)` | after every step | **instrument** (S4) |
| the status line | `guest.c:1060-1150`: `timing`, `cpu.pc`, `chipset.dmacon, bplcon0, dsk_*`, **`denise.colour[0]`** (`:1082`), `drive.*` (`:1128-1140`), **`drive.medium->generation`** (`:1142-1143`); then `on_status` (`main.c:1957-`), which reads host counters and **`kbd_input_port()->refused`** (`main.c:2060`) | every 5 s of machine time | **instrument** (S4) |

**What falls outside §17.3 (a)–(d), in total:** (i) the mechanism — sinks inside the clock (F1); (ii) the field parity out of band (F11); (iii) the pacing, flip and controller on the bus's thread (F12; host-time work, no machine read); (iv) the instruments' live reads at step boundaries (the LED, the status line). Nothing else. The sinks' *content* reads are inside the rule.

## S2 — Why a queue, and why the existing ring cannot be it

**X1 (histogram, `docs/gate0_scratch/`, `logs/r0528_run_p1.log`).** The prototype counts the rows pending at each push (the rows a step closed). Over the full length of the three titles:

| title | rows | rows pushed behind another | peak | samples peak |
|---|---|---|---|---|
| *State of the Art* (12,800 fields) | 3,993,600 | **1,067,885 (26.7 %)** | **229** | **814** |
| *Capricorn One* (12,000) | 3,744,735 | 0 | 1 | 6 |
| *Workbench 1.3* (6,000) | 1,872,000 | 0 | 1 | 7 |

The fill histogram of *State of the Art* (fill at push, log2 buckets 1, 2–3, 4–7, 8–15, 16–31, 32–63, 64–127, 128–255): 2,925,715; 62,654; 48,649; 75,592; 143,175; 282,382; 348,495; 106,938. Of the order of **1,000 steps closing 128–229 lines** (a 229-line step is ≈ 14.6 ms of Amiga time) occur in the title, one per ~12 fields **[inferred from the histogram]**. This agrees with R0526's X1 ("the largest number of lines closed by one step is 229", `releases/R0526_Denise_Record/docs/gate0_research.md:97`). So:

- **Denise's ring has two slots** (`am_denise.h:20`, "host: the replay and the hook share one clock") and cannot hold a k-line step's rows; ADR-0066 D3 says so for cores: "on cores its depth is **the record queue's depth plus one**" (`0066:108`).
- **Consuming rows at the boundary instead of the hook needs a hand-off of depth ≥ 229.** Either the ring is deepened (`am_den_row_t` is 3,664 bytes: 229 slots ≈ 840 KB, and it would break R0526's ratified ring protocol, "ring_w assigned by the replay only, ring_r by release only", R13) or the bus **copies** the one thing the sinks read — `colour[units]`, ≤ 1,824 bytes — into a log. R0526 recorded the choice: "a copy is needed when the sink leaves the core, and that is R0528's release" (`0066:368`). **[CORRECTED in revision 3, 2026-10-06 (Gate 2 attempt 2; the sweep of every ratification claim): the words "ring_w assigned by the replay only, ring_r by release only" earlier in this bullet are not a quotation. The text is "ring_w is assigned by the replay and init only, ring_r by am_denise_ring_release and init only" (`tests/check_component_observation.sh:122-123`, R13's header) and the ratified amendment's title, "The row ring: two single-writer counters, a lent slot, a named release point." (`0066-denise-process.md:286`; A1 ratified 2026-10-05).**]**
- The audio side needs no new depth in the *machine* (Paula's ring of 8 is emptied at every delivery point, `0067:240-243`); the device ring is 4,096 samples (`am_audio_rpi4.h:55`), so a 814-sample step already fits there. The log's sample queue is the hand-off only.

## S3 — The minimal design and the prototype (X2–X8)

### S3.1 The design (positions P1–P9 in the Release Document, `§Positions for the ADR`)

The bus keeps `am_bus_deliver_samples` and `am_bus_deliver_rows` exactly where they are (`am_bus.c:204, 207`). When a **caller-owned presentation log** is attached, those two functions append — the row's colour copied with its `serial`, `vpos`, `frame`, `units` and two flags (END_OF_FIELD, with the flops `lace`/`lof` as of that clock, i.e. the **new** field's; RESET_LINE); the sample by value — instead of calling a sink. **The drain** `am_bus_present` calls the sinks from the log in log order, and is called by the machine layer at the end of every successful `am_machine_step`, the end of `am_machine_reset`, and the attach and detach of a sink. A sink callback runs outside any step; a call from inside one to `am_machine_reset`, attach or detach returns `AM_ERROR_INVALID_ARGUMENT`.

Why this is minimal: no Denise or Paula structure changes, no record or ring, no hash input, no barrier; the in-clock delivery order that `check_bus_discipline.sh` pins is untouched; the sinks keep their one-argument `on_frame` and their by-value `on_sample` (ADR-0058 A2.D2's declined rework stays declined — the parity travels in the log and the HAL reads it where it read the timing).

### S3.2 X2 — byte identity with HEAD, three titles at full length

Scratch trees `base` (HEAD) and `proto` (HEAD + `p1_prototype.patch`, 354 lines); `refexport_new` of each run on the three titles at the acceptance set's lengths (12,800 / 12,000 / 6,000 fields) with `--rows --audio --barriers --barrier-groups --profile`, `--commit scratch` fixed:

| title | manifest | rows | raw audio stream | barrier file (88-byte groups) |
|---|---|---|---|---|
| *State of the Art* | identical | identical (31.3 MB) | identical (56.7 MB) | identical (351 MB) |
| *Capricorn One* | identical | identical (30.0 MB) | identical (53.1 MB) | identical (330 MB) |
| *Workbench 1.3* | identical | identical (15.0 MB) | identical (26.6 MB) | identical (165 MB) |

`cmp` on each file (`docs/gate0_scratch/x1_identity.txt`, sha256 prefixes). The HEAD exporter's F lines equal the golden manifests (12,800 / 12,000 / 6,000 lines, `cmp`). Three drain placements were run: after each `am_machine_line_advance`; at the end of every `am_machine_step` (the board's cadence); both with a rewinding slot policy. **All identical.** This is by construction — the sinks see the same calls in the same order — and the run is the check that the construction has no hole (the reset's samples, the sink swap at detach, the k-line steps).

### S3.3 X3 — cost on the host

User time, 2,000 fields, four interleaved rounds, one machine shared with a concurrent build (`docs/gate0_scratch/x3_timing_host.log`; the first *Capricorn One* baseline run at 9.23 s coincided with a build):

| | *Capricorn One* | *State of the Art* |
|---|---|---|
| HEAD | 8.98 s (spread 3.8 %) | 10.73 s (0.8 %) |
| log, circular slots, drain per advance | −0.61 % (0.6 %) | +0.35 % (0.5 %) |
| log, rewind-when-empty slots | −0.50 % | +0.30 % |
| log, drain at every step end | +0.53 % (2.2 %) | +0.89 % (1.3 %) |

**Host cost 0–0.9 %, inside or at the edge of the spread.** The cold-slot policy makes no difference on the host (circular against rewinding). The host is a generic aarch64 virtual machine, **not a Cortex-A72**: the board's cost is not read from it (S7).

### S3.4 X4 — the board's picture, hosted, flip by flip

`pict.c` includes the **real** `am_fb_rpi4.c` over a host framebuffer (R0488's test pattern, `releases/R0488_Interlace_Presentation/tests/host/test_interlace_presentation.c:1-30`) and spells `gov_present_gated`'s rule literally. Mode H is HEAD's wiring (sink in the clock; `lace`/`lof` read from `timing` at the boundary after the step whose FIELD fired). Mode N is the detached wiring (drain after every step; the field work when the drain consumed an END_OF_FIELD row; `lace`/`lof` taken from the log). Each presented half is hashed at every flip:

| title | fields | flips | chain, H | chain, N |
|---|---|---|---|---|
| *State of the Art* | 12,800 | 12,800 | `4be2baf2c4716c47` | `4be2baf2c4716c47` |
| *Capricorn One* | 12,000 | 11,265 (LACE gates 735) | `864df0cdceb7dd1d` | `864df0cdceb7dd1d` |
| *Workbench 1.3* | 6,000 | 6,000 | `94c8e9d2640d11e7` | `94c8e9d2640d11e7` |

The per-flip hashes of the first 3,000/3,000/2,500 fields were also compared line by line: identical. *Capricorn One* exercises LACE, so the marker's parity is exercised. **The board's picture is identical on the three titles with the detached wiring**; the sitting adds what the host cannot (timing, sound, the display).

**[CORRECTED in revision 2, 2026-10-06 (Gate 2 attempt 1, B1): the paragraph above, and the sentence "The board's picture is identical on the three titles with the detached wiring", describe what the harness ran: **mode N here is the field work after the drain with the last marker's parity (Form H), not D8's field work inside `on_frame`** — in `pict.c` the parity is read after `am_machine_present(&m)` and `present_gated` runs once if a frame was seen, so rows and flips occur in HEAD's order **by construction**, with or without wrap-spanning steps. Gate 1 noticed the difference and deferred the comparison to Gate 3 while keeping the words "identical" and "unreached"; that was wrong. Revision 2 ran all three wirings (`docs/gate0_scratch/x11_pict_forms.c`): HEAD `4be2baf2c4716c47` / `864df0cdceb7dd1d` / `94c8e9d2640d11e7` (*State of the Art* / *Capricorn One* / *Workbench 1.3*); Form H equal on all three, 0 differing flips in 30,065; **Form C: `6eae654487e52c53` on *State of the Art*, 1,029 of 12,800 flips differ, the first at flip 250, 72,104 buffer rows in all, always within buffer rows 0–255 (1,011 of the 1,029 are stale-row frames, equal to the same buffer's rows two flips earlier; 18 carry the new field's rows over the old)**; equal on the other two. The census that explains it (X10): 1,074 of *State of the Art*'s 12,800 wraps fall in a step that goes on to deliver window rows of the new field (37,928 rows, up to 128 in one step); 0 on the other two; no two-wrap steps; `lace`/`lof` at the wrap equal those at the step's end on all 30,800 wraps.**]**

One subtlety found while writing it and kept as design: a row's own parity must not be read at its push — the last row of a field is pushed at the wrap clock, when `timing.lof` has already flipped. The parity belongs to the **FRAME marker** (the new field's, exactly what `gov_present_gated` reads today), not to every row; rows after the marker belong to the new field by log order.

### S3.5 X5 — R-0069-STAMP, reproduced and closed

A 256 KB test ROM of 14 bytes of code (`docs/gate0_scratch/mkrom.py`: vectors, `move.w #$0F00,$DFF180`, `reset`, `bra.s`) executes a `RESET` instruction in a loop (no Kickstart content). `refexport` (the Reference) and HEAD's `refexport_new` on it, 120 fields:

- **Audio hash, sample count and line count equal; the frame hash differs on all 120 fields** — the Reference stamps the row of a line in which `RESET` executed `vpos` 0 (`reference/src/machine/am_chipset.c:997`, `:9204-9208`: the reset zeroes `den_line_vpos`, and the next line close latches it as `den_done_vpos`); the new machine stamps the true line (ADR-0066 D3). This is R-0069-STAMP at ε.
- With the prototype's **RESET_LINE flag** (set from the closing record, consumed by the exporter: `if (l->flags & 1u) vpos = 0u;`) **all 120 F lines equal the Reference's**, and over 400 fields likewise. In the real design the flag is set by Denise's replay at the `RESET_INSTR` entry (her own output), not by the bus (the prototype's shortcut), and the board ignores it (it draws the true line; the Reference's board image dropped that row at `vpos` 0).

### S3.6 X6 — case (a), reproduced on the host and compared with the Reference

Padding the loop with `nop`s (`mkrom.py N`) moves the `RESET` grant across the field: with 1, 5, 10, 12 and 14 padding words a `RESET` ends at `hpos` 226 of a field's last line **25, 15, 14, 40 and 17 times in 1,200 fields** (the prototype counts the bus's wrap without a count: `CASE_A=`). On `nops=1` and `nops=12` (25 and 40 case (a) fields) the **Reference's and the prototype's F lines are identical and so is `END total`** (`b04800c6d3c5923e`, `12fd7d7beb549135`); `fields_closed` equals the F-line count (1,200 = 1,200) while the wraps are 1,225 and 1,240: **presentation's `on_frame` and the HAL steps' FIELD agree in case (a)**, and both skip the same field. HEAD's `refexport_new` differs on all 1,200 lines (the stamp), as in X5. So C-0069-FLD is **reachable on the host by a 14-byte ROM** — the register's trigger "a title that executes case (a)" is satisfiable without a title.

### S3.7 X7 — the frozen suites with the opt-in log

`proto` built whole and `ctest` (214 tests) run on it: results in S3.10 and S3.11. The structural checks on `proto`: `check_bus_discipline.sh` **19/19 PASS** (the delivery points and their pinned order are untouched), `check_denise_process_structure.sh` **17/17 PASS**, `check_interlace_gating.sh` **8/8 PASS**, `check_component_observation.sh` **one FAIL, row (7) R14 (a)** ("`am_bus_deliver_rows`: `am_denise_ring_release(` occurs 2 time(s)": the prototype's log branch released twice — R14 is amended in the real change to pin `peek, push, release` in `deliver_rows` and `on_line, on_frame` in the drain), `check_hash_coverage.sh` **two FAILs**: (1) the prototype's new bus words are not classified (they would be excluded by name: output, not state), (5) the prototype's `case_a_count` counter changed the pinned `fields_closed` block (instrumentation, not design).

### S3.8 X8 — a machine-owned log was tried and refused by the tests

The first form put the log **inside `am_machine_t`** (`docs/gate0_scratch/x5_machine_member_patch.py`, the "proto2" tree): the machine then grows by ≈ 0.96 MB and **twelve test functions fail to compile** with `-Werror=frame-larger-than=4500000` (`test_machine_skeleton.c:137, 167`; `test_chipset_slot_grid.c:219`; `test_timing_master_clock.c:738`; `test_bus_trace.c:215`; `test_machine_timed_bus.c:344, 514`; `test_machine_boundary_poll.c:474, 628`; `test_esync_access.c:597, 696`; `test_bitplane_dma.c:1304`) — three machines on a stack of 4.9 MB against the limit 4.5 MB: **the headroom is ≈ 40 KB per function**, i.e. 14 KB per machine. Hence the log is **caller-owned** (the precedent: Denise's pool and the closed-record FIFO are caller-owned by `am_bus_den_start`), and a machine without a log keeps its in-clock delivery (the schedule switch, Release Document Question 1).

### S3.9 X9 and the 585-line step — the capacity policy

Two facts fix it. **(i)** HEAD's board has **no bound on the lines a step may close**: the closed-record FIFO of 4,095 is retained only "while a line is attached" (`am_bus.c:1256`: `if (bus->den_retain) bus_den_closed_push(bus, rec);`; `am_bus.h:645-646`: "with no line attached no closed record is retained and nothing is hashed") and the Kickstart bench image attaches none. A terminal log would introduce a failure for a legitimate guest (a long nasty blit) that HEAD runs. **(ii)** The project already holds a frozen synthetic worst case: `releases/R0522_Board_Hash/tests/host/test_board_method.c:745-746`, "T3 run B: a synthetic ROM - a multi-line nasty blit, then a step across two field wraps", whose run reports "widest boundary 585 lines, two-wrap steps 1" (the first prototype, a **terminal** 512-row log, failed that test: the run stopped with `AM_ERROR_CAPACITY` and the comparison saw "5 complete field partitions in 31 fields").

So the policy tried second is **inline drain on a full log**: the producer calls the consumer, counts it, appends, goes on. Because the consumer is a pure function of the ordered stream, **when** it runs cannot change a hash. X9 proves it with the harshest setting: a **64-row** log (`-DAM_PRES_ROWS=64u -DAM_PRES_INLINE_FULL`) on the three titles at full length — *State of the Art* drained inline **11,856 times** — and manifests, rows, raw audio and barrier files are **byte-identical to HEAD** (`docs/gate0_scratch/x9_inline_full.txt`). The structural price is one named in-clock sink call (E-PRES-FULL), and it is the one thing §17.3 forbids across cores ("**No cross-core wait inside a line.**", `Manifest v2.1:1977`): *Components on Cores* must size or latch it (R-PRES-FULL). With 512 rows the acceptance set never drains inline (peak 229).

### S3.10 `ctest`, 214 tests, of the opt-in prototype with a terminal 512-row log

`logs/r0528_ctest_proto.log`: **208 passed, 6 failed** (984 s, three at a time on a shared machine). The six: `disk_drive` (the two `sizeof(am_machine_t) == 1485984u` assertions, `test_disk_drive.c:1405, 1417`: the prototype's bus grew; an expected amendment, S7); `complete_hash` ("the copy of the tree passes the check": `check_hash_coverage.sh` does not know the prototype's new bus words; expected, S3.7); `board_method` (the 585-line step overflowed the terminal log: S3.9); `refexport_m2`, `disk_io_diff` and `swap_diff` (the last two **timed out at 900 s**; whether any of the three is the prototype's or the load's is **re-run with the inline policy**, below). The other 208 tests, including every sink test (`test_display_sink`, `test_audio_sink`, R0518's, R0519's, R0526's re-entrancy suite) **ran unedited and passed**: a machine without a log is untouched.

Re-run with the inline policy: see S3.11.

### S3.11 `ctest` re-run with the inline policy

`logs/r0528_ctest_proto_inl.log`, `logs/r0528_ctest_m2.log` (the prototype rebuilt with `-DAM_PRES_INLINE_FULL`, 512 rows): **`board_method` passes** — the 585-line step now drains inline and R0522's two-wrap case holds; **`refexport_m2` passes** once the prototype's end-of-run statistics on stderr are silenced (they had polluted the log lines that R0525's test compares: an instrumentation artefact, not the design; the exporter now prints them only under `RX_PRES_STATS`); `disk_drive` and `complete_hash` fail as expected (the size pin; the hash-coverage list, S3.7); `disk_io_diff` and `swap_diff` were **stopped without a verdict**: they are the 400-seed whole runs, outside `verify` (which runs seeds 1..100: the two `Running R0525 T-DIFF … seeds 1..100` lines of `logs/r0525_gate4_verify.log`), they exercise disk code this release does not touch, and they had timed out at 900 s on a loaded machine. **Net on 214 tests: 210 pass, 2 fail by the two named amendments, 2 not completed (unrelated); no test other than those four was edited or needed to be.** The `verify` target itself was not run on the prototype.

## S4 — The LED, the status line, `gen=`, `refused`, the drain

**What they are.** The Kickstart loop of `guest.c` is the **driver**: it steps the machine, and between steps it reads what it drives. R0523 already placed it outside the components (`R0523:§2`, "Not components (the driver and instruments)"). The LED (`guest.c:877, 1045`) and the status line (`guest.c:1060-1150`, `main.c:1957-`) print to the UART and feed nothing: not the machine, not a hash, not another process.

**The LED cannot be served from a published snapshot.** ADR-0068 D5's text and the loop's own comment give the reason: "Sampled after EVERY step: on the host model the ROM produces a 15-CCK pulse on this pin that a sparser sampler misses (gate3_notes.md)" (`guest.c:873-875`; ADR-0068 `:420, :612`). A field-boundary snapshot would lose it. Serving it from a **published pin log** (the CIA-A output write appends `(cck, level)`) is possible and is a machine change (new chipset state, hash coverage, a compare on every PRA/DDRA write) for a diagnostic — *Components on Cores'* option, not this release's.

**Positions.** The LED and the status line are **driver instruments**: a read-only observer, at a step boundary, of a fixed list of the machine's words, whose output goes to the UART and is never an input to the machine or to any process. The structural rule that makes this a check, not a claim (**R18**, row (17) of `check_component_observation.sh`): in the instruments' functions (the loop body's two blocks and `ks_on_status`) every receiver of a machine object is read-only (no assignment, no increment, no address-of, no call of a mutating `am_*`), the words read are exactly the listed ones, and nothing they print is passed back. `E-STATUS-GEN` (`guest.c:1142-1143`) and `E-REFUSED` (`main.c:2060`) stop being exceptions and become **members of that list** (named reads, with the register rows: the medium's `generation` is read live where the unit publishes it at the field boundary — `am_disk_io`'s `published_generation` — so the line would print a value up to one field (20 ms) stale if switched, which nobody reads at 5 s; **recommended: keep the live read** and list it: ADR-0068 fact 8 already classifies it, "The status line reads the live medium (`guest.c:1141-1143`) and the boot prints it (`main.c:1852-1853`): diagnostics, never inputs." (`0068:958`) **[CORRECTED in revision 3, 2026-10-06 (Gate 2 attempt 2): "already classifies" overstates it. A2's Context 8 describes the read ("diagnostics, never inputs", `0068:958`), and A2.D8 (c) names it a named exception and leaves the classification to this release: "owner R0528, who classifies the status line, the LED and the drain" (`0068:1030`).]**, and the line is one physical line, ADR-0059 D3). `refused` is a host-owned counter read by the driver: read-only, monotonic, **R-IC-PORTCORE's atomic across cores**, unchanged.

**The drain** (F8): `ks_drain` (`main.c:2238-2256`) calls `audio_drain_cb`, `vs_poll`, `kbd_input_poll`, `bh_drain/bh_wait` (hash image) and `uart0_tx_drain`; **none reads machine state** (the sweep S1.1 of R0523, re-verified: sweep C above is empty for the sinks and `main.c`'s drain names no machine object). It is a scheduling dependency; A-0068-AUDIT's drain part **passes**.

**Admitting the class is Francesco's** (S8, Question 2): ADR-0068 D5 said "their placement is for *Independent Components*' audit" (`0068:419-422`); the audit's literal rule (a)–(d) is about a *component* within a line, and the driver is neither. He ratified the same kind of reading for Denise's and Paula's back-edges ("a ratified reading, not an audit result", `0066:420`). **[ADDED in revision 3, 2026-10-06: the citation for Paula's is `0067:795`, "as a ratified reading and not an audit result"; `0066:420` is Denise's.]**

## S5 — The four register rows presentation owns

### S5.1 R-PA5 — closes by contract

The mechanism is confirmed in code: `cycle_cck_debt` is a `uint8_t` (`am_bus.c:760`, cast `(uint8_t)duration`), `settle_debt` decrements it after `enter_one_cck` (`am_bus.c:312-319`), `am_bus_reset` zeroes it (`:514`), and `am_machine_reset` refuses only a call from inside `on_sample` (`am_machine.c:182`). A reset from `on_frame` is **admitted** by ADR-0067 D3 (iv) ("A reset from `on_frame`, during row delivery, is admitted", `0067:223`). Population of reset callers (sweep D, 14 sites): the board's /KBRST at the field boundary (`am_input_port.c:367`), its start-up and bring-up stages (`guest.c:156, 381, 496, 616, 852`; `main.c:2785, 3017, 3169`), the exporter at set-up and at its field-closing boundary (`refexport.c:419, 468`), three research tools at set-up: **no driver resets from a callback**. With the sinks called by a drain at the step boundary, **no sink runs inside a step**, so the nested-settle hazard cannot occur on a machine with a log; the contract (a call from a callback to reset, attach or detach is refused) makes it a rule. R-PA5 closes for logged machines; it stays OPEN, restated, for the in-clock schedule (the Reference's code, identical; trigger unchanged: any driver that resets from a callback on a machine without a log).

### S5.2 C-0069-FLD — restated, not closed

X6: in case (a) `on_frame` and FIELD agree (neither fires), and the F line, the audio partition and the HAL steps skip the same fields; what differs is the **Reference's own board image**, which ran its per-field hook on `timing.frame` (`8aa205e5:guest.c:850-854`, quoted at `0069:438-447`). With the field work driven by the sink's `on_frame` (the END_OF_FIELD row) the skip becomes **presentation's own rule** — "no row of periods at the wrap, no `on_frame`, no flip, no pacing for that field" — which is the Reference's sink contract (ADR-0066 D3: "a row of zero periods … is not delivered, and at a wrap its `on_frame` is suppressed, as in the Reference"). The effect of the skipped field work is bounded: the governor's deadline is **absolute** (`gov_deadline`, `main.c:1216-1226`: `t0 + (cck_now − cck0) · freq / CCK_HZ`), so the next field's wait absorbs it; the flip of the skipped field is presented with the next (one field late). **Question 6** (S8) asks Francesco to accept this restatement. **[CORRECTED in revision 2, 2026-10-06 (Gate 2 attempt 1, B1): the restatement at presentation's layer is **Form C's**; under Form H the board's skip stays the HAL's FIELD hook, as ADR-0069 ratified, and C-0069-FLD is not restated.**]**

### S5.3 R-0069-STAMP — closes (S3.5)

Mechanism: a flag on the delivered row, `AM_DISPLAY_LINE_RESET` ("a `RESET` instruction executed in this line"), set by Denise's replay at the `RESET_INSTR` entry; the exporter applies the Reference's stamp (`vpos` 0 when the flag is set); the board ignores it. `am_display_line_t` gains `flags` (`am_chipset.h:2879-2887` shows its six fields; the header's contract text is amended). The test is X5/X6 turned into a release test (`reset_loop` ROMs; no title).

### S5.4 R-PA1 and R-0070-KV

R-PA1: the log carries samples by value **without stamps**; no consumer by stamp is created (R0527 S6 stands); owner *Components on Cores*. The statement "a driver that does not step … receives them at line closes" (ADR-0067 D3) changes for logged machines to "at its drain call"; recorded. R-0070-KV (a key rewinding within a field, `[BK]`) overlaps case (a) only through the board's hash key; presentation does not touch it.

## S6 — ADR, positions, outline

**A numbered ADR is owed: ADR-0072** (the next free number after ADR-0071). Amendments would not suffice, because the change (i) moves the **sink call site** that ADR-0044 D2 and ADR-0046 D2 fix ("the bus owns the call site", `0066:108`), (ii) **withdraws a ratified admission** (ADR-0067 D3 (iv): the reset from `on_frame`), (iii) adds a **published structure with a capacity and a failure mode** (the log), (iv) changes the **sink header's contracts** (`am_display_sink.h`: rows carry no `code`/`sprites`; `on_frame`'s parity; the drain's timing; `am_audio_sink.h`'s "when it is called"), and (v) classifies a **new class of reader** (the instruments). R0526's and R0527's amendments restated ratified text; this changes what is called when. R0523 predicted a new ADR (`R0523 §5`).

Outline: Context (F1, F2, F7, F8, F11, F12 and the measured k-line behaviour) · D1 the hand-off (log, caller-owned, attach) · D2 the producer (the delivery points unchanged; a copy; the three flags) · D3 the drain and its points · D4 the sink contract (outside any step; refusals; withdrawal of ADR-0067 D3 (iv) for logged machines) · D5 capacity and the full log (rows 512, samples 4,096; inline drain, counted; the named exception) · D6 the field hand-off (the marker's parity; the board's `gov_present_gated` reads the log) · D7 R-0069-STAMP's flag · D8 field work on the sink's `on_frame` (C-0069-FLD restated) · D9 instruments (class, rule R18, E-STATUS-GEN, E-REFUSED) · D10 structure checks (row (17), R14 amended, R16, R17, hash coverage by name) · Amends (ADR-0044 D2, ADR-0046 D2, ADR-0058 A2.D2, ADR-0066 D3 and A1.D2 (c), ADR-0067 D3 (iv) and its re-entrancy sentence and R-PA1's text, ADR-0068 D5 and A-0068-AUDIT, ADR-0069 D6 and C-0069-FLD) · Alternatives · Consequences · Register · Decisions for Francesco.

Alternatives to be weighed at Gate 2 (each with its reason): deepening Denise's ring (zero extra copy; 840 KB of 3.6 KB slots; breaks R13's single-writer ring words) · a copy of the *window* only on the board (−43 % bytes; the exporter needs the whole row; a per-sink "copy range") · **a terminal full log (refused: it overflowed R0522's frozen 585-line test and would stop the machine on a long blit that HEAD runs; S3.9)** · the policy chosen, inline drain on a full log (never fails; one named in-clock sink call; **a wait across cores**, which §17.3 forbids) · the log inside `am_machine_t` (X8: refused by the tests' frame limit) · mandatory log with the in-clock path deleted (one schedule; ~26 frozen files edited) · a driver-called drain instead of the machine layer's (more explicit; every driver edited; the board loop and both exporters).

## S7 — Evidence plan, cost, images, sitting

**Gate 3/4 tests (this release's own `tests/host/`):** T-DIFF (rows, audio, barriers, manifests `cmp`-equal to HEAD on the three titles — X2 turned into a script); T-PICT (X4, the hosted board picture, three titles); T-STAMP and T-CASEA (X5, X6: the Reference against the new machine on the 14-byte ROMs: F lines and `END total` equal); T-FULL (a log filled by a 585-line step drains inline, `inline_drains` counted, output unchanged; and a 64-row log on *State of the Art* likewise, X9); T-SINKRESET (a reset, an attach, a detach from `on_line`, `on_frame`, `on_sample` → `AM_ERROR_INVALID_ARGUMENT`, nothing changes); T-NOLOG (a machine without a log delivers in the clock, the frozen suites unedited); T-REENTRY on the in-clock schedule unedited (R0526's); `verify` 0 `[FAIL]`; the structural row (17) with its mutants (a sink call back in the clock; a second writer of a log word; an instrument that writes; a new live read). **The Oracle at ε = 0 on the three titles, two runs identical at every barrier** (`releases/R0517_Line_Loop/tests/host/acceptance.sh`).

**Guard assertions that move** (amended where they live, as the project's rule allows): `tests/machine/test_disk_drive.c:1405, 1417` and `src/hal/rpi4/main.c:214` (`sizeof(am_machine_t) == 1485984u`: the bus gains the log pointer, +8 or +16 bytes), `check_component_observation.sh` R14 (a), the hash-coverage list (the pointer excluded by name), `check_interlace_gating.sh` unchanged (the spellings stay).

**Cost.** Host 0–0.9 % (S3.3). **Board [inferred], not measured:** the added work is one copy of ≤ 1,824 bytes per delivered row and one compare per step. At 313 rows × 50 fields = 15,650 rows/s that is ≈ 28 MB/s of copy; a Cortex-A72 copies at an order of 2–4 GB/s from cache [inferred], so ≈ 7–14 ms/s, **0.7–1.4 %** of a core, against R-DN6 (`ratio` 88–92 in play, 96 on `r0522-bench` at the title): every point matters, and the number the sitting returns is the status line's `ratio` on the same title at the same moment, `r0530-bench` against `r0528-bench`. If it costs ≥ 1 point, the window-only copy for the board (−43 % bytes) is the first remedy, measured the same way.

**Images.** Both Kickstart images change (`am_bus.c`, `am_machine.c`, `main.c`, `am_chipset.h` are in them); the boot check **40/0** on `r0528-hash` and `r0528-bench` is owed (`tools/check_rpi4_boot_image.sh`); the BSS grows by the log (the caller-owned storage in the driver: ≈ 0.96 MB at 512 rows [inferred sum: 512 × 1,848 B + 4,096 × 4 B]) — cleared at boot by `boot.S`'s `bss_clear_loop`, once.

**A board sitting is owed**, because presentation changes **what the board shows and how its audio is fed**, and no automated comparison sees either: the barrier hash covers the machine's state, which this release does not touch, and `tools/board_compare.sh` compares that hash (ADR-0070). The picture's identity is shown on the host by T-PICT; the board's **timing, sound and display** are what the sitting adds. **Design (about 20 minutes, one capture, batchable with `NEXT_BENCH_SITTING.md`'s R0530 repeat, which needs `r0530-bench`):**

1. **R0530's write-then-reboot repeat first**, on `r0530-bench` exactly as `NEXT_BENCH_SITTING.md` prepares it (8 minutes): so that R-WB1-BOARD is not confounded by R0528's code (images are cumulative, and a hang on `r0528-bench` would not say whose it is).
2. **`r0528-bench`** (one kernel): boot, *State of the Art* for 90 s (the title with the 229-line steps), then *Workbench 1.3* to the desktop; one UART capture. **Francesco's look and listen:** tearing or a band different from R0510-A's stationary band; audio gaps or crackle (R-AUD1 is his ear's); anything that moves when a 229-line step passes. **The counters, from the capture:** `ratio` (against `r0530-bench`'s capture of the same title: R-DN6), `aw:` (`fill_min`, `lead_min_us`, `late`), `fifo_empty_drains`, `max_drain_gap_us`, `max_step_cck`, `vs:` — all printed by the status line today (`main.c:1957-`).
3. **Optional, +6 minutes, `r0528-hash`:** `tools/board_compare.sh`, expecting `PASS over n fields` — it shows the machine's state did not move on the board; it does not see the presentation (Question 5).

Passing means: no new artefact he can see or hear, and `ratio` within a point of the control. A failure returns to Gate 3 under §28.3. **[CORRECTED in revision 3, 2026-10-06 (Gate 2 attempt 2): §28.3 (`Aminds_Development_Manifest_v2.1.md:2720-2741`) lists release-creation criteria and says nothing of a failed sitting; a failure returns to Gate 3 inside the open release.]**

**[CORRECTED in revision 2, 2026-10-06 (Gate 2 attempt 1, B1): the sitting's design is revised (a *State of the Art* control on `r0530-bench`, the card handling between the parts with its gestures, a look-and-listen and a passing line per answer to Question 7): `specs/presentation.md` §9.**]**

## S8 — Questions that are Francesco's

See the Release Document. Each is explained there at the moment it is handed over.

## S9 — Limits and inferences

- The prototype is a **scratch** design: the stamp flag is set by the bus (the real design sets it from Denise's replay), the END_OF_FIELD guard is evaluated at the push exactly as HEAD's `on_frame` guard at the delivery, the parity is read from the timing at the END row. X2, X4, X5 and X6 are measurements of that prototype, not of the code that will ship; Gate 3's T-DIFF is the obligation on the real one.
- The picture harness replicates `gov_present_gated`'s rule literally (as R0488's test does, bound by `check_interlace_gating.sh`); it does not run `main.c`, the vsync deferral or the governor. A step that spans a wrap and continues for more than 44 lines would draw the **new field's rows into the old back buffer** in HEAD's wiring (the parity is set at the boundary after the step) and into the right one in the detached wiring; **no such case occurred in X4's three titles** (the chains are equal), so the difference is a disclosed possibility, not an observed one. **[CORRECTED in revision 2, 2026-10-06 (Gate 2 attempt 1, B1): the sentence "no such case occurred in X4's three titles (the chains are equal), so the difference is a disclosed possibility, not an observed one" is **false**: X4 could not have shown it (its wiring placed rows and flips in HEAD's order by construction), and the census shows the case **occurs 1,074 times on *State of the Art*** (X10) and changes the presented picture on 1,029 flips under D8 as drafted (X11). Disclosed possibility → observed fact.**]** **[ADDED in revision 3, 2026-10-06 (Gate 2 attempt 2, C1): this paragraph is also where Gate 0 saw the parity side of the case. In HEAD's wiring, and in Form H, a wrap-spanning step draws the new field's window rows with the previous field's parity (the exposure ADR-0058 records as R-IP1); under Form C the parity is set at the marker, before the new field's rows are drawn, so R-IP1 closes by construction for the Kickstart image (unmeasured: the one laced title, *Capricorn One*, has no wrap-spanning step), and C-IP2 is closed for a logged machine under both forms (the HAL's parity is the wrap tick's). The register rows are ADR-0072's.]**
- The host is a virtual aarch64 machine; the board's cost is an inference. Timing runs were not on a quiet machine (S3.3).
- The status line's printed values were not compared between wirings (no change to them is proposed).
- No board image was built, no board run was made (a Francesco-only step).
- The count of 26 frozen files that attach sinks is by `grep -rln` of the sink types and attach calls over `tests`, `releases` and `tools`, including documents' evidence programs; the number of files that would need edits under a mandatory log was **not** measured (the machine-member attempt failed earlier, X8). **[CORRECTED in revision 2, 2026-10-06 (Gate 2 attempt 1, B1): by the commit under review the count of tracked files naming an attach call had grown (the reviewer's measurement programs, R0527's `test_paula_flag.c`, this release's own checker); it is now computed **by directory** and stated as **25 frozen files outside this release's directory** plus the exporter, with this release's own files named and not counted (`check_citations.py` SW7; ADR-0072 "What does not change").**]**
