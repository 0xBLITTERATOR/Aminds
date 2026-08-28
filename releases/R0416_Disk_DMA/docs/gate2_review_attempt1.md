<!-- R0416 Gate 2, attempt 1 - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. Five blockers, the decisive one structural: the chipset's threaded storage view is CONST by ADR-0026 D4's explicit decision, and disk read DMA is the model's FIRST memory-WRITING channel - the write path must be decided as an amendment to ADR-0026 D4, and the fold-vs-preceding-corrective choice is Francesco's. Plus B-2 DSKBYTR's read-effect route, B-3 the unstated DMACON gate, B-4 no binding spec, B-5 the $DFF008 witness casualty (silent-rot: the assertion keeps passing while its claim goes false). M-1..M-8, m-1..m-8. -->

# R0416 — Disk DMA — Gate 2 Architecture Review (attempt 1)

**Model:** Opus 5, via this subagent's frontmatter default. Read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"` — subagent frontmatter takes precedence over the session model. The Machine Timing design-phase override is CLOSED (2026-08-24) and R0416 is a Custom Chipset release, so the Gate Model Policy's ordinary rule-13 escalation governs. **No fallback observed.**

**Verdict: FAIL.** Five blocking findings. The decisive one is structural: the release's central mechanism — disk read DMA writing words into chip RAM — **cannot be built as specified**, because no chipset participant has any write path to memory, and the one the release would need is closed by an explicit decision of ADR-0026 that ADR-0031 does not mention. Three of the five require new decisions, not new wording.

**No repository file was modified** (`git status --porcelain` empty at entry and at exit).

---

## 1. What was executed

Everything numeric or claim-shaped below was re-run, not read:

| check | result |
|---|---|
| the record's own sweep, `grep -laiE "disk\|DSK\|ADKCON\|MFM\|GCR\|WORDSYNC"` over 745 nodes | **90** — reproduced exactly |
| that 90 diffed against the record's disposition table | **zero** in-sweep-not-in-record, **zero** in-record-not-in-sweep |
| alias sweep A-i asks for and the record does not show (DMAON, WORDEQUAL, PRECOMP, MSBSYNC, 4489, floppy, diskette, DSKBLK, DSKSYN, "index sensor", 8520, nybble) | adds **nothing on-topic** — one index page (node0278, "PRECOMPx, 249"), and CIA nodes the INDEX deferral already owns |
| image-only nodes in the corpus | **19**, ch. 8's being exactly node02E4/5/6/7/8 = figures 8-1/8-3/8-5/8-6/8-10 |
| figures 8-6 and 8-10 decoded and read | potentiometer/POT-counter circuit; A1000 keyboard matrix — **neither is a disk figure** |
| INTREQ bit 12 → level 5, bit 1 → level 1 against `k_intreq_bit_level` | **confirmed** (indices 11–12 → 5; 0–2 → 1) |
| disk slots against `am_chipset_slot_class` | **$07/$09/$0B**, three, odd, all below $18 |
| "TWELVE machine_state_equal memcmps" | **correct** — 14 hits minus 2 comment sites in `src/` |
| "no test writes DSKLEN" | **correct** — zero hits, including a select-level sweep of all seven disk offsets |
| baseline tree | configures, builds, `verify` green |

Verbatim transcription of node0192, node0193, node0030, node0195, node0196, node016D, node0031–0034, node018C–018F, node0194 and node012B was performed with tags stripped; the quotations below are literal.

---

## 2. What is genuinely new

Gate 0's escalation finding is not re-litigated. But its inventory of *what* is new is incomplete, and the omission is the source of two blockers. The ADR names three new shapes (double-write arming, drive boundary, early-read register). There are **five**:

4. **The first DMA channel in the model that WRITES to chip RAM.** Bitplane, sprite, Copper and audio all read. `grep -rn "am_memory_storage_write" src/` returns only `src/hal/rpi4/guest.c` — an image loader, not a participant.
5. **The first register that is both readable-with-a-value and carries a read side effect.** COPJMP is a strobe with no readable value; CIA registers have read effects but sit behind the non-const `am_cia_read`. DSKBYTR is neither.

