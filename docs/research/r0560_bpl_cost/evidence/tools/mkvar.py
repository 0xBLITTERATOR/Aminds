import sys,re,shutil,os
base="/home/francesco/aminds-build/r0560-scratch/base-src"
def mk(name, fn):
    d="/home/francesco/aminds-build/r0560-scratch/%s-src"%name
    if os.path.exists(d): shutil.rmtree(d)
    os.makedirs(d)
    for x in os.listdir(base):
        if x in ("src","include"): shutil.copytree(base+"/"+x,d+"/"+x)
        else: os.symlink(base+"/"+x,d+"/"+x)
    p=d+"/src/machine/am_chipset.c"; s=open(p).read(); s2=fn(s,d); assert s2!=s; open(p,"w").write(s2)
def sub(s,a,b,count=1):
    assert s.count(a)>=1,(a); return s.replace(a,b,count)
REMAP="""    if (bpu == 7u && !hires) {
        bpu = 4u;
    }
"""
def v_R(s,d):   # timing ceiling: remap removed (NOT exact)
    return sub(s,REMAP,"")
def v_N(s,d):   # GCC noinline on bpl_tick
    return sub(s,"static void bpl_tick(am_chipset_t *chipset, const struct am_timing *timing,\n                     const struct am_memory *storage)","static __attribute__((noinline)) void bpl_tick(am_chipset_t *chipset, const struct am_timing *timing,\n                     const struct am_memory *storage)")
TABLE="""/* R0560 prototype T: the effective plane count by table, index = (BPLCON0 >> 12) & 15 = HIRES<<3 | BPU. Lores 7 -> 4; hires 7 stays 7 (the gate shuts it). */
static const uint8_t k_bpl_bpu_eff[16] = { 0,1,2,3,4,5,6,4, 0,1,2,3,4,5,6,7 };
"""
def v_T(s,d):
    s=sub(s,"static void bpl_tick(am_chipset_t *chipset, const struct am_timing *timing,\n                     const struct am_memory *storage)\n{", "static void bpl_tick(am_chipset_t *chipset, const struct am_timing *timing,\n                     const struct am_memory *storage)\n{")
    # insert table before the block comment? simply before 'static void bpl_tick' line
    i=s.index("static void bpl_tick(am_chipset_t *chipset")
    s=s[:i]+TABLE+s[i:]
    s=sub(s,"    uint8_t bpu = (uint8_t)((chipset->bplcon0 >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u);\n    uint16_t hpos = timing->hpos;","    uint8_t bpu = k_bpl_bpu_eff[(chipset->bplcon0 >> 12) & 15u];\n    uint16_t hpos = timing->hpos;")
    s=sub(s,REMAP,"")
    return s
def v_C(s,d):   # cached at the BPLCON0 write
    h=d+"/include/aminds/am_chipset.h"; t=open(h).read()
    t=sub(t,"    uint16_t bplcon0;\n","    uint16_t bplcon0;\n    uint8_t  bpl_bpu_eff;   /* R0560 prototype C: derived from bplcon0 at its write: lores 7 -> 4 */\n"); open(h,"w").write(t)
    s=sub(s,"    chipset->bplcon0 = 0u;\n","    chipset->bplcon0 = 0u;\n    chipset->bpl_bpu_eff = 0u;\n")
    s=sub(s,"        chipset->bplcon0 = value;\n        return AM_OK;","        chipset->bplcon0 = value;\n        { uint8_t b = (uint8_t)((value >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u); chipset->bpl_bpu_eff = (uint8_t)((b == 7u && (value & AM_CHIPSET_BPLCON0_HIRES) == 0u) ? 4u : b); }\n        return AM_OK;")
    s=sub(s,"    uint8_t bpu = (uint8_t)((chipset->bplcon0 >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u);\n    uint16_t hpos = timing->hpos;","    uint8_t bpu = chipset->bpl_bpu_eff;\n    uint16_t hpos = timing->hpos;")
    s=sub(s,REMAP,"")
    return s
def v_NT(s,d): return v_N(v_T(s,d),d)
for n,f in (("R",v_R),("N",v_N),("T",v_T),("C",v_C),("NT",v_NT)): mk(n,f)
print("ok")
