# R0433 — Technical Specification: the Denise quiescence gate

**Gate:** 3 — Acceptance Test Definition and Implementation (Manifest
§5.1, §5.5, §6.5). Written BEFORE any implementation code and before
any test code, per §4.1.
**Branch:** `release/r0433-denise-quiescence-gate`, cut from `main` at
**`026a8d8`** — R0432's Gate 5 freeze commit, a DOCUMENTATION-ONLY
descendant of the `86c01be` the task named (`git diff --stat 86c01be
026a8d8` touches `docs/adr/0041-audio-quiescence-gate.md` and
`releases/R0432_Audio_Quiescence_Gate/docs/adr_history.md` and nothing
else; `src/`, `include/` and `tests/` are byte-identical). Recorded
rather than silently taken: the goldens' provenance claim rests on
which engine wrote them, and this is that engine.
**Authority (§11.1):** Manifest → `R0433_Denise_Quiescence_Gate.md` →
**ADR-0042, RATIFIED by Francesco 2026-09-04** ("i ratificate, go
ahed") **as it stands after Gate 2 attempt 2** → the acceptance tests →
the code. This document adds NO decision. It restates ADR-0042 D1–D5 by
D-number with the code-level rendering each needs to compile, inside
D5's bounds, and marks **[READING]** every place the ADR was silent or
under-determined and a choice had to be made to produce compilable,
testable code. Every [READING] is repeated in the Gate 3 notes for Gate
4 to review.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0433,
decided once by Gate 0's dependency analysis ("Opus for Gates 2 and
3"). Both settings files were READ, not assumed: this repository's
`.claude/settings.json` carries a `permissions` block and **no model
pin**; the user-level `~/.claude/settings.json` carries exactly three
keys — `permissions`, `"model": "opus"` and `agentPushNotifEnabled` —
and **no `fallbackModel` and no `effortLevel`**, so the effort actually
applied cannot be observed from inside the session and is recorded as
**unobserved** rather than claimed. This is the thirteenth consecutive
record of it, and it means `CLAUDE.md`'s claim that the user file
"already forces `effortLevel: max` globally" remains untrue of the
files as they stand. No fallback was observed.

**Authority boundary.** Host-testing layer only. **No Bare-Metal Target
Validation is performed or simulated** — that step is Francesco's
alone, and ADR-0042 D5 obligation 9's target figure is explicitly owed
to RTF-3's shared campaign, his session. The release is **not** declared
frozen; Gates 4 and 5 remain separate, explicit steps. The branch is
not merged and not pushed.

---

## S-1 — What this release makes the machine do

Nothing, observably. That is the whole content of the release and the
reason it needs a per-colour-clock golden rather than a behavioural
assertion: the deliverable is an **equivalence**, and the acceptance
suite's job is to try to falsify it.

Since R0427 `den_tick` has run four hires periods on every colour clock
— six serializer taps, a colour selection, eight sprite converter
steps, a merge and a fifteen-bit collision test — whatever the
serializers, histories and converters hold. After this release the
periods of a colour clock on which those outputs are **constants** skip
the steps that compute them and write the constants directly, in two
independent halves:

> **playfield quiet** ⟺ `den_sr_left == 0` **and** `den_out == 0`
> **and** `den_hist[0..5]` all 0 (ADR-0042 D1)
>
> **sprites quiet** ⟺ `spr_armed[0..7]`, `spr_sr_left[0..7]` **and**
> `spr_out[0..7]` all 0 (ADR-0042 D1; the third term is attempt 1's
> B-2)

Under the first, every serializer tap reads 0 for any BPU and any
BPLCON1, so `b = 0`, `code = 0` and `den_colour(0)` is `den_color[0]`
in every one of the four colour paths — the skip writes `den_color[0]`
and keeps `den_hold`'s single assignment site. Under the second, no
converter can reload (none armed), shift (none loaded) or hold a stale
code, so presence is 0 and the merge returns the playfield colour. And
with `code == 0` and `present == 0` the fifteen-bit evaluation reduces
to a three-operation closed form of CLXCON alone.

## S-2 — D1 rendered: the two flags, their C type, their placement, their reset

**The fields.**

```c
uint8_t den_pf_quiet;
uint8_t den_spr_quiet;
```

in `am_chipset_t` (`include/aminds/am_chipset.h`), declared **after
`den_hist`** — D1's placement rule, which exists because
`test_timing_master_clock.c:919` and `test_denise_collisions.c:1252`
both `memcmp` the struct's PREFIX up to `offsetof(am_chipset_t,
den_hist)` to assert that a NOP step leaves every pre-R0427 field
untouched. A field declared BEFORE `den_hist` would break that frozen
assertion for a reason no reader would connect to quiescence
(ADR-0039 D1's own precedent, Gate 2 attempt 1's B2 there).

*[READING R-1] Where exactly after `den_hist`. The ADR fixes "after
`den_hist`" and no more. They go **at the very end of the struct, after
`den_cur`**, with the other `uint8_t` scalars: measured,
`offsetof(am_chipset_t, den_cur)` is 8,048 and `sizeof(am_chipset_t)`
is 8,056, so `den_cur` is the last live byte and seven bytes of tail
padding follow it. Two bytes placed there change no existing field's
offset and change no size. That is the least-disturbance position and
it is where Gate 2 attempt 2's C-6 measurement assumed them.*

**Their size cost is MEASURED, never predicted** (D5, attempt 2's C-6).
Gate 2 measured `sizeof(am_machine_t)` unchanged at **1,319,000** with
all three new flags (R0432's included). Gate 3 re-measures with its own
build and with the `aarch64-none-elf` cross build, which evaluates
`src/hal/rpi4/main.c`'s `_Static_assert`:

* if the figure is unchanged, `src/hal/rpi4/main.c` and
  `src/hal/rpi4/mmu.h` are **not edited at all** — there is nothing to
  update and editing them would be a change with no reason (§6.5) —
  and **erratum 3b's registered trigger ("the next release that
  touches `src/hal/rpi4/`") does NOT fire**, stated rather than left
  silent;
* if the figure moves, both files state whatever the compiler says,
  read off a failing build, exactly as R0428–R0431 did, and erratum
  3b's trigger fires and is dispositioned in the notes.

**Reset and init.** Both functions gain **their own two lines**,
`den_pf_quiet = 1u;` and `den_spr_quiet = 1u;`, in the Denise block.
They are 1 and not 0 because reset zeroes every serializer, every
history word, `den_out`, every `spr_armed`, every `spr_sr_left` and
every `spr_out` (ADR-0037 C-DN6, ADR-0038 D1), so both predicates hold
on the machine those functions have just produced.

*[READING R-2] `am_chipset_init` gains the two lines although ADR-0042
D1 names reset only. This is R0432's D-1 precedent applied unchanged:
`am_chipset_init` does not call `am_chipset_reset`; it memsets the
struct and then writes every field whose canonical value is not zero
(`ser_tsr`, `pot_open`, `pot_pin`, `joy_pins`, `ser_rxd`,
`ser_rx_prev`, and R0432's `aud_quiet`). Flags of 0 after init would
still be SOUND and would converge — the playfield flag after one tick,
the sprite flag after at most one line — but D1's own placement
argument is that two machines in the same state carry the same flags at
every instant, and that is exactly what the sibling lines exist for.
The consequence for the fifteenth structural check is spelled in S-6.*

**The invariants, in ADR-0042 D1's own two parts, and they differ per
flag:**

* **SAFETY**, at every inter-tick instant, for BOTH:
  `flag = 1 ⟹ predicate`. This is what the equivalence rests on — the
  gate must never skip work that would change state — and it is what
  the acceptance suite asserts at every colour clock of every scenario.
* **LIVENESS** for `den_pf_quiet`: `predicate ⟹ flag = 1` at every
  inter-tick instant. The flag is re-derived at the END of every tick,
  so it IS a pure function of current state (D1, attempt 2's C-2), in
  the family of the derived per-CCK scalars of R0410–R0426.
* **LIVENESS** for `den_spr_quiet`: `predicate ⟹ flag = 1` only at the
  inter-tick instant FOLLOWING the end of an `hpos == 0` tick. Between
  quiescence reached mid-line and the next line boundary the predicate
  is true and the flag is 0 — late by at most one line, never unsafe.
  `den_spr_quiet` is therefore a function of the machine's TRAJECTORY,
  not of its current state, and **it must not be re-derived anywhere
  else** (D1).

## S-3 — D2 rendered: the invalidation sites

Two sites clear, one site sets each, two sites assign directly. Nothing
else touches either flag.

**(a) `den_load` itself** (attempt 1's B-1), its first line:

```c
chipset->den_pf_quiet = 0u;
```

`den_load` has **exactly two callers** by ADR-0037 D6's rule — the
BPL1DAT register case of `am_chipset_custom_write` (`:1386`) and
`bpl_tick`'s plane-1 landing (`:3631`) — and `check_denise_structure.sh`
check (3) counts them. Both must clear the flag, and putting the clear
inside the callee is what keeps the count at two and adds no third
cross-engine call. The draft placed it in the register case alone and
would have gated every DMA-fed display; scenario (iii-b) is the
witness.

**(b) The SPRx register case** (POS/CTL/DATA/DATB, thirty-two offsets,
one `case` block), immediately after `channel` is computed and before
the inner `switch`:

```c
chipset->den_spr_quiet = 0u;
```

Every sprite register write of any of the four kinds, unconditionally
— the cheap, over-approximate rule the ADR chose, and the one a reader
can verify against the one case. Only DATA arms and only CTL disarms,
but POS and DATB feed the comparator and the shifter, and narrowing the
rule would be inventing a distinction the write case does not make.
**Sprite DMA delivers through this same case**: `spr_deliver` composes
a `SPR0POS + 4·channel + kind` select and calls
`am_chipset_custom_write` (ADR-0028 D3's "one dispatch, three
writers"), verified at Gate 2 attempt 1's O-5 and re-verified here by
grep.

*[READING R-3] Position within the case: BEFORE the inner `switch`, the
same position and the same reason R0432's R-3 recorded. It is the only
position that is one statement for all four registers, and clearing
early is always sound — a cleared flag claims nothing.*

**(c) Re-derivation, split by half (D2, attempt 2's C-2/C-3), both at
the END of `den_tick`, after the four periods:**

```c
if (chipset->den_pf_quiet == 0u
        && chipset->den_sr_left == 0u
        && chipset->den_out == 0u
        && (chipset->den_hist[0] | chipset->den_hist[1] | chipset->den_hist[2]
            | chipset->den_hist[3] | chipset->den_hist[4]
            | chipset->den_hist[5]) == 0u) {
    chipset->den_pf_quiet = 1u;
}
if (timing->hpos == 0u && chipset->den_spr_quiet == 0u) {
    /* the twenty-four terms */
    ...
    chipset->den_spr_quiet = 1u;   /* only if all twenty-four are 0 */
}
```

*[READING R-4] The re-derivations are written to SET ONLY, never to
assign 0. The ADR says "re-derived from its eight terms"; an assignment
form (`flag = predicate ? 1 : 0`) would be equivalent in behaviour and
would put a `= 0` for each flag inside `den_tick`, which is precisely
the site the fifteenth structural check exists to forbid. Guarded on
`flag == 0` and setting only, `den_tick` is a SETTER and never a
clearer, the check is exact, and the mutation "the sprite re-derivation
at every clock" stays a one-line move.*

The playfield flag costs eight operations per ungated clock — about one
per cent of an ungated clock, and it is the half that gates under
Intuition, so exactness is where it pays. The sprite flag costs
twenty-four compares per line, placed at the END of the `hpos == 0`
tick so the tick's own `q = 0` has already cleared any `spr_out` the
previous clock's sixteenth shift left (the B-2 order), and so the flag
is exact at the inter-tick instant the golden samples.

While a flag is 1 nothing but its own write site can change its inputs,
so no check is needed; while it is 0 the ungated path runs, always
safe.

**Not invalidated, with the reason (F-DQ2/F-DQ3), and the list is the
ADR's:** BPLCON0 (BPU, HIRES, HOMOD, DBLPF), BPLCON1 (scroll), BPLCON2
(priority), DIWSTRT/DIWSTOP (read per period by both paths), COLORxx
(the skip path reads `den_color[0]` per period — C-DN1's timing
exactly), CLXCON (read per period by the closed form), CLXDAT reads
(the OR re-applies at the next in-window period — C-CX3), BPLxDAT for
x ≠ 1 (they load `bpl_dat`, consumed only by `den_load`).

## S-4 — D3 rendered: the gate, inside the loop and its two helpers

Nothing moves above the loop. `hires`, `bpu`, `pf1h`, `pf2h`, `hstart`,
`hstop` and `vertical_open` are computed exactly as today, the hpos-0
publication block is untouched, and the window test stays the
per-period one — **no second spelling of node0071's rule, no third
caller of `bpl_vertical_open`** (check 6). Per period q:

```c
/* steps 1-3: serializers, history, tap */
if (!chipset->den_pf_quiet) {
    ... the existing shift / history / tap block, unchanged ...
}   /* else: b stays 0 - every history word is 0, so every tap reads 0 */

