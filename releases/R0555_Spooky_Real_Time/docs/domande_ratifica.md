# R0555: le domande a Francesco per la ratifica

**Modello in uso per questo documento: Opus 5.5** (deviazione registrata dalla regola 14).

Il Manifesto v2.2 e l'ADR-0085 partono solo con le tue risposte. Il Gate 2 indipendente (Opus, alla cieca) ci è arrivato al quinto tentativo con **"passa con condizioni"**, e le condizioni sono applicate.
- **I tentativi 2-5 hanno confermato ogni volta che il progetto regge.** Hanno bocciato solo per citazioni imprecise e per il calcolo della capacità del registro, che ora è giusto: un modello casuale indipendente, su 5.000 casi peggiori, resta sotto il limite.
- I testi:
  - `Aminds_Development_Manifest_v2.2.md`, con la nota `docs/manifest_v2_2_covering_note.md`;
  - `docs/adr/0085-denise-behind-by-the-queue.md`;
  - le cinque revisioni in `releases/R0555_Spooky_Real_Time/docs/gate2_review_attempt1-5.md`.

## Q1. Il Manifesto v2.2

**Cosa cambia, in breve:**
- Denise può restare indietro fino a 256 righe, non più una sola. Le due attese che oggi la tengono vicina (a ogni passo e a fine campo) non sono più richieste.
- **Una sola nuova attesa dentro una riga:** quando un programma legge `CLXDAT`, aspetta che Denise abbia finito la riga di due prima.
  - Nessuno dei tre titoli di accettazione e nemmeno *Spooky Town* legge `CLXDAT`.
  - Un gioco che lo legge pagherebbe a ogni lettura un'attesa fino al ritardo di Denise (44 righe misurate su *Spooky Town*). Il costo sulla scheda non è misurato, e la prima seduta di un gioco così lo misurerà.
- **Cosa vede il programma:** le collisioni diventano leggibili un po' prima di oggi, ma solo dentro istruzioni lunghissime. È la tua scelta "(b)".
- **Schermo e audio** ricevono le stesse cose nello stesso ordine, ma un po' più tardi.
- **Resta uguale:** le immagini e il suono dei titoli di accettazione, bit per bit, contro la Frozen Reference (ε = 0).
- **Una cosa che si perde, e ti dico come la recupero.** Oggi i due modi di esecuzione (un core e più core) confrontano a ogni riga anche il calcolo delle collisioni; con v2.2 lo confrontano solo dove un programma legge `CLXDAT`, cioè mai sui titoli di accettazione. Un test nuovo, con un programma che legge `CLXDAT` a ogni riga, rimette quel confronto.

- **(a) Ratifico il Manifesto v2.2 come scritto.** È la mia proposta.
- **(b) Non ratifico:** R0555 si ferma, e *Spooky Town* resta sotto il tempo reale.

## Q2. L'ADR-0085 (il meccanismo)

**Le scelte principali, già discusse con te o decise da me nei limiti dell'ADR:**
- le collisioni lette a ogni lettura di `CLXDAT`, con il limite delle due righe (la tua "(b)");
- nessuna attesa a fine campo;
- la consegna allo schermo e all'audio quando Denise ha finito, nello stesso ordine;
- **il registro della presentazione portato da 512 a 1.024 righe.**
  - Con le attese tolte, nel caso peggiore dei titoli di accettazione servono fino a **857 righe**.
  - Costa circa 1 MB di memoria sulla scheda, dentro il limite già controllato. Al Gate 3 misuro anche il passo più lungo sui tre titoli.
  - Se preferisci un'altra strada (lasciare 512 e dichiarare il caso possibile su *State of the Art*), dimmelo; io sconsiglio.
- l'esportatore dell'host segue il campo della macchina, non quello mostrato;
- la pubblicazione dell'immagine al primo confine di riga (la correzione F12);
- la differenza di *Capricorn One* accettata come dichiarata (la tua decisione su F13).

- **(a) Ratifico l'ADR-0085 come scritto**, gruppi D1-D12 e righe di modifica 1-24. È la mia proposta.
- **(b) Ratifico ma tolgo un gruppo:** dimmi quale.

## Q3. La "coppia ad attese forzate" delle sedute sulla scheda

Nelle sedute della milestone precedente c'era una coppia di avvii con ritardi forzati su Denise, per provare che le attese funzionano davvero. La regola ratificata (ADR-0081, la tua "A-Q3 c") dice: valida solo se `fqw > 0` e `wws > 0`. Ma `wws` conta le attese a fine campo, che non ci sono più, quindi resterà sempre a 0 e la regola non si potrà mai soddisfare.
- **(a) Valida se `fqw > 0`:** conta l'attesa sulla coda piena, l'unica che i titoli esercitano ancora. Allora l'avevi scartata, perché c'era anche l'attesa a fine campo; ora è l'unica rimasta. È la mia proposta.
- **(b) Togliere la coppia:** le nuove attese restano provate solo sull'host (la prova con i thread).

## Q4. Il caso "senza core di presentazione"

Se il firmware rifiutasse il core 2, la presentazione userebbe la vecchia strada. Col nuovo meccanismo potrebbe allora usare la parità di campo di un campo prima, e un titolo interlacciato mostrerebbe un campo sbagliato ogni tanto. Non succede mai nell'immagine di serie.
- **(a) Lo registro senza correggerlo**, con il criterio per riaprirlo: una seduta in quella modalità, o un rifiuto visto. È la mia proposta.
- **(b) Lo correggo in questo rilascio.**

## Q5. I modelli per i Gate successivi

- **(a)** Gate 3 su Opus, come prevede la regola per i meccanismi nuovi; Gate 4 e 5 sulla sessione in uso. È la mia proposta.
- **(b)** Tutto su Sonnet.

## Q6. L'ordine con R0556 e le sedute

R0556 è al Gate 3 e cambia anche il lavoro di Denise su *Spooky Town* (le immagini HAM e le linee del blitter).
- **(a) Prima chiudo R0556**, poi faccio il Gate 3 di R0555 sul codice già unito. Così le misure di velocità di R0555 su *Spooky Town* includono il lavoro nuovo di R0556. È la mia proposta.
  - La seduta di R0555, al Gate 4, sarà l'immagine K tutta-P e l'immagine di serie su *Spooky Town*, i tre titoli di accettazione (immagine e suono), e l'Oracle della scheda.
  - Te la proporrò con la tabella kernel / nome log / esito da verificare quando sarà il momento.
- **(b)** Procedo in parallelo e unisco dopo, rifacendo le misure.

**Se non rispondi** non succede niente: v2.1 resta in vigore.

**Puoi rispondere in breve**, per esempio: «R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a».

## La tua risposta (2026-11-09), testuale

*"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"*
