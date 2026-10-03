# ADR-0066 — Denise's process: the per-clock line record, the replay one line behind, and the collision delta

- **Status:** **PROPOSED, revision 1 (2026-10-03)** — Scanline Skeleton
  milestone, R0518, decision 4 of R0516's seven. Implements Manifest v2.1
  §17.3 (Denise one line behind; her collision bits into barrier N+1 under
  Erratum E1), §17.6 (the `CLXDAT` residual), ADR-0063 D1 (3), D2 (a)–(b),
  D4 (b)–(c). Awaiting a blind Gate 2 and Francesco's ratification (§6.3).
- **Scope:** the new machine's Denise (`src/machine`), the display sink's
  delivery, the exporter's field assembly. The Frozen Reference and
  ADR-0037/0038/0042/0043/0054 — Denise's cycle-level rules — are not
  touched: their semantics are **kept as code**, moved into the process.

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
clocks**, and the replay must apply each input at its clock to an image of
the registers that is Denise's own — then nothing can change between a
deferred clock and its replay, because the replay owns the registers it
reads. The one observer the Reference flushed for, the `CLXDAT` read, is
the residual §17.6 discloses: the acceptance set never reads it
(`releases/R0516_Skeleton_Gate0/docs/register_access_counts/`).

What `den_tick` and its callees read today, from `am_chipset.c` 7600–9700
(the input list R-SK1 of ADR-0063 asked for): **inputs** — `bplcon0`,
`bplcon1`, `bplcon2`, `diwstrt`, `diwstop`, `den_color[32]`, `clxcon`,
`bpl_dat[6]` (through the landing log), `spr_pos/spr_ctl/spr_data/spr_datb[8]`
and `spr_armed[8]` (written through `am_chipset_custom_write` by the CPU,
the Copper and sprite DMA alike — F-DD2), and the two quiet flags
`den_pf_quiet`, `den_spr_quiet` (ADR-0042, derived from those inputs on
write); **own state** — `den_hist`, `den_sr`, `den_sr_left`, `den_hold`,
`den_out`, `den_units`, `den_cur`, `den_line/den_code/den_spr`,
`den_line_vpos`, `den_done_*`, `spr_sr_a/b`, `spr_sr_left`, `spr_out`, the
collision LUTs `clx_cpf_lut`/`clx_sp_lut`, `clxdat`; **nothing from
`am_timing_t`** but the `hpos`, `vpos` passed in (ADR-0054 narrowed the
signature). The writers of the inputs are exactly three: the register
write path, the plane-1 landing in `bpl_tick` (which copies `bpl_dat[6]`
into the log), and reset.

## Decisions

### D1 — The line record: every Denise input, with its clock, from the bus process

The bus process appends to a **line record** owned by the current line:
**(a)** every `am_chipset_custom_write` to a register of `den_input_select`'s
set — `SPR0POS…SPR7DATB`, `COLOR00–31`, `DIWSTRT/STOP`, `BPLCON0/1/2`,
`CLXCON`, `BPL1DAT` — **and `BPL2DAT–BPL6DAT`** (which the Reference need
not flush on, because `den_load` reads them only at the plane-1 trigger,
but a separate Denise must receive), as `{hpos, select, value}` in the
order written; **(b)** every plane-1 landing as `{hpos, bpl_dat[0..5]}`,
the six words `den_load` reads; **(c)** a reset as `{hpos, RESET}`. The
stamp is the colour clock `hpos` (0..226) of the line; the record carries
the line's index and `vpos`. Capacity: 256 register entries (the Copper
and the CPU together cannot write more than one word per two colour
clocks) and 64 landings (one per fetch cell; 57 in a hires line); an
overflow is a **status error, never a dropped entry**. There are **two
records**: the bus process fills line N+1's while Denise's process
consumes line N's (ADR-0063 D1 (3)). The bus process keeps its own live
copies of the same registers for Agnus's needs (D5); the record is a
copy taken at the write, which costs one append per Denise-visible write
and per landing.

### D2 — Denise's process: a private register image and the replay of line N during line N+1

