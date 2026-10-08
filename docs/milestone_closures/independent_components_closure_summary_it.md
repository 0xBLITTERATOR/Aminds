# Independent Components: proposta di chiusura (riassunto per Francesco)

2026-10-08. È una **proposta**: non cambia nulla finché non decidi tu. Il dettaglio
completo (tabelle, ogni riga del registro) è nella sezione "Closure audit, revision 2" di
`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md`.

## Cosa doveva fare il milestone

Staccare dal "processo del bus" tutto ciò che sta intorno alla macchina (tastiera e mouse
lato host, lettura e scrittura dei file disco, presentazione a schermo), e verificare che
Denise e l'uscita audio di Paula leggano solo il proprio record. Un rilascio per
componente, su un solo core. Due condizioni per ogni rilascio: l'Oracle passa con
scarto zero (ε = 0) sui tre titoli, e il componente non guarda nulla fuori dalla regola
del Manifest §17.3 (a)-(d), controllato con uno strumento strutturale.

## Cosa è stato ottenuto

- **R0524 tastiera e puntatore:** staccati; confronto sulla scheda `PASS over 12339 fields`.
- **R0525 file disco:** staccati; la seduta ha scoperto il difetto del cambio disco (vedi R0529).
- **R0526 Denise:** ciclo di vita del record e regole di copia fissati.
- **R0527 uscita di Paula:** verificata; nessuna modifica al codice.
- **R0528 presentazione:** staccata dal clock del bus; sulla scheda nessun artefatto nuovo,
  ma costava 2,2-2,6 punti di velocità (`ratio`).
- **Linea seriale remota:** non esiste nel progetto, quindi nessun rilascio (tua decisione "Q1 sì").
- **R0529 cambio disco nel tempo dell'Amiga** (correttivo): il disco resta vuoto 100 campi;
  niente più scritture che passano da un dischetto all'altro.
- **R0530 blocco di Workbench dopo scrittura e riavvio** (correttivo): causa trovata nel
  latch delle interruzioni CIA; corretti la macchina nuova e il Frozen Reference; chiuso anche sulla scheda.
- **R0531 settore perso** (correttivo): l'ultimo settore di ogni scrittura di traccia veniva
  scartato; corretti macchina e Reference; ripetizione sulla scheda superata.
- **R0532 copia della presentazione** (correttivo): K guadagna **+7,17 punti** di `ratio`
  sul controllo, dentro la banda attesa; confronto sulla scheda `PASS over 4092 fields`.
  Il costo di R0528 è rientrato.

In tutti i rilasci l'Oracle passa con ε = 0 e le due esecuzioni sono identiche a ogni
barriera. Un'avvertenza: l'Oracle non vede tastiera, mouse e cambi disco (i titoli di
prova non ne hanno), quindi per R0524 e R0525 hanno pesato i test sostitutivi e il confronto
sulla scheda. Il controllo strutturale è soddisfatto per tutti i componenti. Per i correttivi
non era dovuto (non staccano nulla).

## Cosa resta aperto, e dove va

**Rimane da fare solo la tua decisione di chiusura.** Nessuna seduta è in attesa (l'unica
rimasta, facoltativa, è il confronto R-DN6, che spetta a *Components on Cores*).

Righe del registro ancora aperte: **64**. Chiuse (elencate per memoria): **26**.

| gruppo | righe | dove vanno |
|---|---|---|
| B | 24 | hanno già un proprietario: quasi tutte *Components on Cores* (cose che cambiano solo quando i componenti stanno su core diversi) |
| C | 2 | R-IC-ORACLE, O-AUDIO-DMA: la decisione è già scritta negli ADR; passano a *Components on Cores* |
| D | 27 | 24 a *Components on Cores*, 2 al registro residuo del Reference, 1 a *SMP Substrate* |
| F | 11 | restano **tue** (le righe che solo tu puoi sciogliere) |

Le poche righe che contano:

