# ADR-0048 (R0440) — blind Gate 2 Architecture Review, **attempt 2**

- **Reviewer model:** Opus (`claude-opus-5`), invoked as the
  `gate-architecture-review` subagent under the Gate Model Policy's
  ordinary escalation rule (`CONCURRENT_RELEASE_PROTOCOL.md`, rule 13 —
  Gate 0 found a genuinely new HAL mechanism, a bus-master DMA engine
  driven from the display sink). **No Machine Timing design-phase
  override applies:** that phase closed 2026-08-24 (`CLAUDE.md`, the
  retained override section) and this review sits in the Custom Chipset
  milestone's Platform Output track. No Fable invocation was attempted
  and none was required; this is the subagent's frontmatter default, not
  a fallback, and **nothing is recorded here as a rule-14
  substitution** (rule 14's no-silent-escalation discipline).
  *Settings actually read, not assumed (§7.2):* this repository's
  `.claude/settings.json` carries a `permissions` block and **no model
  pin**; `~/.claude/settings.json` carries `"model":
  "claude-fable-5-1[1m]"` (a session-start default a subagent's
  frontmatter overrides) and **no `effortLevel` key** — so `CLAUDE.md`'s
  statement that the user file "already forces `effortLevel: max`
  globally" remains untrue of the file as it stands. Recorded, as in
  attempt 1, as an observation about `CLAUDE.md`, not a finding against
  this ADR.
- **Date:** 2026-09-07.
- **Mode:** **BLIND — attempt 2.** Worked from the files, re-deriving
  rather than accepting attempt 1 or the author's "each citation
  re-verified" statement. Every quotation below was matched against the
  stored extracts byte-for-byte with a Python matcher (not `grep`: this
  environment's default `grep` is a ugrep wrapper that fails on the
  context-window patterns the protocol's A-iv-quinquies warns about —
  it errored out on every one of my first ten sweeps). Read:
  `docs/adr/0048-display-dma-line-copy.md`, the release document,
  `docs/research_gate0.md`, `specs/dma_line_copy.md`,
  `docs/gate2_review_attempt1.md`, the four files in `docs/sources/`;
  ADR-0044, ADR-0046, ADR-0047, ADR-0008, ADR-0016 C10;
  `CUSTOM_CHIPSET_MILESTONE_STATE.md`;
  `research/Platform_Output_Cost/findings.md`;
  `src/hal/rpi4/am_fb_rpi4.c/.h`, `mmu.c/.h`, `main.c`,
  `src/machine/am_bus.c`, `include/aminds/am_display_sink.h`;
  `docs/guides/GATE0_RESEARCH_PROTOCOL.md`; Manifest §4.5.1, §6.3, §6.4,
  §6.5, §7.2, §7.3, §7.5, §14.2-14.4, §15.6, §16.2-16.3, §21.3, §34.5.
- **Authority:** this is a **recommendation to Francesco**. Gate 2 is
  not passed by this document (Manifest, *Human and AI Collaboration*;
  Roadmap §3). Nothing here authorises the release forward.

---

## VERDICT: **FAIL** — three blocking findings, all of them citation or
sweep artefacts; **no design fault, and attempt 1's design finding is
genuinely fixed**

**Said before the findings, and meant:** attempt 2 is a large
improvement and the mechanism is now right. Attempt 1's B-1 — the one
blocking finding that touched the mechanism — has been fixed correctly
and by the recommended branch, and I re-derived the fix rather than
accepting it (see *What I verified and found correct*, §1: the wait now
buys the transfer a full model line time **plus** one conversion, and
the ping-pong's stated reason is true under the specified sequence).
The 1 GB `ENABLE.PAGE` dependency is decided, checked and given a
fallback; the coherency inference is labelled an inference; the cost
model is honest; the measurement carries a validity criterion, an
acceptance criterion and a "measured, not shipped" branch.
**18 of the 21 attempt-1 findings are fully resolved; 3 are partial;
none is untouched.**

It fails on three things, none of which is the design, and all three of
which are the *same* underlying defect — **the amendments were applied
to the ADR and the specification but not swept through the Gate 0
record, and two new source attributions were introduced in the
process**:

- **B-1** — the ADR's amendment header quotes, inside quotation marks,
  a sentence it attributes to **ADR-0044 D3** which ADR-0044 D3 does not
  contain: the words are `src/hal/rpi4/am_fb_rpi4.h`'s file header. The
  quotation is load-bearing — it names the exact text Gate 3 must
  annotate in place.
- **B-2** — "**§1.2.4's 'uncached' is the VPU L2's**" is wrong twice:
  §1.2.4 contains the word "uncached" **zero times**, and the corpus's
  only uses of it (the ENABLE PAGE/PAGELITE descriptions) apply it to
  **the 0xC000_0000 RAM window this design uses**, not to the VPU L2
  windows. Present in the ADR, in the Gate 0 record's A-v *and* A-i, and
  in the release document. The conclusion drawn is still true; the
  sentence supporting it is not what the source says.
- **B-3** — attempt 1's B-1 and B-2 survive verbatim in
  `research_gate0.md`: F-DM12 still frames the ping-pong as "reused two
  lines later… polls CS.ACTIVE before reuse" (the reading attempt 1
  called wrong), and F-DM10 still calls channels 0-6 "**32-bit
  addressing**" (the phrase attempt 1 found contradicted by the source
  and which D2 has since replaced). An incomplete blast-radius sweep of
  a blocking finding is itself a Family-A defect (`GATE0_RESEARCH_PROTOCOL.md`,
  the R0395/R0414 case, corollary (b)).

All three are text edits. Under Francesco's ruling at ADR-0047's
ratification — *a citation to a source that does not carry the claim is
BLOCKING under §6.4 wherever found, regardless of weight* — I have no
discretion to grade B-1 and B-2 lower, and B-3 is the unswept residue
of two findings already ruled blocking once. The project's own
precedent for this shape is R0439 (`CUSTOM_CHIPSET_MILESTONE_STATE.md`:
"three blind Opus attempts, all FAIL on artefact statements (no design
fault)").

Nine conditions and nine minors follow. Two of the conditions
(**C-1**, **C-5**) are the only items in this review that are not purely
documentary, and each is one line of code plus one sentence.
**The scope (Gate 0) and the specification (Gate 1) need no rollback:
as in attempt 1, I found nothing that should send this release
backward past Gate 2.**

---

# TASK 1 — Resolution audit of the 21 attempt-1 findings

Strict reading: RESOLVED means the fix attempt 1 asked for is present
**and correct**, everywhere the finding reached. PARTIALLY means the
principal artifact was fixed and a named copy of the defect survives.