/* step 4: window and colour */
p = ...; in_window = ...;                          /* unchanged */
if (in_window) {
    rgb = chipset->den_pf_quiet ? chipset->den_color[0]
                                : den_colour(chipset, b, &code, &pf1, &pf2);
} else {
    code = 0u; rgb = chipset->den_color[0];        /* unchanged */
}

/* step 5b: sprites - the ONE call site (check 10), skip INSIDE */
merged = den_sprites(chipset, q, p, in_window, rgb, code, pf1, pf2, &present);
/* step 5c: collisions - the ONE call site (check 12), closed form INSIDE */
den_collide(chipset, code, present, in_window);
/* steps 6: the three buffer writes under the one guard (check 8) and
   den_hold from `rgb` at its one site (check 11) - unchanged */
```

`code`, `pf1` and `pf2` keep their `= 0` initialisers at the top of the
loop body, so the skip path's operands are the values the ungated model
computes under the predicate, without a second assignment.

**Inside `den_sprites`, first statement:**

```c
if (chipset->den_spr_quiet) {
    *out_present = 0u;
    return rgb;
}
```

It returns `rgb` — the playfield colour — and NOT `sprite_rgb`, which
under the predicate is the local's initial 0 and would paint black over
an idle line. `*out_present` is written before the return, so the
period's presence byte reaches `den_collide` and the `den_spr` buffer
exactly as the ungated loop would have written it: 0.

**Inside `den_collide`, after the `in_window` test** (attempt 2's
C-10 — the named constants, never a second spelling of 6 and 0x3F):

```c
if (code == 0u && present == 0u) {
    hits = (((clxcon >> AM_CHIPSET_CLXCON_ENBP_SHIFT) & clxcon
             & AM_CHIPSET_CLXCON_MVBP_MASK) == 0u)
           ? AM_CHIPSET_CLXDAT_PF1_PF2 : 0u;
} else {
    ... the existing six-plane loop, the four pair tests and the
        fifteen ORs, unchanged ...
}
chipset->clxdat = (uint16_t)(chipset->clxdat | hits);   /* the ONE store */
```

One `hits` variable, **the single existing store at the end** (check 14:
still two writers in two functions). The closed form is exact for every
period with `code == 0` and `present == 0`, gated or not — it is not a
gate but a simplification of the same function, and it is what disposes
of ADR-0039 D4's "no early-out" row: the WRITE survives on every
in-window period; the six-plane loop that computed a constant does not.

*The derivation, spelled because §7.2 forbids an unexplained constant:
with `code = 0`, plane i's bit is 0, so the loop clears `cpf1`/`cpf2`
exactly for the enabled planes whose MVBP bit is 1. `cpf1 && cpf2` is
therefore true iff no CLXCON-enabled plane has its MVBP bit set, i.e.
`((clxcon >> 6) & clxcon & 0x3F) == 0`. With `present = 0` every
`sp[k]` is false, so the four sprite-playfield rows and the six
sprite-sprite rows contribute nothing. `hits` is `PF1_PF2` or 0.*

## S-5 — D3's two comment sites, and what happens to them

Both are ratified renderings ADR-0042 D5 names explicitly.

**(i) `den_tick`'s banner — "A scan line is not an event in Denise; it
is where the beam happens to be" (C-5).** AMENDED IN PLACE, not
deleted. Nothing about the PIXEL PIPELINE happens at the boundary — the
serializers keep draining, the history keeps shifting, `den_hold` keeps
the last colour and `den_out` holds, and every word of that stays true.
What is now false is the sentence read as "nothing at all happens": the
`hpos == 0` tick's END re-derives the sprite quiescence flag, which no
pixel depends on and which no register read can see. The comment says
exactly that, with the reason the placement is the boundary's.

**(ii) `den_collide`'s "NO EARLY-OUT ON THE CONTINUOUS PATH … Recorded
here so nobody later 'improves' it" (C-8).** UPDATED IN PLACE to say
what actually survives: the bit is still set on EVERY in-window period —
that is the fidelity requirement and it is untouched — and what is
removed is the six-plane loop that computes an answer three operations
give for `code = 0, present = 0`. The sentence's warning is kept and
narrowed to the write, which is the thing that must not be "improved"
away.

## S-6 — D5 rendered: the fifteenth structural check

`tests/check_denise_structure.sh` gains check **(15)** and nothing else;
the fourteen existing checks are not edited and must pass unchanged.
The check asserts, on comment-stripped source:

* `den_pf_quiet` is **cleared** (assigned 0) in exactly ONE function,
  and that function is `den_load`;
* `den_spr_quiet` is **cleared** in exactly ONE function, and that
  function is `am_chipset_custom_write`;
* each is **set** (assigned 1) in exactly THREE functions —
  `am_chipset_init`, `am_chipset_reset` and `den_tick`;
* both have their own reset lines in `am_chipset_reset`.

*[READING R-5, and it is a departure from a number in the ADR's own
text, disclosed rather than resolved silently.] ADR-0042 D5 says "each
is set in exactly two (`am_chipset_reset`, `den_tick`)". That count is
written on the assumption D1 states — reset only. With R-2's init lines
the honest count is THREE, and the check enforces three, naming all
three functions. Enforcing two would mean either dropping the init
lines (against D1's own placement argument and against R0432's ratified
D-1 precedent) or writing a check that does not match the code. The
count is the reading; the CONSTRAINT the check exists to protect — the
B-1 class, a clear at the wrong site or a missing reset line — is
unchanged and is exactly what it tests.*

The check is justified as R0428's (9) and R0429's (13) were: attempt
1's B-1 was precisely the class the script's header names — a placement
whose violation is silent, plausible and wrong.

## S-7 — D4 rendered: the Denise-state golden

**Location:** `tests/machine/frozen/denise_state_<scenario>.golden`.

*[READING R-6] ADR-0042 D4 says `tests/machine/golden/`. R0432's ADR
carried the same discrepancy, its Gate 3 chose `tests/machine/frozen/`
(deviation D-4 there), and R0432's Gate 5 FROZE that choice by putting
`frozen/` into ADR-0041's clean text. `tests/machine/frozen/` is
therefore this project's settled convention with an already-ratified
precedent, and it is used here; the stale mention in ADR-0042 D4 is
Gate 5's clean-text step, not a Gate 3 edit to ratified text.*

**Format:** text, one record per line, fields separated by single
spaces, all values lower-case hexadecimal with no `0x` prefix and no
padding. Two comment lines beginning `#` head each file (the scenario's
name and D4's field order); the check compares the whole file byte for
byte, header included.

