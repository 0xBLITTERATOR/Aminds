# R0524 Gate 0 research record — the input host halves (keyboard, pointing)

Model in force for this step: **Sonnet** (Gate Model Policy default). Research only: no `src/`, `tools/`, `tests/`, ADR, Manifest or Roadmap edit; nothing committed; `reference/` untouched; no Kickstart ROM or ADF byte read. Date 2026-10-04, tree at `0c946746`.

Every `file:line` below was read in this session against that tree. Inferences are marked **[inferred]**. As in R0523, `GATE0_RESEARCH_PROTOCOL.md`'s two families are transposed to a tree whose ground truth is code: *complete sweeps with a disposition per hit* (never filtered by presumed relevance, `LC_ALL=C grep`), and *authority weighed* (a ratified ADR or the Manifest outranks a code comment; the code outranks an ADR's line citation). Comments are stripped before every code sweep.

**One disclosed experiment.** The claim "same events at the same boundaries" is the release's whole acceptance, so Gate 0 tested it rather than argued it: a patch to a **scratch copy** of `src/hal/am_input_port.c` and a differential harness, kept in `docs/gate0_scratch/` (`am_input_port_take.patch`, `diff_port.c`, `own_proto.sh`, `bench_boundary.c`; the build recipe is at the top of `diff_port.c`). They are evidence, not tests and not tree code; nothing under `src/`, `include/`, `tests/` or `tools/` was changed, and the repository was clean before and after (`git status`). Cited below as **X1–X4**.

## S1 — Who reads and writes what in `am_input_port_t` today

`am_input_port_t` has 18 members (`am_input_port.h:86-100`). Table: every access inside `src/hal/am_input_port.c` (comment-stripped sweep of `port->` and `p->` members; helper-mediated writes — `bit_set/bit_clr/memset` — read off the source), with the original line numbers.

| member | written by | read by |
|---|---|---|
| `q[]` | push: `port_enqueue` `:50` | boundary pop `:234` |
| `tail` | push: `port_enqueue` `:51` | push (`:51`) only |
| `head` | boundary pop `:235` | boundary `:235` only |
| `count` | **push** `:52` (`++`) and **boundary** `:236` (`--`) | push `port_closed` `:37`; boundary `:232` |
| `refused` | push `port_refuse` `:44` | main.c status line `:2091` (the board's `in_refused=`), tests |
| `recovering` | **push** `:45` (set) and **boundary** `:257` (clear) | push `:37`; boundary `:256` |
| `down[16]` | **push** `:73` (set), `:88` (clear); **boundary** `:261` (clear) | boundary `:259` |
| `refused_make[16]` | push `:69, :74, :80, :94` | push `:77` only |
| `reset_pending` | **push** `:121`; **boundary** `:277` (clear) | boundary `:276` |
| `dev_pending[2]` | **push** `:142`; **boundary** `:272` (clear) | boundary `:270-271` |
| `kbd`, `ptr` | init `:30-31`; kbd_input.c `:100, :120` | boundary `:222-226, :285, :290`; `port_key` `:171-172`; `port_reset` `:186-187`; `port_pointing` `:196, :200` |
| `observer`, `observer_ctx` | kbd_input.c `:101` | `port_key` `:178-179` |
| `on_machine_reset`, `reset_ctx` | main.c `:1969-1970` | boundary `:287-288` |
| `record`, `record_ctx` | kbd_input.c `:161-162` (hash image) | `port_record` `:159, :164` |

Reading of the table:

1. **Five words have two writers** — `count`, `recovering`, `down`, `reset_pending`, `dev_pending` — one in the push functions (the host half) and one in `am_input_port_boundary` (the machine half). Those are R0523's F13 ("the halves are not separable data"), now itemised. Nothing else is shared: `q`, `tail`, `refused`, `refused_make` are host-only; `head`, the two models and the four callbacks are machine-only.
2. **The push functions read no machine data.** They never touch `kbd`, `ptr` or a callback and call no model (the header says so, `am_input_port.h:107-108`; the table confirms it). A sweep of the pattern `(g_machine|machine|m|s->m)(.|->)(timing|chipset|cpu|drive|denise|paula|bus|memory)` over `am_input_port.c`, `am_input_bridge.c` and `kbd_input.c`: **0 hits each**. The one identifier of the machine side in `am_input_port.c` is `am_machine_t *machine`, in `am_input_port_boundary`'s signature, used for the /KBRST `am_machine_reset` (`:286`).
3. **The boundary reads seven host-owned members**: `count`, `head`, `q`, `recovering`, `down`, `dev_pending`, `reset_pending` — `own_proto.sh` on HEAD's file reports exactly these seven (X3). That is the whole of F13 on the machine side.
4. **External accessors** (sweep over `src tools include tests releases`, excluding `reference/` and `.claude/worktrees`): `count` (9 reads in `test_input_port.c`, 1 in `test_board_method.c`), `refused` (7 + 1 + `main.c:2091`), `recovering` (4 + 1), `reset_pending` (2), `dev_pending` (2), `observer`/`observer_ctx`/`on_machine_reset`/`reset_ctx` (written by tests and wiring), `record`/`record_ctx` (`test_board_hash.c`, `test_board_method.c`, `kbd_input.c`), `ptr` (`test_input_port.c`, `test_board_method.c`, `kbd_input.c`). `q`, `head`, `tail`, `down`, `refused_make`, `kbd` are **not** touched outside `am_input_port.c`. So the tests pin the names `count`, `refused`, `recovering`, `reset_pending`, `dev_pending`, `ptr`, the four callbacks and the record sink — and the five public functions (`am_input_port_init`, `_push_key`, `_push_reset`, `_push_pointing`, `_boundary`).
5. **The rest of the host half** (what the Roadmap calls the host-facing half of C1 and C2) is already separate and clean: `am_input_bridge.c` — the whole file, no file-scope mutable state, no machine identifier (comment-stripped grep for `am_(machine|chipset|bus|cia|drive|memory|cpu|denise|paula|timing)`: 0); `kbd_input.c`'s three sinks (`:71-94`, which `check_input_boundary.sh` (2) already pins to one push call each, `:110-123`) and `kbd_input_poll` (`:169-176`, reads `uart0_getc_nb` only); its file-scope state is its own (`g_bridge` `:46`, `g_port` `:50`, `g_disk_select` `:54`). The decode runs in `ks_drain` (`main.c:2272`), `hal_wait_cb` (`:353`) and `ks_field` (`:2542`).
6. **The exporter's host half** is the script file, read whole before the run (`refexport.c:346-368`) through `rx_parse_event` (`:209-232`), which reads only its two arguments; its machine half is `apply_event` (`:241-272`) at the events block (`:442-449`). The exporter does **not** use the port (ADR-0068 D6's note) and **needs no change**.

