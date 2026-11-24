R0567 (P2 di Native USB Input) - GATE 0: LA RISPOSTA ALLA DOMANDA D1 (2026-11-23)
==============================================================================

La domanda: domande.md, D1 (dove vive la memoria che il controller USB legge e scrive da solo).

La risposta NON e' di Francesco: e' della sessione di coordinamento, sotto la sua istruzione, come ricevuta:
  "ok avvia automaticamente e non chiedermi conferma"

La scelta: (a), la raccomandata del Gate 0. Memoria normale con la cache, mantenuta a mano: dc cvac prima di dare
una struttura al controller, dc civac prima di leggere quello che il controller ha scritto, come il progetto fa gia'
per il buffer del mailbox e per lo schermo. Le ragioni sono quelle del Gate 0: e' la modifica piu' piccola (Manifesto
6.5), lascia intatta la mappa della RAM della macchina, segue un modo gia' provato sulla scheda.

Dove entra: ADR-0089 D4 (docs/adr_0089_draft.md), scritta come scelta della sessione sotto la sua istruzione, parte
di cio' che lui ratifica con l'ADR-0089; (b) resta scritta come alternativa scartata, con la sua ragione (D4.6), e con
cio' che cambierebbe se lui la scegliesse. Il foglio di ratifica (docs/gate1/ratifica.md, punto 3) gliela presenta
come scelta che puo' cambiare.

Registrata al Gate 1, 2026-11-23.

## Ratification (2026-11-23, after Gate 2 passed)

Gate 2 passed at commit `3d080566`, after three blind attempts and the session's mechanical check. The session then asked:

> R0567 (la sonda USB): ratifichi ADR-0089 con le scelte della sessione (memoria con cache pulita a mano, finestra di 4 GB, controller letto solo con un segno del firmware, spegnimento sicuro, un solo chiamante della mailbox)?

His answer, as received: **"a: ratifico (D1 a) (Recommended)"**.

That answer ratifies:

- ADR-0089, revision 4;
- the specification, the sitting plan and the Release Document at `3d080566`;
- the session's choices, items 3 and 8-11 of `docs/gate1/ratifica.md`, with D1 (a).
