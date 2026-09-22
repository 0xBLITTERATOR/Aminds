#include <stdio.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
extern unsigned long long g_fl_site[6], g_fl_calls[6], g_fl_runs, g_fl_clocks, g_fl_quiet_clocks, g_fl_maxrun;
static am_machine_t m; static am_disk_medium_t med; static uint8_t rom[262144];
int main(int argc, char **argv){
    FILE *f; uint32_t frames, from, last=0; unsigned long long s0[6]={0}, k0[6]={0}, r0=0,c0=0,q0=0; uint64_t cck0=0;
    if (argc<5) return 2;
    f=fopen(argv[1],"rb"); if(!f) return 2; if (fread(rom,1,sizeof rom,f)!=sizeof rom) return 2; fclose(f);
    f=fopen(argv[2],"rb"); if(!f) return 2; if (fread(med.bytes,1,sizeof med.bytes,f)!=sizeof med.bytes) return 2; fclose(f);
    frames=(uint32_t)atol(argv[3]); from=(uint32_t)atol(argv[4]);
    if (am_machine_init(&m)!=AM_OK) return 3; if (am_memory_load_rom(&m.memory,rom,(uint32_t)sizeof rom)!=AM_OK) return 3;
    if (am_machine_reset(&m)!=AM_OK) return 3; if (am_machine_disk_insert(&m,&med)!=AM_OK) return 3;
    while (m.timing.frame < frames) {
        if (am_machine_step(&m)!=AM_OK) return 4;
        if (m.timing.frame != last) { last=m.timing.frame;
            if (last==from) { int i; for(i=0;i<6;i++) { s0[i]=g_fl_site[i]; k0[i]=g_fl_calls[i]; } r0=g_fl_runs; c0=g_fl_clocks; q0=g_fl_quiet_clocks; cck0=m.timing.cck; g_fl_maxrun=0; } }
    }
    { unsigned long long nf=frames-from, cck=m.timing.cck-cck0;
      printf("frames %u-%u: cck=%llu runs=%llu (%.1f/frame) clocks_replayed=%llu (%.1f%% of cck) quiet_clocks=%llu (%.1f%% of replayed) mean_run=%.1f max_run=%llu\n",
        from, frames, cck, g_fl_runs-r0, (double)(g_fl_runs-r0)/nf, g_fl_clocks-c0, 100.0*(g_fl_clocks-c0)/cck, g_fl_quiet_clocks-q0, 100.0*(g_fl_quiet_clocks-q0)/(double)(g_fl_clocks-c0), (double)(g_fl_clocks-c0)/(double)(g_fl_runs-r0), g_fl_maxrun);
      printf("  flush CALLS per frame (empty runs included): input_write=%.1f overflow=%.1f clxdat_read=%.1f line_boundary=%.1f sync=%.1f\n",
        (double)(g_fl_calls[1]-k0[1])/nf,(double)(g_fl_calls[2]-k0[2])/nf,(double)(g_fl_calls[3]-k0[3])/nf,(double)(g_fl_calls[4]-k0[4])/nf,(double)(g_fl_calls[5]-k0[5])/nf);
      printf("  flush sites per frame: input_write=%.1f overflow=%.1f clxdat_read=%.1f line_boundary=%.1f sync=%.1f\n",
        (double)(g_fl_site[1]-s0[1])/nf,(double)(g_fl_site[2]-s0[2])/nf,(double)(g_fl_site[3]-s0[3])/nf,(double)(g_fl_site[4]-s0[4])/nf,(double)(g_fl_site[5]-s0[5])/nf); }
    return 0;
}
