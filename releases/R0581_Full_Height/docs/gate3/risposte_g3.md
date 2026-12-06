# R0581 — Gate 3: le risposte di Francesco (2026-12-06), parola per parola

Le domande gli sono state poste con AskUserQuestion, in forma breve, dopo il controllo indipendente `question_check_g3.txt`.
Il testo lungo è in `domanda_g3.md`. Sotto ci sono le domande così come gli sono state poste e le sue risposte, senza interpretazione.

## Domanda 1 (G3-T1, T-ID)

**Domanda:** "R0581: il confronto dei pezzi del programma prima e dopo (T-ID) si ferma, come vuole la specifica. In main.o cambiano due funzioni non nominate dalla lista (ks_field, ks_disk_swap), senza che il loro testo sia cambiato. La struttura del quadro ha 16 byte in più (i campi del quadro alto) e tutto quello che viene dopo in memoria si sposta di 16 byte. Per gli indirizzi spostati il compilatore usa un'altra forma della stessa istruzione di scrittura. Nessuna chiamata, nessun salto e nessun valore del programma cambia. Altre nove funzioni cambiano solo nei numeri degli indirizzi: le lascia passare una regola di R0580 che la specifica di R0581 non scrive. A R0580 hai accettato un caso simile, non uguale. Come procedo?"

**Opzioni:**
- "a: accetto (Recommended)": "Le undici funzioni contano come cambiate per la crescita dichiarata della struttura. Le registro, la lista non si tocca. L'immagine resta quella: consegno la cartella e ti do la tabella dell'avvio."
- "b: prima correggi la specifica": "Scrivo una revisione della specifica, solo testo, che nomina le undici funzioni e la regola degli indirizzi. Te la porto da ratificare prima dell'avvio. L'immagine resta quella, ma c'è un giro di domande in più."
- "c: niente spostamenti": "Riordino i dati di main.c perché niente si sposti. L'immagine cambia: va ricostruita e riprovata, con un'altra verifica completa (circa 2 ore e mezza). Non lo consiglio: è più del cambiamento minimo."

**Risposta:** "a: accetto (Recommended)"

## Domanda 2 (sei punti)

**Domanda:** "R0581: in sei punti il Gate 3 non ha seguito la specifica alla lettera, o la specifica non diceva tutto. È già tutto fatto e registrato. (1) Prove di release vecchie non nominate, corrette perché il quadro alto cambia ciò che controllano: la vista congelata (23° strato, come a R0575 e R0579) con i suoi controlli, gli iniettori di R0579 e R0580, quattro altre correzioni (F-11, 12, 13, 17), e un controllo che ora conta 6 righe invece di 4. (2) L'immagine di calibrazione resta a 512 righe. (3) La riga d'avvio nomina l'altezza chiesta (572, oppure 512 dopo qualunque causa che impedisce il quadro alto). (4) Due casi non previsti (un quadro alto più stretto di 784, oppure concesso alla richiesta da 512) letti come 'non più alto'. (5) Sette piccole differenze di parole. (6) Note di metodo: un file di prova Python modificato da un piccolo script (vicino alla regola 'mai sed'), un pgrep -f in sola lettura, un .pyc rimesso com'era. Se rifiuti (1) la verifica torna a fallire; se rifiuti (3) l'immagine cambia. Li accetti?"

**Opzioni:**
- "a: accetto tutto (Recommended)": "Resta tutto come nel registro di R0581. L'immagine non cambia."
- "b: uno per uno": "Ti porto i punti separati, ciascuno con le sue opzioni, prima dell'avvio."

**Risposta:** "a: accetto tutto (Recommended)"

## Domanda 3 (F-9, il log di R0580)

**Domanda:** "R0581: i programmi che leggeranno il log del tuo avvio, e le loro prove sul PC, usano come base il log della tua seduta S2 di R0580 (logs/r0580_s2_f.log, 233 KB di testo della scheda). Lo leggono da questo PC: la cartella logs/ non va nel repository. Su un'altra macchina, o se il file sparisce, quelle prove falliscono. Lo copio nella release?"

**Opzioni:**
- "a: copialo nella release (Recommended)": "Ne metto una copia identica byte per byte nella cartella delle prove di R0581: l'impronta registrata resta valida. Rifaccio quelle prove sul PC; la verifica completa si rifà comunque al congelamento. L'immagine non cambia."
- "b: lascialo dov'è": "Le prove restano legate a questo PC; lo scrivo nel registro."

**Risposta:** "a: copialo nella release (Recommended)"

## Cosa è stato fatto con queste risposte

- **G3-T1 a.** Gate 3 is no longer stopped on T-ID. ks_field and ks_disk_swap.constprop.0 count as changed by the declared growth of am_fb_rpi4_t, and this record lists them. So do the nine main.o functions that differ in immediates only (`runs/tid_explanation.txt`). The declared list file is unchanged.
- **The six points a.** They stay as `gate3_record.txt` section 7 and `gate3_implementation_notes.txt` record them.
- **F-9 a.**
  - `releases/R0581_Full_Height/tests/target/r0580_s2_f.log` is a byte-identical copy (sha256 acce9be0…, the pin the readers already carry).
  - `read_s1_r0581.py`, `read_s1b_r0581.py` and `inject_s1_r0581.py` now read the copy beside them, not `/home/francesco/projects/Aminds/logs/`. Each changed line carries an annotation.
  - The four ctest entries that use the copy were rerun alone under the timing lock: `r0581_reader_selftest`, `r0581_reader_b_selftest`, `r0581_reader_injections`, `r0581_reader_mutants`. Their outcome is in `runs/f9_rerun.txt`.
- **Delivery.** `kernel8-r0581-f` was copied to `/home/francesco/aminds-target-images/` with its own SHA256SUMS. The top-level SHA256SUMS was regenerated and checks OK. The image is the one Gate 3 built (sha256 e1043450…).