**Per colour clock**, D4's own field order:

```
cck clxdat den_hold den_units den_out den_sr_left
spr_out[0..7] spr_sr_left[0..7]
```

**Per line, at the publication instant** (`hpos == 0`, after the tick
that swapped the buffers), a second record kind, prefixed `L`:

```
L cck den_done_vpos den_done_units
  den_line[done][0..n-1] den_code[done][0..n-1] den_spr[done][0..n-1]
```

over `den_done_units` entries of the three published buffers, read
through `am_chipset_display_line` — the accessor ADR-0037 D5 gives the
consumer, so the golden checks the published contract and not a raw
array.

*[READING R-7] D4 names the two record kinds and their fields but not
how they share a file. One file per scenario, with the per-line record
emitted on the same colour clock as the per-clock record and BEFORE it,
is the shape that keeps one artifact per scenario and makes the record
kind explicit in the first field. The `L` prefix is the discriminator;
per-clock records begin with a hex digit.*

**Driver:** the new suite's scenario functions, each a deterministic
register (or 68000 program) script on a freshly composed machine, with
the Copper parked on a WAIT that never wakes where no listing supplies
its own. Machine time advances **only** through
`am_bus_elapse(&m->bus, 1u, &m->memory)` or, for the listing scenarios,
`am_machine_step`; nothing writes `timing.hpos` or `timing.vpos`.

