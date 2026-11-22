R0565 - PIANO MINIMO DELLA SEDUTA SULLA SCHEDA (proposta di Gate 0; le immagini si costruiscono al Gate 4)

Regola permanente (sua, 2026-11-21): "dobbiamo ridurre al minimo e all'essenziale i run sulla board".
Restano solo le righe che il PC non puo' decidere. Kernel e sha256 si scrivono al Gate 4; qui la forma.

| kernel | nome log | esito da verificare |
|---|---|---|
| kernel8-r0565-f-spooky.img (l'immagine F, Spooky Town nel drive) | r0565_f_spooky.log | Regola L: lead_min_us >= -5000 in OGNI finestra (rule_l_reader.py sulla cattura); throttled 0; picture e suono come al solito, nessun crepitio. Obbligatoria: la funzione per colour clock cambia forma (D; e am_memory_read16/write16 per C e G), check_cck_structure.sh dara' DIFFERS (D-A3.8). |
| kernel8-r0565-shipped.img (Workbench 1.3) | r0565_wb13.log | Oracolo sulla scheda: PASS (board_compare); con G ogni campo dopo l'avvio del Kickstart dura 313 righe (49,92 Hz): immagine stabile, nessun tremolio o salto, suono continuo. |
| kernel8-r0565-shipped.img (Shinobi nel drive) | r0565_shinobi.log | Con la TASTIERA vera: premere un tasto qualsiasi dopo il titolo - il gioco NON deve bloccarsi (B). Con il JOYSTICK vero (porta 2): fuoco al titolo, "MISSION ONE", il ninja si muove a destra e a sinistra, il tempo scende (E, G; e R-DM-JOY: il joystick mai provato con il firmware RP2040). |

Non sono righe (si possono decidere sul PC):
- Pang (A), Toki (C), Lionheart (D), Last Ninja 3 (F): dopo il PASS dell'Oracolo su Workbench la
  macchina sulla scheda e' quella del PC; nessuno dei quattro usa un percorso d'ingresso o di
  visualizzazione che la scheda non abbia gia' mostrato (il cambio disco di Last Ninja 3 passa dal menu
  F12, gia' provato con Eon a R0564).
- Double Dragon: stessa correzione B di Shinobi, stesso percorso tastiera; Shinobi la copre.
Se vuole una sola riga di gioco in piu' "per vedere", la proposta e' Pang (il primo gioco della
cartella che oggi non parte): opzionale, domanda Q9.
