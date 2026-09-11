# ADR-0056 (R0454) — blind Gate 2 Architecture Review, **attempt 1**

- **Reviewer model:** Opus 5 (`claude-opus-5`), invoked as the
  `gate-architecture-review` subagent on its frontmatter default, under
  the Gate Model Policy's ordinary escalation rule
  (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rule 13: Gate 0's
  dependency analysis found a new HAL bus-master mechanism and escalated
  Gates 2–3, `docs/research_gate0.md:653-685`). **The Machine Timing
  design-phase override does not apply.** That phase closed 2026-08-24
  (`CLAUDE.md`, the retained override section), and this release belongs
  to the Historical Boot milestone. I did not attempt Fable and did not
  need it. This is the subagent's default model, not a fallback, so
  **there is no rule-14 substitution to record.**
  *The settings files, as read (§7.2):* this repository's
  `.claude/settings.json` holds only a `permissions` block and an
  `additionalDirectories` list, with **no model key**. The user-level
  `~/.claude/settings.json` has `"model": "claude-fable-5-1[1m]"` (a
  session-start default that the subagent frontmatter overrides) and
  **no `effortLevel` key**. The effort level therefore cannot be confirmed
  from either file. I record that as an observation. It is not a finding
  against this ADR.
- **Date:** 2026-09-11.
- **Mode:** **BLIND, attempt 1.** This relaunches the attempt that the
  state file records as "interrupted before any verdict"; no earlier
  review file exists in `docs/`. I re-derived everything from the files
  and accepted nothing on trust. `main` was at `6e9d8189` when I
  started. It moved to `e158e0e1` during the review, with two R0449
  target-boot commits (`d74ffc6f`, `e158e0e1`). Neither commit touches a
  file under review, but both add **target evidence** that bears on this
  ADR. I use that evidence in C-1, C-3 and C-6 and cite it at the point
  of use. I made no commits and switched no branch. Scratch work lived
  under the session scratchpad and has been removed.
- **Read:** `docs/adr/0056-audio-dma-delivery.md`; the release document;
  `docs/research_gate0.md`; `docs/sources/` (the three extracts, the README,
  the extractor); R0440's `docs/research_gate0.md` and `docs/sources/`
  (the chapter-4 extract, §1.2.3, §1.2.4, the firmware mailbox interface)
  and its target log; ADR-0048 and its unmerged driver at `e6d3fec6`
  (`am_dma_rpi4.c/.h` via `git show`); ADR-0046; ADR-0052; ADR-0016 (C10);
  R0447's release document and target logs 02, 06 and 07; R0453's release
  folder; R0449's release document, Gate 4 target notes and boot-1 log;
  `HISTORICAL_BOOT_MILESTONE_STATE.md` (rows 151, 238, 239, 244 and the
  ledger); `src/hal/rpi4/am_audio_rpi4.c/.h`, `guest.c`, `main.c`,
  `uart0.c`, `am_fb_rpi4.c`, `mmu.c`, `boot.S`; `ANNEX_Reactivity_Mechanisms.md`
  §A.3; `ANNEX_Latency_Budget_Platform_Output.md`; Manifest §6.3, §6.4,
  §6.5, §7.2, §7.3, §7.5, §14.2–14.4, §15.6, §16.2–16.3, §21.4,
  §24.1–24.3, §28.3; Roadmap v1.4 (Historical Boot; the measurement
  cadence); `docs/guides/GATE0_RESEARCH_PROTOCOL.md`; the Gate Model Policy.
  **The primary source:** the BCM2711 ARM Peripherals PDF at the scratchpad
  path. Its sha256 `d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78`
  matches the recorded value. I re-ran the stored extractor
  (244/244 streams) and the output reproduced the recorded sha256
  `23054b94…` byte for byte. I opened every passage the ADR and the
  record cite, in the stored extract where one exists and in the PDF
  where none does. I also **opened Figures 14 and 15** as images (see
  C-6).
- **Authority:** this document is **a recommendation to Francesco**. It
  does not pass Gate 2 and authorises nothing forward (Manifest, *Human
  and AI Collaboration*; Roadmap §3). Ratification of ADR-0056 is his.

---

## VERDICT: **FAIL** (3 blocking, 8 conditions, 11 minors). The architecture is right; the protocol in D4/D5 is not, as specified

I state what is right before the findings. The mechanism is the correct
disposition of the register's polled-delivery row, and it fits the
platform:
- a DMA-Lite channel paced by DREQ 1, whose `PACTL_CS` mux already
  selects PWM1 at reset;
- a chain of fixed segments ending in a self-looping CB, so the engine
  never loads a zero `NEXTCONBK` and never stops on its own;
- publication through PoC cleans that R0440 verified on this board;
- the existing wait hooks kept as refill sites;
- the polled drain kept as the disclosed fallback.

It lives entirely in `src/hal/rpi4/`. It touches no model state and
leaves the `am_audio_sink` boundary unchanged. It keeps ADR-0046 R1 in
the Platform Output class (§14.3, §14.4, Francesco's classification
rule). The TI fields, the addresses, the even transfer lengths and the
`WAIT_RESP` choice are sourced and correct (§6 below). A new ADR is the
right instrument (§4 below).

**Three things block ratification:**
1. **The append protocol in D4 is not correct in the case it exists for,
   recovery from a hold (B-1).** Its case split rests on a premise that
   is false once the engine sits in the hold with a patch already made.
   Its memory-link branch loses appends in a race it calls "consistent".
   Its register patch can be lost in a window the datasheet documents.
   The consequence is fresh segments skipped and the producer's
   bookkeeping diverging from the engine.
2. **D5 does not preserve R1 as written (B-2).** The one hold buffer is
   rewritten while the engine is playing it, or may still enter it. The
   "held" value can therefore jump, mid-hold, to a sample that has not
   yet been delivered.
3. **Four citations do not carry their claims (B-3):** a wrong section,
   a misattributed quotation, a storage pointer to a file that lacks the
   quoted section, and a provenance with no record behind it. Under
   Francesco's 2026-09-06 ruling each of these is blocking whatever its
   weight.

