# R0471 — Gate 2 Architecture Review, attempt 7: ADR-0034 Amendment A1 revision 7, paired with ADR-0055 Amendment A1

**Subject, as one decision in two documents:**
`docs/adr/0034-keyboard-serial-input-and-external-input-offload.md:569-885`
(`## Amendment A1 … revision 7`, PROPOSED 2026-09-19) and
`docs/adr/0055-disk-sense-lines-no-drive.md:387-556`
(`## Amendment A1`, whose header still reads *"PROPOSED 2026-09-18, revision 1"*
although commit `d03bc775` added two normative paragraphs to it on 2026-09-19 —
C-8).

**Verdict: PASS WITH CONDITIONS.** Nine conditions, of which **one (C-1) is
substantive and must be applied before ratification**; the other eight are
sentences. **No blocking finding.** This is the first attempt in the series at
which the architecture and the text agree, and the reason is that revision 7
did not repair the construct attempt 6 attacked — it removed it, and the
removal is correct.

**The withdrawal is sound, and it is implementable.** Measured against the
shipped library rather than argued: reading the owner's phase and stepping from
it delivers exactly the intended count from any stale model phase, after a real
machine reset, on every axis of both ports. It carries none of the walk's
defects, needs no trigger, and creates no new surface.

**What it leaves behind is one case, and the amendment currently denies it
rather than disclosing it.** A held **switch** direction at phase 3 —
re-presented after a machine reset — injects one count into the upper six bits
of `joy_cnt`. Measured on all four axes. Acceptance item 8 asserts that it does
not happen. The artefact is real, bounded (one count = 1/200 inch), deterministic,
**invisible to the documented joystick observable** (measured: Table 8-3 decodes
the artefacted and the un-artefacted counter identically), and unavoidable
without the withdrawn walk. So the repair is the one attempt 5 already named and
A1.4 does not record: **disclose it, and narrow the acceptance item to the
property that is true.** Three sentences and one register row. It changes no
decision, which is why this is a condition and not a seventh FAIL.

**Authority.** This is a recommendation, not a gate-pass. A1 amends two ratified
ADRs and a frozen cross-codebase artefact, so the decision is Francesco's under
Manifest §6.3 and Roadmap Sec 3. Gate 2 cannot approve it forward.

**Model and effort, read rather than assumed (§7.2).** This review ran on
**Opus 5** (`claude-opus-5`), this Gate's frontmatter default
(`.claude/agents/gate-architecture-review.md`, `model: opus`). The Machine
Timing design-phase override in `CLAUDE.md` is **CLOSED (2026-08-24)**, so the
ordinary Gate Model Policy applies; **no Fable invocation was attempted for this
Gate and no fallback was observed, so none is recorded** (rule 14). Settings
actually opened: the repository's `.claude/settings.json` was read in full and
carries a `permissions` block and **no `model` key and no `effortLevel`**; the
user-level `~/.claude/settings.json` carries `"model": "claude-fable-5-1[1m]"`
and a `permissions` block, and **also no `effortLevel`**. A subagent's
frontmatter `model:` takes precedence over the session's model, which is why
this Gate ran on Opus rather than on the session-level Fable. **"Effort Max" is
not configured in either file and this review does not claim it.**

**Blind-review discipline.** Every quotation was re-read from the file it names
at the line it names; every number was recomputed from the project's own
constants; and every load-bearing claim about a guard, a seam or an arithmetic
rule was **executed rather than read**. Nine experiments, two of which no prior
attempt in this series has run:

1. `check_disk_sense_structure.sh` at baseline on `main` — rc=0, four clauses
   PASS, so no later pass could be mistaken for a guard that does not run;
2. ADR-0055 A1.1's body — **with the guards revision 7 added** — appended to a
   copy of `am_chipset.c` and run against the **current** guard;
3. the same against a **two-pair clause (2)** written from ADR-0055 A1.2(1)'s own
   words, with five adversarial variants including a cast and including the disk
   derivation itself passing `0xC0u`;
4. a `-std=c17 -Wall -Wextra -Werror` compile of the **whole amended
   `am_chipset.c`**, not of the body in isolation;
5. a harness against `build_verify/libaminds_machine.a` driving the **shipped**
   `am_chipset_joy_pins` through a real `am_machine_reset`, for every held phase
   on **both axes of both ports**;
6. the same harness driving the **ask-the-owner** mechanism exactly as A1.2(10)
   specifies it, from all four stale model phases;
7. `JOY0DAT` decoded through Table 8-3 for the artefacted and un-artefacted
   counter, to establish whether the residual case is guest-visible at all;
8. **the amended `am_packet.h` — five enumerators, the raised bound and the two
   ARG constants — compiled into both frozen host oracles** (`test_input_bridge`
   and the RP2040 firmware loop test), which is the blast-radius question an
   edit to a frozen shared header actually poses and which md5-comparing the
   Markdown copies does not answer;
9. the enforce branch's proposed convention (`pot_target` count `0`) driven
   against the shipped pot machine.

---

## 1. What is genuinely new

Unchanged from attempts 2-6, restated because Gate 2 owes it:

1. **A second Ordered Input Event family behind one link.** Since R0419 the
   offload has had exactly one — `{MAKE, BREAK, RESET, STATUS}`, all keyboard,
   all terminating in one model owning one CIA-A seam. A1 adds a family
   terminating in a *different* model owning *different* seams in a *different*
   component, sharing one frame, one SEQ counter and one recovery rule.
2. **The first real caller of ADR-0033's three controller-port seams.**
   Re-verified: `am_chipset_pot_target` (`am_chipset.c:3597`),
   `am_chipset_pot_pins` (`:3627`) and `am_chipset_joy_pins` (`:3639`) have no
   caller in `src/` or `include/` outside their own definitions; their only
   users are `tests/machine/test_ports.c`. A1 fires ADR-0033 D3's and D9's
   triggers, which D3 wrote for *"the first real input bridge"*.
