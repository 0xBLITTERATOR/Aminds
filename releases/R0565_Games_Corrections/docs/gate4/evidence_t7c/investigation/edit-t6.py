import sys
p=sys.argv[1]; s=open(p).read()
old="(uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {"
assert s.count(old)==1
s=s.replace(old,"(uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || __builtin_expect(clamped_stop == AM_CHIPSET_DDF_MAX, 0))) {")
open(p,"w").write(s)
