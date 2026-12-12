# R0586 - Gate 1 specification, section A: the held-word queue (the value rule), its state, events, placement and determinism

2026-12-12. Sonnet 5.5 (Gate 1; Gates 2 and 3 are Opus, `docs/gate0/t4_dependency_cost.txt` section 1). Status: PROPOSED for ratification with `docs/gate1/adr_amendments.txt`. Gate 1 writes nothing under `src/` or `reference/`; this is the text Gate 3 implements.

His decisions as received (Gate 0, `docs/gate0/risposta.txt`, `risposte_seguito.txt`): **"b: parte con la deroga §6.4"** (a declared convention from vAmiga `7ae9531039c54669eb821e748220652a3854d34b` and WinUAE `975a167c7636d563db1c8b3292f690b6f30e71d2`; "if a golden changes, the work stops and he is asked"); **"b: tutte le forme come negli emulatori"** (every writing form takes the emulators' refill-versus-write order; TAS and the other MOVE forms as the emulators have them, which `specs/order_table.md` records row by row); **"a: niente piu' errore (Recommended)"** (success = King's Quest I no longer shows "Software error - task held" and RoboCop 3 no longer shows Guru 0000000B, on the research script; Oracle epsilon = 0 on the acceptance set, on R0585's 35-title regression set and on the two titles; goldens unchanged, a changed golden = STOP); **"a: Spooky + King's Quest I (Recommended)"** (the sitting).

## 1. What the rule is, in one paragraph

The 68000 holds two words ahead of the program counter: `IRD`, the opcode of the instruction about to run, and `IRC`, the word after it. A word is read once, when it enters the queue; a later write to its address does not change it. The model today (ADR-0035 level 1) reads every word at the moment it is consumed, so a write that precedes the consume is seen. R0586 adds the held words as CPU state, takes the consumed value from them, and says for every instruction form whether its own memory write lands before or after the refill read (`specs/order_table.md`). It adds **no bus cycle and moves no bus cycle**: the held words are read through the same untimed accessor (`am_memory_prefetch_read16`, `src/machine/am_memory.c:1439`) the opcode read uses today, and the tail bus read of ADR-0035 level 1 stays where it is (spec section 6).

**Grade.** The MC68000 UM and PRM are silent on the plain 68000's queue (`docs/gate0/t1_source.txt` sections 1-4); the AHRM family says only that the 68000 prefetches and that self-modifying code "just ahead of the program counter" may not match (`/home/francesco/ahrm_adcd21/txt/node000C.txt`). The order per form is the two emulators' (HYPOTHESIS GRADE, admitted by ADR-0027 A1.6 item 2): a **declared convention, CC-51** (the id is re-read at integration: CC-50 is R0585's, the highest on `main` at `9ebca7a5`), under his Manifest 6.4 waiver. It is not a finding that the hardware does this.

## 2. Terms

`P` = the address of the instruction being executed; `L` = its length in bytes, a static function of the opcode word for every 68000 form (the extension words follow from the addressing modes and the size; `L` is the same value the handler consumes); `[A]` = the word at `P+L`, `[B]` = the word at `P+L+2` (`specs/order_table.md` section 0 gives the chain they come from). `Q` = the queue, the triple `(pq_pc, pq_w[0], pq_w[1])` with a validity mask `pq_valid` (bit 0: `pq_w[0]` valid; bit 1: `pq_w[1]` valid), `pq_w[0]` the word at `pq_pc` as it was read into the queue, `pq_w[1]` the word at `pq_pc+2`. **Names against ADR-0035 Decision 1:** that ADR calls the two queued words IR and IRC and the opcode being decoded IRD. Here `pq_w[0]` is ADR-0035's IR (the word that becomes IRD at the next dispatch; the emulators call the same register `ird` before the dispatch, G:`regs.ir`, E:`queue.ird`), `pq_w[1]` is its IRC. Section 1's "IRD" is this `pq_w[0]` seen from the previous instruction. "Peek" = `am_memory_prefetch_read16`: untimed, overlay-aware, no bus cycle, no side effect.

## 3. The state

**Where:** `am_cpu_t` (`include/aminds/am_cpu.h`, the struct whose last members are `cur_opcode` and `trace_pending`, `:19378` and `:19383` in the file at `9ebca7a5`): three new members appended after `trace_pending`: `uint32_t pq_pc; uint16_t pq_w[2]; uint8_t pq_valid;`. Appending keeps every earlier offset (the structure's size pin, if any, is re-read at Gate 3). The same struct is the Reference's (`reference/include/aminds/am_cpu.h`, the same text, ADR-0065 D1).

**Initial value and reset:** `pq_valid = 0` in `am_cpu_init` and in `am_cpu_reset` (`src/machine/am_cpu.c:20`, `:1833`). `pq_valid == 0` means "no word is held"; every consume then reads fresh, which is today's behaviour exactly.

**Validity:** a held word is used only if `pq_valid` has its bit AND `pq_pc` equals the address the consume asks for (`pq_pc` for `w[0]`, `pq_pc+2` for `w[1]`). A mismatch is not an error: the word is read fresh and the queue is rebuilt at the tail. The address check is a safety net, not the mechanism: the mechanism is the explicit events of section 4.

**Why three members and not the two words only:** the address is what makes a flow change that lands on the same address as the sequential one (`BRA.W *+4`, a `JMP` to the next instruction) distinguishable by the events of section 4 alone and a stale triple harmless; the mask is what keeps the common path (nothing held) at one predictable branch.

**Optimization permitted (Gate 3's choice, to be shown observationally equal by test T-P12):** store a word in `Q` only if it differs from a fresh peek at the same point (a held word equal to memory is indistinguishable from a fresh one, since the only writers between the two are the instruction's own write, covered by its snapshot, and DMA, section 10). Then `pq_valid` is nonzero only after a writing instruction whose write hit its own next words, and the hot path is one load and one branch at dispatch and at the tail.

**Savestate.** The repository has no machine savestate in the CPU module at `9ebca7a5` (`grep -rn "savestate\|am_cpu_save\|am_cpu_load" include/aminds/*.h`: no CPU hit). Therefore: `Q` is not serialized because nothing serializes `am_cpu_t`. If a later release adds a savestate, `Q` must be in it (a restore with `pq_valid = 0` is the safe degenerate case: it equals today's model). Gate 3 re-reads this grep and states the result in its record; the claim is checked, not assumed.

## 4. The events: what fills, consumes and refills the queue

Every event below is stated against "success". The CPU's contract "untouched on failure" (`am_cpu.c`'s dispatch, the status paths at `:56108-56135`) is kept: **`Q` changes only in the commit block of a successful instruction**, together with the registers; a failed execution (a fault returned before commit) leaves `Q` as it was.

| event | what happens to Q | source of the rule |
|---|---|---|
| **Dispatch** of the instruction at `P` | opcode = `pq_w[0]` if `pq_valid & 1` and `pq_pc == P`, else a fresh peek at `P`. For a writing form (a row of `order_table.md`, flagged in the dispatch entry) take the snapshot `A_s = ` held-or-peek of `[A]` and `B_s = peek(P+L+2)` NOW, before the handler runs (no write has happened yet) | spec section 5; the order table |
| **Extension word 1** (the word at `P+2`) | = `pq_w[1]` if `pq_valid & 2` and `pq_pc == P`, else the handler's own read as today | the AHRM sentence; both emulators' `readExt`/`get_word_000_prefetch` |
| **Extension words 2..n** (`P+4` ...) | read at their consume time, as today (the real chain reads each when the previous is consumed; the two differ only if a write of the SAME instruction lands between the two reads, which no form of the table does except the dual MOVE, whose row says the new value) | `order_table.md` rows W15, W17 |
| **Sequential success tail** of any instruction | `pq_pc = P+L`; `pq_w[0] = ` (`L == 2` and the old `Q` held `w[1]` for `P`) ? old `pq_w[1]` : (writing form ? `A_s` : fresh peek at `P+L`); `pq_w[1] = ` (np-before row ? `B_s` : fresh peek at `P+L+2` taken NOW, after the writes); validity bits set accordingly | the order table's `[A]`/`[B]` columns; the `L == 2` propagation is the chain itself (an instruction without an extension word consumes no `IRC`, so `IRC` becomes `IRD` unchanged) |
| **Flow change** (taken Bcc/BRA/DBcc, BSR, JSR, JMP, RTS, RTR, RTE; and a branch that lands on the sequential address) | `pq_valid = 0` then the target's two words are read fresh NOW (after the instruction's writes) or on demand: the same value. A taken flow never keeps a held word | `order_table.md` sections 1 (W23) and 3; WinUAE `fill_prefetch_full_000_special` (G:7810, :7837, :7840, :8006, :8027, :8087), Moira `fullPrefetch` (E:864, :901, :1376, :2165-2187, :5283) |
| **Exception entry** (TRAP, TRAPV, CHK, divide by zero, illegal, line A/F, privilege, trace; interrupt autovector and vector entry; Group 0 bus/address error) | `pq_valid = 0`; the handler's two words read fresh. The frame words and the Group 0 IR/PC fields are R-AE-IR, R-AE-FETCHPC, R-AE-PREFETCH (out, named in `docs/gate1/register_row.txt`) | WinUAE `Exception_normal` N:2890-2908; Moira `jumpToVector` D:926-983; ADR-0011, ADR-0024 A1 |
| **Status-register change**: MOVE to SR, ORI/ANDI/EORI to SR, and the CCR twins | `pq_valid = 0`, both words fresh at the tail (option (a) of question D2; if he chooses (b) the held word becomes `IRD`, section 2 of `order_table.md`) | UM p.6-3 (the next instruction is fetched after the update; `t1_source.txt` 2.2); WinUAE `fill_prefetch_full_ntx` (G:5574, :6815) |
| **Reset**: `am_cpu_reset` and the power-up | `pq_valid = 0`; the vector fetch of ADR-0035 D3 is untouched | ADR-0035 D3 (X-P15) |
| **The RESET instruction** (not the pin) | an ordinary sequential instruction: `L == 2`, so `pq_w[0]` of the NEXT is the held `w[1]` (the word after the RESET). The held word survives the reset pulse | both emulators (G:6913 `fill_prefetch_next`; E:4935 `prefetch`); AHRM ColdReboot, `node02E3.txt:67-75` ("reset / jmp (a0) ;CPU Prefetch executes this ... the RESET and JMP instructions must share a longword") |
| **Overlay change** (the CIA OVL bit) | **nothing**: the queue is untouched (section 7) | section 7 |
| **STOP** | the CPU halts: no tail, `Q` untouched; after the interrupt that wakes it, the entry is an exception entry (above). STOP's immediate is consumed fresh as today (X-C1, `am_cpu.c:51706-51731`) | ADR-0035 X-C1 |
| **Odd `pc`** | the Address Error path of the dispatch precondition: exception entry (above) | ADR-0010/0011 |
| **Trace** (T set) | the trace exception is an exception entry at the next instruction's start (ADR-0087 D1; `trace_pending`): `Q` is invalidated as for any exception entry. RoboCop 3's chain runs under it | ADR-0087 |
| **Halted/double fault** | the machine stops; `Q` is irrelevant | ADR-0010 |
| **DMA writes into code** | not tracked (section 10) | section 10 |
| **Savestate** | section 3 | section 3 |

**The `L == 2` propagation is the one rule beyond the table's per-form columns.** It makes a stale `IRC` survive one more instruction when the intervening instruction has no extension word (`NOT.W D0`, `NOP`, a not-taken `Bcc.B`, `ADDQ #n,Dn`), exactly as the chain does. It is exercised by test T-P4 and by a mutant (section 8).

## 5. How the roughly 600 inline extension reads take their value from the queue

Level 1 reads extension words inline at 601 sites (ADR-0035 Decision 1's annotation; `docs/gate0/t2_current_model.txt` section 1(c): 515 of the form `am_memory_read16(memory, cpu->pc + 2u ...)`). The value rule needs exactly ONE of them to change: **extension word 1 of an instruction that starts with a held `w[1]`** (section 4's row). Extension words 2..n and every read after a write inside the same instruction keep today's inline value (the order table says which: none differs).

**The requirement** (not the code): the value returned for the word at `P+2` in the instruction that dispatches at `P` is `pq_w[1]` when `pq_valid & 2` and `pq_pc == P`. The bus cycle is unchanged (the read still happens, timed, at the same slot, through the same `am_memory_read16`; only the returned VALUE is replaced). A held word never causes a read to be skipped and never causes an extra one.

**Two shapes Gate 3 may choose between; Gate 2 judges** (this Gate recommends F1):

- **F1, a CPU-local funnel**: a `static inline` helper in `am_cpu.c`, `am_cpu_ext1_value(cpu, addr, bus_value)`, applied at each of the sites whose address is `cpu->pc + 2u` of the dispatching instruction (the sites are found by a mechanical grep, the helper is the identity when `pq_valid == 0`); the sites are edited, the memory module is not. Cost: a many-site mechanical patch (visible in the diff, auditable by `grep`; a site missed is a form that keeps today's value, caught by test T-P10's table-driven sweep over all 1,123 handlers' extension-word-1 reads).
- **F2, an override inside the CPU's bus-read path** (`am_memory_read16` for CPU accesses, or `am_bus_cpu_cycle`): one site, no handler edited. Cost: it puts a per-access check on the hottest path shared with the Blitter-contention code (SC2's list in `check_cck_structure.sh`), and the memory module is shared by every master; it must be proven CPU-only. Not recommended.

The Reference carries the same F1 text (the patch is one text on both trees, `specs/reference_correction_plan.md`).

**The dispatch-time snapshot of a writing form** (`A_s`, `B_s`) needs `L`. For the 68000's forms `L` is a pure function of the opcode word; the dispatch table (`am_cpu_init`'s index, R0365) is where a per-opcode `{pq_row, L}` pair is derived, once, from the same tables that decode the opcode (the table of `order_table.md` section 1 is the list of opcodes that get a `pq_row`). Everything else gets `pq_row = 0` and takes the plain tail rule. The `np between` form (ADDX/SUBX.L, row W05) needs its `B` read between its two writes; it is the one form whose handler calls the snapshot itself.

## 6. Bus placement stays at ADR-0035 level 1

- The tail bus read of ADR-0035 (`src/machine/am_cpu.c:56229-56247`: `am_memory_read16(memory, cpu->pc, &ahead)`, value discarded, none when `stopped` or `pc` odd) is **unchanged in address, count, slot and value use**: its value stays discarded. The held words come from untimed peeks, which charge nothing and never touch the slot grid.
- Therefore the Blitter's contention view (R0395's grid), `am_bus_cpu_cycle`, and every `(n, r, w)` row published by the timing tables are unchanged. The `[A]`/`[B]` words are not read twice on the bus.
- The address stream the real chip produces differs from the model's (the tail reads `pc` where the hardware reads `pc+2`; ADR-0035's own hypothesis-grade note, `t2_current_model.txt` section 1(b)): it stays, as ADR-0035 D7 ("residual: cycle-exact placement") says. R0586 does **not** discharge D7; it adds the VALUE half beside the placement half and says so (`docs/gate1/adr_amendments.txt`).

