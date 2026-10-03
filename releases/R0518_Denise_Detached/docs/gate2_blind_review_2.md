# ADR-0066 revision 2 — blind Gate 2, attempt 2 (2026-10-03): FAIL

Reviewer: a second subagent (Opus). B1–B5 of attempt 1 met (the phase rule verified writer by writer against the code; a Copper write and a CPU write can never share a clock). Two new blocking findings, eight conditions, fourteen minors — all applied in revision 3 the same day.

## Dispositions (the author's, 2026-10-03) → revision 3

| finding | disposition |
|---|---|
| **E1** a machine reset (`am_machine_reset`, the board's /KBRST) rewinds `cck`, `hpos`, `vpos`, `frame` to 0: keys derived from `cck/227` break, collisions stop merging after Ctrl-Amiga-Amiga | accepted — a bus-owned **line serial** that only increments keys records, stamps and delta bits; a machine reset closes the open record (row discarded, as the Reference never delivers it), drops every queued delta, starts a new serial |
| **E2** the first line after a machine reset is never ticked at clock 0 in the Reference (`am_timing_tick` increments before `am_chipset_tick`): its row covers clocks 1..226 and is hashed into field 0 | accepted — the record carries the first executed clock; the replay starts there and runs no `den_tick(0)` when it is not 0 |
| F1 declare the amendments to ADR-0063 and the §17.3 argument for the host schedule | accepted — §Amends |
| F2 phase by position, not by writer | accepted — D1 (a); check (1) pins the switch point |
| F3 R-SK11 not closed by this ADR | accepted — D6 withdrawn, R-SK11 stays |
| F4 the `RESET` instruction's row stamp (the Reference delivers vpos 0) | accepted — disclosed; Gate 3 confirms from the trace; the exporter reproduces the stamp if a title executes it |
| F5 bound the delta queue | accepted — 512, overflow a status error |
| F6 LACE out of the window; four callers | accepted — Context, D2, D5 |
| F7 (18)'s precondition half, (17)'s `den_emit_run`, R-DN2 as a test-only continuation | accepted — D7 |
| F8 citations (ADR-0069 not yet existing, Q4's review, ADR-0042 D1+D2, Components on Cores) | accepted and corrected |
| minors | accepted (the `RESET` reset's instant; the application paragraph covers all entries; `bpl_dat` after the case's assignment; the dead image field dropped; the global sequence; the production phase of a bit; "as in the Reference"; `guest.c:952`; reset = every field to its reset value; the release document's item 1; `on_line` before `on_frame`; the two closure rules' outputs; check (15)'s two functions; resets outside the slot bound) |

---

## The report, verbatim
VERDICT: FAIL

PRIOR FINDINGS:
| # | Status | Evidence |
|---|---|---|
| B1 phase within a clock | MET | Every writer is ordered correctly. `bpl_tick`'s landing (am_chipset.c ~4280–4300), `cop_execute` from `cop_tick` (4692) and `spr_deliver` (4838) all run before the den slot (10588–10600). The 68000's grant comes after `enter_one_cck(h)` in the eligibility loop (am_bus.c ~600). The `RESET` instruction's reset comes after the last grant (am_machine.c:503). The barrier /KBRST comes after the step. A Copper write and a CPU write can never share a clock: `cpu_slot_is_eligible` refuses `bitplane_claims`/`copper_claims`/fixed slots (am_bus.c 291–310), and `cop_tick` needs `!bpl_claimed`. The definition still has a gap (F2). |
| B2 record queue | MET | Each entry is stamped with the current `cck` at the moment it is applied. A CPU write applies at its grant clock, so "past clock 226" is a fixed point in `enter_one_cck`, whatever the step does. Two records on the host is correct. It breaks under a machine reset (E1). |
| B3 reset window | PARTIALLY MET | The rule is right for the `RESET` instruction. For /KBRST it breaks, because the beam rewinds (E1). |
| B4 six-word `BPL1DAT` | MET | `den_load` reads exactly `bpl_dat[0..5]` (7653–7656). Nothing else in `den_*` reads `bpl_dat`. The landing log already captures all six words at the landing clock (4290–4292). |
| B5 citations | MET | ADR-0054 D2 for the quiet run; 0039/0051/0053 added. New citation defects are in F8. |
| C1 current buffer | MET | The rotation sits at the top of `den_tick(0)` (9177–9182), so after replaying clocks 0..226 of line N, `den_line[den_cur]`/`den_units` hold row N. The first line after a reset is wrong (E2). |
| C2 quiet runs | MET | D2: hpos 0 is never in a run; the flags are re-tested. |
| C3 exporter | MET | D3 and Consequences cover it. One stamp divergence remains (F4). |
| C4 board present | MET | On the host, rows are delivered at the Reference's point. |
| C5 eighteen checks | PARTIALLY MET | All eighteen are named, but (18) loses its precondition, (6) miscounts callers and (15) is misworded (F6, F7). |
| C6 live copies | MET | D5 drops them; D2 names the field `colour[32]`. |
| C7 /KBRST stamp | PARTIALLY MET | It is stamped at the boundary clock in the CPU phase, as asked, but the timing rewinds (E1). |
| m: 227 entries | MET | One slot per clock. A CPU access takes 2 CCK. |
| m: 49 landings | MET | — |
| m: flags' derivation | MET | Should cite ADR-0042 D1 and D2 (F8). |
| m: R-SK12 as vehicle | MET | — |
| m: R-SK11 closed | NOT MET | The closure the prior minor asked for is itself wrong (F3). |
| m: release doc item 2 | MET | Item 1 is still stale (minor). |
| m: LUT global | MET | Consequences. |
| m: profile instrument | MET | `guest.c:952` was missed (minor). |
| m: PAL-only | MET | D1. |
| m: LACE in D5 | MET | Then wrongly extended into Denise's window (F6). |

BLOCKING FINDINGS:
E1. D1/D2/D3/D4, machine reset.
- **What is wrong.** The /KBRST that D1 (c) lists is `am_machine_reset` (main.c:2415). That calls `am_timing_reset` (am_machine.c:159), which sets `cck`, `hpos`, `vpos` and `frame` back to 0 (am_timing.c ~115–118). The ADR assumes `cck` only ever increases:
  - D1's record index `cck/227`;
  - D2's close condition, "advanced past clock 226 of line N";
  - D3's `(frame, line)` stamps;
  - D4's order key `(line, hpos, phase)`.
- **Consequences:**
  - The reset is stamped at line L, the boundary's line. Every later collision is produced at a line below L, so D4 drops all collision bits from then on.
  - The partial record that was open at the reset never closes.
  - Post-reset record 0 and the stamps `(frame 0, line 0…)` reuse identities that may still be in flight on cores.
- **Why blocking.** D1 (c) says the ADR handles this case. As written, `CLXDAT` collisions stop being merged after a Ctrl-Amiga-Amiga on the board.
- **Fix.**
  - Key records and order keys on a counter owned by the bus process that only increases (a line serial or reset epoch), not on `cck/227`.
  - A machine reset closes the open record. Its row is discarded, as the Reference's reset zeroes the buffer and never delivers it (am_chipset.c ~1001–1015), and every queued delta bit is dropped.
  - Carry the serial or epoch in the row stamps.

E2. D2, the replay range.
- **What is wrong.** "Over `hpos = 0..226` … `hpos` 0 always a full `den_tick`" is false for the first line after any machine reset, which includes the start of every run (refexport.c:267). `am_timing_tick` increments before `am_chipset_tick` (am_timing.c:166–170), so the reset state `(cck 0, hpos 0)` is never ticked.
- **What the Reference does.** Its first row covers clocks 1..226: 904 periods, no rotation, vpos 0. That row is hashed into field 0's frame hash (refexport.c `on_line` 134–142).
- **Why blocking.** D2 adds `den_tick(0)`: a rotation plus 4 periods, 908 in total, and every period shifted. Field 0's F line then differs from golden on all three titles, so ε = 0 fails at Gate 4 by construction.
- **Fix.** The record carries the first clock the bus process actually executed in its line (1 after a machine reset, otherwise 0). The replay starts there, and no hpos-0 tick runs when that clock is not 0.

CONDITIONS:
F1. Declare that ADR-0066 amends ratified ADR-0063, and name each clause:
- D1 (1): Denise "composes lines N…N+k−2 at that boundary". This becomes a replay at each line's close, inside the step.
- D1 (3): "from barrier N−1's publications".
- D2 (b): the `BPL2–6DAT` entries are replaced by the six words.
- D2 (e): `bplcon1/2`, `clxcon`, `spr_data/datb/armed` leave the hashed `am_chipset_t`; the record digest enters.
- D4 (b): the reset window, from "line N−1's or N's record" to "the last reset up to the boundary".
- D4 (c): "head of the next line's record" becomes the boundary clock.

State the §17.3 argument for the host schedule explicitly:
- record N cannot change after its close;
- the machine consumes Denise's only machine-visible output, the delta, at barrier N+1 under either schedule;
- rows go to presentation, which is outside the published state.

With that stated, the schedule is consistent with §4.4 and §17.3. Row content and order, the delta and the hash do not differ between the host and cores schedules.

F2. Define the phase by position, not by writer.
- **Rule.** A write made inside `am_chipset_tick` before den's former slot is ENGINE; any write outside the tick is CPU.
- **Why.** `am_chipset_custom_write` has no writer argument, and there are writers outside the tick that are not the 68000 (main.c:2932 bench `COLOR00` writes, test harnesses). The positional rule reproduces the Reference for all of them.
- **Check (1).** Re-homed, it must pin the bus-side switch point between `spr_tick` and `blt_tick`.

F3. D6 and release document item 1: withdraw "this closes R-SK11". R-SK11 is the chip/slow-RAM byte stores and drive sector writes folded into the first barrier (line_loop.md §3, "Attribution across a multi-line step"; state file row R-SK11). The Denise record stamps neither, so the residual stays open with its owner.

F4. D3's stamp diverges from the Reference after a `RESET` instruction.
- **The difference.** The Reference zeroes `den_line_vpos` (~1001), so that line's row is delivered with vpos 0. That value enters the frame hash (refexport.c:135, 138) and decides which row the board draws. The record's stamp gives the true line instead.
- **Required.** Either reproduce the Reference's stamp, or disclose this as a conditional ε ≠ 0 against §17.6's "Nothing else".
- **Likely impact.** Kickstart 1.3's two `RESET` sites, $FC00D0 (just before the cold entry $FC00D2) and $FC05FA (the reset path), suggest a normal boot does not execute it. That comes from a scan of the ROM bytes, not a trace, and is a hypothesis for Gate 3 to confirm.

F5. D2/D4: bound the queue of deltas. One step can span hundreds of lines (C-BL1 nasty blit). State the capacity, and make overflow a status error, never a dropped delta (the same policy as R-DN1).

F6. Context and D2: remove LACE from the vertical window.
- `bpl_vertical_open` and `den_window` read only `diwstrt`, `diwstop` and `vpos` (4107–4113, 9077–9084). No `den_*` function reads LACE, so the claim misstates the code.
- "One spelling, two callers" is wrong: there are four call sites (4188, 9083, and 10021/10064 under `AM_ENGINE_PROFILE`).

F7. D7:
- **(18).** Keep its precondition half: nothing outside the write path assigns the bus process's live Denise inputs (`bplcon0`, `diwstrt/stop`, `spr_pos/ctl`, `bpl_dat`). The new rule "nothing outside `am_denise.c` assigns `am_denise_t`" does not guarantee the record is complete.
- **(17).** Disposition its `den_emit_run` clause.
- **R-DN2's "replay the record so far".** Define it as test-only and as a continuation, so it is never a second trigger in the model and never replays the same clocks twice.

F8. Citations (§6.4 and the 2026-09-06 ruling):
- "ADR-0069" does not exist. Cite it as R-SK7's future owner.
- "ADR-0063's ninth review, Q4": Q4 was raised in the eighth review (gate2_blind_review_8.md:132) and only recorded MET in the ninth.
- The flags' set/clear is ADR-0042 D1 together with D2.
- "Components on Cores" is a Roadmap v2.1 milestone, not Manifest §13.5.

MINOR:
- Context: the `RESET` instruction's reset does not run "at the end of its step". It runs after `am_cpu_execute_instruction` and before `am_bus_instruction_boundary` charges the remainder, at the last grant's clock. The outcome is unchanged.
- D2: the parenthetical on how entries are applied sits under "CPU entries" but includes landings, which D1 makes ENGINE. Move it so it covers all entries.
- The `BPL1DAT` entry's six words must be taken after the case assigns `bpl_dat[0]` (1583).
- The image's `bpl_dat[6]` is dead: the entries carry the words to `den_load_words`. Drop it or say so.
- Landings and register entries are kept in separate lists. State that the sequence is global across both. In practice they cannot share a clock.
- A delta bit's own production phase is undefined. State that a reset stamped (h, CPU) drops bits produced at h. Also give the key for the quiet run's single `den_collide` call; any clock of the run is equivalent, because resets break runs.
- "as on the hardware" (the CPU write at 226 carrying into the next line) should read "as in the Reference".
- `guest.c:952` reads `chipset.den_color[0]` for its status line and must move with the process.
- The reset application is not only "`am_chipset_reset`'s Denise half": `bplcon0`, `diwstrt/stop`, `bpl_dat` and `spr_*` are zeroed in the Agnus and sprite blocks (~417–577). Define it as "every `am_denise_t` field to its reset value", and cover init too.
- Release document item 1 still lists `BPL2DAT–BPL6DAT` entries.
- D3, host: the replay's `on_line` must precede `on_frame` at the wrap clock (am_bus.c ~180–188). State it.
- D3 gives two field-closure rules (the bus wrap, and a row from a later frame). Say which output each one governs.
- Check (15)'s disposition: `den_pf_quiet` is still cleared inside `den_load_words` and `den_spr_quiet` in the SPRx case, i.e. two functions, not "the entry application".
- Capacity: resets are not bound to a slot. The 227 bound still holds.

This verdict is a recommendation for Francesco's approval. No repository file was modified.
