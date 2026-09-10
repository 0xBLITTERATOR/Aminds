# R0446 — Gate 3 addendum implementation notes: ADR-0054 D3 Amendment A1

Model: `gate-new-mechanism-implementation` (Opus), the release's Gate 3
model decided once (ADR-0054 D6) and re-entered with the narrow brief
`docs/gate3_amendment_a1_brief.md` rather than re-decided per Gate.
Branch `release/r0446-denise-deferred-quiet-run`, from `d2c6e640` (the
ratification commit). Two commits: `02afc81d` (the model change) and
`6639b26d` (the three checks).

Authority: ADR-0054 "D3 — Amendment A1", RATIFIED by Francesco 2026-09-10
("Ratifico"), including the one-time re-basing of D5's host floor. Where
this document and the ratified text disagree, the ADR wins.

---

## 1. What was implemented

### 1.1 `src/machine/am_chipset.c` — the two hunks

`den_emit_run(chipset, merged, code, present, rgb, n)` added immediately
above `den_quiet_run`, and `den_quiet_run`'s per-period loop replaced by
one call `den_emit_run(chipset, rgb, 0u, 0u, rgb, 4u * cnt);` with the
now-unused `unsigned i;` dropped. `den_emit` keeps its body and its single
caller (`den_tick`'s per-period tail); `den_tick` is untouched; no header
change.

**The two function bodies were verified byte-for-byte identical to the
MEASURED candidate** (`…/scratchpad/wt-r0446-v13/src/machine/am_chipset.c`,
the V13 arm whose +4.77 % reading the amendment cites) with `diff` over
`sed -n '/^static void den_emit_run/,/^}/p'` and the same over
`den_quiet_run`. Both diffs are empty. This is not decoration: the
amendment's whole case is a measurement, and a re-typed cousin of the
measured code would silently invalidate it. The linked `den_flush` of this
tree's Release `-flto` build is **1,688 bytes** (`nm -S`, `0x698`) — the
exact figure the ADR records for V13, and 1,840 for the prototype, also
exact.

**`den_emit_run`'s header (Gate 2 C9)** carries, in the ADR's own order:
the equivalence to **n** calls of `den_emit` for every n ≥ 1, with the
reason it is NOT m calls (the saturated line, where m calls — possibly
none — would leave `den_hold` unwritten, and the hold is the pixel's
colour, not a buffer index); that n = 0 cannot occur (`den_quiet_run`
passes `4u * cnt`, `den_flush` admits the run only under `next_load > k`,
so cnt ≥ 1 and n ≥ 4) and what would differ if it could; that the bound is
defensive and unreachable in practice (908 ≤ 912 on the longest line, so
m = n always) for ADR-0015's infallible-tick reason; **why caching `units`
and `cur` across the loop is sound** — nothing in the loop writes them,
the three buffers are distinct objects from the two counters, and
`den_cur` flips only at hpos 0, which coupling (b) of ADR-0054 D1 keeps
outside every run because the append is strictly the `else` of the
boundary branch (this is the §16.3 fact the function owes); that the hold
takes `rgb` and never `merged` (ADR-0038 D4 / C-DS9, the node008F
override); and that **the indexed-store spelling and the anchored room
ternary are NORMATIVE because check 8 reads them**, with the
pointer-alias form named as rejected on principle rather than on its
number. It also states the measurement that motivates the function, so the
"why" is in the file and not only in the ADR (§7.2).

### 1.2 `tests/check_denise_structure.sh` — three checks

**Check 8**, re-written. `den_spr`'s writers become a function-site list in
the checks-12/14/16 idiom (`awk` function tracking + `sed` whitelist
`den_emit|den_emit_run|den_tick|den_quiet_run|den_flush`, want
`den_emit den_emit_run `), the count re-based to 2, and the existing `-A4`
guarded sub-check **kept at 1 with its meaning restated in the PASS text:
it covers `den_emit` alone**. `den_emit_run`'s bound is pinned instead over
the comment-stripped body between `/^static void den_emit_run/` and `/^}/`:

| clause | grep | want |
|---|---|---|
| `units`' provenance | `^\s*unsigned units = chipset->den_units;$` | 1 |
| `cur`'s provenance | `^\s*unsigned cur = chipset->den_cur;$` | 1 |
| the room ternary, ANCHORED | `\?\s*\(AM_CHIPSET_DEN_LINE_PERIODS - units\)\s*:\s*0u;` | 1 |
| `m = min(n, room)` | `^\s*unsigned m = \(n < room\) \? n : room;$` | 1 |
| the loop limit | `^\s*for \(i = 0u; i < m; i\+\+\) \{$` | 1 |
| the INDEXED stores | `chipset->den_(line\|code\|spr)\[cur\]\[units \+ i\]\s*=` | 3 |
| the write-back | `chipset->den_units = \(uint16_t\)\(units \+ m\);` | 1 |
| no second advance | `chipset->den_units` (plain) | 2 |

The PASS and FAIL texts name what is pinned and the **named blind spot**:
the greps pin spellings, not arithmetic — a differently-spelled store
elsewhere in the file is caught by the site list, one inside `den_emit_run`
by the store count, one outside `am_chipset.c` by check 18.

**Check 11**, re-written. Counts to 2 and 2 (`den_hold =`, `den_hold =
rgb;`) AND a **new** function-site list (whitelist
`den_emit|den_emit_run|den_tick|den_colour|den_quiet_run|den_flush`, want
`den_emit den_emit_run `). The reason is in the file's header: at one site
a bare count IS a site pin; at two it is not, and check 11 guards the one
place this model overrides a literal sentence of node008F.

**Check 17**, one clause. `den_emit_run(chipset` called from exactly one
site, whose function is `den_quiet_run` (the `nquiet`/`quiet_fns` idiom,
whitelist `den_quiet_run|den_tick|den_flush`).

**Header.** One paragraph each for 8, 11 and 17 — why two sites, why a
list rather than a count, why the spellings are normative, and (for 17)
why the call-site clause has to live there rather than in 8 or 11.

The banner stays **EIGHTEEN** facts; no check was added or removed. The
script emits **19 PASS lines for 18 checks** (check 15 loops once per
quiescence flag), unchanged.

---

## 2. Deviations from the brief

**D-1 — `den_emit`'s HEADER COMMENT annotated in place (the brief says
"`den_emit` unchanged").** Its *body* is unchanged, and its behaviour, its
signature and its position are unchanged. But its header asserted two
things this amendment makes false: *"den_tick's per-period tail and
den_quiet_run's loop both end here"* and *"the ONE site … that check 8
asserts, and den_hold keeps the ONE assignment from `rgb` that check 11
asserts."* Shipping a comment that states the opposite of the code beside
it, and of two structural checks, is precisely the No Magic defect
(Manifest §7.2) — and this amendment's own principle is *"§6.5 applied to
the text, not only the code"*, which is why it annotates six ratified
passages in place rather than leaving them to be discovered. The paragraph
is therefore annotated, dated, in the project's usual bracket form, with
the body left alone and everything that still holds (the defensive bound,
the hold outside it, `rgb` not `merged`) explicitly restated as unchanged.
Comments are stripped by `cc -fpreprocessed -dD -E` before every
structural grep, so no check reads the annotation, and no code moved.

