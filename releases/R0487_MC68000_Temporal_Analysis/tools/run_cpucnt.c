/*
 * run_cpucnt.c - RESEARCH ONLY (R0487). For a frame window: steps, STOP
 * steps, and the CPU bus cycles ACTUALLY GRANTED, taken from the bus trace
 * (AM_BUS_TRACE_CYCLE records, R0396's instrument), not from the documented
 * r+w; plus how many of those cycles read the two registers the demo polls
 * (VHPOSR $DFF006/$DFF004 and DMACONR $DFF002) and any custom register.
 * The trace buffer is drained after every step so nothing is dropped.
 * A STOP step is a step that advanced exactly one CCK with the CPU stopped
 * both before and after it (the waking interrupt-entry step is NOT a STOP
 * step by this definition).
 */
#include <stdio.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
static am_machine_t m; static am_disk_medium_t med; static uint8_t rom[262144];
static am_bus_trace_t tr; static am_bus_trace_record_t recs[4096];
int main(int argc, char **argv){
    FILE *f; uint32_t frames, from, last=0; int in=0;
    unsigned long long steps=0, stops=0, cycles=0, arb=0, uncond=0, esync=0, reads_custom=0, reads_vhpos=0, reads_dmaconr=0, writes_custom=0, waits=0, steals=0, dropped=0;
    uint64_t cck0=0;
    if (argc<5) return 2;
    f=fopen(argv[1],"rb"); if(!f) return 2; if (fread(rom,1,sizeof rom,f)!=sizeof rom) return 2; fclose(f);
    f=fopen(argv[2],"rb"); if(!f) return 2; if (fread(med.bytes,1,sizeof med.bytes,f)!=sizeof med.bytes) return 2; fclose(f);
    frames=(uint32_t)atol(argv[3]); from=(uint32_t)atol(argv[4]);
    if (am_machine_init(&m)!=AM_OK) return 3; if (am_memory_load_rom(&m.memory,rom,(uint32_t)sizeof rom)!=AM_OK) return 3;
    if (am_machine_reset(&m)!=AM_OK) return 3; if (am_machine_disk_insert(&m,&med)!=AM_OK) return 3;
    if (am_bus_trace_attach(&m.bus, &tr, recs, 4096u)!=AM_OK) return 3;
    while (m.timing.frame < frames) {
        int stopped_before = m.cpu.stopped; uint64_t c0 = m.timing.cck; uint32_t i;
        if (am_machine_step(&m)!=AM_OK) return 4;
        if (in) {
            steps++;
            if (stopped_before && m.cpu.stopped && m.timing.cck - c0 == 1u) stops++;
            for (i=0;i<tr.count;i++) {
                if (tr.records[i].kind != (uint8_t)AM_BUS_TRACE_CYCLE) continue;
                cycles++; waits += tr.records[i].waits; steals += tr.records[i].steal_wait;
                if (tr.records[i].cls == (uint8_t)AM_BUS_ACCESS_ARBITRATED) arb++; else if (tr.records[i].cls == (uint8_t)AM_BUS_ACCESS_ESYNC) esync++; else uncond++;
                { uint32_t a = tr.records[i].address & 0x00FFFFFFu;
                  if (a >= 0xDFF000u && a <= 0xDFF1FFu) {
                      if (tr.records[i].is_write) writes_custom++; else reads_custom++;
                      if (!tr.records[i].is_write && (a == 0xDFF004u || a == 0xDFF006u)) reads_vhpos++;
                      if (!tr.records[i].is_write && a == 0xDFF002u) reads_dmaconr++;
                  } }
            }
            dropped += tr.dropped;
        }
        tr.count = 0u; tr.dropped = 0u;
        if (m.timing.frame != last) { last=m.timing.frame; if (last==from) { in=1; cck0=m.timing.cck; } }
    }
    { unsigned long long cck=m.timing.cck-cck0; double nf=(double)(frames-from);
      printf("frames %u-%u: cck=%llu steps=%llu (cck/step=%.2f) stop_steps=%llu (%.1f%%)\n", from, frames, cck, steps, (double)cck/steps, stops, 100.0*stops/steps);
      printf("  granted CPU bus cycles=%llu (one per %.2f cck; %.0f per frame; %.0f per second at 50 frames/s) dropped=%llu\n", cycles, (double)cck/cycles, cycles/nf, cycles/nf*50.0, dropped);
      printf("  of which custom-register reads=%llu (%.1f%%): VPOSR/VHPOSR=%llu (%.1f%%), DMACONR=%llu (%.1f%%); custom-register writes=%llu (%.1f%%)\n",
        reads_custom, 100.0*reads_custom/cycles, reads_vhpos, 100.0*reads_vhpos/cycles, reads_dmaconr, 100.0*reads_dmaconr/cycles, writes_custom, 100.0*writes_custom/cycles);
      printf("  access class: ARBITRATED=%llu (%.1f%%) UNCONDITIONED=%llu (%.1f%%) ESYNC=%llu (%.1f%%)\n", arb, 100.0*arb/cycles, uncond, 100.0*uncond/cycles, esync, 100.0*esync/cycles);
      printf("  grant-loop clocks: parity waits=%llu steals=%llu (%.1f%% of cck spent in the grant loop)\n", waits, steals, 100.0*(waits+steals)/cck); }
    return 0;
}