| # | attempt-1 finding | status | evidence (quotation + line) |
|---|---|---|---|
| **B-1** | ping-pong rationale false; arm invariant unstated | **PARTIALLY** | ADR and spec fully fixed; **the Gate 0 record is not**. ADR D1 step 3: "**Wait for the channel to be idle — the arm's invariant: `CS.ACTIVE == 0` before EVERY `CONBLK_AD` write.**… so this wait is for the PREVIOUS line's transfer" (`0048:87-91`); branch (a) taken and justified: "The wait is immediately before the arm, AFTER the conversion and the clean… That overlap is the second buffer's only reason: with the wait placed before the conversion, one buffer would be exactly as safe and the second would be state without a reason (§7.2)" (`:108-114`). Spec sequence corrected — clean, then `wait_idle`, then `arm` (`dma_line_copy.md:134-141`) — and the comment corrected: "THE ARM'S INVARIANT: the channel idle before every CONBLK_AD write - this waits for the PREVIOUS LINE's transfer (CS.ACTIVE is the channel's, not a buffer's)" (`:138-139`). Reuse safety argued by construction and **re-derived correct** by me (`:149-152`, and §1 below). **Residue:** `research_gate0.md:217-220` F-DM12 still reads "one line's DMA must complete before its staging buffer is reused **two lines later** (ping-pong); the driver polls CS.ACTIVE **before reuse**" — attempt 1's exact defective framing. → **new B-3**. |
| **B-2** | "32-bit addressing" contradicted; PAGE window unrecorded | **PARTIALLY** | Source's words quoted: "**30-bit engines**: the datasheet's own words are 'the 30-bit DMA engines (DMA0-6)'" (`0048:162-163`) — verified at `ch4:439`. PAGE bits and reset: "positioned by `ENABLE.PAGE` (bits 27:24, reset 0)": '( page<<30 \| addr[29:0] )'" (`:163-165`) — both verified (`ch4:439`, RW reset `0x0`). Dependency decided: "**A load-bearing platform dependency, decided rather than assumed:** this release requires PAGE to stay at its reset value 0 and **both the staging buffers and the granted framebuffer to lie below 0x4000_0000**… Gate 3 checks both bounds at init (`base + height × pitch ≤ 0x40000000`, and the staging block's end) and falls back" (`:173-181`); spec implements it (`:82-85`). ENABLE RMW with the quotation: "**`ENABLE` (0x7e007ff0) is written read-modify-write** — its upper bits hold PAGE/PAGELITE and the other channels' enables, and 'Disabling whilst the DMA is operating will be fatal'" (`:182-184`) — verified at `ch4:435`. F-DM15 added (`research:238-249`) and the A-ii row updated (`research:109`). **Residue:** `research:203-207` F-DM10 still reads "the lowest usable bit among 0-6 (full channels: 2D-capable, **32-bit addressing**, the Table 34 CB)". → **new B-3**. |
| **B-3** | A-v claim attributed to a silent source; ARM-side facts unsourced | **PARTIALLY** | A-v is now explicitly an inference: "**The design therefore ASSUMES non-coherence — an inference, not a statement of the source** — and proves it on the board (F-DM11, D4)" (`research:139-141`). The ARM-side ground truth is stated once, in the branch attempt 1 authorised: "the cache-maintenance facts… are the Arm Architecture Reference Manual's (DDI 0487, Manifest §4.3.1 as amended 2026-08-25, cited by `src/hal/rpi4/mmu.c:5-8`); they are not re-swept here — they are used exactly as R0436 used and VERIFIED them on the board" (`research:49-57`), mirrored in the ADR (`0048:32-43`), with the PoC question kept as a D4 VERIFY: "**and that a clean to the PoC is sufficient for this master** — the bands capture is that proof" (`0048:216-217`). **On the protocol question you asked:** "not re-swept here" **is** an acceptable disposition here — the reasoning offered meets §6.4's substance (nothing is guessed; the operations are reused from a *board-verified* frozen release, and the one genuinely open question is routed to a VERIFY rather than asserted), and the protocol is a non-normative guide subordinate to the Manifest. It is acceptable **with one mechanical gap**: A-ii requires *every* source unit to carry a one-line disposition **in the table**, and DDI 0487 appears only in the prose. → **m-8**. **Residue that is not acceptable:** the reworded A-v introduces a *new* mis-attribution ("§1.2.4's 'uncached'…" — §1.2.4 has no such word) → **new B-2**; and `research:59-60` claims "The '3.6 KB stays in L1'… figures are inherited from R0436's verified code", which R0436 cannot carry (it has no staging buffer) → **C-6**. |
| **C-1** | cost model omits the clean-and-drain; projection not derivable | **RESOLVED** | ADR: "Kept: 912 L1-resident stores, three peripheral accesses and one poll per line — **and a per-line `dc cvac` + `dsb sy` that is a synchronous drain of 3,648 bytes to the PoC**, the same byte count the direct draw wrote, whose cost no stored source estimates… but it is a range, and D5's measurement is its arbiter" (`0048:141-151`). F-DM13 rewritten identically (`research:221-231`). Release document: "*Projection, not a claim, and a RANGE:*… whose cost no source estimates" (`R0440:108-112`). Mitigation named as alternative (I) (`0048:150-151`). |
| **C-2** | unbounded completion poll | **RESOLVED** (a new gap opens beside it) | "The wait is **bounded** (an iteration cap sized to several lines' worth of the generic timer); on expiry the sink counts it, drops the line, and switches to the direct-draw fallback (D2) for the rest of the run — a stalled channel must not hang the one target session" (`0048:96-99`); `timeouts` counter (`spec:51`), `wait_idle` returns −1 (`spec:92-97`), fallback routed (`spec:140`). **The expiry policy itself needs one more sentence and one more line of code — see C-1 (new) and C-2 (new).** |
| **C-3** | no error accounting; stale error state never cleared | **RESOLVED** | "the DEBUG error flags cleared once (they are write-1-to-clear and would otherwise report a previous user's error as ours)" (`0048:188-189`); spec names the three bits: "write 1s to READ_ERROR / FIFO_ERROR / READ_LAST_NOT_SET_ERROR — W1C" (`spec:80`) — all three verified W1C at `ch4:180`. "`CS.ERROR` is sampled on this same poll and counted (§4.4: an errored transfer clears ACTIVE, so without the sample a failed line would be invisible)" (`0048:101-103`); `errors` counter (`spec:52`, `:97`). |
| **C-4** | reduced R-PO order drops a control; no validity criterion | **RESOLVED** | "`none`, `+fb` (the DMA sink), `none`, `+fb+audio`, `none`" (`0048:233-234`) — matches the instrument's own interleaving discipline (`main.c:952-956`, and the run order I traced at `:964-974`). "**Validity first (the condition-trigger discipline):** the three `none` controls must be flat and at 125; if they decay or differ, the block is void and re-run, and no case below fires" (`:238-240`). Consistent in the spec (`:181-186`) and the release document (`:65-67`). (One sharpening: **C-4 (new)**, a tolerance.) |
| **C-5** | no "measured, not shipped" branch; at-the-line narrower than ADR-0047 D4 | **RESOLVED** | "**If it is not better, the DMA path is not shipped** — R0439's discipline: the sink keeps the direct draw (the D2 fallback shape), the release is recorded as implemented, measured, not shipped, and the rule below is read on the direct-draw numbers as they stand" (`0048:245-248`). At the line: "the margin is **Francesco's open, recorded decision** (his ruling's third constraint), taken first; **Q-DN-COST's trigger is conditionally met** (ADR-0047 D4 names 'or at the line') and is resolved by that decision" (`:255-258`) — I checked this against ADR-0047 D4 (`0047:442-446`) and it is now faithful. (One sharpening: **C-3 (new)**, which number.) |
| **C-6** | alternatives incomplete, including one the predecessor charged | **RESOLVED** | (H) answered: "**(H) The VideoCore scaling a narrower framebuffer** (ADR-0047 D3's third option)… Answered: not taken; it would amend D5's geometry for a Core 0 saving of zero on this design" (`0048:311-317`). (I) deferred with its trade: "**Considered and DEFERRED, not rejected**… at the price of N × 3.6 KB of staging and N lines of latency… it does not have (C)/(F)'s frame-of-staging problem because N is bounded" (`:318-326`) — and I verified (I)'s 2D arithmetic against `ch4:104` ("2D mode interpret the TXFR_LEN register as YLENGTH number of transfers each of XLENGTH, and add the strides to the address after each transfer"): destination stride `pitch − n×4`, source stride 0 is correct. (J) rejected with the right reason (`:327-330`). |
| **C-7** | hidden coupling through `g_mbox` (§16.3) | **RESOLVED** | "**after the framebuffer allocate's output words have been latched into `am_fb_rpi4_t`**, because the property-message helper has ONE static buffer (`g_mbox`) and a second message would overwrite the geometry the sink reads back from it (§16.3: stated, not left to be discovered)" (`0048:156-159`); spec repeats it as load-bearing (`:66-71`). Verified against the code: `g_mbox` at `am_fb_rpi4.c:78`, the readbacks at `:248-255` and `:298-302`. |
| **C-8** | bound the conversion; 64-byte alignment | **RESOLVED** | Clamp: "clamped to the granted width AND to `AM_FB_RPI4_REQ_WIDTH`, the staging buffers' own size (the boundary header promises no `units` bound; a wider granted mode must not overrun .bss)" (`0048:74-77`); `n = min(line->units, fb->width, AM_FB_RPI4_REQ_WIDTH)` (`spec:129`). Alignment: "each `AM_FB_RPI4_REQ_WIDTH × 4` bytes, **64-byte aligned**" (`:79`), "the CBs are 64-byte aligned too, so no CB or staging buffer shares a cache line with another" (`:85-86`), `__attribute__((aligned(64)))` on the CB type (`spec:43`). |
| **m-1** | inexact "Use" quotations | **RESOLVED** | `research:106`: 'DEST_WIDTH 5 "1 = Use 128-bit destination write width"… SRC_WIDTH 9 "1 = Use 128-bit source read width"' — both verified verbatim (`ch4:98`, `:199`). |
| **m-2** | unchecked character count | **RESOLVED** | "(the stored copy `docs/sources/bcm2711_ch4_dma_controller.txt` is 64,822 bytes, pure ASCII; the 64,722 first written here was the pre-copy scratchpad count and is corrected)" (`research:88`) — I measured the file: 64,822 bytes. |
| **m-3** | alignment never addressed; the allocate's 16 | **RESOLVED** | "**Alignment:** the CB must be 256-bit aligned…; source and destination need no alignment ('The DMA can deal with byte aligned transfers and will minimise bus traffic by buffering and packing misaligned accesses') — the allocate requests 16-byte alignment and rows are `base + vpos × 3648`" (`0048:129-135`) — quotation verified at `ch4:2`, the allocate's `16` at `am_fb_rpi4.c:181`. Also recorded in the A-ii table (`research:114`). |
| **m-4** | completion semantics unrecorded | **RESOLVED** | "**Completion semantics, recorded:** `ACTIVE == 0` means the transfer completed, not that every write has been acknowledged; `WAIT_FOR_OUTSTANDING_WRITES` is left clear — the ARM never reads the framebuffer and successive lines target different rows" (`0048:135-139`). |
| **m-5** | channel-0 FIFO reason uncited | **RESOLVED** | "Lowest-first prefers channel 0 on purpose: 'DMA channel 0 and 15 are fitted with an external 128-bit 8 word read FIFO. This enables efficient memory to memory transfers to be performed' — a mask without bit 0 costs that FIFO (recorded, not a failure)" (`0048:165-169`) — verified verbatim at `ch4:461`; A-ii row added (`research:112`). |
| **m-6** | `TXFR_LEN = 0` unguarded | **RESOLVED** | "a zero length is guarded out — the bus never delivers an empty line, `am_bus.c`'s own `units > 0` guard, and the full-channel table is silent on zero" (`0048:126-128`); `if (n == 0) return;` (`spec:130`); F-DM7 records "The full-channel table is silent on a zero length and the DMA4 table calls it illegal" (`research:191-194`). I verified both halves: the full-channel TXFR_LEN table says only "Transfer Length in bytes."; the DMA4 table adds "A value of 0 is illegal" (`ch4:402`); and `am_bus.c:128-129` reads `&& line.units > 0u`. |
| **m-7** | two unsourced constants (L1 size, 64-byte line) | **PARTIALLY** | The mark was added — "The '3.6 KB stays in L1' and '64-byte line' figures are inherited from R0436's verified code, not from a stored source" (`research:59-60`) — but it is inaccurate for the first figure: R0436 has no staging buffer and made no L1-residency claim; only the 64-byte stride is genuinely in R0436's verified code (`am_fb_rpi4.c:402`, `:418`). → **C-6 (new)**. |
| **m-8** | stall counter's scope | **RESOLVED** | "The stall, timeout and error counters — **reset per run** and printed after the bands field and after each R-PO configuration: expected 0, 0, 0" (`0048:225-226`); `am_dma_rpi4_reset_counters` (`spec:59`), "The counters are reset before and printed after each configuration" (`spec:187-188`). |
| **m-9** | flush contract; `fb == NULL` guard | **RESOLVED** | "**the header's `am_fb_rpi4_flush` contract changes** — a no-op on the DMA path, the fallback's clean otherwise — and says so" (`0048:275-276`); the guard restored: `if (fb == NULL || !fb->ready || line == NULL || line->vpos >= fb->height) return;` (`spec:127`), matching `am_fb_rpi4.c:358-363`. |
| **m-10** | read barrier after the last CS read | **RESOLVED** | "A read barrier (`dsb`) follows the last `CS` read before the next line's RAM stores (datasheet §1.3)" (`0048:100-101`); "After the last `CS` read, `dsb sy` (datasheet §1.3's read barrier) before the caller's next RAM stores" (`spec:97-98`) — §1.3's requirement verified verbatim ("A memory read barrier after the last read of a peripheral", `1.2.4 file`). |

