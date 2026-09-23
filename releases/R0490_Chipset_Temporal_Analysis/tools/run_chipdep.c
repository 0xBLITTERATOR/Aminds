/*
 * run_chipdep.c - RESEARCH ONLY (R0490, DTP Release D). The chipset's
 * temporal dependencies as they happen: who reads and writes chip RAM, how
 * many colour clocks separate a write by one participant from the next
 * read by another (and a read from the next write), and how often each
 * engine's register path and readable state are touched. No src/ change:
 * am_chipset.c is compiled with its two storage accessors RENAMED
 * (-Dam_memory_storage_read16=dtp_sread16 -Dam_memory_storage_write16=
 * dtp_swrite16), the wrappers below record the access and call the real
 * accessor; the CPU's cycles come from the bus trace (R0396). Events are
 * merged in machine-time order per step - DMA before the CPU at the same
 * clock, which is ADR-0015 D4's order.
 *
 * WHO is reading is inferred from the address: at the call the engine's
 * pointer register equals the address (bpl_pt[n], cop_pc, spr_pt[n],
 * aud_ptr[n], dsk_pt, blt_pt[0..2] for reads; blt_d_addr, dsk_pt for
 * writes; line mode's dot goes through blt_pt[3]). A read matching no pointer
 * is counted as UNKNOWN and reported.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"

enum { P_CPU, P_BPL, P_COP, P_SPR, P_AUD, P_DSK, P_BLT, P_UNK, P_AMB, P_N };
static const char *pname[P_N] = {"cpu","bpl","cop","spr","aud","dsk","blt","unk","amb"};
enum { NB = 8 };
static const char *bname[NB] = {"<=1","<=4","<=16","<=64","<=227","<=2270","<=frame",">frame"};
static int bucket(uint64_t d){ if(d<=1)return 0; if(d<=4)return 1; if(d<=16)return 2; if(d<=64)return 3; if(d<=227)return 4; if(d<=2270)return 5; if(d<=70824)return 6; return 7; }   /* rev 4: the frame bucket is a PAL frame, 70,824 */

static am_machine_t m; static am_disk_medium_t med; static uint8_t rom[262144];
static am_bus_trace_t tr; static am_bus_trace_record_t recs[8192];

#define WORDS (0x80000u/2u)
static uint64_t lw_cck[WORDS]; static uint8_t lw_who[WORDS]; static uint8_t lw_valid[WORDS];
static uint64_t lr_cck[WORDS]; static uint8_t lr_who[WORDS]; static uint8_t lr_valid[WORDS];

/* RAW: writer -> reader -> bucket ; WAR: reader -> writer -> bucket */
static unsigned long long raw[P_N][P_N][NB], war[P_N][P_N][NB];
static unsigned long long rawmin[P_N][P_N], warmin[P_N][P_N];
static unsigned long long nread[P_N], nwrite[P_N];

/* register paths */
static unsigned long long cpu_wr_reg[256], cop_wr_reg[256], cpu_rd_reg[256];
static unsigned long long cop_wait, cop_skip, cop_move, cop_move_blocked_ir, cop_orphan_ir2, cop_blt_wr_busy;
static unsigned long long blt_busy_cck, blt_steps_busy, busy_steps_dpending, busy_steps_line, busy_steps_line_dpending, dmaconr_transition, dmaconr_transition_col[3], dmaconr_transition_kind[3], dmaconr_joint[3][3], bltsize_strided, bltsize_zero_toggled_inside, unl_line, unl_donly, unl_sourced, unl_other, cpu_byte_rd, cpu_byte_wr, dmacon_wr_busy_cpu, dmacon_wr_busy_cop, bltsize_wr_cpu, bltsize_wr_cop;
static unsigned long long unk_read, unk_write, cia_a_acc, cia_b_acc, esync_cycles, cpu_cycles;
static unsigned long long amb_read, amb_write, amb_pair[P_N][P_N];   /* reads matching two engines' pointers */
static unsigned long long cpu_byte_chip;                              /* CPU byte accesses to chip RAM: counted, EXCLUDED from the distance tables (rev 2) */
static unsigned long long busy_steps_bltpri;                          /* busy-at-both-ends steps with BLTPRI set */
static unsigned long long dmaconr_busy_zero1, dmaconr_busy_zero0, dmaconr_idle;   /* DMACONR reads by blitter state, sampled at step end */
static unsigned long long blt_reg_wr_busy;                            /* CPU writes to $040-$074 in a step busy at both ends */
static unsigned long long selfraw[NB]; static unsigned long long selfraw_min;   /* the blitter reading its own D output (self-overlap) */
static int step_busy_both, step_transition, step_transition_kind;   /* 0 = only blt_busy changed, 1 = only blt_zero, 2 = both */   /* the step changed blt_busy or blt_zero: a DMACONR read inside it is classified at the wrong end */

