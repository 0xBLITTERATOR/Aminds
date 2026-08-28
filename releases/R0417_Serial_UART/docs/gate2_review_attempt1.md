<!-- R0417 Gate 2, attempt 1 - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. Four blockers: B-1 SERDATR bit 8 INVERTED between ch.8 and App A (ch.8 wins on three grounds incl. App A contradicting its own transmit diagram) -> SRC-9; B-2 the TSRE paraphrase corrupts the \$00 character (the source names a POSITION: ser_tsr == 0x0001, check-before); B-3 two reset values wrong (rxd idles 1; tsr idles 0x0001 - Figure 8-12's own picture; TSRE includes ser_dat==0 per two convergent sources); B-4 the state table does not close. M-5..M-9 (OVRUN an inference + the overwrite decision; mid-bit an unsourced convention -> CC-28; ADR-0008 disposition owed; the CIA alternative; SRC-8 resolved with a winner). The TX-only re-scope option recorded; the orchestrating session kept TX+RX with reasons in the release doc. -->

# R0417 — Serial UART — Gate 2 Architecture Review (attempt 1)

**Model/effort posture, read from the settings actually in force (not assumed).** The Machine Timing design-phase override is CLOSED (`CLAUDE.md`, that section's own header), so this Gate reverts to its frontmatter default: `.claude/agents/gate-architecture-review.md` frontmatter `model: opus`; project `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block only, no model pin; `/home/francesco/.claude/settings.json` carries `"effortLevel": "xhigh"` and `"model": "claude-fable-5[1m]"`. Configured for this invocation: **Opus, effort xhigh.** No fallback observable in context. *(Documentary drift, one line, for the record: `CLAUDE.md` states the user-level settings "already force `effortLevel: max` globally" — they now read `xhigh`. Not a Gate matter; a stale sentence.)*

---

## VERDICT: **FAIL** — recommended to Francesco, not enacted

Four blockers. Two are historical-fidelity defects that would ship wrong behaviour (an inverted register field; a corrupted `$00` character); one would hang the release's own headline instrument at reset; one means the state table is not implementable as written. These are decision-level, not wording-level, so this is a re-attempt rather than conditions.

**The choice that is Francesco's**, and it is the cheaper repair path: the state file's recorded next action says *"SERDAT/SERDATR/SERPER — **TX first**, which unlocks R0415's DiagROM slice"*. R0417 does TX **and** RX together. Blockers B-1, M-5, M-6 and most of B-4 are **RX-only**. A TX-only R0417 would be very nearly source-clean and would deliver exactly the DiagROM unlock the state file asked for; RX — with its STP/DB8 resolution, its unsourced sampling convention and its overrun mechanism — becomes R0418. That is a Gate 0 scope decision, so I record it rather than take it.

The release is not in bad shape. Its Family-A research discipline is the best I have checked (see §6), several decisions are exactly right and well-sourced, and the deferred select-sweep claim is true — I executed it. The defects are concentrated in the transcription-to-decision step.

---

## 1. What is genuinely new

Gate 0's escalation finding is not re-litigated. Stated precisely, seven things here have no prior precedent in the repository:

1. **Bit-serial machinery** — the first device whose observable is a *pin level* sampled at a programmable multiple of the colour clock, rather than a word delivered on a slot. A fourth engine class after the beam-driven fetchers (R0410/0411/0412), the audio state machines (R0413), and the disk slot-plus-boundary controller (R0416).
2. **The first Paula machinery entirely outside the arbiter/grid architecture** — no pointer register, no fixed slot, and (verified) no DMACON bit: `include/aminds/am_chipset.h` allocates bits 0-3 AUD, 4 DSKEN, 5 SPREN, 7 COPEN, 8 BPLEN, 9 DMAEN, and nothing for serial. The ADR's "structural: it has no pointer" is correct and now also true of DMACON.
3. **A bidirectional external-world seam at BIT granularity.** R0416's drive boundary was word-granular and event-shaped; this is a level in and a level out.
4. **The first back-coupling from INTREQ into engine state** — OVRUN cleared by a clear of INTREQ bit 11. Verified: the shared SET/CLR tail (`src/machine/am_chipset.c:1262-1279`) today mutates only `*target` and calls `derive_ipl`. This would be its first engine-state write.
5. **The first consumption of ADKCON bit 11**, stored-but-unowned since R0413. Verified: `adkcon` is stored with `AM_CHIPSET_ADKCON_MASK` `$7FFF`, so bit 11 is live and ADKCONR-readable.
6. **The project's first external-oracle run against the CHIPSET** (DiagROM). SingleStepTests and MCL68 are CPU-only.
7. **One engine raising two INTREQ bits at opposite ends of the level map** — bit 0/level 1 and bit 11/level 5.

**A new ADR is required, and ADR-0032 is correctly one** (§7.5). Any one of items 1, 3 or 4 would justify it. What the ADR needs is a revision, not a replacement.

---

## 2. Blockers

### B-1 (BLOCKER — Historical Fidelity, §7.3 rank 1). SERDATR bit 8: the two sources state **opposite** conditions, the record records neither, and the design points Gate 3 at the losing source.

Both transcribed literally with the corrected tools (`LC_ALL=C /bin/grep -a`, then the A-iv-ter flattened check):

- `node01A3` (ch. 8, Table 8-9):
  `9  STP  Stop bit if 9 data bits are specified for receive.`
  `8  STP  Stop bit if 8 data bits are specified for receive.` / `OR` / `DB8  9th data bit if 9 bits are specified for receive.`
- `node003D` (Appendix A):
  `09  STP      Stop bit`
  `08  STP-DB8  Stop bit if LONG, data bit if not.`

LONG is "serial receive as 9-bit word" (`node003E`, `node01A2`). So App A says LONG⇒bit 8 is the stop bit; ch. 8 says LONG⇒bit 8 is DB8. **Exactly inverted.**

**Ch. 8 wins, on three grounds** (B-ii asks for the reason, not a tally):
1. It is coherent with its own bit 9 — the stop moves *up* to bit 9 precisely because DB8 has taken bit 8.
2. **`node003D` contradicts itself.** Its own SERDAT transmit diagram, four lines above, prints `USE  0 0 0 0 0 0 S D8 D7 D6 D5 D4 D3 D2 D1 D0` — the stop bit sits *above* the ninth data bit. App A's bit-8 gloss reverses App A's own picture.
3. Under App A's gloss, LONG mode would store two stop bits (9 and 8) and only eight data bits — which contradicts LONG's definition outright.

The record's F-SR1 adopts App A's *label* ("STP 9, STP-DB8 8") and never states the condition; ADR D1 says "(the received word: STP/STP-DB8/DB7-0)", also condition-free. And the design's acceptance test 4 instructs: *"lands in SERDATR with STP/DB bits placed **per node003D**"*. A Gate 3 implementer obeying that instruction inverts the field and loses DB8 in LONG mode.

**Repair.** Number it **SRC-9** with the winner and the three grounds; state D1's `ser_datr` composition per mode explicitly (LONG=0: DB7-0 at 7-0, STP at 8; LONG=1: DB8 at 8, STP at 9); and replace "per node003D" in the design with node01A3's Table 8-9.

### B-2 (BLOCKER — Historical Fidelity + §7.2). D2's TSRE paraphrase is not the source's rule, and the difference corrupts an ordinary character.

Source, `node01A4`, literal:

> "The register stops shifting and signals "shift register empty" (TSRE) when there is a 1 bit present in the **bit-shifted-out position** and the rest of the contents of the shift register are 0s."

The condition names a **position**. Formalized: `ser_tsr == 0x0001`.

ADR D2 renders it as *"TSRE = the shift register holds only the final 1"*, which drops the position clause and admits the reading "only one 1 remains, anywhere". I walked both readings mechanically rather than argue about them (`/tmp/.../scratchpad/tx_walk.py`):

```
case                              SERDAT | SOURCE  SR==1        | popcount==1        | agree
1 start + 8 data($AB) + 1 stop    $01AB  | 0110101011   n=10    | 0110101011   n=10  | YES
1 start + 8 data($AB) + 2 stop    $03AB  | 01101010111  n=11    | 01101010111  n=11  | YES
1 start + 8 data($00) + 1 stop    $0100  | 0000000001   n=10    | 01           n=2   | *** NO ***
degenerate: stop alone at b9      $0200  | 00000000001  n=11    | 01           n=2   | *** NO ***
all zeros                         $0000  | (nothing)            | (nothing)          | YES
```

The divergent case is **transmitting the byte `$00` with one stop bit** — not contrived; DiagROM's own output stream will contain NUL padding. The loose reading truncates the character from 10 bit times to 2 and never sends the eight zero data bits.

The two-stop-bit walk the review was asked for: `SERDAT = $3AB` gives `01101010111` — 1 start + 8 data + 2 stop = **11 bit times**, with TSRE firing when `ser_tsr` reaches `$0001`, i.e. at the *start* of the final stop bit's bit time, the final 1 being held on the line as both last stop bit and idle mark. That is right, and it is why the hardware can stop "with the 1 still present".

**Also unstated, and forced:** whether the condition is tested *before* or *after* each shift. Executed (`tx_order.py`): the two agree on every non-degenerate word, but check-after **runs away forever** on `SERDAT = $0001` (a legal nonzero write). Check-before is the only terminating order, and it is what the source's wording implies.

**Repair.** Transcribe literally, spell the predicate `ser_tsr == 0x0001` ("a 1 in the shifted-out position, all other bits 0"), and state the evaluation order in one clause.

### B-3 (BLOCKER — Historical Fidelity + Reproducibility). D1's "all reset 0" is wrong for two scalars, self-contradictory for one, and TSRE's derivation contradicts two convergent sources.

**(a) `ser_rxd` contradicts itself inside one sentence.** D1 opens "all reset 0" and then defines "`ser_rxd` u8 (the live pin level, **idle 1**)". Design test 8 assumes "no rx calls → **idle line**". An RXD that resets to 0 is a permanent space/break: SERDATR.RXD reads the wrong level, and a 1→0 start-edge watch can never fire until something drives the line high first.

**(b) TSRE must read 1 out of reset, and under D1+D2 it reads 0.** Two independent sources:
- `node003D`, bit 12: `TSRE  Serial port transmit shift register empty.  Reset by loading into buffer.` — i.e. it is 1 until you load.
- `node01A3`, bit 12: "the output shift register has completed its task ... and the register is now idle."

With `ser_tsr` reset to 0 and TSRE derived as `ser_tsr == 1`, TSRE reads **0** at reset. Ch. 8 says TSRE "is normally used for half-duplex operation" — code that polls TSRE before its first transmission hangs. DiagROM runs with, in its own header comments, *"NO ram can be used. meaning NO variables. NO stack"*, so it polls registers directly: this puts the release's own headline instrument at risk.

**(c) TSRE is not a function of the shifter alone.** `node01A3`: "this bit will become a 1 after **both** the word currently in the shift register **and** the word placed into SERDAT have been transmitted." `node003D`: "Reset by loading into buffer." Two convergent sources make the predicate `(ser_tsr == 1) AND (ser_dat == 0)`; D2's shifter-only derivation contradicts both.

**Repair.** Reset `ser_rxd` to 1; reset `ser_tsr` to `$0001` (Figure 8-12's own idle picture — "All zeros from last shift" plus the one bit) or derive TSRE from an explicit idle flag; and include the buffer in the predicate. `am_chipset_reset` assigns field-by-field rather than memset (`src/machine/am_chipset.c:250` onward), so a nonzero reset value has precedent and costs nothing.

### B-4 (BLOCKER — §7.2, §16.4). The state table does not close, and the eleven named scalars cannot implement the RX rule the ADR states.

- **The count is wrong.** D1 names **eleven** scalars (`ser_per, ser_dat, ser_tsr, ser_tx_cnt, ser_tx_started, ser_rsr, ser_rx_cnt, ser_rx_nbits, ser_datr, ser_rxd, ser_ovrun`); "TWELVE scalars" appears in D1, "twelve scalars" in design §1, "12 scalars" in the ADR's Consequences. Extracted mechanically, not eyeballed.
- **`ser_tx_started` carries no stated meaning anywhere** in the three documents. This is R0416's M-4 defect exactly: unexplained state that the fourteen `machine_state_equal` memcmps will compare forever.
- **The start-edge rule is not implementable from the eleven.** D3 says the receiver "watches for the start edge (1→0)". Detecting a *transition* inside `ser_tick` needs the previous level; no such scalar exists. Three ways out, and the ADR must pick one and say so: add a previous-level scalar (which may be the missing twelfth); detect at the seam call; or hunt on *level* (idle is 1, so a sampled 0 while hunting is a start). **Edge and level are not equivalent** in the cases that matter — a stop bit sampled as 0, and a sustained break (which this very model can produce, since UARTBRK holds TXD at 0 and a loopback harness would feed it back). Level-hunting yields an endless stream of `$00` characters with RBF/OVRUN churning; edge-hunting yields one and then silence.

**Repair.** Close the table: one line per scalar with its role, the count computed from the list, and the RX detection rule made implementable and stated.

---

## 3. Major findings

### M-5. OVRUN: the mechanism is right, the citation is not; and one behaviour is undecided.

`node01A3`, literal: "After receiving the receiver-full interrupt, you will have **up to one full character-receive time (8 to 10 bit times)** to accept the data and clear the interrupt. If the interrupt is not cleared in time, the OVERRUN bit is set."

D3 renders this as OVRUN setting "at the NEXT completed character ... **(one character time, the source's own window)**". Executed (`ovrun.py`), with *gap* = idle bit times between characters:

```
gap    source window ends   ADR deadline (char2 completes)   same instant?
0      RBF + 10             RBF + 10                          YES
1      RBF + 10             RBF + 11                          NO (later by 1)
5      RBF + 10             RBF + 15                          NO (later by 5)
1000   RBF + 10             RBF + 1010                        NO (later by 1000)
```

The two coincide **only** for back-to-back characters. The ADR's rule is almost certainly what the hardware does — an overrun *is* "a new character completed while the old was unread", and the manual's "**up to** one full character-receive time" is explicitly a worst-case budget. But it is an **inference**, and calling it "the source's own window" makes a transcription of it. Two further gaps: the printed range "8 to 10 bit times" is LONG=0-shaped (LONG=1 is 11); and design test 5's "the one-character window asserted at the boundary" is only meaningful if the arrival cadence is pinned to gap=0, which it is not.

**Undecided and needed:** does the overrun character still **load** `ser_datr`, destroying the unread word, or is it discarded? `node01A3`'s "another byte of data was received before the previous byte was picked up" does not settle it, and the model must pick one.

**Repair.** Label the mechanism an inference; state that the manual's window follows from it as the back-to-back worst case; note the LONG=1 range; pin the test's cadence; decide the overwrite question.

### M-6. Mid-bit sampling is presented as sourced and is absent from the entire corpus.

Executed with the guide's own A-iv-ter tool, all 745 nodes flattened:

```
'mid-bit' 0   'middle of the bit' 0   'center of the bit' 0
'centre of the bit' 0   'half a bit' 0   'half bit' 0   'mid bit' 0   'midpoint' 1
```

The single `midpoint` hit is `node0298`, Zorro III bus termination. What the corpus **does** say adjacent to it (A-v), `node01A1`: "N+1 color clocks occur **between samples** of the state of the input pin (for receive)" — the *interval*, never the *phase*.

The design's §17.6 row therefore reads `RX sampling | behaviorally sourced (mid-bit) | start-edge watch` — a convention dressed as sourced. This is R0416's B-12 defect mirrored: there a modelled divergence was called a convention; here a convention is called sourced. The house idiom in every neighbouring release names the source in the parenthesis ("node00C8 verbatim", "Figure 5-8 transcribed", "node0192's five steps"); this row names a technique instead. And §17.6 rows are lifted into the milestone register at freeze, so the mislabel propagates.

**Repair.** Reclassify as CONVENTION and **give it its number**: the half-bit offset in colour clocks, `(RATE+1)/2`, with the rounding rule stated for odd `(RATE+1)` — a required No Magic constant the release currently does not have. Add owner and trigger, per the standing residual rule.

### M-7. ADR-0008 is not referenced anywhere in R0417, and this Gate owes the reference.

Verified: zero occurrences of "0008", "HAL", "14.4" or "platform service" across all four R0417 artifacts. ADR-0008's Future Implications require that "**That Release's own Architecture Review (Gate 2) should explicitly reference this ADR**"; Roadmap v1.4 §"The HAL interface obligation, at Paula" carries the same obligation; ADR-0029 D8 is the precedent shape (a numbered decision recording that the trigger did *not* fire and where it re-points).

**My disposition, discharged here.** R0417 does **not** fire the trigger: nothing in it calls a platform service, and D4 correctly keeps the byte-level bridge tools-side. The trigger stays anchored where ADR-0029 D8 re-pointed it — the bare-metal audio-output release, paired with SRC-4. This matters more than it looks, because the bare-metal serial console is ADR-0008's *own founding case* (R0123's `main.c` calling the UART directly), and ADR-0032's Future implications already gestures at it.

**Repair.** Record the disposition as a numbered decision in ADR-0032, mirroring ADR-0029 D8.

### M-8. The alternatives list omits the project's nearest precedent — the same §7.5 omission R0416's M-3 named.

The four rejected alternatives (word-granular seam; host bridge as model state; TX bit counter; SERDATR as READ_EFFECT) do not include `am_cia.h`'s `port_a_input`/`port_b_input`: an input **state field** written by the harness rather than an entry point. R0416's M-3 raised exactly this omission and argued the function shape was right *there* because a word's **arrival** is an event. A bit-level pin **level** is not an event — the receiver samples on its own schedule — so the CIA precedent is *closer* here than it was at R0416, and the argument has to be made rather than skipped.

### M-9. SRC-8 is carried as an open residual where the sources already settle it.

Both texts, literal:
- `node003D`: `13  TBE  Serial port transmit buffer empty (mirror).`
- `node01A3`: `13  TBE  ... (Not a mirror -- interrupt occurs when the buffer becomes empty.) ... **This is also true when the buffer is empty.**`

The record frames this as a reconciliation ("the interrupt's edge nature vs the status bit's level nature") and records a residual with trigger "hardware evidence". But it is a **divergence with a winner**, and the winner is nameable per B-ii: ch. 8's dedicated table gives a *reason* plus a corroborating sentence that establishes level semantics, where App A gives a one-word gloss. The decisive test: after a program clears INTREQ bit 0 without writing SERDAT, SERDATR.TBE reads 1 and INTREQ bit 0 reads 0 — not a mirror in any sense, at any level of description.

**Corroborating evidence the record missed, in the same table:** ch. 8 calls OVRUN "(Mirror -- also appears in the interrupt request register.)" — but `node0036`'s full INTREQ bit table has **no OVRUN bit**. The word "mirror" is used loosely on both sides, which is itself why App A's TBE "(mirror)" carries no weight. The reachable Gate 3 error is composing OVRUN from an INTREQ bit that does not exist.

**Repair.** Resolve SRC-8 with a named winner rather than carrying an open question forward, and spell the composition exactly: bit 15 = `ser_ovrun` (its own latch); bit 14 = INTREQ bit 11 (true mirror, both sources agree); bit 13 = `(ser_dat == 0)` (level, **not** INTREQ bit 0). "RBF-level | TBE-level" in design §1 does not say which of these is which.

*(A source-internal divergence worth numbering while transcribing: `node01A3`'s bit-13 entry begins "When bit **14** is a 1..." inside the entry for bit 13. Clearly the manual's typo; record it so a later reader does not "discover" that RBF gates TBE.)*

---

## 4. Minor findings

- **m-10. The DiagROM licence claim overstates.** D7 says fetched-not-committed is "MANDATORY under its license". R0415's verbatim quote is "You may not distribute modified versions. Only my official releases are allowed" — that forbids distributing *modified* versions; it does not plainly forbid committing the unmodified official binary. Say "the conservative reading, and the SingleStepTests precedent". Everything else in D7 checks out: gitignored target matching `tools/fetch_vectors.sh` + `/vectors/`, kept out of `verify`, the AI-authorship boundary restated faithfully from R0415, and the hand-rolled-ROM smoke test correctly separated from DiagROM itself.
- **m-11. The TX observable's sampling obligation is unstated.** Design §4.2 samples per CCK (372 samples/bit at SERPER=371) — fine. But `node01A0` allows "over 1,000,000 bits per second", i.e. RATE=0 ⇒ 1 CCK/bit, where a per-CCK poll yields exactly one sample per bit and is correct only at a fixed phase relative to `ser_tick`. §16.4 asks for ordering rules: state that the consumer polls once per CCK at a defined point relative to the tick, and that TXD is stable across the whole bit interval. Separately: the DiagROM harness must take its decode rate from the *modeled* SERPER (DiagROM writes 373 ⇒ 374 CCK/bit), not an assumed 372.
- **m-12. A-i's alias coverage should be shown.** Re-running the record's own expression reproduces **65 nodes exactly**, and the disposition table matches it element-for-element (see §6). Widening it with `TSRE|OVRUN|RXD|TXD|"stop bit"` returns nine more; I dispositioned all nine and **every one is a false positive** — `BLTxDAT`/`SPRxDATB`/`POTxDAT` matching "TXD", `MTRXD-` matching "RXD". Outcome unchanged, but A-i asks for the aliases to be shown, so add the widened sweep and its nine-node disposition.
- **m-13. Zero-is-empty is a convention labelled "sourced".** `node01A5` says "If this register is written with all zeros, no data transmission is initiated" — a statement about *transmission*, not about the buffer's emptiness encoding. The convention is sound and behaviourally indistinguishable; label it as one (A-v), and say whether an all-zeros write raises a TBE edge (under D2 as written it does not, since no move occurs).
- **m-14. Five Gate-3 coin-flips worth one clause each.** (a) What do SERDATR bit 9 in LONG=0 and bit 10 ("Not used at this time") read? (b) The stop bit is **sampled and stored, never checked** — SERDATR has no framing-error bit, and `node01A2`'s "expects to see ... at least one stop bit" invites a validation the register cannot report; say so. (c) LONG affects **receive only**; transmit length is set purely by the stop bit's position (`node003D`) — D2 is silent, and one clause prevents Gate 3 gating TX on LONG. (d) The RX seam raises no INTREQ bit and therefore adds **no derivation point** — worth stating, because R0416's precedent seam `am_chipset_disk_input` *does* call `derive_ipl` (`src/machine/am_chipset.c:1764`), and ADR-0023 D3's "exactly two derivation points" is a live invariant. (e) OVRUN's clear must key on **INTREQ only**, not on the INTENA/DMACON/ADKCON writes sharing the same SET/CLR tail.

---

## 5. Verified clean — stated so the re-attempt does not re-litigate them

- **Interrupt levels.** `node0036`: `11 RBF 5` and `00 TBE 1`. Code: `k_intreq_bit_level` at `src/machine/am_chipset.c:144` gives bit 0 → level 1, bit 11 → level 5. **Both ADR claims confirmed from source and from code.**
- **INTREQ bit disjointness against the backbone.** Serial {0, 11} vs audio {7-10}, disk {1, 12}, CIA edges {3, 13}, VERTB {5}. Disjoint. The engine's placement with `aud_tick`/`dsk_tick` before the derive block is the correct constraint half (a TBE/RBF raised this colour clock must enter this colour clock's IPL, keeping ADR-0023 D3 at two points), and the freedom half is sound. Worth adding the third half the precedent states and D6 omits: relative to `bpl_tick` the UART is free *vacuously* — it claims no slot and touches no storage.
- **No DMA / no arbiter.** Structurally confirmed twice: no pointer register in the map, and no serial bit in DMACON.
- **SERPER.** N+1 colour clocks per bit and the 371 figure both transcribed correctly. Recomputed: `(3,579,545/9600) − 1 = 371.869…`, and the manual prints 371 — **the manual truncates rather than rounds** (372 would be nearer: −0.035% vs +0.234%). The record's "9600 → 371" is a faithful transcription; add one line noting the truncation so nobody later "corrects" it.
- **The 373 tolerance note is anchored** — R0415's record, `earlystart.s:14 "INITBAUD: EQU 373 ; Init baudrate 9600"`. Recomputed: NTSC −0.302%, PAL −1.212%, both within ordinary UART tolerance. "No model impact: the model is exact at N+1" is right.
- **Alternative D (SERDATR is not READ_EFFECT) is well-founded and correctly sourced.** `node01A3`: "After reading the contents of this data register, you must reset the INTF_RBF bit in INTREQ" — which only makes sense if the read clears nothing. This is the ADR's best-argued decision.
- **UARTBRK is faithful.** `node0012`: "Forces a UART break (clears TXD) if true"; `node01A3`: "Force the transmit pin to zero". D2's "held 0 regardless of the shifter" reads it as a *mask* rather than a *stop*, which is right, and design test 3's "released state resumes the shifter's level" follows.
- **The select sweep — EXECUTED, not deferred.** The ADR defers this to Gate 3; I ran it. Probe installed in `am_chipset_custom_decode` (the one spelling both directions consult) in a scratchpad copy; **positive control validated first** (fired once per offset — the R0409 authored-not-executed lesson); full build; **134 test binaries run; zero hits on $018/$030/$032.** Corroborated three ways: zero literal occurrences of `$DFF018/030/032` anywhere in `tests/ src/ tools/`; no computed custom-window addresses in tests; and the three new selects would be 121-123, clear of the 200 boundary that `tests/machine/test_machine_interrupts.c:1070` asserts as INVALID_ARGUMENT. **The claim is confirmed now.**
- **SRC-8 is the next free number** (SRC-1…SRC-7 in use across the corpus).
- **Thirteen `machine_state_equal` definitions** exist; the new suite is correctly the fourteenth.
- **Milestone conformance.** `CUSTOM_CHIPSET_MILESTONE_STATE.md:195` names exactly this release as the next action. Within the active milestone; within Roadmap scope. *(With the TX-first scope note at the head of this review.)*
- **The R0416 M-3 lesson is heeded.** The ADR calls the seam a seam, not a contract, in three places. One residual phrase to soften: Future implications' "the seam is where it plugs, **without re-deciding the UART**" — a host bridge will need buffering and rate adaptation between CCK-denominated bit time and host wall-clock time, which the seam does not carry.
- **Gate 3 escalation to Opus per rule 13: concur.** Bit-serial timing is a genuinely new engine class.

---

## 6. Family A and Family B against `GATE0_RESEARCH_PROTOCOL.md`

**Family A — the strongest I have checked.** Mechanically verified, not read: the record's disposition table lists **65 nodes, 65 unique**; re-running its own sweep expression returns **65**; the two sets match **element for element in both directions** (empty difference sets); **11 USED**, exactly as claimed. A-ii is clean. A-iv-bis and A-iv-ter were both actually used, and I used them here. The only A-i gap is m-12's alias list, whose outcome I verified is nil.

**Family B is where this release fails.** B-1 is an undetected divergence between two sources on a field the release decides; M-9 is a divergence recorded as an unresolvable residual where the sources settle it, with the corroborating OVRUN evidence in the same table unnoticed; M-6 is an unsourced convention classified as sourced. All three are B-ii/B-iii shaped: the resolution must name the winner and why, and a residual is not a substitute for a resolution.

---

## 7. Priority order (§7.3) and architectural boundaries

**§7.3.** Historical Fidelity — the release's weak axis; B-1, B-2, B-3(c) and M-6 all sit at rank 1, which is why this is a FAIL rather than conditions. Architectural Correctness — strong: no DMA, tools-side bridge, seam-not-contract, plain read, correct engine placement; weakened only by the undischarged ADR-0008 (M-7). Maintainability — B-4's open state table and the unexplained `ser_tx_started`. Reproducibility — the fourteen memcmps cover the new state automatically; the risk is entirely B-3's reset postures. Performance — two counters per colour clock, negligible. Development Convenience — correctly last: the DiagROM instrument is kept out of `verify`, matching MCL68 and the corpus.

**Boundaries touched, and how.**
- **§14.2 Layer Responsibility — touched, correctly.** "The model has pins, the harness has bytes" is the right cut and is stated in D4 and rejected-Alternative B.
- **§14.3 No Leakage — touched, correctly.** The host console's rate must not reach the model; D4 keeps decode tools-side. See m-11's harness-rate note.
- **§14.4 HAL Boundaries — touched, and UNDISCHARGED.** M-7. The obligation names Gate 2 by name.
- **§15.6 State Ownership — touched.** The chipset owns all twelve (eleven) scalars; the seam writes `ser_rxd`, which the chipset still owns. Sound, but B-4's edge-detection ambiguity is an ownership question in disguise: if the edge is computed at the seam call, machine logic has moved outside the tick.
- **§16.2 Component Isolation — touched, satisfied.** `ser_tick` shares no state with any other engine.
- **§16.3 No Hidden Coupling — touched, and this is the release's genuinely new coupling.** OVRUN cleared from the INTREQ write path is the SET/CLR tail's first engine-state write. The ADR *names* it, so it is not hidden — which is what §16.3 requires. Add m-14(e)'s clause so the shared tail is not over-applied.
- **§16.4 Communication Model — touched, partially satisfied.** Ordering is stated for the engine (constraint and freedom, per the R0413/R0416 idiom). It is **not** stated for the seam's poll phase (m-11), the write→move instant (B-3c), or the seam's non-effect on derivation points (m-14d).

---

## 8. What must change before Gate 2 can be re-attempted

1. **B-1** — SRC-9 opened with the named winner and three grounds; `ser_datr`'s per-mode composition stated; "per node003D" removed from the design.
2. **B-2** — TSRE transcribed literally as `ser_tsr == 0x0001`, with the evaluation order stated.
3. **B-3** — `ser_rxd` resets 1; the TSRE idle posture correct at reset; the predicate includes `ser_dat == 0`.
4. **B-4** — the state table closed: every scalar with its role, the count computed, the RX detection rule implementable.
5. **M-5 through M-9** — the OVRUN inference relabelled and the overwrite question decided; mid-bit reclassified as a convention with its number; ADR-0008 dispositioned as a numbered decision; the CIA-input alternative added; SRC-8 resolved with a winner and the composition spelled exactly.
6. **m-10 through m-14** — the minor repairs, each one clause.

**Or**, per the scope note at the head: re-scope R0417 to TX-only per the state file's own "TX first", which removes B-1, M-5, M-6 and most of B-4 from this release entirely and delivers the DiagROM unlock as recorded. **That is Francesco's decision, not mine.**

---

## 9. Authority boundary

This is a recommendation for Francesco's approval, not a completed gate-pass. I have no authority to move R0417 past Gate 2, and I have edited no repository file — every finding above is analysis and execution only. The verdict, the four blockers, and the TX-only re-scope option are all his to accept, modify or reject.

**Archive path for this review:** `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/gate2_review_attempt1.md`

---

### Files and artifacts referenced

- Reviewed: `/home/francesco/projects/Aminds/docs/adr/0032-serial-uart.md`, `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/serial_uart_design.md`, `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/research_serial_uart_ground_truth.md`, `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/R0417_Serial_UART.md`
- Primary sources: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm_full/` — `node01A0`–`node01A5`, `node003D`, `node003E`, `node0012`, `node0036`, `node0037`
- Code verified: `/home/francesco/projects/Aminds/src/machine/am_chipset.c` (`k_intreq_bit_level` :144; SET/CLR tail :1262-1279; `am_chipset_disk_input`'s `derive_ipl` :1764; decode table :1305-1520; `am_chipset_reset` :250), `/home/francesco/projects/Aminds/include/aminds/am_chipset.h` (select numbering to 120; DMACON and ADKCON masks)
- Executions: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/tx_walk.py`, `tx_order.py`, `ovrun.py`, and the instrumented select-sweep tree at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2ser/` (probe + positive control + 134-binary run)