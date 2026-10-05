# R0530 — Gate 0 research record: Workbench 1.3 hangs on the reboot after a write (R-WB1)

**Model in force for this step: Opus** (`claude-opus-5-5`), invoked explicitly with `model: opus` as the
`gate-deep-investigation` subagent. **Recorded deviation (rule 14):** the agent's frontmatter model is
**Fable**; the first invocation of this investigation failed on 2026-10-05 with a Fable usage limit
(HTTP 429), so this run is the recorded fallback to Opus. **Effort in force: high** — read from the
settings files, not assumed: the user-level `~/.claude/settings.json` sets
`modelSettings.claude-opus-5-5.effortLevel = "high"`; the project's `.claude/settings.json` carries no
model and no effort key. (The agent file's Max-effort override applies only to the closed Machine Timing
design phase and is not in force.)

**Date:** 2026-10-05. **Research only:** no edit to `src/`, `include/`, `tools/`, `tests/`, `docs/adr/`,
the Manifest or the Roadmap; `reference/` read, never written; nothing committed. Every experiment ran on
**copies** of the ADFs and of the ROM in the session scratch area; no ROM or ADF content byte is quoted in
this record (hashes, block numbers, structure fields, file names, guest addresses and register values
only). Logs: `logs/r0530_*`. Instruments: `docs/gate0_scratch/` (S8).

## S1 — The finding and the inputs

