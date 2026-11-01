# R0549, la seduta sulla scheda: il blitter che lascia libero il bus (circa 30 minuti, quando vuoi)

Scritto il 2026-11-01.

**Che cos'è.** È la prova sulla scheda della correzione che hai deciso il 1° novembre: «R0549: D1 a, D2 sì, D3 a, D4 sì, D5 sì, D6 sì». Quando il blitter ha un ciclo in cui non sposta niente, quel ciclo resta libero per il 68000. È quello che fa l'A500 del video `6LQZejQ3t54`.

Sul PC la correzione è già provata:
- i test sono verdi e l'Oracolo dà ε = 0 sui tre titoli;
- su *State of the Art* la musica finisce insieme alla ballerina (2 quadri di distanza invece di 158) e i fantasmi delle mani nella scena iniziale non ci sono più.

Adesso tocca alla scheda vera.

**La seduta è tua e solo tua.** Io non la faccio e non la simulo. Se qualcosa si ferma come descritto sotto, non ripetere l'avvio: mandami la cattura così com'è.

**Firmware e scheda:** come nella seduta (b2) del 31 ottobre: `start4.elf` del 6 ottobre, lo stesso `config.txt`, nessun `armstub*.bin`. I dischi in `/aminds/disks/` sono **copie**, come sempre.

---

## I kernel

Li ho costruiti io dal commit `e02efdef23facaa0cfd8df75c1a41d91e868c289` del ramo `r0549-gate0`, da un clone pulito, con lo script `releases/R0549_Blitter_Idle_Correction/tests/target/build_r0549_images.sh`, che ha superato tutti i suoi controlli. **Li metto in `/home/francesco/aminds-target-images/` solo dopo la revisione indipendente (Gate 2)**. *(Aggiornamento 2026-11-01: sono stati messi lì il 2026-11-01, con gli stessi byte e `SHA256SUMS` verificato, dopo la revisione cieca del Gate 2 e le tue risposte "R0549: B2 i; B3 sì; B4 ristretta; C5 sì"; il kernel di R0546 è stato tolto.)* Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS` in quella cartella.

**Come si riconoscono dal banner,** cioè dalla prima riga della cattura:
- **F**: `r0549-bench-f`. È l'immagine che si spedisce, con il flip sul core libero e il taglio accesi.
- **H**: `r0549-bench-h` e ` board-hash=on id=e02efdef23fa…`. È l'Oracolo sulla scheda.

| avvio | kernel (da copiare come `kernel8.img`) | sha256 (inizio) | titolo | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|
| **1** | `kernel8-r0549-c1-f-sota.img` | `6e72a8e057b6fe4e…` | State of the Art | `State of the Art (Spaceballs).adf` | `r0549_c1_f_sota.log` | **`t=260`** |
| **2** | `kernel8-r0549-c2-f-capricorn.img` | `4af860599148e71c…` | Capricorn One | `Capricorn One (Cydonia).adf` | `r0549_c2_f_capricorn.log` | **`t=250`** |
| **3** | `kernel8-r0549-c3-f-wb13.img` | `91ed17f49559bab3…` | Workbench 1.3 | `Wb13_1.adf` | `r0549_c3_f_wb13.log` | **`t=200`** (dopo il test di scrittura) |
| | **qui scrivi le tue risposte (sotto) prima di andare avanti** | | | | | |
| **4** | `kernel8-r0549-c4-h-capricorn.img` | `ef7844570c872868…` | Capricorn One | `Capricorn One (Cydonia).adf` | `r0549_c4_h_capricorn.log` | **3.100 righe `[BH]`** (o `t=205`) |
| **5** | `kernel8-r0549-c5-h-wb13.img` | `56f1872dbb5e23f9…` | Workbench 1.3 | `Wb13_1.adf` | `r0549_c5_h_wb13.log` | **3.100 righe `[BH]`** (o `t=205`) |

Gli sha256 completi sono in `SHA256SUMS` accanto ai kernel e in `releases/R0549_Blitter_Idle_Correction/tests/target/r0549_images.txt`.

---

## Che cosa guardare

**Avvio 1, *State of the Art*:**
1. **La scena delle mani**, nei primi 15–20 secondi dopo che lo schermo bianco si rompe. Ci sono ancora i contorni "fantasma" delle mani fermi sulla destra, o no? Con la correzione non dovrebbero esserci, come nel video dell'A500.
2. **Il finale.** La musica finisce insieme alla ballerina che scompare su fondo bianco? Con la correzione la pagina finale arriva circa 4 secondi prima di prima, insieme alla fine della musica.
3. **Facoltativo, con un cronometro:** i secondi in cui compaiono «FUNNY NICE CODE» e «VERY KRAZY MUSIC». Nei due video passano 30 s; sul PC con la correzione 31 s.
4. **Il resto come al solito:** il tearing (sparito nella seduta b2), scatti o lampi, l'immagine in ritardo.

**Avvio 2, *Capricorn One*:**
- Deve sembrare quello di sempre. Dalla prima scena rossa in poi tutto arriva 1,5 secondi prima, ma senza cronometro non si vede.
- **La lineetta accanto al nastro resta:** è l'altro difetto (R-CAPRI-LINE), non toccato da questa release.
- Tearing, scatti, ritardo: come al solito?

**Avvio 3, *Workbench 1.3*:**
- **La memoria libera nella barra del titolo** dovrebbe leggere **887200** (prima era 887144). La differenza è un messaggio di Intuition da 56 byte che con la correzione non serve più. Dimmi il numero che vedi.
- **Il test di scrittura**, come al solito.

**Avvii 4 e 5 (H):** non devi guardare niente. Servono a confrontare la scheda con il PC, riga per riga. Lasciali andare fino a 3.100 righe `[BH]` oppure fino a `t=205`.

**Che cosa ferma la seduta** (non ripetere, mandami la cattura):
- un blocco o una riga `FATAL`;
- `throttled` diverso da `0x00000000`;
- un'immagine o un suono molto diversi dal solito, in modo nuovo.

---

## Le tue risposte (dopo l'avvio 3)

Rispondi con parole tue. Questi sono i punti che leggerò:
- *State of the Art*: fantasmi delle mani **sì/no**; la musica finisce con la ballerina **sì/no** (e, se vuoi, i due istanti delle scritte); il tearing, con la tua parola.
- *Capricorn One*: immagine e suono come al solito **sì/no**; il tearing.
- *Workbench 1.3*: il numero della memoria libera; il test di scrittura riuscito **sì/no**.
- Per tutti: scatti o lampi **sì/no**; immagine in ritardo **sì/no**; firmware ancora quello del 6 ottobre **sì/no**.
