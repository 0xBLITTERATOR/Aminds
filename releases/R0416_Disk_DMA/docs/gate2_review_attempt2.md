<!-- R0416 Gate 2, attempt 2 (scoped) - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. B-6..B-10, M-9..M-17, m-9..m-16. The decisive verifications: the de-const cascade is SEVEN signatures (proven by compilation; the fold is behaviour-neutral - 133/133 binaries green), R0103's conclusion must be retired by name; the const contract lives in ADR-0015 D2(b), ADR-0022's restatement and the am_memory.h block; and node0060 DEFINES 'ER' (Early read - Agnus-timed DMA transfer to RAM, 'Register used by DMA channel only', second member BLTDDAT) - CC-27's unsourced premise was false, missed because this shell's grep silently fails content matches on ISO-8859 nodes (LC_ALL=C /bin/grep -a is the corpus tool from now on). Applied as rev 3. -->

# R0416 — Disk DMA — Gate 2 Architecture Review (attempt 2, SCOPED)

**Model:** Opus 5, via this subagent's frontmatter default. Read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"` — subagent frontmatter takes precedence over the session model. The Machine Timing design-phase override is CLOSED (2026-08-24); R0416 is a Custom Chipset release, so rule-13 escalation governs. **No fallback observed.**

**Verdict: FAIL.** Findings numbered from where attempt 1 stopped: **B-6…B-10, M-9…M-17, m-9…m-16.**

Attempt 1's §6 verified-sound list is not re-litigated. Francesco's option (A) is not re-litigated either — and nothing below argues the fold was wrong. What is wrong is the **accounting of what folding costs**: the write path was decided, but its blast radius is understated by the same margin, and in the same direction, that failed rev 1.

**No repository file was modified.** `git status --porcelain` empty at entry and at exit. All experiments ran on a copy at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/declab`.

---

## 1. What was executed

| check | result |
|---|---|
| **Compile experiment:** apply S-1 exactly (`const struct am_memory *storage` → non-const in `am_bus.h`, `am_chipset.h`, `am_bus.c`, `am_chipset.c`), build `aminds_machine` | **FAILS** — `am_memory.c:740`, `-Werror=discarded-qualifiers` |
| cascade closed step by step until the tree builds | **7 signatures**, not the 5 S-1 names (below) |
| de-consted tree, all 133 test binaries run | **133/133 pass** — the fold is behaviour-neutral |
| S-6's "26,908 before" | **exact**: 26,889 (133 binaries) + 13 (`verify_repository.sh`) + 5 (`check_bus_discipline.sh`) + 1 (`check_no_dynamic_allocation.sh`) |
| `am_memory_storage_write16` traced to the metal | `resolve_cycle` → `storage_writable` → `path_word_write(…, timed=0)` → two `storage_byte_write` into `chip[]`. **No bus cycle, no chipset dispatch, no CIA, no derive.** Non-re-entrancy claim **sound** |
| mask infallibility | `AM_CHIPSET_BPL_PT_MASK` = `0x0007FFFE` → max `0x07FFFE`; +1 byte = `0x07FFFF`; `k_window_table[0]` = `0x000000–0x07FFFF` CHIP; `chip[512*1024]`; `storage_writable(CHIP)` true. **Cannot fail on the address** |
| B-5 casualty sweep, extended to **reads and writes** of all seven selects ($008/$01A/$020/$022/$024/$026/$07E), literal and via `am_chipset_custom_*` | **exactly one** casualty, `test_agnus_skeleton.c:1077` — the restated claim is correct |
| the 90-node union, re-run with a **binary-safe** tool (`LC_ALL=C /bin/grep -a`) against the shell's `grep` | **identical 90-node lists** — A-i/A-ii still stand |
| SRC-7's two quotations against node0193 / node0030 | **verbatim-exact**, both |
| node0192's five steps walked mechanically against D1's rule | steps 2/3/4 reproduce **exactly** (below) |
| m-6 against node0196 / node016D | **accurate** — "DSKSYNC (level 5, INTREQ bit 12)" vs "Bit 12, DSKSYN" |
| m-7 against `am_chipset.c` | **not applied to the ADR** — CIA/VERTB block is *above* `aud_tick` (3258); PORTS/EXTER + `derive_ipl` (3306) *below* |
| CC-25/26/27, SRC-7 numbering | **next free** (repo has CC-20…24, SRC-1…6) |
| milestone conformance | `CUSTOM_CHIPSET_MILESTONE_STATE.md:184` "Next action: DISK DMA" — **exact match** |

---

## 2. Blocking findings

### B-6. The de-const cascade is three signatures deeper than declared — and it lands on the functions R0103 exists to have made const. **Proved by compilation.**

S-1: *"`am_chipset_tick`'s `storage` parameter and the four public bus entries … become `struct am_memory *`… Every existing engine's code is UNCHANGED"*; S-6: *"the de-consting touches signatures and the one new writer, nothing else."*

Applied literally, the library **does not compile**:

```
src/machine/am_memory.c:740:29: error: passing argument 6 of 'am_bus_cpu_cycle'
    discards 'const' qualifier from pointer target type [-Werror=discarded-qualifiers]
