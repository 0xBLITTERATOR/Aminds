# R0580 — Gate 3: le risposte di Francesco (2026-12-05), parola per parola

Domande poste con AskUserQuestion: le stesse di `domanda_g3.md`, in forma breve, dopo il controllo indipendente
`question_check_g3.txt`. Sotto, le domande così come gli sono state poste e le sue risposte, senza interpretazione.

## Domanda 1 (G3-F10, T-ID)

**Domanda:** "R0580: la prova che confronta i pezzi del programma con quelli di oggi (T-ID) si ferma, come dice la specifica. Nel pezzo di Denise cambiano tre funzioni che la lista non nomina (am_denise_init, am_denise_continue, am_denise_process_reset_only). Il compilatore ci copiava dentro am_denise_reset già prima; am_denise_reset è dichiarata. L'unica differenza è che quella copia ha un'istruzione in più, che azzera i quattro byte nuovi. La stessa istruzione compare anche nel passaggio fra i core. In più den_load_words cambia come scritto dalla revisione 3: due istruzioni che aprono la riga a ogni dato caricato. Tutti gli altri pezzi sono identici. Le accetto?"

**Opzioni:**
- "a: accetto (Recommended)": "Le funzioni in cui il compilatore copia una funzione dichiarata contano come dichiarate, come la specifica scrive già per den_window. La lista guadagna le tre funzioni, registrate qui, e den_load_words è accettata. Le immagini restano quelle e il Gate 3 riparte."
- "b: prima correggi la specifica": "Scrivo una revisione della specifica, solo testo, che aggiunge le quattro funzioni alla lista, e te la porto da ratificare prima della seduta. Le immagini restano quelle, ma c'è un giro di domande in più."

**Risposta:** "a: accetto (Recommended)"

## Domanda 2 (G3-F9, drives.txt)

**Domanda:** "R0580: l'immagine H (l'Oracolo sulla scheda, avvio 1) legge /aminds/drives.txt. Con ARKANOID.ADF in DF1, com'è oggi sulla tua scheda, State of the Art cambia già alla schermata 105. L'Oracolo fallirebbe per un motivo che non ha a che fare con R0580. Come faccio?"

**Opzioni:**
- "a: rinomina per l'avvio 1 (Recommended)": "Prima dell'avvio 1 rinomini drives.txt (per esempio in drives.off) e prima dell'avvio 2 gli rimetti il suo nome. Il lettore controlla la riga dei drive: se dice che DF1 è collegato, l'avvio 1 non vale e si ripete. L'Oracolo resta contro il riferimento con il solo DF0, come scrive la specifica. Il foglio ti ricorda di rimettere il nome; il lettore non lo controlla."
- "b: riferimento con DF1": "Il file resta dov'è. Preparo un secondo riferimento dell'Oracolo con DF1 collegato, che la specifica non nomina, e cambio i lettori, che vanno riprovati sul PC."
- "c: H senza drive esterni": "Il file resta dov'è. Ricostruisco H senza i drive esterni (due volte, per confrontarle), rifaccio la prova d'identità su H e cambio i lettori. È un'immagine diversa da quella scritta nella specifica."

**Risposta:** "a: rinomina per l'avvio 1 (Recommended)"

## Domanda 3 (nove punti)

**Domanda:** "R0580: in nove punti non ho potuto seguire la specifica alla lettera, oppure mancava qualcosa. Ho già fatto quello che è scritto nel registro, senza la tua parola. (1) Dieci file di prova di sette release vecchie, non nominati dalla specifica: otto li ho corretti perché la tua regola cambia quello che controllano, due sono impronte registrate che ho rigenerato. Se li rifiuti tornano indietro, la verifica fallisce e il Gate 3 resta fermo. (2) Per l'Oracolo dei core la specifica nomina lo script di R0541. Ho usato quello di R0555, che lo ha sostituito, e passa. (3) Il confronto su NTSC non può valere, perché su NTSC la macchina rifiuta di partire: lo stampo ma non lo conto. (4) Una riga della seduta legge 'rows_dropped', che la scheda non stampa mai. (5) Per il quadro non allargato la specifica nomina due tasti diversi in due punti: il lettore non decide e te li riporta. (6) Una prova doveva cambiare solo 2 righe e ne cambia 3.508, tutte dove agisce la regola. (7) Quattro mutanti, cioè versioni sbagliate apposta del codice, sono scoperti da una prova diversa da quella nominata. (8) callgrind non è stato fatto: valgrind non è installato, ed era solo informazione. (9) Il lettore legge tre righe in un ordine diverso da quello della tabella. Li accetti?"

**Opzioni:**
- "a: accetto tutti e nove (Recommended)": "Restano come sono scritti nel registro di R0580. Nessuna immagine cambia e il Gate 3 riparte."
- "b: uno per uno": "Ti porto i nove punti separati, ciascuno con le sue opzioni, prima della seduta."

**Risposta:** "a: accetto tutti e nove (Recommended)"

## Domanda 4 (G3-F3, T_F)

**Domanda:** "R0580: nell'avvio F, se Spooky Town va in ritardo, il lettore attribuisce il ritardo a R0580 solo fino al secondo in cui l'immagine di oggi (R0579) è stata letta senza il menu aperto. Dopo quel punto il ritardo è 'non attribuito', e prima di decidere ti propongo un avvio in più. La specifica scrive 125 secondi, ma dice anche di ricavare il numero dalla cattura di R0579. Ricavato da lì, il numero è 175 secondi: 35 finestre, tutte nel limite. Quale uso?"

**Opzioni:**
- "a: 175 secondi (Recommended)": "È la regola della specifica applicata alla cattura vera. L'avvio F finisce quando apri il menu, verso i 150 secondi, quindi quasi ogni ritardo conterebbe come di R0580 e l'avvio in più non servirebbe quasi mai."
- "b: 125 secondi": "È il numero scritto nella specifica. Un ritardo fra 125 e 150 secondi è 'non attribuito', e prima di decidere ti propongo un avvio in più con l'immagine di oggi."

**Risposta:** "a: 175 secondi (Recommended)"

## Cosa ne segue (il coordinatore, non sue parole)

- **G3-F10 a:** il Gate 3 non è più fermo su T-ID. Le tre funzioni (am_denise_init, am_denise_continue, am_denise_process_reset_only) sono dichiarate con questo registro e den_load_words è accettata. Il file della lista dichiarata non è stato modificato dopo la prova: questo registro ne fa le veci.
- **G3-F9 a:** il punto 3 del banco nel foglio e la riga XD-LINE / DF1-CONNECTED dei lettori restano come sono.
- **Nove punti a:** restano come scritti in `gate3_implementation_notes.txt`, sezioni 4-5, e in `gate3_record.txt`.
- **G3-F3 a:** T_F = 175. La cattura F si legge con `--tf 175`. Il valore è ricavato da `derive_t_r0580.py` su `logs/r0579_s1_f.log` (sha256 43c066288af27105eb5dc98bd82ef19af13ae9761432edbab252262f597a631e).
- **Le immagini:** restano quelle costruite da 07be0ab4 e sono consegnate in `/home/francesco/aminds-target-images/kernel8-r0580-{h,f,p}/`.
