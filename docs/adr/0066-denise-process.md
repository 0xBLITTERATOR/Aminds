# ADR-0066 — Denise's process: the per-clock line record, the replay one line behind, and the collision delta

- **Status:** **RATIFIED by Francesco 2026-10-03** ("OK ratifico ADR‑0066"; revision 8) — Scanline Skeleton milestone, R0518, decision 4 of R0516's seven. Seven blind Gate 2 reviews preceded ratification; their history is in `releases/R0518_Denise_Detached/docs/adr_history.md`, not here. **This ADR amends ratified ADR-0063, ADR-0044 and ADR-0037 in the clauses §Amends lists; the ratification covers those amendments, annotated inline in the three ADRs in the ratification commit.** Implements Manifest v2.1 §17.3 (Denise one line behind; her collision bits into barrier N+1 under Erratum E1), §17.6 (the `CLXDAT` residual), ADR-0063 D1 (3), D2 (a)–(b), D4 (b)–(c) as amended.  **Amended by ADR-0067 (R0519, ratified 2026-10-03)** in the clauses that carry its inline note.
- **Scope:** the new machine's Denise (`src/machine`), the display sink's delivery, the exporter's field assembly. The Frozen Reference and Denise's cycle-level ADRs — ADR-0037 (playfield), ADR-0038 (sprites), ADR-0039 (collisions), ADR-0042 (quiescence flags), ADR-0051 (collision LUT), ADR-0053 (hoists), ADR-0054 (the deferred quiet run) — keep their arithmetic **as code**, moved into the process (ADR-0054 D1/D4's mechanism — the pending run, the flush, `am_chipset_denise_sync` — is retired for the new machine and stands for the Reference); the clauses this ADR amends (ADR-0037 D5/C3's accessor and lifetime, ADR-0044 D2's sink boundary, ADR-0063's listed clauses, R0517's spec) are named in §Amends.

## Context

The Reference already runs Denise **deferred** (ADR-0054 D1): `den_tick`'s
per-clock work is appended to a pending run inside one line and replayed
at the first observation or input change — an input write through
`am_chipset_custom_write` to Denise's whitelist, a plane-1 landing
overflow, a `CLXDAT` read, the line boundary. The contract that makes the
deferral invisible is *"no input changes between a deferred clock and its
replay, because every such write flushes first"*. Manifest v2.1 removes the
flush: Denise is a separate process that sees the bus process's results
only at the barrier. So the record must carry **the inputs with their
clocks and their phase within the clock**, and the replay must apply each
input at its clock and phase to an image of the registers that is Denise's
own — then nothing can change between a deferred clock and its replay,
because the replay owns the registers it reads. The one observer the
Reference flushed for, the `CLXDAT` read, is the residual §17.6 discloses:
the acceptance set never reads it
(`releases/R0516_Skeleton_Gate0/docs/register_access_counts/`).

**What `den_tick` and its callees read** (`am_chipset.c` 7600–9700; R-SK1
of ADR-0063): *inputs* — `bplcon0`, `bplcon1`, `bplcon2`, `diwstrt`,
`diwstop`, `den_color[32]`, `clxcon`, `bpl_dat[6]` (read by `den_load` at the
plane-1 trigger — the landing in `bpl_tick` and a `BPL1DAT` register write
both call it), `spr_pos/spr_ctl/spr_data/spr_datb[8]` and `spr_armed[8]`
(written through `am_chipset_custom_write` by the CPU, the Copper and
sprite DMA alike — ADR-0054 F-DD2), the two quiescence flags `den_pf_quiet`/`den_spr_quiet` (ADR-0042 D1 and D2: set by `den_tick`'s end-of-tick predicates, cleared by writes and loads), (`bpl_vertical_open` and `den_window` read `diwstrt`, `diwstop` and `vpos` only — no `den_*` function reads LACE); *own
state* — `den_hist`, `den_sr`, `den_sr_left`, `den_hold`, `den_out`,
`den_units`, `den_cur`, `den_line/den_code/den_spr`, `den_line_vpos`,
`den_done_*`, `spr_sr_a/b`, `spr_sr_left`, `spr_out`, the collision LUTs,
`clxdat`; *nothing from `am_timing_t`* but the `hpos`, `vpos` passed in.
Nothing outside `den_*` reads Denise's state except the `CLXDAT` read
(ADR-0054 F-DD1).

**The order within one colour clock, in the Reference** (`am_bus.c`
`enter_one_cck`, `am_chipset_tick`, `am_bus_cpu_cycle`): the timing
advances to clock h; the engines tick in the order `aud, dsk, ser, bpl, cop,
spr`, then `den_tick(h)` is appended to the pending run, then `blt`; the
68000's access, if granted at h, happens **after** the tick, and its write
flushes the pending run — which already holds h — before applying, so **a
CPU write stamped h takes effect from h+1**; a `RESET` instruction runs `am_chipset_reset` after `am_cpu_execute_instruction` returns and before the step's remainder is charged — at the last grant's clock, likewise after `den_tick(h)` — dropping the pending run with h in it. The landing (`bpl_tick`), a Copper
`MOVE` (`cop_execute`) and a sprite DMA delivery (`spr_deliver`) all come
**before** `den_tick(h)`. The record must carry this phase.

## Decisions

### D1 — The line record: every Denise input, with its clock and its phase, from the bus process

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** The by-name list of bus-side record state untouched by `am_chipset_reset` and `am_bus_reset` also covers the sample ring's read index and the delivering flag; the records now also carry Paula's entries, a second list (ADR-0067 D2).

The bus process appends to the **record of the current line**. The bus-side record state — `line_serial`, `last_reset_key`, the two records — lives in **`am_bus_t`**, and **neither `am_chipset_reset` nor `am_bus_reset` touches it** (it is outside the "every field its own reset line" discipline, by name): the serial never restarts. A line is identified by a **line serial** the bus process owns and only ever increments — one per line it enters, never derived from `cck`, which a machine reset (`am_timing_reset`) sets back to zero — together with the beam's `(frame, vpos)` at the line's start (for the record a machine reset opens, taken after `am_timing_reset`). The new machine is **PAL only** — every line 227 clocks, ADR-0040 — and refuses the NTSC profile at init; the replay runs to the record's last clock, 226. The record also carries the **first clock the bus process executed in the line**: 1 when the line starts at the timing's origin (`cck` 0 — after `am_machine_init` or `am_machine_reset`, since `am_timing_tick` increments before `am_chipset_tick` and the origin is never ticked), 0 otherwise.  It appends: **(a)** every
`am_chipset_custom_write` to a register of `den_input_select`'s set —
`SPR0POS…SPR7DATB`, `COLOR00–31`, `DIWSTRT/STOP`, `BPLCON0/1/2`, `CLXCON`,
`BPL1DAT` — as `{hpos, phase, select, value}`, where **phase is defined by position, not by writer**: a write made inside `am_chipset_tick` before Denise's former slot (the Copper's `MOVE`, sprite DMA's delivery, the landing) is `ENGINE`; any write made outside the tick (the 68000's, a harness's, the board's bench writes) is `CPU` — the positional rule reproduces the Reference for every writer there is; a `BPL1DAT` entry **carries the six live `bpl_dat` words** as they stand after the case has assigned `bpl_dat[0]`, because `den_load` reads all six
at that trigger and planes 2–6 land between plane-1 landings without any
entry of their own — this is how ADR-0063 D2 (b)'s "a separate Denise must
receive `BPL2DAT–BPL6DAT`" is met, and no separate `BPL2–6DAT` entries
exist; **(b)** every plane-1 landing in `bpl_tick` as `{hpos, ENGINE,
LANDING, bpl_dat[0..5]}`; **(c)** every reset, in two kinds: the `RESET` instruction as `{hpos, CPU, RESET_INSTR}` at its last grant's clock; a **machine reset** (`am_machine_reset`, including the board's /KBRST step at a barrier) as `{hpos, CPU, RESET_MACHINE}` at the boundary's own clock, taken **before** `am_machine_reset` runs `am_timing_reset` (which rewinds the beam), so that the entries the line already holds precede it (until R0520 moves the board's /KBRST to the barrier it runs inside `on_frame`, mid-step at `hpos` 0 after the replay: the same stamp rule applies there) — and a machine reset **closes the open record as a reset-only record**: Denise finishes the replay of the record before it (on any schedule; its row stays in the row ring until the bus has delivered it, D3), then applies the reset alone — every `am_denise_t` field to its reset value, both delta accumulators and their keys included, the row ring excepted — and applies **no other entry** of the closed record (equivalent to applying them and then resetting: ADR-0054 D1's own drop argument); no row is delivered for it, as the Reference's reset zeroes the buffer and never delivers one. Serials start at 1 at `am_machine_init` (0 means none) and never restart: the next line takes the next value. Records are bus-owned from init, so an exporter's reset before the line loop attaches closes an empty reset-only record. Each entry's **order key** is `(serial, hpos, phase, sequence)`, the sequence global across register entries and landings (they cannot share a clock, but the key says so). The order key, not the beam, is what D3's stamps and D4's rule use. Capacity per record: **227 register entries** for the machine's own writers (one chip-bus slot per colour clock bounds the Copper, the 68000 and sprite DMA together) **plus 29 for writers outside the slot grid** (reset entries, and the harness or bench writes that `am_chipset_custom_write` admits outside the tick and that can stack at one clock) and **64 landings** (the DDF clamp admits at most 49 per line, `bpl_tick`); an overflow is a **status error, never a dropped entry**. The bus process keeps
its own live copies of the registers Agnus and the write path need (D5); the
record is a copy taken at the write.

> **[Amendment by ADR-0068 (R0520), RATIFIED by Francesco 2026-10-03.]** /KBRST is taken at a field-closing step boundary by `am_input_port_boundary`, between steps, not inside `on_frame` (R-DN8). A reset-only record (as any closed record) is retained for hashing only while a line is attached: "an exporter's reset before the line loop attaches" is now made after the exporter attaches (ADR-0068 D1, D6).

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** `fields_closed` joins the by-name list of bus-side state that neither `am_chipset_reset` nor `am_bus_reset` touches (ADR-0069 D6).

### D2 — Denise's process: a private image, the replay after the record closes, phase order kept

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** "Records in flight": the queue bounds how far the bus process may run ahead of Denise **and of Paula's output** (ADR-0067 C-0067-CORES).

Denise's process owns **`am_denise_t`**: the own-state fields above **and a
private image of every input** — `bplcon0/1/2`, `diwstrt/stop`,
`colour[32]` (its own name, so that ADR-0063 D2 (e)'s `den_*` exclusion is not misread), `clxcon`, `spr_pos/ctl/data/datb[8]`,
`spr_armed[8]`, the two quiescence flags, the LUTs. The `den_*` functions
read `am_denise_t` and nothing of `am_chipset_t`; `bpl_vertical_open` becomes a pure function of `(diwstrt, diwstop, vpos)` — what it reads today — called by Agnus's fetch gate on the live registers, by `den_window` on the image, and by the engine-profile instrument's two sites: one spelling, four callers (check 6). The arithmetic of ADR-0037/0038/0039/0051/0053 is
unchanged line by line, and the Reference's Denise suites run against the
process at Gate 4.

**The replay of line N** runs after record N has **closed** — every entry of line N is in it once the bus process has advanced past clock 226 of line N, whatever step it is inside (a CPU write applies at its grant's clock, so "past 226" is one fixed point in `enter_one_cck`), or once a machine reset closed it (D1 (c): then there is no replay and no row). On the host's single core the replay
runs at that point, the first clock of line N+1, inside the bus process's
clock advance: the earliest schedule, and the one the Reference's hook
used. On cores it runs whenever Denise's process reaches record N; the
rows' content and order and the delta are the same under any schedule
(D3, D4), which is what makes the two implementations one machine. Over `hpos` from the record's **first executed clock** to 226 (1..226 for the line after a machine reset — the Reference's first row covers exactly those clocks, 904 periods, no rotation, and is hashed into field 0; a `den_tick(0)` there would shift every period) — and in such a record the `CPU` entries stamped `hpos` 0 (writes made after `am_machine_init` and before the first tick — `am_machine_reset` itself ticks through the vector fetches to clock 20, so writes after it are stamped 20 and need no special rule) are applied, in order, **before clock 1's `ENGINE` entries and `den_tick(1)`**, as the Reference applies them from clock 1, so no entry is ever dropped: apply the record's `ENGINE` entries stamped h, in order; run `den_tick(h, vpos)`; apply the `CPU` entries stamped h, in order. **Applying an entry**, whatever its phase: a register write exactly as `am_chipset_custom_write`'s Denise half applies it today, the quiescence flags cleared where today's code clears them (`den_load_words` for the playfield flag, the `SPRx` case for the sprite flag) and the LUT rebuilt on `CLXCON`; a landing or a `BPL1DAT` entry exactly as `den_load_words` on its six words (the image keeps no `bpl_dat[]` of its own — the words travel in the entries); a reset sets **every `am_denise_t` field to its reset value** (the row ring excepted), as init does, which covers what today's reset zeroes in the Agnus and sprite blocks as well as in Denise's. A `CPU` entry at clock 226 thus takes effect from the next line's clock 0 through the image, as in the Reference. ADR-0054 D2's **quiet runs** are kept with their rule: a span of clocks with no entry, **never including `hpos` 0** (always a full `den_tick`: the line rotation and the sprite flag's derivation live there), both flags re-tested before every clock, replays as one `den_quiet_run`; its single `den_collide` call carries the run's first clock as its key (any clock of the run is equivalent: a reset breaks a run); a run ends **before** an `ENGINE` entry's clock and **after** `den_tick(h)` of a `CPU` entry's clock h. The pending run, the landing log, the flush and
`am_chipset_denise_sync` of ADR-0054 D1/D4 **do not exist in the new
machine**: the record is the run and the close of the line is its one
trigger.

**Records in flight.** With the replay at the close of each line, at most
**two** records are live — the one being replayed and the one the bus
process is filling — on the host; on cores, a queue whose depth bounds how
far the bus process may run ahead of Denise (an implementation decision of Roadmap v2.1's *Components on Cores*, under Manifest §13.5's rule that allocation is per release). What a k-line step leaves behind is not k records but their deltas, held in **two accumulators** (D4): `due`, the fold of every replayed line but the latest, and `last`, the latest replayed line's own delta — so that the line whose merge is not yet due is never mixed with those that are. The k barriers of one boundary merge at one instant, with no `CLXDAT` read between them, against the same reset key, so the fold is exactly the k merges. No queue of deltas and no bound to exceed — a maximal nasty blit (`BLTSIZE` 1024 × 64 = 65,536 words, 2–4 slots a word under C-BL1: 131,072–262,144 colour clocks, at least 577–1,155 line ends in one step, more under display and other DMA; ADR-0036's Liveness note gives the clock figure) is a legal program, not a capacity. On cores the bus process cannot wait for Denise inside a line (§13.5, ADR-0063 D5), and such a step closes at least 577 records before any barrier: the record queue's depth must cover a maximal step's line ends, or records without entries must be compact (R-DN4's constraint).

### D3 — Publication: each row right after its replay, stamped from the record

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** Its last two sentences (the audio partition staying on and closing on the wrap): a consumer partitioning samples by field keys the partition on the step boundary that follows the wrap (ADR-0067 R-PA1).

At the end of line N's replay the row — `den_line/den_code/den_spr` for N
(ADR-0037 D5's Display Representation, unchanged in content), read from the
**current** buffer after the replay (not through the Reference's
`am_chipset_display_line`, whose "last completed line" would be N−1) —
is delivered to the display sink's `on_line` **by the bus process, never by Denise's** (ADR-0044 D2 kept: the bus owns the call site; neither the chipset nor any engine nor Denise's process calls the sink): **at its `hpos` 0 hook and at every barrier the bus delivers, in serial order, every row Denise has produced and not yet delivered**. Rows live in a **row ring** whose slots and write index Denise's process owns and whose read index the bus owns (§15.6), outside any reset's reach (a replay's `RESET_INSTR` never wipes an undelivered row): each replay writes its row — periods, code, sprites, `units`, the record's `frame`, `vpos`, `serial` — into the next slot; the bus iterates the ring by serial through one function of `am_bus.c`, `am_bus_deliver_rows`, which calls the sink and releases each slot after `on_line` (the barrier's delivery in `am_machine.c` goes through that function, so `check_bus_discipline.sh` check (5) keeps its predicate on host and cores alike; `am_chipset_display_line` is retired for the new machine). On the host the ring needs two slots (the replay and the hook share one `enter_one_cck` at `hpos` 0, so at most one row is pending, inside a k-line step too); on cores its depth is **the record queue's depth plus one**, so that **Denise never blocks on a full ring** is a theorem: the bus delivers at every barrier before it waits on Denise (D4). `am_bus_deliver_rows` runs whether or not a sink is attached, releasing rows undelivered when there is none, so a sink-less run never fills the ring. A slot is released after its `on_line` returns, on host and cores alike, so ADR-0037 C3's lifetime becomes the duration of the `on_line` call. On the host the replay runs inside the bus's clock advance at `hpos` 0 and precedes the hook, so the row goes out at the Reference's own point; on cores it goes out at the first hook or barrier after Denise produced it. (`releases/R0518_Denise_Detached/docs/reset_scan/`: no acceptance title executes a `RESET` instruction or a machine reset — 0 in 77 M, 95 M and 359 M steps.) The delivery keeps the Reference hook's **`units > 0` guard** (a row of zero periods — a `RESET` instruction at clock 226, which the bus recognises from the record: a `RESET_INSTR` entry at `hpos` 226 — is not delivered, and at a wrap its `on_frame` is suppressed, as in the Reference; the bus applies the same predicate on cores, where at the wrap the row may not exist yet), stamped with the **record's `(frame, vpos)`** and carrying its **serial** — `am_display_line_t` gains the two fields `frame` and `serial` (its content fields unchanged). One divergence from the Reference is accepted and disclosed: after a `RESET` instruction the Reference delivers that line's row stamped `vpos` 0 (its reset zeroes `den_line_vpos`), a value that enters the frame hash; the record's stamp gives the true line. No acceptance title executes it (the trace scan above confirms the hypothesis from Kickstart 1.3's two `RESET` sites); for a title that does, the exporter reproduces the Reference's stamp for that row (the stamp is a presentation datum, not machine state) so that ε = 0 holds. On the host this
is the first clock of line N+1 — the Reference's own delivery point, so the
exporter's field assembly, the board's draw-by-`vpos` and the per-field
present (`gov_present_gated`, at the wrap) see rows exactly when they see
them today; on cores it is later — the bus delivers rows and `on_frame` alike, so the sink sees one caller — and the same stamps let any consumer order by **serial**, which a reset's rewind of `frame` never disturbs. On the host, at the wrap clock the replay's `on_line` **precedes** `on_frame`, as the Reference's hook orders them; on cores `on_frame` is the bus's wrap and the field's rows reach the sink at the following hooks and barriers, stamped. `on_frame` is the **bus process's beam wrap** (ADR-0063 R-SK7 — the exporter's ADR, to be numbered ADR-0069, owns it): the exporter's field closure, its audio partition and the
HAL-side models' per-field steps stay on it; the **frame hash and the rows file** of a consumer that may receive rows after the wrap (cores) close when a row of a later field arrives in serial order (a constraint passed to ADR-0069, whose decision the closure is — R-SK7), and the last field's rows are drained at the run's end; the **audio partition and the HAL-side models' per-field steps** always close on the wrap.

> **[Amendment by ADR-0068 (R0520), RATIFIED by Francesco 2026-10-03.]** The bus delivers rows at the hpos-0 hook and at every boundary: on the host schedule, at the end of the step that closes a line (ADR-0068 D1).

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** The HAL-side steps' field boundary is `am_bus_t.fields_closed`, counted at the wrap unless the closing record contains a `RESET_INSTR` at `hpos` 226 — this decision's own predicate — on every schedule; the F line and the audio partition stay on `on_frame`; the cores clause (`on_frame` from the wrap on cores, the late-row consumer's closure) is deferred to *Components on Cores* (R-SK7-CORES); the exporter's stamp obligation for a title executing `RESET` is registered (R-0069-STAMP) (ADR-0069 D6).

### D4 — Collisions: a per-line delta with per-bit order keys, merged under Erratum E1 and the reset rule

During the replay `den_collide` ORs line N's bits into the process's
**delta** `clx_delta` (`clxdat` leaves `am_denise_t`) and records, per bit, the **order key** `(serial, hpos, phase)` of its last production — the phase of a bit produced by `den_tick(h)` is the tick's own position, between ENGINE and CPU, so a reset stamped `(h, CPU)` drops bits produced at h. When Denise ends the replay of serial L, it folds `last` into `due` (each bit keeping the **maximum** of its keys) and sets `last` to L's delta. **A boundary that closes serials S..S+k−1 waits, before its first barrier** — at the barrier, where ADR-0063 D1 (1) allows a wait — **until Denise has ended the replay of every serial ≤ S+k−2** (a reset-only serial counts as ended when processed), then its **first barrier merges exactly the unmerged lines with serial ≤ S+k−2**: `due`, plus `last` only if `last` is S+k−2's; what is merged is cleared, and `last` otherwise stays apart until its own boundary; the boundary's other barriers merge nothing. For k = 1 this reads: wait for ≤ S−1, merge `due`, plus `last` if it is S−1's. On the host, where the replays of S..S+k−1 have all run inside the step and `last` is S+k−1's, this merges `due` = the fold up to S+k−2 and keeps S+k−1 out; on cores, whether Denise is behind (the wait) or ahead by as much as the closed records allow (never beyond S+k−1, the last closed), the merged set is the same, so a `CLXDAT` read after the boundary and every barrier's hash are schedule-independent (§4.4). The wait's cost is at most k−1 replays at a k-line boundary and normally nothing (Denise has finished before the step ends); it cannot deadlock: Denise needs only closed records, and the bus delivers rows before it waits. The merge ORs into the bus process's live `clxdat` every merged bit whose key is **later than the key of the last reset the bus process executed up to this barrier's boundary** — whichever record that reset sits in — and drops the rest, as the Reference's reset would have cleared them; **what the first barrier hashes is the post-filter mask** — the 16-bit operand it ORs into `clxdat`, zero when nothing passes, hashed as one value at every boundary's first barrier (D6) — which is the same on every schedule even when a reset falls in a serial later than S+k−2 (then Denise may or may not have cleared the accumulators before the merge, but every bit either side of that difference is older than the reset and dropped). The accumulators have **three writers** — Denise's fold at the end of a replay, a reset's clear (a `RESET_INSTR` during a replay, or a reset-only record's processing), the bus's read-and-clear at the merge — and they are **three short critical sections under one lock, with no waiting inside or outside them** (Denise cannot know k before the step ends, so no hand-off keyed on S+k−2 is possible; a pause after each replay would deadlock at k ≥ 3). The merged set is the same in every interleaving: the fold before the merge leaves `last` = S+k−1 untaken, the merge before the fold takes `due` plus `last` = S+k−2, a clear before the merge leaves nothing, a clear after it leaves only bits the filter drops; S+k−1's bits stay in the working delta until its fold. `last` carries its serial tag (0 = none, as after a reset). A reset-only record is processed synchronously at `am_machine_reset` on the host. The k barriers of one boundary run with no read between them against one reset key, which is why merging their fold at the first is exact, and S+k−1 merges at the next boundary — §17.6's residual exactly (barrier N+1 is the first step boundary after line N+1's last clock); **the first barrier's hash carries the post-filter mask** (D6), as R0517's first barrier carries the step's write streams. A machine reset clears both accumulators with the rest of Denise's state (D1 (c)). A CPU `CLXDAT` read
is served from the live register and clears the bits it returned (Erratum
E1 — the Reference's clear-all of the live value at that instant); the
read-effect path no longer flushes, which is the §17.6 residual: a
collision produced at clock c of line N is readable from barrier N+1, a
read in the window c..barrier misses it, the first read after the barrier
returns it.

> **[Amendment by ADR-0068 (R0520), RATIFIED by Francesco 2026-10-03.]** On the host schedule the wait, the merge and the row delivery run at the end of the step that closes the line, for every driver; the post-filter mask is OR-accumulated in `am_chipset_t` (`clx_merged`) until a barrier hashes it and is zeroed by `am_chipset_reset`; with no line attached no closed record is retained and S and k come from per-step counters; with a line attached a full FIFO fails the step. On the deferred schedule these duties stay in `am_machine_line_advance` (ADR-0068 D1).

### D5 — What stays in the bus process

The live registers Agnus and the write path need: `bplcon0` (BPU, HIRES — ADR-0026's fetch cells; LACE — `am_chipset_interlace_enabled`, the field's line count: the bus's, not Denise's), `diwstrt/stop` (the fetch gate's vertical window through the shared `bpl_vertical_open`), the sprite position/control registers (sprite
DMA timing — ADR-0028), `bpl_dat` (the landing and the `BPL1DAT` entry's six
words); the live `clxdat`; the register write path, which **both** applies
the write to the live copy where one exists and appends it to the record
(one predicate, `den_input_select`). `bplcon1/2`, the colours and `clxcon`
have **no live copy**: nothing outside `den_*` reads them, and OCS offers
no readable register for them (F-DD1). `am_chipset_tick` no longer calls
`den_tick`; the engine-profile instrument's Denise classes (`AM_ENGINE_PROFILE`), the board's instrument table and `guest.c`'s status read of `den_color[0]` move with the process.

### D6 — The hash and determinism

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** Paula's digest follows Denise's record digest, before the mask; the reset-only list carries both digests of each reset-closed record, Denise's first, and persists in `am_machine_t` across `am_machine_line` calls (ADR-0067 D4).

The barrier hash (ADR-0063 D2 (e)) **excludes** `am_denise_t` entire and **includes**, in R0517 §3's by-name order after the serial: any reset-only records' digests in serial order (a reset-only record gets no barrier of its own and is hashed at the first barrier whose serial is greater than its own), the record's digest (FNV-1a over its entries by named field — `hpos`, `phase`, `kind`, `select`, `value`, and the six side words of a landing or `BPL1DAT` entry — in key order), and the post-filter mask of D4 as one 16-bit value; R0517's hashed `line_index` (`cck / 227`) **becomes the serial**, which a machine reset does not rewind: `am_machine_line` steps until the bus's open serial changes, then runs one barrier per closed, non-reset-only serial in order (a reset-only serial gets no barrier; its digest goes into the next barrier's hash), so AMBAR1's third field and `oracle barriers`' report carry the serial: this **supersedes R0517's `line_loop.md` §1, §2, §3 and §5 for the new machine** (§2 because the merge happens at the boundary's first barrier only, after the row delivery and the wait), declared in R0518's release document; `am_line_attach` initialises `line_index` to the bus's current serial and `lines_ended` counts closed serials that get a barrier (reset-only serials excluded).
Two runs identical at every barrier (R0517's check) therefore also certify
identical Denise inputs; the rows' identity is the Oracle's. R-SK11 — the chip/slow-RAM byte stores and the drive's sector writes folded into a multi-line step's first barrier — is **not** closed here: the Denise record stamps Denise's inputs, not those streams; R-SK11 stays with its owner.
ADR-0063 D5's debug assertion ("no other read") is met structurally: the replay's functions take only `am_denise_t` and the record, so no `am_chipset_t` is reachable from them. R0518's own suite covers D4's window and reset cases, including a `CLXDAT` read between barrier N and N+1 that must not see line N's bits (`specs/denise_process.md`).

> **[Amendment by ADR-0068 (R0520), RATIFIED by Francesco 2026-10-03.]** The barriers are `am_machine_line_barriers`; on the host schedule the first barrier hashes the accumulated mask rather than merging; a reset-only record is hashed by the first barrier after it only if it was closed while a line was attached; `am_line_attach` empties the FIFO and discards any pending mask and digest list (ADR-0068 D1, D2).

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** Group 0 keeps this decision's by-name order; the hash chains seven more groups (ADR-0069 D1); the AMBAR serial sentence applies to AMBAR2 (D8).

### D7 — The structure check, check by check

`tests/check_denise_structure.sh`'s eighteen checks, re-homed to
`am_denise.c` for the new machine (they stand as they are for
`reference/`): **(1)** engine order → the phase rule of D1/D2 (ENGINE
entries before `den_tick(h)`, CPU entries after), asserted on the replay's
code; **(2)** untouched; **(3)** `den_load`'s two call sites → the two entry
kinds that call `den_load_words` (landing, `BPL1DAT`), and only those;
**(4)** the colour mask at the write → at the entry's application; **(5)** every D1 field its own reset line → every `am_denise_t` field, in the process's reset, the row ring and the bus-side record state excepted by name; **(6)** one spelling of the vertical window → the shared
function of D2; **(7)** the header carries the accessor → carries `am_bus_deliver_rows` and the ring's read function instead; **(8)**, **(10)**, **(11)**, **(12)**,
**(16)** single-site rules → unchanged in `am_denise.c`; **(9)** reset lines → as (5); **(13)** `clxcon`'s and `clxdat`'s reset lines → `clxcon` in the process's reset, `clxdat` in the bus's; **(14)** `clxdat`'s writers → the merge (and E1's read-clear) are the only writers of the live register; the accumulators' writers are the fold, the merge's clear and the reset, `den_collide` writing the working delta of the line under replay; **(15)** the quiescence flags cleared in exactly one function each and set in exactly three (init, reset, `den_tick`) → unchanged in their new homes: cleared in `den_load_words` and the `SPRx` application, set in the process's init, its reset and `den_tick`; **(17)** the flush sites and the clock append → retired for the new machine (no flush, no append); the quiet run's guard — "no entry in the span, `h > 0`, both flags set, re-tested per clock" — and its `den_emit_run` clause → kept and asserted on the replay; **(18)** nothing outside the file assigns a Denise input → two halves: nothing outside `am_denise.c` assigns an `am_denise_t` field, **and** nothing outside the register write path, `bpl_tick`'s landing, init and reset assigns the bus process's live Denise inputs (a rule over functions, not files) (`bplcon0`, `diwstrt/stop`, `spr_pos/ctl`, `bpl_dat`) — the second half is what keeps the record complete. **(1)**, re-homed, also pins the bus-side switch point between `spr_tick` and `blt_tick` where the phase changes. `check_bus_discipline.sh` check (5) — ADR-0044's condition C2 — is retargeted from `am_chipset_display_line(` to: the ring's read function called only in `am_bus.c`, and `am_bus_deliver_rows(` only from `am_bus.c` and `am_machine.c` (declared in §Amends). The Reference's Denise suites and the harnesses replace `am_chipset_denise_sync` with a **test-only continuation** — replay the record's entries not yet replayed, never the same clock twice, never a trigger in the model (R-DN2).

## Amends — clauses of ratified ADR-0063 this ADR changes (ratified with it)

- **D1 (1)** "Denise composes lines N…N+k−2 at that boundary, between the k merges" → Denise replays each line at its close, inside the step; the boundary waits for the replays up to S+k−2 and its first barrier merges their fold, the others merge nothing.
- **D1 (3)** "from barrier N−1's publications" → from record N−1, closed at the line's close (immutable from then on; §17.3's line-start clause is met because Denise publishes only at barrier N+1); "delivers the line to presentation" → Denise produces the row into the ring, the **bus** delivers it (D3).
- **D5** "a debug build asserts no other read" → met structurally for Denise's process: the replay's functions reach only `am_denise_t` and the record (D6).
- **D2 (b)** "with its colour clock and source" and "from any of its three writer classes" → the phase by position (ENGINE / CPU) and the reset kind (instruction / machine).
- **D2 (b)** "and, beyond it, direct `BPL2DAT–BPL6DAT` writes" → met by the
  six words every `BPL1DAT` entry and landing carries; no separate entries.
- **D2 (e)** the hash: `bplcon1/2`, `clxcon`, `spr_data/datb/armed` and the
  colours leave the hashed bus state (they live only in `am_denise_t`); the record's digest and the post-filter mask enter.
- **D4 (b)** "each bit carrying the clock of its last production" → the order key `(serial, hpos, phase)`; "a reset carried in line N−1's or line N's record" → the last reset the bus process executed up to the boundary, whichever record holds it; the per-line deltas fold into the two accumulators of D4.
- **D4 (c)** "stamped at the head of the next line's record" → for **Denise's record**, stamped at the boundary's own clock, CPU phase, after the entries the line holds (Paula's output's stamp stays ADR-0067's).
- **ADR-0044 D2** (the HAL display-sink boundary): the bus keeps the call site, now `am_bus_deliver_rows` reading the row ring, and delivers at its `hpos` 0 hook and at every barrier; Denise's process never calls the sink; `am_display_line_t` gains `frame` and `serial`; **condition C2's check (5)** is retargeted to the ring's read function (in `am_bus.c` only) and `am_bus_deliver_rows` (from `am_bus.c` and `am_machine.c` only). Declared here under §6.3 and §14.4.
- **ADR-0037 D5 and C3**: the Display Representation's accessor `am_chipset_display_line` is replaced, for the new machine, by the ring slot carrying the record's stamps; C3's lifetime is the duration of the `on_line` call, after which the slot is released.
- **R0517 `specs/line_loop.md` §1, §2, §3, §5**: the hashed and exported `line_index` becomes the serial; the merge at the boundary's first barrier, after the row delivery and the wait (D6).

At ratification these clauses are annotated in ADR-0063, ADR-0044 and ADR-0037 in the project's inline amendment form (as ADR-0036's "[Amendment A1 (R0450), RATIFIED …]"), in the ratification commit.

**Why the host schedule is §17.3's and §4.4's.** Record N cannot change
after its close; the machine consumes Denise's one machine-visible output,
the delta, at barrier N+1 under either schedule; rows go to presentation,
which is outside the published state. Row content and order, the delta and
the hash are therefore identical between the host's replay at the line's
close and a core's replay later.

## Alternatives

- **Flush on input write, as ADR-0054** — impossible across processes: the
  writer would wait for Denise, which §17.3 forbids.
- **Denise inside the bus process** (ε = 0 including `CLXDAT`) — offered to
  Francesco on 2026-10-02 and declined; the residual is disclosed.
- **Entries applied before `den_tick(h)` regardless of writer** (revision
  1) — rejected by the first review: a CPU write at h takes effect from
  h+1 in the Reference; the phase is part of the input.
- **A per-field record** — loses the line barrier against §17.2.
- **A per-clock snapshot of the register image** — 227 copies against
  ≤ 291 entries; the entries are the Reference's own log generalised.
- **Replaying at the barrier instead of at the line's close** (revision 1)
  — a k-line step would leave k records waiting and deliver rows two
  lines late through the Reference's accessor; the close of the line is the
  earliest point at which the record is complete, and on the host it is the
  Reference's own delivery point.
- **Keeping `clxdat` accumulated in Denise and republishing it** —
  rejected (ADR-0063's eighth blind review, Q4, recorded met in the ninth): re-ORing an accumulated register
  would undo a partial clear.

## Consequences

- On the host, rows are delivered where the Reference delivered them; on
  cores, later and stamped — consumers assemble by stamp.
- `am_machine_t` grows by `am_denise_t` and the records; the board's `sizeof(am_machine_t)` assertion (`main.c`) is revised with the new value at Gate 3, consciously — R0518 is thereby the "first board release of the Skeleton" R-SK12's row names as its vehicle, and R-SK12 (the process-wide taps) is re-dated to it.
- Cost: the replay is the Reference's Denise work moved to the line's
  close, plus one append per Denise-visible write and landing; measured
  solo at Gate 4 against R0517's profile.
- The deferred-run fields and `am_chipset_denise_sync` leave the new
  machine; the Reference keeps them. The collision LUT's lazily built
  process global (`g_clx_hits_*`) is initialised once at init, before any
  second core exists.
- Whether any acceptance title executes `RESET` mid-run is checked at
  Gate 3 from the Reference's trace and recorded.

## Residuals and decisions for Francesco

- **R-DN1** Capacities: 227 register entries are the slot-rate bound for the machine's own writers, **29 more are headroom by convention** (256 − 227) for the writers outside the grid (resets, harness and bench writes), which are not bounded; 64 landings is the fetch-cell bound; an overflow is a status error, never a drop. Trigger: any title or harness that overflows — then the record grows.
- **R-DN2** The Gate 3 sweep, under this rule (Manifest §36.2): **frozen release tests are never edited** — they are retargeted to `aminds_reference` in CMake or replaced by R0518 tests — while the shared suites under `tests/machine` are amended where their assertions live. The population: the six harnesses calling `am_chipset_denise_sync`; the six new-machine test files calling `am_chipset_display_line` (`test_denise_quiescence` 3, `test_interlace_timing` 2, `test_denise_sprites` 1, `test_denise_playfield` 1, `test_denise_trace` 1, `test_display_sink` 1 — nine calls, replaced by a test-only ring reader); the single-translation-unit tests that include `am_chipset.c` and read Denise fields (`R0443`'s `test_collision_lut.c`, `R0445`'s `test_denise_hoists.c`, `R0484`'s `test_denise_serializer_step.c`); tests linked against `aminds_machine` reading fields that have no live copy (`R0505`'s `test_copper_skip_instant.c` — `den_color`; `tests/machine/test_sprite_dma.c` — `spr_data/datb/armed`; `test_bitplane_dma.c` — `bplcon1/2`); the release host tools `ks_hand5_write_stream.c` and `ks_disk_run.c` (`den_color`); the research tools `tools/research/run_guest_host.c`, `run_guest_hash.c`.
- **R-DN3** Paula's output and the HAL-side models are untouched here
  (R0519, R0520).
- **R-DN4** The record queue's depth on cores is *Components on Cores*'s decision under this constraint: no back-pressure inside a line, so the depth covers a maximal step's line ends (≥ 577) or records without entries are compact; the host's two records are the lower bound. R0520 records that R0517's `am_machine_line` computes `now_index − start_index` across a rewound `cck` when the board's /KBRST resets mid-step, and moves that reset to the barrier. **R-SK11** (chip/slow-RAM and medium writes folded into a multi-line step's first barrier) is **re-homed to R0521** (ADR-0069, the exporter's record), trigger: the hash's completion.
  > **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** The depth covers both consumers, and the branch "or records without entries are compact" no longer applies as written — every record carries Paula's TAP entries — and must compact records holding only TAPs or fall away (ADR-0067 C-0067-CORES).
- **Ratified** D1–D7 and the Amends, 2026-10-03.
