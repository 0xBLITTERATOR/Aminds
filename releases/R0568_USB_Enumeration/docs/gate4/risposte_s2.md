# R0568 after sitting S2: his answers, 2026-11-25

These are AskUserQuestion selections, recorded verbatim. Above the questions he was given an Italian summary of `s2_investigation.md`. It covered three things:
- every FS/TT context field conforms;
- the Competition Pro drops off the bus at its report-descriptor request, and the worker misses the detach and re-attach (two rules to correct);
- the keyboard is unsettled: its third HID interface is not armed, or it waits for a HID request.

## Question 1: the keyboard

The question: "La tastiera che hai collegato al Pi in S2 (la 3151:4011): è con filo o con un ricevitore senza fili? E funziona sul Pico (il percorso RP2040)?"

The options:
- "con filo, va sul Pico": "Tastiera USB con il suo cavo, e collegata al Pico funziona."
- "senza fili (ricevitore)": "Una chiavetta ricevitore wireless."
- "con filo, non provata sul Pico": "Non l'ho mai usata sul Pico."

His answer: **"senza fili (ricevitore)"**.

The keyboard is a wireless keyboard with a USB receiver (3151:4011, FS, three HID interfaces). His answer does not say whether it works on the RP2040 path. During S2, whether the keyboard itself was powered and paired is not observed.

## Question 2: the correction

The question: "Come correggiamo R0568?"

The options:
- "a: torna al Gate 1 (Recommended)": "Come R0567 dopo S1: un emendamento A2 dell'ADR-0090 con le due regole del joystick, l'attivazione della terza interfaccia HID e due righe di log in più per capire la tastiera. Poi revisione alla cieca, la tua ratifica, il codice, i nuovi modelli nel finto, la verifica completa, e un solo avvio S2b con gli stessi tre dispositivi."
- "b: solo il joystick ora": "Si correggono solo le due regole del joystick; la tastiera resta aperta e si guarda dopo. Costo: S2b potrebbe di nuovo non passare per la tastiera."
- "c: prima un avvio di sola lettura": "Un avvio in più, solo con le righe di log per la tastiera, prima di correggere. Costo: una seduta in più, contro la regola di ridurre i run sulla scheda."

His answer: **"a: torna al Gate 1 (Recommended)"**.

R0568 therefore returns to Gate 1 with ADR-0090 Amendment A2.

## The ratification of ADR-0090 Amendment A2 (2026-11-25), as received

The questions were put to him as AskUserQuestion selections. Above them he was given an Italian summary of the content of `ratifica_a2.txt` (draft 3, at `3ea36988`), which covered:
- the two joystick rules;
- up to four HID interfaces;
- the ifx and epst records;
- S2b: one boot, the keyboard on and paired;
- the FS-path reading;
- HID 1.11 §7.2.6, F.3 and F.4.

The questions and options below are verbatim.

**Domanda 1.** "Domanda 1. Ratifichi l'emendamento A2 dell'ADR-0090 (bozza 3), con le scelte della sessione come sono?"
- Options:
  - "a: ratifico (Recommended)": "Due revisioni alla cieca, tutto applicato. Poi Gate 3: prima i test, poi il codice e i nuovi modelli del finto, la verifica completa e l'immagine S2b."
  - "b: ratifico, cambio alcune scelte": "Mi dici quali."
  - "c: no, ne parliamo": "Mi dici cosa non va."
- His answer: **"a: ratifico (Recommended)"**

**Domanda 2.** "Domanda 2. Mandiamo la richiesta SET_PROTOCOL alle interfacce "boot" (ricevitore e mouse) già in P3?"
- Options:
  - "a: no, niente richiesta in P3 (Recommended)": "P3 conta i messaggi, non li legge, e un secondo cambiamento confonderebbe la lettura di S2b. I dispositivi partono già nel protocollo che la richiesta imposterebbe, quindi è improbabile che sblocchi il ricevitore (deduzione). Costo: se il ricevitore aspetta proprio quella richiesta, S2b non passa sulla tastiera e serve un'altra seduta."
  - "b: sì, già in P3": "Si segue il "dovrebbe" della specifica, e la tastiera potrebbe passare già in S2b. Costo: un secondo cambiamento il cui effetto non si separa, e la richiesta arriva anche al mouse, l'unico che funzionava: se rispondesse male, S2b potrebbe non passare su un dispositivo che passava."
- His answer: **"a: no, niente richiesta in P3 (Recommended)"**

**Domanda 3.** "Domanda 3. Come pesa sulla riga T3 ("ogni dispositivo manda messaggi") la tua frase "tastiera accesa, associata e usata sì/no"?"
- Options:
  - "c: T3 sempre sui tre (Recommended)": "La tua frase serve solo a capire le cause. Con "no" e un ricevitore muto S2b non passa e segue la correzione. La T3 ratificata non cambia, e R0568 non si congela senza la tastiera."
  - "b: con "no" l'avvio non conta": "Con "no" l'avvio è INVALID e si ripete una volta, con la tastiera accesa, abbinata e usata. Forse un secondo avvio; T3 non cambia."
  - "a: con "no" la tastiera non si giudica": "T3 si giudica su mouse e joystick. R0568 potrebbe congelarsi senza che la tastiera abbia mai parlato sul Pi; cambia la T3 ratificata e la prova della tastiera passa a P4."
- His answer: **"c: T3 sempre sui tre (Recommended)"**

**Recording notes.**
- The sheet itself carried no "(Recommended)" marks; the coordinating session added them in the questions it put.
- In Domanda 2's option a, the clause "I dispositivi partono già nel protocollo che la richiesta imposterebbe" is the session's [INF], from HID 1.11 §7.2.6 "all devices default to report protocol". It is not in the sheet.

**Consequence.**
- ADR-0090 Amendment A2 (draft 3) and the spec revision 6 are **RATIFIED 2026-11-25**, together with the S2b sheet. The options are Q2 a (no SET_PROTOCOL in P3) and Q3 c (T3 stays on all three devices).
- Next: placement, then Gate 3 on A2, then the S2b image.
