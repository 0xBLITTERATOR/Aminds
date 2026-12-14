R0589 Gate 3 fixtures (ADR-0095 D8; specs/unpaced_capacity.md revision 2, AU-5, F1). Model in force: Opus 5.5.

r0588_f_sota_capture.txt
  R0588's F row on the shipped image (kernel8-r0588-f-sota, the shipped bytes built as r0588-f), State of the Art, paced, no input; Francesco's
  capture logs/r0588_f_sota.log with its NUL bytes removed (the original was not edited; the copy was made by the session that ran R0588's reading).
  382 lines, CRLF, 55 status windows t=5..275, ratio 100 in every window.
  sha256 e88b7bfc68f90020b402ce046033f78f3391305a0eb8453f4277877333dd057a (pinned by inject_k_r0589.py and read_k_unpaced_r0589.py --selftest).
  Uses: F1, the idle pattern (read_k_unpaced_r0589.py --calibrate: every INPUT counter constant, the eleven idle counters growing); the base the AT-5
  injector turns into an unpaced capture (inject_k_r0589.py); the paced twin of the AU-8 cases.