None of the three needs a different architecture. B-1 and B-2 do need
**D4 and D5 re-specified**, and the re-specified protocol *is* the new
mechanism. It therefore needs a second blind review (attempt 2); a
condition list alone is not enough.

---

## 1. What is genuinely new

Precedent already settles: channel selection from the firmware mask, the
CB format, legacy bus addressing, the `ENABLE` read-modify-write, the PoC
clean, and the bounded-wait discipline (R0440, ADR-0048). It also settles
the SPSC ring, R1, the resampler and the controller (R0438, R0444,
R0447), and the wait hooks (R0447, R0453). **What no release has
established:**

1. **A continuously running, self-sustaining, peripheral-paced bus
   master in the HAL.** R0440's engine was one-shot, unpaced, awaited
   before every arm, and was not shipped. This channel never stops, and
   the PWM, not Core 0, sets its pace.
2. **Shared mutable structure between Core 0 and an asynchronous engine.**
   The linked list is edited while the engine is walking it, either in
   memory or in the engine's loaded `NEXTCONBK` register under pause. The
   engine's position (`CONBLK_AD`) becomes the consumer-side truth. This
   is the HAL's first lock-free protocol against a hardware agent, and
   its correctness is the review's centre of gravity.
3. **R1 re-implemented as a DMA structure** (a terminal self-looping CB)
   instead of per-word CPU behaviour.
4. **A second output-buffer stage** (ring → segment chain → FIFO). Its
   depth is a declared latency, and its content is invisible to
   ADR-0052's controller.
5. **Two platform registers written for the first time:** `PACTL_CS`
   (a system-level DREQ mux, read-modify-write) and `PWM_DMAC`.

## 2. Evaluation against §7.3 (Historical Fidelity → Architectural Correctness → Maintainability → Reproducibility → Performance → Convenience)

1. **Historical Fidelity.** *For:* the change removes the audible
   FIFO-empty gaps (clicks, and pops on a DC level) under any wait the
   chain's depth covers. That includes the G3-F1 class, which no polled
   drain can reach. It also removes Core 0's polling, which serves the
   real-time-is-fidelity rule. *Against, and not argued in the ADR:*
   - the total output latency roughly doubles, from ≈ 37 ms to ≈ 74 ms
     (ADR:141-145). §21.4 asks the audio subsystem to "avoid introducing
     timing behavior that changes the original machine experience", and
     ANNEX §A.3 rests on "a shallow ring buffer" whose depth "is the
     audio latency". The ADR cites neither (C-2);
   - R1 is not preserved as specified (B-2);
   - the ring fill the controller reads acquires a one-segment sawtooth,
     which turns into a periodic resampling-ratio modulation (C-2).
2. **Architectural Correctness.** The layer placement is right. The
   concurrent-modification protocol is not (B-1), and the ownership of
   "which segment is fresh" is left to two would-be owners (B-1(v)).
3. **Maintainability.** A pause-and-patch protocol against an engine's
   loaded register is the hardest form to maintain and to test. An
   alternative the ADR did not consider (C-7 (H), per-segment holds left
   by a memory write) removes the pause and the register write
   altogether.
4. **Reproducibility.** The host unit with a simulated engine
   (ADR:313-315) is only as good as its engine model. The datasheet is
   silent on the two behaviours the protocol depends on most: `PAUSED`
   against a pending CB fetch, and whether a `NEXTCONBK` register write
   takes effect. So the design should not depend on them, and the target
   must VERIFY whatever remains (B-1).
5. **Performance.** The expected sign is favourable. About 110,000 FIFO
   writes and a similar number of `PWM_STA` reads per second leave Core 0,
   in exchange for one `CONBLK_AD` read per call plus cached stores and
   32 line cleans per 4.6 ms. The reading must still be pinned (C-3(h)).
6. **Convenience:** not a factor anywhere in the ADR. Good.

## 3. Boundaries in force: which are touched, and how

| Boundary | Touched? | Assessment |
|---|---|---|
| §14.2 Layer Responsibility | yes, inside the HAL | Correct: the platform audio device gains a DMA producer; no layer is bypassed. |
| §14.3 No Leakage | no | No `src/machine` change (ADR:311). R1 stays Platform Output. Verified: the tap and the sink are untouched. |
| §14.4 HAL boundaries | yes, one board behind `am_audio_sink.h` | Correct: a Pi 4 mechanism behind an unchanged interface. ADR-0046 R2 is unaffected (the SPSC ring and its single consumer on Core 0 remain). |
| §15.6 State Ownership | machine state: no | HAL analogue, B-1(v): "fresh / free / reached" for a segment has two candidate owners, the producer's bookkeeping and the engine's position, and the ADR does not say which is authoritative. |
| §16.2 Component Isolation | yes | A new `am_dma_rpi4` helper. Its dependency on the mailbox (the mask query) is not stated (C-5(a)). It reuses the name of the unmerged R0440 file (C-7). |
| §16.3 No Hidden Coupling | yes | The single `g_mbox` buffer, and the wait hooks that stay installed across the four stage inits while a chain is live (C-5). |

## 4. Does this need a new ADR (§7.5)? Yes

