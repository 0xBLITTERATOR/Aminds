# R0446 — Gate 2 Architecture Review: ADR-0054 D3 Amendment A1

**Scope:** ONE amendment — the section `### D3 — Amendment A1` of
`docs/adr/0054-denise-deferred-quiet-run.md` (lines 304–382) and the status
line's mention of it (line 3). The rest of ADR-0054 is RATIFIED and is read
here as context, not re-litigated; where the amendment contradicts a
ratified decision — including ADR-0054's own — that is reported.

**Model and effort, stated rather than assumed (No Magic, §7.2, and the
no-silent-escalation discipline of `CONCURRENT_RELEASE_PROTOCOL.md` rule
14).** This Gate is NOT part of the Machine Timing milestone's design phase
(that phase closed 2026-08-24; the active state file is
`CUSTOM_CHIPSET_MILESTONE_STATE.md`), so the milestone override does not
apply and no `model: fable` was called for. Settings actually read:
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and **no model or effort key**; the user-level
`~/.claude/settings.json` carries `"model": "claude-fable-5-1[1m]"` and **no
`effortLevel` key**; `.claude/agents/gate-architecture-review.md`
frontmatter carries `model: opus`, which takes precedence for this subagent.
This review was configured to run, and ran, on the frontmatter default
(Opus-class). No fallback was observed in this invocation. Effort level is
whatever the invoking session set; no `effortLevel` key exists at either
settings scope, so Max effort is **not** enforced by configuration and is
not claimed here.

**Evidence base actually read.** ADR-0054 in full; ADR-0038 (D4/D5/D6/D8
annotations); `docs/gate4_result.md` §§1–5; `tests/host/amendment_a1_timing_raw.txt`;
the branch implementation `src/machine/am_chipset.c` (`den_window`,
`den_emit`, `den_tick`, `den_quiet_run`, `den_flush`); the candidate
implementation in the scratch worktree
`…/scratchpad/wt-r0446-v13/src/machine/am_chipset.c`;
`tests/check_denise_structure.sh` (checks 6, 8, 10, 11, 12, 14, 15, 16, 17,
18, read as source, not as prose); `docs/gate3_brief.md`; Manifest §§6.3,
6.4, 6.5, 7.2, 7.3, 7.5, 14.2, 14.3, 14.4, 15.6, 16.2, 16.3. The candidate
was also **executed against the structural checks** (result in §B below) —
the one experiment this review ran.

---

## 0. What is genuinely new, stated precisely

Not the deferral, not the quiet run, not the equivalence proof — all of
those are ADR-0054's ratified architecture. What A1 introduces is narrower
and should be named as such:

> **A second named function inside `am_chipset.c` writes `den_line`,
> `den_code`, `den_spr`, `den_units` and `den_hold`.** From R0427 to
> R0446-as-shipped there has been exactly one such writer; A1 makes it two,
> and re-decides the two structural checks (8 and 11) that existed
> specifically to assert "one".

That is the entire architectural surface of the amendment. Everything else
in it — the measurement, the compiler discussion, the alternatives
paragraph — is argument about whether that one change is warranted.

**It is a variation on a pattern this project resolved twice, in this very
release.** ADR-0054 D3 already re-decided check 12 from "one call site" to
"exactly two named sites" (`den_tick`, `den_quiet_run`) and already licensed
a second producer of `present` against ADR-0038 D6, in both cases by naming
the second site and giving the check the whitelist edit that lets it *see*
the site rather than pass over it. R0445 did the same shape for check 16's
writer whitelist. A1 is that pattern applied a third time. The review's bar
is therefore not "is a second site ever acceptable" — ADR-0054 answered that
— but "is A1 held to the same standard of naming, checking and in-place
annotation that ADR-0054 held check 12 to." On the substance, yes. On the
specification of the two check re-writes and on the in-place annotations,
not yet: that is where this review's conditions sit.

---

## A. Exactness — is `den_emit_run(…, n)` identical to n calls of `den_emit`?

Derived independently from the two bodies, without reference to the ADR's
claim.

**`den_emit`** (`src/machine/am_chipset.c:8322-8332`), one call, with
`u0 = chipset->den_units`, `c = chipset->den_cur`, `LP = 912u`
(`include/aminds/am_chipset.h:1360`, `den_units` is `uint16_t` at `:2714`,
the three buffers `[2][912]` at `:2717-2719`, `den_cur` `uint8_t` at
`:2722`):

- if `u0 < LP`: `den_line[c][u0] = merged`, `den_code[c][u0] = code`,
  `den_spr[c][u0] = present`, `den_units = u0 + 1`;
- unconditionally: `den_hold = rgb`.

**n calls**, arguments identical each time, nothing else running between
them. Let `room = LP − u0` when `u0 < LP`, else 0, and `m = min(n, room)`.
The first `m` calls take the guarded branch (each re-reads `den_units`,
which only they advance) and write indices `u0 … u0+m−1`; the remaining
`n − m` calls fall through. Final state: three buffers written at
`u0 … u0+m−1` in row `c`, `den_units = u0 + m`, and `den_hold = rgb`
**iff n ≥ 1**.

**`den_emit_run`** (candidate, `…/wt-r0446-v13/src/machine/am_chipset.c:8578-8595`):
`units = den_units`, `cur = den_cur`, `room = (units < LP) ? LP − units : 0`,
`m = min(n, room)`; loop `i < m` writes `[cur][units + i]` in all three
buffers; then `den_units = (uint16_t)(units + m)`; then `den_hold = rgb`
**unconditionally**.

Case by case:

| case | n calls of `den_emit` | `den_emit_run(…, n)` | identical? |
|---|---|---|---|
| `u0 + n ≤ LP` (the only reachable case) | writes `u0…u0+n−1`, `den_units = u0+n`, hold set | same, `m = n` | **yes** |
| `u0 < LP < u0 + n` (partial saturation) | writes `u0…LP−1`, `den_units = LP`, hold set | `m = room`, same | **yes** |
| `u0 == LP` (saturated) | no store, `den_units = LP`, hold set (n times, same value) | `m = 0`, no store, `den_units = LP`, hold set once | **yes** |
| `n = 0` | nothing at all; **hold NOT written** | hold **is** written | **no** |

**Findings.**