## 7. The overlay case

**What the emulators do** (this Gate read both). WinUAE `map_overlay` (`memory.cpp:2653-2722`) rebuilds the memory banks and ends with `m68k_setpc_normal(m68k_getpc())` (`:2718-2720`; `newcpu.h:584-592`), which calls `m68k_setpc` (`newcpu.h:397-401`): it recomputes the host pointer (`regs.pc_p`, `regs.pc_oldp`) and sets `regs.pc`; **it reads no word and does not touch `regs.ir`/`regs.irc`**. The call site is `bfe001_change` (`cia.cpp:1322-1336`), which runs on a write to CIA-A's port: no queue event. vAmiga's memory map update (`Memory.cpp:834-946`, `updateMemSrcTables`/`updateCpuMemSrcTable`; `ovl` read at `:855`, the blend at `:935-940`) does not reference the CPU's queue (`queue.ird`/`queue.irc` do not occur in the file; `grep` at Gate 1). **Both emulators keep the held words across the overlay change**: the words already fetched are executed from the queue, the next word is fetched from the new map.

**The hardware evidence.** The AHRM's ColdReboot code (`node02E3.txt:67-75`) relies on exactly this ("reset / jmp (a0) ;CPU Prefetch executes this ... must share a longword": the JMP is already in the queue when the reset changes the map). And ROM code that clears OVL does it by `MOVE.B #2,$BFE001`: in the Kickstart 1.3 ROM read in place, the sequence `13FC 0002 00BF E001` is at ROM offset `$100` (that is at `$F80100`, in the ROM's high mapping, outside the overlay window), so the words held across that write are in ROM-high and **do not change with the overlay**: Kickstart 1.3's boot is unaffected by the rule (the Gate 3 board and PC comparison will show it).

