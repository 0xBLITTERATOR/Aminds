# R0547 — domande per Francesco

Parole sue, registrate: "una precisazione su AMiberry la musica finisce contemporanemente a quando la ballerina su sfondo bianco scompare dalla scena e si vedono i titoli di coda su sfondo bianco."

Che cosa ho trovato, in breve: sulla nostra macchina la musica finisce **3,15 secondi prima** della ballerina che scompare (campo 12.612 contro 12.770). Il tuo 3,64 s torna entro l'errore del cronometro a mano. La musica dura sempre 204,3 s (e' pilotata dal timer della CIA, non dal quadro); e' il quadro che da noi dura 3 s di troppo. Con la regola 1 dell'esperimento di R0507 la musica finisce insieme alla pagina bianca. Dettagli in `findings.md`.

Le domande servono solo a misurare meglio; nessuna blocca niente.

1. **Amiberry, con un cronometro piu' preciso.** Puoi registrare lo schermo (o il telefono davanti al monitor, con l'audio) mentre Amiberry fa girare la demo dall'inizio alla fine? Mi servono due istanti, letti sul filmato con il tempo: (a) quando la ballerina scompare e arriva la pagina bianca con i titoli, (b) quando smette l'ultimo suono. Cosi' il distacco si legge a un decimo di secondo invece che a mezzo secondo.
2. **Da dove parte il tuo cronometro?** Hai detto "primo frame dopo la schermata bianca, quando si intravede una mano muoversi". Dai tuoi secondi, il nostro conteggio parte dentro la dissolvenza dal bianco al blu (circa 5 s dall'avvio), non dal primo movimento forte della scena (circa 13 s). Era quello che intendevi, la dissolvenza, oppure un altro momento? Non cambia il distacco, ma mi serve per confrontare i numeri.
3. **Le impostazioni di Amiberry.** Quale velocita' del floppy (100 % o turbo) e quale modo CPU/chipset (cycle-exact oppure no) hai usato nel cronometraggio? La velocita' del floppy sposta la durata del quadro, non della musica.
4. **A500 vero.** Se hai ancora l'Amiga a portata di mano: il distacco tra la fine dell'ultimo suono e la scomparsa della ballerina, anche a occhio in secondi interi. E' il numero che deciderebbe se il comportamento di Amiberry (distacco zero) e' quello della macchina vera.
5. **Il lampeggio della ballerina.** Sulla nostra macchina, nella scena della ballerina su sfondo bianco, ogni 4 campi 2 mostrano la figura e 2 sono neri. Sul vero A500 o su Amiberry la scena lampeggia cosi', o e' fissa? (E' un'altra possibile differenza; non e' stata studiata qui.)
6. **Decisione tua, solo dopo le misure.** Se le risposte 1 e 4 confermano distacco zero fuori dalla nostra macchina, vuoi che R-BL-IDLE (la regola del blitter sui cicli liberi) venga riaperto come correzione del Reference (procedura base piu' patch, ADR-0023 A1)? Non lo propongo adesso.

## Risposte

- 2026-10-31, domanda 4, parole sue: "non ho un A500 vero". La misura su hardware vero deve venire da un'altra fonte, per esempio una registrazione pubblicata di un A500 di serie senza acceleratore (R0507 aveva usato un video con ACA500+, che non è di serie).
- 2026-10-31, un video trovato da lui: https://www.youtube.com/watch?v=89wq5EoXy-0 ("Spaceballs - State of the Art - Amiga Demo (HD 50fps)", canale RetroDemoScene, 2 nov 2014, durata 4:12; la descrizione dice "now in HD 50 fps! (See Below)"; macchina vera o emulatore non ancora letto). Parole sue: "Comunque su quel video l'audio termina a 4.07" e "la ballerina scompare su fondo bianco esattamente a 4minuti e 07 secondi, come da immagine in allegato." (due schermate a 4:07, prima con la ballerina, poi la pagina bianca; tenute fuori da git, `logs/r0547_photos/`). Quindi nel video la musica e la scomparsa della ballerina cadono nello stesso secondo, come su Amiberry.
- 2026-10-31, parole sue: "voglio che aminda abbia questo comportamento che mi sembra verosimile" (il comportamento del video: la musica finisce con la ballerina).
