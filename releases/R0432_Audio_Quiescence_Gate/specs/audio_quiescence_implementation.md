# R0432 — Technical Specification: the audio quiescence gate

**Gate:** 3 — Acceptance Test Definition and Implementation (Manifest
§5.1, §5.5, §6.5). Written BEFORE any implementation code and before
any test code, per §4.1.
**Branch:** `release/r0432-audio-quiescence-gate`, cut from `main` at
`689e5e2`.
**Authority (§11.1):** Manifest → `R0432_Audio_Quiescence_Gate.md` →
**ADR-0041, RATIFIED by Francesco 2026-09-04** ("i ratificate, go
ahed"), together with the **AMENDMENT to ADR-0029 D7** the same act
ratified → the acceptance tests → the code. This document adds NO
decision. It restates ADR-0041 D1–D5 by D-number with the code-level
rendering each needs to compile, inside D5's bounds, and marks
**[READING]** every place the ADR was silent or under-determined and a
choice had to be made to produce compilable, testable code. Every
[READING] takes the rendering with the least invented state (§6.4) and
is repeated in the Gate 3 notes for Gate 4 to review.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation decided once
by R0432's Gate 0 dependency analysis (*"Opus for Gates 2 and 3,
decided once here"*). Settings actually read, not assumed: this
repository's `.claude/settings.json` carries a `permissions` block and
**no model pin**; the user-level `~/.claude/settings.json` carries
`permissions`, `"model": "opus"` and `"agentPushNotifEnabled"`, and
**no `fallbackModel` and no `effortLevel` key** — so the effort actually
in force cannot be observed from inside the session and is recorded as
**unobserved** rather than claimed (the R0426–R0431 precedent, and
attempt 1's O-1 / attempt 2's O-4 carried forward for the twelfth
consecutive time). No fallback was observed.

**Authority boundary.** Host-testing layer only. **No Bare-Metal Target
Validation is performed or simulated** — that step is Francesco's alone,
and ADR-0041 D5 obligation 9's target figure is explicitly owed to
RTF-3's shared campaign, his session. The release is **not** declared
frozen; Gates 4 and 5 remain separate, explicit steps. The branch is
not merged and not pushed.

---

## S-1 — What this release makes the machine do

Nothing, observably. That is the whole content of the release and the
reason it needs a per-colour-clock golden rather than a behavioural
assertion: the deliverable is an **equivalence**, and the acceptance
suite's job is to try to falsify it.

Since R0413 `aud_tick` has evaluated four audio channels on every
colour clock — a slot compare, `aud_service`, `aud_arc` — whatever the
channels are doing. After this release a channel that is **quiescent**
is skipped, and quiescent is defined so that the skipped evaluation is
provably a no-op:

> **quiescent(x)** ⟺ `aud_state[x] == AM_CHIPSET_AUD_IDLE`
> **and** `!aud_on(chipset, x)` **and** `aud_percnt[x] == aud_per[x]`
> (ADR-0041 D1)

The third term is the one attempt 1's B-1 found missing: the three exit
arcs into 000 carry no actions (ADR-0029 D2), and 011→000 fires at
perfin, so a channel can **enter** 000 with `aud_percnt == 1`; the idle
self-arc's `percntrld` on the next colour clock is then real work the
ungated model performs, and R0413's own suite asserts it.

The cache of that predicate is one byte, `aud_quiet`, bit x per channel.
When all four bits are set `aud_tick` returns at its first line, which
is what the R0362 guest — a machine that plays no sound — does on every
one of its 134,782,603 colour clocks.

## S-2 — D1 rendered: the state, its C type, its placement, its reset

**The field.** `uint8_t aud_quiet;` in `am_chipset_t`
(`include/aminds/am_chipset.h`), placed **immediately after
`uint8_t aud_datpend[4];` and before the `adkcon` block** — i.e. at the
end of the audio field group, in the position ADR-0041 D1's placement
argument and Gate 2 attempt 2's C-4a measurement both assume.

*[READING R-1] The ADR fixes that the field lives inside
`am_chipset_t` and says why (the cross-instance `memcmp` determinism
suites compare whole machines; two machines in the same state must
carry the same mask), but not its offset. It goes after the audio
block's own fields because that is where the reviewer measured it and
because a derived scalar belongs beside the state it is derived from —
the same placement `dma_slot_taken` and `bpl_claimed` have.*

**Its size cost is MEASURED, never predicted** (D5, attempt 2's C-4a).
The reviewer measured `sizeof(am_machine_t)` **unchanged at 1,319,000**
on host gcc and on `aarch64-linux-gnu-gcc`, the byte landing in existing
padding. Gate 3 re-measures with its own `_Static_assert` build:

* if the figure is unchanged, `src/hal/rpi4/main.c` and
  `src/hal/rpi4/mmu.h` are **not edited at all** — there is nothing to
  update, and editing them would be a change with no reason (§6.5);
* if the figure moves, both files state whatever the compiler says,
  read off a failing build, exactly as R0428–R0431 did.

**Reset.** `am_chipset_reset` gains **its own line**,
`chipset->aud_quiet = 0x0Fu;`, in the audio block. It is 0x0F and not 0
because after reset every channel is in 000 (`aud_state = IDLE`), DMACON
is 0 so `aud_on` is false, and `aud_percnt == aud_per == 0` — all three
terms of the definition hold for all four channels. The line carries its
own comment: this is a **derived** value, and it is written explicitly
rather than left to a re-derivation because the first colour clock after
reset must already skip.

**The invariant, in ADR-0041 D1's own two parts (attempt 2's C-2):**

* **SOUNDNESS**, at every instant: bit x set ⟹ definition(x) true. This
  is what the equivalence needs, and it is what the acceptance suite
  asserts at every colour clock of every scenario.
* **COMPLETENESS**, conditional: bit x == definition(x) at the end of any
  tick in which nothing wrote that channel's inputs after `aud_tick`'s
  point in the engine order. It is conditional because ADR-0029 D7's
  write-ordering contract puts a Copper MOVE *after* `aud_tick`, and
  because D2's invalidation rules are deliberately over-approximate: a
  value-neutral write (AUD0VOL, or a DMACON write that touches only
  BPLEN) clears a bit whose definition is still true, and the bit
  returns at the next arc.

Over-approximation is the safe direction and the only one D2's cheap
rules can produce. Under-approximation — a set bit whose definition is
false — is the direction that would break the equivalence, and it is
the direction soundness forbids at every instant.

## S-3 — D2 rendered: the invalidation sites

Four sites clear, one site sets, one site assigns directly. Nothing
else touches `aud_quiet`.

**(a) The DMACON write**, at the shared SET/CLR tail of
`am_chipset_custom_write` (`src/machine/am_chipset.c`), guarded on the
select in R0417's three-clause idiom's shape, immediately after the
`ser_ovrun` clause and before `derive_ipl`:

```c
if (reg == (uint8_t)AM_CHIPSET_CUSTOM_DMACON) {
    chipset->aud_quiet = 0u;
}
```

All four bits, unconditionally — the cheap, over-approximate rule the
ADR chose. `aud_on` is `DMAEN && AUDxEN` and both live in this one
register, so a write can change the answer for any channel; the next
colour clock's arcs re-derive the four bits. This is **the tail's second
engine-state write** and is named as such in the comment, the way R0417
named the first (Manifest §16.3: a new coupling is named, not
discovered).

*[READING R-2] The guard is one clause, not three. R0417's OVRUN clear
needs three because node01A3 makes it specific to a CLEAR of one named
bit; here every DMACON write of either polarity can change `aud_on`,
and narrowing the guard would be inventing a rule the source does not
state. The shape — a `reg ==` test at the tail, before `derive_ipl` — is
R0417's; the arity is this decision's own.*

**(b) The six AUDx registers of channel x** (LCH, LCL, LEN, PER, VOL,
DAT), inside the single `case` block that already handles all six:

```c
chipset->aud_quiet &= (uint8_t)~(1u << channel);
```

placed **immediately after `channel` is computed and before the inner
`switch`**, so that it covers all six registers including AUDxDAT, whose
branch returns early and never reaches the inner switch's tail.

*[READING R-3] Position within the case. The ADR says "the six AUDx
registers … `aud_quiet &= ~(1 << x)`" and does not say where in the
case. Before the inner switch is the only position that is one
statement for all six: AUDxDAT's branch `return`s from inside the
switch (it must, to run `derive_ipl` itself), so a clear placed after
the switch would silently miss the one register that can change the
channel's STATE inside the write. Clearing early is always sound — a
cleared bit asserts nothing.*

This site is also what catches **the attach delivery**: `aud_attach`
delivers channel x's word into channel **x + 1** through `aud_deliver`,
which composes an `AM_CHIPSET_CUSTOM_AUD0LCH + 6·channel + kind` select
and calls `am_chipset_custom_write` — ADR-0029 D5's "one spelling,
three writers". The delivery therefore arrives at this very case and
clears the receiving channel's bit. The code comment says so, and Gate
3 verifies the routing by grep rather than by assertion (D5's own
instruction) — see S-7.

**(c) After every `aud_arc` call**, one line in `aud_tick`:

```c
aud_requiet(chipset, channel);
```

a small file-static helper that writes the definition into the bit. This
is **the only place a bit is SET**. `aud_arc` itself is untouched: it
has one call site and eight `return` statements, and ADR-0029 D2's
arc-by-arc transcription is not disturbed (attempt 1's C-3).

```c
static void aud_requiet(am_chipset_t *chipset, unsigned channel)
{
    uint8_t bit = (uint8_t)(1u << channel);

    if (chipset->aud_state[channel] == (uint8_t)AM_CHIPSET_AUD_IDLE
            && !aud_on(chipset, channel)
            && chipset->aud_percnt[channel] == chipset->aud_per[channel]) {
        chipset->aud_quiet |= bit;
    } else {
        chipset->aud_quiet &= (uint8_t)~bit;
    }
}
```

*[READING R-4] The helper is a function, not an inline expression in
`aud_tick`. D1 calls the mask "a cache of that definition, never a
decision of its own", and a definition that exists once, in one
function, is the only form under which a reader can check the cache
against the predicate without reading the tick. It also makes the
mutation "the re-derivation placed before the arc instead of after" a
one-line move rather than a rewrite.*

**(d) `am_chipset_reset`** assigns `0x0Fu` directly (S-2).

**Not invalidated, with the reason stated (F-AQ5):** ADKCON writes (an
attach bit's consequence for a quiescent channel is a PER/VOL write that
arrives through (b); the bits themselves are read only by the main-loop
arcs and by `aud_attach`, never by a channel in 000); INTREQ writes
(`aud_ip` gates only the write-triggered direct-mode entry and the
main-loop exits); and a channel's own arcs while not quiescent, which
re-derive the bit at every clock through (c), so a transition **into**
000 sets the bit on the same clock it happens — when the third term
allows.

## S-4 — D3 rendered: the tick

```c
static void aud_tick(am_chipset_t *chipset, const struct am_timing *timing,
                     const struct am_memory *storage, int *changed)
{
    unsigned channel;

    if (chipset->aud_quiet == 0x0Fu) {
        return;
    }
    for (channel = 0u; channel < 4u; channel++) {
        if ((chipset->aud_quiet & (uint8_t)(1u << channel)) != 0u) {
            continue;
        }
        if (timing->hpos
                == (uint16_t)(AM_CHIPSET_AUD_SLOT0 + (uint16_t)(2u * channel))) {
            aud_service(chipset, channel, storage);
        }
        aud_arc(chipset, channel, changed);
        aud_requiet(chipset, channel);
    }
}
```

The mask is **read per iteration, never snapshotted before the loop**
(D2 dependency (iii)): channel x's attach delivery clears channel
x + 1's bit in the same colour clock, and the ascending order is what
makes that clear land before the receiving channel's own iteration
reads it.

Skipping `aud_service` is exact: its early return is
`aud_dr == 0 || !aud_on`, the second holds by definition of quiescent,
and the return precedes every side effect including the
`dma_slot_taken` write. A pending `aud_dr` left behind by a 001→000
exit stays pending in both models until DMA is re-enabled, at which
point the DMACON write clears the bit and the 000→001 arc re-raises the
request as before.

## S-5 — The two comments ADR-0029 ratified, and what happens to them

Both live in `aud_tick`'s header block, which D5 opens.

**(i) "No enable gate wraps this loop…" — ANNOTATED, NOT DELETED.** The
sentence stays true of the arcs and is sharpened: the gate added here is
keyed on the channel's **state** (000) plus its DMA-off condition plus
the period-counter equality, never on DMAEN or on SPREN's shape. A
channel in the main loop with DMA off still runs to its own exit arc —
node00E1's documented behaviour, and the case the sentence protects.

**(ii) "THE ORDER AMONG THE FOUR CHANNELS IS FREE …" — CORRECTED.** Its
stated reason — *"a back-up latch neither channel's arcs read within the
same colour clock"* — is **false**: the 000 self-arc **is** a reload
point and it is in the same colour clock (Gate 2 attempt 2's witness W4;
the reversed-loop rebuild diverges on 321 of 600 colour clocks and never
re-converges). The corrected comment states that the order is
**ASCENDING and load-bearing**, that it was already load-bearing at
R0413 through the attach delivery, and that R0432 adds a second
dependency on it (the mask read per iteration). This is the ADR-0029 D7
amendment Francesco ratified together with ADR-0041, and the ADR itself
is amended in place at Gate 3 (S-8).

## S-6 — D4 rendered: the audio-state golden

**Location:** `tests/machine/frozen/audio_state_<scenario>.golden`.

*[READING R-5, and a discrepancy inside the ADR, disclosed rather than
resolved silently.] ADR-0041 D4 names `tests/machine/frozen/` twice, in
the paragraph that closes attempt 2's O-2 and gives the reason (the
"frozen" name the project's one existing golden already uses,
`tests/execution/frozen/rulez68k.golden`, placed with the machine suites
that generate and check them). D5's file list and Consequences still say
`tests/machine/golden/`, the pre-O-2 wording. The later, reasoned text
wins; the earlier is a residual of the condition pass. Recorded in the
Gate 3 notes as rendering R-5 so Gate 5's clean-text step fixes the two
stale mentions rather than discovering them.*

**Format:** text, one record per line, one record per colour clock,
fields separated by single spaces, all values in lower-case hexadecimal
with no `0x` prefix and no padding. Field order, exactly D4's:

1. `cck` — `am_timing_t.cck`, the machine's own colour-clock counter;
2. for channel 0, 1, 2, 3 in that order, the **fourteen ADR-0029 D1
   fields in D1's order**: `lc len per vol dat ptr lencnt percnt outbuf
   state dr dmasen intreq2 datpend`;
3. `adkcon`;
4. `dmacon & 0x020F` (DMAEN + the four AUDxEN);
5. `intreq & 0x0780` (the four audio bits);
6. `dma_slot_taken`;
7. the IPL `am_chipset_ipl` reports (its `out_level`; a non-OK status is
   recorded as `ff`, a value the u8 level can never take).

62 fields per record. The header of each file is **two comment lines**
beginning `#`: the scenario's name and its record count. The check mode
compares the whole file byte for byte, including the header.

**Driver:** the new suite's scenario functions, each a deterministic
register script on a freshly reset machine (`memset` + `am_machine_init`,
the R0413 idiom), with the Copper parked on a WAIT that never wakes.
Machine time advances **only** through `am_bus_elapse(&m->bus, 1u,
&m->memory)`, one colour clock at a time; nothing writes `timing.hpos`
or `timing.vpos`.

*[READING R-6] Where a scripted register write lands within a colour
clock. Each scenario is `{setup, script, length, sample}`. The script
callback runs **before** the `am_bus_elapse` of the colour clock it names
and writes through `am_chipset_custom_write` directly, which costs no
machine time — R0413's `chip_write` idiom, the only one under which a
register can be written at an exactly known colour clock. The record is
taken **after** the elapse. Stated because the alternative (writing
after the elapse) would shift every scripted write by one clock and
change the golden.*

**Length bound:** two PAL frames per scenario, 141,648 records
(2 × 312 × 227). This is a **bound**; each scenario states its own
length, chosen to cover its behaviour with margin. The 100-frame idle
scenario is sampled once per line (`hpos == 0`), 31,200 records.

**Scenarios**, the fifteen D4 names:

| # | file stem | what it is | length (CCK) |
|---|---|---|---|
| 1 | `start` | R0413 group 2's driver: channel 0, marker block, LEN 4, PER 447, enabled at a known clock | 4,000 |
| 2 | `cadence` | group 3: channel 1, LEN 4, PER 200, the first pass and its restart | 4,000 |
| 3 | `mainloop` | group 4: node00DA's sixteen-word table at node00DD's stated minimum period 124 | 6,000 |
| 4 | `chaining` | group 5: block A, then AUDxLC/AUDxLEN rewritten at the latch interrupt → block B | 12,000 |
| 5 | `endis` | group 6: enable, run, **DMA off mid-output**, re-enable | 8,000 |
| 6 | `direct` | group 7: direct mode, DMA off, AUDxDAT written per word | 4,000 |
| 7 | `attach` | group 8: ADKCON ATPER0 + ATVOL0, channels 0 and 1 both running | 8,000 |
| 8 | `sinewave` | node02D9's listing: LEN 4, VOL 64, PER 447, its own eight sample bytes (reused from `test_audio_dma.c`, which is not modified) | 8,000 |
| 9 | `peridle` | AUDxPER written while idle — the stale-then-reload sequence, four times at different offsets | 600 |
| 10 | `dmatoggle` | DMACON AUD0EN toggled at **every** colour clock of one line, then two quiet lines | 700 |
| 11 | `drpending` | a channel left with `aud_dr` pending by 001→000, then re-enabled | 3,000 |
| 12 | `idle100` | 100 PAL frames with nothing enabled, **sampled once per line** | 31,200 records |
| 13 | `b1witness` | the B-1 witness: 011→000 at perfin, `aud_percnt` reading 1 on the exit clock and `aud_per` on the next | 4,000 |
| 14 | `attachquiet` | the attach delivery into a **quiescent** channel x + 1 (D2's dependency (iii)) | 4,000 |
| 15 | `directip` | obligation 6: an AUDxDAT write with no AUDxIP pending, and one with AUDxIP pending, each followed by a DMA enable | 4,000 |

**Commit order (D4, attempt 2's C-6).** The goldens land in their own
commit whose **parent is the last commit before any engine edit**. Gate 3
records that parent's hash and the goldens' sha256 in the notes. The
generator is run **twice** from the same unmodified build into two
directories and the two are diffed, to show the generator's own
determinism before anything is frozen.

**Second instrument, re-labelled (attempt 1's C-5):** the R0396 per-cycle
bus trace records granted CPU bus cycles only and is BLIND to audio DMA.
It is a **non-interference** check — one PAL frame, channel 0 playing,
two offsets, the CPU's cycles and grants identical pre and post — and
the audio DMA's own timing is covered by the golden's `dma_slot_taken`
and `aud_ptr` per clock.

**Third: `test_audio_dma.c` unchanged and green.** The file is not
modified by this release, by ADR-0041 D5's explicit bound.

## S-7 — Acceptance tests: `tests/machine/test_audio_quiescence.c`

One new suite, two modes.

* `test_audio_quiescence --generate <dir>` — runs every scenario and
  writes `<dir>/audio_state_<stem>.golden`. Exit 0 on success.
* `test_audio_quiescence` (no arguments) — the mode `verify` runs:
  every scenario replayed and compared **byte for byte** against
  `tests/machine/frozen/audio_state_<stem>.golden` (located through the
  `AM_SOURCE_DIR` compile definition, the `test_cpu_move_matrix`
  precedent), plus the assertion groups below. `[PASS]`/`[FAIL]` lines
  in the codebase's own style; a non-zero exit on any failure.

The groups, one per ADR-0041 D5 obligation:

* **G1 — the goldens (obligation 1).** Fifteen scenarios, each a check:
  the replayed record stream is identical to the frozen file. A
  mismatch prints the first differing record index and both records.
* **G2 — soundness at every colour clock (obligation 2).** Every
  scenario is replayed a second time with a per-colour-clock check: for
  each channel, `(aud_quiet >> x) & 1` set ⟹ the definition holds. One
  `CHECK` per scenario reporting the first violating (cck, channel), so
  a failure names the instant.
* **G3 — completeness at the end of a tick with no later write
  (obligation 2).** In the same replay, on every colour clock on which
  the scenario's script wrote nothing, `((aud_quiet >> x) & 1) ==
  definition(x)` for all four channels. Scenarios whose script writes on
  every clock (`dmatoggle`) are exercised on their quiet clocks only,
  and the check says so.
* **G4 — the reset value, directly (obligation 2, attempt 2's C-2).**
  `aud_quiet == 0x0F` immediately after `am_machine_init`/
  `am_chipset_reset`, on a freshly composed machine and on a machine
  driven into a non-quiescent state first and then reset. Soundness
  alone does not catch a reset that leaves the mask 0; this does.
* **G5 — the three exits into 000, separately (obligation 7, attempt 2's
  C-3).** After **011→000** at perfin: `aud_percnt == 1` on the exit
  clock, the bit **0** (with `aud_per != 1`), and `aud_percnt ==
  aud_per` with the bit **1** one clock later. After **001→000** and
  after **101→000**: `aud_percnt == aud_per` already, the bit **1** on
  the exit clock itself.
* **G6 — AUDxPER while idle (obligation 7).** After the write the bit is
  0 and `aud_percnt` is stale; after the next tick `aud_percnt ==
  aud_per` and the bit is 1.
* **G7 — direct mode (obligation 6).** (a) an AUDxDAT write with DMA off
  and **no** AUDxIP pending enters 010 inside the write and raises
  AUDxIR on that same clock; (b) a write with AUDxIP **pending** sets
  `aud_datpend`, leaves the channel in 000, and the channel re-quiesces
  after one clock; (c) from (b), **enabling DMA** drives 000→001 and
  then 001→101 on the first clock with no word fetched, because
  `datpend` is still set — ADR-0029's behaviour, asserted here because
  obligation 6 names it, not because this release introduces it.
* **G8 — DMA off mid-output (obligation 5, node00E1).** A channel in
  010/011 with AUDxEN cleared is **not** quiescent, keeps running its
  arcs, and reaches its own exit arc — the case ADR-0029's comment
  protects and the case a DMAEN-keyed gate would break.
* **G9 — the attach delivery into a quiescent channel (D2's dependency
  (iii)).** Channel 0 attached (ATPER0/ATVOL0) with channel 1 quiescent:
  the delivery clock clears channel 1's bit **and** channel 1's own
  iteration in the same colour clock consumes the delivered period —
  `aud_per[1]` and `aud_percnt[1]` both take the delivered value on the
  delivery clock, which is W4's own witness and what the ascending order
  buys.
* **G10 — R0413's suite unchanged (obligation 3).** Not asserted here:
  `test_audio_dma.c` is not modified and its own `verify` run is the
  evidence. Stated in this list so the omission is deliberate.
* **G11 — the R0396 non-interference trace (obligation 4).** One PAL
  frame with channel 0 playing, two offsets; the CPU's granted bus
  cycles identical pre and post. Run as a Gate 3 procedure against the
  two builds (S-9), not as an in-suite assertion, because "pre" is a
  build that does not exist after the merge.

**Bare-Metal Target Validation this release will eventually need, named
and NOT performed (Manifest §5.5; ADR-0041 obligation 9).** The host
figure in S-9 is a **proxy**. What the target owes, and what only
Francesco can run on the Raspberry Pi 4: the same R0362 guest under
`aminds_rpi4_boot.elf`, wall-clock per modelled second before and after
this change, on the reference hardware, folded into RTF-3's shared
validation campaign. Nothing in this release claims a target figure, and
no target execution was attempted or simulated.

## S-8 — Bounds: every file this Gate may touch

ADR-0041 D5's list, and no other file.

| file | what happens |
|---|---|
| `include/aminds/am_chipset.h` | the `uint8_t aud_quiet` field with its doc paragraph; `aud_tick`'s description where the header carries one |
| `src/machine/am_chipset.c` | `aud_requiet`; `aud_tick`'s gate and its two corrected/annotated comments; the DMACON tail clear; the AUDx case clear; the reset line; the `:515` "fifty-seven fields" re-wording |
| `src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h` | **only if the measured `sizeof(am_machine_t)` changes** (S-2) |
| `tests/machine/test_audio_quiescence.c` | new |
| `tests/machine/frozen/audio_state_*.golden` | new, fifteen files |
| `CMakeLists.txt` | the executable, the `AM_SOURCE_DIR` definition, `add_test`, the `verify` command, the `verify` DEPENDS list |
| `releases/R0432_Audio_Quiescence_Gate/` | this spec, the Gate 3 notes |
| `docs/adr/0029-audio-dma.md` | the D7 **amendment** (a ratification act, not an annotation), the D5 note, the sharpened "no enable gate" reasoning |
| `docs/adr/0041-audio-quiescence-gate.md` | a Gate 3 annotation block appended to Status; the ratified text is not rewritten |

**`tests/machine/test_audio_dma.c` is NOT modified.** ADR-0041 D5 says
so twice, and its five "fifty-seven fields" hits are dispositioned
unchanged: the count of ADR-0029 D1's fields is not changed by a field
of ADR-0041's.

**The sweep** (D5's claim-verification instruction), run across `src/`,
`include/`, `tests/`, `docs/adr/` and the two state files, on the terms:
`aud_tick`, `aud_quiet`, `no enable gate`, `freeze switch`, `AUDxON`,
`percntrld`, `every colour clock`, `fifty-seven|FIFTY-SEVEN` (eight hits
expected: five in `test_audio_dma.c`, `am_chipset.h:62` and `:1713`,
`am_chipset.c:515`), `order among`, and `free` near `aud_tick`. Every hit
dispositioned in the Gate 3 notes. The routing claim of S-3(b) — that
`aud_deliver` reaches the AUDx write case — is verified by grep and the
result stated in the code comment.

## S-9 — The two figures and the two builds

**The host proxy (obligation 8).** `timed68k` in a Release build, three
runs **before** the gate (at the goldens commit) and three **after**,
in the same session on the same host. Reported as medians and as
ns/CCK over the guest's 134,782,603 colour clocks, and labelled the
**host proxy** — not a target figure. ADR-0041's expectation is a
saving of about 7.0 ns/CCK (the `NO_AUDIO` variant), with all four
channels idle.

**The cross build.** `cmake --build build-rpi4` compiles the freestanding
HAL and therefore evaluates the `_Static_assert` on
`sizeof(am_machine_t)`. The measured figure is stated in the notes
whether or not it moved.

**Mutation testing (obligation 10).** Every mutation ADR-0041 D5
obligation 10 lists, including attempt 2's three additions, applied to a
working tree, the affected suites rebuilt and run, the catching
assertion or golden named, the source restored and verified
byte-identical. The list is in the notes.

## S-10 — Out of scope, restated so the tests do not drift

No arc changes. No new convention about audio behaviour. No Denise gate
(R0433's, its own Gate 2). No serial gate. No next-event scheduling. No
change to `aud_service`, `aud_arc`, `aud_attach`, `aud_deliver` or
`aud_dat_write_event`. No target measurement. No freeze.