**The proposed rule:** **no special case.** The held words survive an overlay change exactly as they survive any other memory change; the overlay window is `$0-$7FFFF` only (it covers no other address), so a held word fetched with the overlay up and consumed after the dismissal is the OLD (ROM) word, as in both emulators; the next word is read through the overlay-aware peek in the new map. ADR-0035 Decision 1's stated reason against a stored lookahead (the MCL68 divergence across an overlay dismissal) was a divergence against a model WITHOUT a queue (`t2_current_model.txt` section 1(a)); the rule here is the opposite and expected to flip that assertion if it fires. **This is question Q2 for him** ("ratification_questions.txt"): the alternative (b) invalidates `Q` on an OVL change (no emulator does it; it would make a title that clears OVL from low RAM execute the new word, which differs from both emulators and from the AHRM recipe).

**What Gate 3 must find out and report, not assume.** (1) Whether the MCL68 harness (`tests/mcl68/mcl68_run.c`; `grep -n "overlay\|OVL\|BFE001"` finds nothing in it at `9ebca7a5`) or the machine ever executes across an overlay dismissal: R0425's design note (`releases/R0425_CPU_Prefetch_Queue/specs/prefetch_implementation_design.md:143-149`) says a stored lookahead diverged on MCL68 at a dismissal, but names no program; Gate 1 could not locate it. (2) The number of titles of the 35-title set that dismiss the overlay from code below `$80000` (expected 0: Kickstart's code is in ROM-high; trackdisk-loaded games run after the dismissal). Both are measured by the first Gate 3 run and written in `docs/gate3_record.md`; a flip of an existing assertion is reported with its form and amended only under section 8's rule.

