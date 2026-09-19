# R0471 — Gate 2 Architecture Review, attempt 5: ADR-0034 Amendment A1 revision 5, paired with ADR-0055 Amendment A1 revision 1

**Subject, as one decision in two documents:**
`docs/adr/0034-keyboard-serial-input-and-external-input-offload.md:569-851`
(`## Amendment A1 … revision 5`, PROPOSED 2026-09-18) and
`docs/adr/0055-disk-sense-lines-no-drive.md:387-536`
(`## Amendment A1`, PROPOSED 2026-09-18).

**Verdict: FAIL.** Four blocking findings, nine conditions. **All four of
attempt 4's blocking findings are addressed in substance and all ten of its
conditions are applied** — the design is endorsed for the fifth time and must
not be redesigned. What fails is again the text, and the pattern attempt 4
named has held: **three of the four blocking findings below were created by
revision 5's own repairs**, and the fourth is a gap neither amendment has ever
considered, which this ratification would freeze shut.

**Authority.** This is a recommendation, not a gate-pass. A1 amends two
ratified ADRs and a frozen cross-codebase artefact, so the decision is
Francesco's under Manifest §6.3 and Roadmap Sec 3. Gate 2 cannot approve it
forward.

**Model and effort, read rather than assumed (§7.2).** This review ran on
**Opus 5** (`claude-opus-5`), this Gate's frontmatter default
(`.claude/agents/gate-architecture-review.md`, `model: opus`). The Machine
Timing design-phase override in `CLAUDE.md` is CLOSED (2026-08-24), so the
ordinary Gate Model Policy applies; **no Fable invocation was attempted for
this Gate and no fallback was observed, so none is recorded** (rule 14).
Settings actually opened, both of them: the repository's
`.claude/settings.json` carries a `permissions` block and **no model key and
no `effortLevel`**; the user's `~/.claude/settings.json` carries
`"model": "claude-fable-5-1[1m]"` and a `permissions` block, and **also no
`effortLevel`**. A subagent's frontmatter `model:` takes precedence over the
session's model, which is why this Gate ran on Opus rather than on the
session-level Fable — stated because attempt 4 read only the repository file
and the user file's model key is a fact the audit trail should carry.
"Effort Max" is **not configured** in either file and this review does not
claim it.

**Blind-review discipline, and what it turned up.** Every quotation was
re-read from the file it comes from at the line given; every number was
recomputed from the primary node text, the R0418 Gate 0 dispositions or the
project's own constants; and every load-bearing claim about a guard, a seam or
an arithmetic rule was **executed**. Nine experiments were run:

1. both structural guards at baseline (`check_disk_sense_structure.sh` rc=0,
   four clauses PASS; `check_input_integration.sh` rc=0, ten PASS);
2. `am_chipset_fire_pins` written into a copy of the tree **exactly as
   ADR-0055 A1.1 specifies it**, against the **current** guard;
3. the same, against a **rewritten two-pair clause (2)** implemented from
   ADR-0055 A1.2(1)'s own words;
4. four adversarial variants against that rewritten clause — the disk
   derivation passing `0xC0u`, the fire entry passing `0x3Cu`, the
   three-argument forwarding shape, and a third caller;
5. a `-Wall -Wextra -Werror -std=c17` compile of the proposed body;
6. a harness compiled against `build_verify/libaminds_machine.a` driving the
   **shipped** `am_chipset_joy_pins` through `am_chipset_reset` for all four
   held phases, comparing direct re-presentation against an upward and a
   downward phase walk;
7. a second harness doing the same for a **two-axis** held diagonal, reading
   `JOY0DAT` through `am_chipset_custom_read` at every intermediate state;
8. a simulation of A1.2(12)'s anti-windup cap at three CPIs and three
   velocities, under both plausible orderings of the clamp;
9. `check_input_integration.sh` run against a tree carrying the pointing
   model's init, poll and tick exactly where A1.2(15) puts them.

**Three of the four blocking findings exist only because claims were executed
rather than read.**

---

## 1. What is genuinely new

Unchanged from attempts 2-4, restated because Gate 2 owes it:

1. **A second Ordered Input Event family behind one link.** Since R0419 the
   offload has had exactly one — `{MAKE, BREAK, RESET, STATUS}`, all keyboard,
   all terminating in one model owning one CIA-A seam. A1 adds a family
   terminating in a *different* model owning *different* seams in a
   *different* component, sharing one frame, one SEQ counter and one recovery
   rule.
2. **The first real caller of ADR-0033's three controller-port seams.**
   Re-verified this attempt: `am_chipset_pot_target` (`am_chipset.c:3597`),
   `am_chipset_pot_pins` (`:3627`) and `am_chipset_joy_pins` (`:3639`) have no
   caller in `src/` or `include/` outside their own definitions; their only
   users are `tests/machine/test_ports.c`. A1 is the release that fires
   ADR-0033 D3's and D9's triggers.
3. **The first amendment to a frozen, two-codebase wire contract**, spelled in
   five places — `include/aminds/am_packet.h` plus four Markdown copies, the
   three frozen `specs/` ones verified **md5-identical** (`b189bdcc…`) to
   `docs/adr/packet_contract_rp2040_pi.md`.
4. **A second named caller admitted to a deliberately fenced CIA-A seam**
   (ADR-0055 D5), a fence whose own stated reason names this release.