3. **The first amendment to a frozen, two-codebase wire contract.** Re-verified:
   the codec is md5-identical (`b189bdcc…`) across
   `docs/adr/packet_contract_rp2040_pi.md` and the three frozen `specs/` copies
   (R0419, R0422, R0424), and the *header* those two codebases actually compile
   is one file shared verbatim (`firmware/rp2040/CMakeLists.txt:29`).
4. **A second named caller admitted to a deliberately fenced CIA-A seam**
   (ADR-0055 D5), a fence whose own stated reason names this release.

**New at revision 7, and itself an architectural statement:** the pointing model
is now specified to hold **no** state that the chipset already owns, and to read
the live phase through the owner's interface before presenting. That is not a
simplification of the previous design — it is a different §15.6 posture, and it
is the one D9.4 already ratified for the sibling model.

**No new CPU state and no new bus participant.** A1.2(6) states it: the model
sits outside `am_machine_t`, as `g_kbd_model` does (verified — a file static of
`src/hal/rpi4/main.c:1073`, not a member of `g_machine`), so the whole-struct
`machine_state_equal` memcmps are unaffected and determinism and reproducibility
are untouched by construction. Withdrawing the walk *strengthens* this: the
model now holds no phase at all, so there is no second copy of chip state
anywhere.

**Milestone scope, checked.** Roadmap v1.5's active milestone is **Platform
Input** (`Aminds_Strategic_Roadmap_v1.5.md:240`, *"Make the reconstructed machine
driveable, and fed"*); `PLATFORM_INPUT_MILESTONE_STATE.md` carries R0471 as open
and R0472 as registered-not-opened, with the C-9 correction now applied to the
R0472 row (`:175`). Nothing strays.

---

## 2. Question 1 — attempt 6's three blocking findings and twelve conditions

### The three blocking findings

| attempt-6 finding | revision 7 | verdict |
|---|---|---|
| **B-1** the walk clause states no rule, only three corrections to a rule no longer present, and records no §7.5 alternative | the walk is **withdrawn** (`0034:691-729`), replaced by D9.4's ask-the-owner; A1.4(I) records the withdrawal and A1.2(10)'s closing parenthesis records the two shapes rejected in its place | **DISSOLVED, correctly.** There is no rule left to under-state. The §7.5 gap for the *walk* is closed. **A new and narrower §7.5 gap opens in its place** — the withdrawal's own consequence is neither costed nor disclosed. **C-1** |
| **B-2** the walk's trigger is unobservable; D9.4 already ratified the remedy | the same withdrawal; the remedy is adopted by name and quoted from D9.4 | **DISSOLVED, and the adopted remedy is implementable — established by execution.** See §3. One accuracy slip in the premise: **C-2** |
| **B-3** the contract document's §2 and §3 left asserting a superseded type set | `0034:637-643` amends **§2, §3 and §6** together; acceptance item 1 (`:809-813`) says so | **LANDED AND COMPLETE.** Verified: §2's table at `packet_contract_rp2040_pi.md:36` and §3's semantics at `:44-50` are the two live spellings, and both are now in scope |

### The twelve conditions

| condition | verdict |
|---|---|
| **C-1** the seam's sixth argument is `yq`, not `xq` | **APPLIED and correct** — `0034:660` now says *"`yq` last"*, against `am_chipset.c:3639-3641` ✓ |
| **C-2** the enum is 28 lines above the bound, not four | **APPLIED and exact** — `am_packet.h:22-23` against `:51` = **28** ✓ |
| **C-3** a stale cross-reference to A1.2(11) | **APPLIED.** All internal references re-checked mechanically: `A1.2(9)`, `A1.2(10)`, `A1.2(17)`, `A1.2(18)`, `A1.6(5)`, `A1.5` are the only ones, and **all six resolve** under the revision-7 numbering ✓ |
| **C-4** per-axis versus per-port ambiguity in the walk | **DISSOLVED with the walk**, and named as dissolved (`0034:720-721`) ✓ |
| **C-5** ADR-0055 A1 needs guards and a statement about its missing site rule | **APPLIED, and both verified by execution.** The guards are stated (`0055:433-439`), the asymmetry is stated with its reason (`0055:441-449`), the body type-checks and passes a two-pair guard. See §6 |
| **C-6** the reserved-bit justification is the wrong rule | **APPLIED** — the offending sentence is gone; `0034:612` now *defines* bit 1 and marks bits 2-7 reserved ✓ |
| **C-7** a lost `DEV_STATUS` attach has no recovery | **APPLIED** (`0034:740-746`), correctly and against the code: the keyboard bridge's `present` gates nothing (`am_input_bridge.c:89-102`, verified — set at `:96`/`:101`, read nowhere). One loss case remains unstated: **C-7** below |
| **C-8** say where the clamp sits and state the headroom | **APPLIED** (`0034:757-762`) — the residual placement is chosen, `int32_t` is stated, `812,800` is right. The characterisation of the headroom is not: **C-4** below |
| **C-9** the enforce branch's numbers and the crossing-count convention | **APPLIED and correct** (`0034:778-786`) — ≤ 4 calls/field ≈ 200/s recomputes, and the convention is named with an owner. One end of it is missing: **C-6** below |
| **C-10** name the ARG constants | **APPLIED** (`0034:631-635`) — and its stated reason over-reaches: **C-5** below |
| **C-11** scope the `DEV_STATUS` name | **APPLIED** (`0034:615-616`), explicitly ✓ |
| **C-12** the Release Document is stale | **APPLIED** — `R0471_Mouse_Delivery_Path.md:77-110` now carries all six attempts, what each cost, and revision 7's withdrawal ✓ |

**Three of three blocking findings are disposed of and twelve of twelve
conditions are applied.** That is the first clean sweep of the series.

---

## 3. Question 2 — is withdrawing the phase walk sound?

**Yes, and this is the part of revision 7 that deserves credit rather than
scrutiny.** Three separate questions, all answered by execution.

### (a) Is the mechanism implementable against the shipped read path?

**Yes, exactly as specified.** A1.2(10) names `am_chipset_custom_read` on
JOY0DAT/JOY1DAT. Checked:

- `am_chipset_custom_read(const am_chipset_t *, uint8_t, uint16_t *)`
  (`am_chipset.h:3266`, `am_chipset.c:1070`) — **`const`**, so a model cannot
  disturb what it reads;
- `AM_CHIPSET_CUSTOM_JOY0DAT = 124` / `JOY1DAT = 125` are public enumerators
  (`am_chipset.h:514-515`), and both are `CLASS_READ` with **no documented read
  side effect** (ADR-0033 D5, and `am_chipset.c:1184-1195` performs none);
- the composition is `Y << 8 | X` (`am_chipset.c:1192-1193`), so the two phases
  are at bits 1:0 and 9:8 — which is what A1.2(10)'s *"the low two bits of each
  `joy_cnt`"* means, and the citation `am_chipset.h:2302-2309` is the joy_cnt
  comment block **exactly** ✓.

### (b) Is it correct after a machine reset?

**Measured: yes, for every stale phase.** Harness against
`build_verify/libaminds_machine.a`, driving the shipped seam through a real
`am_machine_reset`; the model reads `q` from the owner and presents five Amiga
counts of motion from there:

```
stale model phase p=0: owner q=0 after reset, 5 counts -> Y=  5 (want 5) OK
stale model phase p=1: owner q=0 after reset, 5 counts -> Y=  5 (want 5) OK
stale model phase p=2: owner q=0 after reset, 5 counts -> Y=  5 (want 5) OK
stale model phase p=3: owner q=0 after reset, 5 counts -> Y=  5 (want 5) OK
```

A model that had kept a mirror would have injected `(p - q) & 3` counts on its
first presentation in three of those four rows. **Reading the owner removes the
dependency on the model's own history entirely**, which is precisely D9.4's
claim — *"a guarantee with NO preconditions … for any bind time, any
unbind/rebind, and any reset ordering between the two components"* — and the
guarantee transfers intact, because `joy_cnt`'s low two bits carry the same
"one authoritative owner" property `am_cia_t`'s bit phase does (ADR-0033 D1
row 8, D3's invariant, and the seam's own comment at `am_chipset.c:3665-3668`).

