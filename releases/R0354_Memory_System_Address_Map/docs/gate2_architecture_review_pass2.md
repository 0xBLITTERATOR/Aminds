# R0354 — Gate 2 Architecture Review (independent second pass, blind)

**Release:** R0354_Memory_System_Address_Map (design-only; ADR-0016 Proposed)
**Milestone:** Memory System (opened 2026-08-24) · **Manifest** 1.3 · **Roadmap** 1.3
**Date:** 2026-08-24
**Under review:** `docs/research_memory_system_ground_truth.md`,
`docs/memory_system_architecture.md`, `docs/adr/0016-historical-address-map.md`
(Proposed, 9 decisions), `R0354_Memory_System_Address_Map.md`
**Authority:** this is a recommendation for Francesco's approval, never a
gate-pass. Final authority over architecture and release approval is his
(Manifest Preface, *Human and AI Collaboration*; Roadmap §3).

---

## 0. Model, effort, and blindness statement (No Magic, §7.2)

Read from the settings actually in force rather than assumed:

- `/home/francesco/projects/Aminds/.claude/settings.json` carries a
  `permissions` block **and nothing else** — no `model`, no
  `fallbackModel`. The Machine Timing design-phase pin is **closed**, as
  the invoking session stated and as the file itself confirms.
- `/home/francesco/.claude/settings.json` carries
  `"model": "claude-fable-5[1m]"` and `"effortLevel": "max"` — Francesco's
  own session-level choice.
- This subagent's frontmatter `model:` takes precedence over the session
  model. This Gate therefore ran on its **ordinary frontmatter default,
  Opus** (`claude-opus-5`), at **effort Max** (inherited from the
  user-level global). No fallback was observed in this invocation; none
  was requested. The Gate Model Policy's rule-13 escalation is satisfied:
  Gate 0 found genuinely new architecture, and this Gate ran on Opus
  through the named subagent.
- The `effortLevel: "xhigh"` / "max" naming discrepancy flagged at R0326
  and still carried in `MACHINE_TIMING_MILESTONE_STATE.md` (pending item 3)
  is **resolved in this session's reading**: the user-level file now
  literally reads `"effortLevel": "max"`. Recording it so the open item
  can be closed rather than carried forward indefinitely.

**Blindness.** `releases/R0354_Memory_System_Address_Map/docs/gate2_architecture_review.md`
(pass 1) was not opened, grepped, or summarised at any point before the
verdict in §10 below was written and frozen. The reconciliation appendix
was written afterwards and adds nothing to the verdict or to the
condition set, which are the union's independent half.

---

## 0.1 Verification results recorded before the report

Every claim in §§1–9 that could be checked against the code or the
sources was checked. The checks and their outcomes:

**V1 — The twelve accessors and their contracts.** Read in full:
`include/aminds/am_memory.h`, `src/machine/am_memory.c`. Six timed
accessors (`am_memory_read8/16/32`, `am_memory_write8/16/32`) and the
six-member storage sextet, sharing four `storage_load/store` primitives
and three `in_range8/16/32` predicates. Both paths reject exactly the
same addresses today; that identity is structural, not documented-only.
`sizeof(am_memory_t)` measured = **1,040 bytes**; `sizeof(am_machine_t)`
= **1,208 bytes**.

**V2 — `am_bus_cpu_cycle`'s signature and call sites.** Exactly **one**
production call site: `src/machine/am_memory.c:76`, inside the static
helper `bus_cycle()`. Three further references in
`tests/machine/test_machine_timed_bus.c` (argument validation, including
`(am_bus_width_t)7` rejected). ADR-0016 Decision 3's claim that "call
sites [are] confined to `am_memory.c`" is **correct and verified** — with
the caveat in Condition 7 about the test that asserts width validation.

**V3 — ADR-0015 Decision 9's normative reset trace under an
UNCONDITIONED class. VERIFIED TO SURVIVE, empirically.** I rebuilt
`am_bus.c` with `cpu_slot_is_eligible()` forced to `return 1` — the exact
behavioural shape ADR-0016 Decision 3 assigns to `UNCONDITIONED` (settle
debt, skip the eligibility loop, grant immediately, still 2 CCK) — and
ran `test_machine_timed_bus.c` against it. `test_reset_ends_at_the_
documented_reset_cost` passes **unchanged, every assertion**: `cck == 20`,
`hpos == 20`, `vpos == 0`, `frame == 0`, `cpu_word_cycles == 0`,
`cycle_cck_debt == 0`.

The arithmetic behind the result, worked explicitly because the ADR does
not work it: reset enters `am_cpu_reset` at `hpos == 0`, an even slot.
Each granted word cycle costs exactly 2 CCK, and 2 preserves `hpos`
parity within a line. The four vector-fetch cycles therefore land at
`hpos` 0, 2, 4, 6 **whether or not the eligibility test is applied** —
the arbitrated path never pays a denial in this trace, so the arbitrated
and unconditioned traces coincide exactly. Settling the fourth grant's
debt reaches `cck == 8`; `am_bus_instruction_boundary(bus, 40)` computes
`documented_cck = 20`, `granted_cck = 4 × 2 = 8`, remainder 12; 8 + 12 =
20. The normative trace is safe.

**The coincidence is contingent, and the ADR should say so.** It holds
only because reset begins phase-aligned and consists solely of
back-to-back 2-CCK cycles. Under the overlay the four fetches are
ROM-classed, i.e. unconditioned — so the trace that survives is the one
that would have been produced anyway. Condition 12 asks for this to be
stated rather than left to be rediscovered.

Running the same forced-eligible build across the whole timed-bus suite
shows exactly **3** assertions that depend on denials occurring, all
three explicitly testing H-3's parity wait
(`test_bsr_charges_nine_and_the_next_step_pays_the_parity_wait`,
`test_a_32_bit_access_is_two_word_cycles_low_address_first`). They use
`PROGRAM_BASE = 0x100` and `INITIAL_SSP = 0x300`, which remain
chip-RAM/arbitrated once the overlay is off, so they survive ADR-0016 —
but only with the overlay cleared. See Finding F3.

**V4 — `handle_reset`'s current body.** `src/machine/am_cpu.c:52501`.
Signature `(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)` —
`memory` is **non-const**, so ADR-0016 Decision 5's one-line
`am_memory_set_overlay(memory, 1)` compiles with no signature change.
Body today: supervisor enforcement, `cpu->pc += 2u`,
`timing_publish_cell(... k_timing_reset)`. Decision 5's edit is as
surgical as claimed. The architectural objection is not to its size (see
Finding F6).

**V5 — The test tree's dependence on the interim store's range errors.
This is the largest single finding of this pass, and it is measured, not
estimated.** Static analysis first: **421 test functions across 54 files**
inject an out-of-range address (`0x3FE`, `0x3FF`, `0x400`, or
`AM_MEMORY_INTERIM_SIZE`) into a CPU register/SP *and* assert
`AM_ERROR_INVALID_ARGUMENT`. Then empirically: I rebuilt the whole
machine library against a header in which `AM_MEMORY_INTERIM_SIZE` is
`512u*1024u` — the mildest possible approximation of Decision 1, changing
only the store's extent and touching neither masking, nor
unmapped-reads-zero, nor the overlay — compiled all 117 suites against it
and ran them:

| | Baseline (1 KB store) | Store enlarged to 512 KB |
|---|---|---|
| Suites with failing assertions | 0 | **41** |
| Failing assertions | 0 | **1,123** |
| Passing assertions in those suites | — | 21,175 |

Worst offenders: `test_cpu_move` 162, `test_cpu_or` 152, `test_cpu_and`
144, `test_cpu_sub` 132, `test_cpu_add` 119, `test_cpu_cmp` 76. Against
the frozen regression baseline recorded in
`MACHINE_TIMING_MILESTONE_STATE.md` (**23,797 PASS / 0 FAIL**), that is
**~4.7% of the entire suite**, and it is a **lower bound**: 24-bit
masking, unmapped-returns-zero and the overlay each break further
assertions this experiment could not model.

The failures are not vacuous-test failures. They are hard failures of the
form:

```
test_add_l_ai_read_failure_leaves_cpu_completely_unchanged
  [FAIL] the source read fails when A0 is out of Memory's own range
  [FAIL] cpu state is completely unchanged
```

Because `$3FE`/`$400` become perfectly valid chip RAM, the instruction
now *succeeds*, mutates CCR and PC, and the `memcmp(&before, &cpu, …)`
atomicity assertion fails with it.

**V6 — The composed suites' seed/reset/step ordering versus
overlay-at-reset.** `tests/machine/test_machine_timed_bus.c:166`:

```c
static void seed_machine(am_machine_t *m)
{
    am_machine_init(m);
    am_memory_storage_write32(&m->memory, 0x00000000u, INITIAL_SSP);
    am_memory_storage_write32(&m->memory, 0x00000004u, PROGRAM_BASE);
}
```

Seed **then** reset. `am_machine_reset` runs
timing → chipset → **memory** → bus → cpu, so under Decision 4
`am_memory_reset` asserts the overlay *inside the same call*, before
`am_cpu_reset`'s vector fetches. See Finding F3: Decision 8's stated
remedy does not work for this ordering.

**V7 — `am_memory_t`'s size growth against real stack usage.**
Projected `sizeof(am_memory_t)` = **786,452 B** (768 KiB of arrays +
overlay + bus pointer + `initialized`); `sizeof(am_machine_t)` =
**786,620 B**. ADR-0016's "≈770 KB" is the right order; the precise
figure is 768 KiB of storage. Host: `ulimit -s` = 8,192 KiB;
**9,948 test functions** declare a stack-local `am_memory_t` or
`am_machine_t`; the worst case is **4 instances in one function**
(`test_cpu_roxr.c`, `test_cpu_roxl.c`, `test_machine_boundary_poll.c`'s
`test_reset_zeroes_the_new_state_and_the_bench_posture_survives`) ≈
**3.0 MiB**, i.e. 2.6× headroom under the default limit and none at all
under a 1 MiB CI limit. **Target: `src/hal/rpi4/link.ld` reserves
`. = . + 0x4000` — a hard 16 KiB stack**, with no guard page and `.bss`
immediately below it. A single stack-local `am_machine_t` on the target
would be **48× the entire stack**. See Condition 10.