**Tally: 18 RESOLVED, 3 PARTIALLY (B-1, B-2, B-3 — every partial is a
Gate 0 record residue or a new attribution introduced by the fix),
0 NOT RESOLVED.**

---

# TASK 2 — Fresh review of attempt 2

## B — Blocking

### B-1 — The amendment header quotes ADR-0044 D3 words that are not in ADR-0044 D3

**Evidence.** `docs/adr/0048-display-dma-line-copy.md:21-23`:

> **Amends, in place and dated:** **ADR-0044 D3's draw path** — "draws
> each completed Display-Representation line into it" becomes "converts
> each completed line into a staging buffer and a DMA channel copies it
> into the framebuffer"

ADR-0044 D3 does not contain that sentence. I matched it (whitespace-
and markup-normalised, per the protocol's A-iv-ter) against every
candidate file:

| file | "draws each completed Display-Representation line into it" |
|---|---|
| `docs/adr/0044-hal-display-sink.md` | **absent** |
| `src/hal/rpi4/am_fb_rpi4.h` (file header, lines 6-9) | **present** |

ADR-0044 D3's actual sentences are "its `on_line`/`on_frame` callbacks
map the Display Representation into it (D5)" (`0044:119-120`) and, inside
the bolded buffer-policy decision, "**single-buffered — the sink draws
each line directly into the one VideoCore framebuffer as it arrives,
tearing on scan-out, with no swap**" (`0044:124-129`).

**Why blocking.** Two reasons, either sufficient. (i) It is a quotation
attributed to a source that does not carry it — Francesco's ADR-0047 R2
ruling makes that blocking "wherever found, regardless of weight", and
this review would be inconsistent with attempt 1's B-3 if it graded it
lower. (ii) It is *load-bearing*: this line is the instruction Gate 3
and Gate 5 execute when they annotate ADR-0044 in place. An annotation
aimed at a sentence that is not there either fails or lands on the
wrong text, and ADR-0044 is a frozen release's ADR.

**Fix.** Replace the quoted string with ADR-0044 D3's own words and
name the amendment precisely — noting that the sentence to be amended
is *inside* the bolded buffer-policy decision, so the annotation must
say what changes and what does not:

> **ADR-0044 D3's draw path** — "the sink draws each line **directly**
> into the one VideoCore framebuffer **as it arrives**" (`0044:126-127`)
> becomes "the sink converts each line into a staging buffer and a DMA
> channel copies it into the framebuffer"; the *buffer* policy in the
> same sentence — single-buffered, tearing on scan-out, no swap — is
> **unchanged**. `am_fb_rpi4.h`'s file header carries the same clause and
> is amended with it (D6 already lists the header).

See also **C-7**, which is the substantive half of the same sentence.

### B-2 — "§1.2.4's 'uncached'" — the word is not in §1.2.4, and where the corpus does use it, it names the window this design uses

**Evidence.** ADR-0048's ground-truth bullet (`:40-43`):

> "nothing in it states that the legacy DMA masters snoop the ARM
> caches, and **§1.2.4's 'uncached' is the VPU L2's**, so this ADR
> ASSUMES non-coherence"

and the Gate 0 record's A-v (`research:135-138`):

> "§1.2.4's **'uncached'**/'allocating'/'non-allocating' distinctions are
> about the **VPU L2** (the 0x0/0x8 windows), not the ARM's caches"

and A-i's sweep disposition (`research:91`):

> "`L2 cache` (11), **`uncached` (7): §1.2.4's three RAM windows**, the
> PAGE/PAGELITE bits, the DMA4 cache-hint fields — read."

and the release document's Constraints (`R0440:97-99`):

> "(datasheet §1.2.4: 0xC000_0000-0xFFFF_FFFF, the 1 GB **uncached**
> window)"

