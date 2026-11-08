# R0555 — Gate 2, attempt 2: blind architecture review

- **Reviewer:** `gate-architecture-review`, Opus 5.5 (`claude-opus-5-5`), effort high (read by the reviewer from `~/.claude/settings.json`). No fallback was observed.
- **Reviewed:** branch `r0555-gate0` at `d9de6802`:
  - ADR-0085 rev 2;
  - Manifest v2.2 rev 2 against v2.1, and the covering note;
  - attempt 1 and his "(b)";
  - F1–F13 and the prototype patch;
  - the cited ADRs and the pre-change code.
- **What it ran:** it modified no file, ran no build and wrote no scratch file.
- Recorded by the session (Opus 5.5). Every finding, citation and fix is kept; only the layout is condensed.

**VERDICT: FAIL** (a recommendation; approval is Francesco's).

- **The design holds.**
  - D2 is deterministic on the serial, deferred and cores schedules. The reviewer checked reads inside steps that close lines, a `RESET` instruction in L−1 or L, a machine reset, `/KBRST`, the reset filter, E1, the lock and a stall.
  - D4 holds: no reachable lost or duplicated row or sample, no re-entry, no ring overflow through the machine API.
- **It fails** on one §6.4 citation defect (B-1). The defect is small to fix but material to what Francesco weighs.
- **The re-attempt** is a narrow revision covering B-1 and C-1–C-9. The design is not sent back.

## BLOCKING

**B-1 (§6.4) — "No title in scope reads `CLXDAT`" is not carried by its citation.**
- **Where:** Manifest v2.2:16 and :1983; ADR-0085:85, :291, :328 (R-CLX-WAIT); covering note :62.
- **The evidence:** F1 (`gate0_findings.md:15-20`) and R0516's counts measure four titles. "In scope" is the Manifest's word for Roadmap scope (v2.2:11), and many A500 OCS titles test collisions through `CLXDAT`.
- **Why it matters:** the claim is the stated reason the new in-line wait is acceptable.
- **Fix:**
  - write "no title of the acceptance set, nor *Spooky Town*, reads `CLXDAT` (R0516's counts; R0555 F1)";
  - state the cost for titles that read it: each read waits until Denise has replayed L−2, up to her lag (at most P records; 44 lines measured, F11), roughly one v2.1-style drain; the board cost is unmeasured;
  - set R-CLX-WAIT's trigger to "the first sitting of a title in Roadmap scope that reads `CLXDAT`".

## CONDITIONS

**C-1 — Manifest v2.2 contradicts itself in places neither amended nor listed.**
- §15.6 (:1848): "at the barrier by the merge"; "read only what the bus process publishes at the barrier … Denise her per-line collision deltas"; "no wait inside a line exist".
- §17.3's observe rule (:1977): (a)–(d) and "These dependencies are the line's only ones". The 68000's read now needs Denise's result for L−2, obtained inside the line, and "A process that needs a result none of (a)–(d) can give has found a design error" condemns D2.
- §17.3 positions (:1979): "what crosses is published at the barrier".
- §17.3 at the barrier (:1981): "Denise her per-line collision deltas for the line before".
- §17.5 (:2021): "across processes, ordering is the barrier and its merge".
- Appendix A, *Scanline Barrier* (:3970): "all components publish".
- "Record queue" is defined only in the revision entry (attempt 1's C3 residual).
- The W image's worker waits on core 0 (ADR-0081 A1-18), against "Denise needs nothing from the bus process" (:1983).
- **Fix:** an (e) in the observe rule ("at a `CLXDAT` read in line L, Denise's collision results for lines ≤ L−2"); v2.2 parentheticals at each place; the record queue defined; the revision entry's section list and the covering note updated.

**C-2 — ADR-0072 D1 is contradicted but not listed.** Its rule (`0072:31`, `am_present.h:19-24`) is "no word has two writers; no counter ever rewinds".
- `hold` is set by the drain and cleared by five entry points.
- `pulled`, `mk_last` and `del_close` are also written by cores start and by the S → P switch.
- `mk_r = mk_w = 0` rewinds.
- **Fix:** either amend the rule explicitly (row 8, R17), or keep it:
  - at S → P, set `mk_r := mk_w` instead of zeroing;
  - replace `hold` with an epoch pair (the drain writes `hold_at`, the entry points increment `entry_epoch`; the drain is held iff they are equal);
  - have `am_bus_deliver_rows` re-base `pulled`.

**C-3 — D4.6 (e), the P → S switch, names a delivery that no code makes.**
- `am_machine_cores_set_class` → `am_bus_cores_drain_switch` (`am_machine.c:1576`, `am_bus.c:1826-1829`) spins and pulls rows. It makes no `am_bus_present` call.
- Adding one changes ADR-0072 D3's caller list and the R16 (b) pin, against D4.3 and row 8.
- Without one, the next drain runs in an S field as "today's", delivering all samples and then all rows regardless of marks and the hold.
- **Fix:** name the call and amend R16 (b) in row 10, or specify the first S-field drain.

**C-4 — P1 is false after an S → P switch.**
- `set_class(p=1)` stores no `pub` (`am_machine.c:1573-1574`), and S fields replay without publishing, so `pub` is stale.
- A `CLXDAT` read in a P interval before its first line close waits for `den_serial − 2` > `pub`. In `AM_CORES_CHECK` builds `cores_check` P1 aborts (`am_bus.c:1675`).
- The wait returns at once (`replayed` = `den_serial − 1`), but D2.2's and D9.3's "`bound < pub = den_serial − 1`" is false there.
- **Fix:** at S → P, release-store `pub = den_serial − 1` (it equals `replayed`, so the worker stays idle), amending ADR-0080 D8.4 site 2 (row 13). Add a T-CLX case in a SWITCH+CHECK build.

**C-5 — ADR-0067 D3 (ii) is contradicted but not listed.** It says "Every tap's sample is therefore delivered by the end of the step that executed the tap … the board's guest loop" (`0067:199-202`). Under D4 samples wait behind the marks and the hold. **Fix:** an amendment row.

**C-6 — R-EXP-INLINE is understated.**
- **(i) When it fires:** whenever an inline drain delivers a marker row of an incomplete group, or delivers past a held group. That happens when the rows pulled within one driver read reach `AM_PRES_ROWS`: a step of about 512 − P = 256 lines under cores, against 512 on serial (ADR-0080 A-T's own "256 under cores", `0080:289`).
- **(ii) Whether the result is fixed:** whether it fires, and which rows the F line then holds, depends on Denise's progress. The cores exporter's F lines vary from run to run in that construct, so "visible, never silent" does not hold for a single run (§17.8: "one run suffices").
- **(iii)** D1.2 states no exception; D4.9 does.
- **Fix:** restate the row and add the exception to D1.2; cite *Spooky Town*'s peak step and `row_peak`; define T-PFULL as comparing per-sink streams, not partitions; drop D4.7's appeal to ADR-0072 D5's "output-identical".

**C-7 — Four D10.2 restatements are wrong or unsupported.**
- **(a)** The cores exporter keeps advancing past the serial run's stop, with `ev_field` ahead of `s->field` by the lag (`refexport.c:465-467`, `:557-561`). It applies and prints events of frame ≥ the serial's final `ev_field`, so the serial E stream is a **prefix**, not equal.
- **(b)** A-T's "compared in total order" drops ADR-0080 A-T's limit (cross-sink order is exact only where no inline drain fires). D4.9 needs the same limit.
- **(c)** The barrier and write counts are on a separate `barriers … writes …` line (`refexport.c:592`), not on END.
- **(d)** P + 313 + 1 is asserted, not derived. Derive it: roughly P + 1 lines plus one advance.

**C-8 — D10.3's "`fqw` = 0 with delays off" is host-scheduling-dependent under v2.2** (a descheduled worker thread lets the queue fill, with exact output; §17.5). **Fix:** make it informational on the host, or state the host conditions (pinned and isolated threads) with a re-run rule.

**C-9 — The latency bound the Manifest delegates is never stated.** The Manifest's "later by a bounded amount the implementing ADR states" (v2.2:17, :1984) meets ADR-0085's "later" (D1.3 (c)). **Fix:** state it, e.g. an item reaches its sink at the first driver read after Denise has replayed its step-group's close: at most P records behind the bus process, plus one held field end.

## NOTES

- **N-1:** the prototype is not revision 2's design. F8–F13 measured the v2.1 bound recorded at the boundary (`nowrap_prototype.patch:284-318`), a hold not cleared at reset or attach, and no D4.7. Revision 2's D2 bound and D4.4 (i′)/D4.6/D4.7 are unprototyped. Say so under Evidence. Gate 3/4 must re-run the Oracle (four titles, `/KBRST`, T-PFULL) and the board's F/K images on the real implementation.
- **N-2:** D2.6 should name the lock wait's expiry too. `site=read` must derive from the wait's name: the board prints `site` from its caller (`guest.c:965`). State whether `am_cores_stall_t` gains a field.
- **N-3:** D3.1 and D2.1 orphan `wrap_pending` and `wrap_serial` (`am_bus.h:698-699`) and `step_close_*` (`:659-661`). If they are removed, the ON size changes; state that they are kept, or re-pin.
- **N-4:** on the deferred schedule the read's sync replays and delivers rows and samples inside the CPU read (`am_bus.c:1405-1410`), with `on_frame`'s guard taken from the timing at the read (`:1578`). That is a new in-read callback site, of R-PA5's class. Restrict D1.2's sink claim to serial against cores, or specify the deferred case.
- **N-5:** the sync is a no-op when `memory->bus == NULL` (`am_memory.c:862`). It is also reached from `am_memory_prefetch_read16`, which makes no bus cycle (`:1297-1316`). State both.
- **N-6:** T-CLXSEQ's `mw > 0` needs Denise to lag: specify delays or count `wait_n[MERGE]`. T-CLX's predicted set must include the cascade (an early read clears the bits, so the next read differs too).
- **N-7:** `am_machine_cores_stop` with marks pending (`am_machine.c:1551-1563`) is unspecified.
- **N-8:** frozen tests and checks to amend in place:
  - R0541's `test_cores_merge.c`, `test_cores_fa.c`, `oracle_cores.sh` rule (6), `test_cores_stall.c`, `test_cores_live.c`, `mutate_cores.sh`;
  - R0542's `test_k_instrument.c`;
  - `check_cores_structure.sh` CS6, `check_cores_log_grammar.sh` (`site=read`), `check_denise_process_structure.sh` (14), `check_component_observation.sh` R16/R17;
  - `run_guest_hash.c`.
- **N-9:** §17.6's headline "late by up to one line" is shorter than the window it defines (from clock c of line N to line N+1's last clock: up to two lines less one clock). The flaw is inherited from v2.1's "one line and a step".
- **N-10:** the covering note should say why a §17.3 change sits in *SIMD Paths* (his request; R-SPEED-SPOOKY is owned here) and why no Roadmap edit is needed.
- **N-11:** `g_pres_log` (`main.c:1593`) grows by about 32 KB of BSS: check the board's memory map at Gate 3.
- **N-12:** the alternative "merge wait kept, wrap wait removed" is not listed (F7 implies it gains nothing).

## Attempt 1's findings

- **Resolved:** B1-B6; C1, C2, C4-C11, C13; N2, N4, N5, N6.
- **Partly resolved:** C3 (see C-1) and C12 (see C-7).
- **Not resolved:** N3 (carried as N-8).
- **Moot:** N1.

## Re-attempt

A narrow revision of the three documents covering B-1 and C-1–C-9. B-1's corrected wording changes what Francesco weighs, so he should see it before ratifying.
