# Eon (The Black Lotus): sintesi

Ricerca sul PC del 15/11/2026, senza modifiche a `src/` e senza prove sulla scheda.

- **Il disco A parte e gira sul PC:** 45.000 fotogrammi senza fermarsi.
- **Come chiede il disco B:** al fotogramma 7.514 (circa 2,5 minuti) la demo mostra un'icona di dischetto con un «2» rosso e aspetta un cambio disco in DF0. DF1 non serve: la demo non lo seleziona mai.
- **Il cambio come sulla scheda funziona.** Si toglie A e dopo 100 fotogrammi entra B. La demo vede il disco nuovo dopo 2 fotogrammi, legge tutto il disco B e arriva al titolo finale «EON». L'Oracolo con il cambio passa su immagini e audio per 17.000 fotogrammi.
- **Un disco sbagliato** (A rimesso dentro) viene rifiutato, e la demo torna ad aspettare.
- **La macchina ha già tutto:**
  - il cambio disco in DF0, sul PC e sulla scheda: sulla scheda è il gesto Ctrl + Amiga sinistro + Alt sinistro, e il disco nuovo entra 2 s dopo;
  - 512 KB di chip RAM più 512 KB di slow RAM, che Eon usa molto.
- **Per la seduta serve solo una procedura:**
  - sulla SD, B deve venire subito dopo A nell'elenco della cartella;
  - l'immagine si costruisce con il disco A;
  - si fa un solo gesto, quando appare l'icona «2». Non prima: mentre legge A, la demo non guarda il cambio disco.
- **Nessuna architettura necessaria.** DF1 sarebbe architettura ed è solo una proposta, se la vuoi per altri titoli.