typedef struct { uint64_t cck; uint8_t who; uint8_t is_write; uint8_t is_cop; uint8_t cop_state; uint8_t mask; uint8_t wkind; int8_t bpl_i, spr_i, aud_i, blt_i; uint32_t addr; uint16_t val; } ev_t;   /* wkind: 1 = blt_d_addr (area D), 2 = blt_pt[3] (line dot), |4 = BLTCON1 LINE set at the write */
static ev_t dma[16384]; static unsigned ndma; static unsigned long long dma_overflow;
static int in_window;
/* copper decode state from the intercepted fetches */
static int cop_phase; static uint16_t cop_ir1;

/* Which engines' pointers equal the address NOW. More than one bit set is an
 * AMBIGUOUS access: counted, attributed to nobody, excluded from the distance
 * tables (revision 2 - the first revision took the first match silently). The
 * blitter's pointers are tested only while it is busy, so a stale address
 * cannot capture another engine's access. */
static int8_t g_bpl_i, g_spr_i, g_aud_i, g_blt_i;   /* which of the engine's pointers matched (the first) */
static unsigned who_read_mask(uint32_t a){
    unsigned i, mk=0u;
    g_bpl_i=g_spr_i=g_aud_i=g_blt_i=-1;
    { unsigned bpu = (m.chipset.bplcon0 >> 12) & 7u;   /* a plane above BPU cannot be fetching (rev 4: the stale pointers of unused planes were the ambiguity's main source) */
      for(i=0;i<6 && i<bpu;i++) if((m.chipset.bpl_pt[i]&0x7FFFFu)==a) { mk|=1u<<P_BPL; g_bpl_i=(int8_t)i; break; } }
    if((m.chipset.cop_pc&0x7FFFFu)==a) mk|=1u<<P_COP;
    for(i=0;i<8;i++) if((m.chipset.spr_pt[i]&0x7FFFFu)==a) { mk|=1u<<P_SPR; g_spr_i=(int8_t)i; break; }
    for(i=0;i<4;i++) if((m.chipset.aud_ptr[i]&0x7FFFFu)==a) { mk|=1u<<P_AUD; g_aud_i=(int8_t)i; break; }
    if((m.chipset.dsk_pt&0x7FFFFu)==a) mk|=1u<<P_DSK;
    if (m.chipset.blt_busy) for(i=0;i<3;i++) if((m.chipset.blt_pt[i]&0x7FFFFu)==a) { mk|=1u<<P_BLT; g_blt_i=(int8_t)i; break; }
    return mk;
}
/* AT THE STEP'S END: an ambiguous read is attributed to the one candidate
 * whose matching pointer has MOVED off the address (an engine advances its
 * pointer right after its fetch; a stale pointer that merely equalled the
 * address stays put). Resolved this way: `resolved_amb`; still ambiguous
 * (none or several moved): counted and excluded. */