**Disposition of the audit row (A-0068-AUDIT, input part):** no read of live machine state outside the boundary exists in the input halves (point 2). The input part **passes**; the row stays OPEN for R0525 (disk I/O inline) and R0528 (LED, status line, drain). One read to name: `main.c:2091` reads the host half's own counter `refused` from the board's status line — a diagnostic read of the host's data, not of machine state; it belongs to the status line's classification (R0523 F7, R0528).

## S2 — The split that keeps behaviour bit-identical

### S2.1 What "one hand-off" can be

The Manifest says the host-facing halves "gather events for the next barrier" and "at the barrier every process publishes … the HAL-side models' host-facing halves the events they gathered" (`Manifest v2.1 §17.3`, lines 1971 and 1976). The events the machine half applies at a boundary are therefore **the host half's publication**: the queue's contents at boundary start, and — D4's rule, "computed from what the port accepted" — the recovery's synthesised events, which are a function of host-owned bookkeeping alone (`down`, `dev_pending`, `reset_pending`). The recovery is the host half's publication too; today the machine half merely holds the loop that walks it (`am_input_port.c:256-280`).

Four shapes were compared:

| shape | what | verdict |
|---|---|---|
| **T0** annotate only | keep the code, tag fields, whitelist the boundary's seven accesses in the check | rejected: a whitelist of the very accesses F13 names makes the check pass without separating anything |
| **T1** one pulled hand-off | the pop loop and the recovery move into one function of the host half, `port_take(port, cursor, &event)`, which yields the next published event (queue prefix first, then D4's recovery in D4's order); the boundary becomes tick, hook, `while (take) dispatch`, /KBRST | **recommended** |
| **T2** several pull functions | `pending`, `pop`, `recovery_begin`, `next_down`, … | rejected: six hand-offs, not one, and more text for checks to pin |
| **P** physical sub-structs | `port->host.*`, `port->mach.*` | rejected for now: every test site reading `count`, `refused`, `recovering`, … (S1 point 4) changes, for no behavioural gain; the physical split is *Components on Cores'* (S8) |

**T1 in detail** (the scratch implementation, X1; stages and lines refer to the patch):

