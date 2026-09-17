# R0466 — Gate 0 research record: the write-back stop overruns its bound

**Investigated 2026-09-16 by the `gate-deep-investigation` subagent (Fable), at
commit `3382906b`, under `docs/guides/GATE0_RESEARCH_PROTOCOL.md`.** Nothing was
written into the repository by the agent; the specification extracts lived only
in the session scratchpad.

**Verified by the orchestrating session** on the code, the pinned FatFs source
and the committed captures. **This record corrects five statements the session
itself had written into the release document and the milestone register** — see
§12.

**Citation form.** PL = *Physical Layer Simplified Specification 9.10*; A2 =
*SD Host Controller Simplified Specification Part A2 4.20*. Both are
**git-ignored in `docs/references/` and are never committed**; they are cited by
section and page (**PDF page [printed page]**) with only short identifying
quotes.

---

## 0. The question, and two facts that change it

Boot 2 on the board: `written stop=5781233us bytes=901120 … generation=8`
against a bound of ≤ 5 s (`R0463 specs:1195`). Boot 1 read the same 1,760 sectors
in `stop=811242us`. 1,760 × 3,285 µs = 5,781,600 µs — **the per-sector figure
accounts for the whole stop**; mount, guard 1's walk and the SHA-256 are noise.

**Fact 1 — the reference card has 512-byte clusters, and that alone defeats the
candidate this release was opened with.** Every boot printed `clusters=1760`
beside `sectors=1760`; `g.n_clusters` counts one `f_read` per cluster
(`am_storage_rpi4.c:675-691`), so `cluster_bytes = 512`, i.e. `csize = 1`. FatFs
clips every direct data transfer at the cluster boundary —
`third_party/fatfs/ff.c:4164-4167`, *"Write maximum contiguous sectors directly …
Clip at cluster boundary"* (the read side identically at `:4049-4053`). **So
`f_write` issues 1,760 one-sector `disk_write` calls, and a CMD25 issued inside
`am_sd_rpi4_write(count)` would carry `count = 1` every time: zero gain.** The
host test images are built `-s 1` too (`make_storage_images.sh:90`), so the
multi-sector seam paths have never been exercised by the suite either. *Verified
by the session in `ff.c` and in all three committed captures.*

**Fact 2 — `generation` counts changed sectors, not transfers.**
`am_drive.c:418-433` increments it once per decoded sector **whose bytes really
changed** (ADR-0061 D1.1/D5.3, whose comment says so). `generation = 8` is eight
changed sectors, and carries **no location**. *Verified by the session.*

---

## 1. Sources and their weight (Family B)

| source | class | weight |
|---|---|---|
| PL 9.10 | primary (ADR-0060 S1) | card-side protocol: CMD25/CMD12/CMD23/ACMD23, busy, states, timeouts |
| A2 4.20 | primary (ADR-0060 S1) | host-controller programming: Transfer Mode, Block Count, Auto CMD12/23, Transfer Complete, error recovery |
| FatFs R0.16 `ff.c` (pinned, ADR-0060 S2/S3) | primary for the library's own behaviour | how `f_write`/`f_sync` reach the seam |
| the board captures, `am_sd_rpi4.c`, `am_storage_rpi4.c`, `am_drive.c` | the project's own evidence | the measured figures and today's guard semantics |
| `sdhci-iproc.c`, Linux `sdhci.c`/`core/block.c` (rpi-6.6.y `bba53a11`), U-Boot v2025.01 | **secondary, hypothesis-grade, never code donors** (ADR-0060 S4) | how two stacks terminate CMD25 on this controller class |

Independence: the Linux files share one tree; U-Boot's SDHCI driver is
historically derived from Linux's. **Treated as one and a half sources, not two.**

---

## 2. Family A sweep — corpus and dispositions

