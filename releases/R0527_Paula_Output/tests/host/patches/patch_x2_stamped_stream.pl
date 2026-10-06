undef $/;
# R0527 Gate 3: re-homed from docs/gate0_scratch/x2_stamped_stream_and_defer.pl with ONE addition, the checkpoint line (every 2^20 samples
# the running stamped-stream hash is printed as "R0527-X2-CK <samples> <hash>"): Gate 0's X2 printed such checkpoints with a line the scratch
# copy on file did not carry (x2_results.txt: "+ the checkpoint line").
sub patch { my ($f, $subs) = @_; open(F, "<", $f) or die; my $t = <F>; close F;
  for my $p (@$subs) { my ($a, $b) = @$p; my $c = () = $t =~ /\Q$a\E/g; die "anchor [$a] found $c\n" if $c != 1; $t =~ s/\Q$a\E/$b/; }
  open(F, ">", $f) or die; print F $t; close F; }
my $root = shift;
# bus: hash every delivered sample with its stamps
patch("$root/src/machine/am_bus.c", [
 ['static void r27_init(void)', 'static unsigned long long g_r27_sh = 0xcbf29ce484222325ull; static unsigned long g_r27_sn;
static void r27_mix(unsigned long long v) { int i; for (i = 0; i < 8; i++) { g_r27_sh ^= (v >> (8 * i)) & 0xffu; g_r27_sh *= 0x100000001b3ull; } }
static void r27_dump2(void);   /* forward declaration: r27_init (below) registers r27_dump2 with atexit before the definition, and -Werror makes an undeclared use an error */
static void r27_init(void)'],
 ['atexit(r27_dump); } }', 'atexit(r27_dump); } }
static void r27_dump2(void) { fprintf(stderr, "R0527-X2 samples=%lu stamped_stream_hash=%016llx\n", g_r27_sn, g_r27_sh); }'],
 ['g_r27.init = 1; g_r27.min_free = 1000u; atexit(r27_dump);', 'g_r27.init = 1; g_r27.min_free = 1000u; atexit(r27_dump); atexit(r27_dump2);'],
 ['        bus->paula_ring_r++;        /* taken before the call: no sample twice, whatever on_sample does */',
  '        bus->paula_ring_r++;        /* taken before the call: no sample twice, whatever on_sample does */
        r27_mix(s.serial); r27_mix(((unsigned long long)s.frame << 32) | ((unsigned long long)s.vpos << 16) | s.hpos); r27_mix(((unsigned long long)(uint16_t)s.left << 16) | (uint16_t)s.right); g_r27_sn++; if ((g_r27_sn & 0xFFFFFul) == 0ul) fprintf(stderr, "R0527-X2-CK %lu %016llx\n", g_r27_sn, g_r27_sh);'],
]);
# exporter: optional deferred schedule
patch("$root/tools/refexport/refexport.c", [
 ['    if (am_machine_reset(&s->m) != AM_OK) { RX_DETACH(); return 3; }',
  '    if (am_machine_reset(&s->m) != AM_OK) { RX_DETACH(); return 3; }
#ifdef RX_NEW_MACHINE
    { static am_den_record_t r27_pool[64]; if (getenv("AMINDS_R27_DEFER") && am_bus_den_defer(&s->m.bus, r27_pool, 64u) != AM_OK) { RX_DETACH(); return 3; } }
#endif'],
]);
