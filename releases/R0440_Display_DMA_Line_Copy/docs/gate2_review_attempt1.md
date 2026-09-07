# ADR-0048 (R0440) — blind Gate 2 Architecture Review, **attempt 1**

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
  substitution**.
  *Settings actually read, not assumed (§7.2):* this repository's
  `.claude/settings.json` carries a `permissions` block and **no model
  pin**; `~/.claude/settings.json` carries `"model":
  "claude-fable-5-1[1m]"` (a session-start default a subagent's
  frontmatter overrides) and **no `effortLevel` key** — so `CLAUDE.md`'s
  statement that the user file "already forces `effortLevel: max`
  globally" remains untrue of the file as it stands. Recorded as an
  observation, not a finding against this ADR.
- **Date:** 2026-09-06.
- **Mode:** **BLIND — attempt 1.** Worked from the files, re-deriving
  rather than accepting: `docs/adr/0048-display-dma-line-copy.md`, the
  release document, `docs/research_gate0.md`, `specs/dma_line_copy.md`,
  and the three stored sources in `docs/sources/` (every offset, bit,
  address, tag and quotation below was checked against them
  individually); ADR-0044, ADR-0046, ADR-0047, ADR-0008, ADR-0016;
  `CUSTOM_CHIPSET_MILESTONE_STATE.md` (C-DN8's amended trigger, the
  RTF-3 row, the R0439 precedent); `research/Platform_Output_Cost/findings.md`;
  `src/hal/rpi4/am_fb_rpi4.c/.h`, `mmu.c/.h`, `main.c`,
  `am_audio_rpi4.c`, `CMakeLists.txt`, `tools/check_rpi4_driver_syntax.sh`,
  `include/aminds/am_display_sink.h`, `include/aminds/am_chipset.h`,
  `src/machine/am_bus.c`, `src/hal/rpi4/config.txt`; Manifest §4.5.1,
  §6.3, §6.4, §6.5, §7.2, §7.3, §7.5, §14.2-14.4, §15.6, §16.2-16.3,
  §21.3, §34.5; Roadmap v1.4 §12; the Gate 0 research protocol.
- **Authority:** this is a **recommendation to Francesco**. Gate 2 is
  not passed by this document (Manifest, *Human and AI Collaboration*;
  Roadmap §3). Nothing here authorises the release forward.

---

## VERDICT: **FAIL** — three blocking findings, all correctable without
redesigning the mechanism

**The decision itself is right, and I say so before the findings.** A
per-line conversion into cache-resident staging plus a BCM2711 full DMA
channel copying that line into the framebuffer is the correct
disposition of ADR-0047 D3 and of C-DN8: it is entirely inside the
Platform Output layer, it touches no model state, it preserves §21.3's
pipeline (the engine copies the model's *output*, downstream of the
Display Representation — it bypasses nothing), it keeps ADR-0044 D3's
buffer policy and D5's mapping intact, it keeps ADR-0008's confinement
(`src/hal/rpi4/` only; `am_display_sink.h` untouched), it obeys
ADR-0016 C10 (static .bss, no heap), and it needs no memory-map change
(verified: the DMA register window at ARM 0xFE007000 already falls above
`MMU_DEVICE_BASE 0xFE000000` and is mapped Device-nGnRnE —
`src/hal/rpi4/mmu.h:42`, `mmu.c:118-125`). The channel driver is the
right shape and the right size, and a new ADR is the right instrument
(see G below).

It fails on three things, none of which is the mechanism:

- **B-1** — D1's stated reason for the ping-pong is false under D1's own
  sequence, and the one invariant that keeps a bus master from
  corrupting the live framebuffer (`CS.ACTIVE == 0` before **every**
  `CONBLK_AD` write) is never stated. The spec's own comment misreads
  `CS.ACTIVE` as buffer-scoped when it is channel-scoped. As written,
  the ADR licenses an unsafe implementation of itself.
- **B-2** — "32-bit addressing" for channels 0-6 is **contradicted by
  the cited source**, which calls them "the 30-bit DMA engines
  (DMA0-6)" reaching RAM only through a 1 GB window positioned by
  `ENABLE.PAGE`. The design silently depends on PAGE = 0 and on both
  staging and framebuffer lying below 0x4000_0000; the new `ENABLE`
  write is a read-modify-write of the register that holds PAGE. None of
  this is recorded anywhere.
- **B-3** — the Gate 0 record attributes to F-DM9 a claim §1.2.4 does
  not carry ("*i.e. it does not see the ARM's L1/L2*"; §1.2.4 speaks of
  the **VPU** L2), and the ARM-side half of the coherency design —
  `dc cvac`, the Point of Coherency, the 64-byte line — rests on no
  cited source at all, although the ARM ARM is Authorized ground truth
  for exactly that. Under Francesco's ADR-0047 R2 ruling ("a citation to
  a source that does not carry the claim is BLOCKING under §6.4 wherever
  found, regardless of weight") this is blocking as recorded, even
  though the conclusion it states is true.

Eight conditions and ten minors follow. **All eleven remaining items
are text or one-line-of-code changes; none reopens the decision.** The
scope (Gate 0) and the specification (Gate 1) need no rollback: I found
nothing that should send this release backward past Gate 2.

---

# Findings

## B — Blocking

