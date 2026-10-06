undef $/;
my $f = shift; open(F, "<", $f) or die; my $t = <F>; close F;
sub rep { my ($a, $b) = @_; my $c = () = $t =~ /\Q$a\E/g; die "anchor [$a] found $c\n" if $c != 1; $t =~ s/\Q$a\E/$b/; }
my $hdr = <<'H';
#include "aminds/am_paula.h"
#include <stdio.h>
#include <stdlib.h>
static struct { unsigned long calls, calls_open, calls_closed, s_open, s_closed, max_pend_post, max_pend_deliver, max_pa_n, max_rs_gap, rs_cur, rs_total, closes, max_entries_open_pending; unsigned min_free; int init; } g_r27;
static void r27_dump(void) { fprintf(stderr, "R0527-X1 calls=%lu calls_on_open_record=%lu calls_on_closed_record=%lu samples_from_open=%lu samples_from_closed=%lu max_pending_after_process=%lu max_pending_at_delivery=%lu min_free_slots=%u max_pa_n_at_close=%lu closes=%lu reset_only_records=%lu max_reset_only_between_barriers=%lu max_unprocessed_entries_in_open_at_call=%lu\n", g_r27.calls, g_r27.calls_open, g_r27.calls_closed, g_r27.s_open, g_r27.s_closed, g_r27.max_pend_post, g_r27.max_pend_deliver, g_r27.min_free, g_r27.max_pa_n, g_r27.closes, g_r27.rs_total, g_r27.max_rs_gap, g_r27.max_entries_open_pending); }
static void r27_init(void) { if (!g_r27.init) { g_r27.init = 1; g_r27.min_free = 1000u; atexit(r27_dump); } }
H
chomp $hdr; rep('#include "aminds/am_paula.h"', $hdr);
rep('        st = am_paula_process(p, rec, rec->pa_n, am_paula_ring_free(p, bus->paula_ring_r));',
'        r27_init(); { unsigned fr = am_paula_ring_free(p, bus->paula_ring_r); uint64_t pr0 = p->samples_produced; unsigned long un = (unsigned long)(rec->pa_n - (p->cursor.serial == rec->serial ? p->cursor.entry : 0u)); int was_closed = rec->closed; if (fr < g_r27.min_free) g_r27.min_free = fr; g_r27.calls++; if (was_closed) g_r27.calls_closed++; else { g_r27.calls_open++; if (un > g_r27.max_entries_open_pending) g_r27.max_entries_open_pending = un; }
        st = am_paula_process(p, rec, rec->pa_n, fr);
        { unsigned long d = (unsigned long)(p->samples_produced - pr0); unsigned long pend = (unsigned long)(p->samples_produced - bus->paula_ring_r); if (was_closed) g_r27.s_closed += d; else g_r27.s_open += d; if (pend > g_r27.max_pend_post) g_r27.max_pend_post = pend; } }');
my $a2 = '    while (am_paula_sample_at(bus->paula, bus->paula_ring_r, &s)) {';
rep($a2, '    r27_init(); { unsigned long pend = (unsigned long)(bus->paula->samples_produced - bus->paula_ring_r); if (pend > g_r27.max_pend_deliver) g_r27.max_pend_deliver = pend; }' . "\n" . $a2);
my $a3 = '    bus->step_close_any = 1u;';
rep($a3, $a3 . "\n" . '    r27_init(); g_r27.closes++; if (rec->pa_n > g_r27.max_pa_n) g_r27.max_pa_n = rec->pa_n; if (rec->reset_only) { g_r27.rs_total++; g_r27.rs_cur++; if (g_r27.rs_cur > g_r27.max_rs_gap) g_r27.max_rs_gap = g_r27.rs_cur; } else g_r27.rs_cur = 0;');
open(F, ">", $f) or die; print F $t; close F;