I counted occurrences in the stored extracts:

| string | `bcm2711_1.2.4_legacy_master_addresses.txt` | `bcm2711_ch4_dma_controller.txt` |
|---|---|---|
| `uncached` | **0** | 6 (all in the ENABLE PAGELITE/PAGE descriptions) |
| `allocating` | 2 (VPU L2, 0x0 / 0x8) | 0 |

§1.2.4's own words are: "Software accessing the VPU L2 cache using the
DMA engines must use legacy addresses starting at 0x0000_0000 (for
allocating cache) or 0x8000_0000 (for non-allocating cache)." It never
writes "uncached". The corpus's only "uncached" is `ch4:439`: "Set the
1G SDRAM ram page that the 30-bit DMA engines (DMA0-6) will access when
addressing the 1G **uncached** range C000_0000->ffff_ffff" — i.e. the
word is applied to **the 0xC000_0000 RAM window this release's transfers
use**, which is the opposite assignment to the one the ADR makes.

**Why blocking.** Same rule as B-1, and this one is worse in kind: it is
the sentence that carries the design's central coherency inference, it
was rewritten *in response to* attempt 1's B-3, and attempt 1's own
wording (`gate2_review_attempt1.md:248`, `:271`) was the source of the
error — so a third document now repeats it. The **conclusion is
unaffected and remains correct** (nothing in the corpus says the legacy
masters snoop the ARM's caches; the conservative assumption is
non-coherence); only the supporting sentence is wrong.

