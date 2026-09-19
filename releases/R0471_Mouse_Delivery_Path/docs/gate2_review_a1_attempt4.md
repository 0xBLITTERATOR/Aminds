# R0471 — Gate 2 Architecture Review, attempt 4: ADR-0034 Amendment A1 revision 4, paired with ADR-0055 Amendment A1

**Subject, as one decision in two documents:**
`docs/adr/0034-keyboard-serial-input-and-external-input-offload.md:569-863`
(`## Amendment A1 … revision 4`, PROPOSED 2026-09-18) and
`docs/adr/0055-disk-sense-lines-no-drive.md:387-498`
(`## Amendment A1`, PROPOSED 2026-09-18).

**Verdict: FAIL.** Four blocking findings, ten conditions. **All six of
attempt 3's blocking findings are genuinely repaired and all twelve of its
conditions are genuinely applied** — the substance of the design is now right,
and the direction is endorsed for the fourth time. What fails is again the
text, and in a new way: **two of the four blocking findings were created by
revision 4's own repairs, and two were created by revision 4's own
compression.** Revision 4 is materially shorter than revision 3 (297 lines
against 327 for a larger decision), and three normative rules that revision 3
stated correctly no longer appear anywhere in the amendment.

**Authority.** This is a recommendation, not a gate-pass. A1 amends two
ratified ADRs and a frozen cross-codebase artefact, so the decision is
Francesco's under Manifest §6.3 and Roadmap Sec 3. Gate 2 cannot approve it
forward.

**Model and effort, read rather than assumed (§7.2).** This review ran on
**Opus 5** (`claude-opus-5`), this Gate's frontmatter default. The Machine
Timing design-phase override in `CLAUDE.md` is CLOSED (2026-08-24), so the
ordinary Gate Model Policy applies; no Fable invocation was attempted for this
Gate and **no fallback was observed, so none is recorded** (rule 14). Settings
actually opened: the repository's `.claude/settings.json` carries a
`permissions` block and **no model key and no `effortLevel`**. "Effort Max" is
therefore **not configured** and this review does not claim it.

**Blind-review discipline, and what it turned up this time.** Every quotation
was re-read from the file it comes from at the line given; every number was
recomputed from the primary node text or the project's own constants; and
every load-bearing claim about a guard or a seam was **executed**. Six
experiments were run: both structural guards at baseline; **two candidate
signatures for the proposed second caller, written into a copy of the tree and
run against the guard**; a compiled harness driving the shipped
`am_chipset_joy_pins` through a machine reset; and a simulation of the
amendment's own residual arithmetic. Two of the four blocking findings below
exist only because the claims were executed rather than read.

---

## 1. What is genuinely new

Unchanged from attempts 2 and 3, restated because Gate 2 owes it:

1. **A second Ordered Input Event family behind one link.** Since R0419 the
   offload has had exactly one — `{MAKE, BREAK, RESET, STATUS}`, all keyboard,
   all terminating in one model owning one CIA-A seam. A1 adds a family
   terminating in a *different* model owning *different* seams in a
   *different* component, sharing one frame, one SEQ counter and one recovery
   rule.
2. **The first real caller of ADR-0033's three controller-port seams.**
   Re-verified: `am_chipset_pot_target` (`am_chipset.c:3597`),
   `am_chipset_pot_pins` (`:3627`) and `am_chipset_joy_pins` (`:3639`) have no
   caller in `src/` or `include/` outside their own definitions; their only
   users are `tests/machine/test_ports.c`. A1 is the release that fires
   ADR-0033 D3's and D9's triggers.
3. **The first amendment to a frozen, two-codebase wire contract.**
4. **A second named caller admitted to a deliberately fenced CIA-A seam**
   (ADR-0055 D5), a fence whose own stated reason names this release.

**No new CPU state and no new bus participant.** The pointing model is a
sibling of `am_kbd_model`, which lives outside `am_machine_t` (`g_kbd_model`
is a file static of `main.c`, not a member of `g_machine`), so the
whole-struct `machine_state_equal` memcmps are unaffected. Determinism and
reproducibility are untouched by construction — but see C-8: **the amendment
never states this**, and it is the property that keeps fourteen determinism
tests valid.

**Milestone scope, checked.** Roadmap v1.5 §8 lists **Platform Input**
(*"Make the reconstructed machine driveable, and fed"*) as the currently
active milestone, and `PLATFORM_INPUT_MILESTONE_STATE.md:62` carries R0471 as
an open release under it. R0471 and R0472 are inside scope. Nothing strays.

---

## 2. Question 1 — attempt 3's six blocking findings and twelve conditions

### The six blocking repairs — **all six land**

| attempt-3 finding | revision 4 | verdict |
|---|---|---|
| **B-1** the withdrawal never swept into the Release Document | `R0471_Mouse_Delivery_Path.md:41-50` now reads *"One guard amended"* with the correction inline; `:69-99` replaced with the three-attempt history; the "eighth finding" paragraph gone; the status prose updated | **LANDED and correct.** Verified by diff and by re-reading the file: the two live assertions attempt 3 named are gone, and the correction is recorded rather than silently applied |
| **B-2** the guard clause did not require caller and mask to be **paired** | `0055:438-463` now specifies **"two PAIRS, each pair binding one named function to one literal mask … and no other combination of the two"** | **LANDED and correct.** The unpaired reading is closed explicitly, and the paragraph names the exact hazard it closes |
| **B-3** the ~8 ms bound was wrong by ~3.5× | `0034:712-720` restates it as **one field plus one report interval, ≈ 19.967 + 8 ≈ 28 ms**, and A1.5's staleness row now agrees | **LANDED and recomputed correct** (§7) |
| **B-4** the report floor was conditioned on motion | `0034:742-748` makes it **unconditional**: *"at least every 8 ms while a device is attached, moving or still"* | **LANDED, and closed twice over** — A1.2(8) now also presents every field tick *"whether or not any packet arrived"*, so the hazard no longer depends on the firmware at all. This is the best repair in the revision |
| **B-5** "rejected safely" true of the frame, false of the consequence | `0034:637-646` states the stale-`last_seq` mechanism, the `release_all()` storm and the deployment constraint | **LANDED in substance — and its closing sentence is a new false claim. See B-2 below** |
| **B-6** the unpopulated port's presented value | `0034:704-710` makes it normative: `pot_pin` bits **1**, `joy_pins` nibble `0xF`, PA bit **1** | **LANDED and correct on all three surfaces** (§6) |