A2 is **235** extracted pages and PL **410** (revision 1 said 234 and 409, written without being able to open them; §2.1 carries the tool's figures). Both have a text layer. Bare pattern per file for the
node list; contexts printed separately. Terms swept: `CMD25`, `CMD23`/`ACMD23`,
`CMD12`/`Auto CMD12`, `Multiple Block`, `Block Count Enable`, `Auto CMD Error`,
`Stop At Block Gap`, `busy`/`Write Ready`/`Transfer Complete`, `R2W_FACTOR`,
`CMD_SUPPORT`, `Bus Width`/`4-bit`/`1-bit`, `N_WR`/`Ncr`/`Timing Values`.

> **Appendix owed and now supplied** *(Gate 2, condition C-7)*. Revision 1 said
> the full node lists were *"held with the record"* — and the record's own
> header says the extracts *"lived only in the session scratchpad"*, so they
> were gone, which makes the Gate 0 Protocol's Family A checklist (A-ii: every
> node a sweep returns, listed with a one-line disposition) unsatisfiable for
> this release. The licence constraint explains why the *text* cannot be
> committed; it does not explain why **section and page numbers with one-line
> dispositions** could not be.
>
> **And this session cannot supply them either, which is said rather than
> promised.** The per-node extracts lived in the investigating agent's
> scratchpad and are gone, and **no PDF tool exists on this host** —
> `pdftotext`, `mutool`, `pdfgrep`, `pdftoppm`, `pypdf` and `fitz` are all
> absent, which the Gate 2 reviewer independently confirmed. Regenerating the
> lists therefore requires either that tooling or a fresh reading of the
> licensed PDFs, and **inventing page numbers to satisfy a checklist would be
> exactly the fabrication §6.4 forbids.**
>
> **Registered as owed, with an owner and a trigger:** the swept-term node list
> (section and PDF page, one-line disposition each, **no quoted text**) is owed
> to R0466's Gate 3 by whoever has PDF tooling available; owner Platform Input;
> trigger — Gate 3 opening, or any later release relying on this sweep's
> completeness. Until then **Family A's checklist is UNSATISFIED for this
> release**, and that is a disclosed gap, not a discharged one.

Full node lists with per-node dispositions are **not in this record** (see the
note above); the
load-bearing ones are cited in §3. Three dispositions matter beyond their own
node:

- **No text in either specification conditions a block-write command on bus
  width or speed mode.** PL p.35 [9] states the opposite for the mechanism that
  matters: busy and the CRC status are on DAT0 *"regardless of the number of data
  lines used"*. ACMD6 is the only bus-width mechanism (PL §4.3.1).
- **Table 4-59 *Timing Values* and §4.12.3's data-write timing diagrams are
  "Removed in the Simplified Specification"** (PL p.162-163 [136-137]). This is a
  **documented gap, not an unread node** — it is why the size of the gain cannot
  be derived (§3, E-3).
- Figures carry captions only in the extracted text; Figure 3-13's flow is fully
  restated as numbered steps on A2 p.185 [172], which was read.


### 2.1 The swept-term node list — PAGE NUMBERS ONLY, no quoted text

*(Supplied 2026-09-17, discharging Gate 2's condition C-7. Regenerated with
`pdfminer.six` — see the note above: the extraction is licit by Francesco's
ruling, and only page numbers are recorded here. **The counts below are the
tool's, and they correct revision 1's**, which were written without being able
to open the documents: A2 is **235** extracted pages and PL **410**, not 234
and 409; and revision 1's per-term figures — e.g. "`CMD25` 40 nodes" in A2 —
were node counts of a sweep nobody could run. The load-bearing dispositions in
§3 are unchanged and were each read.)*

**A2 — SD Host Controller Simplified Specification 4.20 (235 pages)**

