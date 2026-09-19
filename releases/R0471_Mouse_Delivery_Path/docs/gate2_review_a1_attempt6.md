# R0471 — Gate 2 Architecture Review, attempt 6: ADR-0034 Amendment A1 revision 6, paired with ADR-0055 Amendment A1 revision 1

**Subject, as one decision in two documents:**
`docs/adr/0034-keyboard-serial-input-and-external-input-offload.md:569-923`
(`## Amendment A1 … revision 6`, PROPOSED 2026-09-18) and
`docs/adr/0055-disk-sense-lines-no-drive.md:387-536`
(`## Amendment A1`, PROPOSED 2026-09-18, **revision 1, byte-unchanged since
commit `4b7f877b`** — verified with `git diff 4b7f877b..HEAD`, which returns
empty for that file).

**Verdict: FAIL.** Three blocking findings, twelve conditions. **Two of
attempt 5's four blocking findings land completely and correctly; one lands in
half; one lands in substance and re-opens as a clause that no longer states its
own rule.** Eight of attempt 5's nine conditions are applied; the ninth was
never applied because it belonged to the document revision 6 did not touch.

**The design is endorsed for the sixth time and must not be redesigned.**
Everything five reviews have approved survives intact. What fails is again the
text — and the distance is now genuinely short: **all three blocking findings
live in one clause, one sentence and one sweep.** They are named precisely
below so a revision 7 can be written against them without guessing.

**Authority.** This is a recommendation, not a gate-pass. A1 amends two
ratified ADRs and a frozen cross-codebase artefact, so the decision is
Francesco's under Manifest §6.3 and Roadmap Sec 3. Gate 2 cannot approve it
forward.

**Model and effort, read rather than assumed (§7.2).** This review ran on
**Opus 5** (`claude-opus-5`), this Gate's frontmatter default
(`.claude/agents/gate-architecture-review.md`, `model: opus`). The Machine
Timing design-phase override in `CLAUDE.md` is **CLOSED (2026-08-24)**, so the
ordinary Gate Model Policy applies; **no Fable invocation was attempted for this
Gate and no fallback was observed, so none is recorded** (rule 14). Settings
actually opened: the repository's `.claude/settings.json` was read **in full**
and carries a `permissions` block and **no `model` key and no `effortLevel`**;
the user-level `~/.claude/settings.json` carries `"model":
"claude-fable-5-1[1m]"` (`:21`) and a `permissions` block, and **also no
`effortLevel`**. A subagent's frontmatter `model:` takes precedence over the
session's model, which is why this Gate ran on Opus rather than on the
session-level Fable. **"Effort Max" is not configured in either file and this
review does not claim it.**

**Blind-review discipline, and what it turned up.** Every quotation was re-read
from the file it names at the line it names; every number was recomputed from
the project's own constants; and every load-bearing claim about a guard, a seam
or an arithmetic rule was **executed rather than read**. Seven experiments:

1. `check_disk_sense_structure.sh` at baseline on `main` — rc=0, four clauses
   PASS, so no later pass could be mistaken for a guard that does not run;
2. ADR-0055 A1.1's body written verbatim into a copy of the tree and run
   against the **current** guard;
3. the same against a **two-pair clause (2)** implemented from ADR-0055
   A1.2(1)'s own words, with **five** adversarial variants including a cast;
4. a `-std=c17 -Wall -Wextra -Werror` compile of the proposed body;
5. a harness compiled against `build_verify/libaminds_machine.a` driving the
   **shipped** `am_chipset_joy_pins` through a real `am_chipset_reset` for all
   four held phases, and for **all sixteen** two-axis held combinations,
   comparing direct re-presentation against an upward and a downward walk;
6. the same harness decoding `JOY0DAT` through Table 8-3 at every intermediate
   state of a two-axis walk, and through a held-direction **release**;
7. an independent simulation of A1.2(13)'s corrected cap at three CPIs and
   three velocities under **both** placements of the clamp.

**The pattern, for the record.** Attempt 5 named it as *"revisions 2-3 added
wrong text, revision 4 deleted right text, revision 5 wrote right decisions in
wrong arithmetic."* **Revision 6's arithmetic is right — every number in it
recomputes, including the two that did not survive attempt 5.** Its failure
mode is a fourth one: **revision 6 replaced a normative rule with a correction
OF that rule, and the rule went out with it.** That is a variant of revision
4's, and it is why this review presses hardest exactly where instructed.

---

## 1. What is genuinely new

Unchanged from attempts 2-5, restated because Gate 2 owes it:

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
3. **The first amendment to a frozen, two-codebase wire contract.** Re-verified
   this attempt: the codec is md5-identical (`b189bdcc…`) across
   `docs/adr/packet_contract_rp2040_pi.md` and the three frozen `specs/` copies
   (R0419, R0422, R0424).
4. **A second named caller admitted to a deliberately fenced CIA-A seam**
   (ADR-0055 D5), a fence whose own stated reason names this release.

**No new CPU state and no new bus participant.** A1.2(8) states it: the model
sits outside `am_machine_t`, as `g_kbd_model` does (verified — a file static of
`src/hal/rpi4/main.c`, not a member of `g_machine`), so the whole-struct
`machine_state_equal` memcmps are unaffected and determinism and reproducibility
are untouched by construction.

**Milestone scope, checked.** Roadmap v1.5's active milestone is **Platform
Input**; `PLATFORM_INPUT_MILESTONE_STATE.md` carries R0471 as open and R0472 as
registered-not-opened. Nothing strays.

---

## 2. Question 1 — attempt 5's four blocking findings and nine conditions

### The four blocking repairs