### B-1 — The ping-pong's stated reason is false under the specified sequence, and the safety invariant of the arm is never stated

**Evidence.**

ADR-0048 D1 (`docs/adr/0048-display-dma-line-copy.md:57-76`) orders the
per-line work as *convert → clean → arm*, and then says: "Before a
staging buffer is reused (two lines after it was armed) the sink polls
`CS.ACTIVE == 0`". Its rationale paragraph says: "two buffers because
one line's copy must not race the next line's conversion".

`specs/dma_line_copy.md:97-116` implements that as:

```
i = g_next; g_next ^= 1;
/* the buffer armed two lines ago must be done */
while (am_dma_rpi4_busy(&fb->dma)) { fb->dma.stalls++; }
for (x = 0; x < n; x++) g_stage[i][x] = expand_12_to_xrgb8888(...);
clean g_stage[i] ...; dsb sy
g_cb[i].dest_ad = ...; g_cb[i].txfr_len = n * 4;
am_dma_rpi4_arm(&fb->dma, &g_cb[i]);
```

Three facts collide.

1. `CS.ACTIVE` is a property of the **channel**, not of a buffer: "This
   bit enables the DMA… automatically cleared at the end of the complete
   DMA transfer, i.e. after a NEXTCONBK = 0x0000_0000 has been loaded"
   (`bcm2711_ch4_dma_controller.txt:71`). With one channel and
   `NEXTCONBK = 0`, a poll for `ACTIVE == 0` at the top of line N waits
   for the transfer armed at line **N−1** — one line ago, not two. The
   spec's comment ("the buffer armed two lines ago must be done") states
   the wrong reading of the very register the design's safety rests on.
2. Because that poll precedes the conversion, **line N's conversion
   cannot overlap line N−1's copy at all**. The race the ADR says the
   second buffer prevents therefore cannot occur, and the second staging
   buffer buys nothing: a single buffer would be exactly as safe. That
   is a mechanism without a reason (§7.2) and state that is not the
   smallest correct change (§6.5).
