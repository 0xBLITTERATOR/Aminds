# Gate 2 — Architecture Review (attempt 2) — R0433 / ADR-0042

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent,
acting as the **Denise owner's** review (Prompt 2 rule 4; Prompt 3 §3.1's
equivalence obligation). The review was performed in two phases, in this
order and without overlap: (1) **blind** — the revised ADR, the Gate 0
record, the Release Document, the code at HEAD, the structural script,
the memcmp suites and the corpus were read and every claim re-derived
from scratch, with `gate2_review_attempt1.md` unopened; (2) **closure** —
attempt 1 was then opened and its B-1, B-2, B-3 and C-1 … C-12 verified
one by one against what phase 1 had already established. Section 3's
closure table is therefore a check, not a summary: every "closed" in it
was reached independently before the item was read.

**Model in force, read from the settings files rather than assumed
(§7.2).** Both files actually in force were read.
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and nothing else — no `model`, no `fallbackModel`,
no effort key. `~/.claude/settings.json` carries **`"model": "opus"`**,
`"agentPushNotifEnabled": true` and a `permissions` block. This
subagent's frontmatter default is Opus and no per-invocation override
was passed; the review ran on **Opus (`claude-opus-5`)**. The Machine
Timing design-phase override does **not** apply — that phase closed
2026-08-24 (`CLAUDE.md`'s own override section) and this is RTF-3 work
under the Custom Chipset milestone's state file. Escalation to Opus for
Gates 2 and 3 is Gate 0's own dependency-analysis finding under
`CONCURRENT_RELEASE_PROTOCOL.md` rule 13, not re-litigated here.
**No fallback was observed or inferred**; neither settings file carries
a `fallbackModel` key. **Neither file carries an `effortLevel` key**
(O-8) — `CLAUDE.md`'s statement that the user file "already forces
`effortLevel: max` globally" remains untrue of the files as they stand,
exactly as attempt 1's O-11 recorded.

**Date:** 2026-09-04. **HEAD reviewed:** `d5f153d`.

**Artifacts reviewed:** `docs/adr/0042-denise-quiescence-gate.md`
(revised, Proposed); `releases/R0433_Denise_Quiescence_Gate/docs/research_gate0.md`;
`releases/R0433_Denise_Quiescence_Gate/R0433_Denise_Quiescence_Gate.md`.

**Context read:** `CLAUDE.md`; Manifest §4.1, §4.3.1, §4.5.1, §6.3–§6.5,
§7.2, §7.3, §7.5, §10.1, §11.1, §14.2–§14.4, §15.6, §16.2–§16.3, §17.7,
§21.3; Roadmap v1.3 §12 and v1.4 (proposal) §9 and its revision history;
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`;
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`;
`CUSTOM_CHIPSET_MILESTONE_STATE.md` (§1, §3b, §3d, the live register
including line 503, the release ledger); ADR-0037, ADR-0038, ADR-0039
(D1/D3/D4/D5/D6 and their convention rows), ADR-0040, ADR-0041 (draft,
for the sibling shape only).

**Code read at HEAD:** `src/machine/am_chipset.c` — `den_tick`
(6950–7205) in full, `den_load` (6253–6261), `den_colour` (6286–6428)
in all four colour paths, `den_sprites` (6457–6736) in full,
`den_collide` (6771–6913) in full, `spr_deliver` (4021–4029),
`bpl_tick`'s plane-1 landing (3495–3523), the BPL1DAT / BPLxDAT / SPRx /
CLXCON / COLORxx write cases, `am_chipset_reset`'s Denise and sprite
lines, `am_chipset_tick`'s engine order (7500–7774),
`am_chipset_display_line`; `include/aminds/am_chipset.h` (the field
block 2290–2413, the CLXCON/CLXDAT macros 984–1010, the sprite block
1690–1703); `tests/check_denise_structure.sh` — **all fourteen checks
read as greps, not as header prose**; `tests/machine/test_timing_master_clock.c:918-919`
and `tests/machine/test_denise_collisions.c:1251-1252` (the prefix
memcmps); `tests/execution/rulez.c` and `tests/execution/crt0.s` (the
R0362 guest, in full); `src/hal/rpi4/main.c:114-117`,
`src/hal/rpi4/mmu.h:22`.

**Measurements performed for this review** (host `cc`, aarch64 LP64;
erratum 3b records the cross compiler agreeing with the host on this
struct): `sizeof(am_chipset_t) == 8056`, `_Alignof == 8`,
`offsetof(den_cur) == 8048` — **seven bytes of tail padding** —
`offsetof(den_hist) == 608`, `sizeof(am_machine_t) == 1319000`. With
this release's two `uint8_t` flags added after `den_hist` **and**
R0432's `aud_quiet` added as well, all three figures are **unchanged**.
See C-6.

---

## 0. What is genuinely new — restated, because the revision changed it

Attempt 1 named three new surfaces. The revision closes one of them and
sharpens the other two, so the statement is re-made here rather than
carried forward.

1. **The first derived-state entry gate on a ratified pixel engine**, and
   this remains the genuinely new architecture. Every prior gate in this
   model is keyed on a *register* (DMACON, BPLEN, `blt_busy`,
   `dsk_active`) or on a *state machine's own state* (R0432's
   `aud_state`). This one is keyed on the *contents* of serializers,
   histories and converters — internal machine state with no register
   face. The risk profile of that category is unchanged: a register-keyed
   gate is wrong only if the register is misread; a contents-keyed gate
   is wrong if any single contributing field is left out of the
   predicate. Attempt 1's B-2 was exactly that failure, and it is now
   fixed.

2. **Not new any more: a second producer.** Attempt 1's item 2 — the
   gated clock as a second producer of the emitted triple, of `den_hold`
   and of `clxdat` — is *gone*, and its disappearance is the single most
   important thing about this revision. Moving the gate inside the loop
   and inside `den_sprites`/`den_collide` (B-3, option (a)) means every
   single-producer property ADR-0037 D3, ADR-0038 D6 and ADR-0039 D3
   established survives literally, and `check_denise_structure.sh` needs
   no edit for that reason. I verified this against the greps rather
   than against the ADR's claim about them (§1, D3).

3. **A new, weaker relationship between a derived field and the state it
   derives from.** This is genuinely new *in this revision* and the ADR
   has not yet noticed it. D2's move from "re-derive at the end of every
   ungated clock" to "re-derive at the line boundary" turns both flags
   from **pure functions of other machine state** into **functions of the
   machine's trajectory**: after quiescence is reached mid-line the flag
   stays 0 until the next `hpos == 0`. D1 still describes them with the
   old sentence, and cites a precedent (R0410–R0426's per-CCK derived
   scalars) that is re-derived every clock and therefore *is* pure. This
   is C-2 below — no behaviour is wrong, but the ADR's recorded
   justification is.

4. **An observable-equivalence claim proven against the model's own
   prior behaviour** (F-DQ5), with the Denise-state golden as its
   instrument. Still the right instrument, still a new artifact class,
   and the two-commit shape (C-7 of attempt 1) now makes it auditable.

