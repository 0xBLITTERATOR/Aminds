R0576 (Native USB Input, R-USB-OTHERPAD) - Gate 0: le risposte di Francesco, round 1
==================================================================================
Dated 2026-11-30. Asked by the coordinating session (Opus 5.5) with the questions of docs/gate0/domande.md, as shown in the question dialog (the options' consequence
lines were shortened from domande.md for the dialog; the full texts are domande.md's). His answers are recorded verbatim as given.

Domanda 1 ("Quali joystick e pad vuoi vedere funzionare?")
  His answer: "b: non ho altri pad adesso: basta provare con le carte d'identita' registrate"
  Consequence, as shown: the release is tested on the PC with example HID descriptors and with those R0574 writes to the log, on the board only with the Competition Pro;
  "tutti i joystick standard" stays not proven on real pads (closing the milestone that way is his decision, at its closure).

Domanda 2 ("Che cosa conta come joystick 'standard'?")
  His answer: "a: joystick e gamepad HID, senza Xbox/XInput (Recommended)"

Domanda 3 ("Più joystick insieme, o joystick e mouse?"), first round
  His answer was a question, verbatim: "Con la A, se collego due joystick su due porte del Pi 4 funzionano come giocatore 1 e 2?"
  The coordinator's reply: no; with "a" two joysticks on two Pi USB sockets both drive the Amiga's SECOND port, as one player (their states summed); two players need
  each a port, and the first is the mouse's; the Pi-Pico packet protocol knows one joystick (one SW_STATE word): two players are new architecture (ADR-0034).
  Re-asked: "R0576, Domanda 3 (rifatta): con la 'a' due joystick collegati al Pi comandano entrambi la seconda porta dell'Amiga, come un giocatore solo. Per giocare in due
  ognuno deve avere la sua porta, e la prima è quella del mouse. Il protocollo con il Pico oggi conosce un joystick solo: due giocatori sono architettura nuova (ADR-0034).
  Come procediamo?" Options: "a: un giocatore ora, due giocatori in una release dopo (Recommended)"; "b: due giocatori dentro R0576"; "c: un solo joystick alla volta".
  His answer: "a: un giocatore ora, due giocatori in una release dopo (Recommended)"
  Consequence: R0576 drives every standard joystick on the second port, several summed, the mouse stays on the first; two players become a register row of their own
  (R-USB-TWOPLAYER, new architecture, its own release), not R0576's scope.

Domanda 4 ("Quali pulsanti sparano?")
  His answer: "a: come oggi, i primi due pulsanti (Recommended)"

Round 2 (Domanda 5, the analogue threshold) is for Gate 1, not asked yet.
