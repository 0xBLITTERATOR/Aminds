# ADR-0056 (R0454) — blind Gate 2 Architecture Review, **attempt 2**

- **Reviewer model:** Opus 5 (`claude-opus-5`), invoked as the
  `gate-architecture-review` subagent on its frontmatter default (`model:
  opus`), under the Gate Model Policy's ordinary escalation rule
  (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rule 13; Gate 0's
  dependency analysis escalated Gates 2–3, `docs/research_gate0.md:672-704`).
  The Machine Timing design-phase override does not apply (closed
  2026-08-24; this is the Historical Boot milestone). I did not attempt
  Fable. This is the subagent's default model, not a fallback, so **there
  is no rule-14 substitution to record.**
  - *Settings as read (§7.2):* this repository's `.claude/settings.json`
    holds a `permissions` block and `additionalDirectories`, with **no model
    key**. The user-level `~/.claude/settings.json` has `"model":
    "claude-fable-5-1[1m]"`, a session-start default that the subagent
    frontmatter overrides, and **no `effortLevel` key**. So neither file
    confirms the effort level. I record that as an observation, not a
    finding.
- **Date:** 2026-09-11.
- **Mode:** **BLIND, attempt 2**, on `main` at `cac07a11`. I read attempt
  1's review (`docs/gate2_review_attempt1.md`) only to check how each of its
  findings was disposed. Everything else was re-derived from the files. No
  commit, no branch switch. Scratch work lived under the session
  scratchpad (`…/scratchpad/r0454_g2b/`) and has been removed.
- **Object:** `docs/adr/0056-audio-dma-delivery.md`, revision 2 (PROPOSED).
- **Authority:** this is **a recommendation to Francesco**. It does not
  pass Gate 2 and authorises nothing forward (Manifest, *Human and AI
  Collaboration*; Roadmap §3). Ratifying ADR-0056 is his decision.

---

## VERDICT: **FAIL** (2 blocking, 9 conditions, 15 minors) — the design is sound. Both blocking findings are citation locators that need a one-line repair each.

**What is right.** Revision 2 fixes the protocol that attempt 1 rejected,
and fixes it the right way:
- per-segment holds make R1 true by construction;
- appends publish first, then link in memory only;
- there is no pause and no `NEXTCONBK` register write, so the §4.2.1
  tension is avoided rather than resolved by a guess;
- segment status derives from the engine's observed position.

**How I checked D4/D5.** I checked them by hand. I also ran an adversarial
executable model (§6.3):
- the engine re-fetches every CB at each transfer start;
- a store is visible to it only after its clean, or at a random earlier
  eviction;
- producer and engine operations are interleaved at random;
- N ∈ {2, 3, 8}, with long producer stalls.

Over 1,200 runs:
- no segment was skipped, repeated or reordered;
- every held pair equalled the last delivered pair;
- no CB or buffer was ever rewritten while the engine could still reach it.

**Nothing below needs a different architecture or a different D4/D5.**

**Why FAIL, then.** Two citations do not carry their claims (B-1). Under
Francesco's 2026-09-06 ruling that is blocking whatever the weight.

**The conditions that matter most.**
- The design's protection is a *steady-state* property. It is reached
  about 4 s after each stage starts, and Kickstart's Copper phase falls
  inside that ramp (C-1).
- The protocol's one silicon premise, that a self-linked CB is re-fetched,
  is not actually tested by the self-test as written (C-2).
- D6's scale-error argument rests on a deadband the controller does not
  have (C-3).
- The recovery lap is audible, but nothing counts it, and its bound is
  understated (C-4).

**Recommended path.** Apply B-1 and C-1…C-9. Then run a **mechanical
verification pass** against this document's stated repairs, as R0440 did
(`releases/R0440_Display_DMA_Line_Copy/docs/gate2_verification_pass.md`),
rather than a third blind review. No repair re-specifies the mechanism.
The choice of path is Francesco's (§8).

---

## 1. What is genuinely new (as revision 2 stands)

Precedent already settles these (R0440/ADR-0048 and R0438–R0453):
- channel selection from the firmware mask, the CB format and legacy bus
  addressing;
- the `ENABLE` read-modify-write and the reset;
- the PoC clean discipline;
- the SPSC ring, R1, the resampler and the wait hooks.

**What is new:**
1. **A continuously running, peripheral-paced bus master** in the HAL. It
   never stops by itself, and the PWM's DREQ sets its pace.
2. **A lock-free protocol against a hardware agent**, in memory only. The
   ARM edits `NEXTCONBK` words of CBs that the engine may fetch at any
   moment. The protocol's correctness rests on two things:
   - the order *publish → DSB → link → clean*;
   - one silicon premise: a CB, a self-linked one included, is loaded from
     memory at the start of every transfer.
3. **Engine-derived state ownership.** A segment's free/queued status is a
   function of the observed `CONBLK_AD` and a per-append `seq`, never of the
   producer's belief.
4. **R1 as a DMA structure.** There are per-segment hold CBs, and the one at
   the tail loops on itself.
5. **The engine's registers become a control input.** The ADR-0052
   controller's observable spans ring + chain, using `TXFR_LEN`.
6. **Two platform registers are written for the first time:** `PACTL_CS`
   bit 23 and `PWM_DMAC`.

## 2. Evaluation against §7.3

1. **Historical Fidelity.**
   - *For:*
     - FIFO starvation disappears for every wait the chain covers,
       including G3-F1, which no polled drain can reach;
     - R1's phenomenology is kept;
     - the latency increase is small (+4.6 ms) and declared;
     - Core 0 stops polling, which serves the realtime-is-fidelity rule.
   - *Against, and not yet stated in the ADR:*
     - a start-up ramp (C-1);
     - uncounted recovery laps, audibly the same as a one-lap underrun (C-4).
