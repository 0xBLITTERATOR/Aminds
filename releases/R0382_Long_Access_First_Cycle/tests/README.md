# R0382 — Tests

**None added, none changed**, and nothing in `verify` broke.

The behaviour is observable only when a long access at a predecrement
operand faults, which no host test exercises. The instrument that does
is `tools/frame_sweep.sh`, and its figure went from 1,694 divergences to
zero.
