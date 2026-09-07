# R0440 — Gate 3 implementation notes (the DMA line copy)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the Aminds
Development Manifest v1.3 §5.1, §5.5, §6.4, §6.5, §7.2.
**Branch:** `release/r0440-display-dma-line-copy`, cut from `main` at
**`d834c8ff`** ("adr(0048): RATIFIED by Francesco 2026-09-07 … R0440 Gate 3
opens"), the tree clean. **Six commits. Not merged, not pushed, not
frozen.**

| commit | what |
|---|---|
| `a2f54f6a` | **the acceptance test, authored first** (§5.1) — `releases/R0440_Display_DMA_Line_Copy/tests/host/test_dma_arith.c`, committed on its own and *unwired* |
| `7495507e` | the implementation — `am_dma_rpi4.c/.h` (new), `am_fb_rpi4.c/.h`, `main.c`, `CMakeLists.txt`, and the line in `tools/check_rpi4_driver_syntax.sh` that puts the test inside `verify` |
| `b30d5075` | two test cases the mutation run showed the check could not see (§5, F-2) |
| `f42e1617` | **a defect found by reading the linked image**: the staging block's below-1 GB range was inverted, because the .bss link order is not the source order (§5, F-1) |
| `738127b8` | a second-init guard for ADR-0048 D3's two-masters invariant (§5, F-3) |
| the last commit (these notes) | the bands stage zeroes `lines_dma` with the counters, and its printed expectation admits `height − 1` (the field starts mid-line) — plus these notes |

**Authority followed (§11.1):** Manifest → `docs/adr/0048-display-dma-line-copy.md`
(RATIFIED 2026-09-07, D1–D6 exactly) → `specs/dma_line_copy.md` → the
acceptance test → the code. Also read and not contradicted: the release
document (its Scope paragraph, which outranks the ADR under §11.1), the Gate
0 record's F-DM1–F-DM15, both Gate 2 reviews, `docs/gate2_verification_pass.md`,
the stored datasheet extracts in `docs/sources/`, ADR-0044 (D3 as annotated,
D5 unchanged), ADR-0008 and ADR-0016 C10.

**Every register constant was re-verified against the stored extracts by this
Gate, not carried from the spec.** The table is §3. No disagreement was found
between the specification and the sources; **no §6.4 stop-and-flag on hardware
behaviour was triggered.** The three things this release *cannot* know from
the sources — that a clean to the Point of Coherency suffices for this bus
master, which channel the firmware offers, and what a transfer costs — were
already declared VERIFY/measurement items by the ADR and remain so here.

**Model and effort, stated rather than assumed (§7.2; rule 14).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the release document's rule-13 escalation for R0440's Gates 2
and 3, decided once at Gate 0. Both settings files were read, not assumed:
this repository's `.claude/settings.json` carries a `permissions` block and
**no model pin and no `fallbackModel`**; the user-level
`~/.claude/settings.json` carries `permissions`, `"model":
"claude-fable-5-1[1m]"` and `agentPushNotifEnabled`, and **no `effortLevel`**
— so the effort actually applied cannot be observed from inside the session
and is recorded as **unobserved** rather than claimed. `CLAUDE.md`'s statement
that the user file "already forces `effortLevel: max` globally" remains untrue
of the files as they stand (R0439 recorded the same; outside this release's
bounds). No fallback was observed.

**Authority boundary observed.** Host-testing layer only. **No Bare-Metal
Target Validation was performed or simulated** — ADR-0048 D4's list and D5's
measurement are Francesco's alone, and §8 below states them without touching
them. **The release is NOT declared frozen**: Gates 4 and 5 are separate,
explicit steps. The branch is not merged and not pushed. **No file outside the
spec's list was edited**: ADR-0048, ADR-0044, the release document and
`CUSTOM_CHIPSET_MILESTONE_STATE.md` are untouched, as instructed, and
`git diff --stat main..HEAD` touches only `src/hal/rpi4/`, `tools/` and the
release folder.

---

## 1. Order of work (§4.1, §5.1, §5.5)

1. **The acceptance test first** (`a2f54f6a`), before a line of the driver
   existed: it fixed the driver's interface (what `am_dma_rpi4_init` must be
   given, that the ranges are inclusive last-byte addresses, that the channel
   choice and the 1 GB bound must be reachable without a mailbox) rather than
   describing it afterwards. It was adjusted twice to the implementation's
   final identifiers (`dma_prefill_cbs`, `AM_DMA_RPI4_TI_*`, the sink line
   struct's `sprites` field) — recorded, since "written first" is a claim
   about order, not about never being touched again.
2. **The implementation** (`7495507e`), spec §1–§3, smallest correct change.
3. **Mutation testing** (§6), eleven mutations one at a time, source restored
   and verified clean after each. Two holes in the TEST were found and closed
   (`b30d5075`).
4. **Two defects in the implementation** found outside the test — one by
   reading the linked image, one by re-reading D3 against the two-init
   structure (`f42e1617`, `738127b8`).
5. `verify`, both cross builds, the cross image checks, and these notes.

**Dual-layer, per §5.5.** Host layer: the arithmetic check inside `verify`
(67 checks), the untouched host mock `tests/machine/test_display_sink.c`, the
freestanding syntax check over the new driver, and the whole 28,752-check
suite proving the model side did not move. Target layer: **named in §8, not
performed.**

## 2. What was built

`src/hal/rpi4/am_dma_rpi4.h/.c` (new, 191 + 393 lines): one BCM2711 **full**
DMA channel. Choice from the firmware's mask (lowest of 0–6), the `ENABLE`
read-modify-write, the below-1 GB check of both ranges, `CS.RESET` with a
bounded spin, the `DEBUG` write-1-to-clear of the three latched error flags,
the arm (clean the CB, `dsb sy`, `CONBLK_AD`, `CS = ACTIVE|END|INT`), the
bounded wait on `CS.ACTIVE` with the stall/timeout/error counters, `stop`, a
one-shot `DEBUG`/`CS` sample, and the counter reset. No chaining, no
interrupt, no 2D mode, no DREQ, no `PRIORITY` (reset 0 — ADR-0048 D1).

`src/hal/rpi4/am_fb_rpi4.c/.h`: two 64-byte-aligned staging lines and their
two control blocks in .bss; the mask query (tag `0x00060001`) placed at the
very end of `am_fb_rpi4_init`, after every word has been latched out of
`g_mbox`; the one-shot `dc civac` of the granted framebuffer; `on_line`
converting into the free staging buffer, cleaning it, writing the CB's two
per-line words, waiting for the channel and arming it; **R0436's per-pixel
draw kept verbatim as the fallback**; `am_fb_rpi4_flush` a no-op on the DMA
path with the contract change stated in the header; the file-header clause and
the `ARM_TO_VC_BUS` comment amended as ADR-0048 requires.

`src/hal/rpi4/main.c`: the `[R0440] dma:` diagnostic after the bands field
(with the counters reset before it), and the R-PO stage reduced to `none`,
`+fb`, `none`, `+fb+audio`, `none` with the two research variants removed and
D5's validity criterion, this release's acceptance and the rule's three cases
printed. The `#ifndef AM_ENGINE_PROFILE` guards are unchanged in meaning; the
two new helpers live inside them.

## 3. Every constant, and where it comes from (§7.2, §6.4)

Re-verified this Gate against `docs/sources/bcm2711_ch4_dma_controller.txt`
and `firmware_mailbox_property_interface.md` — the extracts stored at Gate 0 —
by reading the register tables themselves, not the spec's transcription.

| constant | value | source, as read this Gate |
|---|---|---|
| peripheral base | `0xFE000000` | §1.2.4 low-peripheral mode; the base `uart0.c`, `am_fb_rpi4.c`, `am_audio_rpi4.c` already use (F-DM9) |
| DMA base | `+0x7000` | "DMA Channel 0 is located at the address of 0x7e007000" (F-DM2) |
| channel stride | `0x100` | "Channel 1 at 0x7e007100 … adjacent DMA Channels are offset by 0x100" (F-DM2) |
| CS / CONBLK_AD / TI / SOURCE_AD / DEST_AD / TXFR_LEN / STRIDE / NEXTCONBK / DEBUG | `0x00 0x04 0x08 0x0C 0x10 0x14 0x18 0x1C 0x20` | §4.2.1.2 register map, channel 0 rows (F-DM4) |
| INT_STATUS / ENABLE | `0xFE0` / `0xFF0` | the two global rows at the foot of the same map (F-DM8) |
| CS.ACTIVE / END / INT / ERROR / RESET | bits 0 / 1 / 2 / 8 / 31 | the CS bit table: ACTIVE RW "automatically cleared at the end of the complete DMA transfer, i.e. after a NEXTCONBK = 0x0000_0000 has been loaded"; END W1C; INT W1C; ERROR RO; RESET W1SC (F-DM5) |
| TI DEST_INC / DEST_WIDTH / SRC_INC / SRC_WIDTH | bits 4 / 5 / 8 / 9 | the TI bit table: "1 = Use 128-bit destination write width", "1 = Use 128-bit source read width" (F-DM6) |
| TI INTEN / TDMODE / WAIT_RESP | bits 0 / 1 / 3 | same table; all three left CLEAR, each with its reason in the header |
| **TI for a line copy** | **`0x00000330`** | `SRC_INC(1<<8=0x100) \| SRC_WIDTH(1<<9=0x200) \| DEST_INC(1<<4=0x10) \| DEST_WIDTH(1<<5=0x20)` — derived, and asserted by the host check |
| DEBUG error mask | `0x7` | READ_LAST_NOT_SET_ERROR (0), FIFO_ERROR (1), READ_ERROR (2), all W1C; "The error bits are logically OR-ed together and presented as a general ERROR bit in the CS register" (§4.4, F-DM12) |
| full-channel mask | `0x7F` | channels 0–6 are Table 34 CBs and "the 30-bit DMA engines (DMA0-6)"; 7–10 are Lite (the map shows no STRIDE row for them), 11–14 are DMA4, 15 is "exclusively used by the VPU" (F-DM10) |
| ENABLE PAGE / PAGELITE | bits 27:24 / 31:28, reset 0 | "Set the 1G SDRAM ram page that the 30-bit DMA engines (DMA0-6) will access … ( page<<30 \| addr[29:0] )" (F-DM15). **Never written**; the code depends on the reset value and CHECKS the addresses instead |
| the 1 GB limit | `0x40000000` | the same window; a range's last byte must be `< 0x40000000` |
| legacy bus transform | `(p & 0x3FFFFFFF) \| 0xC0000000` | §1.2.4 "Software accessing RAM using the DMA engines must use legacy addresses (between 0xC000_0000 and 0xFFFF_FFFF)" (F-DM9); identical to `am_fb_rpi4.c`'s `ARM_TO_VC_BUS`, and the host check asserts the two agree |
| mask tag | `0x00060001` | firmware property interface, "Get DMA channels": request length 0, response u32, "Bits 0-15: DMA channels 0-15 (0=do not use, 1=usable)" (F-DM10) |
| cache-line stride | 64 bytes | DDI 0487 idiom as R0436 used and VERIFIED it on the board (`am_fb_rpi4_flush`); inherited, not re-derived |
| CB alignment | 64 bytes | the datasheet requires 256-bit (32); 64 is used so no CB shares a Cortex-A72 cache line (ADR-0048 D1) |
| `DMA_RESET_SPINS` | 1000 | **a bound, not a latency claim.** No stored source gives a reset latency, so none is asserted; the loop exists only so a wedged channel cannot hang the one target session |
| the bounded wait | `CNTFRQ_EL0 / 1000` ticks ≈ **1 ms** | see D-4 below |

## 4. Deviations and recorded choices (rule 14)

**D-1 — the mask query lives in `am_fb_rpi4.c`, and `am_dma_rpi4_init` takes
the mask as a parameter.** The spec explicitly leaves this to Gate 3 ("exposed
to the driver, or the query placed in `am_fb_rpi4.c` and its result handed
over — Gate 3's choice, recorded"). Placed in the sink because the sink owns
`g_mbox` and the §16.3 ordering constraint, and because a DMA driver that
depends on the framebuffer driver would be the wrong direction of dependency
(ADR-0008). The query is a private static, shaped exactly like the existing
`am_fb_rpi4_query_health`. Consequence, and the reason this is the better
choice: `am_dma_rpi4_init` became **host-testable** — the channel choice and
the 1 GB bound are now proven by the acceptance test rather than only by the
board.

**D-2 — `am_dma_rpi4_init`'s ranges are INCLUSIVE LAST-BYTE addresses, and the
test is `last < 0x40000000`.** The Gate 3 instruction asks that `0x40000000`
be *rejected* and `0x3FFFFFFF` *accepted*; ADR-0048 D2 states the bound as
`base + height × pitch ≤ 0x40000000`. Those two are the same rule if and only
if the parameter is the last byte rather than one-past-the-end, so that is
what the parameter is, and the header says so. Both authorities are satisfied
exactly.

**D-3 — three diagnostic fields were added to `am_dma_rpi4_t`** (`range_ok`,
`bus_stage`, `bus_fb`) beyond the spec's struct sketch. The spec's own §1
requires them in prose ("both bus addresses are recorded for the diagnostic
line") and ADR-0048 D4 item 1 requires them on the UART; the sketch simply
predates that bullet. They are filled before every early return, so a REFUSAL
prints the addresses that caused it.

**D-4 — the bounded wait is a generic-timer deadline, not an iteration
count.** The spec says "an iteration cap (Gate 3 sizes it from the generic
timer to several lines' worth — ~1 ms — and records the number)". An iteration
count would have to assume a peripheral-read latency, and **no stored source
gives one** (§6.4). So the bound is read from the timer: on the first poll
that finds the channel busy the driver reads `CNTFRQ_EL0` and `CNTPCT_EL0` and
sets a deadline of `CNTFRQ_EL0 / 1000` ticks — **54,000 ticks on the reference
board's 54 MHz counter, ≈ 1 ms, ≈ 20 line times.** The number is therefore the
divisor 1000 in the code and 54,000 ticks on the board. Two consequences,
both stated in the source: the FAST path performs no timer access at all (the
per-line cost stays exactly one `CS` read), and if `CNTFRQ_EL0` ever read 0
the deadline would be the current instant, so the first busy poll would time
out — the line is dropped, the channel reset, the run continues on the direct
draw and `timeouts` says so. Degraded, bounded, visible. The same generic
timer is what `guest.c` times the R0375 run with and what `main.c` paces the
R0438 tone with, on this board.

**D-5 — one line of the run costs a FOURTH peripheral access.** ADR-0048 D4
item 2 asks for a `DEBUG` readback and the `CS` ERROR bit "after the first
line". The sink therefore calls `am_dma_rpi4_sample_debug` once, on the line
after the first armed one (i.e. once the first transfer has been waited to
completion). Every other line costs **exactly three** peripheral accesses —
the poll's `CS` read, the `CONBLK_AD` write, the `CS` write — which is the
enumeration the ADR, the record and the release document all use. The
exception is one line per configuration, and it is recorded here rather than
left to be discovered in a cycle count.

**D-6 — the register map is split between the header and the .c.** The TI bits
are in `am_dma_rpi4.h` because the control block's word 0 is the CLIENT's to
fill (spec §2.2 prefills TI in `am_fb_rpi4.c`); the channel's own registers
and their bits stay private to `am_dma_rpi4.c`. The spec's listing shows them
in one block without assigning files.

**D-7 — `AM_DMA_RPI4_PERIPHERAL_BASE` is overridable.** One `#ifndef` around
the peripheral base, so the host check can point the driver at a .bss array.
The cross build never defines it and compiles the datasheet's address; nothing
else in the file changes behaviour with it. Judged worth one macro: the
alternative was no host evidence at all for a driver whose only runtime is a
session that costs Francesco a boot.

**D-8 — the host arithmetic check exists at all**, though spec §4 says it "is
not owed". It is additive, it lives in the release folder and the one line
that runs it is in `tools/check_rpi4_driver_syntax.sh` (which ADR-0048 D6
already lists), and it substitutes for nothing: §8's VERIFY list is unchanged.
The Gate 3 instruction asked for it explicitly; §7 records what it can and
cannot prove.

**D-9 — two small helpers not named in the spec**: `staging_block_extent`
(with `range_union`) and `dma_prefill_cbs` in `am_fb_rpi4.c`. The first exists
because of F-1 below; the second is spec §2.2's prefill, factored so that the
two inits share it. Neither adds behaviour.

**D-10 — the release document, the state file, ADR-0048 and ADR-0044 are NOT
touched**, per the Gate 3 instruction. Nothing measured here contradicts them.

**No MC68000 or Amiga hardware behaviour was uncertain at any point.** This
release touches no instruction, addressing mode, CCR bit, exception, register
or bus participant of the model: `git diff main..HEAD` does not name
`src/machine/` or `include/aminds/` at all. The uncertainty in this release is
about a BCM2711 peripheral, it was settled against the stored datasheet
extracts for every constant (§3), and the three questions the datasheet does
not answer are ADR-0048's own VERIFY items, restated in §8.

## 5. Findings — measured, recorded, not worked around

### F-1 (a real defect, fixed in `f42e1617`) — the .bss link order is not the source order, and the below-1 GB range was inverted

The first implementation built the staging block's range as "the first
staging byte … the last control-block byte", on the reasonable assumption that
two .bss objects declared next to each other are laid out next to each other.
Reading the linked image says otherwise:

```
0000000000100000 b g_next
0000000000100040 b g_cb        <- SEVEN PAGES BELOW
0000000000107040 b g_stage
```

so `first > last`: the range was empty, and the defensive clamp that noticed
the inversion turned it into a one-byte range — F-DM15's bound would have been
checked against the first staging byte and nothing else. On this board every
address involved is around `0x0010_0000` and the bound holds regardless, so
the defect could only ever have bitten on a configuration that placed .bss
high — which is precisely the case the check exists for. **The extent is now
the order-independent union of the two objects' ranges.**

Two things are worth recording beyond the fix. First, **the acceptance test
did not find this**, and could not have as first written: on the HOST the two
objects land in declaration order, so an assertion over their addresses passes
for the wrong reason (verified — the inverted implementation passes it). That
is why the union is its own function, `range_union`, whose order-independence
is now asserted with plain values. Second, it was found by reading
`aminds_rpi4_boot.elf`'s symbol table while gathering the .bss figure for
these notes — i.e. by an audit step that had no defect-finding purpose.

### F-2 (two holes in the acceptance test, closed in `b30d5075`) — the measured geometry hides two mutations

Mutation testing (§6) showed that with the test's granted geometry — width
912, pitch 3,648, exactly what the board granted — two real defects were
invisible:

* deleting the `n > AM_FB_RPI4_REQ_WIDTH` clamp changed nothing, because the
  granted width already equalled the staging buffers' size. That clamp is
  condition **C-8**'s whole point (a wider granted mode must not overrun
  .bss), so the test now runs a case with a granted width of 1,024;
* computing the row address from `width * 4` instead of the granted `pitch`
  changed nothing, because 3,648 = 912 × 4 on this board. The test now runs a
  case with pitch 4,096.

Both mutations fail the check now (§6, M2 and M3). **The gap was in the test,
not in the driver** — the driver had the clamp and used the pitch — but a test
that cannot see a defect is not evidence that the defect is absent, and this
project records those rather than quietly patching them.

### F-3 (a hole in the implementation, fixed in `738127b8`) — the second init could have left two masters on the framebuffer

`am_fb_rpi4_init` runs twice in the shipped image. Its DMA init resets the
channel on the path where it SUCCEEDS — ADR-0048 D2's intended abort of
anything still in flight from the previous stage — but not on the paths where
it fails. A second init that failed after a first that succeeded (a refused
mailbox query, a mask that changed) would therefore have left the engine
running while the direct-draw fallback started writing the framebuffer: two
masters at once, the one thing D3 forbids. The block now stops the channel
first whenever a previous init had left `dma_path` set. Cost: one `CS` write
on the second init, none on the first.

### F-4 (not a defect; a limitation of the host layer, stated) — the busy/timeout path cannot be exercised here

`am_dma_rpi4_wait_idle`'s bound is the ARM generic timer, and `CNTPCT_EL0` /
`CNTFRQ_EL0` **trap at EL0 under this host's kernel** — measured directly, and
observed the hard way: the first run of the acceptance test died with SIGILL
on exactly that instruction, because a fake `CS` register had been left with
`ACTIVE` set. That failure is itself evidence of one thing (the stall path is
entered when, and only when, `CS.ACTIVE` is set) and a wall in front of
another: the timeout, the counter increment and the fallback switch have **no
host evidence** and are proven only by the target's `timeouts` counter reading
0 — or by its not reading 0. §8 item 4 names it.

### F-5 (an observation for Gate 4, not this release's business) — the shipped image grew more than the PMU image

`build-rpi4/kernel8.img` grows 515,760 → 521,272 (+5,512 bytes) and
`build-rpi4-pmu/kernel8.img` 519,540 → 523,092 (+3,552). The difference is
expected and is not a discrepancy: the R-PO stage — whose new UART text is
most of this release's added strings — sits inside `#ifndef
AM_ENGINE_PROFILE`, so the research image never compiles it. Recorded so that
nobody reads the two deltas as inconsistent.

## 6. Mutation testing

Eleven mutations, applied one at a time to the working tree, the acceptance
test rebuilt and run, the source restored and the tree verified clean after
each (`git status --short` empty). Baseline before the first mutation: 0
failures.

| # | mutation | caught by | failing checks |
|---|---|---|---|
| **M1** | TI prefill loses `SRC_WIDTH` | the TI assertions on both CBs | 2 (+ the summary) |
| **M2** | the `AM_FB_RPI4_REQ_WIDTH` clamp deleted | **nothing, until `b30d5075`** — now the granted-width-1,024 case (F-2) | 1 |
| **M3** | `DEST_AD` from `width * 4` instead of `pitch` | **nothing, until `b30d5075`** — now the pitch-4,096 case (F-2) | 1 |
| **M4** | `ENABLE` written without the read | the read-modify-write assertions, on both inits | 2 |
| **M5** | the ping-pong frozen on buffer 0 | five checks: the CB alternation, the second DEST_AD, both staging buffers' contents | 5 |
| **M6** | the full-channel mask dropped (Lite channels accepted) | the mask 0x0080 case | 1 |
| **M7** | the 1 GB bound `<=` instead of `<` | both "last byte 0x40000000 is rejected" cases | 2 |
| **M8** | the arm's `CS` write loses `INT` | the CS-value assertion | 1 |
| **M9** | the `DEBUG` W1C clear dropped | the DEBUG assertion after init | 1 |
| **M10** | the zero-length guard dropped | the zero-length case and the NULL case after it | 2 |
| **M11** | `range_union` returns `(a_first, b_last)` — the F-1 defect, restored | the two order-independence assertions; **and, in the spelling that leaves parameters unused, the compiler** (`-Werror=unused-parameter`) | 2 |
| **N1** | *not a mutation:* `*last = (a_first < b_first) ? b_last : a_last` | nothing, and nothing can: for two DISJOINT ranges it is the same function. Recorded so the passing run is not read as a gap | 0 |

## 7. The host arithmetic check — what it proves and what it does not

`releases/R0440_Display_DMA_Line_Copy/tests/host/test_dma_arith.c`, **67
checks, 0 failures**, compiled `-std=c17 -ffreestanding -fno-builtin
-mgeneral-regs-only -Wall -Wextra -Werror` (the driver-syntax script's own
flags) and RUN inside `verify`. It compiles both shipped drivers as one
translation unit with the DMA peripheral window redirected at a .bss array, so
every "register" the driver writes is a word the test reads back.

**Proven, on the shipped code paths** (not on a replica): 64-byte alignment
and cache-line separation of both control blocks and both staging buffers;
`sizeof(am_dma_cb_t) == 64`; the constant CB words including `TI ==
0x00000330`, `STRIDE == 0`, `NEXTCONBK == 0` and the two reserved zeros;
`SOURCE_AD` in the `0xC000_0000` window; the channel choice for masks
`0x7FFF → 0`, `0x7FFE → 1`, `0x0080 → none`, `0x0000 → none`; the below-1 GB
check on the framebuffer range AND the staging range, accepting a last byte of
`0x3FFFFFFF` and rejecting `0x40000000`; the `ENABLE` read-modify-write
preserving PAGE, PAGELITE and every other channel's bit; `CS.RESET` and the
`DEBUG` W1C clear actually issued; the whole init idempotent across two calls;
per line, `TXFR_LEN == n × 4` with `n = min(units, width,
AM_FB_RPI4_REQ_WIDTH)` (three geometries), `DEST_AD ==
bus(base + vpos × pitch)` against hand-computed constants and against a pitch
that differs from `width × 4`, `CONBLK_AD` = the CB's bus address, `CS =
ACTIVE|END|INT = 0x7`, the ping-pong alternation, and `lines_dma`; the
ADR-0044 D5 colour mapping unchanged through the staging detour
(`0x0123 → 0x00332211`, R in the low byte); every guard (`vpos ≥ height`,
`units == 0`, NULL line, NULL context) dropping the line and arming nothing;
the fallback path arming nothing and drawing R0436's pixels; the staging
block's extent and `range_union`'s order-independence; and that the two
spellings of the legacy-address transform agree on five sample addresses.

**Not provable here, and not claimed** (§6.4): the busy/timeout path (F-4);
whether a clean to the Point of Coherency is sufficient for this master
(ADR-0048 D4's central VERIFY — no host program can answer it); whether the
firmware offers a channel on this board and which; whether `0xC000_0000` is
the alias this engine wants; any timing whatever, including the one thing the
whole release is about — whether the copy leaving Core 0 shows up in the
ratio. All of those are §8.

## 8. Bare-Metal Target Validation this release will eventually need

**Named, not performed (§5.5, §34.5) — Francesco's session, ONE boot, the
SHIPPED image `build-rpi4/kernel8.img` (not the PMU one), `config.txt`
unchanged.** This is ADR-0048 D4's list, with the exact lines to look for.

1. **The `[R0440] dma:` line after the bands field.** Two lines, shaped:

   ```
   [R0440] dma: mask=0x00007FFF channel=0 bus_stage=0xC0100040 bus_fb=0xFEADD000
           below1G=yes debug=0x00000000 cs_err=0x00000000 stalls=0 timeouts=0 errors=0 lines=313 path=dma
   ```

   *Expected:* a channel in 0–6 (0 preferred — it has the 128-bit read FIFO),
   `below1G=yes`, `debug=0x00000000`, `cs_err` with **bit 8 clear**,
   `stalls=0 timeouts=0 errors=0`, `lines=` the granted height (313 if the
   firmware granted 912×313), `path=dma`. `bus_stage` should be `0xC01…`
   (.bss at ~1 MB) and `bus_fb` `0xFEADD000` if the firmware grants the same
   base as R0436. `mask=0x00000000` means the firmware offered nothing **or
   the query failed**; `path=fallback` means the direct draw ran and the R-PO
   numbers below are not the DMA path's. The stage prints its own reading of
   all this.
2. **The eight-band photograph, through the DMA path** — the coherency proof.
   It must be **pixel-identical to R0436's capture**: same eight colours in
   the same order, same line-aligned edges, orange only at the bottom, no
   seam, **no streak**. A streak means a coherency step is missing (the
   assumption that a `dc cvac` to the PoC is enough for this master); a wrong
   colour means an addressing error, since the mapping did not change. *What
   the photograph cannot show* (ADR-0048 D4 item 3): the bands are static and
   the framebuffer is never cleared, so a dropped or late line is invisible in
   it — `lines` and the counters are the completeness detector, not the
   picture.
3. **The R-PO block's five runs**, each followed by its own counters:

   ```
           [run] steps=… cck=… wall_ms=…
           [dma +fb] path=dma lines=… stalls=0 timeouts=0 errors=0
   ```

   *Expected:* on `+fb` and `+fb+audio`, `lines` ≈ `cck / 227` (one armed line
   per published line — roughly 5.9 × 10⁵ for the busy guest's run; the
   arithmetic, not a measurement), `stalls=0` (a 3.6 KB copy has a whole line
   time plus a conversion to finish), `timeouts=0`, `errors=0`; on the three
   `none` controls, `lines=0` (no sink attached). **A non-zero `stalls` is not
   a failure but the first lever**: ADR-0048 D1 names raising `PRIORITY`
   before anything else. A non-zero `timeouts` means the run fell back to the
   direct draw part-way and the `+fb` figure is not the DMA path's.
4. **Validity, then the numbers** — the stage prints both rules. The three
   `none` controls must be flat within ±1 and none below 124, or the block is
   void. Then `+fb ≥ 118` at identical workload is **this release's own
   acceptance**, read BEFORE the rule; if it is not met the DMA path is not
   shipped (`dma_path` forced to 0 on the branch, the driver kept and
   unarmed). Then ADR-0048 D5's three cases on `+fb+audio`. **None of that is
   read here**; Gate 5 reads it.
5. **The `_Static_assert` on `sizeof(am_machine_t)`** holds in the image
   actually booted — the cross build compiles it, which is the strongest
   host-side evidence available and is not the same thing as running it.

Nothing else. The release adds no register to the model, no bus participant,
no interrupt, and no HAL boundary: `am_display_sink.h` is untouched.

## 9. Verification

| check | before (`d834c8ff`, measured in a worktree) | after (the branch head) |
|---|---|---|
| `cmake --build build --target verify` | **28,684 [PASS] / 0 [FAIL]**, exit 0 | **28,752 [PASS] / 0 [FAIL]**, exit 0 |
| the delta | — | **+68**: the acceptance check's 67 lines and its one summary `[PASS]`. **No frozen suite, no golden and no model test moved** |
| `tests/machine/test_display_sink.c` (the host mock) | green | **green, file unmodified** |
| `tests/machine/test_audio_sink.c`, every chipset/CPU/timing suite | green | green, files unmodified |
| `tools/check_rpi4_driver_syntax.sh` (inside `verify`) | green | **green** — now also over `am_dma_rpi4.c`, and running the acceptance check |
| `cmake --build build-rpi4` | green | **green** |
| `cmake --build build-rpi4-pmu` | green | **green** |
| `cmake --build build-rpi4 --target verify` (the image checks) | green | **green — 14 [PASS] / 0 [FAIL]** |
| `sizeof(am_machine_t)` | 1,319,016 | **1,319,016, unchanged** — the `_Static_assert` compiles in both cross builds and inside `verify`; nothing in the model moved |
| `git diff --stat main..HEAD` | — | `src/hal/rpi4/` (6 files), `tools/check_rpi4_driver_syntax.sh`, the release's own `tests/host/` — **and nothing else** |

**The shipped kernel is not byte-identical, and is not expected to be:**

| image | before | after |
|---|---|---|
| `build-rpi4/kernel8.img` | 515,760 bytes, `d1d4834c7d0a19e68f2152cd1ffcc64501c290fa7a454252cf677dcfd6f0a1c8` | **521,272 bytes**, `842ae5c7bc7b015fd94d2bd496dd4f543270b7322626bcf26b78411ed09dbe35` |
| `build-rpi4-pmu/kernel8.img` | 519,540 bytes, `ec2b615ee9553d93a3f28f5ef3f6d67abdaf7877115eb5c8cb506425e3bf7415` | **523,092 bytes**, `6fed4697388172f2c2973a2ec935b8b5cd8bac55351ed3a5976a3e13b80a57b8` |

(The two deltas differ for the reason in §5, F-5.) Both builds emit only the
notes R0438 and R0439 already recorded as pre-existing — `freestanding.c`'s
`-Wstringop-overflow` LTO diagnostic and the linker's `LOAD segment with RWX
permissions` — from files this release does not touch. **No warning comes from
any file this release wrote**, under `-Wall -Wextra -Werror
-mgeneral-regs-only`.

**.bss**, measured from the linked image: **1,479,144 → 1,489,136 bytes
(+9,992)**. This release's own objects account for 7,432 of that (two staging
lines 2 × 3,648, two control blocks 2 × 64, `g_next`); the balance is the
padding the 64-byte alignments force around the neighbouring objects. Placement
(and the reason F-1 matters): `g_next` at `0x00100000`, `g_cb` at `0x00100040`,
`g_stage` at `0x00107040` — **both 64-byte aligned in the actual image**, and
both about 1 MB up, four hundred times below the 1 GB bound.

## 10. What is left open

* **The target session** (§8) — Francesco's, by rule. Everything this release
  claims about cost, coherency and completeness is decided there.
* **ADR-0048 D5's rule and this release's own acceptance** — applied at Gate 5
  on the captured numbers, not here.
* **The one-line lag and the un-awaited last line of each field** — stated
  properties (ADR-0048 D1), immaterial under D3's tear-on-scan-out policy, and
  the pacing release's to revisit when it takes on swap.
* **Alternative (I), the 2D-mode batching lever**, and the 16-bpp lever — the
  two recorded next moves if the per-line clean turns out to dominate. Neither
  is implemented, by design.
* **`CLAUDE.md`'s `effortLevel` claim** — untrue of the settings files as they
  stand; outside this release's bounds, carried forward again (R0439 recorded
  it too).
* **Nothing was left uncertain about MC68000 or Amiga hardware behaviour**, and
  nothing about the BCM2711 was guessed: every constant is §3's table, and the
  three questions the datasheet does not answer are §8's VERIFY items.