```

`bus_cycle` (`am_memory.c:719`) holds `const am_memory_t *memory` and passes `memory` **as** the storage view. De-const it, and the next four errors are `am_memory_read32` (×2), `am_memory_read16`, `am_memory_read8`. De-const those, and the next four are `am_cpu_reset` (×2), `resolve_conditional_branch`, `resolve_dbcc`. Only then does the tree build.

**Seven signatures**, across three TUs and two public headers: `bus_cycle` (static), `am_memory_read8/16/32` (**public**, `am_memory.h:465/492/515`), `am_cpu_reset` (**public**, `am_cpu.h:19434`), `resolve_conditional_branch`, `resolve_dbcc`. Of the four `am_bus.h` entries S-1 names, only `am_bus_cpu_cycle` is reached from a const context at all; `am_bus_settle`, `am_bus_elapse` and `am_bus_instruction_boundary` are called from `am_machine.c` with non-const memory and cost nothing.

And the precedent is named in this repository's own `CMakeLists.txt` (R0103 block, lines ~46-59):

> "`am_cpu_reset`, `resolve_conditional_branch`, and `resolve_dbcc` **correctly remain** `const am_memory_t *` - they genuinely only read Memory. No new ADR."

R0416 makes that sentence false: after D9 those three can, through arbitration, cause a DMA write to chip RAM. An entire release exists whose subject was this const-correctness question; retiring its conclusion without naming it is exactly the "No Magic" failure §7.2 forbids.

**The good news, stated because it is Francesco's:** the fold *works*. All 133 test binaries pass on the de-consted tree. Option (A) costs 7 signatures, not 5 — it does not cost correctness.

**Repair.** Restate the blast radius with the seven signatures enumerated; name R0103 and retire its conclusion explicitly; correct S-1 and S-6.

### B-7. The const contract itself is retired, and it is not amended anywhere. **The amendment surface is two ADRs and one header block wider than ADR-0031 names.**

ADR-0031 amends **ADR-0026 D4 only**. The property being retired is stated in four other places, three of them normative:

1. `include/aminds/am_memory.h:61-82` — **"THE CONST CONTRACT, stated rather than left as an idiom (ADR-0015 Decision 2, obligation (b)), and RESTATED at R0406 … `const am_memory_t *` promises THE STORAGE IS NOT MODIFIED."**
2. `docs/adr/0015-timed-bus-path.md:183` — **adopted as decision text, union item 7**: *"`const am_memory_t *` promises the storage is not modified … stated as an explicit contract in `am_memory.h`."*
3. `docs/adr/0022-cia-8520-pair.md:404` — and this one sets the **precedent for what R0416 owes**: when CIA read side effects made the contract stop fully describing reads, ADR-0022's Consequences required *"the wiring release must restate the contract: device windows may carry documented read side effects; **the *storage* promise stands**."* R0416 is the release that breaks the half ADR-0022 preserved.
4. `src/machine/am_memory.c:735-737` — *"The parameter is const all the way down and no cast is needed at any of the four const call sites, because the fetch only ever READS"* — and `am_memory.c:228`, which cites the contract by name.

S-1 names copy (5) only (`am_chipset.h:~1661`). Under the R0413 "every copy" standard attempt 1 applied to B-5, this is the same defect one layer up: **ADR-0015 Decision 2's own decision text is retired by R0416 and is not amended.**

**Repair.** Amend ADR-0015 D2 obligation (b) in place (the ADR-0026 D4 convention), re-restate ADR-0022's contract sentence, rewrite the `am_memory.h` contract block, and add `am_memory.c:735-737` and `:228` to S-1's list. State the substantive consequence in the ADR: **after R0416, a timed read call can modify storage** — the contract survives only because no caller may hold a const view any more.

### B-8. CC-27's premise is **false**. The AHRM defines "ER" — in a node this release's own record marks USED. **§6.4 / protocol A-v.**

Three artifacts assert the same thing:
- ADR D6: *"CC-27 (M-7): an unsourced convention, not a settled fact — 'ER'/'early read' appears in exactly one node with no legend anywhere"*
- design §5: *"CC-27 (DSKDATR reads `dsk_dat` — 'ER' undefined anywhere)"*
- record F-DK1: *"a register CLASS the decode table has not met before"*

**node0060** (App B, Register Summary Address Order — the record's own line: "USED - App B address order for the disk registers") carries the legend, verbatim:

> "ER       Early read. This is a DMA data transfer to RAM, from either the disk or the blitter. RAM timing requires data to be on the bus earlier than microprocessor read cycles. These transfers are therefore initiated by Agnus timing, rather than a read address on the destination address bus."

The same node's table row, verbatim:

> ` DSKDATR   & *008  ER  P       Disk data early read (dummy address)`

with `&` legended as **"Register used by DMA channel only"** — and the class has a **second member**, `BLTDDAT & *000 ER A Blitter destination early read (dummy address)`, which a later Custom Chipset release will claim.

This is material three ways. (i) CC-27's justification collapses — it is not an unsourced convention; it is a *modelled divergence from a sourced statement*, which is a different row with a different reason. (ii) The legend describes precisely what D9 builds — an Agnus-timed DMA transfer to RAM — so the release's newest architectural surface has the source's own name, and the ADR says the source is silent about it. (iii) Modelling $008 as a plain CPU-readable port returning `dsk_dat` may still be right, but it must now be argued *against* "used by DMA channel only" and "dummy address", not in a claimed vacuum.

**How it was missed, recorded so it is not repeated.** This shell's `grep` is a function over ugrep, which **silently returns nothing** for content matches in these ISO-8859 nodes: `grep -ic disk node0060.html` → nothing, while `LC_ALL=C /bin/grep -ac` finds them. The record's and attempt 1's content sweeps used the failing mode; **my own M-7 in attempt 1 is wrong for this reason.** The *union* sweep is unaffected — I re-ran it both ways and the 90-node lists are byte-identical — so A-i/A-ii still pass. Future corpus sweeps must use `LC_ALL=C /bin/grep -a`.

**Repair.** Correct the record (node0060's disposition, F-DK1, F-DK9), rewrite CC-27's reason, and state whether DSKDATR's modelling changes. **This sends the release backward into its Gate 0 artifact**, not merely its Gate 1 ones.

### B-9. The spec is not value-complete at the one place it self-flags — and the address it suggests reproduces B-5.

S-5: *"move test_agnus_skeleton:1077's $DFF008 probe to a still-unclaimed address (**e.g. $DFF00A? — verify** unclaimed post-R0416 … and STATE the chosen address)"*.

A binding specification that instructs Gate 3 to choose and verify an address is Gate 3 inventing a decision — the precise thing B-4 exists to prevent (§7.2). Worse, the candidate is wrong: node0060 line 82, verbatim, `JOY0DAT     *00A  R   D       Joystick-mouse 0 data (vert,horiz)` — a live OCS Denise register that this very milestone will claim, at which point the moved witness rots silently exactly as $DFF008 does now.

**Repair — one line, and the evidence is already gathered.** Pin the address now. Extracting every offset App B lists and complementing over $000–$1FE gives the 35 even offsets the manual's own address-order table **never lists**: `$068 $06A $06C $06E $076 $07A $0AC $0AE $0BC $0BE $0CC $0CE $0DC $0DE $0F8 $0FA $0FC $0FE $10C $10E $11C $11E $1E6 $1E8 $1EA $1EC $1EE $1F0 $1F2 $1F4 $1F6 $1F8 $1FA $1FC $1FE`. Any of the $1E6–$1FC block is a permanent witness ($1FE excepted — the Copper NO-OP convention). Name one in S-5.

### B-10. The arming rule and its own acceptance assertion contradict each other. **Walked mechanically, as asked.**

node0192's sequence, verbatim: `2. Set DSKLEN to $4000 … 3. Put the value you want into the DSKLEN register. 4. Write this value again into the DSKLEN register. This actually starts the DMA.`

D1's rule: set `dsk_active` when a write has bit 15 **and** `dsk_len` bit 15 (tested before storing) was set; any bit-15-clear write clears it.

| step | write | `dsk_len` before | bit 15 before | result |
|---|---|---|---|---|
| 2 | $4000 | (any) | — | clears `dsk_active`; `dsk_len` := $4000 |
| 3 | V (bit15=1) | $4000 | **0** | **not armed** ✓ |
| 4 | V (bit15=1) | V | **1** | **`dsk_active` := 1** ✓ |

The rule reproduces the manual exactly, and step 2 matters precisely because it forces bit 15 low. **The rule is right.**

But design §4 suite 2 asserts *"re-arming needs the pair again after DSKBLK."* At completion the model clears `dsk_active` and **leaves `dsk_len` holding V, bit 15 still set** — D3 says so explicitly (*"the program then writes $4000 per the manual's step 5 — the model does not do it for them"*, correctly, per attempt 1 §6). So a single subsequent write with bit 15 set **arms immediately**. The assertion is true only *after* the program performs step 5, and is false as an unconditional acceptance item. Gate 3 hits this and must either invent a `dsk_len` bit-15 clear at completion (a fabrication — no source says the hardware clears DSKLEN) or silently reword the test.

**Repair.** Reword the suite to *"after the step-5 $4000 write, re-arming needs the pair again"*, and add the complementary assertion the mechanism actually has: **without** step 5, one write re-arms — which is the interlock's own logic and worth asserting on the record.

---

## 3. Major findings

### M-9. M-3 landed in one of three places. The deleted contract claim survives verbatim where attempt 1 named it.
D2's copy is deleted ✓. Attempt 1 said *"delete the contract claim from D2 **and from Future implications**."* Still present:
- `0031-disk-dma.md:234-235` — *"The drive/ADF layer implements D2's two entries and NOTHING else changes — **the contract is this ADR's gift to that release**."*
- `0031-disk-dma.md:228` — Rows at freeze: *"… **the drive boundary as the ADF layer's contract**."*
- `R0416_Disk_DMA.md:11` — Scope: *"the named drive boundary (**the ADF layer's future contract**)."*

The port-field alternative **is** argued in D2 ✓.

### M-10. The ADR's "Rows at freeze" list is stale in both directions.
It reads *"CC-25, the two recorded bugs, the stored-not-consumed ADKCON bits, the INDEX deferral, the drive boundary as the ADF layer's contract."* It **omits** CC-26, CC-27 and SRC-7 — three of this release's own numbered rows — and **includes** the claim M-3 deleted. This is the list the milestone register is populated from at freeze.

### M-11. Suspend/resume is stated for the transfer and undecided for the data — and the ADR and spec give two spellings of the completion clear.
D3/S-4 state the run condition and that state holds. Three sub-questions remain open, all reachable by any guest that clears DMACON mid-track:
1. Does **acceptance** (the WORDSYNC gate, the load into `dsk_dat`) continue while suspended, or stop with the transfer? S-4 puts acceptance in the transfer sentence and the arrival in the ungated input sentence; CC-26's overrun presupposes acceptance at arrival. Unresolved.
2. Are words arriving during suspend **lost**? Implied by CC-26's overwrite, never stated — and it is a data-loss disclosure, which under §7.3 rank 1 is owed on the record.
3. Does `dsk_synced` **survive** suspend? D1's *"cleared with active"* implies yes (suspend does not clear active), so a suspended-then-resumed transfer resumes mid-stream without re-syncing. That is coherent and probably right, but it is a choice no source makes and it carries no row.

And the two-spelling divergence R0413's F-6 lesson exists to catch: ADR D3 says *"active/**armed** cleared"*; S-4 says *"active/**synced** cleared"*. `dsk_armed` does not exist after the M-4 merge; `dsk_synced` is what D1 says clears with active. The spec is right, the authority document is wrong.

### M-12. The residual D9 creates has no row, no owner and no trigger.
D9: *"The read-only property becomes a stated DISCIPLINE."* Before R0416 the compiler enforced it. After, **nothing does** — I read `check_bus_discipline.sh`: check (3) forbids timed accessors and `am_bus_*` in participant TUs and permits the whole storage sextet, reads and writes alike. D9's own wording is honest (it claims the check keeps *the spelling*, not the read-only-ness), but this project's standing requirement is that every disclosed residual carries an owner and a concrete reopening trigger in the live register. This one is the release's largest and has neither.

Worth naming in the same breath, because it is cheap: the guard is one grep away — permit `am_memory_storage_write*` in `am_chipset.c` and nowhere else, or list the writing function. Whether to build it is a decision; leaving it unstated is not.

### M-13. The re-entrancy re-argument overstates in one clause and omits the half that is actually new.
D9: *"a pure byte store into `chip[]` — **it consults no decode**, raises no derive, re-enters no chipset path."* The non-re-entrancy is **sound** (verified to the metal). But it *does* decode: `resolve_cycle` runs three times per call. The available statement is both true and stronger: *the untimed path's decode is `resolve_cycle`, which is bus-blind, chipset-blind and overlay-blind (ADR-0016 U10) — which is why it cannot re-enter.*

The omitted half matters more. `am_memory_read16` calls `bus_cycle` **before** `path_word_read` (and `am_memory_write16` before `path_word_write`). After D9, a disk DMA write inside the grant is therefore **visible to the outer CPU access of the same address**. That is new — under the const view no nested mutation was possible — and it is defensible on hardware (the DMA slot precedes the granted cycle), but re-entrancy for a *writer* is a visibility question, not only a recursion question, and D9 answers only the recursion half.

### M-14. M-2's per-bug reasons reached D5 and nothing else — and the Alternatives entry now contradicts D5.
D5 ✓ (both reasons, and the DSKBLK-never-fires observable ✓). Not applied: design §5's row still reads *"rows; §6.4 against invented timing"* — the retired shared reason; design §4 suite 7 does not carry the observable. And **Alternatives (B)** still reads *"rejected (D5): §6.4 — inventing their timing would be fabrication wearing fidelity's clothes"*, which D5 now explicitly denies for bug 1 (fully specified, deterministic, below granularity — no timing is invented).

### M-15. m-7 was applied to the spec and not to the ADR.
D7 still says *"BEFORE the CIA/VERTB derive block."* Read in `am_chipset.c`: the VERTB latch and CIA streams run **above** `aud_tick` (3258); the PORTS/EXTER edge block and its `derive_ipl` (3306) run **below**. S-4's *"beside `aud_tick`, before `derive_ipl`"* is correct; the authority document is not.

### M-16. SRC-7 is numbered in the ADR and absent from the record attempt 1 named.
The divergence is correctly numbered, correctly reasoned and verbatim-exact in ADR D1 ✓. But the Gate 0 record still disposes node0030 as *"(DMAON = mirror AND)"* and F-DK1 still asserts the three-way citing node0193 alone, with no note that the sources conflict — which is the artifact attempt 1's M-1 pointed at. F-DK9 collected the m-3…m-6 repairs and did not collect this one.

### M-17. The Context still says "three genuinely new shapes."
D6 and D9 now name the other two firsts (the first memory-writing DMA channel; the first register with both a readable value and a read side effect) and the Consequences carry both ✓ — but the Context's own inventory was never updated, so the ADR's opening now contradicts its body. Attempt 1 §2 asked for the Context specifically.

---

## 4. Minor findings

- **m-9.** The ADR-0026 D4 amendment **quotes honestly** — the original wording is preserved intact, nothing is silently rewritten, and *"the read-only property this paragraph argued from becomes a DISCIPLINE, not a type"* is a fair characterisation of *"re-entrancy is safe by argument (const accessor, chip[] only …)"*. But the blockquote is **malformed**: it was inserted mid-paragraph and its last line swallows the opening of the original's trailing sentence (`… lands inside chip RAM infallibly. \`check_bus_discipline.sh\`'s am_cpu-side`), leaving the remainder outside the `>` markers as a lazy continuation. An in-place amendment must not absorb the amended text into itself; the record cannot later be read apart.
- **m-10.** D3's central sentence is a fragment: *"Each input word — DSKSYN (INTREQ bit 12, level 5) fires on DSKSYNC match…"*. `Each input word` never acquires a verb. Inherited from rev 1, but it is the paragraph that defines per-word semantics.
- **m-11.** The infallibility argument covers the address and omits `am_memory_storage_write16`'s other two returns (NULL, `!initialized`). NULL is handled by S-4's posture; `!initialized` is unreachable and should be *said* to be — ADR-0026 D4's read-side argument made exactly that argument for the fetch.
- **m-12.** "Strobe-shaped" does not say **which**: `custom_read_word` dispatches on a *class* (`…CLASS_BEAM`, `…CLASS_STROBE`), so a dedicated non-const entry needs either a new class constant in the shared decode table or a select special-case. Attempt 1's B-2 repair asked for the route to be named; the mechanism is verified available (`memory->chipset` is `struct am_chipset *`, `am_memory.c:394-420`), the dispatch shape is not.
- **m-13.** `AM_CHIPSET_DMACON_DSKEN` does not exist (only DMAEN/BPLEN/COPEN/SPREN/AUD0 do; DSKEN appears in a comment at `am_chipset.h:411`). The house pattern is one constant added by the consuming release; S-3/S-4 use `DSKEN` without naming it.
- **m-14.** CC-26 has a trigger and **no owner**, and appears **nowhere in ADR-0031** — only in the design table, the record and S-4. Every other row in this release carries "owner: the milestone release flow".
- **m-15.** The design's header still says *"the binding mechanism spelling is ADR-0031's own decisions (the R0413 lesson: one spelling, in the authority chain)"*. With S-3/S-4 now restating mechanisms, that sentence is stale — and M-11 shows the two spellings have already drifted once.
- **m-16.** `am_chipset.h:1651` says *"nine test files' cross-instance memcmp"*; the ADR says *"TWELVE machine_state_equal memcmps"*. Both are right (files vs. call sites) and a future reader will try to reconcile them. One clause in S-2 would stop that.