1. For every `n ≥ 1` the two are behaviourally identical, including at and
   past the bound. The index range is safe: `i < m ≤ room` gives
   `units + i < LP`, and nothing inside the loop mutates `den_units` or
   `den_cur`, so hoisting them into locals is sound (they are distinct
   objects from the buffers, so no legal aliasing can perturb them). The
   `(uint16_t)` cast is exact: `units + m ≤ 912`. The candidate's
   `chipset->den_units = (uint16_t)(units + m);` and the ADR's
   `den_units += m` are the same thing.

2. **The ADR's own equivalence sentence is wrong in one case, and it is the
   case D3 argues most carefully about.** ADR-0054:338-341 says
   *"Behaviourally identical to **m** calls of `den_emit`"*. When `m < n`
   — the saturated line — `m` calls of `den_emit` would leave `den_hold`
   **unchanged** (m may be 0), whereas `den_emit_run` writes it. The correct
   statement is *n* calls, for `n ≥ 1`. The irony is exact: D3's ratified
   text (lines 231-240) and `den_emit`'s header (`:8299-8304`) both insist
   that the hold sits outside the bound precisely so that a saturated line
   still holds — and the amendment's equivalence sentence, as written, gives
   that back. **The code is right; the sentence is wrong.** → **C1**.

3. `n = 0` is unreachable by construction and should be said so rather than
   left to the reader: `den_quiet_run` passes `4u * cnt`
   (candidate `:8657`), and `den_flush`'s guard admits the call only when
   `next_load > k` (`src/machine/am_chipset.c:8702-8705`), so `cnt ≥ 1` and
   `n ≥ 4`. Additionally the bound itself is unreachable in practice: a
   227-clock line emits 4 periods at `hpos 0` plus 4 × 226 deferred = 908 ≤
   912, which is why `den_emit`'s header calls the guard *defensive and
   unreachable*. Both facts belong in the amendment; neither is there. →
   **C1**, **C8**.

4. `den_hold` receives `rgb` and never `merged` at the new site as well
   (candidate `:8594`), so C-DS9 / ADR-0038 D4's substance is preserved.
   The only caller passes the same value for `merged` and `rgb`, so the
   quiet run's emitted colour is COLOR00 in both buffers exactly as the
   per-period form produced.

**Verdict on A: the amendment's code is exact. Its equivalence claim, as
worded, is not.**

---

## B. The two re-written checks — do they pin what they claim?

### B.1 Evidence: the candidate run against the checks as they stand

Running `bash tests/check_denise_structure.sh` in the candidate worktree
gives 17 PASS and exactly two FAIL:

```
  [FAIL] den_spr has 2 assignments outside reset and 1 of them are
  [FAIL] den_hold has 2 assignments outside reset, 2 of them from the
```

