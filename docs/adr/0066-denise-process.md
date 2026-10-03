# ADR-0066 — Denise's process: the per-clock line record, the replay one line behind, and the collision delta

- **Status:** **PROPOSED, revision 2 (2026-10-03)** — Scanline Skeleton
  milestone, R0518, decision 4 of R0516's seven. Revision 1 FAILED its blind
  Gate 2 (`releases/R0518_Denise_Detached/docs/gate2_blind_review_1.md`: the
  order within a clock, the record queue, the reset window, the `BPL1DAT`
  entry, citations), all applied here. Implements Manifest v2.1 §17.3
  (Denise one line behind; her collision bits into barrier N+1 under Erratum
  E1), §17.6 (the `CLXDAT` residual), ADR-0063 D1 (3), D2 (a)–(b), D4
  (b)–(c). Awaiting a second blind Gate 2 and Francesco's ratification
  (§6.3).
- **Scope:** the new machine's Denise (`src/machine`), the display sink's
  delivery, the exporter's field assembly. The Frozen Reference and Denise's
  cycle-level ADRs — ADR-0037 (playfield), ADR-0038 (sprites), ADR-0039
  (collisions), ADR-0042 (quiescence flags), ADR-0051 (collision LUT),
  ADR-0053 (hoists), ADR-0054 (the deferred quiet run) — are not touched:
  their semantics are **kept as code**, moved into the process.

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
sprite DMA alike — ADR-0054 F-DD2), the two quiescence flags
`den_pf_quiet`/`den_spr_quiet` (ADR-0042 D1: set by `den_tick`'s
end-of-tick predicates, cleared by writes and loads), and `bplcon0`'s LACE
through `bpl_vertical_open`'s and the window's vertical arithmetic; *own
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
CPU write stamped h takes effect from h+1**; a `RESET` instruction runs
`am_chipset_reset` at the end of its step, likewise after `den_tick(h)`,
dropping the pending run with h in it. The landing (`bpl_tick`), a Copper
`MOVE` (`cop_execute`) and a sprite DMA delivery (`spr_deliver`) all come
**before** `den_tick(h)`. The record must carry this phase.

## Decisions

### D1 — The line record: every Denise input, with its clock and its phase, from the bus process

The bus process appends to the **record of the current line** (index =
`cck / 227`; PAL only — every line 227 clocks, ADR-0040): **(a)** every
`am_chipset_custom_write` to a register of `den_input_select`'s set —
`SPR0POS…SPR7DATB`, `COLOR00–31`, `DIWSTRT/STOP`, `BPLCON0/1/2`, `CLXCON`,
`BPL1DAT` — as `{hpos, phase, select, value}`, where **phase** is
`ENGINE` for the Copper and sprite DMA (writers that precede `den_tick(h)`)
and `CPU` for the 68000 (which follows it); a `BPL1DAT` entry **carries the
six live `bpl_dat` words** at the write, because `den_load` reads all six
at that trigger and planes 2–6 land between plane-1 landings without any
entry of their own — this is how ADR-0063 D2 (b)'s "a separate Denise must
receive `BPL2DAT–BPL6DAT`" is met, and no separate `BPL2–6DAT` entries
exist; **(b)** every plane-1 landing in `bpl_tick` as `{hpos, ENGINE,
LANDING, bpl_dat[0..5]}`; **(c)** every reset — machine reset, the `RESET`
instruction, the board's /KBRST step at a barrier — as `{hpos, CPU, RESET}`
stamped at the clock the bus process is at when it executes (a barrier
reset: the boundary's own clock, in the CPU phase, so that the entries the
line already holds precede it). Each entry's **order key** is
`(line, hpos, phase, sequence)`. Capacity per record: **227 register
entries** (one chip-bus slot per colour clock bounds every writer) and
**64 landings** (the DDF clamp admits at most 49 per line, `bpl_tick`); an
overflow is a **status error, never a dropped entry**. The bus process keeps
its own live copies of the registers Agnus and the write path need (D5); the
record is a copy taken at the write.

### D2 — Denise's process: a private image, the replay after the record closes, phase order kept

