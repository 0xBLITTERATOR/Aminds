# R0006 — Release-Specific Documentation

R0006 introduces **no new ADR**. CLR.L, NOT.L and SWAP are exact
instances of the shape ADR-0007 ("Introducing the {mask, match,
handler} Opcode Dispatch Table," R0005) already pre-authorized in its
own "Future Implications" section: *"every new instruction this
project decodes is expected to add exactly one row and one static
handler function to this same table."* Nothing in this Release
revisits a previously-deferred architectural question the way R0005's
dispatch-table introduction did against R0004's declined-table
posture — this Release simply exercises the mechanism ADR-0007 already
established, three more times.

The one genuine scope decision this Release makes — implementing only
the `.L`, Dn-direct forms of CLR/NOT, deferring `.B`/`.W` and any
memory-addressing mode — is recorded as a spec
(`specs/register_only_l_only_scope.md`), not an ADR, since it is a
scope decision (what's in this Release) rather than an architecture
decision (how the existing mechanism works), mirroring how R0005's
`AM_CPU_SR_X` deferral was recorded in `condition_code_register.md`
rather than as an ADR.