**Fix.** One accurate sentence, used in all four places (ADR ground
truth, A-v, A-i's disposition line, release document Constraints):

> The datasheet is silent on ARM cache maintenance. What it does say
> adjacent to it: §1.2.4 defines the RAM window (0xC000_0000-
> 0xFFFF_FFFF) and, separately, the VPU L2's allocating (0x0) and
> non-allocating (0x8) views; chapter 4's ENABLE PAGE/PAGELITE
> descriptions call the RAM window "the 1G uncached range
> C000_0000->ffff_ffff" — a statement about the **VideoCore's** caches,
> since the VPU L2 is what the 0x0/0x8 windows allocate into. Nothing in
> either passage speaks of the **ARM's** caches at all. The design
> therefore ASSUMES non-coherence with the ARM's caches — an inference,
> not a statement of the source — and proves it on the board (F-DM11, D4).

Note also that `src/hal/rpi4/am_fb_rpi4.c:61-62` already uses the word
the datasheet's way ("0xC0000000 selects the L2-cache-bypassing
('uncached') alias"), so the repository is currently self-inconsistent
on this term; the sweep should reconcile it.

### B-3 — Two attempt-1 blocking findings survive verbatim in the Gate 0 record

**Evidence.** The ADR and the spec were amended; `research_gate0.md` was
amended only where the new findings were *added* (F-DM13, F-DM15, A-v,
the A-ii rows, the byte count), not where the old text repeated the
defect.

1. **Attempt 1's B-1 lives on in F-DM12** (`research:217-220`):
   > "**F-DM12 — Time budget (measured, not assumed)**: one line's DMA
   > must complete before its staging buffer is **reused two lines
   > later** (ping-pong); the driver **polls CS.ACTIVE before reuse** and
   > counts stalls"

   This is the reading attempt 1 ruled wrong ("`CS.ACTIVE` is a property
   of the **channel**, not of a buffer… a poll for `ACTIVE == 0` at the
   top of line N waits for the transfer armed at line N−1 — one line
   ago, not two"), and it is now also inconsistent with the ADR and the
   spec, which both say the wait is before **every** arm and is for the
   **previous line's** transfer. The record is the Gate 0 artifact Gate 2
   checks; leaving the superseded reading in it is exactly the drift the
   §11.1 authority order exists to prevent.

2. **Attempt 1's B-2 lives on in F-DM10** (`research:203-207`):
   > "The driver picks the lowest usable bit among 0-6 (full channels:
   > 2D-capable, **32-bit addressing**, the Table 34 CB)"

   The same three words D2 has now replaced with the source's own
   "30-bit DMA engines (DMA0-6)", and which F-DM15 two findings later
   contradicts within the same document.

**Why blocking.** The blast-radius discipline is this project's own, and
the protocol names it as a completeness (Family A) failure in its own
right: *"a BLAST-RADIUS inventory is itself a completeness problem —
sweep the repository for the affected values in every spelling and
disposition every hit; 'the releases known to have touched it' is this
family's A3 mechanism wearing different clothes"*
(`GATE0_RESEARCH_PROTOCOL.md`, the R0395/R0414 case, corollary (b)).
A finding ruled blocking once and fixed in two of three documents is
not fixed.

**Fix.** Rewrite F-DM12 to the mechanism the ADR now specifies (the
budget is *one* line time plus one conversion, the poll is before every
arm, and the ping-pong exists for the conversion/copy overlap); strike
"32-bit addressing" from F-DM10 in favour of F-DM15's characterisation
and cross-reference it. Then re-sweep `research_gate0.md`,
`R0440_*.md` and `0048-*.md` for every phrase attempt 1 named — I found
these two and B-2's four; treat that as a floor, not a list.

---

## C — Conditions (apply before ratification; none reopens the decision)

### C-1 — The timeout fallback hands the framebuffer back to the ARM while a bus master may still be writing it, and D3's "never again" says otherwise

**Evidence.** D1 step 3: "on expiry the sink counts it, **drops the
line, and switches to the direct-draw fallback (D2) for the rest of the
run**" (`0048:97-99`), implemented as
`if (am_dma_rpi4_wait_idle(&fb->dma) != 0) { fb->dma_path = 0; return; }`
(`spec:140`). D3 states the ownership invariant absolutely: "Once the
channel owns the copy, **the ARM never writes the framebuffer again**"
(`0048:198-199`).

Three things collide. (i) By construction, the wait expires only when
`CS.ACTIVE` is still set — i.e. the fallback is entered **precisely
when a transfer is in flight into the framebuffer**. (ii) Nothing
resets, aborts or disarms that channel; the spec's teardown is silent
and `am_dma_rpi4_t` has no such entry point. (iii) From the next line
onward the ARM writes the framebuffer through the **cached** mapping
while the engine writes it uncached — two masters, one buffer, and no
statement of who wins. The datasheet's §4.4 even names the two licensed
recoveries for a stuck/errored channel: "This allows the operator to
either restart the DMA by clearing the error bit and setting the active
bit, **or to abort the DMA transfer**" (`ch4:462`).

The practical damage is bounded (the in-flight transfer targets the
previous line's row, which the ARM redraws next field), so this is a
condition and not a blocking finding. But an ADR for a **new bus-master
mechanism** must state what happens to the master when the sink stops
trusting it, and D3's absolute sentence is currently false on the very
path D1 introduces.

**Fix.** In D1 step 3 and in `spec:140`: on expiry, **stop the channel
before falling back** — `CS = RESET` (or ABORT), re-poll briefly, then
`dma_path = 0` — and in D3 qualify the invariant: *"the ARM never writes
the framebuffer again **while `dma_path` is 1**; the fallback re-takes
ownership only after the channel has been reset, so the two masters are
never live at once."* One line of code, two sentences.

### C-2 — The bands capture cannot detect a dropped or late line, so D4 item 3 is not the detector D4 implies

**Evidence.** D4 item 3: "The eight-band capture (R0436's stage, through
the DMA path): **pixel-identical to R0436's capture**… A streak means a
coherency step is missing" (`0048:218-222`). But the bands stage draws
the *same static content every field*
(`main.c:693-732`), and the framebuffer is single-buffered and never
cleared. A line dropped by the C-2 timeout path, or a line whose
transfer lands late, is therefore **invisible in the photograph**: the
row still holds the identical pixels the previous field wrote.

This matters because the capture is the release's headline VERIFY and
because you asked exactly the right question about the expiry policy:
the artefact it produces is not a wrong picture, it is *no visible
difference at all*. The genuine detector is D4 item 4's counters
(`timeouts`, `stalls`, `errors` — "expected 0, 0, 0", `:225-226`) and
`lines_dma` (`spec:105`).

**Fix.** State it in D4: *"the bands are static across fields, so a
dropped or late line is invisible in the photograph; the counters and
`lines_dma` (expected: `height`-many armed lines per field, timeouts 0)
are the detector, and the capture is evidence of mapping and coherency,
not of completeness."* Add `lines_dma` to the printed line's expected
value so the number has a target rather than being a bare count.

### C-3 — D5's release acceptance names two comparators and no operator

**Evidence.** "`+fb` with the DMA sink must be **better than the frozen
direct-draw figure** (118 naive / 117 efficient, `findings.md`)"
(`0048:243-245`). Both numbers are real (`findings.md:66`, `:161`,
reproduced at `:217`), but they are two different criteria, and the
sentence does not say which governs, nor by how much, nor what
"better" means for an integer ratio where one unit is one percent.
The consequence is not cosmetic: it decides whether the release ships
(D5's "not shipped" branch, `:245-248`), and this project's own
condition-trigger discipline requires a *pre-declared numeric* go/no-go.

Two further gaps in the same paragraph. (i) The "not shipped" outcome
has no stated *mechanism* — R0439's precedent
(`CUSTOM_CHIPSET_MILESTONE_STATE.md`: "measured, not shipped") is
invoked but not spelled out; "the sink keeps the direct draw (the D2
fallback shape)" is not automatic, because D2's fallback fires only on
*no usable channel or a failed bound*, never on a disappointing
measurement. (ii) `+fb`'s position in the run order changes (it no
longer follows `+hook`), which is licensed only by the flat controls.

**Fix.** Name one comparator and one operator, e.g.: *"`+fb` on the DMA
path must read **≥ 118** and **> 117** — strictly better than the best
direct-draw figure measured under the same method — at identical guest
workload (same steps and CCK as `findings.md:217-218`, or normalised per
CCK); otherwise the DMA path is not shipped."* State the not-shipped
mechanism (the sink's `dma_path` forced to 0 on the release branch, the
driver kept, as R0439 kept its fast path). Add one clause noting that
`+fb`'s new position in the run order is licensed by the validity
criterion.

### C-4 — The validity criterion has no tolerance, and "re-run" costs a whole session

**Evidence.** "the three `none` controls must be flat and at 125; if
they decay or differ, the block is void and re-run" (`0048:238-240`).
Read literally, a single control at 124 voids the block. The R-PO stage
runs once per boot (`main.c:929`), so "re-run" means another boot, and
Francesco's target sessions are the project's scarcest resource.

**Fix.** Declare the tolerance with the criterion: *"flat within ±1 and
none below 124; a spread greater than 1, or any control below 124,
voids the block."* And say what void means operationally: the capture is
still sent, the numbers are recorded as void, and the re-run is a new
session — not a discarded capture.

### C-5 — `am_fb_rpi4_init` runs twice in the shipped image; the DMA init's idempotence is unstated

**Evidence.** Spec 2.2 puts the DMA init inside `am_fb_rpi4_init`
("after the existing allocate/geometry code", `:111-122`). `main.c`
calls `am_fb_rpi4_init(&g_fb)` **twice** in the shipped image: once for
the bands stage (`main.c:613`) and again at the head of the R-PO
measurement stage (`main.c:929`). So the mask query, the `ENABLE`
read-modify-write, `CS.RESET`, the DEBUG clear, the framebuffer
clean-and-invalidate and the CB prefill all run a second time — and the
second `CS.RESET` can land while the bands stage's last armed transfer
is still in flight.

Nothing here is unsafe as far as I can trace it (the second reset
aborts a transfer whose result has already been captured; the
clean-and-invalidate finds no dirty ARM lines; `g_next` and the counters
are reset by the stage). But it is an unstated re-entrancy requirement
on a new bus-master driver, and §7.2 wants it written rather than
discovered.

**Fix.** One sentence in D2 and in spec 2.2: *"`am_fb_rpi4_init` runs
twice in the shipped image (the bands stage and the R-PO stage); the DMA
init is therefore idempotent by construction — the mask query, the
`ENABLE` read-modify-write, `CS.RESET`, the DEBUG clear and the CB
prefill may all repeat, and the second `CS.RESET` aborts any transfer
still in flight from the previous stage, which is intended."*

