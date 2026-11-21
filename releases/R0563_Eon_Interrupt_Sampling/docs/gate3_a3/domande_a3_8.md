R0563 - Domande per Francesco sull'addendum D-A3.8 (ADR-0023 A3) e sull'avvio di ricerca V2a
============================================================================================

Data: 2026-11-21. Testo dell'addendum: adr0023_a3_addendum_d_a3_8.md. Foglio dell'avvio: run_sheet_v2a.md.
In breve: la seduta di oggi ha letto la regola L fallire su Spooky Town a t = 10 (-39.498 us) e t = 120 (-10.525 us) con A3. L'indagine
dice che la macchina emulata fa lo stesso lavoro, ma il core 0 e' circa l'1,5 % piu' lento: la causa piu' probabile (fiducia media) e' la
forma che il compilatore da' alla funzione del colour clock da quando A2 ha diviso derive_ipl in due. L'immagine di ricerca V2a rimette
derive_ipl com'era in main; tutto il resto e' A3. Sul PC la sua uscita e' identica ad A3 e la funzione del colour clock ha di nuovo la
struttura dell'immagine di serie. E' un'immagine di RICERCA (Roadmap §6): non cambia nessun testo ratificato e si puo' buttare.

Q1. Se l'avvio x1 CONFERMA (regola L in ogni finestra, t = 10 sopra -5.000 us), ratifichi D-A3.8?
    (a) Si': derive_ipl nella macchina nuova resta il testo di main, la derivazione a 14 bit scritta due volte e dichiarata (§7.2),
        tenuta uguale da check_ipl_text.sh, e il controllo strutturale entra in verify. Il codice della release e' quello dell'immagine
        provata, byte per byte: al congelamento non serve un altro avvio. (Raccomandata)
    (b) No: A3 resta com'e' e si decide su t = 10 e t = 120 in altro modo (accettare la lettura, oppure tenere R0563 finche' il core 0
        non ha margine: R-CLEAN-CORE2, R0561).

Q2. Il controllo strutturale in verify: contro che cosa?
    (a) Contro l'immagine di serie ricostruita dal suo commit (un clone pulito di main), come fa build_r0563_v2a_image.sh: si sposta da
        sola quando cambia l'immagine di serie, per commit. (Raccomandata)
    (b) Contro un'impronta fissata nel repository (lo sha256 della sequenza mascherata): piu' veloce, ma va aggiornata a mano a ogni
        congelamento.

Q3. Se l'avvio CONFUTA (t = 10 sotto -20.000 us), il costo sta nel ciclo dei passi (il poll e i timbri di A3), che nessun cambio di
    rappresentazione toglie. Che cosa preferisci?
    (a) R0563 torna al Gate 1 sul costo del ciclo dei passi; l'addendum D-A3.8 viene ritirato. (Raccomandata, ma la scelta e' tua)
    (b) Accettare le letture di t = 10 e t = 120 per la correzione di Eon.
    (c) Tenere R0563 ferma finche' il core 0 non ha margine (R-CLEAN-CORE2, R0561).

Q4. Se la lettura e' NEL MEZZO (t = 10 tra -20.000 e -5.000 us, oppure t = 10 ok ma un'altra finestra sotto -5.000), inconcludente:
    (a) un avvio di controllo V0r (main con la sola divisione di derive_ipl, nient'altro di R0563): se e' in ritardo, la causa e' la
        forma della funzione, senza altro in mezzo. (Raccomandata)
    (b) un'immagine che stampa i contatori della cache istruzioni (L1I), una per main e una per V2a.
