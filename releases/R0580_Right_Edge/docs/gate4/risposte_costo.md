# R0580 — Gate 4: la risposta di Francesco sul costo (2026-12-05), parola per parola

**Domanda** (AskUserQuestion, posta dopo il controllo `question_check_costo.txt`):

"R0580 fa rallentare Spooky Town nel tratto più pesante (t=305-345): ratio 99, fino a 0,4 s di ritardo, poi recupera da solo. Per circa 45 secondi demo e musica vanno l'1% più lente, con la musica un filo più grave; poi per qualche secondo vanno un po' più veloci per recuperare. Nessun buco nel suono. L'immagine del Pico di R0579, lì, regge a ratio 100. Il tuo obiettivo era "spooky a ratio=100 su ogni frame". Il resto della seduta è a posto: l'Oracolo, il lato destro (le tue risposte) e la regola L. Come procedo?"

**Opzioni proposte:**
- "a: alleggerisco e rifaccio (Recommended)"
- "b: congelo, segnato nel registro"
- "c: fermo R0580 e studio"

Il testo completo delle opzioni è in `domanda_costo.md`.

**Risposta (testo suo, scritto da lui):**

"ok a alleggerisci, se necesasrio utilizza anche le istruzioni evolute di arm64 e/o  l'acceleratore grafico. "

## Cosa ne segue (il coordinatore, non sue parole)

- **Opzione a.** R0580 torna al Gate 3 (Opus) per alleggerire il passo nuovo di Denise sul core 1, il secondo rimedio di RE-L.4.
- **Il comportamento non cambia.** Restano identici l'Oracolo a ε = 0, i golden e tutte le prove. Cambia solo il costo.
- **La seduta nuova.** Tre avvii, H, F e P, con Spooky Town fino a t=365 a menu chiuso su F e su P come riga obbligatoria. Il piano della seduta va rivisto di conseguenza.
- **Le istruzioni avanzate dell'ARM64 (NEON/SIMD).** Sono ammesse "se necessario", per sua parola. Rientrano nel milestone SIMD Paths della Roadmap.
- **L'acceleratore grafico (VideoCore).** È ammesso "se necessario", per sua parola. Usarlo però cambierebbe il confine dell'HAL e l'architettura (Manifest §6.3; ADR-0008). Se si arriva lì, il coordinatore gli porta prima una proposta scritta, con il suo impatto, e non lo usa senza la sua approvazione di quella proposta. Il primo tentativo è sul codice di Denise in C, poi NEON.
