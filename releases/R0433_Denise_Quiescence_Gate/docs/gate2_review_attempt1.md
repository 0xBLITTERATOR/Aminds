# Gate 2 — Architecture Review (attempt 1) — R0433 / ADR-0042

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent,
acting as the **Denise owner's** review (Prompt 2 rule 4; Prompt 3 §3.1's
equivalence obligation). No sight of the drafting session. Every in-repo
fact, every AHRM quotation, every derived predicate and every sweep below
was re-derived here — from the mirrored corpus, from the code at HEAD,
and from my own greps, parses and arithmetic. Prior releases' Gate 2
reviews were opened only for format.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply — that phase closed 2026-08-24 (`CLAUDE.md`'s own override
section), and this is RTF-3 work inside the Custom Chipset milestone's
state file. Escalation to Opus for Gates 2 and 3 is Gate 0's own
dependency-analysis finding under `CONCURRENT_RELEASE_PROTOCOL.md`
rule 13, which I do not re-litigate. **No fallback was observed**;
neither settings file carries a `fallbackModel` key.

**Effort and settings, stated rather than assumed (§7.2).** Both files
actually in force were read.
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and nothing else — no model pin, no effort key.
`~/.claude/settings.json` carries **`"model": "opus"`**,
`"agentPushNotifEnabled": true` and a `permissions` block. **Neither file
carries an `effortLevel` key** (Observations, O-11). The ADR's and the
Gate 0 record's own model statements are therefore accurate as written,
and the rule-13 deviation for Gates 0/1 is properly recorded under
rule 14.

**Date:** 2026-09-04. **Artifacts reviewed at HEAD `5f8906c`:**
`docs/adr/0042-denise-quiescence-gate.md` (Proposed);
`releases/R0433_Denise_Quiescence_Gate/docs/research_gate0.md`;
`releases/R0433_Denise_Quiescence_Gate/R0433_Denise_Quiescence_Gate.md`.
**Context read:** `CLAUDE.md`; Manifest §4.5.1, §5.1, §6.3–§6.5, §7.2,
§7.3, §7.5, §11.1, §14.2–§14.4, §15.5, §15.6, §16.2–§16.3, §17.7, §19.3,
§21.3, §24.3; Roadmap v1.3 §12 and v1.4 §9;
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`;
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` (Gate Model Policy, rules
10–15); `CUSTOM_CHIPSET_MILESTONE_STATE.md` (§3d, lines 630–690; the
release ledger); `research/RealTime_Fidelity_Recovery/dossier.md`
(Group A and A1), `attribution.md` §4, `PROMPT_3_...md` §3.1,
`milestone_proposal.md`; ADR-0037 (D1, D3, D4, D5, D6, D8, D10),
ADR-0038 (D1, D3, D4, D5, D6, D7, D8, D9), ADR-0039 (D1, D2, D3, D4, D5),
ADR-0040, ADR-0041 (draft, for the sibling pattern), ADR-0018.
**Code read at HEAD:** `src/machine/am_chipset.c` —
`den_tick` (6950–7205) in full, `den_load` (6253–6261), `den_colour`
(6286–6428), `den_sprites` (6457–6736), `den_collide` (6771–6913),
`spr_deliver` (4021–4029), the BPL1DAT / BPLxDAT / BPLCON1 / BPLCON2 /
CLXCON / COLORxx write cases (1326–1424), the SPRx write case
(1538–1580), `bpl_tick`'s plane-1 landing (3495–3523),
`am_chipset_custom_read_effect` (2679–2716), `am_chipset_reset`'s Denise
and sprite lines (455–520, 782–795), `am_chipset_tick`'s engine order
(7634–7774), `am_chipset_display_line` (7223–7245);
`include/aminds/am_chipset.h` (the Denise/sprite field block 2380–2413,
the CLXCON/CLXDAT macros 984–996, `AM_CHIPSET_DEN_LINE_PERIODS` 1360);
`tests/check_denise_structure.sh` in full; `tests/machine/test_denise_playfield.c`,
`test_denise_sprites.c`, `test_denise_collisions.c`,
`test_interlace_timing.c`, `test_timing_master_clock.c:919`;
`src/hal/rpi4/main.c:99–117`, `src/hal/rpi4/mmu.h:22`.

---

## 0. What is genuinely new

Gate 0 escalated this release on the finding that it introduces new
architecture. I confirm the finding, and name what the new surface
actually is — because two of the three items are not what the ADR
foregrounds.

