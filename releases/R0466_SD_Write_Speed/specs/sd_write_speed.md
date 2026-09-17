# R0466 — Specification: the multi-block write path (Gate 1)

**Gate 1 (Manifest §31.3): specifications exist, requirements are clear,
validation criteria are defined.**

- **Design source.** This file specifies the rule the release's Gate 0
  research record decides: `releases/R0466_SD_Write_Speed/docs/research_gate0.md`,
  §7 ("the rule Gate 1 should specify"), on the readings of §3, the
  dispositions of §4, the cost of §8, the blast radius of §9 and the register
  rows of §11. Where this file and that record disagree about a primary-source
  reading, **the record wins** and the disagreement is a defect in this file.
- **Authority.** §11.1's order holds: Manifest → the Release Document →
  approved specifications → acceptance tests → the implementation. Within the
  approved-specification level, **this file supersedes the named sections of
  R0463's frozen Gate 1 specification** (§1 below) and nothing else.
  `releases/R0463_SD_Storage_Path/specs/sd_storage_path.md` is **frozen and is
  never edited**; it is cited, by section and line, from here.
- **Ratified text.** ADR-0059 is ratified and is **not** amended by this file.
  The amendment this release owes is narrowed to five items and goes to a blind
  Gate 2 and then to Francesco (§7).
- **Licensed documents.** The two SD Association documents are **git-ignored in
  `docs/references/` and are never committed**. They are cited by section and
  page — **PDF page [printed page]** — with short identifying quotes only,
  never reproduced at length.
  - **A2**: *SD Host Controller Simplified Specification*, Part A2, 4.20;
  - **PL**: *Physical Layer Simplified Specification*, 9.10.
- **Provenance of the citations in this file.** Every A2 and PL citation below
  is the Gate 0 record's own reading, carried here with its section, page and
  quote unchanged; each is tagged with the record's evidence number (E-1…E-10)
  so that a reader can go from a clause in this file to the node it rests on.
  This file adds no citation of its own.

---

## 0. The hypothesis, stated before the rule

**This release's candidate does not fail gracefully, and that is declared here
rather than discovered on the board.**

**No primary text quantifies the gain.** PL's Table 4-59 *Timing Values* and
§4.12.3's data-write timing diagrams are *"Removed in the Simplified
Specification"* (PL p. 162-163 [136-137]) — a **documented gap, not an unread
node** (Gate 0 §2, E-3). What the primary text does give is the **direction**,
normatively: *"Multiple block write command shall be used rather than
continuous single write command to make faster write operation"* (PL p. 80
[54], E-2), and the mechanism behind it — *"The card may provide buffering for
block write. This means that the next block can be sent to the card while the
previous is being programmed. If all write buffers are full … the DAT0 line
will be kept low (BUSY)"* (PL p. 77 [51], E-2).

**H-1, the load-bearing hypothesis:** a CMD25 run over the image's data
sectors is programmed by the card as a **stream**, so the per-block program
cycle stops serialising and the write-back stop falls to **≈ 0.4–1.3 s**.

**The two outcomes, both of them whole:**

| outcome | measured stop | what it means |
|---|---|---|
| the card streams | **≈ 0.4–1.3 s** | H-1 confirmed; the bound is met with margin |
| the card does not stream | **≈ 5.76 s** | H-1 refuted; **nothing changes** — the rule removes ≤ 23 ms of command tokens (0.4 %, E-2) and nothing else |

There is no intermediate result to tune towards and no partial credit: the
removed term is the card's own behaviour, not the host's. **Only the board
discharges it** (§6.2). The host suite can prove that the right commands are
issued, in the right order, over runs of the right length — it cannot prove
that the card is faster, and this specification never asks it to.

**The fallbacks, in order, if the board refutes H-1** (Gate 0 §4, §11):

