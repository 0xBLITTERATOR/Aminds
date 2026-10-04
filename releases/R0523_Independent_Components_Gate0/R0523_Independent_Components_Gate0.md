# R0523 — Independent Components, Gate 0: the inventory, the audit, the order by risk

**Model in force for this step: Sonnet** (Gate Model Policy default). **OPENED 2026-10-04 at Gate 0**, the milestone's own, as the Roadmap v2.1 §9B and `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md` ask: *"The order is by risk to the Oracle, lowest first, decided at the milestone's own Gate 0."* Research only: no `src/`, `tools/`, `tests/`, ADR, Manifest or Roadmap edit; `reference/` untouched; nothing committed. Full evidence, with every sweep and its dispositions: `docs/gate0_research.md` (cited below as **S1–S7**).

## Result

1. **Order, lowest risk to the Oracle first:** R0524 the HAL models' host-facing halves (keyboard, pointing) → R0525 disk-image I/O → R0526 Denise → R0527 Paula's output → R0528 presentation. **First release to open: R0524.**
2. **The serial line's far end does not exist** in the tree (S1.7): there is nothing to detach. No release; question Q1.
3. **The Oracle cannot see two of the five components.** The three golden manifests carry no input event and the acceptance run passes no script (S1.8): the input halves and the disk-swap path are guarded by the exporter tests and the board comparison, not by the Oracle (§4).
4. **Denise's and Paula's *code* already reads only its record** (S1.4, S2.5, S2.6). What fails §17.3 (a)–(d), or is not yet fit to cross a core, is **around** them: the sinks run inside the bus's clock loop, rows are handed out as borrowed pointers released before use, a consumer writes into the record, the bus reads state back from its consumers, and Paula is driven on the open record (§3, F1–F6).
5. **Three ADRs are new architecture** (disk, record lifecycle, presentation); one is an amendment (input); one depends on a ruling (Paula, Q2). Questions for Francesco: **two**, neither blocks R0524 (§7).

## 1. Scope and method

The Roadmap's list, exactly (§9B, "Independent Components"): *the HAL-side models* (keyboard, pointing, the serial line's far end, disk-image I/O — host-facing halves; machine-facing steps stay at the barrier), *presentation*, then *Denise and Paula's output* — "the audit that each reads nothing but its record (§17.3 (a)–(d)) and the copy discipline that lets the record cross a core". The rule being audited (§17.3): a component may observe, within the line, any deterministic function of **(a)** the state published at the previous barrier, **(b)** its own writes in this line, **(c)** closed-form durations, **(d)** the positioned writes and raises of processes scheduled before it.

Method: a complete sweep of every reader of machine state in `src/hal`, `src/hal/rpi4` and `tools/refexport` (120 hits, each dispositioned, S1.1), of every reader of Denise's and Paula's structs (S1.3), of every mutable object their translation units reach (S1.4–S1.5), and of every consumer of samples by stamp (S1.6); then each ratified audit row re-verified against the code (S4). "Independent" here means what the Roadmap says: *one core, structurally* — a unit whose reads and writes are the rule's, with a hand-off the structure names; not a thread.

**Two layers of "reads nothing but its record" (S3), which the register has so far run together.** **L1** — the component's functions read only their arguments, their own struct and `const` tables: checkable by script. **L2** — the driver's *schedule* hands the component only what the rule admits. The existing checks cover L1 only on the **assign** side (`check_denise_process_structure.sh` (18); `check_bus_discipline.sh:106, :145`): nothing forbids a **read** of another process's fields (F16).

## 2. Inventory