| term | pages | PDF page numbers |
|---|---|---|
| `CMD25` | 3 | 40, 51, 56 |
| `CMD23` | 16 | 5, 17, 26, 38, 40, 49, 56, 61, 62, 71, 94, 96, 107, 108, 110, 224 |
| `CMD12` | 32 | 5, 8, 10, 12, 26, 41, 42, 43, 56, 59, 61, 62, 65, 71, 94, 96, 107, 108, 110, 125, 138, 183, 185, 187, 189, 190, 191, 196, 200, 201, 224, 234 |
| `Multiple Block` | 4 | 55, 183, 185, 190 |
| `Block Count Enable` | 7 | 38, 40, 41, 52, 57, 134, 137 |
| `Auto CMD Error` | 21 | 6, 9, 12, 13, 26, 40, 41, 42, 45, 56, 62, 65, 71, 96, 101, 105, 107, 108, 125, 126, 201 |
| `Stop At Block Gap` | 20 | 8, 11, 32, 33, 34, 58, 68, 69, 70, 71, 78, 79, 87, 92, 93, 205, 207, 208, 209, 210 |
| `Buffer Write Ready` | 8 | 24, 68, 87, 92, 100, 104, 184, 185 |
| `Transfer Complete` | 31 | 24, 30, 33, 35, 37, 50, 68, 87, 92, 93, 100, 104, 118, 135, 182, 183, 184, 185, 186, 187, 188, 189, 192, 204, 205, 207, 208, 209, 210, 219, 220 |
| `R2W_FACTOR` | 0 | — (term absent from this document) |
| `CMD_SUPPORT` | 0 | — (term absent from this document) |
| `Bus Width` | 8 | 7, 10, 19, 73, 122, 162, 171, 203 |

**PL — Physical Layer Simplified Specification 9.10 (410 pages)**

| term | pages | PDF page numbers |
|---|---|---|
| `CMD25` | 37 | 36, 45, 64, 77, 80, 117, 124, 126, 130, 131, 134, 140, 172, 173, 175, 180, 183, 184, 190, 191, 199, 202, 203, 204, 214, 216, 217, 218, 220, 224, 280, 316, 321, 323, 326, 340, 405 |
| `CMD23` | 31 | 9, 80, 99, 122, 124, 125, 126, 127, 130, 133, 134, 135, 139, 140, 141, 149, 184, 199, 200, 209, 210, 214, 216, 217, 218, 236, 268, 271, 321, 323, 326 |
| `CMD12` | 36 | 7, 8, 16, 17, 24, 76, 77, 78, 79, 114, 121, 122, 124, 125, 128, 135, 139, 140, 162, 163, 180, 184, 199, 209, 210, 212, 216, 217, 218, 219, 278, 316, 318, 320, 323, 331 |
| `Multiple Block` | 19 | 10, 13, 17, 19, 20, 34, 80, 134, 135, 162, 277, 315, 316, 317, 323, 326, 331, 334, 335 |
| `Block Count Enable` | 0 | — (term absent from this document) |
| `Auto CMD Error` | 0 | — (term absent from this document) |
| `Stop At Block Gap` | 0 | — (term absent from this document) |
| `Buffer Write Ready` | 0 | — (term absent from this document) |
| `Transfer Complete` | 0 | — (term absent from this document) |
| `R2W_FACTOR` | 10 | 24, 121, 122, 252, 257, 259, 260, 261, 263, 265 |
| `CMD_SUPPORT` | 3 | 175, 266, 271 |
| `Bus Width` | 2 | 24, 270 |

**Dispositions.** Every page above was either **used** (cited in §3 with its
section and a short identifying quote) or **consulted and found not to bear on
the stop rule** — the UHS-II, ADMA/SDMA, SPI-mode, Speed-Class, CQ, SDUC and
Force-Event pages, which this release's PIO / 1-bit / SD-mode posture excludes.
Terms reading **0** are absent from that document by construction: the four
host-controller register terms appear only in A2, and `R2W_FACTOR` /
`CMD_SUPPORT` only in PL.

---

## 3. What the primary sources establish

