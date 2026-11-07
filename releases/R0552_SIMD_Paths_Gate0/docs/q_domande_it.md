# R0552 — Le domande di R0545, aggiornate dopo K1

Sono le domande della ricerca sul processo bus e sulla CIA del 14 ottobre (`docs/research/r0545_bus_cia/q_domande.md`). Le avevi lasciate in sospeso. Con la chiusura di *Components on Cores* (Q6 a) hai detto che il loro pilota può diventare una release di *SIMD Paths*. Qui le trovi aggiornate con quello che ha misurato K1.

**Cosa ha detto K1 su *Spooky Town*** (`gate0_research.md` §6):
- **Arriva tardi core 1 (Denise).** Nei tratti lenti il suo lavoro supera il tempo di una riga fino al **114 %**.
- **Core 0, cioè il processo bus, non arriva mai tardi.** Al massimo usa l'**87,5 %** della riga, e conta ancora la presentazione, che nell'immagine di serie gira su core 2.
- **Quindi le idee di R0545** (la CIA e l'audio «a eventi») velocizzano il core che **non** è in ritardo. Su questo titolo non risolvono il problema e danno solo margine, come il 14 ottobre.

**Una correzione onesta.** Dopo S2 ti avevo detto che su *Spooky Town* forse anche core 0 era al limite, nella foresta e nei titoli di coda. Era una stima indiretta, e K1, che misura direttamente, non la conferma. La differenza più probabile è che l'immagine di S2 calcolava anche l'hash per il confronto con il computer, ma non l'ho misurato.

| | domanda | cosa è cambiato | risposta suggerita |
|---|---|---|---|
| **Q1** | Come leggi «non siamo più cycle exact» | niente | *«Q1: confermo: si può cambiare come il processo bus calcola, a patto che ogni osservazione sia esatta. Nessun errata.»* |
| **Q2** | Una seduta di profilo a parte? | K1 ha già dato il quadro di core 0 sulla scheda | *«Q2: nessuna seduta di profilo a parte.»* |
| **Q3** | Vale la pena adesso, o si parcheggia? | **sì, è cambiato.** K1 dice che core 0 non è il collo di bottiglia su *Spooky Town* | *«Q3: parcheggiare. Si riapre se, dopo SIMD su Denise, il core in ritardo diventa core 0, o quando lo chiede State of the Art.»* |
| **Q4** | Apriamo la CIA «a eventi» come pilota? | dipende da Q3 | *«Q4: non ora (segue Q3).»* |
| **Q5** | Il tuo rifiuto del 29 settembre vale ancora? | niente | *«Q5: il rifiuto del 29 settembre non vincola queste release; vanno valutate sul v2.1.»* |
| **Q6** | I tre confronti (Oracolo, hash della macchina intera a ogni riga, traccia del bus) obbligatori? | niente; vale quando le release si apriranno | *«Q6: sì, per queste release i tre confronti sono obbligatori.»* |
| **Q7** | Dove tenere il record | **già risolta**: il record è su main (`68e83619`) | — |

**Perché consiglio di parcheggiare (Q3).**
- La strada che agisce su quello che è in ritardo è **SIMD su Denise**, cioè la conversione dei piani in pixel e la palette. È l'obiettivo di questa milestone.
- Se apriamo prima R0545, spendiamo tre piccole release per un margine che oggi nessun titolo mostra.
- Il record, i prototipi e il banco di prova restano, quindi parcheggiare non fa perdere niente.

**Prompt pronto, con tutte le risposte consigliate:**

> R0552: Q1 confermo; Q2 nessuna seduta a parte; Q3 parcheggiare; Q4 non ora; Q5 non vincola; Q6 sì.

**E due cose su K1, se puoi:**
1. Il firmware era lo stesso del 6 ottobre?
2. Hai visto qualcosa di strano, per esempio una scritta FATAL o un blocco? Nel log non c'è niente.

**K2 non serve.** Il risultato è netto e K2 lo ripeterebbe soltanto.
