# Blit spans across the replayer tick under the MERGED code (R0496, ADR-0036 A2), frames 3804-3805
```
BLT START frame=3804 vpos=0 cck=269582476 w=62 h=255 con0=09F0 con1=0000 pc=058EF4
BLT END frame=3804 vpos=281 cck=269646411 w=62 h=255 con0=09F0 con1=0000 pc=058EFE
BLT START frame=3804 vpos=301 cck=269650968 w=62 h=255 con0=09F0 con1=0000 pc=058EBE
BLT END frame=3805 vpos=280 cck=269717041 w=62 h=255 con0=09F0 con1=0000 pc=058F04
BLT START frame=3805 vpos=301 cck=269721820 w=62 h=255 con0=09F0 con1=0000 pc=058EBE
```

Baseline (D7 as ratified): start vpos 301, end vpos 220-222 of the next frame (blit_spans_3804_3805.txt). Under A2 the same 62 x 255 A->D copy ends at vpos 280-281: the 68000, bus-bound in the demo's main loop, now takes one slot in five instead of one in eight, and the blit is 60 lines longer. It still completes 20 lines before the next BLTSIZE at vpos 301.
