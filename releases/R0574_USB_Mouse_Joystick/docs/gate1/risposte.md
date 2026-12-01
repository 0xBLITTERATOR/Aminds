# R0574 Gate 1: his answer to E1 (2026-11-26)

The question went to him as corrected by the question check (`question_check_gate1.txt`), shortened for the dialog. The coordinator added one sentence to option (a)'s price: "gli altri joystick arrivano in una release prima della fine della milestone". It is a commitment the check's text did not carry. His Q6 a covers joysticks read from their descriptor, so the milestone's acceptance owes them. The commitment is registered as a row in the Native USB state file. The question and its options are recorded below exactly as they were put.

The question: "R0574, E1: un joystick diverso dal Competition Pro, sul Pi lo facciamo giocare o no (per ora)? Il Pico oggi gioca con qualunque joystick USB il cui descrittore ha una croce o due assi e almeno due pulsanti; sul Pi oggi quelle interfacce sono solo contate e scartate. La tua D1 a diceva \"gli altri joystick come oggi, più i byte del descrittore scritti nel log\": \"come oggi\" può voler dire il Pi (scartati) o il Pico (guidati). La tua Q6 a (\"gli stessi di oggi\") comprendeva i joystick letti dal descrittore più il Competition Pro. Il ricevitore della tastiera ha due interfacce dello stesso tipo, sconosciute (nessun dato in S2b): non sappiamo se verrebbero scambiate per un joystick, e il joystick è uno solo."

- "a: solo Competition Pro (Recommended)": "Un altro joystick resta muto sul Pi (sul Pico giocherebbe); i suoi byte vanno nel log e una release dopo li usa. È la modifica più piccola e non rischia il ricevitore. Prezzo: stringe la tua Q6 a, serve il tuo ok; gli altri joystick arrivano in una release prima della fine della milestone."
- "b: anche gli altri": "Il Pi guida il primo joystick che il descrittore fa accettare: un altro joystick gioca, ma il ricevitore potrebbe prendergli il posto. Il Gate 2 si rifà per le parti toccate, più codice sul core 3 e un test più pesante."

His answer: **"a: solo Competition Pro (Recommended)"**.

## What follows

- R0574 drives only the Competition Pro. Every other 3/0/0 interface is counted, and its descriptor bytes go to the log (at most the first 256). Nothing reaches the Amiga from them. The spec was already written under (a).
- His explicit ok narrows Q6 a for R0574 only. Joysticks read from their descriptor are owed by a later Native USB release, before the milestone closes. That release uses the logged descriptors.
- Spec MJ-20.4's line "E1 not yet through the check" is now stale. It is corrected in the Gate 2 redraft.
