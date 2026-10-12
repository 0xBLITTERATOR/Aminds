# R0542 Denise on core 1 (board half) - Gate 2 Architecture Review, attempt 2

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`), as Gate 0's rule-13 escalation (`R0542_Denise_Core1_Board.md:5`) and Francesco's **"Q6 Opus"** require; it is also `gate-architecture-review`'s frontmatter default.
- Configured effort: **high**. `~/.claude/settings.json` sets `modelSettings."claude-opus-5-5".effortLevel = "high"`; the repository's `.claude/settings.json` holds only `permissions`.
- The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply.
- No fallback was observed.

**This is a recommendation for Francesco's approval, not a gate-pass** (Manifest, Human and AI Collaboration; Roadmap section 3).

**Reviewed** (at `main` `fa8e7893`; cited `adr:n`, `spec:n`, `it:n`):
- `releases/R0542_Denise_Core1_Board/docs/adr_0081.md` (ADR-0081 PROPOSED revision 2);
- `specs/denise_core1_board.md`;
- `docs/a_q1_domande.md`;
- `docs/prototype/p_g2_*`;
- `docs/gate2_review_attempt1.md` (the closure baseline).

**Binding inputs:**
- ADR-0079 and ADR-0080 (RATIFIED): D2.4, D3.1, D3.5 (2), D4.2, D10.4, D12, D14, D15.
- ADR-0072 D9 and A1.D3 (R17 (e)); Q2b at `docs/adr/0072-presentation-detached.md:299` and `:373`.
- `tests/check_component_observation.sh`.
- Francesco's answers "R0542: Q1 a, Q2 S-1, Q3 a, Q4 iv, Q5 a, Q6 Opus."
- R0541 Q5's pass rules.
- Manifest v2.1 §4.4, §6.3-6.5, §7.3, §14.2, §16.3, §17.3, §17.8.

## What I ran

Nothing in the repository was edited, committed, pushed or tagged. `git status` was clean before and after. Nothing touched the board. No ROM, ADF or firmware bytes were read or written. Nothing is left running. The scratch tree `/home/francesco/projects/r0542-g2b-scratch/` (outside the repository) was **deleted** afterwards.

1. **Citation scripts.**
   - `verify_quotes.sh`: **ALL QUOTATIONS PRESENT (139 checks)**.
   - `verify_quotes_gate1.sh`: **ALL QUOTATIONS PRESENT (239 checks)**.
2. **B1, the committed check against the revision-2 wiring.** I made a `git archive HEAD` tree and applied `docs/prototype/p_g2_wiring.patch` (it applies with zero fuzz). Then I ran `tests/check_component_observation.sh` **unedited**: rows (1)-(17) and (7c) all PASS, exit 0. This reproduces P4 part 1.
3. **R16-R19 in the ON view, done my own way.** I made a scratch copy of the script with one block after (7c) that runs `r16`, `r17`, `r18`, `r17e` and `r19` with `local $CORES_ON = 1`.
   - **R16: 0 findings.**
   - **R18: exactly P4's three findings:**
     - (a): the eleven paths, 21 sites;
     - (b): `&m->` four times against three allowed;
     - (b): bare `m` to `am_machine_cores_start` and `am_machine_cores_set_class`.
   - **R18 (c), (e): none.** R17's one finding is R0541's, already declared in (7c). **R19: 0.**
   - **R17 (e) fired twice, and nobody had run it:** "R17 (e) (2): src/hal/rpi4/main.c calls guest_set_present_window( at [none], want exactly one call", plus its companion. See CA.
4. **The blind spot, with a mutant of my own.** Under `#ifdef AM_CORES` I added `(void)g_machine.bus.fqw;` to `ks_on_status`.
   - The committed script: row (17) PASS. It is blind.
   - The ON view: "R18 (c): ks_on_status names a machine object (g_machine)".
   - So the author's finding is confirmed: rows (1)-(17) read the OFF view only (`$CORES_ON = 0`), and (7c) runs R12-R15 and R17 only (`check_component_observation.sh:2827-2895`).
