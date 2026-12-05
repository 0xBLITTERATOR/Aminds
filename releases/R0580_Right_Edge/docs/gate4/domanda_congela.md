# R0580 — Gate 5: la domanda sul congelamento (versione finale, 2026-12-05)

Questa versione corregge `domanda_congela.txt` dopo il controllo `question_check_congela.txt` (29 affermazioni: nessuna FALSA, 11 imprecise, 3 senza fonte; più le omissioni).

Correzioni applicate:
- **"Due note erano rischi che la seduta ha chiuso" non è giusto:**
  - F-R2-7 è la scelta delle soglie, che la seduta ha solo applicato;
  - per F-R2-8 la seduta mostra solo che il costo non si vede, non che sia nullo.
- **F-R2-4:** tolto "la scheda lo ha confermato". La scheda non può confermare una misura del PC: ha solo mostrato che la ratio regge.
- **F-R2-9:** detto esplicitamente che la lista di R0524 non è stata cambiata.
- **La domanda 3 cade.** L'ADR-0023 (punto 4 (g)) assegna lo spostamento della base alla sessione del congelamento, quando il controllo dice DIVERSO e la riga di Spooky ha retto: tutte e due le cose sono vere qui. R0572 e R0577 hanno fatto lo stesso. La base si sposta solo per F, perché lo script non ha una base P. Ora è una riga del congelamento, non una domanda.
- **La domanda 4 è dentro la 1.**
- **La domanda 2 è riscritta** (riga R-RP-IMAGE del registro):
  - i numeri del controllo di struttura;
  - l'avvio P ha letto solo la regola L, senza toccare il Pico;
  - il cambio di quadro;
  - il nome indicato come mia proposta.
- **L'ordine di rientro completo:** r0579, r0578, r0577, r0575, r0572. Gli ultimi due vogliono il Pico.

---

## Contesto

**La seduta S2 è passata tutta** (`gate4/reading_s2.txt`):
- **H:** gli hash della scheda sono uguali al PC in tutti i 12.800 campi.
- **F:** Spooky Town a ratio 100 fino a t=390, ritardo peggiore 2,5 ms (a S1, nello stesso tratto, 0,40 s); quadro 784; le tue sei risposte come attese, senza foto per tua scelta.
- **P:** Spooky Town a ratio 100 fino a t=495, ritardo peggiore 2,2 ms (a S1: STOP a t=305).

**Cosa fa il congelamento** (come R0579):
1. Unisco main nel ramo e faccio la verifica completa su un clone pulito.
2. Ricostruisco l'immagine F dal commit unito e controllo che sia identica a `kernel8-r0580-f2`. Diventa `kernel8-r0580-shipped`.
3. Unisco in main e metto l'etichetta `frozen-reference-r0580` (nona correzione).
4. Sposto la base del controllo di struttura del core 0 sull'immagine F di R0580 (ADR-0023, 4 (g)).
5. Chiudo R-PA-PICO-LAG.
6. Ordine di rientro: `kernel8-r0579-shipped`, poi r0578, r0577, r0575 e r0572 (questi ultimi due con il Pico).

**Le nove note del Gate 3** (F-R2-1..9) sono di metodo o di registro. Nessuna cambia ciò che vedi.

## Domanda 1

"R0580: la seduta S2 è passata tutta (l'Oracolo; Spooky Town a ratio 100 oltre t=365 su F e su P; le tue risposte). Congelo e unisco, accettando le nove note del Gate 3?"

- **"a: congela e unisci (Recommended)":** "Come descritto sopra. Le nove note restano scritte nel registro del Gate 3."
- **"b: non ancora":** "Dimmi cosa manca o quale nota vuoi discutere."

## Domanda 2

"L'immagine di serie per il Pico oggi è `kernel8-r0575-shipped`, con il quadro di prima. Il codice di R0580 non ricostruisce più quei byte. L'immagine P di R0580 ha passato Spooky Town fino a t=495. La rendo l'immagine di serie per il Pico?"

**Cosa sappiamo:**
- Darebbe al Pico il quadro largo (784 colonne) e il lato destro.
- All'avvio 3 né il Pico né il menu sono stati toccati: abbiamo letto solo la velocità.
- I file che leggono il Pico (`kbd_input.c`, `uart0.c`, `am_input_port.c`, `am_input_bridge.c`) non sono cambiati da R0575. Il menu ha 27 righe in più per il secondo joystick USB (R0578).
- Il controllo di struttura del core 0 dice DIVERSO rispetto a r0575-shipped (3.128 → 3.120 istruzioni) e rispetto all'immagine P di R0579. È il rimpaginamento del compilatore, e Spooky Town ha retto.

**Opzioni:**
- **"a: sì, diventa di serie (Recommended)":** "Ricostruita dal commit unito, identica a `kernel8-r0580-p2`, con un nome che propongo io: `kernel8-r0580-p-shipped`. `kernel8-r0575-shipped` resta il suo rientro. Tastiera e mouse dal Pico li proverai la prima volta che la usi."
- **"b: sì, ma prima un avvio breve":** "Un avvio di pochi minuti con l'immagine P: scrivi qualcosa e muovi il mouse dal Pico, apri e chiudi il menu F12. Poi diventa di serie."
- **"c: no, resta `kernel8-r0575-shipped`":** "Il Pico resta con il quadro di prima finché una release non lo cambia."