2. **Architectural Correctness.**
   - The layering is right. D4/D5 are correct (§6.3).
   - The fallback's detection and ordering are under-specified (C-2, C-5).
3. **Maintainability.**
   - Much better than revision 1: no pause, no register write, one owner of
     segment state.
   - One cost: stale R0444 comments misdescribe the controller that D6
     amends (m-15).
4. **Reproducibility.**
   - The host unit is well scoped.
   - Its memory model and case list need the additions in m-9.
   - The one silicon premise needs a real VERIFY (C-2).
5. **Performance.**
   - Expected neutral to favourable.
   - The R-PO bar is pinned, but not yet comparable across the images R0454
     will actually be measured on (C-6).
6. **Convenience:** not a factor anywhere. Good.

## 3. Boundaries in force

| Boundary | Touched? | Assessment |
|---|---|---|
| §14.2 Layer Responsibility | yes, inside the HAL | Correct: a DMA producer inside the Pi 4 audio device. |
| §14.3 No Leakage | no | No `src/machine` change (ADR:436). R1 stays Platform Output. |
| §14.4 HAL boundaries | yes, one board behind `am_audio_sink.h` | Correct. ADR-0046 R2 (SPSC ring, samples by value, one consumer on Core 0) unaffected. |
| §15.6 State Ownership | HAL analogue | **Resolved** (attempt 1's B-1(v)): segment state derives from the observed engine position (ADR:185-190). |
| §16.2 Component Isolation | yes | A new `am_pwm_dma_rpi4.c`. The name no longer collides with R0440's. Its exported interface (position → segment/hold; free-slot query; append; queued count; remainder; error status) should be named at Gate 3. |
| §16.3 No Hidden Coupling | yes | `g_mbox`: resolved (`main.c` passes the mask; ordering stated). Re-init while live: resolved (ADR:285-294). **New coupling:** R0456 edits the same files and ADR-0052 concurrently (C-8). |

## 4. Does this need a new ADR (§7.5)?

Yes, as written.
- The release introduces a new HAL mechanism.
- It amends ADR-0046 D4 and D5's rule, and ADR-0052 D3's observable.
- It puts Platform Output conventions forward for ratification.

The Amends list is complete, apart from C-8's scope statement.

---

## 5. Attempt-1 disposition

| Attempt 1 | Revision 2 | Status |
|---|---|---|
| **B-1** (i) false premise; (ii) memory-link race; (iii) lost register patch; (iv) §4.2.1 tension; (v) state ownership | D4 re-specified (ADR:179-219): publish, then DSB, then link in both places; no pause, no register write; oldest-first by construction; seq status from the engine. Tension recorded (ADR:93-98). Adversarial host unit (ADR:437-449). | **DISPOSED.** The model in §6.3 confirms it. The register-write VERIFY it asked for is moot. **Its analogue for the premise the design now rests on is weak → C-2.** |
| **B-2** R1 not preserved | Per-segment holds (D2, D5); invariant stated; host assertion; `H_init` = `sample_to_pwm(0)`. | **DISPOSED** (and confirmed by the model). |
| **B-3(a)** §8.4 → §8.5 | ADR:65-70; record sweep 10 annotated. | **DISPOSED** (verified in `sources/bcm2711_ch8_pwm_pp127-132.txt:4`). |
| **B-3(b)** misattributed quotation | Record sweep 14 annotated; ADR:127-129 quotes §4.2.1.3. | **DISPOSED** (`sources/bcm2711_4.2_dreq_table_pp61-62.txt:2`). |
| **B-3(c)** §4.5 not stored | `sources/bcm2711_4.3-4.6_bursts_lite_dma4_pp63-64.txt` stored; README and ADR header corrected. | **DISPOSED.** Extract reproduced byte-exact. **A new page locator error was introduced at ADR:88 → B-1(b).** |
| **B-3(d)** drain-on-push provenance | ADR:386-388 cites the G3-F1 row; row 235 annotated. | **DISPOSED.** |
| **C-1** D3 anchor and time base | D3 restated in wall time, with the conversion and 11,216 µs; `max_producer_gap_us` pre-declared. | **DISPOSED**, but: **steady state only → C-1 (new)**; **a pairing inference presented as a measurement → C-7.** |
| **C-2** controller observable, §21.4, §A.3 | Option (a) taken (D6); Amends 3; Alternative (I); §21.4 and §A.3 quoted (both verified). | **DISPOSED.** **Its argument rests on a nonexistent deadband → C-3**, and **a misattributed 2,048 → B-1(a).** |
| **C-3(a)** GAPO under pauses | No pauses exist now. | **MOOT.** |
| **C-3(b)** GAPO protocol, row 234 | D8's PWM flags; row 234 annotated. | **DISPOSED.** |
| **C-3(c)** FIFO-starvation successor | `fifo_empty_seen`. | **DISPOSED.** |
| **C-3(d)** `underruns` on DMA | `ring_short`. | **DISPOSED.** |
| **C-3(e)** "prime" undefined | Defined (ADR:316-317). | **PARTIAL:** the arm point applies to the PWM flags only; the other counters have no window, and `main` re-arms only the scale stage → C-1(c). |
| **C-3(f)** hold counter | Per episode. | **DISPOSED**, but the recovery lap is excluded "by design" → **C-4.** |
| **C-3(g)** WERR1/BERR, L/R | Item 2; item 7. | **DISPOSED** (GAPO2 and RERR1: C-6(d)). |
| **C-3(h)** R-PO pin | Pinned to R0449 boot 2 (verified: `02-R0449…log:112-136`). | **PARTIAL:** no `none` floor or workload identity; the ±1's provenance is unclear → **C-6(a).** |
| **C-3(i)** `final_fill` | Sampled before any print. | **DISPOSED.** |
| **C-3(j)** R0449 branch | D8.8. | **DISPOSED.** |
| **C-4** self-test, runtime error, pause bound, `DRAIN_EVERY` | D7. | **PARTIAL:** the self-test's OR does not test the re-fetch premise (C-2); detection site and print site unspecified; stop order (C-5). |
| **C-5** mailbox coupling, re-init | D1 (mask from `main.c`, `g_mbox` order); D7 re-init order; `!ready`; boot-check clause. | **DISPOSED** (m-7: once or per stage). |
| **C-6** FIFO 64 words; figures; 144 µs | Record re-disposed; Figure 14 stored (I verified the PNG's RGB byte-identical to the PDF's image XObject 1136); 144 µs kept as conservative. | **DISPOSED in the record and ADR.** **The blast-radius sweep of the erratum was not done → m-1.** |
| **C-7** alternatives, Amends | (G)–(K) added; Amends 3–5. | **DISPOSED** (a missing (L): m-5). |
| **C-8** residual owners/triggers | D9. | **PARTIAL → C-9.** |
| **m-1** 64-byte alignment | D2. | **DISPOSED.** |
| **m-2** TI fields, `DEBUG.LITE` | D1. | **DISPOSED** (reserved-on-Lite wording: m-4). |
| **m-3** "as in R0440 D2" | D1. | **DISPOSED.** |
| **m-4** call sites | Context. | **DISPOSED.** |
| **m-5** pause CS values; §1.3 barriers | Pause values moot. | **PARTIAL:** the §1.3 barrier rule is still unstated → m-3. |
| **m-6** publish before reachable | D4 step 1. | **DISPOSED.** |
| **m-7** `min_fresh` derivation | D8.4. | **DISPOSED** (it assumes f = 6 from the start: C-1). |
| **m-8** transitions | Per episode. | **DISPOSED.** |
| **m-9** release doc 16 words | Annotated. | **DISPOSED.** |
| **m-10** DAIF | D1. | **DISPOSED.** |
| **m-11** last partial segment | D9. | **DISPOSED** (needs owner/trigger: C-9). |
| Attempt 1 §7, record items: B-ii "No disagreement"; F-AD9 "no competing mailbox call" | Not annotated (`research_gate0.md:659`, `:494-497`). | **NOT DISPOSED → m-2.** |

---

## 6. What I verified and how

### 6.1 Sources

- **The PDF.** At the scratchpad path, sha256
  `d6e16ea0…dcdc78`, matching the record. I re-ran the stored extractor:
  244/244 streams, output sha256 `23054b94…` byte-identical.
- **The stored extracts.** Every stored extract line (ch8 ×6, §4.2.1.3 ×2,
  §4.3–4.6 ×2, §5.3 ×2) matches the fresh extraction line-for-line.
- **Figure 14.** I decoded image XObject 1136 (895×558 RGB, FlateDecode)
  from the PDF. It is byte-identical to the stored PNG's pixel data. The
  label reads "64x32 bit fifo".
- **The TOC** gives §4.3, §4.4 and §4.5 on p. 63 and §4.6 on p. 64
  (→ B-1(b)).
- **Opened at the cited text:**
  - §4.2.1.1, Table 45, CS, `CONBLK_AD`, TI, Lite TI (Table 47), Lite
    `TXFR_LEN` (Table 48), Lite `DEBUG` (Table 49), `ENABLE`/`PAGELITE`,
    §4.4 and §4.1 (R0440 extract `:2, :9, :16, :57-81, :92-99, :127-131,
    :153, :184-224, :438`);
  - §4.2.1.3 with its footnote; §4.5–4.6;
  - §8.1, §8.4, §8.5, §8.6 (CTL, STA, DMAC, FIF1);
  - §5.3 GPIO40/41 ALT0;
  - §1.3 (memory ordering);
  - the firmware tag 0x00060001 (R0440 `firmware_mailbox_property_interface.md:151-161`);
  - the board mask 0x000037F5, so the driver would select channel 7
    (`01-R0440_target.log:15`).
- **Every datasheet quotation in the ADR is verbatim** except the two
  locators in B-1.
- **The re-fetch premise (Context, ADR:76-83).** It is carried by the
  letter of three unconditional statements:
  - CBs are "automatically loaded … at the start of a DMA transfer" (`:9`);
  - at the end of each transfer the DMA "will update the CONBLK_AD register
    with the contents of the NEXTCONBK register, fetch a new CB from that
    address, and start the whole procedure once again" (`:16`);
  - `CONBLK_AD`: "will begin its transfer by loading the contents of the
    addressed CB" (`:81`).

  None of them excepts the case where the address equals the current CB's.
  The ADR's inference is therefore sourced, not fabricated. It is also the
  single premise the design's liveness depends on (C-2).
- **Normative text:**
  - ADR-0046 D3–D6, R1/R2 (every quote verified);
  - ADR-0052 D3 and its erratum, D5, A1;
  - ADR-0048 header, D3, D5 and Consequences;
  - ANNEX §A.3 (both quotes verified);
  - Manifest §6.4, §6.5, §7.2, §7.3, §21.4 (quote verified), §24.2, §24.3,
    §28.3.

### 6.2 Code and captures

- **The controller** is a pure proportional law, `err*41/64` clamped at
  ±1311, with no deadband (`am_audio_rpi4.c:443-470`).
  `AM_AUDIO_RPI4_TARGET_FILL` = 2048 is at `am_audio_rpi4.h:69`. The
  `DEADBAND` macro (`:70`) is referenced by no code.
- **The hooks:**
  - `mbox_call` feeds the hook in both spins (`am_fb_rpi4.c:124-156`);
  - `uart0_putc` feeds it in its TX spin (`uart0.c:107-114`);
  - both are installed once, in the R0438 stage (`main.c:964-968`).
- **Stage inits:** `am_audio_rpi4_init` runs per stage (`main.c:952, 1151,
  1200, 1360`).
- **The instrument re-arm** (`g_gapo_armed`) happens in the scale stage
  only on `main` (`main.c:489-497, 1160`) and in R0449's Kickstart stage
  (`release/r0449-kickstart-cold-start:main.c:541`). It does not happen in
  R-PO +pacing.
- **The boot-image check** greps the whole `am_audio_rpi4.c` for `uart0_`
  (`tools/check_rpi4_boot_image.sh:157-166`).
- **Captures:**
  - R0449 boot 1 (`01-…log:130-131`): `max_step_cck=68241` with
    `max_drain_gap_us`=10,131 at t=5 s and 11,216 at t=10 s;
  - R0449 boot 2 (`02-…log:100-136`): `none` 137×4, `+lut+audio` 128,
    capacity 127, overhead 0.02×, steps 26,885,971, cck 134,784,170;
  - R0447 boot 2 (`02-R0447…log:11`): 223,142 / 6,564 = 34.0 pairs per
    refill;
  - the R0447 `rs_step` end values 65,508–65,561 (`05/06/07-R0447…log`).
- **Arithmetic.** Every figure in the ADR checks: 4.6175 ms; 0.2886 ms;
  27.705 ms; 16.73 ms; 41.57 ms / 36.95 ms; 0.25 %; ≈ 41 samples; 3.57 and
  1.83; 18.6 KiB; 36.94 ms for (B); 13.9 ms for (J).

### 6.3 Executable models (scratch, removed; described here so they can be rebuilt)

1. **Protocol model.** Its rules:
   - The objects are the CBs `C_i`/`H_i`/`H_init` and the buffers.
   - Each object has a CPU copy and a DRAM copy. A store sets the CPU copy;
     the DRAM copy follows at `clean`, or earlier at a random eviction.
   - The engine reads DRAM only. Each CB fetch is atomic (one 64-byte
     line). The engine outputs one pair per step. At transfer end it sets
     `CONBLK_AD` ← its loaded `NEXT`, and fetches later.
   - The producer follows D4 literally: one `CONBLK_AD` read; free if
     unassigned or `seq` below the engine's; publish, clean, link `C_tail`
     and `H_tail`, clean.
   - Operations are interleaved at random, with random long stalls,
     N ∈ {2, 3, 8}, S = 4, L ∈ {3, 16}.

   Assertions:
   - output non-decreasing, in steps of 0 or +1 (no skip, no repeat of
     fresh audio, R1);
   - no store to an object reachable from the engine's state, through
     either copy's links.

   Result: **0 violations in 1,200 runs.** The maximum hold output after a
   link became DRAM-visible was **2L pairs** (C-4(b)).
2. **Queue-dynamics model.** Its rules:
   - Governor bursts: the model computes each 20 ms field at capacity c,
     then waits.
   - The engine plays 55,441.5 pairs/s; the tap produces 55,420.23/s.
   - D6's controller runs once per field on the whole queue, with
     `TARGET_FILL` 2,304 and whole-segment refills.

   Result (→ C-1):
   - minimum fresh segments at a call: **3** in [1, 2) s, **5** in
     [2, 4) s, **6** only from ≈ 4 s after stage start, for c = 1.15 and
     1.29 alike;
   - with a prefill (hold `H_init` until the ring holds 2,048), **6** from
     the first append.

These are models of the ADR's own rules and numbers. They are evidence
about the specification, not about silicon.

---

## 7. Findings

### B — Blocking

#### B-1 — Two citations do not carry their claims (§6.4; blocking whatever the weight, Francesco's 2026-09-06 ruling)

**(a) "ADR-0052 D3's 2,048"** (ADR:256-257), and Amends item 3's "Its
`TARGET_FILL` is re-declared" (ADR:29-32).
- **What ADR-0052 D3 actually says.** It declares no target value. Its
  text is "the actual target fill level and controller gain are tuned as
  the D4(d) VERIFY" (ADR-0052:113) and "Target fill level and the
  controller's gain are a bring-up VERIFY (D4)" (:120-121).
- **Where 2,048 lives.** Neither 2,048 nor `TARGET_FILL` appears anywhere
  in ADR-0052. The value is the code constant `AM_AUDIO_RPI4_TARGET_FILL`
  (`am_audio_rpi4.h:69`, R0444's tuned figure). Its only ADR mention is
  ADR-0046:159's annotation ("`final_fill` ≈ 1,918 of 2,048").
- **Repair:**
  - cite the constant, `am_audio_rpi4.h:69`, as the D4(d)-tuned value in
    force;
  - reword Amends 3: ADR-0056 *declares*, for the first time in an ADR,
    `TARGET_FILL` = 2,304 on the whole queue, replacing the code's 2,048 on
    the ring.

**(b) "DMA-Lite (§4.5, p. 64, now stored)"** (ADR:88).
- **Where §4.5 is.** It is on **p. 63**:
  - the TOC reads "4.5. DMA LITE Engines … 63";
  - the stored page carrying §4.3–§4.5 ends with the running footer
    "4.3. AXI Bursts 63" (`sources/bcm2711_4.3-4.6_bursts_lite_dma4_pp63-64.txt:2`).
- **What p. 64 carries.** Only §4.6, "DMA4 Engines" (`:4`), which does not
  carry the quoted "intended for low bandwidth peripheral servicing".
- **Repair:** "§4.5, p. 63".
- **The same class of error in the README.** Its "§4.3 (AXI bursts, end)"
  is inexact: §4.3 begins on p. 63 and is stored entire. Correct it with
  this item (m-12).

### C — Conditions

#### C-1 — The protection D3 promises is a steady-state property, reached ≈ 4 s after each stage starts. Kickstart's Copper phase overlaps the ramp, and the counters have no windows

**Evidence.**
- **What the ADR says.** D3 promises "f ≥ 6 … 27.7 ms" (ADR:169-171). D6
  says "The DMA chain holds 6–7 segments" (ADR:253-255). D8.4 derives
  from f = 6 (ADR:326-328).
- **Why that holds only at convergence.** Each stage starts from an empty
  queue (the re-init, ADR:285-294). The whole queue can grow only through
  the controller's reach: ±2 % of 55,420 ≈ 1,100 samples/s. After that it
  approaches the target with the proportional law's time constant: ≈ 1 /
  (1,109 × 41/64 / 65,536) ≈ 92 fields ≈ 1.8 s.
- **What the model shows** (§6.3 (2)):
  - f = 3 in the first two seconds, which protects 13.9 ms and does not
    cover G3-F1's 19.24 ms bound at v = 1.0;
  - f = 5 in [2, 4) s, which protects 23.1 ms;
  - f = 6 only from ≈ 4 s.
- **Where Kickstart falls.** Its Copper phase is "≈ 2–7 s after reset"
  (`HISTORICAL_BOOT_MILESTONE_STATE.md:235`), largely inside the ramp. The
  measured 11.2 ms gap would still be covered (f = 5 → 2.6 segments
  left). The ADR's stated bound is not.
- **Start-up holds.** Whole-segment granularity also gives one or two
  short R1 holds just after the first fresh pair. The polled path had
  none: `underruns=0` on every LISTEN capture.
- **No counter windows.**
  - The prime (ADR:315-317) applies only to the PWM flags.
  - `dma_hold_episodes` counts `H_init` itself: the first call finds the
    engine in `H_tail` = `H_init`, self-linked. So item 2 fails by
    construction unless its window starts after the prime.
  - `main` re-arms the instruments only in the scale stage (`main.c:1160`),
    not in R-PO +pacing.

**Repair.**
1. **Adopt a prefill rule** (recommended). The first link out of `H_init`
   is made only once the ring holds `TARGET_FILL` − one segment (≈ 37 ms of
   held `sample_to_pwm(0)` at each stage start, a Platform Output choice).
   The model then gives f ≥ 6 from the first append. Alternatively, keep
   no prefill, disclose the ramp in C-AD1, and re-derive D3 and D8.4 for
   f = 3 and f = 5.
2. **State every counter's window.** It is "after the prime", reset per
   stage, with the prime re-armed in all three reading stages. Record this
   as a Gate 3 obligation for R-PO +pacing.
3. **Add a start-up case to the host unit.**

#### C-2 — The design's one silicon premise is not actually tested, and its failure would be invisible to the counters

**Evidence.**
- **The premise.** D4's liveness depends entirely on a self-linked hold
  being re-fetched from memory. That is sourced (§6.1), but it is exactly
  where silicon could surprise.
- **The self-test does not test it.** D7's self-test passes on "`CONBLK_AD`
  leaving `H_init`, **or** `TXFR_LEN` changing" (ADR:268-270). If the
  re-fetch premise failed, the engine would loop `H_init` with `TXFR_LEN`
  cycling. The self-test would pass and the chain would never play.
- **The counters would not see it either.**
  - `dma_hold_episodes` counts only a hold "with `H_tail`'s link still
    self" (ADR:299-300), and here the link would already be made.
  - `min_fresh_segments` would read 7. `fifo_empty_seen` would read 0.
  - Only `rs_step` saturation (item 5) and the ear would show it.
- **A false fallback is possible.** A two-point `TXFR_LEN` comparison can
  coincide: there are 32 word positions per lap, so ≈ 1/32 of stage starts
  when no append has happened yet.
- **10 ms carries no stated reason** (§7.2).

**Repair.**
1. **A two-stage self-test.**
   - *Pacing:* at arming, a bounded wait that sees ≥ 2 distinct `TXFR_LEN`
     values.
   - *Re-fetch:* after the first link's clean, `CONBLK_AD` must leave
     `H_init` within a stated bound, e.g. ≥ 3 laps (0.87 ms). This is
     required, not an alternative.
   - State the bound's reason.
2. **A runtime progress watchdog.** It trips on either:
   - the engine observed in a hold whose in-memory link is *not* self for
     longer than two laps;
   - `CONBLK_AD` and `TXFR_LEN` unchanged across calls spanning more than a
     stated time.

   Either is counted (`dma_stalls`) and triggers the fallback. This also
   gives C-5(a) its detection site.
3. **Name the premise as a target VERIFY** in D8. The self-test's print is
   its reading. It gets a live-register row until the first session
   discharges it.

#### C-3 — D6's scale-error argument rests on a deadband the controller does not have

**Evidence.**
- **The ADR's claim.** The scale error "is at most ≈ 40 samples, inside
  the controller's 256-sample deadband" (ADR:244-246).
- **The controller has no deadband.** It is the pure proportional law the
  same decision cites as unchanged, `err × 41 / 64` (ADR:262-263;
  `am_audio_rpi4.c:462-463`). The `DEADBAND` macro and its prose
  (`am_audio_rpi4.h:61-70, 106, 215`; `am_audio_rpi4.c:420-424`) are
  residue of R0444's drop/duplicate law. R0447 retired that law (the
  ADR-0052 D3 erratum), and no code references the macro.
- **The conclusion survives, for a different reason:**
  - at the measured steady-state step (65,508–65,561) the error is about 1
    sample;
  - at the ±2 % clamp it is ≤ 41 samples;
  - either way it is a quasi-static offset that shifts the equilibrium and
    changes the loop gain by < 2 %;
  - it cannot oscillate, because `rs_step` changes once per field.

**Repair.**
1. Replace the argument with the one above.
2. **Specify the observable's read protocol.** The controller reads
   `CONBLK_AD`, then `TXFR_LEN`, then `CONBLK_AD` again, and retries on a
   change. It computes the queued count from its own read, not from the
   producer's last bookkeeping. Otherwise a segment boundary crossed
   between the two reads adds a one-field 256-sample spike: the very
   modulation D6 removes.

**Classification:** a condition, not blocking. The sentence cites no
document; its only carrier is a stale code comment. It is a false premise
under a true conclusion. Francesco may reclassify it (§8).

#### C-4 — The recovery lap is an uncounted audible hold, and its bound is understated

**(a) Nothing counts it.**
- **Evidence.** D8 excludes the recovery lap from `dma_hold_episodes`: it
  is "by design, and it is not an underrun" (ADR:302-303). Audibly it is
  a 16-pair R1 hold inserted into fresh audio, the same event as a one-lap
  underrun.
- **What the annex requires.** ANNEX §A.3: "every adjustment and every
  underrun is counted and reported".
- **Where the reading misses it.** On the scale and R-PO stages the
  reading cannot see it: item 4 (`min_fresh_segments`) applies only
  "through [the Copper] phase" (ADR:326).
- **Repair:**
  - count `dma_late_links`: appends whose tail was the engine's current CB
    or hold at that call's `CONBLK_AD` read;
  - define `min_fresh_segments` as the pre-append count;
  - read `dma_late_links` = 0 and `min_fresh_segments` ≥ 1 after the prime
    on all three stages.

**(b) The bound.**
- **The ADR's claim.** "At most one extra hold lap (0.29 ms) per recovery"
  (ADR:217-219). Decision 2 (ADR:378-379) asks Francesco to ratify exactly
  that.
- **What actually happens.** From the moment the link is DRAM-visible, the
  engine may still play the remainder of the lap it loaded with the
  self-link, plus one full lap. That is up to **2 × 16 pairs, ≈ 0.58 ms**.
  - The model's maximum was exactly 2L.
  - ADR:204-209's narrative has the engine "re-fetch `H_tail` … and find
    `C_k`". In fact, after that re-fetch it plays `H_tail` once more before
    `C_k`.
- **Repair:**
  - restate the bullets and decision 2 as "≤ 0.58 ms of R1 hold after fresh
    audio is linked, per recovery";
  - the host unit asserts that bound.

#### C-5 — D7's error path: detection site, print site, stop order, disclosure

- **(a) Detection site.** A runtime `CS.ERROR` is "counted and the channel
  reset" (ADR:276-278), but D8 samples `CS.ERROR` only "at each status
  line" (ADR:310-311).
  - §4.4 clears `ACTIVE`, so the engine stops.
  - The producer then sees no progress and frees nothing. There is silence
    for up to a status interval (1 s).
  - Repair: check at each call, or through C-2's watchdog.
- **(b) Print site.** "It prints `audio: polled …`" (ADR:272-274), and D1
  says "it prints the channel". The boot-image check fails any `uart0_`
  reference in `am_audio_rpi4.c` (`tools/check_rpi4_boot_image.sh:157-166`),
  and a print inside the producer would recurse through the UART hook.
  - The driver should record a status, and `main.c` prints it.
  - Extend the no-`uart0_`/no-mailbox check to `am_pwm_dma_rpi4.c`.
  - "`H_init` self-linked at arming" (ADR:345-346) cannot be checked by a
    static image check. Move it to the host unit.
- **(c) Stop order.** The ADR's order is reset, then `ENAB` = 0, then
  `CLRF` (ADR:271, 288-290). The datasheet does not say what `CS.RESET`
  does to an in-flight write. A word landing after `CLRF` would shift the
  channel alternation for the rest of the run ("channel 1 will transmit
  words A C E G …", §8.6 FIF1).
  - Specify instead: `PWM_DMAC.ENAB` = 0, then a bounded wait for
    `DEBUG.OUTSTANDING_WRITES` = 0 (Table 49), then `CS.RESET`, then
    `CLRF`.
  - Keep init's `pwm_delay` spacing between PWM register writes
    (`am_audio_rpi4.c:148-163`, the BERR precedent), with `PWM_CTL` written
    as init writes it.
- **(d) Disclose what a fallback costs:**
  - a runtime fallback discards up to 36.9 ms of queued audio;
  - the polled hold's `last` must be the producer's last delivered pair.

#### C-6 — D8's reading: baseline comparability and missing instruments

**(a) The R-PO baseline.** The bars (ADR:332-336) are absolute:
`+lut+audio` ≥ 127 against boot 2's 128.
- **The image will differ from boot 2's.** R0454 integrates after R0449
  (release document `:163-165`), and in practice after R0456 too (C-8). So
  it is measured on an image that is not boot 2's.
- **Layout alone can move `none`** (R0452's precedent).
- **The precedent had a floor.** ADR-0048 D5, cited for the tolerance,
  required controls "flat within ±1 **and none below 124**"
  (ADR-0048:316). ADR-0056 imports only the flatness.
- **The ±1 is not ADR-0048 D5's.** Its ±1 is the controls' flatness;
  ADR-0048 D5's own bar was strict ("≥ 118 — strictly better than 117").
- **Repair:**
  - add validity conditions: `none` ≥ 136, and identical workload
    (`steps=26885971 cck=134784170`, as boot 2 printed). Otherwise re-pin
    to the latest frozen reading on R0454's own base, or state the bar as
    a delta against the same image's `none`;
  - state the ±1's derivation explicitly;
  - add ADR-0052 D5's second bar, overhead ≤ 0.03×, which "ADR-0052 D5's
    bars" implies.

**(b) The threshold semantics.** D1 says the DREQ/PANIC threshold
semantics are unstated "and D8 records it" (ADR:135-136). No D8 item does.
- Add `fifo_full_seen`: `FULL1` from the `PWM_STA` sample each call already
  takes. At no extra cost it discriminates level semantics (FIFO kept near
  7 words) from free-space semantics (kept near full).
- Fold R-AD3's `EMPT1` timing VERIFY into the same session. That follows
  Francesco's rule that target sessions are the scarcest resource.

**(c) Item 5 needs instruments.**
- "Inside the R0447 band after the prime" needs a `rs_step` min/max after
  the prime. Today only the end value is printed.
- "`ring_short` stable" needs a definition, e.g. "does not increase after
  the prime".

**(d) Item 2** reads GAPO1, WERR1 and BERR. Add GAPO2 and RERR1, since the
two channels share the FIFO, or say why they are left out.

**(e) The failure branch** covers only items 2–6 (ADR:342-343). State the
disposition for items 1, 7 and 8. Also distinguish "sends the release
back" (re-design) from "the DMA path does not ship" (ADR-0048 D5's
branch).

#### C-7 — G3-F1's wall time: a pairing inference presented as a measurement

**Evidence.** ADR:59-61 says "On the target it took **11,216 µs** of wall
time (… `max_step_cck=68241`, `max_drain_gap_us=11216`), the model running
at ≈ 1.7× inside it". ADR:175 says "11.2 ms as measured". Row 235 says the
same.
- **Two independent watermarks.** The capture carries both values, but not
  that they belong to one event.
- **The t=5 s line argues against the pairing.** There `max_step_cck` was
  already 68,241 while `max_drain_gap_us` was 10,131 (`01-R0449…log:130`).
  The 11,216 µs gap appeared later (`:131`), from a step no longer than
  68,241 CCK.
- **The design is unaffected.** It rests on the 19.24 ms bound at v = 1.0
  and on the measured gap, both correct.
- **Where the inference came from.** Attempt 1's C-1 introduced it, in
  those words. Revision 2 adopted it.

**Repair:** "the longest core wait measured in that phase was 11,216 µs;
the longest step was 68,241 CCK; v ≈ 1.7 if they are the same event (not
shown)". Correct row 235 the same way.

**Classification:** a condition. The cited values are carried verbatim;
the unmarked part is the inference. Francesco may reclassify it (§8).

#### C-8 — Scope and integration statements (the release document, Gate 0's artefact)

- **(a) R0456 overlaps.** It is open (ADR-0052 A1) and edits:
  - `am_fb_rpi4.c` (`flip`, and a whole-allocation clear in `init`);
  - the governor path in `main.c`;
  - ADR-0052.

  R0454 adds `am_fb_rpi4_query_dma_mask`, changes the controller in the
  same path, and amends ADR-0052 D3. The integration order ("after R0449
  and R0451", `R0454…md:163-165`) must name R0456 and state C-6(a)'s
  consequence. A1.1 also relies on the fb wait hook feeding "the audio
  drain" during the clean. On the DMA path that becomes the producer; say
  so.
- **(b) §28.3.** The ADR-0052 D3 observable and `TARGET_FILL` change is a
  change to validated Platform Output behaviour, bundled into R0454.
  - It is inseparable from the objective: without it, Alternative (I)'s
    modulation ships.
  - Under Francesco's standing §28.3 instruction the bundling should still
    be a *stated* decision. List it in the release document's Scope IN,
    which today names only the ADR-0046 amendments and says the ADR-0052
    control loop "stays", `:141-145`. Put it in his decisions (§8).
- **(c) The state file is stale for R0454.** Its current position says
  "Gate 2 attempt 1 … is to be relaunched" (`HISTORICAL_BOOT_MILESTONE_STATE.md:67-69`).
  The ledger row says "Gate 0 IN PROGRESS" (`:315`).

#### C-9 — Residuals without a trigger or with generic owners (the live-register rule)

- **Missing trigger.** "Longer waits than D3's interval" has an owner but
  no trigger (ADR:367-369). Suggested: `dma_hold_episodes` or
  `dma_late_links` > 0 after the prime on any paced run, or
  `max_producer_gap_us` > 23 ms.
- **Missing owner and trigger.** "The last partial segment" has neither
  (ADR:372-373).
- **Generic owners and triggers.** "R0454's successor" and "any session
  with spare time" (ADR:359-366) name no event. Name one:
  - R-AD3 → R0454's own Gate 4 session (C-6(b));
  - the threshold semantics → the first session with `fifo_full_seen`, or
    `fifo_empty_seen` > 0.
- **No entry at all:**
  - C-2's re-fetch VERIFY;
  - C-1's ramp or prefill (if disclosed rather than removed);
  - C-4's lap bound;
  - §A.3's audio latency row (m-10).

### m — Minors

- **m-1 Blast radius of the FIFO-depth erratum** (Francesco's sweep rule).
  The 16-word / 144 µs / 8-pair statement survives as fact in:
  - `guest.c:297-301, 599`;
  - `main.c:510, 958, 1141`;
  - `am_audio_rpi4.h:132-133`;
  - `am_fb_rpi4.h:119`;
  - `CUSTOM_CHIPSET_MILESTONE_STATE.md:705`, closed history.

  Disposition every hit:
  - Gate 3 corrects the ones in files it touches (all four source files
    are in its list);
  - the closed file is annotated, or left with a stated reason.
- **m-2** Attempt 1 §7's two record items were not applied:
  - B-ii's "No disagreement between sources on any decided point"
    (`research_gate0.md:659`) should point to the §4.2.1 tension that ADR
    Context records;
  - F-AD9's "no competing mailbox call … the ordering constraint does not
    bind" (`:494-497`) should point to D1's ordering.
- **m-3 The §1.3 barrier rule.** State a `dsb` at the producer's entry and
  exit. It reads the DMA block and the PWM, and it runs inside UART and
  mailbox polls ("A memory write barrier before the first write to a
  peripheral … A memory read barrier after the last read").
- **m-4 Lite TI fields and `TXFR_LEN`.**
  - `TDMODE`, `DEST_IGNORE`, `SRC_IGNORE` and `NO_WIDE_BURSTS` are
    *reserved* on Lite (Table 47: bits 31:26, 11, 7 and 2:1). Write
    "reserved on Lite, written 0".
  - Cite Table 48 (Lite `TXFR_LEN`, "Updated by the DMA engine as the
    transfer progresses") beside ADR:85-87's full-channel quote. The chosen
    channel is Lite.
- **m-5 Missing alternative (L): the PWM's own repeat-last (`RPTL`).** It
  is excluded by §8.6: "sharing channels must have their RPTL i bit set to
  zero" (`sources/bcm2711_ch8_pwm_pp127-132.txt:12`). One line.
- **m-6 A cost inconsistency.** D7 says "when nothing is free it costs one
  `CONBLK_AD` read" (ADR:282-283; Consequences :425-426). But D8 samples
  `PWM_STA` at every call (:306) and reads the timer.
- **m-7 Unstated choices in D1/D7:**
  - whether the mask query runs once per boot or per stage;
  - whether a fallback is sticky across the four stage inits.
- **m-8 The FIFO's latency share.** "The FIFO's 64 words add ≈ 0.6 ms in
  both" (ADR:257-258). On the DMA path the level depends on the unknown
  threshold semantics (≈ 0.06–0.6 ms). Write "at most".
- **m-9 The host unit's memory model.**
  - State that a store becomes engine-visible only at its clean or at an
    earlier random eviction.
  - Add cases: start-up/prefill; a refill batch longer than one lap;
    N = 2 wrap-around, with a reachability assertion on every store;
    runtime error and stall.
  - Assert C-4(b)'s bound.
- **m-10 §A.3's latency-table row.** §A.3 also says "buffer depth is a
  declared figure in the latency budget's per-stage table".
  `ANNEX_Latency_Budget_Platform_Output.md` has no audio row. That debt
  predates ADR-0052; give it an owner and trigger. State the A/V offset
  that ≈ 41.6 ms implies against the video path (§21.4's
  "relationship").
- **m-11** The release document (`:26-35`) still lists revision 1's
  decisions (register patch while paused; 36.9 ms fresh depth) without a
  "superseded" mark.
- **m-12 `sources/README.md`.**
  - A blank line splits the table.
  - "§4.3 (AXI bursts, end)" → "§4.3–§4.5 (p. 63), §4.6 (p. 64)".
- **m-13 Unstated starting cases in D4:**
  - the first append from `H_init` links `H_init` only, since there is no
    `C_tail`;
  - initially every slot is "unassigned = free".
- **m-14 An unknown `CONBLK_AD`.** State what the producer does with a
  value outside the known set (0 after a stop, or an unexpected alias):
  count it as an error, then fall back.
- **m-15 Stale controller prose.** D6 edits `am_audio_rpi4_elastic_field`.
  Correct the prose that misdescribes it (`am_audio_rpi4.h:61-70, 106,
  215`; `.c:420-424`) in the same pass (§7.2). This is in scope, not
  incidental refactoring.

---

## 8. Decisions that are Francesco's

1. **Ratification items (D9), with the corrections above.**
   - The ADR-0052 D3 amendment: `TARGET_FILL` 2,304 on the whole queue,
     ≈ 41.6 ms.
   - The recovery cost, stated correctly: **≤ 0.58 ms** of R1 hold per
     recovery, not 0.29 (C-4(b)).
   - C-AD1's geometry.
   - R-AD3.
2. **The start-up rule (C-1).**
   - Either a prefill: ≈ 37 ms of held mid-level at each stage start in
     exchange for full protection from the first fresh pair, which I
     recommend;
   - or no prefill, with a disclosed ≈ 4 s ramp of reduced protection that
     overlaps Kickstart's Copper phase.
3. **§28.3 (C-8(b)).** Is the ADR-0052 D3 amendment inside R0454's objective
   (my reading: inseparable from it), or its own release?
4. **Classifications.**
   - B-1(b) is a page locator. I class it blocking under his ruling.
   - C-3 (an uncited false premise with a true conclusion) and C-7 (an
     unmarked inference over verbatim values) I class as conditions.
     Either may be reclassified.
5. **The path after repairs.** A mechanical verification pass against §7,
   as R0440 did, or a third blind review. I recommend the former: no
   finding touches D1–D5's mechanism, and D4/D5 survived an adversarial
   model.

## 9. Gate 3 and what goes back

- **To Gate 0 (the record):**
  - m-2;
  - the release document per C-8 and m-11;
  - the state file per C-8(c);
  - the README per m-12.
- **To Gate 1 (the ADR):**
  - B-1;
  - C-1 to C-7, and C-9;
  - the minors m-3 to m-10 and m-13 to m-15.
- **Gate 3 model:** Opus under rule 13, as Gate 0 decided. I do **not**
  recommend `gate-deep-investigation`. The one open silicon question (C-2)
  cannot be settled by further reading of the only primary source. It is a
  target VERIFY, and the self-test becomes its reading.

**Recommendation to Francesco: Gate 2 FAIL (2 blocking, both citation
locators).** The mechanism and the D4/D5 protocol are endorsed. Apply B-1
and the conditions, then close Gate 2 by a mechanical verification pass.