Both are architectural firsts of larger consequence than the arming interlock, and neither appears in the Context, the Consequences, or the accuracy table.

---

## 3. Blocking findings

### B-1. The read engine has no write path, and the ADR's blast radius is false in the direction that matters. **Weight: blocking, and possibly Gate-0 backward.**

`am_chipset_tick` takes `const struct am_memory *storage`, and so do four public bus entry points (`am_bus.h` lines 551, 568, 591, 634). `am_memory_storage_read16` is const on `am_memory_t`; `am_memory_storage_write16` is **not**. `am_chipset.h` states the const-ness as a decision of **ADR-0026 Decision 4**, in these words:

> "IT IS CONST. The fetch reads and never writes, and `am_memory_storage_read16` is itself const on `am_memory_t` - so the whole threaded path is read-only, and no caller has to launder a const pointer to hand its own memory down. Re-entrancy is safe BY ARGUMENT rather than by luck..."

ADR-0031 D3 requires accepted words to be "written to chip RAM at the channel's next fixed slot". That cannot be done through the view the chipset is handed. ADR-0031's Consequences say "NO arbiter/trace/bus/router change" — this is not merely incomplete, it is wrong about the one boundary the release actually moves.

One thing this is *not*: `check_bus_discipline.sh` check (3) forbids `am_memory_(read|write)(8|16|32)` and `am_bus_*` in participant TUs but explicitly permits `am_memory_storage_*`. The guard would pass. The obstacle is constness alone.

**Repair.** Decide and record the write path — non-const threading through `am_chipset_tick` and the four bus entries, or a separate write view — as an explicit **amendment to ADR-0026 Decision 4**, with its re-entrancy argument re-made rather than inherited (the current one says "const accessor"; it will no longer be one). Then restate the blast radius honestly. Note the infallibility argument is available and worth making: `AM_CHIPSET_BPL_PT_MASK` is `0x0007FFFE`, so a masked pointer always lands inside 512 KB chip RAM and the write cannot fail.

**Scope pressure, for Francesco.** This is a cross-module public-API change in a release whose ADR promised none. It is legitimate to fold it into R0416 with the amendment, and equally legitimate to send it back to Gate 0 as a small preceding corrective that makes the storage view writable. That choice is his, and it is the reason this review says FAIL rather than PASS WITH CONDITIONS.

### B-2. DSKBYTR is put in a class whose const contract forbids what it must do. **Weight: blocking.**

`am_chipset_custom_read` takes `const am_chipset_t *`. ADR D6 and design §2 both classify DSKBYTR $01A as a plain READ select — routing to that const function — while D1 requires DSKBYT to be **cleared on read** (node0193: "DSKBYT is cleared when the DSKBYTR register is read"). The two cannot both hold. Design §4 suite 5 gestures at the problem ("the read-side effect through the const path — the CIA/COPJMP precedent") without resolving it.

The precedent is real and the mechanism exists, which is why this is a decision gap and not a dead end. `am_memory.c:394-420`:

> "R0411 (ADR-0027 Decision 1) - A DECLARED SIDE EFFECT ON THE CONST READ PATH... The strobe has its own non-const entry point precisely so that `am_chipset_custom_read`'s const contract stays intact, and `memory->chipset` is a non-const pointer, so nothing is laundered here."

**Repair.** Give DSKBYTR the strobe-shaped treatment — a non-const chipset entry called from `custom_read_word`, `am_chipset_custom_read` left const — or introduce a read-with-effect class, and say which. Name it as new surface (§2 above): a strobe has no value, DSKBYTR has one.

### B-3. The engine's DMACON gate is never stated. **Weight: blocking.**

