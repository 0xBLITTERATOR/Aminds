# Bare-Metal Target Validation — Not Applicable

Host-side correctness fix. Note for a future target release: the check
this adds makes the dispatch index's construction independent of how
an `am_cpu_t` arrives, which is the property a bare-metal image
restoring state from storage would need. Bare-Metal Target Validation
on physical hardware is performed by Francesco alone.