- The cursor (`n`, `stage`, `code`, `dev`) is **the machine half's**, on the boundary's stack; the host half keeps nothing between calls.
- Stage 0 fixes `n = port->count` at the first call — exactly `n = port->count;` at `:232`, after step 1 (tick, hook) as today.
- Stage 1 pops: `*out = q[head]; head = (head + 1) % CAP; count--; n--` — each element taken and the head advanced **before** the caller dispatches it, as D3 requires (`:234-236`).
- At the end of stage 1, `if (!recovering) done; else recovering = 0` — the flag is cleared **at the moment the queue is exhausted, before the first recovery event**, exactly where `:256-257` clears it today. A push from a callback during the recovery therefore finds the queue reopened (T11 (a), `test_input_port.c:280-291`) and one during the pop loop finds it as closed as it was.
- Stages 2–6 yield, in D4's order, a BREAK per `down` bit in ascending code order (the bit cleared before the event is returned, the scan cursor in `cursor.code`, as the `for` loop's variable is today), BTN 0, SW 0, each remembered DEV_STATUS (`dev_pending[d]` read and cleared at its turn), and the RESET if `reset_pending`.
- The machine half dispatches each yielded event through the **same** `port_key` / `port_pointing` / `port_reset` for queue events and recovery events, so the observer and the record sink see one path.
- The hand-off is `static` in the same translation unit: no public symbol, no header change, no CMake change (`am_input_port.c` is compiled into the board at `src/hal/rpi4/CMakeLists.txt:511` and into three test targets at `CMakeLists.txt:2204, 2247, 2259`; a second TU would touch all four). The header gains only an owner tag per member (S4, rule R4).

After the split every write of a host-owned member is inside a host-group function (push, `port_take`), the machine group (`am_input_port_boundary`, `port_key`, `port_reset`, `port_pointing`, `port_record`) names none, and **the only call from the machine group into the host group is `port_take`**. `count` and `head` are written only inside host-group functions (push `++`, take `--`); there is **no word written by both groups** — the five multi-writer words of S1 are now written only on the host side, which is what a later core boundary needs (S8).

### S2.2 Evidence that T1 is trace-identical (X1, X2)

A differential harness runs HEAD's port and the patched port side by side on random sequences of pushes (MAKE/BREAK/STATUS over six codes, RESET, the five pointing kinds) and boundaries (field-closing or not), with the observer and the record sink **pushing from inside their calls** (0, 25, 50, 75 % of calls, seed-dependent; the observer's pushes are the admitted case of T11 (a), the record sink's are outside ADR-0070 D3's rule and are used only as stress). After every operation it compares: the queue (kind and fields), `head`, `tail`, `count`, `refused`, `recovering`, `down`, `refused_make`, `reset_pending`, `dev_pending`, both models (`memcmp`), the folded stream of record-sink, observer and `/KBRST`-callback calls, and the returned status. The queue capacity is a compile-time override in the scratch header so refusals are frequent.

| variant | capacity | boundaries | refusals | /KBRST resets | divergences |
|---|---|---|---|---|---|
| public `take` (X1 first form) | 8 | 301,119 + 750,447 | 5.9 M + 14.8 M | 115,565 + 289,007 | **0** |
| same | 2, 3, 64, 4096 | 301,170 each | 3 M … 777 M | 105 k … 127 k | **0** |
| the recommended static form (`port_cursor_t`, the patch as filed) | 8 and 4096 | 376,119 each | 7.4 M / 969 M | 144 k / 158 k | **0** |

Sensitivity: two seeded variants of the hand-off — the queue reopened at the *start* of the take, and `down` snapshotted and cleared at the start — **diverge in 300 of 400 seeds**, exactly the seeds in which callbacks push; so the harness sees the one corner where "snapshot at the barrier" semantics differ from D3/D4's pull semantics, and T1 does not have that difference. (The first run reported 300 divergences too, from a harness defect: it `memcmp`ed whole queue slots including the uninitialised padding of the stack-built `am_input_ev_t` union; corrected to a field-wise comparison before the figures above.)

The unchanged suite on the unchanged test file: `test_input_port.c` compiled against the patched `am_input_port.c` with the real header, `-Wall -Wextra -Werror`: **41 checks, 0 failures, output byte-identical** to the run against HEAD's file (X2). `test_board_hash` and `test_board_method` were **not** run here (they need the exporter and Oracle builds and read the ROM and ADFs in place); the harness covers their port-facing behaviour (record sink, recovery, /KBRST, refusals), and they are Gate 4's.

