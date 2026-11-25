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