### (c) Is it free of the defects the walk carried?

**Yes, all five, and the clause is right to enumerate them.** No trigger to
observe; no direction to state; no intermediate pin states the device never
presented; no per-axis/per-port ambiguity; and no acceptance criterion tied to a
mechanism. The two alternatives rejected in its place (`0034:724-729`) are the
right two and are recorded, closing attempt 5's §7.5 gap properly.

### (d) **Does anything the walk covered now go uncovered? Yes — one case.**

This is the question the withdrawal has to answer and does not.

The walk existed because a **held direction** re-presented after a machine reset
injects a count. For the **pointing** device the withdrawal genuinely dissolves
it: a mouse presents *displacements*, so with zero motion the model presents the
pins for the phase it just read — `d == 0`, nothing moves. That is why (b) above
is clean.

For a **switch** device it does not dissolve, and cannot. A1.2(5)'s routing rows
4-7 map `SW_STATE`'s four direction bits **directly** onto the `x`/`xq`/`y`/`yq`
arguments: a held direction is an *absolute pin state*, not a displacement.
Reading the owner tells the model `q = 0`; it does not change what the model
must present. Measured, on both axes of both ports, after a real machine reset:

```
  held phase | JOY0DAT Y | y-counter | upper six bits | acceptance item 8
      p=0    |   0x0000  |      0    |       0        |  PASS
      p=1    |   0x0100  |      1    |       0        |  PASS
      p=2    |   0x0200  |      2    |       0        |  PASS
      p=3    |   0xFF00  |    255    |      63        |  FAIL  <-- injected -1

  port 0 axis X held p=3 -> counter 255, upper six = 63
  port 0 axis Y held p=3 -> counter 255, upper six = 63
  port 1 axis X held p=3 -> counter 255, upper six = 63
  port 1 axis Y held p=3 -> counter 255, upper six = 63
```

And acceptance item 8 (`0034:824-827`) reads:

> **The model holds no phase**: after a machine reset, **with a direction held**,
> the next field tick reads the owner's phase and the guest sees **no change in
> `joy_cnt`'s upper six bits**.

**That criterion is unsatisfiable for a held direction at p = 3 under the design
the same amendment now specifies** — which is the identical class of defect
attempt 5 called blocking, arriving from the opposite direction: the walk was
what made the criterion true, and the criterion outlived the walk. A Gate 3
implementer reading A1.2(10) and item 8 together faces a contradiction inside one
document, and the cheapest way out of it is to re-invent the withdrawn walk
without authority. §11.1 ranks the ADR above the acceptance tests, so the ADR
wins — but the amendment should not require a reader to adjudicate its own
internal conflict.

**Three facts make the repair cheap rather than a redesign, and all three are
measured:**

1. **The artefact is invisible to the documented joystick observable.** Table 8-3
   reads only the low two bits, and the artefacted and un-artefacted counters
   decode identically:

   ```
   p=3: direct JOY0DAT=FF00 (fwd=0 left=1) | walk JOY0DAT=0300 (fwd=0 left=1) | same: YES
   ```
   (all four phases checked; all decode identically). This is ADR-0033 D3's own
   ratified reasoning for CC-35, applying unchanged.
2. **It is bounded and deterministic**: exactly one count — 1/200 inch — per
   affected axis, once per machine reset, only for a held switch direction whose
   pin pair decodes to phase 3 (a lone `VQ`/`HQ` pull: *left* on the Y pair,
   *right* on the X pair).
3. **It is unavoidable without the walk.** The only avoidance route is to reach
   p = 3 through p = 2, exploiting CC-35's `d == 2` branch
   (`am_chipset.c:3696`, which writes `(joy_cnt & 0xFC) | p` and holds the upper
   six) and then stepping `+1` — a two-call walk. *(Derived from two measured
   facts, not separately measured.)* That is the withdrawn construct in smaller
   form. Correcting the counter through `JOYTEST` is worse and was already
   declined: it writes bits 7-2 of **all four** counters at once (ADR-0033 D3),
   clobbering the other port.