**V8 — 24-bit masking against `am_cpu.c`'s address arithmetic and the
address-error path.** `am_cpu_raise_address_error` (line 1721) pushes the
**full 32-bit** `fault_address` into the Group-0 frame. Masking inside
Memory leaves that untouched, which is correct: the 68000 pushes the
32-bit access address while only A23–A1 leave the chip. The alignment
wrappers `data_read16/32`, `data_write16/32` (lines 2029–2073) test
`address & 1u` on the CPU's own 32-bit value, before Memory is
consulted — also untouched by masking, and ADR-0011's boundary reasoning
("alignment is a CPU bus property, not a RAM property") stands unchanged.
**Two consequences the ADR does not state**, both in Condition 6: which
address reaches `am_bus_cpu_cycle`, and what a multi-word access does at
the top of the space (`in_range32`'s wrap guard disappears with the range
check; a longword at `$FFFFFE` must read `$FFFFFE` then wrap to
`$000000`, which only happens if **each cycle's** address is masked, not
just the accessor's entry address).

A second, quieter consequence: with `$FFFFF2` decoding to the ROM window
and ROM writes ignored (H-M5), `am_cpu_raise_address_error` invoked with
`ssp == 0` — exactly the state a reset from an empty ROM produces —
**silently completes** its five frame pushes into a window that discards
them, where today it returns `AM_ERROR_INVALID_ARGUMENT` and leaves the
CPU untouched. That is historically right and architecturally intended,
and it is a further instance of the failure-injection lever disappearing
(Condition 2).

**V9 — Source fidelity.** Every quotation in the research record was
checked against the fetched nodes in the session scratchpad and against
`um.txt`. Results in §2.

**V10 — Structural discipline.** `tests/check_bus_discipline.sh` checks
(i) `am_cpu.c` contains zero `am_memory_storage_*` calls and (ii)
`am_chipset.c` contains zero `am_cpu` references. ADR-0016 Decision 5's
`am_memory_set_overlay` call from `am_cpu.c` passes check (i) — it is not
a storage-sextet call — but it is a **new kind** of CPU→Memory call, and
check (i) will not notice. See Finding F6.

---

## 1. What is genuinely new

Gate 0's escalation finding is not re-litigated. Stated precisely, so the
conditions below can be aimed at it, four things in this release have no
precedent anywhere in R0001–R0353:

1. **A stateful address decode.** Every memory decode in this codebase
   to date has been a pure function of the address: one flat array, one
   bounds test. ADR-0016 introduces a decode whose result depends on
   machine state (`overlay`), and whose result differs **between the two
   access paths over the same storage** (the CPU's timed path honours the
   overlay; the storage sextet does not). The twelve accessors have been
   byte-identical in their address behaviour since R0352 built them that
   way deliberately; Decision 4 ends that identity. This is the single
   most novel structural fact in the release.

2. **New CPU-visible machine state with a non-CPU owner and a
   not-yet-existing driver.** `overlay` is memory-map state that the CPU
   can observe (its fetches change), that Memory owns, that machine reset
   asserts, that the RESET *instruction* asserts, and whose clearing
   policy belongs to a component (CIAA) that will not exist for another
   milestone. Nothing in the project has previously had that shape:
   `cpu->stopped` (R0353) is CPU state with CPU writers; `bus->prev_ipl`
   is bus state with a machine writer; both have their owner and their
   driver in the same release.

3. **A second access-timing class on the bus.** Since R0352 every CPU bus
   cycle has been arbitrated identically. `am_bus_access_class_t`
   introduces the first *classification* of bus cycles, and with it the
   first case in which the arbiter's answer depends on something other
   than `hpos`. It also amends the signature ADR-0015 Decision 1 fixed —
   the first amendment of a Machine Timing contract from outside that
   milestone.

4. **A host-level ingestion path into machine storage.**
   `am_memory_load_rom` is the first API in the project that puts
   *externally sourced bytes* into the machine model. Every byte in
   `am_memory_t` to date arrived through an accessor. This is a new
   surface at the platform/model boundary (§14.3, §14.4) even though the
   ADR treats it as plumbing.

What is **not** new, and correctly presented as not new: the ownership
claim itself. Manifest §15.6 already assigns "address mapping" and
"access rules" to the Memory subsystem by name. ADR-0016 Decision 9 is
restatement, not invention, and is right to say so.

---

## 2. Source-fidelity audit of the research record (§6.4, §7.2)

Verified directly against `<scratchpad>/ahrm/node00D3.html`, `node0171.html`,
`node012E.html`, `node012F.html`, `node0005.html`, `node0060.html`, and
`<scratchpad>/um.txt`.

### 2.1 Verified correct

- **F-M2's three quotations from node0171** — all three verbatim,
  including "Software must assume that memory is not available." ✔
- **F-M3's CIAA PRA line** — `BFE001 pra /FIR1 /FIR0 /RDY /TK0 /WPRO
  /CHNG /LED OVL` is verbatim from node012E; OVL is bit 0. ✔ node012F's
  RS3–RS0 16-register map is as described. ✔
- **F-M5's UM quotations.** I initially suspected a fabricated quote,
  because `um.txt` §2 reads "Address Bus (A23–A0) This **24-bit**,
  unidirectional, three-state bus…". The record's "(A23–A1) … **23-bit**"
  wording exists verbatim at **UM §3.1** — the sole occurrence of
  "23-bit" in the file. **The record is correct and my suspicion was
  wrong.** Recorded here because a future reader will hit the same
  apparent contradiction: the manual prints both, the family figures
  showing A23–A0 for parts (MC68HC001, MC68EC000) that have an A0 pin.
  Condition 13(c) asks only that the record note the coexistence, not
  that it change the quote.
- **F-M1's window rows** — every printed range matches node00D3. ✔
- **A500 = 512 KB base chip RAM** and slow RAM at `$00C0 0000` — both
  confirmed by node0005, supporting §4's provisional configuration. ✔

### 2.2 Defects found

- **(a) F-M1 drops a printed row.** node00D3's actual structure is an
  outer row **`C0 0000 - DF EFFF  Reserved. Do not use.`** with four
  sub-rows bracketed inside it. The record's table promotes the four
  sub-rows to top level and **deletes the outer row**, in a table
  presented as the AHRM's "own words". The deletion also hides the
  source's own internal anomaly — the last bracketed sub-row
  (`DF F000 - DF FFFF`) lies *outside* the bracket's stated range. A
  transcription that silently normalises a source anomaly is the
  beginning of a fabricated fact (§6.4).
- **(b) F-M4's elision removes a load-bearing qualifier.** node0005 reads
  "…the custom chips can block processor access to slow memory **in the
  higher resolution video modes**." The record's quote stops at "slow
  memory". The qualifier is exactly the kind of scope limit a contention
  model must carry.
- **(c) F-M4 extends the source to a region the source never mentions.**
  The record concludes the arbitrated class covers "chip RAM, slow RAM,
  and — being on the chip bus — the custom registers". node0005 says
  nothing whatever about the custom registers. The em-dash clause is a
  (very probably correct) inference, presented inside a finding labelled
  "restated". ADR-0016 Decision 2 then cites **F-M4** as the authority
  for "Custom-register window is arbitrated (chip bus, F-M4)". Under the
  project's own F-13 discipline — a stated-reasoning inference must be
  labelled as one — this must move to an H-item or an explicitly labelled
  inference. Condition 8.
- **(d) F-M6 paraphrases addresses the source does not print.** The
  record says Appendix B "is the per-register address list (DFF000
  BLTDDAT, DFF002 DMACONR, …)". node0060 prints **offsets** — `BLTDDAT
  & *000`, `DMACONR *002` — never `$DFFxxx`. Minor, but the record's own
  standard is verbatim.
- **(e) Two quotations drop interior sentences without ellipsis.**
  node0171's "The value of the ID code may change in the future." (inside
  the ROM-header quote) and "Since RAM may not be available, special care
  is needed to write reboot code that will reliably reboot all Amiga
  models." (immediately after the RESET-instruction quote). The second is
  not cosmetic: it is the source's own strongest support for H-M6's
  writes-ignored convention, and dropping it weakens the record where it
  is strongest.
- **(f) The CIA decode stride is not recorded.** node012E shows CIAA at
  `BFE001, BFE101, …, BFEF01` and CIAB at `BFD000, BFD100, …, BFDF00` —
  a **$100 stride**, i.e. the register select is address bits A8–A11,
  which is what node00D3's "underlined digit" means. The record says only
  "address bits within the printed windows". ADR-0016 then names the CIA
  windows without numeric bounds at all. Condition 5.
- **(g) A gap in the map is not registered.** node00D3 covers
  `A0 0000 - BE FFFF` then jumps to `BF D000`. **`$BF0000–$BFCFFF` is
  named by no row.** It falls to H-M1 by default, which is fine — but a
  map document should say that the source leaves it unnamed rather than
  let the resolver silently swallow it.

None of (a)–(g) changes a decision's direction. All of them are the class
of defect that, uncorrected, becomes "the map says so" three milestones
later with no way back to the source.

---

## 3. Findings

### F1 — The blast radius is under-stated by roughly two orders of magnitude, and it is a loss of validation, not of bookkeeping

ADR-0016 Decision 8 reads: "suites asserting the interim store's 1 KB
bound are revised with cause (addresses ≥ $400 become valid chip RAM;
range host-errors vanish per Decision 1)". The research record §5(5) is
similar: "suites that assert the interim store's 1 KB bound
(arguments-validation tests) need disclosed revisions".

Measured (V5): **1,123 assertions in 41 suites** fail from the size change
alone; **421 test functions in 54 files** are structurally coupled to the
range error. These are **not** arguments-validation tests. Their names say
what they are: `*_read_failure_leaves_cpu_completely_unchanged`,
`*_destination_operation_failure_leaves_cpu_completely_unchanged`,
`test_a_failing_memory_access_leaves_the_cpu_untouched`. They validate a
**real machine property** — an instruction whose memory access fails
mid-way leaves `am_cpu_t` byte-for-byte unchanged — which the project has
asserted since R0025 and which ADR-0015 Decision 2 elevated into the
accessor-atomicity contract ("a rejected access advances no machine time,
and a partial transfer is impossible by construction").

Decision 1 removes the **only bench-reachable lever** for inducing that
failure. After it, on a bench `am_memory_t`, every even address in the
16 MB space succeeds; the sole remaining failure mode is
`AM_ERROR_NOT_INITIALIZED`, which cannot be reached mid-instruction
because the opcode fetch would fail first and the test could not seed the
opcode at all.

This is a §24.2 event. Not because the *host* error code is machine
behaviour — it is not; real hardware has no such error — but because
"previously validated machine behaviour" (failure atomicity) loses its
means of validation. §24.2 requires the new approach to "preserve
existing validated behavior or explicitly redefine it through a
controlled release". Silently deleting 421 tests does neither.

**There is a project-precedented remedy, and the ADR should name it.**
`tests/machine/test_cpu_timing_access_count.c` already intercepts all six
accessors with `-Wl,--wrap` (`CMakeLists.txt:1040-1046`), documented in
its own source as "Test-local; nothing in the machine model knows it
exists" — which is exactly §15.7's requirement that validation mechanisms
not become part of the machine model. A wrapper that returns
`AM_ERROR_INVALID_ARGUMENT` on the Nth access preserves every one of the
421 tests as a *mechanical* edit, with the injected failure no longer
tied to an address that is about to become valid RAM. Condition 2.

### F2 — R0355 as scoped is at least four architectural concepts and cannot be human-scale

`memory_system_architecture.md` §6 proposes one implementation release
carrying: region decode + chip/ROM storage + overlay + conventions
H-M1/3/4/5/6 + timing classes (H-4) + ROM load + the RESET-instruction
overlay hook + "disclosed suite revisions".

Against Roadmap §10, *Incremental Progress*: "Every Release introduces
exactly one new architectural concept." §1 above counts four genuinely
new concepts, and they are separable: the map does not need the overlay;
the overlay does not need the access class; the access class is a Bus
change that amends a Machine Timing contract.

Against Roadmap §10, *Human-Scale Increments*: "small enough that its
Bare-Metal Target Validation can be performed, hands-on, by the project's
non-expert human owner." A release that rewrites 421 test functions
across 54 files while changing three modules and one inter-component
signature is not that release, on any reading.

Precedent is directly on point: ADR-0015 Decision 11 split its own
implementation into R0352 and R0353 for exactly this reason, and ADR-0013
had instructed it to weigh the split. ADR-0016 does not weigh it at all —
§6's table simply asserts one release. Condition 1.

### F3 — Decision 8's composed-suite remedy does not work, because `am_memory_reset` re-asserts the overlay inside `am_machine_reset`

Decision 8 offers composed suites "either one `am_memory_set_overlay(m,
0)` line (standing in for Kickstart's own first act, per F-M3) or a
synthetic ROM."

The suites' actual shape (V6) is **seed, then reset**. `seed_machine()`
writes the vectors through the storage path, then the test calls
`am_machine_reset`, whose order is timing → chipset → **memory** → bus →
cpu. Decision 4 puts the overlay assertion in `am_memory_reset`. So:

- clearing the overlay *before* `am_machine_reset` is **undone inside the
  same call**, three steps before the CPU's vector fetches;
- clearing it *after* `am_machine_reset` is too late — `am_cpu_reset` has
  already read `rom[]` (all zeros in an unloaded ROM), so `ssp = 0`,
  `pc = 0`, and `test_reset_ends_at_the_documented_reset_cost`'s
  `m.cpu.pc == PROGRAM_BASE && m.cpu.ssp == INITIAL_SSP` fails;
- loading a synthetic ROM fixes the vectors, but the **program** at
  `PROGRAM_BASE = 0x100` is also inside `$000000–$03FFFF` and is
  therefore hidden by the overlay too. Every stepping test in the suite
  would fetch its opcodes from ROM, not from the seeded chip RAM.

So the correct remedy is a **pair**: a synthetic ROM carrying F-M2's
ID/JMP/entry layout *and* an explicit `am_memory_set_overlay(&m.memory,
0)` after `am_machine_reset` before stepping (which is precisely what
Kickstart does, and is untimed so it costs no CCK) — with
`test_reset_ends_at_the_documented_reset_cost`'s SSP/PC assertions
rewritten against the ROM's own first two longwords rather than against
`INITIAL_SSP`/`PROGRAM_BASE`.

This is not a drafting quibble. Decision 8 as written would send R0355's
implementer down a path that cannot work, and the failure would surface
only at Gate 4. Condition 3.

### F4 — Decision 3 does not say whether an UNCONDITIONED cycle counts toward `cpu_word_cycles`, and the boundary charge is wrong either way it is guessed

`am_bus_instruction_boundary` computes
`remainder = published_n/2 − 2 × cpu_word_cycles`. Worked for a
ROM-resident NOP (`n = 4`, one word fetch):

- if UNCONDITIONED **increments** `cpu_word_cycles`: granted 2 CCK,
  remainder 2 − 2 = 0, total **2 CCK** ✔ (the documented cost);
- if it **does not**: granted 2 CCK are still consumed as debt, remainder
  = 2 − 0 = 2, total **4 CCK** ✘ — every ROM-resident instruction charged
  at double its documented cost.

It must increment. The ADR is silent, and this is the arithmetic core of
the whole class mechanism. Condition 4.

A second silence in the same decision: `am_bus_cpu_cycle` today rejects
an out-of-enum `width` explicitly ("any other value is rejected, never
defaulted or clamped") and a test asserts it with `(am_bus_width_t)7`.
The new `cls` parameter needs the identical posture and the identical
test. Condition 7.

### F5 — The storage sextet's behaviour on non-storage regions is undefined, and the silent-seeding failure mode is dangerous

Decision 2 says "One shared resolver feeds all twelve accessors". Decision
4 says only that "the storage path ignores the overlay". Nothing says what
`am_memory_storage_write16(m, 0xDFF000, x)` does. Following the resolver,
it hits `DEVICE_PLACEHOLDER` and the write is **ignored**.

For the timed path that is right: hardware is silent. For the storage
path it is a trap. That path's three documented users are DMA
participants, **composed-machine test seeding**, and observation. A suite
that seeds a program at an address which turns out to fall in a device or
unmapped window would seed **nothing**, silently, and then fail somewhere
else entirely. Given that R0355 must re-seed dozens of suites at new
addresses (F1), the probability of this happening is not small.

The paths are already asymmetric by design (the timed one consults the
bus, the untimed one cannot). Making them asymmetric in their *error*
posture too — hardware-silent on the timed path, loud on the seeding path
— is consistent with §7.2 and with §15.7's "observation must not modify
execution behaviour". Condition 7.

### F6 — Decision 5 routes a CIA effect through the CPU, bypassing the component that actually causes it

Historically the chain is: RESET instruction → RESET line asserted →
peripherals reset → CIAA's PRA returns to its reset state → the overlay
comes back. node0171 says so in the CPU's own terms ("All memory and
AUTOCONFIG cards disappear"), and Decision 9 correctly assigns the
overlay's *clearing policy* to the CIA window's future owner.

Decision 5 nonetheless wires the *asserting* half directly:
`handle_reset` → `am_memory_set_overlay`. That is a CPU reaching across
an absent component to produce that component's effect — §16.3's "implicit
communication paths" and §14.2's "a layer must not bypass another layer".
`check_bus_discipline.sh` will not catch it, because it only forbids
`am_memory_storage_*` calls from `am_cpu.c` (V10).

I do **not** recommend inventing a reset-line abstraction now: with no
CIA there is nothing to route through, and building one would be exactly
the speculative complexity ADR-0004 and ADR-0005 declined twice. The
correct treatment is the one this project has used before — take the
shortcut, **name the component it bypasses**, and register the
re-routing obligation where it will be needed. Decision 5 currently says
only that "its other board effects (device resets) are noted for the
Custom Chipset milestone", which describes the *effects* left out, not
the *path* taken. Condition 9.

Two smaller companions to the same condition. First, ADR-0016 states
twice that bench init leaving the overlay OFF means "every existing bench
suite unchanged" / "every existing CPU suite keeps its semantics
untouched". Decision 5 makes that false in principle: a bench suite that
executes RESET turns the overlay **on** for the rest of that
`am_memory_t`'s life, changing what every subsequent low-address access
returns. I checked `test_cpu_reset_stop.c`; today's four RESET tests
observe only CPU state, so the practical damage is nil — but a claim that
is true only by accident should be written as what it is. Second,
`am_memory_reset` asserting the overlay is called by exactly two suites
today (`test_machine_timed_bus.c`, `test_machine_skeleton.c`) — a fact
worth recording, since it bounds the direct blast radius of Decision 4's
reset half to those two plus every `am_machine_reset` caller.

### F7 — H-M6's convention is chosen against a source sentence it does not quote

H-M6 adopts: "The overlay maps the 256 KB ROM image at $000000–$03FFFF
once (no repetition), while it is asserted; **reads beyond it follow the
underlying map.**"

node0171 says: "All memory and AUTOCONFIG cards disappear, and the ROM
image appears at location $00000000." Read literally, chip RAM at
`$040000–$07FFFF` does *not* follow the underlying map while the overlay
is up — it disappears too. The AHRM's other sentence hedges in the
opposite direction ("On some Amiga models, portions of the RAM still
respond. On other models, no RAM responds."), which is precisely why a
convention is needed here.

The convention may well be the right one — it is the least surprising and
the most testable. But H-M6's *text* does not acknowledge the sentence it
is reading narrowly, and a convention that does not name the evidence it
is choosing between is indistinguishable, three milestones later, from a
convention with no evidence at all. Condition 11.

### F8 — H-4's answer is entailed by H-3's convention, and the record does not say so

H-4 asks whether ROM/fast accesses are phase-aligned or unconditioned.
The AHRM gives only "always runs at full speed", which is consistent with
**both** readings — the difference is observable only because ADR-0015's
model (H-3) makes a mis-phased CPU pay exactly one CCK. If H-3's
convention were wrong (say, mis-phase costs nothing), H-4 would be moot.

So the two hypotheses are coupled: they will be resolved by the same
bus-trace evidence, and a revision to H-3 forces a re-reading of H-4.
Neither the record's H-4 row nor Decision 2 records the dependency, and
both cite "bus-trace evidence" as though they were independent items.
Condition 12, together with two observable consequences of the settled
convention that deserve to be stated rather than discovered:

- **during early startup, before Kickstart clears OVL, the CPU never pays
  a parity wait at all** — every access in `$000000–$03FFFF` is ROM-classed
  and therefore unconditioned. That is a substantive historical claim and
  a testable one.
- **ROM cycles never re-phase the machine.** A 2-CCK cycle preserves
  `hpos` parity, so a machine that enters ROM code mis-phased stays
  mis-phased, and every chip-RAM access made from ROM-resident code pays
  H-3's denial. Arbitrated cycles re-phase; unconditioned ones do not.
  This is a real behavioural asymmetry introduced by Decision 3 and it is
  nowhere written down.

### F9 — ADR-0016 amends a contract whose own ratification is still pending

`MACHINE_TIMING_MILESTONE_STATE.md` lists five consolidated ratifications
awaiting Francesco, the first of which is **"ADR-0015 → Accepted (now
'subject to ratification')"**. ADR-0016 Decision 3 amends
`am_bus_cpu_cycle`'s signature — fixed by ADR-0015 Decision 1 — and
Decision 4 changes the meaning of `am_memory_reset`, whose reset-order
position is ADR-0015 Decision 9. Approving ADR-0016 therefore implicitly
ratifies part of ADR-0015.

That is not an obstacle; it is a thing Francesco should be told before he
approves, so that one signature is not doing two jobs silently.
Condition 14.

---

## 4. Boundaries touched, and how

| Boundary | Touched? | Assessment |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes | Decode/storage/overlay stay inside Memory; the Bus keeps time. **One violation**: Decision 5's CPU→Memory overlay assert bypasses CIAA (F6). Otherwise clean, and the resolver-behind-the-accessors shape keeps the map an implementation detail no caller can reach around. |
| **§14.3 No Leakage** | Yes, favourably | No platform detail enters the model. `am_memory_load_rom` is the new platform→model surface and is correctly untimed and host-level; Kickstart remains Francesco's asset and no image ships. Worth noting that this is the *first* such surface and will want a HAL-side story at Historical Boot; ADR-0016's Future Implications anticipates it. |
| **§14.4 HAL Boundaries** | Only through the stack budget | Zero HAL diff expected, correctly. But the 16 KiB target stack in the frozen `link.ld` is a HAL-side constraint the model change collides with (V7). Condition 10. |
| **§15.2 Machine Profiles** | Yes, correctly | Decision 7 keeps the population as configuration and reserves it to Francesco with a provisional default — exactly the PAL precedent from ADR-0013/`am_machine.h`. Good. |
| **§15.6 State Ownership** | Yes, and **ratified by the Manifest's own text** | §15.6 assigns "memory contents; address mapping; access rules" to Memory by name. `overlay` gets one owner, one mutator, and a named future driver. `cpu_word_cycles` stays the Bus's. No shared state introduced. |
| **§15.7 State Visibility** | Yes, at risk | The storage sextet is the observation path; F5's silent-write posture on non-storage regions would make observation and seeding lie. Condition 7. |
| **§16.2 Component Isolation** | Yes, favourably | Each window is named so its future owner can claim it without an interface change; the resolver is replaceable behind twelve unchanged signatures. |
| **§16.3 No Hidden Coupling** | Yes, **one new coupling** | The CPU→overlay path (F6). Also: the overlay makes the *storage* path and the *timed* path disagree about the same address — a deliberate, documented divergence, but one that must be stated in `am_memory.h` next to the const contract, not only in the ADR. |
| **§18.1 Memory Is Hardware** | Yes, squarely | "address mapping; access rules; timing; hardware visibility; contention behaviour" — this release delivers four of the five, and the fifth (contention) is already ADR-0015's. |
| **§24.2 Backward Compatibility** | Yes, **inadequately disclosed** | F1. The six accessors' published header contract ("AM_ERROR_INVALID_ARGUMENT … or address out of range") is a frozen, documented behaviour being deleted, and 421 tests depend on it. |

---

## 5. Priority order (§7.3) applied to the contested choices

**Historical Fidelity (1) over everything.** The decode, the windows, the
overlay's existence and its CIA-side disable bit are transcription. The
release is right to build them now and right to let them break 1,123
assertions rather than keep a 1 KB store that never existed. Where
fidelity is *claimed* but the source does not reach — the custom
registers' arbitrated class (§2.2(c)), H-M6 against "all memory
disappears" (F7) — the conditions restore the honest label rather than
change the answer. That ordering is correct: fidelity's first duty is not
to be wrong about what the sources say.

**Architectural Correctness (2) over Maintainability (3).** Two places
where the ADR got this right and one where it did not.

Right: Decision 4's split of the overlay between the two paths. Making
the storage path ignore the overlay costs conceptual simplicity (the
twelve accessors stop agreeing) and buys the correct model — Agnus's
generated addresses never traverse the CPU's decode, and a test seeding
chip RAM under overlay is preparing the world Kickstart will see. The
architecture document §3 argues this properly and labels the
board-level half as convention. Right call, right disclosure.

Right: Decision 3's choice of C2 (Memory passes the class) over C1 (Bus
queries Memory). C1 would re-open the Memory→Bus→Chipset→Memory cycle
that ADR-0015 Alternative E3 closed structurally. Not close.

Wrong: the single-release scope (F2). Bundling four concepts is a
Development Convenience (6) choice — fewer Gates, one migration of the
test tree — that outranks nothing above it. §7.3's closing line is
literal: "Development convenience is never the deciding factor."

**Reproducibility (4) over Performance (5).** The 768 KiB struct is
justified by §4.4 determinism and snapshot comparison, and the
performance cost (a 768 KiB `memset` per `am_memory_init`, ~10,000 times
across the suite) is correctly not a consideration. But Reproducibility
cuts the other way on the stack budget: a suite that segfaults under a
1 MiB CI stack limit is not reproducible, and the target's 16 KiB is not
a budget to "check at the implementation Gate" (Decision B2) — it is a
constant in a frozen linker script that the design must respect now.
Condition 10.

**Where the priority order is not yet applied at all:** the ADR never
weighs what is lost by retiring range errors (F1). That is a
Reproducibility-and-Maintainability cost incurred for a Historical
Fidelity gain — a correct trade, but one that must be *made* rather than
walked into.

---

## 6. Does this need an ADR? (§7.5)

**Yes, unambiguously, and the project's own convention makes the question
worth answering explicitly.** `CPU_MILESTONE_STATE.md` records "No new
ADR (Nth consecutive)" 111+ times: the default in this project is that a
release does *not* earn an ADR, and the burden runs the other way.

R0354 discharges that burden four times over — §1's four novelties are
each independently ADR-worthy under §7.5, and three of them (stateful
decode, new state with a deferred driver, an amendment to a frozen
inter-component signature) are the exact categories the Gate Model
Policy's rule 13 escalates for. A single ADR covering all four is the
right granularity: they are one decision about one component's identity,
and splitting them would produce four ADRs that could not be read apart.

**ADR-0016's completeness against §7.5's five required elements:**

| Element | Verdict |
|---|---|
| Problem | **Complete.** Context names ADR-0005's interim store, the two inherited registers (F-8, H-4), and the research record's six findings. |
| Alternatives actually considered | **Complete and genuinely argued.** Four axes (A–D), each with a rejected option whose rejection reason is technical rather than rhetorical. A1's "eight copies of the map" and C1's "re-opens the cycle" are real reasons. |
| Chosen solution | **Substantially complete, four gaps.** Missing: the numeric window table (Condition 5); `cpu_word_cycles` under the new class (Condition 4); which address reaches the bus and top-of-space wrap (Condition 6); the storage path's non-storage behaviour (Condition 7). |
| Technical consequences | **Materially incomplete.** The blast radius is under-stated by ~two orders of magnitude (F1), and one stated remedy does not work (F3). |
| Future implications | **Complete and unusually good.** Custom Chipset, profiles, Historical Boot, autoconfig and H-M2 mirrors each get a named claim, and "forecloses nothing" is argued rather than asserted. |

Not a defect, but worth recording as a strength: Decision 9's explicit
hand-off of the overlay's *clearing policy* to the CIA window's future
owner, with Decision 4's setter named as the seam, is the cleanest
deferred-ownership statement in the ADR series to date.

---

## 7. Backward pressure on Gates 0 and 1

This review returns work to earlier gates in three places.

**To Gate 0 (scope):** R0355's scope is invalid as proposed and must be
re-decided before it opens (F2/Condition 1). Its own Gate 0 must also
inventory the test migration against measured numbers, not adjectives —
V5's 421 functions / 54 files / 1,123 assertions is the floor, and the
masking and overlay increments still have to be counted.

**To Gate 1 (specification):** the window table is *specification-grade
data* that does not exist yet in any document (Condition 5). Until it
does, R0355 has nothing to implement against, and "the resolver's table"
would be written from the research record's abridged transcription —
including its dropped row (§2.2(a)).

**To the research record (Roadmap §6 output, no Gate of its own):**
§2.2's seven defects. Research is explicitly discardable and revisable
(Roadmap §6), so correcting it is cheap now and expensive later, once
ADR-0016 is Accepted and citing it.

**Not returned:** the architecture document. Its §3 overlay-scope
argument is the best reasoning in the release and needs no change beyond
the corrections that flow from the ADR's own conditions.

---

## 8. Gate 3 model recommendation for the implementation releases

Recorded here because this Gate is where the project has been making the
decision per-release and on evidence (rule 10 / rule 14), and because the
Machine Timing override that used to answer it is closed.

- **The map release (map + storage + masking + conventions + test
  migration): Opus, via `gate-new-mechanism-implementation`.** Rule 13's
  trigger is met — genuinely new architecture — and the mechanical risk
  is concentrated, not diffuse: a 421-function migration in which each
  edit must preserve *what the test was proving*, not merely make it
  green, is precisely the case where a cheaper model produces green tests
  that assert nothing.
- **The access-class release: Opus.** It amends a frozen inter-component
  signature and its arithmetic is the boundary charge (F4).
- **The overlay release: Opus.** New machine state, a CPU handler edit,
  and the composed-suite migration F3 describes.
- **Gate 4 and Gate 5 for all three: the Gate Model Policy's ordinary
  rules** (Sonnet default, rule-13 escalation), unless a release's own
  Gate 0 finds otherwise.

No Fable is proposed for any of them: the design phase this milestone is
in ends with Francesco's decision on ADR-0016, and implementation of an
approved design is the shape the Gate Model Policy already trusts Opus
with.

---

## 9. Required conditions

Each names the exact textual change. Conditions **1–4** must be applied
before R0355's Gate 0 opens; the rest before ADR-0016 is Accepted.

---

**C1 — Split the implementation into three releases.** *(F2; Roadmap §10)*

Replace `memory_system_architecture.md` §6's single R0355 row with:

> | **R0355** | The historical address map | region decode + resolver + chip/ROM storage + 24-bit masking + conventions H-M1/H-M3/H-M5 + `am_memory_load_rom` + retirement of the interim store + the disclosed test-tree migration (C2) |
> | **R0356** | The bus access class | `am_bus_access_class_t` + the UNCONDITIONED branch + H-4's convention + H-M4's CIA-window convention |
> | **R0357** | The reset overlay | `overlay` state + `am_memory_set_overlay` + `am_memory_reset`'s assertion + `handle_reset`'s hook + the composed-suite migration (C3) |

and add to ADR-0016's **Consequences**:

> **The implementation is three Releases** (Roadmap §10, one architectural
> concept each; the same weighing ADR-0015 Decision 11 performed for
> R0352/R0353): R0355 the map, R0356 the access class, R0357 the overlay.
> The order is dependency-forced — the class is meaningless without
> regions, and the overlay needs both the ROM window and the class before
> its reset trace is historically charged. Each carries its own Gate 0,
> and each is small enough for hands-on Bare-Metal Target Validation.

---

**C2 — Name the replacement lever for the 421 failure-atomicity tests.**
*(F1; §24.2, §15.7)*

Replace ADR-0016 Decision 8's first clause in full with:

> **Disclosed blast radius, measured.** Retiring the range check removes
> the only bench-reachable way to make a CPU memory access fail
> mid-instruction. **421 test functions across 54 files** are coupled to
> it, and enlarging the store alone breaks **1,123 assertions in 41 of
> 117 suites** (measured at this Gate; masking, unmapped-reads-zero and
> the overlay add to that figure). These are not arguments-validation
> tests: they validate accessor atomicity (ADR-0015 Decision 2) — that a
> failed access leaves `am_cpu_t` byte-for-byte unchanged — which is a
> real machine property and must not lose its validation (§24.2).
> **The property is preserved, not deleted**, by re-expressing the
> injection through the project's existing test-local `-Wl,--wrap`
> harness on the six accessors (`tests/machine/test_cpu_timing_access_
> count.c`, `CMakeLists.txt:1040-1046`), which nothing in the machine
> model knows exists (§15.7). The map release's Gate 0 enumerates every
> affected function; each edit must preserve what its test was proving,
> and a test that becomes vacuous is a defect, not a migration.

---

**C3 — Correct the composed-suite remedy; it does not work as written.**
*(F3)*

Replace Decision 8's second clause with:

> Composed suites seed **before** they reset (`seed_machine()` in
> `test_machine_timed_bus.c`), and `am_memory_reset` asserts the overlay
> *inside* `am_machine_reset`, three steps before `am_cpu_reset`'s
> fetches. Clearing the overlay beforehand is therefore undone, and
> clearing it afterwards is too late. The remedy is a **pair**: (i) load
> a synthetic ROM carrying F-M2's ID/JMP/entry layout, so the reset
> fetches find real vectors; and (ii) call `am_memory_set_overlay(&m.
> memory, 0)` after `am_machine_reset` and before the first step — which
> is literally Kickstart's own first act (F-M3) and is untimed, so it
> costs no CCK and cannot disturb the reset trace.
> `test_reset_ends_at_the_documented_reset_cost`'s `pc`/`ssp` assertions
> are rewritten against the ROM image's own first two longwords.

---

**C4 — State that every granted word cycle is counted, whatever its
class.** *(F4)*

Append to Decision 3:

> `UNCONDITIONED` increments `cpu_word_cycles` exactly as `ARBITRATED`
> does. The count is of **granted word bus cycles**, not of arbitrated
> ones: the boundary charge is `published_n/2 − 2·cpu_word_cycles`, so a
> class that did not count would charge its own 2 CCK **and** the full
> remainder, doubling the cost of every ROM-resident instruction. What
> the class changes is only whether the eligibility loop runs; the debt,
> the transfer, and the accounting are identical.

---

**C5 — Publish the window table as normative ADR text.** *(F2, §2.2(a)(f)(g))*

Replace Decision 1's prose list with a table giving, for every window:
start, end (inclusive), region class, timing class, and the source row it
transcribes — covering at minimum chip (`$000000–$07FFFF` in the
reference configuration), the AHRM's Extended-chip row left undecoded,
`$100000–$1FFFFF` reserved, autoconfig, CIAB, CIAA, slow (absent), RTC,
custom registers, ROM (`$FC0000–$FFFFFF`), and everything else UNMAPPED.
Add three notes: (a) node00D3's own **outer** row `C0 0000 - DF EFFF
Reserved. Do not use.`, inside which the slow/RTC/register rows are
printed, together with the source's own anomaly that `DF F000 - DF FFFF`
falls outside that outer range; (b) the CIA register-select **$100
stride** (`BFE001, BFE101, …, BFEF01`; `BFD000, BFD100, …, BFDF00`,
node012E), and the exact bounds chosen for the two CIA windows, marked as
a convention where they exceed the printed rows; (c) that node00D3 names
**no row at all** for `$BF0000–$BFCFFF`, which therefore follows H-M1 by
default rather than by decision.

---

**C6 — Define the masked address's reach and the top-of-space wrap.** *(V8)*

Append to Decision 1:

> The mask is a property of the physical address bus (A23–A1), not of CPU
> arithmetic: the CPU continues to compute and to push 32-bit addresses —
> `am_cpu_raise_address_error`'s Group-0 frame is unchanged — and the
> alignment wrappers continue to test `address & 1` on the CPU's own
> value (ADR-0011). Masking happens at the resolver. **Each bus cycle's
> address is masked independently**, so a longword access at `$FFFFFE`
> transfers at `$FFFFFE` and then wraps to `$000000`, exactly as a 24-bit
> bus does; `in_range32`'s wrap guard is retired with the range check and
> is not replaced by one. **The masked address is what reaches
> `am_bus_cpu_cycle`**, so that §23.2's future trace hook and the
> Visual68000 track see the address the hardware put on its pins.

---

**C7 — Fix the three undefined host-API postures.** *(F4, F5)*

Add to Decision 2:

> The **storage sextet** resolves through the same resolver but is a
> **host** API, not a bus: on a non-storage window it does **not**
> silently succeed. It returns a distinct status, because its three users
> are DMA participants, test seeding and observation (§15.7), and a
> silently discarded seed is a test that proves nothing. The timed path
> keeps hardware's silence; the untimed path does not, and the asymmetry
> is deliberate.

Add to Decision 3: "`cls` is validated exactly as `width` is — any value
outside the enumeration is rejected, never defaulted or clamped — and
`test_machine_timed_bus.c`'s argument-validation test is extended to
assert it."

Add to Decision 6: "`size` greater than the ROM window is rejected, never
truncated."

---

**C8 — Reclassify the custom-register window's timing class as an
inference.** *(§2.2(c); §6.4)*

In the research record, move the custom-register clause out of F-M4 into
a labelled inference or a new H-item, noting that node0005 addresses only
chip RAM, slow RAM, ROM and Fast RAM. In ADR-0016 Decision 2, change
"Custom-register window is **arbitrated** (chip bus, F-M4)" to cite that
inference/H-item instead of F-M4. Restore the elided qualifier "in the
higher resolution video modes" to F-M4's quotation.

---

**C9 — Disclose the CPU→overlay shortcut and correct the bench claim.** *(F6)*

Append to Decision 5:

> Historically the RESET instruction does not touch the memory map: it
> asserts the RESET line, which resets the peripherals, and CIAA's PRA
> returning to its reset state is what restores the overlay.
> `handle_reset` → `am_memory_set_overlay` is therefore a **disclosed
> shortcut across a component that does not exist yet**. No reset-line
> abstraction is invented now — with no CIA there is nothing to route
> through, and building one would be the speculative complexity ADR-0004
> and ADR-0005 declined twice — but the obligation is registered here:
> the Custom Chipset milestone, which claims the CIA windows and the
> overlay's clearing policy (Decision 9), **re-routes this call through
> CIAA and must not assume this code already does.**
> `tests/check_bus_discipline.sh` does not detect this call, since it
> forbids only storage-sextet calls from `am_cpu.c`.

Amend both bench claims (Decision 4 and `memory_system_architecture.md`
§3) from "every existing bench suite unchanged" to: "every existing bench
suite unchanged **except one path**: a bench suite that executes the
RESET instruction turns the overlay on for the remaining life of that
`am_memory_t`. No suite observes memory after RESET today
(`test_cpu_reset_stop.c` checks only CPU state), so nothing breaks — but
the exemption is stated rather than left true by accident."

---

**C10 — State the stack budget as a design constraint, not a Gate check.** *(V7)*

Replace Decision B2's "≈770 KB struct, stack-budget check owed at
implementation" with:

> `sizeof(am_memory_t)` becomes **786,452 bytes** (768 KiB of storage) and
> `sizeof(am_machine_t)` **786,620**. **On the bare-metal target this
> forbids stack allocation outright**: `src/hal/rpi4/link.ld` reserves a
> hard **16 KiB** stack (`. = . + 0x4000`), with `.bss` immediately below
> it and no guard page, so a stack-local machine would be 48× the whole
> stack and would silently corrupt `.bss`. Target-side instantiation is
> `static`/`.bss` only — which `am_machine.h`'s own precondition note
> already prefers — and `boot.S`'s `bss_clear_loop` zeroes the added
> 768 KiB at boot. On the host, **9,948 test functions** declare a
> stack-local `am_memory_t`/`am_machine_t`, worst case **four** in one
> function ≈ 3.0 MiB against the default 8 MiB `ulimit -s`. The map
> release records the required minimum host stack in its test-running
> notes and asserts it, so a smaller CI limit fails loudly instead of
> segfaulting.

---

**C11 — Make H-M6 confront the sentence it reads narrowly.** *(F7)*

Extend H-M6's convention column with:

> This reads node0171's "All memory and AUTOCONFIG cards disappear"
> narrowly — as the ROM appearing at `$0` rather than as *all* RAM
> ceasing to respond — on the strength of the same node's own hedge
> ("On some Amiga models, portions of the RAM still respond. On other
> models, no RAM responds."). The narrow reading is the testable one and
> is what the reference configuration models; the broad reading is
> recorded here so the choice is visible, and it is what schematics or
> hardware probing would settle.

---

**C12 — Record the H-3/H-4 coupling and the two consequences of settling
H-4.** *(F8)*

Add to the H-4 row: "H-4 is only meaningful because H-3 exists: the AHRM's
'always runs at full speed' is consistent with both readings, and they
differ observably only because this model makes a mis-phased CPU pay one
CCK. The two are resolved by the same bus-trace evidence, and a revision
to H-3 forces a re-reading of H-4."

Add to ADR-0016 Consequences:

> Two observable consequences of H-4's convention. **During early startup,
> before OVL is cleared, the CPU pays no parity wait at all** — every
> access in `$000000–$03FFFF` is ROM-classed. And **ROM cycles never
> re-phase the machine**: a 2-CCK cycle preserves `hpos` parity, so a
> machine that enters ROM-resident code mis-phased stays mis-phased and
> pays H-3's denial on every chip-RAM access it makes from there.
> Arbitrated cycles re-phase; unconditioned ones do not.

Add, as a verified note in the same section:

> ADR-0015 Decision 9's **normative** reset trace survives the class
> change unchanged: reset begins at `hpos == 0` and consists of four
> back-to-back 2-CCK cycles, which preserve parity, so the arbitrated and
> unconditioned traces coincide exactly — grants at `hpos` 0/2/4/6,
> `cck == 8` after settling, a 12-CCK remainder, `cck == 20`. Verified by
> direct execution at this Gate.

---

**C13 — Research-record transcription hygiene.** *(§2.2(a)(d)(e); §6.4, §7.2)*

(a) Restore node00D3's outer row `C0 0000 - DF EFFF Reserved. Do not use.`
to F-M1's table with its four sub-rows shown as nested, and note the
source's own anomaly. (b) Correct F-M6's "(DFF000 BLTDDAT, DFF002
DMACONR, …)" — Appendix B prints **offsets** (`BLTDDAT & *000`,
`DMACONR *002`). (c) Restore the two dropped sentences to F-M2's
quotations, or mark them with ellipses; the second ("Since RAM may not be
available, special care is needed…") is the source's own strongest
support for H-M6's writes-ignored convention. (d) Note in F-M5 that the
UM prints both "A23–A1 … 23-bit" (§3.1, quoted) and "A23–A0 … 24-bit"
(§2 and the family figures, for parts that have an A0 pin), so a later
reader does not mistake the quotation for an error.

---

**C14 — Disclose the ADR-0015 ratification dependency.** *(F9)*

Add to ADR-0016's Status block:

> This ADR amends `am_bus_cpu_cycle`'s signature (ADR-0015 Decision 1)
> and the meaning of `am_memory_reset` within ADR-0015 Decision 9's reset
> order, while ADR-0015 is itself **Accepted subject to Francesco's
> ratification** (`MACHINE_TIMING_MILESTONE_STATE.md`, consolidated
> ratification 1). Approving this ADR therefore ratifies that part of
> ADR-0015 by implication, and is recorded here so that one approval is
> not silently doing two jobs.

---

## 10. Gate 2 verdict (frozen before reconciliation)

The architecture is **sound and correctly located**. Manifest §15.6
assigns address mapping to the Memory subsystem by name, so the central
ownership claim is ratified rather than invented; the decode / class /
overlay decomposition is the right one; the bus seam ADR-0015 built
carries the class without re-opening the call cycle; and ADR-0015
Decision 9's normative reset trace survives the change — verified by
execution, not by argument. Alternatives A–D are genuinely argued, and
the deferred-ownership hand-off to the CIA milestone is the cleanest in
the ADR series.

The defects are not architectural direction. They are: a blast radius
under-stated by two orders of magnitude with a real validation property
left unreplaced (F1); a stated remedy that cannot work (F3); a release
scope that violates Roadmap §10 twice over (F2); four completeness gaps
in the chosen solution; one new hidden coupling (F6); and seven
transcription defects in the record the ADR cites (§2.2). Every one of
them is repairable by amendment.

### **VERDICT: PASS WITH CONDITIONS — 14 conditions (C1–C14).**

**C1–C4 are blocking before R0355's Gate 0 opens** (split the release;
name the failure-atomicity replacement; correct the composed-suite
remedy; state the cycle-count rule). **C5–C14 are blocking before
ADR-0016 moves from Proposed to Accepted.**

Presented as a recommendation for Francesco's approval. Final authority
over architecture and release approval is his (Manifest §6.3, Preface;
Roadmap §3).


---

# Appendix — Reconciliation with pass 1

Written **only after** the verdict in §10 was frozen. Pass 1
(`releases/R0354_Memory_System_Address_Map/docs/gate2_architecture_review.md`,
PASS WITH CONDITIONS, 12 conditions + 5 recommendations) was opened for
the first time at this point. Nothing above was edited afterwards: §§0–10
stand as they were written blind, including where this appendix concludes
that pass 1 caught something this pass missed.

Pass 1 ran on the same model and effort tier (Opus, Max) and read the
same documents. The two passes are therefore a genuine test of
*independent attention*, not of model capability — which makes the
divergences below the interesting part.

## A.1 Agreements reached independently by both passes

Fifteen. Where both passes reached the same conclusion by different
routes, the route is noted, because a conclusion reached twice by two
methods is the strongest thing this practice produces.

1. **ADR-0015 Decision 9's normative reset trace survives.** Both passes
   identified this as the sharpest risk in the release and both cleared
   it. Pass 1 by hand-tracing `am_bus.c` line by line into a five-row
   table; pass 2 by rebuilding `am_bus.c` with the eligibility test
   forced true and executing the suite. **Same answer, same structural
   reason** — reset begins at `hpos == 0`, every grant costs 2 CCK, so
   the eligibility loop UNCONDITIONED skips is one that never ran.
   Independent confirmation by two methods; treat as settled.
2. **The blast radius is materially understated** (pass 1 §2.3, §4(a);
   pass 2 F1). Both call it the ADR's largest accuracy defect.
3. **The implementation release must be split** (pass 1 C12; pass 2 C1),
   both citing Roadmap §10 and ADR-0015 Decision 11's precedent. The
   *shape* of the split differs — see A.4/X4.
4. **The storage sextet must not silently swallow non-storage accesses**
   (pass 1 C4; pass 2 C7). Both reached it from §15.7 and both used the
   same argument: a mistyped seed address becomes a green no-op.
5. **The 16 KiB target stack is the real size finding** (pass 1 C11;
   pass 2 C10). Both measured independently and got the **same numbers**:
   worst host case ≈3.0 MiB, in the same three functions.
6. **`am_bus_cpu_cycle` has exactly one production call site plus two
   test sites**, so Decision 3's confinement claim is true of production
   code only (pass 1 §4(b); pass 2 V2).
7. **A new ADR is required**, argued against the project's "No new ADR
   (Nth consecutive)" convention rather than assumed (pass 1 §5; pass 2 §6).
8. **F-M4's second quotation is truncated without an ellipsis**, dropping
   "in the higher resolution video modes" (pass 1 C10(a); pass 2 §2.2(b)).
9. **H-M6 silently picks one side of a tension inside node0171** (pass 1
   C10(b); pass 2 F7/C11). Identical finding, identical source sentences.
10. **F-M1 drops node00D3's outer `C0 0000 – DF EFFF Reserved` row**
    (pass 1 R1; pass 2 §2.2(a)). Severity differs — see X5.
11. **Masking belongs in Memory, not the CPU**, precisely so the Group-0
    frame keeps the CPU's unmasked 32-bit address (pass 1 §4(g)/R2;
    pass 2 V8/C6).
12. **The CIA windows' decoded extents are unstated** and must be fixed
    in ADR text (pass 1 C8; pass 2 C5). Both derived the $100 /
    bits-11–8 register-select stride from node012E independently.
13. **Gate 3 on Opus** for every implementation release (pass 1 §8;
    pass 2 §8).
14. **F-M5's UM quotation is the correct MC68000 §3.1 variant**, not the
    neighbouring A23–A0 paragraph. Both passes checked it explicitly.
    Recorded because pass 2 *initially suspected a fabricated quote* and
    retracted on evidence (§2.1); two independent verifications now stand
    behind it.
15. **Verdict class: PASS WITH CONDITIONS.** Neither pass found grounds
    to FAIL, and both located the defects in completeness and disclosure
    rather than in architectural direction.

## A.2 Findings only pass 1 made — this pass's assessment

Nine. All nine are accepted; two of them are better than anything in
this pass.

1. **The per-accessor-versus-per-cycle resolution overrun (pass 1 C1) —
   accepted, and the single best finding in either pass.** If the
   resolver runs once per *accessor call* rather than per 16-bit cycle, a
   32-bit read at `$07FFFE` resolves to CHIP and then transfers its
   second word from `chip[0x80000]` — **one word past the end of a
   768 KiB in-struct array**, at every window boundary in the table, with
   `in_range32` (the only thing preventing it today) retired by Decision
   1. This pass reached the adjacent question (per-cycle masking, C6) and
   the top-of-space wrap, but did **not** see the array overrun. It is a
   genuine memory-safety defect that a literal Gate 3 implementation
   would produce. Pass 1's C1 supersedes this pass's C6 and absorbs it.
2. **Decision 5 has no Alternatives entry at all (pass 1 C6(a)) —
   accepted.** Verified: the ADR has A–D and nothing for Decision 5.
   §7.5 requires alternatives for the decisions actually taken. This pass
   attacked Decision 5's *substance* (F6) and missed the *structural*
   §7.5 omission.
3. **"One line" is wrong (pass 1 C6(b)) — accepted.** The setter returns
   `am_status_t`, the coding standard forbids discarding it, and the call
   must precede `cpu->pc += 2u` for handler atomicity. This pass read the
   handler and verified the signature permits the call, but did not cost
   the edit.
4. **Decision 4 amends ADR-0015 Decision 3's "byte-identical" contract
   (pass 1 C5) — accepted.** This pass made the observation (§4, §16.3
   row: the two paths now disagree about the same address, and
   `am_memory.h` must say so) but failed to tie it to ADR-0015 Decision
   3's *adopted decision text* or to make it a numbered §24.2 condition.
   Pass 1's framing is better.
5. **The ADR and the architecture document state the overlay's scope
   inconsistently (pass 1 C7) — accepted.** Decision 4 says "the CPU's
   timed reads"; the architecture document §3 says "the storage path
   ignores the overlay". For a bench `am_memory_t` those are different
   rules. Purely textual forensics; this pass missed it entirely, and
   pass 1's resolution (the overlay is a property of the decode, honoured
   with or without a bus, ignored by the sextet always) is correct.
6. **Part C's write assertion inverts under the overlay (pass 1 §4(d))
   — accepted, and sharp.** `test_machine_timed_bus.c`'s timed write of
   `0xAABBCCDD` at `$200` proves Alternative C2's low-address-first
   ordering; under the overlay that write is *ignored*, so the proof
   evaporates. This pass measured the three denial-dependent assertions
   empirically but did not connect the write test to the overlay.
7. **The odd SSP (pass 1 R3) — accepted.** A historically-reset CPU
   loads `ID:$4EF9` as SSP, which is **odd**, and this model checks
   alignment on data accesses. Correct hardware behaviour that must not
   be "fixed", and a real interaction to flag. This pass noticed
   `ssp == 0` from an *empty* ROM and missed the more interesting case of
   a *populated* one.
8. **`-Wframe-larger-than` (pass 1 R4) — accepted.** Turns this pass's
   C10 host-margin observation into a compile-time guard.
9. **The milestone-state bookkeeping list (pass 1 R5) — accepted.**
   H-4 → convention adopted, F-8 discharged, H-M1…H-M6 opened, the
   ADR-0005 retirement with R0003's frozen `specs/interim_memory_model.md`
   left unedited per §11.2, and the ADR count recorded either way. This
   pass produced no equivalent and should have.

## A.3 Findings only this pass made

Eleven.

1. **The blast radius, measured rather than grepped.** Pass 1 counted
   185 out-of-range *markers* in 30 suites by inspection. This pass
   rebuilt the library against a 512 KB store, compiled all 117 suites
   and ran them: **1,123 failing assertions in 41 suites**, from **421
   coupled test functions in 54 files** — and stated it as a *lower*
   bound, since masking, unmapped-reads-zero and the overlay were not
   modelled by the experiment. Same defect, an order of magnitude more
   precisely bounded, and expressed in the unit that matters (assertions,
   ~4.7% of the frozen 23,797 baseline).
2. **The `-Wl,--wrap` replacement lever (C2).** Pass 1's C3 correctly
   demands the failure-atomicity contracts not be silently deleted but
   proposes re-writing them "against a bench-fault-injection path (the
   `timing.initialized = 0` technique)". That technique requires an
   attached bus, and **the ~48 bench CPU suites have none** — it cannot
   reach them. The project's own `-Wl,--wrap` harness
   (`test_cpu_timing_access_count.c`, `CMakeLists.txt:1040-1046`,
   documented as invisible to the model) does, and satisfies §15.7. This
   is a substantive improvement on pass 1's remedy, not a duplicate.
3. **Decision 8's remedy cannot work as written (C3).** See X2 — a
   direct contradiction, not merely an addition.
4. **`cpu_word_cycles` must increment for UNCONDITIONED cycles (C4).**
   Pass 1 does not raise it. Worked: a ROM-resident NOP would otherwise
   be charged 4 CCK against a documented 2. This is the arithmetic core
   of Decision 3 and it is unstated in the ADR.
5. **`cls` argument validation and `load_rom` size rejection (C7).**
   `am_bus_cpu_cycle` today rejects an out-of-enum `width` explicitly and
   a test asserts it; the new parameter needs the same posture.
6. **Decision 5 routes a CIA effect through the CPU (F6/C9).** Pass 1's
   C6 attacks Decision 5's placement from the *machine-vs-CPU* angle
   (R0326's "the component that knows a reset happened is the machine").
   This pass attacks it from the *historical causal chain*: RESET line →
   peripherals → CIAA PRA → overlay, so the call bypasses the component
   that actually causes the effect, and `check_bus_discipline.sh` cannot
   see it. The two arguments are complementary and the union should carry
   both, since they generate different obligations (pass 1: an
   Alternatives entry; pass 2: a Custom Chipset re-routing obligation).
7. **The bench claim is false in principle (C9, second half).** A bench
   suite executing the RESET instruction turns the overlay on for the
   rest of that `am_memory_t`'s life. No suite observes memory after
   RESET today, so nothing breaks — but the ADR's "every existing bench
   suite unchanged" is true only by accident.
8. **Two interior sentences dropped from F-M2's quotations without
   ellipsis (§2.2(e)).** Pass 1 states the three quotations are "verbatim
   and complete" — see X3.
9. **F-M6 paraphrases addresses Appendix B never prints (§2.2(d)).**
   node0060 prints offsets (`BLTDDAT & *000`), not `$DFF000`.
10. **node00D3 names no row for `$BF0000–$BFCFFF` (§2.2(g)).** The gap
    falls to H-M1 by default rather than by decision.
11. **H-4 is entailed by H-3 (F8/C12)**, and settling it has two
    unwritten consequences: no parity wait at all during early startup
    under the overlay, and **ROM cycles never re-phase the machine**.
    Pass 1's C9 makes the second consequence independently — genuine
    agreement — but neither the coupling nor the startup consequence.
    Also pass-2-only: `am_cpu_raise_address_error` with `ssp == 0`
    silently completes its frame pushes into the ignored ROM window.

## A.4 Direct contradictions

Five. Three are factual, and this pass is correct on all three; two are
judgement.

**X1 — ADR-0015's status. FACTUAL. Pass 2 is correct.**
Pass 1 (§3, boundary table): "ADR-0015 is Accepted (ratified-by-instruction
at the milestone close)." It is not. ADR-0015's own Status block reads
"**subject to his ratification**", and `MACHINE_TIMING_MILESTONE_STATE.md`
lists "**ADR-0015 → Accepted** (ora 'subject to ratification')" as
consolidated ratification **1 of 5 awaiting Francesco**. Since ADR-0016
amends `am_bus_cpu_cycle`'s signature and `am_memory_reset`'s meaning,
approving ADR-0016 ratifies part of ADR-0015 by implication. The union
must carry pass 2's C14.

**X2 — Whether Decision 8's stated remedy works. FACTUAL. Pass 2 is
correct, and pass 1 holds the evidence without drawing the conclusion.**
Pass 1 §4(d) closes: "the fix (clear the overlay, or seed a synthetic
ROM) is exactly what Decision 8 proposes. What is wrong is the scale."
But pass 1's own preceding bullet states that "`am_memory_reset` asserts
the overlay, and then `am_cpu_reset` reads $0/$4 through the timed path"
— which is precisely why clearing the overlay *before* `am_machine_reset`
is undone inside the same call, and clearing it *after* is too late for
the vector fetches. Nor does a synthetic ROM alone suffice: the program
at `PROGRAM_BASE = $100` is itself inside the overlay window, so every
stepping test would fetch ROM zeros. The remedy is a **pair** (synthetic
ROM **and** a post-reset `set_overlay(m, 0)`), with the reset test's
`pc`/`ssp` assertions rewritten against the ROM image. The union takes
pass 2's C3 **with pass 1's named enumeration**, which is the more
complete inventory of what breaks.

**X3 — "F-M2's three quotations are verbatim and complete". FACTUAL.
Pass 2 is correct.** Pass 1 §4(h) asserts completeness. Checked against
node0171: the ROM-header quote drops "The value of the ID code may change
in the future.", and the RESET-instruction quote drops "Since RAM may not
be available, special care is needed to write reboot code that will
reliably reboot all Amiga models." Neither drop is marked. The second is
not cosmetic — it is the source's own strongest support for H-M6's
writes-ignored convention. Minor severity, but a review that certifies a
quotation as complete should be right about it.

**X4 — The shape of the split. JUDGEMENT. Both defensible; the union
should put the choice to Francesco.**
Pass 1: two releases — **A+B** (map *and* access class together, on the
ground that "the moment a ROM window exists it needs a class"), then
**C** (overlay). Pass 2: three — map, then class, then overlay.
Assessing pass 1's coupling argument honestly: it is *nearly* right. A
ROM window can be decoded and read before it has its own class — it would
simply be arbitrated, which is historically wrong for exactly one
milestone-internal release and would have to be disclosed as interim (the
project has accepted exactly that shape before: ADR-0015 Decision 10's
"Until R0353, R0352's step executes STOP without halting, disclosed as
interim"). Against that, bundling B into A means the release that
rewrites 421 test functions is also the release that amends a frozen
inter-component signature — two independent causes for any regression, in
the largest migration the project has attempted.
**Union recommendation: default to pass 2's three-way split, with pass
1's two-way as an acceptable alternative if Francesco prefers fewer
gates.** Under either, the overlay is last and alone. Note that the
choice fixes the release numbering permanently (§10.1): pass 1's plan
makes the overlay R0356, pass 2's makes it R0357.

**X5 — Severity of F-M1's dropped outer row. JUDGEMENT. Union takes the
stricter reading.** Pass 1 calls it a non-defect because the table is
"declared abridged" and files it as recommendation R1; pass 2 calls it a
§6.4 defect, because silently normalising a source's own anomaly (the
`DF F000` row printed outside its own bracket's range) is how a
transcription becomes a fabricated fact. The correction is one line
either way, so the stricter reading costs nothing and the union carries
it as a condition.

## A.5 The merged union, for Francesco (de-duplicated)

**Sixteen required conditions and four recommendations.** Source shown as
[P1-n] / [P2-n]; merged items name both.

| # | Condition | Source |
|---|---|---|
| **U1** | **Resolution is per 16-bit bus cycle, never per accessor call**; each cycle resolves and masks its own address; the resolved window's extent is what replaces the retired `in_range` tests as the array bound; a cycle at `$FFFFFE` followed by `$1000000` resolves the second at `$000000`. **Prevents a real out-of-bounds read at every window boundary.** | [P1-1] ∪ [P2-6] |
| **U2** | Replace Decision 8's blast-radius statement with the **measured** figures — 421 coupled test functions / 54 files; 1,123 assertions in 41 of 117 suites from the size change alone, a lower bound — plus pass 1's named inventory: the four composed suites, `test_cpu_reset.c::test_machine_reset_cascades_cpu_reset_correctly`, the two **behavioural** assertions (H-3's denial; C2's ordering, whose timed write at `$200` is ignored under the overlay), all four `machine_state_equal` helpers' `memory.data` reference plus the new `overlay` bit, and the two test call sites of `am_bus_cpu_cycle`. | [P1-2] ∪ [P2-2] |
| **U3** | The failure-atomicity contracts (ADR-0015 D2/D6, and R0326's publication-placement guard) lose their only trigger; **preserve them via the project's existing `-Wl,--wrap` harness**, which reaches the bench suites that a bus-based injection cannot. Every affected assertion is re-expressed or retired **with its cause in the comment**, never silently deleted (§24.2). | [P1-3] ∪ [P2-2] |
| **U4** | **Correct Decision 8's composed-suite remedy**: clearing the overlay before `am_machine_reset` is undone inside it, and the program at `PROGRAM_BASE` is itself under the overlay. The remedy is a synthetic ROM carrying F-M2's ID/JMP/entry layout **and** a post-reset `am_memory_set_overlay(&m.memory, 0)`, with the reset test's `pc`/`ssp` assertions rewritten against the ROM image. | [P2-3] |
| **U5** | **`UNCONDITIONED` increments `cpu_word_cycles` exactly as `ARBITRATED` does** — otherwise every ROM-resident instruction is charged its cycle time *and* its full remainder. | [P2-4] |
| **U6** | The storage sextet is a **host API, not a bus**: the historical conventions belong to the six accessors; the sextet reports a non-storage access rather than silently succeeding (§15.7). | [P1-4] ∪ [P2-7] |
| **U7** | `cls` is validated exactly as `width` is (rejected, never defaulted or clamped), the argument-validation test extended; `am_memory_load_rom` rejects a `size` larger than the window. | [P2-7] |
| **U8** | Decision 4 **amends ADR-0015 Decision 3's "byte-identical" contract**; disclose it as a §24.2 controlled redefinition and correct `am_memory.h`'s doc block in the same release. | [P1-5] |
| **U9** | Decision 5 gets an **Alternatives entry E**; the "one line" cost is corrected (status checked, call before `pc += 2u`); **and** the CIAA bypass is disclosed with the Custom Chipset re-routing obligation registered, noting `check_bus_discipline.sh` cannot detect it. | [P1-6] ∪ [P2-9] |
| **U10** | State the overlay's scope **once and precisely**: a property of the decode, honoured by the six accessors with or without a bus, ignored by the sextet always; init clear, reset asserts (power-on is a reset). Add the RESET-instruction bench exemption, so "every existing bench suite unchanged" is true by statement rather than by accident. | [P1-7] ∪ [P2-9] |
| **U11** | Publish the **normative window table** as ADR text — start, end, region class, timing class, source row — including the device windows' decoded extents and the CIA $100 register-select stride, node00D3's outer `C0 0000 – DF EFFF Reserved` row with its own anomaly, and the unnamed `$BF0000–$BFCFFF` gap. | [P1-8] ∪ [P2-5] |
| **U12** | H-4: record **both** consequences — "ROM does not re-phase the CPU", and no parity wait at all during early startup under the overlay — **and** the H-3 coupling (same evidence resolves both). Add the verified note that ADR-0015's normative reset trace survives, with the arithmetic. | [P1-9] ∪ [P2-12] |
| **U13** | Research-record fidelity, six items: F-M4's truncated quotation; the node0171 tension H-M6 resolves; F-M1's outer reserved row; F-M6's offsets-not-addresses; the two dropped interior sentences; and a note that the UM prints both A23–A1/23-bit and A23–A0/24-bit. | [P1-10] ∪ [P1-R1] ∪ [P2-8,11,13] |
| **U14** | The bare-metal stack fact: 16 KiB in the frozen `link.ld`, so the machine's storage on the target is `.bss` only; host worst case ≈3.0 MiB against 8 MiB, a fall in margin from ~8,000× to ~2.6×; the map release records and asserts the required host stack. | [P1-11] ∪ [P2-10] |
| **U15** | **Split the implementation.** Default: three releases (map → access class → overlay). Acceptable alternative: pass 1's two (map+class → overlay), with the interim arbitrated-ROM posture disclosed. Overlay last and alone under either. The choice fixes the numbering permanently (§10.1). | [P1-12] ∪ [P2-1] |
| **U16** | Disclose that ADR-0016 amends ADR-0015 while ADR-0015 is itself **Accepted subject to ratification**, so one approval is not silently doing two jobs. | [P2-14] |

**Recommendations (non-blocking):** claim the masking-in-Memory strength
explicitly, since it is what keeps the Group-0 frame's address unmasked
[P1-R2]; flag the historically-reset CPU's **odd SSP** for the overlay
release's Gate 0 [P1-R3]; add `-Wframe-larger-than` to the test targets
[P1-R4]; record the milestone-state bookkeeping at acceptance — H-4 to
convention, F-8 discharged, H-M1…H-M6 opened, ADR-0005 retired with
R0003's frozen spec left unedited (§11.2), and the ADR count with the
"a new ADR was required" judgement recorded either way [P1-R5].

## A.6 What the second pass changed, and what it did not

**Unchanged:** the verdict class. Both passes reached PASS WITH
CONDITIONS independently, and both located the defects in completeness
and disclosure rather than in architectural direction. Both cleared the
release's sharpest risk — the normative reset trace — by different
methods and got the same answer. That convergence is the strongest
evidence available that ADR-0016's four Alternatives are decided
correctly.

**Changed:** the union is **16 conditions**, against 12 from pass 1 alone
and 14 from pass 2 alone — so **each pass contributed material the other
did not**, which is the whole justification for the practice. Pass 1
alone would have shipped an ADR whose composed-suite remedy does not work
(X2), whose boundary charge double-counts ROM instructions (U5), and
which understates its own migration by an order of magnitude in the unit
that matters. Pass 2 alone would have shipped an ADR that produces an
out-of-bounds read at every window boundary (U1), leaves Decision 5
without the §7.5 Alternatives entry it owes, and never notices that the
ADR and its own architecture document state the overlay's scope
differently.

**One methodological note for the practice itself.** The largest single
gap between the passes was not analytical but instrumental: pass 1
grepped and pass 2 executed, and executing found six times the coupled
suites and produced the only figure Francesco can compare to the frozen
23,797-assertion baseline. Conversely, pass 1's best finding (U1) came
from reading the ADR's words against the code's structure with no
execution at all. Neither method dominates; a future Gate 2 pair would do
well to assign one of each deliberately.

**Verdict, restated after reconciliation and unchanged by it:**
**PASS WITH CONDITIONS.** Pass 2's own frozen count was **14**; the
merged union carried to Francesco is **16 conditions and 4
recommendations**, with three factual corrections to pass 1 (X1, X2, X3)
and one open choice for him to make (X4, the shape of the split).
Final approval is his (Manifest §6.3, Preface; Roadmap §3).