**B-2's repair also corrected a reviewer error, and deserves the credit.**
Attempt 3 asserted parenthetically that the guard *"already pairs them (it
tests `rfn != … || mask != …` as one conjunction)"*. Read at the source, it
does **not**: `check_disk_sense_structure.sh:172-175` tests the enclosing
function and appends to `bad`, and `:189-192` separately tests the mask and
appends to `bad` — two independent filters over one reference set. Revision 4
states this correctly (`0055:451-463`) and says so rather than inheriting the
reviewer's wording. That is the discipline working in the right direction, and
the milestone register records it as the eighth withdrawal.

### The twelve conditions — **all twelve applied**

| condition | where | verdict |
|---|---|---|
| **C-1** name and shape of the second caller | renamed `am_chipset_fire_pins` in both documents (`0055:420`, `0034:652`) | **applied on the name; the *shape* is applied wrongly and is now blocking. See B-1** |
| **C-2** re-argue §15.6 from ownership | `0034:666-678` | **applied and, for `pot_pin`, correct** (§4) |
| **C-3** repair alternative (G)'s premise | `0034:823-827`, (G) withdrawn outright | **applied and correct** — eight `const am_chipset_t *` entries verified in the header, and `test_ports.c:360-366` does assert POTGOR returning the pins |
| **C-4** use the PAL bound you derived | `0034:768-776`: **exactly 128 transitions per axis per field** | **applied and recomputed correct** (§7) |
| **C-5** the write count is four, not three | `0034:690-692`: *"four whole-register writes per field … ≈ 200 writes per second"* | **applied and arithmetically right; incomplete as a total. See C-3** |
| **C-6** compose the residual with saturation | `0034:730-740`: the clamp feeds back | **applied; correct in sign and drift, and unbounded. See B-4** |
| **C-7** polarity on CIA-A PA6/PA7 | `0034:652`, *"active low — node012E `/FIR0 /FIR1`"* | **applied** (and see C-10 for a stronger witness) |
| **C-8** the two wrong `am_cia.c` citations | `0034:696-700`: `am_cia_reset` at `:55`, `am_cia_init` at `:15`, `port_a_input = 0xFF` at `:39`, with the old citation named as wrong | **applied and verified exact** — all three line numbers are right |
| **C-9** half-answer ADR-0033 D9's coherence question | `0034:756-764`: A1 **leans to enforcing**, with the reason | **applied and correct** |
| **C-10** the port decision is a pair | `0034:750-754` and A1.6(3) | **applied** |
| **C-11** the two stronger CC-35 reasons | `0034:777-786` | **applied**, and verified against node0183's Table 8-3 |
| **C-12** carry the three registered items into Gate 1 | `0034:849-851` | **applied** |

**Eighteen of eighteen claimed repairs land.** That is the highest count of
the four attempts, and it is why the findings below are narrower than attempt
3's — none of them touches the design.

---

## 3. Question 2 — did any repair introduce a new defect?

**Yes. Four, in two distinct classes, and the classes matter because they call
for different remedies.**

**Class 1 — repairs that introduced a new claim that is false (B-1, B-2).**
Both are in the repairs attempt 3 pressed hardest on, and both were found by
*executing* the claim rather than reading it. B-1 is the repair of C-1 (name
the caller, give it a signature): the signature revision 4 supplies cannot
pass the guard the paired amendment describes, and the two documents now spell
one function two ways. B-2 is the last sentence of the repair of B-5: it
credits the version nibble with a detection capability that the shipped
decoder's own comment says is unreachable in v1.

**Class 2 — normative rules lost to compression (B-3, and part of B-4).**
Revision 4 is shorter than revision 3 while deciding more. Three rules that
revision 3 stated normatively — the new `am_pkt_valid` bound, the "do not
`0x7F`-mask the new types" rule, and the reserved-bit receipt rule — survive
only as *acceptance tests* or not at all. An acceptance test is rank 4 in
§11.1's authority order; the decision it tests is rank 2. A frozen
cross-codebase contract cannot be amended by a test.

**Pressed specifically, as instructed, and cleared:**

- **The cadence restated in fields** (`0034:680-692`) — **correct.** 10⁶/19 967
  = 50.08 fields/s, verified at `main.c:1146` and `:1583-1588`; the four-write
  count is right; the ≈200/s follows. One incompleteness, C-3.
- **The unpopulated port's reset posture** (`0034:704-710`) — **correct on all
  three surfaces**, verified against both the code and the primary sources
  (§6). One citation over-claim, C-4.
- **The unconditional report floor** (`0034:742-748`) — **correct, and now
  redundant with the field-tick rule**, which is the right way to close a
  hazard: belt and braces on two sides of the link.
- **The §15.6 re-argument from ownership** (`0034:666-678`) — **correct for
  `pot_pin` and for PA6/PA7, and silently over-generalised to the motion
  surface**, where the seam is not a sink. See §4 and C-1.
- **The residual/saturation feedback** (`0034:730-740`) — **correct in its
  arithmetic and incomplete in its bound.** See B-4.

---

## 4. Question 3 — is the ownership argument right, or does a shadow still exist?

**Right for two of the three surfaces. The third is not a sink at all, and the
amendment's own cadence rule makes that observable.**

A1.2(7) argues that `pot_pin` is documented as *"the EXTERNAL drive on each
pot pin"* (verified: `include/aminds/am_chipset.h:2300`), so the pointing model
is its **owner** and the chipset field is its **sink**; nothing is mirrored and
D9.4's rejected construct has no counterpart. **That is correct**, and it is
the right repair of attempt 3's C-2. It is equally correct for CIA-A PA6/PA7,
which `am_cia_port_a_input_bits` writes as a masked level
(`am_cia.c:448-460`). For both, re-presenting an unchanged value is a no-op,
so "present every field tick" is safe by construction.

**`am_chipset_joy_pins` is a different kind of seam, and ADR-0033 D3 says so
in as many words**: *"THE STEP HAPPENS HERE"*. The seam sets the pins **and
advances a counter** whose low two bits are the phase and whose upper six bits
are guest-visible accumulated motion (`am_chipset.c:3672-3706`). The chipset
therefore holds state — `joy_cnt` — that is *not* a sink for anything the
model owns, and the model must hold the phase it last presented in order to
present it again. That is a genuine shared variable of exactly D9.4's shape,
and A1.2(7)'s ownership argument does not reach it.

**Executed rather than argued.** A harness compiled against
`build/libaminds_machine.a`:

```
after 1st present: joy_cnt[0]=255      (model drives port 0 to phase 3)
after re-present  : joy_cnt[0]=255     <- idempotent, as A1 assumes
after am_chipset_reset: joy_cnt[0]=0 joy_pins=0xFF
after re-assert post-reset: joy_cnt[0]=255   <- a step the model did not intend
```