**So the right disposal is disclosure, which is exactly the alternative attempt 5
named at its B-1(iv) and which A1.4 still does not record.** See **C-1**.

**One accuracy note on the withdrawal's stated premise (C-2).** *"`am_chipset_reset`
… appears nowhere in `src/hal/` (swept)"* is true as a symbol sweep ✓ — but
`am_machine_reset`, which calls it (`am_machine.c:163`), appears at **eight**
sites in `src/hal/` (`main.c:1789`, `:1995`, `:2162`; `guest.c:156`, `:381`,
`:496`, `:616`, `:778`). Bring-up resets are therefore HAL-visible; it is the
**guest** `RESET` instruction path (`am_machine.c:504`) that reaches nothing on
the HAL side. The conclusion is unaffected — a rule conditioned on a reset still
cannot fire for the case that matters — but the sentence as written would not
survive a reader who greps for `reset`.

---

## 4. Question 3 — did any repair introduce a new defect?

Pressed on all five constructs named in the brief.

- **The three-section contract amendment.** **Correct and complete.** The two
  live sections are exactly the two named: `packet_contract_rp2040_pi.md:36`
  (§2's table, *"`0x01`=MAKE … `0x04`=STATUS"*) and `:44-50` (§3's semantics).
  The three frozen `specs/` copies stay byte-identical under §10.1/§36.2 ✓.
  *(One word is loose: §3 *"maps every type to an `am_kbd_*` call"* — STATUS's
  bullet names no `am_kbd_*` call. The disposition is right regardless; not
  raised as a condition.)*
  **And the blast-radius question that actually matters is now answered**: with
  the amended header — five enumerators, the bound at `AM_PKT_DEV_STATUS`, the
  two ARG constants — **both frozen host oracles still pass**:
  `tests/machine/test_input_bridge.c` rc=0, 0 failures; the RP2040 firmware loop
  test rc=0, 0 failures. Nothing in either suite pinned `0x05` as invalid, so
  raising the bound breaks no validated baseline. No prior attempt ran this.
- **The named ARG constants.** Correct and well-precedented
  (`AM_PKT_STATUS_DETACHED`/`_ATTACHED` at `am_packet.h:30-32`), and free of
  collisions (verified: none of the seven new names occurs anywhere in `src/`,
  `include/`, `tests/` or `firmware/`). The **reason given over-reaches** — C-5.
- **The `DEV_STATUS` attach-repetition rule.** Sound. The gating claim is true
  against the code, and the once-per-second repetition costs 10 B/s against an
  11,520 B/s link. One loss case is still unstated — C-7.
- **The clamp placement.** Correct. `acc`'s unit is Amiga counts × cpi; one
  report's maximum payload is `127 × cpi` in those units; four reports' worth is
  `4 × 127 × cpi` ✓; clamping the residual after `acc -= out * cpi` preserves the
  sub-count fraction while bounding the delay ✓; `4 × 127 × 1600 = 812,800` ✓.
  The *characterisation* of the headroom is wrong — C-4.
- **The enforce branch's call count and its crossing-count convention.** Both
  correct. Two pot-borne buttons per port (pin 9 → POT Y, pin 5 → POT X), so
  ≤ 2 per port and ≤ 4 per field = 200.33/s, which doubles A1.2(9)'s four
  re-assertion writes ✓. The proposed convention is implementable and its
  observable is what A1 claims — measured: `am_chipset_pot_target(c, 1, 0)`
  leaves `POT0DAT` reading `0x0000` and the channel not counting, i.e. an
  immediate crossing. One end of the convention is unstated — C-6.

**No repair introduced a defect.** That has not been true of any previous
revision in this series.

---

## 5. Question 4 — every number recomputed independently

From `main.c:1146`, `am_chipset.c`, R0418's ratified dispositions and the
project's own constants — not from the ADR:

| claim | recomputation | verdict |
|---|---|---|
| PAL field 19,967 µs | `#define AM_KS_FIELD_US 19967u`, `main.c:1146` | ✓ |
| 50.08 fields/s | 10⁶ / 19,967 = **50.0826** | ✓ |
| PAL 32.05 in/s | (128/200)/0.019967 = **32.0529** | ✓ |
| 6,411 transitions/s per axis | 32.0529 × 200 = **6,410.58** | ✓ |
| exactly 128 per axis per field | 6,410.58 / 50.0826 = **128.000** | ✓ |
| NTSC `.017 s` → 7,529 | (128/200)/0.017 × 200 = **7,529.4** | ✓ |
| 7,600 conservative on PAL | 7,600 > 7,529 > 6,411 | ✓ |
| 128 calls per **PORT** per field | one call steps both axes (`am_chipset.c:3670-3699`, executed) | ✓ |
| 6,411 calls/s, 12,822 transitions/s | 128 × 50.0826 = **6,410.58**; × 2 = **12,821** | ✓ |
| ratio **32×** | 6,410.58 / 200.33 = **32.0** | ✓ |
| four re-assertion writes/field ≈ 200/s | 4 × 50.0826 = **200.33** | ✓ |
| enforce ≤ 4/field ≈ 200/s, doubling | 2 pot-borne buttons × 2 ports = 4; 4 × 50.0826 = **200.33** | ✓ |
| gap bound ≈ 28 ms | 19.967 + 8 = **27.967** | ✓ |
| link 11,520 B/s | 115,200 / 10 (8N1) | ✓ |
| mouse alone 1,875 B/s, 16.3 % | 3 × 125 × 5; **16.28 %** | ✓ |
| both devices ≈2,500 B/s, 21.7 % | 4 × 125 × 5; **21.70 %** | ✓ |
| (E) 76,000 B/s, over by 6.6× | 7,600 × 2 × 5 = 76,000; /11,520 = **6.597** | ✓ |
| cap `4 × 127 × cpi` | dimensionally consistent with `acc`'s stated unit | ✓ |
| `4 × 127 × 1600 = 812,800` | **812,800** | ✓ |
| enum **28** lines above the bound | `am_packet.h:22-23` against `:51` | ✓ |
| four reports ≈ 32 ms | 4 × 8 | ✓ |
| *"four orders below `int32_t`'s range"* | 2,147,483,647 / 812,800 = **2,642×** = **3.42 orders** | ✗ **C-4** |

