# R0471 — Gate 2 Architecture Review, attempt 3: ADR-0034 Amendment A1 revision 3, paired with ADR-0055 Amendment A1

**Subject, as one decision in two documents:**
`docs/adr/0034-keyboard-serial-input-and-external-input-offload.md:569-893`
(`## Amendment A1 … revision 3`, PROPOSED 2026-09-18) and
`docs/adr/0055-disk-sense-lines-no-drive.md:387-475`
(`## Amendment A1`, PROPOSED 2026-09-18).

**Verdict: FAIL.** Six blocking findings, twelve conditions. **Fifteen of the
eighteen claimed repairs land**, and the direction is endorsed for the third
time. What fails is not the design. Three of the six blocking findings are
**new defects created by revision 3's own repairs** — the question this
review was asked to press — one is a repair that landed in the ADR and was
never swept out of the artefact §11.1 ranks above specifications, one is a
one-sentence looseness that would let the amended guard permit exactly what
ADR-0055 D5 exists to forbid, and one is a carried-over consequence that
attempt 2 named and revision 3 did not answer.

**Authority.** This is a recommendation, not a gate-pass. A1 amends two
ratified ADRs and a frozen cross-codebase artefact, so the decision is
Francesco's under Manifest §6.3 and Roadmap Sec 3. Gate 2 cannot approve it
forward.

**Model and effort, read rather than assumed (§7.2).** This review ran on
**Opus 5** (`claude-opus-5`), this Gate's frontmatter default. The Machine
Timing design-phase override in `CLAUDE.md` is CLOSED (2026-08-24), so the
ordinary Gate Model Policy applies; no Fable invocation was attempted for
this Gate and **no fallback was observed, so none is recorded** (rule 14).
Settings actually opened, not recalled: the repository's
`.claude/settings.json` carries a `permissions` block and **no model key and
no `effortLevel`**; the user-level `~/.claude/settings.json` carries
`"model": "claude-fable-5-1[1m]"`, a `permissions` block, and **no
`effortLevel`**. "Effort Max" is therefore **not configured in either file**
and this review does not claim it.

**Blind-review discipline.** Every quotation was re-read from the file it
comes from at the line given; every number was recomputed from the primary
node text or the project's own constants rather than from the ADR; and where
a claim about a guard or a decoder is load-bearing it was **executed**. Four
experiments were run: the two guards at baseline, two mutations of
`main.c`, one mutation of `am_chipset.c` adding the proposed second caller,
and a compiled harness driving the shipped `am_input_bridge.c` with a
revision-3 packet type.

---

## 1. What is genuinely new

Unchanged from attempt 2 and restated because Gate 2 owes it:

1. **A second Ordered Input Event family behind one link.** Since R0419 the
   offload has had exactly one — `{MAKE, BREAK, RESET, STATUS}`, all
   keyboard, all terminating in one model owning one CIA-A seam. A1 adds a
   family terminating in a *different* model owning *different* seams in a
   *different* component, sharing one frame, one SEQ counter and one
   recovery rule.
2. **The first real caller of ADR-0033's three controller-port seams.**
   Verified again: `am_chipset_pot_target`, `am_chipset_pot_pins` and
   `am_chipset_joy_pins` have no caller anywhere in `src/` or `include/`
   outside their own definitions (`src/machine/am_chipset.c:3597`, `:3627`,
   `:3639`); their only users are `tests/machine/test_ports.c` (23 call
   sites). A1 is the release that fires ADR-0033 D3's and D9's triggers.
3. **The first amendment to a frozen, two-codebase wire contract.**
4. **A second named caller admitted to a deliberately fenced CIA-A seam**
   (ADR-0055 D5), a fence whose own stated reason names this release.

**No new CPU state and no new bus participant.** The pointing model sits
outside `am_machine_t` and outside the per-CCK catch-up loop, exactly as
`am_kbd_model` does, so the fourteen `machine_state_equal` whole-struct
memcmps are unaffected. Determinism and reproducibility are untouched by
construction; stated once and not revisited.

