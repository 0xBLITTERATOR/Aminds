# usage: instr_apply.py SRCROOT   - applies the SIMD-more coverage instrumentation to a SCRATCH checkout's src/machine/am_denise.c (never to the research branch's src/)
import sys,re
p=sys.argv[1]+'/src/machine/am_denise.c'; s=open(p).read()
def rep(old,new,cnt=1):
    global s
    assert s.count(old)==cnt,(old,s.count(old)); s=s.replace(old,new)
# header: counters
rep('#include <stddef.h>\n','''#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
/* ---- SIMD-more instrumentation (scratch only) ---- */
uint64_t sm_c[64];
enum { SM_TICK, SM_ACTIVE, SM_PLAIN, SM_PEND, SM_LOAD, SM_PFQ, SM_WIN4, SM_LINES, SM_PRES_P, SM_PERIODS, SM_QRUN_CCK, SM_HIRES, SM_BPUSUM, SM_EHB, SM_HAM, SM_DUAL,
       SM_E_LAND, SM_E_BPLCON0, SM_E_BPLCON1, SM_E_BPLCON2, SM_E_COLOR, SM_E_SPR, SM_E_DIW, SM_E_CLX, SM_E_BPL1DAT, SM_E_RESET, SM_E_OTHER, SM_BRK, SM_SPRQ_TICK, SM_SPR_CALLS, SM_SPR_IDLE, SM_SPR_LIVECH };
static FILE *sm_wf; static unsigned sm_widx;
static void sm_snap(void){ const char *o=getenv("SIMDMORE_WIN"); unsigned i; if(!o) return; if(!sm_wf) sm_wf=fopen(o,"w"); if(!sm_wf) return;
  fprintf(sm_wf,"w%u",++sm_widx); for(i=0;i<40;i++) fprintf(sm_wf," %llu",(unsigned long long)sm_c[i]); fprintf(sm_wf,"\\n"); fflush(sm_wf); }
static uint64_t sm_hist[16]; static uint64_t sm_run;   /* cck-weighted histogram of breaker-free active stretches, bucket = log2(len) */
static void sm_close_run(void){ unsigned b=0; uint64_t r=sm_run; while ((r>>=1)) b++; if (sm_run) sm_hist[b]+=sm_run; sm_run=0; }
static void __attribute__((destructor)) sm_dump(void){ const char *o=getenv("SIMDMORE_OUT"); FILE *f=o?fopen(o,"w"):NULL; unsigned i; if(!f) return; sm_close_run();
  const char *nm[]={"tick","active","plain","pend","load","pfquiet","win4","lines","present_periods","periods","qrun_cck","hires","bpusum","ehb","ham","dual","e_landing","e_bplcon0","e_bplcon1","e_bplcon2","e_color","e_spr","e_diw","e_clxcon","e_bpl1dat","e_reset","e_other","breakers","spr_nonquiet_tick","spr_calls","spr_idle_calls","spr_live_channel_sum"};
  for(i=0;i<sizeof nm/sizeof *nm;i++) fprintf(f,"%s %llu\\n",nm[i],(unsigned long long)sm_c[i]);
  for(i=0;i<16;i++) fprintf(f,"runhist_ge%u %llu\\n",1u<<i,(unsigned long long)sm_hist[i]);
  fclose(f);}
''')
# den_shift_cck: classification after the load decisions
rep('''        /* STEP 1 - THE SERIALIZERS, per parity, for the four periods at once */''','''        sm_c[SM_ACTIVE]++;
        if (den->den_dl.n == 0u) sm_c[SM_PLAIN]++; else if (load[0] != AM_DEN_DL_DEPTH || load[1] != AM_DEN_DL_DEPTH) sm_c[SM_LOAD]++; else sm_c[SM_PEND]++;
        sm_run++;
        /* STEP 1 - THE SERIALIZERS, per parity, for the four periods at once */''')