## 8. The test plan (the release's own tests, `releases/R0586_CPU_Prefetch_Queue/tests/host/`)

New tests go in this release's folder (CLAUDE.md, 2026-09-22). Harness reuse by include. **Fail-first:** each new test is run first against the base tree (`git archive` of `main` at `9ebca7a5`, built in a scratch tree) and must FAIL there for the stated reason; then against the corrected tree and PASS.

| id | what it pins | fail-first on the base |
|---|---|---|
| T-P1 | KQ1's shape: `NOT.W (A0)+` over the displacement of the following `DBF`; the DBF is taken with the OLD displacement (the word held) | the base takes the new displacement |
| T-P2 | RoboCop 3's shape: a writing instruction that modifies the NEXT opcode word (row W01/W03/W07, one each): the next instruction executes the held opcode | the base executes the new opcode |
| T-P3 | the table-driven sweep: one case per row of `order_table.md` section 1 (W01-W24), a program in a RAM page that writes its own `[A]` or `[B]` (the destination address aimed at the right word), asserting HELD vs NEW exactly as the table's two columns say, B/W/L where the row has sizes | rows that change fail on the base; rows "as today" pass on both (these are the guard that the rule changes nothing it should not) |
| T-P4 | the `L == 2` propagation: a stale `IRC` survives an intervening `NOP`/`ADDQ #n,Dn`/`Bcc.B` not taken, and is replaced after a one-extension-word instruction | fails on the base for the propagation cases |
| T-P5 | every flow change refills: a taken BRA/Bcc/DBcc/JMP/JSR/BSR/RTS/RTR/RTE never executes a held word; the JSR row D1 per his answer | passes on both (a negative guard), fails on a mutant |
| T-P6 | exception entry and SR change: `Q` invalidated (TRAP, line A/F, divide by zero, trace, interrupt entry; MOVE to SR, ANDI to SR and the CCR twins per his answer to D2) | a mutant that keeps `Q` fails |
| T-P7 | reset: `pq_valid == 0` after `am_cpu_reset` and `am_cpu_init`; the RESET instruction keeps a held word (the ColdReboot shape) | a mutant that clears on RESET fails |
| T-P8 | the overlay case: with OVL up a word is held; OVL is dismissed by a write to CIA-A's port; the next instruction is the OLD word; the one after it comes from the new map (section 7) | fails on the base |
| T-P9 | failure atomicity: a fault inside an instruction (address error on the operand) leaves `Q` unchanged | a mutant that updates `Q` before the commit fails |
| T-P10 | the extension-word-1 funnel: for every handler whose first extension word is at `P+2`, a held `w[1]` is the value returned and the bus cycle count and slot are unchanged (a sweep over the dispatch table); the cycle table is untouched | a missed site fails |
| T-P11 | bus placement unchanged: the published `(n, r, w)` rows and the tail read's address/count equal the base's for every opcode of the table | passes on both |
| T-P12 | the optimization of section 3 (only if taken): the "store only if differs" form equals the full-queue form on a randomized sequence of writing forms | n/a (equivalence) |
| T-P13 | the Reference twin: the corrected Reference's CPU and the machine's CPU return equal states on T-P1..T-P9's programs | fails if one tree is patched |
| T-P14 | hot-path cost: the existing host bench, +3 % rule | measured, recorded |

