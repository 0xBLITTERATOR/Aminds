# R0464 — Gate 2 Architecture Review, attempt 1 (blind), ADR-0031 Amendment A1

Reproduced as received from the `gate-architecture-review` subagent (Opus 5)
on 2026-09-15. Every finding and citation is kept.

**Model and effort:** no `effortLevel` is set, so effort is unknown.
`.claude/settings.json` holds permissions only. `~/.claude/settings.json`
sets `model: claude-fable-5-1[1m]`, which does not govern the subagent.

**What was reviewed:** `docs/adr/0031-disk-dma.md` at `f2e1e5b9`, lines
390–617, together with R0464's release document, its Gate 0 record and its
evidence file. WinUAE `975a167c` and vAmiga `db1d4e5a` were re-fetched, and
all five hashes match the evidence file.

**How the derivations were checked:** A1.2's rules were run exhaustively in
a simulation (`scratchpad/r/sim.py`, `sim2.py`). The sweep covered every
arming CCK over a long/short line pair, every word phase of 112, both
same-CCK orders of drive call against `dsk_tick`, and suspend windows.

## Verdict: FAIL

- **The read side's steady state is sound.** Peak occupancy is 2 at every
  arming phase.
- **Both "unreachable" conventions are reachable in phases that A1.5 itself
  lists.** C-F2 is reachable even without a suspend. This is the same class
  of defect as ADR-0061's B-1 and B-2, in a hybrid rule set that neither
  emulator runs.
- **LENGTH 0** silently changes validated behaviour.
- **Three evidence claims** are not carried by the pinned sources.

**What is genuinely new:**
- a multi-word queue;
- controller-owned flow control;
- a write-serializer start state;
- DSKBLK raised from the drive's output call, outside `am_chipset_tick`;
- disk write slots that can be left open.

**The amendment form is right.** The change reaches ADR-0023 D3 and
ADR-0036 D11.7 (C-1, C-5).

## BLOCKING

### B-1 — Write underrun when arming falls inside the slot window

**What A1 claims.** A1.3: *"After the start, three fetch slots per line
against at most two takes keep the minimum occupancy at 1."* C-F2 is
declared *"unreachable"*, and A1.5 says *"arming at every phase … no
underrun after the start"*.

**Why the claim fails.** The derivation assumes a full three-slot window.
Arming between `$07` and `$0B` gives a partial window, and `dsk_wstarted`
is set at the first fetch.

**Trace** (arming at hpos 8, word boundaries at 9 + 112k):

| CCK | event | occupancy after |
|---|---|---|
| 9 | fetch, then take | 0 |
| 11 | fetch | 1 |
| 121 | take | 0 |
| 233 (hpos 6) | take on an empty FIFO with `dsk_lencnt > 0` | **underrun** |

**How often.**
- Arming at hpos 10 or 11 underruns in 111 of 112 word phases, and the same
  happens on the long line at 237 and 238.
- Under decision 7's N+1 rule, that is a DSKLEN write at hpos 9–10: about
  1 % of real writes.

**Why the emulators do not hit it.**
- WinUAE samples requests once per line (`custom.cpp:12526-12531`).
- vAmiga does not rotate the head on an empty FIFO.
- The hybrid rule set has neither protection.

**Fix.** Choose one of:
- (a) start the serializer at the first complete slot window;
- (b) adopt WinUAE's once-per-line sampling on the write side;
- (c) declare C-F2 reachable at start.

Then re-run the full phase sweep.

### B-2 — A DMACON suspend makes C-F1 and C-F2 reachable; write-take gating is undefined

**Read side.**
- **What A1 claims.** A1.5 lists DSKEN and DMAEN toggled mid-read, with
  `dsk_overflows` = 0. Gate 0 says *"the FIFO and the slots stop
  together"*.
- **Why that fails.** A suspend covering one line's slots leaves 2 words
  queued, and the next gap admits 2 more.
- **Trace.** Words arrive at 16 + 112k. Slots fall at 234/236/238,
  462/464/466 and 689/691/693. DSKEN is clear over CCK 367–466:
  - before the suspend, the FIFO holds 2;
  - during it, the word at 464 is lost;
  - after resume, the word at 576 fills the FIFO to 3;
  - the word at 688 overflows, one CCK before slot 689.