*[READING R-8] Where a scripted register write lands, R0432's R-6
unchanged: each scenario's `script` runs BEFORE the colour clock's
`am_bus_elapse` and writes through `am_chipset_custom_write`, which
costs no machine time (R0413's `chip_write` idiom, the only one that
can write a register at an exactly known colour clock). The record is
taken AFTER the elapse. The alternative would shift every scripted
write by one clock and change every golden.*

**Length bound:** two PAL frames per scenario (141,648 colour clocks);
the 100-frame idle run is sampled once per line, as D4 requires.

**Scenarios**, D4's own list:

| # | stem | what it is |
|---|---|---|
| 1 | `pfprobe` | R0427's latch-driven probe: the six latches written at colour clock 40 on a wide-open window, single playfield, BPU 3 |
| 2 | `pfdual` | R0427 group 3's dual-playfield driver |
| 3 | `pfham` | R0427 group 4's HAM driver, including the hold across the border |
| 4 | `pfscroll` | R0427 group 6's BPLCON1 scroll driver, both playfields delayed |
| 5 | `sprmerge` | R0428's merge driver: four sprites armed over a playfield, attached and unattached |
| 6 | `sprpri` | R0428 group 3's priority driver, PF2PRI and the five placements |
| 7 | `clxsweep` | R0429's collision driver: CLXCON swept, planes and sprites both present |
| 8 | `lores` | node02CC `lores_playfield.asm`, run as a program |
| 9 | `hires0` / 10 `hires1` | node02CD `hires_playfield.asm`, both LOF arms |
| 11 | `ham` | node02D1 `HAM_playfield.asm`, run as a program |
| 12 | `sprmove` | node02D3 `sprite_move.asm`'s own limits on node02D2's structure |
| 13 | `idle100` | (i) 100 idle PAL frames, sampled per line |
| 14 | `color00` | (ii) COLOR00 written mid-line while idle, by the CPU and by the Copper |
| 15 | `bpuraise` | (iii) BPU raised mid-line after idle stretches of 20 and 200 periods, then BPL1DAT by the CPU |
| 16 | `dmawake` | (iii-b) a plane-1 DMA landing waking an idle engine mid-line — the B-1 witness |
| 17 | `sprarm` | (iv) a sprite armed mid-line, run to its sixteen bits, then DISARMED by SPRxCTL |
| 18 | `sprctlmid` | (iv-b) SPRxCTL written mid-word at an even lores start, run to the sixteenth shift — the B-2 witness |
| 19 | `clxidle` | (v) CLXCON changed and CLXDAT read at EVERY colour clock of one line while idle |
| 20 | `window` | (vi) the window closed and reopened mid-line |
| 21 | `rundry` | (vii) BPLEN off with BPU ≠ 0 after a display — C-DN5's run-dry, then quiescence at the next boundary |
| 22 | `ntsclong` | (viii) an NTSC long line |
| 23 | `pal313` | (viii) a 313-line PAL field (LACE, the long field) |