| # | component (Roadmap) | host-facing half today | machine-facing step (stays at the barrier) | code |
|---|---|---|---|---|
| C1 | keyboard model | RP2040 packet decode → bridge → port queue (board); the script file (exporter) | `am_kbd_post_*`, `am_kbd_model_tick/reset` in `am_input_port_boundary` (board), `apply_event` (exporter) | `kbd_input.c` 204, `am_input_bridge.c` 249, `am_input_port.c` 294, `am_kbd_model.c` 710 |
| C2 | pointing model | same bridge and queue | `am_pointing_post`, `am_pointing_model_field` | `am_pointing_model.c` 391 |
| C3 | the serial line's far end | **none exists** (S1.7) | none | — |
| C4 | disk-image I/O | SD load and write-through (board), `load_file` (exporter) | `am_machine_disk_insert/eject` | `main.c:1549-1561, 1706-1850, 2302-2512`, `am_storage_rpi4.c` 1273, `refexport.c:194-199, 255-269` |
| C5 | presentation | display sink, audio sink and device feeding, pacing, flip, elastic controller; the exporter's frame/audio assembly | — (the bus calls the sinks) | `am_fb_rpi4.c` 1000, `am_audio_rpi4.c` 810, `main.c:1154-1347`, `refexport.c:140-192` |
| C6 | Denise | the replay of the closed record | the merge of her collision delta (`machine_merge`, `am_machine.c:294-307`) | `am_denise.c` 2239 |
| C7 | Paula's output | the stage fed by the record's TAP/RESET entries | — (publishes nothing, by ADR; see F5) | `am_paula.c` 514 |

Not components (the driver and instruments, S1.1): the Kickstart loop's control flow (`guest.c:837-1156`), the R-PO stages, the RAM-guest runners, the exporter's main loop. The LED and status line are **diagnostics** (F7); their classification is C5's ADR.

## 3. What each observes today, and what falls outside (a)–(d)

Detail and per-hit dispositions in S2. "Outside" means outside §17.3 (a)–(d) as written, or not yet separable.

