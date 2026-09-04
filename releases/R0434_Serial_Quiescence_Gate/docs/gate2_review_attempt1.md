# Gate 2 — Architecture Review (attempt 1) — R0434 / ADR-0043

**Reviewer:** Opus 5 (`gate-architecture-review`), **blind and
independent**. Every fact below was re-derived from the code at HEAD,
the ratified ADRs, the AHRM mirror and the measurement record before
any sibling review was consulted; `releases/R0432_Audio_Quiescence_Gate/docs/gate2_review_attempt{1,2}.md`
and `releases/R0433_Denise_Quiescence_Gate/docs/gate2_review_attempt{1,2}.md`
were opened only to read the two named lessons (R0432 B-1, the predicate
must include every equality the idle arc restores; R0433 C-3/C-7, the
re-derivation instant and the "no new check" standard) and, at the end,
for the established format. No finding below rests on them.

**Model in force, read from the settings files rather than assumed
(§7.2).** Both files actually in force were read.
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block **and nothing else** — no `model`, no
`fallbackModel`, no effort key. `~/.claude/settings.json` carries
**`"model": "opus"`**, `"agentPushNotifEnabled": true` and a
`permissions` block. This subagent's frontmatter default is Opus and no
per-invocation override was passed; the review ran on **Opus
(`claude-opus-5`)**. The Machine Timing design-phase override does
**not** apply — that phase closed 2026-08-24 (`CLAUDE.md`'s own override
section) and this is RTF-3 work under the Custom Chipset milestone's
state file. **No fallback was observed or inferred**; neither settings
file carries a `fallbackModel` key. **Neither file carries an
`effortLevel` key** (O-7). Escalation to Opus for Gates 2 and 3 is Gate
0's own dependency-analysis finding under
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` rule 13, and per this
subagent's own charter it is **not re-litigated here**.

**Date:** 2026-09-04. **HEAD reviewed:** `3e99c02`.

**Artifacts reviewed:** `docs/adr/0043-serial-quiescence-gate.md`
(Proposed); `releases/R0434_Serial_Quiescence_Gate/docs/research_gate0.md`;
`releases/R0434_Serial_Quiescence_Gate/R0434_Serial_Quiescence_Gate.md`.

**Context read:** `CLAUDE.md`; Manifest §4.5.1, §4.6, §6.3–§6.5, §7.2,
§7.3, §7.5, §11.1, §14.2–§14.4, §15.6, §16.2–§16.4, §17.7;
`docs/guides/GATE0_RESEARCH_PROTOCOL.md` (Families A and B in full);
`CUSTOM_CHIPSET_MILESTONE_STATE.md` (§3d, the live register — rows 454,
455, 530, 532, 533, 534, and the release ledger rows for R0432/R0433);
ADR-0032 in full (all nine numbered decisions), ADR-0034 (D9 and the
seam discussion), ADR-0041 and ADR-0042 (the sibling shapes);
`research/RealTime_Fidelity_Recovery/` — `attribution.md` §7.1–§7.3 and
§8.1–§8.4, `ranking.md` §A, `dossier.md` §215 (Group A),
`PROMPT_3_Approve_M1_and_Roadmap.md` §3.1.

**Code read at HEAD:** `src/machine/am_chipset.c` — the UART engine
header (5292–5303), `ser_bit_interval` (5314–5317), `ser_tx` and its
comment block (5319–5407) in full, `ser_rx` and its comment block
(5409–5521) in full, `ser_tick` (5523–5543), the tick call site
(8003–8038), the SERDAT write case (1944–1973), the SERPER case (2067),
the ADKCON case (1274–1289), the SERDATR read case (1114–1195),
`am_chipset_serial_rx` (3104–3129), `am_chipset_serial_tx`
(3237–3268), `cop_execute`'s MOVE dispatch (3874–3886), the offset→select
rows (2538–2539, 2607), `am_chipset_init` (209, 238–288) and
`am_chipset_reset` (686–748); `include/aminds/am_chipset.h` — the serial
field block (1971–2049), the macros (1028–1029, 1086), the `den_hist`
neighbourhood and R0433's flags (2373–2533), the seam contract
(3194–3254); `tests/machine/test_serial_uart.c` (all nine groups; the
111 `CHECK`s counted), `tests/machine/test_cia_serial.c`,
`tests/machine/test_am_kbd_model.c`, `src/machine/am_cia.c`
(`am_cia_serial_input`, 311–345), `tests/machine/test_timing_master_clock.c:918-919`
and `tests/machine/test_denise_collisions.c:1251-1254` (the prefix
memcmps), `tests/check_bus_discipline.sh`,
`tests/check_blitter_structure.sh` (checks 1–5 read as greps),
`tests/check_denise_structure.sh` (checks 1–15 read as greps),
`src/hal/rpi4/main.c:114-117`, `CMakeLists.txt` (the quiescence-suite
registration pattern).

**Measurements and re-derivations performed for this review**

- Host `cc`, aarch64 LP64: `sizeof(am_chipset_t) == 8056`,
  `_Alignof == 8`, `offsetof(den_hist) == 608`,
  `offsetof(den_cur) == 8048`, `offsetof(den_pf_quiet) == 8049`,
  `offsetof(den_spr_quiet) == 8050` — **five** bytes of tail padding
  remain after R0433's two, exactly as D5 states.
  `sizeof(am_machine_t) == 1319000`.
- The same measurement **with `uint8_t ser_quiet;` actually inserted
  after `den_spr_quiet`** in a scratch copy of the header:
  `sizeof(am_chipset_t) == 8056` and `sizeof(am_machine_t) == 1319000`,
  **both unchanged**. The `_Static_assert(sizeof(am_machine_t) == 1319000u)`
  at `src/hal/rpi4/main.c:114` therefore holds untouched, and D5's "not
  expected to" is confirmed rather than predicted (O-2).
- The Gate 0 sweep re-run independently: Python `re`,
  case-insensitive, pattern
  `SERDATR|SERDAT|SERPER|TSRE|TBE|RBF|start bit|stop bit|UARTBRK|RXD|TXD`
  over the 745-line flattened corpus — **42 nodes, matching the record's
  table node for node** (O-1).
- The three quoted nodes read in full and compared character by
  character (O-1).
- Every D5 sweep term executed as a literal `grep` against
  `src/machine/am_chipset.c` and repository-wide (C-3).

---

## 0. What is genuinely new

Three things, and only three. I state them narrowly because two of the
candidates turn out **not** to be new, and saying so is part of the
answer.

**(a) A gating scalar on an engine that has never had one, whose
predicate spans a *public seam*.** `aud_quiet` (ADR-0041) is invalidated
at register-write sites only; `den_pf_quiet` / `den_spr_quiet`
(ADR-0042) likewise. `ser_quiet`'s bit 1 depends on `ser_rxd`, which no
register write can reach — its sole non-reset writer is the **public API
entry point** `am_chipset_serial_rx` (`src/machine/am_chipset.c:3104`),
callable by any integrator at any instant between ticks. This is the
first quiescence flag whose correctness depends on an invalidation
placed in an *exported function* rather than in the register decoder.
That is a genuinely new invalidation surface, and it is the one place
where the sibling ADRs give no precedent.

**(b) A two-bit mask over two independently-gated halves of one
engine, under a standing "the order between them is FREE" guarantee.**
R0432's mask is four bits over four *symmetric* channels; R0433's two
flags are over two *asymmetric* halves but re-derived at different
instants and never claimed order-free. R0434 is the first gate that must
**preserve an explicit ordering-freedom statement** while inserting new
reads and writes between the two halves. Whether it does is a real
question, not a formality — and it is the question ADR-0043 D3 answers
in one line.

**(c) No new CPU state, no new component relationship, no new HAL
surface.** `ser_quiet` is one byte of derived chipset state with a
single owner. Nothing crosses a layer.

**What is NOT new, and should not be treated as such at Gate 3:** the
gate's *shape* (third instance of the dossier's named ungated-engine
pattern), the two-commit golden discipline, the placement-after-`den_hist`
constraint, and the "reset and init both carry the nonzero value" rule.
All three are settled precedent (ADR-0041 D1/D2, ADR-0042 D1, and the
`am_chipset_init` comment block at `src/machine/am_chipset.c:238-288`).

---

## 1. The engineering, re-derived from scratch

This section is the substance. **The mechanism is correct.** I could not
break it, and I tried at every branch. What follows is the derivation,
because a Gate 2 that says "correct" without showing the walk is worth
nothing.

### 1.1 TX quiescence is exactly a no-op (F-SQ1 / F-SQ4, item 1)

Predicate: `ser_tsr == $0001 && ser_dat == 0 && ser_tx_cnt == 0`.

`ser_tx` (`src/machine/am_chipset.c:5383-5407`) has exactly four exits.
With the predicate true:

- `5385`: `ser_tx_cnt > 1u` — false (it is 0). Fall through.
- `5393`: `ser_tsr != AM_CHIPSET_SER_TSR_IDLE` — false. Fall through.
- `5398`: `ser_dat == 0u` — **true** → `5399: chipset->ser_tx_cnt = 0u;`
  then `return`.

The store writes 0 over 0. `*changed` is untouched, `intreq` is
untouched, no other field is written, and there is no bus cycle (the
engine header at `5292-5303` and `ser_tick`'s own comment at `5532-5537`
both state the UART touches no storage; I confirmed it by reading every
line of both arcs). **The per-clock effect is exactly a no-op.**
Confirmed.

**Is there a clock where `ser_tsr == $0001` but `ser_tx_cnt > 1`, and is
the channel then rightly non-quiescent?** Yes, and this is the review's
most useful finding about the predicate. When the shift at `5394` brings
the register down to `$0001`, line `5395` reloads
`ser_tx_cnt = ser_bit_interval(chipset)` = `RATE + 1`. From that clock
until the count reaches 0, `ser_tsr == $0001` and (absent a pending
word) `ser_dat == 0` — **both of the first two terms already hold** —
while the shifter is still holding the final stop bit on the pin for a
whole bit interval. At 9600 baud NTSC (`SERPER` = 371) that is **372
colour clocks**, not one. The third term is what excludes all of them,
and it is correctly present. Gating there would freeze `ser_tx_cnt`
permanently and the transmitter would never return to rest — a
divergence the serial-state golden would catch on the `ser_tx_cnt`
column.

The exit itself: on the clock where `ser_tx_cnt` enters at 1, `5385` is
false, `5393` is false, `5398` is true, and `5399` sets it to 0 — the
count reaches 0 through the *rest* arc, exactly as F-SQ1 says. So the
re-derivation sets bit 0 on that clock and the following clock is the
first one skipped. **Correct.**

**But ADR-0043 D1 and Gate 0 F-SQ1 both describe this window as "one
clock"** ("the last bit's exit leaves `ser_tx_cnt` at 1 for one clock",
ADR line 57; "the exit from the last bit leaves it at 1 for one clock",
research line 98). That is true of the value `1` and false of the
*window the third term guards*, which is `RATE + 1` clocks long. The
term is right; its stated justification understates its job by a factor
of 372, and obligation 4 / scenario (iii) test only the narrow end.
See **C-7**.

### 1.2 RX quiescence is exactly a no-op (item 1)

Predicate: `ser_rx_cnt == 0 && ser_rx_prev == ser_rxd`.

`ser_rx` (`5468-5521`) computes three locals at the top:

```
5470:    uint8_t  level     = (chipset->ser_rxd != 0u) ? 1u : 0u;
5471:    uint16_t interval  = ser_bit_interval(chipset);
5472:    uint8_t  data_bits = (ser_per & LONG) ? 9u : 8u;
```

`interval` is consumed only at `5481` (arming) and `5500`
(inter-sample reload); `data_bits` only at `5498`. **Neither is reached
on the hunting-with-no-edge path**, so both are pure and unused there —
the record's claim, verified line by line. `ser_bit_interval` is
`const`-qualified on its argument and reads only `ser_per` (`5314-5317`);
it has no side effect. Confirmed.

With the predicate true, `5475` is taken; `5478`'s edge test is
`ser_rx_prev != 0 && level == 0`, which under `ser_rx_prev == ser_rxd`
requires `ser_rxd != 0 && ser_rxd == 0` — unsatisfiable. So the arm
block is skipped and `5483: chipset->ser_rx_prev = level;` writes
`ser_rxd`'s own normalised value over an equal value. **Exactly a
no-op.** Confirmed.

**The type question the predicate silently depends on, checked because
nothing in the ADR checks it:** `ser_rx_prev == ser_rxd` is a raw
`uint8_t` comparison, so it is correct only if both are always
normalised to {0,1}. They are: `ser_rxd` is written at `3127` as
`(level != 0) ? 1u : 0u` (the seam's own "any nonzero stores 1"
convention), at `267` and `744` as `1u`, and nowhere else;
`ser_rx_prev` is written only as `level`, itself normalised at `5470`,
and as `1u` at `268`/`745`. **The equality is sound.** Had either
carried a raw sample, the predicate would have been wrong in a way no
scenario in D4 would have found — worth recording that it does not
(O-9).

**The completion clock (the specific question asked).** At completion
(`5511-5520`) the arc sets `ser_rx_cnt = 0u` (`5517`) and
`ser_rx_prev = level` (`5518`), where `level` was derived from
`ser_rxd` at `5470` of this same call and `ser_rxd` cannot change
inside it. Therefore, at the instant the re-derivation runs, **both RX
terms hold and the RX bit is set to 1 on the completion clock itself.**
That is correct: the ungated next clock would hunt, find
`ser_rx_prev == level`, take no edge, and rewrite the same value —
precisely the no-op the gate skips. The same holds for a stop bit
sampled at 0 (a break): completion leaves `prev = 0 == ser_rxd`, the
bit sets, and the ungated hunt would find `prev != 0` false and start
nothing — one character then silence, ADR-0032 D1's B-4 reason,
**preserved exactly**. The mid-character paths (`5489`, `5501`) leave
`ser_rx_cnt != 0`, so the bit correctly stays 0.

### 1.3 The complete writer set of every predicate input (item 2)

Enumerated by `grep` over the whole tree, not from memory:

| field | writers | outside arcs/reset/init? |
|---|---|---|
| `ser_tsr` | `254` (init), `711` (reset), `5394`, `5402` (`ser_tx`) | **none** |
| `ser_dat` | `710` (reset), `1972` (SERDAT case), `5403` (`ser_tx`) | **SERDAT case only** |
| `ser_tx_cnt` | `739` (reset), `5386`, `5395`, `5399`, `5404` (`ser_tx`) | **none** |
| `ser_rx_cnt` | `741` (reset), `5481`, `5487`, `5500`, `5517` (`ser_rx`) | **none** |
| `ser_rx_prev` | `268` (init), `745` (reset), `5483`, `5489`, `5501`, `5518` (`ser_rx`) | **none** |
| `ser_rxd` | `267` (init), `744` (reset), `3127` (`am_chipset_serial_rx`) | **the seam only** |

`ser_dat` and `ser_tx_cnt` and `ser_rx_cnt` take their init value from
the `memset(chipset, 0, sizeof(*chipset))` at `209`, which is why they
have no init line. The only wholesale write of the struct in the file is
that memset. **D2's invalidation set is complete and minimal.**
Confirmed.

**The SERDAT case is conditional (m-13), and the ADR knows it.**
`src/machine/am_chipset.c:1971-1973`:

```c
        if (value != 0u) {
            chipset->ser_dat = value;
        }