### C-6 — "3.6 KB stays in L1" is not inherited from R0436's verified code

**Evidence.** `research:59-60`: "The '3.6 KB stays in L1' and '64-byte
line' figures are **inherited from R0436's verified code**, not from a
stored source." The 64-byte stride is indeed in that code
(`am_fb_rpi4.c:402`, `:418`). The L1-residency claim is not: R0436 has no
staging buffer, made no residency claim and verified none. The claim is
used twice in the ADR — "a conversion into a buffer that stays in L1
(3.6 KB)" (`0048:65`) and "the buffer is 3.6 KB and stays cache-resident
across frames" (`0048:81`) — and it is one of the two legs of the
release's whole projection (the other being that the DRAM traffic
leaves Core 0).

This is m-7 half-fixed: the mark was added, but it attributes the figure
to a precedent that cannot carry it. The A72's L1-D size is in the
Cortex-A72 TRM, which is not among §4.3.1's Authorized ground truth and
is not in this release's corpus.

**Fix.** Mark it for what it is: *"the '3.6 KB stays in L1' expectation
rests on the Cortex-A72's L1-D size, which is in neither the stored
corpus nor §4.3.1's Authorized ground truth; it is an engineering
expectation, not a sourced fact, and D5's measurement is its arbiter
(the projection is already declared a range)."* The 64-byte stride keeps
its R0436 attribution, which is correct.

### C-7 — The DMA path changes ADR-0044 D3's "as it arrives", and the field's last line is armed but never awaited

**Evidence.** D3's amended sentence carries two claims, not one:
"directly" (which B-1's fix addresses) and "**as it arrives**"
(`0044:126-127`). Under D1 the framebuffer now lags the model by up to
one line: the transfer armed inside `on_line` for line N−1 is only
*guaranteed* complete at the next line boundary (`0048:87-99`,
`spec:138-141`). At the field wrap, `on_frame` is a no-op
(`0048:206`) and nothing awaits the last armed transfer, so the final
line of a field can land in the framebuffer after the field boundary has
passed.

I judge this immaterial under D3's own ratified policy — single-
buffered, tearing on scan-out, no swap — and I traced no case where it
loses a pixel (the transfer completes microseconds later; the next field
redraws the row). But the ADR claims D3's buffer policy is "unchanged"
while altering the timing half of the same sentence, and a bus master's
latency relative to the presented frame is exactly the kind of fact the
pacing release will need to read here.

**Fix.** One sentence in D1 or D3: *"the framebuffer now lags the model
by up to one line, and the field's last line is armed but not awaited
(`on_frame` stays a no-op); under D3's ratified tear-on-scan-out policy
this is immaterial, and the pacing release — which owns swap — inherits
it as a stated property, not a discovery."*

### C-8 — The below-1 GB / PAGE = 0 dependency needs a live-register row with owner and trigger

**Evidence.** D2 decides the dependency and gives it a boot-time check
and a fallback (`0048:173-181`) — the right engineering. What is missing
is the bookkeeping this project requires of every disclosed residual:
an owner and a concrete reopening trigger in the live register, not just
a paragraph in an ADR. The dependency is on **firmware and
`config.txt`**, which are outside this release's control: a firmware
change that grants a framebuffer above 1 GB silently demotes the sink to
the direct draw and silently invalidates the R-PO comparison.

**Fix.** Add a row to the live register (`CUSTOM_CHIPSET_MILESTONE_STATE.md`
§2) at Gate 5: *"C-PO-DMA1 — the DMA line copy requires `ENABLE.PAGE` = 0
and both the staging block and the granted framebuffer below
0x4000_0000; checked at init, fallback to the direct draw otherwise.
Owner: the Platform Output ADR. Trigger: a firmware/`config.txt` change
that moves the framebuffer above 1 GB, or a Pi model whose grant does."*

### C-9 — `PRIORITY` and `PANIC_PRIORITY` are left at 0 (lowest AXI priority) without a recorded reason

**Evidence.** The arm writes the whole `CS` register — "`CS` ←
`ACTIVE | END`" (`0048:105`; `spec:86-88`) — which sets `PRIORITY`
(19:16) and `PANIC_PRIORITY` (23:20) to 0. The datasheet: "Sets the
priority of normal AXI bus transactions… **Zero is the lowest
priority**" (`ch4:64`). The record notes the fields exist (F-DM5,
`research:105`) and decides nothing about them, and the same is true of
`BURST_LENGTH`, which F-DM6 *does* record as a decision ("left 0 (the
datasheet's default; recorded)", `research:188`).

This is a §7.2 gap with a direct bearing on the release's own risk: the
lowest AXI priority is the setting most likely to make a 3,648-byte
transfer miss its line budget and trip the stall counter, which is the
number D4 item 4 expects to be zero.

**Fix.** One clause in D1's control-block paragraph: *"`PRIORITY` and
`PANIC_PRIORITY` are left at their reset value 0 (the lowest AXI
priority) — the transfer has a full line time plus a conversion to
complete and nothing else contends; if the stall counter is non-zero at
bring-up, raising `PRIORITY` is the first lever, before (I)."*

---

## m — Minors

- **m-1 — two unmarked elisions.** (i) "writing the address of a CB
  structure into the CONBLK_AD register and then setting the ACTIVE bit"
  (`0048:92-94`): the source reads "…into the CONBLK_AD register **(or
  the CB register in the DMA4channels)** and then setting the ACTIVE
  bit" (`ch4:16`). (ii) ADR-0047 D3 is quoted as "the copy is off Core 0
  or halved or both, and the release re-measures…" (`0048:14-16`); the
  source reads "…and **that** the release re-measures…" (`0047:407-408`).
  Both claims are carried; mark the elisions with "…".
- **m-2 — "three peripheral accesses and one poll" double-counts.** The
  per-line peripheral traffic is one `CS` read (the poll), one
  `CONBLK_AD` write and one `CS` write — three accesses *including* the
  poll, not three plus a poll (`0048:143-144`; `research:224-225`). The
  release document has the other half of the discrepancy: "a 57-line
  cache clean and three peripheral register accesses per line", with no
  poll (`R0440:38`). Enumerate them once and use the same enumeration in
  all three places.