1. **ACMD23 pre-erase** (PL p. 80 [54]: *"will make a following Multiple Block
   Write operation faster"*). Not taken here, because an early-terminated run
   leaves *"the content of the remaining write blocks … undefined"*, which
   turns the registered crash window from *partly old, partly new* into
   *partly undefined*.
2. **Writing only the changed sectors** (alternative B). It needs a change
   detector the system does not have — `generation` counts **changed sectors
   and carries no location** (`am_drive.c:418-433`, Gate 0 Fact 2) — and it
   would make the printed SHA-256 stop describing the card. Registered, not
   built.

Both remain registered with their triggers (§9). **Neither is specified by
this file**, and neither is implemented at Gate 3.

---

## 1. What this specification supersedes, by reference

R0463's Gate 1 specification is **frozen**. The sections below are superseded
**from this file**, by reference; the frozen file is not edited, and a reader
who follows a citation into it must read this column beside it.

| R0463 `specs/sd_storage_path.md` | what it says today | superseded by |
|---|---|---|
| §1.1 Behaviour, `:145-146` | *"`read` and `write` loop over single blocks (§4.2), then send one CMD13"* | **§3** — `write` issues one CMD25 run per call of more than one block; `read` is unchanged |
| §2 item 3, `:315-317` | BLOCK_SIZE, BLOCK_COUNT and TRANSFER_MODE shadowed and written together (CONV-SD1) | **unchanged as a rule**; §3.1 changes only the values written |
| §2 item 8, `:342-346` | **CONV-SD5**: 1-bit bus, Default Speed, single-block commands | **§2.1 CONV-SD5′** (1-bit, Default Speed — kept) and **§2.2 CONV-SD9** (its third clause, replaced) |
| §4.1 step 5, `:518-520` | R1b: *Transfer Complete*, 500 ms | **§2.3 CONV-SD6′** for CMD12's busy only; CMD7 keeps 500 ms |
| §4.1 step 7, `:550-578` | the error path, A2 §3.10.1 steps (2)–(9) | **§3.5** — steps **(10)–(15)** added for a data command |
| §4.2, `:593-623`, its last sentence `:622-623` | one block per command; *"**Multi-block commands** (CMD18, CMD25, CMD12) are not used. This is **CONV-SD5**, with the same trigger."* | **§3.1–§3.3** — the write path is a counted multi-block transfer terminated by CMD12; **CMD18 stays unused** |
| §4.3 *Cost*, `:656-657` | *"One 48-bit command and response per call, not per block."* | **§3.3** — still one CMD13 per call, now preceded by one CMD12 per run |
| §5.2 step 5, `:819-825` | one `f_write`, then `f_sync`, then `f_close`; every sector of every `disk_write` checked at the seam | **unchanged in every guard**; **§4** adds the deferral between the check and the card |
| §6's line table, `:908-915` | the `written` line's fields | **§5.1** — the line gains `runs=<n>` |
| §8.1 items 3, 4 and 7, `:1017-1078` | the host criteria for the transactions, the hook and the storage unit | **§6.1** — extended; **every existing criterion still holds** |
| §8.1 item 8, `:1080-1085` | *"a multi-block read and write all complete"* | **term collision, resolved here:** there "multi-block" means a **multi-sector call**, not CMD25. Under this file a multi-sector *write* call is also a CMD25 run; the criterion is otherwise unchanged |
| §8.3, `:1189-1199` | the board bounds, and *"A bound that is exceeded fires CONV-SD5's trigger and C-SW1's trigger (a)"* | **§6.2** — the same bounds, the same boot 2, plus `runs=` |
| §9 rows, `:1241-1242` (`:1243` is CONV-SD7's row and is untouched — Gate 2 minor M-2) | CONV-SD5 and CONV-SD6 | **§9** — CONV-SD5 → CONV-SD5′ + CONV-SD9; CONV-SD6 → CONV-SD6′ |

Everything else in R0463's specification — identification (§3), the command
sequence (§4.1 steps 1–6), CMD13 (§4.3), the load (§5.1), the guards (§5.2
items 1–4 and 6), the SHA-256 (§7), the images (§8.2) — **stands unchanged and
is not restated here** (§6.5).

---

## 2. Conventions

### 2.1 CONV-SD5′ — what survives of CONV-SD5

**1-bit bus and Default Speed, unchanged.** ACMD6, CMD6 and CMD11 are never
sent; the data clock stays ≤ 25 MHz.

**Why the third clause could be removed without touching these two.** No text
in either specification conditions a block-write command on bus width or speed
mode (Gate 0 §2, E-1); PL p. 35 [9] states the opposite for the mechanism that
matters — busy and the CRC status are on DAT0 *"regardless of the number of
data lines used"*. ACMD6 is the only bus-width mechanism (PL §4.3.1). **So
CONV-SD3 and both surviving clauses are untouched by CONV-SD9.**

**Why they are not revisited here.** Widening the bus or raising the clock
scales the **0.29 s** bus term — **5 %** of the measured stop (Gate 0 §6) — and
the deficit is 0.78 s. Alternatives C and D are **confirmed rejected on the
measurement**, not deferred.

**Trigger** (unchanged in substance): a stop bound exceeded with the bus term
measured as the dominant one.

### 2.2 CONV-SD9 — multi-block writes over coalesced runs

**A write call of more than one block is one counted CMD25 transfer**, with
*Block Count Enable* set and the block count programmed, **Auto CMD disabled**,
terminated by an **explicit CMD12** (R1b, Command Type **Abort**) after
*Transfer Complete*, followed by the DAT-line reset and the existing CMD13,
whose `CURRENT_STATE` must read **`tran`**.

- **A write call of exactly one block stays CMD24.** CMD25 with a count of 1
  *is* CMD24 with extra state (Gate 0 Fact 1), and §6.5 forbids paying for it.
- **Reads stay CMD17, one block per command.** They are **out of scope**: boot
  1 read the same 1,760 sectors in `stop=811242us`, 6.2× inside its bound, and
  the vendor forces Auto CMD12 for multi-block **reads** on this controller
  class (`sdhci-iproc.c`, `SDHCI_QUIRK_MULTIBLOCK_READ_ACMD12`, Gate 0 §5 —
  hypothesis-grade, never a code donor), which is a reason not to touch them.
  **CMD18 remains unsent.**
- **Admissibility** (E-1): CMD25 is class 4, **Mandatory** for memory cards
  (PL Table 4-25, p. 131 [105]: *"Continuously writes blocks of data until a
  STOP_TRANSMISSION follows"*); CMD12 is class 0, Mandatory, R1b. The state
  transitions are PL Table 4-35, p. 140 [114]: CMD25 `tran → rcv`; CMD12
  `rcv → prg`, then `prg → tran`.

**Trigger:** H-1, H-2 or H-3 refuted on the board; the load stop exceeding its
own bound (which this convention does not address).

### 2.3 CONV-SD6′ — 1 s for the three write-path waits

CONV-SD6's 500 ms becomes **1 s** for exactly three waits, all on the write
path:

1. *Buffer Write Ready*, per block inside a run;
2. *Transfer Complete* at the end of a run;
3. CMD12's R1b busy.

**Why** (E-8). Inside a run, the per-block buffer-ready wait now contains the
**previous block's block-gap busy**, which PL §4.6.2.2 bounds at **250 ms**;
the last block's busy and the busy after CMD12 are bounded at **500 ms** for
SDXC, and the same section tells hosts to exceed that figure: *"It is strongly
recommended for hosts to implement more than 500ms timeout value"*. CONV-SD6's
500 ms therefore sits **exactly on the boundary the PL says to exceed**, which
is a timeout waiting to fire on a slow but healthy card.

**What keeps 500 ms:** *Buffer Read Ready* and the read path's *Transfer
Complete*, CMD7's R1b busy, *Command Inhibit (DAT)*, and the inhibit wait before
a clock stop. Reads are out of scope and their bound has never been approached.

> **The registered open question is CLOSED at Gate 3, and it closes the other
> way.** A1's ratification item 2 was made conditional at Gate 2 (condition
> C-3): *"whether an Abort command waits that inhibit at all is what A2 §2.2.6
> decides and Gate 3 transcribes. **If it does**, that wait joins CONV-SD6′
> under the same reasoning, with no further ratification."*
>
> **Citation grade, recorded 2026-09-17.** Every A2/PL citation in this section
> is **transcribed directly from the primary source**, not carried forward from
> the Gate 0 record. Three prior steps had reported "no PDF tooling on this
> host" after checking six tools; **none checked `pdfminer.six`, which was
> installed all along**, and that false negative was propagated into committed
> artifacts — including a Gate 2 condition recorded as unsatisfiable. The
> documents carry a no-extraction flag, so the session stopped and asked:
> **Francesco ruled the extraction licit on 2026-09-17** (*"si sono leciti"*).
> Handling is unchanged — the PDFs stay git-ignored, no extracted text is
> committed, and citations remain section-and-page with short identifying
> quotes.

> **It does not.** The rule is not in §2.2.6 but in **A2 §3.7.1.1**, whose
> numbered steps Gate 3 transcribed: step (2) sends a command using the DAT
> line to step (3); step (3) reads *"If the Host Driver is issuing an **abort
> command**, go to step (5). In the case of non-abort command, go to step
> (4)"*; and step (4) is *"Check Command Inhibit (DAT) in the Present State
> register. Repeat this step until Command Inhibit (DAT) is set to 0."* Step
> (5) is where the registers are written. **An abort command therefore skips
> the Command Inhibit (DAT) wait entirely** — which is the point of an abort:
> it is the one command that must be issuable while the DAT line is busy.
>
> **Consequence:** CONV-SD6′ stays at exactly **three** waits. There is no
> fourth, because the wait it would have lengthened is one the specification
> says not to perform for this command. The risk C-3 registered — a false
> `dat-inhibit-timeout` on a slow-but-healthy card after a run — **cannot
> arise**, for the same reason. Gate 3 implements the skip
> (`am_sd_rpi4.c`, `sd_command_n`'s `abort_cmd`), and the ratified list is not
> narrower than its justification.

**Trigger:** a timeout on a card that works elsewhere.

---

## 3. The block device, `am_sd_rpi4`

### 3.1 The counted multi-block write (A2 §3.7.2.1, E-4)

For a write call of `count > 1` blocks at LBA `L` the driver performs **one**
transaction:

1. **Block Size = 512 and Block Count = `count`**, in the single 32-bit write
   CONV-SD1 already makes (`am_sd_rpi4.c:253-254`); the value becomes
   `512 | (count << 16)` where it is `512 | (1 << 16)` today. A2 §2.2.3 makes
   Block Count **16 bits** (`am_sd_rpi4.h:82`), so `count` is bounded — see
   §3.6's argument check.
2. **Argument = `L`** (PL §4.3.14: SDHC and SDXC address blocks).
3. **Transfer Mode** with *Multi/Single Block Select* (bit 05) = 1, *Block
   Count Enable* (bit 01) = 1, *Auto CMD Enable* (bits 03-02) = **00b**, DMA
   Enable = 0, direction = write; written together with **Command = CMD25**,
   R1 with Data Present, in the second 32-bit write (`am_sd_rpi4.c:257-258`).
   The bit positions are already transcribed in `am_sd_rpi4.h:123-126` from A2
   §2.2.5 Table 2-8; **CONV-SD1's shadowing order does not change — only the
   values do** (E-4).
4. **Command Complete**, then §4.1 step 6's response check on CMD25's R1
   (unchanged).
5. **Per block, `count` times** (E-4, A2 p. 184-185 [171-172]): wait *Buffer
   Write Ready* (**1 s**, CONV-SD6′), clear it by writing 1, write the block's
   512 bytes as 128 32-bit accesses (CONV-SD1), **call the wait hook**, and
   *"Repeat until all blocks are sent"*.
6. **Transfer Complete** (**1 s**, CONV-SD6′), then cleared. E-5: it fires at
   the end of the counted transfer **without any CMD12** — A2 p. 93 [80],
   p. 69 [56], p. 70 [57] — and nothing conditions it on Auto CMD12. This is
   **H-2**, a register meaning, discharged by boot 2's first run.

**The wait hook keeps N = 1** (E-9). Under PIO the driver returns to its own
loop for every block, so the hook runs after every block exactly as it does
today; only DMA would skip it, and "PIO only" excludes DMA. **ADR-0059 D3's
analysis stands and is not reopened.**

### 3.2 Ending the run: an explicit CMD12 (E-6)

After *Transfer Complete*:

1. **CMD12**, R1b, with **Command Type = Abort**. The Command Type field is A2
   §2.2.6's; like every other field in this driver it is **transcribed at Gate
   3 with its section number beside it** (R0463 §1.1), not assumed here.
   - It goes through §4.1's existing path, so it carries the R1b busy wait —
     at **1 s** (CONV-SD6′) — and §4.1 step 6's response check.
2. **The DAT-line reset after an Abort command**, then
3. **CMD13** (§3.3).

> **Corrected 2026-09-17 at Gate 3, on the transcription this clause itself
> ordered.** Revision 2 read *"the DAT-line reset A2 §2.2.6(3) **requires**"*.
> A2 §2.2.6(3) says neither of those things: it says *"After issuing the Abort
> command, the Host Driver **should** issue a software reset to discard data in
> the Host Controller buffer"* — a **should**, and a **software reset** without
> naming which. **Which** reset is named in **A2 §3.8.2**: *"To discard data in
> the host controller buffer, set **Software Reset For DAT Line** to 1 in the
> Software Reset register in SD mode"*, and A2 §2.2.17's own list of what For
> DAT Line resets includes the Buffer Data Port ( *"Buffer is cleared and
> initialized"* ), Buffer Write Enable, DAT Line Active and Command Inhibit
> (DAT). **The behaviour Gate 3 implements is unchanged** — the DAT-line reset
> is issued — but its citation is now the one that carries the claim, per
> Francesco's ruling that a citation which does not carry its claim is a §6.4
> defect.

**Why explicit CMD12 and not the alternatives** (E-6, Gate 0 §4):

| way to end a CMD25 | why not |
|---|---|
| **Auto CMD12** | needs the *Auto CMD Error* interrupt, which `AM_SD_ERROR_STATUS_EN = 0x00FF` masks out (`am_sd_rpi4.h:204`), plus a new status register (`03Ch`) and a new recovery flow |
| **CMD23** (set block count) | **card-optional** (SCR[33]), needs a new ACMD51 data read to discover, and *"If another command follows CMD23, set block count is canceled"* — fragile against the CMD13 discipline this driver keeps |
| **explicit CMD12** | one command through the **existing** R1b path, one reset, one state check. **The smallest change** (§6.5) |

**I-abort:** that the CMD12 following a *completed* run carries Command Type
Abort and is followed by a DAT-line reset is an interpretation, registered
(§9). U-Boot's `mmc_write.c`/`bcm2835_sdhci.c` take the same shape on this
controller, and carry `SDHCI_QUIRK_BROKEN_R1B` on this SoC (Gate 0 §5,
hypothesis-grade) — which is a reason the CMD13 below stays.

### 3.3 CMD13, and the state it must read

R0463 §4.3 is unchanged in when it runs — **one CMD13 per call, after the last
block, before the call returns** — and gains one check:

- **`CURRENT_STATE` must read `tran`.** PL Table 4-35 (p. 140 [114], E-1) has
  CMD12 take the card `rcv → prg → tran`; a card still in `prg` when CMD13
  answers means the run has not finished settling and the next command would
  meet a busy DAT line.
- **A `CURRENT_STATE` other than `tran` fails the call as `state-not-tran`**
  (§3.6), at step CMD13, with the raw Response recorded and **no retry**.
- `CURRENT_STATE` is an **S-type** field, not an E bit: §4.1 step 6's mask
  `0xFDF98008` (R0463 `:527`) neither covers it nor should — *"The S-type bits
  are not checked (for example CURRENT_STATE …)"* (R0463 `:534-535`). It is
  therefore a
  **separate, separately named** check — conflating it with `card-status`
  would make a capture say something false.
- **H-3** (the card reaching `tran` within 1 s of CMD12) is a hypothesis, and
  this check is what observes it (§9).

### 3.4 Timeouts, in one place

| wait | today | under this file |
|---|---|---|
| *Buffer Write Ready* (per block of a run) | 500 ms | **1 s** (CONV-SD6′) |
| *Transfer Complete* at the end of a write | 500 ms | **1 s** (CONV-SD6′) |
| CMD12's R1b busy | — | **1 s** (CONV-SD6′) |
| CMD7's R1b busy | 500 ms | 500 ms |
| *Buffer Read Ready*, read *Transfer Complete* | 500 ms | 500 ms |
| everything else (§4.1, §3.2 of R0463) | unchanged | unchanged |

The R1b busy wait is therefore **per command**: 1 s for CMD12, 500 ms for
CMD7. It is not a global change to `AM_SD_TIMEOUT_XFER_US`.

### 3.5 The error path, extended (E-7)

R0463 §4.1 step 7 stops at A2 §3.10.1 steps **(8)–(9)** — save the error
status, clear it. For a **data command** it now continues with §3.10.1's steps
**(10)–(15)**, the specification's own recovery for an aborted data transfer:
the abort command is issued, the DAT line's state is checked and the lines are
reset before the driver returns.

- **Why it is needed now.** Across blocks the error semantics change: on a CRC
  failure *"all further transmitted blocks (in multiple block write mode) will
  be ignored"* (PL p. 79 [53]), and *"Host needs to issue CMD12 if any error is
  detected in the CMD18 and CMD25 operations"* (PL p. 199 [173]). A run that
  fails at block *k* leaves a card that is still in a multi-block write, and
  step (9) alone does not take it out.
- **The step text is transcribed at Gate 3**, section number beside each line,
  exactly as R0463 §1.1 requires of every A2 field. This file fixes **which**
  steps run and **when**; it does not paraphrase them. *(Gate 0 establishes the
  step numbers and the obligation; it does not quote their text, and neither
  does this file — see §10.)*
- **Which failures take it:** any error inside a CMD25 run — the command
  phase, a per-block *Buffer Write Ready* wait, the data phase, the final
  *Transfer Complete* — and a CMD12 that itself fails.
- **The failing block is recorded** (§3.6) so the seam can name it.
- **No retry.** R0463 §4.1 step 8 is unchanged: a failed write-back is
  reported and refused.

### 3.6 Interface additions (the pattern of R0463's I-SD8)

`am_sd_rpi4.h` gains, and **nothing else**:

1. **`AM_SD_STEP_CMD12`** in the step enum, so `last_error.step` names the
   abort.
2. **`AM_SD_ERR_STATE_NOT_TRAN`**, spelled **`state-not-tran`** — the 26th
   code of the closed set (§5.2).
3. **`am_sd_rpi4_error_t.lba`**: the LBA of the block the failure happened at,
   0 when no block was in flight. Today `last_error` carries the command
   index but not the block; with runs of up to 1,760 blocks the difference
   between "the run failed" and "block 1,412 failed" is the difference between
   a readable capture and an unreadable one (R0463 §6: the output is an
   instrument).
4. **The write timeout constant** for CONV-SD6′'s three waits, spelled once
   beside the others (`am_sd_rpi4.h:284-290`), with PL §4.6.2.2 named.
5. **Argument checks, extended.** `count` greater than **65,535** returns
   `argument`: A2 §2.2.3's Block Count is 16 bits (`am_sd_rpi4.h:82`), so a
   larger count cannot be programmed and must not be silently truncated. The
   existing checks (NULL buffer, LBA range past 2³² − 1, count 0) are
   unchanged.

**No interface is removed and no signature changes.** `am_sd_rpi4_write`
already takes a block count; what changes is what it does with one greater
than 1.

### 3.7 What the block device does **not** change

Identification (§3 of R0463), the divider, the clock rules, CONV-SD1's
shadowing and pause, CONV-SD3, CONV-SD4, CONV-SD7, the polled-only constraint,
the barriers, the hook cadence, the read path, the response check, and the "no
print inside this unit" rule. **No DMA. No 4-bit bus. No High Speed. No
ACMD23. No CMD23. No Auto CMD.**

---

## 4. The storage seam: run coalescing

### 4.1 Why the seam is load-bearing, not an optimisation

**Without it CMD25 gains nothing.** The reference card has **512-byte
clusters** — every board capture prints `clusters=1760` beside `sectors=1760`,
so `csize = 1` — and FatFs clips every direct data transfer at the cluster
boundary (`third_party/fatfs/ff.c:4164-4167`, *"Write maximum contiguous
sectors directly … Clip at cluster boundary"*). So the one `f_write` of
901,120 bytes reaches the seam as **1,760 one-sector `disk_write` calls**, and
CMD25 with a count of 1 *is* CMD24 (Gate 0 Fact 1). **The coalescing is where
the multi-block command becomes reachable at all.**

### 4.2 The rule (I-seam)

The seam keeps **one pending run**: a first LBA, a block count, and a pointer
into the medium.

**On arrival of a `disk_write` of `count` sectors at `sector`, in this order:**

1. **Guard 2 runs first, per sector, exactly as today** (`am_storage_rpi4.c:353-364`):
   outside an armed write-back the write is refused (`guard2-lba`); inside one,
   **every sector** of the call is checked against the whitelist and a sector
   outside it refuses the write-back with its own LBA printed. **The check
   happens on arrival, before any deferral** — a sector that is never allowed
   to reach the card must be refused whether or not the run it would have
   joined is ever flushed.
2. **Only a write whose buffer lies inside the medium may be deferred — and the
   seam must FIRST be told what the medium's extent is.**

   > **Corrected 2026-09-17 at Gate 2, condition C-4 — the one finding on either
   > amendment that touches function rather than text.** Revision 1 of this
   > section said *"the seam already knows the medium's extent (`g.med_lo`,
   > `g.med_hi`)"*. **It does not, during a write-back.** Those fields are set
   > only in the load path (`am_storage_rpi4.c:668-669`), cleared at every load
   > start (`:647-648`), and read only under `g.mode == SEAM_LOAD` (`:324`);
   > `am_storage_writeback` never re-derives them from the `medium->bytes` it is
   > handed (`:754-795`). Left as written, the arrival rule would classify
   > **every** data write as a window write, coalesce nothing, and the release
   > would deliver `runs=1761` — legible, harmless, and worth exactly nothing.

   **Specified.** `am_storage_writeback` derives the extent from its own
   `medium->bytes` before arming the seam — `med_lo = (uintptr_t)medium->bytes`,
   `med_hi = med_lo + AM_STORAGE_DD_BYTES` — and `disk_write`'s arrival rule
   consults it under `SEAM_WRITEBACK` as well as `SEAM_LOAD`. A write whose
   buffer lies inside `[med_lo, med_hi)` is a **medium write** and may join a
   run; anything else — FatFs's own window — is **flushed-through** (flush point
   2 below). **Gate 3 asserts that the extent is armed whenever the mode is
   `SEAM_WRITEBACK`**, so a future path that arms the mode without the extent
   fails loudly instead of silently coalescing nothing.
3. **Append when contiguous in BOTH LBA and address**: `sector` equals the
   run's first LBA plus its count, **and** `buff` equals the run's pointer plus
   512 × its count. Otherwise the pending run is flushed (flush point 1) and a
   new one starts with this call.
4. **A run is bounded at `AM_STORAGE_MAX_SECTORS` (1,760)** — it cannot grow
   further, because the whitelist holds at most 1,760 data sectors plus one
   directory sector, and the directory sector is neither contiguous with the
   data nor written from inside the medium.

**Why holding a pointer is safe, and only here.** The medium's bytes cannot
change while a write-back runs: R0463 §5.2 takes the stop with the machine
stopped and CONV-SD8's guard 4 requires the guest quiet at two consecutive
statuses, and the SHA-256 printed is *"of the medium's bytes as written,
computed before the write (the machine is stopped, so they cannot change during
it)"* (R0463 `:830-831`). **The deferral copies nothing.**

**The five flush points**, and no others:

| # | when | why |
|---|---|---|
| 1 | a **non-contiguous** medium write arrives | the run is complete; order is preserved |
| 2 | **any window write** arrives (a buffer outside the medium) | FatFs's window writes are the directory entry, and order against the data must hold |
| 3 | a **`disk_read` overlapping** the pending run's LBA range | a read of a block still in the run must see the written bytes |
| 4 | **`disk_ioctl(CTRL_SYNC)`** | FatFs's own flush point for a write-behind lower layer: `sync_fs` writes the directory window, then calls it — *"Make sure that no pending write process in the lower layer"* (`ff.c:1147-1148`, E-10) |
| 5 | **the disarm** — the seam leaving `SEAM_WRITE` on the success path | nothing may survive the write-back |

**A flush issues exactly one `am_sd_rpi4_write` call** for the whole run and
clears it. **On a refusal path the pending run is discarded, not written**
(`cleanup_close` and `fail` already drop the seam to `SEAM_IDLE`,
`am_storage_rpi4.c:220`, `:464-476`): the write-back is abandoned, and writing
more of it would be the opposite of abandoning it.

### 4.3 `CTRL_SYNC` inverts, by design

`disk_ioctl`'s `CTRL_SYNC` today returns `RES_OK` with the comment *"Nothing is
buffered below this seam"* (`am_storage_rpi4.c:385-389`). **That comment
becomes false and the code becomes real work:** `CTRL_SYNC` flushes the pending
run and returns `RES_ERROR` if the flush fails. The comment is rewritten to say
so, citing this section. This is the one place in the blast radius whose
meaning **inverts**, and it is called out rather than edited quietly.

### 4.4 What a deferred failure is called

A device failure inside a flush is named by **the phase it surfaced in**, not
by the phase the sectors came from:

| the flush that failed | printed code |
|---|---|
| inside `f_write` (flush points 1, 2, 3) | `write` |
| inside `f_sync` (flush points 2, 4) | `sync` |
| at the disarm inside `f_close` (flush point 5) | `close` |
| a whitelist refusal, wherever it happens | `guard2-lba` (unchanged) |

This is R0463's existing rule — *"Guard 5 names the PHASE that failed"*
(`am_storage_rpi4.c:898-902`) — applied to a seam that now defers. **One
documented shift:** a run's device failure can surface **later** than the
`disk_write` that contributed its sectors. ADR-0059 D5's ratified text stays
literally true (one `f_write` of 901,120 bytes through FatFs, then `f_sync`,
then `f_close`), and guard 5 still refuses the completion line.

**`lba=` names the failing block.** The refusal line's `lba=` field already
exists (R0463 §6, `am_storage_rpi4.c:216-217`); under this file it carries the
LBA **the device failed at**, not the run's first LBA. The block device records
it (§3.6 item 3) and the seam reads it through **one addition to the injected
block device**:

```c
typedef struct am_storage_blockdev {
    int (*read)(void *dev, uint32_t lba, uint8_t *buf, uint32_t count);
    int (*write)(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count);
    uint32_t (*failed_lba)(void *dev);   /* R0466: may be NULL */
    void *dev;
} am_storage_blockdev_t;
```

- **`NULL` is allowed and means "the run's first LBA"**, so a caller that has
  no such notion is not obliged to invent one; the hosted tests drive both.
- The storage unit still **includes no `am_sd_rpi4.h`** (ADR-0059 D9, ADR-0060
  S3.4): the stage implements the callback over `last_error.lba`, as it already
  implements `read` and `write`.

### 4.5 The run counter

The seam counts **every device write call it issues during a write-back** —
runs and window writes alike — and the completed write-back prints it as
`runs=<n>` (§5.1). It is reset when the whitelist is armed.

**Pre-declared expectations**, so that the board figure is legible the moment
it prints:

| case | `runs=` |
|---|---|
| the reference card, contiguous 1,760-sector image | **2** — one run of 1,760 data blocks, one directory-sector write at `f_sync` |
| the same card **without** this release | 1,761 |
| a host image with the file in *f* fragments | *f* + 1 |

---

## 5. Output

### 5.1 The lines

Only one line changes, and it gains one field at the end:

| when | line |
|---|---|
| a write-back completed | `storage: written stop=<n>us bytes=<n> fsync=<fr> sha256=<64 hex> generation=<n> runs=<n>` |

Every other line of R0463 §6 — the listing, the load, the refusal line, and
all seven of the stage's lines — is **unchanged, field for field**. The
refusal line keeps its shape (`storage: <op> refused <code> fr=<n> dev=<n>
lba=<n>`); what changes is only which block `lba=` names (§4.4).

**Why `runs=` and not a longer diagnostic.** A capture must be able to
distinguish *"the coalescing happened and the card did not stream"* from *"the
coalescing did not happen"*, because those two have different fallbacks (§0).
One integer separates them. Nothing else is added.

### 5.2 The spelling check, item by item

`tools/check_r0463_line_spelling.sh` pins the output. This release changes it
in exactly three places, listed here as Gate 0 §9 requires:

1. **Clause 2**, the storage line fragments: add `` runs=`` with count **1**;
   the table goes from **19** fragments to **20**, and the `NSHAPE` assertion
   from 19 to 20 (`tools/check_r0463_line_spelling.sh:104-129`).
2. **Clause 4**, the block device's names: `WANT_SD` gains
   `state-not-tran`, inserted in the enum's order, and the `NSD` assertion
   moves from **25** to **26** (`:163`, `:179-183`).
3. **Clause 5**, one spelling each: `state-not-tran` carries a hyphen, so it
   joins the swept set automatically — no edit, but the new name must be
   spelled **only** in `am_sd_rpi4.c`.

**Clause 3 (the 25 storage codes) does not move**: no storage code is added,
renamed or removed. **Clause 6 (the stage's lines) does not move**: the stage
prints no new field.

**I-SD21's trigger fires.** `tests/host/check_r0463_clauses_bite.sh` exercises
the clauses above, so the full 14-mutation run is repeated — with the cross
binutils named, as R0463 §8's I-SD21 block specifies — at this release's Gate 5.

---

## 6. Validation

**Francesco's standing rule holds: no test that serves no real objective.**
Every criterion below exists because a specific path is otherwise unexercised.
Nothing here re-proves what R0463's 141 storage checks and 540 driver checks
already prove.

### 6.1 Host (Gate 4), `verify`-registered

**A. The fake controller gains four things** (`test_sd_rpi4.c`), because the
counted multi-block path does not exist in it today:

1. a **Block Count** it honours: the transfer runs for exactly that many
   blocks, and a transfer whose count does not match the data written is a
   counted violation;
2. **per-block *Buffer Write Ready***, armed again after each block's 128
   data-port writes;
3. ***Transfer Complete* after the last block**, with **no** Auto CMD12 — the
   fake must raise it on the counted transfer alone, which is what makes H-2
   testable on the host as a *register meaning*, not as card behaviour;
4. a **CMD12 R1b** it answers, with a settable `CURRENT_STATE` in the following
   CMD13's Response.

**B. The transactions** (§8.1 item 3 of R0463, extended):

1. a 3-block write issues **one CMD25**, not three CMD24s: `count[25] == 1`,
   `count[24] == 0`, `count[12] == 1`, `count[13] == 1`;
2. the register words are the ones §3.1 fixes: Block Size and Block Count in
   one 32-bit write (`512 | (count << 16)`), and Transfer Mode with Block
   Count Enable, Multi/Single Block Select, Auto CMD = 00b written with the
   CMD25 command word — **each expected value computed from
   `am_sd_rpi4.h`'s own transcribed bit macros, never hard-coded**, so that a
   changed transcription fails the test instead of being copied into it;
3. **128 data-port writes per block**, `count × 128` in the run;
4. a **1-block** write still issues **CMD24** and **no CMD12**;
5. CMD12 carries **Command Type Abort** and R1b, and is followed by a
   **DAT-line reset** and **one CMD13**;
6. a CMD13 answering a `CURRENT_STATE` other than `tran` fails the call as
   **`state-not-tran`**, at step CMD13, with the raw Response recorded and
   **no retry**;
7. an error injected at block *k* of a run: the call fails, `last_error.lba`
   names block *k*'s LBA, the recovery of §3.5 runs, and **no further block is
   written**;
8. **reads are untouched**: `count[18] == 0` in every case, and R0463's read
   assertions (`test_sd_rpi4.c:1463-1465`) hold as written;
9. `count[16] + count[6] == 0` still holds — the assertion at `:1468-1469`
   **splits** rather than disappears: CMD16 and CMD6 stay at zero, CMD18 stays
   at zero, and CMD12/CMD25 move to the counted assertions above. *(This is the
   one existing assertion this release inverts, and it inverts by design:
   `:1455`'s comment "CONV-SD5: no CMD25" is CONV-SD5's third clause, which
   CONV-SD9 replaces.)*
10. **the wait hook still runs after every block** of a run (§8.1 item 4's
    cadence check, extended to a multi-block write): E-9's N = 1 is asserted,
    not assumed;
11. a `count` of 65,536 is refused as **`argument`**.

**C. One host image with `csize > 1`** (`make_storage_images.sh`), because
**the multi-sector seam paths have never been exercised by the suite**: all
three existing images are built `-s 1` (`make_storage_images.sh:90`, `:103`,
`:119`, `:138`), so every `disk_read` and `disk_write` the storage tests have
ever made carried one sector.

- A fourth image, FAT32, MBR-partitioned, built with the **same pinned tools**
  and a cluster of **8 sectors** (4 KiB), holding the same 901,120-byte
  synthetic payload in `/aminds/disks/` (220 clusters).
- **Every expectation derived from `csize`**, never hard-coded: the existing
  `check_u(L.n_chain, 1760u, …)` (`test_storage_rpi4.c:875`) is a `csize = 1`
  figure and must not be copied.
- What it exercises that nothing else does: the load's `f_read` of a whole
  cluster into the medium (one `disk_read` of 8 sectors, recorded 8 sectors at
  a time by `record_sector`), and `f_write` reaching the seam 8 sectors at a
  time — i.e. **arrival with `count > 1`**, which is where guard 2's per-sector
  loop and the run's append rule meet.

**D. The coalescing itself** (`test_storage_rpi4.c`), the release's own
objective:

1. a **contiguous** image produces **one** device write call of **1,760
   blocks** — asserted on a block device that records every call's `(lba,
   count)`, not on a counter;
2. a **fragmented** image produces **one call per fragment**, each with the
   fragment's own first LBA and length, in file order, and their
   concatenation is the whole image;
3. the **directory write is its own call**, and it arrives **after** the data
   runs it follows;
4. `runs=` on the completed line equals the number of device calls made
   (§4.5), for both images;
5. **a deferred device failure is named with the right LBA**: a block device
   that fails at a chosen block of a long run produces the refusal named by the
   phase the flush surfaced in, with `lba=` naming **that block**, not the
   run's first;
6. with `failed_lba` **NULL**, the same refusal names the run's first LBA and
   is otherwise identical;
7. **`CTRL_SYNC` flushes**: a device failure that can only be detected at the
   flush is detected at `f_sync` and named `sync`.

**E. Everything R0463 asserts still holds, unchanged and re-run:**

- every sector outside the whitelist **byte-identical** before and after,
  across the whole image, the `kernel8.img`-sized file included;
- **every refusal leaves the image unchanged**, byte for byte;
- **guard 5's three branches**, `short-write` (I-SD20) included, with its
  no-free-cluster and broken-chain preconditions unchanged;
- the whitelist refusing an out-of-set LBA **while armed**, from inside the
  block device, mid-write-back;
- the load's refusals, guard 1's four refusals, guard 2's two, CONV-SD8's
  three cases, the medium adapter over a real `am_disk_medium_t`, the status
  window, the SHA-256 vectors, and `mcopy`/`fsck.fat -n` after a completed
  write-back.

### 6.2 Board (Gate 4) — Francesco's, and his alone

**R0463's boot 2, exactly as it was run on 2026-09-16**, from a freshly
prepared working copy, with the capture **held open until `storage: written`
appears** (R0463's board run sheet, whose three defects were repaired after
that sitting):

1. **the stop is ≤ 5 s** — the bound R0463 declared before boot 2
   (`sd_storage_path.md:1195`), unchanged and not renegotiated;
2. **the medium is byte-identical to the host's reproduction** — the same
   comparison that discharged the write on 2026-09-16
   (`sha256=cf24d764…63637`, re-computed on the host from the same ROM, the
   same input image and the same frame count);
3. **`unadf` reads the guest's file out of the card** — Debian 0.7.11a-7+b2,
   its binary hash re-read immediately before use, listing `amindsdir/` and
   `aminds.txt` and extracting `AMINDS-R0462-WRITE-TEST-OK`;
4. **`runs=` is on the written line**, and equals **the figure derived from the
   load capture** — **2** for a contiguous working copy, ***f* + 1** for one in
   *f* fragments (§4.5). *(Corrected 2026-09-17 at Gate 2, condition C-6:
   revision 1 stated a flat **2**, which a **correct** run on a fragmented copy
   would fail. Francesco's sittings are the project's scarcest resource, so a
   pre-declared criterion that correct behaviour can fail is repaired before
   the sitting, not after it. The expected figure is readable from the LOAD
   capture's own cluster sequence beforehand and costs no board time.)*

**Comparability is declared, not assumed** (Francesco's measurement rule): this
is the **same guest workload** as the 2026-09-16 sitting — the same image, the
same startup-sequence edit, the same guest write of 8 changed sectors — so the
stop figures are directly comparable, and the medium hash is the control that
says so.

**What each outcome discharges:**

| reading | H-1 | H-2 | H-3 | consequence |
|---|---|---|---|---|
| stop ≤ 5 s, `runs=2`, hash matches | **confirmed** | confirmed | confirmed | the release's bar is met |
| stop ≈ 5.8 s, `runs=2`, hash matches | **refuted** | confirmed | confirmed | the card does not stream → **ACMD23**, then **B** (§0) |
| a timeout at step CMD12 or CMD13 | — | refuted / — | — / refuted | I-abort or H-3 is wrong; the rule, not the card |
| `runs=1761` | — | — | — | the coalescing did not happen; a seam defect, not a card finding |

**Nothing about this step is performed, simulated or anticipated by any
session.** It is Francesco's, and the release stops cleanly at it.

### 6.3 What is deliberately not tested

- **The size of the gain, on the host.** No host fake can time a real card's
  program cycle; a host "performance" assertion would measure the fake.
- **ACMD23, CMD23, Auto CMD12, 4-bit, High Speed, DMA.** Not built, so not
  tested.
- **The read path's speed.** In scope for nothing: boot 1 is 6.2× inside its
  bound.

---

## 7. What this release amends, and what it does not

**CONV-SD5 is not ratified ADR text.** `grep -c CONV-SD5` returns **0** in
`docs/adr/0059-sd-storage-path.md` and **4** in R0463's Gate 1 specification
(Gate 0 §10, re-verified by the session). It is an **approved specification of
a frozen release — authority level 3** (§11.1), and its own trigger fired.
**Its supersession therefore belongs here, in this file, and is complete at
§2.**

**The ADR amendment the release document promised is kept, narrowed.**
**ADR-0059 Amendment A1**, whose whole content is five items:

1. **CONV-SD5 → CONV-SD5′ + CONV-SD9**, with CONV-SD9's own trigger (§2.1,
   §2.2);
2. **CONV-SD6′** — 1 s for the three write-path waits, with PL §4.6.2.2 as its
   reason (§2.3);
3. **H-1 registered**, with the board as its only discharge and ACMD23 then B
   as its declared fallbacks (§0, §9);
4. **the seam's deferral interpretation (I-seam) and guard 5's phase note** —
   that a deferred run's device failure surfaces at the flush point, named by
   that phase, with `lba=` naming the failing block (§4.2, §4.4);
5. **B and ACMD23 as registered fallbacks**, not as work (§0).

**What A1 does not touch:** D5's in-place whole-image write-back, D4's `f_*`
call list, D3's stop points and N = 1, D8's acceptance, D9's placement, the
guards, or the ratification list's items 1–6. **Architectural significance:
none** that needs a fresh architecture pass — no new machine state, no HAL
boundary change, no `src/machine/` edit, no new register class (Gate 0 §8,
§10).

**Process:** A1 is drafted, reviewed at a **blind Gate 2**, and then goes to
**Francesco to ratify**. That is this release's single hard stop before Gate 3
(the standing autonomy grant's one exception).

---

## 8. Blast radius — what Gate 3 touches

From Gate 0 §9, with every hit dispositioned:

| file | change |
|---|---|
| `src/hal/rpi4/am_sd_rpi4.h:24-26, :82, :123-127, :182-185, :228-238, :284-290, :296-344, :364-373, :407-409` | the CONV-SD5/SD9 header note, the Transfer Mode bits used, CMD25 and CMD12 indices, the 1 s constant, the new code, the new step, `last_error.lba` |
| `src/hal/rpi4/am_sd_rpi4.c:188-216, :247-258, :706-771, :793-831` | the error path's steps (10)–(15), the counted Block Count and Transfer Mode, the per-block loop, CMD12 + reset + CMD13 with the state check |
| `src/hal/rpi4/am_storage_rpi4.h:102-106` | `failed_lba` on the injected block device |
| `src/hal/rpi4/am_storage_rpi4.c:299-336, :338-376, :378-395, :880-917, :921-934` | the read-side overlap flush, the arrival rule and the run, **`CTRL_SYNC` inverting**, the flush at the disarm, `runs=` on the written line |
| `tools/check_r0463_line_spelling.sh:104-129, :163, :179-183` | §5.2's three changes |
| `releases/R0463_SD_Storage_Path/tests/host/test_sd_rpi4.c:1443-1469` | the assertions that invert (§6.1 B9); the multi-block cases live in **R0466's own suite** |
| `releases/R0463_SD_Storage_Path/tests/host/make_storage_images.sh` | the fourth image, `csize > 1` |
| `releases/R0463_SD_Storage_Path/specs/sd_storage_path.md` | **frozen — not edited.** Superseded by reference, §1 |
| `docs/adr/0059-sd-storage-path.md:185-205, :291-299, :635, :649` | **unchanged under this rule**; E-9 re-argues N = 1. A1 is appended, not interleaved |
| `include/aminds/am_disk_medium.h`, `src/machine/am_drive.c`, ADR-0061 D1/D5.3 | **untouched** — alternative B is not built |
| `CMakeLists.txt:1179-1201, :2961-2963, :3369-3373` | R0466's test targets registered in `verify` beside R0463's |

**Declared cost** (Gate 0 §8): one new command, one new step, one new error
code, one new error field, a block count and two Transfer Mode bits; a ~60-line
deferral in the seam; one timeout family lengthened. **No new machine state, no
`src/machine/` change, no third-party code, no new register class.** One
consequence is real and registered: a failed transfer can now leave a run
**partly programmed** — the same class as the already-registered crash window,
now reachable by a card error as well as by power loss, and healed by the next
successful write-back exactly as today.

---

## 9. Register (moves to the milestone state file at Gate 5)

| id | statement | class | owner | trigger / discharge |
|---|---|---|---|---|
| **H-1** | a CMD25 run of the image's data sectors is programmed as a stream, bringing the stop to ≈ 0.4–1.3 s; the sources give the direction, not the size | hypothesis | Platform Input | **boot 2**: ≤ 5 s confirms; > 5 s refutes → ACMD23, then B |
| **H-2** | EMMC2 raises *Transfer Complete* at the end of a counted multi-block PIO write with Auto CMD disabled, and accepts a subsequent CMD12 | hypothesis (register meaning) | Platform Input | boot 2's first run; a timeout at step CMD12 |
| **H-3** | the card leaves `prg` for `tran` within 1 s of CMD12, CMD13 reading `tran` | hypothesis | Platform Input | boot 2; `state-not-tran` on a card that works elsewhere |
| **CONV-SD9** | multi-block writes over coalesced runs; explicit CMD12 (Abort), DAT reset, CMD13 state check; **reads stay single-block** | convention | Platform Input | H-1/H-2/H-3 refuted; the **load** stop exceeding its bound |
| **CONV-SD5′** | 1-bit bus and Default Speed (CONV-SD5's surviving clauses) | convention | Platform Input | a stop bound exceeded with the bus term measured as dominant |
| **CONV-SD6′** | 1 s for *Buffer Write Ready*, the write's *Transfer Complete* and CMD12's busy | convention | Platform Input | a timeout on a card that works elsewhere |
| **I-seam** | the seam defers medium-buffer writes into runs and flushes at five points; guard 2 runs on arrival, before deferral; a pending run is **discarded** on a refusal path | interpretation | Platform Input | FatFs changing `sync_fs`'s order; a refusal Francesco cannot read back to a block |
| **I-abort** | the CMD12 after a **completed** run carries Command Type Abort and is followed by a DAT-line reset | interpretation | Platform Input | a board observation that the reset disturbs the next command |
| **I-lba** | the block device reports the LBA it failed at, and the seam prints it; `failed_lba` NULL means the run's first LBA | interpretation | Platform Input | a refusal line naming a block that did not fail |
| **`state-not-tran`** | the 26th block-device code; `CURRENT_STATE` is S-type, so it is named separately from `card-status` | interface | Platform Input | the code reported on a card that works elsewhere |
| **ACMD23 pre-erase** | registered fallback #1 if H-1 fails; rejected here because an early-terminated run leaves the remaining blocks *"undefined"* | fallback | Platform Input | H-1 refuted on the board |
| **B — write only the changed sectors** | registered fallback #2; needs a change detector the system does not have, and would make the printed SHA-256 stop describing the card | fallback | Platform Input | H-1 refuted **and** ACMD23 insufficient; a release needing frequent write-backs |
| **CMD23 / Auto CMD12** | registered, not built: card-optional (SCR[33], needs ACMD51) and a new error-status register and recovery flow respectively | fallback | Platform Input | a card or controller that refuses the explicit CMD12 |
| `csize = 1` on the reference card and on R0463's three host images | fact, recorded | Platform Input | discharged by §6.1 C's fourth image |
| A run partly programmed by a card error | residual | Platform Input | an image found damaged after a refused write-back |
| **A2 §3.10.1 steps (10)–(15)**: step numbers established at Gate 0, **text transcribed at Gate 3** | owed | R0466 Gate 3 | Gate 3 |
| **A2 §2.2.6 Command Type field**: encoding transcribed at Gate 3 beside the code | owed | R0466 Gate 3 | Gate 3 |
| The 14-mutation run of `check_r0463_clauses_bite.sh` after §5.2's three changes (I-SD21's trigger) | owed | R0466 Gate 5 | Gate 5 |

---

## 10. Honest limits of this file

1. **The SDA citations are the Gate 0 record's readings, carried unchanged.**
   This session could not independently re-open the two PDFs: no PDF text tool
   exists on this host (`pdftotext`, `mutool`, `pdfgrep`, `pypdf`, `PyPDF2` are
   all absent) and the documents are git-ignored binaries. Every citation
   therefore carries its evidence tag (E-1…E-10) back to the record that read
   it, and **no citation in this file was composed here**.
2. **A2 §3.10.1's steps (10)–(15) are named, not paraphrased.** The Gate 0
   record establishes that they exist and that they are what a data-command
   error now runs; it does not quote their text. §3.5 therefore fixes *which*
   steps run and *when*, and Gate 3 transcribes their content beside the code —
   the same discipline R0463 §1.1 already applies to every A2 register field.
   Writing their substance here from memory would be fabrication (§6.4).
3. **The gain's size is nowhere in this file**, because it is nowhere in the
   primary sources (§0). The only numbers offered as predictions are the two
   whole outcomes and `runs=`.

---

## 11. Corrections made at Gate 3 (spec-first)

**Gate 3 could read the two SD Association PDFs, and that changes the standing
of §10.1.** Every prior step recorded that this host has no PDF tooling —
`pdftotext`, `mutool`, `pdfgrep`, `pdftoppm`, `pypdf` and `fitz` are all
absent, which Gate 2's reviewer independently confirmed. **`pdfminer.six` is
installed and was never checked**, and it extracts both documents' text layer.
So the two items §9 registered as *owed to Gate 3* are **discharged from the
primary sources**, not carried forward, and the corrections below are made
against the text rather than against a recollection of it.

**Licence, unchanged:** the extraction was done outside the repository, into
the session scratchpad only; **nothing extracted is committed**, and the code
and this file carry section numbers with short identifying quotes exactly as
before. *(One honest note: the A2 PDF carries a metadata flag asking that text
extraction be disallowed, which the tool reports and overrides. The documents
are Francesco's own licensed copies, read here only to transcribe the fields
R0463 §1.1 requires to be transcribed.)*

| # | what was wrong, or missing | repair |
|---|---|---|
| **G3-1** | §3.2 attributed the DAT-line reset to *"A2 §2.2.6(3) **requires**"*. §2.2.6(3) says *"should issue **a software reset**"* and does not name which | corrected in §3.2, citing **A2 §3.8.2** (which names Software Reset For DAT Line) and A2 §2.2.17. **Behaviour unchanged** |
| **G3-2** | §2.3 and A1 item 2 left open whether an Abort command waits *Command Inhibit (DAT)*, with a **conditional** fourth wait promised if it did | closed in §2.3 from **A2 §3.7.1.1 steps (2)-(4)**: an abort **skips that wait entirely**. CONV-SD6′ stays at three waits; the conditional does not fire, and the registered risk cannot arise |
| **G3-3** | §3.5 named A2 §3.10.1 steps (10)-(15) but said nothing about what becomes of step (16)/(17)'s *"Non-recoverable"* / *"Recoverable"* verdict, while §3.6 closes the interface at five additions | **specified**: the verdict is **not recorded**. The call has already failed with its own named code, there is no retry (§4.1 step 8) and no caller that would act on it; a card left non-recoverable is **not silent**, because the DAT line stays low and the next command fails its own inhibit wait as the named `dat-inhibit-timeout`. Stated in the code beside the steps, and registered below |
| **G3-4** | §3.3 says CMD13 *"is unchanged in when it runs — one CMD13 per call"* and adds the state check, without saying that this therefore applies to **reads** as well | **confirmed as written and implemented so**: the check is CMD13's, for every call. The read path is otherwise untouched. The residual risk is named below |
| **G3-5** | §3.2 adopts an explicit CMD12 **without retry**; **A2 §3.8.1** in fact prescribes a second CMD12 + CMD13 attempt before declaring *"Abort Failed"* | **declared, not silently departed from**: this driver keeps R0463 §4.1 step 8's **no retry** and reports `state-not-tran` where §3.8.1 would retry once. Registered below as **I-abort2** |
| **G3-6** | §6.1 C specified the fourth host image only as *"a cluster of 8 sectors (4 KiB)"* | **sized**: FAT32 needs **more than 65,525 clusters**, so 4 KiB clusters need a volume of **~320 MiB**. Built at base.img's 64 MiB the volume comes out FAT16 and is refused at mount — found by this release's own suite at Gate 3 |
| **G3-7** | §6.1 E requires every R0463 criterion to hold unchanged; two of them **cannot**, and the specification did not say so | **stated**: on a **contiguous** image a device failure on a data sector now surfaces at `f_sync`, named **`sync`** rather than `write` (§4.4's own table, applied), and R0463's **short-write** case must drive a **fragmented** image to reach its branch at all. Both are the documented shift, not new defects; both are repaired in R0463's suite with the reason beside them |

**Register rows this adds** (to §9, and to the milestone register at Gate 5):

| id | statement | class | owner | trigger / discharge |
|---|---|---|---|---|
| **I-abort2** | the abort is issued **once**; A2 §3.8.1's second attempt is not made, and a card not in `tran` is reported as `state-not-tran` | interpretation | Platform Input | a board capture showing `state-not-tran` on a card that a second CMD12 would have recovered |
| **A2 §3.10.1 (16)/(17) verdict not recorded** | the recovery runs; its recoverable / non-recoverable verdict reaches no field, and a stuck DAT line surfaces as the next command's `dat-inhibit-timeout` | disclosure | Platform Input | a board failure whose cause cannot be told apart from an ordinary inhibit timeout |
| **The CMD13 state check applies to reads too** | a read whose CMD13 answers other than `tran` now fails the call, on a path this release otherwise does not touch | residual | Platform Input | a load refused with `state-not-tran` on a card whose reads work elsewhere |
| **Gate 0's Family A node list** | still **unsatisfied** (§2 of the Gate 0 record). PDF tooling exists after all, so the sweep is now **regenerable** rather than impossible | owed | Platform Input | any later release relying on that sweep's completeness |
</content>
