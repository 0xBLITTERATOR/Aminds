# R0464 — Gate 0 research record: the disk controller FIFO

**Status: COMPLETE, 2026-09-15.** It consists of two parts:
- **the inherited base:** R0462's Gate 0 addendum 2
  (`releases/R0462_Drive_And_Medium/docs/research_gate0.md:448-510`);
- **this record:** the rules ADR-0061's Gate 2 attempt 1 found undefined
  (B-1, B-2, C-7).

Evidence is in `sources/fifo_rules_emulators.txt`. Model: Opus 5, main
session.

## 1. What is inherited, and its grade

**From the primary sources**, by arithmetic on primary statements (addendum
2): Paula holds **at least two** words between the serializer and the DMA
slots, and **flow control is Paula's**.

**From both emulators**, hypothesis grade and counted as one hypothesis (the
two share no documented source): a **three-word** FIFO bound to the three
disk slots.

**Primary constraints that stand** (ratified ADR-0031):
- **M-6** (`0031:147-152`): the *input* path is not gated by arming or
  DMACON. *"any arriving word sets DSKBYT/DATA, updates WORDEQUAL, and fires
  DSKSYN on match"* (node0193, node0195).
- **Decision 7:** register writes are seen at N+1.
- **ADR-0036 D6** (`0036:555-572`): `dma_slot_taken` is set by `dsk_tick`
  *"at the point where each actually performs its transfer (a fetch, or the
  disk's write)"*.

## 2. The rules, read at the pins

| rule | WinUAE 5.0.0 | vAmiga |
|---|---|---|
| **read admission** | pushed only with DMA enabled, a read armed and length remaining (`disk.cpp:4150`); FIFO full → rotation stalls (`:4165-4166`, an emulator device) | pushed in every non-write state (`DiskController.cpp:261-266`, `:301-303`); full → **oldest dropped** (`:248-249`) |
| **read length** | counted at the **push** (`:4169`) | counted at the **slot** (`:403`) |
| **read slot** | pops the oldest only if one is queued (`custom.cpp:12460-12473`); requests one per occupied entry, once per line (`disk.cpp:5055`, `custom.cpp:12526-12531`) | only if a word is queued (`:383-386`), live at each slot |
| **read DSKBLK** | when length is 0 **and** the FIFO is empty, at a pop (`disk.cpp:5031-5032`) | at the slot that moves the last word (`:403-406`) |
| **clear points** | at arming via `DISK_start` (`:4705-4706`, `:4746-4747`, `:4454-4457`) — **but not on a re-arm while active**: a **read** re-arm keeps its state and updates only the length (`:4699-4704`); a **write** re-arm while active clears, because the `:4700` return is read-only and control reaches `:4705-4706` and then `:4746-4747` — *corrected after Gate 2 attempts 1 (B-4.2) and 2 (B-1)* | at every DSKLEN write that disarms or arms (`DiskControllerRegs.cpp:52-91`); at the sync that starts a WORDSYNC read (`DiskController.cpp:318-321`) |
| **write fetch** | only if the FIFO is not full (`custom.cpp:12432-12456`); requests per free entry, **capped by remaining length** (`disk.cpp:5041-5053`) | only if two bytes fit (`:428-429`) |
| **write serializer** | starts only once a word has been pushed (`fifo_filled`, `:3962`, set at `:5015`, cleared at `:4457`); takes a word only if one is queued (`:3974`) | takes a byte only if one is queued (`:335-346`); the head rotates only when writing (an emulator device) |
| **write length / DSKBLK** | counted at the **serializer's take**; DSKBLK at the take of the last word (`:3997-4005`) | counted at the **fetch**; DSKBLK at the last fetch, then an immediate flush. Its author rejected the deferred flush *"because the disk IRQ would be triggered before the last byte has been written"* (`:452-470`, comment `:463-466`) — *corrected after Gate 2 attempt 1, B-4.1* |

