# R0416 — Disk DMA Implementation Specification (binding)

Authority (§11.1): ADR-0031 **revision 4** + the design rev 4. Where this names a decision or value, do
not re-decide it.

## S-1 The write path (D9 — the release's structural change)
**FOURTEEN signatures** become non-const (B-11, the
minimal-closure compilation): `am_chipset_tick`;
`am_bus_cpu_cycle`; `am_bus_settle`; `am_bus_elapse`;
`am_bus_instruction_boundary`; `enter_one_cck` (static, am_bus.c);
`settle_debt` (static, am_bus.c); `bus_cycle` (static,
am_memory.c); `am_memory_read8/16/32` (PUBLIC); `am_cpu_reset`
(PUBLIC); `resolve_conditional_branch`; `resolve_dbcc`. Four
public headers change (am_bus.h ×4, am_chipset.h, am_memory.h ×3,
am_cpu.h). Every existing engine's code is UNCHANGED.
**R0103's CMakeLists note is retired by name** (quoted in D9) —
reword that comment block citing ADR-0031. The amendment surface
(B-7), ALL rewritten this release: ADR-0026 D4 note (done rev 2;
its malformed blockquote repaired per m-9); **ADR-0015 D2
obligation (b) amended in place**; **ADR-0022's Consequences
sentence re-restated**; `am_memory.h:61-82` contract block;
`am_memory.c:735-737` and `:228`; `am_chipset.h:~1661`.
**check_bus_discipline.sh gains check (4), scope PINNED (M-19 +
attempt 4's M-25): it sweeps `src/machine/` EXCLUDING
`am_memory.c` (the defining TU — three definition-site occurrences
live there), matching CALL SITES with comments stripped as check
(3) does, forbidding `am_memory_storage_write*` everywhere except
`am_chipset.c`; this covers `am_bus.c` and `am_machine.c`, exactly
where the fold puts new non-const storage views.**

## S-2 Chipset state
ADR D1: NINE scalars (`dsk_pt` u32 composing under
`AM_CHIPSET_BPL_PT_MASK`; `dsk_len`, `dsk_sync`, `dsk_dat`,
`dsk_lencnt` u16; `dsk_active`, `dsk_synced`, `dsk_byt`,
`dsk_bytdata` u8), all reset lines explicit, all zero. The
interlock's "previous write" memory is `dsk_len` bit 15 tested
BEFORE storing the new value (D1's own sentence). The TWELVE machine_state_equal CALL SITES (across nine test
files — m-16's reconciliation, stated once) need no edit — verify;
test_disk_dma's becomes the thirteenth.

## S-3 Registers — 7 rows + one consumption
DSKPTH $020/DSKPTL $022 composing; DSKLEN $024 write-path arming
(one spelling, CPU and Copper); DSKDAT $026 store; DSKSYNC $07E
store; **DSKBYTR $01A via a NEW decode CLASS in the shared table —
`AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT` (m-12's pinned dispatch
shape) — routing memory's const read path to a dedicated non-const
chipset entry (the R0411 COPJMP precedent; `am_chipset_custom_read`
stays const)** — composition: DSKBYT |
DMAON (dsk_len.15 & DSKEN & DMAEN — SRC-7's three-way) |
DISKWRITE | WORDEQUAL (last-fed-word == dsk_sync — M-8's stable
rendering, disclosed) | DATA; DSKBYT cleared by the read; DSKDATR
$008 plain read of `dsk_dat` (CC-27). ADKCON.WORDSYNC consumed.

## S-4 The engine (`dsk_tick`, beside `aud_tick`, before `derive_ipl`)
Input path UNGATED (M-6): `am_chipset_disk_input(chipset, word)`
sets DSKBYT/DATA (low byte, CC-25), updates the WORDEQUAL basis,
fires DSKSYN (INTREQ bit 12) on `word == dsk_sync` ALWAYS
(node0195's independence). Overrun overwrites (CC-26). Transfer:
runs while `dsk_active && (dmacon & (DMAEN|DSKEN)) ==
(DMAEN|DSKEN)` (B-3; **`AM_CHIPSET_DMACON_DSKEN` added by this
release — m-13**); mid-transfer DMACON clears SUSPEND (state
holds, resume on re-set; the input path stays live, overrun loss
disclosed, `dsk_synced` survives — ADR D3/M-11). Read: with WORDSYNC and !synced, words
discarded until match, transfer starts with the FOLLOWING word,
resync on every later match; accepted words → `dsk_dat` → ONE
WORD PER FIXED SLOT ($07/$09/$0B) written via
`am_memory_storage_write16` at `dsk_pt`, += 2 masked, lencnt--;
at 0 → DSKBLK (INTREQ bit 1), active/synced cleared. Write mode
(dsk_len.14): RAM word read at the slot → `dsk_dat` →
`am_chipset_disk_output` (the bench-drainable exit); WORDSYNC
does not gate writes. NULL storage: no transfer, input path still
live. Ordering contracts: register writes seen at N+1; aud/dsk
order free (disjoint everything — stated).

## S-5 Acceptance tests — new `tests/machine/test_disk_dma.c`
Design §4's nine groups verbatim, including: group 2's literal
five-step interlock; group 3's absent-drive posture; group 4's
independence + resync; group 5's cleared-on-read through the
const path; group 7's disclosure tests (the model transfers
exactly LENGTH; the two recorded bugs cited); group 9's
suspend/resume and **the B-5 witness repair, address PINNED (B-9): move
test_agnus_skeleton:1077's $DFF008 probe to `$DFF1F6` — one of
EXACTLY TWELVE even offsets Appendix B's address-order table never
lists ($1E6-$1FC; the table lists 244 of 256 — attempt 3's
re-extraction corrected attempt 2's 35; $1FE IS listed, as
NO-OP(NULL)) — and the ground is STRONGER than silence: the
table's own terminal rows read "RESERVED 1110X / 1111X", the
manual DECLARING the block reserved (M-20, the A-v-grade
statement) — and correct its label ($008 is DSKDATR, not
"DSKPTH's low word"), count-preserving, reported**.
Suite 2 per the design's B-10 rewording (both re-arming
assertions).
Register in CMakeLists under verify.

## S-6 Regression discipline
`verify`: 26,908/0 before; after — every prior suite unchanged
except the justified witness repair (reported), plus test_disk_dma
fully passing; `check_bus_discipline.sh` all FOUR checks (check (4) added by
this release — M-18).
Smallest Correct Change: the de-consting touches the FOURTEEN
signatures and the one new writer, nothing else. C99 house style, node/F-DK
citations.
