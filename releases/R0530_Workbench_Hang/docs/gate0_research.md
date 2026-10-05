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

**[Superseded in part, 2026-10-06 — see Addendum A at the end of this record: the corpus-wide sweep Gate 2 required found primary-source nodes this section had not dispositioned. Paula's latch re-assert is still not stated; the lines' level-sensitivity and sharing are.]** **The primary sources do not state Paula's latch behaviour.** What they do establish is the *system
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

## Addendum A (2026-10-06) — the corpus-wide sweep Gate 2 attempt 1 required (condition C1)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`), applying `docs/gate2_blind_review_1.md`'s C1 as revision 2 of A1.
**Why this addendum exists.** S5 above searched named nodes (0163, 0168, 0160–0167, 016B, 0142, 0152, RKM 030B/030C); it recorded no search of the signal names across the whole corpus (`docs/guides/GATE0_RESEARCH_PROTOCOL.md` A-i, A-ii), and the reviewer's sweep found on-topic nodes it had not dispositioned. This is the Family-A miss the protocol exists for; it is recorded as such, and the sweep below is the repair.

**Method (A-i, A-iv-bis, A-iv-ter).** Corpus: `/home/francesco/ahrm_adcd21/` (the AHRM, ADCD 2.1 rendering; 745 `node*.html` plus `index.html`, 746 files in all, every one searched, none filtered by chapter). Every file flattened (`tr '\n' ' ' | tr -s ' '`, tags stripped with `sed 's/<[^>]*>//g'`) and searched with `LC_ALL=C /bin/grep -a`. Quotations below were each re-checked mechanically against the flattened node text (tags stripped, HTML entities decoded, whitespace collapsed, a space before `,` `.` `;` `:` removed where the AmigaGuide link markup had left one); an extra space before a comma in a raw node is such an artefact, not a difference in the words:

| search (case-insensitive unless noted) | files returned |
|---|---|
| `INT2\|INT6\|level.sensitive` (the two lines and the phrase) | 00F5, 00FE, 0117, 012E, 014A, 0163, 0168, 016F, 023D, 029F, 02AC, 02B1, 02BE, 02C9 |
| `INT[0-9]\|/INT` (case-sensitive; adds the other `INTn*` lines) | the above minus 0117, plus 023B, 023E |
| `level.sensitive\|level.trigger` | 029F, 02B1 |
| `edge.(trigger\|sensitive\|detect)` | 012E, 0132 |
| `edge` or `latch` within 200 characters of `interrupt\|INT[0-9]\|IRQ\|INTREQ` | 0132, 0137, 0140, 0198, 02B4 |
| `IRQ` (case-sensitive) | index, 0142, 014C, 0152 |
| `open.drain\|wire[d ]*OR` | 0141, 0152, 029F, 02A1, 02A2, 02B1, 02BE |
| `INTREQ` (the register) | 0011, 0037, 003D, 005B, 005E, 0060, 0164, 0195, 0196, 01A3, 01AC, 026B, 02CD, 02D3, index |
| `PORTS`, `EXTER` (bare words; many hits are the word "ports" in other senses and chapters — the on-topic ones are in the table below) | 0036, 0160, 0164–0168, 016B, 016F, 014A and others |

**Dispositions — every on-topic node, quoted exactly** (a quotation is of the flattened text; "used" = carried into A1 revision 2):

