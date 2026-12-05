# R0580 — Gate 4: la risposta di Francesco sull'avvio 3 (2026-12-05), parola per parola

**Domanda (AskUserQuestion, dopo `question_check_p.txt`):** "R0580: nell'avvio 3 (l'immagine del Pico) Spooky Town rallenta un po' da t=305 a t=345: ratio 99, ritardo fino a 0,27 s, poi recupera da solo. Fino a t=300, cioè tutto quello che il foglio chiedeva, era a posto. È il tratto più pesante della demo, e dopo R0568 nessuna immagine l'ha più letto. Non so se la colpa è di R0580. Per la specifica, l'avvio 3 non entra nel verdetto di R0580: serve solo a chiudere o no il controllo aperto sull'immagine del Pico (R-PA-PICO-LAG). Ma come da tua ratifica il fallimento torna a te. Come procedo?"

**Opzioni:**
- "a: Pico R0579 + F lungo (Recommended)": "Ripeti l'avvio 2 come scritto. Poi due avvii in più, circa 9 minuti ciascuno, con Spooky Town fino a t=365 e il menu chiuso. Il primo con kernel8-r0579-p, l'immagine del Pico di R0579 mai avviata, con il Pico collegato: se rallenta anche lei, la colpa non è di R0580. Il secondo con kernel8-r0580-f, l'immagine che diventerebbe di serie: dice se rallenta anche lei. Ti porto il risultato prima di qualsiasi rimedio."
- "b: solo Pico R0579": "Come a, ma senza l'avvio F lungo: un avvio in più invece di due. Non sapremo se l'immagine che diventerebbe di serie rallenta in quel tratto."
- "c: nessuna lettura in più": "Ripeti solo l'avvio 2 come scritto. L'avvio 3 resta un fermo (STOP), il controllo sull'immagine del Pico resta aperto, e il tratto pesante si studia in un'altra release."

**Risposta:** "a: Pico R0579 + F lungo (Recommended)"

## Cosa ne segue (il coordinatore)

**Le letture fatte finora:**

| avvio | log | sha256 | i due lettori |
|---|---|---|---|
| 1 (H) | `logs/r0580_s1_h.log` | 499a1742… | PASS, fields=12800 |
| 2 (F) | `logs/r0580_s1_f.log` | d460f11a… | INVALID LAST-SCENE, last_t=150 |
| 3 (P) | `logs/r0580_s1_p.log` | d352abc4… | STOP RATIO, line=217 t=305 |

**La ripetizione interrotta.** `logs/r0580_s1_f2.log` arriva fino a t=125. Francesco l'ha fermata su richiesta del coordinatore, prima della domanda. Non conta come la ripetizione dell'avvio 2. La ripetizione vera è `r0580_s1_f3.log`.

**I due avvii in più** non sono avvii del verdetto. Si leggono con `tests/target/diag_spooky_r0580.py`, scritto prima delle catture e provato su tre catture vere e su cinque casi iniettati, il caso limite compreso:

| caso | esito |
|---|---|
| P | SLOWS t=305 |
| F | SHORT 260 |
| R0565 | HOLDS |
| banner sbagliato | WRONG-IMAGE |
| throttled | SLOWS |
| lead −5001 | SLOWS |
| ratio 99 | SLOWS |
| cattura corta | SHORT |
| lead −5000 | HOLDS |

**Le immagini.**
- `kernel8-r0579-p` è consegnata: sha256 673abf22d9e939bc32ae4155c16b9185e77cad833947ca12431be14ae105b547, gli stessi byte di R0579 `tests/target/r0579_images.txt`.
- L'avvio F lungo usa la cartella `kernel8-r0580-f` già consegnata.

**Le foto dell'avvio 2.** Sono 16, fuori dal repository: `/home/francesco/aminds-build/r0580-s1-photos-2026-12-05/`, con il loro SHA256SUMS.
