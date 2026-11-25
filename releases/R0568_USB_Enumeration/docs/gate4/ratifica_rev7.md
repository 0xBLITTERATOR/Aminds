# R0568: ratification sheet for spec revision 7 (draft 5)

This is the Italian text he is given, corrected by the question check (`rev7_mechanical_and_question_check.txt`, task 2).

## The summary

**Revisione 7 della specifica: come il lettore riconosce il joystick.** (specs/usb_host_rev7_delta.txt, bozza 5)

Con la "a" avevi scelto la regola "il joystick è il dispositivo che hai staccato, qualunque identità abbia". La revisione 7 è più ampia di quella frase: le revisioni hanno mostrato che, scritta così, avrebbe lasciato passare falsi PASS.

Che cosa cambia:
- **Dispositivi come catene di enumerazioni.** Il lettore riconosce ogni dispositivo come una catena di enumerazioni, unite da legami che si vedono nei record:
  - (a) lo stesso codice VID:PID, la regola di oggi;
  - (b) il dispositivo si stacca da solo e si ripresenta sulla stessa presa, senza uno stacco vero in mezzo;
  - (c) un riattacco con il descrittore saltato e con un codice che nessun dispositivo precedente ha mostrato, prima del quale il log ha una sola enumerazione caduta senza codice scritto.
  
  La tua parola, "stesso joystick", conferma il legame, ma il lettore decide solo dai record.
- **T3** conta i rapporti su tutta la catena.
- **T4** diventa più severo: lo stacco deve avere anche la riga di disconnessione della presa. Così un dispositivo che si stacca e si ripresenta da solo non può passare per uno stacco fatto da te.
- **T5** accetta il riattacco anche con un'identità diversa, purché legata alla catena da (b) o (c).
- **Quattro righe informative** (H22, H32, H33 e la parte W1 di H34) leggono il dispositivo giusto. H22 non stampa più "None". H33 non dice più CONFERMATA quando l'identità prima del cambio non è scritta nel log, e questo sposta un caso di prova esistente da CONFERMATA a INFO.

Che cosa non copre:
- Due dispositivi identici non si distinguono. Se due enumerazioni della stessa catena sono vive insieme, T2 fallisce.
- Il legame (c) non lega niente in due casi: quando ci sono più cadute candidate, e quando il log ha perso record prima del riattacco.

Che cosa non cambia:
- quello che T3-T6 chiedono a ogni dispositivo, salvo che T4 vuole anche la riga di disconnessione;
- il codice del Pi;
- l'immagine;
- il FAIL letto con la regola di oggi, che resta nel verbale.

Le revisioni: tre alla cieca. La prima e la seconda hanno bloccato. La terza dice "passa con modifiche", e un controllo meccanico ha trovato altre correzioni ai casi di prova, applicate nella bozza 5.

La seconda e la terza revisione, e il controllo meccanico, hanno provato la regola su un prototipo del lettore. Il prototipo seguiva le bozze 2-4, non ancora la 5, che cambia solo casi di prova e casi limite. I risultati:
- su S2b dà PASS: joystick 57.801 rapporti (14.354 + 43.447), riattacco sulla presa 2;
- S2 resta com'era;
- i casi di prova esistenti restano com'erano, salvo quello di H33 già detto.

Dopo la ratifica:
1. **Gate 3:** il lettore cambia, con 14 casi di prova nuovi e 12 mutanti (K102-K113). Se un caso non dà quello che la bozza dice, torno da te.
2. **Rilettura:** poi rileggo lo stesso log di S2b, senza nessuna seduta.
3. **Se dà PASS:** chiudo il Gate 4 e ti chiedo "congelo e unisco?". Con la tua risposta R0568 si riallinea su main, entra e si congela.
4. **Se non dà PASS:** torno da te.

## The question

"Ratifichi la revisione 7 della specifica (il joystick riconosciuto come catena di enumerazioni)?"

- **"a: ratifico (Recommended)"**: "Gate 3 sul lettore, poi la rilettura dello stesso log di S2b, senza seduta."
- **"b: ratifico, ma cambio qualcosa"**: "Dimmi cosa."
- **"c: non ratifico"**: "Si ripropongono le alternative di prima: un'indagine sulle due identità, o un'altra seduta S2c. Il FAIL di S2b resta com'è."

## His answer (2026-11-25), verbatim

The question: "Ratifichi la revisione 7 della specifica (il joystick riconosciuto come catena di enumerazioni)?"

The options as put to him:
- "a: ratifico (Recommended)": "Gate 3 sul lettore (14 casi nuovi, 12 mutanti), poi la rilettura dello stesso log di S2b, senza seduta."
- "b: ratifico, ma cambio qualcosa": "Dimmi cosa."
- "c: non ratifico": "Si ripropongono le alternative di prima: un'indagine sulle due identità, o un'altra seduta S2c. Il FAIL di S2b resta com'è."

His answer: **"a: ratifico (Recommended)"**.

Spec revision 7 (`specs/usb_host_rev7_delta.txt`, draft 5 at c32d4d3a) is therefore RATIFIED on 2026-11-25. Next is Gate 3, on the reader.