```

D2 states this and clears **unconditionally** anyway, with the reason
("a rule with no exception is the one a reader can verify"). I checked
whether the unconditional clear can hurt: it cannot. Clearing bit 0 when
nothing was stored merely lets `ser_tx` run one extra clock; that run is
the no-op of §1.1 and the re-derivation immediately restores the bit.
State stays identical. **The choice is safe and the reasoning is
sound** — and it is the better of the two options, because the
conditional form would make the clear depend on a value test that a
future reader would have to re-derive.

**Copper MOVE reaches the same case.** `cop_execute` at `3882-3883`
dispatches through `am_chipset_custom_write_offset`, and offset `$0030`
maps to `AM_CHIPSET_CUSTOM_SERDAT` at `2607`. **One clear site covers
CPU and Copper both** — the same argument ADR-0042's check 15 records
for the SPRx case. Confirmed; D2's "the only writer" is correct in the
strong sense.

**Does anything call the seam from inside the chipset tick?** **No.**
`am_chipset_serial_rx` has **zero callers in `src/`** — the only
in-tree callers are `tests/machine/test_serial_uart.c` (six sites). So
no seam call can occur between `ser_tick` and the end of the same
colour clock, and the re-derivation order question does not arise
today. It would arise if a future in-tick bridge appeared; the
invalidation would still be correct (the clear is inside the seam, so a
call after `ser_rx` but before the tick's end would clear the bit and
the *next* tick would run the arc — which is what the ungated model
does too, since the ungated model also only samples at `ser_rx`). **The
design is robust to that future.** Recorded as O-5.

**The keyboard does not touch this seam at all** — see **B-1**.

### 1.4 The order between the halves is still free (item 3)

ADR-0032's ordering guarantee survives, and I verified it **structurally
rather than by inspection**, which is the standard the code's own
comment sets:

- `ser_tx` writes `{ser_tsr, ser_dat, ser_tx_cnt, intreq}`.
  The TX re-derivation reads `{ser_tsr, ser_dat, ser_tx_cnt}`.
- `ser_rx` writes `{ser_rsr, ser_rx_nbits, ser_rx_cnt, ser_rx_prev,
  ser_datr, ser_ovrun, intreq}`. The RX re-derivation reads
  `{ser_rx_cnt, ser_rx_prev, ser_rxd}`.
- **TX's write set ∩ RX's re-derivation read set = ∅.**
  **RX's write set ∩ TX's re-derivation read set = ∅.**

So neither re-derivation can observe the other half's arc within a
colour clock, and swapping the two `if` blocks in D3 produces identical
state. **D3's one-line claim is exact.** Confirmed.

**The shared field, checked explicitly because the task asks:**
`ser_per` **is** read by both halves — by `ser_tx` at `5395`/`5404` via
`ser_bit_interval`, and by `ser_rx` at `5471` and `5473`. But it is
**read-only in both**, its sole writers being reset (`709`) and the
SERPER case (`2067`), and — decisively — **neither predicate reads it**
and neither idle arc consumes it (§1.1, §1.2). `ser_rx`'s top-of-function
read of `ser_per` therefore does not matter: it is dead on the quiescent
path, and on the non-quiescent path the half is not gated. The same
holds for `adkcon` (written at `648` and `1288`; read only in
`am_chipset_serial_tx` at `3259`, never in the tick). **D2's "not
invalidated, with the reason" list is correct and complete for SERPER,
ADKCON/UARTBRK, INTREQ/INTENA and the SERDATR read** (the last is a
`const` function, `1176-1193`, that writes nothing).

### 1.5 Placement, padding and the frozen prefixes (item 4)

`offsetof(am_chipset_t, den_hist) == 608`. The eleven serial scalars sit
at **380–395**, i.e. **inside** the frozen memcmp prefix compared by
`tests/machine/test_timing_master_clock.c:918-919` and
`tests/machine/test_denise_collisions.c:1251-1254`. Two consequences,
both favourable:

1. Declaring `ser_quiet` **after `den_hist`** is not a preference, it is
   required — D1 is right, and for the reason it gives.
2. Those two frozen assertions already prove, on today's ungated
   engine, that a NOP step leaves every serial scalar byte-for-byte
   unchanged. That is **independent corroboration of §1.1 and §1.2**
   from a suite frozen two releases before this one was conceived, and
   it is the strongest single piece of evidence in this review that the
   idle arcs are no-ops. Neither the ADR nor the Gate 0 record cites it;
   it is worth citing (O-8).

Padding: measured **five** bytes of tail padding after `den_spr_quiet`
(8050) in an 8056-byte, 8-aligned struct. With `ser_quiet` actually
inserted, `sizeof(am_chipset_t)` stays **8056** and `sizeof(am_machine_t)`
stays **1319000**. `src/hal/rpi4/main.c:114`'s `_Static_assert` holds.
**D5's HAL clause is correct and its "one more byte" is free** — and,
per D5's own rule, Gate 3 must still measure rather than quote me.

### 1.6 What the existing suites assert, and what trips (item 5)

- **`tests/machine/test_serial_uart.c`: 111 `CHECK(` occurrences** —
  the record's count is exact. Nine groups (`test_group1_registers`
  … `test_group9_diagrom_instrument`), so D4's "R0417's groups 2–7"
  names real functions.
- **Group 3 (UARTBRK, `789-840`)** traces a live transmission with the
  break toggled mid-word and then asserts the trailing samples read
  MARK. TX is non-quiescent for the whole word, and once quiescent
  `ser_tsr` stays `$0001` so the derived pin still reads 1 (or 0 under
  the mask). **Unchanged by the gate.**
- **Group 8 (`1171-1296`)** is the strongest existing regression: it
  drives `am_chipset_serial_rx` every colour clock of a full PAL frame
  on **two** machines, writes SERDAT periodically, and asserts whole-
  machine state equality plus a non-vacuity check
  (`ser_datr != 0 && intreq & RBF`). It also asserts the exact
  eleven-scalar reset posture (`1190-1197`). **All of it passes under
  an equivalence-preserving gate, and none of it needs modification.**
- **`tests/check_bus_discipline.sh`** — its fourth check concerns
  storage access; the UART makes none (`5532-5537`). **Not tripped.**
- **`tests/check_blitter_structure.sh` check (1)** greps
  `am_chipset_tick` for `ser_tick(chipset`. The call site at `8038` is
  untouched. **Not tripped.** Check (4) is a **field-name whitelist**
  of blitter scalars, so a new reset line for `ser_quiet` cannot trip
  it.
- **`tests/check_denise_structure.sh` checks (1)–(15)**, read as greps:
  all are keyed on `den_*` / `spr_*` / `clx*` names. **None tripped.**
- **The keyboard suites** (`test_cia_serial.c`, `test_am_kbd_model.c`)
  contain **no reference to any chipset serial field or to the seam** —
  see **B-1**.

**Whether a structural check is warranted:** this is a decision D5 does
not make, and under R0433's C-7 standard "no new check" must be
justified rather than assumed. See **C-4**, where I give my own
recommendation and the precedent for it.

### 1.7 The Gate 0 record (item 6)

**The best of the three gates' Gate 0 records, and I say so having tried
to break it.**

- **The sweep reproduces exactly.** Same pattern, same corpus: **42 of
  745**, and the 42 nodes are the same 42 the table lists — I compared
  the sets element by element, not by count. A-ii satisfied in the
  strong form.
- **The three quotations are verbatim.** node01A1: "*then N+1 color
  clocks occur between samples of the state of the input pin (for
  receive) or between transmissions of output bits (for transmit)*" ✓.
  node01A2: "*the receive circuitry expects to see one start bit, eight
  or nine data bits, and at least one stop bit*" ✓. node01A4:
  "*Immediately after you write the data into this register, the system
  will begin the transmission at the baud rate you selected.*" ✓. No
  paraphrase presented as quotation — the defect R0432's attempt 1
  found.
- **The false-positive dispositions are honest, and I checked the
  mechanism of each rather than the label.** node00A8/node00AA match on
  "*Horizontal stop, most significant bit*" / "*Horizontal start, most
  significant bit*" in the **ECS DIWHIGH** section — genuinely not
  serial. node0137 matches "*regardless of the start bit*" in the CIA
  one-shot timer text. node001E/node011B match "TxD" **inside
  `BLTxDAT`**; node0040/node00C7/node00C8 match "RxD" **inside
  `SPRxDATA`**; the disk-connector nodes match "RXD" in pin names.
  node0285 and node023F really are the T–Z index and the List of
  Tables. **Every disposition I sampled is correct.**
- **Gate 0 improved on the live register's own sketch.** The register's
  pre-registered expectation
  (`CUSTOM_CHIPSET_MILESTONE_STATE.md:534`) gives the TX predicate as
  two terms — "`ser_tx` idle iff `ser_dat == 0` and TSR idle". Gate 0
  added `ser_tx_cnt == 0` unprompted, citing R0432's B-1. That is the
  lesson actually learned rather than cited (O-3).
- The measurement figures check out against the primary record:
  `attribution.md` §7.2 `NO_SERIAL` saves **11.82 s**, 8.4% of BASE
  140.444 s; 11.82 s / 134,782,603 CCK = **87.7 ns/CCK** ✓; host
  0.168 s = **1.25 ns/CCK** of the established **62.77** base
  (`attribution.md` §4, the same figure ADR-0041 and ADR-0042 quote) ✓;
  factor **70×** ✓; §8.1's gated 23.531 s, floor 12.137 s, remaining
  **84.6 ns/CCK** ✓. `ranking.md` §A places the serial gate at **rank
  5**, so the record's "ranked fifth" is exact.

---

## 2. The Manifest's Priority Order (§7.3)

| priority | assessment |
|---|---|
| **1. Historical Fidelity** | **Satisfied, and doubly.** The gate is an *equivalence*: I re-derived it independently at every branch (§1.1–§1.4) and the modelled machine's state is bit-identical at every instant. And the release exists to serve §4.5.1/§17.7 — a machine at 0.27× that the two shipped gates lifted to 1.61× is a fidelity deficit being repaired, not an optimisation. The gate is keyed on the halves' own state, never on DMACON, so the engine header's "can run with every DMA channel off" (`5300`) stays literally true. |
| **2. Architectural Correctness** | **Satisfied.** Both bits are *pure functions of current state*, re-derived at the arc's own site, so each equals its definition at every inter-tick instant — strictly better than R0433's trajectory-dependent `den_spr_quiet`, and D-alternative (D) rejects the line-boundary shape for the right reason. Single owner, single re-derivation site per bit, two clear sites, both minimal and both verified complete. |
| **3. Maintainability** | **Weakened, and this is where every finding below lands.** The mechanism is eight lines and reads well. The *documentation around it* misnames a function (C-1), misnames a ratified convention (C-2), directs an amendment at the wrong decision of a ratified ADR (B-2), ships two sweep terms that match nothing (C-3), and rests a scenario and a mutation on a code path that does not exist (B-1). Under §11.1 the ADR outranks the implementation while the release is open, so these are not cosmetic: they are what a Gate 3 implementer would follow. |
| **4. Reproducibility** | **Satisfied in design.** The two-commit discipline (goldens from the unmodified engine in their own commit, parent recorded; reproduced byte for byte after) is the project's established instrument, used twice. The golden's columns — the eleven D1 scalars, `intreq & 0x0801` (TBE `0x0001` + RBF `0x0800`, macros verified at `am_chipset.h:1028-1029`), the derived TXD level, and `am_chipset_ipl` (exists, `am_chipset.h:2834`) — are exactly the observables the two arcs can move. Correctly, the golden does **not** carry `ser_quiet`: it cannot, being written by the pre-change engine, and the flag itself is covered by obligation 2's invariant instead. |
| **5. Performance** | **The strongest case of the three gates.** 87.7 ns/CCK on the reference target, 8.4% of the ungated machine and ~104% of the gated machine's entire remaining gap above the floor. Verified against `attribution.md` §7.2 and §8.1. The host proxy's 2% is what made this rank fifth; the target's 70× factor is why it ranks first now, and the ADR says so plainly. |
| **6. Development Convenience** | **Not invoked anywhere.** No shortcut is taken for the implementer's benefit; alternative (B)'s single-bit simplification is rejected on behavioural grounds. Correct. |

---

## 3. Architectural boundaries — which are touched, and how

| boundary | touched? | finding |
|---|---|---|
| **§14.2 Layer Responsibility** | **No.** | Everything is inside the machine layer (`src/machine/am_chipset.c`, `include/aminds/am_chipset.h`, `tests/`). The single HAL file in D5's list is conditional on a measured `sizeof` change; I measured it and there is none. No tools-side change. |
| **§14.3 No Leakage** | **Touched, and disposed.** A field that exists to make the *host* faster is, on its face, a host concern inside the model. It survives because it is a **pure function of modelled state**, deterministic, carried in `am_chipset_t` and therefore inside every cross-instance memcmp — two machines fed identical inputs from reset carry identical masks at every instant. That is exactly the disposition ADR-0041 D1 and ADR-0042 D1 were ratified on. Consistent, not novel. |
| **§14.4 HAL boundaries** | **No.** | ADR-0008's trigger is not fired: nothing calls a platform service. The only HAL coupling is the `_Static_assert` at `src/hal/rpi4/main.c:114`, which I verified holds with the field added. |
| **§15.6 State Ownership** | **Touched, satisfied.** | `ser_quiet` has exactly one authoritative owner (the chipset) and is written in exactly five places, all inside `am_chipset.c`: init, reset, the SERDAT case, the seam, and the two re-derivation helpers inside `ser_tick`. No other subsystem reads or writes it. |
| **§16.2 Component Isolation** | **No.** | The two UART halves stay isolated from each other and from every other engine; the gate adds no cross-engine read. |
| **§16.3 No Hidden Coupling** | **Touched — the live one.** | The gate makes `ser_tick`'s behaviour depend on a flag written at two *remote* sites, one of them a public API entry point. That is real coupling. It is admissible because it is explicit, documented at each site, single-owner and traceable — but "explicit" is a property that decays. This is precisely what a structural guard exists to hold in place, and it is why **C-4** is a decision and not a formality. |
| **§16.4 Component Communication / ordering** | **Touched, satisfied — and this is the release's best piece of work.** | ADR-0032's standing ordering-freedom guarantee is preserved, and D3 does not merely assert it: the disjointness in §1.4 makes it checkable. The Manifest's "must avoid relying on accidental execution ordering" is honoured — the re-derivations were *placed* so that no cross-half read exists, rather than found not to have one. |

---

## 4. Does this need a new ADR? (§7.5)

**Yes, and it has one.** By the project's own test — a new gating scalar
in `am_chipset_t`, a new invalidation surface (a public seam), and an
in-place amendment to a ratified ADR — this is squarely §7.5 territory,
and the R0432/R0433 precedent settles it: each of the two prior gates
took its own ADR. **ADR-0043 is the right vehicle and is correctly
scoped.** No *second* ADR is needed, and no existing ADR needs
superseding: ADR-0032 is *amended in place and dated*, not replaced,
because no arc, no convention and no observable changes. That
disposition is correct — but the amendment is currently aimed at the
wrong decision (**B-2**).

I record explicitly, per this project's convention of counting the
answer either way: **no additional ADR beyond ADR-0043**, and the reason
is that everything genuinely new in §0 is inside ADR-0043's own stated
scope.

---

## 5. Findings

### Blockers

#### B-1 (BLOCKER) — the keyboard does not use this seam; a golden scenario and a mutation detector rest on a path that does not exist

Four artifacts state or rely on the claim that the keyboard receive path
delivers bytes through `am_chipset_serial_rx`:

- ADR-0043 D4: "*the keyboard receive path's byte delivery through the
  seam (R0420's driver, as a scenario, not by modifying its suite)*"
  (`docs/adr/0043-serial-quiescence-gate.md:130-132`);
- ADR-0043 D5 obligation 8: "*the seam clear removed (a character never
  received — **R0420's path**)*" (`:184-185`);
- ADR-0043 alternative (B): "*the keyboard bridge drives the seam while
  the transmitter is at rest*" (`:196-197`);
- the Release Document: "*the R0419/R0420 keyboard suites (**which drive
  the seam**) unchanged and green*"
  (`releases/R0434_Serial_Quiescence_Gate/R0434_Serial_Quiescence_Gate.md:40`).

**The keyboard uses a different seam on a different chip.** R0419/R0420
deliver keyboard bits through **CIA-A's SP/CNT shift register**, entry
point `am_cia_serial_input(cia, sp_level, cnt_level)`
(`src/machine/am_cia.c:311`), which writes `cia->sp_ext` / `cia->cnt_ext`
and clocks `cia->sdr_shift` — Paula's UART is not involved at any point.
ADR-0034's own text confirms the split: it says a future *output*
direction "*takes the `am_chipset_serial_rx` shape*" and "**must NOT be
folded into R0419's input seam**"
(`docs/adr/0034-keyboard-serial-input-and-external-input-offload.md:145-146`).

I verified this by exhaustive grep, not by inference:
`am_chipset_serial_rx` has **zero** occurrences in
`tests/machine/test_am_kbd_model.c` and **zero** in
`tests/machine/test_cia_serial.c` (the single hit at
`test_cia_serial.c:85` is a *comment* citing the "any nonzero stores 1"
convention by name). Neither keyboard suite references **any**
`chipset->ser_*` field.

**Why this blocks rather than conditions.** Two of D5's own instruments
are void as written:

1. **D4's keyboard scenario cannot be built as described.** R0420's
   driver produces no `ser_rxd` transition, so a scenario built from it
   would exercise the RX half not at all — and would silently produce a
   golden in which the RX bit is quiescent for every record, looking
   like a pass.
2. **Obligation 8's named detector for "the seam clear removed" cannot
   fire.** R0420's path never calls the seam, so removing the seam's
   clear is invisible to it. This is the same class R0433's C-4 found
   (a mutation whose named detector does not exist), and here it guards
   *the release's single genuinely new invalidation surface* (§0(a)) —
   the one place with no sibling precedent.

**The decision survives; the evidence plan does not.** Alternative (B)'s
rejection still stands on its second, correct ground (DiagROM transmits
while nothing is received, so one bit would leave the idle half
ungated), and the seam clear is still necessary and still testable —
`test_serial_uart.c` groups 4, 5 and 8 drive the seam directly (six call
sites), and D4's own scenarios (iv) and (v) exercise it precisely.

**Bounded remediation.**
(a) Delete the keyboard scenario from D4, or replace it with a scenario
built on `test_serial_uart.c`'s own receive driver (`:367`) — a real
`am_chipset_serial_rx` caller.
(b) Re-point obligation 8's "seam clear removed" detector at scenario
(iv)/(v) and at group 4's end-to-end receive, which do call the seam.
(c) Correct alternative (B)'s first ground, keeping the second.
(d) Correct the Release Document's Constraints parenthetical: the
R0419/R0420 suites must stay green (they will, trivially), but not
because they drive this seam.
(e) Record in the Gate 0 record that Paula's UART and CIA-A's shift
register are distinct seams, so the confusion is not re-made.

#### B-2 (BLOCKER) — the in-place amendment is aimed at the wrong decision of a ratified ADR, and quotes a code comment as that ADR's text

ADR-0043's header states: "**Amends, in place and dated (at Gate 3):**
**ADR-0032** D6 (the tick: '*two halves that share a register pair and
nothing else, so the order between them is FREE*' …)"
(`docs/adr/0043-serial-quiescence-gate.md:13-19`), and repeats the
attribution at `:107` ("The order between the halves stays free
(ADR-0032 D6)") and `:216`.

Two errors, one compounding the other.

1. **ADR-0032 D6 is not the tick.** Reading ADR-0032's numbered
   decisions in full: D1 State (eleven scalars), D2 TX, D3 RX, D4
   SERDATR composition, D5 the TX observable and polling contract,
   **D6 = "Registers: SERDAT $030 W …, SERDATR $018 R …, SERPER $032 W
   … Three rows; ADKCON bit 11 consumed"**
   (`docs/adr/0032-serial-uart.md:166-172`), and **D7 = "No DMA, no
   slots … `ser_tick` with aud/dsk before `derive_ipl`; ordering among
   the three FREE …"** (`:181-186`). The ordering statement this
   release re-verifies is **D7**. Amending D6 would annotate the
   register-select table with a claim about tick ordering.
2. **The quoted sentence is not in ADR-0032 at all.** "*two halves that
   share a register pair and nothing else, so the order between them is
   FREE*" is the **code comment** at
   `src/machine/am_chipset.c:5524-5526`. A repository-wide grep for the
   phrase returns hits **only inside ADR-0043 itself**. So the header
   presents a source-file comment as the text of a ratified ADR.

**Why this blocks.** D5 lists "ADR-0032's annotation" among the files
Gate 3 will edit, and the "Amends, in place and dated" clause is the
instruction for that edit. Under §11.1 the approved ADR outranks the
implementation while the release is open; a Gate 3 executed as written
would deposit a dated amendment in the wrong decision of a ratified
document. That is a corruption of the architectural record, and it is
not self-correcting.

**Bounded remediation.** Re-point the Amends clause, `:107` and `:216`
at **ADR-0032 D7**; quote D7's own words ("*ordering among the three
FREE (disjoint state and INTREQ bits {0,11} vs {7-10} vs {1,12} …)*")
rather than the code comment, and cite the code comment separately and
as a code comment.

**And record the pre-existing mis-citation this inherits (O-6).** The
code comment itself opens "*ONE COLOUR CLOCK OF THE UART (ADR-0032
Decision 6)*" (`src/machine/am_chipset.c:5523`) — R0417's own error,
not this release's. Since D5 already has Gate 3 annotating that exact
comment block, correcting `Decision 6` → `Decision 7` in the same touch
is within the release's bounds and within §6.5 (it is the line being
edited, not incidental refactoring). Doing it here is cheaper than
leaving a known-wrong citation in the file that this ADR has just drawn
attention to.

### Conditions

#### C-1 — `am_chipset_serial_tx_level` does not exist

The function is **`am_chipset_serial_tx`**
(`include/aminds/am_chipset.h:3254`; defined at
`src/machine/am_chipset.c:3237`). `am_chipset_serial_tx_level` returns
zero hits repository-wide outside this release's own artifacts. Four
occurrences to correct: `docs/adr/0043-serial-quiescence-gate.md:84`
(D2's UARTBRK clause) and `:124` (D4's golden column), and
`releases/R0434_Serial_Quiescence_Gate/docs/research_gate0.md:43` and
`:113`. D4's golden specification names a column by a symbol a Gate 3
implementer cannot compile.

#### C-2 — the sampling-phase convention is **CC-28**, not "C-SR"

ADR-0032 D3 names it **CC-28** (`docs/adr/0032-serial-uart.md:114`,
`:250`); the code names it CC-28
(`src/machine/am_chipset.c:5423`, `:5426`); the live register carries it
as **CC-28** with its trigger and owner
(`CUSTOM_CHIPSET_MILESTONE_STATE.md:454`). "C-SR" appears **nowhere in
the repository except this release's three artifacts**:
`docs/adr/0043-serial-quiescence-gate.md:22`;
`releases/.../research_gate0.md:104` and `:161`;
`releases/.../R0434_Serial_Quiescence_Gate.md:31`. A convention referred
to by an unregistered name breaks the register's traceability, which is
the whole point of the register (§7.2, and the standing rule that every
residual carries an owner and a trigger). Correct all four to CC-28.
(ADR-0032's related overrun convention is **CC-29**, `:455`, if it is
ever cited.)

#### C-3 — two of D5's sweep terms match nothing

D5 asserts "No frozen suite changes — **verified by the sweep**" and
lists the terms (`:156-159`). Executed literally against
`src/machine/am_chipset.c`:

| term | hits in `am_chipset.c` | note |
|---|---|---|
| `order between them is FREE` | **0** | the comment wraps: "*so the order between them is\n * FREE*" (`:5525-5526`). Repository-wide it hits **only ADR-0043 itself**. |
| `every colour clock` | **0** | hits exist elsewhere (`test_serial_uart.c:592`, `:657`, `:819`, `:832`) but not in the file the sweep is for. |
| `ser_tick` | 4 | ✓ |
| `at rest` | 5 | ✓ |
| `hunting` | 2 | ✓ |
| `UARTBRK IS NOT HERE` | 1 | ✓ (`:5370`) |
| `every DMA channel off` | 1 | ✓ (`:5300`) |
| `am_chipset_serial_rx(` | 1 | ✓ |
| `chipset->ser_rx_prev` | 7 | ✓ |
| `chipset->ser_tx_cnt` | 6 | ✓ |
| `chipset->ser_dat =` | 5 | ✓ |

A sweep term that matches nothing does not fail loudly — it reports a
clean sweep. Replace the first with a wrap-tolerant term (e.g.
`order between them is`) and either drop the second or replace it with
one that exists. `ser_quiet` correctly returns 0 today (the field does
not exist yet); that one is fine.

#### C-4 — the structural-check decision is not made, and "no new check" must be justified

R0433 added check (15) to `tests/check_denise_structure.sh` precisely to
pin its flags' clear sites, and its Gate 2 recorded the standard that
**"no new check" is a conclusion to justify, not a default**. ADR-0043's
D5 does not mention the structural scripts at all — neither to add a
check nor to decline one.

**My recommendation, offered so the ADR has something concrete to adopt
or reject:** **no new script, and say why.** There is no serial
structural script; the three that exist
(`check_bus_discipline.sh`, `check_blitter_structure.sh`,
`check_denise_structure.sh`) are engine-specific, and creating a fourth
is new scope against §6.5. The closer precedent is **R0432**, which
added `aud_quiet` — a four-bit mask with a remote invalidation site —
and added **no** structural check, exactly because audio had no script
to extend. R0433's situation was the opposite: a script already existed,
and its Gate 2 had found a wrong clear site.

**But the constraint that check (15) protects is real here too**, and
§16.3 is the boundary most at risk (§3). So D5 should, in place of a
script, state the constraint explicitly and pin it in the new suite:
`ser_quiet` is **cleared in exactly two places** (the SERDAT case and
`am_chipset_serial_rx`) and **set in exactly four** (`am_chipset_init`,
`am_chipset_reset`, and the two re-derivation helpers, both called only
from `ser_tick`). Whichever way the decision goes, **record it and its
reason in D5** — that is the condition.

#### C-5 — obligation 2's post-reset assertion should name both reset paths

Obligation 2 requires `ser_quiet == 0x03` "*directly after
`am_chipset_reset`, no clock in between*". `am_chipset_reset` is public
(`include/aminds/am_chipset.h:2801`) and ticks nothing, so the check is
constructible — good. But **every existing suite composes through
`am_machine_reset`, which performs twenty colour clocks** (the
`den_units == 80` fact recorded at `include/aminds/am_chipset.h:2494-2498`).
The mask must be `0x03` after **both**, and it will be: across those
twenty clocks both halves are quiescent, so the gated engine skips them
and the ungated one no-ops. Say so, and assert both — otherwise the
release's own composition path is the one instant the obligation does
not cover. (This is R0433's C-3 class — the instant at which an
invariant is asserted — arriving in a much milder form.)

#### C-6 — obligation 7's host figure has no stated base, so it cannot be checked

Obligation 7 expects "*≈ 1 ns/CCK*". The historical base is 62.77 ns/CCK
(`attribution.md` §4), but that is the **pre-gate** host machine; after
R0432 (host −10%) and R0433 (host −57.5%) the host base is roughly a
third of it, so the same absolute saving is a materially different
percentage. State the base the before/after is measured against (the
post-R0433 `timed68k` Release figure, measured in the same session) and
the expected percentage. Otherwise a Gate 4 reader cannot tell a real
2% saving from run-to-run noise — and the ADR's own framing ("*a small
number labelled as the proxy's*") is right but unverifiable as written.
The target framing ("owed to RTF-3's campaign") is correct and matches
the R0432/R0433 ledger rows.

#### C-7 — the third TX term guards a whole bit interval, not "one clock", and the scenario that proves it tests only the last clock of it

Per §1.1: once the shift at `src/machine/am_chipset.c:5394` brings
`ser_tsr` to `$0001`, line `5395` reloads `ser_tx_cnt = RATE + 1`, and
for that entire interval — **372 colour clocks at the 9600-baud SERPER
the suite uses** — the first two predicate terms already hold while only
the third excludes quiescence.

Both artifacts describe this as one clock: ADR-0043 D1, "*the last bit's
exit leaves `ser_tx_cnt` at 1 for one clock*" (`:57-58`); Gate 0 F-SQ1,
"*the exit from the last bit leaves it at 1 for one clock*" (`:98-99`).
The term is correct and correctly included — this is a wrong
justification for a right decision, which under §7.2 still has to be
fixed, because the next reader will size the risk from the sentence.

Consequently **obligation 4 and scenario (iii) are under-specified**:
"*the TX bit is 0 on the clock the last stop bit's count reaches 1 and 1
on the next*" tests the final clock of a 372-clock window. Widen it:
the TX bit must be **0 for every clock of the final bit interval** and
1 on the clock the rest arc zeroes the count. That is the assertion that
actually kills the "drop `ser_tx_cnt == 0`" mutation robustly rather
than by one sample.

#### C-8 — two small precision repairs in D2

- "*the only writer of `ser_rxd` outside reset*" (`:72-73`) —
  `am_chipset_init` also writes it (`src/machine/am_chipset.c:267`).
  Read "outside reset and init", as the `ser_dat` bullet already does.
- D1 says "*Reset and init: 0x03 … each with its own line*" and is
  right to; D2's own bullet list names only reset. Align the two, since
  D2 is the list Gate 3 will work from. (R0432's rendering R-7 and
  R0433's rendering R-2 are the precedent that init is a required
  sibling site, not an optional one — `check_denise_structure.sh:145-149`
  records exactly this.)

### Observations (no action required)

- **O-1 — the Gate 0 record is the strongest of the three gates.** The
  42-node sweep reproduced node for node; three quotations verbatim;
  false-positive dispositions correct at the mechanism level, not just
  the label. Family A of the Gate 0 protocol is satisfied in its strong
  form (A-ii), A-iv-bis and A-iv-quater are stated, and Family B does
  not bind (no source conflict is claimed). B-1 and C-1/C-2 above are
  errors about the *model*, not about the corpus.
- **O-2 — the byte is free, measured.** With `ser_quiet` actually
  inserted after `den_spr_quiet`: `sizeof(am_chipset_t)` 8056 →
  **8056**, `sizeof(am_machine_t)` 1319000 → **1319000**. Gate 3 must
  still measure per D5's own rule; this is corroboration, not a
  substitute.
- **O-3 — Gate 0 improved on its own pre-registered sketch.** The live
  register (`CUSTOM_CHIPSET_MILESTONE_STATE.md:534`) gives the TX
  predicate as two terms; Gate 0 added the third, citing R0432's B-1.
  That is the lesson applied rather than quoted, and it is why the
  defect R0432's Gate 2 had to find is not present here.
- **O-4 — the ordering-freedom claim is structurally checkable, and I
  checked it.** §1.4's disjointness means D3's guarantee is a property
  of the write/read sets, not of inspection. Worth carrying into the
  ADR-0032 D7 annotation (per B-2) in that form.
- **O-5 — `am_chipset_serial_rx` has no in-tree caller in `src/`.** The
  RX half is driven only by tests today. The design remains correct if
  an in-tick bridge ever appears, for the reason given in §1.3.
- **O-6 — a pre-existing mis-citation this release inherits.**
  `src/machine/am_chipset.c:5523` cites "ADR-0032 Decision 6" for the
  tick; the ordering decision is D7. R0417's, not R0434's. Folded into
  B-2's remediation because Gate 3 is already editing that comment.
- **O-7 — neither settings file carries an `effortLevel` key.**
  `CLAUDE.md`'s statement that the user file "already forces
  `effortLevel: max` globally" remains untrue of the files as they
  stand — the same finding R0433's Gate 2 recorded as its O-8. Recorded
  again rather than assumed closed.
- **O-8 — two frozen assertions already corroborate the equivalence.**
  `test_timing_master_clock.c:918-919` and
  `test_denise_collisions.c:1251-1254` memcmp the struct prefix up to
  `offsetof(den_hist)` = 608, which contains all eleven serial scalars
  (380–395), and assert a NOP step leaves them unchanged. They prove on
  today's ungated engine that both idle arcs are no-ops. Neither
  artifact cites them; D4 would be stronger for doing so.
- **O-9 — the predicate's normalisation dependency is sound but
  unstated.** `ser_rx_prev == ser_rxd` is a raw byte comparison that is
  correct only because both fields are normalised to {0,1} at every
  write (§1.2). Nothing in D1 says so. One clause in D1 would make the
  next reader's check unnecessary.
- **O-10 — the SERDAT unconditional clear is the right call.** I
  verified the conditional store at `1971-1973` and confirmed the
  unconditional clear is safe (one extra no-op arc, bit restored by the
  re-derivation). D2's stated reason — a rule with no exception is the
  one a reader can verify — is sound and should not be revisited.

---

## 6. Should this go backward? (Gate 0 / Gate 1)

**Not to Gate 0.** The research is sound: the sweep reproduces, the
quotations are verbatim, the dispositions are honest, and the findings
F-SQ1–F-SQ4 are correct as engineering. Two line-edits are owed to the
record (C-1's two occurrences, C-2's two) and one addition (B-1(e)), but
the Gate 0 *work* does not need redoing.

**Yes to Gate 1, narrowly.** B-1 and B-2 are ADR repairs, and B-1
additionally touches one line of the Release Document. D4's scenario
list and D5's obligation 8 must be re-specified before Gate 3 can be
planned against them — that is the definition of a Gate 1 return. The
scope of the return is bounded and named: **D4's scenario list, D5's
obligations 4, 7 and 8, D5's sweep terms, D5's structural-check
decision, the Amends clause, and four naming corrections.** No decision
(D1's predicate, D2's invalidation set, D3's tick) needs to change.

---

## 7. Verdict

**PASS WITH CONDITIONS is not available; this is a FAIL with bounded
remediation** — **B-1** and **B-2**, plus conditions **C-1 … C-8**,
before Gate 2 is re-attempted.

I want to be precise about why, because the engineering deserves it.
**The mechanism is correct.** I re-derived the whole equivalence
independently — both predicates at every branch of both arcs, the
last-stop-bit window, the completion clock, the complete writer set of
all six predicate inputs, both invalidation sites including the Copper
path, the ordering-freedom disjointness, the struct placement and the
padding — and it holds at the level of machine state, not merely of
observable output. D1's predicate is right, including the third TX term
that R0432's lesson demanded and that the live register's own sketch had
missed. D2's invalidation set is complete and minimal. D3 preserves
ADR-0032's ordering guarantee, and preserves it by construction. On the
engineering alone this is the cleanest of the three gates, and its Gate
0 record is the best of the three.

**What fails is the evidence plan and the record.** B-1 puts a golden
scenario and a mutation detector on a code path that does not exist —
and not on any path, but on the one guarding the release's single
genuinely new invalidation surface, the public seam, the one place where
neither sibling ADR offers precedent. B-2 would deposit a dated
amendment in the wrong decision of a ratified ADR. Those are not
cosmetic under §11.1: the ADR is what Gate 3 executes.

**Is a second blind attempt warranted?** **Yes, but bounded** — and this
differs from R0432 and R0433, which each needed a full second pass
because attempt 1 found the *mechanism* wrong. Here the mechanism is
verified and should not be re-derived from scratch a second time; that
would be re-work, not review. Attempt 2 should be scoped to what the
remediation changes: **the revised D4 scenario list, D5's obligations 4,
7 and 8, the structural-check decision (C-4), and the re-pointed Amends
clause** — with the §1 derivations of this document taken as standing
unless the revision touches them. If the revision alters D1, D2 or D3 in
any way, that scoping lapses and attempt 2 must be full.

**Recommendation to Francesco.** ADR-0043 is **not yet ratifiable**. It
becomes ratifiable once B-1 and B-2 are repaired and C-1 … C-8 applied,
and I judge that a single revision pass — no re-research, no design
change. **One item is a decision rather than a repair: C-4**, whether
the two clear sites earn a structural guard. My recommendation is
recorded there (no new script; pin the constraint in the new suite and
say so in D5, on R0432's precedent rather than R0433's), but §16.3 is
the boundary at risk and the call is yours.

**This is a recommendation, not a gate-pass.** Approval of ADR-0043 and
of R0434's passage past Gate 2 rests with Francesco alone (Manifest
§6.3 and *Human and AI Collaboration*; Roadmap §3).
