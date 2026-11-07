# R0551 - Domande per Francesco (in parole semplici)

Questa è la release che toglie la **lineetta a destra del nastro** in *Capricorn One* (t = 75 s circa), come hai deciso il 1° novembre: *"ordine: a con aggiunta della rimozione della linea su caprocorn on"*. Hai chiesto anche di provarla su una copia di prova: fatto, i numeri sono qui sotto. Ho solo letto, calcolato e provato sul PC: nessun codice dentro il progetto, nessuna scheda toccata.

Il documento completo è `R0551_Scroll_Delayed_Load.md`; la ricerca è `docs/gate0_research.md`.

**Le cose da sapere prima di decidere, in breve:**
 1. **La prova sulla copia di prova ha funzionato.** Su *Capricorn One* la lineetta sparisce in tutti i 804 quadri dove c'era (da 3.673 a 4.689). Cambia **una sola riga per quadro** (quella della lineetta, 16.416 punti in tutto, tutti diventano neri) e **nient'altro**.
 2. ***State of the Art* e *Workbench 1.3* non cambiano di un punto** (0 quadri diversi su 12.800 e su 6.000). **Audio e tempi non cambiano** in nessuno dei tre titoli. Reference e macchina restano uguali (Oracolo a epsilon = 0).
 3. **Non esiste una fonte primaria.** Il manuale dell'Amiga non dice niente su una modifica di BPLCON1 a metà riga. Il cambiamento poggia su **tre cose, tutte di second'ordine**: due emulatori (WinUAE e vAmiga) e **una fotografia di un A500 vero** trovata in un test pubblico (vAmigaTS), che mostra un buco nero dove la nostra macchina ripete i punti. È la prova migliore che ho trovato, ma non è nei tuoi tre manuali. Poggia quindi sulla tua decisione.
 4. **La mia prova non è ancora il modello finale.** Nella fotografia il buco nero compare anche quando il valore **scende**; la mia prova lo fa solo quando **sale**. Il Gate 1 dovrà chiudere questo punto con le fotografie.
 5. **Una regola già ratificata cambia:** C-DN1 (un registro di Denise vale dal punto in cui è scritto) per BPLCON1 diventa "vale dalla prossima lettura di dati". Un test lo dice già: fallisce nella prova, va riscritto.

---

## Q1 - Procedere con la correzione, con la prova come punto di partenza?

**Di cosa si tratta.** Aprire R0551 come hai deciso: correzione del Reference (patch sopra il Reference, come R0530, R0531, R0549), ADR-0037 corretto, test di Denise riscritti, tre titoli ricalcolati, immagini nuove, una seduta tua.
 (a) **Sì, procedere.** Il modello finale si fissa al Gate 1, sulle fotografie.
 (b) **Sì, ma solo la lineetta**: si cambia solo quello che serve a togliere la lineetta (quando il valore sale), e il caso "scende" resta com'è finché non c'è una fonte migliore.
 (c) **Fermarsi** e tenere la lineetta come comportamento del Reference.
**Cosa propongo: (a).** Hai deciso tu, la prova mostra che non rompe niente negli altri titoli, e la fotografia suggerisce che anche il caso "scende" è sbagliato oggi.
**Il rovescio, detto chiaro.** Con (a) il Reference cambia in un punto dove nessun manuale parla; se la fotografia o gli emulatori sbagliassero, si sostituirebbe un'ipotesi con un'altra. Con (b) il cambio è più piccolo ma lascia un difetto che la fotografia già mostra.
**Risposta suggerita:** *"R0551 Q1: a."*

## Q2 - Ammetti le fotografie dell'A500 del test vAmigaTS come metro di prova?

**Di cosa si tratta.** Nel progetto pubblico vAmigaTS (licenza AGPL-3.0, già valutato in R0421) ci sono cinque test, `timing1`-`timing5`, che cambiano BPLCON1 a metà riga. Per ognuno c'è una **foto di un A500 vero**. Io ne ho guardata una (`timing1`) e l'ho letta a occhio. Le userei come metro al Gate 1 e al Gate 4: la nostra macchina deve mostrare gli stessi buchi neri. Non le metto nel progetto: i test si eseguono sul disco di prova, le foto restano fuori.
 (a) **Sì, ammesse come prova di second'ordine** (come WinUAE e vAmiga: mai sorgente, mai copiate).
 (b) **No**: il cambiamento poggia solo su emulatori e sulla tua decisione.
**Cosa propongo: (a).** Sono l'unico dato di macchina vera che c'è, e permettono di decidere il caso "scende" senza indovinare.
**Il rovescio, detto chiaro.** È una foto di un monitor scattata da un'altra persona; l'A500 della foto è ECS, non OCS (la funzione dovrebbe essere uguale, ma non lo posso dimostrare). Ne ho guardata una sola su cinque.
**Risposta suggerita:** *"R0551 Q2: a."*

## Q3 - Il caso "il valore scende a metà riga"

**Di cosa si tratta.** Oggi, se BPLCON1 scende a metà riga, la nostra macchina salta dei punti; la fotografia mostra invece un buco nero. Cosa facciamo?
 (a) **Lo decide il Gate 1, guardando le cinque fotografie**; se le foto mostrano il buco, lo riproduciamo.
 (b) **Non lo tocchiamo** in R0551: il caso resta com'è, annotato come riga aperta.
**Cosa propongo: (a).** Se si tocca la regola, meglio una volta sola.
**Il rovescio, detto chiaro.** Con (a) la release può crescere e il Gate 2 deve guardare un modello più grande. Con (b) resta un caso già visto come sbagliato.
**Risposta suggerita:** *"R0551 Q3: a."*

## Q4 - Il test C-DN1 per BPLCON1 si riscrive