**Twenty-one of twenty-two recompute.** The one that does not is a word
("four orders" for three-and-a-half), inside a clause whose numbers are all
right.

---

## 6. Question 6 — does ADR-0055 A1 now carry what attempts 5 and 6 asked, and does its body still pass a two-pair clause (2)?

**Yes to both, established by execution.**

**Baseline first**, so a pass could not be mistaken for a guard that does not
run: `check_disk_sense_structure.sh` rc=0 on `main` today, four clauses PASS.

**What revision 7 added** (commit `d03bc775`, +20 lines, verified by `git show`):
the two guards (`0055:433-439`) and the statement that the fire entry carries no
call-site clause, with its reason (`0055:441-449`). **That is attempt 5's C-1 and
attempt 6's C-5, both discharged.** The reason given is the right one and is
correct on the merits: `am_chipset_disk_sense` is bound to one site because it
has a *before-the-read* obligation (D3); the fire pins have none, and binding
them to a site would forbid the per-field re-assertion A1.2(9) requires.

**Against the CURRENT guard**, with A1.1's body — guards included — appended to
`am_chipset.c` verbatim, **both independent filters fire**, exactly as
A1.2(1)'s *"What the guard does today, read rather than assumed"* paragraph
predicts:

```
[FAIL] am_cia_port_a_input_bits: 2 reference(s)
       referenced from src/machine/am_chipset.c in am_chipset_fire_pins() - not am_chipset_disk_sense
       mask argument is '0xC0u', not the literal 0x3Cu
```

**Against a clause (2) rewritten to the two-pair form from A1.2(1)'s own words** —
an admitted set of `{(am_chipset_disk_sense, 0x3Cu), (am_chipset_fire_pins,
0xC0u)}`, pairing enforced, fail-closed parsing preserved:

```
V1  the ADR-0055 A1.1 body, verbatim (guards included)         rc=0  [PASS]  <-- required
V2  a third caller passing a valid mask                        rc=1  [FAIL]
V3  am_chipset_fire_pins passing 0x3Cu                         rc=1  [FAIL]
V4  three-argument forwarding shape (revision 4's)             rc=1  [FAIL]
V6  am_chipset_fire_pins passing (uint8_t)0xC0u  (cast)        rc=1  [FAIL]  <-- fail-closed
V2b am_chipset_disk_sense itself passing 0xC0u                 rc=1  [FAIL]  <-- A1.3 rejects "outright"
```

and the **whole amended `am_chipset.c`** compiles clean:
`cc -I include -c -std=c17 -Wall -Wextra -Werror`, rc=0. *(Compiled as part of
the real translation unit, not as an isolated snippet — an isolated snippet fails
on `NULL` for want of `<stddef.h>`, which is a property of the harness and not of
the body.)*

**What D5 protects is preserved exactly.** PA0 (OVL) and PA1 (LED) remain
unreachable from either admitted caller — the two masks are disjoint and neither
covers bits 0-1; clause (1) still confines `port_a_input` to `am_cia.c`
(verified: two assignments, in `am_cia_init` and `am_cia_port_a_input_bits`);
clause (3) still binds `am_chipset_disk_sense` to `timed_byte_read`; clause (4)
is untouched. **`0xC0u` is free** and `am_chipset_fire_pins` collides with
nothing. A1.2(3)'s `single_tu_link_stubs.c` reasoning reaches the right answer —
`am_cia_port_a_input_bits` is already stubbed there (`:44-53`, trapping), so a
second caller *inside* `am_chipset.c` adds no unresolved symbol and both frozen
harnesses stay byte-identical under §36.2. A1.2(4)'s four swept citations remain
exact (`CMakeLists.txt:3315` ✓, the two-argument entry at `am_chipset.h:3592` /
`am_chipset.c:3415` ✓, the composed local ✓, `am_memory.c:599` and
`am_machine.c:504` ✓).

**One record-keeping defect** — the header still calls it revision 1, dated
2026-09-18, after a material 2026-09-19 change. **C-8.**

---

## 7. Question 5 — is the routing table correct in all seven rows?

**Correct in all seven rows, in all three polarities, and in the argument names
— including the one revision 6 got wrong.** Checked against R0418's ratified
disposition text (`releases/R0418_Ports_Potentiometers/docs/research_ports_ground_truth.md`,
the corpus not being in this repository), R0471's own Gate 0, ADR-0033 D1's
index convention, and the shipped seam's argument order.

| row | checked against | verdict |
|---|---|---|
| `PTR_BTN` b0 / `SW_STATE` b4 → pin 6 → PA6 (port 0) / PA7 (port 1), **active low** | R0418 `:119` node00FF *"6 FIRE/button1"*; `:137` node0183 *"An open switch reads as '1', a closed switch as '0'"*; R0471 Gate 0 `:102-120`, five witnesses, *"bit 6 = /FIR0 = port 0 = left connector J12 = JOY0DAT"* | ✓ |
| `PTR_BTN` b1 / `SW_STATE` b5 → pin 9 → POT Y → `pot_pin` **1** / **3** | R0418 `:119` *"9 POTY/button2"*; `:131` node017D Table 8-1; ADR-0033 D1 `i = port*2 + axis`, axis 1 = Y | ✓ |
| `PTR_BTN` b2 → pin 5 → POT X → **0** / **2** | R0418 `:119` *"5 POTX/button3"*; D1's own worked example | ✓ |
| `SW_STATE` b0 forward → pin 1 → **V** → the **`y`** argument | R0418 `:119` *"1 FORWARD/V"*; `base+2` = Y direct (`am_chipset.c:3659-3662`) | ✓ |
| b1 back → pin 2 → **H** → **`x`** | *"2 BACK/H"*; `base+0` = X direct | ✓ |
| b2 left → pin 3 → **VQ** → **`yq`** | *"3 LEFT/VQ"*; `base+3` = YQ | ✓ |
| b3 right → pin 4 → **HQ** → **`xq`** | *"4 RIGHT/HQ"*; `base+1` = XQ | ✓ |