**D-2 — the `den_tick` step-6 call-site comment left as it stands.**
Line ~8468 reads *"STEP 6 — EMIT, at its ONE SPELLING since R0446
(ADR-0054 D3) … See den_emit's own header."* Considered and deliberately
NOT edited: it describes `den_tick`'s own step 6, which does still have
exactly one spelling, and it delegates to the header that now carries the
amendment. Editing it would be a third hunk in the file for no gain in
accuracy. Recorded here so that the choice is visible rather than assumed.

No other deviation. No golden was regenerated, nothing was merged, nothing
was pushed.

---

## 3. Mutation verification

Every re-written check and the new clause were mutation-verified, in the
manner R0445's check 16 and this release's own eighteen checks were: apply
the mutation to `src/machine/am_chipset.c`, run
`bash tests/check_denise_structure.sh`, record the detection, restore.
The ADR's own list (nine mutations) was used verbatim. The mutations are
source-level: the checks read preprocessed text, not a compiled binary, so
a mutation need not compile (m7, which writes through a `const` pointer,
does not) — what is being tested is the check's discrimination.

**Unmutated tree: 19 PASS lines, 0 FAIL, exit 0.**
**Every mutation produced exactly ONE FAIL line, and it was the check
named for it.**

| # | mutation | check that caught it | how it read |
|---|---|---|---|
| A1-m1 | `i < n` for `i < m` in the loop | **8** | shape `[1 1 1 1 **0** 3 1 2]` — the loop clause |
| A1-m2 | one indexed store replaced by a pointer alias (`uint16_t *line = &…; line[i] = merged;`) | **8** | shape `[1 1 1 1 1 **2** 1 2]` — the store count; the site list still read `den_emit den_emit_run`, exactly as the ADR predicted |
| A1-m3 | a third `den_spr` writer function (a store added to `den_flush`) | **8** | "3 assignments outside reset (want 2) … in functions: `den_emit den_emit_run den_flush`" |
| A1-m4 | `units` initialised from a literal (`0u`) instead of `den_units` | **8** | shape `[**0** 1 1 1 1 3 1 **1**]` — provenance and the two-mentions clause together |
| A1-m5 | the write-back `chipset->den_units = (uint16_t)(units + m);` dropped | **8** | shape `[1 1 1 1 1 3 **0** **1**]` |
| A1-m6 | an added `chipset->den_units++;` after the loop | **8** | shape `[1 1 1 1 1 3 1 **3**]` — the clause Gate 2 §B.2 asked for by name |
| A1-m7 | a second `chipset->den_hold = rgb;` in `den_colour` | **11** | "3 assignments … in functions: `den_colour den_emit den_emit_run`" |
| A1-m8 | `den_emit_run` called from `den_tick`'s per-period tail | **17** | "`den_emit_run`: 2 call(s) in functions: `den_quiet_run den_tick` (want 1, `den_quiet_run`)" — and note checks 8 and 11 both still PASS under it, which is exactly why this clause lives in 17 |
| A1-m9 | `- units + 1` in the room ternary | **8** | shape `[1 1 **0** 1 1 3 1 2]` — the anchored form fails where a loose substring grep would pass |

