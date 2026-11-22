import sys
p=sys.argv[1]; s=open(p).read()
old="static bpl_window_t bpl_ddf_window(const am_chipset_t *chipset, int hires)\n{"
assert s.count(old)==1
s=s.replace(old,"__attribute__((noinline)) static bpl_window_t bpl_ddf_window(const am_chipset_t *chipset, int hires)\n{")
open(p,"w").write(s)
