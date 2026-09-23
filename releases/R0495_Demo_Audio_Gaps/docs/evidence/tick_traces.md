# Frame 3805 tick: CIA-B CRA write, DMACON writes, EXTER/VERTB rises (wtrace)

## baseline
```
I VERTB frame=3805 vpos=0 cck=269653358
I EXTER frame=3805 vpos=11 cck=269655817
I EXTER frame=3805 vpos=19 cck=269657829
W frame=3805 vpos=3 cck=269654130 pc=00458A addr=BFDE00 dmacon_after=03CC
W frame=3805 vpos=9 cck=269655425 pc=0045C8 addr=DFF096 dmacon_after=03C8
W frame=3805 vpos=12 cck=269656074 pc=004C22 addr=DFF096 dmacon_after=03CC
W frame=3805 vpos=12 cck=269656155 pc=004C32 addr=BFDE00 dmacon_after=03CC
W frame=3805 vpos=13 cck=269656385 pc=0045C8 addr=DFF096 dmacon_after=03C0
```

## v1
```
I VERTB frame=3805 vpos=0 cck=269653301
W frame=3805 vpos=2 cck=269653920 pc=00458A addr=BFDE00 dmacon_after=03CF
W frame=3805 vpos=7 cck=269654884 pc=0045C8 addr=DFF096 dmacon_after=03CB
W frame=3805 vpos=8 cck=269655316 pc=0045C8 addr=DFF096 dmacon_after=03C3
I EXTER frame=3805 vpos=10 cck=269655578
W frame=3805 vpos=10 cck=269655774 pc=004C22 addr=DFF096 dmacon_after=03CF
W frame=3805 vpos=11 cck=269655835 pc=004C32 addr=BFDE00 dmacon_after=03CF
I EXTER frame=3805 vpos=18 cck=269657512
I VERTB frame=3806 vpos=0 cck=269724184
```

## v2
```
I VERTB frame=3805 vpos=0 cck=269653309
W frame=3805 vpos=2 cck=269653810 pc=00458A addr=BFDE00 dmacon_after=03CF
W frame=3805 vpos=5 cck=269654640 pc=0045C8 addr=DFF096 dmacon_after=03CB
W frame=3805 vpos=7 cck=269655010 pc=0045C8 addr=DFF096 dmacon_after=03C3
I EXTER frame=3805 vpos=9 cck=269655466
W frame=3805 vpos=10 cck=269655634 pc=004C22 addr=DFF096 dmacon_after=03CF
W frame=3805 vpos=10 cck=269655690 pc=004C32 addr=BFDE00 dmacon_after=03CF
I EXTER frame=3805 vpos=17 cck=269657355
I VERTB frame=3806 vpos=0 cck=269724133
```

## Frame 7581 tick, V1 (wtrace_v1)
```
W frame=7581 vpos=2 cck=537085385 pc=00458A addr=BFDE00 dmacon_after=03CF
W frame=7581 vpos=4 cck=537085672 pc=0045C8 addr=DFF096 dmacon_after=03CE
W frame=7581 vpos=5 cck=537086063 pc=0045C8 addr=DFF096 dmacon_after=03CC
W frame=7581 vpos=7 cck=537086495 pc=0045C8 addr=DFF096 dmacon_after=03C8
W frame=7581 vpos=9 cck=537086885 pc=0045C8 addr=DFF096 dmacon_after=03C0
W frame=7581 vpos=11 cck=537087243 pc=004C22 addr=DFF096 dmacon_after=03C0
W frame=7581 vpos=11 cck=537087305 pc=004C32 addr=BFDE00 dmacon_after=03C0
```