### S2.3 What else changes in the tree for T1 (found by running the guards on a scratch tree, X2)

A scratch tree with the patched port and the repository's guards: **check_input_boundary.sh fails (4)** (its anchors `n = port->count;`, `port->head = …`, `port->recovering = 0u;`, `if (port->recovering) {` are in the boundary body, `check_input_boundary.sh:153-157`) and **check_board_hash.sh fails (5)** (its `POP` and `RECOV` extractions of the boundary body, `check_board_hash.sh:189-190`); `check_kbd_reset.sh`, `check_pointing_integration.sh`, `check_input_integration.sh` and `check_uart_overrun.sh` still pass; checks (1), (2), (3), (6), (7) of `check_input_boundary.sh` and (1)–(4) and (6)–(11) of `check_board_hash.sh` still pass unedited. Baseline on HEAD: 8, 12, 8, 6, 10, 7 PASS for `check_input_boundary`, `check_board_hash`, `check_kbd_reset`, `check_pointing_integration`, `check_input_integration`, `check_hash_coverage`. So **two assertions are amended where they live** (ADR-0068 D8's rule for the guards that pin the order; ADR-0066 R-DN2): (4) now pins the boundary's order (tick, hook, the take loop, /KBRST) and, separately, `port_take`'s stage order (queue, flag cleared first, BREAKs ascending, BTN, SW, DEV_STATUS, RESET); (5)'s "the pop loop and the recovery both reach all three model calls" becomes "the one dispatch reaches all three, and `port_take`'s recovery stages yield each of the three kinds". The R0522 mutant "the recovery's RESET bypasses the recording call" can no longer be written (one dispatch path) — a strengthening.

## S3 — Amendment or new ADR; the registered rows

**Amendment A1 to ADR-0068, not a new ADR.** The tests that decide it:

- *What a component observes:* unchanged. The host half reads nothing of the machine before and after (S1.2); the machine half reads, at the boundary, the same events through a function instead of through fields.
- *When:* unchanged. Same boundaries, same order (tick, hook, events, recovery, /KBRST), same re-entrancy (S2.2, T11 (a) unchanged).
- *The refusal rule, capacity (4,096), type-ahead behaviour:* unchanged, and kept so deliberately (below).
- *The HAL boundary:* the same queue publication ADR-0068 D3/D4 ratified; what is added is a **named interior** (the hand-off) and an ownership statement. Because D3/D4/D8 name the pop loop and the recovery as the boundary's text (and the header says "Only `am_input_port_boundary` pops", `am_input_port.h:10-11`), the wording of those paragraphs and of check (4) changes, and Manifest §6.3 reserves that to Francesco — hence an amendment he ratifies, annotated inline as R0521/R0522 did, not a silent edit.
- A **new ADR** would be owed only if the refusal rule or capacity moved, or if a physical split (shape P) or a TU split were chosen for the effect on timing. None is proposed.

**C-0068-Q, R-0068-TA, R-0070-TX — do their triggers fire?** No.

| row | trigger as ratified | evidence | fired |
|---|---|---|---|
| C-0068-Q | "a sitting that reports a nonzero refusal count" (ADR-0068 §Register `:783-784`) | R0520 sitting 1: "`in_refused=0` throughout" (`releases/R0520_HAL_Models_Barrier/docs/gate4_board_sitting1.md:21`); R0522 sitting: `in_refused` 0 "on every status line", 17,702 fields, 1,613 events (`releases/R0522_Board_Hash/docs/gate4_board_sitting.md:25`) | **no** |
| R-0068-TA | "a sitting that reports a stuck key with a nonzero refusal count" (`:774-776`) | no refusal was reported in either sitting, so the second clause is unreachable | **no** |
| R-0070-TX | "in a compared window, `in_refused`, `bh_waits` or `bh_drops` above 0, or `bh_max` ≥ 19,967 µs" (ADR-0070 §Register `:251`) | `in_refused`, `bh_waits`, `bh_max`, `bh_drops`, `tx_stalls`, `uart_rx_overruns` all 0 on every status line (`gate4_board_sitting.md:25, :48-50`) | **no** |

