# Question check: light-track decision

- **Record:** committed by the coordinating session from the checker's final message, 2026-11-25 (Miglioramento 2's check, its first use). **The coordinating session's one further change to the corrected wording:** option a's "con il criterio scritto avrebbe tolto un solo passaggio" contradicts premise 2 (under the written criterion nothing is admitted, so nothing is removed); it is put to him as "con il criterio scritto non sarebbe entrata nessuna release".

Checker: Claude Sonnet 5.5 (claude-sonnet-5-5), read-only, run 2026-11-25.

| # | Premise | Verdict | Evidence |
|---|---|---|---|
| 1 | The blind review's verdict is BLOCKED. | TRUE | `light_track_blind_review_1.md`: "Recommendation: BLOCKED". The blocking items are B-1, B-2 and B-3. |
| 2 | None of R0566-R0572 would be admitted under the written criterion. | TRUE for all seven. The review gives reasons only for four; I checked the other three. | See the per-release reasons below. |
| 3 | P4, the trial, would not be admitted. | TRUE | Review B-1 reads ADR-0034's A2.4 table. The rows marked **P4** (`docs/adr/0034-...md:1125-1132`) amend the packet contract §1, §3 and §6, ADR-0068 D4 and ADR-0086 D1.6 and D2.5-D2.9. They also amend `tests/check_component_observation.sh`, `check_input_integration.sh` and `check_uart_overrun.sh`. The packet contract and ADR-0034 are in the proposal's A3 list (`light_track_proposal.txt:89-96`). The proposal's own sheet, §6.1 and L-ix say P4 enters through B1. That claim is wrong. |
| 4 | Widening needs more automatic rules, such as comparing config.txt and firmware and blocking changes to the tools that judge the machine. | TRUE | B-2 asks B1 to compare config.txt, the GPU firmware and the RP2040 uf2, not only kernel8.img. C-3 asks for no modification or removal of existing files under tests/, golden/ and tools/, and says the board-side instruments are missing from item 5's list. C-4 asks that the checks run at the base's version. B-1 fix (i) is the option-off rule that option b quotes. A second blind review is also required: B-1's fix applies to a criterion that was just blocked. |
| 5 | "Il guadagno misurato è piccolo" | MISLEADING (UNSUPPORTED as "misurato") | Nothing has been measured. The proposal says the saving is "mostly elsewhere" (fewer documents, one question round, fewer releases) and marks it [DEDUCED] (`:422-424`). Its "one pass dropped" figure holds only for the written criterion, and under that criterion no release is admitted at all. B-3 says that with a widened criterion 8 blind reviews become mechanical checks, one of which found a rule-changing defect (R0568 B3-1). The trial was meant to measure the gain (`:428-436`, §6). |
| 6 | The improvements target "le cause dei giri in più trovate nei conteggi". | PARTLY OVERSTATED | The proposal's dominant class (§4.3 class 1, `:376`) is defects in the fixes written after a previous review. Improvement 2 (the question checker) targets class 2, defects on the sheet put to him: 12 findings, all in the External Drives releases. Improvement 3 targets sitting failures, which are not review rounds at all. Improvement 1 (the CLAUDE.md reduction) targets neither. Class 1 is addressed only by the light track's own mitigations (`:430-434`), which option a shelves. |
| 7 | Other inferred points | See below. | |

Per-release reasons for premise 2:
- **R0566:** amended the packet contract and ADR-0034 (review B-1). It also touched firmware/rp2040, which is outside the written A1 list. Fails A3.
- **R0567:** amended ADR-0034, ADR-0084 and three checks (`check_cores_default.sh`, `check_flip_mbox.sh`, `r0542_frozen_view.py`). Fails A3. I did not re-derive the three checks myself.
- **R0568:** ADR-0090 amends ADR-0034 and ADR-0084. Fails A3.
- **R0569 (checked):** `src/machine` and the headers are unchanged. The shipped image still changed to `kernel8-r0569-shipped.img` (`releases/R0569_.../docs/gate5_freeze.md` section 3). It differs from R0565's image in a name byte and in `.bss` placement (the freeze record, section 4: every object after `g_disk_select` moves by 0xC000). B1 therefore fails, and B2 does not exist yet (L-iii).
- **R0570 (checked):** the merge changes `src/machine/*.c` and `include/aminds/am_bus.h`, `am_chipset.h`, `am_drive.h` and `am_machine.h`, plus `tools/refexport/*`. It also amends ADR-0015, ADR-0020, ADR-0022, ADR-0055, ADR-0061, ADR-0063, ADR-0068, ADR-0069 and ADR-0080. Fails A1, A3 and always-out item 3.
- **R0571:** touches ADR-0070, ADR-0084, `tools/refexport`, `tools/board_compare.sh`, `tests/check_board_hash.sh` and `src/hal/am_input_record.c` (review B-1). Fails A1, A3 and item 5.
- **R0572 (checked):** the proposal says it switches the drives on in the shipped image (always-out item 4; `EXTERNAL_DRIVES_MILESTONE_STATE.md` P3 row: "the shipped image switched"). On the branch the code is not yet written, so this comes from the plan, not from a diff.

Point 7, other inferred statements:
- "alcune toccano la macchina o cambiano l'immagine di serie, le altre modificano ADR o controlli" is accurate. By my reading, R0570 touches the machine, R0569 and R0572 change the shipped image, and R0566, R0567, R0568 and R0571 amend ADRs or checks.
- The question does not say that option a also abandons the trial on P4. It also does not say that R0568, R0571 and R0572 finish on today's rules whatever he decides (`light_track_proposal.txt:5`). Both are worth one line.
- "Costo: qualche ora di lavoro" in option b is an estimate. I found no source for it.
- "il guadagno resta da dimostrare" in option b is true, and it is equally true of option a.

## Corrected wording

**Question:** "Binario leggero: il controllo cieco l'ha BLOCCATO. Con il criterio scritto, nessuna delle sette release R0566-R0572 sarebbe entrata, e nemmeno P4 di Native USB, la release scelta per la prova. R0570 tocca la macchina, R0569 e R0572 cambiano l'immagine di serie, le altre modificano ADR o controlli che il criterio esclude. Allargare il criterio richiede altre regole automatiche (per esempio confrontare anche config.txt e il firmware, e vietare di modificare gli strumenti che giudicano la macchina) e un'altra revisione cieca. R0568, R0571 e R0572 finiscono comunque con le regole di oggi. Come procediamo?"

**a: accantonarlo, tenere i miglioramenti 1-3 (Recommended)**
"Il guadagno non è stato misurato: con il criterio scritto avrebbe tolto un solo passaggio, e con un criterio allargato avrebbe trasformato 8 revisioni cieche in controlli meccanici. Restano in vigore il controllore delle domande (che colpisce gli errori nei fogli che ti arrivano) e le prove dei fallimenti sul PC (che colpiscono le sedute senza causa chiara). Gli errori nelle correzioni fatte dopo una revisione, la causa più frequente dei giri in più, non sono colpiti da 1-3. Ne riparliamo dopo qualche release, con i numeri. La prova su P4 non si fa."

**b: correggerlo e riprovare**
"Si allarga il criterio con regole automatiche (per esempio: una modifica è ammessa solo se vale nelle immagini con un'opzione spenta di serie; si confrontano anche config.txt e il firmware) e si chiudono gli altri buchi trovati, poi una seconda revisione cieca. Costo: più ore di lavoro (stima mia, non misurata) e altre revisioni; il guadagno resta da dimostrare."