- Register row **R-WB1** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:141`); board sitting
  `releases/R0529_Disk_Swap_Amiga_Time/docs/gate4_board_sitting.md`, capture `logs/r0529_B.log`.
- Diskettes (sha256): written diskette `card_wbtest_hang.adf` `cd013e91…`; original `Wb13_1.adf`
  `921ccb7e…`; clean counter-example `card_wbtest_r0529.adf` (`Cbis`) `5056324d…`; an older card copy
  found beside them, `card_wbtest.adf` `f1f4f6ad…` (2026-10-04). Session 1's starting copy `563de926…`
  is not available.
- ROM: `Kickstart_v1.3_Rev_34.005_A500.rom` (sha256 `ee05862d…`, the goldens' ROM).
- Tree: HEAD `71db5e0a`; host tools from `build-r0529/` (`refexport` = the Frozen Reference,
  `libaminds_reference.a`).

## S2 — Where the guest is stuck (question 1)

**Instrument check first.** The probe (`gate0_scratch/probe.c`, linked against the Reference library
unchanged) on the original `Wb13_1.adf` settles at `pc=$00FC0F94` with `dmacon=$03F0` — the validation
point `tools/research/run_guest_host.c` names — and a scratch build of an unmodified copy of `reference/`
(`refexport_ctl`) reproduces `golden/workbench_13/manifest.txt`'s F lines exactly on `Wb13_1.adf` and the
hang on the written diskette (`logs/r0530_exp_ctl_*.log`, `logs/r0530_experiment_summary.log`).

**What the screen shows.** The constant frame `47db421e…` from field 1,808 is the AmigaDOS window during
the startup-sequence: the golden shows the same frame from field 1,773 to 3,177 before the Workbench screen
(`b26dafec…`, field 3,271). The hang therefore lies inside the startup-sequence, not at the Workbench
screen.

**State at field 4,000** (`logs/r0530_probe_hang_f4000.log`, `logs/r0530_tasks_hang_f4000.log`):

| item | written diskette | original |
|---|---|---|
| CPU | Exec idle, `STOP` at `$FC0F94`, every task waiting | same |
| drive | cylinder 47, **motor on** | cylinder 8, motor off |
| `trackdisk.device` task | `Wait` mask `$0400`, received `$0200` | `Wait` mask `$0300` (its idle wait) |
| tasks | `File System`, `Initial CLI`, `Background CLI`, `CON`, `RAM` all waiting on their port signal | `Workbench` present and idle |
| CIA-A | `icr_data=$02` (timer B underflow pending), `icr_mask=$0A`, **/IRQ asserted**, TB one-shot latch `$005D`, stopped | — |
| INTREQ | `$0020`: **PORTS (bit 3) clear** with INTENA's PORTS enabled | — |

`trackdisk.device` is blocked inside **Exec `WaitIO`** (the loop at `$FC0752`–`$FC075E`: `Wait` on the
reply port's signal until the request's `ln_Type` becomes `NT_REPLYMSG`), called from trackdisk at
`$FEA194`. The request is a **`timer.device` `TR_ADDREQUEST`** (`io_Command` 9), `tv_secs` 0,
`tv_micro` 2,869, reply-port signal bit 10, `ln_Type` 5 (sent, never replied), queued on the timer unit
whose interrupt reloads **CIA-A timer B** (the handler at `$FE9480`–`$FE94B2` writes CIA-A TBLO/TBHI,
`$BFE601`/`$BFE701`). Everything else waits on trackdisk or on the File System, so the machine stops with
the motor on (trackdisk never reaches its motor-off).

**The moment the timer dies** (`gate0_scratch/trace.c`, `logs/r0530_trace_ciaa_f2400_2600.log`), field
2,502, the last CIA-A interrupt:

1. `v220 h89` — inside Exec's level-2 server chain, the CIA-A resource's server reads **CIA-A ICR**
   (`$BFED01`, read at `$FC4688`): `/IRQ` released, `icr_data` 0.
2. `v223 h103` — the timer B handler it dispatches (`timer.device`, SR level 2) loads CIA-A TB with
   `$005D` in one-shot mode and starts it (CRB `$09`) — about 93 E-clocks, ≈ 131 µs.
3. `v225 h120` — **TB underflows while the server chain is still running**: `icr_data=$02`, `/IRQ`
   asserted. INTREQ PORTS is *already* set (it is the interrupt being served), so the falling edge changes
   nothing.
4. `v226 h148` — Exec's server-chain dispatcher, after the last server returns, writes the chain's mask to
   INTREQ (`$FC1354`, PORTS cleared): **"the interrupt is cleared automatically by the system"** (RKM
   Libraries node030C, S5).
5. From here CIA-A's `/IRQ` stays asserted forever: the model's PORTS latch is **set on the falling edge
   only** (ADR-0023 Decision 5, interpretation **I-4**; `reference/src/machine/am_chipset.c:10443-10455`,
   identical in `src/machine/am_chipset.c:7953-7964`), the line never rises (only an ICR read releases it,
   node0142), and no ICR read ever comes because no level-2 interrupt is ever taken again. Timer B's
   request is never answered → `timer.device`'s queue stalls → `trackdisk.device` waits forever in
   `WaitIO`. (Every other CIA-A source — the keyboard's serial port included, mask bit 3 — is dead too.)

This is exactly the "path (i)" loss ADR-0023 D5 discloses ("software that clears INTREQ before satisfying
the CIA loses the interrupt") — except that here the software is **Kickstart 1.3's own Exec**, clearing
after the chain as RKM node030C says the system does, and the CIA event arrived *inside* the chain.

## S3 — Bisecting the twelve blocks (question 1, second half)

Variants restore blocks from the original onto a copy of the written diskette (`gate0_scratch/bisect.py`),
3,500 fields on the stock `build-r0529/refexport` (`logs/r0530_bisect.log`):

| restored | result |
|---|---|
| 880 (root) alone | **boots** (Workbench screen at 3,299) |
| 1357 (`Expansion` dir header) alone | **boots** (3,271) |
| {1357, 1573, 1585}; {880, 885, 1584, 1586}; all but the `Utilities` blocks | boot |
| 885, 1295, 1298, 1299, 1584, 1585, 1586, 1587, 1588 each alone; {1295, 1298, 1299}; {1587} | hang (field 1,808, `47db421e…`) |
| 1573 alone | a different stop (frame constant from field 1,019; the restored block makes `Expansion/.info`'s header invalid) — not interpretable |

**Reading.** Two unrelated single-block restores each cure it: the root (removing `A` and `B` from the
root's hash chains) and the `Expansion` directory (hiding the new `Expansion/.info`). Neither block is
"bad"; each changes **which blocks the boot reads and when**, and so the instant at which `timer.device`
programs its short one-shot relative to the level-2 chain. The diskette is a **timing trigger**, not the
cause. The decisive test is S6: with only the latch rule changed, the unmodified written diskette boots.

## S4 — Is the diskette a faithful guest result? (question 2)

A full OFS walk (`gate0_scratch/ofs.py`: every header and data block, checksums, header keys, parents,
hash slots, data-block sequence numbers, `data_size` sums against `byte_size`, extension blocks, the
bitmap against the tree's allocation):

- **No error anywhere**, on the written diskette as on the original, the `Cbis` diskette and the older
  card copy. Root `bm_flag` valid. **The bitmap (block 1588) matches the allocated set exactly** in both
  directions.
- **Correction to the brief.** In the original, **block 1573 is the bitmap block** (the root's
  `bm_pages[0]`), not `Expansion/.info`'s header; `Expansion` is an **empty** drawer with no `.info`
  inside. The "size 1,405" was bitmap content read as a file header. On the written diskette 1573 has
  been reused as the header of a **new** file `Expansion/.info`: `byte_size` 16, one data block (1585,
  `data_size` 16, sequence 1, checksums valid). The file is **complete and closed** — header size equals
  data — not half-written.
- The twelve changes, accounted for: 880 root (two new entries `A`/1584 and `B`/1586, dates, bitmap
  pointer); 885 root `.info` header (hash-chain field only — a new name chained into its slot); 1295
  `Utilities` (dates); 1298–1299 `Utilities/.info` rewritten at the **same size** (101 bytes; dates and
  data); 1357 `Expansion` (one hash slot, dates); 1573/1585 the new `Expansion/.info`; 1584, 1586 the new
  directories; **1587 a free block** holding the previous bitmap generation (valid bitmap checksum,
  differing from 1588 only on blocks 1586–1588) — consistent with the 1.x file system writing each new
  bitmap to a freshly allocated block [observed on this diskette and in the original/`Cbis`/older-copy
  series (bitmap at 1573 → 1585 → 1588); not sourced].
- **Who wrote the two `.info` files and why cannot be attributed**: session 1 began from an unavailable
  copy, and the older card copy `f1f4f6ad…` shows the card file already had a history of sessions (it
  holds a directory `Cnew` at 1573 and `A` at 1584). That Workbench 1.3 keeps per-drawer `.info` files is
  a hypothesis not checked against the sources here; **it is not load-bearing** — S6 shows the content
  boots once the latch is level-sensitive.
- **The write path is exonerated**: nothing in the diskette is inconsistent, and the hang reproduces on
  the Reference, whose disk path is the cycle-exact one.

The counter-example `card_wbtest_r0529.adf` (`Cbis`, `5056324d…`) **boots** to the golden's quiescent
frame on the stock Reference (`logs/r0530_exp_ctl_cbis.log`).

## S5 — Sources (question 3), weighted per `docs/guides/GATE0_RESEARCH_PROTOCOL.md`

**Primary (AHRM, ADCD 2.1 rendering, mirror `theflatnet.de/…/Hardware_Manual_guide/`; RKM Libraries,
same mirror, `Libraries_Manual_guide/`), fetched 2026-10-05:**

- **node0168** (*External Interrupts*): "Bit 3, PORTS, becomes a 1 when the system line called INT2\*
  becomes a logic 0. Bit 3 causes a level 2 interrupt." (and the same for EXTER/INT6\*). Transition-worded;
  **silent** on what happens when INTREQ is cleared while INT2\* is still low.
- **node0163** (*User Interface to the Interrupt System*): "A separate set of input lines, designated
  INT2\* and INT6\* have been routed to the expansion connector for use by external hardware for
  interrupts." — the lines are **shared**.
- **node0160, node0162, node0164, node0165–0167, node016B**: checked; nothing on level vs edge or on
  clear-while-asserted (node0164: INTREQ is "Also used to clear interrupt request flags once the interrupt
  process is completed.").
- **RKM node030B** (*Interrupt Servers*): "Interrupt servers must be used for PORTS, COPER, VERTB, EXTER,
  or NMI interrupts … Every server in the chain will be called in turn as long as the previous server
  returned with the processor's Z (zero) flag set. If you determine that an interrupt was specifically for
  your server, you should return with the processor's Z flag cleared … so that the remaining servers on
  the chain will be skipped."
- **RKM node030C** (*Interrupt Server Register Usage*): "In a server chain, the interrupt is cleared
  automatically by the system. Having a server clear its interrupt is not recommended and not necessary
  (clearing could cause the loss of an interrupt on PORTS or EXTER)."
- node0142 / node0152 (8520 ICR and open-drain /IRQ) as already quoted in ADR-0023 D5 and R0407's record;
  not re-fetched here.

**The primary sources do not state Paula's latch behaviour.** What they do establish is the *system
design* the latch must support: a wired, shared INT2\* line; a server chain that may be **ended early** by
a server that claims the interrupt; and a clear performed **by the system after the chain**. Under an
edge latch, any CIA-A event (or a second board's request) that arrives while PORTS is set and before that
clear — or that is skipped by an early-ending server — is lost, and since CIA-A's /IRQ never rises again
CIA-A is silenced permanently. Under a level-sensitive input the clear is immediately undone while INT2\*
is low and the chain runs again. **[inferred]** The documented discipline is safe only with a
level-sensitive PORTS/EXTER input. node030C's warning is consistent with both models (ADR-0023 D5 already
says so): under level, a server's own clear can still lose a *pulsed* request from a second driver.

**Secondary, hypothesis-grade (pinned commits, never code donors, independence not established):**

- **WinUAE 5.0.0, `975a167c7636d563db1c8b3292f690b6f30e71d2`:** every INTREQ write calls
  `rethink_intreq` (`custom.cpp:8697-8702`, `8573-8579`) → `devices_rethink` (`devices.cpp:273-275`) →
  `rethink_cias` (`cia.cpp:306-317`), which **sets PORTS/EXTER again while the CIA's IRQ-active flag is
  set**; that flag is cleared only by the ICR read (`cia.cpp:1465-1466`). Level behaviour.
- **vAmiga, `899da5ddd872dfb2e9e35e80247cbb2b36086524` (2026-09-30):** `Paula::setINTREQ`
  (`Core/Components/Paula/PaulaRegs.cpp:86-101`) re-sets bit 3 / bit 13 after every INTREQ write while
  `ciaa.getIrq()` / `ciab.getIrq()` is active. Level behaviour.

The two agree, against the model's I-4.

## S6 — The decisive experiment

A scratch copy of `reference/` with **only** the PORTS/EXTER rule changed from "set on the falling edge"
to "set while the line is asserted" (`gate0_scratch/x_level_latch.patch`; the rest byte-identical, the
exporter relinked against it; `logs/r0530_exp_lvl_*.log`, `logs/r0530_experiment_summary.log`):

| diskette | stock Reference / control copy | level latch |
|---|---|---|
| written diskette `cd013e91…` | hang, `47db421e…` from field 1,808 | **boots: Workbench quiescent frame `b26dafec…` from field 3,299** |
| `Wb13_1.adf` (golden) | F lines = golden | **F lines byte-identical to the golden** (whole manifest identical to the control's) |
| `Cbis` `5056324d…` | boots | boots, manifest identical to the control's |
| *State of the Art* (12,800 fields) | — | **F lines byte-identical to `golden/state_of_the_art`** |
| *Capricorn One* (12,000 fields) | — | **F lines byte-identical to `golden/capricorn_one`** |

So the level latch cures the hang and **does not move a single F line (frames and audio) of the three
acceptance goldens**. Not run: the new machine with the same change (its rule is the same text,
`src/machine/am_chipset.c:7953-7964`, and the sitting already showed identical F lines on both machines
for the hang [inferred: the same cure]); `verify`; the unit suites that pin I-4 (they will fail by
design and belong to the fix release).

## S7 — Conclusion

**(a) A model defect, not a faithful outcome — with the honest qualifier that the defect is a
documented interpretation the primary sources do not settle.** The hang is the edge-only PORTS/EXTER
latch of ADR-0023 D5 (I-4): Kickstart 1.3's own interrupt discipline, at a timing this diskette happens to
produce, loses a CIA-A timer B interrupt permanently, `timer.device` stops, `trackdisk.device` waits for
ever. Not the diskette, not the write path, not R0529, not the new machine — the Frozen Reference has it
too, and so does every session on the board (any CIA-A event inside that window would do it, killing the
keyboard and the microsecond timer). The September board occurrence of R-WB1 is plausibly the same
mechanism [inferred; its diskette is gone].

**Would a real A500 hang? Most probably not** [inferred, not primary-source-proven]: the documented system
design presupposes a level-sensitive input (S5), both admitted emulators model it so, and the level latch
reproduces all three goldens exactly. The discharge ADR-0023 D5 named — "Paula documentation or hardware
evidence" — is still the only proof; the cheapest hardware evidence would be this ADF booted on an
original A500 (original-software-on-original-hardware evidence class, gross outcome only).

**Architecturally significant → hand to Gate 2.** The fix reverses a ratified ADR decision (ADR-0023 D5,
I-4) and the defect is **inside the Frozen Reference** (`reference/`, tag `frozen-reference`), against
which the new machine is measured at ε = 0. That cannot be settled inline here.

**Register hygiene found on the way:** ADR-0023 D5's residual (I-4 an interpretation, discharge "Paula
documentation or hardware evidence") has **no live register row** with an owner and a trigger; R0530 is
that trigger firing.

## S8 — Instruments (`docs/gate0_scratch/`)

`probe.c` (boot the Reference library to field N; PC histogram; registers; drive; CIA state; RAM dump to a
scratch file, never into the tree), `trace.c` (CIA-A /IRQ, ICR mask/data, CRB and INTREQ PORTS
transitions with PC and beam position), `ofs.py` (the OFS walk), `mem.py` / `mr.py` (Exec task lists and
saved frames from the dump; `mr.py` reads ROM strings from a scratch copy), `bisect.py`,
`x_level_latch.patch` (the S6 experiment, applied only to a scratch copy). Build lines: `gcc -O2 -I
reference/include probe.c build-r0529/libaminds_reference.a`; the scratch libraries were compiled with the
Reference's own flags (`-O3 -DNDEBUG -std=c17`).