5. **Other frozen checks touching the patched files, in the scratch tree.**
   - Pass: `check_board_hash`, `check_display_window_spelling`, `check_interlace_gating`, `check_denise_process_structure` and eight more.
   - `check_smp_barrier` B11/B12, `check_smp_flip` F2/F3 and `check_smp_release` R8 fail only because the scratch tree has no git history (`git show <base>` fails). They pass in the repository, and the patch touches none of their files.
6. **C1, the codegen.** I compiled `p_g2_kcell.c` with `aarch64-none-elf-gcc` 15.2.1 and `-O3 -mcpu=cortex-a72 -mgeneral-regs-only -mno-outline-atomics -ffreestanding`.
   - Writer: `ldr x5,[x3]; add x0,x5,#1; str x0,[x3]; dmb ish; ...field strs...; add x5,x5,#2; stlr x5,[x3]`.
   - Reader: `ldar x6,[x5]`; field `ldr`s; `dmb ishld`; `ldr x1,[x5]; cmp x6,x1`.
   - No exclusive-pair or LSE instruction in the object.
7. **DDI 0487 M.d**, held outside the repository, read with pdfminer under `python3 -I`:
   - B2.3.7 Barrier-ordered-before, printed B2-278: the DMB FULL clause, the **DMB LD** clause ("E1 is a Memory Read Effect ... E3 is a DMB LD Effect ... E2 is an Explicit Memory Effect"), and the Release/Acquire clauses (R0536's excerpt `ddi0487_md_b2_3_ordered_before.txt`);
   - B2.3.9, the External visibility requirement (no cycle in Ordered-before).
8. **The code behind C3, C5 and the drain:**
   - `am_bus.c:1702-1770` (`cores_spin`);
   - `:1820-1823` (`am_bus_cores_quiesce`);
   - `am_machine.c:1184-1193` (the instrument hash exclusions);
   - `am_machine_cores_set_class` (`am_machine.c`);
   - `bus_pres_push_row` (`am_bus.c:1527-1537`).

---

## 1. Closure of attempt 1

| item | verdict | evidence |
|---|---|---|
| **B1** | **Closed in design; open on the declared list and on the wording of A-Q2 (CA, CB, CC)** | R16 (g) (ii) and R18 (c) hold in **both** views (I verified this, items 3-4 above). The frame hash in `fb_on_line` is ε-safe: it reads the log slot handed to the sink in `am_bus_present` (outside the clock, on core 0) and writes only HAL statics. The window skip leaves `win_pers == 0`, so `bus_pres_push_row` copies every colour word at the same offsets (`am_bus.c:1527-1537`); `fb_on_line` still draws. The `cores:` block printed by the stage after `on_status` is ε-safe: copies only. The pin it breaks, R17 (e) (2), was **not** found (CA). The stage reads `am_cores_t`, against ADR-0080 D4.2 (CB). |
| **C1** | **Closed** | The writer is correct; my codegen matches P5. Correctness on ARMv8 is in section 3. W9 rule 7 holds: there are no exclusives. `ee` has its own cell (prototype `ee_cell_t`, sizeof 128). The post-torn rule is one rule, printed (`snap=span`). Two text gaps are N3 and N4. |
| **C2** | **Closed** | `counted = (taint == 0)` is taken before the decrement, matching `smp_bar.c:527`, `:537-538` and `:585` (`BAR_TAINT 32`, "the print's own and the 31 after it"). Every accumulator is restricted to counted intervals. The host test has six mutants. "Any print" is a reading with a check (but see N5). |
| **C3** | **Closed, as A-Q3** | `wait_spun[name]++` sits after the immediate test fails, at the same place as `fqw++` (`am_bus.c:1724-1726`). The header calls it "real waits per name" (`am_machine.c:1191`). So `wws` is exactly the wrap-wait analogue of `fqw`. It is zeroed at start (`am_bus.c:1790`) and excluded from the hash. |
| **C4** | **Closed in substance; one wording defect (CE (iii))** | `[CH]` pools the P-class interval histogram over windows 185-200, which is enough for a pooled p95 at 1,024-cycle resolution (ADR-0079 D5.5 allows this). The lower-edge rule under-flags when the rank falls in the bin that straddles 96,450. |
| **C5** | **Closed** | The clamp is in D7.2 and D10.5, with a host-test mutant. It matches the stall record's own clamp (`am_bus.c:1694`). |
| **C6** | **Closed** | Helpers are `static inline __attribute__((always_inline))`, enforced by rule 9 with a mutant. An always_inline function that cannot be inlined is a compile error. |
| **C7** | **Closed** | Rows 2 (with D12.3), 6 and 10 are now "amends". Row 25 covers D3.5 (2)/D9 with `site=`. D10.3 states "counted intervals" as a **reading**, gives the one-to-one argument on *Capricorn One* (no step closes two fields, peak 229 lines) and states the *State of the Art* differences, which lie outside the eight windows. Row 17 says "a reading" and A-Q1 (lxxiii) lists it. The Italian page no longer says "parola per parola" (it:26). This is correctly a reading, not a change. |
| **C8** | **Closed (N8)** | `test_bf_e2e.c` drives the real machine with the attach order, the per-step flag and the board's own routine, on the serial and cores host schedules, over at least 400 fields of both titles, through the real step 6, with five mutants. It is a precondition of run sheet (b). |
| N1, N3, N4, N5, N7, N8, N9, N10, N12, N13, N14 | **Closed** | `mmu.h:69` is `MMU_DEVICE_BASE 0xFE000000u` (N7). `am_bus.c:1789-1790` zeroes the counters (N10). |
| N2 | **Closed (N10 below is a small remainder)** | Refusals (12) and (13) were added. |
| N6 | **Moot** | H and W draw. |
| N11 | **Closed in D14 and spec 6.6; one regression** | Spec section 7 still reads "worst replay >= 54,000 ticks is a defect" (`spec:357`). See N1 below. |

---

## 2. New findings

There is no BLOCKING finding. CA-CD must be met **before Francesco sees A-Q1, A-Q2 or A-Q3**: they change what the questions say or list. CE belongs to the same revision.

### CA - The ON-view list is incomplete: R17 (e) (2) fires in the cores images, and D17.6's extension would not run it (CONDITION, before the questions)

**The evidence** (item 3 above):
- `cores_view` resolves **every** `AM_CORES\w*` conditional (`check_component_observation.sh:530`), so `AM_CORES_FRAME_HASH` too.
- So `#ifndef AM_CORES_FRAME_HASH` around `main.c`'s `guest_set_present_window` (D8.3, `adr:103`; `p_g2_wiring.patch`) removes the call in the ON view.
- R17 (e) (2) (ADR-0072 A1.D3, R-WINDOW-COUPLING's mechanical half, `check_component_observation.sh:2758-2763`) then reports "calls guest_set_present_window( at [none], want exactly one call" and the companion message.

**What is wrong with the text:**
- D17.4 (`adr:184`), D17.6 (`adr:188`), A-Q1 (lxvi) (`adr:353`) and A-Q2 (a) (`adr:375`) extend (7c) to "R16 and R18" only. R17 (e) and R19 belong to the same row (17) (`:2814-2818`).
- A-Q2 says the frame-hash and `cores:` wiring are settled "in either view". The Italian page says "l'impronta dello schermo e la riga ` cores:` non danno nessun problema" (it:34). **Both are false for the H and W images.**

**The substance is harmless.** With no window declared, every colour word is copied, so R-WINDOW-COUPLING's hazard (the sink reading outside the copied range) cannot arise. But A-Q2 tells Francesco the list is **exact**. This is the same class of defect as B1, a pin change in the cores images left unlisted, though much smaller. A second one would be blocking.

**Required:**
- (i) Add R17 (e) (2) to D17.4's declared list, with its decision (D8.3, R-BF-WINDOW).
- (ii) Make (7c)'s extension run **all of row (17)'s rules** in the ON view (R16, R17, R18, R17 (e), R19). Record the full run as evidence; P4 ran only R16 and R18.
- (iii) State that the ON view is the **union** of H/W's and K's macros, a configuration no image has, and name the image of each declared item. Or read one view per image kind.
- (iv) Fix in the spec the exact source form of the two cell-word copies.
  - The prototype writes `o.pub = m->cores.P.pub; o.repl = m->denise.replayed_serial;`. These are plain lvalue reads of `_Atomic` objects, i.e. implicit **seq_cst** loads (ADR-0079 D2.11 / ADR-0080 D4.2 chose explicit acquire/release).
  - Writing them as `atomic_load_explicit(&m->..., ...)` instead adds four `&m->` sites to R18 (b).
  - So the "exact" list depends on a form the spec does not state. Gate 3 would otherwise fail (7c) or quietly fall back to seq_cst.

### CB - The stage reads `am_cores_t`, which ADR-0080 D4.2 (ratified) reserves to `src/machine`; this is unlisted (CONDITION, before the questions)

- ADR-0080 D4.2: "`am_cores_t` ... **Only `src/machine` code reads or writes it**" (`docs/adr/0080-denise-replay-on-core-1-cores-schedule.md:82`).
- The stage's `o.pub = m->cores.P.pub` (spec 5.5.2 items 4 and 5, `spec:256-257`; `p_g2_wiring.patch`) is a HAL read of `am_cores_t`.
- D12's assembly monitor on `&cores->P.pub` is ADR-0080's own ratified exception. The stage's read is not.
- It is not in the Amends table, A-Q1 or A-Q2.

**Required:** do one of these.
- List it, as an annotation of ADR-0080 D4.2 in A-Q2 (a)'s declared items.
- Take `pub` another way: A-Q2 (b)'s machine function, or derive the lag from a bus word. Show that it equals `pub` in P and is harmless in S.

### CC - A-Q2 is fair in structure, but three of its claims are inaccurate, it leaves out its strongest true argument, and it under-states (d) and under-costs (b) (CONDITION, before the questions)

See section 4 for the full view. Required edits, mirrored in the Italian page:
- **(i) Call (a) what it is.** Strike "No pin is edited" / "edits no frozen check text and no frozen machine file" as advantages (`adr:375`, `adr:380`), and "Nessun testo di controllo modificato" (it:37). The replacement:
  - (a) **amends** ADR-0072 D9's closed inventory (R18 (a), R18 (b), and R17 (e) (2) by CA) **for the cores configuration**;
  - it does so through an exact declared list in row (7c), which is itself a frozen check text and is edited;
  - Amends row 26's kind is "amends, by A-Q2", not a neutral "by A-Q2".
- **(ii) State the strongest true argument, which the question leaves out.** Every declared item implements a text Francesco has already ratified:
  - `am_machine_cores_start` after the window, in the stage: ADR-0080 D15.6;
  - the drain behind the `colour[0]` read at the status print: ADR-0080 D3.5 (2), D15.6;
  - the class switch at the field boundary and the `cores:` block: ADR-0080 D15.4, ADR-0079 D5.3;
  - `fqw`/`ww` on the status line: ADR-0080 D14;
  - the stall record's `FATAL` printer: ADR-0080 D10.4;
  - the lag and the wait ticks: his Q3 (a).

  ADR-0072 D9's inventory simply was not updated when those were ratified. This, not "(7c)'s form", is what separates (a) from Q2b.
- **(iii) Say what Q2b refused.**
  - `ks_copy_bench` was an **optional** prediction aid that **read and wrote** the model's own buffers (R17), named Paula's ring (R15 (b)), and called `memcpy` from the HAL, which changed the model's code generation (R19 (3)).
  - Its own author recommended **no** (`0072:299`, `:373`).
  - (a) only reads counters, writes no buffer, adds no call in the model's path, and is confined to non-default images (CC (vi)).
  - The one pin both touch is R18 (b).
- **(iv) Correct "the form you already ratified for the cores configuration (ADR-0080 D2.1)"** (`adr:380`, it:37, it:42).
  - The ON-view declared-list form was R0541's **Gate 3** implementation of "amended where it lives" (spec 8.2 of R0541). The script comment cites ADR-0080's ratification.
  - Francesco saw it in R0541's Release Document (`R0541_Denise_Core1.md:229`) and approved R0541's freeze.
  - It covered the **machine's own** rules (R12-R15, R17), not the HAL's reads of the machine.
  - Say "the form R0541 used, and you approved at its freeze, for the machine's code"; do not say "you ratified it for the cores images".
- **(v) State (d)'s real consequence.**
  - It is not only "sittings (b) and (c) cannot be made". **No cores board image can exist at all**, not even image C, because `am_machine_cores_start(m, ...)` from the stage is itself an R18 (b) finding.
  - So (d) withdraws the board half of ADR-0080 D15, which he ratified, and returns the milestone, not only the release, to a decision of his.
  - Also say plainly whether (d) excludes (b) and (c) (`adr:378-380` reads both ways).
- **(vi) Cost (b) fully.** (b) also removes the HAL's read of `am_cores_t` (CB) and the HAL's call of a bus-level function (§14.2, D17.3 (c)).
  - That call has precedent: R18 (b) already admits `am_cia_port_a_pin(&m->chipset.cia_a, ...)` and `am_memory_load_rom(&m->memory, ...)`.
  - (b) does **not** remove the two `m->bus.stall` rows unless its function also returns the stall record (`adr:186`, `adr:207` say "no (a) rows").
- **(vii) State that A-Q3 depends on A-Q2.** `fqw` and `wws` are readable only under A-Q2 (a) or (b).
- **(viii) Name the default flip in R-CORES-ONVIEW's trigger.** The C-image items (start, drain, stall copies) become the **shipped** image's inventory when Francesco flips `AMINDS_SMP_CORES`, and R16/R18's OFF view will then no longer describe the shipped image.

### CD - A worker stall in the P -> S drain is reported as an instrument stop, which misroutes a ratified R-Q3-RETURN stop (CONDITION, before the questions)

**What the code does:** `am_machine_cores_set_class` calls `am_bus_cores_drain_switch` on P -> S and returns its status: `if (st != AM_OK) return st;`, so `AM_ERROR_WORKER_STALLED` with a stall record (`am_machine.c`, `am_machine_cores_set_class`).

**What the spec does with it:** spec 5.5.2 item 5 and 6.4 (a) (`spec:257`, `:302`) map **any** non-`AM_OK` return to `FATAL cores-class refused class=... field=...`. D7.4 and A-Q1 (lxvii) name that line "an instrument stop, **not R-Q3-RETURN**" (`adr:95`, `adr:354`).

**The consequence:** a genuine worker stall on a legal program at a class switch would print as an instrument stop and escape R-Q3-RETURN ("a `FATAL` on a legal program in any sitting returns Q3", ADR-0079 D2.6 (f)). The grammar already has `wait=drain-switch` but no `site` for the switch (`site=(?:step|status)`, `spec:237`).

**Required:**
- On `AM_ERROR_WORKER_STALLED` from `set_class`, print `FATAL cores-stall wait=drain-switch ... site=switch` (grammar, token table and checker mutant extended).
- Keep `FATAL cores-class refused` for `AM_ERROR_INVALID_ARGUMENT` only.
- Correct (lxvii).

### CE - Specification corrections in the same revision (CONDITION; Gate 3 cannot proceed without them, but they do not change the questions)

- **(i) The status-drain `FATAL` path in H and W omits `bh_flush()`.** Spec 5.5.2 item 3 has `board_cores_fatal_line(...); uart0_tx_flush(); return 2;` (`spec:255`). A-Q1 (xliv) requires the hash image's halt paths to call `bh_flush()` first. Without it, a stall at a status print would lose the buffered `[BH]`/`[BF]` lines.
- **(ii) The `cores:` block's guard and `kind=w` are unspecified.**
  - D7.1 and spec 5.1 say image C prints no `cores:` field. But the prototype prints it under `#ifdef AM_CORES` (`p_g2_wiring.patch`), which includes C.
  - The spec defines no macro that marks "H, W or K", and none that tells `board_cores.c` it is in W (`kind=w`).
  - Name the guard (for example `defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)`) and the forced-wait definition. A new compile definition is a new A-Q1 item.
- **(iii) The `[CH]` flag rule.**
  - The bin `[96,256, 97,280)` contains 96,450, so "flag when the lower edge is above 96,450" (D7.3, `adr:94`; spec 6.7) never flags a pooled p95 between 96,450 and 97,279.
  - Print the rank's bin as `[lo, hi)` and report "indeterminate at bin resolution" when `lo <= 96,450 < hi`.
  - This is a ratified recorded reading; it should not be biased toward silence.

### NOTES

- **N1** Spec section 7 still reads "worst replay >= 54,000 ticks is a defect" (`spec:357`), against N11's correction in D14 and 6.6.
- **N2** Spec 4.5's mutant reads "`wws` = 0 with `ww` > 0 and `fqw` > 0 ... INVALID under (b)-(c) only" (`spec:170`). Under A-Q3 (b) ("`fqw` > 0 or `wws` > 0") that boot is **valid**. It is INVALID under (c) only.
- **N3** `g_k_ee` and `g_k_priv`: "`_Alignas(128)` ... nothing else in its lines" (`spec:294`, `adr:113-114`) is guaranteed only if the **type** carries the alignment, so that sizeof rounds to 128. The prototype's `ee_cell_t` does this. State it with `_Static_assert(sizeof(...) % 128 == 0)`, as D9.1 does for `k_cell_t`.
- **N4** Say what a `snap=torn` `[CK] 1` line prints in its numeric fields (zeros, or the previous good values), so that the grammar checker and the rule script cannot read them as data.
- **N5** "Any print voids" is checked over `guest.c`'s three loop sites (D10.6, spec 6.8 (2)). Prints reached through the callbacks are outside the check:
  - `ks_field` -> `ks_swap_boundary` (11 `uart0_puts`) and `ks_disk_swap` (19) in `main.c`.

  Under hands-off they do not fire. Name them in the reading, or extend check (2) to the callbacks. (`ks_persist`'s card write is not a print. It is core-0 time inside `on_field`, the same in both classes, as in R0536.)
- **N6** The `[R0542 KS] [FAIL] am_machine_cores_start` line (spec 5.5.2 item 1) is not in the grammar (5.3) or the token table, yet "every captured line must be in the grammar" (D7.5).
- **N7** P4's wiring was checked, never compiled.
  - Its `#include "board_cores.h"` sits inside guest.c's `#ifdef AMINDS_BOARD_HASH` block (patched line 790), so K and C would not compile.
  - `board_cores.h` was a stub.
  - The record should say "static check only".
- **N8** C8's test should add the mutant "**the window declared**", which is R-BF-WINDOW's own failure mode: D8.3 says it makes every `[BF]` differ, and the test should show the FAIL.
- **N9** The `am_bus_cores_quiesce` call updates bus instrument words: `wait_n[QUIESCE]`, `wait_spun[QUIESCE]`, `spins`, `wait_max`, and `stall` on a stall.
  - D17.3 (d)'s "Nothing is written to the machine" is true of the copies, not of the call.
  - All of these words are hash exclusions (`am_machine.c:1184-1193`), so ε = 0 is unaffected. Say so.
- **N10** Refusal (13) refuses `AMINDS_VSYNC_ALIGN` with `CORES_K` only. H, W and C with it are combinations nobody sits (R0535's rule). Refuse them, or state why not.
- **N11** On the [CK]/[CH] UART burst:
  - At t = 200 it grows by the `[CH]` line, but it follows window 200, so it cannot touch the eight windows.
  - The ordinary burst (status line plus three `[CK]`, about 1-1.5 KB [inferred]) drains at 11.52 KB/s within about 7 fields, inside the 31 voided intervals.
  - A one-line statement would close it.

---

## 3. C1 on ARMv8: can core 0 accept a torn snapshot? No.

**The two code paths:**
- **Writer** (core 1, the single writer): `W_odd` = `str s+1`; DMB FULL (`dmb ish`); the field stores `W_d`; `W_even` = `stlr s+2`.
- **Reader** (core 0): `R_s1` = `ldar`; the field loads `R_d`; DMB LD (`dmb ishld`); `R_s2` = `ldr`. It accepts iff `s1` is even and `s1 == s2`.

**Case 1. A field load reads a value of publish k+1 (or later).**
- `W_odd(k+1)` is Barrier-ordered-before `W_d(k+1)` (DMB FULL clause, B2-278).
- `R_d` is Barrier-ordered-before `R_s2` (the DMB LD clause, B2-278: a read before a DMB LD is ordered before every later explicit memory effect).
- If `R_s2` read a value coherence-before `W_odd(k+1)`, then Ordered-before would contain a cycle: `W_odd -> W_d -> (observed by) R_d -> R_s2 -> (from-read) W_odd`. The External visibility requirement (B2.3.9) forbids that.
- So `s2 >= s+1` of k+1, and since `s1 <= s_even(k)`, `s2 != s1`: the read is rejected.

**Case 2. `s1` is the even value written by publish k's `stlr`.**
- Every `W_d(k)` is Barrier-ordered-before `W_even(k)` (the Release clause, B2-279).
- `R_s1` (Acquire) is Barrier-ordered-before every `R_d` (the Acquire clause, B2-278).
- So no `R_d` can read a value older than publish k's.
- Combined with case 1, an accepted snapshot is exactly publish k's.

**The C11 view gives the same result.** The release fence after the odd store synchronises with the reader's acquire fence through any field value read (fence-fence synchronisation), so the odd store happens-before `R_s2`. This is Boehm's 2012 seqlock form, and GCC maps the fences to `dmb ish` / `dmb ishld` (observed).

**Remaining points:**
- The initial state (all zero, seq 0) is read as a consistent zero snapshot.
- Two successive stores to `seq` stay ordered by coherence.
- Core 1 runs with DAIF masked and is never preempted (`spec:390`).
- **W9 rule 7 holds:** `ldar`/`stlr`/`dmb` are not exclusives, and the reader is core 0's code, outside the worker's range anyway.

---

## 4. My view on A-Q2 and A-Q3

**A-Q2. Is (a) in substance the amendment Francesco refused at R0532 Q2b? Mechanically, partly yes. In substance, no.**

*The ways it is the same:*
- It is an amendment of ADR-0072 D9's closed inventory: R18 (a), R18 (b), and R17 (e) (2) (CA).
- It is done by declaration rather than by editing R18's text. That is a difference of form, not of effect.
- The question must say so plainly. Saying "no pin is edited" is the same kind of comfort sentence that caused B1.

*The ways it is different:* it differs from Q2b on every axis that made Q2b refusable:
- Q2b was optional and recommended against. These items carry out decisions he ratified (ADR-0080 D3.5 (2), D10.4, D14, D15.4, D15.6; Q3 (a)).
- Q2b wrote the model's buffers. (a) writes nothing; only the drain call updates hash-excluded instrument words (N9).
- Q2b changed the model's codegen. (a) changes no code in the model's path.
- Q2b would have reached the shipped image. (a)'s items are confined to images built with `AMINDS_SMP_CORES`, until he flips the default.

*Recommendation, and how I would put it to him:*
- **I agree with the recommendation (a)**, once CA-CC are met.
- I would tell Francesco this: refusing every option, which is (d), is consistent with Q2b but inconsistent with his own ADR-0080 D15. The real choice is between (a), which completes the inventory where the reads are and is the smallest correct change (§6.5) with no frozen-file edit, and (b), which keeps the HAL out of `am_cores_t` and out of bus-level calls, at the price of a second function in frozen `src/machine`.
- (b) is the closer fit to Architectural Correctness (§14.2, ranked above Maintainability in §7.3). But the HAL already calls component-level functions through `&m->` (`am_cia_port_a_pin`, `am_memory_load_rom`), so (a) is within existing practice.
- (c) is rightly not recommended: it hides the reads (§16.3).
- (d)'s consequence is understated (CC (v)).

**A-Q3. The options are fair, and the recommendation (c) is right.**
- `wws` is exactly the count of wrap waits that found the record unreplayed at entry, the same semantics as `fqw` (section 1, C3).
- (a) is the ratified clause read literally, with its vacuous conjunct; (b) weakens "and" to "or"; (c) keeps the "and" and its stated purpose.
- **The risk under (c) is small.** With a mean delay of 43.5 µs before every step call, core 1's per-line time (a replay of about 32 µs plus the delay) exceeds core 0's production time. The queue therefore backs up to depth 256, and every wrapping step's wait for "every record closed in the step" must spin [inferred].
- Two additions: the dependency on A-Q2 (CC (vii)), and the N2 slip in the rule script's mutant.

**The Italian page.**
- **Faithful** to the English except where the English itself is wrong (CC): "Nessun testo di controllo modificato" (it:37), "che hai già ratificato" (it:37, it:42), "non danno nessun problema" (it:34).
- It also omits the true reason (CC (ii)) and the real scope of (d).
- **Readable for a non-developer:** the A-Q3 section is clear. The A-Q2 section is understandable but explains the precedent in one line ("una funzione che toccava quell'inventario"). It should say in plain words what that function did (wrote into the machine's own memory, for an optional measurement) and why this case is different.
- Remaining jargon (`fb_on_line`, `fqw`, `replay`, "programma di scena") is acceptable with the glosses already given.
- After CA-CD the page must be rebuilt anyway: its header (it:3) already forbids showing it before Gate 2 passes.

---

## 5. Fresh read: what else I checked and found sound

- **The thirteen refusals.** They are coherent. `AMINDS_LAYOUT` (`CMakeLists.txt:120-140`) and `AMINDS_VSYNC_ALIGN` (default OFF, `:270-272`) exist. See N10.
- **The three print sites.** These are the rewind note (`guest.c:1093`), the LED line (`:1104-1112`) and the status block. The other loop prints all end the run (`:946-954`, `:1015`, `:1022`). See N5 for the callbacks.
- **The taint.** The class table has period 16 with 8 S and 8 P, so 32 voided intervals stay balanced. 250 - 32 = 218 counted intervals, 109 per class: D14's arithmetic holds.
- **The drain at the status print.**
  - In S, `pub < replayed_serial`, so it returns at once. In P it waits for core 1 to finish what was published, with acquire.
  - It does not deliver rows (not a drain), so `[BF]` timing is unaffected.
  - Its wait falls in the print's voided interval.
- **The H and W images now draw.** Nothing the sittings judge changes.
  - `[BH]`, `[BF]` and the waits do not depend on the drawing.
  - The cost is only pace: full-row copies plus drawing on core 0, against a stop needing at least 15.1 fields a second to reach 3,000 by 205 s; R0522 ran 50 a second with drawing.
  - A framebuffer that is not ready still hashes, because the tap precedes the `ready` test.
- **The `[BF]` grain is unchanged by the fold into `fb_on_line`.** The sink is invoked in the step's closing drain (R16 (a)-(d)), and ADR-0080 D7.4's wrap wait delivers every row of the field by the step's end.
- **A-Q1 (i)-(lxxx).** Beyond CA-CE, these are unlisted:
  - the R17 (e) (2) consequence of the window skip (CA);
  - ADR-0080 D4.2 (CB);
  - the `site` for the switch stall (CD);
  - the guard and forced-wait definition (CE (ii));
  - the start-failure line (N6).

  As in every earlier Gate 2, the list is not yet exhaustive. These are its gaps.
- **R-Q3-RETURN, the tripwire's meaning, the pass rules and ADR-0080's cells, waits, deadlines and `FATAL` semantics.** These are untouched, apart from the routing defect CD, which the fix restores.

---

## Verdict: **PASS WITH CONDITIONS** (a recommendation for Francesco's approval, not a gate-pass)

**No BLOCKING finding.**
- B1's design is sound: R16 (g) (ii) and R18 (c) are kept in both views, verified here.
- The committed checks' blindness to `AM_CORES` code is real, verified with an independent mutant.
- The rest is put to Francesco. C1-C8 are closed.

**Before Francesco sees A-Q1, A-Q2 or A-Q3, in a revision 2.1 with the Italian page rebuilt:**
- **CA:** the ON-view list completed (R17 (e) (2)); (7c)'s extension runs all of row (17); the union view stated; the form of the cell-word copies fixed; a full ON-view run recorded.
- **CB:** ADR-0080 D4.2 listed, or avoided.
- **CC:** A-Q2 reworded. (a) is called an amendment of ADR-0072 D9 for the cores configuration; its true ground is stated (every item implements ratified ADR-0080 / Q3 (a) text); Q2b is described accurately; "the form you ratified" is corrected; (d)'s real consequence (no cores board image at all) is stated; (b)'s benefits and the A-Q3 dependency are stated; the default flip is named in R-CORES-ONVIEW.
- **CD:** a stall in the P -> S drain routed as `FATAL cores-stall wait=drain-switch site=switch` (R-Q3-RETURN), not as an instrument stop.

**In the same revision:** CE (i)-(iii). Notes N1-N11 at the author's discretion, with N1 and N2 recommended as one-line fixes.

**Attempt 3?** A third Gate 2 attempt is **not** needed if revision 2.1 is limited to these items and the recorded ON-view run shows exactly the declared list. This follows the ADR-0080 precedent: attempt 2 PASS WITH CONDITIONS, then revision 2.1, then ratification. If that run shows any further undeclared finding, the release returns to Gate 2. **Gate 3 stays on Opus** as recorded.
