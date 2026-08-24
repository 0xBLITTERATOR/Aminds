# R0354 — Gate 2 Architecture Review (first pass)

**Release:** R0354_Memory_System_Address_Map (design phase; ADR-0016 Proposed)
**Gate:** 2 — Architecture Review (Manifest §28.5; Part V, Engineering Gates)
**Milestone:** Memory System (opened 2026-08-24) · **Manifest** 1.3 · **Roadmap** 1.3
**Date:** 2026-08-24

**Reviewer model, stated per the No Magic Principle (§7.2).** This review ran at
this subagent's **ordinary frontmatter default, Opus (`claude-opus-5`)**, at the
**Max** effort tier. The Machine Timing design-phase override is **CLOSED**
(`CLAUDE.md`, annotated section; `MACHINE_TIMING_MILESTONE_STATE.md` header),
and the settings actually in force were read this session, not assumed: this
repository's `.claude/settings.json` **no longer carries `model` or
`fallbackModel`** — the design-phase pin was removed at closure exactly as
`CLAUDE.md` prescribes — and `~/.claude/settings.json` carries
`"effortLevel": "max"` and `"model": "claude-fable-5[1m]"` (the session-level
choice, which subagent frontmatter overrides). This is the Gate Model Policy's
ordinary rule-13 escalation path: Gate 0 found genuinely new architecture, so
Gate 2 runs on Opus. **No fallback substitution was observed or required in this
invocation**, so no substitution record is owed (rule 14). The xhigh/"Max"
naming discrepancy flagged at R0326 no longer appears in the user settings file,
which now reads `max` literally; recorded here so the R0326 note can be closed.

**Authority note.** This review is a **recommendation**. Final approval rests
with Francesco (Manifest, *Human and AI Collaboration*; Roadmap §3). Nothing
here passes the Gate on its own, and no implementation begins before his
approval. Per the milestone state file, this is **pass 1 of two**; pass 2 is to
be run blind, with a reconciliation appendix, and the merged union carried to
Francesco.

**Documents read, in the required order.** Manifest v1.3 Parts II–IV (§4.1,
§4.4, §4.6, §6.3–6.5, §7.2–7.5, §10.2, §11.1/11.2, §14.2–14.4, §15.2, §15.6/15.7,
§16.2/16.3, §18.1, §24.2); Roadmap v1.3 §8/§9/§10/§12; ADRs 0001–0016 (0004,
0005, 0011, 0013, 0015 read closely; 0004/0005's revisit triggers checked
verbatim); `MEMORY_SYSTEM_MILESTONE_STATE.md` in full;
`MACHINE_TIMING_MILESTONE_STATE.md` final status and registers (H-4, F-8, S-1,
X-C1…X-C7, X-P1…X-P16, S-1…S-4) — closed history, consulted as the inherited
input list ADR-0016 consumes; `CPU_MILESTONE_STATE.md` for precedent only; the
four documents under review in full; R0352's own two Gate 2 reviews for form.
**Every safety-critical claim below was verified against the code and against
the primary sources in the session scratchpad, not taken from the design
prose** — Section 4 records the evidence, item by item.

---

## 1. What is genuinely new

Per Gate Model Policy rule 13 the Gate 0 escalation finding is taken as given.
This section states precisely what the new surface is — the thing no prior
release has established.

1. **The project's first address DECODE.** Every release from R0003 to R0353 has
   modelled memory as *one* flat window: `unsigned char data[1024]` at
   $000000, with a single bounds test standing in for the entire map (ADR-0005;
   `am_memory.h:66`). ADR-0016 introduces, for the first time, the idea that an
   address has a *region* — that where a byte lives determines what reading it
   does, whether writing it has any effect, and how long it takes. That is the
   single largest widening of the memory model's semantics in the project's
   history, and it is the milestone's stated objective (Roadmap §9: "address
   mapping, Chip RAM, ownership rules and memory visibility"; Manifest §18.1:
   memory behaviour *is* address mapping, access rules, timing, hardware
   visibility and contention).

2. **The project's first STATEFUL decode — the reset overlay.** All prior state
   in this model is either storage contents or subsystem bookkeeping. The
   overlay is neither: it is a bit that changes *what an address means*. It is
   also the first piece of Memory state whose authoritative writer will
   eventually live in another subsystem entirely (CIAA PRA bit 0 — F-M3,
   verified below), reached through a setter Memory owns. Nothing in ADR-0003,
   0004, 0005, 0013 or 0015 has this shape.

3. **The first CPU→Memory call that is not a bus transfer.** Decision 5 has
   `handle_reset` call `am_memory_set_overlay`. Since R0003 the CPU has touched
   Memory through exactly one kind of operation — an accessor that reads or
   writes bytes (ADR-0005; ~1,295 call sites, verified). A CPU handler that
   reconfigures the *map* is a new relationship class between two components,
   and §16.3 requires it to be argued explicitly, not slipped in.

4. **The bus's first access-class discrimination.** `am_bus_cpu_cycle` has
   carried `address`/`is_write`/`width` since R0352 with the arbiter ignoring
   all three (`am_bus.c:142-143`, `(void)address; (void)is_write;`). Decision 3
   makes the bus's grant policy conditional for the first time. This is the F-8
   input ADR-0015's Future Implications explicitly reserved to this milestone,
   and H-4 — open since R0325 and registered as falling due "Memory System
   milestone" — is settled here as a numbered convention.

5. **The first three-orders-of-magnitude growth of a machine struct.**
   `am_memory_t` goes from **1,040 bytes to ≈768 KiB** (measured: current
   `sizeof(am_memory_t)` = 1040, `sizeof(am_machine_t)` = 1208; projected
   524,288 + 262,144 + header ≈ 786,448). Every stack frame, every snapshot
   copy and every `memcmp` in 117 suites is re-scaled by ~756×. That is an
   architectural fact with a HAL consequence (Section 4(e)), not an
   implementation detail.

6. **The first release to retire an interim architecture.** ADR-0005 named its
   own expiry ("interim and narrowly scoped"); ADR-0004 named the Gate that
   must reference it. R0352 discharged ADR-0004/0005's *bus* question;
   ADR-0016 discharges their *memory* question. Both revisit obligations are
   honoured by name in the ADR's Context. **Correct, and worth recording.**

Items 1 and 2 are this review's centre of gravity. Item 1 is where a bounds or
resolution mistake is cheapest to make and most expensive to unmake (Section
4(a)); item 2 is where the largest undisclosed behavioural change hides
(Section 4(d)).

## 2. Evaluation against the Priority Order (§7.3)

