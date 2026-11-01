# R0549: le domande a Francesco per la ratifica

L'emendamento A3 all'ADR-0036 e la correzione del Frozen Reference partono solo con le tue risposte. Le domande sono in ordine di importanza. Per ognuna trovi la mia raccomandazione e il motivo.

## D1. La regola vale anche con la priorità del blitter attiva (BLTPRI = 1)?

*State of the Art* fa i suoi riempimenti con BLTPRI = 1. Se la regola vale solo con BLTPRI = 0, su *State of the Art* non cambia niente.

Il manuale (node002F) dice che BLTPRI impedisce al processore di "rubare qualsiasi ciclo di bus mentre la DMA del blitter è attiva". Ci sono due letture:

- **(a)** "Rubare" vuol dire prendere un ciclo che il blitter **userebbe**. Un ciclo vuoto del blitter non lo usa nessuno, quindi il processore lo prende senza rubarlo. Questa lettura è coerente con il segnale che BLTPRI disattiva, il piedino d'ingresso "Blitter slowdown" di Agnus, e con il senso in cui il manuale usa "steal" in node0005.
- **(b)** "Qualsiasi ciclo" vuol dire tutti, anche quelli vuoti. È la lettura che abbiamo ratificato il 2 settembre.

Rispondere (a) significa decidere che il manuale non dice di chi sono i cicli vuoti. In quel caso decide l'osservazione sull'A500 vero.

- **Raccomandazione: (a).** È l'unica che rende la regola efficace su *State of the Art*, ed è compatibile con il testo. Sappi però che è un'interpretazione, non una frase del manuale.

## D2. Ammetti il video 6LQZejQ3t54 come prova su hardware originale?

L'ammissione del 10 settembre riguarda il software di sistema Commodore. *State of the Art* non lo è. Per la regola del blitter "nasty" (A2, 23 settembre) avevi ammesso la stessa demo confermando di persona sul tuo A500. *(Correzione dopo la revisione cieca del Gate 2, 2026-11-01, punto B4: questa frase non è sostenuta dal registro. La ratifica di A2 dice "confermo che su Amiga 500 i buchi non ci sono e si sente tutto alla perfezione"; ma il 1° ottobre (R0507) hai scritto "Non ho un A500 reale" e il 31 ottobre "non ho un A500 vero". Il registro non dice su quale macchina fu fatta quella conferma. La frase resta qui com'era, corretta e non riscritta.)*

Ti chiedo di ammettere questo video nello stesso modo, solo per quello che si vede: niente fantasmi delle mani, e la musica che finisce con la ballerina. I 30 secondi tra le due scritte restano un indizio, non una prova, perché sono una misura di tempo.

C'è anche una prova contraria. Il video di ottobre con l'ACA500+ era stato letto come "la musica finisce qualche attimo prima della pagina finale". Se riesci a riguardarlo (i fantasmi delle mani nei primi 15–20 secondi, e la fine della musica), la contraddizione si chiude. Altrimenti resta registrata.

- **Raccomandazione: sì, ammettilo.** Se puoi, riguarda anche il video con l'ACA500+.

## D3. Il passo D delle linee resta "occupato" anche quando il punto non viene disegnato?

Nell'esperimento di R0507, quando il blitter traccia una linea, il ciclo di scrittura di ogni punto tiene il bus anche se il punto non viene disegnato (modo SING). Nessuna fonte lo dice. WinUAE dice "uguale in modo blocco e in modo linea", cioè senza eccezioni.

- **(a)** Tenere l'eccezione, come nell'esperimento: è la versione misurata su tutti e tre i titoli.
- **(b)** Toglierla: è più semplice, ma non è ancora misurata.

- **Raccomandazione: (a).** È la versione di cui conosciamo gli effetti. Diventa la convenzione C-BL24, con il suo trigger.

## D4. In che ordine: R0549 prima di R0548 e della chiusura della milestone?

- R0548 (il livello 2 del blocco del disco) tocca solo la parte Raspberry. Non condivide file con R0549.
- La chiusura di *Components on Cores* va scritta dopo, perché R0549 cambia il Reference e tutte le misure di riferimento al banco. La chiusura dirà che l'accettazione (seduta b2) è stata letta sul Reference di prima, e che l'Oracolo è stato riconfermato su quello nuovo.

- **Raccomandazione: R0549, poi R0548, poi la chiusura.** È la tua priorità ("io vorrei dare priorità al riatdo su state of art ed alla lineetta su capricorn").