1. **The first *derived-state entry gate* on a ratified pixel engine.**
   Every prior gate in this model is keyed on a *register* (DMACON,
   BPLEN, `blt_busy`, `dsk_active`) or on a *state machine's own state*
   (R0432's `aud_state`). This one is keyed on the *contents of
   serializers, histories and converters* — internal machine state with
   no register face at all. That is a new category of gate, and it is
   the category that carries the risk: a register-keyed gate is wrong
   only if the register is misread, while a contents-keyed gate is wrong
   if any *one* piece of contributing state is left out of the
   predicate. B-2 below is exactly that failure.

2. **A second producer of three things ADR-0037/0038/0039 each made
   single-producer by explicit structural constraint** — the period's
   emitted triple (`den_line`/`den_code`/`den_spr`), `den_hold`, and
   `clxdat`. The gated clock writes all three without going through
   `den_colour`, `den_sprites` or `den_collide`. Those single-site
   properties are not stylistic: they are asserted mechanically by
   `tests/check_denise_structure.sh` checks (8), (11), (12) and (14),
   under ADR-0037 D8.12, ADR-0038 D8.11 and ADR-0039 D5.10. The ADR does
   not name them (B-3).

3. **An observable-equivalence claim between two engines**, proven
   against the model's own prior behaviour rather than against the
   corpus (F-DQ5). This *is* genuinely new as an artifact class — the
   Denise-state golden — and it is the right instrument. It is also the
   instrument that would have caught B-2, which is the strongest thing I
   can say about D4.

What is **not** new, and correctly not re-litigated: the derived-cache
placement inside `am_chipset_t` (R0410–R0426 precedent, ratified);
the per-clock quantisation of CLXDAT reads (C-CX3, ratified 2026-09-04);
the publication boundary (ADR-0037 D5 option (b), ratified).

**Does this need an ADR?** Yes, and the answer is not close. The change
(i) alters *when* three ratified engines run, (ii) adds machine state,
(iii) amends at least six decisions across three ratified ADRs, and
(iv) touches a live-register row that says in terms "recorded here so
nobody later 'improves' it" (ADR-0039 D3, C-5 below). Manifest §7.5's
threshold is met several times over. ADR-0042 is the right vehicle; it
is not yet correct.

---

## 1. Item-by-item verification (D1–D5)

### D1 — two derived flags and one cached constant: **PARTLY CORRECT**

**The playfield half is correct and slightly over-specified.**
`den_sr_left == 0 && den_out == 0 && den_hist[0..5] == 0` — verified
against `am_chipset.c:7034-7103`. Two things the ADR does not say, which
a reader needs in order to check the *state* equivalence rather than
only the *output* equivalence:

- `den_sr[i]` is absent from the predicate and does not need to be:
  `den_load` (`:6253-6261`) is the only loader and it always sets
  `den_sr_left = 16`, and the shift at `:7040` is a left shift of a
  `uint16_t`, so sixteen shifts leave `den_sr[i] == 0`. Hence
  `den_sr_left == 0` ⟹ `den_sr[i] == 0` for all i. **This implication is
  load-bearing and unstated** (C-3).
- `den_out == 0` is **redundant**. `den_tick` step 2 (`:7081-7082`)
  shifts `(den_out >> i) & 1` into `den_hist[i]` in *every* period, and
  both fields have exactly one writer outside reset, so at every
  inter-tick instant `den_hist[i] & 1 == (den_out >> i) & 1`. Since
  `den_out` only ever carries bits 0–5 (`:7039`), `den_hist[0..5] == 0`
  implies `den_out == 0`. The term is harmless as defence-in-depth but
  must be labelled as such, and D5 obligation 9's mutation "the
  `den_out == 0` term dropped" **cannot fail** as written (C-4).

**The sprite half is incorrect** — see B-2. `spr_armed == 0 &&
spr_sr_left == 0` does not imply `spr_out == 0`, and the gated clock
never clears `spr_out`.

**`den_hits_idle` is derived correctly.** I re-derived it independently
from `den_collide` (`:6771-6912`) with `code = 0`, `present = 0`: the
pair loop gives `sp[k] = 0` for all k, so no sprite bit can be set; the
plane loop mismatches exactly where an ENBP-enabled plane has `MVBP = 1`
(because `code`'s bit is 0), so `cpf1` falls only on odd planes 1/3/5
(MVBP bits 0/2/4) and `cpf2` only on even planes 2/4/6 (bits 1/3/5); the
result is `AM_CHIPSET_CLXDAT_PF1_PF2` iff both survive, else 0. D1's
wording — including "vacuously true with none enabled" — matches, and
`AM_CHIPSET_CLXDAT_PF1_PF2` is `0x0001` (`am_chipset.h:996`). Reset:
`clxcon = 0` ⟹ `den_hits_idle = $0001`, which is precisely ADR-0039's
standing reset fact, and the gated clock preserves it (the reset window
is open: `diwstrt = diwstop = 0` gives HSTART 0 / HSTOP 256 and
VSTART 0 / VSTOP 256, and reset's own twenty clocks all land at
`p ≤ 41`). `den_units == 80` after reset is likewise preserved (4 × 20).

**But the cache does not earn its keep.** The whole predicate collapses
to one expression: `cpf1 && cpf2` ⟺ *no enabled plane has MVBP = 1* ⟺

```
((chipset->clxcon >> AM_CHIPSET_CLXCON_ENBP_SHIFT) & chipset->clxcon
     & AM_CHIPSET_CLXCON_MVBP_MASK) == 0u
```

one shift, one AND, one compare, computed inline once per gated clock —
against a `uint16_t` field, a reset line, an invalidation site, a golden
field, a mutation-list entry and a determinism-suite obligation. §7.3
puts Maintainability above Performance; the cache has to be argued
against this closed form or dropped (C-6).

**Placement:** correct in principle (§15.6 — the fields are Denise's own
derived state, invisible to every register read, covered free by the
seventeen cross-instance `memcmp` suites, e.g.
`test_denise_sprites.c:2216-2221`). One unstated constraint: the three
fields **must be declared after `den_hist`**, because
`test_timing_master_clock.c:919` and `test_denise_collisions.c:1252`
`memcmp` the struct prefix up to `offsetof(am_chipset_t, den_hist)` and
ADR-0039 D1 placed its own two scalars after `den_hist` for exactly this
reason (C-2).

### D2 — invalidation and re-derivation: **ONE SITE WRONG, ONE RULE RIGHT**

- **BPL1DAT — WRONG (B-1).** `den_load` has **two** call sites, not
  one, and the ADR's parenthetical "(CPU, Copper or the fetch engine's
  delivery all land in the same case)" is false of the code.
- **SPRx — RIGHT, and verified as the ADR asked.** `spr_deliver`
  (`:4021-4029`) composes `AM_CHIPSET_CUSTOM_SPR0POS + channel*4 + kind`
  and calls `am_chipset_custom_write`, so sprite DMA does land in the
  same thirty-two-label case (`:1538-1580`). Only DATA arms (`:1573`),
  only CTL disarms (`:1569`); the over-approximate "any of the four
  clears the flag" is the right call and costs one ungated clock.
- **CLXCON — RIGHT.** One write site (`:1385`), plus reset; the Copper
  reaches it through the same case.
- **COLOR00 — RIGHT.** The gated clock re-reads `den_color[0]` every
  clock, which is exactly C-DN1's granularity; verified against the
  ungated path's own `chipset->den_color[0]` at `:7128`.
- **"Every ungated clock ends by re-deriving both flags" — RIGHT in
  shape.** The re-derivation must be at the *end* (after the four
  periods), which the ADR says and the mutation list protects. Counts:
  "six u64 compares and one u8" undercounts the playfield half by one
  (`den_sr_left` and `den_out` are both u8) — subsumed by C-4.
- **The not-invalidated list — VERIFIED, item by item.** BPLCON0's BPU
  and mode bits, BPLCON1's PF1H/PF2H, BPLCON2's PF2PRI and PF2P/PF1P,
  DIWSTRT/DIWSTOP, COLOR01–31, CLXDAT reads and BPL2..6DAT all leave
  every gated output unchanged. The two that took real checking:
  - **`den_colour(0)` returns `den_color[0]` on all four paths.** Dual
    playfield (`:6324-6340`): `pf1 = pf2 = 0`, so `front == 0` and
    `back == 0` and it falls to `den_color[0]` whichever way PF2PRI
    points. HAM (`:6366-6378`): `ctrl = 0` and `data = 0`, so `case 0`
    returns `den_color[0]` — **and `den_hold` is read only on `ctrl`
    1/2/3, so the gated clock's constant is independent of the hold, as
    the ADR needs**. EHB (`:6402-6407`): `code & 31 == 0` and bit 5 of
    `b` is 0, so no half-intensity shift. Ordinary (`:6427`): the same
    register. `*out_code`, `*out_pf1`, `*out_pf2` all 0.
  - **`den_sprites` returns the playfield colour untouched.** With every
    `spr_out` zero the presence loop (`:6593-6598`) yields `present = 0`,
    the object scan (`:6632-6654`) leaves `found = 0`, and `:6666`
    returns `rgb` before the resolver is reached. So `merged == rgb` and
    the resolver's PF2P/PF1P/DBLPF reads never happen. Correct — *given*
    `spr_out == 0`, which is what B-2 is about.

### D3 — the gated clock: **ARITHMETICALLY RIGHT, STRUCTURALLY UNPLACED**

The closed form is exact. `p = 2*hpos + (q >= 2)` (`:7122`) takes exactly
two values per colour clock, `2·hpos` (periods 0–1) and `2·hpos + 1`
(periods 2–3); `in_window` differs between them only at a window edge;
`clxdat |= hits` is idempotent and `hits` is the same constant in every
period under the predicate; therefore "any of the two positions in
`[HSTART, HSTOP)`, with `vertical_open`" is exactly the clock's
contribution. `den_hold` ends the clock at `rgb` in both models
(`:7203`, assigned four times to the same value). The `den_units` guard
is reproduced faithfully, and the bound is exactly reached and never
exceeded on a 228-clock line (4 × 228 = 912 = `AM_CHIPSET_DEN_LINE_PERIODS`,
`am_chipset.h:1360`), long NTSC lines and the 313th PAL line included —
`den_tick` reads only `timing->hpos`/`vpos`, so R0431's flop changes
nothing here.

Equivalence "at every instant" holds for CLXDAT: `den_tick` is atomic
with respect to every CPU and Copper access, which is C-CX3 as restated
by ADR-0039 D3 ("`den_tick` evaluates a colour clock's four periods
atomically and every CPU access lands after the whole tick"). The gate
does not widen that disclosure by one instant. **Verified; the ADR's
claim is correct.**

Two problems. First, **the insertion point is stated too loosely**: "at
the top of `den_tick`, after the `hpos == 0` line publication". Read
literally that puts the gate *above* `:6995-6997`, where `hstart`,
`hstop` and `vertical_open` are computed — forcing the gated branch to
recompute the window, which is a second spelling of node0071's rule
(ADR-0037 D8 forbids it) and a third caller of `bpl_vertical_open`,
which `check_denise_structure.sh` check (6) rejects (it asserts exactly
two callers). The gate belongs *after* those three lines and before the
`for (q…)` loop, reusing the locals (C-1). Second, the gated branch's
stores are new assignment sites for `den_spr` and `den_hold`, and its OR
is a new writer of `clxdat` in a third function — B-3.

### D4 — the proof and the Denise-state golden: **THE RIGHT INSTRUMENT**

The argument is correctly structured (predicate ⟹ constants ⟹ the gated
clock writes the constants ⟹ untouched state is state the ungated clock
would not have touched ⟹ readers land between ticks). The one place it
fails is its third step, for the sprites (B-2).

**The golden is not redundant, and I checked rather than assumed.** The
R0427/R0428/R0429 suites pin the *published line* over the listings and
their own scenarios, `clxdat` at *sampled* instants
(`test_denise_collisions.c:474, 494, 790-839, 909-931`), the reset state,
and a whole-chipset `memcmp` between two machines running the same
program (`test_denise_sprites.c:2331-2340`) — which is a *determinism*
check, not an *equivalence-across-builds* check, and is therefore blind
to this release by construction. None of them pins per-clock `clxdat`
during an idle stretch, per-clock `den_hold`/`den_units`, or `spr_out`
between two ticks. The golden adds precisely those. Its field list
including the eight `spr_out` is what makes it able to catch B-2 — which
is the strongest endorsement available: the instrument is better than
the design it is meant to prove.

Scenario coverage is good. (iii) short *and* long idle stretches around
the 64-period history clear, (v) CLXDAT read every clock of a line, and
(vii) BPLEN-off run-dry are the three that matter most, and all three are
present. Two gaps: no scenario exercises **SPRxCTL written while a
converter is still shifting** (C-DS10's own case — the one that reaches
B-2), and none exercises **a plane-1 DMA landing into an idle engine**,
which is the one that reaches B-1. Both must be added (C-8).

"Generated by a test from main BEFORE the edit" is the right rule and is
currently **unauditable**, because the generator itself is a new file
that does not exist on main. It becomes auditable if the ADR names the
two-commit shape: generator + goldens against the unmodified engine
first, gate second (C-7).

### D5 — bounds and obligations: **BOUNDS INCOMPLETE, CLAIM FALSE**

"No frozen suite changes (verified by the sweep)" is not true, and the
file list is missing `tests/check_denise_structure.sh` (B-3). The sweep
terms chosen (`den_tick`, `den_pf_quiet`, `den_spr_quiet`,
`den_hits_idle`, `four hires periods`, `every colour clock`,
`per period`, `continuous`) are reasonable but do not reach a structural
check whose greps are written in terms of `chipset->den_spr[`,
`chipset->den_hold`, `chipset->clxdat` and `bpl_vertical_open(chipset` —
i.e. the sweep looked for *prose about the engine* and the constraints
are expressed as *patterns over the code*. Add those four patterns to
the sweep at Gate 3 (C-9).

The amendment list is incomplete: it names ADR-0037 D3/D5, ADR-0038
D3/D5 and ADR-0039 D3, and must also name **ADR-0037 D6** (the
`den_load` two-site rule and its blast-radius argument — B-1 changes what
that call carries), **ADR-0038 D4 and D6** (`den_hold`'s single
assignment site and "`den_sprites` is the one site that computes
`present`"), **ADR-0038 D8** and **ADR-0039 D5** (the structural-check
obligations themselves). ADR-0037 D6's and ADR-0038 D6's *engine order*
is genuinely untouched — the gate moves no call and `check_denise_structure.sh`
check (1) still passes — and the ADR is right not to claim otherwise.

Obligations 1–8 are well chosen. Obligation 9's mutation list is strong
except for the `den_out` entry (C-4) and needs two additions once B-1 and
B-2 are fixed: *the invalidation removed from `den_load` itself* (rather
than from the write case), and *the `spr_out == 0` term dropped*.

---

## Blockers (must be resolved before Gate 2 can PASS)

### B-1 — the BPL1DAT invalidation is specified at the wrong site; as written the gate would blank every DMA-fed display

D2's first bullet reads:

> **BPL1DAT write** (the case that calls `den_load`, whatever the
> writer — CPU, Copper or the fetch engine's delivery): `den_pf_quiet =
> 0`. The only site that loads a serializer (F-DQ3).

and F-DQ3 states the same as fact: "the BPL1DAT write case (CPU, Copper
or the fetch engine's delivery all land in the same case, ADR-0037
D2/D3)".

**That is false of the code, and the code says so in terms.**
`den_load` has exactly two call sites, and ADR-0037 D6 made the count a
constraint precisely because the second one is *not* a register write.
`am_chipset.c:1335-1341`, in the BPL1DAT case itself:

```
 * A CPU write, a Copper MOVE and the fetch engine's own landing are
 * three writers of one register, and each of them must convert: this
 * case serves the first two, bpl_tick's plane-1 landing serves the
 * third by calling den_load directly (D6's two-site rule, asserted by
 * tests/check_denise_structure.sh).
```

and `am_chipset.c:3497-3522`, inside `bpl_tick`:

```c
            chipset->bpl_dat[plane - 1u] = word;
            if (plane == 1u) {
                ...
                den_load(chipset);
            }
```

`check_denise_structure.sh` check (3) asserts the two sites by function
name (`am_chipset_custom_write bpl_tick`). `bpl_tick` runs at
`am_chipset.c:7634`, `den_tick` at `:7731` — same colour clock, fetch
engine first, which is ADR-0037 D6's "after `bpl_tick` is a CONSTRAINT".

**Consequence as specified:** a machine whose display is fed by bitplane
DMA — every real display, Kickstart included — never clears
`den_pf_quiet`. The gate stays engaged, `den_sr_left` is set to 16 over
and over by a `den_load` nobody consults, and the engine emits COLOR00
forever. This is not a subtle divergence; it is a blank screen. It would
be caught instantly at Gate 3 by the R0427 suite — which is not an
argument for leaving it in the ADR, because Manifest §11.1 makes the
approved specification authoritative over the implementation, and an
implementer following D2 literally writes the defect.

**Remediation.** Clear `den_pf_quiet` **inside `den_load`** — one site,
both callers, no third call site, no new cross-engine reach (the flag
stays Denise's own state written by Denise's own helper, §15.6). Correct
F-DQ3's sentence in the Gate 0 record (§6.4: the record states as fact
something the code contradicts). Name **ADR-0037 D6** in the amendment
list and state that the two-site rule is *preserved* — indeed reinforced,
since the invalidation now rides the event rather than the register.
Add the mutation "the invalidation moved from `den_load` back to the
write case" to obligation 9, and a golden scenario in which a plane-1
DMA landing wakes an idle engine (C-8).

### B-2 — the sprite half of the predicate is insufficient: `spr_out` can be non-zero while nothing is armed or shifting

D1 defines `den_spr_quiet` as `spr_armed[0..7] == 0 && spr_sr_left[0..7]
== 0`, and F-DQ4 claims "Everything else (serializers, histories,
converters, `spr_out`, `den_out`) is unchanged by both models."
**`spr_out` is not.**

`den_sprites` (`am_chipset.c:6568-6577`) writes `spr_out[n]` on even q
only:

```c
            if (chipset->spr_sr_left[n] > 0u) {
                chipset->spr_out[n] = /* bit 15 of DATB, bit 15 of DATA */;
                ...
                chipset->spr_sr_left[n]--;
            } else {
                chipset->spr_out[n] = 0u;
            }
```

The **sixteenth** shift both latches a possibly non-zero two-bit code
into `spr_out[n]` *and* takes `spr_sr_left[n]` to 0. `spr_out[n]` is
cleared only at the *next* even q. So there is a window — the rest of
that colour clock — in which `spr_sr_left[n] == 0` and `spr_out[n] != 0`.
If `spr_armed[n]` is already 0 at that moment, D1's predicate is TRUE at
the end of that clock, the flag is set, and the following clock is
gated — and the gated clock never clears `spr_out[n]`.

It is reachable, and the reaching paths are the project's own ratified
conventions:

- **C-DS10** — "a CTL write stops further loads but lets the current
  sixteen bits finish". A SPRxCTL write mid-word sets `spr_armed = 0`
  (`:1569`) while the converter runs to completion.
- **C-DS7** — "a sprite matched near the line's end spends its remaining
  pixels at the next line's first positions", where the next line's
  control-word fetch (POS then CTL, through `spr_deliver`) disarms the
  channel while it is still shifting.

The parity is determinate and gives Gate 3 a directed test: the
comparator and shift run at q = 0 and q = 2, so a match at an **even**
lores position (SH0 = 0, `spr_ctl & 1 == 0`) puts the sixteenth shift at
q = 2 and leaves the clock ending dirty; a match at an odd position puts
it at q = 0 and the same clock's q = 2 cleans it.

**Severity, stated honestly.** No pixel is wrong. When the gate is later
released, the first ungated clock's q = 0 rewrites every `spr_out[n]`
before the presence byte is formed (`:6568-6598`), so `present` is never
computed from a stale value and the emitted triple never differs. What
diverges is **machine state** — which is what F-DQ4, the release
document's "no observable difference at any instant", §15.5's state
completeness and the dossier's own A1 risk line ("the representation
must be identical") all claim. D4's golden records the eight `spr_out`
per colour clock, so **obligation 1 would fail at Gate 4** on scenario
(iv) as soon as that scenario is made to disarm the channel.

**Remediation.** Add `spr_out[n] == 0` to `den_spr_quiet`'s definition —
the exact mirror of the playfield half's `den_out == 0` term, which
exists for the identical reason and whose presence on one side and
absence on the other is the tell. Cost: quiescence is entered one
period-pair later, on some sprites; zero per-clock cost. Update the
re-derivation count (24 u8 compares, not 16), the reset argument
(`spr_out` is already zeroed at `:510`), obligation 9 (add "the
`spr_out == 0` term dropped"), and scenario (iv) so that it *disarms*
the channel mid-word rather than leaving it armed — as written, scenario
(iv) leaves `spr_armed = 1` forever and therefore never enters sprite
quiescence at all, so it exercises nothing.

### B-3 — the gated clock breaks four ratified single-site constraints; D5's bounds and its "no frozen suite changes" claim are both wrong

D5 states: "**No other file.** No frozen suite changes (verified by the
sweep)". `tests/check_denise_structure.sh` is a fourteen-check
structural guard owned by ADR-0037 D8.12, ADR-0038 D8.11 and ADR-0039
D5.10. Against D3's gated clock:

- **Check (8) FAILS.** `n=$(grep -cE 'chipset->den_spr\[[^]]*\]\[[^]]*\][[:space:]]*=')`
  must be **1**. The gated branch's `den_spr[cur][units] = 0` makes it 2.
- **Check (11) FAILS.** `n=$(grep -cE 'chipset->den_hold[[:space:]]*=')`
  must be **1**, from `rgb`. The gated branch's `den_hold = rgb` makes it
  2. This is the check that guards ADR-0038 D4 / C-DS9 — the one place
  the model overrides a literal sentence of node008F — and its stated
  reason is that "the override is invisible in the emitted line whenever
  no sprite is armed", i.e. exactly the condition the gate makes
  permanent.
- **Check (14) is violated in substance and evaded in form.** It requires
  `clxdat` to be written outside reset in exactly two functions,
  `den_collide` and `am_chipset_custom_read_effect`, "a third writer
  would be a second owner of the model's first read-and-clear register".
  The gated clock is a third writer, in `den_tick`. Its grep
  (`chipset->clxdat[[:space:]]*=`) does not match a `|=` spelling, so
  the check would **pass while its constraint is broken** — which is
  worse than failing, and is precisely the "silent, plausible and wrong"
  violation the file's own header says it exists to prevent.
- **ADR-0038 D6 and ADR-0039 D3** each rest on "`den_sprites` is the one
  site that computes [the period's presence]". The gated clock computes
  it (as 0) elsewhere.

Additionally, checks (5), (9) and (13) enforce "every D1 field has its
own reset line" per release; the three new fields need their own entries,
which is another edit to the same file.

**Remediation — and there is a choice here that belongs to this Gate.**
Either:

**(a) Restructure so the constraints survive.** Keep one store block, one
`den_hold` assignment and one `clxdat` writer, and gate *inside* the
loop and the helpers rather than around them. Concretely: hoist the
quiescence test to a local, and in the quiescent case set
`rgb = den_color[0]; merged = rgb; code = 0; present = 0;` and call
`den_collide` (which acquires its own two-line early path
`if (code == 0u && present == 0u) { clxdat |= den_hits_idle; return; }`
— note this *preserves* the write and therefore does not offend
ADR-0039's no-early-out row) before falling into the existing store
block. This forgoes part of the saving (four loop iterations and four
calls per clock survive) but keeps every ratified structural property,
keeps `check_denise_structure.sh` unedited, and — per the ADR's own
Alternative (B), "the writes are the cheap part" — should retain most of
the 42 ns/CCK. **It also covers a case the whole-clock gate misses
entirely**: BPU = 0 or 7 with data still arriving (a Copper-written
BPL1DAT over a blanked display), where the histories shift but `b` is
still 0.

**(b) Keep D3's shape and amend explicitly.** Name
`tests/check_denise_structure.sh` in D5's file list; name ADR-0037 D6,
ADR-0038 D4/D6/D8 and ADR-0039 D5 in the amendment list; extend checks
(8), (11) and (14) to "exactly two sites, and the second is the gated
path" with the reason recorded in the script; and — non-negotiably —
spell the OR so that check (14)'s grep *sees* it rather than passing by
accident.

I recommend (a) on §7.3 grounds (Architectural Correctness and
Maintainability above Performance) and on §6.5 (Smallest Correct
Change): (b) weakens four guards that three ratified ADRs put in place
in order to buy a difference the ADR itself calls cheap. But this is a
decision the ADR must **make and record**, not one it may leave
undiscovered — and either way D5's present bounds and its "no frozen
suite changes" sentence are false and must go.

---

## Conditions (apply before ratification; none re-opens a decision)

- **C-1 — state the insertion point exactly.** After
  `am_chipset.c:6995-6997` (`hstart`, `hstop`, `vertical_open`) and
  before the `for (q…)` loop, reusing those three locals. As currently
  worded ("at the top of `den_tick`, after the `hpos == 0` publication")
  the gate sits above them and needs its own window arithmetic — a
  second spelling of node0071's rule (ADR-0037 D8) and a third caller of
  `bpl_vertical_open`, which `check_denise_structure.sh` check (6)
  rejects. The `hires`/`bpu`/`pf1h`/`pf2h` locals may move below the
  gate; say so if they do.
- **C-2 — pin the field placement.** The three fields are declared
  **after `den_hist`** in `am_chipset_t`, for the reason ADR-0039 D1
  recorded for its own two scalars: `test_timing_master_clock.c:919` and
  `test_denise_collisions.c:1252` `memcmp` the prefix up to
  `offsetof(am_chipset_t, den_hist)`.
- **C-3 — record the two implications that make the predicate complete
  for state.** `den_sr_left == 0` ⟹ `den_sr[i] == 0` and
  `spr_sr_left[n] == 0` ⟹ `spr_sr_a[n] == spr_sr_b[n] == 0`, both
  because a load always sets the counter to 16 and sixteen left shifts
  of a `uint16_t` leave 0. Without them a reader cannot verify that the
  gated clock leaves no state behind — and, given B-2, that verification
  is not academic.
- **C-4 — label `den_out == 0` as redundant defence, and fix the
  mutation.** `den_hist[i] & 1 == (den_out >> i) & 1` at every
  inter-tick instant (`:7081-7082`), so `den_hist[0..5] == 0` implies
  `den_out == 0`. Obligation 9's "the `den_out == 0` term dropped"
  mutation cannot fail; replace it with the `spr_out` one (B-2) or state
  the term as belt-and-braces under §7.2.
- **C-5 — dispose of ADR-0039's "no early-out" register row, by name.**
  `am_chipset.c:6763-6768` reads: "NO EARLY-OUT ON THE CONTINUOUS PATH,
  deliberately (ADR-0039's Consequences): with CLXCON = 0 every
  in-window period sets bit 0, and that is a fidelity requirement rather
  than a degenerate case to optimise away… Recorded here so nobody later
  'improves' it." ADR-0039 D4 rows it in the live register ("trigger:
  none — a fidelity requirement; owner: the milestone release flow").
  ADR-0042 says "Live-register rows at the freeze: none new" and never
  mentions it. The gate *does* honour the row's intent (the bit is still
  set on every in-window clock, via `den_hits_idle`), but that has to be
  written down and the comment updated in place, or a future reader
  meets a "nobody improve this" next to the improvement.
- **C-6 — justify or drop `den_hits_idle`.** The closed form
  `((clxcon >> 6) & clxcon & 0x3F) == 0` computes the same answer in
  three operations with no field, no invalidation site, no reset line,
  no golden field and no mutation. §7.3 ranks Maintainability above
  Performance; if the cache stays, say why in the ADR.
- **C-7 — name the two-commit shape.** Commit 1: the generator and the
  goldens, against the unmodified engine. Commit 2: the gate. Otherwise
  "generated from main BEFORE the edit" is not auditable, since the
  generator does not exist on main.
- **C-8 — three scenarios to add or repair.** (i) a plane-1 **DMA**
  landing waking an idle engine mid-line (B-1); (ii) SPRxCTL written
  while a converter is mid-word, at an even lores start position, run to
  the sixteenth shift (B-2 / C-DS10); (iii) repair scenario (iv), which
  as written never enters sprite quiescence because nothing disarms the
  channel.
- **C-9 — extend the Gate 3 sweep terms with code patterns, not only
  prose:** `chipset->den_spr[`, `chipset->den_hold`, `chipset->clxdat`,
  `bpl_vertical_open(chipset`, `den_load(chipset)`, `offsetof(am_chipset_t`.
  The present list would not have found any of B-3's four sites.
- **C-10 — substantiate the performance claim, and bound it.**
  `den_spr_quiet` requires `spr_armed == 0`; a single SPRxDATA write with
  no matching CTL write keeps the whole gate shut forever. Obligation 7
  should state, from the R0362 guest's own listing, that it writes no
  sprite register (`attribution.md`'s NO_SPRITE row says only that the
  guest leaves SPREN off, which is not the same fact). Consequences
  should say plainly that any program showing a mouse pointer —
  Kickstart from the moment Intuition runs — never gates at all under
  the single combined flag; Alternative (E) anticipates this but the
  Consequences do not.
- **C-11 — milestone naming.** Both artifacts head themselves
  "Milestone: Real-Time Fidelity Recovery, RTF-3". RTF-1/2/3 appear in
  no normative document: not Roadmap v1.3, not v1.4 (§9's milestone list
  runs Machine Foundation → … → Custom Chipset → Platform Output →
  Historical Boot → Historical Validation). The authorisation is real and
  recorded (`CUSTOM_CHIPSET_MILESTONE_STATE.md:665-675`, Francesco's
  approval of Prompt 3 and his "Confermo"), and the research folder is
  correctly non-normative (Roadmap §6). Per §24.3 and this project's own
  owner-and-trigger rule, carry a live-register row: *"the Roadmap
  document does not yet carry the RTF milestone the R0432/R0433 headers
  name — owner: Francesco / the Roadmap revision approved 2026-09-04;
  trigger: the next Roadmap edit."* Nothing here blocks the release.
- **C-12 — cite the ratified precedent first.** D1 leans on "the same
  placement argument as R0432's D1", and ADR-0041 is itself only
  Proposed with its Gate 2 not yet complete. The ratified precedent —
  the derived per-CCK scalars of R0410–R0426 — carries the argument on
  its own and should lead; keep the R0432 reference as consistency, not
  as authority.

---

## Observations (no action required)

- **O-1 — the sweep reproduces exactly.** I re-ran the recorded regex
  over the mirrored flat corpus (745 nodes): **5 hits** — node0025,
  node0067, node0068, node00BE, node00C7, at flat lines 38, 104, 105,
  191, 200. Identical to the record, dispositions included.
- **O-2 — the four quotations are verbatim.** node0068 "Shows only a
  background color; no playfield is visible."; node0067 "and is also
  displayed outside the defined display window, in the border area";
  node0025 "Disabled bitplanes cannot prevent collisions. Therefore if
  all bitplanes are disabled, collisions will be continuous, regardless
  of the match values"; node00BE "the system will continue to display
  the line of sprite data that was most recently fetched. This causes a
  vertical bar to appear on the screen." No fabrication, no paraphrase
  presented as quotation.
- **O-3 — F-DQ5 is the right shape.** "Nothing here is a hardware
  question… the gate is a statement about the MODEL" is correct and is
  the honest reason the Gate 0 protocol's completeness family is
  satisfied by re-reading five already-USED nodes rather than by opening
  new ones.
- **O-4 — the measurements check out.** `attribution.md` §4:
  NO_DENISE 42.19 ns/CCK of BASE 62.77 (67.2%); R0427/R0428/R0429 at
  +16.80/+18.07/+7.32. Quoted correctly in the ADR's Context.
- **O-5 — `spr_deliver`'s route is confirmed** (the ADR asked Gate 2 to
  check it): `am_chipset.c:4021-4029` goes through
  `am_chipset_custom_write`, so D2's sprite rule does cover DMA
  delivery. This is the one D2 bullet that was flagged as needing
  verification, and it is the one that was right.
- **O-6 — nothing else can end quiescence.** Exhaustive grep:
  `den_sr`/`den_sr_left`/`den_out`/`den_hist` are written only in
  `den_tick`, `den_load` and `am_chipset_reset`;
  `spr_sr_left`/`spr_out`/`spr_sr_a`/`spr_sr_b` only in `den_sprites`
  and reset; `spr_armed` only in the SPRx write case and reset; `clxcon`
  only in its own write case and reset. The reload inside `den_sprites`
  needs `spr_armed`, so nothing can restart a converter from inside the
  gate. F-DQ3's *inventory* is right even though its BPL1DAT *site* is
  wrong (B-1).
- **O-7 — the 313th line and NTSC long lines change nothing.**
  `den_tick` consumes only `timing->hpos`/`vpos`; 228 clocks × 4 periods
  = 912 = the buffer bound exactly, so the guard is reached and never
  exceeded, gated or not; `bpl_vertical_open` closes the window well
  before vpos 312. R0431's LOF flop is invisible here.
- **O-8 — the reset facts survive the gate.** With both flags 1 at reset,
  reset's own twenty colour clocks run gated and still produce
  `den_units == 80`, `den_hold == 0`, and `clxdat == $0001` (window open
  at reset, `den_hits_idle = PF1_PF2`). `test_denise_collisions.c:1248-1265`
  and `test_denise_playfield.c:1994-2010` both continue to hold. Good.
- **O-9 — Alternatives A–F are real and correctly rejected.** (A)'s
  argument (a register-keyed gate would freeze the serializers and change
  the first pixels after BPU rises) is exactly right and is the trap the
  dossier's own A1 sketch — "BPU = 0 and no sprite armed… publish the
  line by fill" — walks into; the ADR improves on its input, which is
  worth saying. (C)'s C-DN1 argument is right. (D)'s per-line OR is the
  right thing to reject. Two alternatives are **missing**: the
  gate-inside-the-helpers shape (B-3(a) — which also covers the
  data-flowing-with-BPU-0 case) and the no-cache closed form (C-6).
- **O-10 — layer and coupling boundaries are clean.** §14.2/§14.3: no
  layer moves, nothing leaks upward, the Display Representation's
  §21.3 boundary and C-DN8's borrowed-pointer contract are untouched.
  §14.4: no HAL surface changes but the two `sizeof(am_machine_t)` sites
  (`src/hal/rpi4/main.c:114`, `src/hal/rpi4/mmu.h:22`), correctly named
  in D5. §16.2/§16.3: the gate introduces no new inter-engine reach —
  provided B-1's fix is placed inside `den_load` rather than as a new
  call from `bpl_tick`, which would be a second direct cross-engine
  call and would need its own argument under ADR-0037 D6.
- **O-11 — settings, for the rule-14 audit.** Neither settings file
  carries an `effortLevel` key, so `CLAUDE.md`'s statement that the user
  file "already forces `effortLevel: max` globally" remains untrue of the
  files as they stand. The ADR's and Gate 0 record's own model statements
  are accurate and do not repeat that claim.

---

## Nothing here sends the release back to Gate 0

The research is sound: the sweep reproduces, the quotations are verbatim,
the dispositions are honest, and F-DQ5's "this is a question about the
model, not the hardware" is the correct reading of the protocol's
two-family rule. **Scope (Gate 0) stands.** The Gate 1 *specification*
is what must change — D1's sprite predicate, D2's BPL1DAT site, D3's
insertion point and store shape, D5's bounds and amendment list — and
all of it is repairable inside ADR-0042 without re-running research or
re-taking the release's central decision, which is right.

## Verdict

**FAIL — with bounded remediation.** The idea is correct and the
instrument (D4's golden) is better than the design it is meant to
prove. But the specification as written would produce a blank screen on
every DMA-fed display (B-1), states an equivalence its own predicate
does not deliver (B-2), and silently breaks four single-site
constraints that three ratified ADRs installed and a fourteen-check
script asserts — one of them in a way that would pass the check while
violating it (B-3). Any one of the three is sufficient to withhold Gate
2; together they say the ADR has not yet met its own governing
obligation, Prompt 3 §3.1's "argue observable equivalence rather than
assert it".

Remediation is **B-1, B-2, B-3 and C-1 … C-12**, all against lines named
above. No decision must be re-taken and no research re-run.

**Re-attempt criterion: a second blind Gate 2 attempt IS warranted**,
and narrowly scoped — because B-2 changes the predicate, which is the
ADR's central object, and B-3 forces a genuine architectural choice
between restructuring the gate and amending four guards. Both outcomes
need a reviewer who has not seen the answer. B-1 and C-1 … C-12 are
verifiable by inspection and need no blind pass of their own.

**This is a recommendation for Francesco, not a gate-pass.** Approval of
ADR-0042 and of R0433's passage past Gate 2 rests with him alone
(Manifest §6.3 and *Human and AI Collaboration*; Roadmap §3). My
recommendation is that **ADR-0042 is not yet ratifiable**, and that B-3
in particular be put in front of him as what it is — a choice between
buying the last few nanoseconds and keeping four structural guarantees
that three ratified Denise ADRs were written to protect.
