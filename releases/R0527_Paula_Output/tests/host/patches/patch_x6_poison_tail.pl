undef $/;
my $f = shift; open(F, "<", $f) or die; my $t = <F>; close F;
my $a = '        st = am_paula_process(p, rec, rec->pa_n, fr);';
my $c = () = $t =~ /\Q$a\E/g; die "anchor $c\n" if $c != 1;
my $b = '        /* R0527-X6 POISON: the unwritten tail of Paula\'s list is dead; she must never read past pa_n */
        { unsigned k_; for (k_ = rec->pa_n; k_ < AM_PA_ENTRY_CAP; k_++) memset(&rec->pa[k_], 0xA5, sizeof rec->pa[k_]); }
' . $a;
$t =~ s/\Q$a\E/$b/; open(F, ">", $f) or die; print F $t; close F;
