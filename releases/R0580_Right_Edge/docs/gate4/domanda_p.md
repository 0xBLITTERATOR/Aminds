# R0580 — Gate 4: la domanda sull'avvio 3 (versione finale, 2026-12-05)

Corregge la bozza `domanda_p.txt` secondo il controllo indipendente `question_check_p.txt` (28 affermazioni: 18 vere, 3 FALSE, 7 imprecise; 8 omissioni). Tutto applicato.

**Le tre false:**
- Dopo R0565 il tratto pesante è stato letto di nuovo:
  - le immagini USB di R0568 sono passate a ratio 100, con il ritardo peggiore a −2,2 ms;
  - le immagini di prova R0573/R0574 sono lente di proposito, quindi non contano.
- "Se l'immagine di oggi non rallenta, è R0580" non segue: l'immagine di oggi è USB, mentre quella che ha rallentato è del Pico.

**Le imprecise:**
- La regola L su P è letta fino alla fine della cattura.
- R-SPEED-SPOOKY è chiusa dal 2026-11-16.
- L'immagine F è stata letta fino a t=260.
- Il candidato per l'USB è fra R0569 e R0579, e include R0579 stessa.
- Leggere più a lungo l'avvio F ufficiale può trasformarlo in STOP.
- Un avvio dura circa 9 minuti, non 7.
- La lettura della base prevista dalla specifica per P è kernel8-r0575-shipped.

**Le omissioni:**
- La ripetizione dell'avvio F era già partita. Francesco l'ha fermata su mia richiesta: `r0580_s1_f2.log`, fino a t=125, non conta come ripetizione.
- kernel8-r0579-p, l'immagine Pico di R0579 tenuta e mai avviata, è l'unica che separa R0580 dalle release prima sullo stesso tipo di immagine.
- I lettori non leggono gli avvii in più: serve una lettura diagnostica scritta prima della cattura.
- RE-L.4 prevedeva questo rischio.
- La tabella degli esiti.
- Il verdetto di P non fa parte del verdetto F (specifica 9.1, riga 6P).

La raccomandazione cambia: non si allunga più l'avvio F ufficiale, e si aggiungono due avvii separati.

---

## Contesto

- **Avvio 1 (H):** PASSA. Gli hash della scheda sono uguali al PC in tutti i 12.800 campi.
- **Avvio 2 (F):** NON VALE, va ripetuto. La ripetizione che avevi cominciato l'ho fermata io: non conta.
- **Avvio 3 (P):** STOP. Fino a t=300 tutto bene, quindi la parte chiesta dal foglio è passata. Da t=305 a t=345 Spooky Town va un po' più lento del tempo vero: ratio 99, ritardo fino a 0,27 s. Poi recupera da solo.

Quel tratto è il più pesante della demo. Le ultime immagini che lo hanno passato sono quelle USB di R0568, a ratio 100. Da R0569 in poi nessuna immagine, né USB né del Pico, lo ha più letto. La specifica (RE-L.4) prevedeva questo rischio, perché R0580 aumenta il lavoro di Denise.

Per la specifica, l'avvio 3 non fa parte del verdetto di R0580: chiude o no R-PA-PICO-LAG. Ma ogni fallimento torna a te prima di qualsiasi rimedio.

## Domanda

"R0580: l'avvio 3 (Pico) rallenta un po' da t=305 a t=345, il tratto più pesante di Spooky Town, che nessuna immagine dopo R0568 ha più letto. Non so se è colpa di R0580. Come procedo?"

**Opzioni:**

- **"a: Pico di R0579 + F lungo (Recommended)":** "Ripeti l'avvio 2 come scritto. Poi due avvii in più, circa 9 minuti ciascuno, tutti e due con Spooky Town fino a t=365 e il menu chiuso:
  - kernel8-r0579-p, l'immagine del Pico di R0579, mai avviata, con il Pico collegato. Se rallenta anche lei, la colpa non è di R0580.
  - kernel8-r0580-f, l'immagine che diventerebbe di serie. Dice se rallenta anche lei.

  Li leggo con una lettura scritta prima della cattura, e ti porto il risultato prima di qualsiasi rimedio."
- **"b: solo il Pico di R0579":** "Come a, ma senza l'avvio F lungo: un avvio in più invece di due. Non sapremo se l'immagine di serie rallenta in quel tratto."
- **"c: nessuna lettura in più":** "Ripeti l'avvio 2 come scritto. L'avvio 3 resta STOP, R-PA-PICO-LAG resta aperta, e il tratto pesante si studia in un'altra release."