- **m-3 — the control block is cleaned twice.** `fb_on_line` cleans it
  ("clean `g_cb[i]` (one 64 B line); dsb sy", `spec:137`) and
  `am_dma_rpi4_arm` cleans it again ("`dc cvac` the 32-byte CB, `dsb
  sy`", `spec:86-87`). Harmless, but name the owner so Gate 3 does not
  keep both.
- **m-4 — the spec contradicts itself on the `CS` write.** The prototype
  comment says "`CS = ACTIVE`" (`spec:56`) while the arm bullet and
  `fb_on_line` say "`CS = ACTIVE | END`" (`spec:87-88`, `:141`). The
  latter is correct — I checked the CS table: `END` is bit 1 W1C ("Set
  when the transfer described by the current Control Block is complete.
  Write 1 to clear", `ch4:71`), `ERROR` is RO, and every other RW field
  in the register (PRIORITY, PANIC_PRIORITY, WFOW, DISDEBUG) has reset
  value 0 and is wanted at 0, so a plain write is right and no
  read-modify-write is owed. Fix the prototype comment.
- **m-5 — §4.4's interrupt, and CS.INT.** "The DMA will clear its active
  flag **and generate an interrupt**" (`ch4:462`) — unconditionally, in
  the error path, whereas CS.INT's own description conditions it on
  INTEN (`ch4:71`). The ADR says "no interrupt" (`0048:124`) on the
  strength of INTEN alone. Guard rather than guess (§6.4): write
  `ACTIVE | END | INT` (both W1C) and record that the DMA IRQ remains
  masked at the interrupt controller (its reset state; unchanged by this
  release, and `mmu.c`/`main.c` wire no DMA IRQ).
- **m-6 — the ADR's date field.** "**Status:** **PROPOSED — attempt 2,
  2026-09-07**" (`:3`) over "**Date:** 2026-09-06" (`:10`). Carry both
  (authored 2026-09-06, amended 2026-09-07) so the ratification note has
  an unambiguous date to attach to.
- **m-7 — the release document's "Expected behaviour" lists three
  configurations** ("the R-PO stage prints `none`, `+fb`, `+fb+audio`",
  `R0440:107-108`) where D5 and the spec both specify five runs. Align
  the wording.
- **m-8 — DDI 0487 has no A-ii disposition row.** The protocol's A-ii
  asks that "Every node that search returned is LISTED in the record
  with a one-line disposition"; DDI 0487 is discussed only in the
  Sources prose (`research:49-60`). Add the row —
  *"DDI 0487 (ARM ARM, §4.3.1 ground truth) — INHERITED, not re-swept:
  `dc cvac`/`dc civac`, PoC and `dsb` used exactly as R0436 used and
  verified them on the board; the open question (is the PoC where this
  master reads?) is D4's VERIFY"* — so the checklist can be run
  mechanically, which is the whole point of the protocol.
- **m-9 — A-i's `uncached` sweep disposition.** `research:91` attributes
  the seven `uncached` hits to "§1.2.4's three RAM windows"; in the
  stored extracts §1.2.4 has none of them and chapter 4's ENABLE
  descriptions have six. Correct the disposition when B-2 is applied
  (and reconcile 7 against the 6 in the stored chapter extract, or say
  where the seventh lives).

---

# What I verified and found correct

## 1. The amended mechanism — re-derived, not accepted

I re-derived attempt 1's B-1 fix from the call structure rather than
reading the ADR's claim. `am_bus.c:125-137` invokes `on_line` once per
line, at `hpos == 0`, guarded by `line.units > 0u`. So the entire
per-line sequence — convert, clean, wait, arm — executes back-to-back at
the line boundary, and the model's 227 colour clocks run *between*
boundaries. Therefore:

- the transfer armed at boundary N has **all of line N's model time
  (227 CCK ≈ 64.0 µs of Amiga time, 51.2 µs of wall time at 1.25×) plus
  the conversion and clean at boundary N+1** to complete before it is
  waited on. D1's claim "the copy gets the model's whole line time plus
  the conversion time to finish" (`:110-111`) is **exactly right**;
- with the wait placed *before* the conversion (attempt 1's branch (b)),
  the transfer would get the line time only — so the second buffer buys
  precisely one conversion's worth of slack, and D1's "That overlap is
  the second buffer's only reason" (`:112`) is **true**, not decorative;
- reuse safety holds by construction: buffer `i` is next converted at
  boundary N+2; its transfer was armed at boundary N and was waited on
  at boundary N+1. The spec's argument (`:149-152`) is correct as
  written;
- and no `CONBLK_AD` write ever occurs with `ACTIVE` set, which is the
  invariant the datasheet's start protocol (`ch4:16`) and its
  paused-only licence to alter a live descriptor (`ch4:16`, `:153`)
  require.

**Attempt 1's one design finding is fully and correctly discharged.**

## 2. Every new quotation, checked individually against the stored extracts

| quotation as it appears in attempt 2 | carried? |
|---|---|
| "at the end of the complete DMA transfer, i.e. after a NEXTCONBK = 0x0000_0000 has been loaded" | **yes**, `ch4:71` (CS.ACTIVE) |
| "writing the address of a CB structure into the CONBLK_AD register and then setting the ACTIVE bit" | **yes**, `ch4:16` — with an unmarked elision (m-1) |
| "when the DMA is paused" | **yes**, `ch4:16` and `ch4:153` |
| "the address will increment by 4, if DEST_WIDTH=0 else by 32" | **yes**, `ch4:103` |
| "The DMA can deal with byte aligned transfers and will minimise bus traffic by buffering and packing misaligned accesses" | **yes**, `ch4:2` |
| "Disabling whilst the DMA is operating will be fatal" | **yes**, `ch4:435` |
| "DMA channel 0 and 15 are fitted with an external 128-bit 8 word read FIFO. This enables efficient memory to memory transfers to be performed" | **yes**, `ch4:461` |
| "( page<<30 \| addr[29:0] )" | **yes**, `ch4:439` |
| "the 30-bit DMA engines (DMA0-6)" | **yes**, `ch4:439` |
| "the 1G uncached range C000_0000->ffff_ffff" | **yes**, `ch4:439` — but see B-2 for where it is mis-assigned |
| DMA4's zero-length statement, "A value of 0 is illegal" | **yes**, `ch4:402`, and it **is** the DMA4 table (the row is followed by `11_NEXT_CB`); the full-channel TXFR_LEN table says only "Transfer Length in bytes." — F-DM7's characterisation is exact |
| "1 = Use 128-bit source read width" / "1 = Use 128-bit destination write width" | **yes**, `ch4:98`, `ch4:199` |
| "Global enable bits for each DMA channel" | **yes**, Table 37's register-map row (`ch4:435`); the ENABLE register's own description says "for each channel" — both spellings exist, the record's is carried |
| READ_ERROR / FIFO_ERROR / READ_LAST_NOT_SET_ERROR are W1C | **yes**, `ch4:180`, all three "can be cleared by writing a 1", type W1C |
| "The DMA will clear its active flag" (§4.4) | **yes**, `ch4:462` — with the "and generate an interrupt" clause the ADR omits (m-5) |
| "Software accessing RAM using the DMA engines must use legacy addresses (between 0xC000_0000 and 0xFFFF_FFFF). This accesses a 1GB window" | **yes**, §1.2.4 |
| "A memory read barrier after the last read of a peripheral" (§1.3) | **yes**, §1.2.4 file, §1.3 |
| tag 0x00060001, length 0, u32 mask, "Bits 0-15: DMA channels 0-15 (0=do not use, 1=usable)", "Caller assumes that the VC has enabled all the usable DMA channels" | **yes**, `firmware_mailbox_property_interface.md:152-164` |
| ADR-0047 D4's "or at the line" and D3's charge | **yes**, `0047:443`, `0047:398-408` |
| `findings.md`'s 125 / 118 / 117 / 117 / 116, two boots | **yes**, `findings.md:64-67`, `:160-162`, `:216-218` |
| **"draws each completed Display-Representation line into it" attributed to ADR-0044 D3** | **NO** → B-1 |
| **"§1.2.4's 'uncached'"** | **NO** → B-2 |

Two mis-attributions in roughly two dozen new citations; every register
offset, bit position, address, tag and reset value in the ADR, the spec
and the record is correct.

## 3. Arithmetic

912 × 4 = 3,648 B/line; 3,648 = 57 × 64 exactly (so the ADR's cache-line
claim holds for a full-width line, and for a 904/908-unit line the clean
loop's last iteration still covers the trailing partial line, since
`dc cvac` acts on the containing line); 3,648 < 65,536, so `XLENGTH`
holds a line and in linear mode `{YLENGTH, XLENGTH}` is simply the
length (`ch4:104`); 912 × 313 × 4 = 1,141,824 ≈ 1.09 MiB/frame, which is
indeed larger than the A72 cluster's 1 MB L2 — the Context's premise
holds, if narrowly; 3,648/32 = 114 exactly for a 912-unit line (a whole
number of 128-bit beats), and a 908-unit line's 3,632 bytes is not, which
the byte-aligned-transfer sentence covers; 227 CCK ≈ 64.0 µs Amiga /
51.2 µs wall at 1.25×; the integer ratio partition is complete and
non-overlapping (≥ 125 closes, 124 is at the line, ≤ 123 opens
Q-DN-COST), which I checked because D5's third case is written "< 1.24×"
and it correctly excludes 124.

## 4. `CS = ACTIVE | END` — correct

END is bit 1, W1C ("Write 1 to clear", `ch4:71`), so writing it clears a
stale end flag; INT is bit 2, W1C, and with INTEN clear it should never
set — except on §4.4's error path, which is m-5's one-word hardening.
ERROR (bit 8) is RO, so the write cannot disturb it. Every remaining RW
field in `CS` has reset value 0 and is wanted at 0, so a whole-register
write is right and no read-modify-write is owed here (unlike `ENABLE`,
where D2 correctly requires one). The one unrecorded consequence is
`PRIORITY`/`PANIC_PRIORITY` — C-9.

## 5. Boundaries — each checked, not assumed

- **§21.3 / §14.3 (No Leakage).** The engine copies the Platform Output
  layer's own conversion of a published Display Representation line. The
  pipeline's arrows are unchanged; nothing about the board reaches the
  model; `src/machine/` is untouched by construction; the sink boundary
  `include/aminds/am_display_sink.h` does not change, and C-DN8's
  borrowed-pointer contract still holds because the conversion copies
  inside the call.
- **§14.4 / ADR-0008.** All new code is `src/hal/rpi4/`; `am_dma_rpi4` is
  one board behind the same interface. D6's bounds (`0048:268-285`) are
  accurate as far as I can check them.
- **§15.6 / §16.2 / §16.3.** Channel, staging buffers and control blocks
  are owned by the sink alone; `sizeof(am_machine_t)` cannot change. The
  one coupling attempt 1 found (`g_mbox`) is now stated; the one I found
  is C-5's double init.
- **ADR-0044.** D3's buffer policy and its three deferrals survive; D5's
  mapping is untouched (`expand_12_to_xrgb8888` reused verbatim,
  `am_fb_rpi4.c:322-340`); D6's bounds discipline holds — with
  `n = min(units, width, REQ_WIDTH)`, `vpos < height` and
  `pitch ≥ width × 4`, every DMA write lands inside the granted
  framebuffer, which for a bus master is *the* load-bearing check. The
  one place the amended D1 **does** reach further than the ADR admits is
  C-7's "as it arrives"; the buffer policy itself is genuinely unchanged.
- **ADR-0046 / ADR-0016 C10 / the memory map.** The audio path is
  register-driven PWM with no DMA channel, so no channel contention and
  R1-R3 untouched. Staging and CBs are static `.bss`. `mmu.c` needs no
  change — I re-verified that the DMA register window at ARM 0xFE007000
  is above `MMU_DEVICE_BASE 0xFE000000` (`mmu.h:42`) and mapped
  Device-nGnRnE (`mmu.c:108-125`).
- **Milestone scope.** Custom Chipset / Platform Output track, Roadmap
  v1.4 §12, Pi 4 only.
- **§7.3 order.** Historical Fidelity untouched (zero model exposure);
  Architectural Correctness served; Maintainability now clean (the
  second buffer has a true reason); Reproducibility served by the
  pre-declared rule, which C-3 and C-4 sharpen; Performance is the
  release's object but correctly last among the constraints; Development
  Convenience does not appear. Attempt 1's one §7.3 watch-point (a
  projection doing argumentative work) is discharged by C-1's fix — the
  projection is now labelled a range with the measurement as arbiter, in
  all three documents.
- **§6.5.** With the ping-pong justified, the change is the smallest
  that delivers the charge. I found no incidental refactoring; the R-PO
  reduction is Francesco's target-configuration rule applied, and only
  the research variants go.
- **§4.5.1 / §34.5.** The real-time consequence is correctly
  Francesco's, the whole VERIFY list is his, and nothing in this release
  attempts or simulates hardware validation.
- **§7.5 — is a new ADR still the right instrument?** Yes, for attempt
  1's three reasons, which I re-checked and endorse; nothing in attempt
  2 weakens them.
- **Gate 3's model.** The release document assigns Gate 3 to Opus under
  rule 13 (`R0440:12-16`, `:149`). I concur and record it explicitly, as
  the Gate Model Policy asks Gate 2 to do: the mechanism is a bus master
  writing the live display, its failure mode is silent, and C-1's
  teardown and C-5's re-entrancy are exactly the kind of detail Gate 3
  must get right.

---

## Recommendation

**Not yet — but closer than the finding count suggests.** I cannot
recommend ADR-0048 to Francesco for ratification in its present text,
because three of its statements attribute to a source words that source
does not carry, and this project has ruled that class blocking wherever
found. **None of the three touches the design.** The mechanism is now
correct, and I say that having re-derived it rather than accepted it.

What must change before Gate 2 can be re-attempted:

1. **B-1** — quote ADR-0044 D3's own sentence in the amendment header,
   and name what in that sentence changes (the draw path) and what does
   not (the buffer policy).
2. **B-2** — replace "§1.2.4's 'uncached'" with what the two documents
   actually say, in all four places it appears.
3. **B-3** — sweep `research_gate0.md` for the residue of attempt 1's
   B-1 (F-DM12) and B-2 (F-DM10), and treat those two as a floor for the
   sweep, not as the list.
4. Apply **C-1…C-9** — of which only C-1 (reset the channel before
   falling back) and, at Gate 3, m-5 (clear `CS.INT` too) are code — and
   **m-1…m-9**.

**Is a third review needed?** My judgement: **not a full third blind
Gate 2**. Every remaining item is a text edit against a stated fix, and
the design question that justified escalation is settled. What I
recommend instead, and would consider sufficient, is a **narrow
verification pass** over the amended text with three mechanical checks,
recordable in a few lines rather than a full review:

- every quoted string in ADR-0048, the release document and
  `research_gate0.md` matched against its named source by a matcher, not
  by eye — including quotations from *other ADRs*, which is where both
  of this attempt's blocking findings live and which neither attempt has
  systematically swept;
- a repository-wide sweep for each phrase named in this review and in
  attempt 1, with every hit dispositioned;
- the four cross-document consistency points (the arm sequence, the
  counters, the R-PO run order, the acceptance number) read side by side
  in ADR, spec and release document.

If that pass is clean, the ADR is ready for Francesco's ratification on
its merits: the decision — a per-line conversion into cache-resident
staging plus a BCM2711 full DMA channel copying it into the
framebuffer — is the correct disposition of ADR-0047 D3 and of C-DN8,
it has zero Historical-Fidelity exposure, and it is now specified
safely.

Gate 2 is not passed by this document. The verdict, the findings and
this recommendation are submitted for Francesco's decision.