1. **Historical Fidelity — strong, with two transcription defects.** The window
   table is a faithful transcription of AHRM node00D3 (verified row by row,
   Section 4(h)); the overlay's behaviour and its CIAA-PRA-bit-0 location are
   faithful transcriptions of node0171 and node012E (verified verbatim); the
   24-bit domain is correctly taken from the M68000 UM §3.1's *MC68000* variant
   (A23–A1, 23 lines, A0 absent because byte selection is UDS/LDS) rather than
   the MC68HC001/EC000 A23–A0 variant a careless reader would have grabbed —
   that is a genuinely careful piece of source work and it deserves saying.
   Decision 4's claim that a historical reset loads the ID/JMP word-pair as SSP
   and the following longword as PC follows exactly from node0171's own three
   sentences. Where the sources are silent — unmapped reads, mirrors, ROM
   writes, CIA timing, overlay extent, ROM phase — six numbered hypotheses
   carry conventions with triggers, which is §6.4 honoured in both directions.
   Two defects: F-M4's second quotation is **truncated without an ellipsis**,
   dropping the source's own qualifying clause (Condition 10); and H-M6's
   convention silently picks one side of a **tension inside the source itself**
   (node0171 says the ROM "responds starting at $00000000" in one paragraph and
   "All memory and AUTOCONFIG cards disappear" in another) without naming that
   the tension exists (Condition 10).

2. **Architectural Correctness — the four Alternatives are all decided
   correctly.** A3 (one static ordered table, one shared resolver) is right for
   the same reason ADR-0007's dispatch table was: eight copies of a map drift,
   one does not. B2 (fixed arrays) is forced by the no-dynamic-allocation law
   and preserves byte-wise snapshot determinism. C2 (class as a parameter of
   `am_bus_cpu_cycle`) is right and its rejection of C1 is exactly the
   reasoning E3 used at R0352 — a Bus→Memory query would re-open the call cycle
   E3 closed. D2 (overlay Memory-owned, storage path exempt) puts the state
   with the subsystem §15.6 assigns "address mapping" to. What is *incorrect*
   is not the decisions but their completeness: the resolver's per-cycle
   contract is unstated (Condition 1), Decision 5 has no Alternatives entry at
   all (Condition 6), and the overlay's scope is stated in two mutually
   inconsistent ways across the ADR and the architecture document (Condition 7).

3. **Maintainability — the blast-radius statement is materially wrong.**
   Decision 8 describes the fallout as "suites asserting the interim store's
   1 KB bound" plus "composed suites that reset-then-seed gain one line." The
   code says otherwise: **30 of 117 suites** carry **185** out-of-range
   markers, and *every* composed-machine test that resets and then steps
   breaks — not because of seeding order but because the CPU's own fetches
   move into ROM. Enumerated in Section 4(c)/(d). An ADR whose blast-radius
   paragraph understates the work by an order of magnitude is not yet
   maintainable to hand to Gate 3 (Conditions 2 and 3).

4. **Reproducibility — preserved, with one omission.** No new non-determinism
   is introduced: the decode is a pure function of address plus one bit, the
   arrays are in-struct, no allocation. But the four `machine_state_equal`
   helpers compare `a->memory.data` by name, a field ADR-0016 deletes, and none
   of them would compare the new `overlay` bit (Condition 2).

5. **Performance — correctly subordinated, and quantifiably small.** 74
   whole-struct `am_memory_t` copies and 262 `memcmp`s across the test tree go
   from 1,040 bytes to ≈768 KiB each — roughly 200 MB of comparison per full
   regression run, which is fractions of a second on the host. Correctly not a
   factor. The one place where size stops being a performance question and
   becomes an architectural one is the bare-metal target (Section 4(e),
   Condition 11).