The seam is `am_chipset_joy_pins(chipset, port, x, xq, y, yq)` (`am_chipset.c:3639-3641`)
— **`yq` last**, as `0034:660` now says, and it is the argument the LEFT row rests
on. The `pot_pin` quotation is exact (`am_chipset.h:2300`) and correctly labelled
**CC-32, a rowed convention** (ADR-0033 D1 row 7). The unpopulated-port posture
(`0034:731-733`) is correct on all three surfaces against the shipped reset
(`am_chipset.c:794` `pot_open = 0x0F`, `:798` `pot_pin = 0x0F`, `joy_pins = 0xFF`,
`am_cia.c:39` `port_a_input = 0xFF`). CC-35's acceptance rests on D3's own two
ratified reasons and is correct.

---

## 8. Question 7 — what neither amendment still considers

Beyond C-1, which is the largest:

- **A lost `DEV_STATUS` DETACH from the last remaining device has no bound**
  (C-7). A1.2(12)'s gap rule is family-independent and fires on the *next*
  packet from *any* family — but the detached device sends nothing more (its
  8 ms floor and its once-per-second `DEV_STATUS` both stop with it), so the only
  remaining source is the keyboard, whose traffic is sporadic by nature. A
  stranded button is then bounded by the next keystroke rather than by 28 ms.
- **The released end of the enforce convention is unnamed** (C-6).
- **D9.4's precedent created a narrow accessor; A1 reuses the guest register
  read** (C-9). Both are admissible; the ADR cites D9.4 as its authority and
  should say which shape it is taking.

**Correctly considered and worth recording as such:** the third sink on the
existing bridge (`0034:666-669`) remains the right call — `am_input_bridge_t`'s
two sinks are `am_kbd_event_t`-typed (`am_input_bridge.h:33-34`, `:51-53`) and
`held[16]`/`present` are keyboard state, so one bridge with one SEQ stream and a
third typed sink keeps §16.4's ordering question inside one component; the
`am_packetizer.c` claim is re-verified (28 lines, forwards `out.type`/`out.arg`
uninterpreted, no change needed); and the mixed-version paragraph's trace of
`bad_version` (`am_input_bridge.c:179-192`, *"never incremented in v1"*) is exact.

---

## 9. Conditions

**C-1 is substantive and must be applied before ratification. C-2 through C-9 are
sentences.**

- **C-1 — Acceptance item 8 cannot be satisfied for a held switch direction at
  phase 3, and the artefact it denies is undisclosed.** Measured on all four
  axes (§3(d)). Three edits, none of which changes a decision:
  1. **Narrow item 8 to the property the design actually has**, which is the one
     this review measured satisfiable: *after a machine reset the model reads the
     owner's phase and a pointing sample of N counts moves `joy_cnt` by exactly N,
     from any prior model state* — the property that proves the model holds no
     phase, and the only one that discriminates it from a model that does.
  2. **Say what a held SWITCH direction does after a reset**, in A1.2(10): the
     model presents the switch levels it is given, so a pair decoding to phase 3
     injects one count into the upper six bits, once, per affected axis.
  3. **Register it** (A1.5) as a disclosed divergence with an owner and a
     trigger, with its bound (one count = 1/200 inch), its determinism, its
     invisibility to Table 8-3 (measured), and the alternative rejected under
     §7.5 — reinstating a two-call walk through CC-35's `d == 2` branch, declined
     because it re-creates the construct revision 7 withdrew and asserts a pin
     state the device never presented. The ADR's own *Accuracy classification*
     section is where a guest-observable divergence of this kind belongs.
- **C-2 — the withdrawal's premise is a symbol sweep.** `am_machine_reset` calls
  `am_chipset_reset` (`am_machine.c:163`) and appears at eight sites in
  `src/hal/`. Say that it is the **guest** `RESET` path (`am_machine.c:504`) that
  reaches nothing on the HAL side.
- **C-3 — A1.2(3)'s heading says "TWO EDITS TO THE FROZEN HEADER"; there are
  three** (`0034:617`): the enum, the bound, and the ARG constants. The body and
  acceptance item 1 enumerate all three correctly, so the authorisation is
  complete and this is a heading. It is stated because this one sentence has now
  mis-counted its own scope in three consecutive revisions.
- **C-4 — *"four orders below `int32_t`'s range"*** (`0034:760`) is **2,642×**,
  i.e. three and a half orders. One word.
- **C-5 — the ARG constants' stated reason covers 2 of the 11 bit meanings this
  amendment defines.** *"Leaving two codebases to spell bit meanings as literals
  is exactly the magic §7.2 forbids"* applies identically to `PTR_BTN` bits 0-2
  and `SW_STATE` bits 0-5, which stay literals. Name them too, or scope the
  reason to the device-class bit and say why that one is different. While it is
  open: `AM_PKT_STATUS_ATTACHED` is an ARG **value** and `AM_PKT_DEV_ATTACHED`
  would be a **bit mask** — the same name shape for two different kinds, in one
  header.