Every existing engine gates on `DMAEN | <channel>EN` — bitplane (`am_chipset.c:1818`), Copper (2145), sprite (2447), audio (2570) — and R0413's own binding spec spells it out: "AUDxON = DMAEN·AUDxENx". ADR-0031 mentions DMACON only inside DSKBYTR's *composition* (D1). The engine's run condition in D3/D4 is `dsk_armed` and nothing else. Also unstated: what happens when DSKEN or DMAEN is cleared **mid-transfer** — node0193's DMAON is a live three-way AND, so real hardware stops.

This gap is load-bearing beyond correctness: the release's casualty argument leans on the DMACON/DSKLEN relationship rhetorically ("DMACON.DSKEN alone arms nothing without the DSKLEN interlock") while never specifying the converse.

**Repair.** State the run condition (`dsk_armed && (dmacon & (DMAEN|DSKEN)) == (DMAEN|DSKEN)`) and the mid-transfer clear behaviour.

### B-4. There is no binding implementation specification. **Weight: blocking.**

`releases/R0416_Disk_DMA/specs/` is **empty**; there is no `tests/`. Every recent release has one: `R0410/specs/bitplane_dma_implementation.md`, `R0411/specs/copper_implementation.md`, `R0413/specs/audio_dma_implementation.md`, `R0414/specs/grid_anchor_corrective.md`. Manifest §11.1 ranks *Approved Specifications* as its own tier between the Release Document and Acceptance Tests.

The design document declines the role explicitly — "the binding mechanism spelling is ADR-0031's own decisions (the R0413 lesson: one spelling, in the authority chain)". That over-applies the lesson. R0413's F-6 lesson was against **two conflicting spellings**, not against the artifact; R0413 itself shipped `audio_dma_implementation.md`, 59 lines, headed "Authority (§11.1)", carrying S-1…S-6. It is precisely where "AUDxON = DMAEN·AUDxENx" was written down — the very sentence B-3 finds missing here.

**Repair.** Produce `specs/disk_dma_implementation.md` in R0413's S-N shape. It is the artifact in which B-3, M-4, M-5, M-6 and M-7 would have been forced into the open rather than left for Gate 3 to invent, which §7.2 forbids.

### B-5. The no-casualty claim is false; the sweep was too narrow. **Weight: blocking.**

The release document, the ADR's Consequences and design §4 suite 9 all assert no casualty class exists, verified by a DSKLEN-write sweep. That sweep is correct as far as it goes (I reproduced zero hits, at select level too). But the release claims **seven new decode rows, two of them READ selects**, and reads of newly-claimed selects were never swept. One casualty exists — `tests/machine/test_agnus_skeleton.c:1077`:

```c
    CHECK(bus_read16(&m, 0x00DFF008u) == 0x0000u,
          "and so does $DFF008 (DSKPTH's low word), one address past the beam pair - "
          "no mirrors, no ranges");
```

$DFF008 is used here as the **witness** that only eight registers were claimed and the rest of the window is still placeholder. R0416 claims $008 as DSKDATR. Because `dsk_dat` resets to 0, the assertion **keeps passing while its stated claim becomes false** — the silent-rot casualty, the worst kind, and exactly what R0413's standard ("casualty claims verified by sweep, shown") exists to catch.

Two further points on the same line. Its label is wrong on its own terms: $DFF008 is DSKDATR, not "DSKPTH's low word" (DSKPTH is $020, DSKPTL $022 — node0033). And since R0416 is the release that establishes $008's identity, correcting it belongs here.

**Repair.** Move the witness to an address that stays unclaimed after R0416, correct the annotation, and restate the sweep as covering **reads of all seven new selects**, not DSKLEN writes alone.

---

## 4. Major findings

### M-1. An unrecorded divergence between two USED sources, on a bit the release tests bit-by-bit.

The two DSKBYTR transcriptions do **not** agree on DMAON.

node0193 (ch. 8, Table 8-7), verbatim:
> "14 DMAON Indicates when DMA is actually enabled. All the various DMA bits must be true. This means the DMAEN bit in DSKLEN, and the DSKEN & DMAEN bits in DMACON."