**Does this need an ADR (§7.5)?** Yes, and the answer is not close: the
change alters *when* three ratified engines run, adds machine state,
amends decisions across three ratified ADRs, and touches a live-register
row whose text says "recorded here so nobody later 'improves' it".
ADR-0042 is the right vehicle. The narrower question this Gate must also
answer — *does the revision need a **second** ADR, or a new decision in
another owner's ADR?* — is **no**: the in-loop shape keeps every change
inside the three Denise ADRs' own decisions, and the amendment list now
names D6 of ADR-0037 and D4 of ADR-0039, which is where the two
non-obvious ones live. See C-1 for the one place the amendment list is
still short.

---

## 1. Item-by-item verification (D1 – D5)

### D1 — two derived flags, no cached constant: **CORRECT, WITH ONE FALSE SENTENCE**

**The playfield predicate is right, and its two implications are now
recorded.** `den_sr_left == 0 && den_out == 0 && den_hist[0..5] == 0`,
verified against `am_chipset.c:7034-7103`. Both implications check out
independently:

- `den_sr_left == 0` ⟹ `den_sr[i] == 0`: `den_load` (`:6253-6261`) is the
  only loader and always sets the counter to 16; `:7040` is a left shift
  of a `uint16_t`; sixteen of them leave 0. Holds at every inter-tick
  instant, reload-mid-word included (a reload resets both together).
- `den_hist[0..5] == 0` ⟹ `den_out == 0`: `:7081-7082` shifts
  `(den_out >> i) & 1` into `den_hist[i]` in **every** period, q = 3
  included, so at every inter-tick instant `den_hist[i] & 1` equals
  `(den_out >> i) & 1`; `den_out` carries only bits 0–5 (`:7039`).
  The `den_out` term is therefore redundant, and D1 now says so and
  labels it as defence kept under §7.2. Correct.

**The sprite predicate is now right, and B-2's reasoning is sound —
including the part attempt 1 could not check, which is *when* the timing
works out.** I re-derived it: at `spr_sr_left[n] == 1` the shift at
`:6568-6574` latches a possibly non-zero code into `spr_out[n]` **and**
takes the counter to 0 in the same period; the `else` at `:6576` that
clears `spr_out[n]` runs only at the **next even q**. So the window in
which `spr_sr_left == 0 && spr_out != 0` is real, and reachable through
C-DS10 and C-DS7 exactly as B-2 said.