**Mutants** (`mutate_prefetch_queue.py`, the R0585 form; each must be CAUGHT): M1 flow change keeps `Q`; M2 SR change keeps `Q`; M3 `L == 2` propagation removed; M4 np-before row treated as np-after (and the converse); M5 `Q` cleared on an OVL write (the rejected overlay alternative); M6 the `pq_pc` check removed; M7 `Q` updated on a failed instruction; M8 ext word 1 not taken from `Q`; M9 the dual MOVE (W17) treated as np-before; M10 the `np between` ADDX.L treated as np-before; M11 snapshot taken after the write instead of before.

**Existing tests expected to flip (named from `docs/gate0/t4_dependency_cost.txt` section 4; Gate 3 lists the real ones by running, and each is reported before it is amended).** The rule for amending another release's assertion is the project's own: allowed only because a ratified rule changed, with a note at the assertion ("R0586: was <old>, CC-51"):
- `tests/machine/test_cpu_instruction_cycle.c`, `tests/machine/test_cpu_dispatch_index.c`: assertions that a handler reads its extension word from memory as it is after an earlier write in the same program.
- `tests/vectors/vecmem.c` (wraps `am_memory_prefetch_read16`; `tests/check_vecmem_wraps.sh` pins that the wrap exists): the wrap must stay; if the queue adds a second use of the accessor, the guard's expectation is re-read.
- the MCL68 suite (`tests/mcl68/mcl68_run.c`, `Test_Suite.bin`): if any program runs across an overlay dismissal or writes its own next words, its recorded expectations flip (section 7).
- R0425's X-P/X-C1 cells and R0565's CC-47 rows (the cells that assert "the value is the current memory word").
- Expected NOT to flip: every timing row (section 6), the Copper/Blitter/CIA suites, `am68k_vectors` (it compares no queue word today, R0367).

