# Eon su scheda, primo avvio: foglio di lavoro

Scritto il 2026-11-16, prima della seduta. È il primo avvio di *Eon* (The Black Lotus) sulla scheda.

## L'immagine

- **File:** `/home/francesco/aminds-target-images/kernel8-eon-f.img`, sha256 `bba4d0c7a7c67cbea64d5ac2205dab525e2ec44061bae02ec14f23f45492e0ed`. Controllala con `sha256sum -c SHA256SUMS`.
- **Da dove viene:** il commit del congelamento di R0559 + R0562 A (`9af6a64e`). Il suo codice è identico alla pila verificata `7e126b13`: 33.548 PASS, Oracolo esatto sui quattro titoli.
- **Configurazione:** quella di serie (core, flip sul core 2, taglio). Disco di avvio: `Eon (The Black Lotus) A.adf`.
- **Controllo dell'immagine:** 41 PASS.
- **Sul PC:** *Eon* arriva fino alla fine con il cambio disco, e l'Oracolo passa su immagini e audio per 17.000 fotogrammi (`findings.md`, `evidence/e5_oracle.txt`, ripetuto sulla macchina nuova in `evidence/e7_oracle_9af6a64e.txt`).

## Prima di iniziare, sulla SD

1. **Copia i due dischi** in `/aminds/disks/`, **prima A e poi B**. Sono copie, non gli originali.
   - Il cambio disco passa all'ADF successivo **nell'ordine della cartella**, senza ordinamento alfabetico. I file `._…` del Mac vengono saltati.
2. **All'avvio guarda l'elenco** `[R0463] storage: entry …` sull'UART. Tra le righe senza `._`, `Eon (The Black Lotus) B.adf` deve venire **subito dopo** `Eon (The Black Lotus) A.adf`.
   - Se non è così, fermati e dimmelo: il cambio andrebbe sul disco sbagliato.
   - Il disco sbagliato non rovina niente, la demo lo rifiuta, ma la prova sarebbe da rifare.
3. **Il resto come sempre:** `config.txt` di serie, firmware `fw-2026-10-06/`, avvio a freddo, log nuovo, UART attaccato prima di accendere, **tastiera USB attaccata**.

## L'avvio

| kernel (copialo come `kernel8.img`) | nome log (in `logs/`) | esito da verificare |
|---|---|---|
| `kernel8-eon-f.img` | `eon_f.log` | **Parte 1 (disco A, circa 2,5 minuti):** guarda e ascolta. Quando appare un'icona di dischetto con un «2» rosso, premi **una volta** Ctrl + Amiga sinistro + Alt sinistro. **Parte 2 (disco B, circa 3 minuti):** la demo riprende da sola fino al titolo finale «EON». Dimmi cosa vedi e senti: rallentamenti, crepitii, immagini rotte, e più o meno a che `t`. |

**Il gesto:**
- **Non premerlo prima** che appaia l'icona: mentre legge A, la demo non si accorge del cambio.
- **Dopo il gesto** il disco nuovo entra dopo 2 s. Un secondo gesto entro quei 2 s viene rifiutato.
- **Se dopo circa 10 s** l'icona è ancora lì, puoi premerlo una seconda volta; annotami il `t`.

## Cosa ferma la seduta

Mandami la cattura così com'è, senza ripetere, se succede una di queste cose:
- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`.

Un avvio non valido (disco sbagliato nell'ordine, taglio di corrente, cattura troncata) si ripete una volta.

## Come leggo la cattura

- **Il banner** deve dire `eon-f` e `disk=Eon (The Black Lotus) A.adf`.
- **Il cambio disco** deve comparire nella cattura (eject, insert di B), e dopo devono esserci letture del disco B.
- **Le righe di stato:** `ratio`, `lead_min_us`, `late`, `throttled` per finestra, con il lettore della regola L di R0558. Per *Eon* è una prima lettura, che **non decide da sola**: le finestre con il cambio sono dichiarate non confrontabili. Decidono **i tuoi occhi e le tue orecchie**.
- **Dopo la seduta** ti mando una tabella per finestra e quello che resta da decidere.

Dopo la seduta rimetti come `kernel8.img` l'immagine di serie che ti indico.
