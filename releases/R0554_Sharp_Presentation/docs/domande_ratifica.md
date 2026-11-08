# R0554 — Cosa ratifichi: l'emendamento A4 all'ADR-0058 (uscita 1080p a 50 Hz, ingrandimento senza interpolazione)

**Ratificato il 2026-11-08.** Le tue parole: *«0554 A4: ratifico; R3 a.»*

**Il testo completo** è `docs/adr_0058_a4.md` (revisione 2). **La revisione cieca del Gate 2** è `docs/gate2_blind_review_1.md`.

## Cosa approvi

Approvi una convenzione di presentazione, non la macchina. Il kernel resta lo stesso file; cambia solo il `config.txt` della scheda.

**R1 — L'uscita a 1080p a 50 Hz (D1-A4).**
- `hdmi_mode=31` al posto di `hdmi_mode=19`.
- È documentato da Raspberry Pi: modo 31 = *"1080p | 50Hz"*.
- La TV riceve la sua risoluzione e non ingrandisce più. Restano i 50 Hz, quindi ogni campo PAL si vede una volta, come da R0510.

**R2 — L'ingrandimento senza interpolazione, dichiarato non documentato (D2-A4).**
- `scaling_kernel=8`, la variante C che hai scelto tu.
- Raspberry Pi **non documenta** questa opzione. Lo scrivo nell'ADR e metto una riga nel registro (R-SCALEK-UNSRC).
- Quello che sappiamo è solo quello che hai visto tu: con il tuo firmware, sulla tua TV, l'immagine c'era ed era più nitida.
- Se un firmware futuro la ignorasse o facesse altro, basta togliere quella riga e si torna alla B, che hai visto anche quella.
- **Il costo dichiarato (D3-A4).** Il fattore è 2,11, non intero. Senza interpolazione, su 32 righe Amiga 25 vengono alte 4 righe di schermo e 7 alte 5. Lo stesso succede per le colonne: su 64, 7 sono un po' più larghe. Tu non hai visto difetti.

**R3 — Il controllo del firmware dei core (R-PROBE-FWREV).** È una regola di registro di *SMP Substrate*: "se cambia `config.txt`, si rifà la sonda e si confronta". La sonda guarda il pezzetto di firmware che avvia i core (lo "stub" ARM). Una riga HDMI non dovrebbe toccarlo, ma è una mia deduzione, non una misura. Scegli tu:
- **(a)** rifare la sonda alla prossima seduta: un avvio in più con l'immagine sonda, pochi minuti;
- **(b)** stabilire che una riga sul modo video non tocca quello che la sonda misura.

Consiglio **(a)**: la regola è stata scritta proprio per questo caso, e costa un avvio.

**R4 — La tua prova di oggi vale come lettura sulla scheda (Gate 4).**
- Le righe che hai provato sono esattamente quelle che vanno di serie. Il file di serie cambia solo nei commenti, che il firmware non legge.
- **Un'aggiunta onesta:** a 1080p non abbiamo ancora un log seriale. Alla prossima seduta (quella di R0553) basterà avviare con il nuovo `config.txt` e tenere il log, per avere nel registro:
  - la memoria video concessa;
  - il flip agganciato;
  - nessun avviso.

  Se il log dicesse altro, si torna alla A e la decisione torna a te.

**R5 — Le note sui testi già ratificati (A4.7).** Note datate su:
- ADR-0058: D6.6 e A3.D8, che oggi parlano di 720p;
- ADR-0084: due frasi che nominano il modo a 50 Hz;
- ADR-0074: R-PROBE-FWREV;
- il registro: la riga sulla foto a 720p si chiude; si aprono le tre righe nuove.

Il controllo B12 della verifica completa, che blocca `config.txt` byte per byte, viene aggiornato nel modo previsto: dichiarando la modifica, come hanno fatto R0539, R0549 e R0551 per i loro file.

## Cosa NON cambia

Non cambiano la macchina, il Frozen Reference, l'Oracolo, l'area presentata (672 × 512), la forma dei pixel, il kernel e la regola "nessun filtro" (D5). Anzi, la C toglie un filtro.

## L'opzione facoltativa: altri valori di `scaling_kernel`

Nella cartella di consegna ci sono tre file in più: `config-opz-k0-1080p50.txt`, `config-opz-k3-1080p50.txt` e `config-opz-k6-1080p50.txt`. Le istruzioni sono in fondo a `LEGGIMI-config.txt`.
- Sono come la C, cambia solo il valore.
- Cosa faccia ciascun valore non è documentato. Ci si aspetta che siano tutti più morbidi della C.
- **La prova è facoltativa e non ferma la ratifica.** Se un valore ti piace più della C, me lo dici. Cambia un numero nella stessa riga, e lo correggo prima del Gate 3 o con un'aggiunta piccola.

| kernel | nome log | esito da verificare |
|---|---|---|
| `kernel8-r0551-shipped.img` + `config-opz-k0-1080p50.txt` | `po-opz-k0.log` | più gradevole della C? |
| `kernel8-r0551-shipped.img` + `config-opz-k3-1080p50.txt` | `po-opz-k3.log` | più gradevole della C? |
| `kernel8-r0551-shipped.img` + `config-opz-k6-1080p50.txt` | `po-opz-k6.log` | più gradevole della C? |

## La revisione cieca

**Verdetto: PASS WITH CONDITIONS.** C'era una citazione sbagliata, quella su dove si calcola l'hash dell'Oracolo, e mancavano alcune cose:
- le colonne irregolari;
- R-PROBE-FWREV;
- il fatto che a 1080p non c'è ancora un log;
- alcune note da aggiungere.

Le ho applicate tutte nella revisione 2.

## Se non fai niente

Sulla tua SD resta la C, che hai messo tu, ma il progetto continua a dire 720p. Al prossimo aggiornamento della scheda con i file del progetto tornerebbe la 720p, e l'immagine morbida.

## Raccomandazione

Ratificare, con R3 (a). Prompt pronto:

> R0554 A4: ratifico; R3 a.