## 9. The sitting plan (his "a: Spooky + King's Quest I")

Lesson of R0585 (carried): first measure where the rule-absent machine FIRST differs from the rule-present one in the quantity the board compares, then set the minimum from that. The quantity here is the per-field fold of `board_compare.sh`'s step 5 (`tools/board_compare.sh:549-550`: frame, serial, barriers, fold per field).

1. **Gate 3 measures** (PC): for the King's Quest I research script, the first field at which the machine with the rule and the machine without it differ in the fold (`board_compare.sh`'s own per-field fold on the PC side), and the field of the System Request on the base (about 883 per his own note). The board row's field count is that field plus a margin, not a guess.
2. **Row 1: Spooky Town under rule L**, the shipped image's rule-L row (the F image of this release): 73/73 windows, every window `lead_min_us >= -5000`, because `check_cck_structure.sh` is expected to read DIFFERS (a change to the consume path re-lays `enter_one_cck`; R0585's one-hunk Copper change moved SC1 from 3,612 to 3,644 instructions, `releases/R0585_Copper_Skip_Halt/docs/gate0/t4_board_cost.txt` section 1). Margins at the last sittings: R0584 worst t=325 -94 us; R0561 worst -1,752 us.
3. **Row 2: a board Oracle on King's Quest I**, no input (the rule fires shortly before field about 883), the field count set by step 1.
4. Images: one F image of the release (no P image, his "c: non mi serve piu' il Pico"). Both rows on it. The two rows are described in a table (kernel / log name / outcome to verify) in the run sheet (his standing rule).
5. **The failure modes foreseen are injected on the PC and shown distinguishable before an image is delivered** (his standing rule): the rule absent (the System Request frame), the rule present, the overlay row (section 7), a wrong `Q` on reset; Gate 4 writes them.
6. Bare-Metal Target Validation is his alone: no board run is made or simulated by any Gate.