**Emulator devices, not imported:** WinUAE's rotation stall on a full FIFO,
and vAmiga's head that rotates only when writing. A drive's surface moves
with time. Both are dismissed on that primary ground: ADR-0061 D4 and
node01AA's index *"once for each revolution of its motor"*.

## 3. The rules proposed for the ADR (hypotheses, with derivations)

### H-F1 — Read admission: gated, as in WinUAE

A completed word enters the FIFO only when all of these hold:
- a read is armed (`dsk_active`, read direction);
- DMACON DMAEN and DSKEN are set;
- WORDSYNC acceptance holds (ADR-0031 D3 as ratified);
- words remain to be admitted.

The serializer-side effects of M-6 are **unchanged and ungated**: DSKBYT/DATA,
WORDEQUAL and DSKSYN.

**Why gated rather than vAmiga's ungated FIFO:**
- It is the shape that keeps M-6 true without a second, hidden
  data-carrying path.
- It makes idle and suspended overflow impossible by construction.
  *(Superseded by A1 revisions 3–4, A1.4: idle overflow is impossible, but
  overflow after a DMACON suspend covering a disk slot is reachable, C-F1.)*
- An ungated FIFO would need drop-oldest plus clears to stay correct, and
  its words are never observable (CC-27: DSKDATR does not return buffered
  data in either emulator).

**Suspend.** A word completing while DSKEN is clear is **not admitted**, and
it is lost. ADR-0031 M-11 already says so for the one-word buffer.

### H-F2 — Read length counted at admission; DSKBLK when the FIFO drains

Because the length counts at admission (WinUAE, `:4169`), admission stops
by itself at the last word. DSKBLK and the disarm fire at the slot that
moves the **last queued word** once the length is 0. This matches both
emulators' read DSKBLK instant and H-G5.4 (read).

### H-F3 — The FIFO clears at every DSKLEN arming and every disarm

vAmiga clears at every arm and disarm. WinUAE clears at a fresh arming and on a write re-arm while active, but **not on a read re-arm while active** (`disk.cpp:4699-4704`); that is the WinUAE dissent (*corrected after Gate 2 attempts 1 and 2*).

**No clear at the WORDSYNC sync.** Under H-F1 nothing is admitted before
sync acceptance, so there is nothing to clear. vAmiga's clear there is
needed only because its FIFO is ungated.

### H-F4 — Read slots are sampled live at each slot, as in vAmiga

This is ADR-0031's existing per-slot structure (`dsk_tick`). WinUAE's
once-per-line request snapshot is recorded as the dissent.

**Why it is lossless,** in the armed, unsuspended state:
- At most two words complete in the 223–224 CCK gap between `$0B` and the
  next line's `$07` (112 CCK per word).
- The first slot drains before a third arrives.
- Peak occupancy is therefore **2**.
- The ADR-0061 review confirmed this independently (B-1).

### H-F5 — Write

> **Superseded by ADR-0031 Amendment A1 revisions 4–6, A1.2 item 6.** A single
> counter is decremented at the fetch; the serializer starts at a full FIFO
> or with all remaining words; **the controller clocks the serializer itself,
> one word per 112 CCK, whatever the drive does** (after ADR-0061 Gate 2
> attempt 2, B-1); the take is gated on DMACON; DSKBLK fires at the
> serializer boundary after the last take; the clock keeps its phase when a start finds it running (revision 5). The text below is the Gate 0
> proposal, kept as the record.