The specific question this attempt was asked to settle — **is `spr_out`
already cleared at `hpos == 0`, i.e. at the instant the flag could be
re-derived?** — resolves as follows, stating the order inside `den_tick`
exactly. At `hpos == 0` `den_tick` executes, in this order: (i) the
publication block `:6962-6968` (swap, `den_units = 0`, `den_line_vpos`);
(ii) `hstart`/`hstop`/`vertical_open` `:6995-6997`; (iii) the four
periods, q = 0 first, and `den_sprites`' clearing `else` branch is
reached at q = 0. Therefore, **if the re-derivation is placed in the
publication block (the ADR's "the publication instant `den_tick` already
handles"), it observes the state left by the *previous* colour clock's
q = 3 — and a `spr_out` latched by a sixteenth shift at the previous
clock's q = 2 is still non-zero at that instant.** The predicate is
false, the flag is not set, and it is q = 0 of that very clock that
clears `spr_out`. Consequence: recognition is deferred to the *next*
line boundary. That is **safe** (safety only ever needs `flag ⟹
predicate`), it is **within** D2's own stated bound of "at most one line
of ungated clocks after quiescence is actually reached", and it is
**not** a defect. But it is also the case that makes D2's placement
ambiguity bite — see C-3.

**No cached constant: correct, and the closed form is exact.** I
re-derived `((clxcon >> 6) & clxcon & 0x3F) == 0` from `den_collide`'s
own loops rather than from the ADR. With `code == 0`: the plane loop
`:6836-6849` skips planes whose ENBP bit (bit `6 + (i-1)`,
`AM_CHIPSET_CLXCON_ENBP_SHIFT == 6u`, `am_chipset.h:985`) is clear, and
for an enabled plane the test `(code >> bit) & 1 != (mvbp >> bit) & 1`
reduces to "MVBP bit is 1" (`AM_CHIPSET_CLXCON_MVBP_MASK == 0x003Fu`,
`:986`). `cpf1` falls only on odd planes 1/3/5 → MVBP bits 0/2/4;
`cpf2` only on even planes 2/4/6 → bits 1/3/5. So `cpf1 && cpf2` ⟺ no
enabled plane has its MVBP bit set ⟺ `((clxcon >> 6) & clxcon & 0x3F)
== 0` — the `& 0x3F` masks the result of `(clxcon >> 6) & clxcon` to the
six plane bits, which is exactly `((clxcon >> 6) & 0x3F) & (clxcon &
0x3F)`. With `present == 0` the pair loop `:6865-6871` gives
`sp[k] == 0` for all k, so no PF–SP bit (`:6884-6893`) and no SP–SP bit
(`:6894-6911`) can be set. `hits` is therefore `PF1_PF2` (`0x0001`,
`:996`) or 0, and nothing else.

**Crucially, this derivation used the gate nowhere.** It is a statement
about `den_collide` with two zero operands, gated or not. The ADR's
claim that the closed form "is exact for every period with `code = 0`
and `present = 0`, gated or not" is therefore **verified**, and its
consequence — that placing it inside `den_collide` changes no ungated
result — follows. Two ungated cases where it now fires and did not
before: a border period (`code = 0` by `:7127`, though `!in_window`
returns first), and any in-window period of a blank display with no
sprite present. Both get the identical answer.

**The one false sentence.** D1 says the flags are "caches of pure
functions of other machine state … recomputable at any time". After
D2's weakening they are neither. See C-2.

**Placement:** correct, and the reason is correctly cited. The prefix
memcmps are at `test_timing_master_clock.c:918-919` and
`test_denise_collisions.c:1251-1252`, both up to
`offsetof(am_chipset_t, den_hist)` (= 608, measured). Two `uint8_t`
declared anywhere at or after `den_hist` are outside the prefix. I note
for completeness that the R0428 converter fields (`spr_sr_a`,
`spr_sr_b`, `spr_sr_left`, `spr_out`, `am_chipset.h:1698-1703`) sit
*inside* that prefix; nothing in this release writes them from a new
site, so the frozen assertion is untouched.

### D2 — invalidation and re-derivation: **BOTH SITES RIGHT; THE INSTANT UNSPECIFIED**

**`den_load`'s first line — right, and it is the only placement that
works.** Verified from the code, not from the ADR: `den_load` is called
at `:1349` (the BPL1DAT case, serving CPU and Copper) and at `:3522`
(`bpl_tick`'s plane-1 landing). Check (3) asserts exactly those two by
function name. Putting the clear in the callee covers both, adds no
third call site, and keeps the flag written only by Denise's own code —
which is *better* for §16.2 than a clear placed in `bpl_tick` would have
been.

**The same-clock ordering question, confirmed.** `am_chipset_tick` calls
`bpl_tick` at `:7634`, `cop_tick` at `:7652`, `spr_tick` at `:7680`,
`den_tick` at `:7731`. A plane-1 landing on colour clock N therefore
executes `den_load` — and clears `den_pf_quiet` — strictly before
`den_tick` runs at N, so clock N's four periods run **ungated** and the
landing is displayed from clock N's periods under the six-period tap
exactly as before. **Nothing further is needed at the `bpl_tick` site**;
the ADR's O-10 reasoning holds. The same argument covers `spr_deliver`
(`:4021-4029` → `am_chipset_custom_write`, verified: it composes
`SPR0POS + channel*4 + kind`), which runs in `spr_tick` at `:7680`, also
before `den_tick`.

**The SPRx case — right, and deliberately over-approximate.** Only DATA
arms and only CTL disarms, but clearing on any of the thirty-two offsets
is the rule a reader can check against the one case, and a 0 flag is
always safe. Cost: at most one extra ungated clock per write.

**The complete writer set — re-established here rather than trusted.** I
stripped comments from `am_chipset.c`, deleted `am_chipset_reset`, and
enumerated every assignment to every predicate input. Outside reset,
exhaustively: `den_sr` and `den_sr_left` are written in `den_load` and
in `den_tick`'s own loop; `den_out` and `den_hist` only in `den_tick`;
`spr_sr_a`, `spr_sr_b`, `spr_sr_left` and `spr_out` only in
`den_sprites`; `spr_armed` only at `am_chipset_custom_write:507` (CTL,
clear) and `:511` (DATA, set). **There is no other writer of any input,
anywhere.** Therefore the two invalidation sites are complete, and the
safety direction — *can a flag be 1 while a write between ticks has
falsified the predicate before the next tick?* — is **no**: every
inter-tick write of a predicate input passes through `den_load` or the
SPRx case, and each clears its flag in the write itself. Every other
writer is inside `den_tick`, which is the only reader.

**The line-boundary re-derivation — the design is sound, the
specification is one sentence short.** D2 says "at `hpos == 0` (the
publication instant `den_tick` already handles)". It does not say
whether the re-derivation runs at the **top** of the tick (inside the
publication block, before the four periods) or at the **end** of the
tick. The two are not equivalent for the invariant D1 states, and one of
them makes obligation 2 intermittently false. C-3.

**The not-invalidated list — verified item by item.** BPLCON0's BPU,
HIRES, HOMOD, DBLPF; BPLCON1's PF1H/PF2H; BPLCON2; DIWSTRT/DIWSTOP;
COLOR01–31; CLXCON; CLXDAT reads; BPL2..6DAT. The two that needed real
checking:

- **`den_colour(b = 0)` returns `den_color[0]` on all four paths, and
  sets `code`/`pf1`/`pf2` to 0.** Dual playfield `:6324-6340`:
  `pf1 = pf2 = 0`, so `front == 0` and `back == 0` whichever way PF2PRI
  points, falling to `den_color[0]`. HAM `:6366-6378`: `ctrl == 0`,
  `data == 0`, `case 0` returns `den_color[0]` — **and `den_hold` is
  read only on `ctrl` 1/2/3, so the constant is independent of the
  hold**, which the skip path needs. EHB `:6402-6407`: `code & 31 == 0`
  and bit 5 of `b` is 0, so no half-intensity shift. Ordinary `:6427`:
  the same register. In the D3 sketch the three locals are already
  initialised to 0 at the top of the loop body (`:7002-7004`), so the
  skip path leaves them at exactly the values `den_colour` would have
  written.
- **`den_sprites` returns the playfield colour untouched** when every
  `spr_out` is 0: presence `:6593-6598` yields 0, the object scan
  `:6632-6654` leaves `found == 0`, and `:6666` returns `rgb` before the
  resolver. The skip path's `return rgb` reproduces this exactly.

Also verified: with the histories all 0 and `den_out` 0, the skipped
shift `:7081` would have written 0 into 0, and the skipped serializer
block `:7034-7045` would have written `den_out = 0` over 0. The skip
leaves *identical* state, not merely identical output.

### D3 — the gate inside the loop and its helpers: **CORRECT, AND IT TRIPS NONE OF THE FOURTEEN**

I checked the revised shape against the **greps as written**, not against
the script's header prose. The result is that D3 as specified trips
**none** of the fourteen. Item by item for the six this attempt was
asked about, and briefly for the rest:

- **(6) `bpl_vertical_open`** — wants `defs == 1`, `callers == 2`,
  `complements == 1`. D3 states "nothing moves above the loop" and keeps
  the single `den_tick` call at `:6997`. Unchanged. **PASS.**
- **(8) `den_spr`** — wants exactly one assignment matching
  `chipset->den_spr\[…\]\[…\][[:space:]]*=`, and one of them inside
  `grep -A4` of the `den_units < AM_CHIPSET_DEN_LINE_PERIODS` guard.
  D3 adds no assignment; the store block `:7197-7202` is untouched and
  `den_spr` remains the third line after the guard, inside the `-A4`
  window. **PASS.**
- **(10) `den_sprites`** — wants exactly one call, in `den_tick`. The
  skip is *inside* the callee; the call site `:7142` is unchanged.
  **PASS.**
- **(11) `den_hold`** — wants exactly one assignment and exactly one of
  the form `= rgb;`. `:7203` is untouched; the skip path changes what
  `rgb` holds, not where `den_hold` is written. **PASS.**
- **(12) `den_collide`** — wants exactly one call, in `den_tick`, after
  `den_sprites` in that function's own text. `:7158` is unchanged and
  still follows `:7142`. **PASS.**
- **(14) `clxdat`** — wants `n == 2` assignments matching
  `chipset->clxdat[[:space:]]*=` in exactly the two functions
  `den_collide` and `am_chipset_custom_read_effect`. **This is the check
  where the revision is not merely adequate but better than the
  remedy attempt 1 itself proposed.** Attempt 1's option (a) sketch was
  `if (code == 0u && present == 0u) { clxdat |= den_hits_idle; return; }`
  — a *second* `chipset->clxdat =` inside `den_collide`, which would
  have taken `n` to 3 and **failed** check (14), because the check counts
  assignments and only then attributes them to functions. The ADR
  instead assigns the local `hits` and falls through to the single store
  at `:6912`. `n` stays 2. **PASS — and the ADR improved on its
  reviewer's own suggestion.**
- (1), (2), (5), (7), (9), (13) — no engine call moves, no ADR-0037/38/39
  D1 field is added or removed, no header macro changes. **PASS.**
- (3) `den_load` — the clear is a statement *inside* `den_load`, not a
  call. Count and functions unchanged. **PASS.**
- (4) `den_color` — counts *assignments* matching
  `chipset->den_color\[…\][[:space:]]*=`. The skip path *reads*
  `chipset->den_color[0]`; in `rgb = chipset->den_pf_quiet ?
  chipset->den_color[0] : den_colour(…)` the text following
  `den_color[0]` is ` :`, not `=`, so the regex does not match. The
  ungated path already reads the same register the same way at `:7128`.
  **PASS.**

**Does the `den_pf_quiet ? den_color[0] : den_colour(…)` conditional
create a second colour path that any check or convention forbids?**
**No.** No check counts reads of `den_color`; the border branch at
`:7126-7129` is already a second producer of `rgb` from the same
register and has been since R0427; and no convention of ADR-0037/0038/
0039 constrains where the playfield colour is *computed* — C-DS9 and
check (11) constrain where `den_hold` is *assigned from* it, which is
untouched. The one thing that must hold is that the conditional's two
arms agree under the predicate, and §1's D2 verification establishes
that they do, in all four colour modes.

**Cost, honestly.** The in-loop shape retains, per gated colour clock:
four loop iterations, four `p`/`in_window` computations, four
`den_sprites` calls, four `den_collide` calls (each performing the
closed form), twelve buffer stores and four `den_hold` stores. That is
materially more than the whole-clock gate attempt 1 rejected would have
retained. It is the right trade under §7.3 — Architectural Correctness
above Performance, four ratified single-site guarantees kept — but it
changes what the release should *expect* to measure. C-9.

### D4 — the proof and the Denise-state golden: **THE RIGHT INSTRUMENT, NOW WITH THE RIGHT SCENARIOS**

The argument is correctly structured and its third step, which failed
for the sprites at attempt 1, now holds: with `spr_out == 0` in the
predicate, the skipped `den_sprites` leaves state the ungated call would
have left unchanged.

**The two-commit shape (C-7) is right and auditable.** Commit 1 =
generator + goldens against the unmodified engine, its parent recorded
by hash with sha256s; commit 2 = the gate. One mechanical consequence
the ADR does not state: the new suite file is necessarily edited in
**both** commits, because commit 1 cannot reference `den_pf_quiet` or
`den_spr_quiet` (they do not exist yet) and obligation 2's invariant
assertions can therefore only be added in commit 2. Worth stating so
Gate 3 does not meet it as a surprise, or worse, weaken the
"goldens from the unmodified engine" rule to accommodate it (O-2).

**Scenario coverage.** (iii-b) is the B-1 witness and is correctly
specified as a *DMA* landing with BPLEN on, DDF open, BPU 1 and a
pointer into data — i.e. it reaches `bpl_tick:3522`, not the register
case. (iv) now disarms via SPRxCTL, so sprite quiescence is actually
re-entered; as written at attempt 1 it never was. (iv-b) is the B-2
witness and its parity is right: the comparator and shift run at q = 0
and q = 2, so a match at an **even** lores start position (SH0 = 0)
puts the sixteenth shift at q = 2 and leaves the colour clock ending
with `spr_out != 0` and both counters 0 — which is precisely the state
the third predicate term exists to exclude. (iv) and (iv-b) together
discharge obligation 7. Scenarios (i)–(viii) otherwise cover the drain
boundary at 64 periods (iii, short and long), the per-clock CLXDAT read
(v), the run-dry (vii) and both line-length regimes (viii).

**What the golden cannot see, stated because the ADR does not.** The
golden is generated from an engine that has no flags, so it can never
record the flags' own trajectory. Every property of *when* the flags
change — which is exactly what D2's weakening decides — must therefore
be asserted by the new suite directly, not by the golden. This is why
mutation 10 has no golden that fails, and why its stated detector must
be real (C-4).

### D5 — bounds and obligations: **BOUNDS OVERREACH IN ONE DIRECTION, UNDERREACH IN THREE**

**Files.** The list is right about the machine files and right to say the
structural script is *run* rather than edited. Two problems:

- It commits to editing `src/hal/rpi4/main.c` and `mmu.h`, which
  measurement says must **not** change (C-6).
- It does not name `am_chipset.c`'s line-boundary comment, which the
  design contradicts (C-5).

**The sweep** now carries code patterns as well as prose terms (C-9 of
attempt 1), and the six patterns chosen — `chipset->den_spr[`,
`chipset->den_hold`, `chipset->clxdat`, `bpl_vertical_open(chipset`,
`den_load(chipset)`, `offsetof(am_chipset_t` — are exactly the ones that
would have found attempt 1's B-3 sites. Correct.

**The interim live-register referent (C-11)** is right, and I verified
the premise rather than accepting it: `Aminds_Strategic_Roadmap_v1.4.md`
is headed "**PROPOSAL** … v1.3 remains in force until he approves it",
and neither v1.3 nor v1.4 contains the string RTF or "Real-Time
Fidelity" anywhere. The authorisation is real and recorded
(`CUSTOM_CHIPSET_MILESTONE_STATE.md:665-675`). A live-register row with
owner Francesco / the Roadmap revision and trigger "the next Roadmap
edit" is the correct instrument and nothing here blocks the release.

**Obligation 8's R0362 assertion — verified, and it is stronger than the
ADR claims.** I read the guest's own listing rather than inferring
anything. `tests/execution/rulez.c` performs I/O only through
`TRAP #15` (`putc68k`) and delays with a `SUBQ.L`/`BNE` loop;
`tests/execution/crt0.s` writes the TRAP #15 vector at `$BC`, calls
`main` and executes `STOP #$2700`. **Between them the guest writes no
custom register at all** — not $DFF140–$DFF17E, and not BPLCON0,
DIWSTRT, DDFSTRT or CLXCON either. So obligation 8's claim is true; it
should be stated in its stronger and more useful form, because what it
actually bounds is the *meaning* of the host figure: R0362 measures the
fully-gated path with the reset-value open window, which is the **best
case**, not a representative workload. C-9.

**Obligation 10's mutation list** is good and its two new entries (the
`den_load` clear removed → scenario iii-b; the SPRx clear removed →
scenario iv) are the right ones. Two entries name detectors that do not
exist: the re-derivation placement (C-4) and reset leaving a flag 0
(C-7).