| attempt-5 finding | revision 6 | verdict |
|---|---|---|
| **B-1** the phase walk: unsatisfiable criterion, unstated direction, benefit one case in four, fabricated device states, no alternative | `0034:740-765` rewritten as a table plus three bullets; atomicity added at `:736-739` | **LANDS IN SUBSTANCE; THE CLAUSE NO LONGER STATES ITS OWN RULE, AND ITS TRIGGER WAS NEVER CONSIDERED.** Direction ✓, criterion ✓, one-case-in-four ✓, atomicity ✓ — **all four confirmed by driving the shipped seam**. See **B-1** and **B-2** |
| **B-2** the anti-windup cap wrong by 200× | `0034:766-778` now `4 × 127 × cpi` | **LANDED AND CORRECT — ESTABLISHED BY SIMULATION.** See §7 |
| **B-3** "only edit" false; contract document's §2/§3 unswept | `0034:617-633` declares **two** edits and prints the enum | **HALF LANDED.** The header half is right and complete; the contract document's §2 table and §3 semantics are still untouched. See **B-3** |
| **B-4** the switch device has no attach or detach | `0034:635-654`, ARG bit 1 as a device class | **LANDED, and the design is sound.** Two conditions on its reasoning and its loss case — C-6, C-7 |

### The nine conditions

| condition | verdict |
|---|---|
| **C-1** no site rule for the second caller | **NOT APPLIED.** ADR-0055 A1 is byte-unchanged since revision 5 (`git diff 4b7f877b..HEAD`, empty). See C-5 |
| **C-2** calls vs transitions | **APPLIED and CORRECT** — 6,411 calls/s, 12,822 transitions/s, 32×, all recomputed ✓. Two slips came out with it: C-1, C-4 |
| **C-3** the coherence paragraph restated, each branch costed | **APPLIED and CORRECT.** Verified: reset leaves `pot_open` **and** `pot_pin` at `0x0F` (`am_chipset.c:794`, `:798`), and `pot_open` is written only by `am_chipset_pot_target` (`:3618`, `:3621`) and init/reset. Residual: C-9 |
| **C-4** name the bridge→model path | **APPLIED** — a third sink, `0034:707-712`. See §9 |
| **C-5** two citation gaps | **APPLIED and both exact** — `:3665-3699` ✓ (the CC-35 assignment is at `:3696`, inside the range); node00FF's *"6 FIRE/button1"* ✓ against R0418's disposition line |
| **C-6** the detection mechanism, its trigger, and v2 in A1.6 | **APPLIED in all three parts** ✓ |
| **C-7** acceptance item 8's criterion | **APPLIED** ✓ |
| **C-8** atomicity within the field hook | **APPLIED** ✓ |
| **C-9** the R0472 register row | **APPLIED**, in commit `1438d705` rather than in `ba461e38` — and the commit message that overstated it was corrected in the record rather than amended away. That is the project's own discipline working |

**Eight of nine conditions and two of four blocking findings are fully
discharged.** Nothing in attempt 5's "what revision 5 gets right" list has been
damaged — checked item by item.

---

## 3. Question 2 — did any repair introduce a new defect?

**Yes: one blocking and three non-blocking, all four in the clauses this review
was told to press on.**

- **The two declared header edits and the enum as written** — the enum matches
  `am_packet.h:22-23` **character for character** in its first four
  enumerators, the five additions are well-formed, and the bound is correctly
  spelled against `AM_PKT_DEV_STATUS`. **The repair is right.** Two defects
  came out with it: the enum is **28** lines above the bound, not *"four"*
  (C-2), and *"nothing else in that header"* forecloses naming the new ARG
  encodings where the keyboard's are named (C-10).
- **The `AM_PKT_DEV_STATUS` rename and its ARG bit-1 device class** — the
  rename is **complete**: `PTR_STATUS` survives in exactly two places, both of
  which deliberately narrate the rename (`0034:619`, `:648`). The class
  encoding is sound against an un-upgraded decoder (§4 below). Its stated
  justification is not (C-6).
- **The upward-only phase walk and its upper-six-bits criterion** — **measured
  correct in every particular, and the clause that carries it no longer states
  the rule.** **B-1.** Its trigger is unobservable to the model as specified.
  **B-2.**
- **The corrected `4 × 127 × cpi` cap** — **simulated correct**, and now robust
  under both readings of where the clamp sits (which is why attempt 5's second
  half of that finding drops from blocking to a condition, C-8).
- **The third sink on the existing bridge** — correct and minimal; §9.

---

## 4. Question 3 — is ARG bit 1 as a device class sound?

**Sound against the decoder, sound against the SEQ-gap rule for a lost DETACH,
sound against the unpopulated-port posture — and justified by the wrong rule,
with one loss case unstated.**

**Against an un-upgraded decoder: safe, and demonstrably so.** Traced through
the shipped bridge: `am_pkt_valid` (`am_packet.h:47-52`) rejects `f[2] > 0x04`,
so a `DEV_STATUS` frame never reaches `process()` at all. This is categorically
safer than attempt 2's finding against revision 2, which overloaded the
keyboard's own `AM_PKT_STATUS` ARG and would have been read as *"keyboard
attached"*. A1.2(6)'s traced consequence is **correct at every step**, verified
against the code: `resync()` slides the window (`am_input_bridge.c:115-136`),
`process()` is the **sole** writer of `last_seq` (`:72`, the only assignment in
the file), so `last_seq` goes stale and the next keyboard packet raises a gap
and a `release_all()`.

**Against the SEQ-gap rule: a lost DETACH is benign, a lost ATTACH is not.**
A1.2(16) clears both devices' button and switch state on any gap, so a lost
detach cannot strand a button — good. A lost **attach** has no such backstop:
A1.2(14)'s floor carries *samples*, not presence, and nothing in A1 says
`DEV_STATUS` is repeated. Whether that matters depends on a fact A1 does not
state — whether the model gates samples on its attached flag. It need not: the
keyboard bridge's own `present` is informational and **never gates event
emission** (`am_input_bridge.c:89-102` sets it; no other statement reads it).
One sentence closes this. **C-7.**

**Against the unpopulated-port posture: coherent.** A detached device's port
takes the reset posture, and presenting the idle nibble over a held direction
is exactly one real transition — measured: a held `p = 3` released to idle
steps the counter by **+1**, which is what a single opening switch does on
hardware.