- **Count:** 8,439 such cases in the sweep.

**Write side.**
- **Undefined.** A1.2 item 4 never says whether `am_chipset_disk_output`
  takes a word while DMACON or `dsk_active` gate the transfer. WinUAE gates
  its serializer on DMACON (`disk.cpp:3962`).
- **Ungated takes** drain the FIFO in three takes: 8,884 cases.
- **Gated takes** still underrun on resume: 294 cases.

**Fix.**
1. Decide the take gating.
2. Reclassify C-F1 and C-F2 as disclosures that become reachable only after
   a suspend spanning a slot window, in M-11's family, with owners and
   triggers.
3. Have A1.5 assert the counters are above 0 exactly in those cases and 0
   everywhere else.

### B-3 — LENGTH 0: from ratified wrap to a controller that never finishes

**What is ratified.** Decrement-then-test, *"a LENGTH of 0 wraps and runs
65,536 words"* (`am_chipset.c:5568-5571`; `am_chipset.h:1975-1979`).

**What A1 does.** Admission and fetch both require `dsk_lencnt > 0`, so
LENGTH 0 admits and fetches nothing:
- `dsk_active` and DMAON stay set indefinitely;
- DSKBLK never fires;
- the serializer never starts.

**What the emulators do.** Both finish at once:
- vAmiga raises DSKBLK immediately (`DiskControllerRegs.cpp:67`);
- WinUAE finishes a read immediately when `dma_enable` holds
  (`disk.cpp:4730-4733`), and a write of length 0 returns without starting
  (`:4735-4737`).

This is not named anywhere in A1.

**Fix.** Decide LENGTH 0 explicitly, with alternatives and cost:
- keep the wrap;
- fire DSKBLK immediately;
- or disclose the hang.

### B-4 — Three evidence claims not carried by the pinned sources (§6.4)

**B-4.1 — The vAmiga comment is inverted.**
- **What A1.3 says:** *"vAmiga's own comment doubts its immediate flush."*
- **What the comment says** (`DiskController.cpp:463-466`): *"I'm unsure of
  the timing-accurate approach works properly, because the disk IRQ would be
  triggered before the last byte has been written. Hence, we play safe here
  and flush the FIFO immediately."* It doubts the *deferred* approach.
- **Fix:** restate it.