This is the expected shape (the script edits are Gate 3's work, not the
candidate's) and it is also the most useful single piece of evidence in this
review, because of *what* check 8 reports: **2 assignments, 1 guarded.**

### B.2 Check 8 — the specification is under-determined, and the gap is the dangerous one

Check 8 today (`tests/check_denise_structure.sh:460-477`) is two greps: a
count of `chipset->den_spr[…][…] =`, and a `grep -A4` anchored on the
literal `chipset->den_units[[:space:]]*<[[:space:]]*AM_CHIPSET_DEN_LINE_PERIODS`
that counts `den_spr` stores within four lines of it. `den_emit_run`'s bound
is spelled on the **local** `units` (candidate `:8583-8584`), so the `-A4`
anchor does not see it — hence "1 of them are inside the guard". A Gate 3
that changed only the two expected numbers (`n -eq 2`, `guarded -eq 1`)
would produce a check that passes while asserting nothing at all about the
new site's bound.

The amendment's own words (ADR-0054:349-354) are:

> *"in `den_emit_run` within a loop whose limit `m` derives from
> `AM_CHIPSET_DEN_LINE_PERIODS - units` (the check greps that derivation
> inside the function)"*

That single grep is not sufficient, and the shortfall is precisely the
class of defect check 8 exists to prevent — a store past the end of a
912-entry array inside a tick ADR-0015 forbids to fail, corrupting whatever
follows in `am_chipset_t` silently. `LP − units` is a bound **only if**
`units` is `chipset->den_units` and **only if** the store index base is
`units` and **only if** the loop limit is `m`. None of those three is
implied by the derivation grep.

**Concrete, implementable form (offered so the condition is actionable, not
merely a complaint).** Over the comment-stripped `engine` text the script
already builds:

```sh
run_body=$(printf '%s\n' "$engine" | sed -n '/^static void den_emit_run/,/^}/p')
u_prov=$(printf '%s\n' "$run_body" | grep -cE '^[[:space:]]*unsigned units = chipset->den_units;$')
c_prov=$(printf '%s\n' "$run_body" | grep -cE '^[[:space:]]*unsigned cur = chipset->den_cur;$')
room=$(printf '%s\n'  "$run_body" | grep -cE '\?[[:space:]]*\(AM_CHIPSET_DEN_LINE_PERIODS - units\)[[:space:]]*:[[:space:]]*0u;')
mmin=$(printf '%s\n'  "$run_body" | grep -cE '^[[:space:]]*unsigned m = \(n < room\) \? n : room;$')
loop=$(printf '%s\n'  "$run_body" | grep -cE '^[[:space:]]*for \(i = 0u; i < m; i\+\+\) \{$')
stor=$(printf '%s\n'  "$run_body" | grep -cE 'chipset->den_(line|code|spr)\[cur\]\[units \+ i\][[:space:]]*=')
back=$(printf '%s\n'  "$run_body" | grep -cE 'chipset->den_units = \(uint16_t\)\(units \+ m\);')
# want: 1 1 1 1 1 3 1
```

plus the existing two counts re-based to `n -eq 2` and the `-A4` guarded
count kept at 1 **with its meaning restated** (it now covers `den_emit`
only), and — the checks-12/14/16 idiom — a function-site list asserting the
two `den_spr` writers are exactly `den_emit den_emit_run`:

```sh
spr_fns=$(printf '%s\n' "$engine" \
  | awk '/^[a-zA-Z_].*\(/ { fn=$0 } /chipset->den_spr\[[^]]*\]\[[^]]*\][[:space:]]*=/ { print fn }' \
  | sed -E 's/.*[^a-zA-Z_](den_emit|den_emit_run|den_tick|den_quiet_run|den_flush)\(.*/\1/' \
  | sort -u | tr '\n' ' ')   # want "den_emit den_emit_run "
```

**What still escapes it, stated honestly** (a check whose blind spots are
not named is a comment): the grep set above pins *spellings*, not
arithmetic. It would catch the realistic mutations — `i < n` instead of
`i < m`; pointer aliases replacing the indexed stores; a third writer
function; `units` initialised from anything but `den_units`; the write-back
dropped. It would **not** catch a mutation that keeps every spelling and
inserts a second, different expression later (e.g. an added
`chipset->den_units++` after the loop, which no clause forbids) — closing
that would need `den_units` writer-site counting inside the function, which
is worth one extra grep (`grep -c 'chipset->den_units'` in `run_body` = 2:
the read and the write-back). Note the ADR's chosen ternary spelling is what
makes the `room` grep robust: an off-by-one mutation
`(AM_CHIPSET_DEN_LINE_PERIODS - units + 1)` fails the anchored `) :  0u;`
form, whereas a loose substring grep for `AM_CHIPSET_DEN_LINE_PERIODS -
units` would pass it. That reasoning belongs in the ADR, since it is the
reason the spelling is normative. → **C2**.

### B.3 Check 11 — today it is a bare count, and "two sites" makes a bare count weaker than the one it replaces

Check 11 (`tests/check_denise_structure.sh:514-530`) has **no function-site
extraction at all**: it counts `chipset->den_hold[[:space:]]*=` (want 1) and
`= rgb;` (want 1). At one, the count alone *is* a site pin. At two it is
not: any second `chipset->den_hold = rgb;` anywhere in the file — in
`den_colour`, in `den_flush`, in `den_tick`'s head — satisfies `n == 2 &&
from_rgb == 2` if the one in `den_emit_run` were removed or moved. Check 11
guards the single place where this model overrides a literal sentence of
node008F, an override invisible whenever no sprite is armed; weakening it is
not acceptable as a side effect of a performance amendment.

The amendment's wording ("at **exactly two sites, in `den_emit` and
`den_emit_run`**") is right in intent, but ADR-0054 specified the analogous
edits to the letter — check 12: *"the expected site list AND the check's sed
function whitelist"*; check 15: *"the check's want-list AND its sed function
whitelist"*; check 16: *"a replacement… and the sed whitelist gains…"*. A1
must say the same for check 11, because check 11 has no whitelist to gain —
one must be **added**, in the checks-12/14 idiom:

```sh
hold_fns=$(printf '%s\n' "$engine" \
  | awk '/^[a-zA-Z_].*\(/ { fn=$0 } /chipset->den_hold[[:space:]]*=/ { print fn }' \
  | sed -E 's/.*[^a-zA-Z_](den_emit|den_emit_run|den_tick|den_colour|den_quiet_run|den_flush)\(.*/\1/' \
  | sort -u | tr '\n' ' ')   # want "den_emit den_emit_run "
```

→ **C3**.

### B.4 Other checks — what the amendment says, and what is actually true

The amendment (line 360-361) asserts *"Checks 6, 10, 12, 14, 15, 16, 17, 18
are unaffected; check 17 gains `den_emit_run`'s single call site."*
Verified against the script's source, with the candidate in place:

| check | affected? | evidence |
|---|---|---|
| 3 (`den_load` / `den_load_words` sites) | no | `den_emit_run` calls neither; ran PASS |
| 5, 9, 13 (reset lines) | no | no new state; `sizeof` unchanged |
| 6 (`bpl_vertical_open`, two named callers) | no | new function does not call it; `caller_fns` still `bpl_tick den_window`; ran PASS |
| 10 (`den_sprites`, one site) | no | ran PASS |
| 12 (`den_collide`, two named sites) | no | ran PASS; whitelist `den_tick\|den_quiet_run` needs no edit |
| 14 (`clxdat`, two writers) | no | ran PASS |
| 15 (quiescence flags) | no | ran PASS; `den_emit_run` touches neither flag |
| 16 (`den_sr`/`den_sr_left`/`den_out`/`den_hist` writers) | no, and **fail-safe**: its sed whitelist does not name `den_emit_run`, so a future shift-register write placed there would leave the raw signature line in `fns` and FAIL loudly | `:661-714`; ran PASS |
| 17 (flush sites, quiet-run guard, append, hook) | **yes, as the amendment says** | `:715-792`; ran PASS today because `den_emit_run` is not in any of its token sets |
| 18 (nothing outside `am_chipset.c` assigns a Denise input) | no | ran PASS; `den_emit_run` is `static` in `am_chipset.c` |
| 8, 11 | **re-written** | FAIL today, as designed |

So the amendment's list is materially correct. Two defects in it:

- it is self-contradictory in one sentence — "17 … unaffected; check 17
  gains…" (→ **M1**);
- adding `den_emit_run` to check 17 is a *new* clause, not a numeric edit
  (check 17 currently has no `den_emit_run` token set), and the ADR should
  say what it pins: `den_emit_run` called from exactly one site, and that
  site inside `den_quiet_run`, in the `nquiet`/`quiet_fns` idiom already at
  `:721-728`. Worth doing — it is what keeps "the run fill exists for the
  quiet run and nothing else" true. (→ **C2**, same paragraph.)

One check the amendment does not mention and should: **checks 8's and 11's
mutation verification.** `docs/gate3_brief.md:63-64` required *"Every check
mutation-verified as R0445's check 16 was."* Two re-written checks inherit
that obligation and A1 does not restate it. (→ **C2**.)

---

## C. §6.4 — does the "Why" paragraph cite only facts the named documents carry?

Every number in ADR-0054:306-324 and 363-372 was checked against
`docs/gate4_result.md` and `tests/host/amendment_a1_timing_raw.txt`.

| claim in A1 | source | carried? |
|---|---|---|
| D3 form "busy_real **+1.05 %**" | gate4_result.md:4, :108 | **yes** |
| "against D5's **+5 %** floor" | ADR-0054:461 | yes |
| prototype "on the same host **+4.98 %**" | gate4_result.md:109 | yes (proto arm, 15-pass run) |
| attribution arm "recovered the whole gap" | gate4_result.md:110 (+4.75 %), :140-142 | yes, but the source says "**essentially** the whole gap" (→ M2) |
| V5 "+4.7 %" | gate4_result.md:241; raw:12 (+4.68 %) | yes |
| V6 "+0.2 %" | gate4_result.md:242; raw:23 (+0.21 %) | yes |
| sync/reset/`den_flush` "within noise" | V7 +0.85, V7b +0.80, V8 +0.61 vs shipped +0.43…+1.20 (raw:17,18,28,32,38) | yes |
| V10 "+4.4 %" | gate4_result.md:246; raw:33 (+4.39 %) | yes |
| `den_flush` "708 bytes … 1,688–1,840 bytes" | raw:43 (`nm -S`: shipped 708; proto/V5/V10/V12 1,840; V13 1,688) | yes |
| shipped "+1.20 %", A1 "+4.77 % (4.7608 s)", pointer "+4.85 %", proto "+4.49 %", "interleaved ×9 in one run" | raw:36-41 (job `brfig7qut`, nine samples per arm) | **yes, all four, same run** |
| "this host reads the PROTOTYPE at +4.2…+5.4 %" | raw:8,13,19,24,29,35,41 → 4.22 … 5.37 | yes |
| "the floor was derived from a host that read +7.0 %" | gate4_result.md:164-171; ADR-0054:56, :461 | yes |
| "he chose (b), 2026-09-09" | gate4_result.md:215-219, :230 | yes |

**No misattributed citation was found.** Under Francesco's standing ruling
(2026-09-06, ADR-0047) a citation to a document that does not carry the
claim is BLOCKING; none of the seventeen checked claims falls into that
class. The numeric discipline here is good — and one choice deserves
explicit credit rather than silence: A1 quotes the shipped form at its
**highest** observed reading (+1.20 %, from the same interleaved run as its
own +4.77 %) rather than Gate 4's headline +1.05 %, which argues *against*
its own case. That is the correct way to present a same-run comparison.

**One claim is an inference presented as a fact.**

> *"the compiler treats the two shapes differently (the linked `den_flush`
> is 708 bytes with the per-period call, 1,688–1,840 bytes with the run
> fill: **the fill is vectorised**, the per-period call is not)"* (ADR-0054:321-324)

The named document does carry the sentence — `gate4_result.md:252-255` says
the same — so this is not the misattribution class. But the *evidence*
behind it, in both documents, is `nm -S` symbol sizes and nothing else. A
~1 kB size difference is consistent with vectorisation and with a dozen
other things (unrolling, the loop being fully inlined, different scheduling,
an inlined `den_quiet_run`). No disassembly is cited anywhere in the release.
Under §6.4 and §7.2, "vectorised" is a mechanism claim and must either be
evidenced (`objdump -d` on `den_flush` in each build, showing SIMD stores)
or downgraded to what was measured ("the two shapes compile to code of very
different size — 708 B vs 1,688–1,840 B by `nm -S` — consistent with the
fill being widened; the mechanism was not disassembled"). It costs one
command. The claim is **not** load-bearing for the decision — the timing is
— which is why this is a condition and not a blocker. → **C4**.

Two smaller precision points: "the prototype's own loop on the same host
measured +4.98 %" conflates the *prototype* arm (+4.98 %) with the
*loop-swap* arm (diag, +4.75 %) — both are in the source, but the sentence
attributes one arm's number to the other's description (→ **M2**); and the
Gate 4 §5 process defect (the first round of variants whose edit scripts had
not applied, and the briefly-recorded "does not reproduce") is disclosed in
`gate4_result.md:257-264` but not referenced from the amendment, which cites
§5's conclusions. A ratification-facing text that leans on §5 should point at
§5's own recorded defect, since it is the reason §5's variants were verified
by reading the built source before timing (→ **M2**).

---

## D. §6.5, §7.3, and the alternatives accounting

### D.1 Smallest correct change — the code: **yes**

`diff` of the candidate against the branch is exactly two hunks
(`…/wt-r0446-v13/src/machine/am_chipset.c`): `den_emit_run` added
(`:8570-8595`), and `den_quiet_run`'s four-line loop replaced by one call
(`:8657`), with its now-unused `unsigned i;` removed. Nothing else in the
file, and no other file, is touched — `git status` in that worktree lists
`src/machine/am_chipset.c` alone. No header change, so `am_chipset_t` and
the three `sizeof(am_machine_t)` assertion sites are untouched and Gate 4's
1,320,176 figure stands. `den_emit` keeps its single caller
(`den_tick:8475`) and is referenced nowhere outside `am_chipset.c`, so no
`-Werror=unused-function` exposure. This is a textbook §6.5 delta.

### D.2 Smallest correct change — the ADR text: **no**

A1 declares its own blast radius as "the run emit and the two checks", but
the amendment leaves **six passages of ratified text asserting the
opposite**, four of them in ADR-0054 itself:

| location | what it now says, falsely |
|---|---|
| ADR-0054:231-240 (D3's `den_emit` bullet) | `den_emit` is "**the one site** of the three buffer stores and `den_units++` … and of `den_hold = rgb`"; "check 11 (a site count)" |
| ADR-0054:630-637 (alternative (G) adopted) | "a fourth `den_spr` assignment → `den_emit` (check 8); a second `den_hold` site → `den_emit` (check 11)" |
| ADR-0054:651 (Consequences) | "**Checks 6/8/11 keep their single sites** through `den_window`/`den_emit`" |
| ADR-0054:589 (D6 Bounds) | the `am_chipset.c` item list omits `den_emit_run`; the check delta reads "3, 5, 6, 12, 15, 16, 17, 18" — **8 and 11 are absent**, and so is the mutation-verification obligation for them |
| ADR-0038:313-321 (D5 annotation, written for R0446) | "`den_quiet_run` emits its run's periods **THROUGH `den_emit`** … which is why **check 8 is unchanged** rather than re-written" |
| ADR-0038:219-227 (D4 annotation, written for R0446) | `den_hold` "is still … **the ONE assignment site check 11 counts**" |

A1 does say "(ADR-0038 D4/D5 amended in place by this amendment — the
precedent is this ADR's own check 12)", which is the right instinct and the
right precedent, but it neither names the sentences that are now false nor
extends D6's bounds. `docs/gate3_brief.md:45-64` carries the same stale
check delta. This project's own convention — visible in the four ADR-0038
annotation blocks and in the memory *"the ratified ADR text is clean
decisions; the Gate 2 history moves to `docs/adr_history.md`"* — is that
amendments annotate in place and D6 lists every file the release touches.
→ **C6**.

### D.3 Does A1 reintroduce alternative (D)?

ADR-0054's rejected alternative (D) (lines 612-615) is *"Keep the
prototype's duplicated window/emit/hold sites and re-decide checks 6/8/11."*
A1 (line 377-382) answers: *"Alternative (D) … is NOT what this amendment
does."*

That is too clean by half, and the honest accounting is better for A1 than
the overclaim is. Decomposing (D) into its three parts:

- **the window** — (D) duplicated it; A1 does **not**. `den_window` remains
  the one spelling, check 6 is untouched and passes (verified by running
  it). **(D) rejected here.**
- **the emit and the hold** — (D) duplicated them and re-decided checks 8
  and 11; **A1 does exactly that.** There are now two functions containing
  the three-store-plus-bound-plus-hold sequence, and checks 8 and 11 are
  re-decided. **(D) adopted here, in substance.**
- **the manner** — (D)'s prototype form stored through pointer aliases,
  which D5 said would *"EVADE check 8's regex rather than re-decide it"*.
  A1's indexed stores are visible to a grep and the checks are re-written
  rather than evaded. **(D)'s objectionable manner rejected.**

So the accurate sentence is: *A1 adopts (D) for the emit and the hold, in
the disciplined form D5 pre-declared — named function, indexed stores,
checks re-decided and re-written rather than evaded — and rejects (D) for
the window.* Saying "(D) is NOT what this amendment does" invites a later
reader to conclude the single-site invariant survived intact, when two of
(D)'s three named check re-decisions are precisely what is being ratified.
Under §7.2 the distinction that matters — re-decided versus evaded — is
strong enough to carry A1 on its own; it does not need the overclaim. →
**C5b** (folded into C5's wording condition below as a separate bullet;
numbered **C7** in the finding list).

### D.4 §7.3 priority order

| priority | effect of A1 |
|---|---|
| **Historical Fidelity** | Neutral on observables (§A: bit-identical for every reachable n), and **positive** on the standing ruling that holding real Amiga speed is a fidelity requirement, not an optimisation (Francesco, 2026-09-04). A1 restores the ~4-point model-side gain the D3 form gave back. |
| **Architectural Correctness** | The cost. One invariant moves from "one site" to "two named, checked sites". Mitigated exactly as ADR-0054 mitigated check 12: both sites named in the ADR, both visible to a re-written check, both inside the owning module. Not evaded. |
| **Maintainability** | The real, unstated price: **two spellings of the same store sequence must now be kept in step by hand**. A change to what a period emits (a fourth buffer, a different code) must be made twice. Nothing in A1 pins that correspondence — checks 8 and 11 count sites, not equivalence — and nothing in the test suite compares the two paths directly. This is worth one sentence in the Consequences, and worth noting that the *behavioural* backstop is D5's oracle set (the trace goldens exercise both paths), not a structural one. |
| **Reproducibility** | Unchanged in kind; the oracle set must be re-run (→ C8). |
| **Performance** | The purpose: +4.77 % vs +1.20 % on the same run. |
| **Development Convenience** | Not a factor. |

The ordering is respected: A1 pays Architectural Correctness and
Maintainability for Historical Fidelity (real-time capability), which is the
correct direction under §7.3, and it pays as little of it as the measured
outcome allows. ADR-0054 D3 itself pre-authorised this trade being put to
Francesco: *"the invariant is not traded for the number without Francesco's
decision"*. A1 is that decision. **But A1 nowhere states the §7.3 reasoning
in its own words**, and a ratification-facing amendment whose whole content
is a priority-order trade should show the trade explicitly. → **M5**.

### D.5 What else could Francesco reasonably want that is not there?

- The **pointer-store variant V12** was built and measured (+4.85 %, raw:39
  — nominally the *fastest* of the three run forms) and is mentioned only as
  a datum. It is a genuine alternative and it was rejected for a stated
  architectural reason (it would evade check 8's indexed-store grep — D5's
  own "an evaded check is worse than an amended one"). It belongs in the
  alternatives list with that reason, so that the record shows the fastest
  form was declined on principle and not overlooked. → **M3**.
- **What A1 does to the D5 instrument chain**, which is an argument in its
  favour and is absent (see §E). → **M4**.
- **Who implements A1 and under which Gate.** ADR-0054 D6 ends *"Gate 3 by
  `gate-new-mechanism-implementation` (Opus) — new mechanism"*. A1 is a
  30-line delta to an already-implemented release; whether it re-enters that
  Gate or is a Gate 3 addendum on the branch should be stated, per the Gate
  Model Policy's "decided once, recorded" discipline. → **M6**.
- **The maintainability sentence** of D.4. → **M5**.

---

## E. D5's second A72 reading, and the honest status of the +5 % host floor

### E.1 The instrument: unchanged, and its validity is *improved*

A1 changes nothing about the second reading's instrument, and this review
finds no reason it should: the images are still built from the `--no-ff`
merge commit and its first parent (ADR-0054:538-545), still default
configuration, still busy_real, still six `none` runs per boot with the
compared figure the median of six `wall_ms` (mean of the 3rd and 4th
sorted), still ≥ 3.5 % (spike ≤ 96.5 % of base), still with the ±1-unit
flatness / `throttled = 0x0` / identical-`steps`-and-`cck` validity gates,
still with the RAW UART capture as the evidence. A1 touches only model code
inside `am_chipset.c`; it adds no instrumentation, no profile wrap, no
struct field, and no HAL surface, so neither arm's build acquires any
asymmetry. `sizeof(am_machine_t)` is unchanged (no header edit), so the
`_Static_assert` in `src/hal/rpi4/main.c` and the two prose sites keep
Gate 4's 1,320,176. **The instrument and its validity survive A1
untouched.**

More than that — and A1 should say so, because it is the strongest
architectural argument in its favour that the text does not make. Gate 4
recorded a real gap in the D5 chain (`gate4_result.md:175-180`): *"The A72
read the prototype, not the shipped form. … The A72 has never run
`den_emit`."* The **first** A72 reading (+6.81 %), the one that opened
Gate 3, was taken on a run-fill form; the D3 shipped form was, on the host,
a different population (~4 points apart). A1 puts the shipping code back
into the same population as the arm that passed the first reading — by the
amendment's own measurement, *"the three run forms are one population, the
per-period form is not"*. That does not pre-empt the second reading; it
makes the first one relevant to what will actually ship. → **M4**.

### E.2 The +5 % floor: stated candidly, but not decided — and the amendment's own summary contradicts it

A1's performance paragraph (lines 363-372) is candid about the numbers: it
reports +4.77 %, it reports the prototype's own +4.2…+5.4 % spread on this
host, and it repeats Gate 4's caveat that the floor was calibrated on a
+7.0 % reading this host does not reproduce. Nothing is hidden.

But two things are missing, and one is a direct internal contradiction:

1. **It never says, in plain words, that D5's host acceptance criterion is
   still not met.** D5's text is unambiguous (ADR-0054:460-462): *"Host
   acceptance: all oracles identical AND … **busy_real ≥ +5 %**"*. A1 reads
   +4.77 %. The paragraph argues around the number ("the amendment recovers
   the prototype's whole gain, which is what option (b) asked") without ever
   stating the conclusion the reader has to draw for himself.

2. **A1's "What does not change" says the opposite.** Line 377-378: *"D4's
   sync, **D5's oracles, thresholds** and A72 rule … do not change."* The
   +5 % host floor **is** one of D5's thresholds, and proceeding on +4.77 %
   changes its effect whether or not its text moves. As written, ratifying
   A1 would ratify both "the +5 % threshold is unchanged" and "we proceed at
   +4.77 %" in the same section.

This is the finding that most needs Francesco's own hand, because it is not
a drafting slip — it is a pre-declared numeric condition being passed
through. The project has a settled way of handling exactly this (his
condition-trigger discipline, and the ADR-0051/R0443 precedent of a one-time
recorded and motivated exception): a written condition exists to detect a
**structural** deficit; a recorded exception is admissible only when the
trigger is understood. Here the trigger *is* understood, and unusually well:

- the structural deficit the floor was written to detect — "the helper form
  gives the quiet run's gain back" — is **repaired**: A1 reads within noise
  of the prototype in the same interleaved run (+4.77 % vs +4.49 %) and the
  per-period form is a separate population (+1.20 %);
- the floor's *number* was derived as "+7.0 % less an allowance", and this
  host reproduces neither the +7.0 % nor, for the prototype, a reading
  reliably above +5 % (4.22 … 5.37 across seven runs).

So the defensible disposition exists. It must be **written and ratified**,
not left implicit. The amendment should replace the "thresholds do not
change" clause with an explicit disposition — the natural one being a
re-base rather than a waiver, e.g.:

> *D5's host acceptance criterion "busy_real ≥ +5 %" was calibrated on a
> prototype reading of +7.0 % that this host does not reproduce (it reads
> the prototype at +4.2…+5.4 %). For this amendment it is re-based, as a
> one-time recorded exception under §7.3 with its motivation stated, to its
> structural intent: **the shipped form must read within noise of the
> prototype's own reading in the same interleaved run**. Measured:
> +4.77 % against the prototype's +4.49 % in job `brfig7qut`. The +3.5 %
> A72 threshold of D5's two readings is untouched and remains the ship
> gate.*

Wording is Francesco's; what this review requires is that the disposition be
explicit and his. → **C5**.

### E.3 Which artifacts A1 invalidates, and what must be re-run

Not stated anywhere in A1, and it must be:

- `docs/gate4_result.md`'s "spike (SHIPPED)" arm is **no longer the shipped
  form**. That document's headline verdict ("busy_real +1.05 % against a
  floor of +5 %") becomes a record of the superseded form. It should carry a
  dated pointer to A1 rather than being silently outrun by it.
- **No exactness oracle has been run against the V13 form.** Gate 4 §1's
  eighteen-row table (verify green, the 24 `denise_state_*` goldens, three
  `test_denise_trace` goldens, the four frozen guests' CCK, the six
  memcmps, 18/18 structural checks, no heap, `sizeof`, both cross builds)
  was taken on `c86a2b94`. The amendment's equivalence argument is sound
  (§A above re-derives it independently) but an argument is not an oracle
  run, and this ADR's own D5 says *"any oracle difference → not shipped"*.
  A1 must state that Gate 3 implements it and **Gate 4 re-runs the full D5
  oracle set**, with checks 8 and 11 in their re-written form and
  mutation-verified. → **C8**.

---

## F. Architectural boundaries touched, and how

| boundary | touched? | how |
|---|---|---|
| **§14.2 Layer Responsibility** | no | The delta is entirely inside `src/machine/am_chipset.c`, the Denise model. No CPU, no bus, no timing, no HAL. |
| **§14.3 No Leakage** | no | `den_emit_run` is `static`; `include/aminds/am_chipset.h` is byte-unchanged (verified by diff); no new public symbol, no new type, no ABI or `sizeof` movement. |
| **§14.4 Bare-Metal HAL Boundaries** | no | No HAL file changes; the RPi4 `_Static_assert` and the `mmu.h` prose keep the same figure. |
| **§15.6 State Ownership** | **yes, at the sub-module level** | `den_line`, `den_code`, `den_spr`, `den_units`, `den_hold` remain owned by Denise; the number of *writer functions inside the owner* goes 1 → 2. Ownership in §15.6's sense (one component owns the state) is intact; what moves is ADR-0038 D4/D5's finer single-site convention, and it moves by explicit re-decision with both sites named — the same move ADR-0054 D3 already made for check 12. |
| **§16.2 Component Isolation** | no | No new cross-component call; `den_emit_run` is called only from `den_quiet_run`, itself called only from `den_flush` (check 17). |
| **§16.3 No Hidden Coupling** | **yes, and it is currently undocumented** | The new function caches `den_units` and `den_cur` in locals across a loop. That is sound *only because* nothing in the loop writes either, and `den_cur` flips only at `hpos 0`, which by coupling (b) of ADR-0054 D1 never falls inside a run. This is precisely the class of fact §16.3 requires to be written where it lives. `den_emit_run`'s six-line header (candidate `:8570-8577`) says none of it — against `den_emit`'s forty-line header immediately above it, which explains the bound, the hold's placement and the node008F override. → **C9**. |

No convention (C-DN1…C-DN10, C-DS9, C-CX1…C-CX8, C-PO-*) is touched. No
Roadmap scope question arises: R0446 is a Denise model release inside the
active Custom Chipset milestone (`CUSTOM_CHIPSET_MILESTONE_STATE.md`), and
A1 narrows rather than widens it.

---

## G. Does A1 require a new ADR (§7.5)? — No, and here is why

"No new ADR" is a conclusion, not a default. The reasoning:

1. **A1 changes an existing decision, it does not make a new one.** Its
   entire content is a modification of ADR-0054 D3 (which named `den_emit`
   as the single emit site) plus the two check re-decisions D3 owns. §7.5's
   trigger is a *significant architectural choice*; this is the same choice
   D3 already recorded, taken again with the measurement D5 required before
   taking it.
2. **ADR-0054 D5 pre-declared this branch and reserved it to Francesco.**
   Lines 462-472 name the failure branch, name its structural price
   (check 11 would FAIL, check 8 would be evaded), and require *"amending
   this ADR to re-decide checks 8 and 11 explicitly"*. An amendment is what
   D5 asked for by name. A separate ADR would split one decision across two
   records and leave D5 pointing at nothing.
3. **The project's own precedent is amendment-in-place.** ADR-0053 was an
   "implementation-only amendment of ADR-0037 D3/D4"; ADR-0054 D3 amends
   ADR-0038 D6 in place; the four ADR-0038 annotation blocks are R0446's own
   work. A1 is the same shape one level down.
4. **It still requires ratification.** Manifest §6.3 (architectural
   authority) and the standing instruction that ADR ratification is the one
   place work stops both apply: A1 re-decides two structural invariants and
   (per C5) disposes of a pre-declared numeric acceptance criterion. It goes
   to Francesco, and this review's verdict is a recommendation, not a pass.
5. **Recording.** ADR-0054 remains the fifty-fourth ADR; the ADR *count* in
   `CUSTOM_CHIPSET_MILESTONE_STATE.md` does not move. The state file's live
   register should nonetheless record **A1 as a dated amendment of ADR-0054
   with its own ratification date**, since the file is the project's index of
   what was decided when, and an amendment that re-decides two structural
   checks is not visible from an unchanged ADR count.

---

## H. Should this go back to Gate 0 or Gate 1?

No. Nothing in A1 changes the release's scope (Gate 0's F-DD1…F-DD8 stand
untouched: what a program can observe, who writes Denise's inputs, why
deferral is exact) or its specification beyond the amendment's own bounded
delta. The one artifact that must move backwards is **Gate 4**, which must
be re-run for the amended form (C8) — that is the normal consequence of
changing model code after Gate 4, not a scope or specification failure.

---

## Findings

**BLOCKING: none.** The mechanism is exact, the delta is minimal, the
citations carry their claims, and the invariants are re-decided rather than
evaded. Every finding below is fixable in the amendment's own text or in its
Gate 3, without touching the design.

### Conditions (must be satisfied before ratification / before Gate 3 closes)

- **C1 — the equivalence sentence is wrong in the saturated case.**
  ADR-0054:338-341 claims identity with "**m** calls of `den_emit`". With
  `m < n` (and especially `m = 0`), m calls would leave `den_hold`
  unchanged while `den_emit_run` writes it — the very case D3's ratified
  text and `den_emit`'s header argue about. Replace with: identical to **n**
  calls for **n ≥ 1**; add that `n = 0` cannot occur (`den_quiet_run` passes
  `4·cnt` and `den_flush`'s guard gives `cnt ≥ 1`, so `n ≥ 4`), and that the
  bound is unreachable in practice (908 ≤ 912 on the longest line), so
  `m = n` always.

- **C2 — check 8's re-write is under-specified in exactly the dimension the
  check exists to protect.** The ADR asks only for a grep of the
  `AM_CHIPSET_DEN_LINE_PERIODS - units` derivation. That is a bound only if
  `units` is provably `chipset->den_units`, the store index base is `units`,
  and the loop limit is `m`. Specify all of them (the script in §B.2 is one
  implementable form: provenance of `units` and `cur`, the anchored ternary,
  `m = min(n, room)`, `for (i = 0u; i < m; i++)`, the three
  `[cur][units + i]` stores, the `(uint16_t)(units + m)` write-back, and a
  `den_emit den_emit_run` function-site list). State also that the existing
  `-A4` "guarded" sub-check remains 1 and now covers `den_emit` only —
  otherwise a numeric-only edit produces a check that passes while asserting
  nothing about the new site (verified: running the checks on the candidate
  reports *"2 assignments outside reset and 1 of them are inside the guard"*).
  Add check 17's new `den_emit_run` clause (one call site, inside
  `den_quiet_run`) in the existing `nquiet`/`quiet_fns` idiom, and restate
  `gate3_brief.md:63-64`'s mutation-verification obligation for both
  re-written checks.

- **C3 — check 11 has no function-site list today, and "two sites" makes a
  bare count weaker than the check it replaces.** At n = 1 the count *is* a
  site pin; at n = 2 any second `den_hold = rgb;` anywhere satisfies it. The
  ADR must say check 11 **gains** a site whitelist (`den_emit
  den_emit_run`), in the checks-12/14 idiom — the same "want-list AND sed
  whitelist" wording ADR-0054 used for checks 12, 15 and 16.

- **C4 — "the fill is vectorised" is an inference presented as a fact
  (§6.4, §7.2).** The only evidence in the release is `nm -S` symbol sizes
  (raw:43). Either evidence it (`objdump -d` on `den_flush` in both builds,
  showing the widened stores, committed beside the raw timing) or reword to
  what was measured. Not load-bearing for the decision, which is why it is a
  condition and not a blocker.

- **C5 — D5's +5 % host floor is not met (+4.77 %), and A1 simultaneously
  says D5's thresholds do not change (line 377-378).** Resolve it
  explicitly and in Francesco's own hand: state plainly that the numeric
  floor is not met; then either waive it, re-base it to its structural
  intent (the wording offered in §E.2 — within noise of the prototype's own
  same-run reading — is this review's recommendation, on the evidence that
  the floor was calibrated on a +7.0 % reading this host does not
  reproduce and that A1 reads +4.77 % against the prototype's +4.49 % in the
  same interleaved run), or fail it. A pre-declared numeric condition may be
  excepted once, recorded and motivated; it may not be passed through
  silently.

- **C6 — six passages of ratified text now assert the opposite of A1, four
  of them inside ADR-0054 itself.** Annotate in place, the way this release
  annotated ADR-0038: ADR-0054:231-240 (D3's "the one site"),
  ADR-0054:630-637 (alternative (G)'s "→ `den_emit` (check 8) / (check 11)"),
  ADR-0054:651 (Consequences, "Checks 6/8/11 keep their single sites"),
  ADR-0054:589 (D6 Bounds — add `den_emit_run` to the `am_chipset.c` list
  and checks 8 and 11 to the check delta), ADR-0038:313-321 (D5's *"which is
  why check 8 is unchanged rather than re-written"*), ADR-0038:219-227
  (D4's *"still the ONE assignment site check 11 counts"*), and
  `docs/gate3_brief.md:45-64`'s check delta.

- **C7 — the alternative-(D) paragraph overclaims (line 377-382).** A1 does
  adopt (D) for the emit and the hold — two of its three named check
  re-decisions — and rejects it for the window and for the aliased stores.
  Say that. The distinction A1 actually earns (re-decided, not evaded;
  named, not duplicated blindly) is strong enough without the overclaim, and
  the overclaim would mislead a later reader into thinking the single-site
  invariant survived.

- **C8 — no exactness oracle has been run against this form; say what must
  be re-run and what is superseded.** Gate 4's eighteen-row table was taken
  on `c86a2b94`, whose "spike (SHIPPED)" arm is no longer the shipped form.
  A1 must state that Gate 3 implements it and Gate 4 re-runs the full D5
  oracle set (verify, the 24 `denise_state_*` goldens with sync, the three
  `test_denise_trace` goldens, the four guests' CCK, the six memcmps, 18/18
  structural checks with 8 and 11 re-written and mutation-verified, no heap,
  `sizeof`, both cross builds, Release `-Werror`), and that
  `docs/gate4_result.md` gets a dated pointer to A1.

- **C9 — `den_emit_run`'s header does not carry its own coupling (§16.3,
  §7.2).** Six lines against `den_emit`'s forty. It must state: the
  equivalence to n calls of `den_emit` (n ≥ 1) and why; why caching
  `den_units`/`den_cur` across the loop is sound (nothing in the loop writes
  them; `den_cur` flips only at `hpos 0`, which coupling (b) keeps outside
  every run); that the hold is outside the bound for `den_emit`'s node008F
  reason and takes `rgb`, never `merged`; and that the indexed-store
  spelling and the ternary bound are **normative**, because check 8 reads
  them.

### Minor

- **M1** — line 360-361 contradicts itself: "Checks … 17 … are unaffected;
  check 17 gains `den_emit_run`'s single call site."
- **M2** — "the prototype's own loop … measured +4.98 %" attributes the
  *prototype* arm's figure to the *loop-swap* (diag, +4.75 %) description;
  and "recovered the whole gap" drops `gate4_result.md:141`'s
  "**essentially** the whole gap". Also worth a pointer to §5's own recorded
  process defect, since A1 leans on §5's variants.
- **M3** — the pointer-store form (V12, +4.85 %, nominally the fastest run
  form) is reported as a datum but not recorded as a considered-and-rejected
  alternative with its reason (it would evade check 8's indexed-store grep —
  D5's "an evaded check is worse than an amended one").
- **M4** — A1 closes an instrument gap Gate 4 named (`gate4_result.md:175-180`:
  the first A72 reading was taken on a run-fill form the shipped D3 form was
  not in the same population as; A1's form is). That is a genuine argument
  in A1's favour and is absent from the text.
- **M5** — A1 never states its own §7.3 reasoning, and never names the
  maintainability price it incurs (two spellings of the same store sequence
  to keep in step by hand, with only the behavioural oracles — not a
  structural check — as the backstop). Both belong in the amendment: one
  sentence each.
- **M6** — the amendment does not say who implements it (ADR-0054 D6 routes
  Gate 3 to `gate-new-mechanism-implementation` (Opus); whether a 30-line
  delta re-enters that Gate or lands as a Gate 3 addendum should be decided
  once and recorded, per the Gate Model Policy).

---

## Gate 2 verdict — a recommendation for Francesco, not a gate-pass

> ## PASS WITH CONDITIONS
>
> 0 BLOCKING · 9 CONDITIONS (C1–C9) · 6 MINOR (M1–M6)

The architecture is sound. `den_emit_run` is behaviourally identical to the
per-period emit for every reachable argument — re-derived here independently
from the two bodies, not taken from the ADR — and the change is confined to
one file, two functions, and no public surface. The invariant it costs is
re-decided the way this release already re-decided check 12: the second site
is named in the ADR, kept inside the owning module, and made visible to a
structural check rather than allowed to slip past one. Under §7.3 the trade
runs in the permitted direction, and D5 pre-declared it as Francesco's to
make.

What holds it short of an unconditional pass is not the mechanism but the
text he would be ratifying: an equivalence sentence that is wrong in the one
case D3 argues hardest about (C1); two check re-writes specified below the
standard ADR-0054 itself set for checks 12/15/16, one of which would come
out weaker than the check it replaces (C2, C3); six ratified passages left
asserting the opposite of the amendment (C6); and — the one that is properly
his and not a drafter's — a pre-declared +5 % host acceptance criterion that
is not met, sitting next to a sentence saying D5's thresholds do not change
(C5).

**Recommended disposition:** apply C1–C4 and C6–C9 as drafting and Gate 3
work; bring C5 to Francesco as an explicit, motivated, one-time disposition
of the +5 % floor (this review recommends re-basing to its structural
intent, on the evidence that the floor was calibrated on a reading this host
does not reproduce and that A1 restores the prototype's own gain); then
ratify. **Final approval authority is Francesco's; this document approves
nothing.**

---

*Gate 2 Architecture Review, R0446 / ADR-0054 Amendment A1 — 2026-09-10.
Prepared by the `gate-architecture-review` subagent (Opus), blind: no
expected verdict was supplied. Repository read at
`release/r0446-denise-deferred-quiet-run` @ `4d97183f`; candidate
implementation read at
`…/scratchpad/wt-r0446-v13/src/machine/am_chipset.c` (b8ca0358 + the A1
delta). Nothing in the repository was modified except this file.*