Denise's process owns **`am_denise_t`**: the own-state fields above **and a
private image of every input** — `bplcon0/1/2`, `diwstrt/stop`,
`color[32]`, `clxcon`, `bpl_dat[6]`, `spr_pos/ctl/data/datb[8]`,
`spr_armed[8]`, the quiet flags, the LUTs. The `den_*` functions read
`am_denise_t` and nothing of `am_chipset_t` (a mechanical move of the
reads; the arithmetic of ADR-0037/0038/0043/0045's Denise is unchanged
line by line, and the Reference's Denise suites run against the process
at Gate 4). The **replay** of line N runs during line N+1 — on the host's
single core, at barrier N+1 before the merge, which is the sequential
equivalent — over `hpos = 0..226`: at each clock, first the record's
entries stamped with that clock are applied to the image in record order
(a register entry exactly as `am_chipset_custom_write`'s Denise half
applies it today, including the quiet flags' derivation and the LUT
rebuild on `CLXCON`; a landing exactly as `den_load_words`; a reset
exactly as `am_chipset_reset`'s Denise half), then `den_tick(hpos, vpos)`.
ADR-0054 D6's **quiet runs** are kept: a span of clocks with no entry and
both quiet flags set replays as one `den_quiet_run`. The pending run, the
landing log and the flush of ADR-0054 D1 — `den_defer_*`, `den_flush`,
`am_chipset_denise_sync` — **do not exist in the new machine**: the record
is the run and the barrier is the only flush.

### D3 — Publication: the row one line later, consumers assemble by stamp

The replay's output — `den_line/den_code/den_spr` for line N, stamped
`vpos` (ADR-0037 D5's Display Representation, unchanged in content) — is
delivered to the display sink's `on_line` **at barrier N+1**, one line
later than the Reference's hook at `hpos == 0` of line N+1; ADR-0037 C3's
lifetime (the borrowed pointers valid for one line time) holds from that
delivery. `on_frame` stays keyed to the **beam wrap in the bus process**
(ADR-0063 R-SK7), so a field's last row arrives after its `on_frame`.
Consumers therefore **assemble fields by the row's `vpos` stamp**: the
exporter finalises field F's hash at the first row whose `vpos` is below
the previous row's (the wrap seen in the stamps) and at the run's end;
the board's framebuffer path draws by `vpos` already (ADR-0058's mapping)
and presents per field, so nothing visible changes there. The content of
every row and every field hash is the Reference's.

### D4 — Collisions: a per-line delta with per-bit clocks, merged under Erratum E1 and the reset rule

During the replay `den_collide` ORs line N's bits into the process's
**delta** `clx_delta` (not into a register of its own: `clxdat` leaves
`am_denise_t`) and records, per bit, the clock of its **last production**
in the line. At barrier N+1 the merge (ADR-0063 D4 (b)) ORs into the bus
process's live `clxdat` every delta bit whose last clock is later than
the last reset recorded in line N's or line N+1's record; a bit older than
such a reset is dropped, as the Reference's reset would have cleared it.
A CPU `CLXDAT` read is served from the live register and clears the bits
it returned (Erratum E1 — the Reference's clear-all of the live value at
that instant); the Reference's flush-on-`CLXDAT`-read is gone, which is
the §17.6 residual: a collision produced at clock c of line N is readable
from barrier N+1, a read in the window c..barrier misses it, the first
read after the barrier returns it. The `CLXDAT` read-effect path
(`am_chipset_custom_read_effect`) keeps E1's semantics and no longer
flushes.

### D5 — What stays in the bus process

The live registers Agnus and the bus need: `bplcon0` (BPU, HIRES for the
fetch cells — ADR-0026), the sprite position/control registers (sprite DMA
timing — ADR-0028), `bpl_dat` (the landing), `diwstrt/stop`, `bplcon1/2`,
`clxcon`, the colours (so that a CPU *read* of a readable register, where
one exists, is served live); the live `clxdat`; the register write path,
which now **both** applies the write to the live copy and appends it to
the record (one predicate, `den_input_select`, widened by `BPL2–6DAT`).
`am_chipset_tick` no longer calls `den_tick`; `am_chipset_display_line`
reads Denise's process.

### D6 — The hash and determinism

The barrier hash (ADR-0063 D2 (e)) **excludes** Denise's process state
(`am_denise_t` entire — the reviewer's list of attempt 8: `den_*`,
`spr_sr_*`, `spr_out`, the LUTs) and **includes the record's digest**
(FNV-1a over its entries, in order) at the barrier whose record it is, and
the delta merged at that barrier. Two runs identical at every barrier
(R0517's check) therefore also certify identical Denise inputs; the rows'
identity is the Oracle's. R0518's own suite covers D4's window and reset
cases (specs/denise_process.md).

### D7 — Structure checks and the Reference's suites

`tests/check_denise_structure.sh` (ADR-0054 D3's checks) is re-scoped: its
"every Denise field has its own reset line" and "no writer outside
`am_chipset.c` assigns a Denise input" become "…outside `am_denise.c`…"
and "…assigns a field of `am_denise_t`…", and its checks on the pending
run are retired for the new machine (they stand for `reference/`). The
Reference's Denise suites (R0427–R0446, R0498's where Denise is involved)
run against the process at Gate 4, their harnesses' `am_chipset_denise_sync`
calls replaced by "run the line's replay" (R-DN2).

## Alternatives

- **Flush on input write, as ADR-0054** — impossible across processes: the
  writer (the bus process) would wait for Denise, which §17.3 forbids and
  which would serialise the two.
- **Denise inside the bus process** (ε = 0 including `CLXDAT`) — offered to
  Francesco on 2026-10-02 and declined; the residual is disclosed.
- **A per-field record** — loses the line barrier: a Copper split screen's
  rows would wait a field, against §17.2.
- **A per-clock snapshot of the register image** — 227 copies of the image
  per line against ≤ 320 entries; the entries are the Reference's own log
  generalised.
- **Keeping `clxdat` accumulated in Denise and republishing it** —
  rejected by the ninth review's Q4: re-ORing an accumulated register
  would undo a partial clear; the delta with per-bit clocks is exact under
  E1 and the reset rule.

## Consequences

- One line of latency on every row's delivery to consumers; invisible on
  the board (per-field presentation), handled by stamp in the exporter.
- `am_machine_t` grows by `am_denise_t` and the two records; the board's
  `sizeof(am_machine_t)` assertion (`main.c`) is revised with the new value
  at Gate 3, consciously (R-SK12 names it).
- Cost: the replay is the Reference's Denise work moved to the barrier,
  plus one append per Denise-visible write and landing; measured solo at
  Gate 4 against R0517's profile.
- The deferred-run fields and `am_chipset_denise_sync` leave the new
  machine; the Reference keeps them.

## Residuals and decisions for Francesco

- **R-DN1** The landing capacity (64) and register-entry capacity (256)
  are bounds from the fetch-cell and write rates; an overflow is a status
  error. Trigger: any title that overflows — then the record grows, never
  drops.
- **R-DN2** Harnesses calling `am_chipset_denise_sync` are swept at Gate 3
  (the three files ADR-0054 D1 names, plus any since).
- **R-DN3** Paula's output and the HAL-side models are untouched here
  (R0519, R0520).
- **Decision for Francesco:** ratify D1–D7.