No mutation escaped, and none was excused. Unlike this release's first
Gate 3 (mutation 17c, which forced R-3), no clause had to be strengthened
after the fact: the ADR's specification of check 8 already carried the
`den_units`-mentions clause Gate 2 identified as the one an
otherwise-complete spelling set would miss.

---

## 4. What Bare-Metal Target Validation this still needs

Stated, not performed — Bare-Metal Target Validation on the physical
Raspberry Pi 4 is Francesco's alone, and nothing in this Gate attempted,
simulated or approximated it.

- **D5's SECOND A72 reading**, unchanged in form by this amendment: two
  images from the `--no-ff` merge commit and its first parent, default
  configuration, busy_real guest swap, same session, six `none` runs per
  boot, the compared figure the median of the six `wall_ms` (the mean of
  the third and fourth in sorted order), spike ≤ 96.5 % of base (≥ 3.5 %
  faster), with the ±1-unit `none` flatness gate, `throttled = 0x0`
  throughout, identical `steps` and `cck` across the arms, and the RAW UART
  capture of all thirteen `[run]` lines as the evidence. The amendment adds
  no header, no struct field, no HAL surface and no instrumentation, so
  neither arm acquires any asymmetry and `sizeof(am_machine_t)` holds at
  1,320,176.
- One consequence of §5's finding below that the target session should
  know: the amended default `kernel8.img` is **525,736 bytes** (was 523,624
  on the pre-amendment branch tip, 522,472 on main).

---

## 5. One finding that is not a deviation and not a defect, and must be read

The default cross build's **linker warning set is NOT identical to the
pre-amendment tree's** — see `docs/gate4_amendment_a1_result.md` §4 for
the full reading. In one sentence: the amendment's +2,112 bytes of text
push `.rodata`'s end past `0x100000`, `.bss` moves from `0x100000` to
`0x101000`, and `ld` can no longer give it its own 64 KiB-aligned
`PT_LOAD`, so it merges the two segments and emits one
`LOAD segment with RWX permissions` warning the pre-amendment default
build did not emit. It is a segment-layout diagnostic about an ELF the
target never loads (the boot artifact is the flat `objcopy` image, and
`.bss` is `NOLOAD`); it is reported here because D5 says *any* oracle
difference is Francesco's to read, not Gate 3's to wave through.