static unsigned long long resolved_amb; static unsigned long long both_moved; static unsigned long long resolved_to[P_N]; static unsigned long long resolved_loser[P_N][P_N];   /* [winner][loser] */
static unsigned sub_line_printed, sub_line_total;   /* every cross-participant event within a line is printed with its clock (cap 4096; the total is printed regardless) */
static uint8_t resolve_late(const ev_t *e){
    unsigned moved=0u, n=0u; uint8_t who=P_AMB;
    if ((e->mask>>P_BPL)&1u) { if ((m.chipset.bpl_pt[e->bpl_i]&0x7FFFFu)!=e->addr) { moved|=1u<<P_BPL; } }
    if ((e->mask>>P_COP)&1u) { if ((m.chipset.cop_pc&0x7FFFFu)!=e->addr) { moved|=1u<<P_COP; } }
    if ((e->mask>>P_SPR)&1u) { if ((m.chipset.spr_pt[e->spr_i]&0x7FFFFu)!=e->addr) { moved|=1u<<P_SPR; } }
    if ((e->mask>>P_AUD)&1u) { if ((m.chipset.aud_ptr[e->aud_i]&0x7FFFFu)!=e->addr) { moved|=1u<<P_AUD; } }
    if ((e->mask>>P_DSK)&1u) { if ((m.chipset.dsk_pt&0x7FFFFu)!=e->addr) { moved|=1u<<P_DSK; } }
    if ((e->mask>>P_BLT)&1u) { if ((m.chipset.blt_pt[e->blt_i]&0x7FFFFu)!=e->addr) { moved|=1u<<P_BLT; } }
    { unsigned k; for(k=0;k<P_N;k++) if(moved&(1u<<k)) { n++; who=(uint8_t)k; } }
    if (n==1u) { unsigned k; resolved_amb++; resolved_to[who]++; for(k=0;k<P_N;k++) if((e->mask&(1u<<k)) && k!=who) resolved_loser[who][k]++; return who; }
    if (n>=2u) both_moved++;
    return P_AMB;
}
static unsigned who_write_mask(uint32_t a){
    unsigned mk=0u;
    if (m.chipset.blt_busy && ((m.chipset.blt_d_addr&0x7FFFFu)==a || (m.chipset.blt_pt[3]&0x7FFFFu)==a)) mk|=1u<<P_BLT;   /* line mode's dot writes through blt_pt[3] (am_chipset.c:7025) */
    if((m.chipset.dsk_pt&0x7FFFFu)==a) mk|=1u<<P_DSK;
    return mk;
}
static uint8_t resolve(unsigned mk, int is_write){
    unsigned k, n=0u; uint8_t first=P_UNK;
    for(k=0;k<P_N;k++) if(mk&(1u<<k)) { n++; if(n==1u) first=(uint8_t)k; }
    if (n==0u) return P_UNK;
    if (n==1u) return first;
    (void)is_write;
    return P_AMB;   /* decided at the step's end by resolve_late */
}
static void count_amb(unsigned mk, int is_write){
    unsigned k, n=0u; uint8_t first=P_UNK, second=P_UNK;
    for(k=0;k<P_N;k++) if(mk&(1u<<k)) { n++; if(n==1u) first=(uint8_t)k; else if(n==2u) second=(uint8_t)k; }
    if (is_write) amb_write++; else amb_read++;
    amb_pair[first][second]++;
}
am_status_t dtp_sread16(const am_memory_t *mem, uint32_t address, uint16_t *out){
    am_status_t s = am_memory_storage_read16(mem, address, out);
    if (in_window) {
        uint32_t a = address & 0x7FFFEu; unsigned mk = who_read_mask(a); uint8_t w = resolve(mk, 0);
        if (ndma < 16384) { dma[ndma].cck=m.timing.cck; dma[ndma].who=w; dma[ndma].is_write=0; dma[ndma].is_cop=(uint8_t)((mk>>P_COP)&1u); dma[ndma].cop_state=m.chipset.cop_state; dma[ndma].mask=(uint8_t)mk; dma[ndma].bpl_i=g_bpl_i; dma[ndma].spr_i=g_spr_i; dma[ndma].aud_i=g_aud_i; dma[ndma].blt_i=g_blt_i; dma[ndma].addr=a; dma[ndma].val=*out; ndma++; } else dma_overflow++;
    }
    return s;
}
am_status_t dtp_swrite16(am_memory_t *mem, uint32_t address, uint16_t value){
    if (in_window) {
        uint32_t a = address & 0x7FFFEu; unsigned mk = who_write_mask(a); uint8_t w = resolve(mk, 1);
        uint8_t wk = (uint8_t)((((m.chipset.blt_d_addr&0x7FFFFu)==a)?1u:0u) | (((m.chipset.blt_pt[3]&0x7FFFFu)==a)?2u:0u) | ((m.chipset.blt_con1 & 0x0001u)?4u:0u));
        if (ndma < 16384) { dma[ndma].cck=m.timing.cck; dma[ndma].who=w; dma[ndma].is_write=1; dma[ndma].is_cop=0u; dma[ndma].mask=(uint8_t)mk; dma[ndma].wkind=wk; dma[ndma].bpl_i=-1; dma[ndma].spr_i=-1; dma[ndma].aud_i=-1; dma[ndma].blt_i=(int8_t)((mk>>P_BLT)&1u ? 3 : -1); dma[ndma].addr=a; dma[ndma].val=value; ndma++; } else dma_overflow++;
    }
    return am_memory_storage_write16(mem, address, value);
}
static void note_read(uint8_t who, uint32_t a, uint64_t cck){
    uint32_t w = a>>1; nread[who]++;
    if (who==P_BLT && lw_valid[w] && lw_who[w]==P_BLT) { uint64_t d=cck-lw_cck[w]; selfraw[bucket(d)]++; if (selfraw_min==0||d<selfraw_min) selfraw_min=d?d:1; }
    /* an unresolved read (P_AMB) takes part in RAW as reader "amb" and STAMPS the word (rev 4/5), so nothing it touches is dropped */
    if (lw_valid[w] && lw_who[w]!=who) { uint64_t d = cck - lw_cck[w]; int b=bucket(d); raw[lw_who[w]][who][b]++; if (rawmin[lw_who[w]][who]==0 || d<rawmin[lw_who[w]][who]) rawmin[lw_who[w]][who]=d?d:1;
        if (d<=227u) { sub_line_total++; if (sub_line_printed<4096u) { sub_line_printed++; printf("sub-line RAW %s->%s d=%llu addr=%05X cck=%llu\n", pname[lw_who[w]], pname[who], (unsigned long long)d, a, (unsigned long long)cck); } } }
    lr_cck[w]=cck; lr_who[w]=who; lr_valid[w]=1;
}
static uint8_t g_wkind;   /* the current write's kind, for the sub-line log */
static void note_write(uint8_t who, uint32_t a, uint64_t cck){
    uint32_t w = a>>1; nwrite[who]++;
    if (who==P_AMB) return;
    if (lr_valid[w] && lr_who[w]!=who) { uint64_t d = cck - lr_cck[w]; int b=bucket(d); war[lr_who[w]][who][b]++; if (warmin[lr_who[w]][who]==0 || d<warmin[lr_who[w]][who]) warmin[lr_who[w]][who]=d?d:1;
        if (d<=227u) { sub_line_total++; if (sub_line_printed<4096u) { sub_line_printed++; printf("sub-line WAR %s->%s d=%llu addr=%05X cck=%llu write=%s%s\n", pname[lr_who[w]], pname[who], (unsigned long long)d, a, (unsigned long long)cck, (g_wkind&1u)?"blt_d_addr":((g_wkind&2u)?"blt_pt[3]":"-"), (g_wkind&4u)?" LINE":""); } } }
    lw_cck[w]=cck; lw_who[w]=who; lw_valid[w]=1;
}
/* The phase comes from the Copper's own state AT the fetch (recorded in the
 * event): FETCH1 reads IR1, FETCH2 reads IR2 (am_chipset.c cop_tick, the state
 * advances after the read). Revision 2 kept a private phase flag, which
 * started on whatever word the window opened at and never resynchronised -
 * its Workbench decode was one word out of phase for the whole window. */