**B-4.2 — H-F3 omits a WinUAE conditional.**
- **What H-F3 says:** both emulators clear the FIFO at arming.
- **What WinUAE does:** it returns before `DISK_start` on a re-arm while
  active: read at `disk.cpp:4700-4704` (*"update only currently active DMA
  length, don't change DMA state"*), write at `:4742-4745`. The evidence
  file quotes `:4705-4706` and `:4746-4747` as if they were unconditional.
- **Fix:** quote the conditionals, grade the re-arm clear as vAmiga-only
  with a WinUAE dissent, and add a register row.

**B-4.3 — H-F7 misattributes a CPU-visible alternative.**
- **What H-F7 says:** *"WinUAE's DSKDATR pops the FIFO … CPU-visible."*
- **What WinUAE does:** its CPU read switch has no `case 0x008`
  (`custom.cpp:14566-14578`); `DSKDATR()` is reached only from the DMA slot
  (`:12462`).
- **Fix:** retract the alternative.

## CONDITIONS

**C-1 — The write DSKBLK is raised outside the tick.**
- A take in `am_chipset_disk_output` must re-derive IPL itself. That makes
  it a new caller of ADR-0023 D3's second derivation point, as
  `disk_input` already is (`am_chipset.c:3181-3190`).
- Rewrite the header's output contract, which today says *"nothing is
  consumed"* and *"is overwritten"*.
- Declare the mutation under §16.3.
- List decision 2 as amended.

**C-2 — M-11 is changed, not "restated".**
- Ratified behaviour: a suspend keeps the last accepted arrival and moves it
  on resume (`test_disk_dma.c:1341-1344`).
- Under A1, no arrival is admitted during the suspend, and 2–3 queued words
  survive instead.
- Record this in the register and in A1.8.

**C-3 — `dsk_dat` in the write direction.**
- Ratified, it is set at the fetch (`am_chipset.c:5525`). A1 moves that to
  the take.
- DSKDATR and WORDEQUAL therefore change observably during writes, lagging
  by up to 3 words.
- State the other writers: CPU DSKDAT `$026` (`:2058`) and M-6 input words
  arriving during a write.

**C-4 — Define "arms".**
- The clear happens at the start write (bit 15, previous bit 15), and that
  includes a re-arm while active.
- A re-arm discards queued words and re-latches `dsk_lencnt`, with
  `dsk_synced` untouched.

**C-5 — ADR-0036 D11.7's structural check.**
- `tests/check_blitter_structure.sh` check (3) requires exactly four
  `dma_slot_taken` assignments, one of them in `dsk_tick`.
- Require a single set site, or amend D11.7 and the check.
- The D6 classification is correct (`0036:570-572`).

**C-6 — Sufficiency of A1.5.**
- **Dispositions by behaviour, since the test never names `dsk_datpend`:**
  - group 3's read timing;
  - group 6, whose harness drains at every fetch (`test_disk_dma.c:381-393`);
  - group 9's resume assertion.
- **The peak of 2 is knife-edge:** at 111 CCK per word it is 3, and at
  ≤ 75 CCK overflow appears.
- **Add:**
  - a period sweep from 100 to 120 CCK;
  - both same-CCK orders;
  - both line parities.

**C-7 — Reconcile the write length counter.** Gate 0 H-F5 says the counter
is "separate … counted at the take", while A1.2 decrements `dsk_lencnt` at
the fetch.
- The DSKBLK instant is identical either way.
- WinUAE's over-fetch (`disk.cpp:5045-5049`) is invisible, because DSKPT is
  write-only.
- State this argument.

**C-8 — Counters.**
- Give their width, saturation and field order, with no padding.
- In the bench posture (NULL storage), `dsk_tick` returns early
  (`:5511-5513`) while admission stays live, so the counters climb. State
  it.

**C-9 — Register and A1.8.** Add:
- LENGTH 0;
- the changed suspend semantics;
- C-F1 and C-F2 reachable after a suspend;
- take gating;
- same-CCK ordering;
- the 112-CCK margin;
- the write-direction `dsk_dat`;
- the hybrid's grade: every rule comes from an emulator, but no emulator runs
  the combination.

## MINOR

- **m-1.** "The surface keeps its content" is ADR-0061's to state.
- **m-2.** "DMAL is Paula's request input": node023E lists only the Fat Agnus
  pin, so Paula driving it is an inference.
- **m-3.** node0110 describes the external J7 interface; applying it to the
  internal drive is an inference.
- **m-4.** Depth 2 is lossless at exactly 112 CCK. Argue from the margin
  instead (C-6).
- **m-5.** 112 CCK is WinUAE's figure; a primary 2 µs cell gives ≈ 113.5 CCK.
  ADR-0060 S6's admission holds, but state the difference.
- **m-6.** `:5518-5526` starts mid-comment; the load is at `:5524-5526`.

## What is right and should survive

- **The evidence.**
  - The primary floor is correctly derived and not over-claimed.
  - The hypotheses are graded honestly.
  - The quotations are verbatim apart from B-4.
  - The dissent table is honest.
- **The design choices.**
  - Gated admission is correct: M-6 stays the only ungated path, and idle
    overflow is impossible.
  - Admission reuses the ratified WORDSYNC test (`am_chipset.c:3147-3152`).
  - The read-side steady state holds, with peak 2 and DSKBLK when the FIFO
    drains; this was verified exhaustively.
  - The emulator-only devices are rightly not imported, and DSKLEN = 1 is
    rightly declined.
- **The wider effects.**
  - §7.3: fidelity gains decisively.
  - The state stays pointer-free, and the boundary signatures are unchanged.
  - Scope: the split from R0462 is correct.

## Gate 3 model

**Opus**, per rule 13. The repaired rules should pass the exhaustive phase
sweep before Gate 2 is re-attempted.
