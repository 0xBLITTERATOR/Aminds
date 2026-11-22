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
