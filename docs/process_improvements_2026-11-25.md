# Process improvements, 2026-11-25: his four decisions

Francesco asked, as received: "come stiamo andando? Sei soddisfatto del lavoro che hai fatto?", then "invece in generale? sai da quanto tempo lavori su Aminds?", then "ok proponimi miglioramenti per questi 4 punti". The session proposed four improvements (the CLAUDE.md's weight; questions reaching him with wrong figures or premises; board sittings whose failures do not name their cause; the pace of host-facing work) and put them to him as AskUserQuestion selections. The questions and options are given in Italian exactly as he saw them.

## Miglioramento 1

**Question:** "Miglioramento 1, il CLAUDE.md: riduco il punto 1 a uno specchietto (milestone aperte, file di stato, release in corso, prossimo passo), sposto tutta la storia parola per parola in un file di storia, e da ora le note datate vanno solo nei file di stato (e le celle lunghe dei file di stato diventano stato attuale + collegamento)?"

**Options:**
- "a: sì, CLAUDE.md e file di stato (Recommended)": "Riordino di tutti e due, un commit di soli testi; niente si perde, la storia resta in file dedicati."
- "b: solo il CLAUDE.md": "Si accorcia solo il CLAUDE.md; i file di stato restano come sono."
- "c: no, resta com'è": "Nessun cambiamento."

**His answer:** **"a: sì, CLAUDE.md e file di stato (Recommended)"**

## Miglioramento 2

**Question:** "Miglioramento 2, le domande: prima che una domanda con numeri o fatti ti arrivi, la ricontrolla un controllore fresco che ricalcola ogni cifra e premessa dalla fonte (circa 10 minuti); le domande di sola preferenza no?"

**Options:**
- "a: sì, controllore fresco (Recommended)": "Più indipendente: chi controlla non ha scritto la domanda. Costo: circa 10 minuti per ogni gruppo di domande."
- "b: ricontrollo io, senza controllore": "Più veloce, ma meno indipendente: gli errori di oggi erano proprio cose che non avevo ricontrollato."

**His answer:** **"a: sì, controllore fresco (Recommended)"**

## Miglioramento 3

**Question:** "Miglioramento 3, le sedute: prima di consegnarti un'immagine, ogni modo di fallire previsto si simula sul PC nel finto, per mostrare che il log lo distingue dagli altri (così un fallimento dice subito la sua causa)?"

**Options:**
- "a: sì, per ogni seduta (Recommended)": "Più lavoro al Gate 3, meno sere perse a capire un fallimento. Vale da R0568 in poi (la S2b in gran parte lo fa già)."
- "b: solo per l'hardware nuovo": "Solo sedute su hardware mai provato (come USB); per la macchina già nota resta come oggi."
- "c: no": "Resta come oggi."

**His answer:** **"a: sì, per ogni seduta (Recommended)"**

## Miglioramento 4

**Question:** "Miglioramento 4, il ritmo: ti scrivo come testo da ratificare (con la sua revisione cieca) un binario leggero per ciò che non può cambiare quello che l'Amiga calcola né il tempo del core 0 nella riga (menu, USB sul core 3, configurazione): ricerca e testi in un documento, un solo controllo cieco, meno release; ratifica, test, verifica e identità restano?"

**Options:**
- "a: sì, scrivimi la proposta (Recommended)": "Te la porto come testo da ratificare; finché non la ratifichi non cambia niente. Le release già aperte (R0568, R0571, R0572) finiscono con le regole di oggi."
- "b: no, il processo resta uguale per tutto": "Più lento per le parti fuori dalla macchina, ma una sola regola per tutto."

**His answer:** **"a: sì, scrivimi la proposta (Recommended)"**

## What follows from them

1. **CLAUDE.md:** item 1 replaced on 2026-11-25 by a short table of the open milestones; its full previous text moved word for word to `docs/history/claude_md_item1_until_2026-11-25.md`; dated notes are written only in the state files from now on. **The state files' long cells** are reduced to the current state plus a link, with their history moved to a record beside them, **after R0568's and R0571's merges** (both branches edit `NATIVE_USB_INPUT_MILESTONE_STATE.md`, `SIMD_PATHS_MILESTONE_STATE.md` and `EXTERNAL_DRIVES_MILESTONE_STATE.md`; doing it now would conflict).
2. **Questions:** from now on, every batch of questions that carries figures, citations or factual premises is checked, before it reaches him, by a fresh agent that did not write it and recomputes each figure and premise from its source; its record is kept beside the questions. Questions of pure preference are not checked.
3. **Sittings:** from now on, before an image is delivered for a sitting, every failure mode the sitting plan foresees is injected on the PC (the fake, or the host model) and shown to give a log the reader classifies as that cause and no other; the record is part of Gate 3. It applies from R0568 on (S2b's harness already covers most of it; any gap is recorded, not retrofitted into the delivered image).
4. **Pace:** a proposal for a light track (for work that cannot change what the Amiga computes nor core 0's time inside the line) is to be written as a text for his ratification, with its blind review. Until he ratifies it nothing changes; R0568, R0571 and R0572 finish under today's rules.

## His words after the explanation, 2026-11-25

After the session explained the light track in plain words (two tracks chosen by a checkable criterion; one document, one blind review, fewer releases; ratification, tests, verify, identity and sittings unchanged; what may be lost), he wrote, as received: **"ok per il binario leggero"**.

Recorded as his agreement to the idea. It is not the ratification of the text: the text is still being written, it may change the Manifest, and it comes to him for ratification after its blind review and the question check (Miglioramenti 2 and 4). Nothing changes until then.

## The light track shelved, 2026-11-25

The proposal was written (branch `process-light-track`, `7d25d99e`: `docs/governance/light_track_proposal.txt`, `light_track_ratifica.txt`), and its blind review attempt 1 read **BLOCKED** (`docs/governance/light_track_blind_review_1.md`, `ff6782ff`). The decision put to him passed Miglioramento 2's question check first (`docs/governance/light_track_question_check_1.md`, `91bf0540`: "guadagno misurato" was misleading and the reach of improvements 1-3 overstated, both corrected before he saw it).

**Question:** "Binario leggero: il controllo cieco l'ha BLOCCATO. Con il criterio scritto, nessuna delle sette release R0566-R0572 sarebbe entrata, e nemmeno P4 di Native USB, la release scelta per la prova. R0570 tocca la macchina, R0569 e R0572 cambiano l'immagine di serie, le altre modificano ADR o controlli che il criterio esclude. Allargare il criterio richiede altre regole automatiche (per esempio confrontare anche config.txt e il firmware, e vietare di modificare gli strumenti che giudicano la macchina) e un'altra revisione cieca. R0568, R0571 e R0572 finiscono comunque con le regole di oggi. Come procediamo?"

**Options:**
- "a: accantonarlo, tenere i miglioramenti 1-3 (Recommended)": "Il guadagno non è stato misurato: con il criterio scritto non sarebbe entrata nessuna release, e con un criterio allargato 8 revisioni cieche sarebbero diventate controlli meccanici. Restano in vigore il controllore delle domande (errori nei fogli che ti arrivano) e le prove dei fallimenti sul PC (sedute senza causa chiara). Gli errori nelle correzioni fatte dopo una revisione, la causa più frequente dei giri in più, non sono colpiti da 1-3. Ne riparliamo dopo qualche release, con i numeri. La prova su P4 non si fa."
- "b: correggerlo e riprovare": "Si allarga il criterio con regole automatiche (per esempio: una modifica è ammessa solo se vale nelle immagini con un'opzione spenta di serie; si confrontano anche config.txt e il firmware) e si chiudono gli altri buchi trovati, poi una seconda revisione cieca. Costo: più ore di lavoro (stima mia, non misurata) e altre revisioni; il guadagno resta da dimostrare."

**His answer:** **"a: accantonarlo, tenere i miglioramenti 1-3 (Recommended)"**

The light track is SHELVED: nothing in the protocol changes; the branch `process-light-track` is kept as the record (not merged). Improvements 1-3 stay in force. To revisit after a few releases, with the three counts named to him: questions re-asked because they were wrong; failed sittings that needed an investigation to find their cause; time from research to ratification for releases that do not touch the machine.
