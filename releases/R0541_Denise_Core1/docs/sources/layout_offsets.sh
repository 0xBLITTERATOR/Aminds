#!/usr/bin/env bash
# R0541 Gate 0 - the layout of the words ADR-0080 must place: sizeof/offsetof of am_denise_t, am_den_record_t, am_bus_t (host compile of the
# repository's own headers at the working tree's HEAD; the headers carry no host/board difference in these types: fixed-width members, 64-bit
# pointers on both). The cache line of a word is offset/64 inside its struct (the struct's own base alignment is a separate question: see
# the output's last section and G0 section 4.1). Writes nothing under the repository.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
OUT="$(mktemp -d)"; trap 'rm -rf "$OUT"' EXIT
cat > "$OUT/l.c" <<'EOC'
#include <stdio.h>
#include <stddef.h>
#include "aminds/am_denise.h"
#include "aminds/am_bus.h"
#include "aminds/am_present.h"
#include "aminds/am_machine.h"
#define P(t,m) printf("%-16s %-18s off %6zu size %5zu line64 %zu..%zu\n", #t, #m, offsetof(t,m), sizeof(((t*)0)->m), offsetof(t,m)/64, (offsetof(t,m)+sizeof(((t*)0)->m)-1)/64)
int main(void){
 printf("sizeof am_den_record_t %zu (mod 64 = %zu), am_den_row_t %zu, am_denise_t %zu, am_bus_t %zu, am_present_log_t %zu, am_machine_t %zu\n",
   sizeof(am_den_record_t), sizeof(am_den_record_t)%64, sizeof(am_den_row_t), sizeof(am_denise_t), sizeof(am_bus_t), sizeof(am_present_log_t), sizeof(am_machine_t));
 P(am_denise_t, bplcon0); P(am_denise_t, clx_work); P(am_denise_t, work_key); P(am_denise_t, clx_due); P(am_denise_t, due_key);
 P(am_denise_t, clx_last); P(am_denise_t, last_key); P(am_denise_t, last_serial); P(am_denise_t, replayed_serial);
 P(am_denise_t, ring); P(am_denise_t, ring_w); P(am_denise_t, ring_r); P(am_denise_t, rows_produced); P(am_denise_t, rows_dropped);
 P(am_denise_t, ring_overflow); P(am_denise_t, reset_instr_seen); P(am_denise_t, cont_serial);
 P(am_den_record_t, serial); P(am_den_record_t, closed); P(am_den_record_t, e); P(am_den_record_t, words); P(am_den_record_t, pa_n); P(am_den_record_t, pa);
 P(am_bus_t, den_open); P(am_bus_t, den_pending); P(am_bus_t, den_n_pending); P(am_bus_t, den_defer); P(am_bus_t, den_serial);
 P(am_bus_t, paula_ring_r); P(am_bus_t, step_close_first);
 P(am_machine_t, drive); P(am_machine_t, denise); P(am_machine_t, den_rec); P(am_machine_t, den_closed); P(am_machine_t, paula);
 printf("am_machine_t members around the Denise image: denise ends at %zu (mod 64 = %zu); den_rec starts at %zu (mod 64 = %zu)\n",
   offsetof(am_machine_t, denise) + sizeof(am_denise_t), (offsetof(am_machine_t, denise) + sizeof(am_denise_t)) % 64,
   offsetof(am_machine_t, den_rec), offsetof(am_machine_t, den_rec) % 64);
 printf("denise starts at %zu (mod 64 = %zu, mod 128 = %zu)\n", offsetof(am_machine_t, denise), offsetof(am_machine_t, denise) % 64, offsetof(am_machine_t, denise) % 128);
 printf("memory: 256 records = %zu B; 257 rows = %zu B; 512 rows = %zu B; a 512-row ring replaces 2 rows: am_denise_t would be %zu B\n",
   (size_t)256*sizeof(am_den_record_t), (size_t)257*sizeof(am_den_row_t), (size_t)512*sizeof(am_den_row_t), sizeof(am_denise_t) - 2*sizeof(am_den_row_t) + (size_t)512*sizeof(am_den_row_t));
 printf("AM_DEN_RING=%u AM_PRES_ROWS=%u AM_PRES_SAMPLES=%u\n", AM_DEN_RING, AM_PRES_ROWS, AM_PRES_SAMPLES);
 return 0; }
EOC
cc -std=c11 -O0 -I"$ROOT/include" "$OUT/l.c" -o "$OUT/l" && "$OUT/l"