Re-presenting an **unchanged** pin state is idempotent, so A1's cadence is
harmless in the steady state. But `am_chipset_reset` zeroes `joy_cnt` and sets
`joy_pins = 0xFF` (`am_chipset.c:798`, `:803`), desynchronising the chipset's
stored phase from the model's — and the model's next re-assertion is then
read as a *transition*. Swept over all four phases the model could be holding
when the reset lands, the injected step is **−1, 0, +1 or +2 counts**:

```
phase held 0 -> joy_cnt 0    (no step)
phase held 1 -> joy_cnt 1    (+1)
phase held 2 -> joy_cnt 2    (+2, via CC-35)
phase held 3 -> joy_cnt 255  (-1)
```

`am_machine.c:504` confirms the guest `RESET` instruction reaches
`am_chipset_reset`, and A1.2(8) itself states Kickstart executes `RESET` on the
ordinary boot path. So this fires on every boot.

**Why this is a condition and not a blocking finding.** The magnitude is at
most 2 counts — 0.01 inch — and it is bounded, deterministic and reproducible.
It is not a fidelity hazard of the size B-4 is. But it is a real divergence
from the hardware, where the low two bits are driven *combinationally* from the
pin pair (ADR-0033 D3, node0038, Figure 8-3) and no step exists to inject; and
the amendment presents all four of its per-field writes as one uniform "present
the full pin state", which is true of three of them and false of the fourth.
The rule needs one sentence distinguishing them. (C-1.)

---

## 5. Question 4 — does ADR-0055 A1 state what the guard must become, and can it be defeated?

**The specification is now correct. The property D5 protects is preserved. The
sequence that defeats it is not against the guard — it is against the *pair of
documents*, which no longer describe the same function.**

**What is right, verified by execution.** Both guards pass on `main` today
(`check_disk_sense_structure.sh` rc=0, four clauses PASS;
`check_input_integration.sh` rc=0, ten PASS), so "the fence works" is a live
fact and not a recollection. `0xC0u` occurs nowhere in `am_cia.c`,
`am_chipset.c` or `am_cia.h` — the freeness claim is true. `am_chipset_fire_pins`
collides with nothing in the tree. A1.2(3)'s `single_tu_link_stubs.c` reasoning
is correct and re-checked against the file: `am_cia_port_a_input_bits` is
**already stubbed there**, so a second caller *inside* `am_chipset.c` adds no
new cross-module reference and the two frozen harnesses stay byte-identical.
A1.2(4)'s stale-citation repair is correct: the guard is registered at
`CMakeLists.txt:3315`, and `:58` / `:189` do carry the cast sentence and the
mask comparison.

**The pairing sentence closes the attempt-3 hole completely.** Constructed
sequences:

1. *Pointing model writes `0xC0u`; the disk derivation runs between two button
   writes.* `am_chipset_disk_sense` composes into a local and passes the
   literal `0x3Cu` (`am_chipset.c:3415-3436`); `am_cia_port_a_input_bits` is a
   masked read-modify-write. Bits 6-7 survive. **Safe.**
2. *The OVL hazard.* `0xC0u` cannot reach bit 0. **Safe**, and
   `test_disk_sense.c` cases 6 and 7 pin the analogous property.
3. *A guest makes PA6/PA7 outputs via DDRA.* The output latch shadows the input
   field; the model's write is inert, as case 8 pins for bits 2-5. **Safe.**
4. *`am_chipset_disk_sense` passes `0xC0u`* — the disk derivation writing the
   fire buttons, attempt 3's B-2. **Now forbidden explicitly**: *"no other
   combination of the two"*. **Closed.**
5. *`am_chipset_fire_pins` passes `0x3Cu`*, or either function passing both
   masks. **Also closed** by the same clause. Good drafting: the sentence
   generalises past the case that prompted it.
6. *A third caller.* Still forbidden — *"fails on any third reference"*.

**What defeats it is the signature, and it is blocking (B-1).** ADR-0034
A1.2(5) writes the via-column as `am_chipset_fire_pins(chipset, 0xC0u, …)` —
a three-argument function that *takes* the mask. ADR-0055 A1.1 binds the
**caller** `am_chipset_fire_pins` to the **literal** `0xC0u` at the
`am_cia_port_a_input_bits` call site. Those are different functions. Written
into a copy of the tree and run:

```
VARIANT 1 — am_chipset_fire_pins(chipset, uint8_t mask, uint8_t value),
            forwarding mask  (ADR-0034 A1.2(5)'s spelling)
  [FAIL] mask argument is 'mask', not the literal 0x3Cu:
         am_cia_port_a_input_bits(&chipset->cia_a, mask, value)     rc=1

VARIANT 2 — am_chipset_fire_pins(chipset, uint8_t value),
            calling with the literal 0xC0u  (ADR-0055 A1.1's spelling)
  [FAIL] mask argument is '0xC0u', not the literal 0x3Cu:
         am_cia_port_a_input_bits(&chipset->cia_a, 0xC0u, value)    rc=1
```

Both fail the *current* guard, which is exactly why the amendment is needed —
that part is right, and it reproduces attempt 3's experiment C. The
difference is what happens **after** the guard is amended as ADR-0055 A1
specifies. Variant 2 then passes, because the guard reads a literal at the
`am_cia_port_a_input_bits` call. **Variant 1 still fails**, because a
forwarded parameter is not a literal and the guard fails closed on exactly
that (`check_disk_sense_structure.sh:49-59`, the fail-closed argument-parsing
rule). So ADR-0034's spelling names a function that **cannot be implemented
under the guard ADR-0055 requires** — and these two documents are ratified
together as one decision.

This is precisely the drift ADR-0055 A1.1's own last sentence forbids: *"the
guard's clause names whatever D5 names — the two are never allowed to drift
apart."* Attempt 3's C-1 asked for a signature; revision 4 supplied one in the
wrong document, in a form the other document forbids.

---

## 6. Question 5 — is the empty-port reset posture correct on all three surfaces?

**Yes, on the code and on the primary sources. One citation over-claims.**

| surface | A1.2(9) says | code | primary source | verdict |
|---|---|---|---|---|
| `pot_pin` bits | **1** | `am_chipset_init`/`_reset` set `0x0F` (`am_chipset.c:798`) | node018B's pull-up idiom: with OUT=1/DAT=1, *"Reading POTGOR will produce a 0 if the button is pressed, a 1 if it is not"* — so an empty pin reads 1 = not pressed | ✓ correct |
| `joy_pins` nibble | **`0xF`** | init/reset set `0xFF` (`:279`, `:803`) | node0183, verbatim: *"An open switch reads as \"1\", a closed switch as \"0\"."* | ✓ **transcribed** |
| CIA-A PA bit | **1** | `am_cia_init` sets `port_a_input = 0xFF` (`am_cia.c:39`); `am_cia_reset` re-enters init (`:55`) | node0183: *"The fire buttons for ports 0 and 1 are connected to bits 6 and 7 … A 0 here indicates the switch is closed."* | ✓ correct |