node0030 (Appendix A), verbatim:
> "14 DMAON Mirror of bit 15 (DMAEN) in DSKLEN, ANDed with Bit09 (DMAEN) in DMACON"

Three-way versus **two-way**: App A omits DSKEN entirely. The record's disposition line calls node0030 "(DMAON = mirror AND)" and F-DK1 asserts the three-way AND citing node0193, without ever noting the two sources conflict. Design §4 suite 1 then asserts "DMAON's three-way AND ... bit by bit". Protocol B-ii and B-iii are unmet, and R0413's standard is explicit: divergences numbered.

The chosen answer is right and wins on its own terms — the chapter's dedicated register table, whose sentence "All the various DMA bits must be true" is a positive statement about completeness, over an appendix summary's compressed mirror gloss. **Repair:** number the divergence and state that reason.

### M-2. D5's argument for not modelling the hardware bugs misstates the source (§6.4, checklist A-v).

D5 says both bugs "would require inventing timing the sources do not give (WHICH bits, WHEN the lost word occurs)". node0192 **does** say which bits, verbatim:

> "There is a hardware bug that causes the last three bits of data sent to the disk to be lost. Also, the last word in a disk-read DMA operation may not come in (that is, one less word may be read than you asked for)."

A-v forbids writing "the sources do not state X" without stating what they do state adjacent to it. The **conclusion** (recorded, not modelled) is right; the reasons are different for each bug and neither is the one given:

- **Bug 1** is fully specified and deterministic. It is unmodellable because it is *below the model's granularity*: CC-25 makes the boundary word-granular, so no bit-level stream exists from which three bits could be dropped.
- **Bug 2** is unmodellable because it is **nondeterministic** — "may not come in". Always-happens would be fabrication; randomly would break Reproducibility (§7.3 rank 4) and the twelve determinism memcmps.

**Repair.** Restate both reasons, and name the observable in the disclosure: on real hardware a lost final word means the length counter never reaches zero and **DSKBLK never fires** — software needs a timeout; the model always fires it. That is more useful to a future reader than "the model transfers exactly LENGTH words".

### M-3. D2's drive boundary: the entries are sound, the contract claim is not.

Asked directly whether this is the speculative interface design ADR-0008 rejected — the honest answer is **no for the entries, yes for the promise**.

ADR-0008 rejected an abstract HAL interface that had **no consumer at all**: R0123's `main.c` called the UART directly. `am_chipset_disk_input` is not in that position. The engine under test — read DMA, WORDSYNC gating, resync, DSKSYN, DSKBYTR — is *entirely* input-driven; without an injection entry the release's own acceptance suite cannot exist. A necessary caller in this release is a real caller.

What is speculative is the framing. D2 says the future layer "plugs into EXACTLY this entry — the interface is the deferred layer's contract, decided now so it is never re-decided", and Future implications says it "implements D2's two entries and NOTHING else changes". That is a decision imported into a release that has not been scoped, and it is unlikely to survive: an ADF layer needs drive selection among four (CIABPRB), motor state, head/track position, index pulses, write protection and rotational position. Two word-shaped entries cannot carry any of them, so it *will* be re-decided — and Manifest §4.6 is the reason not to promise otherwise.

**Repair.** Keep the entries as this release's test-injection seam and delete the contract claim from D2 and from Future implications.

**And the missing alternative (§7.5).** The ADR's rejected list is (A) build the ADF layer, (B) model the bugs, (C) byte-granular, (D) single-write arming. It omits the project's own closest precedent for exactly this problem — `am_cia.h`'s `port_a_input`/`port_b_input`, documented as "a future driver (keyboard, disk) lowers bits by wiring": an input **state field**, not an entry point. §7.5 asks for alternatives actually considered, and this is the nearest one. The function shape is probably still right, because a word's *arrival* is an event that must drive DSKBYT, WORDEQUAL and the DSKSYN interrupt, which a passive field cannot do without a polling step — but that argument has to be made rather than skipped.

### M-4. `dsk_armed` and `dsk_active` have identical lifetimes as written.