They stay **OPEN, owner *Independent Components*, triggers unchanged** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:102, :106-107`), and **the refusal rule is not changed in this release** (Smallest Correct Change, Manifest §6.5; and any change of it is a change of what the models receive: a new ADR). Disclosed limits of the evidence, so "not fired" is not read as "cannot fire": both sittings used keyboard and joystick only (no mouse: R-0070-MOUSE), the hash image refuses the disk swap (ADR-0070 D1), and the refusal path needs about 1.78 s of saturated input inside one stop (ADR-0068 D4); so the board has **never exercised** a refusal — it is exercised on the host only (T5, T11 of `test_input_port`; T3 run A of `test_board_method`, ADR-0070 D9). T1 reproduces the rule verbatim (S2.2), which is why it neither helps nor hinders those rows.

## S4 — `tests/check_component_observation.sh` (R-IC-OBS)

**Purpose.** R0523 F16: no structural check forbids a *read* of another process's data; the existing ones cover the *assign* side (`check_denise_process_structure.sh` (18), `:290-315`) and reach (`check_bus_discipline.sh:106, :145`: no `am_cpu`, no timed accessor, no `am_bus_*` in the participant TUs). The Roadmap's acceptance — "reads nothing but its record (§17.3 (a)–(d))" as "a structural check, not a test" — is **L1** in R0523's sense (S3 there): a unit's functions read only their arguments, their own struct and `const` tables. The script is that check, one *row* per component; each later release adds or tightens its row.

**Parsing** (all precedented): comment-stripped text, a stripper that yields nothing fails the check (R0387's rule; `check_input_boundary.sh:64`, `check_hash_coverage.sh:70`; or `cc -fpreprocessed -dD -E` as `check_denise_process_structure.sh:68`); a function body from its column-0 definition to the first column-0 `}` (`fbody`, `check_input_boundary.sh:75`); struct members parsed from the header by perl as `check_hash_coverage.sh:85-130` does (declarators, arrays, pointers) — **extended to function-pointer members** (`void (*observer)(void *ctx, am_kbd_event_t ev);`, `am_input_port.h:97-99`), which that parser rejects today.

**The rules** (each row selects which apply):

| rule | text | how |
|---|---|---|
| **R1 reach** | the group's code names no identifier of another process: `am_(machine\|chipset\|bus\|cia\|drive\|memory\|cpu\|denise\|paula\|timing)_[a-z_]+` types, calls or objects, nor `g_machine`, except the row's named allow-list | grep on the group's stripped text |
| **R2 receivers** | every `X->` / `X.` receiver in the group's code is in the row's allow-list (the component's own struct pointer and by-value locals) — a field read of another process needs a receiver, so this is "reads nothing but its arguments and itself" in grep form | receiver census per function; checked on the real files, e.g. `am_input_bridge.c`: only `b`, `ev`; the port's host group: `port`, `e`, `ev`, `out`, `cur`; `am_denise.c`: `den`, `rec`, `row`, `e`, `out`; `am_paula.c`: `p`, `rec`, `e`, `a`, `b`, `s`, `out` |
| **R3 state** | file-scope non-`const` objects of the row's TUs are exactly the row's list | declaration grep; `am_input_port.c` and `am_input_bridge.c`: none; `kbd_input.c`: `g_bridge`, `g_port`, `g_disk_select` |
| **R4 owner** | for a struct with an **owner tag per member** (the header's member comments, e.g. `/* host */`, `/* machine */`), every member has exactly one tag (the R0521 coverage rule: a new member forces a decision); a function classified in a group names no member tagged for the other group; **a function in no group fails**; the only call from the machine group into the host group is the hand-off | parse tags from raw header text, then per-function grep of `port->member` |
| **R5 exceptions** | a known open violation is a **named exception** carrying its register row and owner; the check passes only if the hit exists exactly as listed, and a listed exception that no longer matches **fails** ("remove it"), so an exception cannot outlive its repair nor a new violation hide among old ones | table in the script |

**Rows now.**

| row | TUs / functions | rules | notes |
|---|---|---|---|
| **C1/C2 board, host half** | `src/hal/am_input_bridge.c` (whole file); `kbd_input.c`: `sink_event`, `sink_reset`, `sink_pointing`, `kbd_input_poll`; `am_input_port.c` host group: `am_input_port_push_key/_reset/_pointing`, `port_take`, `port_closed`, `port_refuse`, `port_enqueue`, `bit_get/bit_set/bit_clr` | R1 (also: no `am_kbd_*`, `am_pointing_*` call, no `kbd`/`ptr`/callback member), R2, R3, R4 | passes today except the port's R4 (the seven reads, S1.3) until T1 lands |
| **C1/C2 board, machine half** | `am_input_port.c`: `am_input_port_boundary`, `port_key`, `port_reset`, `port_pointing`, `port_record`; `kbd_input.c`: `observe_key`, `record_sink` | R4 only (names no host-owned member; calls only the hand-off); *not* R1/R2 — a machine-facing step may touch the machine (§17.3: it runs at the barrier); its reach stays `check_input_boundary.sh` (1), (6) | wiring (`am_input_port_init`, `kbd_input_init`, `_bind_*`, `kbd_input_port`) exempt by name: single-threaded setup before the run |
| **C1/C2 exporter, host half** | `tools/refexport/refexport.c`: `rx_parse_event` | R1, R2 (receiver `ev` only) | the script loader is inline in `rx_run` and is not separable without moving code: not covered, not moved (Smallest Correct Change) |
| **C6 Denise** (prior art folded) | `src/machine/am_denise.c` | R1 (0 hits today), R2, R3 with exception **F4** `g_clx_hits_lut`/`g_clx_hits_ready` (`am_denise.c:756-757`, owner R0526) | assign side stays `check_denise_process_structure.sh` (18); reach stays `check_bus_discipline.sh`; the record's read-only rule (F3 `replayed_n/replayed_hpos`) and the ring flag (F5) are R0526's, not added now |
| **C7 Paula's output** (prior art folded) | `src/machine/am_paula.c` | R1 with the one named allowance `am_chipset_audio_output_t` (the published output-stage record, `am_paula.c:260, :347`), R2, R3 (only `const` tables, `am_paula.c:167, :174`, and the function-local `static const` at `:268`) | F5/F6 are L2 and the back-edges are R0527's |

"Folded in as prior art" means: the new script **runs** R1–R3 over the Denise and Paula TUs now (they hold today, with F4 the one listed exception) so the instrument is exercised on three components before R0526/R0527 depend on it; the older checks are **not** weakened or moved, and no new Denise/Paula rule that fails today is added by this release.

**Not covered, by design:** L2 (what the *driver's schedule* hands a component) — each component's ADR; the board's reads at the status line and LED (`guest.c:877, 1045, 1060-1147`, F7) and `main.c:2091` — R0528's classification; they are not in any row, so the script does not claim them.

**Prototype (X3).** `own_proto.sh` (R4 only, groups hard-coded) on HEAD's `am_input_port.c`: **FAIL, 7 pairs, all in `am_input_port_boundary`**; on the patched file: **PASS, 0**. A receiver census (R2) over `am_input_port.c`, `am_input_bridge.c`, `kbd_input.c`, `am_denise.c`, `am_paula.c` gives the small allow-lists above — the rules are expressible; the script itself is Gate 3's.

**Mutation testing** (as R0522's `check_board_hash.sh`: scratch copies of `src/hal`, `src/machine`, `include/aminds`, `tools/refexport`, the scripts; the unmutated copy must pass; each mutant must fail on the rule it targets; the runner and its log live in R0524's own `tests/host/` and `logs/`). Mutants planned, all must be killed: **R1** a push function calls `am_kbd_post_event`; the bridge names `am_machine_t`; a sink reads `g_machine.timing`; `rx_parse_event` reads `s->m`. **R2** a push function reads `port->kbd`; the bridge dereferences `m->`; `kbd_input_poll` reads `g_bridge.held` through a second receiver. **R3** a file-scope `static int` in `am_input_port.c`; one in the bridge. **R4** the boundary reads `port->count`; the boundary writes `port->down`; a push function reads `port->observer`; `port_take` reads `port->kbd`; a member added to the struct without a tag; a function added to the TU in no group; the boundary calls `am_input_port_push_key`; `port_take` calls `port_key`. **R5** F4's object renamed (stale exception), a second file-scope object in `am_denise.c` (unlisted). **Instrument** the comment stripper returns nothing (must FAIL, not pass); the header's tag table missing. Plus **negative controls**: the real tree passes; the scratch copy with the patched port passes.

## S5 — The evidence that stands in for the Oracle

**The Oracle is blind here, and the acceptance run does not touch the port at all.** The three golden manifests carry 0 `E ` lines and `releases/R0517_Line_Loop/tests/host/acceptance.sh` passes no `--script` (R0523 S1.8); beyond that, the host exporter never uses `am_input_port` (`ADR-0068 D6`), so the acceptance set, the Oracle's verdict and the barrier hashes of the three titles **cannot move** under this release by construction — `src/machine/` and `tools/` are untouched. They are still run (the milestone's standing constraints, `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:55-59`) and are not the evidence for *this* change. The evidence is:

| must stay byte-identical (files unedited) and pass | what it pins here |
|---|---|
| `releases/R0520_HAL_Models_Barrier/tests/host/test_input_port.c` (41/0; X2 already shows 41/0 on the patched port, output byte-identical) | the port's whole contract: T3 order at a field-closing boundary, T4 /KBRST twice, T5 refusal and recovery (incl. the type-ahead's $FA and R-0068-TA shown), T11 re-arm from a callback, refused DEV_STATUS, refused RESET at a field-closing boundary, T13 the failure path |
| `…/test_hal_boundary.c` (49/0) | the machine side and T8 (both exporters on one script); independent of the port — a regression guard that nothing outside the port moved |
| `releases/R0521_Exporter_Record/tests/host/test_exporter_record.c` (38/0) | the grammar and the exporter's `E`/`F` lines and AMBAR2 — the host-side reference of what the models receive |
| `releases/R0522_Board_Hash/tests/host/test_board_hash.c` (34/0) | T1 the record sink: one record per entry-point call, pop and recovery order, results; T7 the fold |
| `…/test_board_method.c` T3 (30/0 in all) | **the board's loop on the host with the real `src/hal/rpi4/board_hash.c`, the real `am_input_port.c` and `am_input_record.c`** (`CMakeLists.txt:2257-2261`; the test's header comment): scripted live input incl. a refusal recovered with BREAKs, a DEV_STATUS, a RESET, a type-ahead overflow, /KBRST, then `tools/board_compare.sh` → PASS. The test file is unedited; its CMake target keeps listing the same single port source (T1 is one TU) |

**New tests, in R0524's own `tests/host/`** (CLAUDE.md: a release's new tests live in its own directory; reuse by including):

1. **`test_input_halves.c`, T1 — the differential**: a **verbatim copy of HEAD's `am_input_port.c`** kept in that directory as the reference model of the refactor (sha256 recorded in the release notes; compiled with symbol renames, X1's recipe), against the new port, on random push/boundary sequences with pushes from inside the observer (the admitted case, T11 (a)) and, as stress beyond the admitted use, the record sink; never from `on_machine_reset`; the comparison list of S2.2. The real capacity (4,096) is reachable with burst pushes, so the test uses the real header; a long run with the capacity forced small stays a scratch figure (S2.2) unless Gate 2 wants the `#ifndef` in the header — not proposed.
2. **`mutate_component_observation.sh`** — the mutation runner of S4 (not a test of the machine; the instrument's own check).

Nothing else is added ("no useless tests"): the existing suites already pin the contract; the differential pins *this refactor* against the code it replaces, and is retired with the reference copy once the release is frozen only if Francesco asks — it is cheap and stays by default.

## S6 — Does the board image change; is a sitting owed

**The image changes.** `src/hal/am_input_port.c` is in every board image (`src/hal/rpi4/CMakeLists.txt:511`), its text changes, and the hash image's banner carries the commit identity (ADR-0070 D6). Expected delta: a few hundred bytes **[inferred]** (R0522's sink added +216 B to `r0522-bench`, 885,924 B, `gate3_implementation_notes.md`). Owed by the standing rule for any image that changes: the boot check **40/0** on `r0524-bench` and `r0524-hash`.