The conclusion — *"which is what an empty connector is"* — is right on all
three, and *"writing 0 would assert an absent device's buttons for ever"* is
right: POTGOR reads the pin (`am_chipset.c:1204-1224` via `pot_pin_level` at
`:1036-1043`), so a 0 there is a pressed button the guest can read.

**The over-claim (C-4).** A1.2(9) presents the three legs as equally grounded,
citing node0183 for `joy_pins`, the field comment for `pot_pin` and
*"`/FIRn` active low"* for PA. But `pot_pin`'s idle-high level is **CC-32, a
rowed convention**, not a transcription — ADR-0033 D1 row 7 says so in terms:
*"node018B documents the pull-up as software's act, not an intrinsic idle
level, so the corpus states no level for an undriven pot pin; $0F … is chosen
and rowed, not transcribed."* The value is right; presenting a convention as
sourced is the class of defect this release has now withdrawn eight times.

**Detach and re-attach are covered**, contrary to what attempt 3 left open: a
detached port becomes "a port with no device" and falls under the same clause,
and acceptance item 6 pins that `PTR_STATUS` detach releases a held button.
Adequate.

---

## 7. Question 6 — every number recomputed independently

From `include/aminds/am_timing.h:58,115` and the primary node text, not from
the ADR:

| claim | recomputation | verdict |
|---|---|---|
| PAL field period 19 967 µs | 70 824 / 3 546 895 s = **19 966.8 µs** | ✓ (`AM_KS_FIELD_US 19967u`, `main.c:1146`) |
| 50.08 fields/s | 10⁶ / 19 967 = **50.0826** | ✓ |
| PAL 32.05 in/s | (128/200) / 0.019967 = **32.054** | ✓ |
| PAL 6,411 transitions/s/axis | 32.054 × 200 = **6 410.8** | ✓ |
| NTSC 7,529 | node010A verbatim: *"(128 Counts \* 1 inch/200 Counts) / .017 sec = 38 in/sec"*; (128/200)/0.017×200 = **7 529.4** | ✓ |
| **exactly 128 transitions per axis per field** | 6 410.8 / 50.0826 = **128.00** | ✓ — and A1's observation that this *is* node010A's own premise returning is correct and elegant. C-4 of attempt 3 fully discharged |
| 7,600 conservative on PAL | 7 600 > 7 529 > 6 411 | ✓ |
| four writes/field ≈ 200/s | 4 × 50.0826 = **200.3** | ✓ — attempt 3's C-5 correctly applied. Incomplete as a total: see C-3 |
| gap bound ≈ 28 ms | 19.967 + 8 = **27.967** | ✓ |
| ~375 packets/s at 16.3 % | 3 × 125 = 375; 375 × 5 = 1 875 B/s; 1 875 / 11 520 = **16.28 %** | ✓ |
| link 11,520 B/s | 115 200 / 10 (8N1) | ✓ |
| (E) 6.6× | 7 600 × 2 axes × 5 B = 76 000; / 11 520 = **6.597** | ✓ — and using the NTSC figure here is consistent with A1's own stated policy of retaining 7,600 *"only where a worst case is wanted"* |
| 200 pulses per inch | node0181 verbatim: *"The mouse produces about 200 count pulses per inch"* | ✓ |

**Every number in the amendment is now correct.** This is the first attempt of
which that is true.

---

## 8. Question 7 — is the routing table correct, including polarity?

**Correct wherever it is specific. Two of its four rows are not specific
enough to implement, and that is new: revision 3's table had the same gap but
did not claim to be complete, while revision 4's heading claims *"polarity on
all three surfaces"*.**

| row | checked against | verdict |
|---|---|---|
| `PTR_BTN` bit0 / `SW_STATE` bit4 → PA6 (port 0), PA7 (port 1), active low | node0183 *"fire buttons for ports 0 and 1 … bits 6 and 7 of CIAAPRA"*; node012E `BFE001 pra /FIR1 /FIR0 …`; Gate 0 §3's five-witness ruling | ✓ correct |
| `PTR_BTN` bit1 (right) → LY, bit2 (middle) → LX (port 0); RY/RX (port 1) | node018B Table 8-4: DATLY bit 10 = *"port 1, pin 9 (right mouse button)"*, DATLX bit 8 = *"port 1, pin 5 (middle mouse button)"*, with the manual's "port 1" = port 0 (F-PT11); ADR-0033 D1's `i = port*2 + axis`; node017D Table 8-1's Mouse column (pin 5 Middle, pin 9 Right); `pot_pin_level` at `am_chipset.c:1036-1043` | ✓ correct, and the bit order matches the pin order |
| `SW_STATE` bit5 (button 2) → "pot pins LY/LX … RY/RX" | node017D Table 8-1, Joystick column: **pin 9 = Button 2**; node00FF: **pin 9 = POT Y**. So button 2 is **POT Y** = LY (port 0) / RY (port 1) — *not* either of LY/LX indifferently | **under-specified. See C-2** |
| `SW_STATE` bits 0-3 → "the four direction pins", active low | node00FF: `1 FORWARD* (MOUSE V)`, `2 BACK* (MOUSE H)`, `3 LEFT* (MOUSE VQ)`, `4 RIGHT* (MOUSE HQ)`; `am_chipset_joy_pins(c, port, x, xq, y, yq)` maps `base+0`=X, `+1`=XQ, `+2`=Y, `+3`=YQ. So forward→**y**, back→**x**, left→**yq**, right→**xq** | **under-specified. See C-2** |
| `PTR_DX`/`PTR_DY` → the same four pins, expanded | ADR-0033 D3's `D1 = NOT VQ`, `D0 = V XOR VQ`, `d = (p-q)&3`, implemented at `am_chipset.c:3672-3706` | ✓ correct |

**Polarity is right everywhere it is stated**, and the summary sentence — *"The
wire says 1 = pressed/closed on every type; the model inverts on all three
surfaces"* — is correct and is the useful form.

**CC-35's acceptance is correct** and the two reasons A1 now gives are the
ratified ones, verified against node0183's Table 8-3 (which reads bits 1, 9,
1⊕0, 9⊕8 — the low two bits only, exact either way) and against ADR-0033 D3.
The delta-2 claim is also right: forward+left and back+right change both pins
of one pair.

---

## 9. Blocking findings

### B-1 — The two amendments spell the second caller as two different functions, and ADR-0034's spelling cannot pass the guard ADR-0055 requires

`docs/adr/0034-…:652` gives the via-column as:

> `am_chipset_fire_pins(chipset, 0xC0u, …)`