**Commit order (D4's two-commit shape).** The goldens land in their own
commit whose **parent is the last commit before any engine edit**. Gate
3 records that parent's hash and the goldens' sha256 in the notes, and
generates twice into two directories from the same unmodified build and
diffs them, to show the generator's own determinism before anything is
frozen. The generator is the suite itself compiled with
`-DAM_R0433_PREGATE`, under which the two flag accessors return 1 —

*[READING R-9] and the value MATTERS. R0432's pre-gate accessor returned
0 because a 0 bit asserts nothing and check mode was refused anyway.
Here the accessors are also read by the SAFETY check; returning 1 from a
build that has no flags would make safety assert the predicate at every
clock of every scenario and fail on every non-idle one. Returning 0
would make safety vacuous. Either is harmless because **check mode
refuses to run under the macro** (it returns 2 and says why) and no
accessor writes machine state, so the record stream cannot depend on
the macro — which is the whole argument and it is checkable by reading
the accessors' call sites. 1 is chosen because it is the honest value
for "the engine before the gate always ran the ungated path", and the
refusal is what keeps it from being asserted.*

## S-8 — Acceptance tests: `tests/machine/test_denise_quiescence.c`

One new suite, two modes.

* `test_denise_quiescence --generate <dir>` — runs every scenario and
  writes `<dir>/denise_state_<stem>.golden`. Exit 0 on success.
* `test_denise_quiescence` (no arguments) — the mode `verify` runs:
  every scenario replayed and compared **byte for byte** against
  `tests/machine/frozen/denise_state_<stem>.golden` (located through
  the `AM_SOURCE_DIR` compile definition, the `test_cpu_move_matrix`
  precedent), plus the assertion groups below. `[PASS]`/`[FAIL]` lines
  in the codebase's own style; non-zero exit on any failure.

The groups, one per ADR-0042 D5 obligation:

* **G1 — the goldens (obligation 1).** Twenty-three scenarios, each a
  check: the replayed record stream is identical to the frozen file. A
  mismatch prints the first differing record index and both records.
* **G2 — the invariants, per flag, at every colour clock (obligation
  2).** In the same pass: SAFETY for both flags at every recorded
  inter-tick instant; LIVENESS for `den_pf_quiet` at every recorded
  inter-tick instant; LIVENESS for `den_spr_quiet` at the inter-tick
  instant after each `hpos == 0` tick. Each reported as its own check,
  naming the first violating (cck, flag).
* **G3 — the placement contract (obligation 2's own half).** On
  scenario (iv-b): after the last converter finishes mid-line,
  `den_spr_quiet` stays 0 for every remaining clock of that line and
  reads 1 after the next `hpos == 0` tick. This is what a re-derivation
  moved to every clock breaks, and no golden can see it.
* **G4 — reset, DIRECTLY (obligation 3's C-7b).** Both flags read 1
  immediately after `am_chipset_reset` on a deliberately dirty machine,
  **with no colour clock in between** — R0432's §5 lesson applied
  before it could bite: `am_machine_reset` ends with `am_cpu_reset`,
  whose reset-vector cycles cost colour clocks on which the
  re-derivation would repair a mutated reset line. The
  `am_machine_reset` and `am_machine_init` claims are asserted too, as
  separate and weaker ones.
* **G5 — CLXDAT (obligation 4).** $0001 from reset on an unprogrammed
  machine; re-set on the period after each read while the window is
  open; and the closed form's own operands walked over a CLXCON sweep
  while idle, against the rule computed in the test's own words from
  node0025.
* **G6 — resume from DMA (obligation 5).** Scenario (iii-b)'s first
  pixel of the landing at the same period as the ungated golden,
  asserted directly as well as through the golden.
* **G7 — resume from the CPU (obligation 6).** Scenario (iii) after
  both idle stretches — histories non-zero (20 periods, inside the tap
  window) and zero (200 periods).
* **G8 — sprites (obligation 7).** Scenarios (iv) and (iv-b) including
  the presence buffer (C-DS4), asserted directly as well as through the
  golden.
* **G9 — the three frozen suites (obligation 3).** NOT asserted here:
  `test_denise_playfield.c`, `test_denise_sprites.c`,
  `test_denise_collisions.c` and `test_interlace_timing.c` are not
  modified and their own `verify` runs are the evidence. Stated in this
  list so the omission is deliberate.

**Bare-Metal Target Validation this release will eventually need, named
and NOT performed (Manifest §5.5; ADR-0042 obligation 9).** The host
figure in S-10 is a **proxy**. What the target owes, and what only
Francesco can run on the Raspberry Pi 4 reference hardware:

1. the same R0362 guest under `aminds_rpi4_boot.elf`, wall clock per
   modelled second, before and after this change, folded into RTF-3's
   shared campaign (obligation 9);
2. confirmation that the `_Static_assert` on `sizeof(am_machine_t)`
   holds in the image actually booted — the cross build compiles it
   here, which is the strongest host-side evidence available and is not
   the same thing as running it.

Nothing else. The gate adds no register, no bus participant, no
interrupt and no HAL surface.

## S-9 — Bounds: every file this Gate may touch

ADR-0042 D5's list, and no other file.

| file | what happens |
|---|---|
| `include/aminds/am_chipset.h` | the two `uint8_t` fields with their doc paragraph; the engine's description |
| `src/machine/am_chipset.c` | `den_tick`'s loop and its two end-of-tick re-derivations; `den_sprites`' first statement; `den_collide`'s closed form; `den_load`'s first line; the SPRx write case; reset and init; the two comment sites of S-5 |
| `src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h` | **only if the measured `sizeof(am_machine_t)` changes** (S-2) |
| `tests/machine/test_denise_quiescence.c` | new |
| `tests/machine/frozen/denise_state_*.golden` | new |
| `tests/check_denise_structure.sh` | check (15) added; the fourteen untouched |
| `CMakeLists.txt` | the executable, `AM_SOURCE_DIR`, `add_test`, the `verify` command and its DEPENDS list |
| `releases/R0433_Denise_Quiescence_Gate/` | this spec, the Gate 3 notes |
| `docs/adr/0037-*.md`, `0038-*.md`, `0039-*.md` | the in-place, dated annotations D5 names |
| `docs/adr/0042-*.md` | a Gate 3 annotation block appended to Status; the ratified text is not rewritten |

**The three Denise suites and `test_interlace_timing.c` are NOT
modified.** ADR-0042's Constraints say so, and their being unchanged is
what makes them evidence.

**The sweep** (D5's claim-verification instruction), run across `src/`,
`include/`, `tests/`, `docs/adr/`, both state files and the release
folder, on the prose terms (`den_tick`, `den_pf_quiet`,
`den_spr_quiet`, `four hires periods`, `every colour clock`, `per
period`, `continuous`, `no early-out`) AND the code patterns (C-9):
`chipset->den_spr[`, `chipset->den_hold`, `chipset->clxdat`,
`bpl_vertical_open(chipset`, `den_load(chipset)`, `offsetof(am_chipset_t`,
plus `gated clock|hits_idle|end of every ungated clock` (the rejected
shape). Every hit dispositioned in the Gate 3 notes.

## S-10 — The figures, the builds and the mutations

**The host proxy (obligation 8).** `timed68k` in a Release build, three
runs **before** the gate (at the goldens commit) and three **after**,
in the same session on the same host. Reported as medians and as ns/CCK
over the guest's own colour-clock count, and labelled the **host
proxy**. **It is a FINDING, not a pass criterion** (attempt 2's C-9):
the in-loop shape keeps four iterations, four window tests, eight
helper entries, twelve stores and four hold stores per gated clock, so
a shortfall against the `NO_DENISE` variant's 42.19 ns/CCK is a finding
for RTF-3, not a Gate 4 failure. **The R0362 guest writes no custom
register at all** (verified at attempt 2 from the listing, and
re-verified here), so its figure is the fully-gated best case with the
reset-value open window.

**The cross build.** `cmake --build build-rpi4` compiles the
freestanding HAL and therefore evaluates the `_Static_assert` on
`sizeof(am_machine_t)`. The measured figure is stated in the notes
whether or not it moved, and erratum 3b's trigger is dispositioned
either way.

**Mutation testing (obligation 10).** Every mutation ADR-0042 D5
obligation 10 lists — the `den_load` clear removed; the SPRx clear
removed; the `spr_out` term dropped; the `den_hist` term dropped; the
closed form's operands wrong (the MVBP mask dropped, and the ENBP shift
replaced by MVBP's); `den_hold` not written on the skip path; the
sprite re-derivation at every clock; the sprite re-derivation at the
TOP of the `hpos == 0` tick; reset leaving a flag 0; the `den_sprites`
skip returning a stale `sprite_rgb` — plus the HAL `sizeof` figure
edited without measuring. Each applied to a working tree, the affected
suites rebuilt and run, the catching instrument named, the source
restored and verified byte-identical.

## S-11 — Out of scope, restated so the tests do not drift

No change to any arc, tap, colour rule, priority rule or collision
rule. No change to the per-line publication contract (ADR-0037 D5,
C-DN8). No new convention about Denise behaviour. No presentation-side
work. No other engine. No next-event scheduling. No target measurement.
No freeze.