- **Fetch.** A write slot fetches a RAM word only if the FIFO has a free
  entry **and** words remain to be fetched (WinUAE's cap). The fetch counter
  is separate from the written counter.
- **Serializer start** (*revised after Gate 2 attempt 1, B-1*). The
  serializer starts when the FIFO holds three words, or all remaining words.
  Starting at the first fetch, or at the first `$0B`, underruns when arming
  falls inside the slot window (`docs/analysis/fifo_rule_sweep_result.txt`).
- **Taking a word.** After the start, a word boundary takes the oldest word.
- **Why an empty boundary cannot happen after the start:**
  - Three fetch slots per line refill the FIFO to three.
  - Consumption is at most two per line.
  - So the minimum occupancy before the next line's slots is 1.
  - The only empty boundaries are therefore those after the last word has
    been taken.
- **The write length is counted at the take.** DSKBLK and the disarm fire
  at the take of the last word (WinUAE; H-G5.4 write). vAmiga's
  fetch-instant DSKBLK is the recorded dissent.

### H-F6 — `dma_slot_taken`

It is set only at a slot that actually transfers, which is ADR-0036 D6's own
wording:
- a read slot that moves a word;
- a write slot that fetches one.

This is **newly observable** on the write side: a write slot with a full
FIFO is now open to the blitter. It is an ADR-0036 D6 consequence, stated
and not an amendment of its rule.

### H-F7 — `dsk_dat`

**Proposed:** `dsk_dat` keeps being "the last word the serializer
completed". It feeds WORDEQUAL (M-8) and DSKDATR's read-back (CC-27). The
FIFO is a separate structure, so CC-27's decision is unchanged.

> **Superseded by A1 A1.2 item 2.** "The last word the serializer completed"
> is wrong for writes: `dsk_dat` is set by an arriving word, by a write
> slot's fetch and by a CPU write to DSKDAT, as ratified.

**Retracted after Gate 2 attempt 1 (B-4.3):** revision 1 said WinUAE's
DSKDATR pops the FIFO as a CPU-visible alternative. That is false. WinUAE's
CPU read switch has no `case 0x008` (`custom.cpp:14567-14571`), and
`DSKDATR()` is reached only from the DMA slot (`:12462`). Neither emulator
exposes FIFO contents to the CPU.

## 4. Conventions the ADR must carry

> **Superseded by A1 revisions 3–4, A1.4.** C-F1 and C-F2 are disclosures,
> reachable only after a DMACON suspend covering a disk slot while active, at
> 76 CCK per word or slower. They are not unreachable. The text below is the
> Gate 0 proposal, kept as the record.

**C-F1 — overflow.** A word completing with the FIFO full is not admitted,
and is counted.
- **Reachability:** unreachable under H-F1 and H-F4. The gate is the same one
  `dsk_tick` uses, so the FIFO and the slots stop together.
- **Evidence:** a host test must show a peak of 2 across these phases:
  - steady read;
  - arming at every phase of the line;
  - re-arming without an intervening `$4000`;
  - DSKEN toggling mid-read;
  - WORDSYNC re-sync.

**C-F2 — write underrun after the start.** A word boundary with the FIFO
empty records nothing, and is counted.
- **Reachability:** unreachable before the last take (H-F5).
- **Evidence:** a host test must show the counter at 0 with arming at every
  line phase.

## 5. R0416 tests affected (repository sweep, `dsk_datpend|dsk_dat\b`)

- **Tests:** only `tests/machine/test_disk_dma.c`, with 4 references. Each is
  re-derived at Gate 3 against H-F1 to H-F7, as superseded by A1 revision
  4's A1.2.
- **Sources:** `am_chipset.c:719`, `:725`, `:1154-1165`, `:2058`,
  `:3086-3097`, `:3161-3165`, `:3214-3218`, `:5525-5549`, and
  `am_chipset.h:458`, `:1940-2016`, each with a disposition at Gate 3.

## 6. What this does not decide

- **WinUAE's DSKLEN = 1 special case** (`:4152-4156`, finish without
  transfer) is not adopted. It would be ADR-0031 D5's territory, and only
  hardware evidence reopens it.
- **WinUAE master's "last word may not come in" race** stays a recorded
  dissent. ADR-0031 D5's bug 2 reasoning stands.