`docs/adr/0055-…:420` binds, in the amended clause's own table:

> | `am_chipset_fire_pins` | `0xC0u` | PA6, PA7 |

where the mask column is, by A1.2(1)'s own words, *"the literal mask"* the
guard reads **at the `am_cia_port_a_input_bits` call**. ADR-0034 therefore
describes a function that receives `0xC0u` as an argument; ADR-0055 describes
a function that contains `0xC0u` as a literal. Only the second can exist under
the guard, and **that was established by running it**, not by reading it:

```
VARIANT 1  am_chipset_fire_pins(chipset, uint8_t mask, uint8_t value)
           { return am_cia_port_a_input_bits(&chipset->cia_a, mask, value); }
  [FAIL] mask argument is 'mask', not the literal 0x3Cu
  -> and it fails the AMENDED clause too: 'mask' is not the literal 0xC0u
     either. The guard fails closed on a non-literal by design
     (check_disk_sense_structure.sh:49-59).

VARIANT 2  am_chipset_fire_pins(chipset, uint8_t value)
           { return am_cia_port_a_input_bits(&chipset->cia_a, 0xC0u, value); }
  [FAIL] under the CURRENT guard (mask is '0xC0u', not 0x3Cu) - which is
     why the amendment is needed - and PASSES once clause (2) is rewritten
     to the two-pair form ADR-0055 A1.2(1) specifies.
```

So the amendment pair, ratified as written, would put into two ratified ADRs a
named function whose two definitions disagree, one of which is unimplementable.
This is the repair of attempt 3's C-1, and it is the second time a C-1 repair
has introduced a defect at this exact seam.

A secondary consequence worth naming: a three-argument `fire_pins` that takes a
mask would also *reintroduce the hazard the pairing closes*, by letting the
caller choose which port-A bits to write — the fence would move from the guard
to the caller's discipline.

**What must change.** State the signature **once**, in ADR-0055 A1 (which owns
the guard clause), as the two-argument form: `am_status_t
am_chipset_fire_pins(am_chipset_t *chipset, uint8_t value)`, containing the
literal `0xC0u`. Change ADR-0034 A1.2(5)'s via-column to name the function
without arguments, or to the same two-argument form. Add to ADR-0055 A1.2 the
sentence its own A1.1 implies: *the mask is a literal inside the entry and
never a parameter of it* — which is what makes the guard's literal check
meaningful for the second caller as it already is for the first.

### B-2 — "the version nibble exists to make the mismatch detectable" is false of this design and contradicted by the shipped decoder's own comment

`docs/adr/0034-…:645-646`, closing the repair of attempt 3's B-5:

> **the Pi and the RP2040 must be upgraded together**, and the version nibble
> exists to make the mismatch detectable rather than survivable.

Two independent reasons this is wrong, both readable in the tree:

1. **There is no version difference to detect.** A1.2(2) puts the five new
   types *"inside the frozen v1 frame"* — `FRAME_VER` stays `0xA1`, low nibble
   `1`. An upgraded RP2040 paired with an un-upgraded Pi sends **v1 frames with
   an out-of-range TYPE**. The version nibble is identical on both sides and
   plays no part whatever; the mismatch surfaces as `bad_frame` and then as
   `seq_gaps`, which is what A1.2(4)'s own preceding sentences correctly
   describe.
2. **Even for a real version bump the nibble cannot signal it.** The shipped
   decoder says so in its own comment (`src/hal/am_input_bridge.c:179-192`):
   the unknown-version case is *"UNREACHABLE under this framing … the version
   nibble and the frame marker are the SAME byte … an unknown version is
   indistinguishable from a bad marker here and is counted there;
   `bad_version` is reserved for a future framing that separates the two, and
   is **never incremented in v1**."* Confirmed against
   `am_input_bridge.h:58` and `am_packet.h:25-27`.

Under this project's standing ruling (2026-09-06, ADR-0047) a claim an
artefact does not carry is blocking, and the artefact here is again one of the
repository's own files, which was readable and was not read. It matters
beyond pedantry because the sentence is the *justification* offered for
accepting an undetectable-and-unsurvivable deployment coupling on a contract
whose own D4 gives the two codebases *"separate provenance and versioning"*.
A1.5 then registers *"Mixed-version deployment is not survivable"* with
**R0471's Gate 1** as owner — but if the nibble cannot detect it, the owner
question changes shape, because nothing in the system can tell the operator
which half is stale.

**What must change.** Delete the version-nibble clause. Replace it with what is
true: a mixed-version pairing is **undetectable in v1 by construction** — the
new types are v1 frames, and `bad_version` is never incremented — so it
manifests only as a rising `bad_frame`/`seq_gaps` count and a keyboard that
releases its keys. Then say which of the two follows: either that
`ks_on_status`'s existing counters (`kbd_bad_frame`, `kbd_seq_gaps`, printed
by `check_input_integration.sh` clause (5)) are the declared detection
mechanism, or that detection is deferred with an owner and a trigger. Whether
a v2 bump should be spent after all is a §6.3 call and belongs in A1.6, not in
a register row.

### B-3 — The amendment no longer states the one normative edit it makes to the frozen shared header

Revision 3 stated it plainly, immediately under the type table:

> `am_pkt_valid`'s upper bound becomes `AM_PKT_PTR_STATUS`.