rep('''    den_shift_cck(den, hires, bpu, pf1h, pf2h, bq);
''','''    sm_c[SM_TICK]++; if (hpos == 0u) { sm_c[SM_LINES]++; if (sm_c[SM_LINES] % 78000u == 0u) sm_snap(); }
    if (den->den_pf_quiet) { sm_c[SM_PFQ]++; sm_close_run(); } else { sm_c[SM_HIRES] += hires; sm_c[SM_BPUSUM] += bpu; { unsigned cp_ = den_cpath(den->bplcon0); sm_c[SM_EHB] += (cp_ == 3u); sm_c[SM_HAM] += (cp_ == 2u); sm_c[SM_DUAL] += (cp_ == 1u); } }
    if (den->den_spr_quiet == 0u) sm_c[SM_SPRQ_TICK]++;
    den_shift_cck(den, hires, bpu, pf1h, pf2h, bq);
''')
# apply_entry classification
rep('''static void den_apply_entry(am_denise_t *den, const am_den_record_t *rec, const am_den_entry_t *e, unsigned *ws_until)
{
    switch (e->kind) {''','''static void den_apply_entry(am_denise_t *den, const am_den_record_t *rec, const am_den_entry_t *e, unsigned *ws_until)
{
    { int brk = 0;
      if (e->kind == AM_DEN_KIND_LANDING) sm_c[SM_E_LAND]++;
      else if (e->kind == AM_DEN_KIND_RESET_INSTR || e->kind == AM_DEN_KIND_RESET_MACHINE) { sm_c[SM_E_RESET]++; brk = 1; }
      else if (e->select >= AM_CHIPSET_CUSTOM_SPR0POS && e->select <= AM_CHIPSET_CUSTOM_SPR7DATB) sm_c[SM_E_SPR]++;
      else if (e->select >= AM_CHIPSET_CUSTOM_COLOR00 && e->select <= AM_CHIPSET_CUSTOM_COLOR31) sm_c[SM_E_COLOR]++;
      else switch (e->select) {
        case AM_CHIPSET_CUSTOM_BPLCON0: sm_c[SM_E_BPLCON0]++; brk = 1; break;
        case AM_CHIPSET_CUSTOM_BPLCON1: sm_c[SM_E_BPLCON1]++; brk = 1; break;
        case AM_CHIPSET_CUSTOM_BPLCON2: sm_c[SM_E_BPLCON2]++; break;
        case AM_CHIPSET_CUSTOM_DIWSTRT: case AM_CHIPSET_CUSTOM_DIWSTOP: sm_c[SM_E_DIW]++; break;
        case AM_CHIPSET_CUSTOM_CLXCON: sm_c[SM_E_CLX]++; break;
        case AM_CHIPSET_CUSTOM_BPL1DAT: sm_c[SM_E_BPL1DAT]++; brk = 1; break;
        default: sm_c[SM_E_OTHER]++; break; }
      if (brk) { sm_c[SM_BRK]++; sm_close_run(); } }
    switch (e->kind) {''')
rep('''        AM_ENGINE_PROF_BEGIN(DENCOL, in_window ? 1u : 0u)''','''        sm_c[SM_PERIODS]++; if (present) sm_c[SM_PRES_P]++; if (in_window) sm_c[SM_WIN4]++;
        AM_ENGINE_PROF_BEGIN(DENCOL, in_window ? 1u : 0u)''')
rep('''                den_quiet_run(den, h, next - h, vpos);''','''                den_quiet_run(den, h, next - h, vpos); sm_c[SM_QRUN_CCK] += (next - h);''')
rep('''    if ((q & 1u) == 0u) {
''','''    { unsigned nl_ = 0u, m_ = 0u; for (n = 0u; n < 8u; n++) { if (den->spr_sr_left[n] > 0u || den->spr_out[n] != 0u) nl_++;
        if ((q & 1u) == 0u && den->spr_armed[n] != 0u && c == (uint16_t)(((den->spr_pos[n] & 0x00FFu) << 1) | (den->spr_ctl[n] & 1u))) m_++; }
      sm_c[SM_SPR_CALLS]++; sm_c[SM_SPR_LIVECH] += nl_; if (nl_ == 0u && m_ == 0u) sm_c[SM_SPR_IDLE]++; }
    if ((q & 1u) == 0u) {
''')
open(p,'w').write(s)
