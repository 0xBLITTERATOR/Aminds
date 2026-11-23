# R0568 Gate 0: his answers (2026-11-23)

The session asked both questions in its question dialog. The full texts are in `domande.md`.

| Question | His answer, as received | What it selects |
|---|---|---|
| D1: admit USB 3.2 rev 1.1 (June 2022, sha256 `26e025a5…`) for the Route String format? | "A" | (a): admitted as a primary source for section 8.9 only (the Route String format) and nothing else, by a one-line Addendum A1 to ADR-0088. He wrote the letter alone; the option it names is (a). |
| D2: if R0567's S1 fails, join P3's sitting to the corrective release's sitting? | "a: sì, una visita sola (Recommended)" | (a): P3 is built stacked on the corrective P2. That sitting has two boots, and the second runs only if the first capture ends with "[USBP] RESULT PASS". |

## Ratification (2026-11-23, after Gate 2 passed)

Gate 2 passed at commit `48c9159a`: three blind attempts, then the session's mechanical check. The session then asked, in its question dialog:

> R0568 (USB P3, il core 3): ratifichi ADR-0090 e l'addendum A1 all'ADR-0088, con le modifiche alle tue regole elencate sopra (valgono solo nelle immagini USB) e con il core 3 che dorme tra un controllo e l'altro?

The list "sopra" is the table the session showed him. It named every Amends row that changes a rule of his (rows 1, 2, 4, 4a, 4b, 5, 7, 9 and 11) and the move of the P4 Roadmap row.

**His answer, as received: "a: ratifico (Recommended)".**

This ratifies:

- ADR-0090, revision 4;
- ADR-0088 Addendum A1;
- the specification and the sitting plan, at `48c9159a`;
- the session's choices, with the event stream on core 3 (not the spin fallback).
