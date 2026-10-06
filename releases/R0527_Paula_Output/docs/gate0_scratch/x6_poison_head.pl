undef $/;
# R0527 Gate 2 revision 2 (note 3): the FIFTH patch - the head-poison control of T-TAIL. Where x6_poison_tail.pl overwrites the DEAD tail
# pa[pa_n..15] (entries Paula must never read), this overwrites the LIVE head: the entries she is about to process,
# pa[cursor.entry..pa_n-1] of the record under her cursor, before every am_paula_process call. A run that still passes would mean the
# poison has no power against a reader of a dead entry; a run that ends at once means it has.
my $f = shift; open(F, "<", $f) or die; my $t = <F>; close F;
my $a = '        st = am_paula_process(p, rec, rec->pa_n, fr);';
my $c = () = $t =~ /\Q$a\E/g; die "anchor $c\n" if $c != 1;
my $b = '        /* R0527-X6 CONTROL: poison the LIVE head - the entries she is about to read */
        if (rec->serial == p->cursor.serial) { unsigned k_; for (k_ = p->cursor.entry; k_ < rec->pa_n; k_++) memset(&rec->pa[k_], 0xA5, sizeof rec->pa[k_]); }
' . $a;
$t =~ s/\Q$a\E/$b/; open(F, ">", $f) or die; print F $t; close F;
