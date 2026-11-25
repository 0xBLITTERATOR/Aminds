# Question check: R0571 freeze and H1

- **Record:** committed by the coordinating session from the checker's final message, 2026-11-25 (the question check his Miglioramento 2 requires; the corrected wording is what he was shown).

Checker: Claude Sonnet 5.5 (claude-sonnet-5-5), read-only. I re-read the sources at worktree head 11a924ac and ran greps and diffs. I did not re-run any test or build.

| Premise | Verdict | Evidence |
|---|---|---|
| 11 of 11 acceptance rows | TRUE, with a caveat | `docs/gate4_record.md` has AC-1 to AC-11, all PASS (line 64 of the Release Document says the same). Gate 4 re-ran only the five ctests, plus F at HEAD with `cmp`. Rows 3, 8 and 9 stand on Gate 3's records, and so do the mutants and the verify (`gate4_record.md:28-30`, :61, :66, :73). "Il collaudo sul PC è passato" is fair. It is not an 11-row re-run. |
| "Nessuna seduta (P2 non ne prevede)" | TRUE | `R0571_External_Drives_Board.md:81` ("There is no sitting (host only)"). The Roadmap P2 row quoted at :13 says "0 sittings". `gate4_record.md:3-4`. |
| The image compiled without the option is identical to `kernel8-r0569-shipped.img` | TRUE at HEAD | `gate4_record.md:20-26`: F rebuilt from 2f553d61 (sha256 daf1645b…) is `cmp`-IDENTICAL to the shipped image. Gate 3 shows the same at B and R (28 rows PASS, `identity_record.md`). `git diff --stat 2f553d61..11a924ac -- src include tools tests CMakeLists.txt reference firmware third_party 'releases/*/tests'` prints nothing, and `git status` is clean. The only later commit is a rename of records. So the identity holds for HEAD by diff, not by a new build. |
| `r0571_off_view` compares with a fixed base | TRUE | `CMakeLists.txt:4349`: `xd_off_view.py --check f7e2a83e src/hal/rpi4/main.c …`. Retiring it was planned at Gate 3 (`gate3_record.md:75-77` and :219-220) and proposed at Gate 4 (`gate4_record.md:97-110`). It is not in the verify, so the count 34,941 does not change. |
| "R0570 fece lo stesso con il suo" | TRUE in substance, loosely worded | R0570 retired `check_xd_hunks.sh`, which ran as ctest `r0570_hunks` (`gate5_freeze.md:44-46`). The reason was the same: "it guards the release's diff, not the tree". R0570 had no test called `r0571_off_view` or `off_view`. The wording should name `r0570_hunks`. |
| D13.3 says R0571 enters `main` before R0568 | PARTLY FALSE as phrased | ADR-0092 D13.3 (`docs/adr/0092-external-drives-board.md:~154`) says "R0568 lands first … If R0571 were ready first, the order inverts and R0568 rebases; integration stays serial either way." It is a conditional that allows the inversion. It is not an instruction that R0571 goes first. `gate3_record.md:215` and `gate4_record.md:147` say "D13.3 inverted". "Come prevede" is accurate. "Come dice" is not. |
| Opening of Gate 3 of P3 (R0572) "dopo R0568" | INCOMPLETE | R0572's ratified answer (`origin/r0572-gate0`, `docs/gate2/risposte.md`, option a) says: "Il Gate 3 … parte quando R0568 e R0571 sono su main, perché toccano gli stessi file." It waits for both. The merge of R0571 removes one of the two waits. It does not by itself make Gate 3 start, and R0568 is still pending. |
| Q2: the write-backs refuse after a load into DF1-DF3 and write nothing | PARTLY SUPPORTED | `test_xd_storage.c:158-165` (S5) tests only a load into record 1. It checks `AM_STORAGE_ERR_GUARD1_SEQUENCE` and that B's file is unchanged. It does not check A's file. Records 2 and 3 are not tested. "Any of DF1-DF3" and "nothing written to either file" come from the Gate 3 record's reasoning (`gate3_record.md:143-146`). Gate 4 says it "did not re-read S5's code" (`gate4_record.md:121-123`). The mechanism is the same for any record, since the path is single and set by each call (D4.1, `adr:86`). |
| Q2: never called from the board, used only by the PC tests | TRUE | `grep` in `src/` finds `am_storage_writeback` only in `am_storage_rpi4.[ch]`, a comment at `main.c:3088`, and the CMake export list. Other users are the host tests and one check script (`tests/check_component_observation.sh:2147`). The citation "main.c:2745-2756" in the records does not point at a caller (that range is keyboard text). The claim holds by grep, not by that citation. |
| Q2 b: "un campo in più rispetto a D4.1" | TRUE | D4.1 lists exactly what a record holds (sectors, clusters, directory sector and flag, cluster size, `loaded`), and the path buffer is single. D4.2 keeps the write-backs as rec 0's. A path in record 0 is one more field, as `gate3_record.md:145-146` says. "Una modifica da ratificare" is an inference. It is reasonable, because D4.1 says "exactly", but no document states it. |
| H2: field 104 | TRUE | `gate3_record.md:52-54`, `gate4_record.md:124-127`, `df1only_record.md`. DF1 is identified at field 104 (34 select falls, all in that burst). Over 6,000 fields there are no steps and no track reads, and CHNG* is never cleared. |
| H2: "riconosce DF1 ma poi non lo legge più", "un dischetto resta inutilizzato" | TRUE as a statement about the model | Tagged [MODEL] in the record. It is the behaviour of the project's Kickstart 1.3 under the model, not a sourced fact about the real machine (`gate4_record.md:131-132`). The statement says "nel modello", which is correct. |
| C-3 a's wording and that he chose it | TRUE | Question wording recorded at `gate3_record.md:7`: "a: si caricano comunque (Recommended)". `gate2/risposte.md:33` says it was ratified with W1 a, C-3 a and X1 a. |
| "Non l'ho trovato scritto nelle fonti che abbiamo" | OVERSTATED | `gate4_record.md:133-139`: the AHRM corpus (745 nodes) was swept at Gate 0 and again at Gate 4, and nothing names a boot drive. The RKRM was NOT CHECKED, because no extract was found in `docs/`. The record says the claim is "NEITHER confirmed NOR refuted … do not assert it". "Nelle fonti che abbiamo" implies a check of all sources. It covers only the AHRM. |

