# R0343 — Release-Specific Documentation

R0343 opens batch B9 with Table 8-7 (Shift/Rotate) — the campaign's
first batch whose published `n` is **computed at runtime** rather than
selected from fixed constants.

## The architecture question, and why it was answered from the ADR rather than escalated

Every batch from R0327 to R0342 published either a transcribed cell, a
cell composed with Table 8-1, or a selection among a small fixed set
of pre-computed constants (Bcc/STOP/DIVU at R0326, Scc at R0341). A
formula — `6+2n`, with `n` known only at execution time — is different
in kind, and it would have been easy to treat that difference as new
architecture and escalate to Gate 2.

Reading ADR-0014 settled it in the opposite direction, decisively.
Decision 1 defines `EXACT` as "values are the documented cell **or
formula**", and Decision 4 says in as many words: "count- and
mask-dependent forms use the documented formulas (**`6+2n`**, `12+4n`
with `n` supplied by the handler, **which alone knows it**)." Table
8-7's own formula is written into the ADR's text, and the ADR was
Accepted at R0326. R0343 is the first Release to *exercise* that
provision, not one that introduces it — and R0326 had already attached
one proof-set form of exactly this shape (`LSL.W #n,Dn`), complete with
the `AM_CPU_TIMING_SHIFT_REGISTER_*` macros this Release reuses.

That is the whole reason this batch needed no ADR, no new Class, and no
Gate 2: the question was already asked and answered, in writing, by the
architecture record. Checking the record beat reasoning from the shape
of the problem.

## The finding that actually mattered: `n` is the raw count, not the effective one

The genuine trap in this batch had nothing to do with publication
mechanism. Every register-count handler masks its count to six bits and
then branches to one of two `cpu->pc +=` paths — the first time in this
campaign a single handler has had two publication paths. It would be
natural to read that early return as "the count was zero, so charge the
base."

For ASL/ASR/LSL/LSR and ROL/ROR that reading is correct. For ROXL and
ROXR it is badly wrong. Those handlers compute
`shift = orig_shift % 9` (Byte), `% 17` (Word), `% 33` (Long) — the
rotate period including the X bit — and take the early return whenever
`shift` is zero. So `ROXL.B D1,D0` with `D1 = 9` performs **no net
rotation at all** and yet costs `6 + 2·9 = 24` clocks, because the
hardware really performs nine rotate steps. At `D1 = 63` on a Long the
gap between the naive and correct readings is 126 clocks.

The implementation therefore passes the raw masked count on *both*
paths, never the reduced `shift`. And because a claim like that is
worth exactly as much as its test, the periods are asserted explicitly
per size for both ROXL and ROXR, and the instrumented cross-check
confirms real bus access stays `(1/0)` in each case. This is what the
No Fabricated Knowledge principle (Manifest Sec 6.4) looks like when it
bites: the wrong value would have passed a less curious test suite
silently.

## One printed row, one set of constants

Table 8-6 prints a separate row per mnemonic, so R0338 gave CLR, NEG,
NEGX and NOT their own constants even though the numbers were
identical. Table 8-7 prints **one** row covering all eight shift and
rotate mnemonics, so this Release stores one set of constants for all
eight. That is not a shortcut; it is ADR-0014 Decision 4's "data
representation mirrors the source's own shape" applied literally, and
it is why the two batches look different despite both attaching
single-operand memory forms.

## A word on the one structural addition, and the one thing left alone

This Release adds a single file-local static helper,
`timing_publish_shift_register`, beside the existing
`timing_publish_cell`. Without it, 71 register call sites would each
carry a copy of the same multi-line arithmetic. It introduces no type,
no header change and no CPU state.

`handle_lsl_w_dn` — R0326's proof-set form — was deliberately **not**
refactored to use it. Its row was already gated `1u` and already
correct, so changing it would be incidental refactoring inside a
feature Release, which Manifest Sec 6.5 forbids. The small
inconsistency of one handler publishing inline while its 47 siblings
call a helper is the honest price of that rule, and is recorded here
rather than quietly tidied away.

## Placeholder succession, now on its fourth hop

`MOVE.L (An),Dn` (R0327) → `CLR.W` (R0338) → `TST.W` (R0342) →
`ASL.W (An)` → **`CMPM.W (An)+,(An)+`** here. One constraint sharpened
this time: the trapped-form test needs an operand access that really
faults at an odd address, and a **byte** access never does — so the
successor had to be a word or long memory form, not merely any
un-attached one. `CMPM.W` (Table 8-11) qualifies and is confirmed
gated `0`. Table 8-8, the next batch, does not touch it, so no swap is
due next Release.