**E-1 — CMD25 and CMD12 are admissible under the existing posture,
unconditionally.** CMD25 is class 4 (PL Table 4-25, p.131 [105]: *"Continuously
writes blocks of data until a STOP_TRANSMISSION follows"*), **Mandatory** for
memory cards; CMD12 is class 0, Mandatory, R1b. State transitions (Table 4-35,
p.140 [114]): CMD25 `tran → rcv`; CMD12 `rcv → prg`, then `prg → tran`. **ACMD6,
CMD6 and CMD11 stay unsent: CONV-SD3 and the 1-bit / Default Speed halves of
CONV-SD5 are untouched.**

**E-2 — why single-block writes cost seven times a read, and it is NOT the
command tokens.** PL p.77 [51]: *"The card may provide buffering for block write.
This means that the next block can be sent to the card while the previous is
being programmed. If all write buffers are full … the DAT0 line will be kept low
(BUSY)."* PL p.80 [54], normative: *"Multiple block write command shall be used
rather than continuous single write command to make faster write operation."*
Host side: each CMD24 leaves the card in `prg`, busy on DAT0; the next DAT-line
command waits *Command Inhibit (DAT)*, which follows *DAT Line Active*, cleared
only *"When the SD card releases write busy of the last data block"* (A2 p.70
[57]). **Every single-block write therefore serialises one full program cycle.**

Arithmetic: one 512-byte block on a 1-bit bus is 4,114 clocks = 164.6 µs at
25 MHz; 1,760 blocks = **0.290 s**. A command/response pair is ≤ 160 clocks =
6.4 µs; today's two pairs per sector total ≤ 23 ms — **0.4 %**. The
write-specific term is **≈ 2,820 µs per block**, and it is the card's per-block
program/busy cycle.

> **This corrects the release document.** "The cost is per command" is wrong;
> it is **per single-block program cycle**. The command tokens are negligible.

**E-3 — no streaming-rate figure exists in either specification.** Only upper
bounds: block-gap busy ≤ 250 ms, last busy and busy after CMD12 ≤ 500 ms for
SDXC (PL §4.6.2.2), with *"It is strongly recommended for hosts to implement more
than 500ms timeout value"*. **The direction of the gain is primary-source text;
its size is a hypothesis (H-1).**

**E-4 — how a counted multi-block PIO write is programmed** (A2 §3.7.2.1,
p.184-185 [171-172]): Block Size 512; Block Count N; Transfer Mode with
*Multi/Single Block Select* = 1 and *Block Count Enable* = 1; then **per block**
wait *Buffer Write Ready*, clear, write 512 bytes, *"Repeat until all blocks are
sent"*; then wait *Transfer Complete*. CONV-SD1's shadowing order is exactly what
the driver does today (`am_sd_rpi4.c:252-258`); only the values change.

**E-5 — Transfer Complete fires at the end of the counted transfer without any
CMD12** (A2 p.93 [80], p.69 [56], p.70 [57]). Nothing conditions it on Auto CMD12.

**E-6 — three ways to end the CMD25.** *Explicit CMD12* (R1b, Command Type
Abort): one command through the existing R1b path, then the DAT-line reset A2
§2.2.6(3) asks for, then CMD13 confirming `CURRENT_STATE = tran` (§3.8.1).
*Auto CMD12*: needs the *Auto CMD Error* interrupt (currently masked out of
`AM_SD_ERROR_STATUS_EN = 0x00FF`), a new status register and a new recovery flow.
*CMD23*: card-optional (SCR[33]), needs a new ACMD51 data read, and *"If another
command follows CMD23, set block count is canceled"* — fragile against the CMD13
discipline. **Explicit CMD12 is the smallest change.**

**E-7 — error semantics change across blocks.** PL p.79 [53]: on a CRC failure
*"all further transmitted blocks (in multiple block write mode) will be
ignored"*; p.199 [173]: *"Host needs to issue CMD12 if any error is detected in
the CMD18 and CMD25 operations."* A2 §3.10.1 already defines the recovery steps
(10)-(15); today's spec stops at (8)-(9).

**E-8 — timeouts.** Per-block buffer-ready now includes the previous block's gap
busy (≤ 250 ms); the last busy and CMD12's busy ≤ 500 ms. **CONV-SD6's 500 ms
sits exactly on the boundary the PL tells hosts to exceed.**

**E-9 — the wait hook keeps N = 1 under PIO.** By E-4 the driver returns to its
own loop for every block, so the hook runs after every block exactly as now. The
brief's premise — "blocks go by without returning to the driver loop" — holds for
SDMA/ADMA only, which "PIO only" excludes. ADR-0059 D3's analysis stands.

**E-10 — FatFs already defines the flush point for a write-behind lower layer.**
`sync_fs` writes the directory window, then `disk_ioctl(CTRL_SYNC)` with the
comment *"Make sure that no pending write process in the lower layer"*
(`ff.c:1147-1148`).

---

## 4. Disposition of the alternatives

**A — CMD25 in the block device.** **Necessary but not sufficient** (Fact 1). Two
ways to present runs:

- **A-seam (recommended).** `disk_write` still whitelists every sector on arrival
  (**guard 2 unchanged**), then appends to a pending run `(lba, count, pointer)`
  when contiguous in both LBA and address, else flushes and starts a new one.
  Flush points: a non-contiguous write, any window write, any overlapping
  `disk_read`, `CTRL_SYNC` (E-10), the disarm. ADR-0059 D5's ratified text stays
  literally true — one `f_write` of 901,120 bytes through FatFs, then `f_sync`,
  `f_close` — with one documented shift: a deferred run's device failure surfaces
  at the flush point, named `sync` or `write` with `lba=` naming the failed block.
- **A-direct.** Simpler state, but it amends D5's *"one f_write … through
  FatFs"*, D4's `f_*` call list, guard 2's directory item and ADR-0059's
  ratification item 2. **Kept as the fallback** if Francesco prefers no deferral
  inside the seam.

**B — write only the changed sectors.** Dispositioned on evidence, not cost:
- **It needs a change detector the system does not have** (Fact 2). Either a
  machine-side dirty map (→ ADR-0061 D1 amendment, **core architecture,
  Francesco's**) or a HAL-side shadow copy (880 KiB more `.bss`) or per-sector
  digests (56 KiB). It needs A's run machinery anyway.
- **It creates a new residual:** the printed SHA-256 "of the medium as written"
  would stop describing the card if any unchanged sector on the card differed
  from the shadow — CONV-SD2's identical-layout swap would then produce a
  **hybrid file** instead of a correct one. Whole-image write-back is what makes
  that swap harmless today.
- **Disposition: not for R0466** (§6.5). Registered with triggers: A's board
  measurement failing the bound; Francesco rejecting the held frame's length; a
  release needing frequent write-backs.

**C, D (4-bit, High Speed):** **confirmed rejected** — they scale the 0.29 s term
only, which is 5 % of the stop.

**E (raise the bound):** outside Gate 0's remit; the release document's reasoning
stands — the deficit is structural, so a one-off exception does not apply.

**ACMD23 pre-erase** (PL p.80 [54], *"will make a following Multiple Block Write
operation faster"*): **not for R0466** — if the run is terminated early *"the
content of the remaining write blocks is undefined"*, which would turn the
registered crash window from "partly old, partly new" into "partly undefined".
**Registered as the first fallback if H-1 fails.**

---

## 5. Hypothesis-grade cross-checks (never code donors)

| source | what it says | used for |
|---|---|---|
| `sdhci-iproc.c` @ `bba53a11` | bcm2711 `.quirks = SDHCI_QUIRK_MULTIBLOCK_READ_ACMD12`; the shadow-write comment naming Block Size + Block Count followed by Transfer Mode + Command as the pairing to shadow, and *"The data register does not have this problem"* | the vendor's own statement that the pairing we already shadow is the right one, and that the vendor forces Auto CMD12 for multi-block **reads**. **Where `sdhci.c` applies that quirk could not be confirmed — recorded as unresolved, not asserted** |
| Linux `sdhci.c`, `core/block.c` | multi-block whenever `blocks > 1`; CMD12 sent after the data end when not using Auto CMD12; *"Pre-defined multi-block transfers are preferable to open ended-ones"* | supports E-5/E-6 |
| U-Boot `mmc_write.c`, `bcm2835_sdhci.c` | `blkcnt == 1 → WRITE_SINGLE_BLOCK else WRITE_MULTIPLE_BLOCK`, then an explicit `STOP_TRANSMISSION` (R1b) and CMD13 polling; `SDHCI_QUIRK_BROKEN_R1B` on this SoC | the exact shape §7 recommends, on **this controller**; its R1B quirk is a reason to keep the CMD13 after CMD12 |

---

## 6. The estimate

| term | value | status |
|---|---|---|
| bus time, 1,760 blocks, 1-bit, 25 MHz, framed | 0.290 s | derived |
| command tokens removed | ≤ 23 ms | derived — negligible |
| host per-block cost inside a stream | 35-105 ms | estimate |
| mount, guard 1 walk, SHA-256 | ≈ 20-30 ms | derived |
| **card programming not overlapped with the bus** | **0 … 4.96 s** | **H-1** |
| **predicted stop** | **≈ 0.4-1.3 s if the card streams; ≈ 5.76 s if it does not** | hypothesis-bounded |
| the bar | ≤ 2,841 µs/sector — **a 15 % reduction of the per-block program cost suffices** | derived |

**The candidate does not fail gracefully:** either streaming exists and the stop
falls by 4-15×, or it does not and nothing changes. The primary text says
streaming is the design intent of multiple-block write; no primary text
quantifies it; **only the board can discharge it.**

Acceptance consequence: the `written` line should gain **`runs=<n>`** so the
capture shows the coalescing actually happened.

---

## 7. The rule Gate 1 should specify

1. **CONV-SD9** (replacing CONV-SD5's third clause; its 1-bit and Default Speed
   clauses remain as **CONV-SD5′**): writes of more than one block use **CMD25
   with Block Count Enable and the block count, Auto CMD disabled, terminated by
   an explicit CMD12 (R1b, Command Type Abort)** after Transfer Complete,
   followed by the DAT-line reset and the existing CMD13, whose `CURRENT_STATE`
   must read `tran`. **Reads stay CMD17** — out of scope, within their bound, and
   the vendor's read-side Auto CMD12 quirk is a reason not to touch them.
2. **The run-coalescing seam (A-seam)**, with its five flush points fixed in the
   specification, guard 2's per-sector check preceding deferral.
3. **Error path:** extend §4.1 step 7 with A2 §3.10.1 steps (10)-(15); record the
   failing block index and print it. **No retry** (unchanged).
4. **CONV-SD6′:** 1 s for Buffer Write Ready, Transfer Complete and CMD12's busy.
5. **HYP-SD1 extension:** the Transfer Mode bits, the Block Count field, per-block
   Buffer Write Ready and Transfer-Complete-at-count are register meanings boot 2
   confirms.
6. **Host tests that serve the objective and no others:** the fake controller
   gains a block count, per-block Buffer Write Ready, Transfer Complete after the
   last block and a CMD12 R1b; **one host image with `csize > 1`**, because the
   multi-sector seam paths are currently unexercised; assertions that a
   contiguous file produces one device call of 1,760 blocks and a fragmented one
   produces one per fragment; a deferred device failure named with the right LBA.
   Every existing criterion still holds.
7. **Board acceptance:** R0463's boot 2 exactly — stop ≤ 5 s, medium
   byte-identical to the host's reproduction, `unadf` reads the file — plus
   `runs=` on the written line.

---

## 8. Declared cost

One new command, one new step, one new error field, a block count and two
Transfer Mode bits; a ~60-line deferral in the seam; one timeout family
lengthened. **No new machine state, no `src/machine/` change, no third-party
code, no new register class.** A failed transfer can now leave a run partly
programmed — the same class as the registered crash window, now reachable by a
card error as well as by power loss, and healed by the next successful
write-back as today. One host-side behaviour becomes deferred, documented and
tested rather than hidden.

---

## 9. Blast radius — swept, every hit dispositioned

| hit | disposition |
|---|---|
| `src/hal/rpi4/am_sd_rpi4.h:24-26, :123-127, :182-185, :228-238, :326-344, :407-409` | amend at Gate 3 |
| `src/hal/rpi4/am_sd_rpi4.c:247-258, :706-771, :793-831, :188-216` | amend at Gate 3 |
| `src/hal/rpi4/am_storage_rpi4.c:338-376, :378-395, :880-917, :921-934` | amend at Gate 3 (the `disk_ioctl` CTRL_SYNC comment **inverts, by design**) |
| `releases/R0463_SD_Storage_Path/specs/sd_storage_path.md:145, :342-346, :593-623, :656-657, :1081, :1193-1199, :1241-1243` | frozen; **superseded by R0466's spec**, cited from it |
| `releases/R0463_SD_Storage_Path/tests/host/test_sd_rpi4.c:1455-1469` (asserts no CMD25/CMD12) | the assertions invert or move to R0466's suite |
| `tools/check_r0463_line_spelling.sh` | changes if `runs=` or a new error name is added — list them in R0466's spec §6 |
| `docs/adr/0059-sd-storage-path.md:185-205, :291-299, :635, :649` | **unchanged under A-seam**; E-9 re-argues N = 1 |
| `PLATFORM_INPUT_MILESTONE_STATE.md` R0466 row, `releases/R0466_SD_Write_Speed/R0466_SD_Write_Speed.md` | corrected per §12 |
| `include/aminds/am_disk_medium.h`, `src/machine/am_drive.c`, ADR-0061 D1/D5.3 | **untouched** (B rejected) |

---

## 10. What this amends — a correction to the release document

**CONV-SD5 is not ratified ADR text.** ADR-0059 contains **no** single-block or
1-bit clause — verified by the session: `grep -c CONV-SD5` returns **0** in
`docs/adr/0059-sd-storage-path.md` and **4** in R0463's Gate 1 specification.
CONV-SD5 is an **approved specification** of a now-frozen release, authority
level 3 (§11.1). Its own trigger fired, and its supersession belongs in R0466's
Gate 1 specification.

**The release document nevertheless promised an ADR amendment and a blind Gate
2 before ratification, and that promise should be kept in narrowed form:** an
**ADR-0059 Amendment A1** whose whole content is (i) CONV-SD5 → CONV-SD5′ +
CONV-SD9 with its trigger; (ii) CONV-SD6′'s 1 s; (iii) H-1 registered with the
board as its discharge; (iv) the seam's deferral interpretation and guard 5's
phase note; (v) B and ACMD23 as registered fallbacks. That gives Francesco the
convention change to ratify knowingly without rewriting D5.

**Architectural significance: none** that needs a fresh Gate 2 architecture pass
— no new machine state, no HAL boundary change, no core-architecture edit. The
blind Gate 2 the amendment already owes is the right and sufficient review.

---

## 11. Register rows (each with owner and trigger)

| id | statement | class | trigger / discharge |
|---|---|---|---|
| **H-1** | a CMD25 run of the image's data sectors is programmed as a stream, bringing the stop to ≈ 0.4-1.3 s; the sources give the direction, not the size | hypothesis | **R0466 boot 2**: ≤ 5 s confirms; > 5 s refutes → ACMD23, then B |
| **H-2** | EMMC2 raises Transfer Complete at the end of a counted multi-block PIO write with Auto CMD disabled, and accepts a subsequent CMD12 | hypothesis (register meaning) | boot 2's first run; a timeout at step CMD12 |
| **H-3** | the card leaves `prg` for `tran` within 1 s after CMD12, CMD13 reading `tran` | hypothesis | boot 2; U-Boot's `BROKEN_R1B` quirk is why the CMD13 stays |
| **CONV-SD9** | multi-block writes over coalesced runs; explicit CMD12, Abort type, DAT reset, CMD13 state check; reads stay single-block | convention | H-1/H-2/H-3 refuted; the load stop exceeding its bound |
| **CONV-SD6′** | 1 s for the three write-path waits | convention | a timeout on a card that works elsewhere |
| **I-seam** | the seam defers medium-buffer writes into runs and flushes at five points; a deferred failure is named by the phase it surfaced in | interpretation | a refusal line Francesco cannot read back to the block; FatFs changing `sync_fs`'s order |
| **I-abort** | CMD12 after a completed run carries Command Type Abort and is followed by a DAT-line reset | interpretation | a board observation that the reset disturbs the next command |
| B, ACMD23, CMD23/Auto CMD | registered fallbacks | — | as in §4 |
| `csize = 1` on the reference card and on the host images | fact, recorded | — | Gate 1 adds a `csize > 1` host image |

---

## 12. Corrections this record makes to statements already committed

1. **"The cost is per command"** → per **single-block program cycle**; the
   command tokens are ≤ 0.4 % (E-2).
2. **CMD25 alone cannot meet the bar on this card**, because FatFs issues
   one-sector writes at `csize = 1` (Fact 1); the rule must coalesce runs.
3. **`generation = 8` is eight changed sectors**, not eight write transfers
   (Fact 2).
4. **CONV-SD5 is Gate-1 approved-specification text, not ratified ADR text**
   (§10); the amendment the release owes should be **narrowed**, not dropped.
5. The wait-hook premise "blocks go by without returning to the driver loop"
   holds for DMA only; **under PIO, N = 1 survives** (E-9).
