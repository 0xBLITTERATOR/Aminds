# R0384 — Tests

**None added, none changed**, and nothing in `verify` broke.

The function code is observable only in a group-0 frame, which no host
test constructs. The instrument that does is `tools/frame_sweep.sh`, and
its figure went from 1,022 divergences to zero.