**Milestone scope, checked.** Roadmap v1.5's **Platform Input** section names
mouse and joystick explicitly (*"R0418 shipped the machine side … Their only
callers are tests"*), so R0471 and R0472 are inside the currently active
milestone. Nothing here strays.

---

## 2. Question 1 — the six blocking findings and twelve conditions, one by one

### The six blocking repairs

| attempt-2 finding | revision 3 | verdict |
|---|---|---|
| **B-a** the false claim about `check_input_integration.sh` | withdrawn at `0034:583-601`, and the correct constraint (clause (1)) substituted | **LANDED in the ADR, and correct — but the blast radius was not swept. See B-1.** |
| **B-b** the non-backward-safe `STATUS` overload | replaced by a fifth TYPE, `AM_PKT_PTR_STATUS = 0x09`, `am_pkt_valid`'s bound raised to it (`0034:663-676`) | **LANDED, and it is the right choice — but its safety claim is materially incomplete. See B-5.** |
| **B-c** the CPI conversion with no residual | `acc += delta*200; out = acc/cpi; acc -= out*cpi` (`0034:761-768`) | **LANDED, placement and arithmetic correct; incomplete where it meets the saturation rule. See C-6.** |
| **B-d** no saturation rule, no normative report rate | saturate at ±127; *"at least 100 samples per second whenever the device is moving"* (`0034:770-776`) | **LANDED for saturation; the rate's condition creates a new hole. See B-4.** |
| **B-e** the gap rule's cost to the keyboard | stated, registered with owner and trigger, per-family SEQ deferred not dismissed (`0034:750-759`) | **LANDED and correct.** |
| **B-f** the unstated write cadence | *"the model presents the full pin state of both ports on every sample it receives, not only on change"* (`0034:714-716`) | **LANDED as a rule, and the rule is right — but its bound is wrong (B-3), its §15.6 argument mis-identifies the owner (C-2), and it makes an unstated value normative (B-6).** |

**B-a's repair, verified by execution rather than accepted.** Three runs
against copies of the tree:

| experiment | result |
|---|---|
| baseline, `main` unmodified | `rc=0`, all ten clauses PASS |
| **A:** `ptr_input_poll();` + `am_ptr_model_tick(&g_ptr_model, AM_KS_FIELD_US);` appended to `ks_field` | **`rc=0`, all ten PASS** |
| **B:** `am_ptr_model_init(&g_ptr_model);` between `am_kbd_model_init` and `am_kbd_bind` | **`rc=1`** — *"am_kbd_bind does not immediately follow am_kbd_model_init"* |

So revision 3's retraction is **true**, and its replacement statement — that
clause (1) is the real constraint and the pointing model's init goes after
`kbd_input_init` — is **exactly right**. The withdrawal is the best thing in
this revision, and the paragraph at `0034:583-601` is a model of how to
retract. That is why B-1 below is about where the withdrawal did *not* reach,
not about the withdrawal itself.

### The twelve conditions

| condition | revision 3 | verdict |
|---|---|---|
| **C-1** name the second caller | `am_chipset_button_input` named in ADR-0055 A1.1's table, with the escape clause that a better name is written back into D5 at ratification | **applied**; the name and shape are questionable, see C-1 below |
| **C-2** how the port is selected | *"The port is selected by TYPE … The wire carries no port or device index"*, two constants, one per device (`0034:700-710`) | **applied and correct** |
| **C-3** light pen and paddles as future claimants | registered, `0034:871-873` | **applied** |
| **C-4** worst-case time a button can be wrong | *"~8 ms at 125 Hz"* | **applied and WRONG. See B-3.** |
| **C-5** the five under-specified encodings | reserved bits (`0034:661-662`), no `0x7F` mask on the new types (`0034:678-684`), polarity (`0034:686-690`), the bit→seam table (`0034:692-699`) | **applied; one surface's polarity missing (C-7), one "via" inconsistent (C-1)** |
| **C-6** decide CC-35 | accepted explicitly, and the false sentence corrected (`0034:800-806`) | **applied and correct**; the reason can be stronger, C-11 |
| **C-7** re-specify what Gate 4 measures | *"the field hook's sustained cadence under load and the input-to-guest latency"* (`0034:828-830`) | **applied and correct** |
| **C-8** which video standard | PAL derived from the project's own constants, NTSC named as node010A's (`0034:791-797`) | **applied; the derived figure is right and then not used, C-4 below** |
| **C-9** alternative (E)'s budget | 6.6×, `0034:843-846` | **applied and recomputed correct** |
| **C-10** declare the PA6/PA7 staleness convention | registered with owner and trigger (`0034:862-865`) | **applied; the stated staleness is wrong, B-3** |
| **C-11** two over-statements | both softened (`0034:608-613`, `:620-626`) | **applied and correct** |
| **C-12** register R0472 | **verified**: `PLATFORM_INPUT_MILESTONE_STATE.md:162` is a genuine release row with objective, owner, §28.3 reasoning and inherited hazards | **applied.** The §16.4 ordering item and the `am_hid_mount` device-class item are registered with owners at `0034:876-880` rather than decided — acceptable at Gate 2 |

---

## 3. Question 2 — did any repair introduce a new defect?

**Yes. Three, and all three are in the repairs the review pressed hardest on.**
They are B-3, B-4 and B-6 below. In summary:

- The **write cadence** (B-f's repair) is stated in units of *samples the
  model receives*, but the model receives samples in **bursts at the field
  hook**, ~50 Hz, which A1.3's own first paragraph establishes. Every bound
  A1.2(8) and A1.2(9) derive from "one sample" is therefore wrong (B-3).
- The **report-rate floor** (B-d's repair) is conditioned on *"whenever the
  device is moving"*, while the three hazards A1.2(8) closes all require
  samples to keep arriving when nothing changes. A stationary device with a
  held button, after a RESET or a SEQ gap, is released and never restored
  (B-4).
- The **whole-register cadence** (B-f's repair) turns a latent question into
  a normative one: what the model writes for a port with no device. R0471
  *is* that configuration (mouse only, joystick port empty), and the value is
  guest-observable on all three surfaces (B-6).

The **fifth packet type** (B-b's repair) introduces no new defect and is
strictly better than the overload it replaces; what it leaves is an
overstated claim about what "rejected safely" means (B-5). The **CPI
residual** (B-c's repair) introduces no new defect on its own; it is
unspecified only where it meets the saturation rule (C-6).

---

## 4. Question 3 — is the cadence argument a sufficient answer to §15.6?

**The rule is right. The argument is the wrong argument, and it concedes a
violation that does not exist.**

Read at the source: ADR-0033 D1 row 7 and `include/aminds/am_chipset.h:2300`
define `pot_pin` as *"bits 3-0 = the **EXTERNAL device's** drive on each pot
pin"*. The authoritative owner of *what the external device drives* is the
external device — which, in this architecture, is the pointing model. The
chipset field is the **sink**, the model is the **source**. That is not
D9.4's shape at all: there, `am_cia_t` genuinely owned the receiver's bit
phase and the keyboard model kept a **copy** of state it did not own, which
is why the copy could drift. Here nothing is copied. §15.6 asks for one
authoritative owner per state element, and this arrangement supplies one.

So A1.2(8)'s framing — *"the model holds a shadow of `pot_pin`, whose owner
is `am_chipset_t`"* — mis-identifies the owner, and then defends the
mis-identification with a frequency argument. **Does the cadence merely move
the drift?** No, and that is the second half of the answer: the cadence is
doing real work, but not the work A1 assigns it. The genuine hazard is not
model-side drift; it is that **three other writers exist** for these fields —
`am_chipset_init`, `am_chipset_reset` and `am_cia_init`/`am_cia_reset` — and
a guest `RESET` clobbers the sink behind the source's back
(`am_chipset.c:798`, `:803`; `am_cia.c:39`, and `am_cia_reset` at `:55-66`
which re-enters `am_cia_init`). Re-assertion on a cadence is the correct
repair for *that*, and it is the same shape ADR-0055 D3 uses for bits 2-5.
State it that way: **re-assertion of an owned value into its sink**, not a
mirror made safe by being frequent.

**And the premise of alternative (G) is false as written.** A1.2(8) says
*"the chipset exposes no reader for `pot_pin` or `joy_pins` (its only getter
of that shape is `am_chipset_serial_tx`)"*. Both halves fail against the
header. There are **eight** `const am_chipset_t *` entries
(`am_chipset.h:3140`, `:3266`, `:3544`, `:3546`, `:3698`, `:3792`, `:3825`,
`:3907`). And a public const read path to `pot_pin` already exists:
`am_chipset_custom_read(AM_CHIPSET_CUSTOM_POTGOR)` returns
`ext & (OUT ? DAT : 1)` per channel (`am_chipset.c:1036-1043`), so with OUT
clear it returns `pot_pin` **exactly** — which
`tests/machine/test_ports.c:362-366` already asserts
(`pot_pins(0x0F)` → `$5500`; `pot_pins(0x00)` → `$0000`). None of this
changes (G)'s conclusion, and (G) should still be declined: that path is not
a *faithful* reader, because a guest holding OUT=1/DAT=0 pins it to 0
regardless of the device. But the conclusion must rest on that, not on a
freeness claim the header contradicts. (C-3.)

---

## 5. Question 4 — `am_chipset_button_input`, and sequences constructed to defeat D5

**What D5 protects is preserved in substance, and one drafting looseness
defeats it in form.**

D5's purpose, in its own words, is that *"the disk derivation"* cannot reach
PA0 (OVL), PA1 (LED), PA6 or PA7 — *"not that those pins are unreachable by
anything"*. Two callers with disjoint literal masks preserve that exactly.
Verified afresh:

- Both guards **pass on `main` today** (executed: `check_disk_sense_structure.sh`
  `rc=0`, four clauses PASS; `check_input_integration.sh` `rc=0`, ten PASS),
  so "the fence works" is a live fact.
- `0xC0u` occurs **nowhere** in `am_cia.c`, `am_chipset.c` or `am_cia.h` —
  A1.1's freeness claim is true, and so is *"PA6/PA7 exist today only in
  prose"*: all four `am_cia_port_a_pin` calls in scope pass a literal bit and
  none is 6 or 7 (the guard's own clause (4) reports it).
- `am_chipset_button_input` collides with nothing in the tree.
- **A1.2(3)'s `single_tu_link_stubs.c` reasoning is correct**, re-checked
  against the file's own closing sentence: the stubs exist for symbols
  referenced *by `am_chipset.c`*, and both `am_cia_port_b_pin` and
  `am_cia_port_a_input_bits` are already stubbed there. A second entry
  *inside* `am_chipset.c` calling an already-stubbed symbol adds no new
  cross-module reference, so the two frozen harnesses stay byte-identical.
- **A1.2(4)'s stale-citation repair is correct**:
  `check_disk_sense_structure.sh` is registered at `CMakeLists.txt:3315`, and
  the cited `:58` and `:189` do carry the cast sentence and the mask
  comparison.

**Experiment C — the fence bites, and the amendment is genuinely necessary.**
The proposed second caller was written into a copy of the tree exactly as
ADR-0055 A1 describes it, and the guard run:

```
[FAIL] am_cia_port_a_input_bits: 2 reference(s) …
       referenced from src/machine/am_chipset.c in am_chipset_button_input() -
       not am_chipset_disk_sense
       src/machine/am_chipset.c: mask argument is '0xC0u', not the literal 0x3Cu
```

`rc=1`, and **only clause (2) fails** — clauses (1), (3) and (4) still pass.
So A1.1's claim that the other three legs are unchanged is true, tested
rather than argued, and the amendment reaches exactly as far as it must.

**Sequences constructed to defeat it:**

1. *Pointing model writes `0xC0u`; disk derivation runs between two button
   writes.* `am_chipset_disk_sense` composes into a local and passes the
   literal `0x3Cu` (`am_chipset.c:3415-3436`), and
   `am_cia_port_a_input_bits` is a masked read-modify-write
   (`am_cia.c:448-460`), so bits 6-7 survive. **Safe.**
2. *The OVL hazard.* Mask `0xC0u` cannot reach bit 0, which
   `am_memory.c` re-derives the overlay from. **Safe**, and
   `test_disk_sense.c` cases 6 and 7 already pin the analogous property.
3. *A guest makes PA6/PA7 outputs via DDRA.* The output latch shadows the
   input field; the model's write is inert, exactly as case 8 pins for bits
   2-5. **Safe.**
4. *A machine `RESET`.* `port_a_input → 0xFF` inside `am_cia.c`, so clause
   (1) is satisfied and the guard is silent; the buttons are released and
   heal on the cadence. Not a D5 violation. Covered by B-3/B-4 below for
   *how fast* it heals.
5. **The one that succeeds.** ADR-0055 A1.2(1) says clause (2) *"becomes a
   counted-writer-set of **two** named functions with their two literal
   masks"*. That sentence admits a **set-to-set** reading: two admitted
   functions, two admitted masks, any pairing. Under it,
   `am_chipset_disk_sense` calling with the literal `0xC0u` **passes the
   amended guard** — the disk derivation writing the fire buttons, which
   A1.3's own second alternative rejects *"outright"* as *"destroying
   precisely the property D5 exists to guarantee"*. The table at A1.1 implies
   the pairing; the normative sentence does not require it. **This is B-2.**

**Is `am_chipset_button_input` the right name and shape?** The name
over-claims and no shape is given anywhere. It handles two bits — the fire
buttons on CIA-A PA6/PA7 — while the right, middle and second buttons are
*also* buttons and reach the machine through `am_chipset_pot_pins`. Its two
sibling seams are `am_chipset_pot_pins` and `am_chipset_joy_pins`, and the
corpus's own names for these two lines are `/FIR0` and `/FIR1` (node012E's
`BFE001 pra /FIR1 /FIR0 …`). **`am_chipset_fire_pins`** matches both the
siblings and the sources, and does not promise more than it delivers.
Separately, ADR-0055 A1 names the function and ADR-0034 A1.2(6)'s routing
table names *"`am_cia_port_a_input_bits(cia, 0xC0u, …)`"* as the via — two
documents describing one call differently, which is the drift A1.1's own last
sentence says must never be allowed. (C-1.)

---

## 6. Question 5 — is accepting CC-35 for the joystick diagonal correct?

**Yes, and the ratified text already contains two better reasons than the one
A1 gives.**

A1.3's reason is that presenting the intermediates *"would assert a sample
order the sources do not state"*. True, and sufficient. Two stronger grounds
sit in ADR-0033 D3 unused:

1. **For the joystick observable the choice is invisible.** D3, verbatim:
   *"for the JOYSTICK observable the choice is invisible — Table 8-3 reads
   only the low two bits, which are exact either way, so all eight directions
   decode correctly pressed and released. Only a MOUSE moved diagonally fast
   enough to change both phases between two seam calls can see the
   difference."* Under A1 the mouse never reaches CC-35 at all, because
   `PTR_DX`/`PTR_DY` are expanded phase by phase inside the model. So CC-35's
   only remaining claimant is the case where it is unobservable.
2. **Presenting the intermediates does not escape the convention.** It would
   have to choose which pin to move first — the same unsourced order, merely
   relocated — and the intermediate states are themselves unobservable,
   because the expansion happens inside one tick with the guest not running.

Recomputed against the implementation: the delta-2 branch is
`joy_cnt[i] = (joy_cnt[i] & 0xFCu) | p` (`am_chipset.c:3690-3705`), which for
`q→p = 0→2` yields `U*4+2` and for `2→0` yields `U*4+0` — in each case the
path that does not cross the upper field, i.e. one of the two physically
realisable outcomes, as D3 states. A1.3's *"the counter moves ±2 and the sign
is the convention's"* is accurate. (C-11 asks only that the stronger reasons
be recorded, since this release is the one that fires D3's trigger.)

---

## 7. Question 6 — every number recomputed independently

From the project's own constants (`include/aminds/am_timing.h:58,115`) and
the primary node text, not from the ADR:

| claim | recomputation | verdict |
|---|---|---|
| PAL field period 19 967 µs | 70 824 / 3 546 895 = 19 966.8 µs | ✓ (`AM_KS_FIELD_US 19967u`) |
| PAL 32.1 in/s | (128/200) / 0.0199668 = **32.054** | ✓ |
| PAL 6,411 transitions/s/axis | 32.054 × 200 = **6 410.8** | ✓ |
| NTSC 7,529 | (128/200) / 0.017 × 200 = **7 529.4** | ✓ (node010A's own `.017 sec`) |
| 7,600 is conservative, not wrong | 7 600 > 7 529 > 6 411 | ✓ — ADR-0033's ratified figure uses node010A's rounded 38 in/s |
| ~152 transitions/axis/tick | 7 600 / (10⁶/19 967) = 7 600 / 50.0826 = **151.75** | arithmetic ✓, **inputs mixed — see C-4** |
| link 11,520 B/s | 115 200 / 10 | ✓ |
| 3 × 5 B × 125 Hz = 1,875 B/s = 16.3 % | 1 875 / 11 520 = **16.28 %** | ✓ |
| (E) 6.6× | 7 600 × 2 axes × 5 B = 76 000; / 11 520 = **6.597** | ✓ — C-9 correctly applied |
| one-sample button-wrong bound, ~8 ms at 125 Hz | 1/125 = 8 ms | arithmetic ✓, **premise false — see B-3** |
| ~375 whole-register writes/s | 3 × 125 = 375, but presenting **both ports** needs **four** calls — see C-5 | **undercounts** |

**C-4, and it is the more interesting half of C-8's repair.** A1.3 derives
the PAL bound correctly at 6,411/s and then, in the next sentence, computes
the per-tick figure as `7,600 / 50.08`. That divides an **NTSC-rounded** rate
by a **PAL** tick. The PAL-consistent figure is `6 410.8 / 50.0826 =
**128.0**` — exactly 128, and not by coincidence: node010A's derivation *is*
"128 counts in one field", so per field-tick the bound is 128 counts per axis
by construction. Saying it that way makes the bound self-evident and removes
the mixed-standard arithmetic. 152 is conservative, so nothing downstream
moves; the internal inconsistency is the point, because it is the same class
of defect this release's record has now withdrawn seven times.

---

## 8. Question 7 — is the bit → seam routing table correct?

**Yes on the mapping, against both the primary sources and the code. Two
gaps.**

| row | checked against | verdict |
|---|---|---|
| left / fire 1 → CIA-A PA6 (port 0), PA7 (port 1) | node0183 *"The fire buttons for ports 0 and 1 are connected to bits 6 and 7 of CIAAPRA"*; node012E `BFE001 pra /FIR1 /FIR0 /RDY /TK0 /WPRO /CHNG /LED OVL`; this release's own Gate 0 §3 five-witness ruling | ✓ |
| right (PTR_BTN bit1) → LY; middle (bit2) → LX | ADR-0033 D1's arithmetic (`DAT at 8+2i`, `OUT at 9+2i`), D1's worked example *"i=0 → DATLX bit 8 = port 1 pin 5 = middle mouse button"*, and `pot_pin_level` at `am_chipset.c:1036-1043`; node00FF's DB9 table (`5 POT X`, `9 POT Y`) | ✓ |
| SW_STATE bit5 (button 2) → pot pins | node017D Table 8-1 (pin 9 = Button 2, optional); node0183 *"Some, but not all, joysticks have a second button"* | ✓ — and this is the withdrawn joystick claim correctly carried through |
| SW_STATE bits 0-3 → the four direction pins | node00FF `1 FORWARD*(V) 2 BACK*(H) 3 LEFT*(VQ) 4 RIGHT*(HQ)`; `am_chipset_joy_pins`'s `base+0`=X, `+1`=XQ, `+2`=Y, `+3`=YQ | ✓ |
| PTR_DX/DY → the same four pins as an expanded phase sequence | ADR-0033 D3's `D1 = NOT VQ`, `D0 = V XOR VQ`, `d = (p-q)&3`, implemented at `am_chipset.c:3672-3706` | ✓ |

**Gap 1 (C-7): the polarity clause covers two of the three surfaces.**
A1.2(5) states the inversion for `pot_pin` (*"0 = pulling low / pressed"*)
and for `joy_pins` (*"an open joystick switch reads as 1"*) and is silent on
CIA-A PA6/PA7, which are equally active low — node012E writes them `/FIR1`
`/FIR0`, and this release's own Gate 0 §3 concludes *"Active low (0 =
pressed)"*. The clause exists so the inversion is not rediscovered as a
defect; leaving the third surface out defeats its own purpose.

**Gap 2 (C-1): the "via" column names the CIA entry**, not the chipset entry
ADR-0055 A1 requires. See §5.

---

## 9. Blocking findings

### B-1 — The withdrawal landed in the ADR and was never swept out of the Release Document, which §11.1 ranks above specifications

`releases/R0471_Mouse_Delivery_Path/R0471_Mouse_Delivery_Path.md:41-44`
still reads, as an obligation of the release:

> **Two guards amended, never relaxed:** `tests/check_disk_sense_structure.sh`
> … and `tests/check_input_integration.sh` (it pins `ks_field`'s body and its
> single call site, so a mouse poll added there fails a guard R0470 froze).

and `:69-74` still reads:

> An eighth was found by the session and by no reviewer:
> `check_input_integration.sh` pins `ks_field`, so any mouse poll added there
> fails a guard frozen eleven hours earlier.

**Both are the claim revision 3 withdrew as false**, and experiment A above
proves them false a second time: a mouse poll and tick appended to `ks_field`
leave all ten clauses passing. The first of the two is worse than a stale
recollection — it is a live **obligation** on this release to edit a passing
guard, which revision 3 retired precisely because doing so would damage a
working instrument against §6.5.

A full-repository sweep (`grep -rn "check_input_integration" --include=*.md`)
returns eleven hits. Nine are correct: the two review documents, R0470's own
`gate3.md` and `validation_report.md`, ADR-0034's withdrawal paragraph, and
the milestone register, whose rows 159 and 161 are *dated history entries*
corrected in place by row 163's explicit withdrawal — which is the register's
own idiom and is fine. **The two hits in the Release Document are the only
live artefact still asserting it**, and the Release Document is not a
register: §11.1 puts the *Active Release Document* second in the authority
order, above Approved Specifications, Acceptance Tests and Existing
Implementation. Under this project's standing ruling (2026-09-06, ADR-0047)
a claim an artefact does not carry is blocking, and the artefact here is one
of this repository's own scripts, which was executable and was not executed.

**What must change.** Sweep the Release Document with the same discipline the
ADR used: delete the "guard amended" obligation from item 3, leaving only
`check_disk_sense_structure.sh` (which genuinely is amended, and experiment C
proves it must be); replace the "eighth finding" paragraph with the
withdrawal; and update the document's status prose, which still says
*"Revision 2 … A second blind Gate 2 is running"* and still carries
*"Neither is implementable alone"*, the over-statement C-11 softened. The
pinned blast-radius rule is explicit that the affected artefacts are found by
sweeping, never enumerated from memory — and the sweep that produced revision
3 stopped at the ADR and the register.

### B-2 — ADR-0055 A1's amended clause does not require caller and mask to be **paired**, and the unpaired reading permits exactly what D5 forbids

`docs/adr/0055-disk-sense-lines-no-drive.md:438-441`:

> **`tests/check_disk_sense_structure.sh` clause (2)** becomes a
> counted-writer-set of **two** named functions with their two literal masks,
> still failing on any third reference and still rejecting a cast.

Two functions, two masks, **no stated pairing**. An implementer reading that
sentence — and a guard written from it — would admit
`am_chipset_disk_sense(…, 0xC0u, …)`: the disk derivation writing the fire
buttons. That is the outcome A1.3's own second alternative rejects *"outright:
it would let the **disk derivation** write the fire buttons, destroying
precisely the property D5 exists to guarantee."* The table at A1.1 pairs them
and the guard's current implementation pairs them (it tests
`rfn != "am_chipset_disk_sense" || mask != "0x3Cu"` as one conjunction,
`check_disk_sense_structure.sh:172-192`), but the **normative sentence** is
what Francesco ratifies and what D5 will carry.

**What must change.** One sentence: *"each admitted function is bound to its
own literal mask — `am_chipset_disk_sense` may pass only `0x3Cu` and the
pointing model's entry only `0xC0u`; either function passing the other's mask
is a failure."* The same pairing must be written into D5's structural clause
at ratification, not only into A1's table.

### B-3 — The one-sample bound is wrong by roughly 3.5×, because the model consumes samples in bursts at the field hook

A1.2(9): *"a button can be wrong for at most one sample period, **~8 ms at
125 Hz**"*. A1.5 restates it: the button bits *"are refreshed at the model's
cadence and are stale for up to one sample."* A1.2(8) rests its RESET-healing
claim on the same unit: *"it heals within one sample."*

A1.3's own first paragraph refutes all three: *"The input path is polled and
ticked from the **field** hook (`main.c:1585-1587`, `AM_KS_FIELD_US 19967u`,
~50 calls/s)."* Verified at the source — `ks_field` is
`gov_field_paced(ctx); kbd_input_poll(); am_kbd_model_tick(…)` at
`src/hal/rpi4/main.c:1583-1588`, and 10⁶/19 967 = **50.08 calls/s**. The
firmware may emit at 125 Hz, but the Pi does not *receive* at 125 Hz: the
UART drain runs once per field, so the packets for a field arrive as a burst
and the model presents at that instant. The worst case for a wrong button is
therefore **one field period (19.967 ms) plus up to one firmware sample
interval (8 ms) ≈ 28 ms**, not 8 ms.

This matters for three separate claims that now all quote the wrong number:
the gap rule's bound (A1.2(9)), the RESET-healing claim (A1.2(8)), and the
registered staleness convention (A1.5), which is the one Francesco is asked
to accept with an owner and a trigger. It is the same defect shape as attempt
1's B-7 — a cadence claim attached to the wrong call site — reintroduced by
the repair that was supposed to close it.

**What must change.** State the bound in the units the Pi actually works in:
one field period at the field hook's cadence, plus the firmware's sample
interval, with the arithmetic shown; and correct A1.2(8), A1.2(9) and A1.5
together so the three agree.

### B-4 — The report-rate floor is conditioned on motion, and every hazard the cadence closes needs samples that keep arriving when nothing moves

A1.2(11): *"the firmware sends at least 100 samples per second **whenever the
device is moving**."* That condition is right for the saturation argument it
was written for — ±127 only binds while counts are accumulating. It is wrong
for everything else A1 now hangs on the sample stream:

- **A1.2(8)'s RESET heal.** Kickstart executes `RESET` on the ordinary boot
  path; `am_chipset_reset` sets `pot_pin = 0x0F` and `joy_pins = 0xFF`
  (`am_chipset.c:798`, `:803`) and `am_cia_reset` re-enters `am_cia_init`,
  setting `port_a_input = 0xFF` (`am_cia.c:39`, `:55-66`). A held button on a
  **stationary** device is released and, with no sample arriving, is never
  restored.
- **A1.2(9)'s gap bound.** *"`PTR_BTN`, `SW_STATE` and the cadence of
  A1.2(8) make the next sample absolute"* — only if a next sample exists. A
  USB boot mouse reports on change; a user holding a button without moving
  produces none.
- **A1.2(8)'s §15.6 argument.** *"a shadow re-asserted in full on every
  sample cannot drift observably"* — the re-assertion stops when the reports
  stop.

So the exposure attempt 1 raised as B-3(3) — *"a lost button packet strands a
button … unbounded in time unless BTN is sent every sample, which A1 never
states"* — is still open, having survived two redrafts and now being closed
only for a device that happens to be in motion. This is a Historical Fidelity
defect under §7.3 priority 1: a guest that sees a button held when it is not,
or released when it is, with no documented reason.

**What must change.** Make the full-sample refresh **unconditional** at a
stated minimum rate — the obvious form is "the firmware emits a complete
sample (`PTR_DX`, `PTR_DY`, `PTR_BTN`, or `SW_STATE`) at not less than N Hz
whether or not the device has reported, and at least 100 Hz while it is
moving" — or state on-change-plus-periodic-refresh with the refresh interval.
The link budget has room: the current 16.3 % figure already assumes 3
packets × 125 Hz continuously.

### B-5 — "Every new type is now rejected safely by an old decoder" is true of the frame and false of the consequence, and the consequence is the keyboard

A1.2(3) justifies spending a fifth TYPE on backward safety:

> A new TYPE costs nothing and is rejected cleanly by an un-upgraded
> `am_pkt_valid`, counted as `bad_frame`. **Every new type is now rejected
> safely by an old decoder; no old type changes meaning.**

**The choice is right and must stay.** The claim is not. Traced by compiling
the shipped `src/hal/am_input_bridge.c` and feeding it a revision-3 frame:

```
1) MAKE 0x40 seq0 (key held)               -> event MAKE 0x40
2) an upgraded sender emits PTR_DX (0x05) seq1 -> bad_frame=1 seq_gaps=0
3) next keyboard packet, MAKE 0x41 seq2    -> event BREAK 0x40, event MAKE 0x41
                                           -> bad_frame=1 seq_gaps=1
```

The mechanism is in the code: `process()` is never entered for a rejected
frame, so `b->last_seq` is not advanced (`am_input_bridge.c:72-73`); the next
good packet's SEQ is therefore two ahead, the gap check fires, and
`release_all()` synthesises a BREAK for every held key. At ~375 pointing
packets per second, an un-upgraded Pi paired with an upgraded RP2040 does not
merely ignore the mouse — **it releases every held key continuously, which
makes the keyboard unusable**. Attempt 2 raised this in B-b's last paragraph
(*"plugging a mouse into a non-upgraded Pi … makes the keyboard unusable"*)
and revision 3 did not answer it.

This is not hypothetical for a contract whose own D4 says the two codebases
have *"separate provenance and versioning"*, and it is the exact failure the
version nibble exists to prevent — which A1.4(B) declines to spend.

**What must change.** Correct the claim to what is true: a new TYPE is
rejected *as a frame* and never misinterpreted, which is the property the
fifth type buys and the overload did not; and state the mixed-version
behaviour explicitly — an un-upgraded Pi counts `bad_frame`, loses SEQ
continuity, and issues a release-all per pointing packet, so the two halves
must be upgraded together. Whether that is acceptable, or whether the version
nibble should be spent after all, is a §6.3 call and belongs in A1.6 rather
than in a Gate 1 note.

### B-6 — The whole-register cadence makes the unpopulated port's presented value normative, and it is unstated — in the configuration R0471 ships

A1.2(7) gives one model *"all four pot pins and both ports"*; A1.2(8) requires
it to present *"the full pin state of **both ports** on every sample"*. R0471
ships **one** device. So on every sample the model writes values for a port
with nothing attached, on all three surfaces, and the amendment never says
what those values are.

This was latent before the cadence clause and is live after it, which is why
it is a new defect rather than an old omission: under "on change" an
unpopulated port is simply never written and keeps its reset posture; under
"present both ports every sample" the model must choose a value, and the
wrong choice is guest-observable at once. Writing 0 into `pot_pin`'s upper
bits asserts the absent device's right and middle buttons **for ever**
(POTGOR reads the pin, `am_chipset.c:1204-1224`); writing 0 into
`joy_pins`'s nibble reads as a direction held (node0183, *"An open switch
reads as '1'"*); writing 0 into PA7 asserts port 1's fire button.

The correct values are already conventions in the ratified text and cost one
sentence to name: `pot_pin` bits high (CC-32, `$0F` the "no button pressed"
posture), `joy_pins` nibble `$F` (transcribed, node0183), PA7 high (node012E,
active low). The same sentence must cover **detach and re-attach** —
attempt 2 raised hot-plug at its §3(c), it never became a numbered condition,
and revision 3 does not answer it although `AM_PKT_PTR_STATUS` now exists
precisely to signal it.

**What must change.** State, normatively, what the model presents on each of
the three surfaces for a port with no device bound, and on the detach edge;
and add it to the acceptance set beside item 6, which currently tests only
that a *held* button is released on detach.

---

## 10. Conditions (non-blocking; all must be applied before ratification)

- **C-1 — Name and shape of the second caller.** `am_chipset_button_input`
  over-claims: it carries two bits while the right, middle and second buttons
  are also buttons and travel through `am_chipset_pot_pins`. Its siblings are
  `am_chipset_pot_pins`/`am_chipset_joy_pins` and the corpus's own names are
  `/FIR0`, `/FIR1` (node012E). **`am_chipset_fire_pins`** matches both. Give
  it a signature somewhere — neither amendment states one — and reconcile
  ADR-0034 A1.2(6)'s "via" column, which names `am_cia_port_a_input_bits`
  directly, with ADR-0055 A1's requirement that the call sit inside the named
  chipset entry. (§5, §8.)
- **C-2 — Re-argue the §15.6 point from ownership, not frequency.** `pot_pin`
  is defined as *"the **EXTERNAL device's** drive"* (ADR-0033 D1 row 7,
  `am_chipset.h:2300`), so the model is the owner and the field is the sink;
  nothing is mirrored and D9.4's shape does not arise. The cadence is still
  the right rule, for the real hazard — three other writers clobber the sink
  on reset. (§4.)
- **C-3 — Repair alternative (G)'s premise.** The header carries eight
  `const am_chipset_t *` entries, not one, and
  `am_chipset_custom_read(POTGOR)` already exposes `pot_pin` exactly when OUT
  is clear (`am_chipset.c:1036-1043`, asserted at `test_ports.c:362-366`).
  Decline (G) on the right ground: that path is not *faithful*, because a
  guest holding OUT=1/DAT=0 pins it to 0. (§4.)
- **C-4 — Use the PAL bound you derived.** A1.3 computes 6,411/s for PAL and
  then divides the NTSC-rounded 7,600 by the PAL tick. The PAL-consistent
  figure is **128.0 transitions per axis per field**, which is node010A's own
  128 counts per field restated — self-evidently right and free of mixed
  standards. 152 is conservative, so nothing downstream moves. (§7.)
- **C-5 — The write count is three where it should be four.** Presenting both
  ports needs `am_chipset_pot_pins` ×1 (whole register) + `am_chipset_joy_pins`
  ×2 (it is per-port, as A1.2(7) itself says) + the port-A entry ×1. At 125
  samples/s that is ~500 writes/s, and at the real consumption cadence (B-3)
  ~200/s in bursts. Performance is a non-issue either way; the arithmetic
  should still be right. (§7.)
- **C-6 — Compose the residual with the saturation rule.** A1.2(10) and
  A1.2(11) are stated separately and never meet: when `out` is clamped from
  152 to 127, does `acc` retain the 25 counts (motion delayed but preserved)
  or lose them (motion lost)? Retaining is the fidelity-preserving answer and
  costs one clause. Also state the residual's lifetime — cleared on device
  unmount — and say explicitly that attempt 2's "clear on a SEQ gap" is **not
  implementable**, because the link is unidirectional (contract §1) and the
  RP2040 never learns of a gap. Silence there reads as an oversight rather
  than a decision. (§3.)
- **C-7 — The polarity clause omits CIA-A PA6/PA7**, which are active low
  (node012E `/FIR1 /FIR0`; this release's Gate 0 §3). Two of three surfaces
  named is how the third gets rediscovered as a defect, which is the clause's
  own stated purpose. (§8.)
- **C-8 — Two line citations copied forward from attempt 2 are wrong.**
  A1.2(8) cites *"`am_cia_reset` is `am_cia_init` … (`am_cia.c:39`,
  `:434-443`)"*. `:39` is right; `am_cia_reset` is at **`:55-66`**, and
  `:434-443` is the comment block above `am_cia_port_a_input_bits` (`:448`).
  Small, and this release's own record makes citation drift a named failure
  mode.
- **C-9 — Half-answer ADR-0033 D9's coherence question rather than handing it
  over open.** A1.6(2) asks Francesco whether the model enforces coherence
  between `pot_pin` and `pot_target`/`pot_open`. The cadence clause has
  already changed the facts: the model now rewrites `pot_pin` every sample
  and never touches `pot_open`/`pot_target`, so after any `am_chipset_reset`
  the two views are incoherent until the next POTGO. Say which way A1 leans
  and why, so his decision is a choice between stated options.
- **C-10 — The port decision is a pair, not a singleton.** A1.2(7) settles on
  *"two constants, one per device"*, but A1.6(3) and the Release Document
  still ask him for *"the controller port"*, singular. Ask for the pair:
  which device on port 0 and which on port 1.
- **C-11 — Record the two stronger reasons for accepting CC-35**, both
  already in ADR-0033 D3: for the joystick observable the choice is invisible
  (Table 8-3 reads only the low two bits), and presenting the intermediates
  would have to choose the same unsourced order while being unobservable
  anyway. This release is the one that fires D3's trigger, so its restatement
  should carry the ratified reasoning. (§6.)
- **C-12 — Carry the three registered-not-decided items into Gate 1 intact**:
  §16.4 ordering between the two families over one link, `am_hid_mount`'s
  device class against `main.c`'s *"routinely presents three"* reading of
  `CFG_TUH_HID 4` (`firmware/rp2040/include/tusb_config.h:18`,
  `am_hid_mount.h:29-31` — the two readings still disagree), and the CPI
  default. All three are properly rowed with owners at `0034:871-880`; none
  may be lost when Gate 1 opens.

---

## 11. Architectural boundaries touched

| Boundary | Touched? | How |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes, correctly | The HAL produces ordered events; the model mutates the machine. A sibling model rather than a driver that pokes seams — the shape ADR-0034 D2 requires, honoured literally in the shipped keyboard path. |
| **§14.3 No Leakage** | Yes — repaired | Amiga counts at 200/inch with the CPI conversion on the RP2040 keeps the host device's resolution out of the machine model. B-c and B-d's repairs close attempt 2's reopening; C-6 is the remaining edge. |
| **§14.4 HAL Boundaries** | Yes | "Input acquisition" is a named HAL responsibility (§14.4's list); the new family sits behind the same interface shape with no new HAL surface. |
| **§15.6 State Ownership** | **Satisfied — by a different argument than A1 gives** | See §4 and C-2: the model is the authoritative owner of the external drive; the chipset field is its sink. A1 concedes a violation that does not exist and defends it with frequency. |
| **§16.2 Component Isolation** | Improved | One model over both ports replaces two mutually-clobbering instances; `am_chipset_pot_pins`'s whole-register write (`am_chipset.c:3635`) makes that the only correct resolution, and alternative (F) is rightly rejected under §6.5. |
| **§16.3 No Hidden Coupling** | Partly repaired, one exposure registered | Repaired: five spellings with one named normative and the three frozen `specs/` copies left byte-identical (verified — all five files are md5-identical today, and §36.2 forbids touching the frozen three). Registered: B-e's SEQ coupling, with owner and trigger. Newly created and **not** registered: B-5's mixed-version release-all storm. |
| **§16.4 Component Communication** | Touched, registered not decided | Two families share one SEQ stream and one boundary; ordering between them is named as unaddressed with an owner (`0034:879-880`). Acceptable at Gate 2. |

---

## 12. §7.3 priority-order assessment

- **Historical Fidelity** — **not yet satisfied**, and by one finding rather
  than four. B-4 leaves a stationary device's button stranded after a RESET
  or a gap, with no documented reason; B-6 leaves the unpopulated port's
  presented value undefined, where the wrong choice asserts buttons for ever.
  Attempt 2's three fidelity defects (slow motion vanishing, fast motion
  reversing, buttons lost across RESET) are genuinely closed by A1.2(8),
  (10) and (11).
- **Architectural Correctness** — the shape is right and should not be
  redesigned: option (A) over (B) and (C), five types inside the frozen v1
  frame, expansion inside the model, a sibling model, one model over both
  ports, two disjoint literal masks. The remaining defects are in the
  contract and documentation layer (B-1, B-2, B-3, B-5), which is where this
  project's amendments usually end up on the third pass.
- **Maintainability** — helped by the normative spelling and the honest
  five-copy disposition; hurt by B-1, which leaves a live release document
  imposing an obligation the ADR has retired.
- **Reproducibility** — unaffected. The transport carries no timing, the
  model is deterministic and host-testable and lives outside `am_machine_t`,
  and the acceptance set (round-trip over five types, the `0x0A` bound, the
  gap rule on both families, the CPI residual over 10,000 reports, the RESET
  case, and a mutation set each of whose mutations must be verified to have
  changed the file) is the right shape.
- **Performance** — a non-constraint, correctly computed: ~16.3 % of the
  link, and a few hundred seam writes per second against a machine that runs
  15,734 scan lines per second.
- **Development Convenience** — correctly subordinated. v2 is declined for
  stated reasons and kept in reserve; (F) is rejected on §6.5; (G) is
  rejected and **recorded as the repair to reach for if the cadence argument
  fails**, which is the right way to park an alternative.

---

## 13. Does this need a new ADR? (§7.5)

**No — and that remains a conclusion, not a default.** §7.5 requires a record
carrying problem, alternatives, chosen solution, consequences and future
implications, understandable independently of its author. This change
*extends the scope of an existing Decision* (D8) and *amends one property of
another* (D4) on a surface ADR-0034 owns end to end; ADR-0034's own *Future
Implications* pre-names this exact route (*"extend the packet type set and
the bridge"*, `0034:487-489`); and ADR-0056 establishes the in-release
amendment procedure — blind Gate 2, ratification, Gate 3 addendum — which A1
cites accurately (verified at `0056:27` and `:758-761`). A separate ADR would
split one wire contract across two records, the failure mode ADR-0033 rev 3
was rejected for.

**Two amendments rather than one remains correct.** ADR-0055 A1 amends a
different ratified Decision, owned by a different release, whose guard
encodes it — and experiment C proves the guard genuinely blocks the path, so
the amendment is necessary rather than ceremonial. Folding it into ADR-0034
would hide a §6.3 change to R0452's baseline inside an amendment about a wire
format.

---

## 14. Does anything send the release backward?

**To the Release Document, not to Gate 0 and not to Gate 1.**

- **Gate 0 is sound.** Its Family A sweep is complete with per-node
  dispositions, its Family B conflict (node010C's prose against its own
  Figure E-1) is resolved on five witnesses with the rejected reading
  recorded, and its four withdrawn claims are registered rather than quietly
  fixed. Nothing in this review needs new research into Amiga hardware. The
  one remaining research question it names — which port the mouse occupies —
  is correctly recorded as blocked on a corpus that is not on this machine,
  and correctly answered as a declared convention rather than guessed.
- **Gate 1 need not reopen.** Attempt 2 sent three behavioural requirements
  back to the amendment (the conversion, the saturation rule, the cadence);
  all three are now in the amendment. What B-3, B-4 and B-6 ask for are
  corrections *inside* the amendment, not specification work.
- **The Release Document must be repaired before ratification** (B-1). Under
  §11.1 it outranks specifications and tests, and it currently contradicts
  the ADR it is supposed to carry.

---

## 15. What revision 3 gets right, recorded so revision 4 does not lose it

The direction is endorsed a third time and should survive unchanged: option
(A) over (B) and (C); five types inside the frozen v1 frame with
`am_packetizer.c` untouched (re-verified — 28 lines, forwards `out.type` and
`out.arg` without interpreting them); expansion inside the model; a sibling
model rather than a widened keyboard one; one model over both ports; two
disjoint literal masks rather than a widened one or a route around the guard;
the fifth TYPE rather than the ARG overload; the CPI residual accumulator;
saturation at ±127; the family-independent gap rule with its cost to the
keyboard stated rather than asserted away; the Gate 4 measurement
re-specified as cadence-under-load and latency rather than a rate that cannot
fail; the light pen and paddles registered as future claimants; R0472
registered as a release; and the frozen `specs/` copies left byte-identical
under §10.1/§36.2.

**Above all, the withdrawal.** The paragraph at `0034:583-601` retracts a
claim of credit the session had made for a defect that did not exist, states
plainly that the reviewer established it by running the guard where the
session had only argued, and withdraws the derived obligation with it. This
review ran the same experiments independently and confirms the withdrawal is
correct in every particular. That is the discipline working, and B-1 asks
only that the same sweep reach one more file.

---

## Gate 2 verdict — recommendation to Francesco

**FAIL.** The design is right and should not be redesigned; fifteen of the
eighteen claimed repairs land. The text is not ratifiable, because as written
it would put into two ratified ADRs and a frozen two-codebase contract: a
guard clause that **does not require caller and mask to be paired**, under
which the disk derivation could write the fire buttons — the one thing
ADR-0055 D5 exists to forbid (B-2); a **bound wrong by ~3.5×** on which three
separate normative claims and one registered convention all rest (B-3); a
**report-rate floor conditioned on motion**, leaving a stationary device's
button stranded after the RESET Kickstart executes on every boot (B-4); a
**backward-safety claim that is true of the frame and false of its
consequence**, where that consequence is a keyboard made unusable by a
mixed-version pairing (B-5); and an **unstated presented value for the
unpopulated port**, in the exact configuration R0471 ships (B-6). Alongside
them, the release's own **Release Document still carries the claim revision 3
withdrew**, as a live obligation to edit a passing guard (B-1).

Three of those six are defects that **revision 3's own repairs created** —
which is the question this review was asked to press, and the answer is that
the cadence clause, the report-rate clause and the whole-register rule each
closed a hazard and opened a smaller one.

**To re-attempt Gate 2, revision 4 must:** resolve B-1 through B-6 and apply
C-1 through C-12. Nothing returns to Gate 0; nothing returns to Gate 1. The
re-attempt should be blind again, per this project's standing rule for
new-architecture ADRs.

*Reviewer's note on method: every numeric claim was recomputed from the
primary node text or from `include/aminds/am_timing.h`; every cited file was
opened at the line given; both guards were executed at baseline before any
mutation, so a pass could not be mistaken for a guard that does not run; two
mutations of `main.c` and one of `am_chipset.c` were run against copies of
the tree; and the mixed-version claim of B-5 was established by compiling the
shipped decoder and feeding it a revision-3 packet, not by reading it.*