The release introduces a new HAL mechanism (§1), amends two ratified
passages (ADR-0046 D4, and D5's standing rule), and puts forward a
Platform Output convention for ratification (C-AD1, plus R1's
re-implementation). An amendment note on ADR-0046 would have no
Alternatives section for the family choice, the underrun shape or the
depth. I concur with the record (`research_gate0.md:755-779`) that a new
ADR amending ADR-0046 in place is the right shape. The Amends list itself
is incomplete (C-7).

---

# 5. Findings

## B — Blocking

### B-1 — D4's append protocol fails in recovery, the case it exists for

**Evidence and mechanism.**

**(i) A false premise.** ADR:163-164 says: "If the engine is on T or H,
the loaded `NEXTCONBK` register already points to H." That is false
once an earlier append in the same hold lap has patched the register
to a fresh segment *a*. A hold lap is 16 pairs, 0.29 ms (ADR:179).
The producer runs every 32 steps (≈ 45 µs, `guest.c:307`), back to back
inside the throttle wait (`main.c:505-515`), and appends every free
segment in a single call (ADR:128-134). So after any wait longer than
the fresh depth, the first call makes several appends while the engine
is still in H.
- Appending *b* after tail *a*: the engine is "on H", so the producer
  pauses and overwrites the register with *b*. Segment *a* is now
  reachable from nothing.
- The same happens to each later append. The whole refill batch
  collapses to its last segment.
- D3's refill rule never rewrites a segment "already queued fresh"
  (ADR:130-132). Depending on a bookkeeping rule the ADR does not state,
  the skipped segments are either refilled out of order or never
  refilled. In the second case the fresh depth silently shrinks to one
  or two segments for the rest of the run.
- D8's promise that "a wait longer than 32.3 ms sounds as R1's hold …
  and is counted" (ADR:254-256) is therefore false as specified: the
  outcome is a hold, then a jump that discards up to ~32 ms of ring
  audio, then a degraded chain.

**(ii) The memory-link race.** ADR:159-162 says "one aligned 32-bit
store, so the engine loads either the old or the new value, both
consistent." The engine reads RAM through the uncached alias, so the
link becomes visible only when the line's clean completes, not at the
store. If the engine finishes T's predecessor and fetches T between the
`CONBLK_AD` read and that completion, it loads the old value `H`. That
value is well-formed, but the append is lost: T → H. The next append
then finds the engine on H and patches the register to *k+1*, which
skips *k*, the same divergence as (i).

**(iii) A lost register patch.** The datasheet orders the end of a
transfer as follows: the engine "will update the CONBLK_AD register
with the contents of the NEXTCONBK register, fetch a new CB from that
address" (R0440 extract `bcm2711_ch4_dma_controller.txt:16`). It
separately names an intermediate state in which the engine "will load
the next CB address (but will not fetch the CB)" (`:62`).
- A `CONBLK_AD` read of T or H can therefore come before that CB's
  fetch.
- The `PAUSED` bit's description (`:66`) does not say that a pause
  excludes this window. `ACTIVE`'s description says only that "the DMA
  transfer can be paused and resumed by clearing, then setting it
  again" (`:71`).
- If the pause lands in the window, the register write is overwritten
  when the fetch completes on resume.
- The ADR writes the register first and the memory copy afterwards,
  "for the next lap" (ADR:165-167). For T that write order throws away
  the one path that would converge. For H, whose memory copy is
  self-linked, a lost patch leaves the engine looping in H while the
  producer believes the link is made.
- ADR:167's "exactly the case the datasheet makes safe" treats "only
  safe … when paused" as a *sufficient* condition over a state the
  datasheet does not define.

**(iv) A source tension left unrecorded (Family B, B-ii and B-iv).**
§4.2.1 says: "Only three registers in each channel's register set are
directly writeable (CS, CONBLK_AD and DEBUG). The other registers (TI,
SOURCE_AD, DEST_AD, TXFR_LEN, STRIDE & NEXTCONBK) are automatically
loaded from a Control Block" (`:9`). §4.2.1.1 and Table 45 say the
`NEXTCONBK` value "can be overwritten … only safe … when paused" and
type it RW (`:16`, `:153`).
- D4 relies on the second reading without recording the first.
- The record states "No disagreement between sources on any decided
  point" (`research_gate0.md:640`).
- R0440's own record and driver read the passage the other way: "only
  CS, CONBLK_AD, DEBUG directly writable" (R0440
  `research_gate0.md:113`, F-DM4 at `:197-198`; `e6d3fec6:am_dma_rpi4.c`,
  the register-offset comment).
- No target VERIFY checks that the write takes effect. If it does not,
  every recovery from H hangs silently.

**(v) State ownership.** The ADR never says what makes a segment "queued
fresh", "reached" or "free". (i) and (ii) both come from bookkeeping that
is advanced on the producer's belief rather than on the engine's
observed position.

**Repair (re-specify D4, then re-review).**
1. **Publish before linking.** Write and clean segment *k*'s samples, its
   CB and its hold (B-2), then `dsb sy`, before any store that makes *k*
   reachable. A Normal-WB store can reach DRAM by eviction before its
   clean, so ordering by program order and DSB is the only guarantee.
2. **Link in memory first, and in every place the engine might load
   from.** Write `T.NEXTCONBK = k`. If the hold re-fetches itself from
   memory on every lap (it does: a self-linked CB is fetched again at
   each transfer end, `:16`), also write the hold's in-memory
   `NEXTCONBK = k`. Clean, then DSB. Every race then converges: whichever
   copy the engine loads, it reaches *k*.
