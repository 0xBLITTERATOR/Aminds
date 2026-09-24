# R0500 — the Workbench-boot profile, and a method finding that precedes it

**MEASURED, HOST.** `tools/research/run_guest_perf.c` at `-O3 -g -pg`,
Kickstart 1.3 + `Wb13_1.adf` read in place, `moncontrol()` restricting
gprof to **frames 3500–4500** — the Kickstart-screen workload R0487 `:244`
characterises (one grant per 47.6 CCK, 99.2 % STOP). **Five passes merged
with `gprof -s`; `gprof -l` for lines**, raw output committed beside this
file. The host is the development machine; shares are host shares.

**This is NOT the demo's deficit window.** It is a second, different
workload, taken because the demo's ADF is not on this host. Nothing here
may be set against a board figure (brief §19) or against R0485 §6's demo
table as if it were the same measurement.

## 0. The method finding, which comes first because it invalidates the obvious reading

The **symbol-level** profile of this run says `am_chipset_tick` is
**29.31 %** and that `spr_tick`, `dsk_tick`, `cop_tick`, `aud_tick` and
`blt_tick` **cost nothing at all** — they do not appear.

**That reading is an artefact and it is wrong.** `nm` on the binary shows
those symbols **do not exist**: at `-O3` they are inlined into
`am_chipset_tick`, whose 29.31 % therefore *contains* them. Only
`am_chipset_tick`, `blt_area_word` and `den_tick` survive as symbols.

**Consequence for the whole optimisation programme: at `-O3` only
line-level attribution (`gprof -l`) can separate a participant from the
dispatch that calls it.** R0485 §6 used `-l` for exactly this reason, and
its own notes record an earlier instance of the same fold. Every profile
in this programme must use `-l`, and any table built from `gprof -p`
alone is to be discarded. *(Recorded before the result because the
session nearly published the symbol-level reading as a finding.)*

## 1. By participant — line-level, five merged passes

| group | host share | note |
|---|---|---|
| **Denise** (`den_*`) | **32.50 %** | largest single participant, as on the demo (27.3 %) |
| **per-step / per-clock plumbing** | **34.89 %** | **see §2 — no participant's modelled work** |
| bitplane DMA (`bpl_*`) | 8.67 % | **Class A, historically constrained** |
| `_init` / unattributed | 8.25 % | gprof's own residue; disclosed, not distributed |
| **Copper** (`cop_*`) | **3.77 %** | ungated |
| **disk** (`dsk_*`, `am_drive*`) | **2.68 %** | no disk activity in this window |
| **sprite DMA** (`spr_*`) | **2.36 %** | ungated |
| audio (`aud_*`) | 1.61 % | gate shipped (R0432) |
| memory (`am_memory_*`) | 1.23 % | |
| **CIA** (`am_cia_*`) | **0.66 %** | ungated |
| blitter (`blt_*`) | 0.55 % | idle workload; contrast 14.3 % on the demo |
| **serial** (`ser_*`) | **0.55 %** | gate shipped (R0434) |
| audio filter (`am_chipset_audio_filter`, R0498) | 0.30 % | 5,533,125 calls — the A1 filter's real cost |
| CPU execution proper | 0.71 % | |

## 2. The plumbing, decomposed — the finding the DTP analysis did not contain

| symbol group | share | calls in the window |
|---|---|---|
| chipset dispatch (`am_chipset_tick` + `am_chipset_ipl`) | 13.25 % | 692,175,200 |
| bus (`am_bus_elapse`, `enter_one_cck`, `am_bus_cpu_cycle`) | 7.79 % | 349,351,940 |
| `am_machine_step` | 5.85 % | 338,055,100 |
| **`am_cpu_request_autovector_interrupt`** | **4.41 %** | **338,055,100 — once per machine step** |
| timing (`am_timing_tick`, `current_line_length`, `settle_debt`) | 3.59 % | 354,120,100 |
| **total** | **34.89 %** | |

**`am_cpu_request_autovector_interrupt` and `am_chipset_ipl` are each
entered 338,055,100 times — once on every machine step — for a combined
share above 6 %.** The IPL is derived on every step whether or not
anything that could change it changed. That is a **removal** candidate of
exactly the kind R0486 showed actually pays, and it is larger here than
the demo's profile suggested.

## 3. What this does to the programme's ranking

**O-2's thesis is CONFIRMED on a second workload, and is stronger here
than on the demo.** The ungated idle participants — sprite **2.36 %**,
disk **2.68 %**, Copper **3.77 %**, CIA **0.66 %** — sum to **9.47 %**,
against ≈ 7.9 % on the demo's window. On a Workbench screen none of them
is doing meaningful work.

~~**O-3 is bigger than the plan assumed, and should be re-ranked above
O-2 on evidence**~~ — **WITHDRAWN by the demo re-profile the same day
(`demo_reprofile.md` §2), which is what this sentence itself said would
decide it.** On the demo the plumbing is **16.45 %**, exactly the plan's
16.2 %: the 34.89 % here is **workload-specific**. The plumbing splits
into a **per-STEP** part (10.26 points here, **0.79 on the demo** —
`am_machine_step` and the interrupt request are entered **11.0 × fewer
times** there, because that guest sits inside long blits rather than
executing instructions) and a **per-CLOCK** part that does transfer
(`am_timing_tick`'s call count is identical on both workloads to within
100 calls). **O-3 is not promoted.** The claim is left struck through
rather than deleted, so the reasoning that produced it stays checkable.

**Nothing here re-ranks O-4, O-5 or O-6**, which turn on the demo's
window and on board figures this workload cannot speak to.

## 4. Disclosures

- **Host, not board.** Brief §19: these points may not be converted into
  board capacity points in either direction.
- **A different workload from the demo's deficit window.** The two
  tables are not comparable cell by cell; they are two readings of two
  workloads.
- **8.25 % is `_init` and gprof's unattributed residue**, left as its own
  row rather than distributed across the others.
- **Five passes, merged.** No per-pass spread is reported here because
  `gprof -s` merges before the shares are computed; the spread figure
  that matters for between-build comparison is the one
  `tools/research/oq1_grant_cadence.sh` reports from `host_ms`.
