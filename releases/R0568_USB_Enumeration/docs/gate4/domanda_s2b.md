# R0568 after S2b: the question to him (after the question check, `question_check_s2b.txt`)

## The Italian summary above the question

Esito di S2b secondo il lettore: FAIL (T4, T5). Tutte le altre righe passano:
- l'avvio e il core 3 vivo fino alla fine;
- l'hub e i tre dispositivi insieme, nessuno abbandonato;
- i rapporti da tutti e tre: mouse 802, tastiera 138, joystick 14.354 prima dello stacco;
- la demo "sì".

La tastiera, muta in S2, ora manda rapporti: 138, tutti dalla prima interfaccia, che era attiva anche in S2. La terza, quella attivata dall'A2, resta a zero. Il log non dice se la differenza venga dall'A2 o dalla tastiera accesa e associata.

Perché T4 e T5 falliscono: lo stesso joystick si è presentato con due identità.
- All'accensione era il 0079:181C di S2. Mentre aspettava la risposta alla richiesta del suo descrittore si è staccato da solo, come H32 prevedeva. Non è però tornato come H32 prevedeva, cioè con la richiesta saltata. È tornato come 0738:2217, gli è stato chiesto il descrittore e ha risposto. H32 quindi non è né confermata né smentita. Con questa identità ha mandato rapporti fino allo stacco, a 119 s.
- Riattaccato nella presa blu in basso, a 140 s, è tornato 0079:181C. Il descrittore non gli è stato chiesto, perché la regola 2 lo salta, ed è rimasto 0079:181C. Ha mandato rapporti.

La specifica ratificata chiama "joystick" il 0079:181C, se c'è. T4 cerca quindi lo stacco del 0079:181C, ma quello che si è staccato era il 0738:2217. Lo stacco e il riattacco ci sono stati, e la macchina li ha gestiti. La tabella degli esiti decisa prima della seduta non ha una riga per questo caso. Il piano dice solo che, per ogni avvio valido, l'avvio non si ripete e io ti propongo la correzione con la sua seduta.

Che sia la nostra richiesta a far cambiare identità al joystick è una deduzione, non un fatto osservato. Quale identità e quale formato di rapporto leggerà l'Amiga riguarda P5 (mouse e joystick), che può confluire in P4 per tua decisione al Gate 0 di P4.

## The question

"Come chiudiamo S2b?"

- **"a: correggo la regola e rileggo lo stesso log (Recommended)"**: "Un emendamento della specifica: il joystick è il dispositivo che hai staccato, cioè quello con lo stacco dopo i 20 secondi, qualunque identità abbia. T5 accetta al riattacco anche un'identità diversa (oggi chiede lo stesso VID:PID). Cambia anche il lettore (read_s2.py), con i suoi casi di prova. Poi revisione alla cieca, la tua ratifica e la rilettura dello stesso log, senza un'altra seduta. È una regola cambiata dopo aver visto l'esito. Le due identità si studiano in P5. Costo: un passaggio di carta e una modifica al lettore, nessun avvio."
- **"b: prima indago le due identità"**: "Un'indagine sulle fonti per capire se il cambio d'identità lo provoca la nostra richiesta del descrittore, prima di decidere come chiudere. R0568 resta ferma fino all'indagine."
- **"c: un'altra seduta"**: "Una seduta S2c che non chiede mai il descrittore al joystick, per vederlo con una sola identità. Costo: un avvio in più, contro la regola di ridurre i run sulla scheda. Prima servono un emendamento della specifica, con la revisione alla cieca e la tua ratifica, e la modifica al codice (oggi la richiesta si salta solo per un'identità già staccata in quell'avvio)."