**A board comparison sitting (ADR-0070, `tools/board_compare.sh`): owed by the letter? No.** The milestone's rule is "a release that changes what the board computes owes a board comparison" (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:55-59`). R0524 is designed — and S2.2 tests — to change nothing the board computes: the same events reach the models at the same boundaries, so the barrier hash, the `[BI]` stream and the `[BH]` folds are identical for any capture. The board-specific code on this path (`kbd_input.c`, `main.c`, `guest.c`: decode, wiring, the sink, the callbacks) is **not edited**; the only code that differs between host and board is compiled from the same source file as the host tests (`am_input_port.c`, `am_input_record.c`, `board_hash.c` in `test_board_method`, `CMakeLists.txt:2257-2261`).

**Honest limits.** (i) The host T3 run drives the pushes synthetically, at points the harness chooses; it models the board's drain cadence but not the RP2040 stream, the interleaving of real wait hooks or the PL011. (ii) A defect that only the cross-compiled aarch64 bare-metal build exposes (a miscompile, an alignment or a `.bss` effect — none is expected from a 60-line change in plain C) is caught by the boot check only if it breaks boot. (iii) The refusal path has never run on the board at all (S3); this release does not change that.

**Proposal (decision in the question below).** Freeze R0524 on the host evidence plus 40/0 on both images; **carry the board comparison to the first sitting the milestone owes anyway** — R0525's, whose disk-swap path needs a new hash image and a sitting for R-0070-SWAP — building that sitting's image on top of R0524's code, so the first real-board run of the split port rides a sitting that exists regardless and costs no extra of Francesco's sessions (his scarcest resource). If he wants the board to have run the split port **before** R0525 builds on it, the **minimal sitting** is R0522's D7 step 3 alone: `r0524-hash`, keyboard and joystick play, one Ctrl-Amiga-Amiga, ≈ 6 minutes, `tools/board_compare.sh` → expected `PASS over n fields` with `in_refused=0`; the cost runs B/H of D7 step 1 are **not** needed (S7).

