# Seduta R0555 (Gate 4): foglio di lavoro

**Le immagini sono pronte** in `/home/francesco/aminds-target-images/`. Prima di copiare un kernel come `kernel8.img`, controlla le somme con `sha256sum -c SHA256SUMS`.

Sono state costruite da un clone pulito del commit `3ceb4efd`, quello che ha passato il verify (`r0555_images.txt`, `build_r0555_images.sh`). Tutti i controlli dell'immagine passano. La seduta copre anche le righe 2-6 di R0556, che con «b niente» erano state rinviate a questa seduta.

**Prima di iniziare, sulla SD:**
- `config.txt`: quello di serie (1080p50). Non cambia niente.
- Il firmware: `fw-2026-10-06/`, senza nessun `armstub*.bin`.
- I dischi in `/aminds/disks/`: **copie**, come sempre.
- Fai un avvio a freddo per ogni riga.

| # | kernel (copialo come `kernel8.img`) | disco | nome log (in `logs/`) | esito da verificare |
|---|---|---|---|---|
| 1 | `kernel8-r0555-f-spooky.img` | `spooky_town_fixed.adf` | `r0555_f_spooky.log` | **L'obiettivo.** Dall'accensione alla **fine della demo** (lasciala andare fino a circa **t=380**).<br>**Le tue orecchie:** il suono rallenta da qualche parte? Senti crepitii? Dimmi dove.<br>**I tuoi occhi:** tutto come con R0556.<br>I rettangoli neri nei titoli di coda e i buchi nelle colonne di teschi **ci saranno ancora**: li corregge R0557, non questa release. |
| 2 | `kernel8-r0555-kallp-spooky.img` | `spooky_town_fixed.adf` | `r0555_kallp_spooky.log` | Non guardare niente: fino a circa **t=380**. È lo strumento che misura il tempo di ogni core, e lo richiede l'ADR che hai ratificato (D8.3 (a)). |
| 3 | `kernel8-r0555-f-sota.img` | `State of the Art (Spaceballs).adf` | `r0555_f_sota.log` | fino a **t=260**: immagine e suono come al solito |
| 4 | `kernel8-r0555-f-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0555_f_capricorn.log` | fino a **t=250**: come la 3. In più, **vedi scatti** nello scorrimento? (R-PRES-F13, la differenza che hai accettato) |
| 5 | `kernel8-r0555-f-wb13.img` | `Wb13_1.adf` | `r0555_f_wb13.log` | fino a **t=200**, come la 3 |
| | **qui scrivi le tue risposte (sotto)** | | | |
| 6 | `kernel8-r0555-h-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0555_h_capricorn.log` | non guardare niente: fino a **t=205**, con almeno 4.700 righe `[BH]` |
| 7 | `kernel8-r0555-h-wb13.img` | `Wb13_1.adf` | `r0555_h_wb13.log` | fino a 3.100 righe `[BH]` oppure **t=205** |

**Le righe 1 e 3-5 sono le importanti.** Le righe 2, 6 e 7 non chiedono di guardare niente: le leggo io dalla cattura.

## Cosa ferma la seduta (non ripetere: mandami la cattura così com'è)

- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`.

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata) si ripete **una volta**; il secondo non valido è uno stop.

Su *Spooky Town* un rallentamento **non ferma** la seduta. Lo misuro e ti dico dove è successo.

## Le tue risposte (dopo la riga 5), con parole tue

1. *Spooky Town*: il suono rallenta o crepita da qualche parte? Dove?
2. *Spooky Town*: le immagini sono come con R0556?
3. *State of the Art*, *Capricorn One*, *Workbench 1.3*: immagine e suono come al solito?
4. *Capricorn One*: vedi scatti?

Se le tue parole non rientrano in un punto, ti chiedo quale intendi. Non le interpreto.

## Come lo leggo (scritto prima della seduta)

- **Riga 1, il tuo obiettivo** («ok l'obiettivo è spooky a ratio=100 su ogni frame»). Vale la regola L, che hai approvato con «L sì»:
  - in **ogni** finestra di 5 s, dall'accensione alla fine della demo, `aw: late=0`, `ratio=100` e `throttled=0x00000000`;
  - in più, nessun rallentamento e nessun crepitio per il tuo orecchio (risposta 1).

  Il riferimento è la seduta di R0556: 45 finestre su 76 sbagliate e 9.892 campi in ritardo.
  - **Se la regola vale, R-SPEED-SPOOKY si chiude.**
  - Se non vale, ti dico in quali finestre e quanto è mancato, con la spiegazione della riga 2, e la decisione su come procedere è tua.
- **Riga 2, misura dei core:** la regola (a) dell'ADR (D8.3), letta con `k_allp_rule.py`. In ogni finestra valida devono valere `T_P <= 96.450`, `W_P = 0` e `D_1 <= 96.450`. Ti riporto il risultato. Non giudica al posto della riga 1: se le due letture non concordano, te lo dico.
- **Righe 1-5, le righe di stato:**
  - nessun `FATAL`/`WARNING`, e `throttled=0`;
  - `fmis`, `late` (del flip), `early`, `mix`, `fskip`, `fancbad` e `fstall` a 0;
  - `fqw = 0` (D10.3);
  - `ratio` a 100 dopo t=30 sui tre titoli di accettazione.

  Su *Capricorn One* `cdrop` e `frep` possono essere un po' più alti di prima (R-PRES-F13): li registro e decide il tuo occhio (risposta 4).
- **Righe 3-5:** sul PC l'immagine e il suono dei tre titoli sono uguali bit per bit a quelli di prima (le righe F uguali a `golden/`). Quindi «come al solito» è l'esito atteso. Questo chiude anche le righe 2-4 di R0556 (R0556-BOARD).
- **Righe 6-7, l'Oracolo sulla scheda:** `tools/board_compare_exit.sh` con gli strumenti di `build-r0555-cmp`, costruiti dallo stesso commit delle immagini. L'hash di ogni campo della scheda deve essere uguale a quello del PC. Questo chiude anche le righe 5-6 di R0556.