---

## 5. Verified sound in this attempt — recorded so attempt 3 does not re-run it

- **The write path is architecturally safe.** `am_memory_storage_write16` cannot re-enter the chipset or the bus; the masked pointer cannot fail; the fold is behaviour-neutral (133/133 binaries green on the de-consted tree). D9's *conclusion* is correct — B-6/B-7/M-13 are about its accounting and its argument, not its safety.
- **B-2 is closed as a route.** ADR D6, design §2 and S-3 agree; the mechanism exists and is correctly described; the new surface is named. Only the dispatch shape (m-12) is loose.
- **B-3's run condition is right** and the suspend/disarm distinction (DMACON clear = resumable suspend; DSKLEN bit-15 clear = terminal disarm) is a clean, well-drawn line. Only the data semantics (M-11) are open.
- **B-4 exists and is in the house shape** — S-1…S-6, "Authority (§11.1)", value-bearing. Its baseline number is exactly right. Its one open value is B-9.
- **B-5's claims are present in all four copies** (ADR Consequences, design suite 9, release doc Gate 1 line, attempt-1 entry), and the claim is **true**: the extended sweep over reads *and* writes of all seven selects finds exactly the one witness.
- **M-1/SRC-7's substance is right and verbatim-exact**; M-4's merge is right and its arming trace reproduces the manual step for step; M-5→CC-26, M-6, M-7→CC-27 (as a row; see B-8 for its reason), M-8's disclosure, m-1 (NINE, counted), m-2, m-3 (figures, individually), m-4 (RKM), m-5 (aliases), m-6 (spellings, checked against both nodes), m-8 (rate bounded, not modelled) all landed.
- **Numbering and scope:** CC-25/26/27 and SRC-7 are the next free identifiers; R0416 matches the milestone file's own next action exactly.

