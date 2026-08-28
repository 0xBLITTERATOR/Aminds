# R0416 — Disk DMA Implementation Specification (binding)

Authority (§11.1): ADR-0031 rev 2 (B-1 resolved per Francesco's
option (A)) + the design. Where this names a decision or value, do
not re-decide it.

## S-1 The write path (D9 — the release's structural change)
`am_chipset_tick`'s `storage` parameter and the four public bus
entries (`am_bus.h` lines ~551/568/591/634) become
`struct am_memory *` (non-const). Every existing engine's code is
UNCHANGED (they call the read accessors only); the bus-discipline
check still passes (storage-sextet spelling). The amendment note
already sits in ADR-0026 D4; the header comment at
`am_chipset.h:~1661` ("IT IS CONST…") is REWRITTEN to state the
discipline-not-type property and cite ADR-0031 D9.

## S-2 Chipset state
ADR D1: NINE scalars (`dsk_pt` u32 composing under
`AM_CHIPSET_BPL_PT_MASK`; `dsk_len`, `dsk_sync`, `dsk_dat`,
`dsk_lencnt` u16; `dsk_active`, `dsk_synced`, `dsk_byt`,
`dsk_bytdata` u8), all reset lines explicit, all zero. The
interlock's "previous write" memory is `dsk_len` bit 15 tested
BEFORE storing the new value (D1's own sentence). The TWELVE
machine_state_equal memcmps need no edit — verify; test_disk_dma's
becomes the thirteenth.

## S-3 Registers — 7 rows + one consumption
DSKPTH $020/DSKPTL $022 composing; DSKLEN $024 write-path arming
(one spelling, CPU and Copper); DSKDAT $026 store; DSKSYNC $07E
store; **DSKBYTR $01A via a dedicated NON-CONST chipset entry
called from memory's const read path (the R0411 COPJMP shape;
`am_chipset_custom_read` stays const)** — composition: DSKBYT |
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
(DMAEN|DSKEN)` (B-3); mid-transfer DMACON clears SUSPEND (state
holds, resume on re-set). Read: with WORDSYNC and !synced, words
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
suspend/resume and **the B-5 witness repair: move
test_agnus_skeleton:1077's $DFF008 probe to a still-unclaimed
address (e.g. $DFF00A? — verify unclaimed post-R0416 against the
decode table and STATE the chosen address), correct its label
(the old one misnamed DSKPTH), count-preserving, reported**.
Register in CMakeLists under verify.

## S-6 Regression discipline
`verify`: 26,908/0 before; after — every prior suite unchanged
except the justified witness repair (reported), plus test_disk_dma
fully passing; `check_bus_discipline.sh` all three checks.
Smallest Correct Change: the de-consting touches signatures and
the one new writer, nothing else. C99 house style, node/F-DK
citations.