D1 defines `dsk_armed` as set "when a DSKLEN write has bit 15 set AND the PREVIOUS DSKLEN write also had bit 15 set"; D3 clears "active/armed" together at lencnt 0. Both are set at the same instant and cleared at the same instant, so one is unexplained state that the twelve memcmps will compare forever (§7.2). Either they differ — plausibly `armed` = DMAEN latched, `active` = past the WORDSYNC gate — and the ADR says how, or one goes.

Related, and worth one sentence: the "previous write" memory is derivable from `dsk_len` (bit 15 of the last raw write, tested before the new value is stored). Saying so makes the interlock's implementation unambiguous.

### M-5. No overrun policy.

`dsk_dat` is a single word buffer; the grid offers at most three slots per line; the feed rate belongs to the caller. Two words arriving before the next slot silently overwrite one. **Repair:** state the policy (drop / overwrite / refuse) as a numbered convention with a trigger.

### M-6. The documented pre-DMA polling path is unspecified.

node0193, verbatim: *"DSKBYTR may be used to synchronize the processor to the disk rotation **before** issuing a read or write under DMA control."* The ADR describes word arrival only inside "the read engine" (D3). Whether a word arriving while **not armed** still sets DSKBYT, updates WORDEQUAL and fires DSKSYN is undecided — and node0195's independence sentence plus node0193's own stated use say it must.

### M-7. DSKDATR's read value is an unsourced convention presented as a settled decision.

I searched the full 745-node corpus: **"ER" and "early read" appear in exactly one node (node0031) and there is no legend anywhere defining either.** Adjacent content is thin but not nothing — the register "contains two bytes of data that are either sent (written) to or received (read) from the disk", and the phrase "dummy address" suggests an address that exists for the DMA controller rather than for the CPU.

Modelling it as a plain read of `dsk_dat` is defensible. It is also a **convention**, and this project gives conventions numbered rows with triggers on its own precedent — CC-14 ("what hardware does is unstated"), CC-24, CC-25. It appears in neither the ADR's row list nor the design's §5 accuracy table. B-i also asks what independent evidence was weighed before a single-source claim was treated as settled; here, nothing was.

### M-8. WORDEQUAL's duration divergence is undisclosed.

node0193 flags the brevity explicitly: WORDEQUAL "is true only while the input stream matches the sync register (**as little as two microseconds**)". A word-granular model has no sub-word time, so the natural rendering — true if the last fed word equalled DSKSYNC — makes the bit **stable between feeds**, i.e. reliably pollable where hardware is deliberately not. Guest code could succeed against the model and fail on hardware. **Repair:** fold into CC-25's disclosure or give it its own row. D1's bare "WORDEQUAL (live compare)" does not say what is compared or for how long.

---

## 5. Minor findings