**Boundaries touched, stated explicitly.** §14.2 Layer Responsibility — the drive seam stays inside Paula's model ✓. §14.3 No Leakage / §14.4 HAL — untouched ✓. §15.6 State Ownership — nine fields owned by `am_chipset_t`, threaded-never-stored preserved ✓. §16.2 Component Isolation — **the participant/memory read-only boundary is deliberately opened**, which is now decided (D9) but under-recorded (B-6, B-7) and unguarded (M-12). §16.3 No Hidden Coupling — DSKBYTR's read effect is declared on the R0411 precedent ✓; the **new nested-write visibility** (M-13) is undeclared coupling between an in-flight CPU access and the disk engine. §16.4 — ordering given both ways and correct, though D7's parenthetical is wrong (M-15).

**Priority order (§7.3).** Historical Fidelity: well served on the interlock (walked and confirmed), sync, resync and interrupts; **under-served by B-8**, where a source that speaks was recorded as silent. Architectural Correctness: this is where the release still fails — B-6, B-7, M-12, M-13 are all one finding wearing four hats, that the write path was decided without its full accounting. Maintainability: B-10, M-9, M-10, M-11, M-14, M-15 are all the same "every copy" discipline, applied unevenly. Reproducibility: protected ✓.

**On the ADR question (§7.5).** ADR-0031 remains the right vehicle and a new ADR remains unquestionably required. It is not approvable in this revision. Its amendment surface is **ADR-0026 D4 (done), ADR-0015 D2 obligation (b), and ADR-0022's Consequences restatement** (B-7).

