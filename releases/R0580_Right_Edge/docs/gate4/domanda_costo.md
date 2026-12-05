# R0580 — Gate 4: la domanda sul costo (versione finale, 2026-12-05)

Questa versione corregge `domanda_costo.txt` dopo il controllo `question_check_costo.txt` (36 affermazioni: 26 vere, 1 FALSA, 6 imprecise, 3 senza fonte; 10 omissioni).

Correzioni applicate:
- **La FALSA:** ha retto l'immagine del Pico di R0579, non "l'immagine di oggi", che è USB.
- **Le imprecise:**
  - il lettore legge tutta la cattura;
  - la domanda viene posta per via della sua ratifica, non perché il rimedio 2 sia stato provato;
  - nel recupero la demo va fino al 7% più veloce e la musica fino al 2%;
  - sul PC non esiste ancora una misura del costo (valgrind non è installato);
  - b richiede la sua parola sullo STOP di P.
- **Le senza fonte:** tolto "core 1 quasi al limite"; tolto "non l'hai guardato"; il costo di a non è più stimato in "un giorno".
- **Omissioni aggiunte:**
  - le sue parole sull'obiettivo;
  - i precedenti;
  - R-SPEED-SPOOKY si riaprirebbe;
  - l'audio (più grave, senza buchi);
  - altri rimedi possibili;
  - la seduta nuova di a (H compreso);
  - il costo di c;
  - la colpa poggia su due avvii del Pico.

La raccomandazione resta a: il controllo la sostiene.

---

## Contesto

**La seduta:**
- H: PASSA.
- F ripetuto: PASSA, con le tue sei risposte come attese.
- P: STOP a t=305. Il lettore legge tutta la cattura.

**I due avvii in più:**
- **kernel8-r0579-p** (Pico, prima di R0580): regge a ratio 100 tutto il tratto 300–355.
- **kernel8-r0580-f** (l'immagine che andrebbe di serie): ratio 99 da t=305 a t=345, fino a 0,40 s di ritardo, poi recupera.
- **kernel8-r0580-p:** fino a 0,27 s di ritardo.

Stessa demo, stesso punto: il rallentamento viene da R0580. La colpa poggia su un avvio per ciascuna delle due immagini del Pico. L'immagine USB di oggi, in quel tratto, è stata letta l'ultima volta a R0568, e allora reggeva.

**Cosa si sente:** per circa 45 secondi la demo e la musica vanno l'1% più lente, e la musica un filo più grave. Poi, per qualche secondo, la demo va fino al 7% più veloce e la musica fino al 2%, per recuperare. Nessun buco nel suono.

**Il tuo obiettivo era** "ok l'obiettivo è spooky a ratio=100 su ogni frame", e lo hai chiuso con "ok chiusa spooky a ratio=100". Da R0559 nessuna release si è congelata con Spooky fuori dal limite.

## Domanda

"R0580 fa rallentare Spooky Town nel tratto più pesante (t=305-345): ratio 99, fino a 0,4 s di ritardo, poi recupera da solo. L'immagine del Pico di R0579 lì regge a ratio 100. Il tuo obiettivo era Spooky a ratio 100 su ogni frame. Come procedo?"

**Opzioni:**
- **"a: alleggerisco, poi rifaccio (Recommended)":** "Torno al Gate 3 e rendo più leggero il passo nuovo di Denise. La specifica indica questo come secondo rimedio, e non è ancora fatto. Poi nuove immagini, verifica completa e una seduta nuova di tre avvii (Oracolo compreso), con Spooky Town fino a t=365 su F e P come riga obbligatoria. Non so se basta: se non basta torno da te con i numeri. Costo: più di un giorno, più la seduta."
- **"b: congelo così, segnato nel registro":** "Il lato destro, l'Oracolo e la regola L passano. Tu metti da parte il fermo dell'avvio 3. Il controllo sul Pico resta aperto e Spooky a ratio 100 torna aperto nel registro. L'immagine di serie rallenterebbe in quel tratto finché una release dopo non lo cura; R0579 resta il rientro."
- **"c: fermo R0580 e studio":** "Niente congelamento e niente codice: prima una ricerca su dove il core 1 spende il tempo in quel tratto. Serve almeno una seduta con un'immagine di misura. Poi decidi."