**Against the contract's own reserved-bit rule: the justification is
backwards.** A1.2(4) says the repair *"uses the free bits this amendment's own
rule already licenses"*, and A1.2(5)'s rule is *"Reserved bits are sent zero and
IGNORED on receipt … so a future sender may use them"*. A bit that a receiver
**ignores** cannot carry a device class: under that rule literally applied, a
switch detach (`0x02`) is read as a pointing detach (`0x00`), and the joystick
stays stranded — the very hazard B-4 exists to close. The repair is safe for a
different reason, which the clause should give instead: **bit 1 is removed from
the reserved set and DEFINED here**, and both codebases ship the definition
together. Non-blocking because the encoding table at `0034:615` is
unambiguous — but the sentence that authorises the repair states a rule that
would break it. **C-6.**

---

## 5. Question 4 — is the walk correct and implementable?

**The arithmetic is correct in every particular. The rule is not stated, and it
is not implementable as specified, because the model cannot observe its own
trigger.**

**Measured, not argued.** Harness compiled against
`build_verify/libaminds_machine.a`, driving the shipped seam through a real
`am_chipset_reset`:

```
held phase        direct re-present    walk UPWARD      walk DOWNWARD
p=0 idle            0   [hi6= 0]         0   [hi6= 0]     252  [hi6=63]
p=1 forward         1   [hi6= 0]         1   [hi6= 0]     253  [hi6=63]
p=2 fwd+left        2   [hi6= 0]         2   [hi6= 0]     254  [hi6=63]
p=3 left/right    255   [hi6=63] <--     3   [hi6= 0]     255  [hi6=63]
```

**A1.2(12)'s table reproduces exactly, cell for cell.** The direction claim is
right (downward injects −1 from every start, idle included), the
one-case-in-four claim is right, and `p = 2` is clean for the reason the clause
gives — CC-35's `d == 2` branch at `am_chipset.c:3696` writes
`(joy_cnt & 0xFC) | p`.

**The criterion is the right one, for both axes and every held phase.** ADR-0033
makes `joy_cnt & 3` **be** the live phase (`am_chipset.h:2302-2309`; the seam's
own comment calls it an invariant holding *"at every instant"*), so no
implementation can leave the low two bits alone and no test may ask it to.
*"No change in the upper six bits"* is exactly the guest-visible property —
accumulated motion — and it is satisfied by the upward walk in **all sixteen**
two-axis held combinations (measured; see C-4 for what that measurement also
shows).

**What the clause does not do is state its rule.** Read `0034:740-765` as a
reader who has not seen revision 5: after the opening sentence about
desynchronisation it says *"Revision 5's remedy was right in diagnosis and
wrong in three particulars"* and then corrects three particulars of a remedy
**that no longer appears anywhere in the document**. There is no sentence
saying that the model performs a walk, or when. The rule survives only in
acceptance item 8 — and §11.1 ranks the ADR **above** the acceptance tests.
This is precisely the standard revision 6 itself applies to the frozen header
one clause earlier: *"the sentence authorising that edit must describe the
edit."* **B-1.**

**And the trigger cannot be observed.** A1.2(12) is predicated on
`am_chipset_reset` having run. The model sits outside `am_machine_t` (A1.2(8)),
and a guest `RESET` instruction reaches `am_chipset_reset` through
`am_machine.c:504` with **no notification to anything on the HAL side** —
verified: `main.c`'s only reset paths are its own bring-up
`am_machine_reset` calls (`:1789`, `:1995`, `:2162`), and nothing tells
`g_kbd_model` either. So as written, a Gate 3 implementer has a walk with no
activation condition, and the clause's own premise is unreachable. **B-2.**

**This ADR has already solved this exact problem once, and the amendment does
not cite it.** D9.4's ratified mechanism clause (`0034:336-371`) records that a
model-side mirror of chip state drifted for two reasons, one of which is
verbatim this case — *"a model reset zeroed it while the receiver kept its
phase"* — and that the discharge is to **ask the owner** through a narrow
read-only accessor, on §15.6 grounds. The pointing model's shape is identical:
the chipset owns `joy_cnt`, and its low two bits per axis **are** the phase the
model needs to know. A reader exists and is `const`:
`am_chipset_custom_read(…, AM_CHIPSET_CUSTOM_JOY0DAT, …)` (`am_chipset.h:3266`,
`:514`).

---

## 6. Question 6 — is the routing table still correct in all seven rows?

**Correct in all seven rows, in polarity on all three surfaces, and the pin-6
citation is now present and exact.** Checked against R0418's ratified
disposition text (`releases/R0418_Ports_Potentiometers/docs/research_ports_ground_truth.md`),
the corpus not being in this repository, and against the seam's own argument
order:

| row | checked against | verdict |
|---|---|---|
| `PTR_BTN` b0 / `SW_STATE` b4 → pin 6 → PA6 (port 0) / PA7 (port 1), active low | `:119` node00FF *"6 FIRE/button1"*; `:137` node0183; R0471 Gate 0's five-witness ruling (bit 6 = /FIR0 = port 0) | ✓ |
| `PTR_BTN` b1 / `SW_STATE` b5 → pin 9 → POT Y → `pot_pin` **1** / **3** | node00FF *"9 POTY/button2"*; node017D Table 8-1; ADR-0033 D1 `i = port*2 + axis`, axis 1 = Y | ✓ |
| `PTR_BTN` b2 → pin 5 → POT X → **0** / **2** | node00FF *"5 POTX/button3"*; D1's worked example | ✓ |
| `SW_STATE` b0 forward → pin 1 → **V** → the `y` argument | node00FF *"1 FORWARD/V"*; `base+2` = Y (`am_chipset.c:3661`) | ✓ |
| b1 back → pin 2 → **H** → `x` | node00FF *"2 BACK/H"*; `base+0` (`:3659`) | ✓ |
| b2 left → pin 3 → **VQ** → `yq` | node00FF *"3 LEFT/VQ"*; `base+3` (`:3662`) | ✓ |
| b3 right → pin 4 → **HQ** → `xq` | node00FF *"4 RIGHT/HQ"*; `base+1` (`:3660`) | ✓ |