- **R-0023-I5 e R-0023-TIMING** (tue): la correzione del latch è una *interpretazione*; solo un Amiga 500
  vero o una fonte ammessa può confermarla. Non blocca nulla.
- **R-0061-CARDS, R-0061-VISIBLE, R-0061-HIST** (tue): i dischetti già scritti sulla scheda
  prima di R0531 possono avere blocchi sbagliati; decidi tu se controllarli, rifarli, o rileggere
  alla luce di R0531 il vecchio guasto di settembre.
- **R-UART-RX-DAMAGE** (tua): sulle catture lunghe (oltre 3-4 minuti) l'adattatore USB-seriale
  perde byte. La scheda è sana. La specifica ferma la cattura a 3.000 campi e lo evita.
  Lo propongo a te perché adattatore e sedute sono tuoi.
- **H-DM1 e R-0061-SEAM:** due righe sul modello del drive. Propongo il registro residuo del
  Reference (dove stanno le altre righe di ADR-0061) invece di *Components on Cores*; se preferisci
  un solo posto per tutto, vanno dove vanno le altre.
- **R-TEST-WS:** un test che a volte fallisce con `ctest -j4`. Propongo *SMP Substrate*, che
  esegue ogni passo sulla verifica del Reference e ne paga il costo.

Tre chiusure che propongo come tali (le firmi chiudendo): R-SW-INSERT-STOP e R-SW-WORKBENCH
(la seduta di R0529 ha dato le letture attese) e R-0061-DUAL (nessuna differenza tra i due alberi).

Ho anche riparato nel registro le incoerenze trovate (17 voci in "Inconsistencies found
2026-10-08"). Le più rilevanti: R-PRES-COPY risultava ancora aperta; R-FREESTANDING-MEMCPY riportava
una frase falsa e non era chiusa; mancavano nel registro le righe di R0531 e R0532. Restano
**da decidere o correggere da te** perché stanno in file che non devo toccare: `CLAUDE.md` dice
che il Reference è stato corretto una volta sola (ora due: R0530 e R0531) e che R0472 è aperta
(risulta congelata il 2026-10-03). Un'osservazione di R0531: ha modificato un solo script congelato
(`check_reference_frozen.sh`, un `sort`) fuori dall'elenco della specifica; il commit di
congelamento non lo nomina.

## Cosa serve da te per il milestone successivo

*SMP Substrate* (liberare i core, misurare il costo del barrier) **non può aprirsi senza una
tua decisione sulle fonti**. La Roadmap dice che le due fonti già ammesse non coprono tre cose:

1. **Il parcheggio dei core da parte del firmware:** come il firmware della scheda tiene fermi i
   core 1-3 all'avvio. Il nostro `boot.S` stesso lo chiama non documentato.
2. **Il bit `SMPEN` di `CPUECTLR_EL1`:** serve ai core per condividere la memoria in modo coerente.
   Sta nel manuale tecnico del processore (Cortex-A72 TRM).
3. **Il GIC:** il controller delle interruzioni, con il suo manuale Arm.

Per te significa: dire quali documenti ammetti come autorità per questi tre punti, e
procurarli. Il vecchio documento di progetto multi-core **non** è una fonte, per tua
istruzione.

Perché conta: SMP Substrate finisce con un **sì/no** (i core convengono o no?). Con un **no** il
percorso si ferma, e *Components on Cores* non si apre mai. Allora le righe che propongo di
mandare lì avrebbero bisogno di un altro proprietario. È il costo della proposta; ogni riga ha comunque
un suo trigger che scatta sulla propria evidenza, qualunque milestone la tenga.

## La frase di chiusura

Se sei d'accordo, puoi dire, come per lo Scanline Skeleton:

> **"Chiudo Independent Components"**

(aggiungendo, se vuoi cambiare qualcosa: per esempio "tranne H-DM1 e R-0061-SEAM nel registro
residuo" o "R-UART-RX-DAMAGE resta alla seduta").
