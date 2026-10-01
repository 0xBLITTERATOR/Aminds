# r0506-bench — Francesco's sitting of 2026-10-01

His words: *"Ok schermata gialla e fine musica con video. Comunque sono
sempre presenti artefatti, sia sulle dita che lungo tutta la demo. Le ultime
schermate da T=250 ne sono un esempio lampante."*

Read from the capture (UART status every 5 s; `capture.txt`):

| t (s) | frame | what |
|---|---|---|
| 45 | 2253 | `pc=$050526`, the first dancer part decrunching (black on the host too) |
| 170–175 | 8513–8764 | the `$04C000` part ends; the yellow phase is inside one 5-s sample |
| 250 | 12520 | the strobing final scene (`bplcon0` 3200/0200) |
| **255** | **12770** | **end page** (`color00=$0FFF`, `pc=$0400CA`) — vAmiga ≈ 12,750; `r0505-bench` 13,772 |
| 260–265 | 13020+ | idle loop `pc=$0401C2`, `max_step_cck` 34–85 |

`ratio` 99–102 all the way; audio `late` peaks (79–251) in the dancer
scenes as before. Earlier the same morning he sent seven Amiberry captures
of the opening hands scene, clean, which placed the fingers artefact there
(R0507 Gate 0).
