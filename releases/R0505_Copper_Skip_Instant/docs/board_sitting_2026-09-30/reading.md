# r0505-bench on the board, 2026-09-30 — Francesco's reading

*"Ok non ci sono più le schermate piene di rumore, ma devo segnalarti che
persistono artefatti su tutte le schermate: esempio nei primi frame tra le
dita è pieno di artefatti. Tra t=170 e t=175 artefatti concentrati sulla
parte alta dello schermo e poi una schermata gialla per qualche secondo. Alla
fine la musica era finita ma si vedeva ancora una ballerina danzare su sfondo
grigio chiaro in mezzo a artefatti (linee orizzontali)."*

Status stream (full text in Francesco's terminal; the shape): the run
reached the end screen (`pc=$0401C2`) at **t = 275 s, frame 13,772** — the
host's 13,750 — twenty seconds after the music, which is R0506's 8 % lag
made visible: the last dancer scene (frames 12,750–13,750, light background,
dithered rings) played on after the soundtrack ended. `ratio` **86–87 and
93** through the first pastel scene (t = 75–90 s) with `late` at 250/251
and `lead_min` down to −2.9 s — the board's cost of that scene's Copper list
plus blits; `ratio` 100–104 elsewhere, 115 once (t = 100). Disk clean,
no throttling (≤ 52.5 °C).

Disposition: this release's own criterion — the pastel scenes drawn as
silhouettes over gradient squares — is met (*"non ci sono più le schermate
piene di rumore"*). The artefacts he names are examined against vAmiga at
matching poses in R0506's Gate 0 (fingers in the first dancer scene; the
top of the screen and the yellow screen at t ≈ 170–175 s); the post-music
dancer is R0506.
