undef $/;
sub patch { my ($f, $subs) = @_; open(F, "<", $f) or die; my $t = <F>; close F;
  for my $p (@$subs) { my ($a, $b) = @$p; my $c = () = $t =~ /\Q$a\E/g; die "anchor [$a] found $c\n" if $c != 1; $t =~ s/\Q$a\E/$b/; }
  open(F, ">", $f) or die; print F $t; close F; }
my ($root, $blind) = @ARGV;
patch("$root/tools/refexport/refexport.c", [
 ['static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t line_index, uint64_t hash)
{
    rx_state_t *s = (rx_state_t *)ctx;',
  'static unsigned long long g_r27_bc = 0xcbf29ce484222325ull; static unsigned long long g_r27_bn;
static void r27_bc_dump(void) { fprintf(stderr, "R0527-X4 barrier_chain=%016llx n=%llu\n", g_r27_bc, g_r27_bn); }
static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t line_index, uint64_t hash)
{
    rx_state_t *s = (rx_state_t *)ctx;
    { int i; unsigned long long w[3]; w[0] = frame; w[1] = ((unsigned long long)vpos << 48) ^ line_index; w[2] = hash;
      if (g_r27_bn == 0) atexit(r27_bc_dump);
      for (i = 0; i < 3; i++) { int j; for (j = 0; j < 8; j++) { g_r27_bc ^= (w[i] >> (8 * j)) & 0xffu; g_r27_bc *= 0x100000001b3ull; } }
      g_r27_bn++; }'],
]);
if ($blind) {
 patch("$root/src/machine/am_paula.c", [
  ['            pa_stage_output(e, &out);
            for (x = 0u; x < 4u; x++) {
                if (out.side[x] == (uint8_t)AM_AUDIO_SIDE_LEFT) {
                    left += (int32_t)out.sample[x];
                } else {
                    right += (int32_t)out.sample[x];
                }
            }
            pa_filter(p, (int16_t)left, (int16_t)right, &fl, &fr);',
   '            /* R0527-X4: PAULA-BLIND - the stage\'s arithmetic is not run; a zero sample is produced */
            (void)out; (void)x; (void)left; (void)right; (void)pa_stage_output; (void)pa_filter; fl = 0; fr = 0;'],
 ]);
}