**On Gate 3's model.** Rule-13 escalation to Opus stays correctly claimed and nothing here calls for more — provided B-6…B-10 land first. Without them Gate 3 invents decisions, which is the one condition escalation cannot repair.

---

## 6. Verdict

**FAIL** — a recommendation to Francesco, not a gate-pass. Final approval authority is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

Before Gate 2 is re-attempted:

1. **B-6** — the seven signatures enumerated, R0103's conclusion named and retired, S-1/S-6 corrected.
2. **B-7** — ADR-0015 D2 obligation (b) amended in place, ADR-0022's contract sentence re-restated, `am_memory.h`'s contract block and `am_memory.c:735-737`/`:228` added to S-1.
3. **B-8** — node0060's ER legend and `&` code carried into the record, CC-27's reason rewritten, DSKDATR's modelling re-argued against what the source actually says. **This is a Gate 0 artifact change.**
4. **B-9** — the witness address pinned, from the sourced never-listed set.
5. **B-10** — suite 2's re-arming assertion reworded to what the mechanism does.

M-9…M-17 with the same revision; m-9…m-16 with it or at freeze.

**What this does not say.** It does not reopen Gate 0's escalation finding, it does not question the release's subject, and it does not say option (A) was the wrong choice — the compile experiment shows the fold is achievable and behaviour-neutral, which is the strongest evidence available that Francesco chose correctly. Two of the five blockers (B-6, B-7) are the bill for that choice arriving after the decision; one (B-8) is a source the project already had and had mis-swept; two (B-9, B-10) are a specification one revision short of complete. The engineering underneath — the interlock, the sync semantics, the interrupts, the slot discipline, and now the write path itself — continues to hold up under execution.

---

**Archive this review at:** `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/gate2_review_attempt2.md`

**Files that carry the findings (absolute):**
- `/home/francesco/projects/Aminds/docs/adr/0031-disk-dma.md` (B-6, B-7, B-8, M-9, M-10, M-11, M-13, M-14, M-15, M-17, m-10, m-14)
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/specs/disk_dma_implementation.md` (B-6, B-9, M-11, m-12, m-13, m-16)
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/disk_dma_design.md` (B-8, B-10, M-14, m-15)
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/research_disk_dma_ground_truth.md` (B-8, M-16)
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/R0416_Disk_DMA.md` (M-9)
- `/home/francesco/projects/Aminds/docs/adr/0026-bitplane-dma.md` (m-9)
- `/home/francesco/projects/Aminds/docs/adr/0015-timed-bus-path.md`, `/home/francesco/projects/Aminds/docs/adr/0022-cia-8520-pair.md`, `/home/francesco/projects/Aminds/include/aminds/am_memory.h` (B-7 — the unnamed amendment surface)