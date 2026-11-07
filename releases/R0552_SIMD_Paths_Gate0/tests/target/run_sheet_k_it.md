# R0552 — Foglio della seduta K: Spooky Town, quale core arriva tardi

**Cosa misura.** È l'immagine "tagliola" di R0542, uguale a quella, ma con il disco di *Spooky Town*. Dice, finestra per finestra, quanti cicli per riga usa core 0, cioè il processo bus, e quanti ne usa core 1, cioè Denise. Lo schermo **non serve guardarlo**.

**Attenzione:** questa immagine fa metà dei campi senza il secondo core, apposta per avere un confronto. Va quindi più lenta dell'immagine normale, e la musica sarà peggio che in S1. **È previsto, non è un difetto.**

| kernel | nome log | esito da verificare |
|---|---|---|
| `kernel8-r0552-k-spooky.img` (sha256 `cd1a624f…`): **K1**, obbligatorio | `logs/r0552_k1_spooky.log` | il banner dice `spooky-k` con `cores-k=on` e `disk=spooky_town_fixed.adf`; la demo arriva almeno a **t=380**; nessuna scritta `FATAL`; nessun blocco. Musica peggiore che in S1: prevista, non è un difetto. Lo schermo non serve guardarlo |
| lo stesso: **K2**, facoltativo (ripetizione) | `logs/r0552_k2_spooky.log` | come K1 |

Disco: una **copia** di `spooky_town_fixed.adf` in `/aminds/disks/`; un avvio a freddo per ogni boot.

**Le solite regole:**
- firmware `fw-2026-10-06/`, `config.txt` da `main`, nessun `armstub*.bin`;
- dischi sempre **copie**;
- un avvio a freddo per ogni boot.

Il banner deve dire `spooky-k` con `cores-k=on` e `disk=spooky_town_fixed.adf`.

**Dopo, le tue parole** (un blocco solo):
1. Il firmware è lo stesso del 6 ottobre?
2. Hai visto qualcosa di strano, per esempio una scritta FATAL o un blocco?
3. Hai fatto K2?

**Come lo leggo.** Con `releases/R0552_SIMD_Paths_Gate0/tests/host/k_spooky_reading.py`. La regola di lettura è scritta prima della seduta (`docs/gate0_research.md` §5), e qui si registra soltanto, non si giudica:
- **finestra valida:** la macchina è in ritardo per tutta la finestra (`late` = `fields`), `throttled` = 0, e ci sono almeno 80 intervalli per ogni classe;
- **per ogni finestra valida:**
  - i cicli di core 0 per riga, con e senza le attese di Denise;
  - i cicli di lavoro di core 1 per riga;
  - il confronto con 96.450, il tempo reale di una riga.