- **m-1.** Consequences says "`am_chipset_t` (9 scalars)"; D1 and design §1 both list **ten** (`dsk_pt`, `dsk_len`, `dsk_sync`, `dsk_dat`, `dsk_lencnt`, `dsk_armed`, `dsk_active`, `dsk_synced`, `dsk_byt`, `dsk_bytdata`). Counted, not estimated.
- **m-2.** "the fixed grid's LAST unconsumed region's client" — REFRESH ($01–$05) still has no client after R0416, and CC-24 leaves its fourth slot unplaced with a live trigger. Say "the last DMA *channel* region", or exclude refresh explicitly.
- **m-3.** The figure disposition is true but imprecise, and one sentence would close it permanently. Verified: ch. 8's image-only nodes are exactly node02E4/5/6/7/8 = figures 8-1/8-3/8-5/8-6/8-10, and **none is a disk figure** — 8-1 controller plug and connector, 8-3 joystick-to-counter, 8-5 paddle charging rate, 8-6 potentiometer circuit (decoded and read), 8-10 the A1000 keyboard matrix (decoded and read). The disk figures 8-7/8-8/8-9 are ASCII inside node018E, correctly identified and correctly deferred on the manual's own words: *"you should avoid using this information in applications."* The ADR's ground-truth line "the ch. 8 figures in the source-complete cache" invites the reader to think a figure obligation was discharged *for disk*; naming them individually is what A-ii/A-iv actually ask for, and it costs one sentence.
- **m-4.** The second source family is undispositioned. The record sweeps the AHRM's 745 nodes and never says what it did about the RKM — and founding case #2 is an RKM miss. I checked the cached RKM material: its disk content is the **Disk Resource** and **Trackdisk Device**, software layers correctly out of scope for a controller model. One line is owed, not a sweep.
- **m-5.** A-i's alias half is under-shown: one regex is recorded, not per-name searches. I ran them (§1) and the union adds nothing on-topic. Record the aliases so the next reviewer need not re-run them.
- **m-6.** Naming: node0196 writes "DSKSYNC (level 5, INTREQ bit 12)"; node016D writes "Bit 12, DSKSYN". The record's disposition line for node0196 quotes it as "DSKSYN" — node016D's spelling. Trivial, but the standard is literal transcription.
- **m-7.** D7's "BEFORE the CIA/VERTB derive block" is loose. In the file, the VERTB latch and the CIA E/TOD ticks run **before** `aud_tick`; the PORTS/EXTER edge block runs **after** it. What `aud_tick` precedes is `derive_ipl`. "Beside `aud_tick`" is unambiguous; the parenthetical is not.
- **m-8.** Three slots per line is ~50% above the physical MFM rate implied by ADKCON.FAST ("two microseconds per bit cell" → 32 µs/word against a 63 µs line). Deferring rate as drive-side is right; add a sentence saying the grid **bounds** the rate and does not model it, so nobody later reads 3/line as a fidelity claim.

---

## 6. Verified sound — recorded so the next attempt does not re-litigate

- The 90-node union is exactly reproducible and exactly dispositioned. A-i (union) and A-ii **pass**.
- The five-step arming sequence and the interlock sentence are transcribed faithfully: *"the DMAEN bit in the DSKLEN register must be turned on twice in order to actually enable the disk DMA hardware"*, and the $4000-off / value / value-again / $4000-after sequence. D-alternative (D) is correctly rejected. The model's reading — that only bit 15 need be set on both writes, not the identical value — is supported by that "in short" sentence rather than by step 4's "Write this value again", and is worth stating as the reconciliation it is.
- DSKLEN's bit layout, decrement-per-word, pointer-increment-after-transfer, stop at zero; DSKBLK at length=0 (node0031); DSKSYNC/WORDSYNC gating, transfer starting with the **following** word, resync on every match, $4489; and the DSKSYN independence sentence — all confirmed verbatim.
- Both interrupts confirmed twice over: node0196 and node016D agree on bit 12 / level 5 and bit 1 / level 1, and both match `k_intreq_bit_level`.
- DSKPT: 18-bit (node0033 "high 3 bits" + "low 15 bits"), word-aligned (node0191 "The lowest bit of the address must be zero"), chip RAM only. `AM_CHIPSET_BPL_PT_MASK` = `0x0007FFFE` is the correct mask and always resolves inside 512 KB.
- Slots $07/$09/$0B verified against `am_chipset_slot_class`; node012B's *"3 cycles for disk DMA"* is the allocation, so one word per slot gives three per line maximum — consistent, and the only rate statement the sources make.
- **The free-ordering claim holds, and is stronger than the ADR argues.** Audio and disk slot sets are disjoint *and* both odd, so at most one of the two engines acts in any CCK — they cannot contend for memory within a colour clock at all. INTREQ bits are disjoint (7–10 versus 1 and 12); neither writes DMACON; both only read it. The D7 placement (beside `aud_tick`, before `derive_ipl`) is correct for the same reason audio's is: DSKBLK and DSKSYN raised at CCK N must enter N's derived IPL. Disk's slots are below the $18 clamp exactly as audio's are, so no `bpl_claimed` is needed and no arbiter change follows *from the slots*. (B-1 is a memory-path finding, not a slot finding.)
- "TWELVE machine_state_equal memcmps" is correct, and new fields are covered automatically.
- ADKCON's disk bits (PRECOMP 14-13, MFMPREC 12, WORDSYNC 10, MSBSYNC 9, FAST 8) match node0194; leaving MSBSYNC/FAST/PRECOMP/MFMPREC stored-not-consumed as drive-side is well founded.
- The INDEX deferral is faithful: node0196 gives it as level 6 via the 8520 FLAG pin, and FLAG is on the CIA deferred list.
- `check_bus_discipline.sh` check (3) permits `am_memory_storage_*` in participant TUs — a storage write would not trip the guard.
- Leaving step 5's `$4000` write to the program rather than doing it for them is right, and a good No-Magic instinct.