**No new CPU state and no new bus participant.** A1.2(7) now states this
itself (attempt 4's C-8): the pointing model sits outside `am_machine_t`, as
`g_kbd_model` does. Verified — `g_kbd_model` is a file static of
`src/hal/rpi4/main.c`, not a member of `g_machine` — so the whole-struct
`machine_state_equal` memcmps are unaffected and determinism and
reproducibility are untouched by construction.

**Milestone scope, checked.** Roadmap v1.5 §8's milestone table names
**Platform Input** (*"Make the reconstructed machine driveable, and fed"*) as
the active milestone; its §*What it is NOT starting from zero* names this exact
gap — *"`am_chipset_joy_pins` and `am_chipset_pot_pins` as its seams. **Their
only callers are tests.**"* `PLATFORM_INPUT_MILESTONE_STATE.md` carries R0471
as open and R0472 as registered-not-opened under it. R0471 and R0472 are inside
scope. Nothing strays.

---

## 2. Question 1 — attempt 4's four blocking findings and ten conditions

### The four blocking repairs — **all four land in substance; three carry a new defect out with them**

| attempt-4 finding | revision 5 | verdict |
|---|---|---|
| **B-1** the two documents spelled the second caller as two different functions, one unimplementable | ADR-0055 A1.1 now fixes the signature and the composed-local body **once**; ADR-0034 A1 carries no signature at all | **LANDED AND CORRECT, ESTABLISHED BY EXECUTION.** Grep of the whole of A1 (`0034:569-851`) returns exactly one mention of `am_chipset_fire_pins` outside the cadence prose, argument-free, in the routing table. The specified body **passes** the two-pair guard; the three-argument forwarding shape **fails** it. See §5 |
| **B-2** "the version nibble exists to make the mismatch detectable" was false | `0034:634-648` now reads *"MIXED VERSIONS ARE UNDETECTABLE BY CONSTRUCTION"*, with the mechanism traced | **LANDED and correct** against `am_input_bridge.c:163-166`, `:179-192`, `:68-73`, `:115-136`. **Two of its three instructions are unapplied** — see C-6 |
| **B-3** the one normative edit to the frozen header was stated nowhere | `0034:619-630` restores the bound and both decode rules | **LANDED, AND THE RESTORED SENTENCE CARRIES A NEW FALSE CLAIM.** See B-3 |
| **B-4** the saturation residual had no anti-windup bound and no stated width | `0034:723-735` states `int32_t`, a cap, and discard-beyond | **LANDED IN INTENT; THE CAP'S ARITHMETIC IS WRONG BY 200×.** See B-2 |

### The ten conditions — **all ten applied**

| condition | where | verdict |
|---|---|---|
| **C-1** distinguish the stepping surface from the two level surfaces | `0034:694-706` | **applied, and the distinction is correct.** The *repair* it proposes is the problem — see B-1 |
| **C-2** two routing rows not specific enough to implement | `0034:650-667` | **applied and CORRECT IN EVERY ROW.** Verified against R0418's own dispositions and ADR-0033 D1 — see §8 |
| **C-3** four writes is the floor, not the count | `0034:686-692` | **applied**, and stated in a unit the seam does not have — see C-2 |
| **C-4** `pot_pin`'s idle-high is CC-32, a convention | `0034:675-678` | **applied and exact**, quoting ADR-0033 D1 row 7's own words |
| **C-5** restore the init-placement constraint | `0034:748-754` | **applied, and its guard claim is TRUE — tested.** See §6 |
| **C-6** link budget for both devices | `0034:778-782` | **applied and recomputed correct** (21.70 %) |
| **C-7** D5's second stale citation | `0055:494-516` | **applied, and extended from one citation to four, all four verified exact.** See §7 |
| **C-8** state that the model sits outside `am_machine_t` | `0034:668-671` | **applied and correct** |
| **C-9** name what carries a pointing sample on the RP2040 side | `0034:833-836` | **applied** — `am_packetizer_send` verified TYPE-agnostic, 28 lines |
| **C-10** node0183 is the stronger witness for PA6/PA7 polarity | `0034:654` | **applied** — the routing table now quotes *"A 0 here indicates the switch is closed"* |

**Fourteen of fourteen claimed repairs land.** The findings below are narrower
than attempt 4's in scope and sharper in consequence: two of them would ship
arithmetic and an acceptance criterion that cannot be satisfied.

---

## 3. Question 2 — did any repair introduce a new defect?

**Yes. Three, and all three are in the repairs attempt 4 pressed hardest on.**
Each was found by executing the claim, not by reading it.

**Pressed specifically, as instructed:**

- **The phase-walk-from-idle after a machine reset** (`0034:700-706`) —
  **the diagnosis is right and the remedy does not work as specified.**
  Measured across all four held phases: the walk's entire benefit is one of
  four cases; its direction is unstated and one of the two directions is wrong
  in every case; and the acceptance criterion written for it is unsatisfiable
  by any implementation. **B-1.**
- **The anti-windup cap that discards beyond four reports** (`0034:729-731`) —
  **the decision is right and the expression is wrong by a factor of 200.**
  As written it caps the mouse at 1.25 in/s against a design point of 32 in/s.
  **B-2.**
- **The restored frozen-header edit** (`0034:619-624`) — **restored, with a
  false scope claim attached**: *"That is this amendment's only edit to the
  frozen header"* cannot be true of an amendment that adds five enumerators to
  that header's enum. **B-3.**
- **The completed routing table** (`0034:650-667`) — **correct in every row**,
  verified independently against the corpus dispositions and the seam's own
  argument order. One citation is one word short (C-5). No defect.
- **The single-signature arrangement** (ADR-0055 A1.1 states it, ADR-0034 only
  names it) — **correct, and it works.** Executed in a tree copy against a
  guard rewritten from ADR-0055's own words: the specified body passes, and
  every forbidden combination fails. **This is the best repair in the
  revision.** See §5.

---

## 4. Blocking findings

### B-1 — The phase walk's acceptance criterion cannot be satisfied by any implementation, its direction is unstated and wrong one way in every case, and it fabricates pin states the device never presented

`docs/adr/0034-…:700-706`:

> **but a HELD direction re-presented after a reset decodes p = 1 against
> q = 0 and injects a count.** So: **after any machine reset the model
> re-establishes the joystick pins by walking the phase from idle to the held
> state**, one distinct state at a time, rather than presenting the held state
> directly.

and acceptance item 8 (`0034:798-799`):

> **a held joystick direction re-established by walking the phase, with
> `joy_cnt` showing no injected count**.

The diagnosis is correct and is attempt 4's C-1 properly understood.
`am_chipset_reset` zeroes `joy_cnt` and sets `joy_pins = 0xFF`
(`am_chipset.c:799-803`), desynchronising the chipset's stored phase from the
model's. The remedy has three defects, all measured against the shipped seam.

**(a) "no injected count" is unsatisfiable, because ADR-0033's own invariant
forbids it.** D1 and D3 make `joy_cnt[i] & 3` *be* the live pin phase — the
header says so at `am_chipset.h:2302-2309`, and the seam's own comment at
`am_chipset.c:3665-3668` calls it an invariant that "holds after every one of
them, for every input, at every instant". So once the pins are back at a held
phase `p`, the counter **must** read ≡ `p` (mod 4). A held forward leaves
`joy_cnt = 1` however it is reached. The criterion that can be met, and the one
the clause evidently means, is **no change in the UPPER SIX BITS** — the
guest-visible accumulated motion. As written, Gate 3 owes a test that must fail.

**(b) The walk's benefit is one case in four, and the clause does not say so.**
Compiled against `build_verify/libaminds_machine.a`, driving the shipped seam
through a real `am_chipset_reset`, held phase by held phase (upper six bits in
brackets):

```
held phase        direct re-present    walk UPWARD      walk DOWNWARD
p=0 idle            0   [ 0]             0   [ 0]        252  [63]   <-- injected
p=1 forward         1   [ 0]             1   [ 0]        253  [63]   <-- injected
p=2 fwd+left        2   [ 0]             2   [ 0]        254  [63]   <-- injected
p=3 left          255   [63] <--       3   [ 0]          255  [63]   <-- injected
```

For `p = 0, 1, 2` direct re-presentation already leaves the upper six bits at
zero — for `p = 2` because CC-35's own `d == 2` branch writes
`(joy_cnt & 0xFC) | p` (`am_chipset.c:3696`), which from a zeroed counter is
exactly `p`. **The single case the walk repairs is `p = 3`**, the phase a lone
`VQ`/`HQ` pull produces — *left* on the Y pair, *right* on the X pair.

**(c) The direction is unstated, and the shorter walk is the wrong one.**
"Walking the phase from idle to the held state, one distinct state at a time"
does not say which way round the four-phase cycle. Downward is the *shorter*
route to `p = 3` (one step, `0 → 3`) and it injects **−1 count in every case**,
including from idle. An implementer has no basis in the amendment to choose,
and the acceptance test as written would not distinguish them for `p = 1` or
`p = 2`.

**(d) The walk asserts device states that never occurred, and the amendment
does not justify it.** Second harness, a held forward+right stick (Y at
`p = 1`, X at `p = 3`), re-established after a reset by an upward walk, with
`JOY0DAT` decoded through Table 8-3 at every step:

```
held fwd+right      JOY0DAT=01FF   fwd=1 back=0 left=0 right=1
after chipset reset JOY0DAT=0000   fwd=0 back=0 left=0 right=0
walk call 1         JOY0DAT=0101   fwd=1 back=1 left=0 right=0
walk call 2         JOY0DAT=0102   fwd=1 back=1 left=0 right=1
walk call 3         JOY0DAT=0103   fwd=1 back=0 left=0 right=1   (target)
```

Two of the three intermediate states decode as **forward and back
simultaneously** — a state a four-switch stick cannot be in. ADR-0033 D3's
contract is *"the caller must present each DISTINCT pin state once"*
(`am_chipset.h:3715-3717`) — each distinct pin state **of the device**. These
are not device states; they are states the model invents to move a counter. That
may well be the right trade, and it is the same category as CC-35's own
"hardware cannot see a simultaneous change" reasoning — but under §7.2 it needs
to be argued rather than implied, and under §7.5 the amendment records **no
alternative at all** for this rule, where every other decision in A1 carries
its rejected options. At least two exist and are cheap to state: re-present
directly and classify the `p = 3` artefact (−1 count, 0.005 inch, bounded,
deterministic) as a disclosed divergence with an owner and a trigger; or present
directly and then correct the upper six bits through the existing `JOYTEST`
path, which ADR-0033 D3 says writes bits 7-2 and leaves the phase alone.

**(e) One sentence is missing that answers the mid-walk question outright.**
The walk is safe from a guest's view only because it runs to completion inside
one field hook, with no guest instruction between its calls — `ks_field`
(`main.c:1583-1588`) runs between fields, and the same is true of A1.3's
128-call displacement expansion. The amendment never states that atomicity,
and it is the whole answer to "what does a guest reading `JOYxDAT` mid-walk
see". It is also the premise A1.5's *batched-expansion convention* row already
depends on.

**What must change.** Restate the rule with (i) the direction fixed —
**monotonically increasing**, which the measurement shows is the only one that
leaves the upper six bits untouched; (ii) the acceptance criterion corrected to
**"no change in the upper six bits of `joy_cnt`"**, since the low two bits are
the phase and must move; (iii) one sentence recording that the intermediate
phases are model-generated and not device states, with the alternative
considered and why it was rejected (§7.5); and (iv) one sentence that the walk
and the displacement expansion are atomic within the field hook. If the walk is
kept only for `p = 3`, say that too — a three-line rule whose effect is one
case in four should say which case.

### B-2 — The anti-windup cap is wrong by a factor of 200, and as written it limits the mouse to 1.25 in/s

`docs/adr/0034-…:723-735`:

> `acc += delta * 200; out = clamp(acc / cpi, -127, +127); acc -= out * cpi` …
> So **`acc` is `int32_t` and is clamped to ±4 × 127 × cpi/200 (four reports'
> worth); counts beyond that are DISCARDED, not queued.** Motion is delayed by
> at most four reports (≈32 ms) …

**The decision is right** and it is the correct disposal of attempt 4's B-4:
above node010A's ceiling the guest's own reading model saturates, so capping
rather than retaining is the fidelity-preserving answer, exactly as attempt 4
argued. **The expression is dimensionally wrong.**

The clause's own first line makes `acc`'s unit **Amiga counts × cpi**:
`delta` is host device counts, `delta × 200 / cpi` is Amiga counts, and
`out = acc / cpi` is what the clause delivers. One report's maximum deliverable
payload is 127 Amiga counts, which in `acc`'s units is **127 × cpi**. Four
reports' worth is therefore **4 × 127 × cpi**. The clause writes
**4 × 127 × cpi / 200** — one two-hundredth of it, and a value that is the same
number of Amiga counts at every CPI:

```
cpi= 400   stated cap = 4*127*cpi/200 =    1016 acc-units =   2.54 Amiga counts
cpi=1000   stated cap                 =    2540 acc-units =   2.54 Amiga counts
cpi=1600   stated cap                 =    4064 acc-units =   2.54 Amiga counts
           four reports' worth (4*127*cpi)      =  508.00 Amiga counts
```

The expression is the correct one for an accumulator held in **host counts**;
it is wrong for the accumulator the clause itself defines two lines above.

**Both readings of where the clamp sits are defeated, which is a second,
independent gap.** The clause does not say whether the cap is applied to `acc`
before `out` is computed or to the residual after `out * cpi` is subtracted.
Simulated at three CPIs and three velocities against the clause's own 8 ms
floor:

- **clamp before `out`** — `out ≤ clamp(cap/cpi) = 2` counts per report at
  every CPI, a **ceiling of 1.25 in/s**. The PAL design point is 32 in/s
  (A1.3's own figure), so the mouse would move at one twenty-fifth of the speed
  the amendment designs for, at every velocity, not only above the cap;
- **clamp the residual** — the ceiling disappears, but the retained backlog is
  2.54 counts, which drains in **one** report, not four. The clause's own
  *"delayed by at most four reports (≈32 ms)"* is then false by 4×, and
  *"four reports' worth"* describes nothing in the formula.

Only `cap = 4 × 127 × cpi` makes the clause internally consistent: simulated,
it yields a post-flick tail of **3 reports ≈ 24 ms** at 100 in/s and at
200 in/s, at all three CPIs — within the 32 ms the clause claims — and a tail
of **0** at the 32 in/s design point, where the clause correctly says the cap is
never reached.

Every other number in the clause recomputes correctly: 125 × 127 = **15,875**
counts/s = **79.375 in/s**; the excess at 100 in/s is **4,125**/s and at
200 in/s is **24,125**/s; four reports at the 8 ms floor is **32 ms**.

**What must change.** Write the cap as **±4 × 127 × cpi** and say **where the
clamp sits** — clamping the residual after `acc -= out * cpi` is the form that
preserves the sub-count fraction B-c existed to fix while bounding the delay by
construction. State the overflow behaviour of the `int32_t` at the cap (with the
cap in place it cannot be reached: 4 × 127 × 1600 = 812,800, well inside
`int32_t`, and saying so is what makes the width choice non-magic under §7.2).

### B-3 — "this amendment's only edit to the frozen header" is false, and the amendment's five-copy disposition reaches only one of the contract document's two type-set spellings

`docs/adr/0034-…:619-624`, the sentence restored to repair attempt 4's B-3:

> **`am_pkt_valid`'s upper bound becomes `AM_PKT_PTR_STATUS`** — `f[2] >=
> AM_PKT_MAKE && f[2] <= AM_PKT_PTR_STATUS` in `include/aminds/am_packet.h`,
> the normative spelling. That is this amendment's **only** edit to the frozen
> header.

The restoration itself is right and closes attempt 4's B-3 properly. The last
sentence is false, and falsifiably so from the header it names.
`AM_PKT_PTR_STATUS` does not exist. The five type names and values of A1.2(2)
can only be added to the enum at `am_packet.h:22-23` —

```c
enum { AM_PKT_MAKE = 0x01, AM_PKT_BREAK = 0x02,
       AM_PKT_RESET = 0x03, AM_PKT_STATUS = 0x04 };
```

— the same frozen header, four lines above the bound that references them. So
the amendment makes **two** edits to it: five enumerators and one bound. The
acceptance set repeats the omission: item 1 says *"`am_packet.h` named
normative and its bound raised"* and never mentions the enum.

This matters for the reason attempt 4 gave for B-3 and not for pedantry. §11.1
ranks the contract above the tests; the Gate 3 addendum will edit a frozen,
host-tested artefact shared verbatim with a separately-shipping codebase, and
**the sentence authorising that edit must describe the edit**. An addendum that
adds five enumerators under an amendment stating it edits only the bound is
applying an unauthorised change to a frozen surface.

**The same clause's blast radius is under-swept.** A1.1 correctly counts five
spellings of the codec and correctly leaves the three frozen `specs/` copies
byte-identical under §10.1/§36.2 (verified md5-identical). But the live
companion document spells the type set **twice**, and the acceptance set
annotates only one of them:

- `docs/adr/packet_contract_rp2040_pi.md:36` — §2's packet table:
  *"`TYPE` | `0x01`=MAKE, `0x02`=BREAK, `0x03`=RESET, `0x04`=STATUS. (`0x00`
  is never a valid type, so an all-zero frame is rejected.)"*
- `:98-102` — §6's reference codec, the block acceptance item 1 names.

§3 (*Semantics*) then maps every TYPE to an `am_kbd_*` call, which is the
statement A1.2(7) supersedes by routing five types to a different model.
Annotating §6 alone leaves the live document asserting a complete type set that
this amendment has superseded — the *"two sources of truth for one value"*
failure `am_kbd_state.h:26-27` records the project already paying for once.

**What must change.** Two sentences: the frozen header's edit is **the five
enumerators and the bound** (and acceptance item 1 says so), and the contract
document's **§2 table and §3 semantics** are annotated with §6, the three frozen
`specs/` copies remaining byte-identical as already specified.

### B-4 — The switch device has no attach or detach signal, and this ratification forecloses adding one

A1.2(1) opens D8's scope to *"pointing and switch devices"*. A1.2(2) then fixes
**five** types, of which exactly one — `AM_PKT_PTR_STATUS` (`0x09`,
*"`0x00` detached, `0x01` attached"*) — carries attach/detach, and it is named,
scoped and acceptance-tested for the **pointing** device only (acceptance item
6: *"`PTR_STATUS` detach releases a held button"*). `AM_PKT_SW_STATE` carries
switch levels and nothing else.

So when an R0472 joystick is unplugged with a direction held or a fire button
pressed, **nothing in the contract tells the model**. The three recovery paths
A1 provides do not reach it:

- A1.2(11)'s gap rule fires on a **SEQ gap**, and an unplug produces no gap —
  the RP2040 simply stops sending `SW_STATE`;
- A1.2(10)'s unpopulated-port rule is about a port **configured** empty at bind
  time (A1.2(14)'s two constants), not about a device that leaves;
- A1.2(13)'s unconditional 8 ms floor is *"while a device is attached"*, so its
  cessation is the only evidence of detach — and A1 states no timeout rule, no
  owner and no trigger for one.

The result is exactly the hazard the keyboard's STATUS exists to prevent, in the
contract's own words (`packet_contract_rp2040_pi.md:49-50`): *"Detach recovery
is what keeps the Amiga from latching a phantom key when the USB keyboard is
unplugged."* It is also attempt 1's own B-4 — *"A pointing device has no detach
event, so unplugging it strands its buttons"* — solved for the mouse by adding
`PTR_STATUS` and left open for the device A1.2(1) added to the scope in the same
revision.

**It is foreclosed, not merely omitted.** Acceptance item 3 pins *"`TYPE = 0x0A`
rejected and counted"*, so a sixth type would need a second amendment to the
same frozen header, shipped to both codebases. And
`PLATFORM_INPUT_MILESTONE_STATE.md`'s R0472 row states the opposite of the
position this leaves it in: *"It consumes ADR-0034 Amendment A1 unchanged and
adds no packet type of its own: `AM_PKT_SW_STATE` already carries the four
direction switches and two buttons."* That is true of the switches and false of
the device's presence.

Three repairs are available and all are cheap; the amendment need only choose
one and say so:

1. a sixth type `AM_PKT_SW_STATUS = 0x0A` with the bound raised to it (and
   acceptance item 3 re-pointed at `0x0B`);
2. `PTR_STATUS` generalised to carry a device class in its ARG's free bits —
   the encoding written down, since A1.2(4)'s own reserved-bit rule makes free
   bits usable by a future sender;
3. the deferral recorded explicitly with an owner and a trigger, plus the
   statement of what R0472 must do meanwhile — and then the milestone
   register's R0472 row corrected, because it currently promises a consumption
   that is not available.

**What must change.** Decide it in A1.2, and if it is deferred, register it with
an owner and a trigger under §16.3's requirement that every interaction between
components be traceable. The type space is being frozen by this ratification;
this is the last cheap moment.

---

## 5. Question 5 — is `am_chipset_fire_pins` sufficient to pass the guard once clause (2) becomes the two-pair form?

**Yes. Written into a copy of the tree and run, exactly as instructed. This is
the repair that works, and it works completely.**

**Baseline first**, so a pass could not be mistaken for a guard that does not
run: `check_disk_sense_structure.sh` rc=0 on `main` today, four clauses PASS.

**Against the CURRENT guard**, with ADR-0055 A1.1's body appended to
`am_chipset.c` verbatim:

```
[FAIL] am_cia_port_a_input_bits: 2 reference(s)
       referenced from src/machine/am_chipset.c in am_chipset_fire_pins() -
           not am_chipset_disk_sense
       mask argument is '0xC0u', not the literal 0x3Cu
```

Both independent filters fire, which is precisely what ADR-0055 A1.2(1)'s
*"What the guard does today, read rather than assumed"* paragraph says they
would — and that paragraph, which attempt 4 credited, is confirmed correct a
second time.

**Against a clause (2) rewritten to the two-pair form from ADR-0055 A1.2(1)'s
own words** (an admitted set of `{(am_chipset_disk_sense, 0x3Cu),
(am_chipset_fire_pins, 0xC0u)}`, pairing enforced, any third reference
rejected, casts still rejected, fail-closed parsing preserved):

```
V1  the ADR-0055 A1.1 body, verbatim                            [PASS]  <-- required
V2  am_chipset_disk_sense passing 0xC0u                         [FAIL]  <-- A1.3 rejects "outright"
V3  am_chipset_fire_pins passing 0x3Cu                          [FAIL]
V4  am_chipset_fire_pins(chipset, mask, value) forwarding mask  [FAIL]  <-- revision 4's shape
V5  a third caller, am_chipset_rogue_pins, with a valid mask    [FAIL]
```

And the body **type-checks**: `cc -I include -c -std=c17 -Wall -Wextra -Werror`
on the amended `am_chipset.c`, rc=0.

Four further properties verified rather than assumed:

- **The composed local is load-bearing and correctly reasoned.** The guard
  parses a call's arguments *"from its own line with no nested parentheses"*
  and fails closed otherwise (`check_disk_sense_structure.sh:54-59`). ADR-0055
  A1.1's body composes `value = (uint8_t)(value & 0xC0u);` on its own line, so
  the call line carries no nested parenthesis. This is the same discipline
  `am_chipset_disk_sense` documents in its own comment (`am_chipset.c:3427-3432`).
- **`0xC0u` is free.** Verified: zero occurrences in `am_cia.c`,
  `am_chipset.c` or `am_cia.h`. `am_chipset_fire_pins` collides with nothing in
  `src/`, `include/`, `tests/` or `firmware/`.
- **A1.2(3)'s `single_tu_link_stubs.c` reasoning is right**, re-checked against
  all three artefacts. Both frozen harnesses `#include "am_chipset.c"`
  (`test_collision_lut.c:32`, `test_denise_hoists.c:80`) and link
  `tests/machine/single_tu_link_stubs.c` (`CMakeLists.txt:1107-1108`,
  `:1116-1117`); `am_cia_port_a_input_bits` is **already stubbed there**
  (`:44-53`, trapping). A second caller *inside* `am_chipset.c` therefore adds
  no new cross-module reference, and the two frozen harnesses stay
  byte-identical under §36.2.
- **The pairing generalises past the case that prompted it**, as V3 and V5
  show.

**One asymmetry, non-blocking, worth a sentence (C-1).** Clause (3) bounds
`am_chipset_disk_sense` to exactly one call site; the amendment adds no
equivalent clause for `am_chipset_fire_pins`, so under the amended guard it may
be called from anywhere in `src/`. That is defensible — the disk derivation's
one-site rule exists because it must run immediately before a PRA read (D3),
and the fire pins carry no such obligation — but D5's idiom is a counted set,
and an admitted member with no site rule should say that it has none, and why.

---

## 6. Question 3's companion — is A1.2(15)'s guard claim true?

**Tested, and true.** A1.2(15) states that `check_input_integration.sh`
clause (1) requires `am_kbd_bind` to follow `am_kbd_model_init` immediately, so
the pointing model's init goes after `kbd_input_init`, and that *"clause (2)
reads three line numbers for three named calls and asserts only their order, so
an appended poll and tick pass it."*

Run against a tree carrying the pointing model's init, bind and driver install
appended to `ks_on_start` after `kbd_input_init(&g_kbd_model)`, and
`ptr_input_poll()` / `am_ptr_model_tick()` appended to `ks_field` after
`am_kbd_model_tick`:

```
rc=0 — all ten clauses PASS, including
  [PASS] nothing sits between the init and the bind
  [PASS] ks_field: the governor first and complete, then the poll, then the tick
  [PASS] exactly one run call passes ks_field (the Kickstart stage)
```

Clause (1)'s adjacency test reads the statement immediately after the init
(`:78-85`) and clause (2) compares three greps' line numbers (`:89-99`), so
both are satisfied. The withdrawal recorded in A1.2(15)'s closing parenthesis —
*"An earlier revision claimed otherwise; that claim was false and is
withdrawn"* — is correct, and the Release Document (`:41-50`) carries the same
correction. **No guard changes.** Attempt 4's C-5 is fully discharged.

One narrowing, non-blocking: *"so the pointing model's init goes after
`kbd_input_init`"* is sufficient but not necessary — clause (1) would also pass
with the init between the bind and `kbd_input_init`. Stating the sufficient
form is the conservative choice and is fine; the "so" makes it sound derived
when it is chosen.

---

## 7. Question 6 — every number recomputed independently

From `include/aminds/am_timing.h`, `main.c:1146`, the R0418 Gate 0 dispositions
and the primary node text — not from the ADR:

| claim | recomputation | verdict |
|---|---|---|
| PAL field period 19 967 µs | `AM_KS_FIELD_US 19967u`, `main.c:1146`, derivation in its comment | ✓ |
| 50.08 fields/s | 10⁶ / 19 967 = **50.0826** | ✓ |
| PAL 32.05 in/s | (128/200) / 0.019967 = **32.0529** | ✓ |
| 6,411 transitions/s per axis | 32.0529 × 200 = **6 410.58** | ✓ |
| **exactly 128 per axis per field** | 6 410.58 / 50.0826 = **128.000** | ✓ |
| NTSC `.017 sec` → 7,529 | (128/200)/0.017 = 37.65 in/s × 200 = **7 529.4** | ✓ |
| 7,600 conservative on PAL | 7 600 > 7 529 > 6 411 | ✓ |
| four re-assertion writes/field ≈ 200/s | 4 × 50.0826 = **200.33** | ✓ |
| gap bound ≈ 28 ms | 19.967 + 8 = **27.967** | ✓ |
| link 11,520 B/s | 115 200 / 10 (8N1) | ✓ |
| mouse alone 1,875 B/s, 16.3 % | 3 × 125 × 5 = 1 875; /11 520 = **16.28 %** | ✓ |
| both devices ~2,500 B/s, 21.7 % | 4 × 125 × 5 = 2 500; /11 520 = **21.70 %** | ✓ |
| (E) 76,000 B/s, over by 6.6× | 7 600 × 2 × 5 = 76 000; /11 520 = **6.597** | ✓ |
| 125 × 127 = 15,875 ≈ 79.4 in/s | 15 875 / 200 = **79.375** | ✓ |
| excess 4,125/s at 100 in/s | 20 000 − 15 875 = **4 125** | ✓ |
| excess 24,125/s at 200 in/s | 40 000 − 15 875 = **24 125** | ✓ |
| four reports ≈ 32 ms | 4 × 8 = **32** | ✓ |
| 200 pulses per inch | node0181, via R0418's disposition: *"200 counts/inch"* | ✓ |
| **cap = ±4 × 127 × cpi/200** | **wrong by 200× — see B-2** | ✗ |
| **~12,800 `joy_pins` calls/s, "64× apart"** | **a transition count presented as a call count — see C-2** | ✗ |

**Eighteen of twenty recompute correctly.** The two that do not are B-2 and
C-2, and both are new in revision 5.

---

## 8. Question 7 — is the routing table complete and correct?

**Correct in every row, against node00FF, node017D, node0183 and the code.**
This is the best-improved part of the revision and attempt 4's C-2 is fully
discharged.

The corpus is not in this repository, so every node reading was checked against
the ratified disposition text in
`releases/R0418_Ports_Potentiometers/docs/research_ports_ground_truth.md`,
which is the authorised record for them:

| row | checked against | verdict |
|---|---|---|
| `PTR_BTN` bit0 / `SW_STATE` bit4 → pin 6 → PA6 (port 0) / PA7 (port 1), active low | R0418 `:119` node00FF: *"6 FIRE/button1"*; `:137` node0183: *"fire buttons → CIAAPRA"*, quoted in A1 as *"A 0 here indicates the switch is closed"*; R0471 Gate 0 §3's five-witness ruling (bit 6 = /FIR0 = port 0) | ✓ correct |
| `PTR_BTN` bit1 (right) / `SW_STATE` bit5 (button 2) → pin 9 → POT Y → `pot_pin` index **1** / **3** | R0418 `:119` node00FF: *"9 POTY/button2"*; `:131` node017D Table 8-1; `:136` node0182: *"button 2 (right) → pin 9"*; ADR-0033 D1 `i = port*2 + axis`, axis 1 = Y → 1 and 3 | ✓ correct — and this is attempt 4's C-2, exactly repaired |
| `PTR_BTN` bit2 (middle) → pin 5 → POT X → index **0** / **2** | node00FF *"5 POTX/button3"*; node0182 *"button 3 (middle) → pin 5"*; D1's own worked example *"i=0 → DATLX bit 8 = port 1 pin 5 = middle mouse button"* | ✓ correct |
| `SW_STATE` bit0 forward → pin 1 → **V** → the `y` argument | node00FF *"1 FORWARD/V"*; `am_chipset_joy_pins(c, port, x, xq, y, yq)` maps `base+2` = Y (`am_chipset.c:3657-3661`) | ✓ correct |
| bit1 back → pin 2 → **H** → `x` | node00FF *"2 BACK/H"*; `base+0` = X | ✓ correct |
| bit2 left → pin 3 → **VQ** → `yq` | node00FF *"3 LEFT/VQ"*; `base+3` = YQ | ✓ correct |
| bit3 right → pin 4 → **HQ** → `xq` | node00FF *"4 RIGHT/HQ"*; `base+1` = XQ | ✓ correct |

The polarity column is right on all three surfaces, and the `pot_pin` quotation
is exact (`am_chipset.h:2300-2301`: *"the EXTERNAL drive on each pot pin
(0 = pulling low / pressed)"*). The empty-port posture of A1.2(10) is correct on
all three surfaces against `am_chipset.c:794-803` and `am_cia.c:39`, with
`pot_pin`'s leg now correctly labelled CC-32 (C-4 applied).

**CC-35's acceptance** is on ADR-0033 D3's own two ratified reasons and is
correct; verified against node0183's Table 8-3 (bits 1, 9, 1⊕0, 9⊕8 — the low
two bits only, exact either way).

Two small gaps, both non-blocking: the table's heading claims completeness while
`PTR_DX`/`PTR_DY` have no row (revision 4 had one; they are covered in A1.3, so
this is a cross-reference, not a hole), and pin 6's source is not cited where
the other six pins are (C-5).

---

## 9. Conditions (non-blocking; all must be applied before ratification)

- **C-1 — The second caller is admitted with no call-site clause, where the
  first has one.** Verified by execution: under the two-pair form nothing
  bounds where `am_chipset_fire_pins` may be called from, while clause (3)
  bounds `am_chipset_disk_sense` to `am_memory.c`'s `timed_byte_read`. The
  asymmetry is correct on the merits and unstated. One sentence in ADR-0055
  A1.2 saying the fire entry carries no site rule, and why (no
  before-the-read obligation). (§5.)
- **C-2 — "128 `joy_pins` calls per axis per field … ~12,800/s" is a unit the
  seam does not have.** `am_chipset_joy_pins(c, port, x, xq, y, yq)` is
  **per port** and steps both axes in one call (`am_chipset.c:3670-3699`), so
  a diagonally-moving mouse needs at most **128 calls per port per field =
  6,411 calls/s**, carrying **12,822 transitions/s**. The 12,800 figure is the
  transition count; the "64× apart" comparison sets re-assertion *writes*
  against *transitions*, and the call ratio is **32×**. Performance is a
  non-issue either way (ADR-0033 D6: no bus cycle, no slot), but this is the
  one figure in revision 5 that does not survive recomputation. (§7.)
- **C-3 — A1.2(16)'s coherence paragraph is wrong in both its trigger and its
  remedy, and the decision it hands over carries no consequence.** Two
  separate defects in three lines. (i) *"after `am_chipset_reset` the two
  views are incoherent until the next POTGO"* — reset leaves
  `pot_pin = 0x0F` **and** `pot_open = 0x0F` (`am_chipset.c:794`, `:798`),
  which are coherent, and ADR-0033 D1 row 3 says they are chosen to be;
  incoherence arises whenever the model drives a pot pin low while `pot_open`
  still marks the channel open, reset or no reset. And a POTGO write **cannot**
  restore coherence: `pot_open` is written only by `am_chipset_pot_target`
  (`:3597-3646`) and by init/reset, and ADR-0033 D2's write handler *"does
  nothing else"*. (ii) A1 *"leans to ENFORCING"* without saying what enforcing
  costs — a **fourth** seam call per button per field
  (`am_chipset_pot_target` with `AM_CHIPSET_POT_OPEN` or a crossing count),
  which changes A1.2(9)'s "four re-assertion writes", A1.2(10)'s unpopulated-port
  rule and acceptance item 9. Francesco is asked to settle this at A1.6(2)
  without being told what either branch changes. Restate the incoherence
  correctly and give each branch its consequence.
- **C-4 — The bridge→pointing-model path is required normatively and never
  named.** A1.2(11) makes normative statements about what the bridge does to
  the pointing device's state on a SEQ gap, and A1.2(7) says the model is
  *"selected by TYPE"* — but `am_input_bridge_t`'s two sinks are
  `am_kbd_event_t`-typed (`am_input_bridge.h:33-34`, `:51-53`) and `held[16]` /
  `present` are keyboard state, which is what the Release Document itself calls
  *"keyboard-typed in every field"*. Alternative (D) correctly rejects widening
  `am_kbd_event_t`, and nothing says what replaces it. The shape is fixed by
  D2 and the spelling is Gate 1's, but §16.3 requires the coupling be explicit
  in the decision that creates it. One sentence: a third sink, a second
  bridge, or a typed pointing event.
- **C-5 — Two citation gaps in otherwise exact work.** (i) `am_chipset.c:3664-3680`
  is cited for *"`p = joy_phase()`, `q`, `d`, then ++/−−/CC-35"*; the range
  carries `p` (`:3672`), `q` (`:3673`), `d` (`:3674`), `++` (`:3677`) and `−−`
  (`:3679`) but stops at the `else if (d == 2u)` head — **CC-35's assignment is
  at `:3696`**. Give `:3665-3699`. (ii) The routing table's pin column gives
  *"pin 6"* for the fire button while the sentence beneath sources node00FF for
  pins 1, 2, 3, 4, 5 and 9 only; node00FF does carry it (*"6 FIRE/button1"*),
  so the citation is one word short of the value it supports.
- **C-6 — Attempt 4's B-2 is two-thirds applied.** It asked for three things:
  delete the false version-nibble clause (**done, and well**); say which of two
  follows — either `ks_on_status`'s existing `kbd_bad_frame` / `kbd_seq_gaps`
  counters (`check_input_integration.sh:152-162`) are **the declared detection
  mechanism**, or detection is deferred with an owner **and a trigger**; and put
  the question of whether a v2 bump should be spent after all in **A1.6**, as a
  §6.3 call. A1.5's row names an owner and **no trigger and no mechanism**, and
  A1.6's four items contain no v2 question. Every other residual in A1.5 carries
  a trigger; this one should too.
- **C-7 — Acceptance item 8's criterion must change with B-1.** As written
  (*"`joy_cnt` showing no injected count"*) it is unsatisfiable; as it must read
  (*"no change in the upper six bits"*) it is exactly right and is the property
  that matters. Listed separately from B-1 because it is the acceptance set's
  line and Gate 3 is what consumes it.
- **C-8 — State that the walk and the displacement expansion are atomic within
  the field hook.** `ks_field` (`main.c:1583-1588`) runs between fields, so no
  guest instruction interleaves with a 128-call expansion or a three-call walk —
  which is what makes the intermediate phases unobservable, and the premise
  A1.5's batched-expansion row already rests on. Unstated in both documents.
- **C-9 — The R0472 row in `PLATFORM_INPUT_MILESTONE_STATE.md` must move with
  B-4.** It states R0472 *"consumes ADR-0034 Amendment A1 unchanged and adds no
  packet type of its own"*. Whichever way B-4 is resolved, that sentence is
  either wrong or needs the detach answer written into it.

---

## 10. Architectural boundaries touched

| Boundary | Touched? | How |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes, correctly | The HAL produces ordered events; the model mutates the machine. A sibling model rather than a driver that pokes seams — ADR-0034 D2's invariant, honoured literally in the shipped keyboard path (`kbd_input.c` calls no `am_cia_*` or `am_chipset_*` seam). No layer is bypassed. |
| **§14.3 No Leakage** | Yes — correctly resolved | Amiga counts at 200/inch with the CPI conversion on the RP2040 keeps the host device's resolution out of the machine model. B-2 is the remaining edge in the *arithmetic*, not in the placement: as written, the host device's CPI silently sets a 1.25 in/s ceiling in the emulated machine, which is precisely the leak §14.3 names. |
| **§14.4 HAL Boundaries** | Yes | *"Input acquisition"* is a named HAL responsibility (§14.4); the new family sits behind the same interface shape with no new HAL surface. C-4 is the one unnamed seam inside it. |
| **§15.6 State Ownership** | **Satisfied for two surfaces; the third is now argued but under-specified** | A1.2(8)'s ownership argument is correct for `pot_pin` (the model is the source, the field is the sink) and for PA6/PA7. A1.2(9) now correctly states that `joy_cnt` is *not* such a sink — the chipset owns it and the seam advances it — which is attempt 4's C-1 properly understood. B-1 is about the remedy, not the ownership analysis. |
| **§16.2 Component Isolation** | Improved | One model over both ports replaces two mutually-clobbering instances; `am_chipset_pot_pins`'s whole-register write (`am_chipset.c:3627-3637`) makes that the only correct resolution, and alternative (F) is rightly rejected under §6.5. |
| **§16.3 No Hidden Coupling** | Partly repaired; two exposures registered, two created | Repaired: five spellings with one named normative, the three frozen `specs/` copies left byte-identical, and the caller/signature divergence of attempt 4's B-1 closed by a single-statement rule that **executes correctly**. Created and unregistered: the switch device's absent presence signal (B-4), and the bridge→model path (C-4). |
| **§16.4 Component Communication** | Touched, registered not decided | Two families share one SEQ stream and one boundary; ordering between them is named as carried into Gate 1 (`0034:839-840`). Acceptable at Gate 2 — but §16.4's *"event generation, event consumption, ordering rules"* is exactly what B-4 leaves undefined for one of the two devices. |

---

## 11. Question 4 and §7.3 priority-order assessment

**Does discarding counts above the cap violate Historical Fidelity, or is
delay-then-discard the right trade? It is the right trade, and the amendment's
reasoning for it is sound.** node010A's own derivation bounds the *guest's
reading model*, not the device: above 128 counts per field the 8-bit counter has
wrapped and the guest cannot interpret the motion at all. Retaining counts
beyond that point delivers, as a lagging tail, motion the guest could never have
read — which is *less* faithful than dropping it, because a real mouse moved
that fast produces a wrapped counter and not a pointer that keeps coasting after
the hand has stopped. Delay-then-discard is the correct ordering: the sub-count
residual is preserved (slow motion is not lost, which is B-c's fix), a bounded
backlog absorbs bursts, and everything beyond the guest's own interpretive
ceiling is dropped. **The decision is right; only the arithmetic is wrong
(B-2).**

- **Historical Fidelity** — **closer again, and not yet satisfied.** Attempt
  4's two fidelity defects are genuinely closed in intent: the unbounded
  post-flick tail is capped (B-2 is its arithmetic, not its principle) and the
  reset artefact on the motion surface is named and addressed (B-1 is its
  remedy, not its diagnosis). What remains guest-observable and without a
  documented reason: the 1.25 in/s ceiling B-2's expression would ship, the
  `p = 3` reset artefact B-1's walk does not reliably remove, and a stranded
  joystick button after an unplug (B-4).
- **Architectural Correctness** — **the shape is right and must not be
  redesigned.** Option (A) over (B) and (C); five types inside the frozen v1
  frame with `am_packetizer.c` untouched; expansion inside the model; a sibling
  model outside `am_machine_t`; one model over both ports; two disjoint literal
  masks bound pairwise by a guard that now demonstrably enforces the pairing.
  The defects are in the contract and documentation layer, where this project's
  amendments characteristically end up.
- **Maintainability** — helped by the restored normative rules, the honest
  five-copy disposition and the four swept citations. Hurt by B-3's false scope
  claim, which is the kind of sentence a later reader would act on.
- **Reproducibility** — unaffected and now stated (C-8 applied). The transport
  carries no timing, the model is deterministic and host-testable, and the
  ten-item acceptance set is the right shape — in particular item 10's mutation
  discipline. B-1's item 8 is the one criterion that cannot pass.
- **Performance** — a non-constraint, correctly computed at 21.7 % of the link
  with both devices and a few thousand seam calls per second against a machine
  running 15,734 scan lines per second. C-2 asks only that the total be stated
  in the seam's own unit.
- **Development Convenience** — correctly subordinated. v2 declined with
  reasons and kept in reserve; (F) rejected on §6.5; (G) withdrawn rather than
  retained on a false premise.

---

## 12. Does this need a new ADR? (§7.5)

**No — and that remains a conclusion, not a default.** §7.5 requires a record
carrying problem, alternatives, chosen solution, technical consequences and
future implications, understandable independently of its author. This change
*extends the scope of an existing Decision* (D8) and *amends one property of
another* (D4) on a surface ADR-0034 owns end to end; ADR-0034's own *Future
Implications* pre-names this exact route — *"USB mouse/joystick offload is
wanted (extend the packet type set and the bridge)"* (`0034:486-489`) — and
ADR-0056's own Amendment A1 (`0056:750`, RATIFIED 2026-09-11) establishes the
in-release amendment procedure A1 cites accurately. A separate ADR would split
one wire contract across two records.

**Two amendments rather than one remains correct.** ADR-0055 A1 amends a
different ratified Decision, owned by a different release, whose guard encodes
it; §5's experiments show the guard genuinely blocks the path, so the amendment
is necessary rather than ceremonial. Folding it into ADR-0034 would hide a §6.3
change to R0452's baseline inside an amendment about a wire format.

**One §7.5 gap inside the amendment, not a case for a new ADR.** §7.5 asks for
*considered alternatives*, and every decision in A1 carries them — except the
phase walk, which is a new normative rule with no recorded alternative and no
recorded consequence. That is part of B-1's repair, not a reason to restructure
the record.

---

## 13. Does anything send the release backward?

**No. Everything is a correction inside the two amendments.**

- **Gate 0 is sound**, for the fifth time. Its Family A sweep is complete with
  per-node dispositions, its Family B conflict (node010C's prose against its own
  Figure E-1) is resolved on five witnesses with the rejected reading recorded,
  and its withdrawn claims are registered rather than quietly fixed. This review
  re-derived every routing row from R0418's ratified disposition text and found
  the Gate 0 record's readings accurate in every particular. Nothing needs new
  research.
- **Gate 1 need not reopen.** B-1 through B-4 and C-1 through C-9 are all
  statements the amendments must carry; none is specification work, and none
  changes what R0471 builds. B-4 is the closest call — it changes the *type
  set*, which is contract content and therefore the amendment's — but even
  there the repair is one line in A1.2(2) plus one in the acceptance set.
- **The Release Document is correct** and needs no further repair; its
  three-attempt history is now two attempts stale, which is housekeeping at
  freeze, not a Gate 2 finding.

---

## 14. What revision 5 gets right, recorded so revision 6 does not lose it

Everything the four prior reviews endorsed survives and must not be touched:
option (A) over (B) and (C); five types inside the frozen v1 frame with
`am_packetizer.c` untouched; expansion inside the model; a sibling model outside
`am_machine_t`; one model over both ports; the fifth TYPE rather than the ARG
overload; the CPI residual accumulator with the clamp feeding back; the
unconditional report floor; the per-field re-assertion of all three surfaces;
the empty-port reset posture on all three surfaces; the family-independent gap
rule with its cost to the keyboard registered rather than asserted away; CC-35
accepted on the ratified reasoning; the light pen and paddles registered as
future `pot_pin` claimants; R0472 registered as a release; and the frozen
`specs/` copies left byte-identical under §10.1/§36.2.

**New in revision 5 and genuinely good, all four verified by execution:**

1. **The single-signature arrangement.** ADR-0055 A1.1 states the signature and
   the composed-local body once; ADR-0034 carries none. The specified body
   passes a two-pair guard written from ADR-0055's own words, type-checks
   clean, and the three-argument shape that caused attempt 4's B-1 fails. This
   is the correct resolution of the hardest finding of the series.
2. **The mixed-version paragraph**, which replaces a false claim with a traced
   mechanism and gets the trace right at every step of
   `am_input_bridge.c`.
3. **The routing table**, correct in all seven rows against the corpus
   dispositions, the index convention and the seam's argument order — the
   mis-statement class this release's own Gate 0 nearly shipped, closed.
4. **The four swept citations in ADR-0055 A1.2(4)**, all four verified exact:
   `CMakeLists.txt:3315`, the two-argument
   `am_chipset_disk_sense(am_chipset_t *, uint8_t)` at `am_chipset.h:3592` /
   `am_chipset.c:3415`, the composed local `value = sel0 ? (uint8_t)0x3Cu :
   sense_bits;` at `:3433`, the call site at `am_memory.c:599-600` and the
   RESET path at `am_machine.c:504`. A sweep that finds three of its own
   defects after a reviewer finds one is the pinned blast-radius rule working.

---

## Gate 2 verdict — recommendation to Francesco

**FAIL.** The design is right, is endorsed for the fifth time, and should not be
redesigned; all fourteen claimed repairs land, and the hardest finding of the
series — two documents spelling one function two ways — is closed and
demonstrated closed by running the guard. The text is not yet ratifiable,
because as written it would put into two ratified ADRs and a frozen
two-codebase contract:

1. **a phase-walk rule whose acceptance criterion no implementation can
   satisfy**, whose direction is unstated and wrong one way in every case,
   whose benefit is one case in four, and which fabricates device states
   without the justification §7.2 requires or the alternatives §7.5 asks for —
   all four established by driving the shipped seam through a real
   `am_chipset_reset` (B-1);
2. **an anti-windup cap wrong by a factor of 200**, which under one reading
   limits the emulated mouse to 1.25 in/s against a 32 in/s design point and
   under the other contradicts its own "four reports" by 4× — the repair that
   correctly stopped motion being *lost* now mis-states what stops it being
   *delayed* (B-2);
3. **a restored frozen-header clause that mis-states its own scope** — five
   enumerators must be added to the same enum, and the contract document's §2
   type table and §3 semantics are left stating a superseded set (B-3);
4. **a switch device with no attach or detach signal**, in an amendment that
   opens scope to switch devices and pins `0x0A` as invalid in the same breath,
   leaving R0472 unable to release a stranded joystick button and unable to add
   a type without a second amendment (B-4).

**Three of the four were created by revision 5's own repairs** (B-1 from C-1,
B-2 from B-4, B-3 from B-3) and **the fourth has been open, unnoticed, since
A1.2(1) first said "pointing and switch devices"** — which is the question this
review was asked to press hardest. The pattern is now stable enough to name for
revision 6: **revisions 2-3 added wrong text, revision 4 deleted right text, and
revision 5 wrote right decisions in wrong arithmetic.** The three blocking
repairs above are each two or three sentences; none of them changes a decision.

**To re-attempt Gate 2, revision 6 must:** resolve B-1 through B-4 and apply
C-1 through C-9. Nothing returns to Gate 0; nothing returns to Gate 1; the
Release Document needs no repair beyond its attempt history at freeze. The
re-attempt should be blind again, per this project's standing rule for
new-architecture ADRs.

*Reviewer's note on method: both guards were executed at baseline before any
mutation, so a pass could not be mistaken for a guard that does not run; the
proposed second caller was written into a copy of the tree and run against the
current guard, against a two-pair clause (2) implemented from ADR-0055's own
words, and against four adversarial variants, then compiled with `-Wall
-Wextra -Werror`; the phase walk was measured for all four held phases and for
a two-axis diagonal with `JOY0DAT` decoded at every intermediate state, against
`build_verify/libaminds_machine.a` rather than argued from the source; the
anti-windup cap was simulated at three CPIs and three velocities under both
orderings of the clamp; the `check_input_integration.sh` claim was tested by
writing the pointing model's calls where A1.2(15) puts them; every node reading
was checked against R0418's ratified disposition text, the corpus itself not
being in this repository; and every number was recomputed from the project's own
constants.*