Inferred but stated as fact:
- "Dopo l'unione non avrebbe più senso" is an inference. It is plausible, because the base f7e2a83e would be a past state of `main` and R0568's rebase would fail it (`gate4_record.md:102-105`).
- "R0568 si riallineerà quando entra" is the D13.3 inversion rule. It has not happened yet.

## Corrected wording

The statement before the questions, and Q1 (options a and b unchanged except the consequence text of a), change as follows. Q2 changes only slightly. The statement is the one marked "Con DF0 vuoto…".

Statement (Italian):

"Con DF0 vuoto, la Kickstart 1.3 (nel modello) riconosce DF1 all'accensione, al campo 104, ma poi non lo legge più: un dischetto messo in DF1 all'accensione resta inutilizzato finché non metti un dischetto in DF0. Hai scelto tu che si carichi comunque (C-3 a). Che la Kickstart 1.3 vera parta solo da DF0 non l'ho trovato scritto nel Manuale di riferimento dell'hardware (AHRM); il Manuale di riferimento delle librerie (RKRM) non l'ho controllato, e quindi non lo do per vero né per falso."

Q1:

"R0571 (DF1-DF3 sulla scheda e /aminds/drives.txt, dietro un'opzione spenta di serie): il collaudo sul PC è passato, 11 righe su 11 (cinque test rieseguiti ora; le altre righe poggiano sulle registrazioni del Gate 3); nessuna seduta (P2 non ne prevede). L'immagine di serie non cambia: compilata senza l'opzione è identica byte per byte a kernel8-r0569-shipped.img. Al congelamento si toglie dalla verifica il test r0571_off_view, che confronta con una base fissa (f7e2a83e) e dopo l'unione non avrebbe più senso (R0570 fece lo stesso con il suo r0570_hunks). Entra in main prima di R0568: l'ADR-0092 che hai ratificato (D13.3) prevede che, se R0571 è pronto per primo, l'ordine si inverta e R0568 si riallinei. Congelo e unisco?"

- a: "a: congela e unisci (Recommended)" - "R0571 entra in main; l'immagine consegnata resta kernel8-r0569-shipped.img; nessun avvio. Il Gate 3 di P3 (R0572) potrà partire quando anche R0568 sarà in main (R0572 aspetta entrambi)."
- b: unchanged.

Q2:

"Dopo aver caricato un dischetto in DF1 (provato sul PC; DF2 e DF3 usano lo stesso meccanismo), le funzioni che riscrivono sulla SD l'intero dischetto di DF0 si rifiutano e non scrivono niente (verificato sul file di DF1). Sulla scheda non vengono mai chiamate (le usano solo i test sul PC). Le lasciamo così?"

- a: unchanged.
- b: "…Costo: un campo in più rispetto al testo ratificato (ADR-0092 D4.1), quindi, a mio parere, una modifica da ratificare."