| finding | where | rule | owner |
|---|---|---|---|
| **F1** the sinks run **inside the bus's clock**: samples then rows then `on_frame` from `enter_one_cck`'s hpos-0 hook, samples again at every step end | `am_bus.c:200-208`; `am_machine.c:258` → `am_bus.c:1461-1466` | presentation has no existence apart from the bus | R0528 |
| **F2** Denise's rows are lent as borrowed pointers, **released at the pop before the consumer uses them**; ring of 2 | `am_denise.c:2226-2227`; `am_bus.c:1373-1377`; `am_denise.h:20` | safe only because nothing else runs; not a copy discipline | R0526 (rule), R0528 (consumer) |
| **F3** the **consumer writes into the record**: `replayed_n`, `replayed_hpos` | `am_denise.c:2140-2141, 2167, 2192` (non-const `rec`, `:2099, 2156`) | a record shared by Denise and Paula cannot be immutable | R0526 |
| **F4** process-wide mutable static in Denise, built lazily | `am_denise.c:756-757, 765-799` | a shared write on first use | R0526 |
| **F5** the bus **reads state back from its consumers**: `paula.ring_overflow`, `paula->cursor.serial`, `samples_produced`; Denise's `row->valid` | `am_machine.c:259, 329, 1287`; `am_bus.c:296, 910, 1223, 1294, 1314, 1455`; `am_denise.c:2171` | the Manifest and ADR-0067 say Paula "publishes nothing back" (§17.3); across cores each edge is a wait (forbidden) or a latched error read at the barrier | R0526 (Denise's), R0527 (Paula's) |
| **F6** Paula is driven on the **open** record: she reads `rec->pa_n`, `rec->pa[]`, `rec->closed` of a record still being appended | `am_paula.c:340-344, 389`; `am_machine.c:258, 326-327`; `am_bus.c:1254, 1439-1459` | L1 passes; L2 passes only by ADR-0067 D3(b)'s equivalence — **A-0067-AUDIT** | R0527 |
| **F7** the board reads live machine state **every step** and at the status line: the LED, `dmacon`, `bplcon0`, **Denise's private `colour[0]`**, `dsk_*`, `drive.*` | `guest.c:877, 1045, 1060-1147` (Denise's image `:1082`) | outside (a)–(d); diagnostics, never an input to the machine | R0528 (classification) |
| **F8** the board's **drain** reads no machine state: UART, PWM/DMA, timer, vsync | `main.c:2268-2284`; `guest.c:1041-1043` | **passes**; a scheduling dependency only | R0528 (record) |
| **F9** disk image bytes are shared between the bus (reads, **writes**) and the host half (reads at the boundary); the swap holds the bus still for the whole SD stop | `am_drive.c:167, 396-409, 458-459`; `main.c:2307, 2327, 2455-2498` | reads at the boundary are (a); the host work is inline | R0525 |
| **F10** the exporter's insert **loads into the inserted medium before ejecting** (R-0069-M2); the board's measurement images insert from the drain (C-0068-RPO) | `refexport.c:257-258`; `main.c:582-589` | breaks ADR-0061 D6's exclusive writer; between steps but not at a boundary | R0525 |
| **F11** presentation reads `timing.lace/lof` at the boundary and hands them out-of-band: `am_display_line_t` carries `frame`, `vpos`, `serial` only | `main.c:1248-1249` → `am_fb_rpi4.c:717-723`, read `:620, 640`; `am_chipset.h:2879-2887` | barrier state (a) but not in the row: a row consumed later cannot name its field's parity | R0528 |
| **F12** pacing, flip and the elastic controller run **inside the boundary**; the audio ring's `head`/`tail` are plain, with the code's own "multicore" note | `main.c:1310-1347` (called at `:2541`); `am_audio_rpi4.c:423-439, 763-767` | host-time work on the bus's thread | R0528 |
| **F13** the input port's state is written by **both** halves | `am_input_port.c:37-52, 55-110` (push) and `:232-262` (boundary); `down` at `:73, :88, :261` | no machine read (a)–(d) passes; the halves are not separable data | R0524 |
| **F14** no far end drives the serial pins | S1.7 | nothing to audit | Q1 |
| **F15** the **Oracle's blind spots**: no event in the acceptance set; the barrier hash excludes Denise's and Paula's outputs (`am_machine.c:1088, 1091`); the board compares the hash only | S1.8, S5 | the verification each release owes (§5) | all |
| **F16** no check forbids a **read** of another process's struct | `tests/check_denise_process_structure.sh` (18); `tests/check_bus_discipline.sh:106, :145` | the audit's own instrument is missing | R0524 builds it |
| **F17** two ratified citations have drifted (`refexport.c:215-216` → `257-258`; `main.c:2467-2530` → `2537-2621`) | S7 | register text only; the ADRs stay as ratified (§36.2) | state file |

**What passes outright:** the keyboard and pointing host-facing halves (they read nothing of the machine, S2.1); Denise's replay and Paula's stage as code (L1, except F4); the board's drain (F8); the exporter's event predicate and the board's boundary callbacks (the barrier's own machine-facing steps, §17.3).

## 4. The order by risk to the Oracle

"Risk to the Oracle" = how likely a release is to change what the Oracle sees (frames, the audio hash and sample count per field, progress) or to hide a change from it. The Oracle at ε = 0 is the acceptance of every release; where it is blind, the release names the evidence that replaces it.

