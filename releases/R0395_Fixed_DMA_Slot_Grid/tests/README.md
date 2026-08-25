# R0395 — Tests

New suite `test_chipset_slot_grid.c`, wired into `verify`.

The one that matters is
`test_no_fixed_channel_ever_takes_a_cpu_cycle`: it asserts the
structural property that DECIDES F-13, so the resolution is a test the
chosen reading passes and the rejected one fails, rather than a
preference between two labels.

The last test asks the grid to answer for every CCK of the longest line
either machine profile produces - possible only because R0394 made an
NTSC machine composable.
