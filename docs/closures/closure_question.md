# Chiusura di USB nativo e Drive esterni — la domanda per Francesco

2026-12-03. È la bozza `closure_question_draft.txt` corretta con il
controllo indipendente `question_check_closure.txt` e con le decisioni
della sezione 8 dell'audit.

---

**Chiudo USB nativo e Drive esterni con questo elenco?**

Ho confrontato gli obiettivi della Roadmap con le prove: l'audit è in `docs/closures/`.
- **USB:** tutti gli obiettivi raggiunti. Due eccezioni, già decise da te:
  - lo stacco del mouse è provato solo sul PC; lo avevi accettato ("b: accetto senza");
  - il costo del drenaggio è misurato sulle immagini di R0573 e R0574, come avevi scelto.
- **Drive:** raggiunte tutte e sei le voci dell'elenco di R0572.

Le righe ancora aperte nei registri delle due milestone sono 64. Propongo:
- **10 chiuse, con la prova:**
  - 2 dell'USB: R-USB-OTHERPAD, il cui residuo vive nelle due righe dei joystick qui sotto, e R-S3B-READER-TORN;
  - 8 dei Drive: R-XD-HOTLOOP, R-XD-CFGOFF, R-XD-NOREQ, R-XD-MENUXD, R-XD-BSS, R-XD-BOOTORDER, R-XD-BOOTTIME (il tempo di avvio è stato misurato) e R-XD-ICONDRAW (l'icona l'hai approvata tu: "l'icona va bene").
- **54 passate al registro di SIMD Paths,** l'unica milestone che resta aperta, con responsabile e condizione di riapertura invariati: 41 dell'USB e 13 dei Drive. Tra queste:
  - R-USB-PAD-REAL e R-USB-PAD-IDENT restano aperte, come hai deciso ("resta annotato");
  - R-USB-PTR-UNPLUG-BOARD resta aperta;
  - R-USB-TWOPLAYER passa a R0578, che la chiuderà al congelamento, come R0565 chiuse la riga dei giochi;
  - R-USB-RP2040-OUT (togliere il Pico) resta ferma per tua parola ("no lascerei sempre l'imput RP2040 sino a quando possibile").

Altre 20 righe erano già chiuse e non le tocco.

- **a: applica (Recommended).** Chiudo le due milestone così (10 chiuse, 54 passate a SIMD Paths). I due file di stato diventano storia chiusa e CLAUDE.md indica un solo file attivo.
- **b: applica, ma solo alle righe dei file di stato.** Sono 45 righe aperte: 9 chiuse e 36 passate (25 dell'USB, 11 dei Drive). Le 19 righe che stanno solo negli ADR e nei documenti di release restano dove sono: 11 dei joystick e del mouse, 5 dell'host USB, 3 del menu.
- **c: non chiudere ancora.** Mi dici tu quali righe rivedere.