**Di cosa si tratta.** Un test ratificato (R0427, gruppo 6) dice che un cambio di BPLCON1 vale dal punto in cui il Copper lo scrive. Nel nuovo modello vale dalla prossima lettura di dati. La prova lo rompe, come previsto. Va riscritto dove vive, con nota "R0551". Lo stesso per il test `test_denise_hoists` (confronta con una copia del vecchio calcolo).
 (a) **Sì, riscriverli** e annotare C-DN1 nell'ADR-0037.
 (b) **No**: cercare un modello che tenga C-DN1 com'è (meno vicino a WinUAE e vAmiga).
**Cosa propongo: (a).** C-DN1 aveva già come fine "traccia hardware di un cambio a metà riga"; la fotografia è il primo indizio vero.
**Il rovescio, detto chiaro.** Si cambia una regola che avevi ratificato.
**Risposta suggerita:** *"R0551 Q4: a."*

## Q5 - Chi fa quali Gate (decisione presa una volta sola)

**Di cosa si tratta.** (a) Gate 0, 1, 4, 5 su Sonnet; **Gate 2 (revisione indipendente, prima del Gate 3) e Gate 3 su Opus**, perché c'è un meccanismo nuovo dentro Denise, in due basi di codice, con prove di second'ordine. (b) Tutto su Opus come R0549. (c) Tutto su Sonnet.
**Cosa propongo: (a).** Il rischio sta nel progetto e nella scrittura del modello, non nei test e nel congelamento. Lo scarto di R0549 (Gate 3 prima del Gate 2) qui non si ripete.
**Il rovescio, detto chiaro.** Opus costa di più, e due Gate su Opus rallentano.
**Risposta suggerita:** *"R0551 Q5: a."*

## Q6 - Cosa guardi alla seduta

**Di cosa si tratta.** Tre immagini F (*State of the Art*, *Capricorn One*, *Workbench 1.3*) e due immagini H per l'Oracolo sulla scheda (*Capricorn One* e *Workbench 1.3*), come R0549. Guardi: (1) *Capricorn One* a t = 75 s circa: **la lineetta a destra del nastro non c'è più**; (2) che **tutto il resto sia come al solito**, in tutti e tre i titoli (sul PC gli altri punti sono identici).
 (a) **Sì, questa seduta.** (b) Una sola immagine F per *Capricorn One* più le H.
**Cosa propongo: (a).** È il minimo per una correzione del Reference, e costa pochi minuti.
**Il rovescio, detto chiaro.** Sul PC gli altri due titoli non cambiano di un punto: (b) basterebbe quasi; (a) resta più prudente.
**Risposta suggerita:** *"R0551 Q6: a."*

## Q7 - Seduta unica con R0550?

**Di cosa si tratta.** R0550 (l'area mostrata sullo schermo, Platform Output) è in preparazione. Le due release toccano cose diverse (R0550 la presentazione, R0551 un punto di Denise).
 (a) **Una sola visita, due serie di immagini**: prima quella con la correzione di Denise sull'area di oggi, poi quella integrata con R0550; i due effetti si leggono separati.
 (b) **Una sola visita, un'immagine integrata**, costruita dopo che entrambe sono al Gate 3: meno avvii, ma se qualcosa non va non si capisce da quale delle due viene.
 (c) **Due sedute separate.**
**Cosa propongo: (a).** Se qualcosa non va, si sa di chi è.
**Il rovescio, detto chiaro.** (a) ha più avvii per te (circa 8 invece di 5). (c) è il più chiaro ma il più lungo per te.
**Risposta suggerita:** *"R0551 Q7: a."*

## Q8 - Il test di scrittura sul disco

**Di cosa si tratta.** Il test di scrittura (R0531) non è stato rifatto sull'immagine spedita dopo R0549 (riga R-WRITETEST-R0549: manca il kernel per farlo). R0551 non tocca disco né blitter.
 (a) **Non farlo** in questa seduta; la riga resta aperta per la prossima volta che lo vuoi.
 (b) **Farlo**: preparo il kernel con `wbtest.adf` come R0531.
**Cosa propongo: (a).** Questa release non può cambiare la scrittura.
**Il rovescio, detto chiaro.** La riga resta aperta; si accumula una seduta senza il test.
**Risposta suggerita:** *"R0551 Q8: a."*

---

**Risposta tutta insieme, se vai con le mie proposte:** *"R0551: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 a."*

---

## Q2 estesa - dopo la revisione indipendente del Gate 2 (2 novembre 2026)

*Posta dalla sessione in chat il 2 novembre 2026, dopo `docs/gate2_blind_review_1.md` (B1).* Con la tua Q2 hai ammesso come prove solo le foto di timing1-5. La revisione ha trovato altri 24 test vAmigaTS con foto di un A500 vero, non letti: BPLCON1 overscan1-6 e 1b-6b (lo scorrimento cambiato a fine riga mentre la riga è ancora mostrata: il caso esatto della lineetta), simple0-14 e bpl0dat1-4; Agnus/Copper copbpl1-3, 1h, 2h e BPLCON0 hilo, con foto di un **A500 OCS** (hilo è il caso in cui D1 cambierebbe l'immagine anche senza scorrimento).
**Le ammetti tutte, alle stesse condizioni** (prove di secondo livello, mai fonte, mai copiate nel progetto)?
 (a) **Sì**: le leggo tutte con lo stesso metodo, poi rivedo il modello e la domanda D1; le foto OCS pesano più delle ECS.
 (b) **No**: si resta sulle cinque foto, con la riserva aperta.
**Cosa proponevo: (a).** **Il rovescio:** se le foto di overscan non confermano il modello, la release può cambiare forma o fermarsi.

**Risposta di Francesco, 2 novembre 2026, testuale: "a".**