| rank | release | risk to the Oracle, and why |
|---|---|---|
| 1 (lowest) | **R0524 HAL models: keyboard and pointing host-facing halves** | **None, and no power to detect either.** The acceptance set has no input events (S1.8); the keyboard tick and the pointing hook, which the Oracle does exercise, are machine-facing and are not touched. The release changes the board's decode/queue ownership and adds the audit tool. Evidence that replaces the Oracle: R0520's and R0521's exporter tests and R0522's scripted hash comparison on the host, and the board comparison at a sitting (the board image changes). |
| 2 | **R0525 disk-image I/O** | **Low.** The titles reach the disk only through the initial `--adf` insert (`refexport.c:413`), which is unchanged; the changed paths (script insert/eject, write-through, swap, the drain insert) are outside the set. Not zero: the bus reads and writes `medium->bytes` mid-line (F9), so a snapshot mechanism that copied wrongly would be seen by every title — the Oracle sees that. The R-0069-M2 fix changes **both** exporters' insert path (scripted runs only). |
| 3 | **R0526 Denise: audit and copy discipline** | **Moderate; and the Oracle is maximally sensitive here.** Every row of the three titles passes through the changed ring and record protocol; ε = 0 catches any slip at once and none can hide (rows are the Oracle's own artefact). The arithmetic is untouched: ownership and copies only. It comes after disk because its exposure is total (every frame), and before Paula because the record lifecycle it decides (immutability, slot return) is a precondition of Paula's. |
| 4 | **R0527 Paula's output: audit and copy discipline** | **Bimodal.** If A-0067-AUDIT is resolved by keeping clause (b) (Q2), the release is a structural check, a back-edge discipline and a differential test: no sample moves, risk ≈ none. If it resolves to **closed records**, the exporter's field partition of samples moves (the F line's `samples` and audio hash close on `on_frame`, `refexport.c:164, 500-519`) and the board's queue timing changes (ADR-0056 A3.1/A3.5): the largest audio risk in the milestone. Ranked after Denise because it consumes the record lifecycle R0526 decides. |
| 5 (highest) | **R0528 presentation** | **High.** It moves the delivery points that *define* the Oracle's field partition (F1), carries the field-boundary rule (C-0069-FLD, case (a)), the Reference's row stamp for a `RESET` (R-0069-STAMP), the sink-callback reset contract (R-PA5) and, on the board, pacing, flip and the audio device. It also depends on R0527's outcome (R-PA1). |

The serial far end has no rank: it is not a release.

## 5. Sizing, ADRs, verification, model

Sizes are **[inferred]** from the files above, in lines of C changed or added, tests and scripts excluded unless noted. Anything that changes **what a component observes or when** is new architecture: an ADR with a blind Gate 2 and Francesco's ratification (§6.3).

| release | what changes | size | ADR | Gate model (decide once, Gate Model Policy) |
|---|---|---|---|---|
| **R0524** | the port split into a host half (decode, queue push, `down`, `refused_make`, `refused`) and a machine half (pop, recovery, models) with one named hand-off at the boundary; `kbd_input.c` keeps the decode; **`tests/check_component_observation.sh`** (S6) with rows for C1/C2 and the existing Denise/Paula rows folded in as prior art; closes F13, F16; carries C-0068-Q, R-0068-TA, R-0070-TX | 150–300 + a ~150-line script | **ADR-0068 Amendment A1**: no new observation, no new timing (the same events at the same boundaries); if Gate 0 of the release finds the refusal rule or capacity must change (the remedy for C-0068-Q/R-0068-TA), that part is a **new ADR** | Sonnet |
| **R0525** | disk-image I/O as a host half (SD load, write-through) and a machine half (insert/eject at the boundary): the write-through reads a **snapshot of the changed sectors published at the boundary**, not live `bytes`/`generation`; the swap's load into a **second buffer**, inserted at a boundary; the exporter's insert fixed (R-0069-M2); the drain insert reclassified (C-0068-RPO) without changing the measurement images; the `ks_quiet`/`am_storage_status` dead path named | 400–700 | **new ADR** (when the disk bytes are observed, and the swap as request/response across boundaries; baseline note for the hashed insert, ADR-0069 D4) | Sonnet main session; Gate 2 by blind review as ADR-0068 had |
| **R0526** | the record's lifecycle: immutable after close (the replay cursor out of the record, F3); rows **copied or owned** across the hand-off (F2); the lazy LUT removed from shared state (F4); the bus's reads of Denise's flags made explicit (F5); capacities re-derived and stated with their failure mode (R-DN1, R-0068-FIFO); Denise's row in the hash — **an option, not a decision** (S5.3) | 100–250 | **new ADR** (the record crossing a core: ownership, slot return gated on both consumers, row hand-off) | **Opus for Gates 2–3** if Gate 0 of the release confirms a new mechanism: the record lifecycle is genuinely new architecture shared with R0527 |
| **R0527** | Paula's component audit (L1 row); the back-edge discipline (F5: the guards become a latched flag read at the barrier, or a sized-never-fires capacity with the check); A-0067-AUDIT resolved; R-PA3 re-derived; O-AUDIO-DMA's exposure decided | outcome (b): 50–150; outcome closed-records: 300–600 and ADR-0056 A3.1/A3.5 amended | outcome (b): amendment to ADR-0067 D3 (the audit's record). Closed-records: **new ADR** | Sonnet for (b); Opus if closed-records |
| **R0528** | the sinks leave the bus's clock: rows and samples consumed at the boundary from a published hand-off; rows carry or are paired with their field's `lace/lof` (F11); the LED and status line classified as instruments with a structural rule (read-only, never an input), or served from a published log; the sink-callback contract (R-PA5); C-0069-FLD and R-0069-STAMP closed or restated; pacing and flip kept on one core and named | 600–1,000 | **new ADR** | Opus for Gates 2–3 |

**Verification every release owes** (the state file's standing constraints, with the independence evidence this Gate 0 adds): the Oracle on the three titles at ε = 0 (`releases/R0517_Line_Loop/tests/host/acceptance.sh`); two runs identical at every barrier; the board build 40/0 where an image changes, and a board comparison at a sitting where the release changes what the board computes (`tools/board_compare.sh`, ADR-0070); the component's row in `check_component_observation.sh` (the L1 audit, a structural check as the Roadmap says); and, **as supporting evidence, never as the audit**, a differential run of the component on a private copy of its input with the source poisoned after the hand-off (it catches aliasing, F2/F3; it is a test, and §9B says the audit is not one). For R0524 and R0525 the Oracle is blind (§4): the exporter's scripted harness is the primary evidence. Each release also measures its cost (R-DN6 is open).

## 6. Register: every row the milestone owns, mapped

| row | release | note |
|---|---|---|
| A-0068-AUDIT | **R0524** (the input halves: audit recorded, **passes**), **R0525** (disk I/O inline), **R0528** (LED, status line, drain: F7, F8) | closes when the last of the three closes |
| C-0068-RPO | **R0525** | classify as the driver acting as the machine-facing step on instrument images; **no image change** unless R0525 touches them anyway (no useless images) |
| C-0068-Q, R-0068-TA, R-0070-TX | **R0524** | the queue's capacity and refusal rule, the type-ahead limit, the hash image's UART waits that cause refusals; each keeps its own trigger |
| R-0069-M2, R-0070-SWAP | **R0525** | R-0070-SWAP's trigger is R-0069-M2's release |
| R-DN1, R-0068-FIFO | **R0526** | the record's capacities |
| A-0067-AUDIT, R-PA3, R-PA1, O-AUDIO-DMA | **R0527** | R-PA1: **checked at this Gate 0 as ordered — no consumer by stamp exists (S1.6); its trigger has not fired** and fires only on the closed-records outcome. O-AUDIO-DMA: the record already carries the four channels' output samples and volumes at the cadence (`am_paula.h:40-45`), so exposure is cheap at R0527's Gate 0; **optional**, decided there (its own trigger) |
| C-0069-FLD, R-0069-STAMP, R-PA5 | **R0528** | the field boundary, the exporter's row stamp, the sink-callback reset contract |
| R-0070-MOUSE, R-0070-LOC, R-0070-KV | **stay with the milestone** | comparison-tool and sitting work (`board_hash.c`, `tools/board_compare.sh`), not a component; each keeps its trigger; R-0070-KV overlaps C-0069-FLD's case (a) and is re-read at R0528 |
| carried, not ours | — | R-DN6, R-SK7-CORES, R-DN4, C-0067-CORES, R-DN5 (other milestones); **R0510-B parked by Francesco until *Components on Cores*** (presentation's *placing* on a core; R0528 only detaches it); R-PT8, R-WB1, R-BL-IDLE |

**New rows this Gate 0 proposes** (owner, trigger):

| row | text | owner / trigger |
|---|---|---|
| **A-0067-BACKEDGE** | the bus reads Paula's `ring_overflow`, `cursor.serial`, `samples_produced` and Denise's `row->valid` (F5); ADR-0067's "publishes nothing back" does not describe them | R0526 (Denise's), R0527 (Paula's); trigger: each release's Gate 0 |
| **R-IC-OBS** | no structural check forbids a read of another process's fields (F16) | R0524; trigger: its Gate 3 |
| **R-IC-ORACLE** | the Oracle has no input or disk event and the barrier hash omits Denise's and Paula's outputs (F15, S5) | the milestone; trigger: R0524's and R0525's Gate 4, and R0526/R0527's Gate 0 (whether to hash an output digest, an ADR-0069 amendment with a baseline move) |
| **R-IC-QUIET** | `ks_quiet` is bound but `am_storage_status` has no caller | R0525; trigger: its Gate 3 |
| register text | the two stale citations (F17) | the state file at the next edit |

## 7. First release, and what is genuinely Francesco's

**Open R0524 — the HAL models' host-facing halves (keyboard, pointing)**, with the audit tool. It is the lowest risk, the smallest, the only one whose component already passes the rule outright, and it builds the instrument (`check_component_observation.sh`) every later release is audited with. Its Gate 0 should state, first, whether A1 to ADR-0068 suffices or the queue's refusal rule must change (that part is a new ADR), and name the exporter harness that stands in for the Oracle.

**Q1 — the serial line's far end.** The Roadmap lists it among the HAL-side models; the tree has no far end (S1.7), and ADR-0068 D7 already records that "when one exists it joins the port as a queue kind". There is nothing to detach and no observation to audit. **Recommendation:** no release; the milestone's acceptance reads it as vacuous, and the interface is defined by the release that builds a far end. **Your decision, because it reads the Roadmap's list**, which only you may narrow.

**Q2 — does Paula's open-record read pass "a structural check, not a test"?** (A-0067-AUDIT; needed before R0527's Gate 0, **not before R0524**.) ADR-0067 D3(b) admits it by an equivalence argument; §17.3 puts Paula "beside" the bus process on *published* state, so the **literal** reading fails and the equivalence is a *proof by argument, confirmable by a differential test* — which §9B says the audit is not. *If you rule that the argument passes* (my recommendation: the component's code passes L1, the schedule is single-core and documented, and the closed-records schedule belongs to *Components on Cores* with C-0067-CORES): R0527 is small and the Oracle risk ≈ none. *If you rule the literal reading binds*: R0527 moves Paula to closed records, the exporter re-partitions samples by stamp (R-PA1 fires), ADR-0056 A3.1/A3.5 and A3.2(1)'s margin are amended, and R0527 becomes the milestone's second-highest risk.

Not asked, deliberately: whether the LED and status line are components or instruments (R0528's ADR proposes the classification and you ratify it there); whether to hash Denise's and Paula's outputs (R0526/R0527 Gate 0, R-IC-ORACLE); the models for each Gate (§5: recommended once here, as the Gate Model Policy asks).

## 8. Limits and inferences

Sizes and the Gate-model recommendations are **[inferred]**. "The serial far end is absent" rests on a grep of `src`, `tools` and `include`; a far end under `releases/` or `research/` was not searched beyond `tests/` and `tests/execution`. The 0.81 s swap-load figure in ADR-0068 D4 was **not** re-verified here and is not relied on. No board or host build, test or acceptance run was made (research only); the four structural checks that bear on this audit were run and pass (`check_input_boundary.sh`, `check_denise_process_structure.sh`, `check_bus_discipline.sh`, `check_hash_coverage.sh`). The Kickstart ROM and ADF bytes were not read.