## S7 — Cost

Per boundary the machine half now makes one more call (the take) and zeroes an 8-byte cursor; per push nothing changes. **Measured on the host (X4):** one boundary with an empty queue, `-O2`: 2.05 ns (HEAD) → 2.99 ns (patched, the hand-off a plain function in the same TU, i.e. an upper bound if the compiler does not inline it): **+0.95 ns per boundary**. The board takes about 15,650 boundaries a second (312.5 lines × 50.08 fields, at most one per step that closes a line, `guest.c`'s watch): +15 µs per second of real time = **≈ 0.0015 %**; even 10× slower per call on the Cortex-A72 bare-metal build (**[inferred]**, not measured) is 0.015 %. R0460's standing image-level variance is **6.3 %** (`releases/R0522_Board_Hash/docs/gate4_board_sitting.md:48`) and R0522's stated hash cost ≈ 4 %: this is **three orders below anything the board can resolve**, so no cost run is proposed on the board; the host micro-benchmark's figure goes into the release notes at Gate 4 as a number, not as a pass criterion. R-DN6 (the board's shortfall in play, `ratio` 88–92) is untouched in cause and in size.

## S8 — Positions the amendment starts from (outline in the release document)

1. **A1 to ADR-0068 D3/D4/D8**, no new observation, no new timing; D4's rule, order, capacity and the type-ahead limit restated as unchanged by reference.
2. **The hand-off is one function** of the host half, pulled by the machine half at the boundary; its yield order is D3's (queue prefix fixed at the first pull, head advanced before dispatch) then D4's recovery (the flag cleared first, before the first recovery event).
3. **One struct, one translation unit**; each member tagged *host*, *machine* or *wiring*; no word has two writing groups after the split.
4. **The recovery is the host half's publication** (a function of host-owned bookkeeping), applied by the machine half through the one dispatch.
5. **Rows stay**: C-0068-Q, R-0068-TA, R-0070-TX open with their triggers (S3); A-0068-AUDIT's input part recorded PASS; R-IC-OBS closes at the freeze; **a new row, R-IC-PORTCORE** (owner *Components on Cores*, trigger its Gate 0): the port is one object on one core; across cores `count`, `recovering` and the recovery words need single-writer counters or epochs, and the pointer `main.c:2091` reads (`refused`) an atomic read — the split of R0524 makes that change local to the host-group functions.
6. **The check is L1 only**; L2 is each component's ADR (S4).

## S9 — Limits and inferences

- The harness (X1) tests the port **in isolation with unbound models** and an initialised machine for `am_machine_reset`; the models' bound behaviour (CIA, chipset) is covered by the unchanged `test_input_port` (41/0, bound models, X2) and by Gate 4's suites. The harness's random generator is a fixed LCG (reproducible, seeds 1…400); it is not exhaustive and was designed around the two orderings D3/D4 care about.
- X2 ran `test_input_port` only; `test_board_hash` and `test_board_method` were not run (ROM and ADFs are read in place by them; the rule is not to read their bytes here).
- Sizes, the image delta and the per-call time on the Cortex-A72 are **[inferred]**; the 2.05 → 2.99 ns figures are one host's (arm64 Linux, `-O2`, three repetitions: 2.05/2.04/2.04 and 2.98/2.99/2.99).
- The receiver sets of S4 are a census of the current files, not a run of the future script.
- The two stale citations of R0523 F17 are unchanged and not touched here. No new drift was found in the lines this record cites; ADR-0068's text citing `main.c:2155, 2395` (D4 context, fact 2) is the history R0523 already noted.
- Not covered by this record: disk I/O (R0525), Denise and Paula (R0526/R0527), presentation (R0528), the serial far end (Q1 of R0523).