| node | title | disposition |
|---|---|---|
| **029F** | K / / Signal Description / System Control Signals (Zorro II) | **USED — primary.** "Six of the decoded, level sensitive 680x0 interrupt inputs were originally available on the expansion bus, and these are labelled as /INT2, /INT6, /EINT1, /EINT4, /EINT5, /EINT7 on the Zorro II bus. Only the /INT2 and /INT6 interrupt inputs are actually supported by Amiga, Inc. as part of the Zorro II specification; the A2000 hardware did not provide the software with the required support mechanisms for the safe use of these lines. Each of these interrupt lines are shared by wired ORing, thus each line must be driven by an open-collector or equivalent output type, and all are pulled high by passive backplane resistors." |
| **02B1** | K / Signal Description / System Control Signals (Zorro III) | **USED — primary.** "Two of the decoded, level-sensitive 680x0 interrupt inputs are available on the expansion bus, and these are labeled as /INT2 and /INT6. Each of these interrupt lines is shared by wired ORing, thus each line must be driven by an open-collector or equivalent output type." |
| **012E** | F 8520 Complex Interface Adapters (CIA address maps) | **USED.** "Note: CIAA can generate interrupt INT2." and "Note: CIAB can generate INT6." — the wiring CIA-A → INT2, CIA-B → INT6 (the same wiring ADR-0023 D5 already carries). Its "an edge detection input" (the CIA's FLAG pin) is the CIA's input, not Paula's; see 0132. |
| **016F** | 7 / / Setting and Clearing Bits / Figure 7-4: Interrupt Priorities | **USED.** The figure lists "external INT2 & CIAA" against **PORTS** (hardware priority 2) and "external INT6 & CIAB" against **EXTER** (hardware priority 6). Wiring confirmation; silent on latch behaviour. |
| **00FE** | E / Amiga I/O Connector Pins / Expansion | **USED.** The 86-pin expansion connector table (columns "A500 A1000 A2000 A2000b"): "19 x x x x /INT2" and "22 x x x x /INT6" — both lines are on the A500's connector (an "x" in the A500 column). The same pins as node02C9's. |
| **02C9** | K Zorro Expansion Bus / Physical and Logical Signal Names | **USED (corroboration).** "19 /INT2 /INT2 /INT2 /INT2" and "22 /INT6 /INT6 /INT6 /INT6": the Zorro buses carry the same two lines at the same pins as node00FE's A500 column. This, and the pin table, are what tie the Zorro nodes' description to the A500's lines (by name and pin, not by a statement about Paula). |
| **02BE** | K / / Expansion Bus Loading / Open Collector Signals | **USED (corroboration).** "Many of the bus signals are shared via open collector or open drain outputs rather than via tri-stated signals; this is of course required for some asynchronous things like the shared interrupt lines" and lists "/INT2 /INT6" among them. |
| **023D** | J Custom Chip Pin Allocation List / Paula Pin Assignment | **USED.** "16 INT2* Interrupt level 2 I", "17 INT3* Interrupt level 3 I", "18 INT6* Interrupt level 6 I": INT2* and INT6* are **inputs of Paula** (direction column "I"). Silent on latch behaviour. |
| **0168** | 7 / / Setting and Clearing Bits / External Interrupts | **USED (as in S5).** "Bit 13, EXTER, becomes a 1 when the system line called INT6* becomes a logic 0. … Bit 3, PORTS, becomes a 1 when the system line called INT2* becomes a logic 0." Consistent with a level-following bit (a level-following bit also becomes 1 when the line becomes 0); silent on a clear while the line is low. |
| **0163** | 7 / Interrupts / User Interface to the Interrupt System | **USED (as in S5).** "These interrupt lines are connected to the peripherals chip and create interrupt levels 2 and 6, respectively." (the AHRM's "peripherals chip" is Paula: node0160 "brought into the peripherals chip"). The lines are external, shared (see 029F/02B1/02BE). |
| **0036**, **0037** | A Register Summary / INTENA, INTENAR; INTREQ, INTREQR | **USED / consulted.** 0036: the bit table ("03 PORTS 2 I/O ports and timers", "13 EXTER 6 External interrupt"). 0037: "These status bits are not automatically reset when the interrupt is serviced, and must be reset when desired by writing to this address." — INTREQ is a program-cleared latch (as A1 keeps it). Neither says how PORTS/EXTER are set. |
| **0164** | 7 / Interrupts / Interrupt Control Registers | **USED (as in S5).** INTREQ "Also used to clear interrupt request flags once the interrupt process is completed." |
| **0142**, **0152** | F / ICR; F / Interface Signals / IRQ | **USED (as in S5).** 0142: "When you read the DATA register, its contents are cleared (set to 0), and the IRQ line returns to a high state." 0152: "IRQ is an open drain output normally connected to the processor interrupt input. An external pull-up resistor holds the signal high, allowing multiple IRQ outputs to be connected together." |
| **0117**, **014A** | E Connectors And Interfaces / Port Signal Assignments for 8520 CIAS; F / Port Signal Assignments | **Consulted and irrelevant to the latch.** They label CIA-A "(INT2)" and CIA-B "(INT6)" beside the address headings — wiring labels, the same as 012E. |
| **00F5** | E / Amiga I/O Connector Pins / RS232 and MIDI Port | **Consulted and irrelevant.** Pin 18 is "INT2*" in the A1000 column ("INTERRUPT LINE A1000/AUDIO INPUT (A500, 2000, 3000)"): the A1000's serial connector carries the line; nothing on level or edge. |
| **02AC** | K / Zorro III Bus Architecture / Quick Interrupts | **Consulted and irrelevant to the latch.** "While the Zorro II bus has always supported shared interrupts, …"; "The interrupt numbers 2 and 6 are currently defined, corresponding to /INT2 and /INT6"; "A PIC stops driving its interrupt when it gets the response cycle; it must also be possible for this interrupt to be cleared in software". Describes the Zorro III vector cycle; nothing on Paula. (Confirms the lines are shared.) |
| **023B**, **023E** | J / Original Agnus; Fat Agnus Pin Assignment | **Consulted and irrelevant.** "INT3*" is Agnus's blitter-interrupt output into Paula's INT3*; not INT2*/INT6*. |
| **0132** | F / Handshaking | **Consulted and irrelevant to Paula's latch (a different edge).** "FLAG is a negative edge-sensitive input … Any negative transition on FLAG will set the FLAG interrupt bit." — the CIA's own input, setting a CIA ICR bit; the CIA's `/IRQ` then stays low until an ICR read (0142). A1 does not touch it. |
| **0137**, **0140**, **0198**, **02B4**, **0141**, **02A1**, **02A2** | CIA timers, shift register; keyboard; Zorro address/control and DMA signals | **Consulted and irrelevant** (other signals; "edge", "latch" or "open drain" in other senses: CNT, SP, `/FCS`, `/OWN`, `/BRn`). |
| **0160**, **0161**, **0162**, **0165**, **0166**, **0167**, **016B** | Chapter 7 interrupts: overview, level 7, maskable, setting and clearing, SET/CLR, INTEN, audio | **Consulted and irrelevant to the latch** (as S5). 0160: "The various kinds of interrupts generated by the hardware are brought into the peripherals chip and are translated into six of the seven available interrupts of the 680x0." |
| **005E**, **0196**, **01A3**, **0195**, **005B** and the register indices (0011, 0060, 026B, index) and example sources (01AC, 02CD, 02D3) | Copper/680x0; disk interrupts; serial; indices; examples | **Consulted and irrelevant to the latch** (INTREQ named for other bits or only listed). |

**What the sweep changes in the evidence grade (C1).**
- **New primary evidence.** An admitted primary source (nodes 029F and 02B1) describes the **INT2/INT6 lines as level-sensitive, wired-OR (shared) interrupt inputs**; nodes 00FE and 02C9 tie those names to the A500's connector pins; node0168's transition wording is **consistent with** a level-following bit; 0163/016F/012E/023D give the wiring (CIA → INT2*/INT6* → Paula's inputs → PORTS/EXTER).
- **What the nodes do not say.** The sentence of 029F/02B1 speaks of the lines as "680x0 interrupt inputs" in an expansion-bus appendix (the Zorro buses of the A2000/A3000); it does not name Paula or INTREQ. **Nothing in the corpus states what INTREQ's PORTS/EXTER bit does after a program's clear written while the line is still low, or when.** That step — re-assert, and its timing — is the interpretation that remains (A1's I-5; Register R-0023-I5 and R-0023-TIMING).
- **S5's "silent" is therefore corrected**: the sources are silent on the latch's re-assert and its timing, not on the lines' nature. RKM nodes 030B/030C are unchanged (primary, inference as in S5). The cross-checks (WinUAE, vAmiga) are hypothesis-grade as before; Gate 2 attempt 1 opened every one of their citations at the pinned commits and found them accurate.
- **The "reproduced failure" is the model's failure**: the hang reproduces on the Reference's and the new machine's own model of the latch (S2, S6). It is evidence that the model contradicts the system design the RKM documents; it is not independent ground truth about the hardware.