---

## 2. Architectural boundaries touched, and how

- **§14.2 Layer Responsibility — touched, cleanly.** The whole change
  lives in the machine layer (`src/machine/am_chipset.c` and its
  header). No layer moves. Given C-6, the HAL is not touched at all.
- **§14.3 No Leakage — touched, cleanly.** The two flags have no
  register face, no accessor and no consumer outside `den_tick`. They
  are visible only through the whole-struct determinism memcmps, which
  is intended. `am_chipset_display_line` and C-DN8's borrowed-pointer
  contract are untouched; the §21.3 Display Representation is
  byte-identical by construction.
- **§14.4 HAL boundaries — not touched.** Measured: the two `uint8_t`
  fall inside the seven bytes of existing tail padding, so
  `sizeof(am_machine_t)` does not move and neither `_Static_assert` in
  `src/hal/rpi4/main.c` changes. C-6.
- **§15.6 State Ownership — touched, and correctly.** The flags are
  Denise's own derived state. `den_pf_quiet` is written only by
  `den_load` (Denise's own helper) and `den_tick`; `den_spr_quiet` only
  by the SPRx write case and `den_tick`. Writing Denise state from the
  register-write path is established precedent in this very file
  (`spr_armed`, `den_color`, `bpl_dat`, and the `den_load` call itself).
  What the revision changes for the better: the playfield clear now
  rides the *event* inside the callee rather than being duplicated at
  two call sites, which is ADR-0037 D6's own argument reused.
- **§16.2 Component Isolation — touched, and improved.** No new
  cross-engine call. `bpl_tick` still reaches Denise through exactly one
  call, `den_load`, and now carries the invalidation with it implicitly
  rather than needing its own knowledge of a flag.
- **§16.3 No Hidden Coupling — touched, and *not yet disclosed*.** The
  line-boundary re-derivation makes Denise's gating behaviour depend on
  the beam position, in a function whose own comment states in terms
  that the line boundary is not an event in Denise. That is a coupling
  the code will not disclose to the next reader. C-5.

**§7.3 priority order.** The release is justified as Historical Fidelity
(§4.5.1/§17.7 — the machine is below real time, and idle Denise is the
largest single per-CCK cost), which is rank 1, and its central
constraint is observable equivalence, which keeps rank 1 intact. B-3's
resolution chose Architectural Correctness (rank 2) and Maintainability
(rank 3) over Performance (rank 5) by keeping four single-site
guarantees at the cost of the four surviving loop iterations — the
correct ordering. C-6 (dropping the cache for a closed form) is the same
ordering applied again. The **one place the order is inverted** is
Alternative (I): the exact per-clock re-derivation is rejected on a bare
performance figure, and the inexact scheme adopted in its place is what
falsifies D1's own purity claim. C-2.

---

## 3. Closure of attempt 1, item by item

Every row below was established in phase 1, before attempt 1 was opened.

| item | closed? | how verified here |
|---|---|---|
| **B-1** BPL1DAT invalidation at the wrong site | **CLOSED** | `den_load`'s first line clears `den_pf_quiet`; both callers (`:1349`, `:3522`) covered; no third call site, so check (3) still reads 2; `bpl_tick` at `:7634` precedes `den_tick` at `:7731`, so a landing on clock N is displayed from clock N. F-DQ3 corrected in place and dated. ADR-0037 **D6** named in the amends list. |
| **B-2** `spr_out` missing from the sprite predicate | **CLOSED** | Third term present in D1 and in F-DQ2; the mechanism re-derived from `:6568-6577`; the parity reasoning is right; scenario (iv-b) is a genuine witness; the reset argument holds (`:510`). |
| **B-3** the gate tripped four structural guards | **CLOSED, by option (a)** | All fourteen greps re-read and evaluated against the revised D3: none trips. Checks 6, 8, 10, 11, 12, 14 verified individually above. The single `clxdat` store is preserved by assigning `hits`, which is *necessary*, not stylistic — attempt 1's own literal sketch would have failed check (14). ADR-0038 D6 and ADR-0039 D3's single-producer facts survive literally. |
| **C-1** state the insertion point exactly | **CLOSED (superseded)** | Moot under option (a); D3 says "nothing moves above the loop" and names the three locals that stay put. |
| **C-2** pin the field placement | **CLOSED** | D1 requires declaration after `den_hist`; the two memcmp sites verified at `test_timing_master_clock.c:918-919` and `test_denise_collisions.c:1251-1252`; `offsetof(den_hist) == 608` measured. |
| **C-3** record the two implications | **CLOSED** | Both stated in D1, one per half; both re-derived independently above. |
| **C-4** label `den_out` redundant; fix the mutation | **CLOSED** | D1 labels it defence under §7.2; obligation 10 no longer contains the unfailable `den_out` mutation and carries the `spr_out` and `den_hist` ones instead. *(The compare **count** is still off by one — see C-9.)* |
| **C-5** dispose of the "no early-out" row by name | **CLOSED in the ADR, INCOMPLETE in the register** | The amends list disposes it precisely and correctly: the *write* survives on every in-window period; what is removed is the six-plane loop computing a constant. The code comment is in D5's file list to be updated in place. The live-register row itself is not. C-8. |
| **C-6** justify or drop `den_hits_idle` | **CLOSED** | Dropped; the closed form is inline; Alternative (H) records the rejection with its reason. |
| **C-7** name the two-commit shape | **CLOSED** | D4 names it, with the parent hash and sha256s recorded in the Gate 3 notes. |
| **C-8** three scenarios to add or repair | **CLOSED** | (iii-b) added, (iv-b) added, (iv) repaired to disarm. |
| **C-9** sweep with code patterns | **CLOSED** | Six patterns added to D5's sweep, including all four that attempt 1 named. |
| **C-10** substantiate and bound the performance claim | **CLOSED** | Obligation 8 asserts the R0362 listing (verified true, and more strongly than claimed); the Context states the mouse-pointer consequence plainly. *(The expectation figure itself still needs restating — C-9.)* |
| **C-11** milestone naming | **CLOSED** | Interim live-register row specified in D5, with owner and trigger; premise verified against both Roadmap documents. |
| **C-12** cite the ratified precedent first | **CLOSED in form** | R0410–R0426 leads; ADR-0041 demoted to consistency. *(The precedent no longer fits the revised D2 — C-2.)* |

**All three blockers and all twelve conditions are closed.** Nothing
from attempt 1 remains open, and no remediation introduced a defect of
its own except by omission — every item below is a consequence of the
D2 weakening or of a sweep that stopped one artifact short.

---

## Blockers

**None.** No finding below changes a decision, re-opens research, or
would produce a wrong pixel, a wrong CLXDAT, or a wrong byte of machine
state. C-1 is a §11.1 authority contradiction and would have been a
blocker had it required any judgement to resolve; it does not, and is
recorded as a mandatory pre-ratification condition instead. That choice
is stated here rather than left implicit so it can be overruled.

---

## Conditions (attempt 2) — all to be applied before ratification

### C-1 — sweep the Release Document and F-DQ4; three artifacts still describe the rejected design (§11.1)

The remediation commit swept the ADR and F-DQ2/F-DQ3 but stopped short
of two artifacts, one of which **outranks the ADR**.

`R0433_Denise_Quiescence_Gate.md`, **Scope**, reads in full:

> IN: the two derived quiescence flags **and the cached idle collision
> constant**; their invalidation at BPL1DAT, the SPRx registers **and
> CLXCON**, and their **re-derivation at the end of every ungated
> clock**; **the gated clock**; …

Four of those clauses are superseded: the cache was dropped (C-6), the
CLXCON invalidation went with it, the re-derivation moved to the line
boundary (D2), and there is no gated clock (B-3). **Expected behaviour**
repeats it ("runs the gated clock throughout"), and the header's
amendment list is short of ADR-0037 D6 and ADR-0039 D4.

Under §11.1 the Release Document ranks **above** the approved
specification. As things stand, a Gate 3 implementer who follows the
authority order builds a `den_hits_idle` field the ADR deliberately
deleted, and invalidates on CLXCON for a cache that does not exist.

The same applies to **F-DQ4**, which still describes the whole-clock
shape — "a gated clock writes … the four buffer entries …
`den_units += 4` … `clxdat |= hits_idle` if any of the four periods is
in the window … 'any in window' is one range test". The *aggregate*
equivalence F-DQ4 states remains true and is not in question; its
described mechanism is Alternative (G), which the ADR rejects by name.
Annotate it in place and dated, exactly as F-DQ3 was.

Apply the project's own blast-radius discipline: sweep for `gated
clock`, `den_hits_idle`, `hits_idle`, `end of every ungated clock` and
`CLXCON` across the release folder and the ADR, and disposition every
hit.

### C-2 — D1's purity sentence is false after D2's weakening; restate it, and restate Alternative (I)'s rejection with it

D1 says:

> Both flags are caches of pure functions of other machine state — the
> ratified precedent is the derived per-CCK scalars of R0410–R0426
> (`bpl_claimed`, `cop_claimed`, `blt_claimed`, `dma_slot_taken`) …
> recomputable at any time …

With D2's line-boundary re-derivation this is not so. Between the
instant quiescence is reached mid-line and the next `hpos == 0`, the
predicate is **true** and the flag is **0**; recomputing "at any time"
in that interval yields 1 where the field holds 0. The flags are
functions of the machine's *trajectory*, not of its current state, and
the cited precedent — scalars re-derived every colour clock, and
therefore genuinely pure — does not carry the new shape. ADR-0041's
`aud_quiet` does not either; it is invalidated and re-derived on the
channel's own events.

**Nothing breaks.** Two machines fed identical inputs from reset agree
at every instant, so every cross-instance determinism memcmp (including
`test_denise_collisions.c:1309` and `test_denise_sprites.c`'s pair) is
unaffected, and the safety direction is what the design rests on. What
must change is the *recorded justification*, because it is the sentence
a future reader will rely on when deciding whether they may re-derive
these flags somewhere else — and under the false sentence, they may.

Restate D1 as: deterministic functions of the trajectory; safety
(`flag ⟹ predicate`) exact at every inter-tick instant; liveness late by
at most one line; placed in the struct because they are machine state,
not because they are recomputable.

**And restate Alternative (I) with it.** As written, (I) rejects the
exact per-clock scheme on "~31 compares per clock on every busy
machine" and calls the line-boundary scheme "exact (D1's two-way
invariant)". Exactness holds only in the safety direction; the liveness
direction is exactly what is given up, and giving it up is what
falsifies the purity claim. §7.3 ranks Performance fifth, so a
performance-only rejection of the option that keeps rank-2 and rank-3
properties needs its cost stated against what it is a fraction of: ~32
byte and word compares against an ungated clock that already spends
four periods on six serializer taps, a colour selection, eight
converter steps, a merge and a fifteen-bit test. State that fraction, or
adopt the split the ADR has not considered — **playfield re-derived per
ungated clock (eight operations: two scalars and the OR of six history
words), sprites at the line boundary** — which is exact for the half
that actually gates under Intuition, restores purity for that flag, and
leaves the twenty-four sprite compares on the line boundary where their
cost was the objection. Either outcome is acceptable; leaving the
alternative unexamined is not, because the ADR's own Context says the
playfield half is the half that matters.

### C-3 — name the instant of the re-derivation, and of obligation 2's liveness half

D2 places the re-derivation "at `hpos == 0` (the publication instant
`den_tick` already handles)" without saying whether it runs **before**
the four periods or **after** them. The choice decides whether
obligation 2 is a sound assertion or an intermittently false one.

If the re-derivation runs in the publication block at the top of the
tick, then during that same tick's four periods the last history bit can
shift out (the histories clear 64 periods after `den_out` goes 0, and
that instant lands inside the `hpos == 0` tick roughly once per 227
drains, at any q). At the end of that tick the predicate is **true** and
the flag is **0**. Obligation 2's "`predicate ⟹ flag` at every line
boundary" is then **false** at the natural observation instant — the
inter-tick instant the golden already samples — and would surface as a
rare, mysterious Gate 4 failure, or worse, not surface until a later
release changed the phasing.

Two ways out, and the ADR must pick one and write it down:

- **Re-derive at the end of the tick, under its own `hpos == 0` test.**
  Then the invariant holds *exactly* at the inter-tick instants the
  suite samples, obligation 2 becomes non-flaky, and the cost is one
  gated clock per line forgone. **Recommended.**
- **Keep it in the publication block**, and reword D1's liveness half and
  obligation 2 to name the instant precisely: "immediately after the
  re-derivation step at `hpos == 0`", not "at every line boundary".

Whichever is chosen, D1's liveness sentence and obligation 2 must use
the same words, and D2 must state the placement explicitly rather than
by allusion to "the publication instant".

Note for whoever writes it: the `spr_out` ordering established in §1
means the sprite flag can legitimately need two boundaries — the
sixteenth shift at the previous clock's q = 2 leaves `spr_out != 0` at
the top-of-tick instant, and it is q = 0 of that very tick that clears
it. Under the end-of-tick placement this resolves in one boundary
instead of two, which is a second, smaller argument for it.

### C-4 — mutation 10's detector for the re-derivation placement does not exist and cannot be built where it is named

Obligation 10 says the mutation "the re-derivation placed at every clock
instead of the line boundary" produces "no golden fails" and is "caught
by the **cost-bound assertion of the structural suite, which counts the
compares per line**".

No such assertion exists. `tests/check_denise_structure.sh` is a
comment-stripped **grep over source text**; it cannot count compares
executed per line, and D5 forbids changing it in the same breath ("the
script is RUN and its fourteen checks must pass unchanged"). As
specified, the mutation is undetected and the obligation names an
instrument that has never existed.

The design's own choice supplies a real detector, and it is behavioural:
D2 deliberately decided that quiescence reached mid-line is **not**
recognised until the boundary. That is now part of the specified
contract, the new suite can read the flags directly, and it kills the
mutation exactly:

> after quiescence is reached mid-line (scenario vii's run-dry is the
> natural vehicle), the flag remains **0** for every remaining colour
> clock of that line and becomes **1** at the next `hpos == 0`.

Specify that assertion in obligation 2 or 10, or state plainly that the
mutation is undetected and accept it. The one thing that must not
survive is a named detector that does not exist.

### C-5 — the line-boundary comment now contradicts the code (§7.2, §16.3)

`am_chipset.c:6945-6948`, in `den_tick`'s own banner:

> NOTHING ELSE HAPPENS AT THE BOUNDARY: the serializers keep draining,
> `den_hist` keeps shifting, `den_hold` keeps the last colour and
> `den_out` holds. A scan line is not an event in Denise; it is where
> the beam happens to be.

D2 makes the line boundary an event in Denise for the first time — the
one instant at which a flag can be *set*. The sentence is load-bearing
prose about a design fact of ADR-0037 D3's rendering, and after this
release it says the opposite of what the code does. Under §7.2 that is
precisely the failure mode this project legislates against, and under
§16.3 it is a coupling (gate liveness ← beam position) that the code
would otherwise not disclose.

Add the comment to D5's file list and update it in place with its
reason: nothing about the *pixel pipeline* happens at the boundary — the
serializers still drain, the histories still shift, `den_hold` and
`den_out` still hold — and the one thing that does happen is the
re-derivation of two derived flags that no pixel depends on, placed
there because a per-clock re-derivation was rejected under (I). Name
ADR-0037 D3's rendering in the amends list alongside D3, D5 and D6.

### C-6 — do not touch the HAL: measured, the struct does not grow

D5's file list commits to editing `src/hal/rpi4/main.c` (both sites) and
`mmu.h`, and Consequences states flatly "the HAL assertion **moves**".
Measured, it does not.

`am_chipset_t` is 8056 bytes with alignment 8; its last field `den_cur`
sits at offset 8048, leaving **seven bytes of tail padding**. Two
`uint8_t` declared anywhere at or after `den_hist` are absorbed by
existing padding: `sizeof(am_chipset_t)` stays **8056** and
`sizeof(am_machine_t)` stays **1319000**, which is exactly the figure
`src/hal/rpi4/main.c:114` already asserts. I confirmed this with
R0432's `aud_quiet` present as well — all three bytes fit, and both
figures are unchanged. (Host `cc`, aarch64 LP64; erratum 3b records the
cross compiler agreeing with the host on this struct.)

Restate D5 as: the HAL sites change **only if** the measured figure
changes at Gate 3, and it is not expected to; and delete the flat claim
from Consequences. This is §6.5 — editing two files to rewrite a number
to itself is not the smallest correct change, and it would put a
spurious diff into a release whose bound is "no other file".

Three attached notes:

- The safety net is real and does not depend on this prediction: erratum
  3b put `main.c` into `tools/check_rpi4_driver_syntax.sh`, so the
  `_Static_assert` now runs inside host `verify`. If the figure *does*
  move, `verify` fails and Gate 3 learns it immediately.
- `mmu.h` is `src/hal/rpi4/mmu.h` and its figure at line 22 is **prose in
  a comment**, not an assertion. Spell the path.
- **Erratum 3b's registered residual fires here and must be
  dispositioned either way.** Its trigger is "the next release that
  touches `src/hal/rpi4/`, which extends the syntax-check list to
  whatever it touched". If C-6 is applied the release touches nothing
  there and the trigger does not fire — but that is a conclusion to
  record in D5 in one line, not a silence. A registered trigger that
  quietly does not fire is how the +488-byte drift happened.

### C-7 — decide, and record, whether the two new D1 fields get a fifteenth structural check; and fix the reset mutation's detector

Two limbs, and the second is a real gap.

**(a) The precedent.** R0428 added check (9) and R0429 added check (13)
for exactly this: "every D1 field has its own reset line", because
`am_chipset_reset` may not memset the struct and a field that is zero
today by accident is a non-deterministic machine tomorrow. ADR-0042 adds
two D1 fields and declines to extend the script, on the ground that "no
check needs a new reason". **Attempt 1's B-1 *is* a new reason of the
licensed kind**: the `den_load` clear is a constraint on where code
*sits*, whose violation is silent (no check), plausible (a later reader
"tidying" it back into the register case) and wrong (every DMA-fed
display blanks). That is the script's own header's test for what belongs
in it, quoted verbatim.

The candidate fifteenth check writes itself: `den_pf_quiet` cleared in
exactly one function (`den_load`); `den_spr_quiet` cleared in exactly
one function (`am_chipset_custom_write`); each set in exactly two places
(`am_chipset_reset` and `den_tick`); and both with their own reset
lines. Against it: obligation 3's "fourteen of fourteen unchanged"
becomes "fourteen unchanged and passing, plus one new" — which is
exactly how R0428 and R0429 each extended it, so the shape is precedented
rather than novel.

I do not impose the check: it widens D5's file bound and that is a scope
decision. What this Gate does require is that **"no fifteenth check" be
a justified conclusion rather than a default** — the same standard this
project applies to "no new ADR".

**(b) The reset mutation is genuinely undetected, whichever way (a)
goes.** Obligation 10 says "reset leaving a flag 0 (no saving — the
invariant, not a golden)". The invariant does **not** catch it. Safety
still holds (a 0 flag is always safe); liveness is asserted only at line
boundaries, and at the first boundary the re-derivation sets the flag,
so the assertion passes. Reset's own twenty colour clocks are hpos 1–20
and contain no boundary at all, so nothing observes the interval where
the mutation is visible. Add an explicit assertion — after
`am_machine_reset`, both flags read 1 — or a reset-line check under (a).

### C-8 — annotate the "no early-out" **live-register row**, not only the ADR text and the comment

C-5 of attempt 1 was applied to two of its three artifacts. The third is
`CUSTOM_CHIPSET_MILESTONE_STATE.md:503`:

> **No early-out on the continuous collision path** (the all-disabled
> case is a fidelity requirement; **~908 evaluations per line accepted
> under §7.3**) | fact, R0429 | trigger: none — a fidelity requirement;
> owner: the milestone release flow

After this release the parenthetical is no longer true of the
`code = 0, present = 0` case: the *write* still happens on every
in-window period, but the ~908 six-plane evaluations do not. D5's
live-register list names two rows at the freeze (the RTF naming row and
the RTF-3 target figure) and not this one. Add it: annotate the row in
place with the disposition the amends list already words correctly — the
write survives, the loop that computed a constant does not, by a closed
form that is exact for those operands gated or ungated.

### C-9 — restate the performance expectation for the shape actually adopted, and fix two counts

- **The expectation.** Obligation 8 still carries "expected saving most
  of 42 ns/CCK", written for the whole-clock gate that B-3 rejected. The
  in-loop shape retains four loop iterations, four window computations,
  eight helper calls, twelve buffer stores and four `den_hold` stores
  per gated colour clock. Restate the obligation as *measure, report,
  and record the figure*, with a shortfall against 42 ns/CCK being a
  **finding for RTF-3** — the obvious follow-on being the per-period
  window test, which F-DQ4 already shows collapses to two lores
  positions per clock — and **not** a Gate 4 failure. §7.3 puts fidelity
  first, so an honest expectation is part of the record and a
  disappointed one is data, not a defect.
- **What the R0362 figure means.** State it in the stronger form §1
  verified: the guest writes **no custom register at all**, so the host
  figure is the fully-gated best case with the reset-value open window,
  not a representative workload. That is what makes it the right
  instrument for *this* release and the wrong one to generalise from.
- **The compare counts.** D2 says "seven compares for the playfield,
  twenty-four for the sprites" and "~31 compares per LINE"; Consequences
  and Alternative (I) repeat ~31. D1's playfield predicate has **eight**
  terms (`den_sr_left`, `den_out`, six histories), so re-deriving "from
  its definition" is eight and the total is **~32**. This is attempt 1's
  own off-by-one (its D2 note: "'six u64 compares and one u8'
  undercounts the playfield half by one") surviving into the revision
  with the same magnitude. Either count eight, or say explicitly that
  the re-derivation omits the redundant `den_out` term and count seven —
  but then D1's "re-derived from its definition" is no longer literally
  what happens, and that must be said too.

### C-10 — spell the closed form with the named macros, not with 6 and 0x3F

D3's code sketch reads `(((clxcon >> 6) & clxcon & 0x3F) == 0)`. The
file already names both constants —
`AM_CHIPSET_CLXCON_ENBP_SHIFT` (`am_chipset.h:985`) and
`AM_CHIPSET_CLXCON_MVBP_MASK` (`:986`) — and `den_collide`'s own loops
use them. A literal `6` and `0x3F` in the same function would be a
second spelling of two named constants, which is what §7.2 forbids and
what checks like (6) exist to prevent in the large. The ADR's prose may
keep the literals for readability; D3's sketch is what Gate 3
implements, so it should read

```c
hits = (((clxcon >> AM_CHIPSET_CLXCON_ENBP_SHIFT) & clxcon
         & AM_CHIPSET_CLXCON_MVBP_MASK) == 0u) ? AM_CHIPSET_CLXDAT_PF1_PF2 : 0u;
```

and the mutation "the closed form's mask wrong (`& 0x3F` dropped, or the
shift 5 instead of 6)" should be reworded against the macros, since with
them the mutation becomes harder to write and the CLXCON sweep of
scenario (v) still catches it.

---

## Observations (no action required)

- **O-1 — the closed form is a strict improvement on the reviewer's own
  remedy.** Attempt 1's option (a) sketch put a second `clxdat |=`
  inside `den_collide`; check (14) counts *assignments* before
  attributing them to functions, so that sketch would have failed the
  very guard it was written to protect. The ADR's `hits = …` with the
  single store at `:6912` is correct. Worth recording that the drafting
  side caught this.
- **O-2 — the two-commit shape edits the new suite twice**, necessarily:
  commit 1's generator cannot reference fields that do not exist, so
  obligation 2's invariant assertions arrive in commit 2. Say so in D4
  so it is not discovered as a surprise.
- **O-3 — the reset facts survive.** Both flags 1 at reset, the window
  open (`diwstrt == diwstop == 0`), `clxcon == 0` so the closed form
  yields `PF1_PF2`: reset's twenty colour clocks run gated and still
  produce `den_units == 80` (4 × 20), `den_hold == 0` and
  `clxdat == $0001`. ADR-0039's standing reset fact and the header's own
  note at `am_chipset.h:2330-2337` are preserved.
- **O-4 — NTSC long lines and the 313th PAL line change nothing.**
  `den_tick` consumes only `timing->hpos`/`vpos`; 228 × 4 = 912 =
  `AM_CHIPSET_DEN_LINE_PERIODS`, so the store guard is reached exactly
  and never exceeded, gated or not. R0431's LOF flop is invisible here.
- **O-5 — the equivalence is state-level, not merely output-level.** The
  skipped serializer block would have written `den_out = 0` over 0 and
  the skipped history shift would have written 0 into 0, so the gated
  and ungated engines are identical in `den_sr`, `den_sr_left`,
  `den_out`, `den_hist`, `spr_sr_a`, `spr_sr_b`, `spr_sr_left` and
  `spr_out` at every inter-tick instant, not just in what they emit.
  That is the property the Denise-state golden actually pins, and it is
  stronger than "no observable difference".
- **O-6 — the two halves' independence is real and correctly argued.**
  Alternative (E) and the Context state it; the code confirms it, since
  the playfield skip and the sprite skip share no state and no
  invalidation site.
- **O-7 — concurrency with R0432.** Both releases add bytes to
  `am_chipset_t` (R0432 one, R0433 two). Measured together they still
  fit the existing padding, but under the Concurrent Release Protocol's
  serialized integration the release that integrates **second** is the
  one that must re-measure, not assume. C-6's wording ("measured at
  Gate 3") covers this if it is kept.
- **O-8 — settings, for the rule-14 audit.** Neither settings file
  carries an `effortLevel` key, so `CLAUDE.md`'s claim that the user
  file "already forces `effortLevel: max` globally" remains untrue of
  the files as they stand — unchanged since attempt 1's O-11, and worth
  a correction to `CLAUDE.md` by whoever next edits it. The ADR's and
  Gate 0 record's own model statements do not repeat the claim and are
  accurate.

---

## Does anything send the release backward?

**Gate 0 — no.** The research stands. The sweep's five nodes, their
dispositions and F-DQ5's "this is a question about the model, not the
hardware" are correct, and every predicate in F-DQ2 was re-derived here
from the code independently and agrees. F-DQ4 needs a dated annotation
(C-1), which is a transcription repair to a record, not a re-run.

**Gate 1 — no, but every condition lands here.** C-1 through C-10 are
all edits to the Release Document, the Gate 0 record and ADR-0042's own
D1/D2/D4/D5, Alternatives and Consequences. None re-opens a decision;
one (C-7) asks for a decision to be *made and recorded* that the ADR
currently makes by default.

**No third blind attempt is warranted.** Attempt 1 recommended a second
because B-2 changed the predicate and B-3 forced a genuine architectural
choice — both of which needed a reviewer who had not seen the answer.
Nothing here changes the ADR's central object: the predicate is settled
and verified, the shape is settled and verified against all fourteen
guards, and the closed form is verified exact. Every remaining item is
checkable by inspection against a named line.

---

## Verdict

**PASS WITH CONDITIONS** — conditions **C-1 … C-10** above, all to be
applied before ratification.

The revision is sound where it matters most. I re-derived the whole
equivalence independently — the predicate and its two implications, the
four colour paths at `b = 0`, the sprite skip's return value, the closed
form's exactness, the complete writer set of every predicate input, the
two invalidation sites, and the same-clock ordering of `bpl_tick`,
`spr_tick` and `den_tick` — and it holds, at the level of machine state
and not merely of emitted pixels. The move of the gate inside the loop
and its helpers (B-3, option (a)) keeps every single-producer and
single-site guarantee that ADR-0037, ADR-0038 and ADR-0039 installed;
I checked all fourteen structural greps as written and none trips, and
in one case the ADR's solution is better than the remedy attempt 1
proposed. All three blockers and all twelve conditions of attempt 1 are
closed.

What remains is of one kind: the D2 weakening from per-clock to
per-line re-derivation was made late, and three things that were written
for the earlier design were not swept afterwards — the Release
Document's Scope and F-DQ4 (C-1), D1's purity claim and Alternative
(I)'s rejection (C-2), and the instant at which the liveness invariant
is asserted (C-3). Those three, plus a mutation whose named detector
does not exist (C-4) and a comment that now says the opposite of the
code (C-5), are the substance. C-6 through C-10 are bounds, counts,
spellings and one registered trigger.

**Is ADR-0042 ratifiable?** **Yes, once C-1 … C-10 are applied** — and
not before C-1, because until the Release Document is swept the
project's own authority order (§11.1) points a Gate 3 implementer at a
component this ADR deleted. The conditions are mechanical edits with one
exception: **C-7 asks for a decision** — whether the two new derived
fields earn a fifteenth structural check, on the precedent that R0428
and R0429 each added one for their own D1 fields and that attempt 1's
B-1 was exactly the class of placement defect such a check exists to
prevent. That is the one item worth putting in front of Francesco as a
choice rather than as a repair, together with the fact that under either
answer the "reset leaves a flag 0" mutation is currently undetected and
needs an explicit post-reset assertion.

**This is a recommendation, not a gate-pass.** Approval of ADR-0042 and
of R0433's passage past Gate 2 rests with Francesco alone (Manifest
§6.3 and *Human and AI Collaboration*; Roadmap §3).