- **C-6 — the enforce convention names only the pressed end.** A1.2(18) proposes
  count `0` for a closed switch; it should also say that a released button
  restores `AM_CHIPSET_POT_OPEN` (CC-36's absent posture), since the model calls
  `am_chipset_pot_target` *"on each pot-pin change"* in both directions.
  Measured: `pot_target(i, 0)` leaves `POTxDAT` at 0 with the channel stopped,
  which is the immediate crossing the convention intends.
- **C-7 — a lost DETACH from the last remaining device has no bound** (§8). One
  sentence: either the gap rule's 28 ms bound is stated to hold only while some
  device is still sending, or the firmware's once-per-second `DEV_STATUS` is
  extended to carry a detach at least once after the device leaves.
- **C-8 — ADR-0055 A1's header still reads *"PROPOSED 2026-09-18, revision 1"***
  (`0055:387`) after commit `d03bc775` added two normative paragraphs on
  2026-09-19. Bump the revision and the date. Attempt 6 had to establish that
  document's identity with `git diff` precisely because its header could not be
  trusted; this repeats the condition that made that necessary.
- **C-9 — say which reader the model uses.** D9.4, cited as the authority for the
  whole withdrawal, discharged its obligation through a **narrow named accessor**
  (`am_cia_serial_phase`) rather than through a general read path. A1 instead
  reuses `am_chipset_custom_read` on JOY0DAT/JOY1DAT, which works (verified:
  `const`, no read side effect, phases at bits 1:0 and 9:8) but requires the
  model to know the register's composition. Either is admissible; the ADR should
  choose, because §15.6 is what makes the choice an architectural one and D9.4 is
  quoted as having already ruled.

---

## 10. Architectural boundaries touched

| Boundary | Touched? | How |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes, correctly | The HAL produces ordered events; a model mutates the machine. ADR-0034 D2's invariant is honoured literally — re-verified that `src/hal/rpi4/kbd_input.c` calls no `am_cia_*` or `am_chipset_*` seam, only `am_kbd_post_event`/`am_kbd_post_reset`. The new family is a sibling model, not a driver that pokes seams. No layer is bypassed. |
| **§14.3 No Leakage** | Yes — correctly resolved | Amiga counts at 200/inch with the CPI conversion on the RP2040 keeps the host device's resolution out of the machine model; the cap's arithmetic no longer lets the host device's CPI set a ceiling inside the emulated machine. |
| **§14.4 HAL Boundaries** | Yes | *"Input acquisition"* is a named HAL responsibility; the new family sits behind the same interface shape with no new HAL surface. The withdrawal **removes** the one HAL→model call the walk would have needed, which is the §14.4-cleanest of the alternatives A1.2(10) weighs. |
| **§15.6 State Ownership** | **Now satisfied on all three surfaces** | `pot_pin` and PA6/PA7: the model is the source, the field the sink (A1.2(8)). `joy_cnt`: the chipset owns it, the seam advances it, and after revision 7 **the model keeps no copy of any part of it** and reads the phase through the owner's interface. This is the §15.6 posture D9.4 ratified, transferred without distortion — and it is the single largest improvement in the revision. |
| **§16.2 Component Isolation** | Improved | One model over both ports replaces two mutually-clobbering instances; `am_chipset_pot_pins`'s whole-register write (`am_chipset.c:3627-3637`) and `am_chipset_fire_pins`'s two-bit mask make that the only correct resolution, and alternative (F) is rightly rejected under §6.5. |
| **§16.3 No Hidden Coupling** | **Repaired; the last implicit dependency is gone** | The five codec spellings have one named normative; the caller/signature divergence is closed by a single-statement rule that executes correctly; the bridge→model path is named; the contract document's §2/§3 are now in scope. And the walk's *"implicit dependency on an event no component publishes"* — attempt 6's own definition of a hidden coupling — is withdrawn rather than papered over. |
| **§16.4 Component Communication** | Touched, registered not decided | Two families share one SEQ stream and one boundary; ordering between them is carried into Gate 1. Acceptable at Gate 2. C-7 is its last loss case. |

---

## 11. §7.3 priority-order assessment

- **Historical Fidelity** — **satisfied, with one divergence that must be
  disclosed rather than denied.** Measured: the artefact the walk existed for is
  invisible to Table 8-3, the documented joystick observable; the pointing path
  is exact after any reset; the cap discards only motion the guest's own 8-bit
  counter could not have interpreted. C-1 is a documentation obligation under
  §7.2, not a fidelity failure.
- **Architectural Correctness** — **the shape is right and must not be
  redesigned**, and revision 7 improved it: option (A) over (B) and (C); five
  types inside the frozen v1 frame with `am_packetizer.c` untouched; expansion
  inside the model; a sibling model outside `am_machine_t`; one model over both
  ports; a third sink rather than a widened keyboard event; two disjoint literal
  masks bound pairwise by a guard demonstrated to enforce the pairing; and a
  model that now holds no duplicate of chip state at all.
- **Maintainability** — helped substantially. A withdrawn construct is one fewer
  rule to maintain, and the clause that withdraws it explains why in the ADR's
  own prior language rather than inventing a justification.
- **Reproducibility** — unaffected and stated. The transport carries no timing,
  the model is deterministic and host-testable, and the ten-item acceptance set
  is the right shape, item 10's mutation discipline included. Item 8 is the one
  item that cannot pass as written (C-1).
- **Performance** — a non-constraint, correctly computed: 21.7 % of the link with
  both devices, ~6,400 seam calls/s against a machine running 15,734 scan lines
  per second, no bus cycle and no slot (ADR-0033 D6). The enforce branch doubles
  four writes per field to eight.
- **Development Convenience** — correctly subordinated. v2 declined with reasons
  and put to Francesco; (F) rejected on §6.5; (G) and (I) withdrawn rather than
  retained on false premises. Withdrawing (I) was the inconvenient answer and the
  right one.

---

## 12. Does this need a new ADR? (§7.5)

**No — and that remains a conclusion, not a default.** §7.5 requires a record
carrying problem, alternatives, chosen solution, technical consequences and
future implications, understandable independently of its author. This change
*extends the scope of an existing Decision* (D8) and *amends one property of
another* (D4) on a surface ADR-0034 owns end to end; that ADR's own *Future
Implications* pre-names this exact route — *"USB mouse/joystick offload is wanted
(extend the packet type set and the bridge)"* (`0034:486-489`) — and ADR-0056's
Amendment A1 establishes the in-release amendment procedure A1 cites accurately
(blind Gate 2, ratification, Gate 3 addendum). A separate ADR would split one
wire contract across two records.

**Two amendments rather than one remains correct.** ADR-0055 A1 amends a
different ratified Decision, owned by a different release, whose guard encodes
it — and §6's experiments show the guard genuinely blocks the path, so the
amendment is necessary rather than ceremonial. Folding it into ADR-0034 would
hide a §6.3 change to R0452's baseline inside an amendment about a wire format.

**The §7.5 alternatives requirement is now met for every decision in A1 except
one.** A1.4 records (B) through (I) with reasons, and A1.2(10) records the two
shapes rejected in the walk's place. The single remaining gap is the
withdrawal's own consequence — the artefact and the alternative of reinstating a
two-call walk — which is part of C-1's repair and not a case for a new record.

**Verified while checking this:** D2, D4 and D8 are **not** prematurely
annotated — the amendment says annotations land at ratification, and they have
not. That was attempt 1's B-6 and it stays closed.

---

## 13. Does anything send the release backward?

**No.**

- **Gate 0 is sound**, for the seventh time. Every routing row was re-derived
  from R0418's ratified disposition text and R0471's own five-witness ruling;
  all seven readings are accurate. Its withdrawn claims are registered rather
  than quietly fixed. Nothing needs new research.
- **Gate 1 need not reopen** — it has not started. C-1 through C-9 are statements
  the amendments must carry; none changes what R0471 builds. C-1 is the closest
  call, and it belongs here rather than in a spec because a disclosed
  guest-observable divergence with an owner and a trigger is ADR content by this
  project's own convention.
- **The Release Document** is current (C-12 of attempt 6 applied) and needs only
  this attempt appended at freeze.
- **The frozen baselines are intact and this was tested, not assumed**: the
  amended header leaves both frozen host oracles green, and the three frozen
  `specs/` copies stay byte-identical under §10.1/§36.2.

---

## 14. What revision 7 gets right, recorded so it is not lost

Everything six reviews have endorsed survives and must not be touched: option
(A) over (B) and (C); five types inside the frozen v1 frame with
`am_packetizer.c` untouched; expansion inside the model; a sibling model outside
`am_machine_t`; one model over both ports; the CPI residual accumulator with the
clamp feeding back; the unconditional report floor; the per-field re-assertion of
all three surfaces; the empty-port reset posture; the family-independent gap rule
with its cost to the keyboard registered rather than asserted away; CC-35
accepted on the ratified reasoning; the routing table, correct in all seven rows;
the single-signature arrangement; the frozen `specs/` copies left byte-identical.

**New in revision 7 and genuinely good, all verified by execution:**

1. **The withdrawal itself.** Attempt 6 found a construct whose trigger could not
   fire; revision 7 did not build it a trigger. Removing an invented mechanism in
   favour of one the same ADR had already ratified for the identical failure is
   the §6.5 answer, the §15.6 answer and the §7.2 answer at once — and it is the
   harder of the two available moves.
2. **The ask-the-owner mechanism works.** Measured from all four stale phases
   through a real machine reset: exactly the intended count, every time.
3. **The three-section contract amendment**, and — tested here for the first time
   in the series — **an amended header that leaves both frozen host oracles
   green**.
4. **The ARG constants**, named beside the precedent that licenses them.
5. **The enforce branch**, costed in the right unit and with the convention it
   needs named rather than assumed — and implementable, as measured.
6. **ADR-0055 A1's guards and its stated asymmetry**, which close the two
   conditions that had survived unapplied since attempt 5.

---

## Gate 2 verdict — recommendation to Francesco

**PASS WITH CONDITIONS.** Nine conditions, named in §9. **C-1 must be applied
before ratification**; C-2 through C-9 are single sentences that change no
decision.

**Said plainly, because the author has earned it: the text has caught up with the
architecture.** Three of three blocking findings from attempt 6 are disposed of,
twelve of twelve conditions are applied, twenty-one of twenty-two numbers
recompute, the routing table is correct in all seven rows, the second admitted
caller passes a two-pair guard and fails every forbidden variant including a
cast, and the amended frozen header leaves both frozen host oracles green. **No
repair in revision 7 introduced a defect** — the first revision in this series of
which that is true.

The one substantive condition is the shadow of the withdrawal, and it is a
documentation obligation rather than a design one: the amendment removed the
mechanism that made acceptance item 8 true and kept the item. The measured facts
make the repair three sentences — the artefact is one count, deterministic,
confined to a held switch direction at phase 3, and invisible to the documented
joystick observable. Disclose it with an owner and a trigger, narrow item 8 to
the property that is true, and the amendment is ratifiable.

**This is a recommendation, not a gate-pass.** A1 amends two ratified ADRs and a
frozen cross-codebase artefact; the decision is Francesco's under Manifest §6.3
and Roadmap Sec 3.

*Reviewer's note on method: the structural guard was executed at baseline before
any mutation, so a pass could not be mistaken for a guard that does not run; the
proposed second caller was written into a copy of the tree with the guards
revision 7 added, run against the current guard, against a two-pair clause (2)
implemented from ADR-0055's own words, and against five adversarial variants
including a cast and including the disk derivation passing the fire mask, then
compiled as part of the whole translation unit with `-Wall -Wextra -Werror`; the
reset behaviour was measured for every held phase on both axes of both ports
against `build_verify/libaminds_machine.a` through a real `am_machine_reset`,
with `JOY0DAT` decoded through Table 8-3 rather than argued from the source; the
ask-the-owner mechanism was driven from all four stale model phases; the amended
`am_packet.h` was compiled into both frozen host oracles and both were run; the
enforce convention was driven against the shipped pot machine; `git show`
established what revision 7 changed in ADR-0055 rather than assuming it from its
revision number, which still reads 1; every node reading was checked against
R0418's ratified disposition text, the corpus itself not being in this
repository; and every number was recomputed from the project's own constants.*