## 10. Determinism and the scanline loop

- The CPU runs whole inside the bus process (ADR-0065 D1; Manifest v2.2 section 17.2): `Q` is CPU state read and written only there; no other process sees it. The held words are read through the untimed accessor from the memory model's storage as the bus process holds it at that colour clock, in program order: the same inputs give the same words on every run (scanline determinism, Manifest 4.4, is not touched).
- **DMA writes into the queue's words are not tracked** (named): a chip write (Blitter, disk, bitplane pointer area) into the word at `P+L` or `P+L+2` after the snapshot is invisible to a held word (as on hardware after the fetch); a write that lands between the dispatch snapshot and the hardware's fetch time is seen by the hardware and missed by the snapshot, by at most one instruction's duration. Nothing in the 35-title set is shown to depend on it; it is a recorded residual of the convention, not a defect found.
- The Oracle (ε = 0) compares the machine with the Reference; both carry the same text, so it proves the two copies agree, not that the rule is right (`t4` section 4); that is why the rule's grade is declared.

## 11. Smallest Correct Change, and what stays out

In: three `am_cpu_t` members; the dispatch-entry `{pq_row, L}` data for the rows of the table; the snapshot at dispatch; the tail update; the extension-word-1 value (F1); `pq_valid = 0` at reset and at the invalidating events; the same text in the Reference by patch.
Out, named (each a register row, `docs/gate1/register_row.txt`): the cycle-exact per-instruction pipe (ADR-0035 D7); the handler-prefetch pair after an interrupt entry (X-P16); the faulting-refill composition (X-P5, X-P6, R-AE-PREFETCH, R-AE-FETCHPC, R-AE-IR); the 68010's loop mode; the 68020+ cache; DMA writes into the queue; the JSR order if he chooses (a); the not-taken-flow `Bcc` dummy reads. No unrelated refactor; no handler's cycle count, `(n, r, w)` row or bus placement changes.

## 12. Gate 3's order of work (the cost of every step stated)

1. Build the base in scratch; locate the 601 sites; write the helper F1 and T-P3's table from `order_table.md` (the table is the specification of the test, not a copy of the code).
2. Fail-first run of T-P1..T-P9 on the base.
3. The machine's change; the Reference's change by base plus patch (`specs/reference_correction_plan.md`); `reference/` equal to the patched tree.
4. The goldens check first (`specs/goldens_plan.md`): a changed line STOPS the Gate.
5. The 35-title regression with the Oracle at epsilon = 0 (R0585's `regress_all`), the two titles, the bench, `check_cck_structure.sh`.
6. Mutants, then the existing tests that flip (listed, then amended with the note).
7. Verify exit 0.
