# R0355 — Migration Catalog (ADR-0016 D8/C2, spec Sec 6)

The enumeration this Release's Gate 0 required, produced EMPIRICALLY:
the new core was built with no test migrated, every suite was run, and
the failures WERE the catalog (the method ADR-0016's own Gate 2 pass 2
used to measure the blast radius). Measured at that step:

- **59 failing suites** of 118, **700 failing test functions**,
  **1,410 failing assertions** — the full blast radius, larger than the
  ADR's 421-function figure because that figure counted only functions
  grep-coupled to the retired range check, while the empirical run also
  catches the sign-extension/size-bit proofs and the API-contract tests
  that failed for the map's other reasons (masking, conventions, the
  storage sextet's new host-API errors).

## Classes, as migrated

- **(a) failure-atomicity** — the dominant class. Each function keeps
  its address, its execute call and its assertions; one
  `memfault_fail_address(<the address the old range check rejected>)`
  line is armed before the execute and disarmed after. 703 functions
  across 62 files carry an armed fault in the final tree (the 700
  runtime-catalogued, plus the three compile-stage sites migrated
  first, plus the new suite's own harness self-test).
- **(b) API-contract rewrites** — tests that asserted the OLD memory
  contract itself: the read16/read32 out-of-range rejections
  (test_cpu_instruction_cycle.c, test_cpu_reset.c) are rewritten as
  the new contracts (every address accepted; unmapped reads $0000);
  the storage-sextet same-bounds block (test_machine_timed_bus.c) is
  rewritten as the U6 host-API errors; the interim-edge boundary-fetch
  test rides chip RAM's real edge with the rejection injected.
- **(c) renames and stale text** — `memory.data` -> the two windows in
  4 state-equality helpers and 38 determinism `memcmp` sites and 2
  big-endian byte probes; every comment and CHECK message that stated
  the 1 KB store as present fact was normalized to name the injection
  (the 8 surviving mentions are deliberate past-tense history).

## The even-EA rule (discovered mid-migration, 69 functions)

69 word/long-size functions used ODD failing addresses (0x3FF-style,
or odd wrapped pd/push targets). Under the interim core those tests
passed for a reason their names do not state: the odd EA raised
ADDRESS ERROR (R0272+), the exception's own frame push at the wrapped
SSP hit the range check, and THAT failure propagated. On the map the
frame push lands in a silently-ignoring window, the exception
completes, and the named "read failure" never happens. They were
re-expressed at EVEN effective addresses with the fault armed there —
each now fails in exactly the operand access its name claims, and the
address-error path keeps its own 15 dedicated suites.

## Armed functions, file by file

One row per migrated function: the armed masked address(es), or the
armed nth-call counter. Generated from the sources at freeze.


### test_cpu_abcd_sbcd.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_abcd_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFF | - |
| test_sbcd_pd_source_read_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFF | - |

### test_cpu_add.c — 76 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_add_l_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_ai_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_ai_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFC | - |
| test_add_l_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFC | - |
| test_add_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_di_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_ix_dn_uses_data_register_as_index_long_sized | 0x20100 | - |
| test_add_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_ix_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_add_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_add_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_aw_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_add_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_add_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_add_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_add_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_add_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_add_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_b_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFF | - |
| test_add_w_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_add_b_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFF | - |
| test_add_w_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_add_b_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_add_b_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_add_w_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_addi.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_addi_l_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_addi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_addi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_addq.c — 12 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_addq_l_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_b_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_l_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_b_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_l_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_b_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_l_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_b_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_l_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_b_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_addq_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_address_error.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_raise_address_error_pc_push_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFC | - |

### test_cpu_addx_subx.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_addx_l_pd_source_read_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFC | - |
| test_addx_l_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFC | - |
| test_subx_l_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFC | - |

### test_cpu_and.c — 79 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_and_l_ai_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_ai_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_ai_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_b_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_l_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_ix_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_ix_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_and_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_aw_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_l_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_and_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_b_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_and_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_aw_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_b_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_and_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_and_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_and_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_and_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_and_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_and_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_and_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |

### test_cpu_andi.c — 5 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_andi_l_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_andi_ccr_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_andi_sr_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_andi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_andi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_asl.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_asl_w_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_asr.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_asr_w_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_bcc.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_bcc_word_extension_still_read_when_not_taken | 0x400 | - |
| test_bcc_word_extension_read_failure_when_taken | 0x400 | - |

### test_cpu_bchg.c — 16 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_bchg_imm_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_ai_destination_operation_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_pi_operation_failure_leaves_cpu_and_a0_completely_unchanged | 0xFFFFFFFF | - |
| test_bchg_pd_operation_failure_leaves_cpu_and_a0_completely_unchanged | 0xFFFFFF | - |
| test_bchg_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_imm_ai_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_imm_ai_destination_operation_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_imm_pi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_imm_pd_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_imm_di_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_imm_ix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_imm_aw_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bchg_imm_al_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |

### test_cpu_bclr.c — 16 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_bclr_imm_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_ai_destination_operation_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_pi_operation_failure_leaves_cpu_and_a0_completely_unchanged | 0xFFFFFFFF | - |
| test_bclr_pd_operation_failure_leaves_cpu_and_a0_completely_unchanged | 0xFFFFFF | - |
| test_bclr_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_imm_ai_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_imm_ai_destination_operation_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_imm_pi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_imm_pd_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_imm_di_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_imm_ix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_imm_aw_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_imm_al_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bclr_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |

### test_cpu_bra.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_bra_word_extension_read_failure_leaves_cpu_untouched | 0x400 | - |

### test_cpu_bset.c — 16 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_bset_imm_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_ai_destination_operation_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_pi_operation_failure_leaves_cpu_and_a0_completely_unchanged | 0xFFFFFFFF | - |
| test_bset_pd_operation_failure_leaves_cpu_and_a0_completely_unchanged | 0xFFFFFF | - |
| test_bset_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_imm_ai_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_imm_ai_destination_operation_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_imm_pi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_imm_pd_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_imm_di_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_imm_ix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_imm_aw_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_imm_al_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_bset_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |

### test_cpu_bsr_rts.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_bsr_write_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_bsr_extension_word_read_failure_leaves_cpu_untouched | 0x400 | - |
| test_rts_read_failure_leaves_cpu_untouched | 0x400 | - |

### test_cpu_btst.c — 20 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_btst_imm_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_pi_read_failure_does_not_increment_a0 | 0xFFFFFFFF | - |
| test_btst_pd_read_failure_does_not_decrement_a0 | 0xFFFFFF | - |
| test_btst_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_imm_ai_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_imm_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_imm_pi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_imm_pd_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_imm_di_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_imm_ix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_imm_aw_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_imm_al_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_pcdi_source_read_failure_leaves_cpu_completely_unchanged | 0x8150 | - |
| test_btst_pcix_source_read_failure_leaves_cpu_completely_unchanged | 0x8170 | - |
| test_btst_imm_pcdi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_btst_imm_pcix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |

### test_cpu_chk.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_chk_raise_exception_failure_leaves_cpu_completely_unchanged | 0xFFFFFF | - |
| test_chk_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |

### test_cpu_clr.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_clr_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |

### test_cpu_cmp.c — 52 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_cmp_l_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_b_ai_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_ai_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_l_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_b_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_l_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_cmp_b_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFF | - |
| test_cmp_w_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_cmp_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_l_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_cmp_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_b_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_cmp_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_cmp_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_b_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_w_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_cmp_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_cmp_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_cmp_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x412 | - |
| test_cmp_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x410 | - |
| test_cmp_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmp_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmp_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_cmpi_l_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_cmpi.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_cmpi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_cmpi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_cmpm.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_cmpm_l_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_cmpm_l_destination_read_failure_leaves_source_postincrement_standing | 0x3FE | - |

### test_cpu_dbcc.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_dbcc_extension_word_read_failure_when_condition_true | 0x400 | - |
| test_dbcc_extension_word_read_failure_when_condition_false | 0x400 | - |

### test_cpu_divu_divs.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_divu_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |

### test_cpu_eor.c — 36 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_eor_l_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_b_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_l_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_b_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_l_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_b_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_l_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_eor_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_b_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_eor_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_eor_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eor_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eor_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_eori.c — 5 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_eori_l_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_eori_ccr_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eori_sr_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_eori_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_eori_l_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_exception.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_raise_exception_pc_push_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFF | - |
| test_rte_sr_pop_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_rte_pc_pop_failure_leaves_cpu_completely_unchanged | 0x3FC | - |

### test_cpu_interrupt.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_frame_write_failure_propagates_and_leaves_the_mask_un_updated | 0xFFFFFF | - |
| test_sr_write_failure_inherits_the_disclosed_partial_frame_behavior | 0xFFFFFE | - |

### test_cpu_jmp_jsr.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_jmp_di_extension_word_read_failure_leaves_cpu_untouched | 0x400 | - |
| test_jsr_write_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |

### test_cpu_lea.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_lea_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_lea_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_link_unlk.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_link_displacement_read_failure_leaves_cpu_untouched | 0x400 | - |
| test_link_push_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_unlk_pop_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_lsl.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_lsl_w_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_lsr.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_lsr_w_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_move.c — 105 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_move_l_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_b_ai_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_ai_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_b_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_w_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_l_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_l_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_b_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_b_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_w_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_l_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_move_l_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFE | - |
| test_move_b_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFF | - |
| test_move_w_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_move_b_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFF | - |
| test_move_w_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged | 0xFFFFFE | - |
| test_move_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_l_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_l_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_b_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_b_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_w_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_w_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_l_ix_dn_uses_data_register_as_index_long_sized | 0x20100 | - |
| test_move_l_ix_dn_uses_address_register_as_index_long_sized | 0x20100 | - |
| test_move_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_l_dn_ix_uses_data_register_as_index_long_sized | 0x20100 | - |
| test_move_l_dn_ix_uses_address_register_as_index_long_sized | 0x20100 | - |
| test_move_l_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_l_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_b_ix_dn_uses_data_register_as_index_long_sized | 0x20100 | - |
| test_move_b_ix_dn_uses_address_register_as_index_long_sized | 0x20100 | - |
| test_move_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_ix_dn_uses_data_register_as_index_long_sized | 0x20100 | - |
| test_move_w_ix_dn_uses_address_register_as_index_long_sized | 0x20100 | - |
| test_move_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_b_dn_ix_uses_data_register_as_index_long_sized | 0x20100 | - |
| test_move_b_dn_ix_uses_address_register_as_index_long_sized | 0x20100 | - |
| test_move_b_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_b_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_w_dn_ix_uses_data_register_as_index_long_sized | 0x20100 | - |
| test_move_w_dn_ix_uses_address_register_as_index_long_sized | 0x20100 | - |
| test_move_w_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_w_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_l_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_move_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_l_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_move_l_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_l_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_b_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_move_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_move_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_b_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_move_b_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_b_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_w_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_move_w_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_w_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_l_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_l_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_b_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_w_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_b_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_b_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_move_w_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_w_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_move_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_move_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_move_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_move_l_pcix_dn_uses_data_register_as_index_long_sized | 0x20002 | - |
| test_move_l_pcix_dn_uses_address_register_as_index_long_sized | 0x20002 | - |
| test_move_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x422 | - |
| test_move_b_pcix_dn_uses_data_register_as_index_long_sized | 0x20002 | - |
| test_move_b_pcix_dn_uses_address_register_as_index_long_sized | 0x20002 | - |
| test_move_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x422 | - |
| test_move_w_pcix_dn_uses_data_register_as_index_long_sized | 0x20002 | - |
| test_move_w_pcix_dn_uses_address_register_as_index_long_sized | 0x20002 | - |
| test_move_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x422 | - |
| test_move_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_move_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |

### test_cpu_move_ccr.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_move_ccr_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_move_sr.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_move_sr_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_move_sr_dest_ai_write_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_movem.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_movem_ai_register_list_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_movem_ai_mid_loop_failure_leaves_earlier_registers_transferred | 0x400 | - |
| test_movem_pi_an_update_committed_only_after_full_success | 0x400 | - |

### test_cpu_movem_long.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_movem_l_re_pd_write_order_is_low_word_first_high_word_second | 0x400 | - |

### test_cpu_movem_write.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_movem_re_ai_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_movem_re_ai_mid_loop_failure_leaves_earlier_writes_committed | 0x400 | - |
| test_movem_re_pd_mid_loop_failure_leaves_an_completely_uncommitted | 0xFFFFFE | - |

### test_cpu_movep.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_movep_w_er_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_movep_w_re_write_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_movep_w_re_mid_transfer_failure_leaves_earlier_byte_committed | 0x400 | - |

### test_cpu_mulu_muls.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_mulu_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |

### test_cpu_nbcd.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_nbcd_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |

### test_cpu_neg.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_neg_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |

### test_cpu_negx.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_negx_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |

### test_cpu_not.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_not_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |

### test_cpu_or.c — 83 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_or_l_ai_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_ai_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_ai_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_b_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_l_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_ix_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_ix_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_or_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_aw_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_l_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_or_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_b_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_or_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_aw_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_b_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_or_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_or_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_or_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_or_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_or_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_or_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_or_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |

### test_cpu_ori.c — 5 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_ori_l_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_ori_ccr_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_ori_sr_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_ori_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_ori_l_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_pea.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_pea_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_pea_di_push_failure_leaves_a7_and_cpu_completely_unchanged | 0xFFFFFE | - |
| test_pea_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_rol.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_rol_w_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_ror.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_ror_w_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_roxl.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_roxl_w_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_roxr.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_roxr_w_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_rtr.c — 2 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_rtr_ccr_pop_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_rtr_pc_pop_failure_leaves_cpu_completely_unchanged | 0x3FC | - |

### test_cpu_sub.c — 88 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_sub_l_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_dn_ai_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_ai_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_ai_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_dn_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |
| test_sub_w_dn_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_sub_l_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_pi_dn_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_dn_pi_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFC | - |
| test_sub_l_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFC | - |
| test_sub_b_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFF | - |
| test_sub_w_pd_dn_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_sub_b_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFF | - |
| test_sub_w_dn_pd_read_failure_leaves_cpu_completely_unchanged | 0xFFFFFE | - |
| test_sub_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_di_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_di_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_ix_dn_uses_data_register_as_index_long_sized | 0x20100 | - |
| test_sub_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_sub_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_sub_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_sub_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_aw_dn_sign_extends_high_addresses | 0xFF8000 | - |
| test_sub_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_sub_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_dn_aw_sign_extends_high_addresses | 0xFF8000 | - |
| test_sub_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_sub_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_sub_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_sub_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_sub_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_sub_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged | 0x402 | - |
| test_sub_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_sub_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_sub_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |

### test_cpu_subi.c — 3 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_subi_l_immediate_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |
| test_subi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x3FE | - |
| test_subi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_subq.c — 12 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_subq_l_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_b_ai_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_l_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_b_pi_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_l_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_b_pd_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_l_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_b_di_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_l_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_b_ix_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_aw_extension_word_read_failure_leaves_cpu_completely_unchanged | 0x400 | - |
| test_subq_al_address_word_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_cpu_tas.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_tas_ai_read_failure_leaves_cpu_and_memory_completely_unchanged | 0x400 | - |

### test_cpu_timing_exposure.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_a_failing_memory_access_leaves_the_cpu_untouched | 0x400 | - |

### test_cpu_trap.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_trap_via_dispatch_leaves_cpu_completely_unchanged_on_failure | 0xFFFFFF | - |

### test_cpu_tst.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_tst_l_ai_destination_read_failure_leaves_cpu_completely_unchanged | 0x3FE | - |

### test_machine_timed_bus.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_bench_memory_without_a_bus_behaves_exactly_as_before | 0x40 | - |

### test_memory_map.c — 1 function(s)

| function | fail_address | fail_nth |
|---|---|---|
| test_memfault_harness_self_test | 0x100,0x202 | 2 |
