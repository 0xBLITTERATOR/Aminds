import sys
p=sys.argv[1]; s=open(p).read()
old='    if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {\n        last = (uint16_t)(stop + w.unit);\n    }'
new='    if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) {\n        last = (uint16_t)(stop + w.unit);\n    } else if (hires && clamped_stop == AM_CHIPSET_DDF_MAX) {\n        last = (uint16_t)(stop + w.unit);\n    }'
assert s.count(old)==1, "anchor"
s=s.replace(old,new)
if False:
    for a in ["    uint16_t clamped_stop;\n", "    clamped_stop = stop;   /* R0565 (ADR-0026 A3): the masked-clamped stop, before A1's rounding */\n"]:
        assert s.count(a)==1, a
        s=s.replace(a,"")
open(p,"w").write(s)