**Boundaries touched, stated explicitly:** §14.2 Layer Responsibility (D2's placement of the drive seam in Paula's own model — correct); §14.3 No Leakage and §14.4 HAL (untouched: nothing platform-specific enters, and the ADF layer stays out); §15.6 State Ownership (ten new fields owned by `am_chipset_t`, threaded-never-stored preserved — correct, but see M-4); §16.2 Component Isolation (**breached by B-1** — the participant/memory read-only boundary of ADR-0026 D4); §16.3 No Hidden Coupling (**at risk from B-2** — a read side effect on a path documented as const); §16.4 (both halves of the ordering given, and correct).

**Priority order (§7.3):** Historical Fidelity is served well on the arming interlock, the sync semantics and the interrupts, and is under-served on M-2, M-7 and M-8, where disclosure is owed rather than behaviour. Architectural Correctness is where the release fails (B-1, B-2, B-3). Reproducibility is correctly protected by refusing to model bug 2 — the right instinct with the wrong reason attached.

**On the ADR question (§7.5):** a new ADR is unquestionably required and ADR-0031 is the right vehicle — five architectural firsts, none precedented. It is not approvable in its present revision. It additionally needs to carry an **amendment to ADR-0026 Decision 4** (B-1), in place and quoted against the real wording, on the convention this project used at R0414 for ADR-0028/0025.

**On Gate 3's model:** rule-13 escalation to Opus is correctly claimed. Nothing here calls for more, provided B-1…B-4 land first; without them Gate 3 would be inventing decisions, which is the condition rule 13's escalation cannot fix.

---

## 7. Verdict

**FAIL** — recommendation to Francesco, not a gate-pass. Final approval authority is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

Before Gate 2 is re-attempted, all five blockers must be closed:

1. **B-1** — the write path decided and recorded, ADR-0026 D4 amended, re-entrancy re-argued, blast radius restated. **And Francesco's choice named:** fold it into R0416, or send it back to Gate 0 as a preceding corrective.
2. **B-2** — DSKBYTR's read-with-effect route decided (strobe-shaped entry, or a new class).
3. **B-3** — the DMACON run condition and mid-transfer clear behaviour stated.
4. **B-4** — `specs/disk_dma_implementation.md` written, binding, in R0413's shape.
5. **B-5** — the $DFF008 witness casualty repaired, the mislabel corrected, and the no-casualty claim restated over reads of all seven selects, in **every** copy that makes it: ADR Consequences, design §4 suite 9, and the release document's Gate 1 line.

M-1…M-8 are due with the same revision; m-1…m-8 with it or at freeze. Per the R0413 standard, corrections must reach **every** copy including the acceptance items — M-2's reasons and M-8's disclosure both currently appear in the design's §5 table as well as the ADR, and B-5's claim appears in three places.

Nothing here reopens Gate 0's escalation finding, and nothing found suggests the release is mis-scoped in its *subject*. The disk controller on the three fixed slots is the right release to be building now, the research behind it is materially complete and reproducible, and the interlock, sync and interrupt work is good. It is the memory boundary that was not looked at, and it happens to be where the release lives.

---

**Archive this review at:** `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/gate2_review_attempt1.md`