The `pot_pin` quotation is exact (`am_chipset.h:2300-2301`) and its idle-high is
correctly labelled **CC-32, a rowed convention** (ADR-0033 D1 row 7). CC-35's
acceptance rests on D3's own two ratified reasons and is correct.

**One slip in the clause beside it, and it is in the argument the table's LEFT
row depends on.** `0034:726-727` spells the seam
`am_chipset_joy_pins(c, port, x, xq, y, xq)` — **the sixth argument is `yq`**
(`am_chipset.c:3639-3641`). New in revision 6, inside the C-2 repair. **C-1.**

---

## 7. Question 5 — every number recomputed independently

From `main.c:1146`, `am_chipset.c`, R0418's dispositions and the project's own
constants — not from the ADR:

| claim | recomputation | verdict |
|---|---|---|
| PAL field 19,967 µs | `#define AM_KS_FIELD_US 19967u`, `main.c:1146` | ✓ |
| 50.08 fields/s | 10⁶ / 19,967 = **50.0826** | ✓ |
| PAL 32.05 in/s | (128/200)/0.019967 = **32.0529** | ✓ |
| 6,411 transitions/s per axis | 32.0529 × 200 = **6,410.6** | ✓ |
| exactly 128 per axis per field | 6,410.6 / 50.0826 = **128.000** | ✓ |
| NTSC `.017 s` → 7,529 | (128/200)/0.017 = 37.65 × 200 = **7,529** | ✓ |
| 7,600 conservative on PAL | 7,600 > 7,529 > 6,411 | ✓ |
| **128 calls per PORT per field** | one call steps **both** axes — confirmed by execution (harness B moved X and left Y in one call) | ✓ |
| 6,411 calls/s, 12,822 transitions/s | 128 × 50.0826; × 2 axes = **12,821** | ✓ |
| ratio **32×**, not 64× | 6,410.6 / 200.33 = **32.0** | ✓ |
| four re-assertion writes/field ≈ 200/s | 4 × 50.0826 = **200.33** | ✓ |
| gap bound ≈ 28 ms | 19.967 + 8 = **27.967** | ✓ |
| link 11,520 B/s | 115,200 / 10 (8N1) | ✓ |
| mouse alone 1,875 B/s, 16.3 % | 3 × 125 × 5; **16.28 %** | ✓ |
| both devices ≈2,500 B/s, 21.7 % | 4 × 125 × 5; **21.70 %** | ✓ |
| (E) 76,000 B/s, over by 6.6× | 7,600 × 2 × 5 = 76,000; /11,520 = **6.597** | ✓ |
| **cap = 4 × 127 × cpi** | simulated at 400/1000/1600 CPI × 32.05/100/200 in/s: post-flick tail **3 reports (clamp before `out`) / 4 reports (clamp on the residual)**, **0** at the design point | ✓ |
| rev 5's cap = 2.54 Amiga counts at every CPI | (4 × 127 × cpi/200)/cpi = **2.54** | ✓ |
| "sustained ceiling 1.59 in/s" | 2.54 × 125/200 = **1.5875** un-truncated; with the integer `out = acc/cpi` it is 2 counts → **1.25 in/s** (attempt 5's figure). The clause's number is the upper bound of a discarded formula — harmless, but the two reports differ and a reader will notice | ✓ (as an upper bound) |
| int32 headroom | 4 × 127 × 1600 = **812,800** vs 2,147,483,647 — **unstated** (§7.2) | C-8 |
| **"four lines above the bound"** | enum at `am_packet.h:22-23`, bound at **`:51`** — **28 lines** | ✗ **C-2** |

**Twenty of twenty-two recompute correctly**, and the two that do not are a
line-distance and a spelling. **This is the first revision in the series whose
arithmetic is entirely sound** — including both figures that failed attempt 5.

---

## 8. Question 7 — does ADR-0055 A1 still preserve what D5 protects, and does the body pass a two-pair clause (2)?

**Yes to both, established by execution, and the answer is unchanged from
attempt 5 because the document is unchanged.**

**Baseline first:** `check_disk_sense_structure.sh` rc=0 on `main` today, four
clauses PASS.

**Against the CURRENT guard**, with A1.1's body appended to `am_chipset.c`
verbatim — **both independent filters fire**, exactly as ADR-0055 A1.2(1)'s
*"What the guard does today, read rather than assumed"* paragraph predicts:

```
[FAIL] am_cia_port_a_input_bits: 2 reference(s)
       referenced from src/machine/am_chipset.c in am_chipset_fire_pins() - not am_chipset_disk_sense
       mask argument is '0xC0u', not the literal 0x3Cu
```

**Against a clause (2) rewritten to the two-pair form from ADR-0055 A1.2(1)'s
own words** — an admitted set of `{(am_chipset_disk_sense, 0x3Cu),
(am_chipset_fire_pins, 0xC0u)}`, pairing enforced, third references rejected,
fail-closed parsing preserved:

```
V1  the ADR-0055 A1.1 body, verbatim                            rc=0  [PASS]  <-- required
V2  am_chipset_disk_sense passing 0xC0u                         rc=1  [FAIL]  <-- A1.3 rejects "outright"
V3  am_chipset_fire_pins passing 0x3Cu                          rc=1  [FAIL]
V4  am_chipset_fire_pins(chipset, mask, value) forwarding mask  rc=1  [FAIL]  <-- revision 4's shape
V5  a third caller, am_chipset_rogue_pins, with a valid mask    rc=1  [FAIL]
V6  am_chipset_fire_pins passing (uint8_t)0xC0u                 rc=1  [FAIL]  <-- fail-closed on the cast
```

and the body **type-checks**: `cc -I include -c -std=c17 -Wall -Wextra -Werror`,
rc=0.

**What D5 protects is preserved exactly.** PA0 (OVL) and PA1 (LED) remain
unreachable from **either** admitted caller — the two masks are disjoint and
neither covers bits 0-1; clause (1) still confines `port_a_input` to
`am_cia.c`; clause (3) still binds `am_chipset_disk_sense` to `timed_byte_read`;
clause (4) is untouched. **`0xC0u` is free** (verified: zero occurrences in
`am_cia.c`, `am_chipset.c`, `am_cia.h`).

**A1.2(3)'s `single_tu_link_stubs.c` reasoning reaches the right answer.**
`am_cia_port_a_input_bits` is **already stubbed** there (`:44-53`, trapping), so
a second caller *inside* `am_chipset.c` adds no unresolved symbol and both
frozen harnesses stay byte-identical under §36.2. Note the operative fact is
the existing stub, not the stated one (*"the pointing model is not called from
`am_chipset.c`"*) — the conclusion holds either way.

**Two things the amendment should say while it is open** — C-5.

---

## 9. Question 8 — what neither amendment considers

Beyond B-2 (the walk's trigger), which is the largest:

- **A lost `DEV_STATUS` attach has no recovery** (C-7).
- **The "enforce" branch of A1.6(2) has no numbers.** If Francesco enforces,
  `am_chipset_pot_target` is per **channel**, so it is up to **four** further
  calls per field, not *"a fourth seam call"* — the same per-port/per-unit slip
  C-2 corrected one clause earlier; and enforcing needs a **crossing count for a
  closed switch**, which nothing in A1 or ADR-0033 states (node010D gives *"low
  resistance"*, a category, not a count). Ratifying with this branch open
  ratifies three clauses whose enforce-text does not exist (C-9).
- **The shared header is forbidden to name the new ARG encodings** while the
  keyboard's are named in it (C-10).
- **The Release Document is now two revisions and three attempts stale** and
  says *"Revision 4 is owed and in progress"* (C-12). Attempt 5 called this
  housekeeping; it is the document Francesco browses to find the state of a
  release, and it currently understates the work by half.

**The third sink (C-4 of attempt 5) is correctly resolved and is the right
call.** `am_input_bridge_t`'s two sinks are `am_kbd_event_t`-typed
(`am_input_bridge.h:33-34`, `:51-53`) and `held[16]`/`present` are keyboard
state; one bridge, one SEQ stream and one framing path with a third, typed sink
keeps §16.4's ordering question inside one component instead of creating a
second stream. Alternative (D) is rightly rejected: the keyboard model is *the
contract of a keyboard*.

---

## 10. Blocking findings

### B-1 — The phase-walk clause states no rule; it states three corrections to a rule that is no longer in the document

`docs/adr/0034-…:740-765`. The clause opens on the desynchronisation, then
says *"Revision 5's remedy was right in diagnosis and wrong in three
particulars"* and gives a table and three bullets. **Revision 5's remedy is not
in revision 6.** No sentence in A1.2 says the model performs a walk, or under
what condition. The rule exists only in acceptance item 8 (`:858-860`), and
§11.1 ranks the ADR above the acceptance tests.

This is the standard revision 6 sets for itself one clause earlier, applied to
its own new normative rule: *"the sentence authorising that edit must describe
the edit."* It is also the §7.5 gap attempt 5's B-1(iii) asked to close and
which did not land — **A1.4 records alternatives for (B) through (H) and none
for the walk**, although the walk asserts pin states the device never
presented. Measured, with `JOY0DAT` decoded through Table 8-3 at every step of
a held forward+right re-established upward:

```
held fwd+right      JOY0DAT=01FF   fwd=1 back=0 left=0 right=1
after chipset reset JOY0DAT=0000   fwd=0 back=0 left=0 right=0
walk call 1         JOY0DAT=0101   fwd=1 back=1 left=0 right=0   <-- not a device state
walk call 2         JOY0DAT=0102   fwd=1 back=1 left=0 right=1   <-- not a device state
walk call 3         JOY0DAT=0103   fwd=1 back=0 left=0 right=1   (target)
```

Two intermediate states decode as forward **and** back simultaneously. A1.2(11)
now correctly makes them unobservable (atomicity within the field hook), which
is the right answer — but ADR-0033 D3's contract is *"the caller must present
each DISTINCT pin state once"* (`am_chipset.h:3715-3717`), meaning each distinct
state **of the device**, and §7.2 asks that a departure be argued rather than
implied.

**What must change.** One paragraph in A1.2(12), stating: (i) the rule —
*after a machine reset the model re-establishes each port's held pins by
presenting the phases in increasing order, one call per distinct state, until
each axis reaches its held phase*; (ii) the trigger (B-2); (iii) that the
intermediate phases are model-generated and not device states, unobservable by
A1.2(11)'s atomicity; and (iv) the alternative rejected — re-present directly
and classify the `p = 3` artefact (−1 count = 0.005 inch, bounded,
deterministic) as a disclosed divergence with an owner and a trigger, which is
the cheapest alternative and deserves a sentence under §7.5.

### B-2 — The walk's trigger is unobservable to the model, and this ADR has already ratified the mechanism that solves it

A1.2(12) is conditioned on `am_chipset_reset` having run. The model is outside
`am_machine_t`; a guest `RESET` reaches `am_chipset_reset` via
`am_machine.c:504` and **nothing notifies the HAL side** (verified: `main.c`'s
reset sites are `:1789`, `:1995`, `:2162`, all its own bring-up calls; nothing
notifies `g_kbd_model` either). As specified, the walk has no activation
condition and Gate 3 would have to invent one.

**D9.4's ratified mechanism clause is the precedent and the answer**
(`0034:336-371`): a model-side mirror of chip state drifted because *"a model
reset zeroed it while the receiver kept its phase"*, and the ratified discharge
is to **ask the owner** through a narrow read-only accessor, on §15.6 grounds —
*"the receiver's bit phase has ONE authoritative owner … and everyone else reads
it through the interface."* The pointing model's case is the same shape, and the
reader already exists and is `const`: `am_chipset_custom_read(…,
AM_CHIPSET_CUSTOM_JOY0DAT, …)`, whose low two bits per axis **are** the phase
(ADR-0033 D1/D3).

**What must change.** One sentence in A1.2(12) naming how the model knows: read
the owner's phase each field and walk upward from it to the held phase
(which subsumes the reset case and needs no reset notification at all), or name
an explicit notification and say who calls it. Either is a decision; neither is
an implementation detail, because §15.6 governs which of the two is admissible
and D9.4 has already ruled on the identical question. Whichever is chosen,
acceptance item 8 should exercise it through a **real** `am_chipset_reset`, as
this review's harness did.

### B-3 — Attempt 5's B-3 is half repaired: the live contract document still asserts a superseded type set and keyboard-only semantics

The header half is **fully and correctly repaired** — `0034:617-633` declares
two edits, prints the enum, and acceptance item 1 names both. The blast-radius
half is not. A1.1 still counts the codec's five spellings (`:598-601`) and
acceptance item 1 still annotates **`§6` alone** (`:845-848`). But the live
companion document spells the **type set** a sixth time, outside the codec
block, and maps every type to keyboard calls:

- `docs/adr/packet_contract_rp2040_pi.md:36` — §2's packet table: *"`TYPE` |
  `0x01`=MAKE, `0x02`=BREAK, `0x03`=RESET, `0x04`=STATUS"*, an assertion of the
  **complete** type set that this amendment supersedes;
- `:44-50` — §3's semantics, which maps every TYPE to an `am_kbd_*` call and
  states the detach rule this amendment generalises.

After ratification the normative header and its own companion document would
disagree about what the type set is — the *"two sources of truth for one value"*
failure this project has already paid for once, and the exact defect the same
revision correctly refuses to ship in the header.

**What must change.** Two edits to the disposition: A1.1's count says the **type
set** is spelled in `am_packet.h`, the contract document's **§2 and §6**, and
the three frozen copies; and acceptance item 1 adds *"the contract document's §2
table and §3 semantics annotated beside §6"*, the three frozen `specs/` copies
remaining byte-identical under §10.1/§36.2 as already specified.

---

## 11. Conditions (non-blocking; all to be applied before ratification)

- **C-1 — `0034:726-727` spells the seam's sixth argument `xq`.** It is `yq`
  (`am_chipset.c:3639-3641`), and `yq` is the argument the routing table's LEFT
  row depends on. One character, inside the C-2 repair.
- **C-2 — `0034:621` says the enum is *"four lines above the bound"*.** It is
  **28** (`am_packet.h:22-23` against `:51`). Stated because it sits inside the
  clause whose subject is a false claim about that same header. *(This review
  notes the phrase came from attempt 5's own text; the ADR adopted it. It is
  still wrong.)*
- **C-3 — `0034:654` cites A1.2(11) for the port's reset posture; the posture is
  A1.2(15).** A stale cross-reference created by inserting clauses (3) and (4)
  ahead of the revision-5 numbering. The only such slip — the other twenty
  internal references were checked and all resolve correctly.
- **C-4 — *"The walk is needed for `p = 3` ONLY"* is a per-AXIS statement about
  a per-PORT seam.** Measured over all sixteen held combinations: **seven** need
  the walk — every one in which **either** axis holds `p = 3` (`X=3,*` and
  `*,Y=3`). Say it in the seam's own unit, which is the correction C-2 made one
  clause earlier.
- **C-5 — ADR-0055 A1 needs one sentence, and attempt 5's C-1 has not landed.**
  The document is byte-unchanged since revision 5, so the second admitted caller
  still carries **no call-site clause** where the first is bound to one site, and
  nothing says why (the asymmetry is correct on the merits — the fire pins carry
  no before-the-read obligation — and unstated). While it is open: A1.1's stated
  body has **no NULL and no uninitialised guard**, where every sibling seam has
  both and `am_chipset_disk_sense` returns `AM_ERROR_INVALID_ARGUMENT` /
  `AM_ERROR_NOT_INITIALIZED`; say that the two lines are the core of the body,
  or give the guards.
- **C-6 — A1.2(4)'s justification is the wrong rule** (§4 above). Bit 1 is
  *defined* here, not *reserved*; the reserved set for `DEV_STATUS` is bits 2-7.
- **C-7 — a lost `DEV_STATUS` attach has no recovery.** Say whether the model
  gates samples on the attached flag — the keyboard bridge's `present` does not
  gate anything (`am_input_bridge.c:89-102`) — or require the firmware to repeat
  `DEV_STATUS`.
- **C-8 — say where the clamp sits, and state the headroom.** Simulated, both
  placements are now safe (tails of 3 and 4 reports against the clause's *"at
  most four"*), which is why this is no longer blocking; but the clause should
  pick one, and `4 × 127 × 1600 = 812,800` against `int32_t` is what makes the
  width choice non-magic (§7.2).
- **C-9 — give A1.6(2)'s "enforce" branch its own numbers** (§9 above): the
  per-channel call count, and the crossing count a closed switch presents, or an
  explicit deferral with an owner and a trigger.
- **C-10 — *"nothing else in that header"* forecloses naming the new ARG
  encodings** where `AM_PKT_STATUS_DETACHED` / `AM_PKT_STATUS_ATTACHED` are
  named (`am_packet.h:30-32`), leaving both codebases to spell the bit meanings
  as literals (§7.2). Allow the constants, or say why the asymmetry is chosen.
- **C-11 — `AM_PKT_DEV_STATUS` reads as the generic device status** while
  excluding the keyboard's own attach, which travels as `AM_PKT_STATUS`. One
  clause scoping the name to the controller-port devices.
- **C-12 — the Release Document is three attempts stale**
  (`R0471_Mouse_Delivery_Path.md:77-99`: *"three blind attempts"*, *"Revision 4
  is owed and in progress"*). It is what Francesco opens to find the state of the
  release.

---

## 12. Architectural boundaries touched

| Boundary | Touched? | How |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes, correctly | The HAL produces ordered events; a model mutates the machine. ADR-0034 D2's invariant is honoured literally — re-verified that `kbd_input.c` calls no `am_cia_*` or `am_chipset_*` seam, only `am_kbd_post_event` / `am_kbd_post_reset`. A sibling model, not a driver that pokes seams. No layer is bypassed. |
| **§14.3 No Leakage** | Yes — correctly resolved | Amiga counts at 200/inch with the CPI conversion on the RP2040 keeps the host device's resolution out of the machine model. With B-2 of attempt 5 repaired, the leak that remained in the *arithmetic* is closed: simulated, the cap no longer lets the host device's CPI set a ceiling inside the emulated machine. |
| **§14.4 HAL Boundaries** | Yes | *"Input acquisition"* is a named HAL responsibility; the new family sits behind the same interface shape with no new HAL surface. The bridge→model seam is now named (third sink). |
| **§15.6 State Ownership** | **Two surfaces satisfied; the third is argued and now visibly incomplete** | A1.2(10)'s ownership argument is right for `pot_pin` and PA6/PA7 (the model is the source, the field the sink). `joy_cnt` is correctly **not** such a sink — the chipset owns it and the seam advances it. B-2 is exactly the §15.6 question D9.4 already answered for the keyboard and A1 has not answered here. |
| **§16.2 Component Isolation** | Improved | One model over both ports replaces two mutually-clobbering instances; `am_chipset_pot_pins`'s whole-register write (`am_chipset.c:3627-3637`) makes that the only correct resolution, and alternative (F) is rightly rejected under §6.5. |
| **§16.3 No Hidden Coupling** | Mostly repaired; one exposure created, one residual | Repaired: the five codec spellings with one named normative; the caller/signature divergence closed by a single-statement rule that **executes correctly**; the bridge→model path named. Created: the contract document's §2/§3 (B-3). Residual: the walk's trigger (B-2) is an implicit dependency on an event no component publishes — the definition of a hidden coupling. |
| **§16.4 Component Communication** | Touched, registered not decided | Two families share one SEQ stream and one boundary; ordering between them is carried into Gate 1. Acceptable at Gate 2. B-4's repair now gives the second device the *event generation* half §16.4 requires; C-7 is its loss case. |

---

## 13. §7.3 priority-order assessment

- **Historical Fidelity** — **closer than any previous revision, and not yet
  satisfied.** The two fidelity defects attempt 5 left are genuinely closed: the
  cap's arithmetic is right (simulated), and the switch device can no longer
  strand a button on an unplug. What remains guest-observable without a stated
  rule: the `p = 3` reset artefact, whose remedy is measured-correct but
  unstated and untriggerable (B-1, B-2).
- **Architectural Correctness** — **the shape is right and must not be
  redesigned.** Option (A) over (B) and (C); five types inside the frozen v1
  frame with `am_packetizer.c` untouched (re-verified: 28 lines, forwards
  `out.type`/`out.arg` uninterpreted); expansion inside the model; a sibling
  model outside `am_machine_t`; one model over both ports; a third sink rather
  than a widened keyboard event; two disjoint literal masks bound pairwise by a
  guard that demonstrably enforces the pairing. The defects are in the contract
  and documentation layer, where this project's amendments characteristically
  end up.
- **Maintainability** — helped by the declared two-edit scope, the traced
  mixed-version mechanism and the swept citations. Hurt by B-1, which leaves the
  next reader reconstructing a rule from its corrections.
- **Reproducibility** — unaffected and stated. The transport carries no timing,
  the model is deterministic and host-testable, and the ten-item acceptance set
  is the right shape, item 10's mutation discipline included. Item 8 is now
  satisfiable (C-7 of attempt 5 applied) and should gain B-2's trigger.
- **Performance** — a non-constraint, correctly computed: 21.7 % of the link
  with both devices, ~6,400 seam calls/s against a machine running 15,734 scan
  lines per second, no bus cycle and no slot (ADR-0033 D6).
- **Development Convenience** — correctly subordinated. v2 declined with reasons
  and kept in reserve, and the question put to Francesco rather than settled
  here; (F) rejected on §6.5; (G) withdrawn rather than retained on a false
  premise; (H) considered and declined with its cost.

---

## 14. Does this need a new ADR? (§7.5)

**No — and that remains a conclusion, not a default.** §7.5 requires a record
carrying problem, alternatives, chosen solution, technical consequences and
future implications, understandable independently of its author. This change
*extends the scope of an existing Decision* (D8) and *amends one property of
another* (D4) on a surface ADR-0034 owns end to end; that ADR's own *Future
Implications* pre-names this exact route — *"USB mouse/joystick offload is
wanted (extend the packet type set and the bridge)"* (`0034:486-489`) — and
ADR-0056's own Amendment A1 (`0056:750`, RATIFIED 2026-09-11) establishes the
in-release amendment procedure A1 cites accurately (verified: blind Gate 2,
ratification, Gate 3 addendum). A separate ADR would split one wire contract
across two records.

**Two amendments rather than one remains correct.** ADR-0055 A1 amends a
different ratified Decision, owned by a different release, whose guard encodes
it — and §8's experiments show the guard genuinely blocks the path, so the
amendment is necessary rather than ceremonial. Folding it into ADR-0034 would
hide a §6.3 change to R0452's baseline inside an amendment about a wire format.

**The one §7.5 gap is inside the amendment, not a case for a new record:** the
phase walk is a normative rule with no recorded alternative. That is part of
B-1's repair.

**Verified while checking this:** D2, D4 and D8 are **not** prematurely
annotated — the amendment says annotations land at ratification, and they have
not landed. That was attempt 1's B-6 and it stays closed.

---

## 15. Does anything send the release backward?

**No. Everything is a correction inside the two amendments.**

- **Gate 0 is sound**, for the sixth time. Its dispositions were re-checked
  against R0418's ratified record for every node the routing table rests on, and
  all seven readings are accurate. Its withdrawn claims are registered rather
  than quietly fixed. Nothing needs new research.
- **Gate 1 need not reopen** — it has not started. B-1 through B-3 and C-1
  through C-12 are statements the amendments must carry; none changes what R0471
  builds. B-2 is the closest call: it names a mechanism, which is normally
  Gate 1's. It belongs here because §15.6 governs which of the two candidate
  mechanisms is admissible and D9.4 has already ruled on the identical question
  for the sibling model — the same reason D9.4 itself is in the ADR and not in a
  spec.
- **The Release Document** needs C-12, which is housekeeping with a reader.

---

## 16. What revision 6 gets right, recorded so revision 7 does not lose it

Everything five reviews have endorsed survives and must not be touched: option
(A) over (B) and (C); five types inside the frozen v1 frame with
`am_packetizer.c` untouched; expansion inside the model; a sibling model outside
`am_machine_t`; one model over both ports; the CPI residual accumulator with the
clamp feeding back; the unconditional report floor; the per-field re-assertion
of all three surfaces; the empty-port reset posture; the family-independent gap
rule with its cost to the keyboard registered rather than asserted away; CC-35
accepted on the ratified reasoning; the routing table, correct in all seven
rows; the single-signature arrangement, which passes a two-pair guard and fails
every forbidden variant including a cast; the frozen `specs/` copies left
byte-identical.

**New in revision 6 and genuinely good, all verified by execution:**

1. **The two-edit header declaration.** The enum is printed, matches the shipped
   first four enumerators exactly, and acceptance item 1 names both edits. This
   is the correct disposal of the finding that has recurred in three attempts.
2. **The switch device's attach and detach inside the existing type space.**
   `0x09` with a device class in ARG bit 1 costs no type, keeps the bound and
   acceptance item 3 unchanged, is rejected cleanly by an un-upgraded decoder,
   and is the repair alternative (H) was rightly declined in favour of.
3. **The corrected cap.** `4 × 127 × cpi` is right, and it is right under *both*
   readings of the clamp's placement — simulated at nine operating points.
4. **The phase-walk measurements.** Every cell of A1.2(12)'s table reproduces
   against the shipped seam. The diagnosis, the direction, the criterion and the
   one-case-in-four scope are all correct; only the sentences that make them a
   rule are missing.
5. **The atomicity clause.** It answers the mid-walk question outright and is
   the premise the batched-expansion row needs.
6. **The coherence paragraph**, restated correctly against the code after
   revision 5 had both its trigger and its remedy wrong.

---

## Gate 2 verdict — recommendation to Francesco

**FAIL**, and the shortest FAIL of the series. The design is right, is endorsed
for the sixth time, and should not be redesigned. Two of attempt 5's four
blocking findings and eight of its nine conditions are fully discharged, and
**revision 6 is the first draft in this series whose numbers all recompute** —
including the cap that failed twice. The text is not yet ratifiable because, as
written, it would put into a ratified ADR and a frozen two-codebase contract:

1. **a normative rule that the document does not state** — A1.2(12) corrects
   three particulars of a remedy revision 6 deleted, leaving the phase walk to
   survive only in an acceptance item, where §11.1 ranks it below the ADR, and
   with no §7.5 alternative for a rule that asserts pin states the device never
   presented (**B-1**);
2. **a walk whose trigger the model cannot observe** — the clause is predicated
   on `am_chipset_reset`, which reaches nothing on the HAL side, while this same
   ADR's D9.4 has already ratified the mechanism for exactly this problem (ask
   the owner) and A1 neither uses nor cites it (**B-2**);
3. **a half-swept blast radius** — the header is correctly disposed, and the
   live contract document's §2 type table and §3 semantics are left asserting a
   type set and a keyboard-only mapping that this ratification supersedes
   (**B-3**).

**Two of the three are in one clause; the third is two sentences in an
acceptance item and a count.** None changes a decision, and none sends the
release backward: nothing returns to Gate 0, Gate 1 has not started, and the
Release Document needs only its attempt history.

**To re-attempt Gate 2, revision 7 must:** rewrite A1.2(12) to state the rule,
its trigger, the model-generated status of the intermediate phases and one
rejected alternative (B-1, B-2); extend A1.1's count and acceptance item 1 to
the contract document's §2 and §3 (B-3); and apply C-1 through C-12, of which
**C-5 requires reopening ADR-0055 A1**, untouched since revision 5 and still
missing attempt 5's own condition. The re-attempt should be blind again, per
this project's standing rule for new-architecture ADRs.

**Said plainly, because the author has earned it:** this is no longer a text
with defects scattered through it. It is a text with one under-written clause,
one unswept document and a dozen sentences. The next revision can be the one
that passes.

*Reviewer's note on method: the guard was executed at baseline before any
mutation, so a pass could not be mistaken for a guard that does not run; the
proposed second caller was written into a copy of the tree and run against the
current guard, against a two-pair clause (2) implemented from ADR-0055's own
words, and against five adversarial variants including a cast, then compiled
with `-Wall -Wextra -Werror`; the phase walk was measured for all four held
phases, for all sixteen two-axis held combinations and for a held-direction
release, with `JOY0DAT` decoded through Table 8-3 at every intermediate state,
against `build_verify/libaminds_machine.a` rather than argued from the source;
the anti-windup cap was simulated at three CPIs and three velocities under both
placements of the clamp; `git diff` established that ADR-0055 A1 is unchanged
rather than assuming it from its revision number; every node reading was checked
against R0418's ratified disposition text, the corpus itself not being in this
repository; and every number was recomputed from the project's own constants.*