3. **Patch the register only when needed, and only onto the hold.**
   Decide by what the engine has loaded: read the channel's `NEXTCONBK`
   register while paused (the registers "can be read to provide status
   information", `:16`). Patch only if it still equals the hold, and
   never overwrite a register that already points to a fresh segment.
   Consider whether the pause is needed at all (C-7 (H)).
4. **Recover onto the oldest segment.** The recovery target is the
   oldest fresh, unplayed segment, never the newest.
5. **Derive status from the engine.** A segment becomes free only after
   the engine has been observed past it and past its hold. Verify every
   register patch on the next call, and count a patch that did not take.
6. **Bound the pause.** Use a timer-based wait with a counted expiry and
   a stated disposition, as ADR-0048 D1 step 3 does (ADR-0048:131-150).
7. **Record the §4.2.1 tension** with its resolution (the specific
   exception in §4.2.1.1 and Table 45 over the general summary sentence),
   and add a target VERIFY: a forced patch from the hold, with
   `CONBLK_AD` observed leaving it.
8. **Make the host unit adversarial** (ADR:313-315). Include two appends
   inside one hold lap; the engine fetching T between the `CONBLK_AD`
   read and the link's clean; a pause landing between the `CONBLK_AD`
   update and the CB fetch; and a patch lost to a re-fetch. Assert that
   every fresh segment is played exactly once, in order.

### B-2 — D5 does not preserve R1 as specified

**Evidence.** ADR:179-183 says the producer "rewrites the hold buffer
(and cleans it) whenever it appends a segment. In steady state the
engine never plays H, so the rewrite is safe." Recovery, though, is *by
definition* an append while the engine is in H (ADR:189-191).
- The rewrite lands under the engine. Up to 16 remaining hold pairs
  can play *k*'s last pair, a sample 4.62 ms in the future, and then
  *k*'s first pair: two discontinuities where R1 has one.
- With several appends in one call (post-stall), the held value jumps
  to the last appended segment's final pair, up to ~32 ms ahead.
- Under B-1(ii) and (iii), the engine enters H after T with H already
  holding *k*'s last pair.

R1 is "repeats the last delivered sample" (ADR-0046:130-131). D5's title
promises "exactly", and Amends item 1 (ADR:14-17) promises "the same
audible behaviour". As specified, the design changes a ratified Platform
Output behaviour without saying so (§24.2, applied by analogy to
validated Platform Output behaviour; Francesco's classification rule).

**Repair.** Make the hold content immutable while it is reachable:
- **One hold CB per segment** (H*i*). Its buffer holds segment *i*'s
  last pair, written and cleaned together with segment *i*, before *i*
  is published. *i*'s CB links to H*i*.
- H*i* is rewritten only when *i* is refilled, which B-1(v) allows only
  after the engine has been seen past both *i* and H*i*.
- Cost ≈ 1.3 KiB of `.bss`: 8 × (a 32 B CB, 64 B-aligned per m-1, plus
  a 128 B buffer). A double-buffered hold with the same invariant also
  works.
- State the invariant in D5, and have the host unit assert, for every
  underrun schedule, that the held value equals the last delivered pair.
- State the initial hold value at arming: the pair
  `sample_to_pwm(0)`, matching the polled `last = 0`
  (`am_audio_rpi4.c:177-178`).

### B-3 — Four citations do not carry their claims (§6.4; blocking regardless of weight, Francesco's 2026-09-06 ruling)

**(a) A wrong section.** ADR:48-49 cites "§5.3 and §8.4" for GPIO 40/41
ALT0 = PWM1, and the record repeats it ("the §8.4 'Modes of Operation'
summary", `research_gate0.md:241-242`, `:315-316`).
- The table sits under **§8.5 "Quick Reference"**
  (`docs/sources/bcm2711_ch8_pwm_pp127-132.txt:4`: "8.5. Quick Reference …
  GPIO40 PWM1_0 GPIO41 PWM1_1 GPIO45 PWM0_1").
- The "8.4. Modes of Operation 128" printed after it on that line is the
  page's running footer.
- **Repair:** cite §8.5, p. 128.
- Note for the repair: §8.5 also states "PWM1 DMA is mapped to DMA
  channel 1 (muxed with DSI0)". That is a second primary statement of
  F-AD2 (B-i convergence), and the record omits it. It says "DMA
  channel" for what §4.2.1.3 calls **DREQ 1**. Record the terminology so
  no future reader selects DMA *channel* 1.

**(b) A misattributed quotation.** The record attributes "peripherals
that can't provide any spare storage for any in-flight data" to "the
datasheet's own general DREQ discussion" (`research_gate0.md:277-281`).
- Those words are in the **DMA4** TI register's `D_DREQ` field
  description (R0440 extract `:324`, p. 54), a DMA4-only table.
- The general §4.2.1.3 prose makes the equivalent point in different
  words (`docs/sources/bcm2711_4.2_dreq_table_pp61-62.txt:2`: "If the
  peripheral is unable to do this, the DMA WAIT_RESP mechanism can be
  used to ensure that only one write is in flight at any one time").
  F-AD6 already quotes that sentence correctly (`:414-416`).
- **Repair:** re-attribute sweep 14's quotation, or quote §4.2.1.3
  instead.

**(c) A storage pointer to a file that lacks the quoted section.**
ADR:9-11 says "the DMA chapter is cited from R0440's `sources/`".
`docs/sources/README.md:16-18` says "The DMA chapter (chapter 4) … already
stored with R0440 … cited from there".
- R0440's `bcm2711_ch4_dma_controller.txt` **ends inside §4.4**; its
  last bytes are "…general ERROR bit in the CS register.4.".
- §4.5 "DMA LITE Engines" carries ADR:62-64's "intended for low
  bandwidth peripheral servicing", the four Lite differences, and F-AD7.
  It is in no stored file.
- The text is genuine: I read it in the PDF at the recorded sha256,
  pp. 63–64.
- **Repair:** store §4.5–§4.6 (pp. 63–64) in R0454's `docs/sources/`
  and correct both pointers.

**(d) A provenance with no record behind it.** Alternative (A) is
introduced as "(R0447 boot 10's prepared form)" (ADR:260-261).
- No R0447 record carries a prepared drain-on-push form. The release
  document describes boot 10 as the mailbox wait hook (F) against the
  control (B) (`R0447_Audio_Rate_Match.md:132-146`). Commits `220279e1`
  and `79682727` say the same.
- `git grep` over every local branch finds "drain on push" only in this
  ADR and in register row 239. That row was written the same day and
  asserts the provenance without a citation.
- **Repair:** attribute the alternative to where it is actually recorded
  (row 239, 2026-09-11, with G3-F1), or cite the R0447 artefact that
  carries it. If none exists, correct row 239 too.

## C — Conditions (apply with the attempt-2 draft)

### C-1 — D3's bound is anchored to the wrong instant and stated in the wrong time base

**Evidence.** ADR:138-140 says: "Once a segment boundary has passed, a
core-blocking wait of up to (N − 1) segments, 32.3 ms, is inaudible.
G3-F1's 19.24 ms is covered with a 13 ms margin."
- **What is actually protected** is the *wall* interval between two
  successive producer calls, measured from a call that left all N − 1
  non-playing segments fresh. That requires the ring to hold at least
  (N − 1)·S·`rs_step` samples at that call.
- From that instant the chain holds (N − 1)·S plus the current
  segment's remainder, which is at least 32.3 ms. The phrase "segment
  boundary" plays no role.
- The protected interval also includes the up-to-32 steps before a
  stall, not the stall alone.
- 19.24 ms is **Amiga time** (68,241 CCK / 3,546,895). The engine drains
  in wall time.
- **The quantity itself has now been measured on the target**, after
  the ADR was written. R0449 boot 1, Kickstart stage
  (`releases/R0449_Kickstart_Cold_Start/tests/target/01-R0449_boot1_kickstart_target.log:130-131`),
  printed `max_step_cck=68241` with `max_drain_gap_us=11216`: the long
  step computed at ≈ 1.7× real time.

**Repair.**
- Restate D3 as above.
- State the conversion: wall = CCK / (3,546,895 × *v*), where *v* is the
  machine's speed in that step. 19.24 ms is the bound for *v* ≥ 1.0; at
  the RTF-3 floor (*v* = 1.15) it is 16.7 ms.
- Make `max_drain_gap_us` on the DMA path a **pre-declared D6 reading**
  (< 32.3 ms), and name it as the instrument behind C-AD1's 25 ms
  trigger (ADR:243-245).
- Cite the measured 11,216 µs.
- N = 8 then becomes an explicit margin-versus-latency choice (§8,
  decision 1).

### C-2 — The controller's input changes shape, D6's `rs_step` reading will fail by construction, and §21.4 and ANNEX §A.3 are not addressed

**Evidence.** ADR:146-150 says: "The ring fill the controller reads is
lower by a constant equal to the DMA buffer's content." It is not
constant.
- The producer takes ring samples in whole-segment bursts (ADR:130-136),
  so the ring fill carries a **sawtooth of about 256 samples with a
  4.62 ms period**.
- The controller samples it once per field (`main.c:461`;
  `am_audio_rpi4.c:452-469`). A field is 20 ms against 4.6175 ms per
  segment, a ratio of 4.33, so the sampling phase walks along the
  sawtooth.
- The proportional law (`err * 41 / 64`, `am_audio_rpi4.c:463`) turns a
  256-sample swing into ≈ **0.25 %** of `rs_step` from field to field: a
  periodic modulation of the resampling ratio with a period of about
  three fields.
- R0447's measured band is 65,508–65,561, about −0.043 % to +0.038 %
  (`tests/target/07-R0447_target.log:9,12`). D6's "rs_step within its
  measured band" (ADR:220) cannot hold.
- The modulation is the effect ANNEX §A.3 warns about: "an undamped
  fill-level follower oscillates audibly".
- Separately, total latency doubles (ADR:141-145). §21.4 and ANNEX
  §A.3's "shallow ring … depth **is** the audio latency" are not cited.

**Repair.** Choose, and argue the choice under §7.3:
- **(a)** The controller observes the **whole output queue**: the ring
  fill plus the ring-equivalent content of the queued segments, with the
  current segment's remainder taken from `TXFR_LEN`. Its input is then
  smooth, and `TARGET_FILL` can count the whole queue, so total latency
  stays near today's. This amends ADR-0052 D3's observable ("on the ring
  fill", ADR-0052:101-102) and must appear under Amends.
- **(b)** Keep the observable, quantify the modulation, re-declare D6's
  band from it, and argue its audibility.

Either way, add the missing alternative (C-7 (I)) and give the §21.4 and
§A.3 evaluation.

### C-3 — The instruments and the Gate 4 reading are incomplete or inconsistent

**(a)** D4 promises that "Gate 4 checks this: `STA.GAPO1` stays clear
across forced pauses (D6)" (ADR:173-174). D6 (ADR:196-227) contains
neither GAPO nor forced pauses.

**(b)** The register says "GAPO (PWM_STA bits 4/5) is NOT the instrument
— it read set on the clean run too" (`HISTORICAL_BOOT_MILESTONE_STATE.md:238`).
The ADR does not reconcile with it. The repository holds evidence both
ways:
- R0447 boot 10 read 0x32 *after* the run, with EMPT1 set
  (`07-R0447_target.log:9`), which is plausibly the run's own end once
  the drain had stopped;
- R0449 boot 1 read 0x601 (FULL1, no GAPO) after a paced scale whose
  prints R0453's UART hook kept fed (`01-R0449…log:122`).

That is a hypothesis, not evidence. D6 must state the reading protocol
(read and clear after the prime, read again while the chain still runs),
and row 238's clause must be updated.

**(c)** There is no DMA-era successor to `fifo_empty_drains` for **FIFO
starvation**. The release document's objective requires one
(`R0454_Audio_DMA_Delivery.md:78-80`). `dma_hold_entries` detects chain
underrun, not an empty FIFO from engine read latency, a pause longer
than the FIFO level, or an error stop.

**(d)** `underruns` (ring empty) is undefined on the DMA path, where the
producer "appends nothing" (ADR:135-137). Define it per episode: a free
segment existed and the ring could not fill it.

**(e)** "After the stage's prime" (ADR:217) is undefined.

**(f)** `dma_hold_entries` misses an entry and exit that both fall
between two samples of `CONBLK_AD` (the B-1 races). Count every patch
made while the engine was in the hold, confirmed by a re-read after the
pause, and define the counter as transitions (m-8).

**(g)** D2's "a pair can never split" (ADR:115-118) holds only if no
FIFO word is dropped or duplicated.
- Add `WERR1` = 0 and `BERR` = 0 to the reading (§8.6 STA, extract
  `:10`).
- Add a left/right check after N forced pauses. The scale guest drives
  one side only ("right channel 0", `R0447_Audio_Rate_Match.md:130`),
  so a swapped word is audible.

**(h)** The R-PO rule "not below the polled path's figure"
(ADR:222-224) is unpinned and has no validity rule.
- Pin the baseline: R0449 boot 2, 2026-09-11, `+lut+audio` 128 against
  `none` 137 ×4 flat (`releases/R0449_Kickstart_Cold_Start/docs/gate4_target_boot2.md`).
- Add the validity controls and a tolerance, as ADR-0048 D5 did.
- Restate RTF-3's 1.15× floor (the realtime-is-fidelity rule).

**(i)** Absorb the new register row that names R0454 as its owner
(`HISTORICAL_BOOT_MILESTONE_STATE.md:244`, `final_fill` read after
~310 UART characters). On the DMA path the producer runs inside the
UART waits as well, so the fill must be sampled at the end of the run,
before any print.

**(j)** The Kickstart reading needs R0449's stage, which lives on
`release/r0449-kickstart-cold-start` and is not on `main`. D6 should say
so.

### C-4 — The fallback does not catch an armed channel that never consumes, and the pause wait is unbounded

**Evidence.** D7 falls back only when there is no usable channel or when
`CS.ERROR` is set at arming (ADR:231-237).
- A channel that arms cleanly but never advances leaves the engine in
  the hold for good. Causes include `PWM_DMAC.ENAB` not taking effect,
  DREQ 1 not arriving, or the `PACTL_CS` mux being wrong. The result is
  silence, with `dma_hold_entries` climbing.
- There is no policy for a runtime `CS.ERROR`. §4.4 says "the DMA will
  clear its active flag"; D4's resume would then set `ACTIVE` again on
  an errored channel.
- The pause wait (ADR:164-166) is unbounded.

**Repair.**
- An **arming self-test**: after arming on the hold, observe consumption
  within a bounded time (`TXFR_LEN` decreasing, or `CONBLK_AD` cycling).
  Otherwise reset the channel, set `PWM_DMAC.ENAB` = 0, clear the FIFO
  (`CLRF`), fall back to polled delivery, and print it.
- A runtime error is counted, the channel is reset, and the run
  continues on the fallback. Two writers on FIF1 must never be live at
  once (ADR-0048 D3's rule).
- Bound the pause as in B-1 step 6.
- State that the fallback keeps `DRAIN_EVERY` at 32 (`guest.c:307`) if
  Gate 3 retunes it for the DMA path (ADR:301-302).

### C-5 — Hidden coupling (§16.3), and re-initialisation while a chain is live

**(a) The mask query needs the mailbox.** It is a property-mailbox
message, and the only helper, `mbox_call`, is `static` in `am_fb_rpi4.c`
and uses the single `g_mbox` buffer (`am_fb_rpi4.c:127-156`).
- F-AD9 says this driver "has no competing mailbox call"
  (`research_gate0.md:474-478`). It has one: the query itself.
- The ADR does not say how the audio driver reaches the mailbox. Either
  there is a new `am_audio` → `am_fb` dependency, or `main.c` passes the
  mask in, which contradicts "main.c and guest.c change only their
  prints and the fallback banner" (ADR:309-310).
- It also does not state the `g_mbox` ordering, the hazard ADR-0048 D2
  records (ADR-0048:218-222).

**(b) `am_audio_rpi4_init` runs once per stage** (`main.c:952, 1151,
1200, 1360`), and the wait hooks stay installed across stages
(`main.c:964, 968`).
- Each re-init runs while the previous stage's chain is still live.
- During init's own mailbox call, the mailbox hook can call the
  producer.
- ADR-0048 D2 dealt explicitly with its twice-run init
  (ADR-0048:254-259).

**Repair.**
- State the mask path and the `g_mbox` ordering.
- Fix the re-init order: `ready = 0` → channel reset (`CS.RESET`,
  bounded) → `PWM_DMAC.ENAB = 0` → `CLRF` → rewrite CBs, segments and
  holds → mask query → arm.
- The producer refuses to run while `!ready`.
- Add "no mailbox call in the producer" to the boot-image check, next to
  "no `uart0_` call" (ADR:316-317).

### C-6 — R-AD3 is no longer open as recorded, Figure 14 was carried unopened into Gate 2, and the 144 µs rule is 4× conservative

**The record's claims.**
- It states that §8.1's sentence is "the only PWM-FIFO depth statement
  anywhere in this document" (`research_gate0.md:196-201`).
- It carried Figures 14 and 15 **unopened** into Gate 2 (R-AD2,
  `:715-723`). Under A-ii an unread on-topic node must be resolved
  *before* Gate 2, and A-iv-quater requires figures to be opened.
- "No renderer on this host" was not a barrier. Both figures are plain
  FlateDecode RGB image XObjects:
  - Figure 14 is obj 1136 (895×558, soft mask 1137), referenced as `/I15`
    by page object 130, whose content stream (obj 1132) carries §8.1's
    FIFO sentence;
  - Figure 15 is obj 1144 (623×91), `/I16` on page object 131;
  - I decompressed both with `zlib`, wrapped them in a PNG with a
    fifteen-line encoder, and looked at them.

**What the figures show.**
- **Figure 14 labels the FIFO "64x32 bit fifo"**, between the block's
  `dma` port and the two channels, with the `clk_apb`/`clk_pwm` domain
  split drawn through the `pwm_sync` blocks. The digits "64" are set in
  a heavier weight than the rest of the label. That is an observation,
  not evidence of anything.
- Figure 15 is the M/S timing sketch, irrelevant here, as the record
  inferred.

**The project's own capture.** R0447 boot 2 (`02-R0447_target.log:8,
11, 18-20`) drained 223,142 pairs over 26,885,971 steps. In that boot
the drain was called only every 4,096 steps, and the throttle wait
drained nothing ("the governor's throttle busy-wait drains nothing",
`:19-20`). That is 6,564 drains at **34.0 pairs (68 words) per refill**,
where a 16-word FIFO admits about 8 pairs.

Two datasheet statements and one committed measurement agree on 64
words. Nothing supports 16.

**Repair.**
- Re-disposition F-AD4, R-AD2 (discharged by this review) and R-AD3.
  Keep a direct VERIFY for R-AD3, the `EMPT1` timing in Future
  implications.
- Correct the release document's "16-word … 144 µs"
  (`R0454_Audio_DMA_Delivery.md:47-49`).
- D7 may keep 144 µs as a rule, but must call it conservative (the
  datasheet depth gives 577 µs).
- Qualify ADR:73-75's "Nothing below depends on the FIFO's depth". D4's
  "not a gap" during a pause (ADR:171-173) depends on the FIFO *level*
  at the DREQ threshold, and the datasheet does not say whether the
  threshold compares against the fill level or the free space (§8.6,
  DMAC: "threshold level for DREQ signal going active").

### C-7 — The alternatives and the Amends list are incomplete

**Missing alternatives:**
- **(G) Per-segment or double-buffered hold CBs** (B-2's repair).
- **(H) Leave the hold by writing the hold CB's `NEXTCONBK` in memory.**
  A self-linked CB is re-fetched from memory at every lap (`:16`). This
  needs no pause and no `NEXTCONBK` register write, which avoids the
  §4.2.1 tension in B-1(iv). The cost is at most one extra hold lap
  (0.29 ms) per recovery, R1-compliant and counted.
- **(I) The controller observes the whole output queue** (C-2 (a)).
- **(J) Size N·S to the measured wall gap** rather than the Amiga-time
  bound (C-1), with the §21.4 and §A.3 latency argument.
- **(K) Set `PANIC_PRIORITY` above `PRIORITY`,** so that the PWM's
  PANIC does something. §4.1: the Panic signal indicates "an imminent
  danger of FIFO underflow" and "is used to select the AXI priority
  level". With both priorities at 0 (ADR:106), the PANIC threshold that
  D1 writes (ADR:100-101) has no effect.

**Missing Amends:**
- ADR-0052 D3, if (I) is taken.
- Register row 238: its GAPO clause, its 144 µs figure, and its
  disposition, since the polled fallback still carries it.
- Row 239 (G3-F1's audio side) and row 244 (`final_fill`).
- ADR-0048's Consequences bullet saying "A new board-confined driver
  (`am_dma_rpi4`) exists" (ADR-0048:428-430). No such driver exists on
  `main`, and ADR-0056 creates a file with the same name.

### C-8 — Residuals lack owners and triggers (the live-register rule)

- C-AD1 has a trigger but no owner (ADR:241-245).
- "Unbounded waits" (ADR:254-256) has neither.
- These have no entry at all:
  - the `NEXTCONBK` register VERIFY (B-1(iv));
  - `PAUSED` against the fetch window (B-1(iii));
  - the DREQ-threshold semantics (C-6);
  - the controller modulation, if (b) is chosen (C-2);
  - the polled fallback's residual.

Each needs a live-register row with owner and trigger. The ADR should
name them now; Gate 5 writes the rows.

## m — Minors

- **m-1** D2 aligns CBs to 32 bytes (ADR:113). The precedent aligned CBs
  and buffers to **64** "so that no control block shares a Cortex-A72
  cache line with another object" (`e6d3fec6:am_dma_rpi4.h`, the
  `am_dma_cb_t` comment; ADR-0048 D1 step 2). Here CBs are rewritten
  while the engine runs, and 64-byte alignment makes the atomicity
  argument trivial.
- **m-2** D1's TI list omits `SRC_WIDTH` and `DEST_WIDTH` (both 0,
  32-bit; Table 47, extract `:183-199`). List every field (No Magic).
  `DEBUG.LITE` (bit 28, Table 49) confirms the family for free, so print
  it.
- **m-3** ADR:104-106 says "Unchanged from today: the channel's ENABLE
  bit … the reset". `main` has no DMA driver, so write "as in R0440 D2",
  and include the DEBUG error-flag clear.
- **m-4** D3's list of call sites (ADR:126-127) omits the governor's
  throttle wait (`main.c:505-515`) and the R0438 stage loop
  (`main.c:1082`).
- **m-5** State the `CS` values used to pause and resume. A plain write
  of 0, and of `ACTIVE|END`, is right because every other RW field is
  wanted at its reset value (ADR-0048 D1 step 4's reasoning). Also state
  datasheet §1.3's barrier rule where the producer switches between the
  DMA block and the UART, mailbox and PWM (ADR-0048 D1 step 3 cites it).
- **m-6** Say explicitly that no store making a segment reachable is
  issued before that segment's samples, CB and hold are cleaned and a
  DSB has completed (B-1 step 1).
- **m-7** Show the derivation of `min_fresh_segments` ≥ 2 (ADR:219):
  7 − 19.24/4.6175 = 2.83 at *v* = 1.0, and 4.57 at the measured
  11.2 ms.
- **m-8** Define `dma_hold_entries` as transitions, not observations.
- **m-9** The release document states the 16-word figure as fact
  (`:47-49`; see C-6).
- **m-10** §4.4 says an error "generate[s] an interrupt" regardless of
  `INTEN`. It stays masked by DAIF (`boot.S:84`), and the ADR should say
  so, as ADR-0048 D1 step 4 did.
- **m-11** Under the whole-segment rule, the last fewer-than-256 samples
  of a run are never played. That is harmless; state it.

---

# 6. What I verified and found correct, and how

Each item was checked against the stored extract where one exists and
against the PDF at the recorded sha256 otherwise.

- **DREQ 1 = "DSI0 / PWM1".** `PACTL_CS` bit 23 (`DMA_CNTRL_MUX_2`)
  "1 selects PWM1 RW 0x1", and "other bits … only written back with the
  previously read value" (`bcm2711_4.2_dreq_table_pp61-62.txt:2,4`).
  D1's read-modify-write is correct.
- **`PWM_DMAC`:** `ENAB` bit 31, `PANIC` 15:8 and `DREQ` 7:0, both
  resetting to 0x07 (`bcm2711_ch8_pwm_pp127-132.txt:10`). D1's
  0x80000707 is right.
- **FIF1:** PWM1 base 0x7e20c800 plus offset 0x18 gives **0x7E20C818**
  (`:6`). The FIFO words alternate between the two channels in turn
  (`:12`), which supports D2's even lengths.
- **The chain:** the CB fetch and `CONBLK_AD` update sequence (R0440
  extract `:16`), `ACTIVE` "automatically cleared … after a NEXTCONBK =
  0x0000_0000 has been loaded" (`:71`), and `CONBLK_AD` "will return the
  address of the currently active CB" (`:81`). The ADR quotes all three
  faithfully.
- **The DMA-Lite CB** (Table 35, `:15`) is the full CB with word 4
  reserved. The Lite TI (Table 47, `:183-199`) has `PERMAP` 20:16,
  `SRC_DREQ` 10, `SRC_INC` 8, `DEST_DREQ` 6, `DEST_INC` 4, `WAIT_RESP` 3
  and `INTEN` 0, with `TDMODE` reserved. Lite `TXFR_LEN` is 16 bits
  (Table 48, `:203`), and the 2,048 B segments and 128 B hold fit.
  `PAGELITE` is 31:28 with reset 0 (`:438`).
- **The Lite constraints in §4.5 (PDF p. 63)** — the 128-bit internal
  structure limiting read bursts, no 2D, 16-bit length, no ignore modes
  — do not bind single 32-bit transfers with `BURST_LENGTH` 0.
- **`WAIT_RESP` on a DREQ-gated write to a small FIFO** is exactly the
  use §4.2.1.3 recommends. It costs nothing that matters at 221 KB/s.
  `SRC_DREQ` = 0 is correct: "When writing to peripherals, a DREQ is
  always required."
- **The firmware mask on this board** was 0x000037F5
  (`releases/R0440_Display_DMA_Line_Copy/tests/target/01-R0440_target.log:15`),
  so Lite channels 7–10 are all usable and D1 resolves to **channel 7**
  on the measured board. The ADR could cite this as support.
- **The arithmetic:** 27e6/487 = 55,441.48 pairs/s; a segment is
  4.6175 ms; 7 segments 32.32 ms; 8 segments 36.94 ms; the 16-pair hold
  0.2886 ms; G3-F1 68,241/3,546,895 = 19.2396 ms; `TARGET_FILL` 2,048 at
  the tap rate = 36.95 ms. Every figure in the ADR matches.
- **The code facts:**
  - `boot.S:84` masks all of DAIF, and no vector table is installed, so
    Alternative (E)'s premise holds;
  - `mmu.c:108-123` maps RAM below 0xFE000000 as Normal-WB and the
    peripheral window (including 0xFE007000 and 0xFE204E00) as
    Device-nGnRnE, so no MMU work is owed;
  - the drain, the resampler and the controller are as the ADR
    describes;
  - the hooks sit where it says (`am_fb_rpi4.c:115-156`,
    `uart0.c:107-114`).
- **Figures 14 and 15, opened** (C-6).
- **Alternatives (A), (B), (C), (E) and (F)** are rejected for sound
  reasons. (B) and (C) in particular are argued correctly on R1's
  phenomenology.
- **The model policy** is applied correctly: Gate 0 escalated under
  rule 13 and this review runs on Opus.

# 7. What goes back

- **To Gate 0 (the record):**
  - the citations in B-3 (a), (b) and (d);
  - C-6: F-AD4, R-AD2 (discharged here) and R-AD3, with Figure 14 and
    the boot-2 arithmetic;
  - B-ii's "No disagreement", for the §4.2.1 tension;
  - F-AD9's "no competing mailbox call";
  - store §4.5–§4.6 (B-3 (c)).
- **To Gate 1 (the ADR):**
  - **D4 and D5 re-specified** (B-1, B-2), plus the ADR's own §8.4
    citation (B-3 (a));
  - the D3 bound (C-1);
  - the controller decision (C-2);
  - D6 (C-3), D7 (C-4) and the §16.3 statements (C-5);
  - Alternatives and Amends (C-7), and D8's residuals (C-8).
- **Scope is unchanged.** Nothing here moves the release's boundary.
  **Attempt 2 must be blind.**
- **Gate 3 model:** rule 13, Opus. I do **not** recommend
  `gate-deep-investigation` for the silicon questions in B-1 ((iii) and
  (iv)). The datasheet is the only primary source and further reading
  cannot settle them. The right answer is a protocol whose outcome does
  not depend on them (B-1 steps 2–3, C-7 (H)), plus the target VERIFYs.

# 8. Decisions that are Francesco's at ratification

1. **Depth against latency (C-AD1, a Platform Output convention).**
   - N·S sized to the Amiga-time bound: 32.3 ms protected, +36.9 ms of
     latency, ≈ 74 ms in total. This is the ADR as written.
   - A shallower chain sized to the measured 11.2 ms wall gap, with a
     stated margin.
   - Total latency held near today's ≈ 37 ms, by letting the controller
     count the whole queue (C-2 (a)), which amends ADR-0052 D3.
2. **Recovery from the hold (C-7 (H)).** Is one extra hold lap on
   recovery acceptable — ≤ 0.29 ms, R1-compliant, counted — in exchange
   for no pause and no `NEXTCONBK` register write? Or is pause-and-patch
   kept, with its target VERIFY?
3. **ADR-0052 D3:** amend its observable (C-2 (a)), or re-declare its
   band (C-2 (b)).
4. **Classifications.**
   - B-3 is classed blocking under his 2026-09-06 ruling.
   - C-6 is classed a condition, not blocking: the unopened figures were
     disclosed as a residual (R-AD2), they agree with the prose the
     record already quoted, and no decision in the ADR rests on them.
     A-ii's letter ("must resolve before Gate 2") would support blocking;
     the reclassification is his.
5. **R-AD3:** accept 64 words — two datasheet statements plus the boot-2
   arithmetic — pending the direct VERIFY, and keep 144 µs for the
   fallback as an explicitly conservative rule.

# 9. Recommendation

**Gate 2: FAIL, recommended to Francesco.** Re-draft D3–D8 and the
Alternatives and Amends per B-1, B-2, B-3 and C-1 to C-8. Repair the
Gate 0 record per §7, then run a second blind review. The mechanism
itself — a DMA-Lite channel on DREQ 1, a segment chain ending in a hold,
PoC publication, and the polled fallback — should survive intact.