static void cop_decode(uint16_t val, uint8_t state){
    if (state != (uint8_t)AM_CHIPSET_COP_FETCH2) { cop_ir1=val; cop_phase=1; return; }
    if (!cop_phase) { cop_orphan_ir2++; return; }   /* an IR2 with no IR1 seen (the window opened mid-instruction) */
    cop_phase=0;
    if ((cop_ir1&1u)==0u) { unsigned off=(cop_ir1>>1)&0xFFu; cop_move++; cop_wr_reg[off]++; if ((cop_ir1&0x1FEu) < 0x080u) cop_move_blocked_ir++; if (off>=0x20u && off<=0x3Au && m.chipset.blt_busy) cop_blt_wr_busy++; if (off==0x4Bu && m.chipset.blt_busy) dmacon_wr_busy_cop++; if (off==0x2Cu) bltsize_wr_cop++; }
    else if ((val&1u)==0u) cop_wait++; else cop_skip++;
}
static void process_dma(unsigned i){
    ev_t *e=&dma[i];
    if (e->who==P_AMB) { if (!e->is_write) e->who=resolve_late(e); if (e->who==P_AMB) count_amb(e->mask, e->is_write); }
    if (e->is_write) { if(e->who==P_UNK) unk_write++; g_wkind=e->wkind; note_write(e->who,e->addr,e->cck); g_wkind=0u; }
    else { if(e->who==P_UNK) unk_read++; note_read(e->who,e->addr,e->cck); if (e->who==P_COP || (e->who==P_AMB && e->is_cop)) cop_decode(e->val, e->cop_state); }   /* the copper decode follows a fetch at cop_pc unless the step's end resolved it to ANOTHER engine (rev 6: 42 cop/blt reads on 4-plane were the blitter's) */
}
static void process_cpu(const am_bus_trace_record_t *r){
    uint32_t a = r->address & 0x00FFFFFFu;
    cpu_cycles++; if (r->cls == (uint8_t)AM_BUS_ACCESS_ESYNC) esync_cycles++;
    if (a >= 0xBFE000u && a <= 0xBFEFFFu) cia_a_acc++; else if (a >= 0xBFD000u && a <= 0xBFDFFFu) cia_b_acc++;
    if (a < 0x80000u) { if (r->width == (uint8_t)AM_BUS_WIDTH_BYTE) { cpu_byte_chip++; if (r->is_write) cpu_byte_wr++; else cpu_byte_rd++; return; } if (r->is_write) note_write(P_CPU, a&0x7FFFEu, r->cck); else note_read(P_CPU, a&0x7FFFEu, r->cck); }
    else if (a >= 0xDFF000u && a <= 0xDFF1FFu) { unsigned off=(a>>1)&0xFFu; if (r->is_write) { cpu_wr_reg[off]++; if (off>=0x20u && off<=0x3Au && step_busy_both) blt_reg_wr_busy++; if (off==0x4Bu && step_busy_both) dmacon_wr_busy_cpu++; if (off==0x2Cu) bltsize_wr_cpu++; }
        else { cpu_rd_reg[off]++; if (off==1u) { int col = (!m.chipset.blt_busy) ? 2 : (m.chipset.blt_zero ? 0 : 1); if (step_transition) { dmaconr_transition++; dmaconr_transition_col[col]++; dmaconr_transition_kind[step_transition_kind]++; dmaconr_joint[col][step_transition_kind]++; } if (col==2) dmaconr_idle++; else if (col==0) dmaconr_busy_zero1++; else dmaconr_busy_zero0++; } } }
}
int main(int argc, char **argv){
    FILE *f; uint32_t frames, from, last=0; uint64_t cck0=0; unsigned long long steps=0, dropped=0;
    if (argc<5) { fprintf(stderr,"usage: run_chipdep <rom> <adf> <frames> <from>\n"); return 2; }
    f=fopen(argv[1],"rb"); if(!f) return 2; if (fread(rom,1,sizeof rom,f)!=sizeof rom) return 2; fclose(f);
    f=fopen(argv[2],"rb"); if(!f) return 2; if (fread(med.bytes,1,sizeof med.bytes,f)!=sizeof med.bytes) return 2; fclose(f);
    frames=(uint32_t)atol(argv[3]); from=(uint32_t)atol(argv[4]);
    if (am_machine_init(&m)!=AM_OK) return 3; if (am_memory_load_rom(&m.memory,rom,(uint32_t)sizeof rom)!=AM_OK) return 3;
    if (am_machine_reset(&m)!=AM_OK) return 3; if (am_machine_disk_insert(&m,&med)!=AM_OK) return 3;
    if (am_bus_trace_attach(&m.bus, &tr, recs, 8192u)!=AM_OK) return 3;
    while (m.timing.frame < frames) {
        uint64_t c0=m.timing.cck; int busy0=m.chipset.blt_busy; int zero0=m.chipset.blt_zero;
        ndma=0u;
        if (am_machine_step(&m)!=AM_OK) return 4;
        if (in_window) {
            unsigned i=0, j=0; steps++;
            step_busy_both = (busy0 && m.chipset.blt_busy);
            if (step_busy_both) { blt_busy_cck += m.timing.cck-c0; blt_steps_busy++; if (m.chipset.dmacon & AM_CHIPSET_DMACON_BLTPRI) busy_steps_bltpri++; if (m.chipset.blt_d_pending) busy_steps_dpending++; if (m.chipset.blt_con1 & 0x0001u) { busy_steps_line++; if (m.chipset.blt_d_pending) busy_steps_line_dpending++; }
              if (!m.chipset.blt_d_pending) {   /* rev 15: why is nothing latched at this busy step's end? */
                  int line = (m.chipset.blt_con1 & 0x0001u) != 0; int has_src = (m.chipset.blt_con0 & 0x0E00u) != 0u; int used = (m.chipset.blt_con0 & 0x0100u) != 0u;
                  if (line) unl_line++; else if (!has_src && used) unl_donly++; else if (has_src && used) unl_sourced++; else unl_other++; } }
            step_transition = (busy0 != m.chipset.blt_busy) || (zero0 != m.chipset.blt_zero);
            step_transition_kind = (busy0 != m.chipset.blt_busy && zero0 != m.chipset.blt_zero) ? 2 : ((zero0 != m.chipset.blt_zero) ? 1 : 0);
            { unsigned long long b0 = bltsize_wr_cpu + bltsize_wr_cop; unsigned i2; int had_bltsize = 0;
              for (i2=0; i2<tr.count; i2++) if (tr.records[i2].kind==(uint8_t)AM_BUS_TRACE_CYCLE && tr.records[i2].is_write && ((tr.records[i2].address & 0x00FFFFFFu) == 0xDFF058u)) had_bltsize = 1;
              (void)b0;
              if (had_bltsize) { if (m.chipset.blt_mod[3] != 0u && m.chipset.blt_width > 1u && m.chipset.blt_height > 1u) bltsize_strided++;
                                 if (zero0 == 0 && m.chipset.blt_zero == 0) bltsize_zero_toggled_inside++; } }
            /* merge: DMA events (in order) and trace CYCLE records (in order); ties -> DMA first */
            while (i<ndma || j<tr.count) {
                if (j<tr.count && tr.records[j].kind!=(uint8_t)AM_BUS_TRACE_CYCLE) { j++; continue; }
                if (j>=tr.count || (i<ndma && dma[i].cck <= tr.records[j].cck)) { process_dma(i); i++; }
                else { process_cpu(&tr.records[j]); j++; }
            }
            dropped += tr.dropped;
        }
        tr.count=0u; tr.dropped=0u;
        if (m.timing.frame != last) { last=m.timing.frame; if (last==from) { in_window=1; cck0=m.timing.cck; } }
    }
    {
        unsigned long long cck=m.timing.cck-cck0; double nf=(double)(frames-from); int a,b,k;
        printf("sub-line events (<= 227 clocks, cross-participant, RAW+WAR): total=%u printed=%u\n", sub_line_total, sub_line_printed);
        printf("frames %u-%u: cck=%llu steps=%llu trace_dropped=%llu dma_overflow=%llu unknown_reads=%llu unknown_writes=%llu ambiguous_reads=%llu (after %llu resolved at the step's end by pointer movement — to bpl %llu, cop %llu, spr %llu, aud %llu, dsk %llu, blt %llu; %llu of the residue had both pointers moved) ambiguous_writes=%llu cpu_byte_chip_accesses(excluded from the tables)=%llu\n", from, frames, cck, steps, dropped, dma_overflow, unk_read, unk_write, amb_read, resolved_amb, resolved_to[P_BPL], resolved_to[P_COP], resolved_to[P_SPR], resolved_to[P_AUD], resolved_to[P_DSK], resolved_to[P_BLT], both_moved, amb_write, cpu_byte_chip);
        printf("ambiguous pairs:"); for(a=0;a<P_N;a++) for(b=0;b<P_N;b++) if(amb_pair[a][b]) printf(" %s/%s=%llu", pname[a], pname[b], amb_pair[a][b]); printf("\n");
        printf("resolved at the step's end, winner/loser:"); for(a=0;a<P_N;a++) for(b=0;b<P_N;b++) if(resolved_loser[a][b]) printf(" %s/%s=%llu", pname[a], pname[b], resolved_loser[a][b]); printf("\n");
        printf("CPU byte accesses to chip RAM (excluded): reads=%llu writes=%llu\n", cpu_byte_rd, cpu_byte_wr);
        printf("DMACONR reads per frame by blitter state (sampled at the step's end): busy&BZERO=1 %.1f, busy&BZERO=0 %.1f, idle %.1f (raw %llu / %llu / %llu; of which in a step that changed blt_busy or blt_zero, i.e. classified at the wrong end possibly: %llu — binned as BZERO=1 %llu, BZERO=0 %llu, idle %llu; by what changed in the step: only blt_busy %llu, only blt_zero %llu, both %llu; joint column x kind: BZERO=1 %llu/%llu/%llu, BZERO=0 %llu/%llu/%llu, idle %llu/%llu/%llu); BLTSIZE steps (CPU) with BLTDMOD!=0 and width>1 and height>1: %llu, with BZERO set and cleared inside the same step: %llu; CPU writes to $040-$074 in a step busy at both ends: %.2f per frame; BLTSIZE writes raw: CPU %llu, Copper %llu; DMACON ($096) writes while busy: CPU %llu (step busy at both ends), Copper %llu\n", dmaconr_busy_zero1/nf, dmaconr_busy_zero0/nf, dmaconr_idle/nf, dmaconr_busy_zero1, dmaconr_busy_zero0, dmaconr_idle, dmaconr_transition, dmaconr_transition_col[0], dmaconr_transition_col[1], dmaconr_transition_col[2], dmaconr_transition_kind[0], dmaconr_transition_kind[1], dmaconr_transition_kind[2], dmaconr_joint[0][0], dmaconr_joint[0][1], dmaconr_joint[0][2], dmaconr_joint[1][0], dmaconr_joint[1][1], dmaconr_joint[1][2], dmaconr_joint[2][0], dmaconr_joint[2][1], dmaconr_joint[2][2], bltsize_strided, bltsize_zero_toggled_inside, blt_reg_wr_busy/nf, bltsize_wr_cpu, bltsize_wr_cop, dmacon_wr_busy_cpu, dmacon_wr_busy_cop);
        { unsigned long long t=0; for(k=0;k<NB;k++) t+=selfraw[k]; printf("blitter self-RAW (the blitter reading a word it wrote itself): total=%.1f per frame min=%llu |", t/nf, selfraw_min); for(k=0;k<NB;k++) if(selfraw[k]) printf(" %s:%.1f", bname[k], selfraw[k]/nf); printf("\n"); }
        printf("chip RAM accesses per frame:"); for(k=0;k<P_N;k++) printf(" %s r=%.0f w=%.0f", pname[k], nread[k]/nf, nwrite[k]/nf); printf("\n");
        printf("blitter: busy step-clocks=%llu (%.1f%% of cck, step-granular) busy_steps=%llu of which with BLTPRI set=%llu, with a D word latched (blt_d_pending) at the step's end=%llu, in line mode=%llu (of which latched=%llu); unlatched busy step-ends by kind: line=%llu D-only(no source)=%llu sourced(D not the cycle's last slot)=%llu other=%llu\n", blt_busy_cck, 100.0*blt_busy_cck/cck, blt_steps_busy, busy_steps_bltpri, busy_steps_dpending, busy_steps_line, busy_steps_line_dpending, unl_line, unl_donly, unl_sourced, unl_other);
        printf("copper per frame: MOVE=%.1f WAIT=%.1f SKIP=%.1f (MOVE to <$080: %.1f; orphan IR2 at the window's start: %llu; MOVEs to $040-$074 with blt_busy at the step's end: %.2f per frame)\n", cop_move/nf, cop_wait/nf, cop_skip/nf, cop_move_blocked_ir/nf, cop_orphan_ir2, cop_blt_wr_busy/nf);
        printf("CPU bus cycles per frame=%.0f, of which ESYNC=%.1f; CIA-A accesses=%.1f CIA-B accesses=%.1f\n", cpu_cycles/nf, esync_cycles/nf, cia_a_acc/nf, cia_b_acc/nf);
        printf("RAW (write by ROW -> next read by COLUMN, per frame; min distance in cck):\n");
        for(a=0;a<P_N;a++) for(b=0;b<P_N;b++){ unsigned long long t=0; for(k=0;k<NB;k++) t+=raw[a][b][k]; if(!t) continue;
            printf("  %s->%s: total=%.1f min=%llu |", pname[a], pname[b], t/nf, rawmin[a][b]); for(k=0;k<NB;k++) if(raw[a][b][k]) { printf(" %s:%.1f(n=%llu)", bname[k], raw[a][b][k]/nf, raw[a][b][k]); } printf("\n"); }
        printf("WAR (read by ROW -> next write by COLUMN, per frame; min distance in cck):\n");
        for(a=0;a<P_N;a++) for(b=0;b<P_N;b++){ unsigned long long t=0; for(k=0;k<NB;k++) t+=war[a][b][k]; if(!t) continue;
            printf("  %s->%s: total=%.1f min=%llu |", pname[a], pname[b], t/nf, warmin[a][b]); for(k=0;k<NB;k++) if(war[a][b][k]) { printf(" %s:%.1f(n=%llu)", bname[k], war[a][b][k]/nf, war[a][b][k]); } printf("\n"); }
        { unsigned long long c_blt=0,c_aud=0,c_col=0,c_bpl=0,c_int=0,c_all=0,p_all=0,p_lo=0,p_col=0,p_spr=0,p_bpl=0,p_lc=0,p_blt=0; int o;
          for(o=0;o<256;o++){ c_all+=cpu_wr_reg[o]; p_all+=cop_wr_reg[o]; unsigned off=(unsigned)o*2u;
            if(off>=0x40u&&off<=0x74u){c_blt+=cpu_wr_reg[o]; p_blt+=cop_wr_reg[o];} if(off>=0xA0u&&off<=0xDFu)c_aud+=cpu_wr_reg[o]; if(off>=0x180u&&off<=0x1BFu){c_col+=cpu_wr_reg[o]; p_col+=cop_wr_reg[o];}
            if(off>=0xE0u&&off<=0xF6u){c_bpl+=cpu_wr_reg[o]; p_bpl+=cop_wr_reg[o];} if(off>=0x96u&&off<=0x9Eu)c_int+=cpu_wr_reg[o]; if(off<0x80u)p_lo+=cop_wr_reg[o]; if(off>=0x120u&&off<=0x17Fu)p_spr+=cop_wr_reg[o]; if(off>=0x80u&&off<=0x8Au)p_lc+=cop_wr_reg[o]; }
          { int q; printf("Copper MOVEs below $080, raw by offset:"); for(q=0;q<0x40;q++) if(cop_wr_reg[q]) printf(" $%03X=%llu", q*2, cop_wr_reg[q]); printf("\n"); }
          printf("register writes per frame, EXACT category totals: CPU all=%.2f blitter($040-$074)=%.2f audio($0A0-$0DF)=%.2f COLOR=%.2f BPLPT=%.2f INT/DMA($096-$09E)=%.2f | Copper all=%.2f <$080=%.2f COLOR=%.2f sprites=%.2f BPLPT=%.2f COPLC/JMP=%.2f blitter=%.2f | crossings(CPU+Copper>=$080)=%.2f\n",
            c_all/nf,c_blt/nf,c_aud/nf,c_col/nf,c_bpl/nf,c_int/nf,p_all/nf,p_lo/nf,p_col/nf,p_spr/nf,p_bpl/nf,p_lc/nf,p_blt/nf,(c_all+p_all-p_lo)/nf); }
        printf("register writes per frame (offset: cpu/cop), nonzero:\n ");
        for(k=0;k<256;k++) if(cpu_wr_reg[k]||cop_wr_reg[k]) printf(" $%03X:%.1f/%.1f", k*2, cpu_wr_reg[k]/nf, cop_wr_reg[k]/nf); printf("\n");
        printf("register reads per frame (offset: cpu), nonzero:\n ");
        for(k=0;k<256;k++) if(cpu_rd_reg[k]) printf(" $%03X:%.1f", k*2, cpu_rd_reg[k]/nf); printf("\n");
    }
    return 0;
}