3. Conversely, an implementer who takes D1's *rationale* literally —
   conversion overlapping the copy, poll only "before a staging buffer
   is reused… two lines after it was armed", i.e. every other line —
   writes `CONBLK_AD` while `ACTIVE` is set. The datasheet never
   licenses that: the start protocol is "writing the address of a CB
   structure into the CONBLK_AD register **and then** setting the ACTIVE
   bit" (`:16`), the engine itself rewrites `CONBLK_AD` at transfer end
   ("At the end of the transfer this register will be updated with the
   ADDR field of the NEXTCONBK", `:81`), and the one statement the
   chapter makes about mutating a live descriptor is the opposite
   permission: "it is only safe to do this when the DMA is paused"
   (`:16`, `:153`). That implementation would drop or corrupt lines into
   a live display, and D1 as written does not forbid it.

**Why blocking.** The ADR is what Francesco ratifies and what outranks
the spec (§11.1). A ratified ADR for a new bus-master mechanism must
state the invariant that keeps the master off the display, and must not
carry a justification that is false under its own sequence. This is the
same class as ADR-0047 attempt 1's false lemma and ADR-0044 attempt 1's
false provenance, both of which were blocking.

**Fix (either branch is acceptable; state which and why).**

- **(a) Recommended — keep two buffers, move the wait.** D1 states the
  invariant explicitly: *the channel is idle (`CS.ACTIVE == 0`) before
  every `CONBLK_AD` write; the wait is placed immediately before the
  arm, after the conversion and the clean; the second staging buffer
  exists precisely so that the conversion of line N may proceed while
  line N−1's copy is still in flight.* This makes the rationale true,
  and gives the transfer the model's line time **plus** the conversion
  time to finish, which is the wider stall margin.
- **(b) One staging buffer, wait first.** Keep the spec's sequence,
  delete the second buffer and the ping-pong, and say that the wait for
  channel idle is what makes one buffer safe.

Whichever is chosen, the spec's comment must be corrected: the poll is
for **the previous line's transfer**, not for the previous use of this
buffer.

### B-2 — "32-bit addressing" is contradicted by the source; the 1 GB PAGE window the design depends on is nowhere recorded

**Evidence.**

ADR-0048 D2 (`:84-89`) justifies the channel class as "the full channels
(Table 34's CB, **32-bit addressing**, 2D-capable…)". The datasheet's
own ENABLE register table says the opposite where it matters:

> "27:24 PAGE — Set the 1G SDRAM ram page that **the 30-bit DMA engines
> (DMA0-6)** will access when addressing the 1G uncached range
> C000_0000->ffff_ffff… (page<<30 | addr[29:0])… This allows the 1G
> uncached page to be moved around the 16G SDRAM space" —
> `bcm2711_ch4_dma_controller.txt:439`

and §1.2.4 agrees: "If the DMA engine needs to access RAM above the first
1GB, this window can be moved using the PAGE or PAGELITE bits"
(`bcm2711_1.2.4_legacy_master_addresses.txt:1`). The Gate 0 record swept
these bits — "the PAGE/PAGELITE bits — read" (`research_gate0.md:80`) —
and then recorded no finding from them.

Three consequences, none stated in the ADR, the record or the spec:

1. **The design is only correct while PAGE = 0 and both endpoints lie
   below 0x4000_0000.** On the measured board they do (the captured
   framebuffer base is `0x3EADD000` — `research/Platform_Output_Cost/findings.md:8`
   — and .bss sits at the low kernel load address), and `ENABLE`'s reset
   value for PAGE is 0x0 (`:439`), so the release will work. But this is
   a load-bearing platform dependency, not a happy accident, and §7.2
   requires it to be written down. A firmware/`config.txt` change that
   moves the framebuffer above 1 GB breaks the release **silently**,
   because `ARM_TO_VC_BUS` masks with `0x3FFFFFFF`
   (`src/hal/rpi4/am_fb_rpi4.c:68`): an out-of-window address does not
   fault, it aliases to the wrong 32 KB… of live RAM, and the engine
   writes there.
2. **The new `ENABLE` write touches the register that holds PAGE.** The
   spec has `ENABLE |= 1 << channel` (`specs/dma_line_copy.md:66`), which
   is right — but the ADR calls the write merely "idempotent if the
   firmware's own statement holds" (`:87-89`) and never says that the
   read-modify-write is load-bearing because bits 31:24 are PAGELITE and
   PAGE, and because "Disabling whilst the DMA is operating will be
   fatal" (`:435`). A future `ENABLE = 1 << channel` would zero PAGE
   (harmless today) **and disable every other channel** (not harmless).
3. The phrase "32-bit addressing" as the reason to prefer 0-6 over
   11-14 is, in the source's own words, 30-bit + a page selector versus
   40-bit. The distinction the ADR wants ("Table 34's CB, no 40-bit
   split") is real; the words it uses are contradicted by the document
   it cites.

**Fix.** In D2: replace "32-bit addressing" with the source's own
characterisation (30-bit engines addressing RAM through the 1 GB legacy
window at `0xC000_0000`, positioned by `ENABLE.PAGE`, reset 0);
state the dependency as a decision — *this release requires the staging
buffers and the granted framebuffer to be below 0x4000_0000 with PAGE
left at 0; `ENABLE` is written read-modify-write so PAGE/PAGELITE and
the other channels' enables are preserved*; add a Gate 3 check that
`(uintptr_t)fb->base + height*pitch <= 0x40000000` and the same for the
staging block, falling back to the direct draw (D2's existing fallback)
if not; and add the printed bus addresses to the D4 capture. Add the
corresponding finding to the Gate 0 record so the sweep's disposition
matches what was read.

### B-3 — A claim attributed to a source that does not carry it, and an unsourced ARM-side half of the coherency design

**Evidence.**

`research_gate0.md:120-125` (Family A-v, "what the sources DO say where
they are silent"):

> "The datasheet does not say how the ARM must maintain its caches around
> a DMA transfer… **What it does say:** the DMA reads RAM through the
> 0xC000_0000 'uncached' window (F-DM9) — **i.e. it does not see the
> ARM's L1/L2.**"

§1.2.4 says nothing about the ARM's caches. Its "uncached" is explicitly
about the VideoCore's own L2: the three windows it defines are the RAM
window (0xC…) and the **VPU L2** allocating (0x0…) / non-allocating
(0x8…) views (`bcm2711_1.2.4_legacy_master_addresses.txt:1`). The
conclusion drawn — the legacy DMA is not coherent with the ARM's caches —
is true, and it is the right basis for the design; but F-DM9 does not
carry it, and the sentence presents it as what the source says. Under
Francesco's R2 ruling at ADR-0047's ratification this is blocking
wherever found, regardless of weight.

The same paragraph exposes the substantive half: **the ARM-side facts
this design rests on have no cited source.** `dc cvac`, "the point of
coherency", the 64-byte line stride and `dc civac` are all ARM
architecture facts; the Arm Architecture Reference Manual (DDI 0487) is
Authorized ground truth for this platform — `src/hal/rpi4/mmu.c:5-8`
records that it was added to §4.3.1 on 2026-08-25 and mmu.c cites it by
name — yet the Gate 0 corpus is declared to be "the platform's (the
BCM2711 datasheet and the firmware property interface)"
(`research_gate0.md:5-8`) and the ARM ARM is neither fetched, stored nor
swept. Half of D1/D3's content is cache maintenance.

**Fix.** (i) Reword A-v so the inference is an inference: *the datasheet
is silent on ARM cache maintenance; nothing in it states that the legacy
DMA masters snoop the ARM caches, and §1.2.4's "uncached" refers to the
VPU L2, not the ARM's — so the design assumes non-coherence and proves it
on the board (F-DM11, D4).* (ii) Either add DDI 0487 to the Gate 0
corpus with its sweep and cite the DC CVAC / Point-of-Coherency
definitions and `CTR_EL0.DminLine`, or state explicitly and in one place
that the ARM-side facts are carried by R0436's *verified* precedent
(`am_fb_rpi4.c:395-422`, the flush whose necessity the first bands
capture demonstrated) plus mmu.c's own cited ground truth, and record
"is `dc cvac` to the PoC sufficient for this DMA master" as the D4 VERIFY
it already is. My own reading, offered as the reviewer's and not as a
finding: it is sufficient — PoC is defined as the point at which all
observers that can access memory see the same copy, the framebuffer and
.bss are Normal WB Inner-Shareable (`mmu.c:87-90`) so maintenance by VA
is broadcast within the ARM domain, the DMA is not an ARM-coherent
master, and R0436 demonstrated the same operation reaching the same DRAM
for scan-out. What remains genuinely unproven, and should stay a VERIFY,
is that the BCM2711's PoC for these mappings is at or beyond the point
the legacy DMA reads — no stored source states it.

---

## C — Conditions (apply before ratification; none reopens the decision)

### C-1 — The cost model omits the per-line clean-and-drain, and the projection is not derivable from it

`research_gate0.md:200-204` (F-DM13) and the release document
(`R0440_Display_DMA_Line_Copy.md:36-39`) account the kept Core-0 cost as
"912 L1-resident stores…, 57 cache-line cleans, three peripheral
accesses, one poll", and project "the display path's ~6% falls to well
under 1% of the run" (`:99-107`).

The 57 cleans are not a small item: `dc cvac` over 3,648 bytes followed
by `dsb sy` (D1, `:62`; spec `:104`) is a **synchronous wait for 3,648
bytes to reach the Point of Coherency** — the same byte count the direct
draw writes to DRAM per line, and the barrier is unavoidable because the
engine must see the data before it is armed. What the release genuinely
removes from Core 0 is the 1.1 MB/frame working set and its
read-for-ownership and cache-pollution costs (the staging buffer is
cleaned, not invalidated, so it stays valid in L1 and later frames' 912
stores hit); what it does **not** remove is the write drain itself. The
projection may still be right — the measured 6% is more than the write
half — but it is not derivable from the model as stated, and D5's rule
is read against exactly this expectation.

**Fix.** State the kept cost honestly in F-DM13 and in the release
document's "Expected behaviour": the per-line barrier is a drain of
3,648 bytes to the PoC, its magnitude is not estimated from any source,
and the projection is therefore a range with the measurement as arbiter
(which D5 already provides). Record the mitigation, if the measurement
falls short, as the ADR's own next lever alongside 16 bpp: see C-6's
2D-mode batching, which amortises one barrier over N lines.

### C-2 — The completion poll is unbounded: a stalled channel hangs the one target session

`specs/dma_line_copy.md:102` — `while (am_dma_rpi4_busy(&fb->dma)) { fb->dma.stalls++; }`
— is annotated "bounded: a line never takes > 1 field" but carries no
bound. §4.4 helps in the common failure (a read-response error "will
clear its active flag", `:462`), but a channel that never starts — a
cleared `ENABLE` bit, a misaligned `CONBLK_AD`, a PAGE/alias mistake
(B-2) — leaves `ACTIVE` set and spins Core 0 forever, with no UART
output and no capture. Francesco's session is the project's scarcest
resource, and this release's entire value is one capture.

**Fix.** Bound the spin (an iteration or `CNTVCT` cap); on expiry count
it, print it, and either drop the line or switch `dma_path` to 0 for the
rest of the run (the D2 fallback already exists). Name the bound in D1.

### C-3 — No error accounting, and stale error state is never cleared

D4 item 2 prints "a DEBUG readback and the CS ERROR bit… after the first
line" (`:116-118`). Two gaps. (i) `CS.ERROR` is read-only and its
sources "have to be cleared by writing to that [debug] register"
(`bcm2711_ch4_dma_controller.txt:65`, and `:180` for the three W1C DEBUG
error bits) — the driver never clears them, so an error latched by
whoever used the channel before us prints as ours and the diagnostic is
ambiguous. (ii) §4.4 says an errored transfer clears ACTIVE (`:462`), so
a failed line is invisible both to the stall counter and to the
first-line snapshot; only the eight-band capture would show it, and only
if the damage is visible.

**Fix.** Clear the DEBUG error bits once at init after `CS.RESET`; sample
`CS.ERROR` on the poll the driver already performs each line and keep an
error counter beside `stalls`; print both. One line each, and it converts
"some bands look odd" into a number.

### C-4 — The reduced R-PO order drops a thermal control, and no validity criterion is pre-declared

D5 fixes the measurement as "`none`, `+fb` (the DMA sink), `+fb+audio`,
`none`" (`:125-129`). The instrument as it stands interleaves a `none`
**before each** configuration, deliberately: "Interleave a `none` control
BEFORE each config so each cost is (config − its preceding none) at
nearly the same temperature" (`src/hal/rpi4/main.c:952-956`). The reduced
order gives `+fb+audio` no preceding control. This campaign has already
been misled once by exactly this effect (`findings.md:12-14`: the
0.49×/1.23× thermal artefact).

Second, D5 writes the closing case as "`+fb+audio ≥ 125` **with `none` at
125**" (`:133-134`) without saying what happens if the controls are not
at 125. Francesco's rule is absolute (busy + output ≥ 1.25×,
`findings.md:112`); the `none` runs are its validity control
(`findings.md:157-159`).

**Fix.** Restore the interleaved control (`none, +fb, none, +fb+audio,
none` — one extra ~90 s run in a ~6 min session), and pre-declare the
validity criterion: *the `none` controls must be flat (equal) and at 125;
if they decay or differ, the block is void and re-run, and no case of the
rule fires.* This is the condition-trigger discipline the project already
uses.

### C-5 — D5 omits the "measured, not shipped" branch, and the at-the-line case understates ADR-0047 D4

Two faithfulness gaps in an otherwise correct restatement of Francesco's
rule.

1. **Nothing says what happens if the DMA path measures *worse*.** D5
   declares "this release freezes… either way" only for the at-the-line
   case (`:135-138`), and the `< 1.24×` case says nothing about shipping.
   R0439 is nine days old in this same order and was **implemented,
   measured and not shipped** because it regressed
   (`CUSTOM_CHIPSET_MILESTONE_STATE.md:25`). The same discipline must be
   pre-declared here: if `+fb` with the DMA sink is not better than the
   frozen direct-draw figure (118 naive / 117 efficient,
   `findings.md:161-164`), the DMA path is not shipped — the sink keeps
   the direct draw (the D2 fallback shape already exists) — and the ADR
   records that outcome. Without that branch, "this release freezes
   either way" reads as a commitment to ship a possible regression.
2. **The at-the-line case is narrower than ADR-0047 D4's trigger.**
   D4 reads: "D2 and D3 delivered and measured, and busy + output on the
   reference configuration still below 1.25× — **or at the line**, where
   Francesco's margin decision… is taken first"
   (`docs/adr/0047-…md:442-446`). ADR-0048 D5 attaches Q-DN-COST only to
   the `< 1.24×` case. State that at the line Q-DN-COST's trigger is
   conditionally met and is resolved by his margin decision, taken first.

Otherwise D5 is faithful: the ≥ 1.25× closure, the busy guest as
referent, no margin revisitation, the frozen R0375 method and reference
configuration, and 16 bpp evaluated inside Q-DN-COST before the model
side, all match `findings.md:99-127` and ADR-0047 D4/D5. And "this
release freezes either way" **is** defensible for the at-the-line case
specifically — the release's own acceptance is the output path working
(bands pixel-identical, no regression), while RTF-3 closure is a separate
decision that is Francesco's — provided branch 1 above is added.

### C-6 — The alternatives are incomplete, including one this ADR was charged with

§7.5 requires the alternatives actually considered. Three are missing,
one of them charged by the ratified predecessor:

- **ADR-0047 D3 named three options for this release** — the DMA copy,
  16 bpp, and "**the VideoCore scaling a narrower framebuffer, where the
  content allows**" (`docs/adr/0047-…md:398-405`). ADR-0048 takes the
  first, records the second as (A), and never mentions the third. An
  option the predecessor ADR charged this release with must be answered
  in writing, even if the answer is short (it changes ADR-0044 D5's
  geometry and the granted mode, and its saving is on the engine's side,
  not Core 0's).
- **2D mode (TDMODE) batching several lines per CB.** The full channels
  are 2D-capable and the ADR says so; `TXFR_LEN` in 2D mode is
  "YLENGTH number of transfers each of XLENGTH" with the strides added
  after each row (`bcm2711_ch4_dma_controller.txt:104`, `:127`, `:149`),
  which is an exact fit: N staging lines contiguous, destination stride
  `pitch − n*4`, source stride 0, one arm per N lines. It is the natural
  mitigation for C-1 (one barrier and three register accesses amortised
  over N lines) at the price of N×3.6 KB of .bss and N lines of latency.
  It should be recorded as a considered-and-deferred alternative with
  that trade named — not silently absent, especially as (F) rejects
  *chaining* for a different reason (a frame of staging) that does not
  apply to a bounded N.
- **Non-cacheable staging** (map or allocate the staging buffers Normal
  Non-cacheable to avoid the clean). Worth one line, and the answer is
  interesting: it does not avoid the barrier (the arm still needs a
  `dsb` for the writes to be observable) and it makes the 912
  conversion stores uncached — i.e. the cost this release is removing.

The seven existing rejections (A)-(G) are honest and correctly reasoned;
(C) and (F) in particular identify the frame-of-staging trap correctly,
and (G) correctly refuses to invert ADR-0047 D5's ratified order.

### C-7 — Hidden coupling through the shared mailbox buffer (§16.3)

The mask query (tag 0x00060001) is to reuse "the mailbox helper
`am_fb_rpi4.c` already has" (`specs/dma_line_copy.md:59-62`). That helper
uses a single static message buffer, `g_mbox`
(`src/hal/rpi4/am_fb_rpi4.c:78`), and `am_fb_rpi4_init` reads the granted
geometry, base and pitch **out of `g_mbox` after the call**
(`am_fb_rpi4.c:249-255`, `:298-302`). A mailbox call placed between the
allocate and those reads destroys the geometry silently. The spec's "after
the existing allocate/geometry code" (`:86`) is right, but the reason is
not written down anywhere, and this is precisely §16.3's no-hidden-coupling
case.

**Fix.** State the ordering constraint as load-bearing in D2 and in the
spec (one sentence each): *the DMA mask query reuses the single static
property-message buffer, so it runs only after the allocate's output
words have been latched into `am_fb_rpi4_t`.*

### C-8 — Bound the conversion to the staging size, and align both staging and CBs to 64 bytes

Two cheap guards the spec should carry.

1. `g_stage[2][AM_FB_RPI4_REQ_WIDTH]` is sized by the **requested** width
   (912) while `n = min(line->units, fb->width)` is bounded by the
   **granted** width (`specs/dma_line_copy.md:80`, `:99`). Today this is
   safe only because `units` is 904/908/912 by the model's own contract
   (`include/aminds/am_chipset.h:2663`) — a fact the HAL boundary header
   does not promise. If the firmware grants a wider mode, an out-of-range
   `units` would overrun a .bss array into the adjacent CBs. Clamp `n` to
   `AM_FB_RPI4_REQ_WIDTH` explicitly and say why.
2. The ADR asks for 32-byte alignment, which is the datasheet's CB
   requirement ("Control Blocks (CB) are 8 words (256 bits) in length and
   must start at a 256-bit aligned address", `:9`; "the bottom 5 bits of
   the address must be zero", `:81`) — correct for the CB. But the cache
   maintenance works in 64-byte lines, so 32-byte alignment lets one
   staging buffer's tail and the other's head share a line, and both CBs
   share a line. With `dc cvac` (clean, never invalidate) this is
   harmless — I traced it, and the write-back of a shared line carries
   values identical to DRAM for the neighbour's half — but it is subtle
   enough to be worth removing: align `g_stage` and `g_cb` to 64 bytes
   and drop the reasoning entirely. (3,648 = 57 × 64 exactly, so with a
   64-byte-aligned base every framebuffer row and every staging line is
   line-aligned.)

---

## m — Minors

- **m-1 — inexact quotation.** F-DM6 quotes TI bit 9 as "1 = 128-bit
  source read width" and bit 5 as "1 = 128-bit destination write width"
  (`research_gate0.md:94`); the source reads "1 = **Use** 128-bit source
  read width" / "1 = **Use** 128-bit destination write width"
  (`bcm2711_ch4_dma_controller.txt:98`). The claim is carried; the
  quotation marks are not exact.
- **m-2 — an unchecked number.** The record says the chapter extract is
  "64,722 characters" (`research_gate0.md:76`); the stored artifact is
  64,822 bytes and, being pure ASCII, 64,822 characters. Reconcile or
  state the transformation (the README says lines were re-broken at
  table markers, which does not account for exactly 100).
- **m-3 — alignment is never addressed, though the source answers it.**
  §4.1: "The DMA can deal with byte aligned transfers and will minimise
  bus traffic by buffering and packing misaligned accesses" (`:2`); and
  with 128-bit widths the address "will increment… by 32" (`:98`, `:103`).
  So no alignment constraint applies to source or destination — worth
  one recorded sentence, especially as the mailbox allocate requests
  alignment **16**, not 32 (`src/hal/rpi4/am_fb_rpi4.c:181`), and rows
  are `base + vpos × 3648`.
- **m-4 — completion semantics not recorded.** `CS.ACTIVE == 0` means
  the transfer completed, not that the writes have landed:
  `WAIT_FOR_OUTSTANDING_WRITES` (bit 28) is left clear, and even when it
  is set the engine "clear[s] the active flag (if the next CB address =
  zero)" while still deferring END (`:62`). Harmless here (the ARM never
  reads the framebuffer, and successive lines target different rows) but
  it is the kind of fact a later reader will need; record the choice.
- **m-5 — a source-carried reason the channel rule does not cite.**
  "DMA channel 0 and 15 are fitted with an external 128-bit 8 word read
  FIFO. **This enables efficient memory to memory transfers to be
  performed**" (`:461`). "Lowest usable" accidentally prefers channel 0;
  say that it does so on purpose, and note that a mask without bit 0
  costs that FIFO.
- **m-6 — `TXFR_LEN = 0` is unguarded.** `n = 0` cannot occur today
  because the bus refuses to deliver an empty line ("guard on the
  accessor's OWN validity (units > 0)… a zero-units line must not be
  delivered", `src/machine/am_bus.c:113-115`, `:128`) — record that
  dependency, and add the one-line guard: the full-channel TXFR_LEN table
  is silent on zero and the DMA4 table calls it "illegal" (`:402`), so
  §6.4 says guard rather than guess.
- **m-7 — two unsourced constants.** "a buffer that stays in L1 (3.6 KB)"
  (ADR `:50-51`) and the 64-byte clean stride assume the A72's L1 size and
  line length; neither is in the stored corpus (see B-3). Cite `CTR_EL0`
  / the A72 TRM, or mark them as inherited from R0436's verified code.
- **m-8 — the stall counter's scope.** D4 item 4 reads it "after a full
  field" (`:122`), but the R-PO stage runs the busy guest for
  134.78 M CCK across several configurations and the counter is never
  reset (`specs/dma_line_copy.md:50`, `:140`). Reset per run or state
  that the printed value is cumulative.
- **m-9 — two small bookkeeping items in D6's bounds.**
  `am_fb_rpi4_flush`'s header contract changes (it becomes a no-op on the
  DMA path) — `src/hal/rpi4/am_fb_rpi4.h:86-91` should be named in the
  bounds; and the spec's `fb_on_line` pseudocode drops the existing
  `fb == NULL` guard (`am_fb_rpi4.c:358` vs `specs/dma_line_copy.md:98`),
  which Gate 3 should keep.
- **m-10 — the read barrier.** §1.3 asks for "a memory read barrier
  after the last read of a peripheral"
  (`bcm2711_1.2.4_legacy_master_addresses.txt:1`); the spec specifies the
  write barrier before the arm (`:71`) but not the read barrier after the
  poll's last `CS` read, before the RAM stores of the next conversion.

---

# What I verified and found correct

**Every register fact against the stored sources.** I checked each one
individually rather than accepting the record's table:

| claim | carried by |
|---|---|
| channel n at `0x7e007000 + 0x100·n`; ch. 15 at `0x7ee05000`, "exclusively used by the VPU" | `ch4:3`, Table 33 `:4`, `:8` |
| CS 0x00, CONBLK_AD 0x04, TI 0x08, SOURCE_AD 0x0c, DEST_AD 0x10, TXFR_LEN 0x14, STRIDE 0x18, NEXTCONBK 0x1c, DEBUG 0x20 | Table 37 `:18`, `:23` |
| only CS, CONBLK_AD, DEBUG directly writable | `:9` |
| CS: ACTIVE 0, END 1 (W1C), INT 2 (W1C), ERROR 8 (RO), RESET 31 (W1SC); DREQ 3, PAUSED 4, PRIORITY 19:16, PANIC 23:20, WFOW 28 | Table 38 `:57`, `:62-66`, `:71` |
| TI: INTEN 0, TDMODE 1, WAIT_RESP 3, DEST_INC 4, DEST_WIDTH 5, SRC_INC 8, SRC_WIDTH 9, BURST_LENGTH 15:12, PERMAP 20:16, WAITS 25:21, NO_WIDE_BURSTS 26 | Table 40 `:95-104` |
| TXFR_LEN XLENGTH 15:0 "Transfer Length in bytes"; YLENGTH 29:16 in 2D | Table 43 `:137-139` |
| CB = 8 words / 256 bits, 256-bit aligned; Table 34's word order (TI, SOURCE_AD, DEST_AD, TXFR_LEN, STRIDE, NEXTCONBK, 2 reserved = 0) | `:9`, `:10` |
| start protocol (CONBLK_AD then ACTIVE); stop when NEXTCONBK = 0 | `:16`, `:71` |
| ENABLE 0xff0 "Global enable bits for each DMA channel"; INT_STATUS 0xfe0 | Table 37 `:48`, Table 62 `:435-439` |
| Lite = 7-10 (Table 35 CB, no STRIDE); DMA4 = 11-14 (Table 36 CB, 40-bit split) | `:15`, `:16`, `:38`, `:345` |
| RAM by legacy addresses 0xC000_0000-0xFFFF_FFFF, a 1 GB window; peripherals 0x7Enn_nnnn → ARM 0xFEnn_nnnn in Low Peripheral mode | `1.2.4:1` |
| tag 0x00060001, request length 0, response u32; "Bits 0-15: DMA channels 0-15 (0=do not use, 1=usable)"; "Caller assumes that the VC has enabled all the usable DMA channels" | `firmware_mailbox_property_interface.md:152-164` |

Not one offset, bit position, address or tag number in the ADR, the
record or the spec is wrong. The two quotation slips are m-1; the two
mis-characterisations are B-2 and B-3.

**Arithmetic.** 912 × 4 = 3,648 B/line; 3,648 / 64 = 57 cache lines
exactly; 912 × 313 × 4 = 1,141,824 ≈ 1.1 MB/frame (matches alternative
(C)); 3,648 < 65,536 so `XLENGTH` (16 bits) holds a full line with room
to spare — B(v) is a non-issue, and in linear mode YLENGTH is simply the
high bits of the length (`:138`), so the CB word is well-formed; 227 CCK
≈ 64.0 µs of Amiga time ≈ 51.2 µs of wall time at 1.25× — D1's budget is
right. The measured figures (`none` 125, `+fb` 118, `+fbeff` 117,
`+fb+audio` 117, `+fbeff+audio` 116) match `findings.md:157-164`.

**Boundaries — each one checked, not assumed.**

- **§21.3 / §14.3 (No Leakage).** The DMA copies the Platform Output
  layer's own conversion of a published Display Representation line; the
  pipeline's arrows are unchanged and nothing about the board reaches
  the model. `src/machine/` is untouched by construction, and the sink
  boundary `include/aminds/am_display_sink.h` does not change — the
  C-DN8 borrowed-pointer contract is still honoured because the
  conversion copies inside the call (`am_display_sink.h:50-55`).
- **§14.4 / ADR-0008.** All new code is `src/hal/rpi4/`; `am_fb_rpi4.h`
  is included only by `main.c` (verified by grep across `src`, `tests`,
  `tools`); the new `am_dma_rpi4` is one board behind the same
  interface, which is exactly ADR-0008's shape.
- **§15.6 / §16.2 / §16.3.** The channel, the staging buffers and the
  CBs are owned by the sink and by nothing else; no model state moves;
  `sizeof(am_machine_t)` cannot change. The one coupling I found is
  C-7's shared mailbox buffer.
- **ADR-0044.** D3's *buffer* policy (single-buffered, tear on scan-out,
  `on_frame` a no-op) and its three deferrals survive verbatim; D5's
  mapping is untouched (`expand_12_to_xrgb8888` is reused unchanged,
  `am_fb_rpi4.c:322-340`); D6's bounds discipline holds — with
  `n = min(units, width)`, `vpos < height` and `pitch ≥ width × 4`, every
  DMA write lands inside the granted framebuffer, which for a bus master
  is the load-bearing check.
- **ADR-0046 / ADR-0016 C10 / the memory map.** The audio path is
  register-driven PWM with no DMA channel (`am_audio_rpi4.c:43-76`), so
  there is no channel contention and R1-R3 are untouched. Staging and
  CBs are static .bss, no heap. `mmu.c` needs no change (evidence above).
- **The R-PO stage reduction is within bounds and is *mandated*.**
  `nullfill_on_line` and `efficient_on_line` (`main.c:197-244`,
  `:976-999`) are configurations that will not ship; deleting them is
  Francesco's target-configuration rule applied, not incidental
  refactoring, and `findings.md` keeps their record as the ADR says.
  Only the *controls* are affected — see C-4, which is about `none`, not
  about the variants.
- **Milestone scope.** Custom Chipset / Platform Output track, Roadmap
  v1.4 §12, Pi 4 only. Nothing here reaches ECS/AGA/RTG or another board.
- **§7.3 order.** Historical Fidelity is untouched (zero model exposure —
  the strongest possible position on the first criterion); Architectural
  Correctness is served (the change lands exactly where §21.3 and §14.4
  put it); Maintainability is fine apart from B-1's redundant buffer;
  Reproducibility is served by the pre-declared rule (C-4/C-5 sharpen
  it); Performance is the *object* of the release but is correctly last
  among the constraints, and Development Convenience does not appear.
  The one §7.3 inversion to watch is C-1: a performance projection is
  doing argumentative work the measurement has not yet done.
- **§6.5.** The change is the smallest that delivers the charge, with
  one exception (B-1's second buffer, under the specified sequence).
- **§4.5.1 / §34.5.** The real-time consequence is correctly flagged as
  Francesco's, and the entire bring-up VERIFY list is his; nothing in
  this release attempts or simulates hardware validation.
- **The fallback (D2) is correct.** If no full channel is usable the
  sink is R0436's direct draw verbatim, `am_fb_rpi4_flush` keeps its
  meaning, the init clean-and-invalidate is skipped (spec `:87`, `:119-122`),
  and the capture reports which path ran so the measurement cannot be
  misattributed. The one gap is that C-2's timeout should route into the
  same fallback.
- **Gate 0 protocol, Family A/B.** Applying the protocol to a
  **non-AHRM** corpus is right for this release — no Amiga hardware
  question is decided — and the record does what the protocol asks: the
  sweeps are shown with counts, every source unit carries a disposition
  (including "consulted, irrelevant"), the completeness claim is
  explicit and bounded, and Family B weighs P1 against P2 and finds no
  disagreement. The mailbox document is stored verbatim and its size
  matches the record's byte for byte (29,399). The PDF is not stored but
  is identified by URL, size and SHA-256, which makes the extraction
  reproducible. The protocol's *spirit* fails in two places only: the
  A-v silence is over-stated into a claim (B-3), and the ARM-side corpus
  the design depends on is absent (B-3), while a swept item produced no
  finding where it should have (B-2's PAGE bits).

**G — is a new ADR the right instrument?** Yes, and the ADR's own
handling is right. Three grounds. (i) §7.5 is triggered on substance: a
bus-master DMA engine driven from the display sink is a new mechanism
with its own problem, alternatives, consequences and future
implications — none of which would survive being compressed into an
amendment sentence inside ADR-0044. (ii) The project's precedent is
exactly this shape: ADR-0047 D2 decided the substance of an amendment to
ADR-0042 while remaining its own ADR, and ADR-0029 D7 was amended in
place by a later ADR. The delta to ADR-0044 D3 is genuinely small — one
clause of the draw path — and an in-place, dated annotation is the
established, greppable way to record it. (iii) The counter-proposal
(amend ADR-0044 only) would bury a new HAL mechanism inside a frozen
release's ADR, lose the (A)-(G) alternatives record, and leave
`am_dma_rpi4` with no ADR of its own for the next board or the pacing
release to read. The ADR's declared amendment surface — D3's draw path
amended, D3's buffer policy and deferrals unchanged, D5 unchanged, D4's
VERIFY list extended, ADR-0046 untouched — is exactly right, and I
verified each of those five statements against ADR-0044's text.

---

## Recommendation

**Not yet.** I cannot recommend ADR-0048 to Francesco for ratification in
its present text. The mechanism is right and the release should proceed
on this design; what must change first is small and entirely
documentary-plus-two-lines-of-code:

1. **B-1** — state the arm's invariant (`CS.ACTIVE == 0` before every
   `CONBLK_AD` write), and make the ping-pong's justification true by
   moving the wait to immediately before the arm (recommended) or by
   dropping the second buffer; correct the spec's comment.
2. **B-2** — replace "32-bit addressing" with the source's 30-bit +
   `ENABLE.PAGE` characterisation, record the below-1 GB / PAGE = 0
   dependency as a decision with a Gate 3 check, and state that the
   `ENABLE` write is read-modify-write for a reason.
3. **B-3** — reword the A-v inference so it is an inference, and either
   bring DDI 0487 into the corpus for the cache-maintenance facts or
   state in one place that they rest on R0436's verified precedent, with
   the PoC question kept as a D4 VERIFY.
4. Apply **C-1…C-8** and, where they are one-line fixes, **m-1…m-10**.

Then a second blind attempt on the amended text — of the three blocking
findings, only B-1 touches the mechanism, and it does not change what
the mechanism is.

Gate 2 is not passed by this document. The verdict, the findings and
this recommendation are submitted for Francesco's decision.