Revision 4 **deleted that sentence** (verified by `git diff 42c24281
75a1dbdb`) and did not replace it. Grepping the whole of A1 revision 4
(`0034:569-863`) for `am_pkt_valid` returns exactly two hits, both
descriptive of the *current* code: A1.1's *"admits `f[2] >= AM_PKT_MAKE &&
f[2] <= AM_PKT_STATUS` (`am_packet.h:51`)"* and A1.2(4)'s *"rejects every new
type at `am_pkt_valid`"*. The new bound appears nowhere. It survives only as
acceptance item 3 — *"The bound bites: `TYPE = 0x0A` rejected and counted"* —
from which a reader must infer that `0x09` is admitted and therefore that the
bound moved.

Two further rules went the same way, all three of them the applied form of
attempt 2's C-5:

- **"The new types must NOT be `0x7F`-masked."** Revision 3 stated this as a
  rule with its reason (*"an int8 displacement needs its sign bit"*) and its
  precedent (`am_input_bridge.c:78,82`, pinned by
  `test_input_bridge.c:120-135` — verified, `test_arg_high_bit_masked` asserts
  `MAKE 0x85 -> 0x05`). Revision 4 keeps only acceptance item 2's *"and that
  the new types are **not** `0x7F`-masked"*.
- **Reserved bits are "sent zero and ignored on receipt (not rejected)".**
  Revision 4's table says *"reserved, sent 0"* — the sender's obligation — and
  drops the receiver's, which is the half that decides whether a future sender
  using those bits breaks this decoder.
- **"`am_pkt_valid` continues to bound TYPE only; ARG is type-specific and
  validated in the decode, not the framer."** Gone entirely.

This is blocking on §11.1 rather than on §6.4: the authority order runs
Manifest → Release Document → **Approved Specifications** → **Acceptance
Tests** → Implementation. A rule that exists only as an acceptance test sits
at rank 4 and cannot amend a rank-2 contract — and this contract is frozen,
shared verbatim with a separately-shipping codebase, and spelled in five
places (verified: `docs/adr/packet_contract_rp2040_pi.md` and the three frozen
`specs/` copies are **md5-identical**, `b189bdcc…`, and `am_packet.h` carries
the same codec). The Gate 3 addendum will edit `am_packet.h:51`; the sentence
authorising that edit must exist.

**What must change.** Restore the three rules to A1.2 as normative statements:
the new `am_pkt_valid` upper bound (`AM_PKT_PTR_STATUS`), the no-`0x7F`-mask
rule for the new types with its reason, and the reserved-bit receipt rule.
They cost four lines and they are the amendment's actual content.

### B-4 — The saturation feedback has no anti-windup bound and no stated accumulator width, so "motion delayed, never lost" is unbounded

`docs/adr/0034-…:730-740`:

> `acc += delta * 200; out = clamp(acc / cpi, -127, +127); acc -= out * cpi`.
> **The clamp feeds back into the accumulator**, so counts removed by
> saturation are **retained and delivered next report** — motion delayed,
> never lost.

The arithmetic is **correct** and closes attempt 3's C-6 properly: the residual
is retained, and C truncation toward zero is symmetric, so there is no
directional drift (checked at ±: `acc = -50, cpi = 1000` yields `out = 0` and
`acc` intact, and the sign is recovered exactly when `|acc| >= cpi`).

What is missing is a bound. Whenever the device delivers more than `127 * cpi
/ 200` counts per report — i.e. above ≈ 79 in/s at any CPI, since the CPI
cancels — the accumulator grows by the unretired remainder every report, and
drains afterwards at a fixed 127 counts per report. Simulated against the
amendment's own 8 ms floor:

| device | motion | residual peak | tail after the hand stops |
|---|---|---|---|
| 1000 CPI | 100 in/s for 0.5 s | 2 046 000 | **0.136 s** |
| 1600 CPI | 100 in/s for 0.3 s | 1 953 600 | **0.080 s** |
| 1600 CPI | 200 in/s for 0.5 s | 19 145 600 | **0.760 s** |
| 400 CPI | 32 in/s for 1.0 s (the PAL bound) | 0 | 0 |

So at the design point the clause is exactly right and nothing accumulates.
Above it the guest's pointer keeps moving for up to several tenths of a second
after the user has stopped — a guest-observable behaviour with no documented
reason (§7.2), and one the amendment's own words invite (*"never lost"*).
Three further gaps ride with it: the accumulator's **width** is unstated
(19 million overflows `int16_t`, and the firmware is a 32-bit MCU where
`int` would do — but silence here is exactly the kind of unstated constant
§7.2 names), the **overflow behaviour** is unstated, and no counter reports
the condition where the bridge already counts `bad_sync`/`bad_frame`/
`seq_gaps`.

Note the tension the amendment should resolve explicitly rather than leave
implicit: A1.3 and this release's Gate 0 both argue that above node010A's
ceiling *"the guest's own reading model saturates, so motion delivered faster
is uninterpretable by definition"*. If that is right — and it is — then
retaining those counts delivers, as a lagging tail, motion the guest could
never have interpreted in the first place. Capping is the fidelity-preserving
answer, not retaining.

**What must change.** One clause: state the accumulator's type, and cap the
residual — the natural cap is one report's worth of deliverable counts
(`|acc| <= 127 * cpi`), which preserves the sub-count fraction that B-c
existed to fix while making the delay bounded by construction. Say what
happens at the cap (counts are dropped, not retained) and why that is the
right answer above the documented maximum velocity. If the cap is declined,
state the worst-case tail as a disclosed divergence with an owner and a
trigger.

---

## 10. Conditions (non-blocking; all must be applied before ratification)

- **C-1 — The per-field re-assertion is a level write on two surfaces and a
  *stepping* write on the third.** A1.2(8)'s single rule covers `pot_pins`,
  `fire_pins` and `joy_pins` uniformly, but `am_chipset_joy_pins` advances a
  counter (ADR-0033 D3, *"THE STEP HAPPENS HERE"*, `am_chipset.c:3672-3706`).
  Re-presenting an unchanged state is idempotent, so the steady state is safe;
  but `am_chipset_reset` zeroes `joy_cnt` behind the model's back, and the next
  re-assertion is then read as a transition, injecting **−1, 0, +1 or +2
  counts** (measured, §4). Hardware cannot do this: the low two bits are
  driven combinationally from the pin pair. State the distinction, and either
  exempt the motion surface from the unconditional re-assertion or classify
  the reset artefact with an owner and a trigger. (§4.)
- **C-2 — Two rows of the routing table are not specific enough to
  implement.** `SW_STATE` bits 0-3 need their pin assignment — node00FF gives
  forward→**V(y)**, back→**H(x)**, left→**VQ(yq)**, right→**HQ(xq)**, against
  `am_chipset_joy_pins(c, port, x, xq, y, yq)` — and bit5 (button 2) needs its
  pot pin, which node017D (pin 9 = Button 2) plus node00FF (pin 9 = POT Y)
  fix as **LY/RY**, not LY/LX indifferently. Both are exactly the
  mis-statement class this release's own Gate 0 nearly shipped and that no
  host test would catch, and R0472 is registered to consume them. The table's
  heading claims completeness; two rows do not have it. (§8.)
- **C-3 — "Four whole-register writes per field ≈ 200 writes/s" is the floor,
  not the count.** A1.3's own next paragraph expands each displacement into its
  full phase sequence, *"once per distinct pin state"* — up to **128
  `joy_pins` calls per axis per field** by A1.3's own PAL derivation, i.e. up
  to ~12,800/s for a diagonally-moving mouse, not 200. Performance is a
  non-issue either way (ADR-0033 D6: no bus cycle, no slot), but the two
  sentences are 64× apart and sit six lines from each other. Say "four
  re-assertion writes per field, plus the expansion". (§7.)
- **C-4 — `pot_pin`'s idle-high level is CC-32, a rowed convention, not a
  transcription.** A1.2(9) cites it alongside node0183 as if all three legs
  were sourced. ADR-0033 D1 row 7 is explicit that *"the corpus states no
  level for an undriven pot pin; $0F … is chosen and rowed, not
  transcribed"*. The value is right; the grounding must be stated at its true
  strength, and CC-32's own trigger (hardware evidence for an undriven pin's
  level) now has a second claimant. (§6.)
- **C-5 — The `check_input_integration.sh` constraint has vanished from the
  ADR.** Revision 3 carried a paragraph — which attempt 3 called *"a model of
  how to retract"* — withdrawing the false guard claim and stating the real
  constraint: clause (1) requires `am_kbd_bind` to immediately follow
  `am_kbd_model_init`, so **the pointing model's init goes after
  `kbd_input_init`**. Revision 4 deleted the whole paragraph; grepping A1 for
  `check_input_integration`, `ks_on_start` or `kbd_input_init` returns nothing.
  The withdrawal is properly recorded in the milestone register and the
  Release Document, so nothing is being hidden — but the *design constraint*
  on where the new model initialises is now in no ratified artefact, and Gate 3
  is the step that needs it. Restore one sentence. (Verified: the guard passes
  on `main`, and its clause (1) is at `:52-86`.)
- **C-6 — The link budget is stated for the mouse alone, and the floor is now
  unconditional.** 16.3 % assumes 3 packets × 125 Hz. With R0472's joystick
  also attached — the release A1.5 registers as consuming this amendment —
  `SW_STATE` adds a fourth packet per sample, ~21.7 %, **continuously**, since
  A1.2(12) now sends whether or not anything moves. Add the two-device figure,
  since the contract is being amended for both and the gap rule's cost to the
  keyboard scales with it.
- **C-7 — ADR-0055 D5's ratified text has a second stale citation the sweep
  did not reach.** A1.2(4) repairs the `CMakeLists.txt` line drift, correctly.
  But D5 (`0055:206-211`) still gives the entry as `am_status_t
  am_chipset_disk_sense(am_chipset_t *chipset)`, while the shipped function is
  **two-argument** — `am_chipset_disk_sense(am_chipset_t *chipset, uint8_t
  sense_bits)` (`am_chipset.c:3415`, `am_chipset.h:3592`), amended by ADR-0061
  for the drive layer. Not this amendment's defect, and it changes nothing it
  decides; but the pinned blast-radius rule says the affected artefacts are
  found by sweeping, and the same sweep that found the CMake drift would have
  found this. Repair it in the same pass.
- **C-8 — State that the pointing model sits outside `am_machine_t`.** It is
  true (the keyboard sibling `g_kbd_model` is a `main.c` static) and it is the
  property that keeps the fourteen whole-struct `machine_state_equal` memcmps
  valid without a new instrument. Three reviews have now asserted it on the
  model's behalf; the amendment should assert it itself, as ADR-0033 D1 does
  for its own nine fields.
- **C-9 — Name what carries a pointing sample on the RP2040 side.**
  `am_packetizer_send` takes `am_kbd_out_t` (`am_packetizer.h:35`,
  `am_kbd_state.h`) — a keyboard-named `{type, arg}` pair. A1 correctly says
  `am_packetizer.c` needs no change (verified: 28 lines, forwards
  `out.type`/`out.arg` uninterpreted), but a pointing sample would then travel
  in a type called "keyboard out". Either note the rename as the Gate 3
  addendum's, or record that the name is historical. A small §14.3 tidiness
  point on a contract this amendment is otherwise careful about.
- **C-10 — node0183 is the stronger witness for PA6/PA7 polarity.** A1.2(5)
  cites node012E's `/FIR1 /FIR0` slash-notation, which implies active-low by
  convention. node0183 states it outright — *"A 0 here indicates the switch is
  closed"* — and is already cited two rows below for `joy_pins`. Cite the
  sentence that says it.

---

## 11. Architectural boundaries touched

| Boundary | Touched? | How |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes, correctly | The HAL produces ordered events; the model mutates the machine. A sibling model rather than a driver that pokes seams — the shape ADR-0034 D2 requires, honoured literally in the shipped keyboard path. No layer is bypassed. |
| **§14.3 No Leakage** | Yes — repaired | Amiga counts at 200/inch with the CPI conversion on the RP2040 keeps the host device's resolution out of the machine model, which is the correct application of D5's placement principle. B-4 is the remaining edge: above the documented bound the *host device's* peak velocity still determines how long the emulated pointer keeps moving. |
| **§14.4 HAL Boundaries** | Yes | "Input acquisition" is a named HAL responsibility; the new family sits behind the same interface shape with no new HAL surface. |
| **§15.6 State Ownership** | **Satisfied for two surfaces, unargued for the third** | A1.2(7)'s ownership argument is correct for `pot_pin` and PA6/PA7 — the model is the source, the field is the sink. It does not reach `joy_cnt`, which the chipset owns and the seam advances (C-1). |
| **§16.2 Component Isolation** | Improved | One model over both ports replaces two mutually-clobbering instances; `am_chipset_pot_pins`'s whole-register write (`am_chipset.c:3635`) makes that the only correct resolution, and alternative (F) is rightly rejected under §6.5. |
| **§16.3 No Hidden Coupling** | Partly repaired, one exposure registered, one newly created | Repaired: five spellings with one named normative and the three frozen `specs/` copies left byte-identical (verified md5-identical). Registered with owner and trigger: the SEQ coupling between the two families. **Newly created and unregistered:** B-1's caller/signature divergence between two documents that are ratified as one decision. |
| **§16.4 Component Communication** | Touched, registered not decided | Two families share one SEQ stream and one boundary; ordering between them is named as unaddressed with an owner (`0034:849-851`). Acceptable at Gate 2. |

---

## 12. §7.3 priority-order assessment

- **Historical Fidelity** — **much closer, and not yet satisfied.** Attempt
  3's two fidelity defects are genuinely closed: the unconditional floor plus
  the per-field re-assertion means a held button now survives Kickstart's
  `RESET` on a stationary device, and the empty port reads *open* on all three
  surfaces against the primary sources. What remains is B-4's unbounded
  post-flick tail and C-1's small reset artefact on the motion surface — both
  guest-observable, both without a documented reason.
- **Architectural Correctness** — **the shape is right and must not be
  redesigned.** Option (A) over (B) and (C); five types inside the frozen v1
  frame; expansion inside the model; a sibling model; one model over both
  ports; two disjoint literal masks bound pairwise. The defects are in the
  contract and documentation layer, where this project's amendments
  characteristically end up, and B-1 is the one that reaches implementability.
- **Maintainability** — helped by the normative spelling and the honest
  five-copy disposition, and by the Release Document now agreeing with the
  ADR. Hurt by B-3: an amendment whose central edit is not written down is an
  amendment a later reader cannot apply.
- **Reproducibility** — unaffected, and now nearly stated (C-8). The transport
  carries no timing, the model is deterministic and host-testable, and the
  ten-item acceptance set is the right shape — in particular item 10's
  mutation discipline, *"each mutation verified to have changed the file
  before its result counts"*, which is the idiom this project reaches for when
  a guard could pass vacuously.
- **Performance** — a non-constraint, correctly computed at 16.3 % of the link
  and a few hundred re-assertion writes per second against a machine running
  15,734 scan lines per second. C-3 asks only that the seam-call total be
  stated as well as the re-assertion floor.
- **Development Convenience** — correctly subordinated. v2 is declined for
  stated reasons and kept in reserve; (F) is rejected on §6.5; (G) is
  **withdrawn outright rather than retained on a false premise**, which is the
  right disposal of an alternative whose reasoning collapsed.

---

## 13. Does this need a new ADR? (§7.5)

**No — and that remains a conclusion, not a default.** §7.5 requires a record
carrying problem, alternatives, chosen solution, consequences and future
implications, understandable independently of its author. This change
*extends the scope of an existing Decision* (D8) and *amends one property of
another* (D4) on a surface ADR-0034 owns end to end; ADR-0034's own *Future
Implications* pre-names this exact route (*"USB mouse/joystick offload is
wanted (extend the packet type set and the bridge)"*, `0034:487-489`); and
ADR-0056 establishes the in-release amendment procedure — blind Gate 2,
ratification, Gate 3 addendum — which A1 cites accurately. A separate ADR
would split one wire contract across two records, the failure mode ADR-0033
rev 3 was rejected for.

**Two amendments rather than one remains correct**, and B-1 does not change
that — it argues for tightening the seam between them, not for merging them.
ADR-0055 A1 amends a different ratified Decision, owned by a different
release, whose guard encodes it; the experiments in §5 show the guard
genuinely blocks the path, so the amendment is necessary rather than
ceremonial. Folding it into ADR-0034 would hide a §6.3 change to R0452's
baseline inside an amendment about a wire format.

---

## 14. Does anything send the release backward?

**No. Everything is a correction inside the two amendments.**

- **Gate 0 is sound**, for the fourth time. Its Family A sweep is complete with
  per-node dispositions, its Family B conflict (node010C's prose against its
  own Figure E-1) is resolved on five witnesses with the rejected reading
  recorded, and its withdrawn claims are registered rather than quietly fixed.
  This review re-read node010A, node0181, node0183, node012E, node00FF,
  node017D, node010D and node018B directly and found the Gate 0 record's
  readings accurate in every particular. Nothing needs new research.
- **Gate 1 need not reopen.** B-1 through B-4 and C-1 through C-10 are all
  statements the amendment must carry; none is specification work, and none
  changes what R0471 builds.
- **The Release Document is now correct** — attempt 3's B-1 is discharged, and
  the document's refusal to claim its own repairs adequate is still the right
  thing to have written down.

---

## 15. What revision 4 gets right, recorded so revision 5 does not lose it

Everything the three prior reviews endorsed survives and should not be
touched: option (A) over (B) and (C); five types inside the frozen v1 frame
with `am_packetizer.c` untouched; expansion inside the model; a sibling model;
one model over both ports; the fifth TYPE rather than the ARG overload; the
CPI residual accumulator with the clamp feeding back; the family-independent
gap rule with its cost to the keyboard stated and registered rather than
asserted away; CC-35 accepted on the ratified reasoning; the light pen and
paddles registered as future claimants; R0472 registered as a release; and the
frozen `specs/` copies left byte-identical under §10.1/§36.2.

**New in revision 4 and genuinely good:** the field-cadence restatement, which
found the right unit and made three dependent numbers agree; the
unconditional report floor, which closes a fidelity hazard on *both* sides of
the link rather than relying on the firmware; the empty-port clause, which is
correct on all three surfaces against the primary sources; the 128-per-field
derivation, which makes the bound self-evident; the pairing sentence in
ADR-0055 A1, which closes attempt 3's B-2 and generalises past it; the
withdrawal of alternative (G) rather than its retention on a false premise;
and **the correction of attempt 3's own mis-reading of the guard**
(`0055:451-463`), established by reading the script where the reviewer had
paraphrased it. A revision that corrects its reviewer, in writing, with the
evidence, is the process working as intended.

---

## Gate 2 verdict — recommendation to Francesco

**FAIL.** The design is right, is endorsed for the fourth time, and should not
be redesigned; **all eighteen claimed repairs land**, and every number in the
amendment is now correct for the first time. The text is not yet ratifiable,
because as written it would put into two ratified ADRs and a frozen
two-codebase contract:

1. **a second caller spelled as two different functions** across the two
   documents ratified as one decision, in a form that **cannot pass the guard
   the other document requires** — established by running both candidate
   signatures against the guard (B-1);
2. **a false claim about the version nibble**, contradicted by the shipped
   decoder's own comment and irrelevant to a design that ships the new types
   inside the v1 frame (B-2);
3. **no normative statement of the one edit the amendment makes to the frozen
   shared header** — `am_pkt_valid`'s bound, plus the no-`0x7F`-mask and
   reserved-bit rules, all dropped from revision 3 and surviving only as
   acceptance tests, which §11.1 ranks below the contract they would amend
   (B-3);
4. **an unbounded saturation residual**, where the repair that correctly stopped
   motion being *lost* now lets it be delayed by up to ~0.8 s with no stated
   cap and no stated accumulator width (B-4).

**Two of the four were created by revision 4's own repairs** (B-1 from C-1,
B-2 from B-5) and **two by its own compression** (B-3, and the omissions
C-5 records) — which is the question this review was asked to press. The
pattern has shifted and is worth naming: revisions 2 and 3 introduced defects
by *adding* text that was wrong; revision 4 introduced them by *removing* text
that was right. Revision 5 should treat the three dropped rules as content, not
as verbosity.

**To re-attempt Gate 2, revision 5 must:** resolve B-1 through B-4 and apply
C-1 through C-10. Nothing returns to Gate 0; nothing returns to Gate 1; the
Release Document needs no further repair. The re-attempt should be blind
again, per this project's standing rule for new-architecture ADRs.

*Reviewer's note on method: every numeric claim was recomputed from the primary
node text or from `include/aminds/am_timing.h`; every cited file was opened at
the line given; both guards were executed at baseline before any mutation, so
a pass could not be mistaken for a guard that does not run; the two candidate
signatures for `am_chipset_fire_pins` were written into a copy of the tree and
run against the guard; the quadrature re-assertion was demonstrated with a
harness compiled against `build/libaminds_machine.a` rather than argued from
the source; and the residual windup was simulated from the amendment's own
arithmetic at its own 8 ms floor.*
