# R0459 — host checks

- `valk_host_check.c`: runs the guest on the host model; Paula's per-channel period and volume against the score at every frame, and the stereo tap to a WAV. Build: `gcc -std=c17 -O2 -Iinclude -Itests/execution -o valk_host valk_host_check.c <build>/libaminds_machine.a`, run `valk_host <build>/valkyries68k.bin out.wav`.
- `goertzel_pitch_check.py`: pitch checks on that WAV.
