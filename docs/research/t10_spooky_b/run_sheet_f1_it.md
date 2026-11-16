# Prova F1 su Spooky Town: foglio di lavoro

Scritto il 2026-11-15, prima della seduta. È una prova di ricerca, non un rilascio: serve solo a dire se l'ipotesi del secondo giro (`findings.md`, `sintesi_it.md`) è giusta.

## L'immagine

`/home/francesco/aminds-target-images/kernel8-t10b-f1-spooky.img`, sha256 `872e33ace4ecb88e344c2ffc289c3c1770b82fc97c118a6660572d34e1090b7e`. Controllala con `sha256sum -c SHA256SUMS`.

È l'immagine F dell'ultima seduta (`r0559p1-r0562a-bench-f`) con **una riga** cambiata in `aud_attach` (`f1_attach_guard.patch`). La riga vale lo stesso per i canali 0-3. Il compilatore non spezza più in due il ciclo dei canali.

**Prove sul PC:**
- *Spooky Town*, 2.500 fotogrammi: digest di stato, suono e traccia del bus identici alla pila e alla macchina di `main` (`f1_equivalence.txt`);
- controllo dell'immagine: 41 PASS.

Non ha fatto il verify completo né l'Oracolo sui quattro titoli: è una prova di ricerca e gira solo *Spooky Town*.

## Un avvio

| kernel (copialo come `kernel8.img`) | nome log (in `logs/`) | esito da verificare |
|---|---|---|
| `kernel8-t10b-f1-spooky.img` | `t10b_f1_spooky.log` | Lasciala andare fino alla **fine della demo**, circa **t=380**. Dimmi se senti o vedi rallentamenti o crepitii, e a che `t`. |

**Sulla SD:**
- `config.txt` di serie e firmware `fw-2026-10-06/`;
- i dischi sono copie;
- avvio a freddo, log nuovo, UART attaccato prima di accendere.

**Cosa ferma la seduta:**
- un blocco, `FATAL` o `WARNING`;
- `throttled` diverso da 0;
- `flip: refused` o `flip: torn`.

In questi casi mandami la cattura così com'è.

## Come leggo la riga (dichiarato prima della seduta)

- **Il banner** deve dire `t10b-f1-bench-f`.
- **t=10,** dal `lead_min_us` della riga `t=10s`:
  - **conferma:** sopra −5.000 µs (rispetta la regola L, R0557 era −1.350);
  - **smentita:** sotto −20.000 µs (le tre immagini con R0559 erano tra −28.345 e −37.067);
  - **in mezzo:** non decide.
- **La regola L su tutta la cattura**, con il lettore di R0558 senza cambiarlo.

## Dopo

- **Se conferma:** propongo F1 come lavoro di R0559, come per P1 (la tua «Q1 a»), con le sue prove complete. Ti mando un solo avvio di conferma, poi ti chiedo il congelamento.
- **Se smentisce:** ti porto i numeri e cosa resta da guardare.

Dopo la seduta rimetti `kernel8-r0557-shipped.img` come `kernel8.img`.
