R0566 (P1 di Native USB Input) - GATE 0: LE RISPOSTE DI FRANCESCO (2026-11-22)
==============================================================================

La domanda, come gli e' stata posta (riassunto di domande.md, nel dialogo
della sessione):
  "R0566 (USB, P1), le due domande del Gate 0. D1: ... D2: ... Vanno bene le
  raccomandate?"

La sua risposta, come ricevuta:
  "a: D1 a, D2 a (Recommended)"

Lette contro domande.md:

D1 a - I dieci moduli e i loro dieci header in src/hal/usbhid/; i quattro
       test esistenti in tests/hal/usbhid/ (una cartella nuova). Nel Pico
       restano solo src/main.c (il codice TinyUSB e Pico SDK) e
       include/tusb_config.h.

D2 a - Il datasheet Intel 615212-003 e' ammesso come prova secondaria di un
       fornitore, solo per la posizione dei campi standard dell'intestazione
       di configurazione PCI. Q3 3d resta com'e': l'intestazione PCI e'
       un'ipotesi confermata sulla scheda prima di costruirci sopra.

Dove entrano:
- D1 a: ADR-0034 Amendment A2, clausola A2.3 (docs/adr_0034_a2_draft.md) (2026-11-22, Gate 2 N-1: diceva A2.7, la numerazione della bozza di Gate 0; corretto), e
  la specifica dello spostamento (specs/usbhid_move.md, sezione 1).
- D2 a: ADR-0088, clausole S3 e S4 (docs/adr_0088_draft.md).

Registrate al Gate 1, 2026-11-22. Nessuna delle due si richiede.