## D5. Accetti gli effetti sugli altri due titoli?

- ***Capricorn One*:** dalla prima scena rossa in poi tutto arriva 1,5 secondi prima. Le immagini sono le stesse e la lineetta resta, perché è un altro difetto.
- ***Workbench 1.3*:** nella barra del titolo la memoria libera passa da "887144" a "887200" (56 byte). La causa non è ancora cercata. Probabilmente il numero viene letto in un momento leggermente diverso dell'avvio, quando una piccola allocazione è ancora presente oppure è già stata liberata.

Nessuna prova esterna dice quale versione è giusta per questi due titoli: sono conseguenze della regola. Se vuoi, al Gate 3 trovo la causa dei 56 byte prima del congelamento.

- **Raccomandazione:** accetta, e fai cercare la causa dei 56 byte al Gate 3.

## D6. La revisione indipendente al Gate 2 la faccio su Opus?

Per regola il Gate 2 resterebbe su Sonnet, perché non c'è architettura nuova. Però A3 riapre una lettura del manuale che avevi già ratificato. R0530 e R0531 hanno avuto una revisione cieca su Opus.

- **Raccomandazione: sì**, revisione cieca su Opus. La registro come deviazione motivata.

---

Per rispondere bastano poche parole, per esempio: "R0549: D1 a, D2 sì, D3 a, D4 sì, D5 sì, D6 sì".

## Risposte

2026-11-01, parole sue, così come ricevute: **"R0549: D1 a, D2 sì, D3 a, D4 sì, D5 sì, D6 sì"**.

- **D1 (a):** la regola vale anche con BLTPRI = 1; "rubare" (node002F) letto come prendere un ciclo che il blitter userebbe. La lettura resta una lettura, registrata come tale (A3.2).
- **D2 sì:** il video 6LQZejQ3t54 è ammesso come prova su hardware originale per quello che si vede (O1 niente pettine, O2 la musica finisce con la ballerina); O3 (30 s) resta di supporto.
- **D3 (a):** l'eccezione del passo D delle linee resta (C-BL24).
- **D4 sì:** ordine R0549, poi R0548, poi la chiusura della milestone.
- **D5 sì:** effetti accettati su *Capricorn One* (1,5 s prima) e *Workbench 1.3* (887200); la causa dei 56 byte va cercata al Gate 3.
- **D6 sì:** revisione cieca del Gate 2 su Opus, deviazione motivata.

Come la sessione le applica: le risposte prendono le decisioni di A3 (revisione 2 scritta con le scelte D1 (a) e D3 (a)). Nel precedente (R0531) Francesco ha ratificato il testo dopo la revisione cieca; qui le decisioni sono già sue, e la revisione cieca del Gate 2 verifica il testo. Se il Gate 2 trova qualcosa che cambierebbe una decisione D1-D5, si torna da lui prima di congelare.

## Risposte al Gate 2 (revisione cieca 1, PASS WITH CONDITIONS C1-C11)

Le domande, come gli sono state poste il 2026-11-01 dalla sessione: B2 (la cessione con la priorità del blitter disattivata che cade su un ciclo vuoto: (i) tenerla come misurata, (ii) cambiarla); B3 (la seconda frase del manuale, node012B, coperta dalla D1 (a)); B4 (il peso di "la musica finisce con la ballerina", con il controesempio di R0506 e la correzione della frase "sul tuo A500"; proposta: D2 ristretta, prova decisiva l'assenza dei fantasmi delle mani); C5 (la lettura del §2.3.1: il Reference corretto su un'osservazione validata, con il manuale che non decide).

2026-11-01, parole sue, così come ricevute: **"R0549: B2 i; B3 sì; B4 ristretta; C5 sì"**.

- **B2 (i):** la cessione resta quella misurata: convenzione C-BL25 (A3, D5-A3.4), fissata dal test T-REL; la forma (ii) è il mutante M6.
- **B3 sì:** la D1 (a) vale anche per node012B (P4), letto con node011B (A3.2).
- **B4 ristretta:** la D2 resta, ristretta: O1 (niente fantasmi delle mani) è la prova decisiva; O2 (la musica finisce con la ballerina) e O3 (30 s) solo di supporto (A3.1, A3.5).
- **C5 sì:** la lettura del §2.3.1 di A3.7 è confermata.

Con queste risposte le condizioni bloccanti C1-C4 sono chiuse e A3 è RATIFICATO (revisione 3), applicato a `docs/adr/0036-blitter.md` il 2026-11-01.

