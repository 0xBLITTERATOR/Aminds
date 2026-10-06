undef $/;
# R0527 T-IDLE (A1.D2; Gate 0's X3): the idle shortcut removed - machine_paula_idle always false, so am_bus_paula_sync runs at the end of
# every step. One line before the function's return.
my $f = shift; open(F, "<", $f) or die; my $t = <F>; close F;
my $a = "static int machine_paula_idle(const am_machine_t *m)\n{\n    return m->paula.cursor.serial == m->bus.den_serial";
my $c = () = $t =~ /\Q$a\E/g; die "anchor found $c time(s), want 1\n" if $c != 1;
my $b = "static int machine_paula_idle(const am_machine_t *m)\n{\n    if (1) { return 0; }   /* R0527 X3: never idle */\n    return m->paula.cursor.serial == m->bus.den_serial";
$t =~ s/\Q$a\E/$b/; open(F, ">", $f) or die; print F $t; close F;
