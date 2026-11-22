import sys
p=sys.argv[1]; s=open(p).read()
for a,b in [("    if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {","    if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) {"),
            ("    uint16_t clamped_stop;\n",""),("    clamped_stop = stop;   /* R0565 (ADR-0026 A3): the masked-clamped stop, before A1's rounding */\n","")]:
    assert s.count(a)==1,a; s=s.replace(a,b)
open(p,"w").write(s)