6. **Development Convenience decided nothing** — with one place it should have
   been *allowed* to decide something and was not: the storage sextet is a
   host-level API with no historical counterpart, and making it silently
   swallow writes to unmapped space (Decision 2's "one resolver, twelve
   accessors") turns a mistyped test seed from an error into a no-op. That is
   Maintainability losing to symmetry, which §7.3 does not authorise
   (Condition 4).

## 3. Boundary checks — each boundary in force, touched or not, and how

| Boundary | Touched? | Finding |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes | The map lives entirely inside the Memory subsystem; the CPU keeps calling Memory's public interface and never learns a region exists; the Bus receives a class it is *told*, never one it *asks for* (C2 over C1). No layer is bypassed. **Pass.** |
| **§14.3 No Leakage** | Yes — and correctly | No host or ARM64 detail enters. Decision 6's `am_memory_load_rom(memory, data, size)` takes a caller-supplied buffer, so *where a Kickstart image comes from* stays a HAL/platform question and never reaches the machine model — the right shape. **Pass.** |
| **§14.4 HAL Boundaries** | Yes, unacknowledged | `src/hal/**` diff is zero, correctly. But `src/hal/rpi4/link.ld:30` gives core 0 a **16 KiB stack**, and one `am_memory_t` is ≈768 KiB. Today's `kernel_main` never instantiates the machine, so nothing breaks now; the constraint is nonetheless a permanent architectural fact created by Decision 1 and the ADR's "Forecloses nothing" glosses it. **Pass with Condition 11.** |
| **§15.2 Machine Profiles** | Yes — well | Decision 7 correctly separates the *mechanism* (generic region decode) from the *population* (A500 data), reserves the population to Francesco with a provisional default overturnable in one line (the PAL precedent), and names slow RAM's future window at $C00000. Exactly the §15.2 shape. **Pass.** |
| **§15.6 State Ownership** | Yes — the core | Decode, storage and overlay state get one owner (Memory); time stays the Bus's; device *behaviour* is explicitly reserved to the milestones that own those devices, and Decision 9 says so in as many words. The one soft spot is Decision 5: a CPU handler mutating Memory's map state is legitimate under §15.6 (it goes through Memory's own public setter) but the *placement* contradicts the precedent `am_machine.c:12-14` set at R0326 for exactly this instruction. **Pass with Condition 6.** |
| **§15.7 State Visibility** | Yes | Observation continues to route through the storage sextet, which advances no machine time — correct. But making the sextet honour H-M1 (silent $0000/ignored-write) for non-storage windows turns observation of a mis-addressed window into a plausible-looking lie. **Pass with Condition 4.** |
| **§16.2 Component Isolation** | Yes | Memory stays independently understandable, testable, observable and replaceable; `am_memory_load_rom` is a plain data-in operation with no new dependency. **Pass.** |
| **§16.3 No Hidden Coupling** | Yes — two places | (i) The class parameter makes the Memory→Bus relationship *more* explicit, not less: verified, `am_bus_cpu_cycle` has exactly **one** production call site (`am_memory.c:76`). (ii) Decision 5 creates a new, real coupling (CPU→Memory map control) which must be *documented as a relationship*, not just as a line of code. **Pass with Condition 6.** |
| **§18.1 Memory Is Hardware** | Directly implemented | This ADR is the §18.1 release: address mapping, access rules, timing class and hardware visibility all land in Memory, where §18.1 puts them. **Pass.** |
| **§11.1 / §11.2 / §24.2 Authority and non-regression** | Yes — one undisclosed amendment | ADR-0015 is Accepted (ratified-by-instruction at the milestone close). ADR-0016 does **not** contradict its normative reset trace (verified arithmetically, Section 4(b) — this is the single most important negative finding of the review). It **does** amend ADR-0015 Decision 3's documented contract that the storage sextet is "byte-identical to the bench behaviour of the six accessors", and §24.2 requires that redefinition to be explicit. **Pass with Condition 5.** |
| **§4.4 Determinism / no allocation** | Yes | B2 preserves both. **Pass.** |
| **§6.5 Smallest Correct Change** | **Not met by the R0355 plan** | The proposed single release bundles three separable concepts with three unrelated blast radii. ADR-0015 Decision 11 set the precedent for splitting exactly this. **Condition 12.** |

## 4. Verification against the code and the sources

Everything in this section was executed or read this session. Prose claims that
survived verification are marked **confirmed**; claims that did not are the
basis of the conditions.

### (a) The retirement of range host-errors, and the twelve-accessor resolver

Read: `include/aminds/am_memory.h` (294 lines), `src/machine/am_memory.c` (430
lines), as R0352/R0353 left them.

**Confirmed:** the six accessors and the six storage functions share exactly
three bounds helpers (`in_range8/16/32`, `am_memory.c:48-61`) and two transfer
helpers, deliberately, so the two paths "cannot drift apart." A single shared
resolver is therefore a natural, structurally-consistent successor. Decision 2
is architecturally right.

**Not confirmed — two safety-critical gaps.**

1. **Resolution granularity is unstated, and the literal reading overruns the
   array.** ADR-0015 Alternative C2 and `am_memory.c:156-166` make a 32-bit
   access *two independent 16-bit bus cycles at `address` and `address + 2`*.
   Decision 2 says only that "one shared resolver feeds all twelve accessors."
   If the resolver runs once, per *accessor call*, then a 32-bit read at
   $07FFFE — the last word of a 512 KB chip window — resolves to CHIP and then
   transfers its second word from `chip[0x80000]`, **one word past the end of a
   768 KiB in-struct array**. Today `in_range32` is the only thing preventing
   that; Decision 1 removes it and puts nothing in its place. The same hazard
   exists at every window boundary in the table.
2. **Wrap at the 16 MB boundary is undefined.** `in_range16/32` currently also
   catch 32-bit address wrap (`!(address + 2u < address)`). After masking, a
   word access at $FFFFFF or a long at $FFFFFE straddles $FFFFFF/$000000. The
   ADR says addresses are "masked to 24 bits first" and stops. On real hardware
   A23–A1 simply wrap; in this model, whether the second cycle's address is
   $1000000 (unmasked, resolving to nothing) or $000000 (masked, resolving to
   chip or ROM-under-overlay) is a behavioural decision, not a detail.

Both are closed by one sentence (Condition 1) — and both would be
buffer-overrun bugs if Gate 3 implemented the ADR literally.

**Third finding — the CPU suites' only failure-injection mechanism disappears.**
Decision 1 states the consequence as "out-of-range host errors ... cease to
exist; `NULL`/uninitialised remain the only host errors." Verified in the tree:
**30 of 117 suites** carry **185** out-of-range seed markers. They are not
bounds tests. They are the *only* way this codebase can make a memory access
fail in the middle of an instruction, and they exist to assert two contracts:

- CPU handler atomicity — e.g. `test_cpu_bchg.c:559-565`, `test_cpu_bclr.c`,
  `test_cpu_bset.c`, `test_cpu_btst.c` (`cpu.a[0] = 0x00000400u`, then
  `memcmp(&before, &cpu, sizeof(cpu)) == 0`); `test_cpu_bsr_rts.c:407-413`
  (`cpu.usp = 0x00000400u`); ~91 markers in `test_cpu_move.c` alone;
- **publication placement** — `test_cpu_timing_exposure.c:643-653`, whose
  starred assertion is that "the whole `am_cpu_t` is byte-for-byte unchanged
  after a mid-instruction Memory failure", the guard on R0326's own decision
  that timing publication sits after the last fallible operation;
- **ADR-0015 Decision 2's accessor atomicity** and **Decision 6's step failure
  contract**, whose only reachable trigger from the CPU path is a rejected
  access (`test_machine_timed_bus.c:676-681`).

After Decision 1 none of these can be provoked at all: a composed machine's CPU
cannot produce a NULL or uninitialised `am_memory_t`. This is defensible —
real hardware has no such failure, and Bus Error is not modelled — but it
retires three *validated* contracts (§24.2) and must be decided, not
discovered at Gate 3 (Condition 3).

### (b) `am_bus_cpu_cycle`'s call sites, and the normative reset trace

**Confirmed — Decision 3's confinement claim, for production code.**
`grep -rn am_bus_cpu_cycle src/ include/` yields exactly two hits: the
definition (`am_bus.c:122`) and one call, inside the single internal chokepoint
`bus_cycle()` at `am_memory.c:73-77`. Adding a class parameter really is a
one-function change. **Two test call sites** exist and are omitted from the
Consequences: `test_machine_timed_bus.c:775` and `:780` (Condition 2).

**The load-bearing arithmetic: does ADR-0016 alter ADR-0015 Decision 9's
normative `cck == 20` reset trace?** The concern is real and had to be worked,
not asserted: `am_machine_reset` runs timing → chipset → **memory** → bus → cpu
(`am_machine.c:86-112`), so the overlay is asserted *before* `am_cpu_reset`'s
vector fetches, which therefore hit the ROM window, which Decision 2 makes
**UNCONDITIONED**. If unconditioned cycles skipped a denial the arbitrated path
would have paid, the trace would move and ADR-0015's *normative* example would
be contradicted.

Traced against `am_bus.c` line by line. Reset origin: `cck = 0`, `hpos = 0`,
`cycle_cck_debt = 0`, `cpu_word_cycles = 0`.

| # | Address | ARBITRATED (today) | UNCONDITIONED (ADR-0016) |
|---|---|---|---|
| 1 | $0 | settle 0; hpos 0 even → grant at cck 0; debt 2 | settle 0; grant at cck 0; debt 2 |
| 2 | $2 | settle 2 → cck 2, hpos 2 even → grant; debt 2 | settle 2 → cck 2; grant; debt 2 |
| 3 | $4 | settle 2 → cck 4, hpos 4 even → grant; debt 2 | settle 2 → cck 4; grant; debt 2 |
| 4 | $6 | settle 2 → cck 6, hpos 6 even → grant; debt 2 | settle 2 → cck 6; grant; debt 2 |
| — | boundary(40) | settle 2 → cck 8; 20 − 8 = 12 elapsed → **cck 20** | settle 2 → cck 8; 12 elapsed → **cck 20** |

**The traces are identical.** Grants at hpos 0/2/4/6, fetches complete at
cck 8, reset ends at cck == 20 — ADR-0015 Decision 9 and Decision 4's normative
worked example are **preserved exactly**. The reason is structural, not
coincidental: the reset origin is `hpos == 0` and every granted cycle costs
exactly 2 CCK, so `cpu_slot_is_eligible` (`am_bus.c:66-69`) never denies during
reset; the eligibility loop that UNCONDITIONED skips is one that never
executed. **There is no contradiction between ADR-0015 and ADR-0016, and
neither document has to yield.** But ADR-0016 asserts nothing about this at
all, and a reader of Decision 3 has every reason to fear otherwise. The
arithmetic belongs in the ADR (Condition 5) — this is precisely the kind of
claim §7.2 forbids leaving implicit.

**One consequence of H-4's convention that the ADR does not state.** Because
an unconditioned cycle grants at *any* parity, a ROM access taken while
mis-phased leaves the CPU mis-phased (odd hpos + 2 = odd), so the *next*
arbitrated access pays H-3's one-CCK denial. Mis-phasing is routine in this
model — an odd boundary remainder (`n/2` odd, e.g. n = 6 → 3 CCK) or clause
(i)'s 1-CCK STOP step both produce it, as the Machine Timing state file itself
records. So H-4's "no parity wait" is not merely "ROM is free"; it is "ROM does
not re-phase the CPU", which is an observable, testable, and currently
*unverified* behavioural claim. Naming it is the difference between a
disclosed convention and a hidden one (Condition 9).

### (c) `handle_reset` — is Decision 5 really one line?

Read `src/machine/am_cpu.c:52501-52515`. The handler today is: supervisor
check → `cpu->pc += 2u` → `timing_publish_cell(..., &k_timing_reset)` → return.
`k_timing_reset` is `{132u, 1u, 0u}` (`am_cpu.c:1268`).

**Not confirmed.** The edit is at minimum four lines, because
`am_memory_set_overlay` returns `am_status_t` and this codebase's coding
standard forbids discarding it (`am_machine.c:265-267` cites the rule by name).
It also forces an ordering decision the ADR does not make: the call must
precede `cpu->pc += 2u`, or a failed overlay assert would leave the CPU
half-advanced, violating the handler contract every other handler in the file
honours. "One line" is not a rounding error here; it is the kind of estimate
that becomes an unreviewed decision at Gate 3.

**The larger problem is placement, and it is unargued.** The ADR's Alternatives
section has entries A–D and **no entry for Decision 5 at all** — §7.5 requires
considered alternatives for the decisions actually taken. And the project has
already decided this exact question the other way: `am_machine.c:11-15` says of
the RESET *sequence*'s cost, "It lives here rather than in `am_cpu.c` on
purpose: the CPU publishes nothing for reset (R0326's decision, unchanged),
because **the component that knows a reset happened is the machine**." Decision
5 places a board-level consequence of the RESET *instruction* inside the CPU
module, against that reasoning, without mentioning it. The direct call may well
be right — `handle_reset` already holds a non-const `am_memory_t *`, the call
goes through Memory's own public setter, and it is the ADR-0005 pair — but
"may well be right" is not the standard §7.5 sets (Condition 6).

### (d) The composed-machine suites: what Decision 4 actually breaks

Read `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`,
`test_machine_skeleton.c`, `test_timing_master_clock.c`, and
`test_cpu_reset.c`'s machine test, in the regions that reset and step.

**Decision 8's characterisation is wrong.** It says the affected pattern is
"composed suites that reset-then-seed". The actual pattern is
**seed-then-reset-then-execute**, and it is nearly universal:

- All four suites seed through the storage sextet, which Decision 4 exempts
  from the overlay — so seeding is *not* the problem.
- `am_memory_reset` asserts the overlay, and then `am_cpu_reset` reads $0/$4
  **through the timed path**. With no ROM loaded, `rom[]` is zero, so
  `cpu.ssp = 0` and `cpu.pc = 0` instead of the seeded values.
  **`test_machine_timed_bus.c:244`** (`m.cpu.pc == PROGRAM_BASE && m.cpu.ssp ==
  INITIAL_SSP`), **`test_timing_master_clock.c:669, 719`**, and
  **`test_cpu_reset.c:197-212`** (`test_machine_reset_cascades_cpu_reset_correctly`)
  all fail on that alone.
- Every subsequent `am_machine_step` fetches at `PROGRAM_BASE = $100` — inside
  the overlay's $000000–$03FFFF window — so it reads ROM zeros, not the seeded
  opcode. **Every stepping test in all four composed suites fails**: 12 steps
  in `test_machine_timed_bus.c`, 29 in `test_machine_boundary_poll.c`, 9 in
  `test_timing_master_clock.c`, 5 in `test_machine_skeleton.c` (the last of
  which happens to survive, because it never resets and never seeds).
- **A timing assertion changes, not just a data one.**
  `test_machine_timed_bus.c` Part B asserts "a mis-phased 32-bit access costs
  5 CCK — ONE denial plus two 2-CCK cycles" at $200. Under the overlay, $200 is
  ROM, hence UNCONDITIONED, hence **4 CCK with no denial**. That test is the
  codebase's only behavioural assertion of H-3's one-CCK wait, i.e. of the
  arbitration policy itself.
- **A write assertion inverts.** Part C's fault-injection test writes
  0xAABBCCDD at $200 through the *timed* path and reads back `high == 0xAABBu`
  to prove Alternative C2's low-address-first ordering
  (`test_machine_timed_bus.c:422-440`). Under the overlay, timed writes below
  $040000 are **ignored** (Decision 4, F-M2), so nothing is written and the
  proof of C2 evaporates.
- **All four `machine_state_equal` helpers** (`test_machine_timed_bus.c:99`,
  `test_timing_master_clock.c:165`, `test_machine_skeleton.c:43`,
  `test_machine_boundary_poll.c:124`) compare `a->memory.data` with
  `sizeof(a->memory.data)` — a field ADR-0016 deletes — and none would compare
  the new `overlay` bit, which is Memory-owned machine state and belongs in a
  state-equality comparison.

The structural point behind the list: **with the overlay asserted at reset and
no ROM loaded, the composed machine's default posture is a machine that
executes zeros out of an empty ROM, and no arbitrated address is reachable at
all below $040000.** That is *historically correct* — it is what a real A500
with no Kickstart does — and the fix (clear the overlay, or seed a synthetic
ROM) is exactly what Decision 8 proposes. What is wrong is the scale: this is
not "one disclosed line" in a couple of suites, it is a rewrite of the default
fixture in four suites plus one CPU suite, with two behavioural assertions
(H-3's denial, C2's ordering) needing new homes at arbitrated addresses
(Condition 2).

### (e) `am_memory_t` at ≈768 KiB — real stack usage

Measured `sizeof` today: `am_cpu_t` 92, `am_memory_t` 1040, `am_timing_t` 24,
`am_chipset_t` 8, `am_bus_t` 32, `am_machine_t` 1208. Projected `am_memory_t`
≈ 786,448 bytes (768.02 KiB); `am_machine_t` ≈ 768.2 KiB.

Brace-matched scan of all 117 suites for `am_memory_t`/`am_machine_t`
declarations per function body:

| Instances | Functions | Worst frame |
|---|---|---|
| 4 | 3 — `test_machine_boundary_poll.c: test_reset_zeroes_the_new_state_and_the_bench_posture_survives`; `test_cpu_roxl.c` and `test_cpu_roxr.c`'s `..._effective_shift_zero_equivalence_...` | **≈ 3.00 MiB** |
| 3 | 2 — both in `test_machine_timed_bus.c` | ≈ 2.25 MiB |
| ≤2 | all others | ≤ 1.5 MiB |

No file-scope or `static` instances exist; `main()` holds none; no
`-Wframe-larger-than`/`-Wstack-usage` is configured (`CMakeLists.txt:16` is
`-Wall -Wextra -Werror` only). **Host verdict: no suite exceeds a default 8 MiB
stack** — worst case ≈ 3.0 MiB, margin ≈ 2.6×. It is worth saying plainly that
the margin falls from roughly 8,000× to 2.6×, and a future test with five
machines in one frame would be within a factor of two of the limit; a
`-Wframe-larger-than` guard would make that a compile error instead of a
mystery.

**Target verdict — the real finding.** `src/hal/rpi4/link.ld:30` reserves
`0x4000` = **16 KiB** of stack for core 0. One `am_memory_t` is 48× that.
`src/hal/rpi4/main.c` currently instantiates nothing from the machine model, so
R0355 breaks nothing; but from this ADR forward the machine's memory
**cannot** be an automatic variable on the target, and with no dynamic
allocation permitted it must be static storage in `.bss`. `link.ld` already
places `.bss` as NOLOAD with `boot.S` zeroing it at runtime, so the mechanism
exists — but this is a HAL-boundary consequence (§14.4) of a Decision 1
made in the Memory System milestone, and "Forecloses nothing" is not an
accurate summary of it (Condition 11).

**Snapshot cost:** 74 whole-struct copies and 262 `memcmp`s across the tree
re-scale by ~756×; ≈200 MB of comparison per regression run. Negligible on the
host; recorded so it is not a surprise.

### (f) The storage sextet's H-M1 semantics — a contract change

`am_memory.h:256-259` documents the sextet as "byte-identical to the BENCH
behaviour of the six accessors above — same bounds, same byte order, same
status codes." ADR-0015 Decision 3 adopts that wording as decision text.

Under ADR-0016 the sextet diverges from the six accessors in **two** ways:

1. **The overlay.** Decision 4 and the architecture document §3 exempt the
   storage path from the overlay. That exemption is correct — Agnus-generated
   chip addresses never traverse the CPU's decode, and a test seeding chip RAM
   under overlay is preparing the world Kickstart's first instruction will
   see — but it means the sextet is **no longer byte-identical** to the
   accessors whenever the overlay is up. ADR-0015 Decision 3's contract is
   thereby amended, and §24.2 requires that redefinition to be explicit and
   controlled, with `am_memory.h`'s doc block corrected in the same release
   (Condition 5).
2. **H-M1 for non-storage windows.** Decision 2's "one resolver, twelve
   accessors" silently gives the sextet the historical open-bus convention:
   `am_memory_storage_write16(&m.memory, 0xDFF180u, ...)` would succeed and do
   nothing. But the sextet is a **host-level API** — test seeding, observation
   (§15.7), and DMA participants whose slots are already granted. It has no
   modelled bus and no historical counterpart, so it is not obliged to
   reproduce open-bus behaviour, and reproducing it converts a mistyped seed
   address from a caught error into a silently green test. The historical
   convention belongs to the modelled bus path; the host API should say
   "you addressed a non-storage window." Decision 2 should decide this
   explicitly rather than let symmetry decide it (Condition 4).

### (g) 24-bit masking versus the CPU's address arithmetic

Read: the alignment wrappers (`am_cpu.c:2024-2075`), `am_cpu_raise_address_error`
(`:1721`), and the effective-address computations (360 `int64_t` sites, e.g.
`address = (uint32_t)((int64_t)base + (int64_t)displacement)`).

**Confirmed, and the ADR's placement is architecturally correct.**

- `am_cpu.c` contains **no** 24-bit mask anywhere; the CPU computes and carries
  full 32-bit addresses. Masking in Memory therefore leaves the CPU's internal
  arithmetic untouched (§6.5).
- The Address Error test is `(address & 1u)` (four sites, `:2032/:2044/:2056/:2068`).
  Masking to 24 bits cannot change bit 0, so **no CPU suite's address-error
  behaviour changes** — the 18 `test_cpu_address_error*.c` suites are
  unaffected by masking.
- The fault address pushed into the Group-0 frame (ADR-0010) is the CPU's own
  unmasked computed value, which matches the MC68000's documented behaviour of
  stacking the internal address. Putting the mask in Memory rather than in the
  CPU is what preserves that. **This is a genuine strength of Decision 1 and
  the ADR should claim it** (Recommendation R2).
- The one real CPU-visible change is the one already covered by (a): addresses
  ≥ $400 stop erroring. `test_cpu_timing_exposure.c:647` sets
  `cpu.a[0] = AM_MEMORY_INTERIM_SIZE` precisely to reach that error.

### (h) The primary sources — verbatim check

Read from the session scratchpad: `ahrm/node00D3.html`, `node0171.html`,
`node012E.html`, `node012F.html`, `node0005.html`, and `um.txt`.

- **F-M1 (node00D3):** every one of the 13 rows in the research record's table
  matches the source, including the awkward ones (`BF D000 – BF DF00`,
  `BF E001 – BF EF01`, the odd/even byte notes, `FC 0000 – FF FFFF 256K System
  ROM`). **Confirmed.** One omission: the source brackets slow RAM, the RTC and
  the chip registers inside an outer row `C0 0000 – DF EFFF Reserved. Do not
  use.`, which the record's flattened table drops. Declared "abridged", so not
  a defect — but the outer row is what tells a reader that $DD0000–$DFEFFF is
  reserved, and one line restores it (Recommendation R1).
- **F-M2 (node0171):** all three quotations are **verbatim and complete**,
  including the emphasis on "Software must assume that memory is not
  available." **Confirmed.** The three architectural facts drawn from them are
  sound. But the same node contains a tension the record does not name: the
  power-on paragraph says an additional ROM copy "responds starting at
  $00000000" and the RAM "that would normally be located at this address" is
  unavailable, while the RESET-instruction paragraph says "**All** memory and
  AUTOCONFIG cards disappear." H-M6's convention ("reads beyond it follow the
  underlying map") picks the first reading. That is the better reading and
  almost certainly right — but §6.4 requires the tension to be visible, since a
  future reader otherwise cannot tell the convention was a choice
  (Condition 10).
- **F-M3 (node012E):** `BFE001 pra /FIR1 /FIR0 /RDY /TK0 /WPRO /CHNG /LED OVL`
  — OVL is bit 0 of CIAA PRA at $BFE001. **Confirmed verbatim.** node012F's
  16-register RS3–RS0 map **confirmed.**
- **F-M4 (node0005):** the first sentence is verbatim. The second is
  **truncated without an ellipsis**: the source reads "...can block processor
  access to slow memory **in the higher resolution video modes**." The record
  ends the quotation at "slow memory." with a closing period. The dropped
  clause is the *condition* under which contention occurs — material to the
  arbitrated class — and §1 of the record claims the quotations are verbatim
  (Condition 10).
- **F-M5 (um.txt):** "the MC68000 can directly access 16 Mbytes (24-bit
  address)" **confirmed** verbatim from §2. The address-bus quote is
  **confirmed** and, importantly, is the *correct variant*: §3.1's
  "ADDRESS BUS (A23–A1) ... 23-bit" describes the MC68000, whereas the
  neighbouring "Address Bus (A23–A0) ... 24-bit" paragraph describes the
  MC68HC001/MC68EC000 in 16-bit mode. The record picked the right one and its
  gloss ("A0 does not exist as a pin — byte selection is UDS/LDS") is exactly
  right.
- **Decision 4's historical claim, checked against F-M2:** ROM word 0 = ID,
  word 1 = `$4EF9`, words 2–3 = entry PC. So the reset longword at $0 is
  `ID:$4EF9` (the "ID/JMP word-pair" the ADR names) and the longword at $4 is
  the entry point. **Confirmed — the ADR's claim is exact.** Note in passing
  that `$4EF9` is odd, so a historically-reset CPU carries an **odd SSP** until
  Kickstart loads its own; that is correct hardware behaviour and must not be
  "fixed", but it is worth a line in R0356's Gate 0 given that this model does
  check alignment on data accesses (Recommendation R3).
- **Table 1-1 (node0005)** gives the A500 512K base Chip RAM, corroborating
  Decision 7's provisional default. **Confirmed.**

## 5. Does this require a new ADR?

**Yes, unambiguously — and this is a conclusion, not a default.** The project's
own convention is to record when a release reaches "no new ADR needed"
(`CPU_MILESTONE_STATE.md` tracks a 25-release run of exactly that). ADR-0016
clears the §7.5 threshold on every count independently: it introduces a new
component relationship (CPU→Memory map control), new machine state with a new
owner (the overlay), a changed public signature on a subsystem boundary
(`am_bus_cpu_cycle`), the retirement of a prior ADR's interim decision
(ADR-0005), an amendment to an Accepted ADR's documented contract (ADR-0015
Decision 3), and the settlement of a registered open hypothesis (H-4). Any one
would suffice.

**The drafted ADR is the right ADR.** Its Context correctly names both parents
and both inherited inputs; its four Alternatives sections state real rejected
options with real reasons; its Consequences name the files and the zero-diff
expectations; its Future Implications hand each open window to the milestone
that will own it. What it is missing is completeness in five specific places
(Conditions 1, 4, 5, 6, 7) and accuracy in two (Conditions 2, 3). It does not
need to be replaced or restructured.

## 6. Does anything go back to Gate 0 or Gate 1?

**Gate 0 (scope): no.** The release stays inside the Memory System milestone
(Roadmap §9), inside the A500-OCS-on-Pi-4 scope fence (§12), and consumes
exactly the inputs the milestone state file registers as inherited. Nothing in
the research record reaches into Custom Chipset or Historical Boot territory;
device *behaviour* is explicitly withheld (Decision 9), which is the correct
boundary. R0354's own deliverables — research, architecture design, ADR — are
complete in kind.

**Gate 1 (specification): partly, and forward rather than backward.** R0354
produces no technical specification of its own; the artefact that plays that
role is the architecture document's §6 release-sequence table, and **that must
change before R0355's own Gate 0** (Condition 12). Two of this review's
findings are also things a Gate 1 specification would have caught and must now
carry: the resolver's per-cycle contract (Condition 1) and the enumerated
blast radius (Condition 2). Neither reopens R0354.

## 7. The R0355 single-release proposal — split it

The architecture document §6 proposes one implementation release carrying:
region decode + chip/ROM storage + overlay + five conventions + timing classes
+ ROM load + the `handle_reset` hook + "disclosed suite revisions." Against
Roadmap §10 (one architectural concept per release) and Manifest §6.5, that is
three concepts with three unrelated blast radii:

- **A — the map.** Region decode, chip and ROM storage arrays, 24-bit masking,
  H-M1/H-M2/H-M3/H-M5 conventions, the ROM load API. Blast radius: the **30
  suites and 185 out-of-range markers** of Section 4(a), plus the four
  `machine_state_equal` helpers' `memory.data` reference. Touches
  `am_memory.h/.c` only.
- **B — the access class.** The timing-class field, `am_bus_cpu_cycle`'s new
  parameter, the UNCONDITIONED branch, H-4 and H-M4. Blast radius:
  `test_machine_timed_bus.c`'s phase assertions and its two direct
  `am_bus_cpu_cycle` call sites. Touches `am_bus.h/.c`. **Genuinely coupled to
  A** — the moment a ROM window exists it needs a class — so A and B belong
  together.
- **C — the overlay.** Overlay state, the setter, the reset assertion, the
  `handle_reset` hook, and the historical reset end-to-end. Blast radius:
  **every reset-and-step test in four composed suites plus `test_cpu_reset.c`**,
  as enumerated in Section 4(d). Touches `am_cpu.c` — the first CPU edit since
  R0353. **Not coupled to A or B**: ROM at $FC0000 can be loaded, decoded and
  read without any overlay at all.

Bundling C with A+B means ~34 suites change in one release for three unrelated
reasons at once, which is exactly the situation ADR-0015 Decision 11 split
R0352/R0353 to avoid — and its own Gate 2 endorsed that split. It also means
the release that first touches ADR-0015's normative reset trace is the same
release that rewrites the bounds contract of thirty CPU suites; if the
regression count moves, bisection has three candidate causes.

**Recommended:** **R0355 = A + B** (the historical address map: decode, chip and
ROM storage, masking, timing classes, ROM load, conventions H-4/H-M1/2/3/4/5) —
which leaves `am_memory_reset` behaving exactly as today, so ADR-0015's reset
trace and every composed suite stay green untouched; **R0356 = C** (the reset
overlay: state, setter, `am_memory_reset` assertion, the `handle_reset` hook,
H-M6, the composed-suite fixture revision, and the historical reset asserted
end-to-end with a synthetic ROM). Decision 8's blast-radius statement then
splits cleanly in two, each half with one cause.

## 8. Gate 3 model recommendation

`CLAUDE.md`'s scope boundary requires each Machine-Timing-class release's own
Gate 2 to decide its Gate 3 model explicitly rather than inherit one. That
requirement was written for Machine Timing, but the discipline (rule 10/14) is
general and the milestone state file carries no pin. **Recommendation: R0355
(A + B) at Gate 3 on Opus via `gate-new-mechanism-implementation`** — it
introduces the resolver, the array growth and a signature change on a subsystem
boundary, which is rule 13's escalation case squarely. **R0356 (C) likewise on
Opus**: it touches `am_cpu.c` and the normative reset trace. Gates 4 and 5 for
both follow the Gate Model Policy's ordinary rules.

---

## 9. Verdict

# PASS WITH CONDITIONS (12)

The architecture is right. All four Alternatives are decided correctly and for
the right reasons; the region model is the one ADR-0015 reserved and the one
§18.1 asks for; the overlay is placed with the owner §15.6 assigns; the class
parameter attaches at the seam R0352 built for it; the historical reset that
falls out of Decisions 4 and 6 is a faithful reading of the AHRM. Critically,
the review's sharpest worry did **not** materialise: ADR-0015 Decision 9's
normative `cck == 20` trace is preserved exactly under the timing-class change,
verified arithmetically. There is no contradiction to resolve and no document
has to yield.

What the ADR is not yet is *complete*. Two under-specifications would produce
out-of-bounds accesses if implemented literally; one blast-radius paragraph
understates the work by an order of magnitude; one Accepted ADR's contract is
amended without saying so; one Decision has no Alternatives entry and a
mis-stated cost. All twelve conditions are additions and corrections to the
existing text. None requires the ADR to be restructured and none sends R0354
back to Gate 0.

### Conditions

**Condition 1 (Decision 2 — the resolver's contract; safety-critical).** Add to
Decision 2: "**Resolution is per 16-bit bus cycle, never per accessor call.**
Each cycle of a multi-cycle access resolves its own address independently, so a
word or long access spanning a window boundary transfers each word from the
window that word's own address falls in; the offset a resolved cycle produces
is bounded by its own window's extent, which is what replaces the retired
`in_range` tests as the storage arrays' bound. Addresses are masked to 24 bits
**per cycle**, so a cycle at $FFFFFE followed by one at $1000000 resolves the
second at $000000 — the A23–A1 wrap of the real bus (F-M5)."

**Condition 2 (Decision 8 — replace the blast-radius statement).** Replace
Decision 8 with an accurate enumeration, in these terms: (a) **30 of 117
suites carry 185 out-of-range markers**, revised with cause per Condition 3;
(b) **every composed-machine test that resets and then executes** is affected —
not "reset-then-seed" — because `am_cpu_reset`'s vector fetches and every
subsequent instruction fetch below $040000 read `rom[]` under the overlay:
name `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`,
`test_timing_master_clock.c`, `test_machine_skeleton.c` and
`test_cpu_reset.c::test_machine_reset_cascades_cpu_reset_correctly`; (c) two
**behavioural** assertions must move to arbitrated addresses or a
cleared-overlay fixture, not merely be re-seeded — H-3's one-CCK denial
(`test_machine_timed_bus.c` Part B, 5 CCK vs 4) and Alternative C2's
low-address-first ordering (Part C, whose timed write at $200 would be ignored
under the overlay); (d) all **four** `machine_state_equal` helpers reference
`memory.data` by name and must be revised, and the new `overlay` bit must be
added to the compared state; (e) the **two test call sites** of
`am_bus_cpu_cycle` (`test_machine_timed_bus.c:775, :780`) join the Consequences
list, whose current claim that call sites are "confined to `am_memory.c`" is
true of production code only.

**Condition 3 (Decision 1 — the failure-injection consequence).** Add to
Decision 1: "Retiring range host-errors removes this codebase's **only**
mid-instruction Memory-failure injection point: a composed machine's CPU cannot
produce a NULL or uninitialised `am_memory_t`, so ADR-0015 Decision 2's
accessor-atomicity contract and Decision 6's step-failure contract become
unreachable from the CPU path, and the 185 handler-atomicity and
publication-placement assertions that depend on them (30 suites, including
`test_cpu_timing_exposure.c`'s starred byte-for-byte check) lose their trigger.
This is historically correct — real hardware has no such failure, and Bus Error
is not modelled — and it is a §24.2 redefinition of validated behaviour: each
affected assertion is either rewritten against a bench-fault-injection path
(the `timing.initialized = 0` technique `test_machine_timed_bus.c` already
uses) or retired with its cause recorded in the comment, never silently
deleted."

**Condition 4 (Decision 2 — the storage path is a host API, not a bus).** Add
to Decision 2: "The **historical** conventions (H-M1's $0000 reads and ignored
writes, H-M3's device placeholders, H-M5's ignored ROM writes) belong to the
**modelled bus path — the six accessors**. The storage sextet is a host-level
API with no historical counterpart (test seeding, observation §15.7, and DMA
participants whose slot is already granted); it resolves through the same
table but **reports a storage access outside a storage window with
`AM_ERROR_INVALID_ARGUMENT` rather than silently succeeding**, so a mistyped
seed address remains a caught error rather than a green no-op."

**Condition 5 (Decision 4 — the ADR-0015 contract amendment, disclosed).** Add
to Decision 4: "This **amends ADR-0015 Decision 3's contract that the storage
sextet is 'byte-identical to the bench behaviour of the six accessors'**: from
this ADR onward the sextet is byte-identical *except that it ignores the
overlay*, deliberately, because a DMA participant addresses physical chip RAM
and a test seeding chip RAM under overlay is preparing the world Kickstart's
first instruction will see. Disclosed as a §24.2 controlled redefinition; the
contract paragraph in `am_memory.h` is corrected in the same release."

**Condition 6 (Decision 5 — alternatives, cost, and placement).** (a) Add an
Alternatives entry **E. Who re-asserts the overlay on the RESET instruction**,
with at least: E1 — the machine observes the instruction and calls the setter
(consistent with `am_machine.c:11-15`'s R0326 precedent that "the component
that knows a reset happened is the machine", but requires the machine to learn
which instruction executed); E2 — `handle_reset` calls Memory's public setter
directly (the ADR-0005 pair, State Ownership satisfied since Memory validates
and owns; **chosen**, with the R0326 precedent named and distinguished: R0326
concerns the reset *sequence*'s cost, which the CPU does not know it incurred,
whereas the overlay re-assert is the RESET *instruction*'s own board effect,
which the handler is the only place that knows about). (b) Correct "a one-line
edit" to state the real shape: the setter's status is checked, not discarded
(the coding standard's no-silent-failure rule), and the call precedes
`cpu->pc += 2u` so a failure leaves `am_cpu_t` completely untouched, as every
other handler in the file does.

**Condition 7 (Decision 4 — the overlay's scope, stated once and precisely).**
Decision 4 says "the CPU's timed reads"; the architecture document §3 says "the
storage path ignores the overlay." These are different rules for a
bench `am_memory_t` (no bus attached). Adopt the architecture document's, in
Decision 4: "**The overlay is a property of the decode, honoured by the six
accessors whether or not a bus is attached, and ignored by the storage sextet
always.** `am_memory_init` leaves it clear and `am_memory_reset` asserts it,
so every existing bench suite — which inits and never resets — is unaffected;
the init/reset asymmetry is deliberate and is the model's statement that
**power-on is a reset**, not an init."

**Condition 8 (Decision 1 — the device windows' decoded extents).** F-M1 prints
the CIA windows as sparse register-select strides (`BF D000 – BF DF00`,
`BF E001 – BF EF01`, the varying digit at address bits 11–8), not as
contiguous ranges, and H-M2 declines to model mirrors. Decision 1 must
therefore state the decoded extent of each device window explicitly rather than
leave "CIA-B/CIA-A windows" to the implementer — including whether $BFD001
(odd byte inside CIAB's printed window) and $BFDF01–$BFDFFF decode as DEVICE or
UNMAPPED. Recommended convention, disclosed under H-M3: the contiguous ranges
$BFD000–$BFDFFF and $BFE000–$BFEFFF decode as DEVICE, with the odd/even byte
restriction and the RS3–RS0 register select left to the CIA milestone that
implements behaviour.

**Condition 9 (H-4 — name the convention's observable consequence).** Add to
Decision 2's H-4 sentence, and to the research record's H-4 row: "Because an
unconditioned cycle is granted at any parity, an unconditioned access taken
while mis-phased **leaves the CPU mis-phased**, so the next arbitrated access
pays H-3's one-CCK denial. Mis-phasing is routine (an odd boundary remainder,
or clause (i)'s 1-CCK stopped step), so H-4's convention is not only 'ROM is
never blocked' but also '**ROM does not re-phase the CPU**' — the second half
being the part bus-trace evidence would confirm or refute."

**Condition 10 (research record — two fidelity corrections).** (a) F-M4's
second quotation is truncated mid-sentence: restore "**in the higher
resolution video modes**" or mark the elision with an ellipsis; §1 claims the
quotations are verbatim. (b) Add one sentence to F-M2 or H-M6 naming the
tension **inside node0171** — "an additional copy of the system ROM responds
starting at memory location $00000000" versus "**All** memory and AUTOCONFIG
cards disappear" — and stating that H-M6 adopts the first reading, so the
choice is visible as a choice (§6.4).

**Condition 11 (Consequences — the bare-metal stack fact).** Add to
Consequences or Future Implications: "`am_memory_t` at ≈768 KiB cannot be an
automatic variable on the reference target: `src/hal/rpi4/link.ld` reserves a
**16 KiB** stack for core 0. With no dynamic allocation permitted, the
composed machine's storage on the target must live in static `.bss` (already
NOLOAD, zeroed by `boot.S`). Nothing breaks in R0355 — `kernel_main`
instantiates no machine state today — but this is a §14.4 constraint created
here, not foreclosed here. Host worst case measured at Gate 2: **≈3.0 MiB**
in the three functions holding four instances, against an 8 MiB default."

**Condition 12 (the R0355 plan — split it).** Replace the architecture
document's §6 release table with two implementation releases, per Section 7:
**R0355 — the historical address map** (region decode, chip and ROM storage,
24-bit masking, timing classes and the `am_bus_cpu_cycle` class parameter,
ROM load API, conventions H-4 and H-M1/2/3/4/5, and the out-of-range revisions
of Condition 3), with `am_memory_reset` unchanged so ADR-0015's reset trace and
all four composed suites stay green; and **R0356 — the reset overlay** (overlay
state and setter, the `am_memory_reset` assertion, the `handle_reset` hook,
H-M6, the composed-suite fixture revision of Condition 2(b)-(d), and the
historical reset asserted end-to-end against a synthetic ROM carrying F-M2's
ID/JMP/entry layout). Decision 8's blast radius splits with them.

### Recommendations (Francesco's discretion, non-blocking)

**R1.** Restore F-M1's outer row `C0 0000 – DF EFFF Reserved. Do not use.` to
the research record's table, so a reader can see that slow RAM, the RTC and the
chip registers are carved out of a reserved band and that $DD0000–$DFEFFF is
reserved.

**R2.** Claim the strength found in Section 4(g): state in Decision 1 that
masking lives in **Memory and not in the CPU** precisely so the CPU's computed
32-bit address — the value stacked in a Group-0 fault frame (ADR-0010) —
remains unmasked, as the MC68000 documents. It is a good reason and it is
currently invisible.

**R3.** Note for R0356's Gate 0 that a historically-reset CPU carries an **odd
SSP** (the ID/`$4EF9` longword), which is correct hardware behaviour and must
not be "corrected", but which interacts with this model's alignment checks if
an exception is entered before Kickstart loads its own stack pointer.

**R4.** Consider adding `-Wframe-larger-than=` to the test targets, so the fall
in stack margin from ~8,000× to ~2.6× becomes a compile-time guard rather than
a fact recorded once in this review.

**R5.** At acceptance, record in `MEMORY_SYSTEM_MILESTONE_STATE.md`: H-4 moved
from open to *convention adopted (ADR-0016 Decision 2)* with its trigger
carried forward; F-8 discharged; H-M1…H-M6 opened with their triggers; the
ADR-0005 retirement, noting that R0003's frozen `specs/interim_memory_model.md`
stays unedited (§11.2) and is superseded by ADR-0016 rather than amended; and
the ADR count (0016) with the conclusion that a new ADR was required, per the
project's convention of recording that judgement either way.

---

With Francesco's approval and the twelve conditions applied, ADR-0016 should
move to **Accepted**, R0354 should freeze as a documentation release, and the
implementation should proceed as **R0355 (the map) then R0356 (the overlay)**,
each at Gate 3 on Opus via `gate-new-mechanism-implementation`. Per the
milestone state file's standing practice, this pass 1 must be joined by a
second, blind pass with a reconciliation appendix before the merged union goes
to Francesco.

---

Key file paths for the record:

- `/home/francesco/projects/Aminds/docs/adr/0016-historical-address-map.md` (Proposed; Conditions 1, 3–9, 11 apply here)
- `/home/francesco/projects/Aminds/releases/R0354_Memory_System_Address_Map/docs/research_memory_system_ground_truth.md` (Conditions 9, 10; R1)
- `/home/francesco/projects/Aminds/releases/R0354_Memory_System_Address_Map/docs/memory_system_architecture.md` (Conditions 7, 12)
- `/home/francesco/projects/Aminds/releases/R0354_Memory_System_Address_Map/R0354_Memory_System_Address_Map.md`
- `/home/francesco/projects/Aminds/docs/adr/0015-timed-bus-path.md`, `/home/francesco/projects/Aminds/docs/adr/0005-cpu-memory-interaction.md`, `/home/francesco/projects/Aminds/docs/adr/0004-deferred-machine-bus.md` (parents, unmodified)
- `/home/francesco/projects/Aminds/include/aminds/am_memory.h`, `/home/francesco/projects/Aminds/src/machine/am_memory.c` (Section 4(a), (f))
- `/home/francesco/projects/Aminds/include/aminds/am_bus.h`, `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/src/machine/am_machine.c` (Section 4(b))
- `/home/francesco/projects/Aminds/src/machine/am_cpu.c` (`handle_reset` at line 52501; alignment wrappers at 2024–2075 — Section 4(c), (g))
- `/home/francesco/projects/Aminds/tests/machine/test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_timing_master_clock.c`, `test_machine_skeleton.c`, `test_cpu_reset.c` (Section 4(d) — Condition 2)
- `/home/francesco/projects/Aminds/src/hal/rpi4/link.ld` (16 KiB stack — Condition 11)
- `/home/francesco/projects/Aminds/MEMORY_SYSTEM_MILESTONE_STATE.md`, `/home/francesco/projects/Aminds/MACHINE_TIMING_MILESTONE_STATE.md` (registers — R5)