Denise's process owns **`am_denise_t`**: the own-state fields above **and a
private image of every input** — `bplcon0/1/2`, `diwstrt/stop`,
`colour[32]` (its own name, so that ADR-0063 D2 (e)'s `den_*` exclusion is
not misread), `clxcon`, `bpl_dat[6]`, `spr_pos/ctl/data/datb[8]`,
`spr_armed[8]`, the two quiescence flags, the LUTs. The `den_*` functions
read `am_denise_t` and nothing of `am_chipset_t`; `bpl_vertical_open`
becomes a function of `(diwstrt, diwstop, vpos, lace)` shared by Agnus's
fetch gate (live registers) and `den_window` (the image) — one spelling,
two callers (check 6). The arithmetic of ADR-0037/0038/0039/0051/0053 is
unchanged line by line, and the Reference's Denise suites run against the
process at Gate 4.

**The replay of line N** runs after record N has **closed** — every entry
of line N is in it once the bus process has advanced past clock 226 of
line N, whatever step it is inside. On the host's single core the replay
runs at that point, the first clock of line N+1, inside the bus process's
clock advance: the earliest schedule, and the one the Reference's hook
used. On cores it runs whenever Denise's process reaches record N; the
rows' content and order and the delta are the same under any schedule
(D3, D4), which is what makes the two implementations one machine. Over
`hpos = 0..226`: apply the record's `ENGINE` entries stamped h, in order;
run `den_tick(h, vpos)`; apply the `CPU` entries stamped h, in order (a
register write exactly as `am_chipset_custom_write`'s Denise half applies
it today, the quiescence flags cleared and the LUT rebuilt on `CLXCON` as
today; a landing or a `BPL1DAT` entry exactly as `den_load_words` on its
six words; a reset exactly as `am_chipset_reset`'s Denise half). A `CPU`
entry at clock 226 thus takes effect from the next line's clock 0 through
the image, as on the hardware. ADR-0054 D2's **quiet runs** are kept with
their rule: a span of clocks with no entry, **never including `hpos` 0**
(always a full `den_tick`: the line rotation and the sprite flag's
derivation live there), both flags re-tested before every clock, replays
as one `den_quiet_run`. The pending run, the landing log, the flush and
`am_chipset_denise_sync` of ADR-0054 D1/D4 **do not exist in the new
machine**: the record is the run and the close of the line is its one
trigger.

**Records in flight.** With the replay at the close of each line, at most
**two** records are live — the one being replayed and the one the bus
process is filling — on the host; on cores, a queue whose depth bounds how
far the bus process may run ahead of Denise (an implementation decision of
*Components on Cores*, Manifest §13.5). What a k-line step leaves behind is
not k records but **k deltas**, queued for their k barriers (D4).

### D3 — Publication: each row right after its replay, stamped from the record

At the end of line N's replay the row — `den_line/den_code/den_spr` for N
(ADR-0037 D5's Display Representation, unchanged in content), read from the
**current** buffer after the replay (not through the Reference's
`am_chipset_display_line`, whose "last completed line" would be N−1) —
is delivered to the display sink's `on_line` **immediately**, before the
next replay can overwrite it, stamped with the **frame and line the record
carries** (never `den_line_vpos`, which a reset zeroes). On the host this
is the first clock of line N+1 — the Reference's own delivery point, so the
exporter's field assembly, the board's draw-by-`vpos` and the per-field
present (`gov_present_gated`, at the wrap) see rows exactly when they see
them today; on cores it is later, and the same stamps let any consumer
assemble by `(frame, line)`. ADR-0037 C3's lifetime holds from the
delivery. `on_frame` is the **bus process's beam wrap** (ADR-0063 R-SK7,
ADR-0069): the exporter's field closure, its audio partition and the
HAL-side models' per-field steps stay on it; a consumer that may receive
rows after the wrap (cores) closes a field when a row of a later frame
arrives, and drains the last field's rows at the run's end.

### D4 — Collisions: a per-line delta with per-bit order keys, merged under Erratum E1 and the reset rule

During the replay `den_collide` ORs line N's bits into the process's
**delta** `clx_delta` (`clxdat` leaves `am_denise_t`) and records, per bit,
the **order key** `(line, hpos, phase)` of its last production. At
**barrier N+1** the merge (ADR-0063 D4 (b)) ORs into the bus process's live
`clxdat` every delta bit whose key is **later than the key of the last reset
the bus process executed up to this barrier's boundary** — whichever
record that reset sits in: line N's, N+1's, or a later line's partial
record when a step spans the boundary — and drops the rest, as the
Reference's reset would have cleared them. When a step spans k line ends,
the k deltas merge at that one boundary in line order. A CPU `CLXDAT` read
is served from the live register and clears the bits it returned (Erratum
E1 — the Reference's clear-all of the live value at that instant); the
read-effect path no longer flushes, which is the §17.6 residual: a
collision produced at clock c of line N is readable from barrier N+1, a
read in the window c..barrier misses it, the first read after the barrier
returns it.

### D5 — What stays in the bus process

The live registers Agnus and the write path need: `bplcon0` (BPU, HIRES —
ADR-0026's fetch cells; LACE — `am_chipset_interlace_enabled`, the field's
line count), `diwstrt/stop` (the fetch gate's vertical window through the
shared `bpl_vertical_open`), the sprite position/control registers (sprite
DMA timing — ADR-0028), `bpl_dat` (the landing and the `BPL1DAT` entry's six
words); the live `clxdat`; the register write path, which **both** applies
the write to the live copy where one exists and appends it to the record
(one predicate, `den_input_select`). `bplcon1/2`, the colours and `clxcon`
have **no live copy**: nothing outside `den_*` reads them, and OCS offers
no readable register for them (F-DD1). `am_chipset_tick` no longer calls
`den_tick`; the engine-profile instrument's Denise classes
(`AM_ENGINE_PROFILE`) and the board's instrument table move with the
process.

### D6 — The hash and determinism

The barrier hash (ADR-0063 D2 (e)) **excludes** `am_denise_t` entire and
**includes the record's digest** (FNV-1a over its entries, in key order)
at the barrier whose record it is, and the delta merged at that barrier.
Two runs identical at every barrier (R0517's check) therefore also certify
identical Denise inputs; the rows' identity is the Oracle's. This closes
R-SK11 (writes attributed to their clock: the record stamps them).
R0518's own suite covers D4's window and reset cases
(`specs/denise_process.md`).

### D7 — The structure check, check by check

`tests/check_denise_structure.sh`'s eighteen checks, re-homed to
`am_denise.c` for the new machine (they stand as they are for
`reference/`): **(1)** engine order → the phase rule of D1/D2 (ENGINE
entries before `den_tick(h)`, CPU entries after), asserted on the replay's
code; **(2)** untouched; **(3)** `den_load`'s two call sites → the two entry
kinds that call `den_load_words` (landing, `BPL1DAT`), and only those;
**(4)** the colour mask at the write → at the entry's application; **(5)**
every D1 field its own reset line → every `am_denise_t` field, in the
process's reset; **(6)** one spelling of the vertical window → the shared
function of D2; **(7)** unchanged; **(8)**, **(10)**, **(11)**, **(12)**,
**(16)** single-site rules → unchanged in `am_denise.c`; **(9)**, **(13)**
reset lines → as (5); **(14)** `clxdat`'s writers → the merge (and E1's
read-clear) are the only writers of the live register, `den_collide`
writes the delta; **(15)** the quiescence flags cleared in one function →
the entry application; **(17)** the flush sites, the quiet run's guard, the
clock append → retired for the new machine (no flush, no append), the
quiet run's guard kept and asserted; **(18)** nothing outside the file
assigns a Denise input → nothing outside `am_denise.c` assigns an
`am_denise_t` field. The Reference's Denise suites and the three harnesses
ADR-0054 D1 names replace `am_chipset_denise_sync` with "replay the record
so far" (R-DN2).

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
  rejected (ADR-0063's ninth review, Q4): re-ORing an accumulated register
  would undo a partial clear.

## Consequences

- On the host, rows are delivered where the Reference delivered them; on
  cores, later and stamped — consumers assemble by stamp.
- `am_machine_t` grows by `am_denise_t` and the records; the board's
  `sizeof(am_machine_t)` assertion (`main.c`) is revised with the new value
  at Gate 3, consciously (the vehicle R-SK12 names).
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

- **R-DN1** Capacities 227 / 64 are bounds from the slot and fetch rates;
  an overflow is a status error. Trigger: any title that overflows — then
  the record grows, never drops.
- **R-DN2** Harnesses calling `am_chipset_denise_sync` are swept at Gate 3.
- **R-DN3** Paula's output and the HAL-side models are untouched here
  (R0519, R0520).
- **R-DN4** The record queue's depth on cores is *Components on Cores*'s
  decision; the host's two records are its lower bound.
- **Decision for Francesco:** ratify D1–D7.
