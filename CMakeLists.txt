cmake_minimum_required(VERSION 3.20)
project(Aminds
    VERSION 0.1.0
    DESCRIPTION "Aminds - Virtual Amiga Platform (R0001: Project Foundation)"
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Werror)

# --- R0583 (ADR-0094 D3, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; specs/neon_paths.md revision 4, NP-5.1, NP-5.4,
# his Q4 a) - THE NEON KERNELS ARE THE HOST DEFAULT ON AN aarch64 HOST. Two hand-written AArch64 units (src/machine/am_den_neon.S,
# am_pa_neon.S) join the machine libraries' sources, and AM_SIMD_NEON is a PRIVATE definition of EVERY target that assembles them (the loop
# at the end of this file), never add_compile_definitions: a harness that compiles am_denise.c or am_paula.c itself stays scalar (NP-2.2).
# -DAMINDS_SIMD_NEON=OFF builds the scalar contract (the second T-ORACLE build). An x86 host cannot assemble AArch64 and builds the scalar
# text only; asking for the kernels there is refused (a stale option must not silently do nothing).
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
    set(R0583_NEON_HOST ON)
else()
    set(R0583_NEON_HOST OFF)
endif()
option(AMINDS_SIMD_NEON "R0583 (ADR-0094): the machine libraries assemble the NEON kernels (default ON on an aarch64 host; OFF = the scalar contract)" ${R0583_NEON_HOST})
if(AMINDS_SIMD_NEON AND NOT R0583_NEON_HOST)
    message(FATAL_ERROR "R0583: AMINDS_SIMD_NEON=ON needs an aarch64 host (this host is ${CMAKE_SYSTEM_PROCESSOR}); configure with -DAMINDS_SIMD_NEON=OFF")
endif()
if(AMINDS_SIMD_NEON)
    enable_language(ASM)
endif()
message(STATUS "R0583 simd: ${AMINDS_SIMD_NEON}")

# --- R0001 placeholder target ----------------------------------------------
# Proves the toolchain and build system work end-to-end.
add_executable(amcheck src/bootstrap/amcheck.c)
# R0401: amcheck now reports figures it computes from the machine model
# rather than a release string that had been stale for 400 releases, so
# it links the model. The link line sits below, after aminds_machine is
# defined.

# --- R0002 Machine Skeleton --------------------------------------------------
# Architectural placeholder subsystems (CPU, Memory, Timing, Chipset) plus
# the am_machine_t coordinator. No historical Amiga behavior. See
# releases/R0002_Machine_Skeleton/specs/machine_skeleton_architecture.md.
add_library(aminds_machine STATIC
    src/machine/am_cpu.c
    src/machine/am_memory.c
    src/machine/am_timing.c
    src/machine/am_chipset.c
    # R0518 (ADR-0066): Denise's process - the per-clock line record replayed
    # one line behind, the collision delta, the row ring.
    src/machine/am_denise.c
    # R0519 (ADR-0067): Paula's output process - the audio output stage (clamp,
    # side map, mix, ADR-0045 A1's filter and its state) fed by the line
    # record's TAP and RESET entries, and the sample ring the bus delivers.
    src/machine/am_paula.c
    # R0406 (ADR-0022): the 8520 CIA chip core - one model, two
    # chipset-owned instances. A participant translation unit, and
    # therefore covered by tests/check_bus_discipline.sh's own extended
    # per-participant grep.
    src/machine/am_cia.c
    # R0420 (ADR-0034 D3): the Virtual CIA-A keyboard-receive model. It is
    # the guest-observable contract of the keyboard - the FIFO, the
    # handshake state machine and the special stream - and when bound to a
    # CIA it clocks its bytes through R0419's serial receiver. The golden
    # reference it is checked against stays in tests/, never here.
    src/machine/am_kbd_model.c
    # R0471 (ADR-0034 A1 / ADR-0055 A1, ratified 2026-09-19): the
    # controller-port pointing/switch model - the sibling of am_kbd_model,
    # and here for the same reason. ADR-0034 D2's invariant, "No physical
    # input driver directly changes CIA state", means the mouse needs a
    # MODEL and not a driver that pokes the three port seams. It holds no
    # phase of its own: it reads the live phase from joy_cnt's low two bits
    # through am_chipset_custom_read, so a machine reset needs no
    # notification and no special case.
    src/machine/am_pointing_model.c
    # R0462 (ADR-0061): DF0, the internal floppy drive - the mechanism,
    # the MFM encoder and the cyclic decoder. A participant translation
    # unit (enter_one_cck ticks it once per colour clock), and therefore
    # covered by tests/check_bus_discipline.sh's checks (2) and (3).
    src/machine/am_drive.c
    src/machine/am_bus.c
    src/machine/am_machine.c
)
target_include_directories(aminds_machine PUBLIC include)
# R0583 (ADR-0094 D3): the two kernels, BEFORE R0541's get_target_property below, so every library built from R0541_MACHINE_SOURCES
# (the cores, xd, tsan, d32 and tp libraries) assembles them too and gets AM_SIMD_NEON from the loop at the end of this file
if(AMINDS_SIMD_NEON)
    target_sources(aminds_machine PRIVATE src/machine/am_den_neon.S src/machine/am_pa_neon.S)
endif()
# R0401 - see the note at add_executable(amcheck) above.
target_link_libraries(amcheck PRIVATE aminds_machine)

# --- R0541 (ADR-0080 D2.3, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; specs/denise_core1_host.md 2.7,
# 2.9) - THE CORES LIBRARIES. The same sources plus src/machine/am_cores.c, compiled with AM_CORES (Denise's replay on a worker; default
# images never define it, D2.1). Three -D sets, each a PUBLIC definition so that no consumer is compiled without the layout the library
# has (N-10): aminds_machine_cores (AM_CORES: every cores proof but T-SWITCH, the Oracle runs, refexport_cores), aminds_machine_cores_switch
# (AM_CORES AM_CORES_SWITCH: T-SWITCH alone), aminds_machine_cores_check (AM_CORES AM_CORES_CHECK, the test-only predicate checks: T-LIVE,
# T-STALL and T-QUEUE (d) alone). On an aarch64 host they are built with -mno-outline-atomics, so the collision lock is the ldaxr/stxr loop
# the Cortex-A72 runs (D5.3); aminds_machine_cores_check_outline is the check library WITHOUT it, for T-LIVE's one run on the default form.
# The option AMINDS_MACHINE_CORES (default OFF) builds aminds_machine itself with AM_CORES, for the whole frozen suite against the ON machine
# (Gate 4 (c), releases/R0541_Denise_Core1/tests/host/run_suite_cores_on.sh; not part of verify).
option(AMINDS_MACHINE_CORES "R0541 (ADR-0080 D2.3): build aminds_machine with AM_CORES, for the ON-suite sitting; OFF = the default library" OFF)
get_target_property(R0541_MACHINE_SOURCES aminds_machine SOURCES)
include(CheckCCompilerFlag)
set(R0541_ATOMICS_FLAG "")
if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
    check_c_compiler_flag(-mno-outline-atomics R0541_HAVE_NO_OUTLINE_ATOMICS)
    if(R0541_HAVE_NO_OUTLINE_ATOMICS)
        set(R0541_ATOMICS_FLAG -mno-outline-atomics)
    endif()
endif()
foreach(_v cores cores_switch cores_check cores_check_outline cores_switch_check)
    add_library(aminds_machine_${_v} STATIC ${R0541_MACHINE_SOURCES} src/machine/am_cores.c)
    target_include_directories(aminds_machine_${_v} PUBLIC include)
endforeach()
target_compile_definitions(aminds_machine_cores PUBLIC AM_CORES)
target_compile_definitions(aminds_machine_cores_switch PUBLIC AM_CORES AM_CORES_SWITCH)
target_compile_definitions(aminds_machine_cores_check PUBLIC AM_CORES AM_CORES_CHECK)
target_compile_definitions(aminds_machine_cores_check_outline PUBLIC AM_CORES AM_CORES_CHECK)
# R0555 (ADR-0085 D10.5, D11: T-CLX's SWITCH+CHECK case, P1 at the read after S -> P) - the seventh cores library, linked by R0555's T-CLX alone
target_compile_definitions(aminds_machine_cores_switch_check PUBLIC AM_CORES AM_CORES_SWITCH AM_CORES_CHECK)
target_compile_options(aminds_machine_cores_switch_check PRIVATE ${R0541_ATOMICS_FLAG})
target_compile_options(aminds_machine_cores PRIVATE ${R0541_ATOMICS_FLAG})
target_compile_options(aminds_machine_cores_switch PRIVATE ${R0541_ATOMICS_FLAG})
target_compile_options(aminds_machine_cores_check PRIVATE ${R0541_ATOMICS_FLAG})
set(R0541_FLAGS_cores "aminds_machine_cores: AM_CORES ${R0541_ATOMICS_FLAG} ${CMAKE_BUILD_TYPE} ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
set(R0541_FLAGS_cores_switch "aminds_machine_cores_switch: AM_CORES AM_CORES_SWITCH ${R0541_ATOMICS_FLAG} ${CMAKE_BUILD_TYPE} ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
set(R0541_FLAGS_cores_check "aminds_machine_cores_check: AM_CORES AM_CORES_CHECK ${R0541_ATOMICS_FLAG} ${CMAKE_BUILD_TYPE} ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
set(R0541_FLAGS_cores_switch_check "aminds_machine_cores_switch_check: AM_CORES AM_CORES_SWITCH AM_CORES_CHECK ${R0541_ATOMICS_FLAG} ${CMAKE_BUILD_TYPE} ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
set(R0541_FLAGS_cores_check_outline "aminds_machine_cores_check_outline: AM_CORES AM_CORES_CHECK (outline atomics, the compiler's default) ${CMAKE_BUILD_TYPE} ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
if(AMINDS_MACHINE_CORES)
    target_sources(aminds_machine PRIVATE src/machine/am_cores.c)
    target_compile_definitions(aminds_machine PUBLIC AM_CORES)
    target_compile_options(aminds_machine PRIVATE ${R0541_ATOMICS_FLAG})
endif()
message(STATUS "R0541 cores libraries: ${R0541_ATOMICS_FLAG}; aminds_machine with AM_CORES: ${AMINDS_MACHINE_CORES}")

# --- R0570 (ADR-0091 D3.3, RATIFIED by Francesco 2026-11-24, "a: sì, ratifico (Recommended)"; specs/external_drives_machine.txt 1.2) - THE
# XD LIBRARIES: the same sources as aminds_machine and aminds_machine_cores, compiled with AM_EXT_DRIVES (DF1-DF3 as machine profiles; the
# default library and every default image never define it, D3.1). Each -D set PUBLIC, as the cores libraries' are, so no consumer is compiled
# with another layout. aminds_machine_xd_check adds AM_EXT_DRIVES_CHECK (test-only, as AM_CORES_CHECK): the merged word's invariant asserted at
# every colour clock's entry (spec 6.3). No existing target changes.
add_library(aminds_machine_xd STATIC ${R0541_MACHINE_SOURCES})
target_include_directories(aminds_machine_xd PUBLIC include)
target_compile_definitions(aminds_machine_xd PUBLIC AM_EXT_DRIVES)
add_library(aminds_machine_xd_check STATIC ${R0541_MACHINE_SOURCES})
target_include_directories(aminds_machine_xd_check PUBLIC include)
target_compile_definitions(aminds_machine_xd_check PUBLIC AM_EXT_DRIVES AM_EXT_DRIVES_CHECK)
add_library(aminds_machine_cores_xd STATIC ${R0541_MACHINE_SOURCES} src/machine/am_cores.c)
target_include_directories(aminds_machine_cores_xd PUBLIC include)
target_compile_definitions(aminds_machine_cores_xd PUBLIC AM_CORES AM_EXT_DRIVES)
target_compile_options(aminds_machine_cores_xd PRIVATE ${R0541_ATOMICS_FLAG})

# --- R0103 CPU Memory API const Correctness -----------------------------
# am_cpu_execute_instruction and every opcode handler's own `memory`
# parameter changed from `const am_memory_t *` to `am_memory_t *`,
# removing the ~55 now-unnecessary `(am_memory_t *)memory` casts that had
# accumulated across every write-direction handler since R0022 (BSR)/
# R0026 (MOVE.L Dn,(An)). Pure signature refactor, zero behavioral
# change - verified by the full pre-existing test suite passing with an
# identical total check count before and after (Manifest Sec 7.2, "No
# Magic": the old `const` no longer described any real call site).
# No new ADR. See releases/R0103_CPU_Memory_Const_Correctness/specs/.
#
# R0416 (ADR-0031 Decision 9) RETIRES THIS NOTE'S CONCLUSION BY NAME.
# What stood here read: "am_cpu_reset, resolve_conditional_branch, and
# resolve_dbcc correctly remain `const am_memory_t *` - they genuinely
# only read Memory." It was true for 313 releases and is now false, and
# the reason is architectural rather than a change of taste: R0416 gives
# the model its FIRST MEMORY-WRITING DMA CHANNEL. A timed read asks the
# bus for a cycle, the cycle advances machine time, machine time ticks
# the chipset, and the chipset's disk channel writes a word into chip
# RAM at its own DMA slot. So those three paths CAN, through
# arbitration, cause a write to Memory - they no longer "genuinely only
# read" it, and `const` there would describe the function's intent
# rather than what calling it can cause.
#
# The correction is exactly R0103's own shape in reverse, and stayed
# that small: FOURTEEN signatures across four translation units and four
# public headers (ADR-0031 D9 enumerates every one), zero casts added,
# zero behaviour changed - verified by the full pre-existing suite
# passing with an identical check count before and after, which is the
# same evidence R0103 offered for the same claim. The storage-write
# discipline that replaces the lost type guarantee is guarded by
# tests/check_bus_discipline.sh's FOURTH check.

# R0355 (spec Sec 9, ADR-0016 B2/C10, condition P1-R4): am_memory_t is now
# ~768 KiB, and host test suites keep machine instances on the stack, as
# they always have. The measured worst frame is ~3.0 MiB (composed
# machines side by side); this guard catches pathological growth well
# beyond that without breaking the measured legitimate cases. Host
# stacks must be >= 8 MiB (the Linux default - see the test-running
# notes). Applies to every target defined below this line - the test
# tree - not to the machine library above.
if(AMINDS_MACHINE_CORES)
    # R0541 (ADR-0080 D2.3, C4, C-C; SPEC 6 (c): "a test whose assertion is specific to the OFF layout is amended, not skipped"; ADR-0080
    # RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): amended where it lives, under the ON option ONLY. The guard
    # above was set just over three OFF machines in one frame (3 x 1,486,032 = 4,458,096 < 4,500,000; R0559, ADR-0041 A1 D8 T6: 3 x 1,486,048
    # = 4,458,144 < 4,500,000, still); the ON machine is 5,060,736 B (unchanged at R0559), so the
    # same three-machine frame is 15,182,208 B: the guard is scaled by the same headroom (1.0094) to 15,325,000. The default configure keeps
    # 4,500,000, unchanged.
    add_compile_options(-Wframe-larger-than=15325000)
else()
    add_compile_options(-Wframe-larger-than=4500000)
endif()

add_executable(test_machine_skeleton tests/machine/test_machine_skeleton.c)
target_link_libraries(test_machine_skeleton PRIVATE aminds_machine)

# --- R0003 CPU Reset Sequence -------------------------------------------------
# First real CPU behavior: the MC68000 register file and RESET exception
# sequence, plus the interim Memory backing store it reads from. See
# releases/R0003_CPU_Reset_Sequence/specs/.
add_executable(test_cpu_reset tests/machine/test_cpu_reset.c)
target_link_libraries(test_cpu_reset PRIVATE aminds_machine)

# --- R0004 CPU Instruction Cycle ----------------------------------------------
# First real instruction fetch-decode-execute cycle: am_cpu_execute_instruction,
# decoding exactly one instruction (NOP), plus the 16-bit Memory accessors it
# needs for opcode fetch. See releases/R0004_CPU_Instruction_Cycle/specs/.
add_executable(test_cpu_instruction_cycle tests/machine/test_cpu_instruction_cycle.c)
target_link_libraries(test_cpu_instruction_cycle PRIVATE aminds_machine)

# --- R0005 CPU Instruction Decoding --------------------------------------------
# Second decoded instruction (MOVEQ), the {mask, match, handler} opcode dispatch
# table (ADR-0007), and the first live CCR (N/Z/V/C) effects. See
# releases/R0005_CPU_Instruction_Decoding/specs/.
add_executable(test_cpu_moveq tests/machine/test_cpu_moveq.c)
target_link_libraries(test_cpu_moveq PRIVATE aminds_machine)

# --- R0006/R0104 CPU Register-Direct Instructions -------------------------------
# Three more decoded instructions sharing MOVEQ's dispatch/CCR shape but reading
# and transforming a register as their actual operand: CLR.L, NOT.L, SWAP. See
# releases/R0006_CPU_Register_Direct_Instructions/specs/. R0104: CLR.B/W, NOT.B/W
# - the byte/word second wave, approved by the 2026-08-14 architecture review as
# ordinary register-direct ISA breadth (same masking idiom MOVE's R0009 and ADD's
# R0013 established), scheduled opportunistically after SUB's own Displacement
# mechanism closed (R0102) and the const-correctness fix landed (R0103). No new
# ADR. See releases/R0104_CPU_Clr_Not_Byte_Word/specs/.
add_executable(test_cpu_clr tests/machine/test_cpu_clr.c)
target_link_libraries(test_cpu_clr PRIVATE aminds_machine)
add_executable(test_cpu_not tests/machine/test_cpu_not.c)
target_link_libraries(test_cpu_not PRIVATE aminds_machine)
add_executable(test_cpu_swap tests/machine/test_cpu_swap.c)
target_link_libraries(test_cpu_swap PRIVATE aminds_machine)

# --- R0007 CPU Sign Extension -------------------------------------------------
# EXT.W and EXT.L: two more opcode dispatch table rows for one Motorola
# mnemonic, sharing MOVEQ/CLR/NOT/SWAP's CCR shape. EXT.W is this project's
# first partial-register write (only the low word of Dn changes). See
# releases/R0007_CPU_Sign_Extension/specs/.
add_executable(test_cpu_ext tests/machine/test_cpu_ext.c)
target_link_libraries(test_cpu_ext PRIVATE aminds_machine)

# --- R0008/R0009/R0025-R0058 CPU Move (Dn,Dn; (An),Dn; Dn,(An); (An)+/-,Dn;
# (d16,An),Dn; Dn,(d16,An); (d8,An,Xn),Dn; Dn,(d8,An,Xn); (xxx).W,Dn; Dn,(xxx).W;
# (xxx).L,Dn; Dn,(xxx).L; (d16,PC),Dn; (d8,PC,Xn),Dn; #imm,Dn) -
# R0008: MOVE.L Dn,Dn, this project's first two-operand instruction (reads a
# source register, writes a different destination register). R0009: MOVE.B/W
# Dn,Dn, the same mnemonic's two-sided partial-width forms. R0025: MOVE.L
# (An),Dn, the CPU Architecture milestone's first memory-addressing-mode
# instruction (source fetched from Memory via an address register instead of
# directly from a Dn) - introduces read_address_register, the A7/usp/ssp-
# aliasing helper every future addressing mode using an An field will reuse.
# R0026: MOVE.L Dn,(An), the reverse direction - the destination is Memory
# instead of a register, this mnemonic's own first handler-initiated Memory
# write. R0027: MOVE.B/W (An),Dn, R0025's own byte/word second wave -
# introduces am_memory_read8/write8, the project's first byte-granular Memory
# primitive. R0028: MOVE.B/W Dn,(An), R0026's own byte/word second wave -
# completes the full read/write x byte/word/long matrix for plain Address
# Register Indirect MOVE. R0029: MOVE.L (An)+,Dn, the project's first
# Postincrement addressing instruction - introduces write_address_register,
# the write-side mirror of read_address_register, needed because
# postincrement is the first instruction to write a new value back into an
# opcode-selected An. R0030: MOVE.L Dn,(An)+, the reverse direction of
# postincrement - destination is Memory, postincremented after the write; a
# pure combination of R0026's own write-path discipline and R0029's own
# write_address_register, no new mechanism of its own. R0031: MOVE.B/W
# (An)+,Dn, R0029's own byte/word second wave - implements the real MC68000
# A7 byte-size postincrement exception (A7 advances by 2, not 1, staying
# word-aligned) for the first time. R0032: MOVE.B/W Dn,(An)+, R0030's own
# byte/word second wave - completes the full read/write x byte/word/long
# matrix for Postincrement addressing, reapplying the A7 exception on the
# write-back side. R0033: MOVE.L -(An),Dn, the project's first Predecrement
# addressing instruction - decrement-before-access, the mirror image of
# postincrement's own access-before-increment order; reuses
# read_address_register/write_address_register unchanged, no new helper
# needed at .L size. R0034: MOVE.L Dn,-(An), predecrement's own write
# direction - no new mechanism of its own (mirrors R0030's own finding for
# postincrement). R0035: MOVE.B/W -(An),Dn, predecrement's own byte/word
# second wave - implements the real MC68000 A7 byte-size predecrement
# exception with its own fresh, distinctly-named helper (NOT a reuse of
# R0031's postincrement_byte_amount, per R0033's own explicit reasoning).
# R0036: MOVE.B/W Dn,-(An), predecrement's own write-direction byte/word
# second wave - reapplies predecrement_byte_amount on write-back, closing
# the full read/write x byte/word/long matrix for ALL THREE addressing-mode
# mechanisms built so far (plain indirect, postincrement, predecrement).
# R0037: MOVE.L (d16,An),Dn, the project's first Address Register Indirect
# with Displacement instruction - a genuinely new addressing-mode mechanism
# (reads a second 16-bit extension word as a signed displacement, sign-
# extends it, and adds it to An before the Memory access), reusing the
# extension-word-reading primitive BRA/Bcc/DBcc already established but with
# a new downstream role (address computation, not branch target). No new
# ADR (32nd consecutive). R0038: MOVE.L Dn,(d16,An), the reverse direction -
# destination is Memory instead of a register, mirroring R0025/R0026's own
# "read then write" pattern; a pure combination of R0026's own write-path
# discipline and R0037's own extension-word/sign-extension mechanism, no new
# mechanism of its own. The second three-sibling non-collision proof in the
# project (against R0026/R0030/R0034's own already-real rows). R0039:
# MOVE.B/W (d16,An),Dn, Displacement's own byte/word second wave for the
# read direction (mirrors R0025->R0027's own pattern) - a three-way
# combination of R0037's own extension-word/sign-extension mechanism,
# am_memory_read8/read16, and R0009's own two-sided partial-width write
# idiom, introducing no new mechanism of its own (unlike R0027's/R0031's
# own byte-size second waves, which each introduced something new -
# reasoned through explicitly, not assumed). No new ADR (34th consecutive).
# R0040: MOVE.B/W Dn,(d16,An), Displacement's own write-direction byte/word
# second wave (mirrors R0026->R0028's own pattern), closing the FULL
# read/write x byte/word/long matrix for Displacement addressing - the
# FOURTH mechanism to reach this state. No new mechanism, confirmed via the
# same explicit-reasoning discipline R0039 established. No new ADR (35th
# consecutive). R0041: MOVE.L (d8,An,Xn),Dn, the project's FIFTH addressing-
# mode mechanism - Address Register Indirect with Index. The first
# extension word whose own BITS are decoded into sub-fields (index
# register type/number, W/L size, 8-bit displacement) rather than read as
# one atomic value; EA = An + Xn(sign-extended per its own size bit) +
# sign-extend(d8), a three-term sum. Bit layout verified against both the
# Motorola PRM and Musashi's own m68ki_get_ea_ix (the CPU_TYPE_IS_010_LESS
# branch, matching this project's real MC68000/A500 target - no 68020+
# scale field). No new ADR (36th consecutive) - the dispatch mechanism and
# CPU-Memory interaction are unaffected, only instruction-level decoding
# complexity is new. R0042: MOVE.L Dn,(d8,An,Xn), Indexed addressing's own
# write direction (mirrors R0025->R0026's own pattern), a pure combination
# of R0026's own write-path discipline and R0041's own extension-word-
# decode-plus-three-term-sum mechanism - no new mechanism of its own,
# confirmed via Gate 0. No new ADR (37th consecutive). R0043: MOVE.B/W
# (d8,An,Xn),Dn, Indexed addressing's own byte/word read wave (mirrors
# R0025->R0027's own pattern) - a four-way combination of R0041's own
# extension-word-decode-plus-three-term-sum mechanism, am_memory_read8/
# read16, and R0009's own two-sided partial-width write idiom, introducing
# no new mechanism of its own, confirmed via Gate 0 rather than assumed
# from R0039's own same-shaped precedent for a DIFFERENT mechanism
# (Displacement). No new ADR (38th consecutive). R0044: MOVE.B/W
# Dn,(d8,An,Xn), Indexed addressing's own write-direction byte/word wave
# (mirrors R0026->R0028's own pattern), closing the FULL read/write x
# byte/word/long matrix for Indexed addressing - the FIFTH mechanism to
# reach this state. No new mechanism (R0028's own source-narrowing idiom +
# R0042's own extension-word/three-term-sum mechanism). No new ADR (39th
# consecutive). R0045: MOVE.L (xxx).W,Dn, the project's SIXTH addressing-
# mode mechanism - Absolute Short. The first with NO base or index
# register at all: the extension word's own sign-extended value directly
# IS the effective address. First MASK shape with the low 3 bits FIXED
# (0xF1FF, not 0xF1F8) since there's no register operand to wildcard. No
# new ADR (40th consecutive). R0046: MOVE.L Dn,(xxx).W, Absolute Short's
# own write direction (mirrors R0025->R0026's own pattern) - no register
# read on EITHER side of this instruction, the first write-direction
# handler in the project with that property. ANOTHER new MASK shape:
# 0xFFF8 (only the source register wildcarded; the destination's own
# "register" AND mode fields are both entirely fixed, since Absolute
# Short as a destination has no register operand at all to vary). No new
# ADR (41st consecutive). R0047: MOVE.B/W (xxx).W,Dn, Absolute Short's own
# byte/word read wave (mirrors R0025->R0027/R0037->R0039/R0041->R0043's own
# analogous patterns) - re-confirmed, not assumed, that this introduces no
# new mechanism (am_memory_read8 already exists; Absolute Short has no A7
# exception at all, on either direction, since it has no register operand).
# The project's first FIVE-sibling non-collision proof against the
# byte/word-READ sibling set (R0027+R0031+R0035+R0039+R0043). No new ADR
# (42nd consecutive). R0048: MOVE.B/W Dn,(xxx).W, Absolute Short's own
# byte/word WRITE wave (mirrors R0026->R0028/R0038->R0040/R0042->R0044's own
# analogous patterns) - closes the FULL read/write x byte/word/long matrix
# for Absolute Short, the SIXTH mechanism to reach that state. Same MASK
# shape as R0046 (0xFFF8), only the size field substituted. Re-confirmed,
# not assumed, that this introduces no new mechanism. The project's first
# FIVE-sibling non-collision proof against the byte/word-WRITE sibling set
# (R0028+R0032+R0036+R0040+R0044). No new ADR (43rd consecutive). R0049:
# MOVE.L (xxx).L,Dn, the project's SEVENTH addressing-mode mechanism -
# Absolute Long (mode 111, register 001). A single am_memory_read32 call
# reads the 32-bit address directly (already big-endian, matching the real
# MC68000's own instruction-stream word order) - no sign-extension, no
# manual word assembly, only two fallible Memory operations. New pc+=6
# advancement amount (never used before). The project's first SIX-sibling
# non-collision proof (five .L-read siblings plus Absolute Short itself).
# No new ADR (44th consecutive). R0050: MOVE.L Dn,(xxx).L, the reverse
# direction of R0049 (mirrors R0025->R0026's own pattern) - no register read
# on EITHER side of this instruction, reusing R0046's own 0xFFF8 MASK shape
# with the sub-mode field changed to 001. The project's first SIX-sibling
# non-collision proof on the WRITE side. No new ADR (45th consecutive). R0051:
# MOVE.B/W (xxx).L,Dn, Absolute Long's own byte/word read wave (mirrors
# R0025->R0027/R0045->R0047's own analogous patterns) - re-confirmed, not
# assumed, that this introduces no new mechanism. The project's first
# SEVEN-sibling non-collision proof (five byte/word-read siblings plus
# Absolute Short's own real byte/word-read rows). No new ADR (46th
# consecutive). R0052: MOVE.B/W Dn,(xxx).L, Absolute Long's own byte/word
# WRITE wave (mirrors R0026->R0028/R0046->R0048's own analogous patterns) -
# closes the FULL read/write x byte/word/long matrix for Absolute Long, the
# SEVENTH mechanism to reach that state. Same MASK shape as R0050 (0xFFF8),
# only the size field substituted. Re-confirmed, not assumed, that this
# introduces no new mechanism. The project's first SEVEN-sibling
# non-collision proof on the WRITE side (five byte/word-write siblings plus
# Absolute Short's own real byte/word-write rows). No new ADR (47th
# consecutive). R0053: MOVE.L (d16,PC),Dn, the project's EIGHTH addressing-mode
# mechanism - Program Counter Indirect with Displacement (mode 111, register
# 010). Base = pc+2 (the extension word's own address), verified against
# Musashi's own m68ki_get_ea_pcdi before implementing. Reuses R0037's own
# sign-extend-and-add idiom with pc+2 substituted for An - no
# read_address_register call at all. Confirmed via Musashi's own opcode
# table that this mechanism has NO write direction on real MC68000 hardware
# (no move ... pcdi destination row exists anywhere) - a genuine first for
# this project, explicitly documented rather than silently deferred. The
# project's first EIGHT-sibling non-collision proof. No new ADR (48th
# consecutive). R0054: MOVE.B/W (d16,PC),Dn, PC-relative Displacement's own
# byte/word read wave (mirrors R0025->R0027/R0045->R0047/R0049->R0051's own
# analogous patterns) - completes PC-relative Displacement's own ENTIRE
# addressing-mode coverage (all three sizes, permanently read-only, since
# there is no write direction to wait for). Same MASK shape as R0053
# (0xF1FF), only the size field substituted. Re-confirmed, not assumed, that
# this introduces no new mechanism. The project's first EIGHT-sibling
# non-collision proof against the byte/word-READ sibling set. No new ADR
# (49th consecutive). R0055: MOVE.L (d8,PC,Xn),Dn, the project's NINTH
# addressing-mode mechanism - Program Counter Indirect with Index (mode 111,
# register 011). Combines R0041's own brief-extension-word decode/three-term
# sum with R0053's own pc+2 base for the first time - base value re-verified
# fresh via Musashi's own m68ki_get_ea_pcix (which calls the same
# m68ki_get_ea_ix R0041 is grounded in, passing REG_PC by value, captured
# before its own extension-word read advances it). Confirmed via Musashi's
# own opcode table that this mechanism ALSO has no write direction (checked
# fresh, not assumed to transfer from R0053). The project's first NINE-
# sibling non-collision proof. No new ADR (50th consecutive). R0056: MOVE.B/W
# (d8,PC,Xn),Dn, PC-relative Indexed's own byte/word read wave (mirrors
# R0025->R0027/R0045->R0047/R0049->R0051/R0053->R0054's own analogous
# patterns) - completes PC-relative Indexed's own ENTIRE addressing-mode
# coverage (all three sizes, permanently read-only, since there is no write
# direction to wait for - re-confirmed fresh at these sizes too). Same MASK
# shape as R0055 (0xF1FF), only the size field substituted. Re-confirmed, not
# assumed, that this introduces no new mechanism, including the mixed
# A7-aliasing case (base not applicable, index still can be A7). The
# project's first NINE-sibling non-collision proof against the byte/word-READ
# sibling set. No new ADR (51st consecutive). R0057: MOVE.L #imm,Dn, the
# project's TENTH and FINAL MOVE addressing-mode mechanism - Immediate (mode
# 111, register 100), established at .L size, read direction. The FIRST
# addressing-mode handler with NO effective address to compute at all - the
# extension words themselves ARE the operand's own value (verified via
# Musashi's own m68ki_read_imm_32, called directly, not through any
# m68ki_get_ea_* function) - and the FIRST with only ONE fallible Memory
# operation total, rather than every prior mode's own two-plus. No write
# direction, for a THIRD distinct reason in the project's history (no address
# to write to at all, not merely forbidden by hardware convention). The
# project's first NINE-sibling non-collision proof, MOVE's own largest and
# final. No new ADR (52nd consecutive) despite the genuinely new single-
# fallible-operation handler shape - reasoned through explicitly. R0058:
# MOVE.B/W #imm,Dn, Immediate's own byte/word read wave - closes MOVE's own
# ENTIRE addressing-mode surface, all ten mechanisms at every size each
# supports, for the first time in the milestone's history. THE ONE GENUINELY
# NEW FACT this byte-sized wave introduces (breaking the "byte/word wave
# introduces nothing new" pattern every recent mode-111 sub-form followed):
# per Musashi's own m68ki_read_imm_8 (MASK_OUT_ABOVE_8(m68ki_read_imm_16())),
# the byte immediate is read as a FULL 16-bit word via am_memory_read16 and
# masked to its own low byte - NOT via am_memory_read8 at an effective
# address, unlike every other byte-sized MOVE handler in this project. The
# project's FINAL non-collision proof for MOVE's own addressing-mode surface
# (nine siblings against the byte/word-READ set). No new ADR (53rd
# consecutive). All thirty-eight extend this same
# test_cpu_move.c file (one file per mnemonic). See
# releases/R0008_CPU_Register_To_Register_Move/specs/,
# releases/R0009_CPU_Move_Byte_Word/specs/,
# releases/R0025_CPU_Move_Address_Register_Indirect/specs/,
# releases/R0026_CPU_Move_To_Address_Register_Indirect/specs/,
# releases/R0027_CPU_Move_Address_Register_Indirect_Byte_Word/specs/,
# releases/R0028_CPU_Move_To_Address_Register_Indirect_Byte_Word/specs/,
# releases/R0029_CPU_Move_Postincrement/specs/,
# releases/R0030_CPU_Move_Postincrement_Write/specs/,
# releases/R0031_CPU_Move_Postincrement_Byte_Word/specs/,
# releases/R0032_CPU_Move_Postincrement_Write_Byte_Word/specs/,
# releases/R0033_CPU_Move_Predecrement/specs/,
# releases/R0034_CPU_Move_Predecrement_Write/specs/,
# releases/R0035_CPU_Move_Predecrement_Byte_Word/specs/,
# releases/R0036_CPU_Move_Predecrement_Write_Byte_Word/specs/, and
# releases/R0037_CPU_Move_Displacement/specs/, and
# releases/R0038_CPU_Move_Displacement_Write/specs/, and
# releases/R0039_CPU_Move_Displacement_Byte_Word/specs/, and
# releases/R0040_CPU_Move_Displacement_Write_Byte_Word/specs/, and
# releases/R0041_CPU_Move_Indexed/specs/, and
# releases/R0042_CPU_Move_Indexed_Write/specs/, and
# releases/R0043_CPU_Move_Indexed_Byte_Word/specs/, and
# releases/R0044_CPU_Move_Indexed_Write_Byte_Word/specs/, and
# releases/R0045_CPU_Move_Absolute_Short/specs/, and
# releases/R0046_CPU_Move_Absolute_Short_Write/specs/, and
# releases/R0047_CPU_Move_Absolute_Short_Byte_Word/specs/, and
# releases/R0048_CPU_Move_Absolute_Short_Write_Byte_Word/specs/, and
# releases/R0049_CPU_Move_Absolute_Long/specs/, and
# releases/R0050_CPU_Move_Absolute_Long_Write/specs/, and
# releases/R0051_CPU_Move_Absolute_Long_Byte_Word/specs/, and
# releases/R0052_CPU_Move_Absolute_Long_Write_Byte_Word/specs/, and
# releases/R0053_CPU_Move_PC_Relative_Displacement/specs/, and
# releases/R0054_CPU_Move_PC_Relative_Displacement_Byte_Word/specs/, and
# releases/R0055_CPU_Move_PC_Relative_Indexed/specs/, and
# releases/R0056_CPU_Move_PC_Relative_Indexed_Byte_Word/specs/, and
# releases/R0057_CPU_Move_Immediate/specs/, and
# releases/R0058_CPU_Move_Immediate_Byte_Word/specs/.
add_executable(test_cpu_move tests/machine/test_cpu_move.c)
target_link_libraries(test_cpu_move PRIVATE aminds_machine)

# --- R0361 CPU Generic Effective-Address Layer - the MOVE matrix ------------
# The acceptance suite for the layer that replaced the 62 hand-written MOVE
# handlers with one: the 280-cell sweep, H-EA1's side-effect combinations, the
# field-order trap, masked-preserve and widen-for-flags-only, (xxx).W sign
# extension, the byte immediate's full word, Address Error on an odd
# destination, the three timing cross-checks and the dispatch-table
# disjointness assertion. See
# releases/R0361_CPU_Generic_Effective_Address_Layer/specs/.
#
# AM_SOURCE_DIR: the disjointness assertion needs k_opcode_table's own (mask,
# match) pairs, which are file-static in am_cpu.c. Rather than add public API
# for a test's benefit, the suite parses the table and the header's opcode
# constants out of the repository sources and then proves the parse faithful
# against the real dispatcher over all 65,536 opcodes - so it needs to know
# where those sources are. Validation machinery only; nothing in src/machine
# knows this definition exists (Manifest Sec 15.7).
add_executable(test_cpu_move_matrix tests/machine/test_cpu_move_matrix.c)
target_link_libraries(test_cpu_move_matrix PRIVATE aminds_machine)
target_compile_definitions(test_cpu_move_matrix
    PRIVATE AM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# --- R0010/R0013/R0059-R0086 CPU Arithmetic (ADD.L/B/W Dn,Dn; (An),Dn; Dn,(An); (An)+,Dn; Dn,(An)+; -(An),Dn; Dn,-(An); (d16,An),Dn; Dn,(d16,An); (d8,An,Xn),Dn; Dn,(d8,An,Xn); (xxx).W,Dn; Dn,(xxx).W; (xxx).L,Dn; Dn,(xxx).L; (d16,PC),Dn; (d8,PC,Xn),Dn; #imm,Dn) --
# R0010: ADD.L Dn,Dn, this project's first instruction with genuine,
# data-dependent V (signed overflow) and C (unsigned carry) computation, and
# the first to touch X at all (set identically to C). R0013: ADD.B/W Dn,Dn,
# the same mnemonic's byte/word forms. R0059: ADD.L (An),Dn, the CPU
# Architecture milestone's FIRST non-MOVE addressing-mode instruction -
# reuses MOVE's own R0025 address-computation machinery (read_address_register,
# am_memory_read32) completely unchanged for the source operand, combined with
# R0010's own already-proven V/C/X CCR formula unchanged - a data-flow-level
# composition of two already-proven mechanisms, no new machinery of its own.
# No new ADR (54th consecutive). R0060: ADD.L Dn,(An), the write-direction
# mirror - but NOT a plain overwrite the way every one of MOVE's own ten
# write-direction mechanisms was. Verified via Musashi's own C decode logic
# (M68KMAKE_OP(add, 32, re, .)) that this is a genuine READ-MODIFY-WRITE:
# the destination Memory value is read, added to Dn (never itself modified),
# and the sum written back - the first read-modify-write pattern in this
# project's own history. No new ADR (55th consecutive) - still just
# am_memory_read32/write32 called twice instead of once each, not a new
# CPU-Memory interaction shape. All four extend this same test_cpu_add.c
# file (one file per mnemonic). R0061: ADD.B/W (An),Dn, R0059's own byte/word
# second wave for the read direction - reuses am_memory_read8/read16 and
# R0013's own byte/word ADD CCR formula unchanged, no new mechanism (a genuine
# narrow read, confirmed via Musashi's own C decode logic, not a wider read
# masked down). No new ADR (56th consecutive). R0062: ADD.B/W Dn,(An), R0060's
# own byte/word second wave for the write (read-modify-write) direction -
# closes ADD's own plain Address Register Indirect matrix completely, all
# three sizes, both directions - the FIRST ADD mechanism to reach that state.
# Re-confirmed via Musashi's own C decode logic that both narrower forms are
# ALSO genuine read-modify-write (direct 8/16-bit read+write pairs, not a
# wider operation masked down). No new ADR (57th consecutive). R0063:
# ADD.L (An)+,Dn, the SECOND ADD addressing-mode mechanism - Postincrement,
# mirroring MOVE's own R0029. Reuses MOVE's own read_address_register/
# write_address_register pair completely unchanged (read at the current
# address, THEN increment by 4 only on success), confirming these helpers
# are truly mnemonic-agnostic. No new ADR (58th consecutive). R0064: ADD.L
# Dn,(An)+, the write-direction mirror - a read-modify-write (like R0060's own
# plain-indirect finding) PLUS a postincrement side effect deferred until the
# WRITE succeeds, per this project's own established convention (from
# R0029/R0030) that an address-register increment only ever happens after the
# relevant Memory operation succeeds. No new ADR (59th consecutive). R0065:
# ADD.B/W (An)+,Dn / Dn,(An)+, R0063's/R0064's own byte/word second wave -
# re-confirms (not assumes) that MOVE's own R0031/R0032 A7 byte-size
# postincrement exception (advance by 2, not 1) transfers to ADD, for both a
# pure-read handler and, for the first time, a read-modify-write handler.
# Closes ADD's own Postincrement mechanism completely - all three sizes, both
# directions. No new ADR (60th/61st consecutive). R0066: ADD.L -(An),Dn,
# the THIRD ADD addressing-mode mechanism - Predecrement, mirroring MOVE's
# own R0033. Decrement-before-access: the new (decremented) address is
# computed first and is where the Memory read happens, the mirror image of
# postincrement's own access-before-increment. read_address_register/
# write_address_register (R0025/R0029) reused unchanged at a genuinely new
# addressing mode. No new ADR (62nd consecutive). R0067: ADD.L Dn,-(An),
# the write-direction mirror - a read-modify-write PLUS decrement-before-
# access, combining R0060's own read-modify-write shape with R0066's own
# ordering. Closes ADD's own Predecrement matrix completely at .L size,
# both directions - the THIRD ADD mechanism to reach that state. No new
# ADR (63rd consecutive). R0068: ADD.B/W -(An),Dn / Dn,-(An), R0066's/R0067's
# own byte/word second wave - re-confirms (not assumes) that MOVE's own
# R0035 A7 PREdecrement exception (decrement by 2, not 1) transfers to ADD,
# for both a pure-read handler and, for the first time, a predecrement
# read-modify-write handler. Closes ADD's own Predecrement mechanism
# completely - all three sizes, both directions. No new ADR (64th/65th
# consecutive). R0069: ADD.L (d16,An),Dn, the FOURTH ADD addressing-mode
# mechanism - Displacement, mirroring MOVE's own R0037. The FIRST ADD
# mechanism with an extension word: pc advances by 4, not 2, and two
# sequential fallible Memory reads (extension word, then effective
# address) are relevant. No new ADR (66th consecutive). R0070:
# ADD.L Dn,(d16,An), the write-direction mirror - a read-modify-write PLUS
# the extension-word fetch, combining R0060's own read-modify-write shape
# with R0069's own ordering. Closes ADD's own Displacement matrix
# completely at .L size, both directions - the FOURTH ADD mechanism to
# reach that state. No new ADR (67th consecutive). R0071: ADD.B/W
# (d16,An),Dn / Dn,(d16,An), R0069's/R0070's own byte/word second wave -
# confirms explicitly that NEITHER A7 byte-size exception (postincrement
# or predecrement) applies to Displacement, since it has no auto-modify
# side effect at all. Closes ADD's own Displacement mechanism completely
# - all three sizes, both directions. No new ADR (68th/69th consecutive).
# R0072: ADD.L (d8,An,Xn),Dn, the FIFTH ADD addressing-mode mechanism -
# Indexed, mirroring MOVE's own R0041. Reuses the brief-extension-word
# decode and three-term-sum formula unchanged; read_address_register
# reused at a second register role (index, not just base) in the same
# handler. No new ADR (70th consecutive). R0073: ADD.L Dn,(d8,An,Xn),
# the write-direction mirror - a read-modify-write PLUS the brief-
# extension-word fetch, combining R0060's own read-modify-write shape
# with R0072's own ordering. Closes ADD's own Indexed matrix completely
# at .L size, both directions - the FIFTH ADD mechanism to reach that
# state. No new ADR (71st consecutive). R0074: ADD.B/W (d8,An,Xn),Dn /
# Dn,(d8,An,Xn), R0072's/R0073's own byte/word second wave - confirms
# explicitly that NEITHER A7 byte-size exception applies to Indexed,
# for either the base or index register, since it has no auto-modify
# side effect at all. Closes ADD's own Indexed mechanism completely -
# all three sizes, both directions - closing ADD's own addressing-mode
# surface HALFWAY (five of ten mechanisms) at every size each supports.
# No new ADR (72nd/73rd consecutive). R0075: ADD.L (xxx).W,Dn, the
# SIXTH ADD addressing-mode mechanism - Absolute Short, the FIRST ADD
# mechanism living in MC68000 addressing mode 111. Discovers a
# genuinely different MASK-derivation rule (0xF1FF with a fixed
# sub-mode selector in the register field, not the mode_value*8-based
# 0xF1F8 rule that governed modes 010-110), re-verified via direct
# inspection of MOVE's own R0045 finding. No base register read at all
# - the first ADD addressing-mode handler with zero register reads for
# its own address computation. No new ADR (74th consecutive). R0076:
# ADD.L Dn,(xxx).W, the write-direction mirror - a read-modify-write
# combining R0070's own extension-word-first ordering with R0075's own
# no-base-register address formula. Confirms the mask shape is
# UNCHANGED between read and write direction (0xF1FF both ways, only
# the opmode nibble in MATCH differs, the same pattern R0060/R0067/
# R0070/R0073 already established) - genuinely DIFFERENT from MOVE's
# own write-direction shape, which needed a different mask entirely
# because of MOVE's own two-independent-addressing-field opcode
# format. Closes ADD's own Absolute Short mechanism at .L size, both
# directions - the SIXTH ADD addressing-mode mechanism to reach that
# state. No new ADR (75th consecutive). R0077: ADD.B/W (xxx).W,Dn /
# Dn,(xxx).W, the byte/word absolute-short waves - closes ADD's own
# Absolute Short mechanism completely at all three sizes, both
# directions, the SIXTH ADD mechanism to reach that state. No register
# operand at all, no A7 involvement whatsoever, at either size,
# re-confirmed explicitly. No new ADR (76th consecutive). R0078:
# ADD.L (xxx).L,Dn, the SEVENTH ADD addressing-mode mechanism -
# Absolute Long (mode-111 sub-mode 001), mirroring MOVE's own R0049
# establishment pattern. A single am_memory_read32 call at pc+2 forms
# the effective address directly (already big-endian, no separate
# word-order assembly, no sign-extension) - only TWO fallible Memory
# operations for the read direction, NOT three, correcting an earlier
# Gate-0 speculation via direct inspection of MOVE's own R0049
# handler. pc += 6, a new advancement amount for ADD. No new ADR (77th
# consecutive). R0079: ADD.L Dn,(xxx).L, the write-direction mirror -
# a read-modify-write combining R0060's own shape with R0078's own
# single-32-bit-read address formula. THREE fallible Memory operations
# (address word, destination read, destination write), re-verified
# fresh via direct inspection of MOVE's own R0050 handler rather than
# assumed from R0076's own count alone. Same MASK shape (0xF1FF)
# unchanged between read and write direction, re-confirming R0076's
# own finding at a second mode-111 sub-form. Closes ADD's own Absolute
# Long mechanism at .L size, both directions - the SEVENTH ADD
# mechanism to reach that state. No new ADR (78th consecutive). R0080:
# ADD.B/W (xxx).L,Dn / Dn,(xxx).L, the byte/word absolute-long waves -
# confirmed as a genuinely distinct, legal MC68000 encoding (not
# redundant with Absolute Short) via direct inspection of the cached
# Musashi opcode-table source before writing any code. Closes ADD's
# own Absolute Long mechanism completely at all three sizes, both
# directions - the SEVENTH ADD mechanism to reach that state at every
# size. No new ADR (79th consecutive). R0081: ADD.L (d16,PC),Dn, the
# EIGHTH ADD addressing-mode mechanism - PC-relative Displacement
# (mode-111 sub-mode 010), mirroring MOVE's own R0053 pattern. Base is
# `cpu->pc + 2` (the extension word's own address), reused directly
# from MOVE's own finding. This mechanism has NO write direction by
# real hardware construction (Motorola PRM disallows PC-relative as a
# destination for any instruction) - the FIRST ADD addressing-mode
# mechanism to permanently break the "read Release later mirrored by
# a write Release" pattern every prior mechanism followed. No new ADR
# (80th consecutive). R0082: ADD.B/W (d16,PC),Dn, the byte/word wave
# for PC-relative Displacement - its ONLY remaining wave, since it has
# no write direction. Closes ADD's own PC-relative Displacement
# mechanism completely (all sizes, its own only direction) - the
# EIGHTH ADD mechanism to reach full completion. No new ADR (81st
# consecutive). R0083: ADD.L (d8,PC,Xn),Dn, the NINTH ADD
# addressing-mode mechanism - PC-relative Indexed (mode-111 sub-mode
# 011), mirroring MOVE's own R0055 pattern. Combines R0072's own
# index-decode machinery unchanged with R0081's own program-counter-
# as-base machinery. No write direction, by real hardware construction
# (the second ADD mechanism to permanently break the read/write-mirror
# pattern, after PC-relative Displacement). No new ADR (82nd
# consecutive). R0084: ADD.B/W (d8,PC,Xn),Dn, the byte/word wave for
# PC-relative Indexed - its ONLY remaining wave, since it has no write
# direction. Closes ADD's own PC-relative Indexed mechanism completely
# (all sizes, its own only direction) - the NINTH ADD mechanism to
# reach full completion. No new ADR (83rd consecutive). R0085:
# ADD.L #imm,Dn, the TENTH AND FINAL ADD addressing-mode mechanism -
# Immediate (mode-111 sub-mode 100), mirroring MOVE's own R0057
# pattern. No effective address at all - the extension words
# themselves ARE the operand's own value, the first ADD handler with
# only ONE fallible Memory operation. No write direction, for a THIRD
# distinct reason (not even semantically well-formed, unlike the
# hardware-forbidden PC-relative destinations). Establishes ADD's own
# addressing-mode coverage at `.L` size for all ten mechanisms - only
# the byte/word Immediate wave remains before ADD's own addressing-
# mode surface is 100% closed. No new ADR (84th consecutive). R0086:
# ADD.B/W #imm,Dn, Immediate's own byte/word wave. Reuses MOVE's own
# R0058 byte-size quirk: a byte-sized immediate is read via a FULL
# 16-bit am_memory_read16 call and masked to its own low byte, NOT a
# direct am_memory_read8 call, since real MC68000 hardware always
# fetches extension words at full 16-bit width. WITH THIS RELEASE,
# ADD's own ENTIRE addressing-mode surface is 100% COMPLETE - all ten
# mechanisms, every size each supports. No new ADR (85th consecutive).
# See
# releases/R0010_CPU_Add_Long/specs/,
# releases/R0013_CPU_Add_Byte_Word/specs/,
# releases/R0059_CPU_Add_Address_Register_Indirect/specs/,
# releases/R0060_CPU_Add_Address_Register_Indirect_Write/specs/,
# releases/R0061_CPU_Add_Address_Register_Indirect_Byte_Word/specs/,
# releases/R0062_CPU_Add_Address_Register_Indirect_Write_Byte_Word/specs/,
# releases/R0063_CPU_Add_Postincrement/specs/,
# releases/R0064_CPU_Add_Postincrement_Write/specs/,
# releases/R0065_CPU_Add_Postincrement_Byte_Word/specs/,
# releases/R0066_CPU_Add_Predecrement/specs/,
# releases/R0067_CPU_Add_Predecrement_Write/specs/,
# releases/R0068_CPU_Add_Predecrement_Byte_Word/specs/,
# releases/R0069_CPU_Add_Displacement/specs/,
# releases/R0070_CPU_Add_Displacement_Write/specs/,
# releases/R0071_CPU_Add_Displacement_Byte_Word/specs/,
# releases/R0072_CPU_Add_Indexed/specs/,
# releases/R0073_CPU_Add_Indexed_Write/specs/,
# releases/R0074_CPU_Add_Indexed_Byte_Word/specs/,
# releases/R0075_CPU_Add_Absolute_Short/specs/,
# releases/R0076_CPU_Add_Absolute_Short_Write/specs/,
# releases/R0077_CPU_Add_Absolute_Short_Byte_Word/specs/,
# releases/R0078_CPU_Add_Absolute_Long/specs/,
# releases/R0079_CPU_Add_Absolute_Long_Write/specs/,
# releases/R0080_CPU_Add_Absolute_Long_Byte_Word/specs/,
# releases/R0081_CPU_Add_PC_Relative_Displacement/specs/,
# releases/R0082_CPU_Add_PC_Relative_Displacement_Byte_Word/specs/,
# releases/R0083_CPU_Add_PC_Relative_Indexed/specs/,
# releases/R0084_CPU_Add_PC_Relative_Indexed_Byte_Word/specs/,
# releases/R0085_CPU_Add_Immediate/specs/, and
# releases/R0086_CPU_Add_Immediate_Byte_Word/specs/.
add_executable(test_cpu_add tests/machine/test_cpu_add.c)
target_link_libraries(test_cpu_add PRIVATE aminds_machine)

# --- R0011/R0014/R0087-R0102/R0105 CPU Arithmetic (SUB.L/B/W Dn,Dn; SUB.L/B/W (An),Dn; SUB.L/B/W Dn,(An); SUB.L/B/W (An)+,Dn; SUB.L/B/W Dn,(An)+; SUB.L -(An),Dn; SUB.L Dn,-(An); SUB.B/W -(An),Dn; SUB.B/W Dn,-(An); SUB.L (d16,An),Dn; SUB.L Dn,(d16,An); SUB.B/W (d16,An),Dn; SUB.B/W Dn,(d16,An); SUB.L (d8,An,Xn),Dn) ---
# R0011: SUB.L Dn,Dn, the second wave of R0010's newly-proven V/C/X mechanism,
# with genuinely different overflow/borrow formulas (not a copy of ADD.L's).
# R0014: SUB.B/W Dn,Dn, the same mnemonic's byte/word forms - both extend this
# same test_cpu_sub.c file (one file per mnemonic). R0087: SUB.L (An),Dn, the
# FIRST Release of the CPU Architecture milestone's own next major phase -
# SUB's own <ea> support beyond Dn,Dn, opened immediately after ADD's own
# entire addressing-mode surface reached 100% completion (R0086). Reuses
# MOVE's own plain Address Register Indirect address-computation machinery
# (itself already re-confirmed reusable across a mnemonic boundary once at
# ADD's own R0059) combined with SUB.L Dn,Dn's own R0011 CCR formula. No new
# ADR (86th consecutive). R0088: SUB.L Dn,(An), R0087's own write-direction
# mirror - a genuine read-modify-write (<ea> = <ea> - Dn), confirmed via
# direct Musashi source inspection at R0087's own Gate 0, not assumed by
# analogy with ADD. Closes SUB's own plain Address Register Indirect
# mechanism completely at `.L` size, both directions. No new ADR (87th
# consecutive). R0089: SUB.B/W (An),Dn, the byte/word second wave for the
# read direction, mirroring ADD's own R0061 pattern for this identical
# ea-mode. No new ADR (88th consecutive). R0090: SUB.B/W Dn,(An), the
# byte/word write-direction wave, mirroring ADD's own R0062 pattern.
# Closes SUB's own plain Address Register Indirect mechanism completely -
# all three sizes, both directions - the FIRST of SUB's own ten
# mechanisms to reach that state. No new ADR (89th consecutive). R0091:
# SUB.L (An)+,Dn, the SECOND of SUB's own ten addressing-mode mechanisms
# (Postincrement), mirroring ADD's own R0063 pattern. No new ADR (90th
# consecutive). R0092: SUB.B/W (An)+,Dn, Postincrement's own byte/word
# read-direction wave, mirroring ADD's own R0065 pattern, including the
# A7 byte-size exception (always +2, never +1, to keep the stack pointer
# word-aligned) re-confirmed fresh for SUB. Deliberately scoped to the
# read direction only (a reasoned divergence from ADD's own R0065, which
# bundled both directions in one Release - kept split here for
# consistency with every other SUB wave's own one-direction-per-Release
# granularity). No new ADR (91st consecutive). R0093: SUB.L Dn,(An)+,
# R0091's own write-direction mirror - a read-modify-write PLUS a
# postincrement-on-success side effect, mirroring ADD's own R0064
# pattern. No new ADR (92nd consecutive). R0094: SUB.B/W Dn,(An)+,
# Postincrement's own byte/word write-direction wave, mirroring ADD's
# own R0065 write-direction half. WITH THIS PAIR, SUB's own
# Postincrement mechanism is 100% COMPLETE at all three sizes, both
# directions - the SECOND of SUB's own ten mechanisms to reach that
# state. No new ADR (93rd consecutive). R0095: SUB.L -(An),Dn, the
# THIRD of SUB's own ten addressing-mode mechanisms (Predecrement),
# mirroring ADD's own R0066 pattern. No new ADR (94th consecutive).
# R0096: SUB.L Dn,-(An), R0095's own write-direction mirror - a
# read-modify-write PLUS a decrement-before-access ordering, mirroring
# ADD's own R0067 pattern. No new ADR (95th consecutive).
# R0097: SUB.B/W -(An),Dn, Predecrement's own byte/word read-direction
# wave, mirroring ADD's own R0068 pattern - re-confirms the A7
# byte-size predecrement exception for SUB for the first time. No new
# ADR (96th consecutive). R0098: SUB.B/W Dn,-(An), Predecrement's own
# byte/word write-direction wave, closing SUB's own Predecrement
# mechanism entirely at every size, both directions. No new ADR (97th
# consecutive). R0099: SUB.L (d16,An),Dn, Displacement - the FOURTH SUB
# addressing-mode mechanism, the first with an extension word,
# mirroring ADD's own R0069 pattern. No new ADR (98th consecutive).
# R0100: SUB.L Dn,(d16,An), Displacement's own write-direction mirror -
# the first SUB handler with THREE fallible Memory operations,
# mirroring ADD's own R0070 pattern. No new ADR (99th consecutive).
# R0101: SUB.B/W (d16,An),Dn, Displacement's own byte/word read wave,
# mirroring ADD's own R0071 pattern. No new ADR (100th consecutive).
# R0102: SUB.B/W Dn,(d16,An), Displacement's own byte/word write wave,
# closing SUB's own Displacement mechanism entirely, mirroring ADD's
# own R0071 write-direction counterpart. No new ADR (101st
# consecutive). R0103/R0104: opportunistic architecture-review items
# (const correctness, CLR/NOT byte/word) - see their own dedicated
# comment blocks elsewhere in this file. R0105: SUB.L (d8,An,Xn),Dn,
# Indexed - the FIFTH SUB addressing-mode mechanism, mirroring ADD's
# own R0072 pattern. No new ADR (104th consecutive). See
# releases/R0011_CPU_Sub_Long/specs/,
# releases/R0014_CPU_Sub_Byte_Word/specs/,
# releases/R0087_CPU_Sub_Address_Register_Indirect/specs/,
# releases/R0088_CPU_Sub_Address_Register_Indirect_Write/specs/,
# releases/R0089_CPU_Sub_Address_Register_Indirect_Byte_Word/specs/,
# releases/R0090_CPU_Sub_Address_Register_Indirect_Write_Byte_Word/specs/,
# releases/R0091_CPU_Sub_Postincrement/specs/,
# releases/R0092_CPU_Sub_Postincrement_Byte_Word/specs/,
# releases/R0093_CPU_Sub_Postincrement_Write/specs/,
# releases/R0094_CPU_Sub_Postincrement_Write_Byte_Word/specs/,
# releases/R0095_CPU_Sub_Predecrement/specs/,
# releases/R0096_CPU_Sub_Predecrement_Write/specs/,
# releases/R0097_CPU_Sub_Predecrement_Byte_Word/specs/,
# releases/R0098_CPU_Sub_Predecrement_Write_Byte_Word/specs/,
# releases/R0099_CPU_Sub_Displacement/specs/,
# releases/R0100_CPU_Sub_Displacement_Write/specs/,
# releases/R0101_CPU_Sub_Displacement_Byte_Word/specs/, and
# releases/R0102_CPU_Sub_Displacement_Write_Byte_Word/specs/, and
# releases/R0105_CPU_Sub_Indexed/specs/.
add_executable(test_cpu_sub tests/machine/test_cpu_sub.c)
target_link_libraries(test_cpu_sub PRIVATE aminds_machine)

# --- R0012/R0015 CPU Arithmetic (CMP.L / CMP.B / CMP.W Dn,Dn) ------------------
# R0012: CMP.L Dn,Dn, this project's first instruction that computes a result
# purely to set flags and never stores it anywhere. V/C formulas reused from
# SUB.L's; X is explicitly NOT affected (unlike SUB.L). R0015: CMP.B/W Dn,Dn,
# the same mnemonic's byte/word forms - both extend this same test_cpu_cmp.c
# file (one file per mnemonic). See releases/R0012_CPU_Cmp_Long/specs/ and
# releases/R0015_CPU_Cmp_Byte_Word/specs/.
add_executable(test_cpu_cmp tests/machine/test_cpu_cmp.c)
target_link_libraries(test_cpu_cmp PRIVATE aminds_machine)

# --- R0016/R0019 CPU Logical (AND.L/B/W Dn,Dn / OR.L/B/W Dn,Dn) ----------------
# R0016: first Logical-family instructions (AND.L/OR.L). Bundled the same way
# R0006 bundled CLR.L/NOT.L/SWAP: different mnemonics, zero new mechanism
# (two-operand shape from MOVE/ADD/SUB/CMP; fixed V/C-clear CCR shape from
# CLR.L/NOT.L/SWAP). EOR was evaluated and deliberately deferred - it has no
# forward form and reverses the source/destination register roles, a genuinely
# new mechanism earning its own future Release (R0017/R0018). R0019: AND.B/W
# and OR.B/W, each mnemonic's own deferred "second wave," bundled together the
# same way R0016 bundled the two mnemonics' own .L forms - a pure addition,
# no cross-mnemonic correction needed this time (unlike R0018's EOR.B). One
# file per mnemonic, extended in place for R0019. See
# releases/R0016_CPU_Logical_And_Or_Long/specs/ and
# releases/R0019_CPU_Logical_And_Or_Byte_Word/specs/.
add_executable(test_cpu_and tests/machine/test_cpu_and.c)
target_link_libraries(test_cpu_and PRIVATE aminds_machine)
add_executable(test_cpu_or tests/machine/test_cpu_or.c)
target_link_libraries(test_cpu_or PRIVATE aminds_machine)

# --- R0017/R0018 CPU Logical (EOR.L / EOR.B / EOR.W Dn,Dn) ---------------------
# R0017: EOR.L Dn,Dn, the mnemonic R0016 deliberately deferred - EOR has no
# forward form and reverses the source/destination register roles relative to
# every other two-operand instruction (Dn field is the SOURCE, <ea> field is the
# DESTINATION), a genuinely new mechanism isolated the same way ADD.L/SUB.L/
# CMP.L were each isolated for their own new mechanism. R0018: EOR.B/W Dn,Dn,
# the same mnemonic's byte/word forms - both extend this same test_cpu_eor.c
# file (one file per mnemonic). R0018 also makes the session's first
# cross-mnemonic "own regression opcode now real" correction, in
# test_cpu_cmp.c (0xB100 turns out to be EOR.B Dn,Dn's own real opcode). See
# releases/R0017_CPU_Logical_Eor_Long/specs/ and
# releases/R0018_CPU_Logical_Eor_Byte_Word/specs/.
add_executable(test_cpu_eor tests/machine/test_cpu_eor.c)
target_link_libraries(test_cpu_eor PRIVATE aminds_machine)

# --- R0020 CPU Program Control (BRA) --------------------------------------------
# The CPU Architecture milestone's first Program Control instruction, and its
# first genuinely new mechanism since EOR's own role reversal (R0017):
# PC-relative branching. First handler whose new pc is a computed branch target
# (base + signed displacement) rather than pc plus a fixed constant, and first
# handler that conditionally reads a 16-bit extension word depending on its own
# opcode's low byte. New mnemonic, new file. See
# releases/R0020_CPU_Program_Control_Bra/specs/.
add_executable(test_cpu_bra tests/machine/test_cpu_bra.c)
target_link_libraries(test_cpu_bra PRIVATE aminds_machine)

# --- R0021 CPU Program Control (Bcc: 14 conditional branches) ------------------
# BRA's own "second wave": BHI/BLS/BCC/BCS/BNE/BEQ/BVC/BVS/BPL/BMI/BGE/BLT/BGT/BLE,
# reusing R0020's PC-relative mechanism (shared via resolve_conditional_branch,
# not duplicated fourteen times) and adding CCR condition evaluation plus a
# not-taken pc-advance rule BRA never needed. Fourteen mnemonics bundled in one
# release the same way R0016 bundled AND.L+OR.L - one shared mechanism, each
# contributing only its own one-line condition test. New file, exhaustively
# truth-table-tested per condition. See releases/R0021_CPU_Program_Control_Bcc/specs/.
add_executable(test_cpu_bcc tests/machine/test_cpu_bcc.c)
target_link_libraries(test_cpu_bcc PRIVATE aminds_machine)

# --- R0022 CPU Program Control (BSR, RTS, am_cpu_get_a7/set_a7) ----------------
# Subroutine call/return: the project's first real stack-pointer-based
# instructions, and the first handler-initiated Memory WRITE (R0020's BRA and
# R0021's Bcc only ever read). Introduces the public am_cpu_get_a7/set_a7
# accessors deliberately deferred since R0004 ("added by the Release that
# decodes instructions and genuinely needs them"). BSR reuses BRA's own
# PC-relative mechanism plus pushes a return address; RTS pops it back into pc.
# New file, two mnemonics sharing one new mechanism. See
# releases/R0022_CPU_Program_Control_Bsr_Rts/specs/.
add_executable(test_cpu_bsr_rts tests/machine/test_cpu_bsr_rts.c)
target_link_libraries(test_cpu_bsr_rts PRIVATE aminds_machine)

# --- R0023 CPU Program Control (Scc: 16 conditions) -----------------------------
# Set byte on condition, Dn-direct only. Reuses the same sixteen condition values
# Bcc's own cccc field uses (R0021), but all sixteen are real here (including T
# and F, BRA/BSR's own reserved slots in Bcc's opcode space). Ground-truth
# verified (Musashi 68000 core) that Scc's own "11000" mode marker is one bit
# distinct from DBcc's own "11001" marker - the same reserved-mode-slot
# adjacency shape CMPM already established. Sixteen mnemonics bundled in one
# release, one shared mechanism (resolve_scc), the same pattern R0021's Bcc
# used. See releases/R0023_CPU_Program_Control_Scc/specs/.
add_executable(test_cpu_scc tests/machine/test_cpu_scc.c)
target_link_libraries(test_cpu_scc PRIVATE aminds_machine)

# --- R0024 CPU Program Control (DBcc: 16 conditions) ----------------------------
# Test Condition, Decrement and Branch. Last of the three condition-code-
# consuming Program Control families (after Bcc R0021 and Scc R0023). Combines
# Bcc's own unconditional extension-word read with a masked-preserve register
# decrement. Sixteen mnemonics bundled in one release, one shared mechanism
# (resolve_dbcc). Uses R0023's own corrected MASK shape (0xFFF8: fix the entire
# condition field per row, wildcard only the register) directly - the load-
# bearing lesson from that Release's own mask-derivation bug. See
# releases/R0024_CPU_Program_Control_Dbcc/specs/.
add_executable(test_cpu_dbcc tests/machine/test_cpu_dbcc.c)
target_link_libraries(test_cpu_dbcc PRIVATE aminds_machine)

# --- R0225 CPU Arithmetic (ADDQ.L #<data>,Dn) -----------------------------------
# Opens the ADDQ/SUBQ family, following EOR's own R0224 closure - the CPU
# Architecture milestone's next unscoped instruction family, selected via direct
# Musashi source inspection. Quick Add: a 3-bit "data" field (1-8, 0 means 8) is
# wildcarded in MASK/MATCH exactly like a register field, reusing ADD.L Dn,Dn's
# own R0010 CCR formula unchanged. Dn-direct only this Release - the ADDQ-to-An
# form (no CCR effect, mirroring MOVEA/ADDA) and the <ea> memory-destination form
# are both deliberately deferred, matching R0010's own "isolate the new mechanism
# first" precedent. New mnemonic, new file. See releases/R0225_CPU_Addq_Long/specs/.
add_executable(test_cpu_addq tests/machine/test_cpu_addq.c)
target_link_libraries(test_cpu_addq PRIVATE aminds_machine)

# --- R0227 CPU Arithmetic (SUBQ.L #<data>,Dn) -----------------------------------
# The mirrored instruction to ADDQ.L #<data>,Dn (R0225), substituting SUB's own
# CCR formula (handle_sub_l_dn_dn, R0011) for ADD's - Dn - data -> Dn, confirmed
# via direct Musashi inspection. Reuses the most already-proven infrastructure of
# any candidate considered at R0226's own Gate 0 (identical quick-data-field
# extraction, identical MASK derivation). A genuinely new, symmetric structural
# fact re-derived (not assumed) from SUBQ's own formulas: V and C can also never
# both be set. New mnemonic, new file. See releases/R0227_CPU_Subq_Long/specs/.
add_executable(test_cpu_subq tests/machine/test_cpu_subq.c)
target_link_libraries(test_cpu_subq PRIVATE aminds_machine)

# --- R0241 CPU Program Control (LEA <ea>,An) --------------------------------
# First genuinely new instruction family since ADDQ/SUBQ (R0225), scoped per
# Francesco's CPU Architecture Release Optimization Protocol as an isolated
# release (new architecture: LEA touches no CCR and never reads/writes the
# destination through Memory), but batched across all seven of its own valid
# "control" addressing submodes at once, since each submode's own address
# computation is already fully proven by MOVE's/ADD's/ADDQ's/EOR's own prior
# work. New mnemonic, new file. See releases/R0241_CPU_Lea/specs/.
add_executable(test_cpu_lea tests/machine/test_cpu_lea.c)
target_link_libraries(test_cpu_lea PRIVATE aminds_machine)

# --- R0242 CPU Program Control (PEA <ea>) -----------------------------------
# The natural companion to LEA (R0241): computes the same seven "control"
# addressing submodes, but pushes the result onto the current stack (A7)
# instead of storing it into an arbitrary An - reusing handle_bsr's own R0022
# push discipline. Scoped per the Release Optimization Protocol as the union
# of two already-proven mechanisms, batched across all seven submodes. New
# mnemonic, new file. See releases/R0242_CPU_Pea/specs/.
add_executable(test_cpu_pea tests/machine/test_cpu_pea.c)
target_link_libraries(test_cpu_pea PRIVATE aminds_machine)

# --- R0243 CPU Bit Manipulation (BTST/BCHG/BCLR/BSET Dn,Dn) -----------------
# First genuinely new instruction family since LEA/PEA. Register bit-number
# form, Dn destination only - a bit-level operation whose own Z flag is set
# from the tested bit's own PRE-modification value, not from a zero result
# (the first such CCR shape in this project's own history). Scoped per the
# Release Optimization Protocol as an isolated release (new architecture:
# new CCR shape), batched across all four mnemonics since they share an
# identical structure. New mnemonics, new files (one per mnemonic, matching
# precedent). See releases/R0243_CPU_Bit_Manipulation_Register/specs/.
add_executable(test_cpu_btst tests/machine/test_cpu_btst.c)
target_link_libraries(test_cpu_btst PRIVATE aminds_machine)
add_executable(test_cpu_bchg tests/machine/test_cpu_bchg.c)
target_link_libraries(test_cpu_bchg PRIVATE aminds_machine)
add_executable(test_cpu_bclr tests/machine/test_cpu_bclr.c)
target_link_libraries(test_cpu_bclr PRIVATE aminds_machine)
add_executable(test_cpu_bset tests/machine/test_cpu_bset.c)
target_link_libraries(test_cpu_bset PRIVATE aminds_machine)

# --- R0245 CPU Shift/Rotate (ASL.L/ASR.L #<data>,Dn) ------------------------
# Opens the Shift/Rotate family - the largest remaining unscoped mnemonic
# family in this milestone. Scoped per the Release Optimization Protocol as a
# conservative, isolated first Release (genuinely new CCR rules), mirroring
# ADDQ's own R0225 precedent: `.L` size, quick-immediate count, Dn
# destination only. Byte/word and the register-count form are both
# deliberately deferred. New mnemonics, new files.
# See releases/R0245_CPU_Shift_Rotate_Asl_Asr_Long/specs/.
add_executable(test_cpu_asl tests/machine/test_cpu_asl.c)
target_link_libraries(test_cpu_asl PRIVATE aminds_machine)
add_executable(test_cpu_asr tests/machine/test_cpu_asr.c)
target_link_libraries(test_cpu_asr PRIVATE aminds_machine)

# --- R0246 CPU Shift/Rotate (LSL.L/LSR.L #<data>,Dn) ------------------------
# Natural companion to ASL/ASR (R0245): same table shape (tt = 01 instead of
# 00), re-derived directly from Musashi's own lsl/lsr,32,s handlers. V is
# ALWAYS CLEAR for both LSL and LSR (unlike ASL, which can set V); LSR's own
# result is a plain unsigned right shift (zero fill, no sign-extension,
# unlike ASR). New mnemonics, new files.
# See releases/R0246_CPU_Shift_Rotate_Lsl_Lsr_Long/specs/.
add_executable(test_cpu_lsl tests/machine/test_cpu_lsl.c)
target_link_libraries(test_cpu_lsl PRIVATE aminds_machine)
add_executable(test_cpu_lsr tests/machine/test_cpu_lsr.c)
target_link_libraries(test_cpu_lsr PRIVATE aminds_machine)

# --- R0247 CPU Shift/Rotate (ROL.L/ROR.L #<data>,Dn) ------------------------
# Third Shift/Rotate type opened, reusing ASL/ASR/LSL/LSR's own table shape
# with tt = 11 (Rotate). Re-derived directly from Musashi's own
# rol/ror,32,s handlers. GENUINELY NEW: X is not touched at all by Rotate,
# unlike every Shift instruction, which sets X = C together. New mnemonics,
# new files. See releases/R0247_CPU_Shift_Rotate_Rol_Ror_Long/specs/.
add_executable(test_cpu_rol tests/machine/test_cpu_rol.c)
target_link_libraries(test_cpu_rol PRIVATE aminds_machine)
add_executable(test_cpu_ror tests/machine/test_cpu_ror.c)
target_link_libraries(test_cpu_ror PRIVATE aminds_machine)

# --- R0248 CPU Shift/Rotate (ROXL.L/ROXR.L #<data>,Dn) -----------------------
# Fourth and final Shift/Rotate type opened at this scope level, reusing the
# family's own table shape with tt = 10 (Rotate through Extend). Re-derived
# directly from Musashi's own roxl/roxr,32,s handlers and independently
# hand/numerically verified. GENUINELY NEW: a third distinct CCR relationship
# for this family - the OLD X value rotates INTO the result as an input, and
# the NEW C and X are then set TOGETHER to the bit rotated out (a 33-bit
# rotation). New mnemonics, new files.
# See releases/R0248_CPU_Shift_Rotate_Roxl_Roxr_Long/specs/.
add_executable(test_cpu_roxl tests/machine/test_cpu_roxl.c)
target_link_libraries(test_cpu_roxl PRIVATE aminds_machine)
add_executable(test_cpu_roxr tests/machine/test_cpu_roxr.c)
target_link_libraries(test_cpu_roxr PRIVATE aminds_machine)
add_executable(test_cpu_tst tests/machine/test_cpu_tst.c)
target_link_libraries(test_cpu_tst PRIVATE aminds_machine)
add_executable(test_cpu_movea tests/machine/test_cpu_movea.c)
target_link_libraries(test_cpu_movea PRIVATE aminds_machine)
add_executable(test_cpu_adda tests/machine/test_cpu_adda.c)
target_link_libraries(test_cpu_adda PRIVATE aminds_machine)
add_executable(test_cpu_suba tests/machine/test_cpu_suba.c)
target_link_libraries(test_cpu_suba PRIVATE aminds_machine)
add_executable(test_cpu_cmpa tests/machine/test_cpu_cmpa.c)
target_link_libraries(test_cpu_cmpa PRIVATE aminds_machine)
add_executable(test_cpu_addi tests/machine/test_cpu_addi.c)
target_link_libraries(test_cpu_addi PRIVATE aminds_machine)
add_executable(test_cpu_subi tests/machine/test_cpu_subi.c)
target_link_libraries(test_cpu_subi PRIVATE aminds_machine)
add_executable(test_cpu_andi tests/machine/test_cpu_andi.c)
target_link_libraries(test_cpu_andi PRIVATE aminds_machine)
add_executable(test_cpu_ori tests/machine/test_cpu_ori.c)
target_link_libraries(test_cpu_ori PRIVATE aminds_machine)
add_executable(test_cpu_eori tests/machine/test_cpu_eori.c)
target_link_libraries(test_cpu_eori PRIVATE aminds_machine)
add_executable(test_cpu_cmpi tests/machine/test_cpu_cmpi.c)
target_link_libraries(test_cpu_cmpi PRIVATE aminds_machine)
add_executable(test_cpu_exception tests/machine/test_cpu_exception.c)
target_link_libraries(test_cpu_exception PRIVATE aminds_machine)
add_executable(test_cpu_trap tests/machine/test_cpu_trap.c)
target_link_libraries(test_cpu_trap PRIVATE aminds_machine)
add_executable(test_cpu_move_usp tests/machine/test_cpu_move_usp.c)
target_link_libraries(test_cpu_move_usp PRIVATE aminds_machine)
add_executable(test_cpu_move_ccr tests/machine/test_cpu_move_ccr.c)
target_link_libraries(test_cpu_move_ccr PRIVATE aminds_machine)
add_executable(test_cpu_move_sr tests/machine/test_cpu_move_sr.c)
target_link_libraries(test_cpu_move_sr PRIVATE aminds_machine)
add_executable(test_cpu_cmpm tests/machine/test_cpu_cmpm.c)
target_link_libraries(test_cpu_cmpm PRIVATE aminds_machine)
add_executable(test_cpu_jmp_jsr tests/machine/test_cpu_jmp_jsr.c)
target_link_libraries(test_cpu_jmp_jsr PRIVATE aminds_machine)
add_executable(test_cpu_link_unlk tests/machine/test_cpu_link_unlk.c)
target_link_libraries(test_cpu_link_unlk PRIVATE aminds_machine)
add_executable(test_cpu_neg tests/machine/test_cpu_neg.c)
target_link_libraries(test_cpu_neg PRIVATE aminds_machine)
add_executable(test_cpu_negx tests/machine/test_cpu_negx.c)
target_link_libraries(test_cpu_negx PRIVATE aminds_machine)
add_executable(test_cpu_addx_subx tests/machine/test_cpu_addx_subx.c)
target_link_libraries(test_cpu_addx_subx PRIVATE aminds_machine)
add_executable(test_cpu_abcd_sbcd tests/machine/test_cpu_abcd_sbcd.c)
target_link_libraries(test_cpu_abcd_sbcd PRIVATE aminds_machine)
add_executable(test_cpu_nbcd tests/machine/test_cpu_nbcd.c)
target_link_libraries(test_cpu_nbcd PRIVATE aminds_machine)
add_executable(test_cpu_tas tests/machine/test_cpu_tas.c)
target_link_libraries(test_cpu_tas PRIVATE aminds_machine)
add_executable(test_cpu_rtr tests/machine/test_cpu_rtr.c)
target_link_libraries(test_cpu_rtr PRIVATE aminds_machine)
add_executable(test_cpu_trapv tests/machine/test_cpu_trapv.c)
target_link_libraries(test_cpu_trapv PRIVATE aminds_machine)
add_executable(test_cpu_chk tests/machine/test_cpu_chk.c)
target_link_libraries(test_cpu_chk PRIVATE aminds_machine)
add_executable(test_cpu_exg tests/machine/test_cpu_exg.c)
target_link_libraries(test_cpu_exg PRIVATE aminds_machine)
add_executable(test_cpu_reset_stop tests/machine/test_cpu_reset_stop.c)
target_link_libraries(test_cpu_reset_stop PRIVATE aminds_machine)
add_executable(test_cpu_mulu_muls tests/machine/test_cpu_mulu_muls.c)
target_link_libraries(test_cpu_mulu_muls PRIVATE aminds_machine)
add_executable(test_cpu_divu_divs tests/machine/test_cpu_divu_divs.c)
target_link_libraries(test_cpu_divu_divs PRIVATE aminds_machine)
add_executable(test_cpu_movem tests/machine/test_cpu_movem.c)
target_link_libraries(test_cpu_movem PRIVATE aminds_machine)
add_executable(test_cpu_movem_write tests/machine/test_cpu_movem_write.c)
target_link_libraries(test_cpu_movem_write PRIVATE aminds_machine)
add_executable(test_cpu_movem_long tests/machine/test_cpu_movem_long.c)
target_link_libraries(test_cpu_movem_long PRIVATE aminds_machine)
add_executable(test_cpu_movep tests/machine/test_cpu_movep.c)
target_link_libraries(test_cpu_movep PRIVATE aminds_machine)
add_executable(test_cpu_address_error tests/machine/test_cpu_address_error.c)
target_link_libraries(test_cpu_address_error PRIVATE aminds_machine)
add_executable(test_cpu_address_error_data tests/machine/test_cpu_address_error_data.c)
target_link_libraries(test_cpu_address_error_data PRIVATE aminds_machine)
add_executable(test_cpu_address_error_add_sub tests/machine/test_cpu_address_error_add_sub.c)
target_link_libraries(test_cpu_address_error_add_sub PRIVATE aminds_machine)
add_executable(test_cpu_address_error_and_or tests/machine/test_cpu_address_error_and_or.c)
target_link_libraries(test_cpu_address_error_and_or PRIVATE aminds_machine)
add_executable(test_cpu_address_error_immediate tests/machine/test_cpu_address_error_immediate.c)
target_link_libraries(test_cpu_address_error_immediate PRIVATE aminds_machine)
add_executable(test_cpu_address_error_single_operand tests/machine/test_cpu_address_error_single_operand.c)
target_link_libraries(test_cpu_address_error_single_operand PRIVATE aminds_machine)
add_executable(test_cpu_address_error_shift_rotate tests/machine/test_cpu_address_error_shift_rotate.c)
target_link_libraries(test_cpu_address_error_shift_rotate PRIVATE aminds_machine)
add_executable(test_cpu_address_error_read_only tests/machine/test_cpu_address_error_read_only.c)
target_link_libraries(test_cpu_address_error_read_only PRIVATE aminds_machine)
add_executable(test_cpu_address_error_eor_addq_subq tests/machine/test_cpu_address_error_eor_addq_subq.c)
target_link_libraries(test_cpu_address_error_eor_addq_subq PRIVATE aminds_machine)
add_executable(test_cpu_address_error_mul_div_chk tests/machine/test_cpu_address_error_mul_div_chk.c)
target_link_libraries(test_cpu_address_error_mul_div_chk PRIVATE aminds_machine)
add_executable(test_cpu_address_error_move_cmpi_tst tests/machine/test_cpu_address_error_move_cmpi_tst.c)
target_link_libraries(test_cpu_address_error_move_cmpi_tst PRIVATE aminds_machine)
add_executable(test_cpu_address_error_ccr_sr_extend tests/machine/test_cpu_address_error_ccr_sr_extend.c)
target_link_libraries(test_cpu_address_error_ccr_sr_extend PRIVATE aminds_machine)
add_executable(test_cpu_address_error_movem tests/machine/test_cpu_address_error_movem.c)
target_link_libraries(test_cpu_address_error_movem PRIVATE aminds_machine)
add_executable(test_cpu_address_error_sp_relative tests/machine/test_cpu_address_error_sp_relative.c)
target_link_libraries(test_cpu_address_error_sp_relative PRIVATE aminds_machine)

# --- R0324 CPU Autovectored Interrupt Entry ---------------------------------
# am_cpu_request_autovector_interrupt (ADR-0012): the MC68000's own
# interrupt-recognition decision (level 7 nonmaskable, every other level
# taken only strictly above the sr interrupt mask, level 0 the idle
# encoding) plus entry via the SAME simple 6-byte frame, composing
# am_cpu_raise_exception verbatim and updating the mask to the
# acknowledged level. Closes ADR-0009's own second and last named
# extension point. See releases/R0324_CPU_Interrupt_Autovector/specs/.
add_executable(test_cpu_interrupt tests/machine/test_cpu_interrupt.c)
target_link_libraries(test_cpu_interrupt PRIVATE aminds_machine)

# --- R0325 Machine Timing: The CCK Master Clock -----------------------------
# Opens the Machine Timing milestone. am_timing_t stops being R0002's
# placeholder and becomes the virtual Amiga's master clock: a monotonic
# 64-bit colour-clock counter with the derived beam counters hpos/vpos/
# frame, for both video standards (PAL 227-CCK lines x 312 lines = 70,824
# CCK per frame; NTSC 227/228 alternating x 262 lines = 59,605), and
# am_machine_step acquires the historical meaning ADR-0003 deferred to
# this milestone - ADR-0013's clause (i), one CCK while the CPU is not
# yet driven by the step. step_count is retired. Zero diff on the CPU,
# Memory, Chipset, status and HAL sources. See
# releases/R0325_Machine_Timing_Master_Clock/specs/.
add_executable(test_timing_master_clock tests/machine/test_timing_master_clock.c)
target_link_libraries(test_timing_master_clock PRIVATE aminds_machine)

# --- R0395 Custom Chipset groundwork - the fixed DMA slot grid -----------------
# AHRM Figure 6-9 as data, plus the structural property that decides F-13.
add_executable(test_chipset_slot_grid tests/machine/test_chipset_slot_grid.c)
target_link_libraries(test_chipset_slot_grid PRIVATE aminds_machine)

# --- R0396 the bus trace instrument -------------------------------------------
add_executable(test_bus_trace tests/machine/test_bus_trace.c)
target_link_libraries(test_bus_trace PRIVATE aminds_machine)

# --- R0436 the HAL display sink - host mock (ADR-0044 D5) ----------------------
# The Platform Output boundary's model-side proof: a recording
# am_display_sink receives every completed line and the test byte-checks
# it against am_chipset_display_line - the observability proof that needs
# no board (the Pi 4 mailbox framebuffer is Francesco's bring-up, D4).
add_executable(test_display_sink tests/machine/test_display_sink.c)
target_link_libraries(test_display_sink PRIVATE aminds_machine)

# --- R0438 the HAL audio sink - host mock (ADR-0046 D6) -----------------------
# The Platform Output audio boundary's model-side proof: a recording
# am_audio_sink receives one mixed stereo sample per tap and the test
# checks it against am_chipset_audio_output summed by the accessor's own
# side map (C3), on the stateless cck % 64 cadence (C2/C4), off by default
# (bit-identity), with a two-channel same-side sum, and the underrun-hold
# proved as a device/mock output policy (R1), not machine state. The Pi 4
# PWM device is Francesco's bring-up (D5).
add_executable(test_audio_sink tests/machine/test_audio_sink.c)
target_link_libraries(test_audio_sink PRIVATE aminds_machine)

# --- R0443 the collision LUT - host equivalence test (ADR-0051 D2) -------------
# Compiles am_chipset.c with AM_COLLISION_LUT_SELFTEST (#include "am_chipset.c")
# so the static den_collide / den_collide_reference / g_clx_hits_lut are reached,
# and asserts the LUT path == the preserved pre-R0443 oracle over code x present
# x a broad clxcon sample (--full sweeps all 2^16 clxcon = 1.07B cases), plus the
# reset->$0001 and write-then-use state machine (Gate 2 C1/C2). The seven sibling
# symbols am_chipset.c references (cia/memory/timing) are stubbed in the test, so
# the single TU links standalone; no aminds_machine link. -I src/machine + include.
#
# R0452 (ADR-0055 D3): am_chipset.c now also references am_cia_port_b_pin
# and am_cia_port_a_input_bits (am_chipset_disk_sense). The frozen test file
# is not edited (Manifest Sec 36.2/11.3; R0455 corrected "11.2"); the two extra stubs come from
# tests/machine/single_tu_link_stubs.c, added here - and they TRAP, because
# this harness never reaches the disk derivation. Same for test_denise_hoists.
# R0518 (ADR-0066 D7, Manifest Sec 36.2): Denise left am_chipset.c for
# am_denise.c, so the three single-TU harnesses that #include "am_chipset.c"
# to reach the static den_* functions are RETARGETED to the Frozen Reference's
# copy (reference/src/machine, reference/include) - the code they were frozen
# against, byte-identical. The frozen test files are not edited.
add_executable(test_collision_lut releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c
               tests/machine/single_tu_link_stubs.c)
target_include_directories(test_collision_lut PRIVATE reference/src/machine reference/include)

# R0445 (ADR-0053 D3.ii) - the Denise pipeline hoists' preserved-reference
# equivalence test: den_shift_cck vs the mechanically extracted pre-R0445
# steps 1-3, and den_cpath + den_colour vs the pre-R0445 den_colour, both
# oracles under AM_DENISE_HOISTS_SELFTEST. Same single-TU shape as R0443's.
# R0452: + tests/machine/single_tu_link_stubs.c, as for test_collision_lut.
add_executable(test_denise_hoists releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c
               tests/machine/single_tu_link_stubs.c)
target_include_directories(test_denise_hoists PRIVATE reference/src/machine reference/include)  # R0518: the Reference's copy

# R0484 - den_shift_cck rewritten for cost: the same oracle (den_shift_reference,
# under AM_DENISE_HOISTS_SELFTEST) on the zero-plane, half-zero, drain and guard
# cases R0445's random domain never produces. Same single-TU shape.
add_executable(test_denise_serializer_step releases/R0484_Denise_Serializer_Step/tests/host/test_denise_serializer_step.c
               tests/machine/single_tu_link_stubs.c)
target_include_directories(test_denise_serializer_step PRIVATE reference/src/machine reference/include)  # R0518: the Reference's copy

# --- R0442 the colour LUT - host equivalence test (ADR-0050 D2) ----------------
# Compiles the Pi 4 sink TU am_fb_rpi4.c hosted (#include "am_fb_rpi4.c") and
# asserts the draw path's table index g_xrgb_lut[colour & 0x0FFF] reproduces
# the inline expand_12_to_xrgb8888(colour) over the WHOLE uint16 source domain
# - the byte-identity guarantee (D2). It is the first EXECUTED host test over
# an src/hal/rpi4 TU (the others link the model, not the HAL); the sink
# references no external symbol (every helper is static, reachable from an
# extern), so the single TU compiles and links standalone under
# -Wall -Wextra -Werror, with no target_link_libraries. -I src/hal/rpi4 and
# -I include put the sink and the aminds/ headers on the path.
add_executable(test_colour_lut releases/R0442_Display_Colour_LUT/tests/host/test_colour_lut.c)
target_include_directories(test_colour_lut PRIVATE src/hal/rpi4 include)
# R0488 (ADR-0058 A2): the sink's row mapping under LACE, both parities, the
# guards, the transitions and option (b)'s gating truth table - the same
# hosted-include pattern as test_colour_lut.
add_executable(test_interlace_presentation releases/R0488_Interlace_Presentation/tests/host/test_interlace_presentation.c)
target_include_directories(test_interlace_presentation PRIVATE src/hal/rpi4 include)

# --- R0454 the audio DMA chain - host adversarial unit (ADR-0056 D4/D5/D7) -----
# test_colour_lut's pattern: compiles the Pi 4 TU am_pwm_dma_rpi4.c hosted
# (#include) and drives its part 1 - the chain logic - through a port that is
# an adversarial simulated engine (a CB fetched from a simulated DRAM at every
# transfer start) and cache (a store visible only at its clean or an earlier
# random eviction). Asserts: every fresh segment exactly once and in order,
# R1 on every hold, D4's two-lap bound, no store to a reachable line, the
# watchdog and self-test fallbacks, re-init while live. Needs an AArch64 host,
# as test_colour_lut does (part 2's cache/timer instructions compile, never run).
add_executable(test_pwm_dma_chain releases/R0454_Audio_DMA_Delivery/tests/host/test_pwm_dma_chain.c)
target_include_directories(test_pwm_dma_chain PRIVATE src/hal/rpi4 include)

# R0454 (ADR-0056 A3.5, RATIFIED 2026-09-12): the elastic controller's
# per-field instrument window, compiled hosted. am_audio_rs_window.c is pure
# arithmetic by construction - no MMIO, no timer, no print - which is what
# lets this test exist at all; A2's rs_step window lived inside the MMIO TU
# and was never host-checked. Asserts the step statistics and their 250-field
# edge, the end-of-run step, the mean, the leads with a negative one, q_dl
# and its largest jump, the reset, the snapshot's immutability under later
# fields, and the two sawtooth cases A3.5 pre-declares (a wrapping one that
# must reach the 86-pair trigger, a no-wrap one that must stay under it).
add_executable(test_audio_rs_window releases/R0454_Audio_DMA_Delivery/tests/host/test_audio_rs_window.c)
target_include_directories(test_audio_rs_window PRIVATE src/hal/rpi4 include)
# R0489: the per-status-window block of the same unit (R-AUD1).
add_executable(test_audio_status_window releases/R0489_Audio_Status_Window/tests/host/test_audio_status_window.c)
target_include_directories(test_audio_status_window PRIVATE src/hal/rpi4 include)
# R0460 (ADR-0057 D2): the PMU reading's arithmetic, host-checked. The
# register access is target-only; the wrap arithmetic and the rates are
# not - and they are the part that went wrong on 2026-09-04, when six
# counters printed as residues modulo 2^32 and cost a research session.
# They live as pure inline functions in am_pmu_rpi4.h so this test can
# exist at all.
add_executable(test_pmu_arithmetic releases/R0460_Image_Layout_Policy/tests/host/test_pmu_arithmetic.c)
target_include_directories(test_pmu_arithmetic PRIVATE src/hal/rpi4 include)

# R0461 (ADR-0058 D7): the presented rectangle checked against the
# model's OWN GATE - the same DIWSTRT/DIWSTOP comparison am_chipset.c
# evaluates per period - so a correction to the window derivation fails
# here instead of leaving the platform presenting the old rectangle.
add_executable(test_display_window releases/R0461_Display_Fidelity_Mapping/tests/host/test_display_window.c)
target_include_directories(test_display_window PRIVATE include)

# R0463 (ADR-0059 D2/D3, specs/sd_storage_path.md §8.1 items 1-4): the EMMC2
# block device's logic - identification, the divider, the transactions, the
# error path and the wait hook - compiled hosted from the shipped TU
# am_sd_rpi4.c (#include, test_pwm_dma_chain's pattern) and driven through
# its port against a scripted fake controller. Needs an AArch64 host, as
# test_pwm_dma_chain does (the MMIO port's system-register reads compile,
# never run).
add_executable(test_sd_rpi4 releases/R0463_SD_Storage_Path/tests/host/test_sd_rpi4.c)
target_include_directories(test_sd_rpi4 PRIVATE src/hal/rpi4 include)
# R0463 (ADR-0059 D9, spec §7, §8.1 item 5): the on-board SHA-256 from FIPS
# 180-4 against NIST's example values and against sha256sum, which the test
# runs itself - GNU coreutils is a host prerequisite of this check.
add_executable(test_sha256 releases/R0463_SD_Storage_Path/tests/host/test_sha256.c)
target_include_directories(test_sha256 PRIVATE src/hal/rpi4)

# R0463 Gate 3 part 2 (ADR-0059 D4/D5/D6/D8, ADR-0060 S3; spec §5, §8.1 item
# 7, §8.2): the storage file, driven hosted against REAL FAT images. This is
# the release's whole point compiled twice: am_storage_rpi4.c has no MMIO, so
# the very translation unit the Pi 4 image will carry is linked here with the
# pinned FatFs and a file-backed block device, and mounts images built by
# dosfstools and mtools - never by FatFs's own f_mkfs (ADR-0060 S2, "Test
# independence"). The corruptions are raw byte edits made by the test itself,
# through its own FAT parser, so the guards are not checked with the library
# they guard. The images are built into the build tree and never committed.
add_executable(test_storage_rpi4 releases/R0463_SD_Storage_Path/tests/host/test_storage_rpi4.c src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c)
target_sources(test_storage_rpi4 PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_storage_rpi4 PRIVATE src/hal/rpi4 third_party/fatfs include)
target_compile_definitions(test_storage_rpi4 PRIVATE
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0463_storage_images"
    AM_STORAGE_TEST_GENERATOR="${CMAKE_SOURCE_DIR}/releases/R0463_SD_Storage_Path/tests/host/make_storage_images.sh")

# R0466 Gate 3 (ADR-0059 Amendment A1, CONV-SD9; specs/sd_write_speed.md §6.1
# C and D): THE RUN COALESCING ITSELF - the release's own objective. It drives
# the same shipped am_storage_rpi4.c against the same real FAT images, through
# a block device that RECORDS EVERY (lba, count) rather than counting calls,
# and derives what it expects from the LOAD's own reads instead of from a
# hard-coded figure. The fourth image (csize8.img, 4 KiB clusters) is built by
# the same pinned generator and is why the multi-sector seam paths are
# exercised at all.
add_executable(test_storage_runs releases/R0466_SD_Write_Speed/tests/host/test_storage_runs.c src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c)
target_sources(test_storage_runs PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_storage_runs PRIVATE src/hal/rpi4 third_party/fatfs include)
target_compile_definitions(test_storage_runs PRIVATE
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0466_storage_images"
    AM_STORAGE_TEST_GENERATOR="${CMAKE_SOURCE_DIR}/releases/R0463_SD_Storage_Path/tests/host/make_storage_images.sh")

# --- R0352 Machine Timing - The Timed Bus Path --------------------------------
# The Machine Bus (am_bus), Memory's bus attachment and untimed storage path,
# the grant loop, and am_machine_step's clause (iii): a step is now one
# instruction, charged at its documented cost with bus waits included. See
# docs/adr/0015-timed-bus-path.md and
# releases/R0352_Machine_Timing_Timed_Bus_Path/specs/.
add_executable(test_machine_timed_bus tests/machine/test_machine_timed_bus.c)
target_link_libraries(test_machine_timed_bus PRIVATE aminds_machine)

# --- R0353 Machine Timing - Boundary Poll, Clause (ii), STOP, X-C7 ------------
# ADR-0015 Decisions 10/11, the second implementation half: am_machine_step's
# boundary interrupt poll (am_chipset_ipl, the presented IPL2-IPL0 level),
# clause (ii) - a taken autovectored entry IS the whole step, charged through
# the same boundary as an instruction from convention X-C7 (Table 8-14's
# Interrupt 44(5/3) as printed) - and clause (i)'s stopped case: am_cpu_t gains
# a `stopped` flag, set by STOP and cleared by a taken entry, so a halted step
# is exactly one CCK. Level 7 is edge-detected against the bus's own sample
# history. ADR-0012's two halves close together, and its ordering-fidelity
# re-examination is discharged against the implemented bus path. See
# docs/adr/0015-timed-bus-path.md and
# releases/R0353_Machine_Timing_Boundary_Poll_Stop/specs/.
# R0451 (ADR-0024 Amendment A1): X-C7 is DISCHARGED - the entry performs
# the interrupt acknowledge as an E-synchronized cycle and publishes the
# same cell EXACT, charged 20 + dur CCK plus any slot wait. This live suite
# carries the disclosed revision (13 assertions and 3 premise narrations,
# re-derived from the rule inside the test); R0353's frozen record is
# untouched. The echo label below drops "X-C7" for the same reason.
add_executable(test_machine_boundary_poll tests/machine/test_machine_boundary_poll.c)
target_link_libraries(test_machine_boundary_poll PRIVATE aminds_machine)

# --- R0326 CPU Instruction Timing Exposure ----------------------------------
# ADR-0014: am_cpu_t gains one execution-state field,
# last_instruction_timing - the documented n(r/w) of the most recent
# SUCCESSFUL execution, from the M68000 User's Manual Section 8, in word
# bus cycles - published by the code that completed the execution and
# classified NONE / UNAVAILABLE / EXACT / MAXIMUM / CONVENTION. Each
# dispatch row carries a publishes_timing gate and the dispatcher writes
# UNAVAILABLE behind it, so a not-yet-attached form reports a disclosed
# absence and never a stale number. Nothing is charged or wired; the
# machine's observable execution timeline is unchanged. See
# releases/R0326_CPU_Instruction_Timing_Exposure/specs/.
add_executable(test_cpu_timing_exposure tests/machine/test_cpu_timing_exposure.c)
target_link_libraries(test_cpu_timing_exposure PRIVATE aminds_machine)

# The actual-versus-documented cross-check. This executable, and only
# this one, is linked with GNU ld symbol interposition on the six
# am_memory_* accessors so the test can count the word bus cycles the
# handlers ACTUALLY perform and compare them with the documented ones -
# specs/instruction_timing_semantics.md Sec 7. No machine source and no
# call site is touched: the instrument exists only in this binary
# (Manifest Sec 15.7, validation mechanisms must not become part of the
# machine model).
add_executable(test_cpu_timing_access_count tests/machine/test_cpu_timing_access_count.c)
target_link_libraries(test_cpu_timing_access_count PRIVATE aminds_machine)
target_link_options(test_cpu_timing_access_count PRIVATE
    -Wl,--wrap=am_memory_read8
    -Wl,--wrap=am_memory_read16
    -Wl,--wrap=am_memory_read32
    -Wl,--wrap=am_memory_write8
    -Wl,--wrap=am_memory_write16
    -Wl,--wrap=am_memory_write32
)

# R0327 (Machine Timing milestone, data-rollout batch B1): the 76
# MOVE.B/W/L and MOVEA.W/L dispatch rows of Tables 8-2/8-3, all EXACT,
# transcribed and attached independently of R0326's own proof-set forms.
# See releases/R0327_CPU_Instruction_Timing_Move/specs/.
add_executable(test_cpu_timing_move tests/machine/test_cpu_timing_move.c)
target_link_libraries(test_cpu_timing_move PRIVATE aminds_machine)

# R0328 (Machine Timing milestone, data-rollout batch B2): the 77
# ADD.B/W/L and ADDA.W/L dispatch rows of Table 8-4's ADD/ADDA row,
# composed with Table 8-1's effective-address cells. See
# releases/R0328_CPU_Instruction_Timing_Add/specs/.
add_executable(test_cpu_timing_add tests/machine/test_cpu_timing_add.c)
target_link_libraries(test_cpu_timing_add PRIVATE aminds_machine)

# R0329 (Machine Timing milestone, data-rollout batch B3): the 78
# SUB.B/W/L and SUBA.W/L dispatch rows of Table 8-4's SUB row, composed
# with Table 8-1's effective-address cells. See
# releases/R0329_CPU_Instruction_Timing_Sub/specs/.
add_executable(test_cpu_timing_sub tests/machine/test_cpu_timing_sub.c)
target_link_libraries(test_cpu_timing_sub PRIVATE aminds_machine)

# R0330 (Machine Timing milestone, data-rollout batch B4): the 106
# AND.B/W/L and OR.B/W/L dispatch rows of Table 8-4's AND/OR rows,
# composed with Table 8-1's effective-address cells. See
# releases/R0330_CPU_Instruction_Timing_And_Or/specs/.
add_executable(test_cpu_timing_and_or tests/machine/test_cpu_timing_and_or.c)
target_link_libraries(test_cpu_timing_and_or PRIVATE aminds_machine)

# R0331 (Machine Timing milestone, data-rollout batch B5): the 24
# EOR.B/W/L dispatch rows of Table 8-4's EOR row - a genuinely
# different shape from every prior batch (its op<ea>,Dn column is a
# complete standalone value for EOR Dn,Dn, not a composition base).
# See releases/R0331_CPU_Instruction_Timing_Eor/specs/.
add_executable(test_cpu_timing_eor tests/machine/test_cpu_timing_eor.c)
target_link_libraries(test_cpu_timing_eor PRIVATE aminds_machine)

# R0332 (Machine Timing milestone, data-rollout batch B6): the 57
# CMP.B/W/L and CMPA.W/L dispatch rows of Table 8-4's CMP/CMPA row,
# composed with Table 8-1's effective-address cells - the row's own
# Long line carries no ** bump marker at all, unlike ADD/SUB/AND/OR.
# See releases/R0332_CPU_Instruction_Timing_Cmp/specs/.
add_executable(test_cpu_timing_cmp tests/machine/test_cpu_timing_cmp.c)
target_link_libraries(test_cpu_timing_cmp PRIVATE aminds_machine)

# R0333 (Machine Timing milestone, data-rollout batch B7, first slice):
# the 48 ADDI.B/W/L and SUBI.B/W/L dispatch rows of Table 8-5's ADDI
# and SUBI rows - the first batch to attach data from a table other
# than Table 8-4 (which B1-B6 closed out completely).
# See releases/R0333_CPU_Instruction_Timing_Addi_Subi/specs/.
add_executable(test_cpu_timing_addi_subi tests/machine/test_cpu_timing_addi_subi.c)
target_link_libraries(test_cpu_timing_addi_subi PRIVATE aminds_machine)

# R0334 (Machine Timing milestone, data-rollout batch B7, second
# slice): the 72 ANDI.B/W/L, EORI.B/W/L, and ORI.B/W/L dispatch rows of
# Table 8-5's own ANDI/EORI/ORI rows. ANDI/EORI/ORI's own "ANDI to
# CCR"/"to SR" forms (Table 8-12) are deliberately excluded, left
# UNAVAILABLE for a future batch.
# See releases/R0334_CPU_Instruction_Timing_Andi_Eori_Ori/specs/.
add_executable(test_cpu_timing_andi_eori_ori tests/machine/test_cpu_timing_andi_eori_ori.c)
target_link_libraries(test_cpu_timing_andi_eori_ori PRIVATE aminds_machine)

# R0335 (Machine Timing milestone, data-rollout batch B7, third
# slice): the 24 CMPI.B/W/L dispatch rows of Table 8-5's own CMPI row
# - a genuinely different shape, its own "op #,M" column is read-only
# (the same "compare never stores" shape CMP had at Table 8-4).
# See releases/R0335_CPU_Instruction_Timing_Cmpi/specs/.
add_executable(test_cpu_timing_cmpi tests/machine/test_cpu_timing_cmpi.c)
target_link_libraries(test_cpu_timing_cmpi PRIVATE aminds_machine)

# R0336 (Machine Timing milestone, data-rollout batch B7, fourth
# slice): the single MOVEQ dispatch row of Table 8-5's own MOVEQ row -
# the smallest possible slice, one constant, no addressing-mode
# surface, no extension word at all.
# See releases/R0336_CPU_Instruction_Timing_Moveq/specs/.
add_executable(test_cpu_timing_moveq tests/machine/test_cpu_timing_moveq.c)
target_link_libraries(test_cpu_timing_moveq PRIVATE aminds_machine)

# R0337 (Machine Timing milestone, data-rollout batch B7, fifth and
# final slice): the 52 ADDQ.B/W/L and SUBQ.B/W/L dispatch rows of
# Table 8-5's own ADDQ/SUBQ rows - closing Table 8-5 entirely. A 3-bit
# quick immediate at bits 11-9, no extension word, a genuine three-way
# destination split (op #,Dn / op #,An / op #,M, the first two both
# standalone).
# See releases/R0337_CPU_Instruction_Timing_Addq_Subq/specs/.
add_executable(test_cpu_timing_addq_subq tests/machine/test_cpu_timing_addq_subq.c)
target_link_libraries(test_cpu_timing_addq_subq PRIVATE aminds_machine)

# R0338 (Machine Timing milestone, data-rollout batch B8, first
# slice): the 96 CLR.B/W/L, NEG.B/W/L, NEGX.B/W/L, and NOT.B/W/L
# dispatch rows of Table 8-6's own identical-shaped rows - the first
# batch to leave Table 8-5 behind (B7's five slices closed it
# entirely).
# See releases/R0338_CPU_Instruction_Timing_Clr_Neg_Negx_Not/specs/.
add_executable(test_cpu_timing_clr_neg_negx_not tests/machine/test_cpu_timing_clr_neg_negx_not.c)
target_link_libraries(test_cpu_timing_clr_neg_negx_not PRIVATE aminds_machine)

# R0339 (Machine Timing milestone, data-rollout batch B8, second
# slice): the 8 NBCD dispatch rows of Table 8-6's own NBCD row -
# Byte-only, one size, sharing CLR/NEG/NEGX/NOT's own exact shape.
# See releases/R0339_CPU_Instruction_Timing_Nbcd/specs/.
add_executable(test_cpu_timing_nbcd tests/machine/test_cpu_timing_nbcd.c)
target_link_libraries(test_cpu_timing_nbcd PRIVATE aminds_machine)

# R0340 (Machine Timing milestone, data-rollout batch B8, third
# slice): the 8 TAS dispatch rows of Table 8-6's own TAS row. TAS's
# own printed Memory cost is genuinely higher than a plain
# read-then-write pair would need - the MC68000's own indivisible
# (locked) read-modify-write bus cycle for TAS, which this model does
# not reproduce (newly-registered disclosed simplification S-2,
# exception-list entry X-P7, extending R0326's own Class P framework).
# See releases/R0340_CPU_Instruction_Timing_Tas/specs/.
add_executable(test_cpu_timing_tas tests/machine/test_cpu_timing_tas.c)
target_link_libraries(test_cpu_timing_tas PRIVATE aminds_machine)

# R0341 (Machine Timing milestone, data-rollout batch B8, fourth
# slice): the 16 Scc dispatch rows of Table 8-6's own Scc row - the
# campaign's first outcome-dependent EXACT publication, resolved as an
# ordinary application of the Bcc/STOP/DIVU mechanism (Gate 0: Classes
# M/P/C unnecessary, no escalation). Scope is the Register column only
# - no memory-form Scc handler exists anywhere in this codebase.
# See releases/R0341_CPU_Instruction_Timing_Scc/specs/.
add_executable(test_cpu_timing_scc tests/machine/test_cpu_timing_scc.c)
target_link_libraries(test_cpu_timing_scc PRIVATE aminds_machine)

# R0342: CPU Instruction Timing, Batch B8 slice 5 (TST) - Table 8-6's own
# last remaining mnemonic, closing the table. Read-only at every size:
# Memory base equals Register (4(1/0)), unlike every other Table 8-6
# mnemonic's own "double for Long" pattern. Composed with the same shared
# Table 8-1 EA time already reused since R0328.
# See releases/R0342_CPU_Instruction_Timing_Tst/specs/.
add_executable(test_cpu_timing_tst tests/machine/test_cpu_timing_tst.c)
target_link_libraries(test_cpu_timing_tst PRIVATE aminds_machine)

# R0343: CPU Instruction Timing, Batch B9 (Table 8-7 Shift/Rotate) - the
# campaign's first COMPUTED publication: n = base + 2*count, the
# documented formula ADR-0014 Decision 4 provides for. One printed row
# covers all eight mnemonics; memory forms are word-only.
# See releases/R0343_CPU_Instruction_Timing_Shift_Rotate/specs/.
add_executable(test_cpu_timing_shift_rotate tests/machine/test_cpu_timing_shift_rotate.c)
target_link_libraries(test_cpu_timing_shift_rotate PRIVATE aminds_machine)

# R0344: CPU Instruction Timing, Batch B10 (Table 8-8 Bit Manipulation) -
# the first batch to mix MAXIMUM and EXACT rows: the six starred Long
# register forms of BCHG/BCLR/BSET publish MAXIMUM (ADR-0014 Class M),
# while BTST's own unstarred Long forms stay EXACT.
# See releases/R0344_CPU_Instruction_Timing_Bit_Manipulation/specs/.
add_executable(test_cpu_timing_bit_manipulation tests/machine/test_cpu_timing_bit_manipulation.c)
target_link_libraries(test_cpu_timing_bit_manipulation PRIVATE aminds_machine)

# R0345: CPU Instruction Timing, Batch B11 (Table 8-9 Conditional) - BRA,
# BSR and the 16 DBcc forms, closing the table Bcc's own proof set opened
# at R0326. DBcc carries THREE outcome-dependent cells (Scc's R0341
# pattern extended from two to three, differing in r as well as n), and
# the byte-displacement branches add exception-list entries X-P8/X-P9,
# with DBcc's counter-expired cell as X-P10.
# See releases/R0345_CPU_Instruction_Timing_Conditional/specs/.
add_executable(test_cpu_timing_conditional tests/machine/test_cpu_timing_conditional.c)
target_link_libraries(test_cpu_timing_conditional PRIVATE aminds_machine)

# R0346: CPU Instruction Timing, Batch B12 - Table 8-10's JMP/JSR/LEA/PEA
# rows (28 forms, control addressing modes only). MOVEM is deliberately a
# separate Release: register-count-dependent cost plus two
# transcription-flagged cells quarantined by R0326 Sec 8.3.
# See releases/R0346_CPU_Instruction_Timing_Jmp_Jsr_Lea_Pea/specs/.
add_executable(test_cpu_timing_jmp_jsr_lea_pea tests/machine/test_cpu_timing_jmp_jsr_lea_pea.c)
target_link_libraries(test_cpu_timing_jmp_jsr_lea_pea PRIVATE aminds_machine)

# R0347: CPU Instruction Timing, Batch B13 (Table 8-10 MOVEM) - closes the
# table. First forms whose n, r AND w are all count-dependent; two cells
# publish CONVENTION (X-C3/X-C4), settling R0326 Sec 8.3's quarantine;
# every memory-to-register form carries S-3/X-P12.
# See releases/R0347_CPU_Instruction_Timing_Movem/specs/.
add_executable(test_cpu_timing_movem tests/machine/test_cpu_timing_movem.c)
target_link_libraries(test_cpu_timing_movem PRIVATE aminds_machine)

# R0348: CPU Instruction Timing, Batch B14 (Table 8-11 Multiprecision) -
# ADDX, SUBX, CMPM, ABCD, SBCD. All 19 forms match their documented r/w
# exactly: no exception entry, no convention, nothing disclosed. Carries
# the placeholder swap CMPM.W -> MULU.W (An).
# See releases/R0348_CPU_Instruction_Timing_Multiprecision/specs/.
add_executable(test_cpu_timing_multiprecision tests/machine/test_cpu_timing_multiprecision.c)
target_link_libraries(test_cpu_timing_multiprecision PRIVATE aminds_machine)

# R0349: CPU Instruction Timing, Batch B15 (Table 8-12 Miscellaneous) -
# 64 rows plus ILLEGAL. Settles the campaign's LAST quarantined cell as
# X-C5 (RTR), and explains the MOVE to CCR / MOVE to SR asymmetry R0326
# noticed but left unquarantined.
# See releases/R0349_CPU_Instruction_Timing_Miscellaneous/specs/.
add_executable(test_cpu_timing_miscellaneous tests/machine/test_cpu_timing_miscellaneous.c)
target_link_libraries(test_cpu_timing_miscellaneous PRIVATE aminds_machine)

# R0350: CPU Instruction Timing, Batch B16 (Table 8-13 MOVEP) - four rows.
# MOVEP's documented counts are BYTE counts, unlike every other Section 8
# table; all four cells match the model exactly.
# See releases/R0350_CPU_Instruction_Timing_Movep/specs/.
add_executable(test_cpu_timing_movep tests/machine/test_cpu_timing_movep.c)
target_link_libraries(test_cpu_timing_movep PRIVATE aminds_machine)

# R0351: CPU Instruction Timing, Batch B17 - Table 8-4's starred
# MULU/MULS/DIVU/DIVS residue, 43 rows. THE CAMPAIGN'S FINAL DATA BATCH:
# all 1164 dispatch rows now publish. MULU/MULS adopt the documented
# exact formula 38+2n (EXACT); DIVU/DIVS stay Class M (MAXIMUM).
# See releases/R0351_CPU_Instruction_Timing_Mul_Div/specs/.
add_executable(test_cpu_timing_mul_div tests/machine/test_cpu_timing_mul_div.c)
target_link_libraries(test_cpu_timing_mul_div PRIVATE aminds_machine)

# R0355 (Memory System milestone): the historical address map of the
# reference A500 (ADR-0016) - window-decode probes for every normative-
# table row, 24-bit masking and the $FFFFFE wrap, the ROM loading
# contract, the DEVICE/UNMAPPED conventions, the storage sextet's
# host-API errors, the memfault harness self-test, and the disclosed
# interim timing posture. A MEMFAULT_SUITES member - see the list below.
add_executable(test_memory_map tests/machine/test_memory_map.c)
target_link_libraries(test_memory_map PRIVATE aminds_machine)

# R0406 (ADR-0022, Custom Chipset milestone): the 8520 CIA pair. TWO
# suites, on the split the design document draws - the chip as a pure
# component, and the chip wired into the machine.
#
# test_cia_core covers the register file, timers, TOD, ICR, ports and
# the node0153 reset state against Appendix F's own quoted rules; it
# joins the build unchanged from the standalone verification R0405
# performed outside CMake.
#
# test_machine_cia covers everything the chip core deliberately does not
# know: the window decode and its don't-cares, convention CC-1's lane
# composition, the OVL derivation, the RESET re-route, the three tick
# derivations, determinism across two machines, and BOTH halves of the
# two-behaviour coverage obligation (attached vs bench).
add_executable(test_cia_core tests/machine/test_cia_core.c)
target_link_libraries(test_cia_core PRIVATE aminds_machine)

add_executable(test_machine_cia tests/machine/test_machine_cia.c)
target_link_libraries(test_machine_cia PRIVATE aminds_machine)

# R0407 (ADR-0023, Custom Chipset milestone): the interrupt backbone.
# ONE suite, because there is no pure-component half to split off - the
# backbone only exists between components. It covers the register
# protocol and its two conventions (CC-7 byte writes, CC-8 bit 15), the
# level derivation over F-II5's whole map, the soft-interrupt and full
# CIA chains end to end, interpretation I-4's observable in BOTH clear
# orders, the RESET clause, CC-9's composition with the expansion
# connector, and determinism across the lot.
#
# Ordering and reachability assertions ONLY: this is the first corpus to
# encode CIA access timing (H-M4) and the custom window's ARBITRATED
# class (H-M7), both open hypotheses later releases change, so no
# assertion in it rests on a colour-clock total (ADR-0023 D7's rider).
add_executable(test_machine_interrupts tests/machine/test_machine_interrupts.c)
target_link_libraries(test_machine_interrupts PRIVATE aminds_machine)

# R0408 (ADR-0024, Custom Chipset milestone): E-synchronized access -
# the third bus access class. ONE suite, and its eight groups are the
# eight the design document names: the per-phase cost table over all
# five reachable E phases, the two extremes, the transfer-at-the-anchor
# observable that separates ADR-0024 revision 2 from revision 1, the
# word and long-access invariants, the E wait composing ON TOP of a
# documented total, the other two classes' costs unchanged, determinism,
# and the trace record's new sibling field.
#
# No oracle covers any of it: SingleStepTests and MCL68 are CPU-only and
# never touch the CIA windows, so the evidence here is purpose-built
# assertions against the M68000 User's Manual's Appendix B and Sec 4.1.1
# / 10.11 / 3.7.
add_executable(test_esync_access tests/machine/test_esync_access.c)
target_link_libraries(test_esync_access PRIVATE aminds_machine)

# R0451 (ADR-0024 Amendment A1, Historical Boot milestone): the autovectored
# interrupt acknowledge as an E-synchronized bus cycle - one CPU-space word
# read, class ESYNC, at $FFFFF0 | level << 1, performed at the entry's start
# through am_memory_iack_cycle (convention C-IA1). ONE suite, and its eleven
# groups are A1.5 items 1-11 in order: the entry total at all five boundary
# phases (20 + dur + slot wait), both anchor parities, the UNCONDITIONED
# vector read, the acknowledge under a saturated chip bus, the trace record,
# the bench no-op, level validation, a participant failure during the E
# wait, a vector-read failure after the acknowledge, X-P16's real (3/3), and
# the Interrupt cell 44(5/3) published EXACT (X-C7 discharged). Item 12 is
# the revision of test_machine_boundary_poll and test_cpu_timing_exposure;
# item 13 is check_bus_discipline.sh's mutation run (the release's
# tests/host/). No oracle covers an interrupt entry through a bus.
add_executable(test_iack_esync tests/machine/test_iack_esync.c)
target_link_libraries(test_iack_esync PRIVATE aminds_machine)

# R0409 (ADR-0025, Custom Chipset milestone): the Agnus skeleton - the
# beam registers, DMACON, and VERTB. ONE suite, and its six groups are
# the six the design document's Sec 5 names: the beam's composition on
# both profiles (including the NTSC long line's slot 227, reached
# through am_chipset_beam_read because the bus can never grant an odd
# slot), the DMACON SET/CLR protocol with I-7's read-only zeros, the
# VERTB chain from frame wrap to the level-3 autovector at $06C, the two
# deliberately unclaimed counter-write addresses, determinism, and the
# claimed set plus the new API's argument contract.
#
# Beam values depend on WHEN a cycle is granted, so every beam assertion
# is a COMPOSITION check against the counters at the transfer instant -
# never a hardcoded position reached by counting access costs (ADR-0025
# D7's restatement of ADR-0023 D7's rider, H-M7 being the substrate).
# The one timing property asserted as such is the R0356 parity rule's
# emergent observable: a CPU-visible beam read always lands on an even
# hpos. H-1's NTSC long-line PHASE is never asserted; the long-line test
# derives its expectation from the public am_timing_line_length().
#
# No oracle covers any of it: SingleStepTests and MCL68 are CPU-only and
# never touch $DFF000.
add_executable(test_agnus_skeleton tests/machine/test_agnus_skeleton.c)
target_link_libraries(test_agnus_skeleton PRIVATE aminds_machine)

# R0410 (ADR-0026, Custom Chipset milestone): BITPLANE DMA - the fetch
# engine, the slot theft, and the threaded storage path. ONE suite, and
# its ten groups are the ten the design document's Sec 7 names: the
# lores slot map at BPU 1-4 (nothing stolen), the theft at BPU 5-6 with
# the trace discriminating steal_wait from waits, the hires lockout at
# BPU=4 with BPU=3's half-theft between the extremes, pointer/modulo
# arithmetic including the 18-bit wrap and the mode-aware gate BOTH
# ways, the seven-case DDF arithmetic table, per-slot enable semantics,
# the vertical gate and the modulo boundary's two settled edges, the
# CC-14/CC-15/CC-16 conventions with the clamp and the fetch engine's
# own denial bound (R0411 retired the machine-wide one: a Copper MOVE
# run claims every even slot), BPLxDAT and the long-word pointer idiom,
# and determinism over a whole fetch-active frame.
#
# The DDF rule has its own transcription INSIDE the suite - F-BP8's
# hardware mask, F-BP9's hardware clamp, F-BP2's 8-CCK lores / 4-CCK
# hires units - checked against the seven printed figures before it is
# used for anything else. A test that took its expectation from
# am_chipset.c would prove nothing.
#
# Two cross-checks worth naming because they are the source's own
# arithmetic rather than the model's: four lores planes claim exactly 80
# colour clocks per line, and four hires planes claim exactly 160 - both
# node012B's own figures, REPRODUCED by the unit rule rather than
# assumed by it.
#
# No oracle covers any of it: SingleStepTests and MCL68 are CPU-only and
# never touch $DFF000 or Agnus.
add_executable(test_bitplane_dma tests/machine/test_bitplane_dma.c)
target_link_libraries(test_bitplane_dma PRIVATE aminds_machine)

# R0411 (ADR-0027, Custom Chipset milestone): THE COPPER - the first
# guest-programmable agent, and the arbiter's second real competitor.
# ONE suite, and its nine groups are the nine the design document's
# Sec 6 names: the registers (the composing location pairs, COPCON's one
# sourced bit, and the STROBE class firing on reads as well as writes),
# MOVE end to end with F-CP1's four colour clocks, the CDANG gate's
# suppress-and-continue, the WAIT vectors, SKIP in both directions, the
# programmed jump, the stop idiom against node004B's $FFE2 ceiling, the
# full COPER chain from a list in chip RAM to the level-3 autovector at
# $06C, and priority plus determinism.
#
# GROUP 4 IS BUILT FROM THE MANUAL'S OWN LISTINGS, and that is the
# release's central lesson rather than a stylistic choice. ADR-0027
# revision 1 shipped a comparison mask that zeroed VP7, and the group 4
# its design proposed could not detect the error - every assertion in it
# passed under the broken formula. The vectors here are printed
# listings with printed results (node0054's $9601,$FF00 waiting for LINE
# 150; node004D's WAIT (0,255) at LINE 255; node005B's two loops and its
# own numeric sentence about waiting for $0F above line 128), and each
# assertion names what the withdrawn formula produced instead.
#
# One vector deliberately contradicts the manual's own comment:
# node005B's `DC.W $FF01,$FE01 ; Skip if VP>=255` has VE0 = 0 in the
# encoding, so it fires from VP >= 254. The vector is written from the
# encoding and the comment recorded as loose - the model is not bent to
# a comment.
#
# No oracle covers any of it: SingleStepTests and MCL68 are CPU-only and
# never touch $DFF000 or Agnus.
add_executable(test_copper tests/machine/test_copper.c)
target_link_libraries(test_copper PRIVATE aminds_machine)

# R0412 (ADR-0028, Custom Chipset milestone): SPRITE DMA - the eight
# fixed-slot channels, and the machine's FIRST fixed-grid DMA client.
# ONE suite, and its nine groups are the nine the design document's
# Sec 6 names: the forty-eight registers with the arm/disarm write
# semantics from ALL THREE writers (CPU, Copper MOVE, the channel's own
# DMA fetch), the control fetch end to end with the sixteen slot
# positions asserted against R0395's FROZEN am_chipset_slot_class, the
# manual's own spaceship, reuse and the zero-height edge, the gate (a
# shut SPREN FREEZES a channel, which is distinct from denial), CC-21's
# two clauses with the node02D2 cross-engine demonstration behind them,
# the full twelve-row steal table with BOTH grades of theft, the null
# sprite's quiet field, and determinism over a whole sprite-active
# frame.
#
# GROUP 3 IS BUILT FROM THE MANUAL'S OWN PRINTED STRUCTURE, and that is
# the release's central lesson rather than a stylistic choice. ADR-0028
# revision 1 shipped a state machine whose transitions did not follow
# from its own conditions in three reachable cases, and a slot formula
# that placed sprites 4-7 outside the frozen region. The vectors here
# are the printed spaceship ($6D60,$7200, five descriptor pairs, an
# all-zero terminator - FOURTEEN words) and the printed reuse structure
# ($8080,$8D00, thirteen display lines), so the fetch COUNTS come from
# the source rather than from the model.
#
# The steal table is asserted against R0410's frozen fetch patterns
# through the live engine's own recorded claim, twelve rows, each row's
# CUMULATIVE cell list spelled out; and both grades of theft have their
# own rows - the fully-denied channel that stays quiet, and the
# flagship half-denied one (lores $30, BPU 2, $33 only - re-based by
# ADR-0030: at BPU 1 the corrected grid steals nothing) whose one-word
# shear is priced exactly: 8 of the structure's 14 words.
#
# No oracle covers any of it: SingleStepTests and MCL68 are CPU-only and
# never touch $DFF000 or Agnus.
add_executable(test_sprite_dma tests/machine/test_sprite_dma.c)
target_link_libraries(test_sprite_dma PRIVATE aminds_machine)

# R0413 - Custom Chipset: AUDIO DMA (ADR-0029, Accepted subject to
# ratification after four Gate 2 attempts). The machine's THIRD ENGINE
# CLASS: four state machines that RAISE A REQUEST, are served at one
# fixed odd slot per line each ($0D + 2x), count their own period and
# length at colour-clock rate, and are the first clients to both WRITE
# and READ the interrupt latch.
#
# Nine groups, the design's own list: the 26 decode rows and ADKCON's
# SET/CLR; node00E5's start sequence with the LATCH INTERRUPT on the
# first arrival; the pipelining discard and D9's re-derived CADENCE
# (with the LEN 2 edge as its own disclosed case); the main loop with
# BOTH manual vectors kept separate - node02D9's sinewave.asm end to end
# and node00DA's sixteen-word table at its own rate; node00E4's block
# chaining; the enable/disable pair whose main-loop half does NOT exit
# on /AUDxON alone; direct mode with its per-word interrupt and the
# literal exit; the attach dataflow at all three pbufld1 sites plus
# SRC-5's per-word attach interrupt; and determinism over a whole
# audio-active PAL frame.
#
# The oracles are the ADR's own arc table and cadence derivation, the
# manual's own printed numbers, and - cross-checked at Gate 3, event for
# event over fourteen vectors - the Gate 2 attempt-4 reviewer's
# independent simulator, archived in the release as
# docs/evidence/sim4.py.
#
# No external oracle covers any of it: SingleStepTests and MCL68 are
# CPU-only and never touch $DFF000 or Paula.
add_executable(test_audio_dma tests/machine/test_audio_dma.c)
target_link_libraries(test_audio_dma PRIVATE aminds_machine)

# R0432 - Real-Time Fidelity Recovery, RTF-3's first release: THE AUDIO
# QUIESCENCE GATE (ADR-0041, RATIFIED by Francesco 2026-09-04 together
# with the amendment to ADR-0029 D7 that the same act ratified).
#
# The release changes NOTHING a program can observe: a channel in state
# 000, with its DMA off, whose period counter already equals its period
# register, has its whole colour clock skipped, because the only thing
# the ungated model does on that clock is `aud_percnt := aud_per` - an
# assignment that is a no-op exactly when that third term holds. So the
# suite does not assert new behaviour; it tries to FALSIFY the
# equivalence, with three instruments.
#
# THE FIRST IS A NEW KIND OF ARTIFACT FOR THIS TREE'S MACHINE SUITES:
# the AUDIO-STATE GOLDEN (ADR-0041 D4). Fifteen deterministic
# scenarios, one record per colour clock, sixty-two fields per record -
# the fourteen ADR-0029 D1 fields of all four channels, ADKCON,
# DMACON's DMAEN+AUDxEN, INTREQ's four audio bits, dma_slot_taken and
# the presented IPL. The files under tests/machine/frozen/ were
# GENERATED FROM THE PRE-CHANGE ENGINE, in their own commit whose
# parent is the last commit before any engine edit, and every later
# build must reproduce them BYTE FOR BYTE. The oracle is a file written
# by the code the change replaces, which is the one oracle this
# implementation cannot influence. The `frozen` directory name is the
# one tests/execution/frozen/rulez68k.golden already established.
#
# The second is the invariant in its two parts - SOUNDNESS (a set bit
# implies its definition) at every colour clock, COMPLETENESS (the bit
# equals the definition) at the end of every tick on which no write
# landed after aud_tick's point - and the third is the named cases of
# ADR-0041's obligations 5, 6 and 7 plus the reset value asserted
# directly, which soundness alone cannot reach.
#
# The suite also carries a --generate <dir> mode: it IS the generator,
# and with -DAM_R0432_PREGATE it compiles against an engine that has no
# aud_quiet field, so the goldens are re-derivable from the parent
# commit by anyone. AM_SOURCE_DIR is the test_cpu_move_matrix
# precedent - validation machinery only; nothing in src/machine knows
# this definition exists (Manifest Sec 15.7).
add_executable(test_audio_quiescence tests/machine/test_audio_quiescence.c)
target_link_libraries(test_audio_quiescence PRIVATE aminds_machine)
target_compile_definitions(test_audio_quiescence
    PRIVATE AM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# R0437 - Platform Output: PAULA'S AUDIO OUTPUT REPRESENTATION
# (ADR-0045, ratified by Francesco in advance; Gate 2 attempt 3 PASS
# WITH CONDITIONS). ADR-0029 built Paula's four audio state machines but
# stopped at the DAC - aud_outbuf/aud_vol were STORED AND NOT CONSUMED.
# This release completes the machine-side output representation, the
# audio analogue of am_chipset_display_line: the penhi-selected signed
# sample byte (aud_outsample) stored at two arc instants, and
# am_chipset_audio_output(), which multiplies it by the volume READ LIVE
# from AUDxVOL (the deep investigation's finding: volcntrld is the volume
# COUNTER's raster phase-reset, not a value latch) and reports the fixed
# stereo side (SRC-4: 0,3 = LEFT; 1,2 = RIGHT).
#
# The suite asserts byte selection (high then low, node02D9's samples),
# the volume math at 0/16/32/48/64 with positive and negative bytes
# (node00DC/node00D7), the stereo map (node00D9), the LIVE read (a
# mid-playback AUDxVOL write seen without a DMA restart, D6 obligation
# 6), reset silence (C2), determinism, and a golden of the accessor's
# output. The golden is GENERATED FROM THE COMPLETED ENGINE - aud_outsample
# is new state (C4), not an ADR-0029 observable, so every existing audio
# golden stays byte-identical while this one is new. --generate <dir> IS
# the generator; AM_SOURCE_DIR is the test_audio_quiescence precedent
# (validation machinery only, Manifest Sec 15.7).
#
# The oracles are ADR-0045 D1-D4 and its AHRM nodes, node02D9's own
# printed samples, and arithmetic written here. No external oracle covers
# it: SingleStepTests and MCL68 are CPU-only and never touch Paula.
add_executable(test_audio_output tests/machine/test_audio_output.c)
target_link_libraries(test_audio_output PRIVATE aminds_machine)
target_compile_definitions(test_audio_output
    PRIVATE AM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# R0433 - Real-Time Fidelity Recovery, RTF-3's second release: THE
# DENISE QUIESCENCE GATE (ADR-0042, ratified 2026-09-04). The release
# changes nothing a program can observe; its content is an EQUIVALENCE,
# so the suite's job is to try to falsify it rather than to assert new
# behaviour.
#
# Three instruments. The first is the DENISE-STATE GOLDEN: twenty-three
# scenarios - the three Denise suites' own drivers, the four chapter-3
# and chapter-4 listings run as programs, and this release's own idle,
# resume, sprite, collision, window and timing cases - recorded per
# colour clock (clxdat, den_hold, den_units, den_out, den_sr_left, the
# eight spr_out and the eight spr_sr_left) and per line at the
# publication instant (the three published buffers over den_done_units
# entries, run-length encoded, read through ADR-0037 D5's accessor).
# The frozen files were GENERATED FROM THE PRE-CHANGE ENGINE, in their
# own commit, and every later build must reproduce them byte for byte.
# The second is the two invariants, per flag, at every recorded instant.
# The third is the placement contract, which no golden can see: after
# the last sprite converter finishes mid-line the sprite flag must stay
# 0 until the next line boundary.
#
# The suite also carries a --generate <dir> mode: it IS the generator,
# and with -DAM_R0433_PREGATE it compiles against an engine that has
# neither flag, so the goldens are re-derivable from the parent commit
# by anyone. AM_SOURCE_DIR is the test_cpu_move_matrix precedent -
# validation machinery only; nothing in src/machine knows this
# definition exists (Manifest Sec 15.7).
add_executable(test_denise_quiescence tests/machine/test_denise_quiescence.c)
# R0518 (ADR-0066 R-DN2 disposition): this suite's goldens record CLXDAT at
# the Reference's per-clock instants and the deferred Denise's internal state;
# under the new machine CLXDAT is published at the barrier (Manifest v2.1
# Sec 17.6) and the deferral is retired (D7 (17)), and the suite forbids
# regenerating its goldens from the engine under test. It therefore stays
# the Frozen Reference's suite, linked against reference/ unchanged.
target_link_libraries(test_denise_quiescence PRIVATE aminds_reference)
target_compile_definitions(test_denise_quiescence
    PRIVATE AM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# R0446 - Custom Chipset, the deferred Denise and the quiet run
# (ADR-0054 D5): THE DENISE TRACE ORACLE. The research oracle of
# research/Denise_Cost cycle 2 promoted to a host test, because the
# exactness claim it proved on a scratch branch is the claim R0446
# ships. Three real guests, 2,000,000 steps each; every published
# display line's hash and, every 997 steps, a CLXDAT read-and-clear plus
# the whole Denise + sprite-converter state hash, against goldens
# GENERATED FROM THE PRE-CHANGE ENGINE in their own commit (ADR-0042's
# rule, unchanged) - with pre-declared non-degeneracy floors so that a
# guest which stopped early cannot reproduce a golden and pass.
#
# The guests are FROZEN BINARIES under tests/machine/frozen/ and
# tests/execution/frozen/, not build products: `verify` must run on a
# clean checkout with no m68k cross toolchain (the reason every m68k
# target below states for itself), and a golden means nothing without
# the exact guest image it was taken from. AM_SOURCE_DIR is the
# test_denise_quiescence / test_cpu_move_matrix precedent - validation
# machinery only (Manifest Sec 15.7). The suite also carries its own
# --generate <dir> mode: it IS the generator.
add_executable(test_denise_trace tests/machine/test_denise_trace.c)
# R0518 (ADR-0066 R-DN2 disposition): this suite's goldens record CLXDAT at
# the Reference's per-clock instants and the deferred Denise's internal state;
# under the new machine CLXDAT is published at the barrier (Manifest v2.1
# Sec 17.6) and the deferral is retired (D7 (17)), and the suite forbids
# regenerating its goldens from the engine under test. It therefore stays
# the Frozen Reference's suite, linked against reference/ unchanged.
target_link_libraries(test_denise_trace PRIVATE aminds_reference)
target_compile_definitions(test_denise_trace
    PRIVATE AM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# R0434 - Real-Time Fidelity Recovery, RTF-3's third release: THE
# SERIAL QUIESCENCE GATE (ADR-0043, ratified 2026-09-04). The release
# changes nothing a program can observe; its content is an EQUIVALENCE,
# so the suite's job is to try to falsify it rather than to assert new
# behaviour.
#
# Four instruments. The first is the SERIAL-STATE GOLDEN: eighteen
# scenarios - R0417's own groups 2 to 8 replayed as deterministic
# scripts, including its break loopback and its two-machine determinism
# run (70,824 seam calls in one PAL frame, the seam's heaviest client),
# plus this release's own idle, SERDAT, last-bit-interval, seam-bounce,
# break, SERPER/UARTBRK and transmit-under-break cases - recorded per
# colour clock: the eleven ADR-0032 D1 scalars in D1's order, INTREQ's
# TBE and RBF bits, the TXD level am_chipset_serial_tx reports and the
# IPL. The frozen files were GENERATED FROM THE PRE-CHANGE ENGINE, in
# their own commit, and every later build must reproduce them byte for
# byte. The second is the invariant in both directions, per bit, at
# every post-tick instant, with soundness alone at the mid-instants and
# the reason stated. The third is the named cases of obligations 4, 5
# and 6 and the reset value asserted directly on BOTH reset paths. The
# fourth is a SOURCE-TEXT SITE COUNT over src/machine/am_chipset.c -
# ser_quiet cleared in exactly two places and set in exactly four, the
# two |=-only helpers called only from ser_tick - which is the FIRST
# source-text site count inside a C suite for an engine flag in this
# project (R0433 put the same shape of constraint in a shell structural
# script; the AM_SOURCE_DIR mechanism is test_cpu_move_matrix's).
#
# The suite also carries a --generate <dir> mode: it IS the generator,
# and with -DAM_R0434_PREGATE it compiles against an engine that has no
# ser_quiet field, so the goldens are re-derivable from the parent
# commit by anyone. AM_SOURCE_DIR is validation machinery only; nothing
# in src/machine knows this definition exists (Manifest Sec 15.7).
add_executable(test_serial_quiescence tests/machine/test_serial_quiescence.c)
target_link_libraries(test_serial_quiescence PRIVATE aminds_machine)
target_compile_definitions(test_serial_quiescence
    PRIVATE AM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# R0416 - Custom Chipset: DISK DMA (ADR-0031, Accepted subject to
# ratification after four Gate 2 attempts). The fixed grid's DISK region
# ($07/$09/$0B - R0414's corrected anchors) gets its first consumer, and
# the model gets its FIRST MEMORY-WRITING DMA CHANNEL: Decision 9 makes
# the threaded storage view non-const across fourteen signatures and
# keeps "only the chipset writes storage" as a discipline guarded by
# tests/check_bus_discipline.sh's fourth check.
#
# Nine groups, the design's own list: the seven decode rows with
# DSKBYTR's live composition (DMAON's three-way AND walked bit by bit,
# SRC-7) and DSKDATR's CC-27 divergence; node0192's five-step
# double-write interlock asserted literally, plus BOTH re-arming cases;
# read DMA end to end against the frozen slot grid, with the
# absent-drive posture this release actually ships; WORDSYNC's
# discard-until-match, the following-word start, the resync, and
# DSKSYN's independence; DSKBYTR's read side effect through memory's
# CONST read path; write DMA to the drive boundary's output side; THE
# DISCLOSURE TESTS, which assert the two documented hardware bugs ABSENT
# from the model so the divergence stays visible in the output; the two
# interrupts through the R0407 backbone; and determinism over a whole
# PAL frame with every engine live.
#
# The oracles are the manual's own words - node0192, node0193, node0194,
# node0195, node0060, node0031, quoted at the assertions that rest on
# them - and ADR-0031's own decisions. NO EXTERNAL ORACLE COVERS ANY OF
# IT: SingleStepTests and MCL68 are CPU-only and never touch $DFF000 or
# Paula.
add_executable(test_disk_dma tests/machine/test_disk_dma.c)
target_link_libraries(test_disk_dma PRIVATE aminds_machine)

# R0464 (ADR-0031 Amendment A1, RATIFIED 2026-09-16; Platform Input
# milestone): THE DISK CONTROLLER FIFO and the controller's own write
# serializer clock. Two targets from ONE source, which is the
# specification's own shape (specs/disk_controller_fifo.md Sec 7.1):
#
#   test_disk_fifo       - the `verify` matrix, pre-declared against a
#                          60 s budget in A1.5 and measured at Gate 3.
#                          Runs in `verify` like every other suite.
#   test_disk_fifo_full  - the SAME source with -DAM_DISK_FIFO_FULL_MATRIX,
#                          which opens the full period grid (every period
#                          from 100 to 120 CCK, both line models, every
#                          arming CCK and phase). DECLARED BUT NOT IN
#                          `verify`: it is Gate 4's run, and it would cost
#                          minutes rather than seconds.
#
# THE ORACLE IS IN THE TEST SOURCE - an event model of A1's rules, which
# the unit under test must match case by case. NO EXTERNAL ORACLE COVERS
# ANY OF IT: SingleStepTests and MCL68 are CPU-only and never touch
# $DFF000 or Paula, and no emulator runs A1's combination of rules.
add_executable(test_disk_fifo tests/machine/test_disk_fifo.c)
target_link_libraries(test_disk_fifo PRIVATE aminds_machine)

add_executable(test_disk_fifo_full tests/machine/test_disk_fifo.c)
target_compile_definitions(test_disk_fifo_full PRIVATE AM_DISK_FIFO_FULL_MATRIX)
target_link_libraries(test_disk_fifo_full PRIVATE aminds_machine)

# R0452 (ADR-0055, Historical Boot milestone): the disk sense lines - the
# internal drive DF0, present and empty, answering on CIA-A PA2-PA5 when
# CIA-B's SEL0* selects it, derived from PB3's pin immediately before
# every guest read of CIA-A PRA. ADR-0055 D5's eleven cases, through the
# machine's timed CIA path, plus the three unit entries. Its structural
# twin, tests/check_disk_sense_structure.sh, runs in `verify` beside the
# blitter and Denise checks. NO EXTERNAL ORACLE: SingleStepTests and MCL68
# never touch the CIA windows, and the Kickstart run that motivates the
# release stays outside `verify` (the ROM never enters the tree).
add_executable(test_disk_sense tests/machine/test_disk_sense.c)
target_link_libraries(test_disk_sense PRIVATE aminds_machine)

# R0462 (ADR-0061, RATIFIED 2026-09-16; Platform Input milestone): THE
# DRIVE AND THE MEDIUM - DF0 with a diskette. The mechanism (motor latch,
# step, side, the CHNG* latch), the sense lines a real head answers, the
# index on CIA-B FLAG, track synthesis and the cyclic decoder that puts
# the guest's written MFM back into the image.
#
# THE ORACLE FOR THE ENCODER IS NOT THIS CODEBASE (D7.1(a)): the expected
# MFM words come from an INDEPENDENT Python generator written from RKRM
# node015B/node015C and the statements of G1, G3 and G4 alone, committed
# with its output and hashes under
# releases/R0462_Drive_And_Medium/docs/analysis/. The generated header is
# on this target's include path and on no other, which is why the include
# directory is target-scoped rather than added to aminds_machine.
#
# NO EXTERNAL ORACLE COVERS THE REST: SingleStepTests and MCL68 are
# CPU-only, and the Kickstart run that would exercise a real track stays
# outside `verify` (the ROM never enters the tree).
add_executable(test_disk_drive tests/machine/test_disk_drive.c)
target_include_directories(test_disk_drive PRIVATE
    ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
# Group (f) reads the SOURCE TEXT - the one-way arrows between the drive,
# the chipset and memory are facts about where code sits, which no running
# machine can assert. The suite needs to find the tree it was built from;
# it never writes to it.
target_compile_definitions(test_disk_drive PRIVATE
    AM_SRC_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries(test_disk_drive PRIVATE aminds_machine)

# R0476 - the whole-track read with WORDSYNC ON, through the R0462 drive. In
# R0476's own directory (Francesco, 2026-09-22); it includes R0462's drive
# harness header, which needs the same generated-vectors include path.
add_executable(test_wordsync_track_read
    releases/R0476_Disk_Sync_Transfer_Rule/tests/host/test_wordsync_track_read.c)
target_include_directories(test_wordsync_track_read PRIVATE
    ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_wordsync_track_read PRIVATE aminds_machine)

# R0426 - Custom Chipset: THE BLITTER (ADR-0036, RATIFIED by Francesco
# 2026-09-02 after a blind Opus Gate 2 PASS WITH CONDITIONS). The LAST
# Agnus DMA engine and the model's FOURTH engine class: a participant
# with NO SLOT OF ITS OWN, which takes any slot the five fixed engines
# leave open this colour clock; the first engine with a decision to make
# ABOUT the 68000 (BLTPRI and node012B's three-denials yield); the
# SECOND memory-writing participant after the disk channel; and the
# first whose progress a running program can watch through BBUSY, BZERO,
# the BLIT interrupt and the Copper's blitter-finished gate.
#
# Eight groups, the specification's own list
# (releases/R0426_Blitter/specs/blitter_implementation.md S-8, which
# maps each of ADR-0036 D11's seven Gate 4 obligations onto a group):
# the twenty decode rows in both directions with the ECS offsets and
# BLTDDAT asserted STILL on the placeholder; Table 6-2's sixteen USE
# codes compared entry by entry against node0127 AS PRINTED, with the
# six matching rows, the three flush outliers and the seven
# tail differences counted separately; the AREA datapath, including
# Figure 6-4's two equivalent mask/shift forms and node011F's own
# immediate-B warning example; node0122's four worked fill words
# bit-exactly plus the carry chain across a word boundary; status and
# interrupts, with the BLIT level presented in the blit's END-INSTANT
# colour clock and BFD gating WAIT and SKIP alike; contention, with
# BLTPRI = 1's total starvation and BLTPRI = 0's exact one-in-four
# priced to the colour clock; THE THREE CHAPTER-6 LISTINGS RUN AS
# PROGRAMS; and C-15 invariance over a whole PAL frame.
#
# THE ORACLES are the manual's own words and tables - node0127,
# node012A, node0122, node011F, node011C, node0129, node0020, node0123,
# node0126, node0036, node012B, node002F - and the three executable
# listings of node02DE/node02DF/node02E0, which Commodore wrote and
# which run on real hardware. The listings' machine words are COMMITTED
# rather than assembled at build time, deliberately: `verify` must run
# on a clean checkout with no m68k cross toolchain, which is why
# am68k_vectors and the DiagROM targets sit outside it.
#
# NO EXTERNAL ORACLE COVERS ANY OF IT: SingleStepTests and MCL68 are
# CPU-only and never touch $DFF000 or Agnus.
add_executable(test_blitter tests/machine/test_blitter.c)
target_link_libraries(test_blitter PRIVATE aminds_machine)

# R0496 - the nasty-off release rule at node012B's own unit (ADR-0036 A2);
# the release's own directory, as every release's tests since 2026-09-22.
add_executable(test_blitter_nasty_unit releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c)
target_link_libraries(test_blitter_nasty_unit PRIVATE aminds_machine)

# R0504 - the LINE-mode D write follows USEC (ratified 2026-09-29); the release's own directory.
add_executable(test_blitter_line_usec releases/R0504_Line_D_Write/tests/host/test_blitter_line_usec.c)
target_link_libraries(test_blitter_line_usec PRIVATE aminds_machine)

# R0505 - the Copper SKIP's comparison instant (ratified 2026-09-30); the release's own directory.
# R0518: reads chipset.den_color, which moved to denise.colour (ADR-0066 D7);
# the frozen file is not edited, so it links the Frozen Reference instead.
add_executable(test_copper_skip_instant releases/R0505_Copper_Skip_Instant/tests/host/test_copper_skip_instant.c)
target_link_libraries(test_copper_skip_instant PRIVATE aminds_reference)

# R0508 (Frozen Reference milestone, step 3): the golden-output EXPORTER -
# a host tool, not a test: it runs the machine for a ROM, a diskette and an
# input script and writes the manifest the Perceptual Oracle (Manifest
# Sec 17.8) reads. Its own suite checks the script grammar, determinism of
# the pipeline, event application and the stage anchors. The exporter is
# NOT in `verify`'s dependency list by name; its suite is.
# R0511 (Frozen Reference milestone, step 3): THE FROZEN REFERENCE's own
# target - the named commit's copy under reference/ of src/machine and
# include/aminds plus the patches under reference/corrections/
# (reference/README.md, R0530), built with the machine library's own
# sources list and flags. The exporter links against
# it, so the golden output is the Reference's by construction.
# tests/check_reference_frozen.sh (in `verify`) fails on any drift.
add_library(aminds_reference STATIC
    reference/src/machine/am_bus.c
    reference/src/machine/am_chipset.c
    reference/src/machine/am_cia.c
    reference/src/machine/am_cpu.c
    reference/src/machine/am_drive.c
    reference/src/machine/am_kbd_model.c
    reference/src/machine/am_machine.c
    reference/src/machine/am_memory.c
    reference/src/machine/am_pointing_model.c
    reference/src/machine/am_timing.c
)
target_include_directories(aminds_reference PUBLIC reference/include)
target_compile_options(aminds_reference PRIVATE $<TARGET_PROPERTY:aminds_machine,COMPILE_OPTIONS>)
target_compile_definitions(aminds_reference PRIVATE $<TARGET_PROPERTY:aminds_machine,COMPILE_DEFINITIONS>)

# R0522 (ADR-0070 D2, D6): THE BUILD IDENTITY - the commit and a dirty flag,
# generated AT BUILD TIME (this target runs on every build; the header is
# rewritten only when it changes), for `refexport --version` in every exporter
# build; the board's hash image generates its own the same way.
set(AMINDS_BUILD_IDENTITY_DIR ${CMAKE_BINARY_DIR}/generated/build_identity)
add_custom_target(aminds_build_identity ALL
    COMMAND ${CMAKE_COMMAND} -DAMINDS_SRC=${CMAKE_SOURCE_DIR}
            -DAMINDS_OUT=${AMINDS_BUILD_IDENTITY_DIR}/am_build_identity.h
            -P ${CMAKE_SOURCE_DIR}/tools/build_identity.cmake
    BYPRODUCTS ${AMINDS_BUILD_IDENTITY_DIR}/am_build_identity.h
    COMMENT "R0522: the build identity (commit, dirty flag)")

add_library(refexport_core STATIC tools/refexport/refexport.c)
target_include_directories(refexport_core PUBLIC tools/refexport)
target_link_libraries(refexport_core PUBLIC aminds_reference)
add_executable(refexport tools/refexport/refexport_main.c)
target_link_libraries(refexport PRIVATE refexport_core)
target_include_directories(refexport PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
add_dependencies(refexport aminds_build_identity)
add_executable(test_refexport releases/R0508_Reference_Export/tests/host/test_refexport.c)
target_link_libraries(test_refexport PRIVATE refexport_core)

# R0517 (Scanline Skeleton step 1): the same exporter over the NEW machine
# (src/machine), driving it by am_machine_line and writing the per-line
# barrier hashes (--barriers, AMBAR1; R0521, ADR-0069 D8: AMBAR2, groups with
# --barrier-groups); the release's own suite.
# R0522 (ADR-0070 D3): the publication fold is the shared record unit's.
add_library(refexport_core_new STATIC tools/refexport/refexport.c src/hal/am_input_record.c)
target_include_directories(refexport_core_new PUBLIC tools/refexport)
target_link_libraries(refexport_core_new PUBLIC aminds_machine)
target_compile_definitions(refexport_core_new PRIVATE RX_NEW_MACHINE=1)
add_executable(refexport_new tools/refexport/refexport_main.c)
target_link_libraries(refexport_new PRIVATE refexport_core_new)
target_include_directories(refexport_new PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
add_dependencies(refexport_new aminds_build_identity)
# R0518 (ADR-0066 R-DN2, D6): R0517's frozen file is REPLACED by R0518's
# amended copy - the line index is the serial - and stays byte-identical.
add_executable(test_line_loop releases/R0518_Denise_Detached/tests/host/test_line_loop_serial.c)
target_link_libraries(test_line_loop PRIVATE refexport_core_new)

# R0518 (ADR-0066) - Denise's process: the release's own suite and its
# comparison programme, ONE source built against each library (the two define
# the same symbols, so the test runs both and compares their output).
add_executable(r0518_scenario_new releases/R0518_Denise_Detached/tests/host/denise_scenario.c)
target_link_libraries(r0518_scenario_new PRIVATE aminds_machine)
add_executable(r0518_scenario_ref releases/R0518_Denise_Detached/tests/host/denise_scenario.c)
target_link_libraries(r0518_scenario_ref PRIVATE aminds_reference)
add_executable(test_denise_process releases/R0518_Denise_Detached/tests/host/test_denise_process.c)
target_link_libraries(test_denise_process PRIVATE aminds_machine)
target_compile_definitions(test_denise_process PRIVATE
    R0518_SCENARIO_NEW="$<TARGET_FILE:r0518_scenario_new>"
    R0518_SCENARIO_REF="$<TARGET_FILE:r0518_scenario_ref>")
add_dependencies(test_denise_process r0518_scenario_new r0518_scenario_ref)

# R0519 (ADR-0067) - Paula's output: the release's own suite and its
# comparison programme, ONE source built against each library (R0518's
# pattern), the suite itself linked against the new machine.
add_executable(r0519_scenario_new releases/R0519_Paula_Output/tests/host/paula_scenario.c)
target_link_libraries(r0519_scenario_new PRIVATE aminds_machine)
add_executable(r0519_scenario_ref releases/R0519_Paula_Output/tests/host/paula_scenario.c)
target_link_libraries(r0519_scenario_ref PRIVATE aminds_reference)
add_executable(test_paula_output releases/R0519_Paula_Output/tests/host/test_paula_output.c)
target_link_libraries(test_paula_output PRIVATE aminds_machine)
target_compile_definitions(test_paula_output PRIVATE
    R0519_SCENARIO_NEW="$<TARGET_FILE:r0519_scenario_new>"
    R0519_SCENARIO_REF="$<TARGET_FILE:r0519_scenario_ref>")
add_dependencies(test_paula_output r0519_scenario_new r0519_scenario_ref)

# R0520 (ADR-0068) - the HAL-side models at the barrier: the release's own two
# suites. test_hal_boundary is the machine side (the boundary in the step, the
# two phases, attach, the line watch) and runs both exporters for T8 (the two
# libraries define the same symbols, so it runs the programmes, R0518's
# pattern); test_input_port is the port, src/hal/am_input_port.c compiled in as
# test_input_bridge compiles src/hal/am_input_bridge.c.
add_executable(test_hal_boundary releases/R0520_HAL_Models_Barrier/tests/host/test_hal_boundary.c)
target_link_libraries(test_hal_boundary PRIVATE aminds_machine)
target_compile_definitions(test_hal_boundary PRIVATE
    R0520_REFEXPORT_REF="$<TARGET_FILE:refexport>"
    R0520_REFEXPORT_NEW="$<TARGET_FILE:refexport_new>")
add_dependencies(test_hal_boundary refexport refexport_new)
add_executable(test_input_port
    releases/R0520_HAL_Models_Barrier/tests/host/test_input_port.c
    src/hal/am_input_port.c)
target_link_libraries(test_input_port PRIVATE aminds_machine)

# R0521 (ADR-0069) - the complete barrier hash and the exporter's record: the
# release's own two suites. test_complete_hash is the machine side (the group
# chain, group 0 against R0520's sequence, the perturbation twins, the coverage
# check's negative case, the track-write tap through R0462's drive harness,
# medium_id, fields_closed against on_frame on a title read in place and in
# case (a) on both schedules, the watch, the attach). test_exporter_record
# drives both exporter builds and the Oracle as programmes (R0520's T8
# pattern) and parses the grammar through the new-machine core.
# AMINDS_R0521_ROM / AMINDS_R0521_FLOPPY_DIR name the files T7 reads in place
# (R0517's acceptance.sh paths); nothing is copied.
set(AMINDS_R0521_ROM "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom" CACHE FILEPATH
    "R0521 T7: the Kickstart 1.3 ROM, read in place")
set(AMINDS_R0521_FLOPPY_DIR "/home/francesco/Amiga_Floppy" CACHE PATH
    "R0521 T7: the directory holding the acceptance set's ADFs, read in place")
add_executable(test_complete_hash releases/R0521_Exporter_Record/tests/host/test_complete_hash.c)
target_include_directories(test_complete_hash PRIVATE
    ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_complete_hash PRIVATE aminds_machine)
target_compile_definitions(test_complete_hash PRIVATE
    AM_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    AMINDS_R0521_ROM="${AMINDS_R0521_ROM}"
    AMINDS_R0521_FLOPPY_DIR="${AMINDS_R0521_FLOPPY_DIR}")
add_executable(test_exporter_record releases/R0521_Exporter_Record/tests/host/test_exporter_record.c)
target_link_libraries(test_exporter_record PRIVATE refexport_core_new)
target_compile_definitions(test_exporter_record PRIVATE
    R0521_REFEXPORT_REF="$<TARGET_FILE:refexport>"
    R0521_REFEXPORT_NEW="$<TARGET_FILE:refexport_new>"
    R0521_ORACLE="$<TARGET_FILE:oracle>")
add_dependencies(test_exporter_record refexport refexport_new oracle)

# R0522 (ADR-0070) - the board's barrier hash against the host run: the
# release's own two suites. test_board_hash is the units (the port's record
# sink with src/hal/am_input_port.c compiled in, the [BH] fold against the
# Oracle, the [BI] formatter round trip through rx_parse_event, the
# publication fold against R0521's layout and T7(b)'s byte identity).
# test_board_method is the method (T3, T4, T6): a host harness driving the
# machine as the board's loop does, compiling the board's own
# src/hal/rpi4/board_hash.c (its uart0 seam supplied by the test), whose
# captures go through tools/board_compare.sh and the exporter. ROM and ADFs
# are R0521's T7 paths, read in place.
add_executable(test_board_hash releases/R0522_Board_Hash/tests/host/test_board_hash.c src/hal/am_input_port.c)
target_link_libraries(test_board_hash PRIVATE refexport_core_new)
target_compile_definitions(test_board_hash PRIVATE
    R0522_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    R0522_ROM="${AMINDS_R0521_ROM}"
    R0522_FLOPPY_DIR="${AMINDS_R0521_FLOPPY_DIR}"
    R0522_REFEXPORT_NEW="$<TARGET_FILE:refexport_new>"
    R0522_REFEXPORT_REF="$<TARGET_FILE:refexport>"
    R0522_ORACLE="$<TARGET_FILE:oracle>")
add_dependencies(test_board_hash refexport refexport_new oracle)
add_executable(test_board_method
    releases/R0522_Board_Hash/tests/host/test_board_method.c
    src/hal/am_input_port.c
    src/hal/am_input_record.c
    src/hal/rpi4/board_hash.c)
target_include_directories(test_board_method PRIVATE src/hal/rpi4 ${AMINDS_BUILD_IDENTITY_DIR})
target_link_libraries(test_board_method PRIVATE aminds_machine)
target_compile_definitions(test_board_method PRIVATE
    R0522_ROM="${AMINDS_R0521_ROM}"
    R0522_FLOPPY_DIR="${AMINDS_R0521_FLOPPY_DIR}"
    R0522_TOOL="${CMAKE_SOURCE_DIR}/tools/board_compare.sh"
    R0522_REFEXPORT_NEW="$<TARGET_FILE:refexport_new>"
    R0522_ORACLE="$<TARGET_FILE:oracle>")
add_dependencies(test_board_method refexport_new oracle aminds_build_identity)

# R0524 (ADR-0068 Amendment A1) - the input port's two halves: the
# release's differential test. test_input_halves #includes the NEW
# src/hal/am_input_port.c (so port_take and its cursor are visible to T3) and
# links, as the second port, a VERBATIM copy of the port as it stood at
# R0522's freeze (tests/host/ref/am_input_port_head.c, sha256 and git blob
# in the release notes) compiled with its public symbols renamed head_* (the
# recipe of the Gate 0 experiment). The copy's sha256 is computed here at
# configure time and handed to the test, which compares it with the one it
# pins: a changed reference fails T1's start-up.
set(R0524_HEAD_PORT ${CMAKE_SOURCE_DIR}/releases/R0524_Input_Host_Halves/tests/host/ref/am_input_port_head.c)
file(SHA256 ${R0524_HEAD_PORT} R0524_HEAD_PORT_SHA256)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${R0524_HEAD_PORT})
add_library(r0524_port_head OBJECT ${R0524_HEAD_PORT})
target_compile_definitions(r0524_port_head PRIVATE
    am_input_port_init=head_init
    am_input_port_push_key=head_push_key
    am_input_port_push_reset=head_push_reset
    am_input_port_push_pointing=head_push_pointing
    am_input_port_boundary=head_boundary)
target_link_libraries(r0524_port_head PRIVATE aminds_machine)
add_executable(test_input_halves
    releases/R0524_Input_Host_Halves/tests/host/test_input_halves.c
    $<TARGET_OBJECTS:r0524_port_head>)
target_include_directories(test_input_halves PRIVATE src)
target_link_libraries(test_input_halves PRIVATE aminds_machine)
target_compile_definitions(test_input_halves PRIVATE R0524_HEAD_PORT_SHA256="${R0524_HEAD_PORT_SHA256}")

# R0525 (ADR-0068 Amendment A2) - disk-image I/O's two halves. test_disk_io is
# the unit (T-U) and the persistence guarantee G1-G8 against absolute
# expectations (T-G): src/hal/am_disk_io.c linked as its own object (the
# sensitivity runner links a text-edited copy instead), over the REAL machine
# layer (R0462's drive harness header and the independent generator's vectors,
# on this target's include path only) and a fake card. test_disk_io_diff is
# T-DIFF, the differential persistence harness against HEAD's code, and
# test_refexport_m2 is T-M2 for the exporter - both below, after the
# exporter and the storage unit's sources are defined.
add_executable(test_disk_io
    releases/R0525_Disk_Image_IO/tests/host/test_disk_io.c
    src/hal/am_disk_io.c)
target_include_directories(test_disk_io PRIVATE src
    ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_disk_io PRIVATE aminds_machine)

# T-DIFF (R0525, ADR-0068 A2.D6): HEAD's disk code (a VERBATIM copy of ks_write_through_arm, ks_sector_differs,
# ks_write_through and ks_disk_swap from main.c at the pinned tree, whose sha256 is computed here at configure time and
# handed to the test, which compares it with the one it pins) against the NEW code (am_disk_io.c #included, and the
# board's own ks_card_write, ks_card_load, ks_persist and ks_disk_swap, extracted from the tree's main.c at BUILD time:
# the build fails if a name is missing), over the REAL storage unit and real FAT images (R0463's harness and images plus
# two diskettes added by make_disk_io_images.sh). third_party/fatfs only on a line that names a test_* target.
# R0529 (ADR-0071, C7): ks_disk_swap is no longer extracted from the live main.c - the live swap changed by design (the insert moved to
# ks_swap_boundary). The new side's ks_disk_swap is R0525's frozen text, pinned by hash in ref/ks_disk_swap_r0525.inc and verified by
# extract_new_driver.sh; live coverage of the board's swap moved to R0529's T-DIFF-Z and T-SEQ.
set(R0525_HEAD_DISK ${CMAKE_SOURCE_DIR}/releases/R0525_Disk_Image_IO/tests/host/ref/ks_disk_head.inc)
file(SHA256 ${R0525_HEAD_DISK} R0525_HEAD_DISK_SHA256)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${R0525_HEAD_DISK})
set(R0525_NEW_INC ${CMAKE_BINARY_DIR}/r0525_ks_disk_new.inc)
add_custom_command(OUTPUT ${R0525_NEW_INC}
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0525_Disk_Image_IO/tests/host/extract_new_driver.sh
            ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0525_NEW_INC}
    DEPENDS ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c
            ${CMAKE_SOURCE_DIR}/releases/R0525_Disk_Image_IO/tests/host/extract_new_driver.sh
            ${CMAKE_SOURCE_DIR}/releases/R0525_Disk_Image_IO/tests/host/ref/ks_disk_swap_r0525.inc
    COMMENT "R0525: extracting the board's disk driver text (ks_card_write, ks_card_load, ks_persist live; ks_disk_swap from R0525's pinned copy, R0529 C7) for T-DIFF")
add_executable(test_disk_io_diff releases/R0525_Disk_Image_IO/tests/host/test_disk_io_diff.c ${R0525_NEW_INC} src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c)
target_sources(test_disk_io_diff PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_disk_io_diff PRIVATE src src/hal/rpi4 third_party/fatfs include ${CMAKE_BINARY_DIR})
target_link_libraries(test_disk_io_diff PRIVATE aminds_machine)
target_compile_definitions(test_disk_io_diff PRIVATE
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0525_diff_images"
    AM_STORAGE_TEST_GENERATOR="${CMAKE_SOURCE_DIR}/releases/R0463_SD_Storage_Path/tests/host/make_storage_images.sh"
    AM_DIO_IMAGE_GENERATOR="${CMAKE_SOURCE_DIR}/releases/R0525_Disk_Image_IO/tests/host/make_disk_io_images.sh"
    DIO_NEW_INC="r0525_ks_disk_new.inc"
    R0525_HEAD_DISK_SHA256="${R0525_HEAD_DISK_SHA256}")

# R0529 (ADR-0071) - the disk swap as an event in Amiga time. test_swap_unit is T-U (the countdown unit), test_swap_crossing
# T-X (the model, by hashes: today's zero-time swap crosses, the empty interval does not), test_swap_seq T-SEQ (the board's own
# driver text, extracted at BUILD time from the tree's main.c, over the real machine and a fake card) and test_swap_diff
# T-DIFF-Z (R0525's frozen ks_disk_swap - pinned in R0525's own tests/host/ref/, hash recomputed here - against the new swap,
# over the real storage unit and real FAT images). Each release test lives in this release's own tests/host/.
set(R0529_TESTS ${CMAKE_SOURCE_DIR}/releases/R0529_Disk_Swap_Amiga_Time/tests/host)
add_executable(test_swap_unit ${R0529_TESTS}/test_swap_unit.c src/hal/am_disk_swap.c)
target_include_directories(test_swap_unit PRIVATE src)
target_link_libraries(test_swap_unit PRIVATE aminds_machine)

add_executable(test_swap_crossing ${R0529_TESTS}/test_swap_crossing.c)
target_include_directories(test_swap_crossing PRIVATE src
    ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_swap_crossing PRIVATE aminds_machine)

set(R0529_DRIVER_INC ${CMAKE_BINARY_DIR}/r0529_ks_swap_driver.inc)
add_custom_command(OUTPUT ${R0529_DRIVER_INC}
    COMMAND bash ${R0529_TESTS}/extract_swap_driver.sh ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0529_DRIVER_INC}
    DEPENDS ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0529_TESTS}/extract_swap_driver.sh
    COMMENT "R0529: extracting the board's swap driver text (ks_card_write, ks_card_load, ks_persist, ks_disk_swap, ks_swap_boundary) for T-SEQ and T-DIFF-Z")
add_executable(test_swap_seq ${R0529_TESTS}/test_swap_seq.c ${R0529_DRIVER_INC})
target_include_directories(test_swap_seq PRIVATE src src/hal/rpi4 include
    ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis ${CMAKE_BINARY_DIR})
target_link_libraries(test_swap_seq PRIVATE aminds_machine)
target_compile_definitions(test_swap_seq PRIVATE SWAP_DRIVER_INC="r0529_ks_swap_driver.inc")

set(R0529_SWAP_PIN ${CMAKE_SOURCE_DIR}/releases/R0525_Disk_Image_IO/tests/host/ref/ks_disk_swap_r0525.inc)
file(SHA256 ${R0529_SWAP_PIN} R0529_SWAP_PIN_SHA256)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${R0529_SWAP_PIN})
add_executable(test_swap_diff ${R0529_TESTS}/test_swap_diff.c ${R0529_DRIVER_INC} src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c)
target_sources(test_swap_diff PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_swap_diff PRIVATE src src/hal/rpi4 third_party/fatfs include ${CMAKE_BINARY_DIR})
target_link_libraries(test_swap_diff PRIVATE aminds_machine)
target_compile_definitions(test_swap_diff PRIVATE
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0529_diff_images"
    AM_STORAGE_TEST_GENERATOR="${CMAKE_SOURCE_DIR}/releases/R0463_SD_Storage_Path/tests/host/make_storage_images.sh"
    AM_DIO_IMAGE_GENERATOR="${CMAKE_SOURCE_DIR}/releases/R0525_Disk_Image_IO/tests/host/make_disk_io_images.sh"
    SWAP_DRIVER_INC="r0529_ks_swap_driver.inc"
    SWAP_BASE_INC="${R0529_SWAP_PIN}"
    R0525_SWAP_PIN_SHA256="${R0529_SWAP_PIN_SHA256}")

# T-ROM (R0529): Kickstart 1.3 as the guest, before and after - a Gate 4 HOST INSTRUMENT, built here, run by run_rom_crossing.sh (not ctest,
# not verify: minutes of host time). The ROM and the ADFs are read IN PLACE by the instrument, never written.
add_executable(rom_crossing ${R0529_TESTS}/rom_crossing.c ${R0529_DRIVER_INC})
target_include_directories(rom_crossing PRIVATE src src/hal/rpi4 include ${CMAKE_BINARY_DIR})
target_link_libraries(rom_crossing PRIVATE aminds_machine)
target_compile_definitions(rom_crossing PRIVATE
    SWAP_DRIVER_INC="r0529_ks_swap_driver.inc"
    SWAP_BASE_INC="${R0529_SWAP_PIN}")

# R0526 (ADR-0066 Amendment A1) - Denise's record, her row ring and the constant table. test_denise_unit is T-SPSC, T-CONT (a)-(d) and
# T-LUT over ONE translation unit with am_denise.c (it links nothing); the original collision-table builder is the Frozen Reference's text,
# extracted at BUILD time and pinned by sha256 (the Reference is tagged and checked by tests/check_reference_frozen.sh).
# test_denise_record_machine is T-IMM, T-SLOT, T-LEND and T-FULL over the machine; r0526_reentry is T-REENTRY and T-CONT (e), run by
# run_reentry.sh against HEAD's pinned output. Each release test lives in this release's own tests/host/.
set(R0526_TESTS ${CMAKE_SOURCE_DIR}/releases/R0526_Denise_Record/tests/host)
set(R0526_LUT_INC ${CMAKE_BINARY_DIR}/r0526_lut_builder.inc)
add_custom_command(OUTPUT ${R0526_LUT_INC}
    COMMAND bash ${R0526_TESTS}/extract_lut_builder.sh ${CMAKE_SOURCE_DIR}/reference/src/machine/am_chipset.c ${R0526_LUT_INC}
    DEPENDS ${CMAKE_SOURCE_DIR}/reference/src/machine/am_chipset.c ${R0526_TESTS}/extract_lut_builder.sh
    COMMENT "R0526: extracting the Frozen Reference's original collision-table builder for T-LUT")
add_executable(test_denise_unit ${R0526_TESTS}/test_denise_unit.c ${R0526_LUT_INC})
target_include_directories(test_denise_unit PRIVATE src/machine include ${CMAKE_BINARY_DIR})
target_compile_definitions(test_denise_unit PRIVATE
    R0526_LUT_BUILDER_INC="r0526_lut_builder.inc"
    R0526_LUT_BUILDER_SHA256="445be60a847128e56d533e3a2bb7c1beb0dae89a66a92c89427d9a7bf9a6bc92")
add_executable(test_denise_record_machine ${R0526_TESTS}/test_denise_record_machine.c)
target_include_directories(test_denise_record_machine PRIVATE ${R0526_TESTS})
target_link_libraries(test_denise_record_machine PRIVATE aminds_machine)
add_executable(r0526_reentry ${R0526_TESTS}/reentry.c)
target_include_directories(r0526_reentry PRIVATE ${R0526_TESTS})
target_link_libraries(r0526_reentry PRIVATE aminds_machine)

# R0527 (ADR-0067 Amendment A1) - Paula's back-edges. test_paula_flag is T-FLAG (the six reads of her ring-overflow flag, each seen by an
# executed assertion) and test_paula_reset_storm is T-RPA3 (R-PA3's terminal failure and its recovery): both pins of existing behaviour over
# the machine, no ROM. The four long differentials (T-OPEN-EQ, T-IDLE, T-BLIND, T-TAIL: t_*.sh) are Gate 4 instruments run by
# run_differentials.sh, not ctest; R15 is proved by mutate_paula_backedge.sh. Each release test lives in this release's own tests/host/.
set(R0527_TESTS ${CMAKE_SOURCE_DIR}/releases/R0527_Paula_Output/tests/host)
add_executable(test_paula_flag ${R0527_TESTS}/test_paula_flag.c)
target_link_libraries(test_paula_flag PRIVATE aminds_machine)
add_executable(test_paula_reset_storm ${R0527_TESTS}/test_paula_reset_storm.c)
target_link_libraries(test_paula_reset_storm PRIVATE aminds_machine)

# R0530 (ADR-0023 Amendment A1, specs/irq_level.md) - PORTS and EXTER follow the level of the CIA /IRQ lines. T-LEVEL (test_irq_level),
# T-CHAIN (test_irq_chain, the race as a 68000 guest program) and T-COP (test_irq_copper, the same-colour-clock re-assert against a
# Copper INTREQ clear) are each ONE SOURCE BUILT TWICE: against aminds_machine and, as *_ref, against aminds_reference (the corrected
# Frozen Reference; its PUBLIC include is reference/include). The check scripts are run by `verify`; the instruments (T-HANG, T-GOLD,
# T-BAR) and the mutants are Gate 3/4 runs outside it - they read the ROM and the diskettes IN PLACE, never into the tree.
set(R0530_TESTS ${CMAKE_SOURCE_DIR}/releases/R0530_Workbench_Hang/tests/host)
foreach(r0530_t irq_level irq_chain irq_copper)
    add_executable(test_${r0530_t} ${R0530_TESTS}/test_${r0530_t}.c)
    target_include_directories(test_${r0530_t} PRIVATE ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
    target_link_libraries(test_${r0530_t} PRIVATE aminds_machine)
    add_executable(test_${r0530_t}_ref ${R0530_TESTS}/test_${r0530_t}.c)
    target_include_directories(test_${r0530_t}_ref PRIVATE ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
    target_compile_definitions(test_${r0530_t}_ref PRIVATE R0530_TREE_REFERENCE)
    target_link_libraries(test_${r0530_t}_ref PRIVATE aminds_reference)
endforeach()

# R0531 (ADR-0061 Amendment A2, specs/lost_sector.md) - the inside test of a saturated write run. T-PRED (test_lost_pred) #includes the tree's
# am_drive.c to reach the static span_inside_run and calls it on hand-built runs for every row of the truth table (R0531_DRIVE_C names the file:
# the machine's src/ copy, or, as *_ref, the Frozen Reference's); it links nothing (the chipset entries it never calls are stubbed in the test).
# T-RUN (test_lost_run) is the real layout of a guest track write through the machine, ONE SOURCE BUILT TWICE like R0530's: against
# aminds_machine and, as *_ref, against aminds_reference. The instruments that read the ROM and the diskettes (T-REPRO, T-SWEEP, T-MAKEDIR,
# T-NOWRITE, T-DET, the mutants, T-GOLD/T-BAR) are Gate 3/4 runs outside ctest, in this release's own tests/host/; T-REFGUARD runs in `verify`.
set(R0531_TESTS ${CMAKE_SOURCE_DIR}/releases/R0531_Lost_Sector/tests/host)
add_executable(test_lost_pred ${R0531_TESTS}/test_pred.c)
target_include_directories(test_lost_pred PRIVATE include)
target_compile_definitions(test_lost_pred PRIVATE R0531_DRIVE_C="${CMAKE_SOURCE_DIR}/src/machine/am_drive.c")
add_executable(test_lost_pred_ref ${R0531_TESTS}/test_pred.c)
target_include_directories(test_lost_pred_ref PRIVATE reference/include)
target_compile_definitions(test_lost_pred_ref PRIVATE R0531_DRIVE_C="${CMAKE_SOURCE_DIR}/reference/src/machine/am_drive.c")
add_executable(test_lost_run ${R0531_TESTS}/test_run.c)
target_include_directories(test_lost_run PRIVATE ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_lost_run PRIVATE aminds_machine)
add_executable(test_lost_run_ref ${R0531_TESTS}/test_run.c)
target_include_directories(test_lost_run_ref PRIVATE ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_compile_definitions(test_lost_run_ref PRIVATE R0531_TREE_REFERENCE)
target_link_libraries(test_lost_run_ref PRIVATE aminds_reference)

# R0549 (ADR-0036 Amendment A3, decisions of Francesco 2026-11-01; specs/blitter_idle.md section 2) - an idle blitter slot leaves the bus
# open: a slot claims only if a word moves in it, and a LINE pixel's fourth slot always claims (C-BL24). test_idle_claim is ONE SOURCE BUILT
# TWICE like R0530's and R0531's run tests: against aminds_machine and, as *_ref, against aminds_reference - the rule holds in both trees.
# The mutants (mutate_idle_claim.sh, scratch copies of the trees) and the golden regeneration are Gate 3/4 runs outside ctest, in this
# release's own tests/host/.
set(R0549_TESTS ${CMAKE_SOURCE_DIR}/releases/R0549_Blitter_Idle_Correction/tests/host)
add_executable(test_idle_claim ${R0549_TESTS}/test_idle_claim.c)
target_link_libraries(test_idle_claim PRIVATE aminds_machine)
add_executable(test_idle_claim_ref ${R0549_TESTS}/test_idle_claim.c)
target_compile_definitions(test_idle_claim_ref PRIVATE R0549_TREE_REFERENCE)
target_link_libraries(test_idle_claim_ref PRIVATE aminds_reference)

# R0551 (ADR-0037 Amendment A1, RATIFIED 2026-11-02; specs/scroll_delayed_load.md section 2) - BPLCON1's scroll is a delayed load: a word
# loads 6 + 2*d periods after its landing, a delay change moves pending loads and never a pixel shown. test_scroll_delayed_load is ONE
# SOURCE BUILT TWICE like R0549's: against aminds_machine and, as *_ref, against aminds_reference. The mutants
# (mutate_scroll_delayed_load.sh) and the title regeneration are Gate 3/4 runs outside ctest, in this release's own tests/host/.
set(R0551_TESTS ${CMAKE_SOURCE_DIR}/releases/R0551_Scroll_Delayed_Load/tests/host)
add_executable(test_scroll_delayed_load ${R0551_TESTS}/test_scroll_delayed_load.c)
target_link_libraries(test_scroll_delayed_load PRIVATE aminds_machine)
add_executable(test_scroll_delayed_load_ref ${R0551_TESTS}/test_scroll_delayed_load.c)
target_compile_definitions(test_scroll_delayed_load_ref PRIVATE R0551_TREE_REFERENCE)
target_link_libraries(test_scroll_delayed_load_ref PRIVATE aminds_reference)

# R0556 (ADR-0036 Amendment A4; ADR-0026 and ADR-0037 Amendments A2; RATIFIED 2026-11-08; specs/spooky_pictures.md section 2) - in LINE
# mode pixel 0 at BLTDPT and D := C after every pixel (C-BL21 re-decided); lores BPU = 7 fetched as BPU = 4 and decoded as six planes (CC-14
# and C-DN3 re-decided). test_spooky_pictures is ONE SOURCE BUILT TWICE like R0549's and R0551's: against aminds_machine and, as *_ref,
# against aminds_reference. The mutants (mutate_spooky_pictures.sh), the counters (counters/run_counters.sh) and the title regeneration are
# Gate 3/4 runs outside ctest, in this release's own tests/host/.
set(R0556_TESTS ${CMAKE_SOURCE_DIR}/releases/R0556_Spooky_Missing_Pictures/tests/host)
add_executable(test_spooky_pictures ${R0556_TESTS}/test_spooky_pictures.c)
target_link_libraries(test_spooky_pictures PRIVATE aminds_machine)
add_executable(test_spooky_pictures_ref ${R0556_TESTS}/test_spooky_pictures.c)
target_compile_definitions(test_spooky_pictures_ref PRIVATE R0556_TREE_REFERENCE)
target_link_libraries(test_spooky_pictures_ref PRIVATE aminds_reference)

# R0557 (ADR-0028 Amendment A1, RATIFIED 2026-11-10; specs/test_sprite_control_line.md) - the field's first sprite control fetch is on
# line 25 (PAL) and line 20 (NTSC), CC-21 re-decided. test_sprite_ctrl_line is ONE SOURCE BUILT TWICE like R0556's: against aminds_machine
# and, as *_ref, against aminds_reference. The mutants (mutate_sprite_ctrl_line.sh), the Oracle scripts and the title comparisons are
# Gate 3/4 runs outside ctest, in this release's own tests/host/.
set(R0557_TESTS ${CMAKE_SOURCE_DIR}/releases/R0557_Spooky_Artefacts/tests/host)
add_executable(test_sprite_ctrl_line ${R0557_TESTS}/test_sprite_ctrl_line.c)
target_link_libraries(test_sprite_ctrl_line PRIVATE aminds_machine)
add_executable(test_sprite_ctrl_line_ref ${R0557_TESTS}/test_sprite_ctrl_line.c)
target_compile_definitions(test_sprite_ctrl_line_ref PRIVATE R0557_TREE_REFERENCE)
target_link_libraries(test_sprite_ctrl_line_ref PRIVATE aminds_reference)

# R0563 (ADR-0023 Amendment A2, RATIFIED 2026-11-18; docs/gate1/spec_rev2.md section 5) - a level change made by a register write reaches the
# 68000's sample 3 colour clocks later, convention CC-41. test_ipl_write_latency is ONE SOURCE BUILT TWICE like R0530's: against aminds_machine
# and, as *_ref, against aminds_reference. run_ipl_diff.sh compares the two builds' per-step traces (G2 C-9); check_ipl_text.sh holds the rule's
# text in both trees and N-4's structure. The mutants (mutate_ipl_write_latency.sh), the Oracle and the Eon check are Gate 3 runs outside ctest.
# [D-A3.8 (A3.3), RATIFIED 2026-11-21: check_ipl_text.sh also holds derive_ipl's second text (its item 7); the board structure check
#  check_cck_structure.sh is wired report-only beside R0559's loop-split check (r0563_cck_structure, r0563_cck_structure_selftest).]
set(R0563_TESTS ${CMAKE_SOURCE_DIR}/releases/R0563_Eon_Interrupt_Sampling/tests/host)
add_executable(test_ipl_write_latency ${R0563_TESTS}/test_ipl_write_latency.c)
target_link_libraries(test_ipl_write_latency PRIVATE aminds_machine)
add_executable(test_ipl_write_latency_ref ${R0563_TESTS}/test_ipl_write_latency.c)
target_compile_definitions(test_ipl_write_latency_ref PRIVATE R0563_TREE_REFERENCE)
target_link_libraries(test_ipl_write_latency_ref PRIVATE aminds_reference)

# R0565 (the games: seven model corrections A-G; ADR-0031 A3, ADR-0022 A2, ADR-0016 A1, ADR-0026 A3, ADR-0011 A1, ADR-0087, ADR-0040 A1 /
# ADR-0025 A1, RATIFIED 2026-11-22; releases/R0565_Games_Corrections/specs/spec.md sections A-G). Each test is ONE SOURCE BUILT TWICE, against
# aminds_machine and, as *_ref with R0565_TREE_REFERENCE, against aminds_reference. test_games_e_ae_pc reads T-E-PREMISE's record of the base
# tree's frames (e_premise_base.txt). check_r0565_twins.sh holds the seven rules' text equal in both trees (spec J item 7);
# [R0565 Gate 4: D with one declared substitution, ADR-0026 A3 addendum D-A3.1 (A3.2); check_d_addendum_equiv.sh holds the two texts of D's
# clause the same function over all 2,097,152 DDFSTRT/DDFSTOP inputs.]
# check_reference_correction_r0565.sh is the eighth patch's guard. The mutants (mutate_games.py), the goldens, the Oracle and the games are
# Gate 3 runs outside ctest, in this release's own tests/host/.
set(R0565_TESTS ${CMAKE_SOURCE_DIR}/releases/R0565_Games_Corrections/tests/host)
foreach(r0565_t a_wordsync b_cia_output c_chip_repeat d_hires_d8 e_ae_pc f_trace g_vposw)
    add_executable(test_games_${r0565_t} ${R0565_TESTS}/test_games_${r0565_t}.c)
    target_link_libraries(test_games_${r0565_t} PRIVATE aminds_machine)
    add_executable(test_games_${r0565_t}_ref ${R0565_TESTS}/test_games_${r0565_t}.c)
    target_compile_definitions(test_games_${r0565_t}_ref PRIVATE R0565_TREE_REFERENCE)
    target_link_libraries(test_games_${r0565_t}_ref PRIVATE aminds_reference)
endforeach()

# R0580 (the right edge, the ninth Reference correction; ADR-0037 A3, ADR-0038 A1, ADR-0054 A2, RATIFIED by Francesco 2026-12-04, "a: ratifico
# (Recommended)"; releases/R0580_Right_Edge/specs/right_edge.txt section 7). T-WIN (test_right_edge) is ONE SOURCE BUILT TWICE (R0563's pattern),
# against aminds_machine and, as *_ref with R0580_TREE_REFERENCE, against aminds_reference; once more against aminds_machine_cores (the AM_CORES
# layout of the four bytes); and at the picture end B = 30 and B = 36 (RE-3.5): the tree's own Denise source compiled into the executable with
# AM_DEN_PICTURE_END_P overridden (its #ifndef in the header admits it), so the library's copy is not linked (every symbol of it is already
# defined). T-QUIET-EQ (test_right_edge_quiet) is a SINGLE TU (R0553's / R0443's shape) at B = 15, 30, 36 in both trees. T-LAYOUT
# (test_right_edge_layout) is header-only, plain, AM_CORES and Reference. T-DIFF, T-TEXT and T-REFGUARD are scripts. The goldens, the Oracle and
# the mutants are Gate 3 runs outside ctest, in this release's own tests/host/.
set(R0580_TESTS ${CMAKE_SOURCE_DIR}/releases/R0580_Right_Edge/tests/host)
add_executable(test_right_edge ${R0580_TESTS}/test_right_edge.c)
target_link_libraries(test_right_edge PRIVATE aminds_machine)
add_executable(test_right_edge_ref ${R0580_TESTS}/test_right_edge.c)
target_compile_definitions(test_right_edge_ref PRIVATE R0580_TREE_REFERENCE)
target_link_libraries(test_right_edge_ref PRIVATE aminds_reference)
add_executable(test_right_edge_cores ${R0580_TESTS}/test_right_edge.c)
target_link_libraries(test_right_edge_cores PRIVATE aminds_machine_cores)
foreach(r0580_b 30 36)
    add_executable(test_right_edge_b${r0580_b} ${R0580_TESTS}/test_right_edge.c src/machine/am_denise.c)
    target_compile_definitions(test_right_edge_b${r0580_b} PRIVATE AM_DEN_PICTURE_END_P=${r0580_b}u)
    target_link_libraries(test_right_edge_b${r0580_b} PRIVATE aminds_machine)
    add_executable(test_right_edge_ref_b${r0580_b} ${R0580_TESTS}/test_right_edge.c reference/src/machine/am_chipset.c)
    target_compile_definitions(test_right_edge_ref_b${r0580_b} PRIVATE R0580_TREE_REFERENCE AM_DEN_PICTURE_END_P=${r0580_b}u)
    target_link_libraries(test_right_edge_ref_b${r0580_b} PRIVATE aminds_reference)
endforeach()
foreach(r0580_b 15 30 36)
    add_executable(test_right_edge_quiet_b${r0580_b} ${R0580_TESTS}/test_right_edge_quiet.c)
    target_include_directories(test_right_edge_quiet_b${r0580_b} PRIVATE src/machine include)
    target_compile_definitions(test_right_edge_quiet_b${r0580_b} PRIVATE AM_DEN_PICTURE_END_P=${r0580_b}u)
    add_executable(test_right_edge_quiet_ref_b${r0580_b} ${R0580_TESTS}/test_right_edge_quiet.c tests/machine/single_tu_link_stubs.c)
    target_include_directories(test_right_edge_quiet_ref_b${r0580_b} PRIVATE reference/src/machine reference/include)
    target_compile_definitions(test_right_edge_quiet_ref_b${r0580_b} PRIVATE R0580_TREE_REFERENCE AM_DEN_PICTURE_END_P=${r0580_b}u)
endforeach()
# R0580 Gate 3 round 2 (specs/right_edge.txt revision 5.3, RE-L.5 and 7.8; his answer of 2026-12-05, "ok a alleggerisci"): T-STEP-EQ
# (test_right_edge_step) - den_tick with the window's span and the period pairs against the per-period rule: one clock, every hpos 0..227,
# HSTART and entry state (part A), and whole lines with the span carried and writes applied through den_apply_entry (part B); T-REPLAY-EQ
# (test_right_edge_replay) - generated records through am_denise_replay (the span born at every range, quiet runs, resets of both kinds).
# Both are a SINGLE TU of the machine's Denise source at B = 15, 30, 36 (the Frozen Reference keeps the per-period form), run --quick here;
# the full grids are run once at Gate 3 and recorded (docs/gate3/runs/).
foreach(r0580_b 15 30 36)
    add_executable(test_right_edge_step_b${r0580_b} ${R0580_TESTS}/test_right_edge_step.c)
    target_include_directories(test_right_edge_step_b${r0580_b} PRIVATE src/machine include)
    target_compile_definitions(test_right_edge_step_b${r0580_b} PRIVATE AM_DEN_PICTURE_END_P=${r0580_b}u)
    add_executable(test_right_edge_replay_b${r0580_b} ${R0580_TESTS}/test_right_edge_replay.c)
    target_include_directories(test_right_edge_replay_b${r0580_b} PRIVATE src/machine include)
    target_compile_definitions(test_right_edge_replay_b${r0580_b} PRIVATE AM_DEN_PICTURE_END_P=${r0580_b}u)
endforeach()
add_executable(test_right_edge_layout ${R0580_TESTS}/test_right_edge_layout.c)
target_include_directories(test_right_edge_layout PRIVATE include)
add_executable(test_right_edge_layout_cores ${R0580_TESTS}/test_right_edge_layout.c)
target_include_directories(test_right_edge_layout_cores PRIVATE include)
target_compile_definitions(test_right_edge_layout_cores PRIVATE AM_CORES)
add_executable(test_right_edge_layout_ref ${R0580_TESTS}/test_right_edge_layout.c)
target_include_directories(test_right_edge_layout_ref PRIVATE reference/include)
target_compile_definitions(test_right_edge_layout_ref PRIVATE R0580_TREE_REFERENCE)

# R0584 (the games campaign: three small model corrections A, B, C; ADR-0061 A4, ADR-0016 A2, ADR-0034 A4, RATIFIED by Francesco 2026-12-10, "a: ratifico" on each;
# releases/R0584_Games_Campaign_Corrections/specs/spec.md sections A-C, I). A and B: each test is ONE SOURCE BUILT TWICE (R0565's shape), against aminds_machine and, as *_ref
# with R0584_TREE_REFERENCE, against aminds_reference; T-A10 is the same source against aminds_machine_xd (AM_EXT_DRIVES; the Reference has no external drives). C: the PAD2
# libraries and exporters, below, after R0578's aminds_tp_machine. check_r0584_twins.sh holds the three rules' text equal in both trees (spec F item 6),
# check_r0584_off_identity.sh the macro-off preprocessed identity of C (F item 5), check_reference_correction_r0584.sh the tenth patch's guard. The mutants (mutate_camp.py),
# the goldens, the Oracle, the games, the benchmark and the exporter identity are Gate 3 runs outside ctest, in this release's own tests/host/.
set(R0584_TESTS ${CMAKE_SOURCE_DIR}/releases/R0584_Games_Campaign_Corrections/tests/host)
foreach(r0584_t a_motor b_cia)
    add_executable(test_camp_${r0584_t} ${R0584_TESTS}/test_camp_${r0584_t}.c)
    target_link_libraries(test_camp_${r0584_t} PRIVATE aminds_machine)
    add_executable(test_camp_${r0584_t}_ref ${R0584_TESTS}/test_camp_${r0584_t}.c)
    target_compile_definitions(test_camp_${r0584_t}_ref PRIVATE R0584_TREE_REFERENCE)
    target_link_libraries(test_camp_${r0584_t}_ref PRIVATE aminds_reference)
endforeach()
add_executable(test_camp_a_motor_xd ${R0584_TESTS}/test_camp_a_motor.c)
target_link_libraries(test_camp_a_motor_xd PRIVATE aminds_machine_xd)

# R0585 (a taken SKIP does not step over a MOVE the Copper may not write; ADR-0027 Amendment A2, CC-50, RATIFIED by Francesco 2026-12-10, "a: ratifico A2" and, for the
# Reference's eleventh patch, "a: accetto, undicesima patch"; releases/R0585_Copper_Skip_Halt/specs/spec.md). ONE test source built twice (R0565's and R0584's shape): against
# aminds_machine and, as _ref with R0585_TREE_REFERENCE, against aminds_reference. check_r0585_twins.sh holds the SKIP_CMP block equal in both trees,
# check_reference_correction_r0585.sh the eleventh patch's guard. The mutants (mutate_skip_halt.py), the goldens, the Oracle, the games and the benchmark are Gate 3 runs
# outside ctest, in this release's own tests/host/.
set(R0585_TESTS ${CMAKE_SOURCE_DIR}/releases/R0585_Copper_Skip_Halt/tests/host)
add_executable(test_copper_skip_halt ${R0585_TESTS}/test_copper_skip_halt.c)
target_link_libraries(test_copper_skip_halt PRIVATE aminds_machine)
add_executable(test_copper_skip_halt_ref ${R0585_TESTS}/test_copper_skip_halt.c)
target_compile_definitions(test_copper_skip_halt_ref PRIVATE R0585_TREE_REFERENCE)
target_link_libraries(test_copper_skip_halt_ref PRIVATE aminds_reference)

# R0586 (the 68000's two held words, IRD and IRC; ADR-0035 Amendment A1, CC-51, a declared convention from vAmiga and WinUAE under his Manifest 6.4 waiver, RATIFIED by
# Francesco 2026-12-12; JSR as WinUAE, his "a: passo a WinUAE (Recommended)"; releases/R0586_CPU_Prefetch_Queue/specs/spec.md). TWO test sources, each built twice (R0585's shape):
# against aminds_machine and, as _ref with R0586_TREE_REFERENCE, against aminds_reference. test_prefetch_queue: T-P1..T-P9b and T-P5j, machine level; test_pq_sweep: T-P10 and
# T-P15 over every opcode word, CPU level. check_r0586_twins.sh holds the CPU text equal in both trees, check_reference_correction_r0586.sh the twelfth patch's guard.
# The fail-first run, the mutants (mutate_prefetch_queue.py), T-P11's dump against the base, the goldens, the Oracle, the titles and the benchmark are Gate 3 runs outside
# ctest, in this release's own tests/host/.
set(R0586_TESTS ${CMAKE_SOURCE_DIR}/releases/R0586_CPU_Prefetch_Queue/tests/host)
add_executable(test_prefetch_queue ${R0586_TESTS}/test_prefetch_queue.c)
target_link_libraries(test_prefetch_queue PRIVATE aminds_machine)
add_executable(test_prefetch_queue_ref ${R0586_TESTS}/test_prefetch_queue.c)
target_compile_definitions(test_prefetch_queue_ref PRIVATE R0586_TREE_REFERENCE)
target_link_libraries(test_prefetch_queue_ref PRIVATE aminds_reference)
add_executable(test_pq_sweep ${R0586_TESTS}/test_pq_sweep.c)
target_link_libraries(test_pq_sweep PRIVATE aminds_machine)
add_executable(test_pq_sweep_ref ${R0586_TESTS}/test_pq_sweep.c)
target_compile_definitions(test_pq_sweep_ref PRIVATE R0586_TREE_REFERENCE)
target_link_libraries(test_pq_sweep_ref PRIVATE aminds_reference)

# R0591 (the custom registers repeat across the $DF bank, A8-A1; ADR-0016 Amendment A3, CC-52, a declared convention from WinUAE and vAmiga under his Manifest 6.4 waiver, RATIFIED by
# Francesco 2026-12-14; releases/R0591_Custom_Mirror/specs/spec.md). ONE test source built twice (R0585's shape): against aminds_machine and, as _ref with R0591_TREE_REFERENCE, against
# aminds_reference. check_r0591_twins.sh holds the two edited lines equal in both trees, check_reference_correction_r0591.sh the thirteenth patch's guard. The fail-first run, the mutants
# (mutate_custom_mirror.py), the goldens, the Oracle, the titles and the benchmark are Gate 3 runs outside ctest, in this release's own tests/host/.
set(R0591_TESTS ${CMAKE_SOURCE_DIR}/releases/R0591_Custom_Mirror/tests/host)
add_executable(test_custom_mirror ${R0591_TESTS}/test_custom_mirror.c)
target_link_libraries(test_custom_mirror PRIVATE aminds_machine)
add_executable(test_custom_mirror_ref ${R0591_TESTS}/test_custom_mirror.c)
target_compile_definitions(test_custom_mirror_ref PRIVATE R0591_TREE_REFERENCE)
target_link_libraries(test_custom_mirror_ref PRIVATE aminds_reference)

# R0553 (ADR-0042 Amendment A1, RATIFIED 2026-11-08; docs/adr_0042_a1.md A1.5 items 2-4) - the machine's sprite predicate admits an
# armed channel with both data words 0. test_denise_sprq is a SINGLE TU like R0443's: it #includes src/machine/am_denise.c with
# AM_DENISE_SPRQ_SELFTEST (am_denise.c references nothing outside itself but memcpy/memset) and drives a gated instance and the
# comparator with the same records, comparing state at every inter-tick instant modulo D3-A1's named fields; it checks the flag's
# SAFETY/LIVENESS/PLACEMENT and A1.3's collision walk. No aminds_machine link. The mutants (mutate_denise_sprq.sh) are a Gate 3 run
# outside ctest, in this release's own tests/host/.
set(R0553_TESTS ${CMAKE_SOURCE_DIR}/releases/R0553_Denise_Replay/tests/host)
add_executable(test_denise_sprq ${R0553_TESTS}/test_denise_sprq.c)
target_include_directories(test_denise_sprq PRIVATE src/machine include)

# R0528 (ADR-0072) - presentation leaves the bus's clock: the sinks run from a caller-owned log at the step boundary. test_present_unit is
# T-FULL (a 1,170-line step on the 1,024-row log - R0555, ADR-0085 D11: was a 585-line step on the 512-row log - a driver that never drains, the branch D4 calls unreachable, the slot discipline), T-SINKRESET
# (every machine entry refuses from inside each callback and changes nothing) and T-NOLOG (a machine without a log delivers in the clock as
# before); it is built beside the others and run by ctest and `verify`. The differentials that need two trees - T-DIFF (diff_titles.sh,
# inline64.sh), T-PICT (pict_run.sh), T-STAMP / T-CASEA (stamp_case_a.sh) - and the check's mutants (mutate_presentation_check.sh) are Gate 3/4
# runs outside ctest, as R0527's run_differentials.sh is; they live in this release's own tests/host/ and nowhere else.
set(R0528_TESTS ${CMAKE_SOURCE_DIR}/releases/R0528_Presentation/tests/host)
add_executable(test_present_unit ${R0528_TESTS}/test_present_unit.c)
target_include_directories(test_present_unit PRIVATE ${R0528_TESTS})
target_link_libraries(test_present_unit PRIVATE aminds_machine)

# R0532 (ADR-0072 Amendment A1) - the presentation log's copy range and the board's tiered memcpy. test_window_copy is T-WIN (the setter, the
# producer's windowed copy on a hand-built bus, a real machine's rows, the defaults); it #includes src/machine/am_bus.c textually (the producer
# is static). T-MEMCPY (run_memcpy.sh over src/hal/rpi4/freestanding.c: host, alignment sanitizer, the board's cross-compiler with and without
# -mstrict-align) and the differentials that need two trees - T-DIFF (diff_titles.sh of R0528, called), T-PICT-W (pict_window_run.sh) - and the
# two mutant runners are Gate 3/4 runs outside ctest; they live in this release's own tests/host/.
set(R0532_TESTS ${CMAKE_SOURCE_DIR}/releases/R0532_Window_Copy/tests/host)
add_executable(test_window_copy ${R0532_TESTS}/test_window_copy.c)
target_include_directories(test_window_copy PRIVATE ${R0532_TESTS})
target_link_libraries(test_window_copy PRIVATE aminds_machine)

# T-M2 (R0525, ADR-0068 A2.D7): the exporter's script insert. ref/refexport_head.c is a VERBATIM copy of HEAD's
# tools/refexport/refexport.c (sha256 and git blob in the release notes; the hash is computed here and handed to the
# tests, which pin it), built in its two builds beside the fixed ones. test_refexport_m2 #includes the FIXED exporter (so
# its apply_event is the code under test) and runs everything; test_refexport_m2_head is the same machine-layer body built
# against the head copy with M2_EXPECT_DEFECT, which asserts the defect (the construction is shown capable of failing).
# The ROM and the ADFs are read IN PLACE by the exporters (AMINDS_R0521_ROM, AMINDS_R0521_FLOPPY_DIR), never copied.
set(R0525_HEAD_RX ${CMAKE_SOURCE_DIR}/releases/R0525_Disk_Image_IO/tests/host/ref/refexport_head.c)
file(SHA256 ${R0525_HEAD_RX} R0525_HEAD_RX_SHA256)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${R0525_HEAD_RX})
add_library(r0525_rxhead_core_new STATIC ${R0525_HEAD_RX} src/hal/am_input_record.c)
target_include_directories(r0525_rxhead_core_new PUBLIC tools/refexport)
target_link_libraries(r0525_rxhead_core_new PUBLIC aminds_machine)
target_compile_definitions(r0525_rxhead_core_new PRIVATE RX_NEW_MACHINE=1)
add_executable(r0525_refexport_head_new tools/refexport/refexport_main.c)
target_link_libraries(r0525_refexport_head_new PRIVATE r0525_rxhead_core_new)
target_include_directories(r0525_refexport_head_new PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
add_dependencies(r0525_refexport_head_new aminds_build_identity)
add_library(r0525_rxhead_core_ref STATIC ${R0525_HEAD_RX})
target_include_directories(r0525_rxhead_core_ref PUBLIC tools/refexport)
target_link_libraries(r0525_rxhead_core_ref PUBLIC aminds_reference)
add_executable(r0525_refexport_head_ref tools/refexport/refexport_main.c)
target_link_libraries(r0525_refexport_head_ref PRIVATE r0525_rxhead_core_ref)
target_include_directories(r0525_refexport_head_ref PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
add_dependencies(r0525_refexport_head_ref aminds_build_identity)
add_executable(test_refexport_m2 releases/R0525_Disk_Image_IO/tests/host/test_refexport_m2.c src/hal/am_input_record.c)
target_include_directories(test_refexport_m2 PRIVATE src tools/refexport
    ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_refexport_m2 PRIVATE aminds_machine)
target_compile_definitions(test_refexport_m2 PRIVATE
    RX_NEW_MACHINE=1
    M2_RX_SOURCE="refexport.c"
    M2_HEAD_RX_SHA256="${R0525_HEAD_RX_SHA256}"
    M2_WORKDIR="${CMAKE_BINARY_DIR}/r0525_m2"
    M2_ROM="${AMINDS_R0521_ROM}"
    M2_FLOPPY_DIR="${AMINDS_R0521_FLOPPY_DIR}"
    M2_T7B_SCRIPT="${CMAKE_SOURCE_DIR}/releases/R0522_Board_Hash/tests/host/t7b_script.txt"
    M2_EXE_NEW_FIX="$<TARGET_FILE:refexport_new>"
    M2_EXE_REF_FIX="$<TARGET_FILE:refexport>"
    M2_EXE_NEW_HEAD="$<TARGET_FILE:r0525_refexport_head_new>"
    M2_EXE_REF_HEAD="$<TARGET_FILE:r0525_refexport_head_ref>")
add_dependencies(test_refexport_m2 refexport refexport_new r0525_refexport_head_new r0525_refexport_head_ref)
add_executable(test_refexport_m2_head releases/R0525_Disk_Image_IO/tests/host/test_refexport_m2.c src/hal/am_input_record.c)
target_include_directories(test_refexport_m2_head PRIVATE src tools/refexport
    ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_refexport_m2_head PRIVATE aminds_machine)
target_compile_definitions(test_refexport_m2_head PRIVATE
    RX_NEW_MACHINE=1
    M2_EXPECT_DEFECT=1
    M2_RX_SOURCE="${R0525_HEAD_RX}"
    M2_HEAD_RX_SHA256="${R0525_HEAD_RX_SHA256}"
    M2_WORKDIR="${CMAKE_BINARY_DIR}/r0525_m2_head")

# R0513 (Perceptual Oracle milestone): the Oracle, frames - a library and a
# command line over AMROWS1 streams; and the exporter's DELIBERATELY BROKEN
# BUILDS (RX_FAULT 1..4), each a separate target the Oracle must fail.
add_library(oracle_core STATIC tools/oracle/oracle.c tools/oracle/oracle_audio.c tools/oracle/oracle_progress.c)
target_include_directories(oracle_core PUBLIC tools/oracle)
target_link_libraries(oracle_core PUBLIC m)
# R0522 (ADR-0070 D6): `oracle barriers --fold-fields` folds with the shared
# record unit's [BH] fold; `oracle fnv` is the medium identity's function.
add_executable(oracle tools/oracle/oracle_main.c src/hal/am_input_record.c)
target_link_libraries(oracle PRIVATE oracle_core)
target_include_directories(oracle PRIVATE ${CMAKE_SOURCE_DIR}/include)
add_executable(test_oracle_frames releases/R0513_Oracle_Frames/tests/host/test_oracle_frames.c)
target_link_libraries(test_oracle_frames PRIVATE oracle_core)
add_executable(test_oracle_audio releases/R0514_Oracle_Audio/tests/host/test_oracle_audio.c)
target_link_libraries(test_oracle_audio PRIVATE oracle_core)
add_executable(test_oracle_progress releases/R0515_Oracle_Progress/tests/host/test_oracle_progress.c)
target_link_libraries(test_oracle_progress PRIVATE oracle_core)
foreach(fault 1 2 3 4)
  add_library(refexport_core_fault${fault} STATIC tools/refexport/refexport.c)
  target_include_directories(refexport_core_fault${fault} PUBLIC tools/refexport)
  target_link_libraries(refexport_core_fault${fault} PUBLIC aminds_reference)
  target_compile_definitions(refexport_core_fault${fault} PRIVATE RX_FAULT=${fault})
  add_executable(refexport_fault${fault} tools/refexport/refexport_main.c)
  target_link_libraries(refexport_fault${fault} PRIVATE refexport_core_fault${fault})
  target_include_directories(refexport_fault${fault} PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
  add_dependencies(refexport_fault${fault} aminds_build_identity)
endforeach()

# R0498 - the audio output's low-pass filter (ADR-0045 Amendment A1).
add_executable(test_audio_output_filter releases/R0498_Audio_Output_Filter/tests/host/test_audio_output_filter.c)
# R0518 (ADR-0066 R-DN2 disposition): this frozen file memcmp's two machines'
# chipsets whole; am_chipset_t now carries the record wiring pointer (each
# machine its own), so the frozen test links the Frozen Reference unchanged.
# The filter's code is the same in the bus process and the Oracle compares
# the audio exactly.
target_link_libraries(test_audio_output_filter PRIVATE aminds_reference)

# R0450 - Blitter LINE fidelity (ADR-0036 Amendment A1, RATIFIED by
# Francesco 2026-09-10 with the evidence-class ruling of A1.5): the LINE
# start bit is rot16(BLTADAT, START) at BLTSIZE (C-BL20) and a LINE
# vertical step moves D by BLTCMOD (C-BL21). The suite replays Kickstart
# 1.3's 28 line programs from the COMMITTED per-program write stream
# (releases/R0450_Blitter_Line_Fidelity/tests/host/, addresses, registers
# and values only - no ROM bytes, no instruction words, milestone rule 1)
# against an oracle it computes itself, plus the C-BL20, continuation and
# C-BL21 probes and the white-box assertion behind the structural
# clauses. AM_SOURCE_DIR is the test_denise_quiescence precedent -
# validation machinery only (Manifest Sec 15.7).
add_executable(test_blitter_line_kickstart tests/machine/test_blitter_line_kickstart.c)
target_link_libraries(test_blitter_line_kickstart PRIVATE aminds_machine)
target_compile_definitions(test_blitter_line_kickstart
    PRIVATE AM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# R0427 - Custom Chipset: DENISE, THE PLAYFIELD SERIALIZER, THE COLOUR
# TABLE AND THE DISPLAY REPRESENTATION (ADR-0037, RATIFIED by Francesco
# 2026-09-03 after four blind Opus Gate 2 attempts). The model's FIRST
# PIXEL-PRODUCING participant, and the first per-colour-clock work that
# scales with PIXELS rather than with slots: four hires periods per
# colour clock, six serializers shifted and tapped in each, one colour
# selected and one entry written per period. It is also the release that
# gives the machine a new KIND of state - the Display Representation
# (Manifest Sec 21.3), the last completed scan line, double-buffered,
# carrying a 12-bit colour AND a six-bit planar code per period, read
# through am_chipset_display_line by the host tests today and by the
# Platform Output layer later.
#
# Twelve groups, the specification's own list
# (releases/R0427_Denise_Playfield/specs/denise_playfield_implementation.md
# S-9, which maps each of ADR-0037 D8's twelve Gate 4 obligations onto a
# group): THE THREE CHAPTER-3 LISTINGS RUN AS PROGRAMS on the model's own
# 68000, each checked pixel by pixel; Figure 3-4's four columns; all
# sixty-four dual-playfield code pairs with PF2PRI both ways, plus
# Table 3-12's hires case and independent PF1H/PF2H delays; Table 3-19's
# four hold-and-modify control codes with the hold running across the
# border; all sixty-four extra-half-brite colours from thirty-two
# registers; Figure 3-24's scroll in both resolutions with a mid-line
# BPLCON1 change by Copper MOVE; the display window and the border,
# horizontally and vertically; node0072's fetch-to-display arithmetic in
# both resolutions and the two writer paths' one-colour-clock asymmetry;
# a mid-line COLOR change at pixel granularity; the no-data cases
# including a dry serializer's sixteen pixels; C-15 invariance with the
# reset state, the 904/908/912 line lengths and cross-instance
# determinism over a whole PAL frame; and the structural obligations'
# runtime face.
#
# THE ORACLES are the manual's own figures and tables - Figure 3-4,
# Tables 3-10/3-11/3-12/3-17/3-19, Figure 3-12, Figure 3-24, node0072,
# node006F/node0071, node0098, node0068 - the three executable listings
# of node02CC/node02CD/node02D1, which Commodore wrote and which run on
# real hardware, and an INDEPENDENT HAM GENERATOR written from the Gate 0
# record's F-DN11 text. The listings' machine words are COMMITTED rather
# than assembled at build time, deliberately and for R0426's reason:
# `verify` must run on a clean checkout with no m68k cross toolchain.
#
# NO EXTERNAL ORACLE COVERS ANY OF IT: SingleStepTests and MCL68 are
# CPU-only and never touch $DFF000, Agnus or Denise.
add_executable(test_denise_playfield tests/machine/test_denise_playfield.c)
target_link_libraries(test_denise_playfield PRIVATE aminds_machine)

# R0428 - Custom Chipset: DENISE, PART 2 - THE SPRITE SERIALIZERS,
# ATTACHMENT, VIDEO PRIORITY AND THE MERGE (ADR-0038, RATIFIED by
# Francesco 2026-09-03 after three blind Opus Gate 2 attempts). The
# eight sprite channels R0412 fetches finally produce PIXELS: per
# channel a horizontal comparator against HSTART and two
# parallel-to-serial converters shifting once per LORES pixel, per pair
# the attached four-bit code, and per period a video-priority resolver
# whose relations are NOT transitive - the manual's own worked case is
# PF1 > SP01 > PF2 > PF1 (node0159, Figure 7-3). The Display
# Representation gains a third buffer, one sprite-presence bit per
# channel per period, which R0429's collision logic will read.
#
# Fourteen groups, the specification's own list
# (releases/R0428_Denise_Sprites/specs/denise_sprites_implementation.md
# S-9, which maps each of ADR-0038 D8's Gate 4 obligations 1-11 - with
# 9a, 9b and 9c - onto a group): node02D2's sprite_display.asm RUN AS A
# PROGRAM on the model's own 68000, its spaceship checked pixel by
# pixel; node00C6's PRINTED PICTURE of the attached spaceship
# reproduced digit for digit from the same node's two data structures;
# fixed inter-sprite priority with a transparent pixel showing the
# sprite behind; Figure 7-3's cyclic case branch by branch and Table
# 7-2 for every placement value against every sprite group; clipping at
# both window edges with presence still recorded; node00BE's DMA-off
# vertical bar and node00C7's manual mode; the serialization facts in
# both resolutions; THE COORDINATE AXIS, driven through node02D3's own
# bounce limits on node02D2's own sprite structure; the HAM hold
# following the playfield path and not the merged colour; three
# one-assertion cases; a sprite crossing the line's end; a CTL write
# mid-shift; invariance over the three chapter-3 listings; and the
# structural obligations' runtime face.
#
# THE ORACLES are the manual's own: two executable listings (node02D2,
# node02D3) which Commodore wrote and which run on real hardware, the
# PRINTED picture of node00C6 - the one place the manual gives both the
# inputs and the answer - and Tables 4-5/4-6/4-7, 7-1/7-2 with
# node0159's own worked case. The listing's machine words are COMMITTED
# rather than assembled at build time, for R0426's reason: `verify` must
# run on a clean checkout with no m68k cross toolchain.
#
# NO EXTERNAL ORACLE COVERS ANY OF IT: SingleStepTests and MCL68 are
# CPU-only and never touch $DFF000, Agnus or Denise.
add_executable(test_denise_sprites tests/machine/test_denise_sprites.c)
target_link_libraries(test_denise_sprites PRIVATE aminds_machine)

# R0429 - Custom Chipset: DENISE, PART 3 - COLLISION DETECTION
# (ADR-0039, RATIFIED by Francesco 2026-09-04 after three blind Opus
# Gate 2 attempts). The last release of the Denise phase, and the one
# that makes the planar overlap of playfields and sprites SOFTWARE
# VISIBLE: CLXCON $098 selects which bitplanes take part in the presence
# test and with what polarity and whether an odd sprite joins its pair,
# and CLXDAT $00E accumulates fifteen pairwise collision bits per hires
# period and CLEARS ON READ. Two genuinely new shapes: the model first
# pixel-derived, software-readable state, and the Denise window first
# READ-AND-CLEAR register - the class R0416 created for DSKBYTR gains
# its second member.
#
# Ten groups, the specification own list
# (releases/R0429_Denise_Collisions/specs/denise_collisions_implementation.md
# S-6, which maps each of ADR-0039 D5 Gate 4 obligations 1-10 onto a
# group): the continuous rule at BPU 0, 1 and 6 and its suppression by a
# closed window; polarity and enable, ten bracketed colour clocks per
# case, with a plane above BPU that never matches; the four sprite pairs
# and ENSP, every pair combination, and an attached pair whose odd
# channel counts by its own bits; two consecutive BUS reads of $DFF00E
# under a CLXCON that makes the second meaningful; the same six planes
# in extra half-brite, dual playfield, hold-and-modify and ordinary
# selection giving one answer; a Copper MOVE to $00E that lands nowhere
# and one to $098 that lands whole; sprite-to-sprite overlap in the
# border; a hires pattern under a lores sprite; and four invariance
# claims including CLXDAT reading $0001 from reset onward.
#
# THE ORACLES are the manual own: node0025 CLXCON bit map with its
# all-disabled NOTE, node0026 and Table 7-3 fifteen bits, node015C mode
# independence and read-and-clear sentences, node0157 four groups of two
# sprites, node0060 chip columns and its star legend.
#
# NO EXTERNAL ORACLE COVERS ANY OF IT: SingleStepTests and MCL68 are
# CPU-only and never touch $DFF000, Agnus or Denise.
add_executable(test_denise_collisions tests/machine/test_denise_collisions.c)
# R0518 (ADR-0066 R-DN2 disposition): this suite measures CLXDAT at the
# Reference's colour-clock granularity (C-CX3: a read sees the bits as of the
# last completed colour clock); under the new machine CLXDAT is published at
# the barrier (Manifest v2.1 Sec 17.6). It stays the Frozen Reference's suite;
# the new machine's collision window is R0518's test_denise_process T3.
target_link_libraries(test_denise_collisions PRIVATE aminds_reference)

# R0431 - Custom Chipset: INTERLACE TIMING - LACE, the field flop (LOF)
# and the NTSC line flop (ADR-0040, RATIFIED WITH CONDITIONS by
# Francesco 2026-09-04: C-R1 the frozen R0375 measurement at Gate 4,
# C-R2 step (0) publish-on-change). The last item of the milestone's
# chipset work, and the release that gives the MASTER CLOCK its first
# input from a participant: BPLCON0 bit 2, published by the bus at step
# (0) of every colour clock and consulted by the clock only at the field
# wrap. Three flops in am_timing_t: the LACE request, the FIELD flop
# (LOF - 313 PAL / 263 NTSC lines, the bit VPOSR now reports, retiring
# interpretation I-6's literal), and the NTSC LINE flop, which replaces
# the vpos-parity test because node004D's four-field pattern is
# reproducible only by a free-running flop.
#
# Ten groups, the specification's own list
# (releases/R0431_Interlace_Timing/specs/interlace_timing_implementation.md
# S-8, one group per ADR-0040 Gate 4 obligation 1-10): the bench on a
# bare clock (141,875 CCK = two wraps, the setter's rejections, reset);
# the PAL 312/313 alternation with LOF read through the bus right after
# VERTB; the NTSC four-field pattern with its 238,875-CCK total and no
# per-field figure; vpos 312 through VPOSR/VHPOSR; both arms of
# Commodore's own hires_playfield.asm, run on the model's 68000; the
# per-field events against CIA-B's per-LINE 313; C-IL1/C-IL3 mid-field
# writes; the 313th line through the Display Representation; node005C's
# Copper-across-fields technique end to end; and LACE = 0 invariance.
#
# THE ORACLES are the manual's own: node004D (the fields, the four-field
# pattern), node0045/node015F/node018A (LOF and its polarity), node0069/
# node0092 (LACE), node0085 (Table 3-13), node005C (the Copper),
# node02CD (hires_playfield.asm).
#
# NO EXTERNAL ORACLE COVERS ANY OF IT: SingleStepTests and MCL68 are
# CPU-only and never touch $DFF000, Agnus or the beam counters.
add_executable(test_interlace_timing tests/machine/test_interlace_timing.c)
target_link_libraries(test_interlace_timing PRIVATE aminds_machine)

# R0417 - Custom Chipset: THE SERIAL UART (ADR-0032, Accepted subject to
# ratification after three Gate 2 attempts). Paula's UART is the model's
# FIRST BIT-SERIAL MACHINERY - no DMA, no grid slot, no arbiter surface,
# and a clock that is the SERPER counter rather than the DMA grid - and
# its FIRST CHARACTER-STREAM BOUNDARY to the outside world.
#
# Nine groups, the design's own list: the three decode rows with
# SERDATR's live composition (including the BYTE read of $DFF018's high
# lane whose bit 5 is TBE - DiagROM's actual polling loop); transmit end
# to end at the manual's own 9600-baud SERPER, with the FOUR ANCHORS
# walked colour clock by colour clock ($01AB and $0100 at ten bit times,
# $03AB at eleven, $0001 at two); UARTBRK as a mask on the pin with the
# shifter proved still running underneath; receive end to end with
# SRC-9's per-mode landing and the stop bit sampled-stored-never-checked;
# OVRUN with the gap=0 boundary case, CC-29's overwrite and the
# bit-11-only clear; the two interrupts through the R0407 backbone,
# edges and not levels; PAL and NTSC agreeing colour clock for colour
# clock; determinism, the three nonzero reset postures, the absent-bridge
# posture and the break that yields ONE character; and the DiagROM
# instrument's own smoke test on a hand-rolled ROM.
#
# THE TWO COMPILE DEFINITIONS are the test_mcl68_suite precedent: an
# absolute path baked in at configure time, so the instrument's
# existence can be asserted without the assertion depending on which
# directory a runner happens to start in.
#
# The oracles are the manual's own words - node01A0..node01A5, node0012,
# node003D, node003E - quoted at the assertions that rest on them, and
# ADR-0032's own decisions. NO EXTERNAL ORACLE IS EXERCISED HERE:
# SingleStepTests and MCL68 are CPU-only and never touch Paula, and
# DiagROM - the external oracle this release DOES adopt - is tools-side
# and deliberately NOT in `verify`, because it is fetched rather than
# committed and a suite depending on it would fail on a clean checkout.
# R0419 (ADR-0034, R-a): the CIA-A serial receiver - SDR shifting under a
# CNT clock in input mode, the SP interrupt, and the guest's SPMODE-toggle
# handshake. Discharges ADR-0022's deferred "SDR shifting".
# R0418 (ADR-0033): the controller ports and potentiometers.
add_executable(test_ports tests/machine/test_ports.c)
target_link_libraries(test_ports PRIVATE aminds_machine)

# R0471 (ADR-0034 A1 / ADR-0055 A1): the controller-port pointing/switch
# model. THE POINT OF THIS SUITE IS THAT IT EXISTS AT ALL: R0469's Gate 1
# named a host run that could not exist, and R0470 could offer nothing but
# structural evidence until Francesco sat at the board. This model lives in
# src/machine/, so the counters, the buttons on three surfaces, the D9
# coherence calls, the caps and the after-a-reset behaviour all execute
# here. Only the cross-only wiring needs a structural guard.
add_executable(test_pointing_model tests/machine/test_pointing_model.c)
target_link_libraries(test_pointing_model PRIVATE aminds_machine)

add_executable(test_cia_serial tests/machine/test_cia_serial.c)
target_link_libraries(test_cia_serial PRIVATE aminds_machine)

# R0420 Gate 2 attempt 2: THE GOLDEN REFERENCE IS RETIRED FROM `verify`.
#
# It was Francesco's supplied pre-Gate-0 behavioural sketch, kept here so the
# same oracle could run against two implementations. That value is now gone,
# and saying so is cheaper than pretending otherwise:
#
#   - it predates three ratified D9 clauses and has no synchronization phase,
#     so it cannot satisfy the contract the oracle now encodes;
#   - keeping it green required editing it twice to track the real model (the
#     eager present, then the depth), which makes it a MIRROR of the thing it
#     was supposed to check independently;
#   - a common-mode error in the shared header was invisible to both anyway,
#     which attempt 1 demonstrated by mutation.
#
# It is preserved AS-SUPPLIED (restored from commit 883390f at attempt 3 -
# the copy first saved under that name had itself been edited, which attempt 3
# caught) at
# releases/R0420_Keyboard_Receive_Model/tests/host/am_kbd_model_ref.as_supplied.c. The oracle's correctness is now checked by something
# stronger than a mirror: the integration suite drives the real CIA with a
# guest written the way DiagROM writes one, and the load-bearing mechanisms
# are mutation-tested, with the survivors DISCLOSED in the six-survivors
# suite rather than claimed away ("every mechanism" was attempt 5's finding
# C-3: six were unpinned, and are now pinned or disclosed as equivalent). Reversible if Francesco wants the second reading back.

add_executable(test_am_kbd_real
    tests/machine/test_am_kbd_model.c
    src/machine/am_kbd_model.c
    src/machine/am_cia.c)
# Both roots: the oracle includes "am_kbd_model.h" (it is host-portable and
# knows nothing of the tree), the model includes "aminds/am_kbd_model.h".
target_include_directories(test_am_kbd_real PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/aminds)

# R0420: the keyboard model BOUND to R0419's CIA receiver - the whole
# documented path, with a guest that reads it the way DiagROM does.
# R0422 (R-c): the Pi packet decoder against the frozen contract's own
# reference codec. Platform-neutral (src/hal/am_input_bridge.c),
# host-testable in full; only the RPi4 UART ingest is hardware.
add_executable(test_input_bridge
    tests/machine/test_input_bridge.c
    ${CMAKE_SOURCE_DIR}/src/hal/am_input_bridge.c)
target_include_directories(test_input_bridge PRIVATE ${CMAKE_SOURCE_DIR}/include)

# R0424 (R-d): the RP2040 firmware's host-testable logic - the keyboard
# state machine (Caps Lock locking, the reset combo) and the packetizer -
# proven through the FULL R-d -> R-c loop: state machine -> packetizer ->
# bytes -> the Pi decoder, all against the one shared am_packet.h. The
# USB HID host and the UART/PIO transmit are the SDK glue, handed off.
# 2026-09-03: am_hid_report.c and am_keymap.c joined this target so the
# reset combo can be driven from the BYTES A USB KEYBOARD ACTUALLY SENDS,
# not from an injected Amiga raw code. The old case injected 0x67 (Right
# Amiga) directly - an event Francesco's keyboard, which has no right GUI
# key, can never produce; the combo failed on the device with every host
# test green.
add_executable(test_rp2040_firmware
    tests/hal/usbhid/test_rp2040_firmware.c
    src/hal/usbhid/am_kbd_state.c
    src/hal/usbhid/am_packetizer.c
    src/hal/usbhid/am_hid_report.c
    src/hal/usbhid/am_keymap.c
    src/hal/usbhid/am_hostmap.c   # R0564 (ADR-0086 D1.1): usage -> host function
    # R0473: the pointing converter, and am_hid_mount.c - the latter was
    # NOT compiled into this target before, which is why the release's
    # central hazard had no host instrument. C8 needs it: a mouse
    # unplugged while a key is held must release nothing, and that is a
    # statement about two mount trackers.
    src/hal/usbhid/am_mouse_report.c
    src/hal/usbhid/am_hid_mount.c
    # R0472: the descriptor walk and the pad extractor. Both are pure
    # functions over byte arrays - bytes in, a field map or six switch
    # bits out - which is what makes the hardest firmware work in this
    # milestone fully testable without a gamepad.
    src/hal/usbhid/am_hid_descriptor.c
    src/hal/usbhid/am_pad_report.c
    ${CMAKE_SOURCE_DIR}/src/hal/am_input_bridge.c)
target_include_directories(test_rp2040_firmware PRIVATE
    ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/src/hal/usbhid)

# R0472 (convention C-PAD3, 2026-10-03): the Competition Pro quirk - the
# VID:PID match and the stored descriptor through the same walk and extractor
# every pad uses. The release's own test, in its own directory.
add_executable(test_pad_quirk
    releases/R0472_Joystick_Delivery_Path/tests/host/test_pad_quirk.c
    src/hal/usbhid/am_pad_quirk.c
    src/hal/usbhid/am_hid_descriptor.c
    src/hal/usbhid/am_pad_report.c)
target_include_directories(test_pad_quirk PRIVATE
    ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/src/hal/usbhid)

# R0424 (R-d): the HID-usage -> Amiga-raw keymap, supplied by Francesco
# and cross-checked against the AHRM raw-keycode tables (node019B: the
# 40-5F codes, cursor keys and scattered numpad; node019C: the 60-67
# qualifiers). Self-validating (no duplicate Amiga codes, all 7-bit).
add_executable(test_am_keymap
    tests/hal/usbhid/test_am_keymap.c
    src/hal/usbhid/am_keymap.c)
target_include_directories(test_am_keymap PRIVATE
    ${CMAKE_SOURCE_DIR}/src/hal/usbhid)

# 2026-09-03: the HID boot report -> Amiga key EDGE conversion. R0424
# shipped this logic as a COMMENT BLOCK inside firmware/rp2040/src/main.c,
# the one firmware file that cannot be host-tested (TinyUSB + Pico SDK) -
# so the firmware built, enumerated, sent STATUS, and could never send a
# keystroke. Francesco found it the only way it could be found: by trying
# to validate R0424 on the device. The logic now lives in its own module
# and is tested here, like the state machine and the packetizer.
add_executable(test_am_hid_report
    tests/hal/usbhid/test_am_hid_report.c
    src/hal/usbhid/am_hid_report.c
    src/hal/usbhid/am_keymap.c)
target_include_directories(test_am_hid_report PRIVATE
    ${CMAKE_SOURCE_DIR}/src/hal/usbhid)

# 2026-09-03: HID interface mounts -> keyboard presence. TinyUSB's mount
# callback fires once per INTERFACE and a keyboard presents several, so
# R0424's glue sent STATUS attached three times for one keyboard and
# STATUS detached three times for one unplug - observed by Francesco on
# the board, and consequential because every detach makes the Pi release
# all held keys. Counted here instead, and tested here.
add_executable(test_am_hid_mount
    tests/hal/usbhid/test_am_hid_mount.c
    src/hal/usbhid/am_hid_mount.c)
target_include_directories(test_am_hid_mount PRIVATE
    ${CMAKE_SOURCE_DIR}/src/hal/usbhid)

add_executable(test_kbd_cia_integration tests/machine/test_kbd_cia_integration.c)
target_link_libraries(test_kbd_cia_integration PRIVATE aminds_machine)

add_executable(test_serial_uart tests/machine/test_serial_uart.c)
target_link_libraries(test_serial_uart PRIVATE aminds_machine)
target_compile_definitions(test_serial_uart PRIVATE
    AM_R0417_FETCH_SCRIPT="${CMAKE_SOURCE_DIR}/tools/fetch_diagrom.sh"
    AM_R0417_HARNESS="${CMAKE_SOURCE_DIR}/tools/run_diagrom.py")

# R0365 (ADR-0018): the direct dispatch index. Proves the indexed
# dispatcher observably identical to the linear scan it replaces over
# ALL 65,536 opcodes, and owns the whole-table disjointness and
# match-outside-mask assertions the index's correctness now rests on.
#
# This suite #includes src/machine/am_cpu.c rather than only linking
# the library: its reference model must CALL the first-matching row's
# handler, and k_opcode_table is file-static. That adds no public API
# (Manifest Sec 15.7) - see the file's own header for the discipline
# that comes with it. It still links aminds_machine for am_memory/
# am_bus/am_timing; am_cpu.o is not drawn out of the archive because
# this translation unit already defines every symbol it holds, and
# nothing else this target references reaches am_cpu.
add_executable(test_cpu_dispatch_index tests/machine/test_cpu_dispatch_index.c)
target_link_libraries(test_cpu_dispatch_index PRIVATE aminds_machine)

# R0366: the restore hole. Its own executable BECAUSE the hole is only
# observable in a process where the dispatch index has never been built -
# any suite that has called am_cpu_init even once has already closed the
# window. It must never gain a second test that calls am_cpu_init.
add_executable(test_cpu_dispatch_restore tests/machine/test_cpu_dispatch_restore.c)
target_link_libraries(test_cpu_dispatch_restore PRIVATE aminds_machine)

# R0365 (ADR-0018): the benchmark that produced the ADR's cost model,
# committed with its iteration counts so the least-squares fit can be
# RE-RUN rather than believed (Gate 2 pass 1 condition 10). A build
# target and NOTHING ELSE - no add_test, and deliberately not part of
# `verify`: a timing measurement is not a pass/fail gate and must never
# fail a build because the host was busy. Run it by hand:
#   cmake --build build --target bench_dispatch_cost && ./build/bench_dispatch_cost
# and configure Release first, or the numbers are a fact about compiler
# flags (R0363). Like the suite above it #includes am_cpu.c, to reach
# k_opcode_table's row depths and to time the builder.
#
# It is NOT EXCLUDE_FROM_ALL, deliberately: an ordinary build compiles
# it, so it stays -Wall -Wextra -Werror clean in both configurations.
# R0364 exists because a warning that only appeared in Release went
# unnoticed while `verify` - a Debug build - stayed green.
add_executable(bench_dispatch_cost tests/bench/bench_dispatch_cost.c)
target_link_libraries(bench_dispatch_cost PRIVATE aminds_machine)

# R0396: what the bus trace hook costs when off. Outside `verify` for the
# same reason bench_dispatch_cost is - a timing measurement is evidence,
# not an acceptance criterion.
add_executable(bench_trace_hook_cost tests/bench/bench_trace_hook_cost.c)
target_link_libraries(bench_trace_hook_cost PRIVATE aminds_machine)

# R0355 (ADR-0016 D8/U3): the test-local fault-injection harness. The
# historical map retired the range check that tests used to force a CPU
# memory access to fail; every suite listed here injects those failures
# through GNU ld -Wl,--wrap interposition on the six timed accessors
# instead (tests/machine/memfault.h). The harness exists only in these
# binaries - nothing in src/machine knows it exists (Manifest Sec 15.7).
# test_cpu_timing_access_count must NEVER join this list: it wraps the
# same six symbols itself, for counting, and two definitions of __wrap_*
# cannot share one binary.
set(MEMFAULT_SUITES
    test_cpu_abcd_sbcd
    test_cpu_add
    test_cpu_addi
    test_cpu_addq
    test_cpu_address_error
    test_cpu_addx_subx
    test_cpu_and
    test_cpu_andi
    test_cpu_asl
    test_cpu_asr
    test_cpu_bcc
    test_cpu_bchg
    test_cpu_bclr
    test_cpu_bra
    test_cpu_bset
    test_cpu_bsr_rts
    test_cpu_btst
    test_cpu_chk
    test_cpu_clr
    test_cpu_cmp
    test_cpu_cmpi
    test_cpu_cmpm
    test_cpu_dbcc
    test_cpu_divu_divs
    test_cpu_eor
    test_cpu_eori
    test_cpu_exception
    test_cpu_instruction_cycle
    test_cpu_interrupt
    test_cpu_jmp_jsr
    test_cpu_lea
    test_cpu_link_unlk
    test_cpu_lsl
    test_cpu_lsr
    test_cpu_move
    test_cpu_move_ccr
    test_cpu_move_matrix
    test_cpu_move_sr
    test_cpu_movem
    test_cpu_movem_long
    test_cpu_movem_write
    test_cpu_movep
    test_cpu_mulu_muls
    test_cpu_nbcd
    test_cpu_neg
    test_cpu_negx
    test_cpu_not
    test_cpu_or
    test_cpu_ori
    test_cpu_pea
    test_cpu_rol
    test_cpu_ror
    test_cpu_roxl
    test_cpu_roxr
    test_cpu_rtr
    test_cpu_sub
    test_cpu_subi
    test_cpu_subq
    test_cpu_tas
    test_cpu_timing_exposure
    test_cpu_trap
    test_cpu_tst
    test_machine_timed_bus
    test_memory_map
)
foreach(memfault_suite IN LISTS MEMFAULT_SUITES)
    target_sources(${memfault_suite} PRIVATE tests/machine/memfault.c)
    target_link_options(${memfault_suite} PRIVATE
        -Wl,--wrap=am_memory_read8
        -Wl,--wrap=am_memory_read16
        -Wl,--wrap=am_memory_read32
        -Wl,--wrap=am_memory_write8
        -Wl,--wrap=am_memory_write16
        -Wl,--wrap=am_memory_write32
    )
endforeach()

# --- R0359: host-side execution of real 68000 binaries ----------------------
#
# Guarded by construction: the targets below exist ONLY when an m68k cross
# compiler is found, so a clone without one builds and verifies exactly as
# before. The `verify` target is deliberately NOT extended - the execution
# check is its own target (`execution68k`), because it depends on a toolchain
# outside this repository (Manifest Sec 15.7: validation machinery stays
# outside the machine model, and here also outside the mandatory gate).
set(M68K_TOOLCHAIN_ROOT "$ENV{HOME}/m68k-cross/root/usr"
    CACHE PATH "Root of the m68k-linux-gnu cross toolchain (R0359)")
find_program(M68K_GCC m68k-linux-gnu-gcc
    HINTS ${M68K_TOOLCHAIN_ROOT}/bin NO_CACHE)
find_program(M68K_OBJCOPY m68k-linux-gnu-objcopy
    HINTS ${M68K_TOOLCHAIN_ROOT}/bin NO_CACHE)

# The host-side runner is built unconditionally: it is ordinary host C and
# links the machine library, so it stays compiled (and warning-clean) even
# where no cross toolchain exists.
add_executable(am68k_host_run tests/execution/am68k_host_run.c)
target_link_libraries(am68k_host_run PRIVATE aminds_machine)

# R0362's timed-guest harness: like the runner above it is ordinary host
# C linking the machine library, so it stays compiled and warning-clean
# even where no cross toolchain exists.
add_executable(am68k_timed_check tests/execution/am68k_timed_check.c)
target_link_libraries(am68k_timed_check PRIVATE aminds_machine)

# R0417 (ADR-0032 Decision 8) - THE DiagROM INSTRUMENT'S DRIVER, and the
# Custom Chipset milestone's first external oracle: a diagnostic ROM
# written by somebody who never saw this project, executed against this
# machine, whose output leaves through Paula's own serial port.
#
# BUILT UNCONDITIONALLY and DELIBERATELY OUTSIDE `verify`, exactly like
# am68k_vectors and bench_dispatch_cost. It stays compiled and
# warning-clean wherever the repository builds, so the instrument cannot
# rot; but the IMAGE it consumes is FETCHED, NEVER COMMITTED
# (tools/fetch_diagrom.sh - the conservative licence reading and the
# SingleStepTests precedent), so a gate depending on it would fail on a
# clean checkout. Run it by hand:
#   tools/fetch_diagrom.sh
#   cmake --build build --target am_diagrom_run
#   python3 tools/run_diagrom.py
add_executable(am_diagrom_run tests/execution/am_diagrom_run.c)
target_link_libraries(am_diagrom_run PRIVATE aminds_machine)

if(M68K_GCC AND M68K_OBJCOPY)
    set(M68K_CFLAGS -m68000 -ffreestanding -fno-builtin -nostdlib -O2
                    -fomit-frame-pointer -Wall -Wextra)
    set(EXEC_DIR ${CMAKE_SOURCE_DIR}/tests/execution)
    set(M68K_ENV ${CMAKE_COMMAND} -E env
        LD_LIBRARY_PATH=${M68K_TOOLCHAIN_ROOT}/lib/aarch64-linux-gnu)

    # Program 1 - the I/O smoke test (self-contained assembly).
    add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/smoke68k.bin
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/smoke.s
                -o ${CMAKE_BINARY_DIR}/smoke68k.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -T ${EXEC_DIR}/link.ld
                ${CMAKE_BINARY_DIR}/smoke68k.o -o ${CMAKE_BINARY_DIR}/smoke68k.elf
        COMMAND ${M68K_ENV} ${M68K_OBJCOPY} -O binary
                ${CMAKE_BINARY_DIR}/smoke68k.elf ${CMAKE_BINARY_DIR}/smoke68k.bin
        DEPENDS ${EXEC_DIR}/smoke.s ${EXEC_DIR}/link.ld
        COMMENT "R0359: assembling the 68000 smoke program")

    # Program 2 - the C test suite (crt0 + suite + the 68000 runtime helpers;
    # libgcc deliberately not linked, see the Release Document Sec 3).
    add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/suite68k.bin
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/crt0.s
                -o ${CMAKE_BINARY_DIR}/crt068k.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/cpu_test_suite.c
                -o ${CMAKE_BINARY_DIR}/suite68k.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/runtime68k.c
                -o ${CMAKE_BINARY_DIR}/runtime68k.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -T ${EXEC_DIR}/link.ld
                ${CMAKE_BINARY_DIR}/crt068k.o ${CMAKE_BINARY_DIR}/suite68k.o
                ${CMAKE_BINARY_DIR}/runtime68k.o -o ${CMAKE_BINARY_DIR}/suite68k.elf
        COMMAND ${M68K_ENV} ${M68K_OBJCOPY} -O binary
                ${CMAKE_BINARY_DIR}/suite68k.elf ${CMAKE_BINARY_DIR}/suite68k.bin
        DEPENDS ${EXEC_DIR}/crt0.s ${EXEC_DIR}/cpu_test_suite.c
                ${EXEC_DIR}/runtime68k.c ${EXEC_DIR}/link.ld
        COMMENT "R0359: compiling the 68000 CPU test suite")

    # R0362 - the timed guest: one line every two seconds of MODELLED
    # AMIGA TIME, from a loop written for sixty iterations that stops at
    # the twentieth. Its own target, deliberately NOT part of `verify`:
    # forty seconds of Amiga time is roughly a minute of wall clock, and
    # the mandatory gate must stay fast.
    add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/rulez68k.bin
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/crt0.s
                -o ${CMAKE_BINARY_DIR}/crt0_rulez.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/rulez.c
                -o ${CMAKE_BINARY_DIR}/rulez68k.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/runtime68k.c
                -o ${CMAKE_BINARY_DIR}/runtime_rulez.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -T ${EXEC_DIR}/link.ld
                ${CMAKE_BINARY_DIR}/crt0_rulez.o ${CMAKE_BINARY_DIR}/rulez68k.o
                ${CMAKE_BINARY_DIR}/runtime_rulez.o
                -o ${CMAKE_BINARY_DIR}/rulez68k.elf
        COMMAND ${M68K_ENV} ${M68K_OBJCOPY} -O binary
                ${CMAKE_BINARY_DIR}/rulez68k.elf ${CMAKE_BINARY_DIR}/rulez68k.bin
        DEPENDS ${EXEC_DIR}/rulez.c ${EXEC_DIR}/crt0.s ${EXEC_DIR}/runtime68k.c
                ${EXEC_DIR}/link.ld
        COMMENT "R0362: compiling the timed 68000 guest")

    # research/RealTime_Fidelity_Recovery - the BUSY-machine timed guest
    # (busy.c): rulez.c's sibling that opens a one-bitplane display, runs
    # a Copper colour list and plays audio channel 0, so every quiescence
    # gate stays DISENGAGED and the run measures the BUSY machine. Same
    # output contract and the same am68k_timed_check harness (the guest's
    # own line text is passed as the optional second argument). Its own
    # target, outside `verify`, like timed68k. DELAY_CAL is the measured
    # delay (see research/.../data/busy_calibration.md).
    add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/busy68k.bin
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/crt0.s
                -o ${CMAKE_BINARY_DIR}/crt0_busy.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -DDELAY_CAL=707470u
                -c ${EXEC_DIR}/busy.c -o ${CMAKE_BINARY_DIR}/busy68k.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/runtime68k.c
                -o ${CMAKE_BINARY_DIR}/runtime_busy.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -T ${EXEC_DIR}/link.ld
                ${CMAKE_BINARY_DIR}/crt0_busy.o ${CMAKE_BINARY_DIR}/busy68k.o
                ${CMAKE_BINARY_DIR}/runtime_busy.o
                -o ${CMAKE_BINARY_DIR}/busy68k.elf
        COMMAND ${M68K_ENV} ${M68K_OBJCOPY} -O binary
                ${CMAKE_BINARY_DIR}/busy68k.elf ${CMAKE_BINARY_DIR}/busy68k.bin
        DEPENDS ${EXEC_DIR}/busy.c ${EXEC_DIR}/crt0.s ${EXEC_DIR}/runtime68k.c
                ${EXEC_DIR}/link.ld
        COMMENT "RTF: compiling the busy-machine timed 68000 guest")

    add_custom_target(busy68k
        COMMAND ${CMAKE_COMMAND} -E echo
                "RTF: running the busy-machine guest - about a minute of wall clock"
        COMMAND $<TARGET_FILE:am68k_timed_check> ${CMAKE_BINARY_DIR}/busy68k.bin
                "Amind Busy!!" > ${CMAKE_BINARY_DIR}/busy68k.out
        COMMAND ${CMAKE_COMMAND} -E cat ${CMAKE_BINARY_DIR}/busy68k.out
        DEPENDS ${CMAKE_BINARY_DIR}/busy68k.bin am68k_timed_check)

    # ADR-0049 D6 - the REPRESENTATIVE busy-machine timed guest
    # (busy_real.c): busy.c's sibling, identical in every timing-relevant
    # respect but writing BPL1MOD = -40 so every open line re-fetches real
    # bitplane data (a NON-UNIFORM playfield that keeps den_pf_quiet
    # disengaged), instead of busy.c's BPL1MOD = 0 which runs off into
    # zeroed RAM (F-2). Lever B's (Q-DN-COST) pre-code prerequisite: it is
    # the workload on which den_tick's in-window cost must be re-measured
    # before B opens to code. Same output contract, same DELAY_CAL, same
    # am68k_timed_check harness. Its own target, outside `verify`, like
    # busy68k. Calibration and golden: research/Representative_Busy_Guest/.
    # (Authored on the R0441 branch; landed on main 2026-09-09 as a research
    # artifact independent of R0441's not-shipped outcome - it serves every
    # future RTF / Denise measurement, not only R0441.)
    add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/busyreal68k.bin
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/crt0.s
                -o ${CMAKE_BINARY_DIR}/crt0_busyreal.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -DDELAY_CAL=707470u
                -c ${EXEC_DIR}/busy_real.c -o ${CMAKE_BINARY_DIR}/busyreal68k.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/runtime68k.c
                -o ${CMAKE_BINARY_DIR}/runtime_busyreal.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -T ${EXEC_DIR}/link.ld
                ${CMAKE_BINARY_DIR}/crt0_busyreal.o ${CMAKE_BINARY_DIR}/busyreal68k.o
                ${CMAKE_BINARY_DIR}/runtime_busyreal.o
                -o ${CMAKE_BINARY_DIR}/busyreal68k.elf
        COMMAND ${M68K_ENV} ${M68K_OBJCOPY} -O binary
                ${CMAKE_BINARY_DIR}/busyreal68k.elf ${CMAKE_BINARY_DIR}/busyreal68k.bin
        DEPENDS ${EXEC_DIR}/busy_real.c ${EXEC_DIR}/crt0.s ${EXEC_DIR}/runtime68k.c
                ${EXEC_DIR}/link.ld
        COMMENT "RTF/D6: compiling the representative busy-machine timed guest")

    # R0447: the LISTENING guest - a C-major scale on AUD0, forever, no display.
    # Embedded in the target image (guest_image_scale.h) for the audio VERIFY;
    # not a fidelity referent, so no golden and not in verify.
    add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/scale68k.bin
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/crt0.s
                -o ${CMAKE_BINARY_DIR}/crt0_scale.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS}
                -c ${EXEC_DIR}/scale.c -o ${CMAKE_BINARY_DIR}/scale68k.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/runtime68k.c
                -o ${CMAKE_BINARY_DIR}/runtime_scale.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -T ${EXEC_DIR}/link.ld
                ${CMAKE_BINARY_DIR}/crt0_scale.o ${CMAKE_BINARY_DIR}/scale68k.o
                ${CMAKE_BINARY_DIR}/runtime_scale.o
                -o ${CMAKE_BINARY_DIR}/scale68k.elf
        COMMAND ${M68K_ENV} ${M68K_OBJCOPY} -O binary
                ${CMAKE_BINARY_DIR}/scale68k.elf ${CMAKE_BINARY_DIR}/scale68k.bin
        DEPENDS ${EXEC_DIR}/scale.c ${EXEC_DIR}/crt0.s ${EXEC_DIR}/runtime68k.c
                ${EXEC_DIR}/link.ld
        COMMENT "R0447: compiling the listening guest (C-major scale on AUD0)")
    add_custom_target(scale68k_bin DEPENDS ${CMAKE_BINARY_DIR}/scale68k.bin)

    # R0459: the MUSIC guest - Wagner's "Walkurenritt" (public domain), the
    # project's own four-voice stereo reduction of its opening 30 s, on
    # AUD0-3. Embedded in the target image (guest_image_valkyries.h) after
    # the scale; like the scale, not a fidelity referent, not in verify.
    add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/valkyries68k.bin
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/crt0.s
                -o ${CMAKE_BINARY_DIR}/crt0_valkyries.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS}
                -c ${EXEC_DIR}/valkyries.c -o ${CMAKE_BINARY_DIR}/valkyries68k.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -c ${EXEC_DIR}/runtime68k.c
                -o ${CMAKE_BINARY_DIR}/runtime_valkyries.o
        COMMAND ${M68K_ENV} ${M68K_GCC} ${M68K_CFLAGS} -T ${EXEC_DIR}/link.ld
                ${CMAKE_BINARY_DIR}/crt0_valkyries.o ${CMAKE_BINARY_DIR}/valkyries68k.o
                ${CMAKE_BINARY_DIR}/runtime_valkyries.o
                -o ${CMAKE_BINARY_DIR}/valkyries68k.elf
        COMMAND ${M68K_ENV} ${M68K_OBJCOPY} -O binary
                ${CMAKE_BINARY_DIR}/valkyries68k.elf ${CMAKE_BINARY_DIR}/valkyries68k.bin
        DEPENDS ${EXEC_DIR}/valkyries.c ${EXEC_DIR}/valkyries_score.h ${EXEC_DIR}/crt0.s
                ${EXEC_DIR}/runtime68k.c ${EXEC_DIR}/link.ld
        COMMENT "R0459: compiling the music guest (four voices, stereo)")
    add_custom_target(valkyries68k_bin DEPENDS ${CMAKE_BINARY_DIR}/valkyries68k.bin)

    add_custom_target(busyreal68k
        COMMAND ${CMAKE_COMMAND} -E echo
                "RTF/D6: running the representative busy guest - about a minute of wall clock"
        COMMAND $<TARGET_FILE:am68k_timed_check> ${CMAKE_BINARY_DIR}/busyreal68k.bin
                "Amind Busy!!" > ${CMAKE_BINARY_DIR}/busyreal68k.out
        COMMAND ${CMAKE_COMMAND} -E cat ${CMAKE_BINARY_DIR}/busyreal68k.out
        DEPENDS ${CMAKE_BINARY_DIR}/busyreal68k.bin am68k_timed_check)

    add_custom_target(timed68k
        COMMAND ${CMAKE_COMMAND} -E echo
                "R0362: running the timed guest - about a minute of wall clock"
        COMMAND $<TARGET_FILE:am68k_timed_check> ${CMAKE_BINARY_DIR}/rulez68k.bin
                > ${CMAKE_BINARY_DIR}/rulez68k.out
        COMMAND ${CMAKE_COMMAND} -E cat ${CMAKE_BINARY_DIR}/rulez68k.out
        COMMAND ${CMAKE_COMMAND} -E echo
                "R0362: twenty lines, each on time, and the guest halted."
        # R0365 (ADR-0018, spec Sec 5 item 3): the guest re-run is this
        # Release's third acceptance test - 26.9 million instructions through
        # the new dispatcher must reproduce R0362's totals BIT-IDENTICALLY.
        # It is asserted HERE rather than in `verify` for the same reason the
        # target itself is outside `verify`: it needs the m68k cross toolchain
        # and about a minute of wall clock, and the mandatory gate must depend
        # on neither.
        #
        # 2026-09-02 ERRATUM - THE CCK TOTAL MOVED AT R0425, LEGITIMATELY,
        # AND THIS ASSERTION DID NOT NOTICE FOR A WHOLE RELEASE. R0425
        # (ADR-0035 Decision 1) discharged X-C1: STOP reads its opcode and
        # its immediate fresh through the no-bus resolver and issues no tail
        # placement, because it halts - so STOP performs ZERO bus reads and
        # is EXACT 4(0/0). This guest terminates on STOP. One bus read
        # removed is 4 CPU clocks, and the CPU clock is exactly 2 x CCK
        # (AM_TIMING_CPU_CLOCKS_PER_CCK), so the run ends 2 CCK earlier:
        #   134,782,605 -> 134,782,603.
        # The STEP COUNT is unchanged at 26,916,013 and all twenty printed
        # checkpoints are byte-identical, which is what proves the change is
        # the STOP tail and not a timing drift through the program.
        # Bisected, not inferred: 480185e~1 gives ...605, HEAD gives ...603.
        # The figure below is therefore UPDATED, not relaxed - the identity
        # this target defends is still exact, against the post-R0425 value.
        # Why nobody caught it: this target is outside `verify` and needs the
        # m68k cross toolchain, so R0425 froze without ever running it.
        COMMAND ${CMAKE_COMMAND} -E echo
                "R0365: asserting the run is bit-identical to the recorded values..."
        COMMAND grep -qF "20 lines, 26916013 steps, 134782603 colour clocks"
                ${CMAKE_BINARY_DIR}/rulez68k.out
        COMMAND grep -qF "=== RESULT: ALL CHECKS PASSED ===" ${CMAKE_BINARY_DIR}/rulez68k.out
        COMMAND ${CMAKE_COMMAND} -E echo
                "R0365: 26,916,013 steps and 134,782,603 colour clocks - unchanged since R0425."
        DEPENDS am68k_timed_check ${CMAKE_BINARY_DIR}/rulez68k.bin
        COMMENT "R0362 timed-guest acceptance (host-side), with R0365's identity assertion")

    add_custom_target(execution68k
        COMMAND ${CMAKE_COMMAND} -E echo "R0359: executing the 68000 smoke program..."
        COMMAND $<TARGET_FILE:am68k_host_run> ${CMAKE_BINARY_DIR}/smoke68k.bin
                > ${CMAKE_BINARY_DIR}/smoke68k.out
        COMMAND ${CMAKE_COMMAND} -E compare_files
                ${EXEC_DIR}/golden_smoke.txt ${CMAKE_BINARY_DIR}/smoke68k.out
        COMMAND ${CMAKE_COMMAND} -E echo "R0359: executing the 68000 CPU test suite..."
        COMMAND $<TARGET_FILE:am68k_host_run> ${CMAKE_BINARY_DIR}/suite68k.bin
                > ${CMAKE_BINARY_DIR}/suite68k.out
        COMMAND ${CMAKE_COMMAND} -E compare_files
                ${EXEC_DIR}/golden_suite.txt ${CMAKE_BINARY_DIR}/suite68k.out
        COMMAND ${CMAKE_COMMAND} -E echo "R0359: both guests matched their golden output."
        DEPENDS am68k_host_run ${CMAKE_BINARY_DIR}/smoke68k.bin
                ${CMAKE_BINARY_DIR}/suite68k.bin
        COMMENT "R0359 first-68000-execution acceptance (host-side)")
else()
    message(STATUS
        "R0359: m68k cross toolchain not found - the execution68k target is "
        "not defined (set M68K_TOOLCHAIN_ROOT to enable it).")
endif()

# --- R0378: the group-0 frame instrument ------------------------------------
#
# Emits THIS CPU's own Address Error frame, case by case, for
# tools/vecquery_frame.py to compare word by word against the corpus.
# It reports and does not judge: every classification is made in the
# Python tool, where it can be read and argued with.
#
# Outside `verify` for the same permanent reason as am68k_vectors: the
# corpus is ~138 MB of third-party data that is deliberately not
# committed.
add_executable(am68k_frames
    tests/vectors/am68k_frames.c
    tests/vectors/vecmem.c)
target_include_directories(am68k_frames PRIVATE tests/vectors)
target_link_libraries(am68k_frames PRIVATE aminds_machine)
target_link_options(am68k_frames PRIVATE
    -Wl,--wrap=am_memory_read8
    -Wl,--wrap=am_memory_read16
    -Wl,--wrap=am_memory_read32
    -Wl,--wrap=am_memory_write8
    -Wl,--wrap=am_memory_write16
    -Wl,--wrap=am_memory_write32
    -Wl,--wrap=am_memory_storage_read16    # R0586: the prefetch queue peek class check, see vecmem.c
    -Wl,--wrap=am_memory_prefetch_read16   # R0457: the opcode read (ADR-0035), see vecmem.c
)

# --- R0369: MCL68, the integration instrument -------------------------------
#
# MicroCoreLabs' MCL68 opcode suite (Ted Fried, MIT) run as a real 68000
# program: 1,082 assertions over 58 opcode families, whose oracle is its
# author's reading of the Motorola manual cross-checked on Easy68K -
# INDEPENDENT of MAME, and so of the R0367 vectors' oracle.
#
# Unlike the vectors this one IS committed: 61,480 bytes, MIT, stable
# since 2020, so `verify` keeps running from a clean checkout with no
# network. See tests/mcl68/PROVENANCE.md.
#
# It links the six am_memory_* accessors through --wrap onto flat memory
# because the suite writes at $000F0100 to exercise absolute long
# addressing - outside this machine's 512 KB of chip RAM, which stops it
# after 181 instructions on the ratified map (R0367's F-V4 again).
add_executable(test_mcl68_suite
    tests/mcl68/mcl68_run.c
    tests/vectors/vecmem.c)
target_include_directories(test_mcl68_suite PRIVATE tests/mcl68 tests/vectors)
target_compile_definitions(test_mcl68_suite PRIVATE
    MCL68_IMAGE="${CMAKE_SOURCE_DIR}/tests/mcl68/Test_Suite.bin")
target_link_libraries(test_mcl68_suite PRIVATE aminds_machine)
target_link_options(test_mcl68_suite PRIVATE
    -Wl,--wrap=am_memory_read8
    -Wl,--wrap=am_memory_read16
    -Wl,--wrap=am_memory_read32
    -Wl,--wrap=am_memory_write8
    -Wl,--wrap=am_memory_write16
    -Wl,--wrap=am_memory_write32
    -Wl,--wrap=am_memory_storage_read16    # R0586: the prefetch queue peek class check, see vecmem.c
    -Wl,--wrap=am_memory_prefetch_read16   # R0457: the opcode read (ADR-0035), see vecmem.c
)

# --- R0367: the reference-vector track --------------------------------------
#
# Compares this CPU against SingleStepTests/m68000 - vectors generated
# from MAME's microcoded 68000 core. The project's first check against a
# SECOND IMPLEMENTATION rather than against the manual or itself.
#
# NOT part of `verify`, and it never will be: the corpus is ~138 MB of
# third-party data that is deliberately not committed (see
# tools/fetch_vectors.sh), so the mandatory gate must not depend on it.
#
# The runner links the six am_memory_* accessors through --wrap onto a
# flat 16 MiB array, because the vectors place code anywhere in the
# address space while this machine models an Amiga 500 - Gate 0 measured
# 6% agreement with the historical map in the way and 100% without it.
# Nothing in src/machine knows this harness exists (Manifest Sec 15.7).
add_executable(am68k_vectors
    tests/vectors/am68k_vectors.c
    tests/vectors/vecmem.c)
target_include_directories(am68k_vectors PRIVATE tests/vectors)
target_link_libraries(am68k_vectors PRIVATE aminds_machine)
target_link_options(am68k_vectors PRIVATE
    -Wl,--wrap=am_memory_read8
    -Wl,--wrap=am_memory_read16
    -Wl,--wrap=am_memory_read32
    -Wl,--wrap=am_memory_write8
    -Wl,--wrap=am_memory_write16
    -Wl,--wrap=am_memory_write32
    -Wl,--wrap=am_memory_storage_read16    # R0586: the prefetch queue peek class check, see vecmem.c
    -Wl,--wrap=am_memory_prefetch_read16   # R0457: the opcode read (ADR-0035), see vecmem.c
)

# --- Verification -----------------------------------------------------------
enable_testing()
add_test(NAME machine_skeleton COMMAND test_machine_skeleton)
add_test(NAME cpu_reset COMMAND test_cpu_reset)
add_test(NAME cpu_instruction_cycle COMMAND test_cpu_instruction_cycle)
add_test(NAME cpu_moveq COMMAND test_cpu_moveq)
add_test(NAME cpu_clr COMMAND test_cpu_clr)
add_test(NAME cpu_not COMMAND test_cpu_not)
add_test(NAME cpu_swap COMMAND test_cpu_swap)
add_test(NAME cpu_ext COMMAND test_cpu_ext)
add_test(NAME cpu_move COMMAND test_cpu_move)
add_test(NAME cpu_move_matrix COMMAND test_cpu_move_matrix)
add_test(NAME cpu_add COMMAND test_cpu_add)
add_test(NAME cpu_sub COMMAND test_cpu_sub)
add_test(NAME cpu_cmp COMMAND test_cpu_cmp)
add_test(NAME cpu_and COMMAND test_cpu_and)
add_test(NAME cpu_or COMMAND test_cpu_or)
add_test(NAME cpu_eor COMMAND test_cpu_eor)
add_test(NAME cpu_bra COMMAND test_cpu_bra)
add_test(NAME cpu_bcc COMMAND test_cpu_bcc)
add_test(NAME cpu_bsr_rts COMMAND test_cpu_bsr_rts)
add_test(NAME cpu_scc COMMAND test_cpu_scc)
add_test(NAME cpu_dbcc COMMAND test_cpu_dbcc)
add_test(NAME cpu_addq COMMAND test_cpu_addq)
add_test(NAME cpu_subq COMMAND test_cpu_subq)
add_test(NAME cpu_lea COMMAND test_cpu_lea)
add_test(NAME cpu_pea COMMAND test_cpu_pea)
add_test(NAME cpu_btst COMMAND test_cpu_btst)
add_test(NAME cpu_bchg COMMAND test_cpu_bchg)
add_test(NAME cpu_bclr COMMAND test_cpu_bclr)
add_test(NAME cpu_bset COMMAND test_cpu_bset)
add_test(NAME cpu_asl COMMAND test_cpu_asl)
add_test(NAME cpu_asr COMMAND test_cpu_asr)
add_test(NAME cpu_lsl COMMAND test_cpu_lsl)
add_test(NAME cpu_lsr COMMAND test_cpu_lsr)
add_test(NAME cpu_rol COMMAND test_cpu_rol)
add_test(NAME cpu_ror COMMAND test_cpu_ror)
add_test(NAME cpu_roxl COMMAND test_cpu_roxl)
add_test(NAME cpu_roxr COMMAND test_cpu_roxr)
add_test(NAME cpu_tst COMMAND test_cpu_tst)
add_test(NAME cpu_movea COMMAND test_cpu_movea)
add_test(NAME cpu_adda COMMAND test_cpu_adda)
add_test(NAME cpu_suba COMMAND test_cpu_suba)
add_test(NAME cpu_cmpa COMMAND test_cpu_cmpa)
add_test(NAME cpu_addi COMMAND test_cpu_addi)
add_test(NAME cpu_subi COMMAND test_cpu_subi)
add_test(NAME cpu_andi COMMAND test_cpu_andi)
add_test(NAME cpu_ori COMMAND test_cpu_ori)
add_test(NAME cpu_eori COMMAND test_cpu_eori)
add_test(NAME cpu_cmpi COMMAND test_cpu_cmpi)
add_test(NAME cpu_exception COMMAND test_cpu_exception)
add_test(NAME cpu_trap COMMAND test_cpu_trap)
add_test(NAME cpu_move_usp COMMAND test_cpu_move_usp)
add_test(NAME cpu_move_ccr COMMAND test_cpu_move_ccr)
add_test(NAME cpu_move_sr COMMAND test_cpu_move_sr)
add_test(NAME cpu_cmpm COMMAND test_cpu_cmpm)
add_test(NAME cpu_jmp_jsr COMMAND test_cpu_jmp_jsr)
add_test(NAME cpu_link_unlk COMMAND test_cpu_link_unlk)
add_test(NAME cpu_neg COMMAND test_cpu_neg)
add_test(NAME cpu_negx COMMAND test_cpu_negx)
add_test(NAME cpu_addx_subx COMMAND test_cpu_addx_subx)
add_test(NAME cpu_abcd_sbcd COMMAND test_cpu_abcd_sbcd)
add_test(NAME cpu_nbcd COMMAND test_cpu_nbcd)
add_test(NAME cpu_tas COMMAND test_cpu_tas)
add_test(NAME cpu_rtr COMMAND test_cpu_rtr)
add_test(NAME cpu_trapv COMMAND test_cpu_trapv)
add_test(NAME cpu_chk COMMAND test_cpu_chk)
add_test(NAME cpu_exg COMMAND test_cpu_exg)
add_test(NAME cpu_reset_stop COMMAND test_cpu_reset_stop)
add_test(NAME cpu_mulu_muls COMMAND test_cpu_mulu_muls)
add_test(NAME cpu_divu_divs COMMAND test_cpu_divu_divs)
add_test(NAME cpu_movem COMMAND test_cpu_movem)
add_test(NAME cpu_movem_write COMMAND test_cpu_movem_write)
add_test(NAME cpu_movem_long COMMAND test_cpu_movem_long)
add_test(NAME cpu_movep COMMAND test_cpu_movep)
add_test(NAME cpu_address_error COMMAND test_cpu_address_error)
add_test(NAME cpu_address_error_data COMMAND test_cpu_address_error_data)
add_test(NAME cpu_address_error_add_sub COMMAND test_cpu_address_error_add_sub)
add_test(NAME cpu_address_error_and_or COMMAND test_cpu_address_error_and_or)
add_test(NAME cpu_address_error_immediate COMMAND test_cpu_address_error_immediate)
add_test(NAME cpu_address_error_single_operand COMMAND test_cpu_address_error_single_operand)
add_test(NAME cpu_address_error_shift_rotate COMMAND test_cpu_address_error_shift_rotate)
add_test(NAME cpu_address_error_read_only COMMAND test_cpu_address_error_read_only)
add_test(NAME cpu_address_error_eor_addq_subq COMMAND test_cpu_address_error_eor_addq_subq)
add_test(NAME cpu_address_error_mul_div_chk COMMAND test_cpu_address_error_mul_div_chk)
add_test(NAME cpu_address_error_move_cmpi_tst COMMAND test_cpu_address_error_move_cmpi_tst)
add_test(NAME cpu_address_error_ccr_sr_extend COMMAND test_cpu_address_error_ccr_sr_extend)
add_test(NAME cpu_address_error_movem COMMAND test_cpu_address_error_movem)
add_test(NAME cpu_address_error_sp_relative COMMAND test_cpu_address_error_sp_relative)
add_test(NAME cpu_interrupt COMMAND test_cpu_interrupt)
add_test(NAME timing_master_clock COMMAND test_timing_master_clock)
add_test(NAME machine_timed_bus COMMAND test_machine_timed_bus)
add_test(NAME machine_boundary_poll COMMAND test_machine_boundary_poll)
add_test(NAME memory_map COMMAND test_memory_map)
add_test(NAME cia_core COMMAND test_cia_core)
add_test(NAME machine_cia COMMAND test_machine_cia)
add_test(NAME machine_interrupts COMMAND test_machine_interrupts)
add_test(NAME esync_access COMMAND test_esync_access)
add_test(NAME iack_esync COMMAND test_iack_esync)
add_test(NAME agnus_skeleton COMMAND test_agnus_skeleton)
add_test(NAME bitplane_dma COMMAND test_bitplane_dma)
add_test(NAME copper COMMAND test_copper)
add_test(NAME sprite_dma COMMAND test_sprite_dma)
add_test(NAME audio_dma COMMAND test_audio_dma)
add_test(NAME audio_quiescence COMMAND test_audio_quiescence)
add_test(NAME audio_output COMMAND test_audio_output)
add_test(NAME disk_dma COMMAND test_disk_dma)
add_test(NAME disk_fifo COMMAND test_disk_fifo)
add_test(NAME disk_sense COMMAND test_disk_sense)
add_test(NAME disk_drive COMMAND test_disk_drive)
add_test(NAME wordsync_track_read COMMAND test_wordsync_track_read)
add_test(NAME blitter COMMAND test_blitter)
add_test(NAME blitter_nasty_unit COMMAND test_blitter_nasty_unit)
add_test(NAME idle_claim COMMAND test_idle_claim)
add_test(NAME idle_claim_ref COMMAND test_idle_claim_ref)
add_test(NAME scroll_delayed_load COMMAND test_scroll_delayed_load)
add_test(NAME scroll_delayed_load_ref COMMAND test_scroll_delayed_load_ref)
add_test(NAME spooky_pictures COMMAND test_spooky_pictures)
add_test(NAME spooky_pictures_ref COMMAND test_spooky_pictures_ref)
add_test(NAME sprite_ctrl_line COMMAND test_sprite_ctrl_line)
add_test(NAME sprite_ctrl_line_ref COMMAND test_sprite_ctrl_line_ref)
add_test(NAME ipl_write_latency COMMAND test_ipl_write_latency)
add_test(NAME ipl_write_latency_ref COMMAND test_ipl_write_latency_ref)
add_test(NAME ipl_write_latency_diff COMMAND bash ${R0563_TESTS}/run_ipl_diff.sh $<TARGET_FILE:test_ipl_write_latency> $<TARGET_FILE:test_ipl_write_latency_ref>)
add_test(NAME ipl_write_latency_text COMMAND bash ${R0563_TESTS}/check_ipl_text.sh)
# R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED 2026-11-21; spec_delta 3.2): T-EQUIV, both builds' equiv mode.
add_test(NAME ipl_write_latency_equiv COMMAND bash ${R0563_TESTS}/run_ipl_equiv.sh $<TARGET_FILE:test_ipl_write_latency> $<TARGET_FILE:test_ipl_write_latency_ref>)
# R0565 (spec sections A-G, J item 7, I item 8)
foreach(r0565_t a_wordsync b_cia_output c_chip_repeat d_hires_d8 f_trace g_vposw)
    add_test(NAME games_${r0565_t} COMMAND test_games_${r0565_t})
    add_test(NAME games_${r0565_t}_ref COMMAND test_games_${r0565_t}_ref)
endforeach()
add_test(NAME games_e_ae_pc COMMAND test_games_e_ae_pc ${R0565_TESTS}/e_premise_base.txt)
add_test(NAME games_e_ae_pc_ref COMMAND test_games_e_ae_pc_ref ${R0565_TESTS}/e_premise_base.txt)
add_test(NAME games_twins COMMAND bash ${R0565_TESTS}/check_r0565_twins.sh)
add_test(NAME games_d_addendum_equiv COMMAND bash ${R0565_TESTS}/check_d_addendum_equiv.sh)   # R0565 Gate 4, ADR-0026 A3 addendum D-A3.1 (A3.2)
add_test(NAME games_refguard COMMAND bash ${R0565_TESTS}/check_reference_correction_r0565.sh)
# R0580 (ADR-0037 A3, ADR-0038 A1, ADR-0054 A2; specs/right_edge.txt section 7)
add_test(NAME right_edge_win COMMAND test_right_edge)
add_test(NAME right_edge_win_ref COMMAND test_right_edge_ref)
add_test(NAME right_edge_win_cores COMMAND test_right_edge_cores)
add_test(NAME right_edge_win_b30 COMMAND test_right_edge_b30)
add_test(NAME right_edge_win_ref_b30 COMMAND test_right_edge_ref_b30)
add_test(NAME right_edge_win_b36 COMMAND test_right_edge_b36)
add_test(NAME right_edge_win_ref_b36 COMMAND test_right_edge_ref_b36)
add_test(NAME right_edge_quiet_b15 COMMAND test_right_edge_quiet_b15)
add_test(NAME right_edge_quiet_ref_b15 COMMAND test_right_edge_quiet_ref_b15)
add_test(NAME right_edge_quiet_b30 COMMAND test_right_edge_quiet_b30)
add_test(NAME right_edge_quiet_ref_b30 COMMAND test_right_edge_quiet_ref_b30)
add_test(NAME right_edge_quiet_b36 COMMAND test_right_edge_quiet_b36)
add_test(NAME right_edge_quiet_ref_b36 COMMAND test_right_edge_quiet_ref_b36)
add_test(NAME right_edge_step_b15 COMMAND test_right_edge_step_b15)
add_test(NAME right_edge_step_b30 COMMAND test_right_edge_step_b30)
add_test(NAME right_edge_step_b36 COMMAND test_right_edge_step_b36)
add_test(NAME right_edge_replay_b15 COMMAND test_right_edge_replay_b15)
add_test(NAME right_edge_replay_b30 COMMAND test_right_edge_replay_b30)
add_test(NAME right_edge_replay_b36 COMMAND test_right_edge_replay_b36)
add_test(NAME right_edge_layout COMMAND test_right_edge_layout)
add_test(NAME right_edge_layout_cores COMMAND test_right_edge_layout_cores)
add_test(NAME right_edge_layout_ref COMMAND test_right_edge_layout_ref)
add_test(NAME right_edge_diff COMMAND bash ${R0580_TESTS}/run_right_edge_diff.sh $<TARGET_FILE:test_right_edge> $<TARGET_FILE:test_right_edge_ref>)
add_test(NAME right_edge_text COMMAND bash ${R0580_TESTS}/check_right_edge_text.sh)
add_test(NAME right_edge_refguard COMMAND bash ${R0580_TESTS}/check_reference_correction_r0580.sh)
# T-COUPLE (spec 7.7, 1.5 (c); written at Gate 3 after the merge of main holding R0579): R0579's blanking start against the picture's end, and RM38
add_test(NAME right_edge_couple COMMAND bash ${R0580_TESTS}/check_picture_end_coupling.sh)
add_test(NAME right_edge_couple_selftest COMMAND bash ${R0580_TESTS}/check_picture_end_coupling.sh --selftest)
# R0584 (spec sections A-C, F items 5-6, I item 4)
foreach(r0584_t a_motor b_cia)
    add_test(NAME camp_${r0584_t} COMMAND test_camp_${r0584_t})
    add_test(NAME camp_${r0584_t}_ref COMMAND test_camp_${r0584_t}_ref)
endforeach()
add_test(NAME camp_a_motor_xd COMMAND test_camp_a_motor_xd)
add_test(NAME camp_c_pad2 COMMAND test_camp_c_pad2)
add_test(NAME camp_c_pad2_ref COMMAND test_camp_c_pad2_ref)
add_test(NAME camp_c_off_ref COMMAND test_camp_c_off_ref)
add_test(NAME camp_c_diff COMMAND bash ${R0584_TESTS}/run_camp_c_diff.sh $<TARGET_FILE:test_camp_c_pad2> $<TARGET_FILE:test_camp_c_pad2_ref>)
add_test(NAME camp_twins COMMAND bash ${R0584_TESTS}/check_r0584_twins.sh)
add_test(NAME camp_off_identity COMMAND bash ${R0584_TESTS}/check_r0584_off_identity.sh)
add_test(NAME camp_refguard COMMAND bash ${R0584_TESTS}/check_reference_correction_r0584.sh)
# R0585 (spec section 11)
add_test(NAME copper_skip_halt COMMAND test_copper_skip_halt)
add_test(NAME copper_skip_halt_ref COMMAND test_copper_skip_halt_ref)
add_test(NAME skip_halt_twins COMMAND bash ${R0585_TESTS}/check_r0585_twins.sh)
add_test(NAME skip_halt_refguard COMMAND bash ${R0585_TESTS}/check_reference_correction_r0585.sh)
# R0587 (ADR-0049 Amendment A1, RATIFIED by Francesco 2026-12-13, "a: ratifico (Recommended)"; releases/R0587_ARM_Boost/specs/spec.md revision 3, section 4): ONE configuration line, arm_boost=1 in the shipped
# config.txt - no source file, no machine code, no golden. T-AB1 the line, its comment and its fourteen mutants, T-AB2 the twenty-sixth layer of the declared-text chain, T-AB4 the reader flag --expect-boost.
set(R0587_TESTS ${CMAKE_SOURCE_DIR}/releases/R0587_ARM_Boost/tests/host)
add_test(NAME r0587_config COMMAND bash ${R0587_TESTS}/check_config_r0587.sh)
add_test(NAME r0587_config_selftest COMMAND bash ${R0587_TESTS}/check_config_r0587.sh --selftest)
add_test(NAME r0587_layer COMMAND bash ${R0587_TESTS}/check_layer_r0587.sh)
add_test(NAME r0587_expect_boost_selftest COMMAND python3 -I -B ${R0587_TESTS}/check_expect_boost_r0587.py --selftest)
# R0589 (ADR-0095, RATIFIED by Francesco 2026-12-14, "a: ratifico (Recommended)"; releases/R0589_Unpaced_Capacity/specs/unpaced_capacity.md revision 2, section 3): the unpaced image - an
# instrument, never shipped. AT-1/AT-2 (source)/AT-6/AT-9 the structure (U1-U10) and its mutants; AT-2's ELF rule on fixtures; AT-4 the delivery guard; AT-5 the K reader, its injector, its mutants.
set(R0589_HOST ${CMAKE_SOURCE_DIR}/releases/R0589_Unpaced_Capacity/tests/host)
set(R0589_TARGET ${CMAKE_SOURCE_DIR}/releases/R0589_Unpaced_Capacity/tests/target)
add_test(NAME r0589_structure COMMAND python3 -I -B ${R0589_HOST}/check_r0589_structure.py)
add_test(NAME r0589_structure_selftest COMMAND python3 -I -B ${R0589_HOST}/check_r0589_structure.py --selftest)
add_test(NAME r0589_elf_selftest COMMAND python3 -I -B ${R0589_HOST}/check_elf_r0589.py --selftest)
add_test(NAME r0589_reader_selftest COMMAND python3 -I -B ${R0589_TARGET}/read_k_unpaced_r0589.py --selftest)
add_test(NAME r0589_reader_inject COMMAND python3 -I -B ${R0589_TARGET}/inject_k_r0589.py)
add_test(NAME r0589_reader_mutants COMMAND python3 -I -B ${R0589_TARGET}/mutate_k_reader_r0589.py)
add_test(NAME r0589_guard_selftest COMMAND bash ${R0589_TARGET}/check_not_shipped_r0589.sh --selftest)
# R0590 (the final acceptance sitting; ADR-0084 Amendment A-5, RATIFIED 2026-12-15; docs/gate1/f_reader_spec.txt, Gate 2 notes): AT-1..AT-4 the F reader (selftest, every case on the
# committed capture, its mutants), AT-5 the twin prefix, AT-7 the H reader, AT-8/AT-11 the K rows and the reading script, AT-12 the merges. AT-6/AT-9/AT-10 run on the built images at Gate 3.
set(R0590_HOST ${CMAKE_SOURCE_DIR}/releases/R0590_State_of_the_Art_Acceptance/tests/host)
set(R0590_TARGET ${CMAKE_SOURCE_DIR}/releases/R0590_State_of_the_Art_Acceptance/tests/target)
add_test(NAME r0590_f_reader_selftest COMMAND python3 -I -B ${R0590_TARGET}/read_f_sota_r0590.py --selftest)
add_test(NAME r0590_h_reader_selftest COMMAND python3 -I -B ${R0590_TARGET}/read_h_sota_r0590.py --selftest)
add_test(NAME r0590_sitting_inject COMMAND bash ${R0590_TARGET}/inject_sitting_r0590.sh)
add_test(NAME r0590_f_mutants COMMAND python3 -I -B ${R0590_TARGET}/mutate_f_reader_r0590.py)
add_test(NAME r0590_merges COMMAND bash ${R0590_HOST}/check_merges_r0590.sh)
# R0586 (spec section 8)
add_test(NAME prefetch_queue COMMAND test_prefetch_queue)
add_test(NAME prefetch_queue_ref COMMAND test_prefetch_queue_ref)
add_test(NAME pq_sweep COMMAND test_pq_sweep)
add_test(NAME pq_sweep_ref COMMAND test_pq_sweep_ref)
add_test(NAME prefetch_queue_twins COMMAND bash ${R0586_TESTS}/check_r0586_twins.sh)
add_test(NAME prefetch_queue_refguard COMMAND bash ${R0586_TESTS}/check_reference_correction_r0586.sh)
add_test(NAME prefetch_queue_busdisc COMMAND bash ${R0586_TESTS}/check_bus_discipline_r0586.sh ${CMAKE_SOURCE_DIR})
# R0591 (spec section 4)
add_test(NAME custom_mirror COMMAND test_custom_mirror)
add_test(NAME custom_mirror_ref COMMAND test_custom_mirror_ref)
add_test(NAME custom_mirror_twins COMMAND bash ${R0591_TESTS}/check_r0591_twins.sh)
add_test(NAME custom_mirror_refguard COMMAND bash ${R0591_TESTS}/check_reference_correction_r0591.sh)
add_test(NAME r0592_no_rom_tool COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0592_Kickstart_From_SD/tests/host/check_no_rom_tool_r0592.sh)
add_test(NAME r0592_logo COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0592_Kickstart_From_SD/tests/host/check_logo_r0592.sh)
# DISABLED, run by name at Gate 3 (it builds two trees, as R0578's does)
add_test(NAME camp_exporter_identity COMMAND bash ${R0584_TESTS}/exporter_identity_r0584.sh)
set_tests_properties(camp_exporter_identity PROPERTIES DISABLED TRUE)
# the sitting S1's readers (spec section 9; tests/target): both selftests, every foreseen failure injected into both (they agree to the digit),
# and the readers' own mutants - R0579's registration, re-used
set(R0580_TARGET ${CMAKE_SOURCE_DIR}/releases/R0580_Right_Edge/tests/target)
add_test(NAME right_edge_reader_selftest COMMAND python3 -I -B ${R0580_TARGET}/read_s1_r0580.py --selftest)
add_test(NAME right_edge_reader_b_selftest COMMAND python3 -I -B ${R0580_TARGET}/read_s1b_r0580.py --selftest)
add_test(NAME right_edge_reader_injections COMMAND python3 -I -B ${R0580_TARGET}/inject_s1_r0580.py --quiet)
add_test(NAME right_edge_reader_mutants COMMAND bash ${R0580_TARGET}/mutate_read_s1_r0580.sh)
# R0567 (ADR-0089, RATIFIED by Francesco 2026-11-23, "a: ratifico (D1 a) (Recommended)"; releases/R0567_USB_Board_Probe/specs/usb_probe.md 11, 12):
# the USB board probe's host tests - T-ENC (the units' own encoders), T-SEQ (the sequence against the scripted, non-coherent fake controller, its
# golden transcripts pinned), T-MBOX (the real am_fb_rpi4_probe_property through R0550's harness), T-MMU (the probe image's tables), T-READ (the
# sitting's reader), T-REF (the refusals, configure only: the cross toolchain and the ROM read in place) and T-STRUCT. The identity proof (it builds
# images) and the mutants are registered DISABLED and run by name, as R0566's identity and R0564's mutants are.
set(R0567_TESTS ${CMAKE_SOURCE_DIR}/releases/R0567_USB_Board_Probe/tests/host)
add_executable(test_usbp_encode ${R0567_TESTS}/test_usbp_encode.c src/hal/rpi4/pcie_rpi4.c ${R0567_TESTS}/fake_xhc.c)
target_compile_definitions(test_usbp_encode PRIVATE USBP_HOST_FAKE=1)
target_include_directories(test_usbp_encode PRIVATE src/hal/rpi4 ${R0567_TESTS})
add_executable(test_usbp_seq ${R0567_TESTS}/test_usbp_seq.c src/hal/rpi4/usb_probe.c src/hal/rpi4/pcie_rpi4.c ${R0567_TESTS}/fake_xhc.c)
target_compile_definitions(test_usbp_seq PRIVATE USBP_HOST_FAKE=1)
target_include_directories(test_usbp_seq PRIVATE src/hal/rpi4 ${R0567_TESTS})
add_test(NAME r0567_enc COMMAND test_usbp_encode)
add_test(NAME r0567_seq COMMAND bash ${R0567_TESTS}/run_usbp_seq.sh $<TARGET_FILE:test_usbp_seq>)
set_tests_properties(r0567_seq PROPERTIES TIMEOUT 60)
add_test(NAME r0567_mbox COMMAND bash ${R0567_TESTS}/run_usbp_mbox.sh)
add_test(NAME r0567_mmu COMMAND bash ${R0567_TESTS}/run_usbp_mmu.sh)
add_test(NAME r0567_read COMMAND python3 -I -B ${R0567_TESTS}/../target/read_s1.py --selftest)
add_test(NAME r0567_refusals COMMAND bash ${R0567_TESTS}/check_usbp_refusals.sh)
add_test(NAME r0567_structure COMMAND bash ${R0567_TESTS}/check_usbp_structure.sh)
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0567_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
add_test(NAME r0567_mutants COMMAND bash ${R0567_TESTS}/mutate_usbp.sh)
set_tests_properties(r0567_mutants PROPERTIES DISABLED TRUE)
# R0568 (ADR-0090 with Amendment A1, RATIFIED by Francesco 2026-11-23 and 2026-11-24, "a: ratifico (Recommended)"; releases/R0568_USB_Enumeration/
# specs/usb_host.md revision 5, 11, 12): the USB host's host tests - T-ENC-U and T-INTV (the encoders and the Interval against hand-derived literals),
# T-ENUM (the four worker units against the non-coherent fake xHCI, its hub and devices, every scenario against its pinned golden), T-CELLS (the cells,
# the log ring, the drain's bounds, the seqlock), T-BOOT (core 0's boot and status-line disable against R0567's fake, by inclusion), T-MMU-U, T-READ2
# (the sitting's reader), T-REF2 (configure only), T-STRUCT-U and T-WORKER (tests/check_usb_worker.sh: its self-test on the fixture always, the ELF
# rules when USBH_ELF names an image). The identity proof (it builds images) and the mutants are registered DISABLED and run by name (R0567's form).
set(R0568_TESTS ${CMAKE_SOURCE_DIR}/releases/R0568_USB_Enumeration/tests/host)
set(R0568_UNITS src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c)
set(R0568_FAKE ${R0568_TESTS}/fake_xhc_u.c ${R0568_TESTS}/fake_hub_u.c ${R0568_TESTS}/fake_dev_u.c)
foreach(r0568_t encode interval enum)
    add_executable(test_usbh_${r0568_t} ${R0568_TESTS}/test_usbh_${r0568_t}.c ${R0568_FAKE} ${R0568_UNITS})
    target_compile_definitions(test_usbh_${r0568_t} PRIVATE USBH_HOST_FAKE=1)
    target_include_directories(test_usbh_${r0568_t} PRIVATE src/hal/rpi4 ${R0568_TESTS})
endforeach()
add_executable(test_usbh_cells ${R0568_TESTS}/test_usbh_cells.c src/hal/rpi4/pcie_rpi4.c ${R0568_UNITS})
target_compile_definitions(test_usbh_cells PRIVATE USBH_HOST_FAKE=1 USBP_HOST_FAKE=1)
target_include_directories(test_usbh_cells PRIVATE src/hal/rpi4 ${R0568_TESTS})
add_executable(test_usb0_boot ${R0568_TESTS}/test_usb0_boot.c src/hal/rpi4/pcie_rpi4.c)
target_compile_definitions(test_usb0_boot PRIVATE USBH_HOST_FAKE=1 USBP_HOST_FAKE=1)
target_compile_options(test_usb0_boot PRIVATE -Wno-unused-function)
target_include_directories(test_usb0_boot PRIVATE src/hal/rpi4 ${R0568_TESTS} ${R0567_TESTS})
add_test(NAME r0568_enc COMMAND test_usbh_encode)
add_test(NAME r0568_intv COMMAND test_usbh_interval)
add_test(NAME r0568_enum COMMAND bash ${R0568_TESTS}/run_usbh_golden.sh $<TARGET_FILE:test_usbh_enum> ${R0568_TESTS}/golden)
set_tests_properties(r0568_enum PROPERTIES TIMEOUT 600)
add_test(NAME r0568_cells COMMAND test_usbh_cells)
add_test(NAME r0568_boot COMMAND bash ${R0568_TESTS}/run_usbh_golden.sh $<TARGET_FILE:test_usb0_boot> ${R0568_TESTS}/golden_boot)
add_test(NAME r0568_mmu COMMAND bash ${R0568_TESTS}/run_usbh_mmu.sh)
add_test(NAME r0568_read COMMAND python3 -I -B ${R0568_TESTS}/../target/read_s2.py --selftest)
add_test(NAME r0568_refusals COMMAND bash ${R0568_TESTS}/check_usbh_refusals.sh)
add_test(NAME r0568_structure COMMAND bash ${R0568_TESTS}/check_usbh_structure.sh)
add_test(NAME r0568_usb_worker COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_usb_worker.sh)
add_test(NAME r0568_usb_worker_selftest COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_usb_worker.sh --selftest)
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0568_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
add_test(NAME r0568_mutants COMMAND bash ${R0568_TESTS}/mutate_usbh.sh)
set_tests_properties(r0568_mutants PROPERTIES DISABLED TRUE)
add_test(NAME denise_sprq COMMAND test_denise_sprq)
add_test(NAME blitter_line_usec COMMAND test_blitter_line_usec)
add_test(NAME copper_skip_instant COMMAND test_copper_skip_instant)
add_test(NAME refexport COMMAND test_refexport)
add_test(NAME line_loop COMMAND test_line_loop)
add_test(NAME denise_process COMMAND test_denise_process)
add_test(NAME paula_output COMMAND test_paula_output)
add_test(NAME hal_boundary COMMAND test_hal_boundary)
add_test(NAME input_port COMMAND test_input_port)
add_test(NAME input_halves COMMAND test_input_halves)
add_test(NAME disk_io COMMAND test_disk_io)
add_test(NAME disk_io_diff COMMAND test_disk_io_diff)
add_test(NAME swap_unit COMMAND test_swap_unit)
add_test(NAME swap_crossing COMMAND test_swap_crossing)
add_test(NAME swap_seq COMMAND test_swap_seq)
add_test(NAME swap_diff COMMAND test_swap_diff)
add_test(NAME denise_unit COMMAND test_denise_unit)
add_test(NAME denise_record_machine COMMAND test_denise_record_machine)
add_test(NAME denise_reentry COMMAND bash ${R0526_TESTS}/run_reentry.sh $<TARGET_FILE:r0526_reentry>)
add_test(NAME paula_flag COMMAND test_paula_flag)
add_test(NAME paula_reset_storm COMMAND test_paula_reset_storm)
add_test(NAME present_unit COMMAND test_present_unit)
add_test(NAME window_copy COMMAND test_window_copy)
add_test(NAME freestanding_memcpy COMMAND bash ${R0532_TESTS}/run_memcpy.sh ${CMAKE_SOURCE_DIR}/src/hal/rpi4/freestanding.c ${CMAKE_BINARY_DIR}/r0532_memcpy host ubsan)
add_test(NAME irq_level COMMAND test_irq_level)
add_test(NAME irq_level_ref COMMAND test_irq_level_ref)
add_test(NAME irq_chain COMMAND test_irq_chain)
add_test(NAME irq_chain_ref COMMAND test_irq_chain_ref)
add_test(NAME irq_copper COMMAND test_irq_copper)
add_test(NAME irq_copper_ref COMMAND test_irq_copper_ref)
add_test(NAME lost_pred COMMAND test_lost_pred)
add_test(NAME lost_pred_ref COMMAND test_lost_pred_ref)
add_test(NAME lost_run COMMAND test_lost_run)
add_test(NAME lost_run_ref COMMAND test_lost_run_ref)
add_test(NAME refexport_m2 COMMAND test_refexport_m2)
add_test(NAME refexport_m2_head COMMAND test_refexport_m2_head)
add_test(NAME complete_hash COMMAND test_complete_hash)
add_test(NAME exporter_record COMMAND test_exporter_record)
add_test(NAME board_hash COMMAND test_board_hash)
add_test(NAME board_method COMMAND test_board_method)
add_test(NAME oracle_frames COMMAND test_oracle_frames)
add_test(NAME oracle_audio COMMAND test_oracle_audio)
add_test(NAME oracle_progress COMMAND test_oracle_progress)
add_test(NAME audio_output_filter COMMAND test_audio_output_filter)
add_test(NAME blitter_line_kickstart COMMAND test_blitter_line_kickstart)
add_test(NAME display_sink COMMAND test_display_sink)
add_test(NAME audio_sink COMMAND test_audio_sink)
add_test(NAME collision_lut COMMAND test_collision_lut)
add_test(NAME denise_hoists COMMAND test_denise_hoists)
add_test(NAME denise_serializer_step COMMAND test_denise_serializer_step)
add_test(NAME colour_lut COMMAND test_colour_lut)
add_test(NAME interlace_presentation COMMAND test_interlace_presentation)
add_test(NAME pwm_dma_chain COMMAND test_pwm_dma_chain)
add_test(NAME audio_rs_window COMMAND test_audio_rs_window)
add_test(NAME audio_status_window COMMAND test_audio_status_window)
add_test(NAME pmu_arithmetic COMMAND test_pmu_arithmetic)
add_test(NAME substrate_probe_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_substrate_probe.sh)
add_test(NAME substrate_probe_unit COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0534_Substrate_Probe/tests/host/run_unit_tests.sh)
add_test(NAME smp_release_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_smp_release.sh)
add_test(NAME smp_release_unit COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0535_Secondary_Release/tests/host/run_unit_tests.sh)
add_test(NAME smp_barrier_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_smp_barrier.sh)
add_test(NAME smp_barrier_unit COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0536_Barrier_Instrument/tests/host/run_unit_tests.sh)
# R0539 (R-SMP-FLIP; ADR-0078 D8, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the flip's structural check F1-F10, its host unit test
# F-U1..F-U6, and the OFF-identity-by-hash script. The identity script builds the four OFF images from two trees with the Arm toolchain and
# reads the Kickstart ROM in place (a missing ROM fails it, it does not skip), so it is registered but DISABLED here: it is run by name
# (releases/R0539_SMP_Flip/tests/host/offbuild_identity.sh check) and is not part of `verify`, as R0535-R0537's identity scripts are not.
add_test(NAME flip_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_smp_flip.sh)
add_test(NAME flip_unit COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0539_SMP_Flip/tests/host/run_unit_tests.sh)
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: flip_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
# R0540 (ADR-0079 D7, RATIFIED by Francesco 2026-10-11, "A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti i gruppi, 256; Manifest: (a)."; A-Q1 (xvi)):
# the Reference recipe's structural check RB1-RB12 (its RB4 and RB9 run the recipe's --identity-only stage: git archive and patch, no ROM, no
# toolchain) and the self-test of the baseline sitting's rule script. The six images are built by name
# (releases/R0540_Cores_Allocation/tests/target/build_reference_images.sh <F-commit>) and are not part of `verify`.
add_test(NAME reference_recipe_check COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0540_Cores_Allocation/tests/host/check_reference_recipe.sh)
add_test(NAME reference_sitting_rule COMMAND python3 -I -B ${CMAKE_SOURCE_DIR}/releases/R0540_Cores_Allocation/tests/host/reference_sitting_rule.py --selftest)
# R0541 (ADR-0080, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; specs/denise_core1_host.md section 9):
# Denise's replay on core 1, host half. The tests live in the release's own directory and reuse R0528's synth_rom.h by include path.
# T-FA is written first and run first (SPEC 3.1). The board-image identity scripts (offbuild_identity.sh, elprof_deletion_identity.sh)
# build with the Arm toolchain and read the Kickstart ROM in place: registered but DISABLED, run by name, not in `verify` (as R0535-R0539).
set(R0541_TESTS ${CMAKE_SOURCE_DIR}/releases/R0541_Denise_Core1/tests/host)
# the host cores schedule (tools/refexport/rx_cores.c: the pthread worker, the clocks, the replay wraps, the watchdog): every executable
# that links it carries the link-time wraps of the replay (C-D; CS10), and only those executables do
set(R0541_WRAP "-Wl,--wrap=am_denise_replay,--wrap=am_denise_process_reset_only")
find_package(Threads REQUIRED)
function(r0541_rx_test name src lib flags)
    add_executable(${name} ${src} ${CMAKE_SOURCE_DIR}/tools/refexport/rx_cores.c)
    target_include_directories(${name} PRIVATE ${R0528_TESTS} ${R0541_TESTS} ${CMAKE_SOURCE_DIR}/tools/refexport)
    target_link_libraries(${name} PRIVATE ${lib} Threads::Threads)
    target_link_options(${name} PRIVATE ${R0541_WRAP})
    target_compile_definitions(${name} PRIVATE "R0541_LIB_FLAGS=\"${flags}\"")
endfunction()
r0541_rx_test(test_cores_fa ${R0541_TESTS}/test_cores_fa.c aminds_machine_cores "${R0541_FLAGS_cores}")
add_test(NAME cores_fa COMMAND test_cores_fa)
add_executable(test_cores_layout ${R0541_TESTS}/test_cores_layout.c)
target_include_directories(test_cores_layout PRIVATE ${R0528_TESTS} ${R0541_TESTS})
target_link_libraries(test_cores_layout PRIVATE aminds_machine_cores)
target_compile_definitions(test_cores_layout PRIVATE "R0541_LIB_FLAGS=\"${R0541_FLAGS_cores}\"" "R0541_SRC=\"${CMAKE_SOURCE_DIR}\"")
add_test(NAME cores_layout COMMAND test_cores_layout)
add_test(NAME cores_off_preprocessed_identity COMMAND bash ${R0541_TESTS}/off_preprocessed_identity.sh)
add_executable(test_cores_queue ${R0541_TESTS}/test_cores_queue.c)
target_include_directories(test_cores_queue PRIVATE ${R0528_TESTS} ${R0541_TESTS})
target_link_libraries(test_cores_queue PRIVATE aminds_machine_cores)
target_compile_definitions(test_cores_queue PRIVATE "R0541_LIB_FLAGS=\"${R0541_FLAGS_cores}\"")
add_test(NAME cores_queue COMMAND test_cores_queue)
r0541_rx_test(test_cores_queue_check ${R0541_TESTS}/test_cores_queue_check.c aminds_machine_cores_check "${R0541_FLAGS_cores_check}")
add_test(NAME cores_queue_check COMMAND test_cores_queue_check)
add_executable(test_cores_merge ${R0541_TESTS}/test_cores_merge.c)
target_include_directories(test_cores_merge PRIVATE ${R0528_TESTS} ${R0541_TESTS})
target_link_libraries(test_cores_merge PRIVATE aminds_machine_cores)
target_compile_definitions(test_cores_merge PRIVATE "R0541_LIB_FLAGS=\"${R0541_FLAGS_cores}\"")
add_test(NAME cores_merge COMMAND test_cores_merge)
r0541_rx_test(test_cores_reset ${R0541_TESTS}/test_cores_reset.c aminds_machine_cores "${R0541_FLAGS_cores}")
target_link_options(test_cores_reset PRIVATE "-Wl,--wrap=am_timing_reset")   # T-RESET (a)'s probe inside machine_reset, after the drain
add_test(NAME cores_reset COMMAND test_cores_reset)
r0541_rx_test(test_cores_stall ${R0541_TESTS}/test_cores_stall.c aminds_machine_cores_check "${R0541_FLAGS_cores_check}")
add_test(NAME cores_stall COMMAND test_cores_stall)
r0541_rx_test(test_cores_teardown ${R0541_TESTS}/test_cores_teardown.c aminds_machine_cores "${R0541_FLAGS_cores}")
add_test(NAME cores_teardown COMMAND test_cores_teardown)
add_executable(test_cores_mark ${R0541_TESTS}/test_cores_mark.c)
target_include_directories(test_cores_mark PRIVATE ${R0528_TESTS} ${R0541_TESTS})
target_link_libraries(test_cores_mark PRIVATE aminds_machine_cores)
target_link_options(test_cores_mark PRIVATE "-Wl,--wrap=am_denise_ring_mark")   # T-MARK's probe at the log's append
target_compile_definitions(test_cores_mark PRIVATE "R0541_LIB_FLAGS=\"${R0541_FLAGS_cores}\"")
add_test(NAME cores_mark COMMAND test_cores_mark)
r0541_rx_test(test_cores_sinks ${R0541_TESTS}/test_cores_sinks.c aminds_machine_cores "${R0541_FLAGS_cores}")
add_test(NAME cores_sinks COMMAND test_cores_sinks)
r0541_rx_test(test_cores_switch ${R0541_TESTS}/test_cores_switch.c aminds_machine_cores_switch "${R0541_FLAGS_cores_switch}")
add_test(NAME cores_switch COMMAND test_cores_switch)
r0541_rx_test(test_cores_live ${R0541_TESTS}/test_cores_live.c aminds_machine_cores_check "${R0541_FLAGS_cores_check}")
add_test(NAME cores_live COMMAND test_cores_live full)
r0541_rx_test(test_cores_live_outline ${R0541_TESTS}/test_cores_live.c aminds_machine_cores_check_outline "${R0541_FLAGS_cores_check_outline}")
add_test(NAME cores_live_outline COMMAND test_cores_live_outline quick)
r0541_rx_test(test_cores_live_plain ${R0541_TESTS}/test_cores_live.c aminds_machine_cores "${R0541_FLAGS_cores}")
add_test(NAME cores_live_plain COMMAND test_cores_live_plain quick)
r0541_rx_test(test_cores_live_tsan ${R0541_TESTS}/test_cores_live.c aminds_machine_cores_tsan "${R0541_FLAGS_cores_tsan}")
target_compile_options(test_cores_live_tsan PRIVATE -fsanitize=thread -g)
target_link_options(test_cores_live_tsan PRIVATE -fsanitize=thread)
add_test(NAME cores_live_tsan COMMAND test_cores_live_tsan quick)
set_tests_properties(cores_live_tsan PROPERTIES ENVIRONMENT "TSAN_OPTIONS=halt_on_error=1:exitcode=66:suppressions=${R0541_TESTS}/tsan.supp")
# R0541 (ADR-0080 D14 (1)-(2); SPEC 2.6): the exporter's cores mode - refexport.c and refexport_main.c with RX_NEW_MACHINE and RX_CORES,
# linked to the un-instrumented aminds_machine_cores (no AM_CORES_SWITCH, no AM_CORES_CHECK: the shipped configuration's code) and to
# rx_cores.c with the replay wraps; the existing refexport_new target is unchanged
add_library(refexport_core_cores STATIC tools/refexport/refexport.c src/hal/am_input_record.c tools/refexport/rx_cores.c)
target_include_directories(refexport_core_cores PUBLIC tools/refexport)
target_link_libraries(refexport_core_cores PUBLIC aminds_machine_cores Threads::Threads)
target_compile_definitions(refexport_core_cores PRIVATE RX_NEW_MACHINE=1 RX_CORES=1 "R0541_LIB_FLAGS=\"${R0541_FLAGS_cores}\"")
add_executable(refexport_cores tools/refexport/refexport_main.c)
target_compile_definitions(refexport_cores PRIVATE RX_CORES=1)
target_link_libraries(refexport_cores PRIVATE refexport_core_cores)
target_link_options(refexport_cores PRIVATE ${R0541_WRAP})
target_include_directories(refexport_cores PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
add_dependencies(refexport_cores aminds_build_identity)
# R0541 (SPEC 8.1, 4, 5, 6 (c)): the structural check CS1-CS10 and its selftest, the mutation runner (25 mutants, a scratch copy of the
# tree in ${TMPDIR:-/tmp}/r0541_mutate), the Oracle runs (ROM and diskettes: registered DISABLED, not in verify, as diff_titles.sh was not)
# and the ON-suite sitting (a second build tree: DISABLED, not in verify)
add_test(NAME cores_structure_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_structure.sh)
add_test(NAME cores_structure_selftest COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_structure.sh --selftest)
add_test(NAME cores_mutants COMMAND bash ${R0541_TESTS}/mutate_cores.sh)
add_test(NAME cores_oracle COMMAND bash ${R0541_TESTS}/oracle_cores.sh ${CMAKE_BINARY_DIR} ${CMAKE_BINARY_DIR}/r0541_oracle)
add_test(NAME cores_suite_on COMMAND bash ${R0541_TESTS}/run_suite_cores_on.sh ${CMAKE_BINARY_DIR}-r0541-cores-on)
set_tests_properties(cores_oracle cores_suite_on PROPERTIES DISABLED TRUE)
add_executable(test_cores_wake_lat ${R0541_TESTS}/test_cores_wake_lat.c)
target_link_libraries(test_cores_wake_lat PRIVATE Threads::Threads)
add_test(NAME cores_wake_lat COMMAND test_cores_wake_lat)
# T-LIVE-5 and T-TEARDOWN (c) under ThreadSanitizer: the cores library (AM_CORES, the -D set of aminds_machine_cores) compiled with
# -fsanitize=thread, and the tests likewise (TSAN does not see rx_cores' inline-assembly wait, D11 (6))
add_library(aminds_machine_cores_tsan STATIC ${R0541_MACHINE_SOURCES} src/machine/am_cores.c)
target_include_directories(aminds_machine_cores_tsan PUBLIC include)
target_compile_definitions(aminds_machine_cores_tsan PUBLIC AM_CORES)
target_compile_options(aminds_machine_cores_tsan PRIVATE ${R0541_ATOMICS_FLAG} -fsanitize=thread -g)
set(R0541_FLAGS_cores_tsan "aminds_machine_cores_tsan: AM_CORES ${R0541_ATOMICS_FLAG} -fsanitize=thread ${CMAKE_BUILD_TYPE} ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
r0541_rx_test(test_cores_teardown_tsan ${R0541_TESTS}/test_cores_teardown.c aminds_machine_cores_tsan "${R0541_FLAGS_cores_tsan}")
target_compile_options(test_cores_teardown_tsan PRIVATE -fsanitize=thread -g)
target_link_options(test_cores_teardown_tsan PRIVATE -fsanitize=thread)
add_test(NAME cores_teardown_tsan COMMAND test_cores_teardown_tsan)
set_tests_properties(cores_teardown_tsan PROPERTIES ENVIRONMENT "TSAN_OPTIONS=halt_on_error=1:exitcode=66:suppressions=${R0541_TESTS}/tsan.supp")
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: cores_offbuild_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
add_test(NAME cores_elprof_deletion_identity COMMAND bash ${R0541_TESTS}/elprof_deletion_identity.sh check 09558f1d)
set_tests_properties(cores_elprof_deletion_identity PROPERTIES DISABLED TRUE)
# R0542 (ADR-0081, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."; releases/R0542_Denise_Core1_Board/
# specs/denise_core1_board.md): Denise's replay on core 1, the board half - the release's own host tests, in its own directory. The [BF]
# routine compiled from the board's own src/hal/rpi4/board_hash.c with AM_CORES_FRAME_HASH (as the H and W images), against the exporter's
# own on_line (test_bf_routine) and end to end through tools/board_compare.sh on the serial and the cores host schedules (test_bf_e2e,
# the Kickstart ROM and two diskettes read in place, as R0522's test_board_method does); the real assembly worker on an aarch64 host
# (test_den_worker_asm). Board-image scripts (check_den_worker.sh, build_bench_images.sh, the identity script) need the Arm toolchain and
# are run by name, not in `verify`.
set(R0542_TESTS ${CMAKE_SOURCE_DIR}/releases/R0542_Denise_Core1_Board/tests/host)
add_executable(test_bf_routine ${R0542_TESTS}/test_bf_routine.c src/hal/am_input_record.c src/hal/rpi4/board_hash.c)
target_include_directories(test_bf_routine PRIVATE tools/refexport src/hal/rpi4)
target_link_libraries(test_bf_routine PRIVATE aminds_machine)
target_compile_definitions(test_bf_routine PRIVATE AM_CORES_FRAME_HASH=1)
add_test(NAME r0542_bf_routine COMMAND test_bf_routine)
# test_cores_bf_e2e: a cores-schedule test (it links tools/refexport/rx_cores.c, the host worker, with the replay wraps), so it carries
# R0541's test_cores_ prefix - check_cores_structure.sh CS10 allows the wraps on the cores tests and refexport_cores only
r0541_rx_test(test_cores_bf_e2e ${R0542_TESTS}/test_bf_e2e.c aminds_machine_cores "${R0541_FLAGS_cores}")
target_sources(test_cores_bf_e2e PRIVATE src/hal/am_input_port.c src/hal/am_input_record.c src/hal/rpi4/board_hash.c)
target_include_directories(test_cores_bf_e2e PRIVATE src/hal/rpi4 ${AMINDS_BUILD_IDENTITY_DIR})
target_compile_definitions(test_cores_bf_e2e PRIVATE AM_CORES_FRAME_HASH=1
    R0542_TOOL="${CMAKE_SOURCE_DIR}/tools/board_compare.sh"
    R0542_REFEXPORT_NEW="$<TARGET_FILE:refexport_new>"
    R0542_ORACLE="$<TARGET_FILE:oracle>")
add_dependencies(test_cores_bf_e2e refexport_new oracle aminds_build_identity)
add_test(NAME r0542_bf_e2e COMMAND test_cores_bf_e2e)

# R0555 (ADR-0085, RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"; specs/denise_behind_by_the_queue.md
# section 2) - Denise behind by the queue: CLXDAT at the read, no field-end wait, the drain behind Denise. The tests live in the release's
# own directory and reuse R0541's cores_harness.h and R0528's synth_rom.h by include path (r0555_harness.h). T-CLX on the seventh library
# (switch + check), T-CLXSEQ and T-PFULL on the check library (P1 and P2 at every wait, the pthread worker and the delay generator: the
# liveness of D10.5), T-MARKS on the shipped library and T-HOLD on the switch library (a scripted single-thread worker: the check
# library's P2 forbids a replay inside a wait on core 0's thread). test_clx_dump is T-CLX's --dump on the OFF library, compared against the
# base tree's by clx_v21.sh; test_counters is a Gate 3 instrument (counters_r0555.sh). The Oracle (oracle_r0555.sh), the v2.1 comparison
# and the mutants (mutate_r0555.sh) are Gate 3/4 runs outside ctest, in this release's own tests/host/.
set(R0555_TESTS ${CMAKE_SOURCE_DIR}/releases/R0555_Spooky_Real_Time/tests/host)
function(r0555_rx_test name src lib flags)
    r0541_rx_test(${name} ${src} ${lib} "${flags}")
    target_include_directories(${name} PRIVATE ${R0555_TESTS})
    target_compile_definitions(${name} PRIVATE "R0555_LIB_FLAGS=\"${flags}\"")
endfunction()
r0555_rx_test(test_cores_clx_read ${R0555_TESTS}/test_clx_read.c aminds_machine_cores_switch_check "${R0541_FLAGS_cores_switch_check}")
add_test(NAME r0555_clx_read COMMAND test_cores_clx_read)
r0555_rx_test(test_cores_clxseq ${R0555_TESTS}/test_clxseq.c aminds_machine_cores_check "${R0541_FLAGS_cores_check}")
add_test(NAME r0555_clxseq COMMAND test_cores_clxseq)
r0555_rx_test(test_cores_marks ${R0555_TESTS}/test_marks.c aminds_machine_cores "${R0541_FLAGS_cores}")
add_test(NAME r0555_marks COMMAND test_cores_marks)
r0555_rx_test(test_cores_hold ${R0555_TESTS}/test_hold.c aminds_machine_cores_switch "${R0541_FLAGS_cores_switch}")
add_test(NAME r0555_hold COMMAND test_cores_hold)
r0555_rx_test(test_cores_pfull ${R0555_TESTS}/test_pfull.c aminds_machine_cores_check "${R0541_FLAGS_cores_check}")
add_test(NAME r0555_pfull COMMAND test_cores_pfull)
# R0555 (ADR-0085 Amendment A1.4, RATIFIED 2026-11-10): T-PFULL64, T-PFULL in a 64-row build of the tree (its own configure, in the build directory)
add_test(NAME r0555_pfull64 COMMAND bash ${R0555_TESTS}/pfull64.sh ${CMAKE_BINARY_DIR}/r0555_pfull64)
r0555_rx_test(test_cores_counters ${R0555_TESTS}/test_counters.c aminds_machine_cores "${R0541_FLAGS_cores}")
add_executable(test_clx_dump ${R0555_TESTS}/test_clx_read.c)
target_include_directories(test_clx_dump PRIVATE ${R0528_TESTS} ${R0541_TESTS} ${R0555_TESTS})
target_compile_definitions(test_clx_dump PRIVATE R5_DUMP_ONLY)
target_link_libraries(test_clx_dump PRIVATE aminds_machine)
add_test(NAME r0555_structure COMMAND bash ${R0555_TESTS}/check_r0555_structure.sh)
add_test(NAME r0542_board_compare_selftest COMMAND ${CMAKE_COMMAND} -E env ORACLE=$<TARGET_FILE:oracle> bash ${CMAKE_SOURCE_DIR}/tools/board_compare.sh --selftest)
add_test(NAME r0542_observation_7c_mutants COMMAND bash ${R0542_TESTS}/mutate_observation_7c.sh)
# the real assembly worker on the host (SPEC 2.3; R-HOST-ASM): only an aarch64 host assembles smp_den_worker.S; elsewhere the test prints
# SKIPPED. Two configure-time copies, each with its substitutions counted (a drifted source stops the configure instead of testing
# something else): the b.ne mutant of the loop (its global symbol renamed so both link) and the forced-wait wrapper with cntpct_el0 read as
# cntvct_el0 (EL0 may not read the physical counter on a Linux host; the same frequency). The neutral and forced-wait bodies are linked
# with their entry renamed, so that the test's own smp_den_worker_main - the assembly's one bl - can call either.
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
    enable_language(ASM)
    set(_r0542_gen ${CMAKE_BINARY_DIR}/generated/r0542)
    file(READ ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker.S _r0542_dw)
    string(REGEX MATCHALL "b\\.hi    dw_run" _r0542_n1 "${_r0542_dw}")
    string(REGEX MATCHALL "smp_den_worker\n" _r0542_n2 "${_r0542_dw}")
    list(LENGTH _r0542_n1 _r0542_c1)
    list(LENGTH _r0542_n2 _r0542_c2)
    if(NOT _r0542_c1 EQUAL 1 OR NOT _r0542_c2 EQUAL 1)
        message(FATAL_ERROR "R0542: smp_den_worker.S no longer has exactly one 'b.hi    dw_run' (${_r0542_c1}) and one global label line (${_r0542_c2}): re-cut the b.ne copy of test_den_worker_asm")
    endif()
    string(REPLACE "b.hi    dw_run" "b.ne    dw_run" _r0542_dwb "${_r0542_dw}")
    string(REPLACE ".global smp_den_worker\n" ".global smp_den_worker_bne\n" _r0542_dwb "${_r0542_dwb}")
    string(REPLACE "\nsmp_den_worker:" "\nsmp_den_worker_bne:" _r0542_dwb "${_r0542_dwb}")
    file(WRITE ${_r0542_gen}/smp_den_worker_bne.S "${_r0542_dwb}")
    file(READ ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker_main_fw.c _r0542_fw)
    string(REGEX MATCHALL "cntpct_el0" _r0542_n3 "${_r0542_fw}")
    list(LENGTH _r0542_n3 _r0542_c3)
    if(NOT _r0542_c3 EQUAL 2)
        message(FATAL_ERROR "R0542: smp_den_worker_main_fw.c names cntpct_el0 ${_r0542_c3} times (want 2: a comment and the read): re-cut the host copy of test_den_worker_asm")
    endif()
    string(REPLACE "cntpct_el0" "cntvct_el0" _r0542_fw "${_r0542_fw}")
    file(WRITE ${_r0542_gen}/smp_den_worker_main_fw_host.c "${_r0542_fw}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker.S ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker_main_fw.c)
    add_executable(test_den_worker_asm ${R0542_TESTS}/test_den_worker_asm.c ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker.S ${_r0542_gen}/smp_den_worker_bne.S
                   ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_ctx.c ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker_main.c ${_r0542_gen}/smp_den_worker_main_fw_host.c
                   ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker_main_k.c)
    set_source_files_properties(${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker_main.c PROPERTIES COMPILE_DEFINITIONS "smp_den_worker_main=den_body_neutral")
    # R0542 Part B (N9): the real K wrapper, its entry renamed, with AM_CORES_SWITCH for am_pmu_rpi4.h's pair (stubbed by the test)
    set_source_files_properties(${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker_main_k.c PROPERTIES COMPILE_DEFINITIONS "smp_den_worker_main=den_body_k;AM_CORES_SWITCH=1")
    set_source_files_properties(${_r0542_gen}/smp_den_worker_main_fw_host.c PROPERTIES COMPILE_DEFINITIONS "smp_den_worker_main=den_body_fw")
    target_include_directories(test_den_worker_asm PRIVATE ${CMAKE_SOURCE_DIR}/src/hal/rpi4 ${R0528_TESTS} ${R0541_TESTS})
    target_link_libraries(test_den_worker_asm PRIVATE aminds_machine_cores Threads::Threads)
else()
    add_executable(test_den_worker_asm ${R0542_TESTS}/test_den_worker_asm.c)
endif()
add_test(NAME r0542_den_worker_asm COMMAND test_den_worker_asm)
# R0542 A1 (ADR-0081 Amendment A1 D18, D19, D21.4, RATIFIED by Francesco 2026-10-12, "R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a.";
# specs/denise_core1_board.md 10.4, 10.6 item 10) - THE W IMAGE'S WORKING DEPTH ON THE HOST. A SIXTH cores library, aminds_machine_cores_d32:
# the same sources compiled AM_CORES AM_DEN_DEPTH=32u (PUBLIC, N-10: no consumer without the library's constants; -mno-outline-atomics on an
# aarch64 host, as aminds_machine_cores), linked by test_den_worker_asm_w32 ONLY (tests/check_cores_structure.sh CS10, amended where it lives,
# Amends A1-25). test_den_worker_asm stays on aminds_machine_cores at depth 256. test_den_worker_asm_w32's helper (the depth-256 runs) is the
# same file linked to aminds_machine_cores. Both link the real smp_den_worker.S, smp_den_ctx.c and a configure-time copy of the forced-wait
# wrapper in which cntpct_el0 is read as cntvct_el0 and the hold's statistics (fw_hold_stats.h) are inserted at five anchors - each
# substitution counted, a drifted source stopping the configure; nothing else of the unit is changed. Its mutants: mutate_fw_hold.sh.
add_library(aminds_machine_cores_d32 STATIC ${R0541_MACHINE_SOURCES} src/machine/am_cores.c)
target_include_directories(aminds_machine_cores_d32 PUBLIC include)
target_compile_definitions(aminds_machine_cores_d32 PUBLIC AM_CORES AM_DEN_DEPTH=32u)
target_compile_options(aminds_machine_cores_d32 PRIVATE ${R0541_ATOMICS_FLAG})
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
    set(_r0542a1_fw "${_r0542_fw}")   # the wrapper with cntvct_el0 (the substitution counted above)
    foreach(_pair
            "#include \"aminds/am_denise.h\"\n|#include \"aminds/am_denise.h\"\n#include \"fw_hold_stats.h\"   /* R0542 A1 host copy: the hold's statistics */\n"
            "    g_fw.pprev = p;\n|    fw_stat_entry(p, g_fw.pprev);\n    g_fw.pprev = p;\n"
            "    t0 = cntpct();\n|    t0 = cntpct();\n    fw_stat_begin(p, r);\n"
            "break;   /* exit (a)|fw_stat_exit(0u, now - t0); break;   /* exit (a)"
            "break;   /* exit (b)|fw_stat_exit(1u, now - t0); break;   /* exit (b)"
            "break;   /* exit (c)|fw_stat_exit(2u, now - t0); break;   /* exit (c)")
        string(FIND "${_pair}" "|" _bar)
        string(SUBSTRING "${_pair}" 0 ${_bar} _from)
        math(EXPR _bar1 "${_bar} + 1")
        string(SUBSTRING "${_pair}" ${_bar1} -1 _to)
        string(REPLACE "${_from}" "@R0542A1@" _probe "${_r0542a1_fw}")
        string(REGEX MATCHALL "@R0542A1@" _hits "${_probe}")
        list(LENGTH _hits _nhits)
        if(NOT _nhits EQUAL 1)
            message(FATAL_ERROR "R0542 A1: smp_den_worker_main_fw.c holds the anchor '${_from}' ${_nhits} times (want 1): re-cut the statistics copy of test_den_worker_asm_w32")
        endif()
        string(REPLACE "${_from}" "${_to}" _r0542a1_fw "${_r0542a1_fw}")
    endforeach()
    file(WRITE ${_r0542_gen}/smp_den_worker_main_fw_stats.c "${_r0542a1_fw}")
    foreach(_t test_den_worker_asm_w32 test_den_worker_asm_w32_at256)
        add_executable(${_t} ${R0542_TESTS}/test_den_worker_asm_w32.c ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_worker.S
                       ${CMAKE_SOURCE_DIR}/src/hal/rpi4/smp_den_ctx.c ${_r0542_gen}/smp_den_worker_main_fw_stats.c)
        target_include_directories(${_t} PRIVATE ${CMAKE_SOURCE_DIR}/src/hal/rpi4 ${R0528_TESTS} ${R0541_TESTS} ${R0542_TESTS})
    endforeach()
    set_source_files_properties(${_r0542_gen}/smp_den_worker_main_fw_stats.c PROPERTIES COMPILE_DEFINITIONS "smp_den_worker_main=den_body_fw")
    target_link_libraries(test_den_worker_asm_w32 PRIVATE aminds_machine_cores_d32 Threads::Threads)
    target_link_libraries(test_den_worker_asm_w32_at256 PRIVATE aminds_machine_cores Threads::Threads)
    target_compile_definitions(test_den_worker_asm_w32 PRIVATE R0542_AT256_EXE="$<TARGET_FILE:test_den_worker_asm_w32_at256>")
    add_dependencies(test_den_worker_asm_w32 test_den_worker_asm_w32_at256)
else()
    add_executable(test_den_worker_asm_w32 ${R0542_TESTS}/test_den_worker_asm_w32.c)
    add_executable(test_den_worker_asm_w32_at256 ${R0542_TESTS}/test_den_worker_asm_w32.c)
endif()
add_test(NAME r0542_a1_den_worker_asm_w32 COMMAND test_den_worker_asm_w32)
add_test(NAME r0542_a1_fw_hold_mutants COMMAND bash ${R0542_TESTS}/mutate_fw_hold.sh)
# R0542 Part B (ADR-0081 D10.9; SPEC 6.4): the K instrument's core-0 half - the board's own board_cores.c compiled as the K image
# (AM_CORES, AM_CORES_SWITCH) with BOARD_CORES_HOST_SEAM (the test supplies the hardware reads, the K and ee cells and uart0_puts); no
# machine library (am_cores_wait_name is stubbed by the test, as on no board). Its six mutants: mutate_k_instrument.sh.
add_executable(test_k_instrument ${R0542_TESTS}/test_k_instrument.c src/hal/rpi4/board_cores.c)
target_include_directories(test_k_instrument PRIVATE include src/hal/rpi4)
target_compile_definitions(test_k_instrument PRIVATE AM_CORES=1 AM_CORES_SWITCH=1 BOARD_CORES_HOST_SEAM=1)
add_test(NAME r0542_k_instrument COMMAND test_k_instrument)
add_test(NAME r0542_k_instrument_mutants COMMAND bash ${R0542_TESTS}/mutate_k_instrument.sh)
# R0558 (ADR-0085 Amendment A2, RATIFIED 2026-11-14; R0555-KSW): the switch bracket counts a class change only - test_ksw.c (R0542's harness
# included), its four mutants plus the stage-call structure check, and the A2 reader's selftest.
set(R0558_TESTS ${CMAKE_SOURCE_DIR}/releases/R0558_Spooky_Core0/tests/host)
add_executable(test_ksw ${R0558_TESTS}/test_ksw.c src/hal/rpi4/board_cores.c)
target_include_directories(test_ksw PRIVATE include src/hal/rpi4)
target_compile_definitions(test_ksw PRIVATE AM_CORES=1 AM_CORES_SWITCH=1 BOARD_CORES_HOST_SEAM=1)
add_test(NAME r0558_ksw COMMAND test_ksw)
add_test(NAME r0558_ksw_mutants COMMAND bash ${R0558_TESTS}/mutate_ksw.sh)
# R0558 (ADR-0085 Amendment A3 S1, RATIFIED 2026-11-14): the S1 additions to the K instrument - test_probe.c on R0542's harness (the S1 image's definitions), its seven mutants, the
# standing structure rules with their eight mutants, and the ordinal convention of tmaxf on the real machine.
add_executable(test_probe ${R0558_TESTS}/test_probe.c src/hal/rpi4/board_cores.c)
target_include_directories(test_probe PRIVATE include src/hal/rpi4)
target_compile_definitions(test_probe PRIVATE AM_CORES=1 AM_CORES_SWITCH=1 AM_CORES_K_ALLP=1 AM_CORES_K_PROBE=1 BOARD_CORES_HOST_SEAM=1)
add_test(NAME r0558_probe COMMAND test_probe)
add_test(NAME r0558_probe_mutants COMMAND bash ${R0558_TESTS}/mutate_probe.sh)
add_test(NAME r0558_structure COMMAND bash ${R0558_TESTS}/check_r0558_structure.sh)
add_test(NAME r0558_structure_selftest COMMAND bash ${R0558_TESTS}/check_r0558_structure.sh --selftest)
add_executable(test_fields_ordinal ${R0558_TESTS}/test_fields_ordinal.c)
target_link_libraries(test_fields_ordinal PRIVATE aminds_machine)
add_test(NAME r0558_fields_ordinal COMMAND test_fields_ordinal)
add_test(NAME r0558_ksw_reader COMMAND python3 -I ${CMAKE_SOURCE_DIR}/releases/R0558_Spooky_Core0/tests/target/k_allp_rule_ksw.py --selftest)
add_test(NAME r0558_s1_map COMMAND python3 -I ${CMAKE_SOURCE_DIR}/releases/R0558_Spooky_Core0/tests/target/s1_map.py --selftest)
add_test(NAME r0558_rule_l_reader COMMAND python3 -I ${CMAKE_SOURCE_DIR}/releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py --selftest)
# R0559 (ADR-0041 Amendment A1, RATIFIED 2026-11-15: "R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b") - the audio
# countdown deferred. T2, the differential harness (Q1 a: mandatory), is ONE SOURCE BUILT TWICE: against aminds_machine and, as *_ref,
# against aminds_reference; run_audio_diff.sh runs both and compares the traces by cmp (ctest and verify run a reduced size; the full
# size, 400 x 400,000 and 16 x 600,000, is Gate 3's record). The machine-level Copper case, M15's test and the structural check
# (tests/check_audio_lazy_structure.sh) follow; the mutants and the Oracle are Gate 3 runs outside ctest, in the release's tests/host/.
set(R0559_TESTS ${CMAKE_SOURCE_DIR}/releases/R0559_Lazy_Audio/tests/host)
add_executable(test_audio_lazy_diff ${R0559_TESTS}/test_audio_lazy_diff.c)
target_link_libraries(test_audio_lazy_diff PRIVATE aminds_machine)
add_executable(test_audio_lazy_diff_ref ${R0559_TESTS}/test_audio_lazy_diff.c)
target_compile_definitions(test_audio_lazy_diff_ref PRIVATE R0559_TREE_REFERENCE)
target_link_libraries(test_audio_lazy_diff_ref PRIVATE aminds_reference)
add_executable(test_audio_lazy_copper ${R0559_TESTS}/test_audio_lazy_copper.c)
target_link_libraries(test_audio_lazy_copper PRIVATE aminds_machine)
add_executable(test_audio_lazy_equal ${R0559_TESTS}/test_audio_lazy_equal.c)
target_link_libraries(test_audio_lazy_equal PRIVATE aminds_machine)
add_test(NAME r0559_audio_diff COMMAND bash ${R0559_TESTS}/run_audio_diff.sh $<TARGET_FILE:test_audio_lazy_diff> $<TARGET_FILE:test_audio_lazy_diff_ref> ${CMAKE_BINARY_DIR}/r0559_audio_diff 40 200000 4 600000 16 600000)
add_test(NAME r0559_audio_copper COMMAND test_audio_lazy_copper ${R0559_TESTS}/r0559_copper_barriers.golden)
add_test(NAME r0559_audio_equal COMMAND test_audio_lazy_equal)
add_test(NAME r0559_audio_lazy_structure COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_audio_lazy_structure.sh WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
# R0559's rework F1 (2026-11-15, his "Q1 a": the fix inside R0559): aud_attach's guard re-spelled so that the board compiler's -fsplit-loops no
# longer splits aud_tick's channel loop (research-t10b d610df52). The fix rests on a compiler heuristic, so this check reads GCC's own loop-split
# record from the LTO link of R0559's F and S1 images (byte-identical to the plain build) and fails on any split inside an audio function; its
# selftest kills the mutant with the old guard back. It needs the board compiler and reads the Kickstart ROM in place, as cores_default_check does.
add_test(NAME r0559_audio_loop_split COMMAND bash ${R0559_TESTS}/../target/check_audio_loop_split.sh)
add_test(NAME r0559_audio_loop_split_selftest COMMAND bash ${R0559_TESTS}/../target/check_audio_loop_split.sh --selftest)
# R0563 addendum D-A3.8 (A3.3) to ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "a: ratifico (Recommended)"; on a shape change his
# "b: avviso + riga Spooky (Recommended)"), item 4: the per-colour-clock function's structure against the pinned base, REPORT-ONLY (PASS or
# DIFFERS, exit 0; exit 2 only on a missing or unusable input). A DIFFERS obliges the release to a Spooky Town rule-L row in its sitting plan.
add_test(NAME r0563_cck_structure COMMAND ${CMAKE_COMMAND} -E env CCK_BASE_CACHE=${CMAKE_BINARY_DIR}/r0563_cck_base bash ${R0563_TESTS}/../target/check_cck_structure.sh --verify)
add_test(NAME r0563_cck_structure_selftest COMMAND ${CMAKE_COMMAND} -E env CCK_BASE_CACHE=${CMAKE_BINARY_DIR}/r0563_cck_base bash ${R0563_TESTS}/../target/check_cck_structure.sh --selftest)
# R0562 proposal A (ADR-0066 Amendment A2 [the draft's letter], RATIFIED by Francesco 2026-11-15, "R0562 A: ratifico"; releases/R0562_Core0_HAL/docs/adr_0066_a2_digest_draft.md revision 3): the record
# digests are computed only while a line is attached. test_digest_skip: T-SKIP (what the pool records hold, no line / line / attach / detach / reset), T-CHAIN (the line-attached run's barrier-hash
# chain against the golden recorded by the UNCHANGED machine) and T-DIFF (a title with no line against the same title with a line attached; the Kickstart ROM and the diskettes read in place);
# test_cores_digest_skip: the cores schedule with no line on the check library (D4.3 and the worker's assert); the structure rules and their selftest. The mutants (mutate_r0562a.sh) build a scratch
# tree and take minutes: registered DISABLED, run by name, as R0541's and R0559's are.
set(R0562_TESTS ${CMAKE_SOURCE_DIR}/releases/R0562_Core0_HAL/tests/host)
add_executable(test_digest_skip ${R0562_TESTS}/test_digest_skip.c)
target_include_directories(test_digest_skip PRIVATE ${R0528_TESTS} ${R0541_TESTS})
target_link_libraries(test_digest_skip PRIVATE aminds_machine)
r0541_rx_test(test_cores_digest_skip ${R0562_TESTS}/test_cores_digest_skip.c aminds_machine_cores_check "${R0541_FLAGS_cores_check}")
add_test(NAME r0562a_skip COMMAND test_digest_skip skip)
add_test(NAME r0562a_chain COMMAND test_digest_skip chain --golden ${R0562_TESTS}/r0562_barrier_chain.golden)
add_test(NAME r0562a_diff_run_b COMMAND test_digest_skip diff -1 12)
add_test(NAME r0562a_diff_state_of_the_art COMMAND test_digest_skip diff 0 400 --golden ${R0562_TESTS}/r0562_barrier_chain.golden)
add_test(NAME r0562a_diff_capricorn_one COMMAND test_digest_skip diff 1 400 --golden ${R0562_TESTS}/r0562_barrier_chain.golden)
add_test(NAME r0562a_diff_workbench_13 COMMAND test_digest_skip diff 2 400 --golden ${R0562_TESTS}/r0562_barrier_chain.golden)
add_test(NAME r0562a_cores_noline COMMAND test_cores_digest_skip)
add_test(NAME r0562a_digest_structure COMMAND bash ${R0562_TESTS}/check_r0562_digest_structure.sh)
add_test(NAME r0562a_digest_structure_selftest COMMAND bash ${R0562_TESTS}/check_r0562_digest_structure.sh --selftest)
add_test(NAME r0562a_mutants COMMAND bash ${R0562_TESTS}/mutate_r0562a.sh)
set_tests_properties(r0562a_mutants PROPERTIES DISABLED TRUE)

# R0564 (ADR-0086 and Amendment A1, RATIFIED by Francesco 2026-11-17 and 2026-11-18; spec revision 3, section 10): the disk menu's host tests.
# Each new test lives in the release's own tests/host. T-ID needs the two board ELFs (the shipped recipe) and runs by name from
# check_fb_on_line_identity.sh; the two mutant runners build scratch trees and run by name (DISABLED here), as R0562's do.
set(R0564_TESTS ${CMAKE_SOURCE_DIR}/releases/R0564_Disk_Menu/tests/host)
add_executable(test_dm_packet ${R0564_TESTS}/test_dm_packet.c src/hal/am_input_bridge.c)
target_include_directories(test_dm_packet PRIVATE include ${R0564_TESTS})
add_executable(test_dm_bridge ${R0564_TESTS}/test_dm_bridge.c src/hal/am_input_bridge.c)
target_include_directories(test_dm_bridge PRIVATE include ${R0564_TESTS})
add_executable(test_dm_old ${R0564_TESTS}/test_dm_old.c ${R0564_TESTS}/ref/am_input_bridge.c src/hal/rpi4/am_sha256.c)
target_include_directories(test_dm_old BEFORE PRIVATE ${R0564_TESTS}/ref)   # T-OLD: the BASE bridge's headers first (spec 10.2)
target_include_directories(test_dm_old PRIVATE include src/hal/rpi4 ${R0564_TESTS})
target_compile_definitions(test_dm_old PRIVATE DM_SRC_ROOT="${CMAKE_SOURCE_DIR}")
add_executable(test_dm_firmware ${R0564_TESTS}/test_dm_firmware.c
    src/hal/usbhid/am_hid_report.c src/hal/usbhid/am_keymap.c src/hal/usbhid/am_hostmap.c
    src/hal/usbhid/am_kbd_state.c src/hal/usbhid/am_packetizer.c src/hal/am_input_bridge.c)
target_include_directories(test_dm_firmware PRIVATE include src/hal/usbhid ${R0564_TESTS})
add_executable(test_dm_filter ${R0564_TESTS}/test_dm_filter.c src/hal/rpi4/am_disk_menu.c src/hal/am_input_port.c)
target_include_directories(test_dm_filter PRIVATE include src/hal/rpi4 ${R0564_TESTS})
add_executable(test_dm_menu ${R0564_TESTS}/test_dm_menu.c src/hal/rpi4/am_disk_menu.c src/hal/am_input_port.c)
target_include_directories(test_dm_menu PRIVATE include src/hal/rpi4 ${R0564_TESTS})
target_link_libraries(test_dm_menu PRIVATE aminds_machine)
add_executable(test_dm_catalogue ${R0564_TESTS}/test_dm_catalogue.c src/hal/rpi4/am_disk_select.c)
target_include_directories(test_dm_catalogue PRIVATE include src/hal/rpi4 ${R0564_TESTS})
# T-SWAP: the board's request path extracted from main.c at build time (R0529's method), the F form and the hash form
set(R0564_MENU_INC ${CMAKE_BINARY_DIR}/r0564_menu_driver.inc)
set(R0564_MENU_INC_HASH ${CMAKE_BINARY_DIR}/r0564_menu_driver_hash.inc)
add_custom_command(OUTPUT ${R0564_MENU_INC}
    COMMAND bash ${R0564_TESTS}/extract_menu_driver.sh ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0564_MENU_INC}
    DEPENDS ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0564_TESTS}/extract_menu_driver.sh)
add_custom_command(OUTPUT ${R0564_MENU_INC_HASH}
    COMMAND bash ${R0564_TESTS}/extract_menu_driver.sh --hash ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0564_MENU_INC_HASH}
    DEPENDS ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0564_TESTS}/extract_menu_driver.sh)
foreach(_v swap swap_hash)
    add_executable(test_dm_${_v} ${R0564_TESTS}/test_dm_swap.c src/hal/rpi4/am_disk_select.c src/hal/rpi4/am_disk_menu.c src/hal/am_input_port.c)
    target_include_directories(test_dm_${_v} PRIVATE src src/hal/rpi4 include ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis ${CMAKE_BINARY_DIR})
    target_link_libraries(test_dm_${_v} PRIVATE aminds_machine)
    target_compile_options(test_dm_${_v} PRIVATE -Wno-unused-function -Wno-unused-variable)
endforeach()
target_sources(test_dm_swap PRIVATE ${R0564_MENU_INC})
target_compile_definitions(test_dm_swap PRIVATE AMINDS_DISK_MENU=1 MENU_DRIVER_INC="r0564_menu_driver.inc")
target_sources(test_dm_swap_hash PRIVATE ${R0564_MENU_INC_HASH})
target_compile_definitions(test_dm_swap_hash PRIVATE AMINDS_DISK_MENU=1 AMINDS_BOARD_HASH=1 MENU_DRIVER_INC="r0564_menu_driver_hash.inc")
add_test(NAME r0564_pkt COMMAND test_dm_packet)
add_test(NAME r0564_old COMMAND test_dm_old)
add_test(NAME r0564_fw COMMAND test_dm_firmware)
add_test(NAME r0564_bridge COMMAND test_dm_bridge)
add_test(NAME r0564_filter COMMAND test_dm_filter)
add_test(NAME r0564_menu COMMAND test_dm_menu)
add_test(NAME r0564_cat COMMAND test_dm_catalogue)
add_test(NAME r0564_swap COMMAND test_dm_swap)
add_test(NAME r0564_swap_hash COMMAND test_dm_swap_hash)
add_test(NAME r0564_panel COMMAND bash ${R0564_TESTS}/run_panel_tests.sh)
add_test(NAME r0564_hash COMMAND bash ${R0564_TESTS}/run_hash_dm.sh)
add_test(NAME r0564_font COMMAND bash ${R0564_TESTS}/check_menu_font.sh)
add_test(NAME r0564_filter_mutants COMMAND bash ${R0564_TESTS}/mutate_dm_filter.sh ${CMAKE_SOURCE_DIR})
add_test(NAME r0564_observation_mutants COMMAND bash ${R0564_TESTS}/mutate_dm_observation.sh ${CMAKE_SOURCE_DIR})
set_tests_properties(r0564_filter_mutants r0564_observation_mutants PROPERTIES DISABLED TRUE)

# R0569 (ADR-0086 Amendment A2, RATIFIED by his answers 2026-11-23; specs/long_names.txt 5, 6): the Disk Menu's long file names. Each new test lives in
# the release's own tests/host and reuses R0564's and R0463's harnesses by inclusion. T-LN-LOOK compares the new composer with R0564's text code
# (ref/am_disk_menu_r0564.c, verbatim, pinned by sha256, compiled by ref_dm_wrap.c with its symbols renamed). The mutants (mutate_longname.sh,
# scratch copies of the three units) are a Gate 3 run outside ctest, DISABLED here as R0564's and R0562's are.
set(R0569_TESTS ${CMAKE_SOURCE_DIR}/releases/R0569_Disk_Menu_Long_Names/tests/host)
add_executable(test_dm_longname_cat ${R0569_TESTS}/test_dm_longname_cat.c src/hal/rpi4/am_disk_select.c)
target_include_directories(test_dm_longname_cat PRIVATE include src/hal/rpi4 third_party/fatfs ${R0564_TESTS})
add_executable(test_dm_longname_look ${R0569_TESTS}/test_dm_longname_look.c ${R0569_TESTS}/ref_dm_wrap.c src/hal/rpi4/am_disk_menu.c src/hal/rpi4/am_disk_select.c src/hal/am_input_port.c src/hal/rpi4/am_sha256.c)
target_include_directories(test_dm_longname_look PRIVATE include src/hal/rpi4 ${R0564_TESTS})
target_link_libraries(test_dm_longname_look PRIVATE aminds_machine)
target_compile_definitions(test_dm_longname_look PRIVATE R0569_TESTS_DIR="${R0569_TESTS}")
add_executable(test_dm_longname_swap ${R0569_TESTS}/test_dm_longname_swap.c src/hal/rpi4/am_disk_select.c src/hal/rpi4/am_disk_menu.c src/hal/am_input_port.c)
target_include_directories(test_dm_longname_swap PRIVATE src src/hal/rpi4 include ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis ${CMAKE_BINARY_DIR})
target_link_libraries(test_dm_longname_swap PRIVATE aminds_machine)
target_compile_options(test_dm_longname_swap PRIVATE -Wno-unused-function -Wno-unused-variable)
target_sources(test_dm_longname_swap PRIVATE ${R0564_MENU_INC})
target_compile_definitions(test_dm_longname_swap PRIVATE AMINDS_DISK_MENU=1 MENU_DRIVER_INC="r0564_menu_driver.inc")
add_executable(test_dm_longname_fat ${R0569_TESTS}/test_dm_longname_fat.c src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c src/hal/rpi4/am_disk_select.c)
target_sources(test_dm_longname_fat PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_dm_longname_fat PRIVATE src/hal/rpi4 third_party/fatfs include)
target_compile_definitions(test_dm_longname_fat PRIVATE
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0569_longname_images"
    AM_STORAGE_TEST_GENERATOR="${R0569_TESTS}/make_longname_images.sh")
add_test(NAME r0569_cat COMMAND test_dm_longname_cat)
add_test(NAME r0569_look COMMAND test_dm_longname_look)
add_test(NAME r0569_swap COMMAND test_dm_longname_swap)
add_test(NAME r0569_fat COMMAND test_dm_longname_fat)
add_test(NAME r0569_mutants COMMAND bash ${R0569_TESTS}/mutate_longname.sh ${CMAKE_SOURCE_DIR})
set_tests_properties(r0569_mutants PROPERTIES DISABLED TRUE)
# R0570 (ADR-0091, RATIFIED by Francesco 2026-11-24, "a: sì, ratifico (Recommended)"; D-PBON "b: confermo la convenzione (Recommended)";
# releases/R0570_External_Drives_Profile/specs/external_drives_machine.txt section 12) - DF1-DF3 as machine profiles, behind AM_EXT_DRIVES.
# The exporter of the XD build (refexport_xd: --machine-profile, the unit on the script's disk insert, the xd footer line), its cores twin for
# 12.8 (test_cores_xd_export, the replay wraps as every cores executable), the release's bench suite (test_xd_units: 12.5, 12.6, the hash's
# perturbation), the layout pins (12.1's offsetof records), the bus-trace instrument (12.3, built against both libraries), the release-local
# hunk check (retired at the freeze). The Kickstart, Oracle, trace, hash, determinism, identity and timing runs read the ROM and the ADFs in
# place: Gate 3 runs outside ctest, registered DISABLED and run by name, as R0565's and R0567's are.
set(R0570_TESTS ${CMAKE_SOURCE_DIR}/releases/R0570_External_Drives_Profile/tests/host)
add_library(refexport_core_xd STATIC tools/refexport/refexport.c src/hal/am_input_record.c)
target_include_directories(refexport_core_xd PUBLIC tools/refexport)
target_link_libraries(refexport_core_xd PUBLIC aminds_machine_xd)
target_compile_definitions(refexport_core_xd PRIVATE RX_NEW_MACHINE=1)
add_executable(refexport_xd tools/refexport/refexport_main.c)
target_link_libraries(refexport_xd PRIVATE refexport_core_xd)
target_include_directories(refexport_xd PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
add_dependencies(refexport_xd aminds_build_identity)
add_library(refexport_core_cores_xd STATIC tools/refexport/refexport.c src/hal/am_input_record.c tools/refexport/rx_cores.c)
target_include_directories(refexport_core_cores_xd PUBLIC tools/refexport)
target_link_libraries(refexport_core_cores_xd PUBLIC aminds_machine_cores_xd Threads::Threads)
target_compile_definitions(refexport_core_cores_xd PRIVATE RX_NEW_MACHINE=1 RX_CORES=1 "R0541_LIB_FLAGS=\"aminds_machine_cores_xd: AM_CORES AM_EXT_DRIVES\"")
add_executable(test_cores_xd_export tools/refexport/refexport_main.c)
target_compile_definitions(test_cores_xd_export PRIVATE RX_CORES=1)
target_link_libraries(test_cores_xd_export PRIVATE refexport_core_cores_xd)
target_link_options(test_cores_xd_export PRIVATE ${R0541_WRAP})
target_include_directories(test_cores_xd_export PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
add_dependencies(test_cores_xd_export aminds_build_identity)
add_executable(test_xd_units ${R0570_TESTS}/test_xd_units.c)
target_include_directories(test_xd_units PRIVATE ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_xd_units PRIVATE aminds_machine_xd)
add_executable(test_xd_layout ${R0570_TESTS}/test_xd_layout.c)
target_link_libraries(test_xd_layout PRIVATE aminds_machine_xd)
add_executable(test_cores_xd_layout ${R0570_TESTS}/test_xd_layout.c)
target_link_libraries(test_cores_xd_layout PRIVATE aminds_machine_cores_xd)
add_executable(r0570_kickstart_probe ${R0570_TESTS}/kickstart_r0570.c)
target_link_libraries(r0570_kickstart_probe PRIVATE aminds_machine_xd)
add_executable(r0570_bus_trace_default ${R0570_TESTS}/bus_trace_r0570.c)
target_link_libraries(r0570_bus_trace_default PRIVATE aminds_machine)
add_executable(r0570_bus_trace_xd ${R0570_TESTS}/bus_trace_r0570.c)
target_link_libraries(r0570_bus_trace_xd PRIVATE aminds_machine_xd_check)
add_test(NAME r0570_units COMMAND test_xd_units)
add_test(NAME r0570_layout COMMAND test_xd_layout)
add_test(NAME r0570_cores_layout COMMAND test_cores_xd_layout)
# r0570_hunks (check_xd_hunks.sh) RETIRED at R0570's freeze, 2026-11-24 (spec 12.10): it guarded the release's diff, not the tree.
add_test(NAME r0570_mutants COMMAND bash ${R0570_TESTS}/mutate_r0570.sh ${CMAKE_SOURCE_DIR})
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0570_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
add_test(NAME r0570_kickstart COMMAND bash ${R0570_TESTS}/kickstart_r0570.sh ${CMAKE_BINARY_DIR})
add_test(NAME r0570_oracle COMMAND bash ${R0570_TESTS}/oracle_r0570.sh ${CMAKE_BINARY_DIR})
add_test(NAME r0570_hotloop COMMAND bash ${R0570_TESTS}/hotloop_r0570.sh)
set_tests_properties(r0570_mutants r0570_kickstart r0570_oracle r0570_hotloop PROPERTIES DISABLED TRUE)
# R0571 (ADR-0092, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; W1 a, C-3 a, X1 a; releases/R0571_External_Drives_Board/
# specs/external_drives_board.txt section 13) - DF1-DF3 on the board and /aminds/drives.txt, behind AM_EXT_DRIVES. The host tests: the parser
# (T-CFG), the storage records on real FAT images (T-STOR), the boot order in two views (T-BOOT), the board's own driver text extracted at
# build time over the real units and the XD machine (T-PON, T-SWAP-XD, T-W1). The runs that read the ROM or the ADFs in place (T-LIFE, T-HASH,
# T-RX, K-DF1ONLY), the board builds (T-BSS, H1, the identity) and the mutants are Gate 3 runs outside ctest, registered DISABLED and run by
# name, as R0570's are.
set(R0571_TESTS ${CMAKE_SOURCE_DIR}/releases/R0571_External_Drives_Board/tests/host)
add_executable(test_xd_config ${R0571_TESTS}/test_xd_config.c src/hal/am_xd_config.c)
target_link_libraries(test_xd_config PRIVATE aminds_machine_xd)
add_executable(test_xd_storage ${R0571_TESTS}/test_xd_storage.c src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c)
target_sources(test_xd_storage PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_xd_storage PRIVATE src/hal/rpi4 third_party/fatfs include)
target_compile_definitions(test_xd_storage PRIVATE AM_EXT_DRIVES=1
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0571_xd_images"
    AM_STORAGE_TEST_GENERATOR="${R0571_TESTS}/make_xd_images.sh")
set(R0571_XD_INC ${CMAKE_BINARY_DIR}/r0571_xd_driver.inc)
set(R0571_XD_LOAD_INC ${CMAKE_BINARY_DIR}/r0571_xd_load.inc)
add_custom_command(OUTPUT ${R0571_XD_INC}
    COMMAND bash ${R0571_TESTS}/extract_xd_driver.sh ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0571_XD_INC}
    DEPENDS ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0571_TESTS}/extract_xd_driver.sh)
add_custom_command(OUTPUT ${R0571_XD_LOAD_INC}
    COMMAND bash ${R0571_TESTS}/extract_xd_driver.sh --load ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0571_XD_LOAD_INC}
    DEPENDS ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0571_TESTS}/extract_xd_driver.sh)
add_executable(test_xd_driver ${R0571_TESTS}/test_xd_driver.c src/hal/rpi4/am_disk_select.c ${R0571_XD_INC} ${R0571_XD_LOAD_INC})
target_include_directories(test_xd_driver PRIVATE src src/hal/rpi4 include ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis ${CMAKE_BINARY_DIR})
target_link_libraries(test_xd_driver PRIVATE aminds_machine_xd)
target_compile_options(test_xd_driver PRIVATE -Wno-unused-function -Wno-unused-variable)
target_compile_definitions(test_xd_driver PRIVATE XD_DRIVER_INC="r0571_xd_driver.inc" XD_LOAD_INC="r0571_xd_load.inc")
add_test(NAME r0571_config COMMAND test_xd_config)
add_test(NAME r0571_storage COMMAND test_xd_storage)
add_test(NAME r0571_driver COMMAND test_xd_driver)
add_test(NAME r0571_boot COMMAND bash ${R0571_TESTS}/check_xd_boot.sh)
# r0571_off_view (xd_off_view.py --check f7e2a83e) RETIRED at R0571's freeze, 2026-11-25 (spec 1.1): it guards the release's diff against B (f7e2a83e), not the tree; xd_off_view.py stays, the mutation runner uses it.
add_executable(r0571_xd_life ${R0571_TESTS}/xd_life_r0571.c)
target_link_libraries(r0571_xd_life PRIVATE aminds_machine_xd)
add_executable(test_xd_hash ${R0571_TESTS}/test_xd_hash.c src/hal/am_input_port.c src/hal/am_input_record.c src/hal/rpi4/board_hash.c)
target_include_directories(test_xd_hash PRIVATE src/hal/rpi4 ${AMINDS_BUILD_IDENTITY_DIR})
target_link_libraries(test_xd_hash PRIVATE aminds_machine_xd)
target_compile_definitions(test_xd_hash PRIVATE
    R0522_ROM="${AMINDS_R0521_ROM}"
    R0522_FLOPPY_DIR="${AMINDS_R0521_FLOPPY_DIR}"
    R0522_TOOL="${CMAKE_SOURCE_DIR}/tools/board_compare.sh"
    R0522_REFEXPORT_NEW="$<TARGET_FILE:refexport_new>"
    R0571_REFEXPORT_XD="$<TARGET_FILE:refexport_xd>"
    R0522_ORACLE="$<TARGET_FILE:oracle>")
add_dependencies(test_xd_hash refexport_new refexport_xd oracle aminds_build_identity)
add_test(NAME r0571_life COMMAND r0571_xd_life life ${AMINDS_R0521_ROM} 200)
add_test(NAME r0571_hash COMMAND test_xd_hash ${AMINDS_R0521_ROM} ${AMINDS_R0521_FLOPPY_DIR}/Wb13_1.adf
    "${AMINDS_R0521_FLOPPY_DIR}/Eon (The Black Lotus) B.adf" "${AMINDS_R0521_FLOPPY_DIR}/State of the Art (Spaceballs).adf")
set_tests_properties(r0571_life r0571_hash PROPERTIES DISABLED TRUE)
# R0592 (ADR-0097, RATIFIED by Francesco 2026-12-15; releases/R0592_Kickstart_From_SD/specs/kickstart_from_sd.txt section 13) - the Kickstart read from the card. The host
# tests: the known list (AT-1), the reader on FAT images (AT-2; one build with and one without AM_EXT_DRIVES), the machine from the reader's bytes against the machine from
# the path (AT-3; reads the ROM and the ADF in place, serialised on the timing lock), the board's ROM step text (AT-4, with its mutants) and the stop screen's geometry (AT-5,
# with its mutants). AT-4 and AT-5 are scripts that extract the board's own text at run time and compile it with the system compiler, as R0571's check_xd_boot.sh does.
set(R0592_TESTS ${CMAKE_SOURCE_DIR}/releases/R0592_Kickstart_From_SD/tests/host)
add_executable(test_kickstart_rom ${R0592_TESTS}/test_kickstart_rom.c src/hal/am_kickstart_rom.c)
target_include_directories(test_kickstart_rom PRIVATE src/hal include)
add_executable(test_ks_reader ${R0592_TESTS}/test_ks_reader.c src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c src/hal/am_kickstart_rom.c)
target_sources(test_ks_reader PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_ks_reader PRIVATE src/hal/rpi4 third_party/fatfs include src/hal)
target_link_options(test_ks_reader PRIVATE -Wl,--wrap=f_read)
target_compile_definitions(test_ks_reader PRIVATE AMINDS_KICKSTART=1 AMINDS_R0521_ROM="${AMINDS_R0521_ROM}"
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0592_ks_images"
    AM_STORAGE_TEST_GENERATOR="${R0592_TESTS}/make_ks_images.sh")
add_executable(test_ks_reader_xd ${R0592_TESTS}/test_ks_reader.c src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c src/hal/am_kickstart_rom.c)
target_sources(test_ks_reader_xd PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_ks_reader_xd PRIVATE src/hal/rpi4 third_party/fatfs include src/hal)
target_link_options(test_ks_reader_xd PRIVATE -Wl,--wrap=f_read)
target_compile_definitions(test_ks_reader_xd PRIVATE AMINDS_KICKSTART=1 AM_EXT_DRIVES=1 AMINDS_R0521_ROM="${AMINDS_R0521_ROM}"
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0592_ks_images_xd"
    AM_STORAGE_TEST_GENERATOR="${R0592_TESTS}/make_ks_images.sh")
add_executable(test_ks_determinism ${R0592_TESTS}/test_ks_determinism.c src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c src/hal/am_kickstart_rom.c)
target_sources(test_ks_determinism PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_ks_determinism PRIVATE src/hal/rpi4 third_party/fatfs include src/hal)
target_link_libraries(test_ks_determinism PRIVATE aminds_machine m)
target_compile_definitions(test_ks_determinism PRIVATE AMINDS_KICKSTART=1)
add_test(NAME r0592_known_list COMMAND test_kickstart_rom WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME r0592_reader COMMAND test_ks_reader)
add_test(NAME r0592_reader_xd COMMAND test_ks_reader_xd)
add_test(NAME r0592_determinism COMMAND flock -x /home/francesco/aminds-build/.timing.lock $<TARGET_FILE:test_ks_determinism>
    ${AMINDS_R0521_ROM} ${AMINDS_R0521_FLOPPY_DIR}/Wb13_1.adf 600 ${R0592_TESTS}/make_ks_images.sh ${CMAKE_BINARY_DIR}/r0592_ks_determinism)
add_test(NAME r0592_rom_step COMMAND bash ${R0592_TESTS}/check_ks_rom_step.sh ${AMINDS_R0521_ROM})
add_test(NAME r0592_stop_screen COMMAND bash ${R0592_TESTS}/check_stop_screen.sh)
add_test(NAME r0592_off_identity COMMAND flock -x /home/francesco/aminds-build/.timing.lock bash ${R0592_TESTS}/check_off_identity_r0592.sh ${CMAKE_SOURCE_DIR})
add_test(NAME r0592_fatfs COMMAND bash ${R0592_TESTS}/check_fatfs_r0592.sh)
add_test(NAME r0592_ks_boot COMMAND bash ${R0592_TESTS}/check_ks_boot.sh)
add_test(NAME r0592_ks_boot_mutants COMMAND bash ${R0592_TESTS}/check_ks_boot.sh --mutants)
add_test(NAME r0592_no_rom_in_tree COMMAND bash ${R0592_TESTS}/check_no_rom_in_tree_r0592.sh)
add_test(NAME r0592_guest_syntax COMMAND bash ${R0592_TESTS}/check_guest_syntax_r0592.sh)
add_test(NAME r0592_build_matrix COMMAND bash ${R0592_TESTS}/check_build_matrix_r0592.sh)
add_test(NAME r0592_frozen_layer COMMAND bash ${R0592_TESTS}/check_frozen_layer_r0592.sh)
add_test(NAME r0592_consumers COMMAND bash ${R0592_TESTS}/check_consumers_r0592.sh)
# R0572 (ADR-0086 Amendment A3 and ADR-0091 Amendment A1, RATIFIED by Francesco 2026-11-25, "a: ratifico (Recommended)"; releases/R0572_External_Drives_Menu/
# specs/external_drives_menu.txt section 14) - the F12 menu's four tabs on F1-F4, the drive light, the shipped image switched. The host tests: the menu unit's keys,
# rows and identity with R0569's composer (T-XD-KEYS, T-XD-ROWS, T-XD-IDENT), the light entry and the form function (T-XD-LIGHT (a), (b)), the board's own menu driver
# text extracted at build time (T-XD-TAKE, T-XD-LIGHT (d)), the font and the panel's render on the real driver (T-XD-FONT, T-XD-PANEL), the computed default
# (T-DEFAULT). The runs that build board images, read the ROM or the ADFs in place, the hot loop, the identity and the mutants are Gate 3 runs outside ctest,
# registered DISABLED and run by name, as R0570's and R0571's are. Appended after R0571's block, not adjacent to R0568's (spec 13.7).
set(R0572_TESTS ${CMAKE_SOURCE_DIR}/releases/R0572_External_Drives_Menu/tests/host)
add_executable(test_xd_menu ${R0572_TESTS}/test_xd_menu.c ${R0572_TESTS}/ref_xd_wrap.c src/hal/rpi4/am_disk_menu.c src/hal/am_input_port.c src/hal/rpi4/am_sha256.c)
target_include_directories(test_xd_menu PRIVATE include src/hal/rpi4 ${R0564_TESTS} ${R0572_TESTS})
target_link_libraries(test_xd_menu PRIVATE aminds_machine_xd)
target_compile_definitions(test_xd_menu PRIVATE R0572_TESTS_DIR="${R0572_TESTS}")
add_executable(test_xd_light ${R0572_TESTS}/test_xd_light.c src/hal/rpi4/am_disk_menu.c src/hal/am_input_port.c)
target_include_directories(test_xd_light PRIVATE include src/hal/rpi4 ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_xd_light PRIVATE aminds_machine_xd)
target_compile_options(test_xd_light PRIVATE -Wno-unused-variable)
set(R0572_XD_INC ${CMAKE_BINARY_DIR}/r0572_xd_menu.inc)
add_custom_command(OUTPUT ${R0572_XD_INC}
    COMMAND bash ${R0572_TESTS}/extract_xd_menu.sh ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0572_XD_INC}
    DEPENDS ${CMAKE_SOURCE_DIR}/src/hal/rpi4/main.c ${R0572_TESTS}/extract_xd_menu.sh ${R0571_TESTS}/extract_xd_driver.sh)
add_executable(test_xd_take ${R0572_TESTS}/test_xd_take.c src/hal/rpi4/am_disk_select.c src/hal/rpi4/am_disk_menu.c src/hal/am_input_port.c ${R0572_XD_INC} ${R0571_XD_LOAD_INC})
target_include_directories(test_xd_take PRIVATE src src/hal/rpi4 include ${R0572_TESTS} ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis ${CMAKE_BINARY_DIR})
target_link_libraries(test_xd_take PRIVATE aminds_machine_xd)
target_compile_options(test_xd_take PRIVATE -Wno-unused-function -Wno-unused-variable)
target_compile_definitions(test_xd_take PRIVATE AMINDS_DISK_MENU=1 XD_DRIVER_INC="r0572_xd_menu.inc" XD_LOAD_INC="r0571_xd_load.inc")
add_executable(test_xd_light_run ${R0572_TESTS}/test_xd_light_run.c src/hal/rpi4/am_disk_menu.c src/hal/am_input_port.c)
target_include_directories(test_xd_light_run PRIVATE include src/hal/rpi4 ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis)
target_link_libraries(test_xd_light_run PRIVATE aminds_machine_xd)
target_compile_options(test_xd_light_run PRIVATE -Wno-unused-variable)
add_test(NAME r0572_light_run COMMAND test_xd_light_run)
# the hash image's view of the same driver text: every unit's request is refused with its print (spec 5.1 (2); R-0070-SWAP)
add_executable(test_xd_take_hash ${R0572_TESTS}/test_xd_take.c src/hal/rpi4/am_disk_select.c src/hal/rpi4/am_disk_menu.c src/hal/am_input_port.c src/hal/am_input_record.c ${R0572_XD_INC} ${R0571_XD_LOAD_INC})
target_include_directories(test_xd_take_hash PRIVATE src src/hal/rpi4 include ${R0572_TESTS} ${CMAKE_SOURCE_DIR}/releases/R0462_Drive_And_Medium/docs/analysis ${CMAKE_BINARY_DIR})
target_link_libraries(test_xd_take_hash PRIVATE aminds_machine_xd)
target_compile_options(test_xd_take_hash PRIVATE -Wno-unused-function -Wno-unused-variable)
target_compile_definitions(test_xd_take_hash PRIVATE AMINDS_DISK_MENU=1 AMINDS_BOARD_HASH=1 XD_DRIVER_INC="r0572_xd_menu.inc" XD_LOAD_INC="r0571_xd_load.inc")
add_test(NAME r0572_take_hash COMMAND test_xd_take_hash)
add_test(NAME r0572_menu COMMAND test_xd_menu)
add_test(NAME r0572_light COMMAND test_xd_light)
add_test(NAME r0572_take COMMAND test_xd_take)
add_test(NAME r0572_panel COMMAND bash ${R0572_TESTS}/run_xd_panel_tests.sh)
add_test(NAME r0572_default COMMAND bash ${R0572_TESTS}/check_ext_drives_default.sh)
add_test(NAME r0572_mutants COMMAND bash ${R0572_TESTS}/mutate_r0572.sh ${CMAKE_SOURCE_DIR})
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0572_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
add_test(NAME r0572_hotloop COMMAND bash ${R0572_TESTS}/hotloop_r0572.sh)
set_tests_properties(r0572_mutants r0572_hotloop PROPERTIES DISABLED TRUE)
# R0573 (ADR-0093, ADR-0090 Amendment A3, ADR-0086 Amendment A4, RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)"; releases/R0573_USB_Keyboard/specs/usb_keyboard.md
# revision 5, section 14): T-ENC-K, T-CELLS, T-WIRE (with R0564's P1-P4 through the wire) and T-KBD, all host, each with AM_CORES_USB_KBD given to its own targets only (the root build never defines it).
set(R0573_TESTS ${CMAKE_SOURCE_DIR}/releases/R0573_USB_Keyboard/tests/host)
set(R0573_UNITS src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c)
set(R0573_HID src/hal/usbhid/am_hid_report.c src/hal/usbhid/am_hid_mount.c src/hal/usbhid/am_kbd_state.c src/hal/usbhid/am_packetizer.c
    src/hal/usbhid/am_keymap.c src/hal/usbhid/am_hostmap.c)
set(R0573_INPUT src/hal/am_input_bridge.c src/hal/am_input_port.c src/hal/am_input_record.c src/hal/rpi4/am_disk_select.c src/hal/rpi4/am_disk_menu.c)
find_package(Threads REQUIRED)
add_executable(test_usbk_encode ${R0573_TESTS}/test_usbk_encode.c ${R0568_FAKE} ${R0573_UNITS} src/hal/rpi4/usb_kbd.c ${R0573_HID})
target_compile_definitions(test_usbk_encode PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1)
target_include_directories(test_usbk_encode PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0568_TESTS})
add_executable(test_usbk_cells ${R0573_TESTS}/test_usbk_cells.c ${R0573_UNITS} ${R0573_HID} src/hal/am_input_bridge.c src/hal/am_input_port.c src/hal/rpi4/am_disk_select.c)
target_compile_definitions(test_usbk_cells PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1)
target_include_directories(test_usbk_cells PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0573_TESTS})
target_link_libraries(test_usbk_cells PRIVATE Threads::Threads)
add_executable(test_usbk_cells_off ${R0573_TESTS}/test_usbk_cells.c)          # the OFF compile: the block is R0568's 8,960 bytes
target_compile_definitions(test_usbk_cells_off PRIVATE USBH_HOST_FAKE=1)
target_include_directories(test_usbk_cells_off PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0573_TESTS})
add_executable(test_usbk_boot ${R0573_TESTS}/test_usbk_boot.c src/hal/rpi4/pcie_rpi4.c ${R0573_UNITS} src/hal/rpi4/usb_kbd.c ${R0573_HID})
target_compile_definitions(test_usbk_boot PRIVATE USBH_HOST_FAKE=1 USBP_HOST_FAKE=1 AM_CORES_USB_KBD=1)
target_compile_options(test_usbk_boot PRIVATE -Wno-unused-function)
target_include_directories(test_usbk_boot PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0573_TESTS} ${R0568_TESTS} ${R0567_TESTS})
target_link_libraries(test_usbk_boot PRIVATE Threads::Threads)
add_executable(test_usbk_wire ${R0573_TESTS}/test_usbk_wire.c ${R0573_UNITS} ${R0573_HID} ${R0573_INPUT})
target_compile_definitions(test_usbk_wire PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AMINDS_DISK_MENU=1)
target_include_directories(test_usbk_wire PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0573_TESTS})
add_executable(test_usbk_wire_off ${R0573_TESTS}/test_usbk_wire.c ${R0573_HID} ${R0573_INPUT})   # the OFF compile: the wire world is the shipped UART body
target_compile_definitions(test_usbk_wire_off PRIVATE AMINDS_DISK_MENU=1)
target_include_directories(test_usbk_wire_off PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0573_TESTS})
set(R0573_FILTER_INC ${CMAKE_BINARY_DIR}/r0573_test_dm_filter_wire.inc)
add_custom_command(OUTPUT ${R0573_FILTER_INC}
    COMMAND bash ${R0573_TESTS}/gen_usbk_filter.sh ${R0564_TESTS}/test_dm_filter.c ${R0573_FILTER_INC}
    DEPENDS ${R0564_TESTS}/test_dm_filter.c ${R0573_TESTS}/gen_usbk_filter.sh)
add_executable(test_usbk_filter ${R0573_TESTS}/test_usbk_filter.c ${R0573_FILTER_INC} src/hal/am_input_bridge.c src/hal/am_input_port.c src/hal/am_input_record.c
    src/hal/rpi4/am_disk_select.c src/hal/rpi4/am_disk_menu.c)
set_source_files_properties(${R0573_FILTER_INC} PROPERTIES HEADER_FILE_ONLY TRUE)
target_compile_definitions(test_usbk_filter PRIVATE AM_CORES_USB_KBD=1 AMINDS_DISK_MENU=1 WF_INC="${R0573_FILTER_INC}")
target_include_directories(test_usbk_filter PRIVATE src/hal/rpi4 include ${R0564_TESTS} ${R0573_TESTS})
add_test(NAME r0573_enc COMMAND test_usbk_encode)
add_test(NAME r0573_cells COMMAND test_usbk_cells)
add_test(NAME r0573_cells_off COMMAND test_usbk_cells_off)
add_test(NAME r0573_cells_core0 COMMAND test_usbk_boot)
add_test(NAME r0573_wire COMMAND test_usbk_wire)
add_test(NAME r0573_wire_off COMMAND test_usbk_wire_off)
add_test(NAME r0573_wire_filter COMMAND test_usbk_filter)
# R0573 Gate 3b (spec section 21 N-8): T-PREINIT, the wire before kbd_input_init; one process a scenario (the module state before the init is the boards own)
add_executable(test_usbk_preinit ${R0573_TESTS}/test_usbk_preinit.c ${R0573_UNITS} ${R0573_HID} ${R0573_INPUT})
target_compile_definitions(test_usbk_preinit PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AMINDS_DISK_MENU=1)
target_include_directories(test_usbk_preinit PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0573_TESTS})
add_test(NAME r0573_preinit_a COMMAND test_usbk_preinit a)
add_test(NAME r0573_preinit_b COMMAND test_usbk_preinit b)
set_tests_properties(r0573_cells r0573_cells_core0 r0573_wire_filter PROPERTIES TIMEOUT 600)
add_executable(r0573_test_usbk_glue ${R0573_TESTS}/test_usbk_glue.c
    ${R0573_TESTS}/fake_xhc_k.c ${R0573_TESTS}/fake_hub_k.c ${R0573_TESTS}/fake_dev_k.c
    src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c src/hal/rpi4/usb_kbd.c
    src/hal/usbhid/am_hid_report.c src/hal/usbhid/am_kbd_state.c src/hal/usbhid/am_packetizer.c src/hal/usbhid/am_hid_mount.c
    src/hal/usbhid/am_keymap.c src/hal/usbhid/am_hostmap.c src/hal/am_input_bridge.c)
target_compile_definitions(r0573_test_usbk_glue PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1)
target_compile_options(r0573_test_usbk_glue PRIVATE -Wno-unused-function)
target_include_directories(r0573_test_usbk_glue PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0573_TESTS})
add_test(NAME r0573_kbd COMMAND r0573_test_usbk_glue)
set_tests_properties(r0573_kbd PROPERTIES TIMEOUT 600)
add_test(NAME r0573_k_names COMMAND bash ${R0573_TESTS}/check_kbd_names.sh)
add_test(NAME r0573_k_names_selftest COMMAND bash ${R0573_TESTS}/check_kbd_names.sh --selftest)
add_test(NAME r0573_drain COMMAND bash ${R0573_TESTS}/check_kbd_drain.sh)
add_test(NAME r0573_drain_selftest COMMAND bash ${R0573_TESTS}/check_kbd_drain.sh --selftest)
add_test(NAME r0573_mutants COMMAND bash ${R0573_TESTS}/mutate_usbkbd.sh ${CMAKE_SOURCE_DIR})
set_tests_properties(r0573_mutants PROPERTIES DISABLED TRUE)
add_test(NAME r0573_capture_order COMMAND bash ${R0573_TESTS}/check_kbd_capture_order.sh ${CMAKE_SOURCE_DIR})
add_test(NAME r0573_capture_order_selftest COMMAND bash ${R0573_TESTS}/check_kbd_capture_order.sh --selftest ${CMAKE_SOURCE_DIR})
# R0574 (ADR-0090 Amendment A4, ADR-0093 Amendment A1, spec revision 3, N-3; RATIFIED 2026-11-26 and 2026-11-29): the host tests of set A (tests first; the code fork integrates this block into the root
# CMakeLists.txt after R0573's block, as R0573's cmake_block_*.txt were). Each target gives AM_CORES_USB_PTR (with AM_CORES_USB_KBD) to itself only (the root build never defines it).
# T-PADREP and T-MOUSE test UNEDITED units (they pass on the base); T-PTT, the usbh_named clause, T-WIRE-P and T-CELLS-P need the code (tests/host/INTERFACE_NOTES_A.txt).
set(R0574_TESTS ${CMAKE_SOURCE_DIR}/releases/R0574_USB_Mouse_Joystick/tests/host)
set(R0574_UNITS src/hal/usbhid/am_mouse_report.c src/hal/usbhid/am_pad_report.c src/hal/usbhid/am_hid_descriptor.c src/hal/usbhid/am_pad_quirk.c)
add_executable(test_ptr_padrep ${R0574_TESTS}/test_ptr_padrep.c src/hal/usbhid/am_hid_descriptor.c src/hal/usbhid/am_pad_quirk.c src/hal/usbhid/am_pad_report.c)
target_include_directories(test_ptr_padrep PRIVATE src/hal/usbhid include)
add_executable(test_ptr_mouse ${R0574_TESTS}/test_ptr_mouse.c src/hal/usbhid/am_mouse_report.c)
target_include_directories(test_ptr_mouse PRIVATE src/hal/usbhid include)
add_executable(test_ptr_ptt ${R0574_TESTS}/test_ptr_ptt.c src/hal/rpi4/pcie_rpi4.c ${R0573_UNITS} src/hal/rpi4/usb_kbd.c src/hal/rpi4/usb_ptr.c ${R0573_HID} ${R0574_UNITS})
target_compile_definitions(test_ptr_ptt PRIVATE USBH_HOST_FAKE=1 USBP_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1)
target_compile_options(test_ptr_ptt PRIVATE -Wno-unused-function)
target_include_directories(test_ptr_ptt PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS} ${R0568_TESTS} ${R0567_TESTS})
target_link_libraries(test_ptr_ptt PRIVATE Threads::Threads)
add_executable(test_ptr_named ${R0574_TESTS}/test_ptr_named.c src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_hub.c src/hal/rpi4/usb_kbd.c src/hal/rpi4/usb_ptr.c ${R0573_HID} ${R0574_UNITS})
target_compile_definitions(test_ptr_named PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1)
target_compile_options(test_ptr_named PRIVATE -Wno-unused-function)
target_include_directories(test_ptr_named PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS})
add_executable(test_ptr_wire ${R0574_TESTS}/test_ptr_wire.c ${R0573_UNITS} src/hal/rpi4/usb_ptr.c ${R0573_HID} ${R0573_INPUT} ${R0574_UNITS})
target_compile_definitions(test_ptr_wire PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AMINDS_DISK_MENU=1)
target_compile_options(test_ptr_wire PRIVATE -Wno-unused-function)
target_include_directories(test_ptr_wire PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS} ${R0573_TESTS})
add_executable(test_ptr_cells ${R0574_TESTS}/test_ptr_cells.c ${R0573_UNITS} src/hal/rpi4/usb_ptr.c ${R0573_HID} ${R0573_INPUT} ${R0574_UNITS})
target_compile_definitions(test_ptr_cells PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AMINDS_DISK_MENU=1)
target_compile_options(test_ptr_cells PRIVATE -Wno-unused-function)
target_include_directories(test_ptr_cells PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS} ${R0573_TESTS})
add_test(NAME r0574_padrep COMMAND test_ptr_padrep)
add_test(NAME r0574_mouse COMMAND test_ptr_mouse)
add_test(NAME r0574_ptt COMMAND test_ptr_ptt)
add_test(NAME r0574_named COMMAND test_ptr_named)
add_test(NAME r0574_wire COMMAND test_ptr_wire)
add_test(NAME r0574_cells COMMAND test_ptr_cells)
set_tests_properties(r0574_wire r0574_cells PROPERTIES TIMEOUT 600)
# the verify chain's COMMAND lines (echo texts: no apostrophes, no parentheses, no shell metacharacters):
#    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-PADREP - the pad report decoder against every typed vector of MJ-7.8..."
#    COMMAND $<TARGET_FILE:test_ptr_padrep>
#    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-MOUSE - the mouse converter on recorded boot reports..."
#    COMMAND $<TARGET_FILE:test_ptr_mouse>
#    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-PTT - the pad table cell, core 0s order, core 3s reading, stat.pt seqlock, the named identity..."
#    COMMAND $<TARGET_FILE:test_ptr_ptt>
#    COMMAND $<TARGET_FILE:test_ptr_named>
#    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-WIRE-P - the wire against the UART path for the mouse and the pad..."
#    COMMAND $<TARGET_FILE:test_ptr_wire>
#    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-CELLS-P - the ring with three producers, the shared publisher, the N-3 reserve..."
#    COMMAND $<TARGET_FILE:test_ptr_cells>

# R0574 (ADR-0090 Amendment A4, ADR-0093 Amendment A1, RATIFIED 2026-11-26; N-3 RATIFIED 2026-11-29): T-PTR, set B (releases/R0574_USB_Mouse_Joystick/tests/host). FRAGMENT: the code fork integrates it after the
# R0573 block of the root CMakeLists.txt and adds r0574_ptr, r0574_ptr_tags to verify's COMMAND chain (echo texts without apostrophes, parentheses or other shell metacharacters) and DEPENDS line.
set(R0574_TESTS ${CMAKE_SOURCE_DIR}/releases/R0574_USB_Mouse_Joystick/tests/host)
set(R0574_GLUE_COMMON ${R0574_TESTS}/usbp_chipset_stubs.c ${R0574_TESTS}/fake_xhc_p.c ${R0574_TESTS}/fake_hub_p.c ${R0574_TESTS}/fake_dev_p.c
    src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c src/hal/rpi4/usb_kbd.c src/hal/rpi4/usb_ptr.c
    src/hal/usbhid/am_hid_report.c src/hal/usbhid/am_kbd_state.c src/hal/usbhid/am_packetizer.c src/hal/usbhid/am_hid_mount.c
    src/hal/usbhid/am_keymap.c src/hal/usbhid/am_hostmap.c src/hal/usbhid/am_hid_descriptor.c src/hal/usbhid/am_pad_quirk.c src/hal/usbhid/am_pad_report.c
    src/hal/am_input_bridge.c src/machine/am_pointing_model.c)
add_executable(r0574_test_usbp_glue ${R0574_TESTS}/test_usbp_glue.c ${R0574_GLUE_COMMON} src/hal/usbhid/am_mouse_report.c)
target_compile_definitions(r0574_test_usbp_glue PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1)
target_compile_options(r0574_test_usbp_glue PRIVATE -Wno-unused-function)
target_include_directories(r0574_test_usbp_glue PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0574_TESTS})
add_test(NAME r0574_ptr COMMAND r0574_test_usbp_glue)
set_tests_properties(r0574_ptr PROPERTIES TIMEOUT 600)
# K8's table: the same glue linked against the TAGGING fakes of the mouse unit (am_mouse_report.c is NOT linked; test_usbp_glue.c defines init, feed and floor under USBP_TAGS)
add_executable(r0574_test_usbp_tags ${R0574_TESTS}/test_usbp_glue.c ${R0574_GLUE_COMMON})
target_compile_definitions(r0574_test_usbp_tags PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 USBP_TAGS=1)
target_compile_options(r0574_test_usbp_tags PRIVATE -Wno-unused-function)
target_include_directories(r0574_test_usbp_tags PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0574_TESTS})
add_test(NAME r0574_ptr_tags COMMAND r0574_test_usbp_tags)
# R0574 N-4 (R-USB-EPRESET-IDX; RATIFIED by his answer "a: dentro R0574, ora (Recommended)", 2026-11-30): T-EPRESET, the pipe index of the endpoint reset on pipes 2 and 3 (fake_dev_p.c ep_err_*, DK_MIXKP, DK_MIXPK)
add_executable(r0574_test_epreset ${R0574_TESTS}/test_ptr_epreset.c ${R0574_GLUE_COMMON} src/hal/usbhid/am_mouse_report.c)
target_compile_definitions(r0574_test_epreset PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1)
target_compile_options(r0574_test_epreset PRIVATE -Wno-unused-function)
target_include_directories(r0574_test_epreset PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0574_TESTS})
add_test(NAME r0574_epreset COMMAND r0574_test_epreset)
set_tests_properties(r0574_epreset PROPERTIES TIMEOUT 600)
# verify's chain, two lines to add (no apostrophes, no parentheses):
#   COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-PTR - the mouse and joystick glue against the fake xHCI: mouse, pad, named device, room tests, slot, DEAD, pre-init reserve..."
#   COMMAND $<TARGET_FILE:r0574_test_usbp_glue>
#   COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-PTR tags - the mouse units callback is one..."
#   COMMAND $<TARGET_FILE:r0574_test_usbp_tags>

# R0574 MJ-13.1 T-KBD-R and T-CELLS-R: R0573's own T-KBD and T-CELLS RE-RUN UNCHANGED (their files are not edited) on the candidate - the macro AM_CORES_USB_PTR defined, usb_ptr.c and the
# four pointing units linked (the glue calls them) - with their keyboard-only expectations: the proof that the publisher change of MJ-8.3 preserves the keyboard.
add_executable(r0574_test_usbk_glue_r ${R0573_TESTS}/test_usbk_glue.c
    ${R0573_TESTS}/fake_xhc_k.c ${R0573_TESTS}/fake_hub_k.c ${R0573_TESTS}/fake_dev_k.c
    src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c src/hal/rpi4/usb_kbd.c src/hal/rpi4/usb_ptr.c
    src/hal/usbhid/am_hid_report.c src/hal/usbhid/am_kbd_state.c src/hal/usbhid/am_packetizer.c src/hal/usbhid/am_hid_mount.c
    src/hal/usbhid/am_keymap.c src/hal/usbhid/am_hostmap.c src/hal/am_input_bridge.c ${R0574_UNITS})
target_compile_definitions(r0574_test_usbk_glue_r PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1)
target_compile_options(r0574_test_usbk_glue_r PRIVATE -Wno-unused-function)
target_include_directories(r0574_test_usbk_glue_r PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0573_TESTS})
add_test(NAME r0574_kbd_r COMMAND r0574_test_usbk_glue_r)
set_tests_properties(r0574_kbd_r PROPERTIES TIMEOUT 600)
set(R0574_CELLS_R_SRC ${CMAKE_BINARY_DIR}/r0574_test_usbk_cells_r.c)
add_custom_command(OUTPUT ${R0574_CELLS_R_SRC}
    COMMAND bash ${R0574_TESTS}/gen_usbk_cells_r.sh ${R0573_TESTS}/test_usbk_cells.c ${R0574_CELLS_R_SRC}
    DEPENDS ${R0573_TESTS}/test_usbk_cells.c ${R0574_TESTS}/gen_usbk_cells_r.sh)
add_executable(r0574_test_usbk_cells_r ${R0574_CELLS_R_SRC} ${R0573_UNITS} ${R0573_HID} src/hal/rpi4/usb_ptr.c ${R0574_UNITS} src/hal/am_input_bridge.c src/hal/am_input_port.c src/hal/rpi4/am_disk_select.c)
target_compile_definitions(r0574_test_usbk_cells_r PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1)
target_include_directories(r0574_test_usbk_cells_r PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0573_TESTS})
target_link_libraries(r0574_test_usbk_cells_r PRIVATE Threads::Threads)
add_test(NAME r0574_cells_r COMMAND r0574_test_usbk_cells_r)
set_tests_properties(r0574_cells_r PROPERTIES TIMEOUT 600)
# R0574 Gate 3 (I1): the reader against the real printer
add_executable(test_ptr_fmt ${R0574_TESTS}/test_ptr_fmt.c src/hal/rpi4/pcie_rpi4.c ${R0573_UNITS} src/hal/rpi4/usb_kbd.c src/hal/rpi4/usb_ptr.c ${R0573_HID} ${R0574_UNITS})
target_compile_definitions(test_ptr_fmt PRIVATE USBH_HOST_FAKE=1 USBP_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1)
target_compile_options(test_ptr_fmt PRIVATE -Wno-unused-function)
target_include_directories(test_ptr_fmt PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS} ${R0568_TESTS} ${R0567_TESTS})
target_link_libraries(test_ptr_fmt PRIVATE Threads::Threads)
add_test(NAME r0574_reader_fmt COMMAND python3 -I ${R0574_TESTS}/check_reader_fmt.py $<TARGET_FILE:test_ptr_fmt> ${CMAKE_SOURCE_DIR}/releases/R0574_USB_Mouse_Joystick/tests/target)
# R0576 (ADR-0090 Amendment A5, ADR-0093 Amendment A2, RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)"; specs/usb_other_pads.md revision 5, OP-15): the host tests, R0576's own
# (releases/R0576_USB_Other_Pads/tests/host). T-SEL, T-PROJ, T-CPRO-EQ, T-PADREP-X, T-RECV on the Pi-only selection over the UNEDITED walk; the model cross-check (FPJ: the C piece against
# docs/gate1/rdesc_check.py, the corpus, the receiver's two descriptors and a seeded fuzz); T-PADGLUE, T-WIRE-PAD, T-CELLS-PA against the fake xHCI as R0574 extended it (R0574's files, not
# edited) with R0576's copy of the device model (fake_dev_x.c); the sitting's reader with its self-test and injections. Integrated from tests/host/cmake_block_pad.txt by the code commit; the verify
# COMMAND lines and the DEPENDS entries below.
set(R0576_TESTS ${CMAKE_SOURCE_DIR}/releases/R0576_USB_Other_Pads/tests/host)
set(R0576_SEL_UNITS src/hal/rpi4/am_hid_select.c src/hal/usbhid/am_hid_descriptor.c src/hal/usbhid/am_pad_report.c src/hal/usbhid/am_pad_quirk.c)
add_executable(r0576_test_pad_sel ${R0576_TESTS}/test_pad_sel.c ${R0576_SEL_UNITS})
target_compile_options(r0576_test_pad_sel PRIVATE -Wno-unused-function)
target_include_directories(r0576_test_pad_sel PRIVATE src/hal/rpi4 src/hal/usbhid ${R0576_TESTS})
add_test(NAME r0576_sel COMMAND r0576_test_pad_sel sel)
add_test(NAME r0576_proj COMMAND r0576_test_pad_sel proj)
add_test(NAME r0576_cpro_eq COMMAND r0576_test_pad_sel cpro)
add_test(NAME r0576_padrep_x COMMAND r0576_test_pad_sel padrep)
add_test(NAME r0576_recv COMMAND r0576_test_pad_sel recv)
add_executable(r0576_pad_xcheck ${R0576_TESTS}/pad_xcheck.c ${R0576_SEL_UNITS})
target_compile_options(r0576_pad_xcheck PRIVATE -Wno-unused-function)
target_include_directories(r0576_pad_xcheck PRIVATE src/hal/rpi4 src/hal/usbhid ${R0576_TESTS})
add_test(NAME r0576_model_xcheck COMMAND python3 -I ${R0576_TESTS}/check_pad_model.py $<TARGET_FILE:r0576_pad_xcheck> ${CMAKE_SOURCE_DIR}/releases/R0576_USB_Other_Pads/docs/gate1/rdesc_check.py --fuzz 20000)
set(R0576_GLUE ${R0574_TESTS}/usbp_chipset_stubs.c ${R0574_TESTS}/fake_xhc_p.c ${R0574_TESTS}/fake_hub_p.c ${R0576_TESTS}/fake_dev_x.c
    src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c src/hal/rpi4/usb_kbd.c src/hal/rpi4/usb_ptr.c src/hal/rpi4/am_hid_select.c
    src/hal/usbhid/am_hid_report.c src/hal/usbhid/am_kbd_state.c src/hal/usbhid/am_packetizer.c src/hal/usbhid/am_hid_mount.c src/hal/usbhid/am_keymap.c src/hal/usbhid/am_hostmap.c
    src/hal/usbhid/am_hid_descriptor.c src/hal/usbhid/am_pad_quirk.c src/hal/usbhid/am_pad_report.c src/hal/usbhid/am_mouse_report.c src/hal/am_input_bridge.c src/machine/am_pointing_model.c)
add_executable(r0576_test_pad_glue ${R0576_TESTS}/test_pad_glue.c ${R0576_GLUE})
target_compile_definitions(r0576_test_pad_glue PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1)
target_compile_options(r0576_test_pad_glue PRIVATE -Wno-unused-function)
target_include_directories(r0576_test_pad_glue PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0576_TESTS} ${R0574_TESTS})
add_test(NAME r0576_padglue COMMAND r0576_test_pad_glue glue)
add_test(NAME r0576_wire_pad COMMAND r0576_test_pad_glue wire)
add_test(NAME r0576_cells_pa COMMAND r0576_test_pad_glue cells)
set_tests_properties(r0576_padglue r0576_wire_pad r0576_cells_pa PROPERTIES TIMEOUT 900)
# R0576 OP-15.1 (T-ID's last line, AT-5): R0574's T-PTT, T-WIRE-P, T-KBD-R, T-CELLS-R and T-PTR RE-RUN on the PAD-ON candidate - R0574's and R0573's files NOT edited, built here with
# AM_CORES_USB_PAD=1 and am_hid_select.c linked; their expectations stand except the clauses OP-13 amends, each amended assertion edited where it lives, by name (docs/gate3_record.txt).
add_executable(r0576_test_ptr_ptt_r ${R0574_TESTS}/test_ptr_ptt.c src/hal/rpi4/pcie_rpi4.c ${R0573_UNITS} src/hal/rpi4/usb_kbd.c src/hal/rpi4/usb_ptr.c src/hal/rpi4/am_hid_select.c ${R0573_HID} ${R0574_UNITS})
target_compile_definitions(r0576_test_ptr_ptt_r PRIVATE USBH_HOST_FAKE=1 USBP_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1)
target_compile_options(r0576_test_ptr_ptt_r PRIVATE -Wno-unused-function)
target_include_directories(r0576_test_ptr_ptt_r PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS} ${R0568_TESTS} ${R0567_TESTS})
target_link_libraries(r0576_test_ptr_ptt_r PRIVATE Threads::Threads)
add_test(NAME r0576_ptt_r COMMAND r0576_test_ptr_ptt_r)
add_executable(r0576_test_ptr_wire_r ${R0574_TESTS}/test_ptr_wire.c ${R0573_UNITS} src/hal/rpi4/usb_ptr.c src/hal/rpi4/am_hid_select.c ${R0573_HID} ${R0573_INPUT} ${R0574_UNITS})
target_compile_definitions(r0576_test_ptr_wire_r PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1 AMINDS_DISK_MENU=1)
target_compile_options(r0576_test_ptr_wire_r PRIVATE -Wno-unused-function)
target_include_directories(r0576_test_ptr_wire_r PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS} ${R0573_TESTS})
add_test(NAME r0576_wire_p_r COMMAND r0576_test_ptr_wire_r)
add_executable(r0576_test_usbk_glue_r ${R0573_TESTS}/test_usbk_glue.c ${R0573_TESTS}/fake_xhc_k.c ${R0573_TESTS}/fake_hub_k.c ${R0573_TESTS}/fake_dev_k.c
    src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c src/hal/rpi4/usb_kbd.c src/hal/rpi4/usb_ptr.c src/hal/rpi4/am_hid_select.c
    src/hal/usbhid/am_hid_report.c src/hal/usbhid/am_kbd_state.c src/hal/usbhid/am_packetizer.c src/hal/usbhid/am_hid_mount.c
    src/hal/usbhid/am_keymap.c src/hal/usbhid/am_hostmap.c src/hal/am_input_bridge.c ${R0574_UNITS})
target_compile_definitions(r0576_test_usbk_glue_r PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1)
target_compile_options(r0576_test_usbk_glue_r PRIVATE -Wno-unused-function)
target_include_directories(r0576_test_usbk_glue_r PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0573_TESTS})
add_test(NAME r0576_kbd_r COMMAND r0576_test_usbk_glue_r)
add_executable(r0576_test_usbk_cells_r ${R0574_CELLS_R_SRC} ${R0573_UNITS} ${R0573_HID} src/hal/rpi4/usb_ptr.c src/hal/rpi4/am_hid_select.c ${R0574_UNITS} src/hal/am_input_bridge.c src/hal/am_input_port.c src/hal/rpi4/am_disk_select.c)
target_compile_definitions(r0576_test_usbk_cells_r PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1)
target_include_directories(r0576_test_usbk_cells_r PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0573_TESTS})
target_link_libraries(r0576_test_usbk_cells_r PRIVATE Threads::Threads)
add_test(NAME r0576_cells_r COMMAND r0576_test_usbk_cells_r)
add_executable(r0576_test_usbp_glue_r ${R0574_TESTS}/test_usbp_glue.c ${R0574_GLUE_COMMON} src/hal/rpi4/am_hid_select.c src/hal/usbhid/am_mouse_report.c)
target_compile_definitions(r0576_test_usbp_glue_r PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1)
target_compile_options(r0576_test_usbp_glue_r PRIVATE -Wno-unused-function)
target_include_directories(r0576_test_usbp_glue_r PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0574_TESTS})
add_test(NAME r0576_ptr_r COMMAND r0576_test_usbp_glue_r)
set_tests_properties(r0576_ptt_r r0576_wire_p_r r0576_kbd_r r0576_cells_r r0576_ptr_r PROPERTIES TIMEOUT 900)
# R0576 (ADR-0090 A5, ADR-0093 A2, RATIFIED by Francesco 2026-11-30; specs/usb_other_pads.md OP-15.1 T-READER, AT-5): the sitting's reader and its injections, and the reader against the REAL printer
# (usb_boot.c built with AM_CORES_USB_PAD, by inclusion through R0568's test_usb0_boot.c, as R0574's test_ptr_fmt). Integrated from tests/host/cmake_block_pad_reader.txt after R0576's block
# (R0576_TESTS is set there; R0573_UNITS, R0573_HID, R0574_UNITS, R0568_TESTS, R0567_TESTS, R0574_TESTS are set by the earlier blocks), the add_test lines with it, and the three COMMAND lines below
# in verify's chain with r0576_test_pad_fmt on its DEPENDS line (and in check_usbhid_move.sh's M5 target list: it names src/hal/usbhid).
set(R0576_TARGET ${CMAKE_SOURCE_DIR}/releases/R0576_USB_Other_Pads/tests/target)
add_executable(r0576_test_pad_fmt ${R0576_TESTS}/test_pad_fmt.c src/hal/rpi4/pcie_rpi4.c ${R0573_UNITS} src/hal/rpi4/usb_kbd.c src/hal/rpi4/usb_ptr.c src/hal/rpi4/am_hid_select.c ${R0573_HID} ${R0574_UNITS})
target_compile_definitions(r0576_test_pad_fmt PRIVATE USBH_HOST_FAKE=1 USBP_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1)
target_compile_options(r0576_test_pad_fmt PRIVATE -Wno-unused-function)
target_include_directories(r0576_test_pad_fmt PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS} ${R0568_TESTS} ${R0567_TESTS})
target_link_libraries(r0576_test_pad_fmt PRIVATE Threads::Threads)
add_test(NAME r0576_reader_fmt COMMAND python3 -I ${R0576_TESTS}/check_reader_fmt_pad.py $<TARGET_FILE:r0576_test_pad_fmt> ${R0576_TARGET})
add_test(NAME r0576_reader_selftest COMMAND python3 -I -B ${R0576_TARGET}/read_s4.py --selftest)
add_test(NAME r0576_reader_injections COMMAND python3 -I -B ${R0576_TARGET}/inject_s4.py)
set_tests_properties(r0576_reader_selftest r0576_reader_injections PROPERTIES TIMEOUT 900)
# R0576's mutants (they exit 1 while the three argued survivors of docs/gate3/mutants_run2.txt live) and T-ID (it builds eighteen images and reads the Kickstart ROM in place): registered DISABLED, as
# R0574's and R0572's are, and run by name.
add_test(NAME r0576_mutants COMMAND bash ${R0576_TESTS}/mutate_usbpad.sh ${CMAKE_SOURCE_DIR})
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0576_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
set_tests_properties(r0576_mutants PROPERTIES DISABLED TRUE)
# R0577 (ADR-0090 A6, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md revision 2b, DS-8.5, DS-8.6): T-WIRE-H and T-HU-CAP. To be integrated into the
# root CMakeLists.txt after R0576's blocks (R0573_TESTS, R0573_UNITS, R0573_HID, R0573_INPUT, R0574_TESTS, R0574_UNITS are set by the earlier blocks). Built and run in scratch at Gate 3
# by gcc with these exact sources, definitions and include directories (the root's -std=c17 -Wall -Wextra -Werror; the -Wframe-larger-than guard).
#   T-WIRE-H: ONE source compiled twice - the H+U input path (the wire body, the core-3 glue) and the H input path (the UART body, the Pico's units) - each with the hash image's record
#   sink (kbd_input.c under AMINDS_BOARD_HASH; AMINDS_KICKSTART for guest.h's declarations) and the board's own board_hash.c; compare_wire_h.py runs both and compares the UART
#   captures byte for byte. R0573's T-WIRE (test_usbk_wire, test_usbk_wire_off) is re-run unchanged by the verify as before.
#   T-HU-CAP: the real tools/board_compare.sh through board_compare_exit.sh on synthetic H+U captures whose record lines are the wire build's; `oracle fnv` the real oracle.
#   The mutants (11; they build with gcc in a scratch copy, about 20 s): registered, run by name.
set(R0577_TESTS ${CMAKE_SOURCE_DIR}/releases/R0577_USB_Default_Switch/tests/host)
add_executable(r0577_test_wire_h ${R0577_TESTS}/test_wire_h.c ${R0573_UNITS} src/hal/rpi4/usb_ptr.c src/hal/rpi4/am_hid_select.c ${R0573_HID} ${R0573_INPUT} ${R0574_UNITS} src/hal/rpi4/board_hash.c)
target_compile_definitions(r0577_test_wire_h PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1 AMINDS_DISK_MENU=1 AMINDS_BOARD_HASH=1 AMINDS_KICKSTART=1)
target_compile_options(r0577_test_wire_h PRIVATE -Wno-unused-function)
target_include_directories(r0577_test_wire_h PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS} ${R0573_TESTS})
add_executable(r0577_test_wire_h_uart ${R0577_TESTS}/test_wire_h.c ${R0573_HID} ${R0573_INPUT} ${R0574_UNITS} src/hal/rpi4/board_hash.c)   # the UART body: no USB unit, no AM_CORES_USB*
target_compile_definitions(r0577_test_wire_h_uart PRIVATE AMINDS_DISK_MENU=1 AMINDS_BOARD_HASH=1 AMINDS_KICKSTART=1)
target_compile_options(r0577_test_wire_h_uart PRIVATE -Wno-unused-function)
target_include_directories(r0577_test_wire_h_uart PRIVATE src/hal/rpi4 src/hal/usbhid include ${R0574_TESTS} ${R0573_TESTS})
add_test(NAME r0577_wire_h COMMAND python3 -I -B ${R0577_TESTS}/compare_wire_h.py $<TARGET_FILE:r0577_test_wire_h> $<TARGET_FILE:r0577_test_wire_h_uart>)
add_test(NAME r0577_hu_cap COMMAND python3 -I -B ${R0577_TESTS}/check_hu_cap.py $<TARGET_FILE:r0577_test_wire_h> $<TARGET_FILE:oracle>)
add_test(NAME r0577_wire_h_mutants COMMAND bash ${R0577_TESTS}/mutate_wire_h.sh ${CMAKE_SOURCE_DIR} $<TARGET_FILE:oracle>)
set_tests_properties(r0577_wire_h_mutants PROPERTIES DISABLED TRUE)
# R0577 (ADR-0090 A6, ADR-0091 A2, ADR-0086 A6, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md revision 2b, DS-8.8 T-READ3, DS-11.2 (6) T-QTEXT, AT-5):
# the sitting's reader read_s3.py (both boots), its self-test and its injections (every foreseen failure of the sitting S3, the three Gate 2 rounds' cases, DS-11.5's rows by name, R0576's and
# R0574's boot-1 injections that still apply), and T-QTEXT (the q1-q16 and h1-h8 sentences equal in the reader, the plan and the run sheet, all positive). Python only: no build target.
# To integrate after R0576's block (anywhere among the add_test lines), and the three COMMAND lines into verify's chain (e.g. after R0576's T-READER lines).
set(R0577_TARGET ${CMAKE_SOURCE_DIR}/releases/R0577_USB_Default_Switch/tests/target)
add_test(NAME r0577_reader_selftest COMMAND python3 -I -B ${R0577_TARGET}/read_s3.py --selftest)
add_test(NAME r0577_reader_injections COMMAND python3 -I -B ${R0577_TARGET}/inject_s3.py)
add_test(NAME r0577_reader_qtext COMMAND python3 -I -B ${R0577_TARGET}/read_s3.py --qtext)
set_tests_properties(r0577_reader_selftest r0577_reader_injections PROPERTIES TIMEOUT 900)
# R0577 (ADR-0090 Amendment A6, ADR-0091 Amendment A2, ADR-0086 Amendment A6, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md revision 2b, section 8, AT-1..AT-5):
# THE DEFAULT SWITCH. T-DEFAULT (the computed defaults of the four USB options, S's eighteen terms and its closed world S-CW, the configure matrix, the stale directory), T-HU-REFUSALS (the hash image with the
# host and the refusals that matter to the new defaults) and T-RP's configure part (a) - configure only, enabled and in verify. T-RP's full part (the RP2040 image built twice and cmp-identical to
# kernel8-r0575-shipped.img), T-ID (it builds about thirty images and reads the Kickstart ROM in place), T-HU-ELF (it reads a finished H+U build) and the mutants: registered DISABLED, run by name, as
# R0576's identity and mutants are.
add_test(NAME r0577_default COMMAND bash ${R0577_TESTS}/check_default_switch.sh)
add_test(NAME r0577_hu_refusals COMMAND bash ${R0577_TESTS}/check_hu_refusals.sh ${CMAKE_SOURCE_DIR})
add_test(NAME r0577_rp_cfg COMMAND bash ${R0577_TESTS}/check_rp_identity.sh --cfg)
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0577_rp_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0577_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
add_test(NAME r0577_hu_elf COMMAND bash ${R0577_TESTS}/check_hu_elf.sh ${CMAKE_BINARY_DIR}/r0577-images/build/h-1 ${CMAKE_BINARY_DIR}/r0577-images/build/rp-1/aminds_rpi4_boot.elf --pair ${CMAKE_BINARY_DIR}/r0577-images/build/f-1)
add_test(NAME r0577_mutants COMMAND bash ${R0577_TESTS}/mutate_r0577.sh ${CMAKE_SOURCE_DIR})
set_tests_properties(r0577_hu_elf r0577_mutants PROPERTIES DISABLED TRUE)
set_tests_properties(r0577_default r0577_hu_refusals PROPERTIES TIMEOUT 900)
# R0578 (ADR-0034 Amendment A3, ADR-0093 Amendment A3, ADR-0090 Amendment A7, ADR-0068 Amendment A3, ADR-0086 Amendment A7, ADR-0069 Amendment A2, RATIFIED by Francesco 2026-12-03,
# "a: ratifico (Recommended)"; releases/R0578_USB_Two_Players/specs/usb_two_players.txt revision 4, TP-3.7, section 10): TWO USB JOYSTICKS AS TWO PLAYERS. THE HOST VARIANTS (TP-3.7): the
# model, the bridge, the port, the record and the menu compiled a second time with AM_CORES_USB_PAD2 into this release's own libraries, linked ONLY by this release's tests; no default
# library, test or exporter gets the macro. Their names are outside the pattern aminds_machine_cores* (check_cores_structure.sh CS10) and r0541_rx_test/r0555_rx_test do not link them.
set(R0578_TESTS ${CMAKE_SOURCE_DIR}/releases/R0578_USB_Two_Players/tests/host)
set(R0578_TARGET ${CMAKE_SOURCE_DIR}/releases/R0578_USB_Two_Players/tests/target)
add_library(aminds_tp_machine STATIC ${R0541_MACHINE_SOURCES})
target_include_directories(aminds_tp_machine PUBLIC include)
target_compile_definitions(aminds_tp_machine PUBLIC AM_CORES_USB_PAD2)
add_library(aminds_tp_hal STATIC src/hal/am_input_bridge.c src/hal/am_input_port.c src/hal/am_input_record.c src/hal/rpi4/am_disk_select.c src/hal/rpi4/am_disk_menu.c)
target_include_directories(aminds_tp_hal PUBLIC include src/hal/rpi4)
target_compile_definitions(aminds_tp_hal PUBLIC AMINDS_DISK_MENU=1)
target_link_libraries(aminds_tp_hal PUBLIC aminds_tp_machine)
# R0584 C (ADR-0034 A4, spec section C, his Q5 a "bersagli CMake dedicati"): the Frozen Reference's ten sources compiled with AM_CORES_USB_PAD2 (the second exception to R0578's TP-3.7:
# benches only, named here), its exporters, and the machine's exporters against R0578's aminds_tp_machine; no default library, test or exporter changes. The names are outside
# aminds_machine_cores* (CS10). `oracle` is not rebuilt: it reads rows and audio and includes nothing macro-dependent.
add_library(aminds_reference_pad2 STATIC
    reference/src/machine/am_bus.c
    reference/src/machine/am_chipset.c
    reference/src/machine/am_cia.c
    reference/src/machine/am_cpu.c
    reference/src/machine/am_drive.c
    reference/src/machine/am_kbd_model.c
    reference/src/machine/am_machine.c
    reference/src/machine/am_memory.c
    reference/src/machine/am_pointing_model.c
    reference/src/machine/am_timing.c
)
target_include_directories(aminds_reference_pad2 PUBLIC reference/include)
target_compile_definitions(aminds_reference_pad2 PUBLIC AM_CORES_USB_PAD2)
target_compile_options(aminds_reference_pad2 PRIVATE $<TARGET_PROPERTY:aminds_machine,COMPILE_OPTIONS>)
target_compile_definitions(aminds_reference_pad2 PRIVATE $<TARGET_PROPERTY:aminds_machine,COMPILE_DEFINITIONS>)
add_library(refexport_core_pad2 STATIC tools/refexport/refexport.c)
target_include_directories(refexport_core_pad2 PUBLIC tools/refexport)
target_link_libraries(refexport_core_pad2 PUBLIC aminds_reference_pad2)
add_executable(refexport_pad2 tools/refexport/refexport_main.c)
target_link_libraries(refexport_pad2 PRIVATE refexport_core_pad2)
target_include_directories(refexport_pad2 PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
add_dependencies(refexport_pad2 aminds_build_identity)
add_library(refexport_core_new_pad2 STATIC tools/refexport/refexport.c src/hal/am_input_record.c)
target_include_directories(refexport_core_new_pad2 PUBLIC tools/refexport)
target_link_libraries(refexport_core_new_pad2 PUBLIC aminds_tp_machine)
target_compile_definitions(refexport_core_new_pad2 PRIVATE RX_NEW_MACHINE=1)
add_executable(refexport_new_pad2 tools/refexport/refexport_main.c)
target_link_libraries(refexport_new_pad2 PRIVATE refexport_core_new_pad2)
target_include_directories(refexport_new_pad2 PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
add_dependencies(refexport_new_pad2 aminds_build_identity)
# T-C1..T-C6: ONE source against the two PAD2 libraries (T-C5's traces are compared by run_camp_c_diff.sh), and once WITHOUT the macro against the default Reference (T-C6)
add_executable(test_camp_c_pad2 ${R0584_TESTS}/test_camp_c_pad2.c)
target_link_libraries(test_camp_c_pad2 PRIVATE aminds_tp_machine)
add_executable(test_camp_c_pad2_ref ${R0584_TESTS}/test_camp_c_pad2.c)
target_compile_definitions(test_camp_c_pad2_ref PRIVATE R0584_TREE_REFERENCE)
target_link_libraries(test_camp_c_pad2_ref PRIVATE aminds_reference_pad2)
add_executable(test_camp_c_off_ref ${R0584_TESTS}/test_camp_c_pad2.c)
target_compile_definitions(test_camp_c_off_ref PRIVATE R0584_TREE_REFERENCE)
target_link_libraries(test_camp_c_off_ref PRIVATE aminds_reference)
# T-MODEL, T-WIREBITS, T-PORT, T-MENU, T-REC and T-HASH (b) on the TP variants and a real chipset; T-HASH (a) and T-WIREBITS' macro-off line: ONE source against the default libraries
# and against the TP variants, compared by compare_tp_hash.py
add_executable(r0578_test_tp_model ${R0578_TESTS}/test_tp_model.c)
target_link_libraries(r0578_test_tp_model PRIVATE aminds_tp_hal)
add_test(NAME r0578_tp_model COMMAND r0578_test_tp_model model)
add_test(NAME r0578_tp_wirebits COMMAND r0578_test_tp_model wirebits)
add_test(NAME r0578_tp_port COMMAND r0578_test_tp_model port)
add_test(NAME r0578_tp_menu COMMAND r0578_test_tp_model menu)
add_test(NAME r0578_tp_rec COMMAND r0578_test_tp_model rec)
add_test(NAME r0578_tp_hashdiff COMMAND r0578_test_tp_model hashdiff)
add_executable(r0578_test_tp_hash_default ${R0578_TESTS}/test_tp_hash.c src/hal/am_input_bridge.c src/hal/am_input_port.c src/hal/am_input_record.c)
target_link_libraries(r0578_test_tp_hash_default PRIVATE aminds_machine)
add_executable(r0578_test_tp_hash_tp ${R0578_TESTS}/test_tp_hash.c)
target_link_libraries(r0578_test_tp_hash_tp PRIVATE aminds_tp_hal)
add_test(NAME r0578_tp_hash COMMAND python3 -I -B ${R0578_TESTS}/compare_tp_hash.py $<TARGET_FILE:r0578_test_tp_hash_default> $<TARGET_FILE:r0578_test_tp_hash_tp> 1000)
# T-ASSIGN: core 3's reconcile against the fake xHCI (R0574's fake_xhc_p.c, fake_hub_p.c, usbp_chipset_stubs.c and R0576's fake_dev_x.c, NOT edited), usb_ptr.c included by ptr_wrap.c (its
# entry points wrapped for the invariants after every step), the model compiled here with the macro (it never presents: the stubs abort if it does)
set(R0578_GLUE ${R0574_TESTS}/fake_xhc_p.c ${R0574_TESTS}/fake_hub_p.c ${R0576_TESTS}/fake_dev_x.c ${R0578_TESTS}/ptr_wrap.c
    src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c src/hal/rpi4/usb_kbd.c src/hal/rpi4/am_hid_select.c
    src/hal/usbhid/am_hid_report.c src/hal/usbhid/am_kbd_state.c src/hal/usbhid/am_packetizer.c src/hal/usbhid/am_hid_mount.c src/hal/usbhid/am_keymap.c src/hal/usbhid/am_hostmap.c
    src/hal/usbhid/am_hid_descriptor.c src/hal/usbhid/am_pad_quirk.c src/hal/usbhid/am_pad_report.c src/hal/usbhid/am_mouse_report.c)
add_executable(r0578_test_tp_assign ${R0578_TESTS}/test_tp_assign.c ${R0578_GLUE} ${R0574_TESTS}/usbp_chipset_stubs.c src/hal/am_input_bridge.c src/machine/am_pointing_model.c)
target_compile_definitions(r0578_test_tp_assign PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1 AM_CORES_USB_PAD2=1)
target_compile_options(r0578_test_tp_assign PRIVATE -Wno-unused-function)
target_include_directories(r0578_test_tp_assign PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0578_TESTS} ${R0576_TESTS} ${R0574_TESTS})
add_test(NAME r0578_tp_assign COMMAND r0578_test_tp_assign)
set_tests_properties(r0578_tp_assign PROPERTIES TIMEOUT 900)
# T-E2E: T-ASSIGN's core 3 (test_tp_assign.c included) with the REAL core 0: kbd_input.c included (its wire drain), the bridge, port, menu, model and a real chipset from the TP libraries
add_executable(r0578_test_tp_e2e ${R0578_TESTS}/test_tp_e2e.c ${R0578_GLUE})
target_compile_definitions(r0578_test_tp_e2e PRIVATE USBH_HOST_FAKE=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PTR=1 AM_CORES_USB_PAD=1 AM_CORES_USB_PAD2=1)
target_compile_options(r0578_test_tp_e2e PRIVATE -Wno-unused-function -Wno-unused-variable)
target_include_directories(r0578_test_tp_e2e PRIVATE src/hal/rpi4 include src/hal/usbhid ${R0578_TESTS} ${R0576_TESTS} ${R0574_TESTS})
target_link_libraries(r0578_test_tp_e2e PRIVATE aminds_tp_hal)
add_test(NAME r0578_tp_e2e COMMAND r0578_test_tp_e2e)
set_tests_properties(r0578_tp_e2e PROPERTIES TIMEOUT 900)
# T-OPT (configure rows; --compile builds the menu-off and drives-off images by name), T-READ5 (the sitting reader), and the identity and structure scripts that build board images or read the
# Kickstart ROM and the diskettes in place - T-ID (board matrix and T-ELF; (e) (i)-(ii) on a configured F build directory; (e) (iii) the exporter on the three titles), T-FW, T-HOT and the mutants:
# registered DISABLED as R0577 registers its identity scripts, and run by name (TP-3.5: "The matrix is registered DISABLED and run by name").
add_test(NAME r0578_options COMMAND bash ${R0578_TESTS}/check_tp_options.sh)
add_test(NAME r0578_reader_selftest COMMAND python3 -I -B ${R0578_TARGET}/read_s5.py --selftest)
add_test(NAME r0578_reader_injections COMMAND python3 -I -B ${R0578_TARGET}/inject_s5.py)
set_tests_properties(r0578_options r0578_reader_injections PROPERTIES TIMEOUT 900)
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0578_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
add_test(NAME r0578_off_preprocessed COMMAND bash ${R0578_TESTS}/off_preprocessed_identity_r0578.sh --objects ${CMAKE_BINARY_DIR}/r0578-identity-f ${CMAKE_SOURCE_DIR})
add_test(NAME r0578_exporter_identity COMMAND bash ${R0578_TESTS}/exporter_identity_r0578.sh HEAD ${CMAKE_BINARY_DIR}/r0578-exporter)
add_test(NAME r0578_firmware COMMAND bash ${R0578_TESTS}/check_tp_firmware.sh)
add_test(NAME r0578_options_compile COMMAND bash ${R0578_TESTS}/check_tp_options.sh --compile)
add_test(NAME r0578_cck_hot COMMAND bash ${R0578_TESTS}/cck_hot_r0578.sh HEAD ${CMAKE_BINARY_DIR}/r0578-cck)
add_test(NAME r0578_mutants COMMAND bash ${R0578_TESTS}/mutate_r0578.sh ${CMAKE_SOURCE_DIR})
set_tests_properties(r0578_off_preprocessed r0578_exporter_identity r0578_firmware r0578_options_compile r0578_cck_hot r0578_mutants PROPERTIES DISABLED TRUE)
# R0575 (ADR-0086 Amendment A5, RATIFIED by Francesco 2026-11-29, "a: ratifico, due avvii (Recommended)"; specs/menu_frame.txt 14): the F12 panel's border and margin. The panel, pixel, ownership and composer tests with the
# pixel identity against the pinned base (run_fr_tests.sh) and the mutants; the build identity and T-ID build images and read the Kickstart ROM in place, so they are registered DISABLED as R0572's are, and run by name.
set(R0575_TESTS ${CMAKE_SOURCE_DIR}/releases/R0575_Menu_Frame/tests/host)
add_test(NAME r0575_frame COMMAND bash ${R0575_TESTS}/run_fr_tests.sh)
add_test(NAME r0575_mutants COMMAND bash ${R0575_TESTS}/mutate_r0575.sh ${CMAKE_SOURCE_DIR})
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0575_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
add_test(NAME r0575_tid COMMAND bash ${R0575_TESTS}/tid_r0575.sh)
set_tests_properties(r0575_tid PROPERTIES DISABLED TRUE)
# R0561 (ADR-0022 Amendment A1, RATIFIED 2026-11-15: "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a") - the CIAs' E ticks deferred. T2, the
# differential harness (R0559's Q1 a carried: mandatory), is ONE SOURCE BUILT TWICE: against aminds_machine and, as *_ref, against
# aminds_reference; run_cia_diff.sh runs both on three families and compares the traces by cmp (ctest and verify run a reduced size; the
# full size, R 400 x 400,000, D 100 x 200,000, L 16 x 600,000, is Gate 3's record; family S, the serial output mode with SP enabled, was
# added at R0561's rebase onto R0565's ADR-0022 A2, 2026-12-07: 20 x 200,000 here, 200 x 400,000 in the record). The machine-level case (a CPU write on a line-closing
# step, the barrier read at once), M15's test and the structural check (tests/check_cia_lazy_structure.sh) follow; the mutants and the
# Oracle are Gate 3 runs outside ctest, in the release's tests/host/.
set(R0561_TESTS ${CMAKE_SOURCE_DIR}/releases/R0561_Lazy_CIA/tests/host)
add_executable(test_cia_lazy_diff ${R0561_TESTS}/test_cia_lazy_diff.c)
target_link_libraries(test_cia_lazy_diff PRIVATE aminds_machine)
add_executable(test_cia_lazy_diff_ref ${R0561_TESTS}/test_cia_lazy_diff.c)
target_compile_definitions(test_cia_lazy_diff_ref PRIVATE R0561_TREE_REFERENCE)
target_link_libraries(test_cia_lazy_diff_ref PRIVATE aminds_reference)
add_executable(test_cia_lazy_barrier ${R0561_TESTS}/test_cia_lazy_barrier.c)
target_link_libraries(test_cia_lazy_barrier PRIVATE aminds_machine)
add_executable(test_cia_lazy_equal ${R0561_TESTS}/test_cia_lazy_equal.c)
target_link_libraries(test_cia_lazy_equal PRIVATE aminds_machine)
add_test(NAME r0561_cia_diff COMMAND bash ${R0561_TESTS}/run_cia_diff.sh $<TARGET_FILE:test_cia_lazy_diff> $<TARGET_FILE:test_cia_lazy_diff_ref> ${CMAKE_BINARY_DIR}/r0561_cia_diff 40 200000 10 100000 4 300000 20 200000)
add_test(NAME r0561_cia_barrier COMMAND test_cia_lazy_barrier ${R0561_TESTS}/r0561_cia_barriers.golden)
add_test(NAME r0561_cia_equal COMMAND test_cia_lazy_equal)
add_test(NAME r0561_cia_lazy_structure COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cia_lazy_structure.sh WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
# R0561's sitting S1 (his "a: la porto avanti", 2026-12-08; releases/R0561_Lazy_CIA/docs/gate4/run_sheet_s1.txt): the readers read_s1_r0561.py and
# read_s1b_r0561.py (their selftests), every foreseen failure of S1 injected into both (they agree to the digit), and the readers' mutants.
set(R0561_TARGET ${CMAKE_SOURCE_DIR}/releases/R0561_Lazy_CIA/tests/target)
add_test(NAME r0561_reader_selftest COMMAND python3 -I -B ${R0561_TARGET}/read_s1_r0561.py --selftest)
add_test(NAME r0561_reader_b_selftest COMMAND python3 -I -B ${R0561_TARGET}/read_s1b_r0561.py --selftest)
add_test(NAME r0561_reader_injections COMMAND python3 -I -B ${R0561_TARGET}/inject_s1_r0561.py --quiet)
add_test(NAME r0561_reader_mutants COMMAND bash ${R0561_TARGET}/mutate_read_s1_r0561.sh)
add_test(NAME r0542_cores_board_structure COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_board_structure.sh)
add_test(NAME r0542_cores_board_structure_selftest COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_board_structure.sh --selftest)
# R0543 (ADR-0082 D11; RATIFIED by Francesco 2026-10-13, "R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."): the cores default flip - the computed
# default's check CD1-CD7, the identity script (it builds twelve images and reads the Kickstart ROM in place, so it is registered DISABLED as R0539's is,
# and run by name), R0543's mutation runner, row (7d)'s mutants, and the sitting rule's self-test with its second reader. Registration only.
set(R0543_TESTS ${CMAKE_SOURCE_DIR}/releases/R0543_Cores_Default_Flip/tests/host)
add_test(NAME cores_default_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_default.sh)
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: cores_default_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
add_test(NAME r0543_default_flip_mutants COMMAND bash ${R0543_TESTS}/mutate_default_flip.sh)
add_test(NAME r0543_observation_7d_mutants COMMAND bash ${R0543_TESTS}/mutate_observation_7d.sh)
add_test(NAME r0543_flip_rule_selftest COMMAND python3 -I -B ${R0543_TESTS}/default_flip_rule.py --selftest)
add_test(NAME r0543_flip_rule_2_selftest COMMAND bash ${R0543_TESTS}/default_flip_rule_2.sh --selftest)
# R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"; registered at the freeze, Gate 5,
# 2026-10-31, part B's open item OB-5 and part C's OC-6): the flip core's source-only checks - the publication's clean without the wait hook and its
# mutants (part C, the level-1 fix of finding B1-HANG), the driver on the host, the mailbox's one owner, the capture grammar, the old grammars on a
# flip capture, the sitting and calibration reading scripts with their second readers and mutants, the interlace gate's R0546 mutants. The checks
# that read the Kickstart ROM and the diskettes in place or build board images (T-CUT, the OFF identity, the cell explorer with ThreadSanitizer and
# its mutants) are registered DISABLED, as R0543's identity script is, and run by name. Registration only.
set(R0546_TESTS ${CMAKE_SOURCE_DIR}/releases/R0546_Flip_Core/tests/host)
add_test(NAME r0546_publish_clean COMMAND bash ${R0546_TESTS}/check_publish_clean.sh --selftest)
add_test(NAME r0546_publish_nohook COMMAND bash ${R0546_TESTS}/run_publish_nohook_test.sh)
add_test(NAME r0546_fb_flip_core COMMAND bash ${R0546_TESTS}/run_fb_flip_core_test.sh)
add_test(NAME r0546_flip_mbox COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_flip_mbox.sh --selftest)
add_test(NAME r0546_flip_log_grammar COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_flip_log_grammar.sh --selftest)
add_test(NAME r0546_old_grammars_on_flip COMMAND bash ${R0546_TESTS}/old_grammars_on_flip.sh)
add_test(NAME r0546_flip_sitting_rule_selftest COMMAND python3 -I -B ${R0546_TESTS}/flip_sitting_rule.py --selftest)
add_test(NAME r0546_flip_rules_mutants COMMAND bash ${R0546_TESTS}/mutate_flip_rules.sh)
add_test(NAME r0546_flip_cal_reading_selftest COMMAND python3 -I -B ${R0546_TESTS}/flip_cal_reading.py --selftest)
add_test(NAME r0546_flip_cal_reading_mutants COMMAND bash ${R0546_TESTS}/mutate_flip_cal_reading.sh)
add_test(NAME r0546_interlace_gating_mutants COMMAND bash ${R0546_TESTS}/mutate_interlace_gating_r0546.sh)
add_test(NAME r0546_flip_cut_tests COMMAND bash ${R0546_TESTS}/run_flip_cut_tests.sh)
add_test(NAME r0546_flip_cells_tests COMMAND bash ${R0546_TESTS}/run_flip_cells_tests.sh)
add_test(NAME r0546_flip_cells_mutants COMMAND bash ${R0546_TESTS}/mutate_flip_cells.sh)
# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0546_off_identity compared a Kickstart image with a pre-R0592 one that embedded the ROM; the identity held to dd7689d3 and cannot hold now (class I). OFF-image identity is R0592's own check_off_identity_r0592.sh.]
set_tests_properties(r0546_flip_cut_tests r0546_flip_cells_tests r0546_flip_cells_mutants PROPERTIES DISABLED TRUE)
# R0550 (ADR-0058 Amendment A3, RATIFIED by Francesco 2026-11-02, "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"; registered at Gate 3): the presented area -
# the rectangle's tests on the host against the real driver (T-GEOM .. T-BOOT, T-INIT through a fake firmware, T-REPLICA, T-HASH, T-COPY, T-GRAM), the
# structural checks P1-P11 with their selftest, and the mutants MA1-MA23. T-COPY reads the Kickstart ROM and the diskettes in place (3,000 fields of each
# title) and takes the machine library as its argument.
set(R0550_TESTS ${CMAKE_SOURCE_DIR}/releases/R0550_Presented_Area/tests/host)
add_test(NAME r0550_presented_area COMMAND bash ${R0550_TESTS}/run_presented_area_tests.sh)
add_test(NAME r0550_init_ladder COMMAND bash ${R0550_TESTS}/run_init_tests.sh)
add_test(NAME r0550_replicas COMMAND bash ${R0550_TESTS}/run_replica_test.sh)
add_test(NAME r0550_hash_unchanged COMMAND bash ${R0550_TESTS}/run_hash_test.sh)
add_test(NAME r0550_copy_range COMMAND bash ${R0550_TESTS}/run_copy_range.sh $<TARGET_FILE:aminds_machine>)
add_test(NAME r0550_grammar COMMAND bash ${R0550_TESTS}/run_grammar_check.sh)
add_test(NAME r0550_structure COMMAND bash ${R0550_TESTS}/check_presented_area.sh)
add_test(NAME r0550_structure_selftest COMMAND bash ${R0550_TESTS}/check_presented_area.sh --selftest)
add_test(NAME r0550_mutants COMMAND bash ${R0550_TESTS}/mutate_presented_area.sh)
# R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt revision 4, sections 3, 7; registered at Gate 3): the visible area -
# the composed row on the host against the real driver (T-GEOM .. T-BOOT, T-INIT through R0550's fake firmware, T-PANEL, T-REPLICA, T-HASH, T-DET on the real
# machine, T-COPY on the three titles, T-GRAM), the structural checks P1-P15 with their selftest, the mutants MV1-MV36, and the sitting's readers (read_s1.py,
# read_s1b.py: their selftests, every foreseen failure injected, the readers' mutants). T-DET, T-COPY and the mutants take the machine library as their argument;
# T-COPY reads the Kickstart ROM and the diskettes in place.
set(R0579_TESTS ${CMAKE_SOURCE_DIR}/releases/R0579_Visible_Area/tests/host)
set(R0579_TARGET ${CMAKE_SOURCE_DIR}/releases/R0579_Visible_Area/tests/target)
add_test(NAME r0579_visible_area COMMAND bash ${R0579_TESTS}/run_visible_area_tests.sh)
add_test(NAME r0579_init COMMAND bash ${R0579_TESTS}/run_init_va.sh)
add_test(NAME r0579_panel COMMAND bash ${R0579_TESTS}/run_va_panel.sh)
add_test(NAME r0579_replicas COMMAND bash ${R0579_TESTS}/run_replica_va.sh)
add_test(NAME r0579_hash COMMAND bash ${R0579_TESTS}/run_hash_va.sh)
add_test(NAME r0579_det COMMAND bash ${R0579_TESTS}/run_det.sh $<TARGET_FILE:aminds_machine>)
add_test(NAME r0579_copy COMMAND bash ${R0579_TESTS}/run_copy_va.sh $<TARGET_FILE:aminds_machine>)
add_test(NAME r0579_grammar COMMAND bash ${R0579_TESTS}/run_grammar_va.sh)
add_test(NAME r0579_structure COMMAND bash ${R0579_TESTS}/check_visible_area.sh)
add_test(NAME r0579_structure_selftest COMMAND bash ${R0579_TESTS}/check_visible_area.sh --selftest)
add_test(NAME r0579_mutants COMMAND bash ${R0579_TESTS}/mutate_visible_area.sh $<TARGET_FILE:aminds_machine>)
add_test(NAME r0579_reader_selftest COMMAND python3 -I -B ${R0579_TARGET}/read_s1.py --selftest)
add_test(NAME r0579_reader_b_selftest COMMAND python3 -I -B ${R0579_TARGET}/read_s1b.py --selftest)
add_test(NAME r0579_reader_injections COMMAND python3 -I -B ${R0579_TARGET}/inject_s1.py --quiet)
add_test(NAME r0579_reader_mutants COMMAND bash ${R0579_TARGET}/mutate_read_s1.sh)
# R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; specs/full_height.txt revision 3,
# sections 3, 7; registered at Gate 3): the full height - the tall frame composed on the host against the real driver (T-TGEOM .. T-TBOOT built std and
# flip with the cut), T-TINIT through R0550's fake firmware, T-TPANEL, T-TCLEAN through the cache-maintenance seam, T-TREPLICA, T-THASH, T-TDET on the real
# machine, T-TCOPY on the three titles, T-TGRAM, T-CONFIG, the structural checks Q1-Q12 with their selftest, the mutants MT1-MT41, and the sitting's readers
# (read_s1_r0581.py, read_s1b_r0581.py: their selftests, every foreseen failure injected, the readers' mutants). T-TDET, T-TCOPY and the mutants take the
# machine library as their argument; T-TCOPY reads the Kickstart ROM and the diskettes in place; the readers read R0580's capture logs/r0580_s2_f.log in place
# (its sha256 pinned). T-TSPELL is tests/check_display_window_spelling.sh, extended in place (its registration stands).
set(R0581_TESTS ${CMAKE_SOURCE_DIR}/releases/R0581_Full_Height/tests/host)
set(R0581_TARGET ${CMAKE_SOURCE_DIR}/releases/R0581_Full_Height/tests/target)
add_test(NAME r0581_full_height COMMAND bash ${R0581_TESTS}/run_full_height_tests.sh)
add_test(NAME r0581_init COMMAND bash ${R0581_TESTS}/run_init_fh.sh)
add_test(NAME r0581_panel COMMAND bash ${R0581_TESTS}/run_fh_panel.sh)
add_test(NAME r0581_clean COMMAND bash ${R0581_TESTS}/run_clean_fh.sh)
add_test(NAME r0581_replicas COMMAND bash ${R0581_TESTS}/run_replica_fh.sh)
add_test(NAME r0581_hash COMMAND bash ${R0581_TESTS}/run_hash_fh.sh)
add_test(NAME r0581_det COMMAND bash ${R0581_TESTS}/run_det_fh.sh $<TARGET_FILE:aminds_machine>)
add_test(NAME r0581_copy COMMAND bash ${R0581_TESTS}/run_copy_fh.sh $<TARGET_FILE:aminds_machine>)
add_test(NAME r0581_grammar COMMAND bash ${R0581_TESTS}/run_grammar_fh.sh)
add_test(NAME r0581_config COMMAND bash ${R0581_TESTS}/check_config_r0581.sh)
add_test(NAME r0581_config_selftest COMMAND bash ${R0581_TESTS}/check_config_r0581.sh --selftest)
add_test(NAME r0581_structure COMMAND bash ${R0581_TESTS}/check_full_height.sh)
add_test(NAME r0581_structure_selftest COMMAND bash ${R0581_TESTS}/check_full_height.sh --selftest)
add_test(NAME r0581_mutants COMMAND bash ${R0581_TESTS}/mutate_full_height.sh $<TARGET_FILE:aminds_machine>)
add_test(NAME r0581_reader_selftest COMMAND python3 -I -B ${R0581_TARGET}/read_s1_r0581.py --selftest)
add_test(NAME r0581_reader_b_selftest COMMAND python3 -I -B ${R0581_TARGET}/read_s1b_r0581.py --selftest)
add_test(NAME r0581_reader_injections COMMAND python3 -I -B ${R0581_TARGET}/inject_s1_r0581.py --quiet)
add_test(NAME r0581_reader_mutants COMMAND bash ${R0581_TARGET}/mutate_read_s1_r0581.sh)
# R0581 Gate 3 ROUND 2 (his "Q-1 (b) alleggerisci", 2026-12-06; docs/gate3/round2_design.txt section 6): the lightened draw - T-R2-ID (the differential identity
# against round 1's driver, every geometry, alignment and form), T-R2-SHAPE (check_r2_draw.py and its selftest), T-R2-MUT (the quad loop's mutants). The S2
# readers' cases and mutants are in r0581_reader_injections / r0581_reader_mutants above.
add_test(NAME r0581_r2_identity COMMAND bash ${R0581_TESTS}/run_r2_identity.sh)
add_test(NAME r0581_r2_shape COMMAND python3 -I -B ${R0581_TESTS}/check_r2_draw.py)
add_test(NAME r0581_r2_shape_selftest COMMAND python3 -I -B ${R0581_TESTS}/check_r2_draw.py --selftest)
add_test(NAME r0581_r2_mutants COMMAND bash ${R0581_TESTS}/mutate_r2_fh.sh)
# R0582 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; the late-field rule L1; specs/clean_core2.md revision 3, CC-15;
# registered at Gate 3): the picture clean on core 2 - T-LAYOUT / T-RANGE / T-ACCT / T-MARK / T-TAKE on the real headers (test_clean_cells.c, UBSan) and their
# mutants (M-ALIGN .. M-STAT, M-LAYER), the source structure K1-K10 with its selftest (T-PUBLISH, T-GRAMMAR, T-BOOT), and the sitting's readers (read_s1_r0582.py,
# read_s1b_r0582.py: their selftests, every foreseen failure injected, the readers' mutants). The explorer (T-EXPLORE-CLEAN, T-RANDOM-CLEAN, T-THREADS-CLEAN:
# run_clean_explore.sh, about 40 minutes and up to 8 GiB) and T-TIMED (run_clean_timed.sh) are NOT in verify (R0546's explorer and timed-model precedent); the
# F1-F11 listing scan (tests/check_flip_worker.sh) runs on the linked images (build_r0582_images.sh), as R0546's did.
set(R0582_TESTS ${CMAKE_SOURCE_DIR}/releases/R0582_Clean_Core2/tests/host)
set(R0582_TARGET ${CMAKE_SOURCE_DIR}/releases/R0582_Clean_Core2/tests/target)
add_test(NAME r0582_cells COMMAND bash ${R0582_TESTS}/run_clean_cells.sh)
add_test(NAME r0582_cells_mutants COMMAND bash ${R0582_TESTS}/mutate_clean_cells.sh)
add_test(NAME r0582_structure COMMAND python3 -I -B ${R0582_TESTS}/check_clean_core2.py)
add_test(NAME r0582_structure_selftest COMMAND python3 -I -B ${R0582_TESTS}/check_clean_core2.py --selftest)
add_test(NAME r0582_reader_selftest COMMAND python3 -I -B ${R0582_TARGET}/read_s1_r0582.py --selftest)
add_test(NAME r0582_reader_b_selftest COMMAND python3 -I -B ${R0582_TARGET}/read_s1b_r0582.py --selftest)
add_test(NAME r0582_reader_injections COMMAND python3 -I -B ${R0582_TARGET}/inject_s1_r0582.py --quiet)
add_test(NAME r0582_reader_mutants COMMAND bash ${R0582_TARGET}/mutate_read_s1_r0582.sh)
# R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: assembly, forma B (Recommended)", "a: ratifico (Recommended)"; specs/neon_paths.md revision 4,
# NP-10, NP-11; registered at Gate 3): THE NEON KERNELS. On an aarch64 host with AMINDS_SIMD_NEON (the default there, his Q4 a): T-DEN-DIFF
# (test_den_spr_neon: the sprite kernel against STEP 1+2 of den_sprites, the scalar text, single TU, the kernel assembled from the image's own .S),
# T-PA-DIFF (test_pa_tap_neon: the tap kernel against pa_tap_scalar), the synthetic half of T-REPLAY (test_denise_sprq_neon: R0553's harness
# included with the selftest comparator armed), the structure rules N1-N8, T-LAYOUT and the layout mutants MS19-MS21, the kernel mutants
# MD1-MD20 / MP1-MP15 / MS22 and the structure mutants, and the sitting's readers. The exporter refexport_r0583_st (the serial machine with
# AM_DENISE_SPR_NEON_SELFTEST: both forms at every period, abort on the first difference) is BUILT here and RUN by run_replay_r0583.sh (the
# four titles, ROM and diskettes: not in verify, as the Oracle runs are not). Not in verify either: run_oracle_r0583.sh (T-ORACLE),
# mutate_scan_r0583.sh and mutate_den_worker_r0583.sh (the linked board images), mutate_cd2_r0583.sh (the Arm toolchain's configures).
# With -DAMINDS_SIMD_NEON=OFF (or on another host) nothing of this block is built or run: the scalar contract alone, which the older suites test.
set(R0583_TESTS ${CMAKE_SOURCE_DIR}/releases/R0583_NEON_Paths/tests/host)
set(R0583_TARGET ${CMAKE_SOURCE_DIR}/releases/R0583_NEON_Paths/tests/target)
set(R0583_VERIFY "")
set(R0583_DEPS "")
if(AMINDS_SIMD_NEON)
    add_executable(test_den_spr_neon ${R0583_TESTS}/test_den_spr_neon.c src/machine/am_den_neon.S ${R0583_TESTS}/r0583_den_shim.S)
    target_include_directories(test_den_spr_neon PRIVATE src/machine include)
    add_executable(test_pa_tap_neon ${R0583_TESTS}/test_pa_tap_neon.c src/machine/am_pa_neon.S)
    target_include_directories(test_pa_tap_neon PRIVATE src/machine include)
    add_executable(test_denise_sprq_neon ${R0583_TESTS}/test_denise_sprq_neon.c src/machine/am_den_neon.S)
    target_include_directories(test_denise_sprq_neon PRIVATE ${R0553_TESTS} src/machine include)
    # T-REPLAY's exporter: the machine library's sources (the kernels among them) with the comparator armed, the serial exporter over it
    add_library(aminds_machine_r0583_st STATIC ${R0541_MACHINE_SOURCES})
    target_include_directories(aminds_machine_r0583_st PUBLIC include)
    target_compile_definitions(aminds_machine_r0583_st PRIVATE AM_DENISE_SPR_NEON_SELFTEST)
    add_library(refexport_core_r0583_st STATIC tools/refexport/refexport.c src/hal/am_input_record.c)
    target_include_directories(refexport_core_r0583_st PUBLIC tools/refexport)
    target_link_libraries(refexport_core_r0583_st PUBLIC aminds_machine_r0583_st)
    target_compile_definitions(refexport_core_r0583_st PRIVATE RX_NEW_MACHINE=1)
    add_executable(refexport_r0583_st tools/refexport/refexport_main.c ${R0583_TESTS}/r0583_selftest_hook.c)
    target_link_libraries(refexport_r0583_st PRIVATE refexport_core_r0583_st)
    target_include_directories(refexport_r0583_st PRIVATE ${AMINDS_BUILD_IDENTITY_DIR})
    add_dependencies(refexport_r0583_st aminds_build_identity)
    add_test(NAME r0583_den_diff COMMAND test_den_spr_neon)
    add_test(NAME r0583_pa_diff COMMAND test_pa_tap_neon)
    add_test(NAME r0583_sprq_neon COMMAND test_denise_sprq_neon)
    add_test(NAME r0583_structure COMMAND python3 -I -B ${R0583_TESTS}/check_r0583_structure.py)
    add_test(NAME r0583_layout COMMAND bash ${R0583_TESTS}/run_layout_r0583.sh)
    add_test(NAME r0583_kernel_mutants COMMAND bash ${R0583_TESTS}/mutate_neon_kernels.sh)
    add_test(NAME r0583_structure_mutants COMMAND bash ${R0583_TESTS}/mutate_r0583_structure.sh)
    add_test(NAME r0583_replay COMMAND bash ${R0583_TESTS}/run_replay_r0583.sh ${CMAKE_BINARY_DIR})
    set_tests_properties(r0583_replay PROPERTIES DISABLED TRUE)   # the ROM and the diskettes, read in place (R0541's Oracle precedent)
    set(R0583_DEPS test_den_spr_neon test_pa_tap_neon test_denise_sprq_neon)
    set(R0583_VERIFY
        COMMAND ${CMAKE_COMMAND} -E echo "Running R0583 T-DEN-DIFF - the sprite kernel against STEP 1 and STEP 2 of den_sprites, the scalar text, ADR-0094..."
        COMMAND $<TARGET_FILE:test_den_spr_neon>
        COMMAND ${CMAKE_COMMAND} -E echo "Running R0583 T-PA-DIFF and T-PA-SIDE - the tap kernel against pa_tap_scalar, every draw inside the scalar text domain..."
        COMMAND $<TARGET_FILE:test_pa_tap_neon>
        COMMAND ${CMAKE_COMMAND} -E echo "Running R0583 T-REPLAY synthetic half - the R0553 sprite cases with the selftest comparator armed..."
        COMMAND $<TARGET_FILE:test_denise_sprq_neon>
        COMMAND ${CMAKE_COMMAND} -E echo "Running R0583 structure rules N1-N8 - the objects, the allow-list, the banner token, the build, the moved texts, the permit controls..."
        COMMAND python3 -I -B ${R0583_TESTS}/check_r0583_structure.py
        COMMAND ${CMAKE_COMMAND} -E echo "Running R0583 T-LAYOUT - the layout pins in every configuration, and the layout mutants MS19-MS21..."
        COMMAND bash ${R0583_TESTS}/run_layout_r0583.sh
        COMMAND ${CMAKE_COMMAND} -E echo "Running R0583 the kernel mutants MD1-MD20, MP1-MP15 and MS22 - each must be killed by the differentials..."
        COMMAND bash ${R0583_TESTS}/mutate_neon_kernels.sh
        COMMAND ${CMAKE_COMMAND} -E echo "Running R0583 the structure mutants MS7, MS9b, MS13, MS18, MS23, MS24 and MP15 - each must be killed by its rule..."
        COMMAND bash ${R0583_TESTS}/mutate_r0583_structure.sh
    )
endif()
# the sitting's readers (NP-14.4, his rule of 2026-11-25): pure Python on committed captures, so registered on every host, NEON or not
add_test(NAME r0583_reader_selftest COMMAND python3 -I -B ${R0583_TARGET}/read_s1_r0583.py --selftest)
add_test(NAME r0583_reader_b_selftest COMMAND python3 -I -B ${R0583_TARGET}/read_s1b_r0583.py --selftest)
add_test(NAME r0583_reader_injections COMMAND python3 -I -B ${R0583_TARGET}/inject_s1_r0583.py --quiet)
add_test(NAME r0583_reader_mutants COMMAND bash ${R0583_TARGET}/mutate_read_s1_r0583.sh)
list(APPEND R0583_VERIFY
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0583 the sitting readers - read_s1_r0583.py and read_s1b_r0583.py selftests, the foreseen failures g1-g7 of S1 injected into both, the readers agree to the digit..."
    COMMAND python3 -I -B ${R0583_TARGET}/read_s1_r0583.py --selftest
    COMMAND python3 -I -B ${R0583_TARGET}/read_s1b_r0583.py --selftest
    COMMAND python3 -I -B ${R0583_TARGET}/inject_s1_r0583.py --quiet
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0583 the readers mutants - each planted reading must be killed by an injected case..."
    COMMAND bash ${R0583_TARGET}/mutate_read_s1_r0583.sh
)
add_test(NAME display_window COMMAND test_display_window)
add_test(NAME sd_rpi4 COMMAND test_sd_rpi4)
add_test(NAME sha256 COMMAND test_sha256)
# R0479 - the disk-selection gesture, host-tested for R0463's own reason:
# am_disk_select.c has no MMIO and no I/O, so the shipped unit compiles twice
# and the DECISION is executed here. Only the ACTION (write-back, eject, load,
# insert) is cross-only, and that carries a structural guard instead.
add_executable(test_disk_select
    releases/R0479_Runtime_Disk_Change/tests/test_disk_select.c
    src/hal/rpi4/am_disk_select.c)
target_include_directories(test_disk_select PRIVATE src/hal/rpi4 include)
add_test(NAME disk_select COMMAND test_disk_select)

# R0483 - the console's transmit ring, host-tested against a fake PL011
# through uart0.c's one hardware seam (UART0_MMIO_RD/WR). The test includes
# the shipped driver source directly; nothing is linked. In the release's
# own directory (Francesco, 2026-09-22).
add_executable(test_uart0_tx_ring
    releases/R0483_UART_Transmit_Buffer/tests/host/test_uart0_tx_ring.c)
target_include_directories(test_uart0_tx_ring PRIVATE src/hal/rpi4 include)
target_compile_options(test_uart0_tx_ring PRIVATE -Wno-unused-function)
add_test(NAME uart0_tx_ring COMMAND test_uart0_tx_ring)

add_test(NAME storage_rpi4 COMMAND test_storage_rpi4)

# R0480 and R0482 test the same shipped storage unit against the same real FAT
# images. Each is its own executable in its own release directory (Francesco,
# 2026-09-22) and includes R0463's harness header. The three targets are
# spelled out rather than generated by a function: tests/check_fatfs_call_sites
# (ADR-0060 S3.4) admits third_party/fatfs ONLY on a line that names a test_*
# target, and a `${tgt}` inside a function is not a name it can read. Spelling
# them out keeps the guard as strict as it is instead of teaching it CMake.
add_executable(test_writeback_span releases/R0480_Disk_Write_Through/tests/host/test_writeback_span.c src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c)
target_sources(test_writeback_span PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_writeback_span PRIVATE src/hal/rpi4 third_party/fatfs include)
target_compile_definitions(test_writeback_span PRIVATE
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0463_storage_images"
    AM_STORAGE_TEST_GENERATOR="${CMAKE_SOURCE_DIR}/releases/R0463_SD_Storage_Path/tests/host/make_storage_images.sh")
add_test(NAME writeback_span COMMAND test_writeback_span)

add_executable(test_write_sectors releases/R0482_Write_Through_Cost/tests/host/test_write_sectors.c src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_sha256.c)
target_sources(test_write_sectors PRIVATE third_party/fatfs/ff.c third_party/fatfs/ffunicode.c)
target_include_directories(test_write_sectors PRIVATE src/hal/rpi4 third_party/fatfs include)
target_compile_definitions(test_write_sectors PRIVATE
    AM_STORAGE_TEST_DIR="${CMAKE_BINARY_DIR}/r0463_storage_images"
    AM_STORAGE_TEST_GENERATOR="${CMAKE_SOURCE_DIR}/releases/R0463_SD_Storage_Path/tests/host/make_storage_images.sh")
add_test(NAME write_sectors COMMAND test_write_sectors)
add_test(NAME storage_runs COMMAND test_storage_runs)
add_test(NAME denise_playfield COMMAND test_denise_playfield)
add_test(NAME denise_sprites COMMAND test_denise_sprites)
add_test(NAME denise_collisions COMMAND test_denise_collisions)
add_test(NAME denise_quiescence COMMAND test_denise_quiescence)
add_test(NAME denise_trace COMMAND test_denise_trace)
add_test(NAME interlace_timing COMMAND test_interlace_timing)
add_test(NAME serial_uart COMMAND test_serial_uart)
add_test(NAME serial_quiescence COMMAND test_serial_quiescence)
add_test(NAME ports COMMAND test_ports)
add_test(NAME pointing_model COMMAND test_pointing_model)
add_test(NAME cia_serial COMMAND test_cia_serial)
add_test(NAME am_kbd_real COMMAND test_am_kbd_real)
add_test(NAME input_bridge COMMAND test_input_bridge)
add_test(NAME rp2040_firmware COMMAND test_rp2040_firmware)
add_test(NAME pad_quirk COMMAND test_pad_quirk)
add_test(NAME am_hid_report COMMAND test_am_hid_report)
add_test(NAME am_hid_mount COMMAND test_am_hid_mount)
add_test(NAME am_keymap COMMAND test_am_keymap)
add_test(NAME kbd_cia_integration COMMAND test_kbd_cia_integration)
add_test(NAME cpu_dispatch_index COMMAND test_cpu_dispatch_index)
add_test(NAME cpu_dispatch_restore COMMAND test_cpu_dispatch_restore)
add_test(NAME cpu_timing_exposure COMMAND test_cpu_timing_exposure)
add_test(NAME cpu_timing_access_count COMMAND test_cpu_timing_access_count)
add_test(NAME cpu_timing_move COMMAND test_cpu_timing_move)
add_test(NAME cpu_timing_add COMMAND test_cpu_timing_add)
add_test(NAME cpu_timing_sub COMMAND test_cpu_timing_sub)
add_test(NAME cpu_timing_and_or COMMAND test_cpu_timing_and_or)
add_test(NAME cpu_timing_eor COMMAND test_cpu_timing_eor)
add_test(NAME cpu_timing_cmp COMMAND test_cpu_timing_cmp)
add_test(NAME cpu_timing_addi_subi COMMAND test_cpu_timing_addi_subi)
add_test(NAME cpu_timing_andi_eori_ori COMMAND test_cpu_timing_andi_eori_ori)
add_test(NAME cpu_timing_cmpi COMMAND test_cpu_timing_cmpi)
add_test(NAME cpu_timing_moveq COMMAND test_cpu_timing_moveq)
add_test(NAME cpu_timing_addq_subq COMMAND test_cpu_timing_addq_subq)
add_test(NAME cpu_timing_clr_neg_negx_not COMMAND test_cpu_timing_clr_neg_negx_not)
add_test(NAME cpu_timing_nbcd COMMAND test_cpu_timing_nbcd)
add_test(NAME cpu_timing_tas COMMAND test_cpu_timing_tas)
add_test(NAME cpu_timing_scc COMMAND test_cpu_timing_scc)
add_test(NAME cpu_timing_tst COMMAND test_cpu_timing_tst)
add_test(NAME cpu_timing_shift_rotate COMMAND test_cpu_timing_shift_rotate)
add_test(NAME cpu_timing_bit_manipulation COMMAND test_cpu_timing_bit_manipulation)
add_test(NAME cpu_timing_conditional COMMAND test_cpu_timing_conditional)
add_test(NAME cpu_timing_jmp_jsr_lea_pea COMMAND test_cpu_timing_jmp_jsr_lea_pea)
add_test(NAME cpu_timing_movem COMMAND test_cpu_timing_movem)
add_test(NAME cpu_timing_multiprecision COMMAND test_cpu_timing_multiprecision)
add_test(NAME cpu_timing_miscellaneous COMMAND test_cpu_timing_miscellaneous)
add_test(NAME cpu_timing_movep COMMAND test_cpu_timing_movep)
add_test(NAME cpu_timing_mul_div COMMAND test_cpu_timing_mul_div)

add_custom_target(verify
    COMMAND ${CMAKE_COMMAND} -E echo "Running repository verification..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/verify_repository.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Checking the Frozen Reference copy against its named commit - R0511..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_reference_frozen.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0479 disk-selection gesture test suite..."
    COMMAND $<TARGET_FILE:test_disk_select>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0483 console transmit ring test suite..."
    COMMAND $<TARGET_FILE:test_uart0_tx_ring>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Machine Skeleton test suite..."
    COMMAND $<TARGET_FILE:test_machine_skeleton>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Reset Sequence test suite..."
    COMMAND $<TARGET_FILE:test_cpu_reset>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Cycle test suite..."
    COMMAND $<TARGET_FILE:test_cpu_instruction_cycle>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Decoding - MOVEQ - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_moveq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Register-Direct and Memory-Form - CLR.B/W/L Dn and all seven data-alterable ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_clr>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Register-Direct and Memory-Form - NOT.B/W/L Dn and all seven data-alterable ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_not>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Register-Direct - SWAP - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_swap>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Sign Extension - EXT.W/EXT.L - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_ext>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Move - Dn,Dn plus An-indirect plus An-postincrement plus An-predecrement, all sizes and directions built so far including the A7 byte-size exceptions - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_move>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Generic Effective-Address Layer - the MOVE matrix, all 280 legal cells - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_move_matrix>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - ADD.L/B/W - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_add>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - SUB.L/B/W - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_sub>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - CMP.L/B/W and CMPI.L/B/W Dn - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_cmp>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Logical - AND.L/B/W - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_and>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Logical - OR.L/B/W - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_or>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Logical - EOR.L/B/W - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_eor>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Program Control - BRA - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_bra>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Program Control - Bcc, 14 conditions - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_bcc>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Program Control - BSR, RTS - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_bsr_rts>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Program Control - Scc, 16 conditions - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_scc>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Program Control - DBcc, 16 conditions - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_dbcc>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - ADDQ.L quick-data,Dn - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_addq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - SUBQ.L quick-data,Dn - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_subq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Program Control - LEA effective-address load - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_lea>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Program Control - PEA push effective address - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_pea>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Bit Manipulation - BTST Dn,Dn and all Memory ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_btst>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Bit Manipulation - BCHG Dn,Dn and all Memory ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_bchg>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Bit Manipulation - BCLR Dn,Dn and all Memory ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_bclr>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Bit Manipulation - BSET Dn,Dn and all Memory ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_bset>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Shift/Rotate - ASL.L/B/W quick-count and register-count,Dn, plus ASL.W ea - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_asl>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Shift/Rotate - ASR.L/B/W quick-count and register-count,Dn, plus ASR.W ea - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_asr>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Shift/Rotate - LSL.L/B/W quick-count and register-count,Dn, plus LSL.W ea - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_lsl>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Shift/Rotate - LSR.L/B/W quick-count and register-count,Dn, plus LSR.W ea - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_lsr>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Shift/Rotate - ROL.L/B/W quick-count and register-count,Dn, plus ROL.W ea - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_rol>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Shift/Rotate - ROR.L/B/W quick-count and register-count,Dn, plus ROR.W ea - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_ror>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Shift/Rotate - ROXL.L/B/W quick-count and register-count,Dn, plus ROXL.W ea - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_roxl>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Shift/Rotate - ROXR.L/B/W quick-count and register-count,Dn, plus ROXR.W ea - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_roxr>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Test Operand - TST.B/.W/.L Dn and all seven data-alterable ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_tst>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Move Address - MOVEA.W/.L all source ea forms,An - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_movea>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Add Address - ADDA.W/.L all source ea forms,An - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_adda>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Sub Address - SUBA.W/.L all source ea forms,An - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_suba>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Compare Address - CMPA.W/.L all source ea forms,An - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_cmpa>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Add Immediate - ADDI.B/W/L Dn and all seven data-alterable ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_addi>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Sub Immediate - SUBI.B/W/L Dn and all seven data-alterable ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_subi>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU And Immediate - ANDI.B/W/L Dn, #imm,CCR, and all seven data-alterable ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_andi>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Or Immediate - ORI.B/W/L Dn, #imm,CCR, and all seven data-alterable ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_ori>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Eor Immediate - EORI.B/W/L Dn, #imm,CCR, and all seven data-alterable ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_eori>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Compare Immediate Memory - CMPI.B/W/L all seven data-alterable ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_cmpi>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Exception Entry - am_cpu_raise_exception, ILLEGAL, RTE - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_exception>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Exception TRAP - TRAP #0-#15 - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_trap>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Move USP - MOVE An,USP, MOVE USP,An - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_move_usp>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Move CCR - MOVE ea,CCR all twelve addressing modes - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_move_ccr>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Move SR - MOVE ea,SR all twelve addressing modes - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_move_sr>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Compare Memory to Memory - CMPM.B/.W/.L - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_cmpm>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Program Control - JMP ea, JSR ea, all seven forms each - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_jmp_jsr>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Program Control - LINK, UNLK - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_link_unlk>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - NEG.B/.W/.L, Dn and all seven data-alterable memory forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_neg>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - NEGX.B/.W/.L, Dn and all seven data-alterable memory forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_negx>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - ADDX.B/.W/.L and SUBX.B/.W/.L, Dy,Dx and predecrement forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_addx_subx>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - ABCD and SBCD, Dy,Dx and predecrement forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_abcd_sbcd>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - NBCD, Dn and all seven data-alterable memory forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_nbcd>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU TAS, Dn and all seven data-alterable memory forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_tas>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU RTR - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_rtr>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU TRAPV - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_trapv>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU CHK.W Dy,Dx - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_chk>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU EXG Dx,Dy / Ax,Ay / Dx,Ay - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_exg>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU RESET and STOP - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_reset_stop>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - MULU.W/MULS.W Dy,Dx and all ten remaining source ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_mulu_muls>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Arithmetic - DIVU.W/DIVS.W Dy,Dx and all ten remaining source ea forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_divu_divs>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU MOVEM.W ea,register-list - memory-to-register, word size - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_movem>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU MOVEM.W register-list,ea - register-to-memory, word size - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_movem_write>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU MOVEM.L both directions, all fourteen forms - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_movem_long>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU MOVEP.W/.L both directions - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_movep>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, instruction fetch only - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - MOVE AI slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_data>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - ADD/SUB slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_add_sub>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - AND/OR slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_and_or>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - immediate slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_immediate>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - single-operand slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_single_operand>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - shift/rotate slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_shift_rotate>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - read-only slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_read_only>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - EOR/ADDQ/SUBQ slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_eor_addq_subq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - MULU/MULS/DIVU/DIVS/CHK slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_mul_div_chk>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - MOVE/CMPI/TST slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_move_cmpi_tst>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - CCR/SR/extend slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_ccr_sr_extend>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - MOVEM slice, final - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_movem>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Address Error, data access - SP-relative slice - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_address_error_sp_relative>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Autovectored Interrupt Entry - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_interrupt>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Machine Timing - Master Clock, CCK - test suite..."
    COMMAND $<TARGET_FILE:test_timing_master_clock>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing Exposure - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_exposure>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing - actual access-count cross-check - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_access_count>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B1 - MOVE/MOVEA - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_move>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B2 - ADD/ADDA - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_add>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B3 - SUB/SUBA - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_sub>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B4 - AND/OR - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_and_or>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B5 - EOR - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_eor>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B6 - CMP/CMPA - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_cmp>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B7 - ADDI/SUBI - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_addi_subi>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B7 slice 2 - ANDI/EORI/ORI - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_andi_eori_ori>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B7 slice 3 - CMPI - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_cmpi>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B7 slice 4 - MOVEQ - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_moveq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B7 slice 5 - ADDQ/SUBQ - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_addq_subq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B8 slice 1 - CLR/NEG/NEGX/NOT - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_clr_neg_negx_not>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B8 slice 2 - NBCD - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_nbcd>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B8 slice 3 - TAS - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_tas>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B8 slice 4 - Scc - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_scc>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B8 slice 5 - TST - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_tst>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B9 - Table 8-7 Shift/Rotate - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_shift_rotate>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B10 - Table 8-8 Bit Manipulation - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_bit_manipulation>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B11 - Table 8-9 Conditional - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_conditional>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B12 - Table 8-10 JMP/JSR/LEA/PEA - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_jmp_jsr_lea_pea>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B13 - Table 8-10 MOVEM - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_movem>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B14 - Table 8-11 Multiprecision - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_multiprecision>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B15 - Table 8-12 Miscellaneous - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_miscellaneous>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B16 - Table 8-13 MOVEP - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_movep>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Instruction Timing, data batch B17 - Table 8-4 MULU/MULS/DIVU/DIVS - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_timing_mul_div>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Machine Timing - The Timed Bus Path - test suite..."
    COMMAND $<TARGET_FILE:test_machine_timed_bus>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Machine Timing - Boundary Poll, Clause ii, STOP, the interrupt entry - test suite..."
    COMMAND $<TARGET_FILE:test_machine_boundary_poll>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Memory System - The Historical Map - test suite..."
    COMMAND $<TARGET_FILE:test_memory_map>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - the 8520 CIA chip core - test suite..."
    COMMAND $<TARGET_FILE:test_cia_core>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - the 8520 pair wired into the machine - test suite..."
    COMMAND $<TARGET_FILE:test_machine_cia>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - the interrupt backbone, INTENA/INTREQ and the derived IPL - test suite..."
    COMMAND $<TARGET_FILE:test_machine_interrupts>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - E-synchronized CIA access, the third bus access class - test suite..."
    COMMAND $<TARGET_FILE:test_esync_access>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Historical Boot - the autovectored interrupt acknowledge as an E-synchronized cycle - test suite..."
    COMMAND $<TARGET_FILE:test_iack_esync>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - the Agnus skeleton, the beam registers, DMACON and VERTB - test suite..."
    COMMAND $<TARGET_FILE:test_agnus_skeleton>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - bitplane DMA, the fetch engine, the slot theft and the threaded storage path - test suite..."
    COMMAND $<TARGET_FILE:test_bitplane_dma>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - the Copper, the first guest-programmable agent and the second DMA competitor in the denial loop - test suite..."
    COMMAND $<TARGET_FILE:test_copper>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - sprite DMA, the eight fixed-slot channels and the first fixed-grid DMA client - test suite..."
    COMMAND $<TARGET_FILE:test_sprite_dma>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - audio DMA, the four request-driven channels and the third engine class - test suite..."
    COMMAND $<TARGET_FILE:test_audio_dma>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Real-Time Fidelity Recovery - the audio quiescence gate: the equivalence at every colour clock, against fifteen goldens the PRE-CHANGE engine wrote - test suite..."
    COMMAND $<TARGET_FILE:test_audio_quiescence>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Platform Output - the Paula audio output representation: byte selection, the live-volume read, stereo sides and the accessor golden - test suite..."
    COMMAND $<TARGET_FILE:test_audio_output>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - disk DMA, the double-write arming interlock, the drive boundary and the first memory-writing DMA channel in the model - test suite..."
    COMMAND $<TARGET_FILE:test_disk_dma>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Platform Input - the disk controller FIFO and the controller's own write serializer clock, against an event model of ADR-0031 Amendment A1's rules as oracle - test suite..."
    COMMAND $<TARGET_FILE:test_disk_fifo>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Historical Boot - the disk sense lines: the internal drive DF0 present and empty, CIA-A PA2-PA5 derived from CIA-B SEL0* before every guest read - test suite..."
    COMMAND $<TARGET_FILE:test_disk_sense>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Platform Input - the drive and the medium: DF0 with a diskette, the mechanism and the sense lines, the index, track synthesis against independent vectors and the cyclic decoder - test suite..."
    COMMAND $<TARGET_FILE:test_disk_drive>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0476 WORDSYNC whole-track read test suite..."
    COMMAND $<TARGET_FILE:test_wordsync_track_read>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - the serial UART, the first bit-serial machinery in the model and its first character-stream boundary - test suite..."
    COMMAND $<TARGET_FILE:test_serial_uart>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Real-Time Fidelity Recovery - the serial quiescence gate: the equivalence at every colour clock, against eighteen goldens the PRE-CHANGE engine wrote - test suite..."
    COMMAND $<TARGET_FILE:test_serial_quiescence>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - the blitter, the last Agnus DMA engine, the first participant with no slot of its own and the first with a yield rule about the 68000 - test suite..."
    COMMAND $<TARGET_FILE:test_blitter>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0496 blitter nasty unit - three colour clocks, the released slot at either parity - ADR-0036 A2..."
    COMMAND $<TARGET_FILE:test_blitter_nasty_unit>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0549 idle claim - an idle blitter slot leaves the bus open, ADR-0036 A3, in the machine tree..."
    COMMAND $<TARGET_FILE:test_idle_claim>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0549 idle claim - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_idle_claim_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0551 scroll delayed load - the scroll of BPLCON1 as a delayed load, ADR-0037 A1, in the machine tree..."
    COMMAND $<TARGET_FILE:test_scroll_delayed_load>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0551 scroll delayed load - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_scroll_delayed_load_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0556 spooky pictures - LINE mode D follows C, ADR-0036 A4, and lores BPU 7 fetched as four planes and shown as six, ADR-0026 A2 and ADR-0037 A2, in the machine tree..."
    COMMAND $<TARGET_FILE:test_spooky_pictures>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0556 spooky pictures - the same rules in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_spooky_pictures_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0557 sprite control line - the first control fetch of a field on line 25 PAL and 20 NTSC, ADR-0028 A1, in the machine tree..."
    COMMAND $<TARGET_FILE:test_sprite_ctrl_line>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0557 sprite control line - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_sprite_ctrl_line_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0563 register-write latency - a level change made by a register write reaches the sample 3 CCK later, CC-41, ADR-0023 A2, in the machine tree..."
    COMMAND $<TARGET_FILE:test_ipl_write_latency>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0563 register-write latency - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_ipl_write_latency_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0563 T-DIFF - the two trees step by step, six cases and five random register programs, a stopped CPU slow path and caller actions among them, byte-identical traces..."
    COMMAND bash ${R0563_TESTS}/run_ipl_diff.sh $<TARGET_FILE:test_ipl_write_latency> $<TARGET_FILE:test_ipl_write_latency_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0563 T-TEXT - the rule in both trees, equal except the declared lines of A3, the three note sites, the scope of the pointer, the read before the retire, nothing between the stamp and the return..."
    COMMAND bash ${R0563_TESTS}/check_ipl_text.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0563 T-EQUIV - I1, N-3 and the mask equivalence after every step in the Reference, the new machine against a second one in lockstep, the reset corner, ADR-0023 A3..."
    COMMAND bash ${R0563_TESTS}/run_ipl_equiv.sh $<TARGET_FILE:test_ipl_write_latency> $<TARGET_FILE:test_ipl_write_latency_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 A the WORDSYNC gate closed by the starting DSKLEN write, CC-42, ADR-0031 A3, in the machine tree..."
    COMMAND $<TARGET_FILE:test_games_a_wordsync>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 a_wordsync - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_games_a_wordsync_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 B the CIA serial output, 16 Timer A underflows to SP, CC-43/44/45, ADR-0022 A2, in the machine tree..."
    COMMAND $<TARGET_FILE:test_games_b_cia_output>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 b_cia_output - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_games_b_cia_output_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 C chip RAM repeated through 1FFFFF, CC-46, ADR-0016 A1, in the machine tree..."
    COMMAND $<TARGET_FILE:test_games_c_chip_repeat>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 c_chip_repeat - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_games_c_chip_repeat_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 D the hires unit at a clamped DDFSTOP of D8, the node0072 formula, the full-range sweep, ADR-0026 A3, in the machine tree..."
    COMMAND $<TARGET_FILE:test_games_d_hires_d8>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 d_hires_d8 - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_games_d_hires_d8_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 E the Address Error stacked PC, CC-47, the decoder against every handler and the premise against the base frames, ADR-0011 A1, in the machine tree..."
    COMMAND $<TARGET_FILE:test_games_e_ae_pc> ${R0565_TESTS}/e_premise_base.txt
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 e_ae_pc - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_games_e_ae_pc_ref> ${R0565_TESTS}/e_premise_base.txt
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 F the trace exception, CC-48, ADR-0087, in the machine tree..."
    COMMAND $<TARGET_FILE:test_games_f_trace>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 f_trace - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_games_f_trace_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 G VPOSW bit 15 writes LOF, a non-interlaced wrap keeps it, C-IL3 and C-IL7, ADR-0040 A1 / ADR-0025 A1, in the machine tree..."
    COMMAND $<TARGET_FILE:test_games_g_vposw>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 g_vposw - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_games_g_vposw_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 the twin texts - the seven rules A-G statement for statement in both trees, D with its one declared substitution, spec J item 7..."
    COMMAND bash ${R0565_TESTS}/check_r0565_twins.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 D-A3.1 A3.2 - the machine text of the D clause against the Reference text, all 2097152 DDFSTRT and DDFSTOP cases, ADR-0026 A3 addendum..."
    COMMAND bash ${R0565_TESTS}/check_d_addendum_equiv.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-WIN - the window as a flip-flop on the counter of Denise 2..455, the vertical tail below the picture end, the gate of the picture line, sprites on the counter, CLXDAT 0 after reset, ADR-0037 A3 ADR-0038 A1, in the machine tree..."
    COMMAND $<TARGET_FILE:test_right_edge>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-WIN - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_right_edge_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-WIN - the machine tree in the AM_CORES layout..."
    COMMAND $<TARGET_FILE:test_right_edge_cores>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-WIN at the picture end B = 30 and B = 36, both trees, RE-3.5..."
    COMMAND $<TARGET_FILE:test_right_edge_b30>
    COMMAND $<TARGET_FILE:test_right_edge_ref_b30>
    COMMAND $<TARGET_FILE:test_right_edge_b36>
    COMMAND $<TARGET_FILE:test_right_edge_ref_b36>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-QUIET-EQ - the closed-form quiet run against the per-period loop, about 2.36 million cases, B = 15 30 36, both trees, ADR-0054 A2..."
    COMMAND $<TARGET_FILE:test_right_edge_quiet_b15>
    COMMAND $<TARGET_FILE:test_right_edge_quiet_ref_b15>
    COMMAND $<TARGET_FILE:test_right_edge_quiet_b30>
    COMMAND $<TARGET_FILE:test_right_edge_quiet_ref_b30>
    COMMAND $<TARGET_FILE:test_right_edge_quiet_b36>
    COMMAND $<TARGET_FILE:test_right_edge_quiet_ref_b36>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-STEP-EQ and T-REPLAY-EQ - den_tick with the window span and the period pairs, and am_denise_replay, against the per-period rule, B = 15 30 36, revision 5.3..."
    COMMAND $<TARGET_FILE:test_right_edge_step_b15>
    COMMAND $<TARGET_FILE:test_right_edge_step_b30>
    COMMAND $<TARGET_FILE:test_right_edge_step_b36>
    COMMAND $<TARGET_FILE:test_right_edge_replay_b15>
    COMMAND $<TARGET_FILE:test_right_edge_replay_b30>
    COMMAND $<TARGET_FILE:test_right_edge_replay_b36>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-LAYOUT - the four bytes in the slack, every offset and size as in the base, plain and AM_CORES, last in am_chipset_t of the Reference..."
    COMMAND $<TARGET_FILE:test_right_edge_layout>
    COMMAND $<TARGET_FILE:test_right_edge_layout_cores>
    COMMAND $<TARGET_FILE:test_right_edge_layout_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-DIFF - the two trees step by step, the four bytes at every clock and every row, ten programs, two declared exceptions..."
    COMMAND bash ${R0580_TESTS}/run_right_edge_diff.sh $<TARGET_FILE:test_right_edge> $<TARGET_FILE:test_right_edge_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-TEXT and T-SPELL - the text of the rule in both trees, the constant spelled once per tree, no loop in the quiet run, RE-9.1 RE-3.4..."
    COMMAND bash ${R0580_TESTS}/check_right_edge_text.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-COUPLE - the blanking start of R0579 against the end of the picture, 938 - 908 = 2 x 15 in both trees, and RM38 one apart, spec 7.7..."
    COMMAND bash ${R0580_TESTS}/check_picture_end_coupling.sh
    COMMAND bash ${R0580_TESTS}/check_picture_end_coupling.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0553 sprite predicate - an armed channel with zero data counts as quiet, ADR-0042 A1, the machine against its comparator..."
    COMMAND $<TARGET_FILE:test_denise_sprq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0555 T-CLX - CLXDAT at the read: every value equal on the serial, deferred and cores schedules, the delay generator and a SWITCH run, ADR-0085 D2..."
    COMMAND $<TARGET_FILE:test_cores_clx_read>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0555 T-CLX against v2.1 - the reads equal but the predicted set of D2.4, the base tree rebuilt from git, ADR-0085 D2.4..."
    COMMAND bash ${R0555_TESTS}/clx_v21.sh ${CMAKE_BINARY_DIR} ${CMAKE_BINARY_DIR}/r0555_clx_v21
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0555 T-CLXSEQ - CLXDAT read about once a line for 2,000 fields, the barrier streams of serial and cores equal, ADR-0085 D1.4..."
    COMMAND $<TARGET_FILE:test_cores_clxseq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0555 T-MARKS - the worst case of the mark ring with the pool full, the bound 4P+7, ADR-0085 D4.8..."
    COMMAND $<TARGET_FILE:test_cores_marks>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0555 T-HOLD and T-WRAP32 - one field-end group a driver read, the chained hold, the reset, the sink changes, the K-like switch, the 2^32 wrap, ADR-0085 D4.4-D4.6..."
    COMMAND $<TARGET_FILE:test_cores_hold>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0555 T-PFULL - steps beyond the rings of the log, the inline drain with no wait and no pull, cores against serial, ADR-0085 D4.7..."
    COMMAND $<TARGET_FILE:test_cores_pfull>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0555 T-PFULL64 - T-PFULL with the 64-row log, the inline drain inside a pull with Denise behind, ADR-0085 Amendment A1..."
    COMMAND bash ${R0555_TESTS}/pfull64.sh ${CMAKE_BINARY_DIR}/r0555_pfull64
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0555 T-PUB and the structural pins, with their planted mutants, ADR-0085 D2.2, D4.3, D4.5, D7.1, D8.2..."
    COMMAND bash ${R0555_TESTS}/check_r0555_structure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0555 the selftest of the K all-P reading rule, ADR-0085 D8.1-D8.3..."
    COMMAND python3 -I ${CMAKE_SOURCE_DIR}/releases/R0555_Spooky_Real_Time/tests/target/k_allp_rule.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0504 blitter LINE D write - USEC enables the write, USED does not..."
    COMMAND $<TARGET_FILE:test_blitter_line_usec>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0505 Copper SKIP instant - the comparison three cycles after IR2..."
    COMMAND $<TARGET_FILE:test_copper_skip_instant>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0508 reference exporter test suite..."
    COMMAND $<TARGET_FILE:test_refexport>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0517 line loop and barrier test suite - the new machine on step boundaries, the hash, two runs identical..."
    COMMAND $<TARGET_FILE:test_line_loop>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0518 the Denise process - the record, the replay, the collision window, the deferred schedule, ADR-0066 - test suite..."
    COMMAND $<TARGET_FILE:test_denise_process>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0519 the Paula output process - the stage inputs on the line record, the samples by the end of the step, the field partition, the deferred schedule, ADR-0067 - test suite..."
    COMMAND $<TARGET_FILE:test_paula_output>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0520 the HAL-side models at the barrier - the boundary in every step, the two phases, the line watch, the exporters compared, ADR-0068 - test suite..."
    COMMAND $<TARGET_FILE:test_hal_boundary>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0520 the input port - the order at the boundary, the refusal and the recovery, the failing reset, ADR-0068 - test suite..."
    COMMAND $<TARGET_FILE:test_input_port>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0524 the input port two halves - the differential against the port as frozen at R0522, the recovery, the hand-off contract, ADR-0068 Amendment A1 - test suite..."
    COMMAND $<TARGET_FILE:test_input_halves>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0525 disk-image I/O - the unit: the lend, the publication, the card image, the cadence, and the persistence guarantee G1-G8 against absolute expectations, ADR-0068 Amendment A2 - test suite..."
    COMMAND $<TARGET_FILE:test_disk_io>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0525 T-DIFF - the HEAD disk code against am_disk_io, over the real storage unit and real FAT images, seeds 1..100, the whole 400-seed run is the disk_io_diff test, nothing excluded, nothing fed, ADR-0068 Amendment A2.D6..."
    COMMAND $<TARGET_FILE:test_disk_io_diff> 1 100
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0529 T-U - the swap countdown unit: the floor as the larger of its two bounds, tied to the machine constants, the countdown exact for every N from 26 to 120, ADR-0071 - test suite..."
    COMMAND $<TARGET_FILE:test_swap_unit>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0529 T-X - the model, by hashes: the zero-time swap crosses, the drive left empty for N fields does not, the longest transfer, the write across the insert, ADR-0071 - test suite..."
    COMMAND $<TARGET_FILE:test_swap_crossing>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0529 T-SEQ - the board own swap driver text over the real machine and a fake card: the eject at F, the insert at F+N, the outcomes, the refusal, /KBRST, nothing written while empty, ADR-0071 - test suite..."
    COMMAND $<TARGET_FILE:test_swap_seq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0529 T-DIFF-Z - the R0525 frozen swap against the new one, seeds 1..100, the whole 400-seed run is the swap_diff test, ADR-0071..."
    COMMAND $<TARGET_FILE:test_swap_diff> 1 100
    COMMAND $<TARGET_FILE:test_swap_diff> --slow 1 20
    COMMAND $<TARGET_FILE:test_swap_diff> --noswap 1 100
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0526 Denise unit - the protocol of the row ring and its latch, the cursor of the continuation at every split point, the collision table against the original builder, ADR-0066 Amendment A1 - test suite..."
    COMMAND $<TARGET_FILE:test_denise_unit>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0526 Denise record at machine level - immutability on the deferred schedule, the slot-return predicate, the lend seen from inside the callbacks, the full ring, ADR-0066 Amendment A1 - test suite..."
    COMMAND $<TARGET_FILE:test_denise_record_machine>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0526 T-REENTRY and T-CONT clause e - resets from the callbacks of the sink and the continuation, against the pinned output of HEAD, ADR-0066 Amendment A1..."
    COMMAND bash ${R0526_TESTS}/run_reentry.sh $<TARGET_FILE:r0526_reentry>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0527 T-FLAG - the six reads of Paula's ring-overflow flag, each seen by an executed assertion: the closing clock, the sink's attach, the deferred wait, the machine reset, the end of a step, the line boundary, ADR-0067 Amendment A1..."
    COMMAND $<TARGET_FILE:test_paula_flag>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0527 T-RPA3 - the reset storm: 63 and 64 resets between two lines run, the 65th is AM_ERROR_CAPACITY, permanent until re-attach, the step still AM_OK, ADR-0067 Amendment A1.D4..."
    COMMAND $<TARGET_FILE:test_paula_reset_storm>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0530 T-LEVEL - PORTS and EXTER follow the level of the CIA /IRQ lines: the same-colour-clock re-assert, the race, clear-then-read, a single $2008 clear, RESET, SET/CLR, in the new machine and in the corrected Frozen Reference, ADR-0023 Amendment A1..."
    COMMAND $<TARGET_FILE:test_irq_level>
    COMMAND $<TARGET_FILE:test_irq_level_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0530 T-CHAIN - the race as a 68000 level-2 handler, in both trees, ADR-0023 Amendment A1..."
    COMMAND $<TARGET_FILE:test_irq_chain>
    COMMAND $<TARGET_FILE:test_irq_chain_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0530 T-COP - 40,000 interrupt polls with a Copper INTREQ clear and /IRQ held low: the level never dips, in both trees, ADR-0023 Amendment A1.D2..."
    COMMAND $<TARGET_FILE:test_irq_copper>
    COMMAND $<TARGET_FILE:test_irq_copper_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0530 level-latch text check - the two conditions and the INTREQ-write statements are the same text in both trees, no decision reads irq_prev_*, ADR-0023 Amendment A1..."
    COMMAND bash ${R0530_TESTS}/check_level_latch_text.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0530 reference-correction check - check_reference_frozen.sh passes on the tree and fails on each tampered copy, ADR-0023 Amendment A1.D5..."
    COMMAND bash ${R0530_TESTS}/check_reference_correction.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0531 T-PRED - span_inside_run on every row of the truth table and on an exhaustive grid, in the new machine's source and the corrected Frozen Reference's, ADR-0061 Amendment A2..."
    COMMAND $<TARGET_FILE:test_lost_pred>
    COMMAND $<TARGET_FILE:test_lost_pred_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0531 T-RUN - the real layout of a 6,815-word guest track write through the machine: all eleven sectors applied, the seam straddle neither applied nor counted, in both trees, ADR-0061 Amendment A2..."
    COMMAND $<TARGET_FILE:test_lost_run>
    COMMAND $<TARGET_FILE:test_lost_run_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0531 T-REFGUARD - check_reference_frozen.sh passes on the tree with two patches and fails on each tampered copy, ADR-0061 Amendment A2.D3..."
    COMMAND bash ${R0531_TESTS}/check_reference_correction_r0531.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0549 T-REFGUARD - check_reference_frozen.sh passes on the tree with three patches and fails on each tampered copy of the third, ADR-0036 Amendment A3..."
    COMMAND bash ${R0549_TESTS}/check_reference_correction_r0549.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0551 T-REFGUARD - check_reference_frozen.sh passes on the tree with four patches and fails on each tampered copy of the fourth, ADR-0037 Amendment A1..."
    COMMAND bash ${R0551_TESTS}/check_reference_correction_r0551.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0556 T-REFGUARD - check_reference_frozen.sh passes on the tree with five patches and fails on each tampered copy of the fifth, ADR-0036 A4 and ADR-0026 and ADR-0037 A2..."
    COMMAND bash ${R0556_TESTS}/check_reference_correction_r0556.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0557 T-REFGUARD - check_reference_frozen.sh passes on the tree with six patches and fails on each tampered copy of the sixth, ADR-0028 A1..."
    COMMAND bash ${R0557_TESTS}/check_reference_correction_r0557.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0563 T-REFGUARD - check_reference_frozen.sh passes on the tree with thirteen patches - R0591, was twelve - - R0586 was eleven, ten before R0585, nine before R0584, eight before R0580, seven before R0565 - and fails on each tampered copy of the seventh, ADR-0023 A2..."
    COMMAND bash ${R0563_TESTS}/check_reference_correction_r0563.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0565 T-REFGUARD - check_reference_frozen.sh passes on the tree with thirteen patches - R0591, was twelve - - R0586, was eleven, R0585, was ten, R0584, was nine, R0580, was eight - and fails on each tampered copy of the eighth, the thirteen files, the signatures, ADR-0031 A3 ADR-0022 A2 ADR-0016 A1 ADR-0026 A3 ADR-0011 A1 ADR-0087 ADR-0040 A1..."
    COMMAND bash ${R0565_TESTS}/check_reference_correction_r0565.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 T-REFGUARD - check_reference_frozen.sh passes on the tree with thirteen patches - R0591, was twelve - - R0586 was eleven, R0585 was ten and R0584 was nine - and fails on each tampered copy of the ninth, the right edge, ADR-0037 A3 ADR-0038 A1 ADR-0054 A2..."
    COMMAND bash ${R0580_TESTS}/check_reference_correction_r0580.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-A - the motor latch takes MTR* low in the previous pin state or the new one, C-DM11 prime, ADR-0061 A4, the machine tree..."
    COMMAND $<TARGET_FILE:test_camp_a_motor>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-A - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_camp_a_motor_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-A10 - the same rule for DF1 in the external drives build..."
    COMMAND $<TARGET_FILE:test_camp_a_motor_xd>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-B - the CIA block repeats by A13 and A12, the corners are UNMAPPED, CC-49, ADR-0016 A2, the machine tree..."
    COMMAND $<TARGET_FILE:test_camp_b_cia>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-B - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_camp_b_cia_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-C - the player-2 pointing model in the machine PAD2 library and in the Frozen Reference PAD2 library, ADR-0034 A4..."
    COMMAND $<TARGET_FILE:test_camp_c_pad2>
    COMMAND $<TARGET_FILE:test_camp_c_pad2_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-C6 - the macro off, the default Frozen Reference ignores the player-2 bits as before..."
    COMMAND $<TARGET_FILE:test_camp_c_off_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-C5 - the two PAD2 models by output, 400 events, byte-identical traces..."
    COMMAND bash ${R0584_TESTS}/run_camp_c_diff.sh $<TARGET_FILE:test_camp_c_pad2> $<TARGET_FILE:test_camp_c_pad2_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-TWINS - the three rules are the same text in both trees, the early-out line present once in each, ADR-0061 A4 ADR-0016 A2 ADR-0034 A4..."
    COMMAND bash ${R0584_TESTS}/check_r0584_twins.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-OFFID - with AM_CORES_USB_PAD2 undefined the Reference pointing model is the preprocessed text of R0580, ADR-0034 A4..."
    COMMAND bash ${R0584_TESTS}/check_r0584_off_identity.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0584 T-REFGUARD - check_reference_frozen.sh passes on the tree with thirteen patches - R0591, was twelve - - R0586 was eleven, R0585 was ten - and fails on each tampered copy of the tenth, the games campaign, ADR-0061 A4 ADR-0016 A2 ADR-0034 A4..."
    COMMAND bash ${R0584_TESTS}/check_reference_correction_r0584.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0585 T-S1..T-S12 - a taken SKIP over a MOVE the Copper may not write halts the Copper, two slots spent, CC-18, ADR-0027 A2 CC-50, the machine tree..."
    COMMAND $<TARGET_FILE:test_copper_skip_halt>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0585 T-S12 - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_copper_skip_halt_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0585 T-TWINS - the SKIP_CMP block is the same text in both trees, the rule signature lines present once in each, ADR-0027 A2..."
    COMMAND bash ${R0585_TESTS}/check_r0585_twins.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0585 T-REFGUARD - check_reference_frozen.sh passes on the tree with thirteen patches - R0591, was twelve - - R0586 was eleven - and fails on each tampered copy of the eleventh, the Copper skipped MOVE, ADR-0027 A2..."
    COMMAND bash ${R0585_TESTS}/check_reference_correction_r0585.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0587 T-AB1 - the config.txt line arm_boost=1 once, its comment quoting the vendor at a pin, no other clock line, and the fourteen selftest mutants, ADR-0049 A1..."
    COMMAND bash ${R0587_TESTS}/check_config_r0587.sh
    COMMAND bash ${R0587_TESTS}/check_config_r0587.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0587 T-AB2 - the twenty-sixth layer of the declared-text chain, B12 passes with it and fails without it or with a patch that differs from its pin..."
    COMMAND bash ${R0587_TESTS}/check_layer_r0587.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0587 T-AB4 - the reader flag --expect-boost on the two real captures and the injected ones, a refused boost and a throttled or truncated capture fail apart..."
    COMMAND python3 -I -B ${R0587_TESTS}/check_expect_boost_r0587.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0589 AT-1, AT-2, AT-6, AT-9 - the option OFF by default and in no default, the one closed-world refusal configured 32 + 5 ways, the one source edit, the frozen view, the couplings K reads, ADR-0095..."
    COMMAND python3 -I -B ${R0589_HOST}/check_r0589_structure.py
    COMMAND python3 -I -B ${R0589_HOST}/check_r0589_structure.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0589 AT-2 - the ELF rule that finds the deadline compare of the wait through LTO, on fixtures, and its mutants..."
    COMMAND python3 -I -B ${R0589_HOST}/check_elf_r0589.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0589 AT-4 - the delivery guard: an image holding unpaced=on is never delivered as shipped..."
    COMMAND bash ${R0589_TARGET}/check_not_shipped_r0589.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0589 AT-5 - the K reader: its selftest with the F1 calibration on the committed capture, the injected cases on that capture, its mutants..."
    COMMAND python3 -I -B ${R0589_TARGET}/read_k_unpaced_r0589.py --selftest
    COMMAND python3 -I -B ${R0589_TARGET}/inject_k_r0589.py
    COMMAND python3 -I -B ${R0589_TARGET}/mutate_k_reader_r0589.py
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0590 AT-1..AT-3 - the F reader judges the bound T1-T5 on integers, its selftest..."
    COMMAND python3 -I -B ${R0590_TARGET}/read_f_sota_r0590.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0590 AT-7 - the H reader of the board Oracle row, its selftest..."
    COMMAND python3 -I -B ${R0590_TARGET}/read_h_sota_r0590.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0590 AT-1..AT-5, AT-7, AT-8, AT-11 - every foreseen sitting failure injected on the committed capture, the twin prefix, the H cases, the reading script end to end..."
    COMMAND bash ${R0590_TARGET}/inject_sitting_r0590.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0590 AT-4 - the mutants of the F reader, each killed by its selftest or the injector..."
    COMMAND python3 -I -B ${R0590_TARGET}/mutate_f_reader_r0590.py
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0590 AT-12 - the merges of the R0588 and dropped-frames branches: files present, zero src lines, R0588 annotated..."
    COMMAND bash ${R0590_HOST}/check_merges_r0590.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0586 T-P1..T-P9b, T-P5j - the 68000 holds two words ahead, IRD and IRC, the order of refill and write per form, JSR as WinUAE, ADR-0035 A1 CC-51, the machine tree..."
    COMMAND $<TARGET_FILE:test_prefetch_queue>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0586 T-P1..T-P9b, T-P5j - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_prefetch_queue_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0586 T-P10, T-P15 - every opcode word: the held extension word 1 equals memory holding it, the held words are the words at the new pc, the machine tree..."
    COMMAND $<TARGET_FILE:test_pq_sweep>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0586 T-P10, T-P15 - the same sweep in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_pq_sweep_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0586 T-TWINS - the CPU text of the queue is the same in both trees, the signature lines present in each, ADR-0035 A1..."
    COMMAND bash ${R0586_TESTS}/check_r0586_twins.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0586 T-REFGUARD - check_reference_frozen.sh passes on the tree with thirteen patches - R0591, was twelve - and fails on each tampered copy of the twelfth, the held words, ADR-0035 A1..."
    COMMAND bash ${R0586_TESTS}/check_reference_correction_r0586.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0586 T-BUSDISC - check_bus_discipline.sh check 1 allows only pq_peek status-only storage probe, fail-first on the base guard and mutants G1-G8, ADR-0035 A1 Text 4 extended..."
    COMMAND bash ${R0586_TESTS}/check_bus_discipline_r0586.sh ${CMAKE_SOURCE_DIR}
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0591 T-M1..T-M10 - the custom registers repeat across the DF bank by A8-A1, class ARBITRATED, both directions, the lane rule, the edges, ADR-0016 A3 CC-52, the machine tree..."
    COMMAND $<TARGET_FILE:test_custom_mirror>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0591 T-M1..T-M10 - the same rule in the Frozen Reference tree..."
    COMMAND $<TARGET_FILE:test_custom_mirror_ref>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0591 T-TWINS - the table row and decode gate of the bank are the same text in both trees, the signature lines present once in each, ADR-0016 A3..."
    COMMAND bash ${R0591_TESTS}/check_r0591_twins.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0591 T-REFGUARD - check_reference_frozen.sh passes on the tree with thirteen patches and fails on each tampered copy of the thirteenth, the custom-register mirror, ADR-0016 A3..."
    COMMAND bash ${R0591_TESTS}/check_reference_correction_r0591.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-12 - tools/check_no_rom_in_image.sh --selftest: S1-S8 on synthetic data and its seven mutants, each killed, ADR-0097 D8..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0592_Kickstart_From_SD/tests/host/check_no_rom_tool_r0592.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-10 - the logo generator: the SVGs and the social PNG as the unedited script gave them, the guard, tools/gen_splash_logo.py --check on a read-only copy, the table, ADR-0097 KS-8.4..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0592_Kickstart_From_SD/tests/host/check_logo_r0592.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-1 - the known list: size and digest, the UNKNOWN count, the messages, ADR-0097 KS-3..."
    COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_SOURCE_DIR} $<TARGET_FILE:test_kickstart_rom>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-2 - the reader on FAT images: one f_read, the call record, the refusals, the drives.txt bounds, ADR-0097 KS-2 (with and without AM_EXT_DRIVES)..."
    COMMAND $<TARGET_FILE:test_ks_reader>
    COMMAND $<TARGET_FILE:test_ks_reader_xd>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-3 - the machine from the reader's bytes against the machine from the path, every barrier hash, ADR-0097 KS-9..."
    COMMAND flock -x /home/francesco/aminds-build/.timing.lock $<TARGET_FILE:test_ks_determinism> ${AMINDS_R0521_ROM} ${AMINDS_R0521_FLOPPY_DIR}/Wb13_1.adf 600 ${R0592_TESTS}/make_ks_images.sh ${CMAKE_BINARY_DIR}/r0592_ks_determinism
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-4 - the board's ROM step text on every outcome, with its mutants, ADR-0097 KS-4, KS-8..."
    COMMAND bash ${R0592_TESTS}/check_ks_rom_step.sh ${AMINDS_R0521_ROM}
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-5 - the stop screen's geometry over every grant and the wrapper's presentation, with its mutants, ADR-0097 KS-8.3..."
    COMMAND bash ${R0592_TESTS}/check_stop_screen.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 KS-5.3(d) - the images without the ROM (plain, SMP off, cores off, substrate probe) built at dd7689d3 and at the tree: kernel8.img and the ELF identical, ADR-0097 D6..."
    COMMAND flock -x /home/francesco/aminds-build/.timing.lock bash ${R0592_TESTS}/check_off_identity_r0592.sh ${CMAKE_SOURCE_DIR}
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-6 - the reader adds no FatFs call site (f_read stays at 2, its third site and an f_* outside the storage file are killed), the machine tree includes no storage header, ADR-0097 KS-2.5..."
    COMMAND bash ${R0592_TESTS}/check_fatfs_r0592.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 B7 - the boot order with the ROM step: a refusal ends the block before the drives.txt read, the sinks and the stage; the ROM is handed in only on acceptance, ADR-0097 KS-6.1, KS-8.6..."
    COMMAND bash ${R0592_TESTS}/check_ks_boot.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 B7 mutants - K1 (the drives.txt read before the ROM step) to K6, each killed, ADR-0097 KS-6.1..."
    COMMAND bash ${R0592_TESTS}/check_ks_boot.sh --mutants
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-7 - the tree holds no ROM: RB12 over the release directory and src/hal, no kickstart_image.h, no ROM-sized array, the splash table is the logo only, ADR-0097 D1..."
    COMMAND bash ${R0592_TESTS}/check_no_rom_in_tree_r0592.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-8 - guest.c and main.c compile freestanding under -DAMINDS_KICKSTART=1 with no generated header, R-BAR-GUESTSYNTAX closed, ADR-0097 KS-5.4(c)..."
    COMMAND bash ${R0592_TESTS}/check_guest_syntax_r0592.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-11 - the build matrix: =ON configures with no ROM path, =on/yes/1 accepted, a path or =maybe REFUSED first with KS-4.4 text, a stale directory too, ADR-0097 D7..."
    COMMAND bash ${R0592_TESTS}/check_build_matrix_r0592.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-16 - the twenty-ninth layer of the frozen-view chain: the nine patches reverse-apply to the base blob, their pins, --pin idempotent, three mutants killed, ADR-0097 KS-5A..."
    COMMAND bash ${R0592_TESTS}/check_frozen_layer_r0592.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0592 AT-15 - no consumer of the Kickstart ROM depends on it or passes its path: the derivation re-run on the tree, five rules, five mutants, ADR-0097 KS-5..."
    COMMAND bash ${R0592_TESTS}/check_consumers_r0592.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0528 T-FULL, T-SINKRESET, T-NOLOG - the presentation log: a 1,170-line step on the 1,024-row log drains inline, R0555 ADR-0085 D11, and loses nothing, the branch D4 calls unreachable raises the capacity flag, the slot discipline, every machine entry refuses from inside each callback and changes nothing, a machine without a log delivers in the clock, ADR-0072..."
    COMMAND $<TARGET_FILE:test_present_unit>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0532 T-WIN - the presentation log copy range: the setter and its refusals, the windowed copy of the producer on a hand-built bus, the rows of a real machine against the unwindowed machine, the defaults, ADR-0072 Amendment A1..."
    COMMAND $<TARGET_FILE:test_window_copy>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0532 T-MEMCPY - the tiered memcpy of the board, freestanding.c itself renamed, against a byte reference over 23,552 cases, on the host and under the alignment sanitizer, ADR-0072 Amendment A1.D4..."
    COMMAND bash ${R0532_TESTS}/run_memcpy.sh ${CMAKE_SOURCE_DIR}/src/hal/rpi4/freestanding.c ${CMAKE_BINARY_DIR}/r0532_memcpy host ubsan
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0525 T-M2 - the exporter script insert: R-0069-M2 fixed in both builds, the HEAD copy shown to have the defect, ADR-0068 Amendment A2.D7..."
    COMMAND $<TARGET_FILE:test_refexport_m2>
    COMMAND $<TARGET_FILE:test_refexport_m2_head>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0521 the complete barrier hash - the group chain, group 0 as the R0520 hash, coverage, the track tap, medium_id, the field counter, ADR-0069 - test suite..."
    COMMAND $<TARGET_FILE:test_complete_hash>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0521 the exporter record - AMBAR2, the grammar, /KBRST in both exporters, the publications, ADR-0069 - test suite..."
    COMMAND $<TARGET_FILE:test_exporter_record>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0522 the board hash units - the port record sink, the BH fold against the Oracle, the BI formatter round trip, the publication fold and T7b, ADR-0070 - test suite..."
    COMMAND $<TARGET_FILE:test_board_hash>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0522 the board hash method - the board loop on the host, its captures through tools/board_compare.sh, damaged captures, ADR-0070 - test suite..."
    COMMAND $<TARGET_FILE:test_board_method>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0513 oracle frames test suite..."
    COMMAND $<TARGET_FILE:test_oracle_frames>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0514 oracle audio test suite..."
    COMMAND $<TARGET_FILE:test_oracle_audio>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0515 oracle progress test suite..."
    COMMAND $<TARGET_FILE:test_oracle_progress>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0498 audio output filter - unity DC gain, no limit cycle, no CIA dependence, determinism..."
    COMMAND $<TARGET_FILE:test_audio_output_filter>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Historical Boot - blitter LINE fidelity: the 28 Kickstart 1.3 line programs from the committed write stream, the C-BL20 and C-BL21 probes and the white-box assertion, ADR-0036 Amendment A1 - test suite..."
    COMMAND $<TARGET_FILE:test_blitter_line_kickstart>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0426 blitter structural check..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_blitter_structure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - Denise, the playfield serializer, the colour table and the first Display Representation: the first participant that produces pixels - test suite..."
    COMMAND $<TARGET_FILE:test_denise_playfield>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0427 Denise structural check..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_denise_structure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0518 the Denise process structural check - the eighteen re-homed, ADR-0066 D7..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_denise_process_structure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0452 disk sense structural check..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_disk_sense_structure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0467 drive event-closure structural check..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_drive_event_closure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0469 disk-disclosure spelling check - the two counters are printed, ceiling included..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_disk_disclosure_spelling.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0470 input-integration check - the keyboard is bound, polled and ticked..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_input_integration.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0471 pointing-integration check - the mouse is installed, bound, sunk and presented..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_pointing_integration.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0474 UART overrun check - the dropped byte is counted and the drain matches the traffic rate..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_uart_overrun.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0475 keyboard-reset check - Ctrl-Amiga-Amiga reaches the machine and the loop survives the rewind..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_kbd_reset.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0520 input-boundary check - the HAL-side models are entered at the boundary only, ADR-0068 D8..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_input_boundary.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0521 hash-coverage check - every field hashed or excluded by name, the group order, the taps and the counter in their one place, ADR-0069 D10..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_hash_coverage.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0522 board-hash check - the hash image wired as the host harness models it, ADR-0070 D9..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_board_hash.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0524 component-observation check - the input port host and machine halves, the owner tags, the one hand-off, and the prior-art rows for Denise and the Paula output, ADR-0068 Amendment A1 D4..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_component_observation.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - Denise part 2, the sprite serializers, attachment, video priority and the merge: the model first non-transitive priority resolver - test suite..."
    COMMAND $<TARGET_FILE:test_denise_sprites>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - Denise part 3, collision detection: the model first pixel-derived software-readable state and its first read-and-clear register - test suite..."
    COMMAND $<TARGET_FILE:test_denise_collisions>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Real-Time Fidelity Recovery - the Denise quiescence gate: the equivalence at every colour clock, against twenty-three goldens the PRE-CHANGE engine wrote - test suite..."
    COMMAND $<TARGET_FILE:test_denise_quiescence>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - the Denise trace oracle: three real guests, 2,000,000 steps each, every published line and, every 997 steps, the whole observable Denise state, against goldens the PRE-CHANGE engine wrote - test suite..."
    COMMAND $<TARGET_FILE:test_denise_trace>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - interlace timing: LACE, the field flop LOF and the NTSC line flop - the master clock first input from a participant - test suite..."
    COMMAND $<TARGET_FILE:test_interlace_timing>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Custom Chipset - the controller ports and potentiometers, the model first input surface - test suite..."
    COMMAND $<TARGET_FILE:test_ports>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - the controller-port pointing/switch model: the mouse and joystick reaching the machine through a model that holds no phase of its own - test suite..."
    COMMAND $<TARGET_FILE:test_pointing_model>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - the CIA-A serial receiver: the first serial INPUT surface in the model, and the keyboard shift clock - test suite..."
    COMMAND $<TARGET_FILE:test_cia_serial>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - the keyboard-model oracle against the real model - test suite..."
    COMMAND $<TARGET_FILE:test_am_kbd_real>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - the keyboard model bound to CIA-A, the whole documented path - test suite..."
    COMMAND $<TARGET_FILE:test_kbd_cia_integration>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - the Pi packet decoder against the frozen packet contract reference codec - test suite..."
    COMMAND $<TARGET_FILE:test_input_bridge>
    COMMAND ${CMAKE_COMMAND} -E echo "Checking the RPi4 input driver compiles freestanding - it is in no host link..."
    COMMAND sh ${CMAKE_SOURCE_DIR}/tools/check_rpi4_driver_syntax.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0566 - the portable usbhid units: where they live, what they include, who builds them..."
    COMMAND sh ${CMAKE_SOURCE_DIR}/releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0566 - the mutants of check_usbhid_move.sh each fail it..."
    COMMAND sh ${CMAKE_SOURCE_DIR}/releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0567 T-ENC - the USB board probe: the values of spec 6 from the units own encoders, ADR-0089..."
    COMMAND $<TARGET_FILE:test_usbp_encode>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0567 T-SEQ - the probe against the scripted non-coherent fake controller, every scenario against its pinned golden..."
    COMMAND bash ${R0567_TESTS}/run_usbp_seq.sh $<TARGET_FILE:test_usbp_seq>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0567 T-MBOX - am_fb_rpi4_probe_property through the drivers one transport, R0550 harness..."
    COMMAND bash ${R0567_TESTS}/run_usbp_mbox.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0567 T-MMU - the probe image tables differ in exactly two Device descriptors, R-SMP-MAPCOUPLE re-checked..."
    COMMAND bash ${R0567_TESTS}/run_usbp_mmu.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0567 T-READ - the sitting reader on the T-SEQ transcripts and the hand-made captures..."
    COMMAND python3 -I -B ${R0567_TESTS}/../target/read_s1.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0567 T-REF - the refusals R0567-1 to R0567-5 at configure time..."
    COMMAND bash ${R0567_TESTS}/check_usbp_refusals.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0567 T-STRUCT - the probe structure: under the option, the seam, no unmasking, one definition per address..."
    COMMAND bash ${R0567_TESTS}/check_usbp_structure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0568 T-ENC-U and T-INTV - the USB host encoders and the Interval against hand-derived literals, ADR-0090..."
    COMMAND $<TARGET_FILE:test_usbh_encode>
    COMMAND $<TARGET_FILE:test_usbh_interval>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0568 T-ENUM - the four worker units against the non-coherent fake xHCI, its hub and devices, every scenario against its pinned golden..."
    COMMAND bash ${R0568_TESTS}/run_usbh_golden.sh $<TARGET_FILE:test_usbh_enum> ${R0568_TESTS}/golden
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0568 T-CELLS - the shared cells, the log ring, the drain bounds, the stat seqlock..."
    COMMAND $<TARGET_FILE:test_usbh_cells>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0568 T-BOOT - the core-0 boot and its status-line disable against the R0567 fake, every scenario against its pinned golden..."
    COMMAND bash ${R0568_TESTS}/run_usbh_golden.sh $<TARGET_FILE:test_usb0_boot> ${R0568_TESTS}/golden_boot
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0568 T-MMU-U - the USB-host tables equal the probe tables, R-SMP-MAPCOUPLE re-checked..."
    COMMAND bash ${R0568_TESTS}/run_usbh_mmu.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0568 T-READ2 - the sitting reader on its synthetic captures..."
    COMMAND python3 -I -B ${R0568_TESTS}/../target/read_s2.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0568 T-REF2 - the refusals R0568-1 to R0568-6 at configure time..."
    COMMAND bash ${R0568_TESTS}/check_usbh_refusals.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0568 T-STRUCT-U - the USB host structure: under the option, the seam, no unmasking, no PCIe literal..."
    COMMAND bash ${R0568_TESTS}/check_usbh_structure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0568 T-WORKER - check_usb_worker.sh U1-U12 and its self-test on the fixture..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_usb_worker.sh
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_usb_worker.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - the RP2040 firmware, the R-d to R-c loop through the frozen contract - test suite..."
    COMMAND $<TARGET_FILE:test_rp2040_firmware>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - R0472 C-PAD3, the Competition Pro quirk: one VID:PID, its stored descriptor through the common walk - test suite..."
    COMMAND $<TARGET_FILE:test_pad_quirk>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - the HID-to-Amiga keymap, cross-checked against the AHRM raw-keycode tables - test suite..."
    COMMAND $<TARGET_FILE:test_am_keymap>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - the HID boot report to Amiga key edges: the SET-to-EDGE conversion, the Ctrl fold and the rollover rule - test suite..."
    COMMAND $<TARGET_FILE:test_am_hid_report>
    COMMAND ${CMAKE_COMMAND} -E echo "Running Input - HID interface mounts to keyboard presence: one keyboard is one STATUS, however many interfaces it presents - test suite..."
    COMMAND $<TARGET_FILE:test_am_hid_mount>
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Direct Dispatch Index - full-opcode-space identity, whole-table disjointness - test suite..."
    COMMAND $<TARGET_FILE:test_cpu_dispatch_index>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0366 dispatch-index restore-hole check..."
    COMMAND $<TARGET_FILE:test_cpu_dispatch_restore>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0002-R0227 static architecture check..."
    COMMAND ${CMAKE_COMMAND} -E echo "Running CPU Integration - the MicroCoreLabs MCL68 opcode suite as a real 68000 program - test suite..."
    COMMAND $<TARGET_FILE:test_mcl68_suite>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0457 flat-memory harness wrap check..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_vecmem_wraps.sh
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_no_dynamic_allocation.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0352 bus-path structural check..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_bus_discipline.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0390 Table 8-5 timing derivation check..."
    COMMAND ${CMAKE_COMMAND} -E env python3 ${CMAKE_SOURCE_DIR}/tests/check_immediate_timing_derivation.py
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0396 bus trace instrument check..."
    COMMAND $<TARGET_FILE:test_bus_trace>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0436 HAL display sink - Platform Output boundary, host mock - test suite..."
    COMMAND $<TARGET_FILE:test_display_sink>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0438 HAL audio sink - Platform Output boundary, the mixed stereo tap, host mock - test suite..."
    COMMAND $<TARGET_FILE:test_audio_sink>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0443 collision LUT - host equivalence vs the preserved oracle plus state machine..."
    COMMAND $<TARGET_FILE:test_collision_lut>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0445 Denise pipeline hoists - host equivalence vs the preserved pre-change steps 1-3 and den_colour..."
    COMMAND $<TARGET_FILE:test_denise_hoists>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0484 Denise serializer step test suite..."
    COMMAND $<TARGET_FILE:test_denise_serializer_step>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0442 colour LUT - host equivalence test - draw-path table vs inline, byte-identical..."
    COMMAND $<TARGET_FILE:test_colour_lut>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0454 audio DMA chain - the chain logic against an adversarial simulated engine and cache..."
    COMMAND $<TARGET_FILE:test_pwm_dma_chain>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0454 A3 controller instrument window - the step window, the leads, q_dl and its jumps..."
    COMMAND $<TARGET_FILE:test_audio_rs_window>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0489 audio status window - the per-status-line block: fill_min, step range, lead_min, late fields..."
    COMMAND $<TARGET_FILE:test_audio_status_window>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0460 PMU reading arithmetic - the wrap totals and the rates..."
    COMMAND $<TARGET_FILE:test_pmu_arithmetic>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0460 PMU confinement - every PMU register stays in the HAL..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_pmu_confinement.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0534 substrate probe - the structural check R1-R10 of the read-only probe - OFF is a byte-identical boot.S, one write, stack-only stores..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_substrate_probe.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0534 substrate probe - host unit test T1-T12 - the probe source itself against faked seams, nine builds..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0534_Substrate_Probe/tests/host/run_unit_tests.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0535 secondary release - the structural check R1-R28 and R6b of the release path, the vectors and the guard texts..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_smp_release.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0535 secondary release - host unit test T1-T18 - core 0 side against faked seams and fake secondaries..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0535_Secondary_Release/tests/host/run_unit_tests.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0536 barrier instrument - the structural check B1-B19 of the worker, the publish, the hook, the OFF equivalence and the refusals..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_smp_barrier.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0536 barrier instrument - host unit and live tests T1-T12 - core 0 side against faked seams, the real worker over threads..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0536_Barrier_Instrument/tests/host/run_unit_tests.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0539 SMP flip - the structural check F1-F10: the default, the refusals, the boot.S hunk, the fpcr proof, the print structure, the scan, the comments, FP-neutrality..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_smp_flip.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0539 SMP flip - host unit test F-U1..F-U6 - the compact boot line against the R0535 harness, and the capture grammar..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0539_SMP_Flip/tests/host/run_unit_tests.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0539 SMP flip - the FP/SIMD scan: the 48-instruction sample, the synthetic lines and the embedded controls of the check script..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0539_SMP_Flip/tests/host/fpsimd_filter_test.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0539 SMP flip - the self-test of the sitting rule, spec 6.5: the tiers, the blocks, the validity rules..."
    COMMAND python3 -I -B ${CMAKE_SOURCE_DIR}/releases/R0539_SMP_Flip/tests/host/flip_sitting_rule.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0540 Reference baseline - the recipe structural check RB1-RB12: the patch route, the identity proof, the options, the order..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0540_Cores_Allocation/tests/host/check_reference_recipe.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0540 Reference baseline - the self-test of the sitting rule script, spec 4.5: exact or paced, the floor, the validity rules..."
    COMMAND python3 -I -B ${CMAKE_SOURCE_DIR}/releases/R0540_Cores_Allocation/tests/host/reference_sitting_rule.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-FA - the end of a field F-A: the late-replay driver against the serial logged schedule, run B and the parked loop, ADR-0080 D7..."
    COMMAND $<TARGET_FILE:test_cores_fa>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-LAYOUT - the cores layout: cells on 128, no 64-byte line holds the words of two owners, ADR-0080 D3.3..."
    COMMAND $<TARGET_FILE:test_cores_layout>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 the OFF identity - src/machine and include/aminds preprocess to the post-deletion text with AM_CORES undefined, SPEC 7.2 a..."
    COMMAND bash ${R0541_TESTS}/off_preprocessed_identity.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-QUEUE - the pool, the ring at its limits, the full-queue wait and its position, a scripted worker, ADR-0080 D4 and D6..."
    COMMAND $<TARGET_FILE:test_cores_queue>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-QUEUE d and e - P1 at every wait and the reset open, a held pthread worker, the check library, ADR-0080 D6.4 and D9..."
    COMMAND $<TARGET_FILE:test_cores_queue_check>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-MERGE - the merge at the CLXDAT read on the cores schedule, R0555 ADR-0085 D2, was the boundary merge, a scripted worker at the bound, one past it and only inside waits, ADR-0080 D8.3..."
    COMMAND $<TARGET_FILE:test_cores_merge>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-RESET - the reset drain, the sink drains and the window refusal, a pthread worker, ADR-0080 D8.4..."
    COMMAND $<TARGET_FILE:test_cores_reset>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-STALL - the deadline: injected clock, every wait stalled and named, the host CPU clock, the watchdog classifier, ADR-0080 D10..."
    COMMAND $<TARGET_FILE:test_cores_stall>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-TEARDOWN - the quiesce, the shutdown refusal, the copy and re-init after the stop, ADR-0080 D8.4 site 9..."
    COMMAND $<TARGET_FILE:test_cores_teardown>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-MARK - the row mark equals the timing at every append, three titles 1,500 fields and run B, ADR-0080 D7.3..."
    COMMAND $<TARGET_FILE:test_cores_mark>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-SINKS - every sink callback by step, serial against cores: samples and on_frame exact, F lines, rows in order, the drain shape, ADR-0080 D14..."
    COMMAND $<TARGET_FILE:test_cores_sinks>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-SWITCH - the S/P class table over three titles against all-serial and all-cores runs, the drain-switch, AM_CORES_SWITCH..."
    COMMAND $<TARGET_FILE:test_cores_switch>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-LIVE - the pthread liveness proof: seeds 1 to 16 on two titles, the 585-line and 1,170-line steps held, the litmus, ADR-0080 D11..."
    COMMAND $<TARGET_FILE:test_cores_live> full
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-LIVE quick on the outline-atomics check library, the un-instrumented library and ThreadSanitizer..."
    COMMAND $<TARGET_FILE:test_cores_live_outline> quick
    COMMAND $<TARGET_FILE:test_cores_live_plain> quick
    COMMAND ${CMAKE_COMMAND} -E env TSAN_OPTIONS=halt_on_error=1:suppressions=${R0541_TESTS}/tsan.supp $<TARGET_FILE:test_cores_live_tsan> quick
    COMMAND ${CMAKE_COMMAND} -E env TSAN_OPTIONS=halt_on_error=1:suppressions=${R0541_TESTS}/tsan.supp $<TARGET_FILE:test_cores_teardown_tsan>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 T-WAKE-LAT - the monitor protocol latency against its ordering variants, ADR-0080 D12.4..."
    COMMAND $<TARGET_FILE:test_cores_wake_lat>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 check_cores_structure.sh - CS1 to CS10: the cells, their writers, the orders, the eight waits, the OFF identity, the -D sets - and its selftest..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_structure.sh
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_structure.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0541 mutate_cores.sh - the 25 mutants of ADR-0080 D13 on a scratch copy of the tree, each killed by its test..."
    COMMAND bash ${R0541_TESTS}/mutate_cores.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 the cores options - the thirteen refusals and the matrix C, H, W, K configured, ADR-0081 D6..."
    COMMAND bash ${R0542_TESTS}/check_cores_options.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 the real assembly worker on an aarch64 host - T-FA inputs and State of the Art with the neutral, forced-wait and K bodies, rule 8, the S-field mutant, ADR-0081 D2..."
    COMMAND $<TARGET_FILE:test_den_worker_asm>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 A1 the W image depth 32 and the hold on the host - the real assembly worker, 3,100 fields, fqw and wws above 0, the necessity at depth 256, the deadline hook, ADR-0081 Amendment A1 D21.4..."
    COMMAND $<TARGET_FILE:test_den_worker_asm_w32>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 A1 mutate_fw_hold.sh - the hold removed, its time bound removed, the moved test removed, the depth range, the W define and token, the readers and the grammar..."
    COMMAND bash ${R0542_TESTS}/mutate_fw_hold.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 row 7c mutants - the cores view of row 17 against eight mutants, ADR-0081 D17.6..."
    COMMAND bash ${R0542_TESTS}/mutate_observation_7c.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 the BF routine against the exporter on_line, ADR-0081 D8.6..."
    COMMAND $<TARGET_FILE:test_bf_routine>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 board_compare.sh selftest - step 6, the BF lines, ADR-0081 D8.5..."
    COMMAND ${CMAKE_COMMAND} -E env ORACLE=$<TARGET_FILE:oracle> bash ${CMAKE_SOURCE_DIR}/tools/board_compare.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 the BF end to end test - the H stage loop through board_compare.sh, 3,100 fields, two titles and run R, serial and cores, ADR-0081 D8.8..."
    COMMAND $<TARGET_FILE:test_cores_bf_e2e>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 mutate_bf.sh - the mutants of the BF tests, two declared equivalents counted apart..."
    COMMAND bash ${R0542_TESTS}/mutate_bf.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 the cores capture grammar selftest - the H, W and K parts, the t=60 status line, ADR-0081 D7..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_log_grammar.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 the sitting b and c rules selftest - A-Q3 c, the tripwire windows, the second readers agreeing, ADR-0081 D14..."
    COMMAND python3 -I -B ${R0542_TESTS}/cores_sitting_rule.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 Part B the K instrument on synthetic reads - the interval, the taint, the classes, the K cell reader, the pooled histogram, ADR-0081 D10.9..."
    COMMAND $<TARGET_FILE:test_k_instrument>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 Part B mutate_k_instrument.sh - the six mutants of the K instrument test..."
    COMMAND bash ${R0542_TESTS}/mutate_k_instrument.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0558 the K instrument switch bracket counts a class change only - ADR-0085 A2 - test_ksw, its mutants, the reader..."
    COMMAND $<TARGET_FILE:test_ksw>
    COMMAND bash ${R0558_TESTS}/mutate_ksw.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0558 the S1 additions to the K instrument - ADR-0085 A3 - test_probe, its mutants, the structure rules and their selftest, the tmaxf ordinal..."
    COMMAND $<TARGET_FILE:test_probe>
    COMMAND bash ${R0558_TESTS}/mutate_probe.sh
    COMMAND bash ${R0558_TESTS}/check_r0558_structure.sh
    COMMAND bash ${R0558_TESTS}/check_r0558_structure.sh --selftest
    COMMAND $<TARGET_FILE:test_fields_ordinal>
    COMMAND python3 -I ${CMAKE_SOURCE_DIR}/releases/R0558_Spooky_Core0/tests/target/k_allp_rule_ksw.py --selftest
    COMMAND python3 -I ${CMAKE_SOURCE_DIR}/releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py --selftest
    COMMAND python3 -I ${CMAKE_SOURCE_DIR}/releases/R0558_Spooky_Core0/tests/target/s1_map.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0559 T2 the audio differential harness - the machine against the Frozen Reference, observed after every write, tick and reset, the three invariants of ADR-0041 A1 D2, families R, L and P - P is period 1 on every channel, the rework of 2026-11-15..."
    COMMAND bash ${R0559_TESTS}/run_audio_diff.sh $<TARGET_FILE:test_audio_lazy_diff> $<TARGET_FILE:test_audio_lazy_diff_ref> ${CMAKE_BINARY_DIR}/r0559_audio_diff 40 200000 4 600000 16 600000
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0559 the machine-level case - a Copper MOVE on the last colour clock of a line-closing step, the barrier read at once, ADR-0041 A1 D7.5..."
    COMMAND $<TARGET_FILE:test_audio_lazy_copper> ${R0559_TESTS}/r0559_copper_barriers.golden
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0559 the state comparison of the exact counters - M15, ADR-0041 A1 D5 O5..."
    COMMAND $<TARGET_FILE:test_audio_lazy_equal>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0559 the audio lazy-countdown structural check - the closed set of observation points at four levels, ADR-0041 A1 D6..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_audio_lazy_structure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0559 the loop-split record of the board compiler - no split inside the audio engine, LS0-LS4, the rework F1 of 2026-11-15, and its selftest with the old guard back..."
    COMMAND bash ${R0559_TESTS}/../target/check_audio_loop_split.sh
    COMMAND bash ${R0559_TESTS}/../target/check_audio_loop_split.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0563 the structure of the per-colour-clock function on the board compiler against the pinned base, REPORT-ONLY - PASS or DIFFERS, a DIFFERS obliges a Spooky Town rule-L row - and its selftest with the A3 wrapper back, addendum D-A3.8 of ADR-0023 A3..."
    COMMAND ${CMAKE_COMMAND} -E env CCK_BASE_CACHE=${CMAKE_BINARY_DIR}/r0563_cck_base bash ${R0563_TESTS}/../target/check_cck_structure.sh --verify
    COMMAND ${CMAKE_COMMAND} -E env CCK_BASE_CACHE=${CMAKE_BINARY_DIR}/r0563_cck_base bash ${R0563_TESTS}/../target/check_cck_structure.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0562 A the record digests computed only while a line is attached - ADR-0066 A2 - T-SKIP, T-CHAIN, T-DIFF on the three titles, the cores no-line run, the structure rules..."
    COMMAND $<TARGET_FILE:test_digest_skip> skip
    COMMAND $<TARGET_FILE:test_digest_skip> chain --golden ${R0562_TESTS}/r0562_barrier_chain.golden
    COMMAND $<TARGET_FILE:test_digest_skip> diff -1 12
    COMMAND $<TARGET_FILE:test_digest_skip> diff 0 400 --golden ${R0562_TESTS}/r0562_barrier_chain.golden
    COMMAND $<TARGET_FILE:test_digest_skip> diff 1 400 --golden ${R0562_TESTS}/r0562_barrier_chain.golden
    COMMAND $<TARGET_FILE:test_digest_skip> diff 2 400 --golden ${R0562_TESTS}/r0562_barrier_chain.golden
    COMMAND $<TARGET_FILE:test_cores_digest_skip>
    COMMAND bash ${R0562_TESTS}/check_r0562_digest_structure.sh
    COMMAND bash ${R0562_TESTS}/check_r0562_digest_structure.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0564 the disk menu - T-PKT, T-OLD, T-FW, T-BRIDGE, T-FILTER, T-MENU, T-CAT, T-SWAP in its F and hash forms, T-PANEL, T-HASH, T-FONT - ADR-0086 and A1..."
    COMMAND $<TARGET_FILE:test_dm_packet>
    COMMAND $<TARGET_FILE:test_dm_old>
    COMMAND $<TARGET_FILE:test_dm_firmware>
    COMMAND $<TARGET_FILE:test_dm_bridge>
    COMMAND $<TARGET_FILE:test_dm_filter>
    COMMAND $<TARGET_FILE:test_dm_menu>
    COMMAND $<TARGET_FILE:test_dm_catalogue>
    COMMAND $<TARGET_FILE:test_dm_swap>
    COMMAND $<TARGET_FILE:test_dm_swap_hash>
    COMMAND bash ${R0564_TESTS}/run_panel_tests.sh
    COMMAND bash ${R0564_TESTS}/run_hash_dm.sh
    COMMAND bash ${R0564_TESTS}/check_menu_font.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0569 the Disk Menu long names - T-LN-CAT, T-LN-LOOK, T-LN-SWAP, T-LN-FAT - ADR-0086 Amendment A2..."
    COMMAND $<TARGET_FILE:test_dm_longname_cat>
    COMMAND $<TARGET_FILE:test_dm_longname_look>
    COMMAND $<TARGET_FILE:test_dm_longname_swap>
    COMMAND $<TARGET_FILE:test_dm_longname_fat>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0570 DF1-DF3 as machine profiles - the unit facts, the merged word, the D-PBON convention, the hash, ADR-0091..."
    COMMAND $<TARGET_FILE:test_xd_units>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0570 the XD layouts - the offset of Denise in the XD and the XD+cores machines, ADR-0091 D4.1, ADR-0080 D3.3..."
    COMMAND $<TARGET_FILE:test_xd_layout>
    COMMAND $<TARGET_FILE:test_cores_xd_layout>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0571 DF1-DF3 on the board - the drives.txt parser, the storage records and the identity on FAT images, ADR-0092 D2, D4..."
    COMMAND $<TARGET_FILE:test_xd_config>
    COMMAND $<TARGET_FILE:test_xd_storage>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0571 the board driver text with DF1-DF3 - the power-on diskettes, the swap per drive, the field tail, ADR-0092 D5-D7..."
    COMMAND $<TARGET_FILE:test_xd_driver>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0571 the boot order O1 in two views - the card before the composition, ADR-0092 D3..."
    COMMAND bash ${R0571_TESTS}/check_xd_boot.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0572 the menu tabs - T-XD-KEYS, T-XD-ROWS, T-XD-IDENT: F1-F4, the tab row, the marks, the statuses, R0569 composer cell for cell, ADR-0086 A3..."
    COMMAND $<TARGET_FILE:test_xd_menu>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0572 the drive light - T-XD-LIGHT a and b: the machine read-only entry and the form function, ADR-0091 A1.1, ADR-0086 A3.8-A3.10..."
    COMMAND $<TARGET_FILE:test_xd_light>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0572 the drive light on a model run - T-XD-LIGHT c: DF1 own write path, the forms a field, ADR-0086 A3.10..."
    COMMAND $<TARGET_FILE:test_xd_light_run>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0572 the board menu driver text with DF1-DF3 - T-XD-TAKE, T-XD-LIGHT d: the per-drive take, the refusals, the words, the light read, ADR-0086 A3.7..."
    COMMAND $<TARGET_FILE:test_xd_take>
    COMMAND $<TARGET_FILE:test_xd_take_hash>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0572 the font and the panel - T-XD-FONT, T-XD-PANEL: six glyphs, the span, the write form colour, the preview equals the code, ADR-0086 A3.5, A3.9..."
    COMMAND bash ${R0572_TESTS}/run_xd_panel_tests.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0572 the computed default of AMINDS_EXT_DRIVES - T-DEFAULT: the deny terms, the refusal, the banner token, the declaration above the freeze, ADR-0091 A1.2..."
    COMMAND bash ${R0572_TESTS}/check_ext_drives_default.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0573 T-ENC-K - the control-OUT encoders against KB-7.7s literals..."
    COMMAND $<TARGET_FILE:test_usbk_encode>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0573 T-CELLS - the wires cells, the ring protocol, kbts magic, core 0s order, stat.kbs seqlock..."
    COMMAND $<TARGET_FILE:test_usbk_cells>
    COMMAND $<TARGET_FILE:test_usbk_cells_off>
    COMMAND $<TARGET_FILE:test_usbk_boot>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0573 T-WIRE - the wire against the UART path, P1-P4 through the wire..."
    COMMAND $<TARGET_FILE:test_usbk_wire>
    COMMAND $<TARGET_FILE:test_usbk_wire_off>
    COMMAND $<TARGET_FILE:test_usbk_filter>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0573 Gate 3b T-PREINIT - the wire before kbd_input_init: nothing read, then everything delivered after it..."
    COMMAND $<TARGET_FILE:test_usbk_preinit> a
    COMMAND $<TARGET_FILE:test_usbk_preinit> b
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0573 T-KBD - the keyboard glue against the fake xHCI with a boot keyboard..."
    COMMAND $<TARGET_FILE:r0573_test_usbk_glue>
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0573 T-K-NAMES - usb_kbd.o names nothing of the port, the models, the menu or the bridge core 3s text names no uart0_ the cut listings the ELF when KBD_ELF names it ..."
    COMMAND bash ${R0573_TESTS}/check_kbd_names.sh
    COMMAND bash ${R0573_TESTS}/check_kbd_names.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0573 T-DRAIN - one input source per image: the wires drain against the UARTs, the ldar and stlr forms of the publication and of the drain, with their plain-instruction mutants the cut listings the ELFs with --off ..."
    COMMAND bash ${R0573_TESTS}/check_kbd_drain.sh
    COMMAND bash ${R0573_TESTS}/check_kbd_drain.sh --selftest
    COMMAND bash ${R0573_TESTS}/check_kbd_capture_order.sh ${CMAKE_SOURCE_DIR}
    COMMAND bash ${R0573_TESTS}/check_kbd_capture_order.sh --selftest ${CMAKE_SOURCE_DIR}
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-PADREP - the pad report decoder against every typed vector of MJ-7.8..."
    COMMAND $<TARGET_FILE:test_ptr_padrep>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-MOUSE - the mouse converter on recorded boot reports..."
    COMMAND $<TARGET_FILE:test_ptr_mouse>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-PTT - the pad table cell, core 0s order, core 3s reading, stat.pt seqlock, the named identity..."
    COMMAND $<TARGET_FILE:test_ptr_ptt>
    COMMAND $<TARGET_FILE:test_ptr_named>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-WIRE-P - the wire against the UART path for the mouse and the pad..."
    COMMAND $<TARGET_FILE:test_ptr_wire>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-CELLS-P - the ring with three producers, the shared publisher, the N-3 reserve..."
    COMMAND $<TARGET_FILE:test_ptr_cells>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-PTR - the mouse and joystick glue against the fake xHCI: mouse, pad, named device, room tests, slot, DEAD, pre-init reserve..."
    COMMAND $<TARGET_FILE:r0574_test_usbp_glue>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-PTR tags - the mouse units callback is one..."
    COMMAND $<TARGET_FILE:r0574_test_usbp_tags>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 N-4 T-EPRESET - a halted interrupt IN on pipe 2 or 3 is reset, disarmed, unmounted and re-armed on that pipe..."
    COMMAND $<TARGET_FILE:r0574_test_epreset>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 T-KBD-R and T-CELLS-R - R0573s own tests re-run unchanged on the candidate build with the pointing option defined..."
    COMMAND $<TARGET_FILE:r0574_test_usbk_glue_r>
    COMMAND $<TARGET_FILE:r0574_test_usbk_cells_r>
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0574 T-K-NAMES and T-DRAIN on the usb-ptr candidates cut listings - usb_ptr.o names nothing of the port, the models, the menu, the bridge, core 0s two units - usbh_kbd_free and the global publisher rows - each with its self-test..."
    COMMAND bash ${R0574_TESTS}/check_ptr_elf.sh names
    COMMAND bash ${R0574_TESTS}/check_ptr_elf.sh names --selftest
    COMMAND bash ${R0574_TESTS}/check_ptr_elf.sh drain
    COMMAND bash ${R0574_TESTS}/check_ptr_elf.sh drain --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0574 reader against printer - the real status and record printers fed to the readers parsers..."
    COMMAND python3 -I ${R0574_TESTS}/check_reader_fmt.py $<TARGET_FILE:test_ptr_fmt> ${CMAKE_SOURCE_DIR}/releases/R0574_USB_Mouse_Joystick/tests/target
    COMMAND bash ${R0575_TESTS}/run_fr_tests.sh
    COMMAND bash ${R0575_TESTS}/mutate_r0575.sh ${CMAKE_SOURCE_DIR}
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0576 T-SEL T-PROJ T-CPRO-EQ T-PADREP-X T-RECV - the Pi-only selection and projection over the unedited walk, every verdict, W1-W8, the receivers two descriptors..."
    COMMAND $<TARGET_FILE:r0576_test_pad_sel> sel
    COMMAND $<TARGET_FILE:r0576_test_pad_sel> proj
    COMMAND $<TARGET_FILE:r0576_test_pad_sel> cpro
    COMMAND $<TARGET_FILE:r0576_test_pad_sel> padrep
    COMMAND $<TARGET_FILE:r0576_test_pad_sel> recv
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0576 the model cross-check - the C piece against docs/gate1/rdesc_check.py on the corpus, the receiver and a seeded fuzz..."
    COMMAND python3 -I ${R0576_TESTS}/check_pad_model.py $<TARGET_FILE:r0576_pad_xcheck> ${CMAKE_SOURCE_DIR}/releases/R0576_USB_Other_Pads/docs/gate1/rdesc_check.py --fuzz 20000
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0576 T-PADGLUE T-WIRE-PAD T-CELLS-PA - the pad glue against the fake xHCI: the slot, the ID check, the OR, the deferral, the pool, the RP2040 order of calls..."
    COMMAND $<TARGET_FILE:r0576_test_pad_glue> glue
    COMMAND $<TARGET_FILE:r0576_test_pad_glue> wire
    COMMAND $<TARGET_FILE:r0576_test_pad_glue> cells
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0576 the re-runs on the pad candidate - R0574 T-PTT T-WIRE-P T-KBD-R T-CELLS-R T-PTR built with the pad option, the amended clauses by name..."
    COMMAND $<TARGET_FILE:r0576_test_ptr_ptt_r>
    COMMAND $<TARGET_FILE:r0576_test_ptr_wire_r>
    COMMAND $<TARGET_FILE:r0576_test_usbk_glue_r>
    COMMAND $<TARGET_FILE:r0576_test_usbk_cells_r>
    COMMAND $<TARGET_FILE:r0576_test_usbp_glue_r>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0576 T-READER - the sitting reader read_s4.py: its self-test, every foreseen failure injected, R0574 boot-1 injections re-run, the reader against the real printer..."
    COMMAND python3 -I -B ${R0576_TARGET}/read_s4.py --selftest
    COMMAND python3 -I -B ${R0576_TARGET}/inject_s4.py
    COMMAND python3 -I ${R0576_TESTS}/check_reader_fmt_pad.py $<TARGET_FILE:r0576_test_pad_fmt> ${R0576_TARGET}
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0576 T-K-NAMES and T-DRAIN on the usb-pad candidates cut listings - usb_ptr.o am_hid_select.o am_hid_descriptor.o name nothing of the port, the models, the menu, the bridge, am_pad_quirk - each with its self-test..."
    COMMAND bash ${R0576_TESTS}/check_pad_elf.sh names
    COMMAND bash ${R0576_TESTS}/check_pad_elf.sh names --selftest
    COMMAND bash ${R0576_TESTS}/check_pad_elf.sh drain
    COMMAND bash ${R0576_TESTS}/check_pad_elf.sh drain --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0577 T-DEFAULT - the computed defaults of the four USB options: the eighteen terms of S and its closed world S-CW, the chain, the configure matrix, the stale directory, ADR-0090 A6.1..."
    COMMAND bash ${R0577_TESTS}/check_default_switch.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0577 T-HU-REFUSALS - the hash image with the USB host configures, W with the host and the other refusals fire with their own messages, ADR-0090 A6.2..."
    COMMAND bash ${R0577_TESTS}/check_hu_refusals.sh ${CMAKE_SOURCE_DIR}
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0577 T-RP part a - the RP2040 configure carries no USB witness and keeps the drives, the flip core and the cores..."
    COMMAND bash ${R0577_TESTS}/check_rp_identity.sh --cfg
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0577 T-WIRE-H - the hash image record through the UART body and through the wire body, keyboard mouse Competition Pro and a standard pad, the [BI] and [BH] lines compared byte for byte..."
    COMMAND python3 -I -B ${R0577_TESTS}/compare_wire_h.py $<TARGET_FILE:r0577_test_wire_h> $<TARGET_FILE:r0577_test_wire_h_uart>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0577 T-HU-CAP - board_compare.sh unedited on H+U captures with USBH and status lines between the record lines, a cut BI line DAMAGED not FAIL..."
    COMMAND python3 -I -B ${R0577_TESTS}/check_hu_cap.py $<TARGET_FILE:r0577_test_wire_h> $<TARGET_FILE:oracle>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0577 T-READ3 - the sitting reader read_s3.py: its self-test, every foreseen failure of S3 injected - both boots, the Oracle rows, DS-11.5 by name - R0576 and R0574 injections re-run..."
    COMMAND python3 -I -B ${R0577_TARGET}/read_s3.py --selftest
    COMMAND python3 -I -B ${R0577_TARGET}/inject_s3.py
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0577 T-QTEXT - the q1-q16 and h1-h8 sentences equal in the reader, the plan and the run sheet, all in the positive form..."
    COMMAND python3 -I -B ${R0577_TARGET}/read_s3.py --qtext
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0578 T-MODEL T-WIREBITS T-PORT T-MENU T-REC - two USB joysticks as two players: the model with the owner of the first port, the wire bits, the port recovery, the menu and the record, ADR-0034 A3, ADR-0093 A3..."
    COMMAND $<TARGET_FILE:r0578_test_tp_model> model
    COMMAND $<TARGET_FILE:r0578_test_tp_model> wirebits
    COMMAND $<TARGET_FILE:r0578_test_tp_model> port
    COMMAND $<TARGET_FILE:r0578_test_tp_model> menu
    COMMAND $<TARGET_FILE:r0578_test_tp_model> rec
    COMMAND $<TARGET_FILE:r0578_test_tp_model> hashdiff
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0578 T-HASH - the model hash with no second player equals the base hash over the same script, the default libraries against the two-players variants, ADR-0069 A2..."
    COMMAND python3 -I -B ${R0578_TESTS}/compare_tp_hash.py $<TARGET_FILE:r0578_test_tp_hash_default> $<TARGET_FILE:r0578_test_tp_hash_tp> 1000
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0578 T-ASSIGN - the reconcile on core 3 against the fake xHCI: mount order, the mouse wins the first port, the group and its room, the invariants after every step, ADR-0090 A7..."
    COMMAND $<TARGET_FILE:r0578_test_tp_assign>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0578 T-E2E - core 3 and the real core 0 drain with a field hook at every frame boundary, JOY0DAT and JOY1DAT read as the Amiga reads them, ADR-0090 A7..."
    COMMAND $<TARGET_FILE:r0578_test_tp_e2e>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0578 T-OPT - the option AMINDS_USB_PAD2: its computed default, typed off, the refusal R0578-1, the RP2040 recipe and the banner token..."
    COMMAND bash ${R0578_TESTS}/check_tp_options.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0578 T-READ5 - the sitting reader read_s5.py: its self-test and every foreseen failure of S5 injected..."
    COMMAND python3 -I -B ${R0578_TARGET}/read_s5.py --selftest
    COMMAND python3 -I -B ${R0578_TARGET}/inject_s5.py
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0561 T2 the CIA differential harness - the machine against the Frozen Reference, observed after every read, write, tick, event and reset, invariants 1-5 of ADR-0022 A1 D2..."
    COMMAND bash ${R0561_TESTS}/run_cia_diff.sh $<TARGET_FILE:test_cia_lazy_diff> $<TARGET_FILE:test_cia_lazy_diff_ref> ${CMAKE_BINARY_DIR}/r0561_cia_diff 40 200000 10 100000 4 300000 20 200000
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0561 the machine-level case - a CPU write to CRA or ICR on a line-closing step, the barrier read at once, ADR-0022 A1 D7.3..."
    COMMAND $<TARGET_FILE:test_cia_lazy_barrier> ${R0561_TESTS}/r0561_cia_barriers.golden
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0561 the state comparison of the exact CIAs - M15, ADR-0022 A1 D5 O6..."
    COMMAND $<TARGET_FILE:test_cia_lazy_equal>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0561 the CIA lazy E-tick structural check - the closed set of observation points at four levels, ADR-0022 A1 D6..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cia_lazy_structure.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0561 the sitting readers - read_s1_r0561.py and read_s1b_r0561.py selftests, every foreseen failure of S1 injected into both, the readers agree to the digit..."
    COMMAND python3 -I -B ${R0561_TARGET}/read_s1_r0561.py --selftest
    COMMAND python3 -I -B ${R0561_TARGET}/read_s1b_r0561.py --selftest
    COMMAND python3 -I -B ${R0561_TARGET}/inject_s1_r0561.py --quiet
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0561 the readers mutants - each must be killed by the injected set, every pair by a case read otherwise than declared..."
    COMMAND bash ${R0561_TARGET}/mutate_read_s1_r0561.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0542 Part B the cores board structure - the wiring, the loop prints, the image kinds, the token table, the pair noinline, ADR-0081 D10.6-D10.7, D17..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_board_structure.sh
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_board_structure.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0543 the cores default flip - CD1-CD7: the computed default, the 32-configuration matrix, the built default, the boot-image bound, the registration, the closed-world rule, ADR-0082..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_default.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0543 mutate_default_flip.sh - the mutants of the computed default, the declared chain, the boot-image bound and the closed-world rule on a scratch copy..."
    COMMAND bash ${R0543_TESTS}/mutate_default_flip.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0543 row 7d mutants - the inventory of image C against its mutants, ADR-0082 D10..."
    COMMAND bash ${R0543_TESTS}/mutate_observation_7d.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0543 the sitting rule self-test, which feeds every case through its second reader too, ADR-0082 D6..."
    COMMAND python3 -I -B ${R0543_TESTS}/default_flip_rule.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 the publication clean - no wait hook with the cut, every other caller keeps it, P1-P6 over five views and eight mutants, the level-1 fix of finding B1-HANG, ADR-0084 note of 2026-10-31, ADR-0056 D7..."
    COMMAND bash ${R0546_TESTS}/check_publish_clean.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 the publication clean on the host - the real driver, 0 hook calls with the cut and 20 without, and its mutant..."
    COMMAND bash ${R0546_TESTS}/run_publish_nohook_test.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 the driver flip-core accessors on the host - the grant, shown from the checked echo, the start, the publication, ADR-0084 D3-D4..."
    COMMAND bash ${R0546_TESTS}/run_fb_flip_core_test.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 the mailbox with one owner - M1-M8 in the effective preprocessor view and their mutants, ADR-0084 D3..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_flip_mbox.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 the flip capture grammar self-test - the flip: block, the boot and WARNING lines, ADR-0084 D7..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_flip_log_grammar.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 the four old grammar checkers on a real capture and its flip twin..."
    COMMAND bash ${R0546_TESTS}/old_grammars_on_flip.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 the sitting b rule self-test - every row of D12.4, both readers agreeing, ADR-0084 D12..."
    COMMAND python3 -I -B ${R0546_TESTS}/flip_sitting_rule.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 mutate_flip_rules.sh - the mutants of the rule readers..."
    COMMAND bash ${R0546_TESTS}/mutate_flip_rules.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 the calibration reading self-test and its mutants - O1, O2, unclassified, the stops, ADR-0084 D10-D11..."
    COMMAND python3 -I -B ${R0546_TESTS}/flip_cal_reading.py --selftest
    COMMAND bash ${R0546_TESTS}/mutate_flip_cal_reading.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0546 the interlace gate mutants under the cut, ADR-0084 D6..."
    COMMAND bash ${R0546_TESTS}/mutate_interlace_gating_r0546.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0461 display window - the presented rectangle vs the model own gate, ADR-0058 D7..."
    COMMAND $<TARGET_FILE:test_display_window>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0461 window single-spelling check - the four numbers live once, in am_chipset.h..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_display_window_spelling.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0488 interlace presentation - the woven row mapping, the parities, the guards, the transitions, the gating of option b, ADR-0058 A2..."
    COMMAND $<TARGET_FILE:test_interlace_presentation>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0488 gating single-spelling check - the flip gate is one predicate in main.c and in the test..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_interlace_gating.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0550 the presented area - T-GEOM, T-WIDE, T-STD, T-LACE, T-SHORT, T-GRANTW, T-LADDER, T-FLIP5W, T-BOOT against the real driver, three builds, ADR-0058 A3..."
    COMMAND bash ${R0550_TESTS}/run_presented_area_tests.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0550 the init ladder - the real am_fb_rpi4_init against a fake firmware, I1-I10, three builds, ADR-0058 A3.D5..."
    COMMAND bash ${R0550_TESTS}/run_init_tests.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0550 the replicas - the shipped sink and the two measurement replicas present the same rectangle, byte for byte, ADR-0058 A3.D4..."
    COMMAND bash ${R0550_TESTS}/run_replica_test.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0550 the frame hash is taken before the crop - the compared quantity of the board Oracle does not depend on the rectangle..."
    COMMAND bash ${R0550_TESTS}/run_hash_test.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0550 the copy range - R0579 A5 replaced this rule - the log accepts 44 257 0 908 and the chains over the window of the sink are equal on the three titles..."
    COMMAND bash ${R0550_TESTS}/run_copy_range.sh $<TARGET_FILE:aminds_machine>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0550 the boot line on the old grammar checkers, the lines of the real function in a real capture..."
    COMMAND bash ${R0550_TESTS}/run_grammar_check.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0550 structure checks P1-P11 and their selftest..."
    COMMAND bash ${R0550_TESTS}/check_presented_area.sh
    COMMAND bash ${R0550_TESTS}/check_presented_area.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0550 mutants MA1-MA23 - each must die, M0 must pass..."
    COMMAND bash ${R0550_TESTS}/mutate_presented_area.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 the visible area - T-GEOM, T-WIDE, T-MID, T-STD, T-TAIL-ORDER, T-TAIL-ABSENT, T-TAIL-SHORT, T-LACE, T-FLIP, T-LADDER, T-BOOT against the real driver, ADR-0058 A5..."
    COMMAND bash ${R0579_TESTS}/run_visible_area_tests.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 the init ladder - the real am_fb_rpi4_init against a fake firmware, I1-I13, the three rungs, ADR-0058 A5..."
    COMMAND bash ${R0579_TESTS}/run_init_va.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 the panel at each rung - centred, never meeting the tail or the pad, ADR-0086 A5 and ADR-0058 A5..."
    COMMAND bash ${R0579_TESTS}/run_va_panel.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 the replicas - the shipped sink and the two measurement replicas compose the same row, byte for byte..."
    COMMAND bash ${R0579_TESTS}/run_replica_va.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 the frame hash is taken before the composition - the board Oracle compares the same quantity..."
    COMMAND bash ${R0579_TESTS}/run_hash_va.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 T-DET - the composed row is the same in the clock and through the log in any batch, Manifest 4.4..."
    COMMAND bash ${R0579_TESTS}/run_det.sh $<TARGET_FILE:aminds_machine>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 the copy range - the log accepts 44 257 0 908, and the composed rows through the log equal the rows in the clock on the three titles..."
    COMMAND bash ${R0579_TESTS}/run_copy_va.sh $<TARGET_FILE:aminds_machine>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 the boot line on the old grammar checkers, the lines of the real function in a real capture..."
    COMMAND bash ${R0579_TESTS}/run_grammar_va.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 structure checks P1-P15 and their selftest..."
    COMMAND bash ${R0579_TESTS}/check_visible_area.sh
    COMMAND bash ${R0579_TESTS}/check_visible_area.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 mutants MV1-MV36 - each must die or be the declared equivalent, M0 must pass..."
    COMMAND bash ${R0579_TESTS}/mutate_visible_area.sh $<TARGET_FILE:aminds_machine>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 the sitting readers - read_s1.py and read_s1b.py selftests, every foreseen failure of S1 injected into both, the readers agree to the digit..."
    COMMAND python3 -I -B ${R0579_TARGET}/read_s1.py --selftest
    COMMAND python3 -I -B ${R0579_TARGET}/read_s1b.py --selftest
    COMMAND python3 -I -B ${R0579_TARGET}/inject_s1.py --quiet
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0579 the readers mutants - each must be killed by the injected set..."
    COMMAND bash ${R0579_TARGET}/mutate_read_s1.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 the sitting readers - read_s1_r0580.py and read_s1b_r0580.py selftests, every foreseen failure of S1, H F and P, injected into both, the readers agree to the digit..."
    COMMAND python3 -I -B ${CMAKE_SOURCE_DIR}/releases/R0580_Right_Edge/tests/target/read_s1_r0580.py --selftest
    COMMAND python3 -I -B ${CMAKE_SOURCE_DIR}/releases/R0580_Right_Edge/tests/target/read_s1b_r0580.py --selftest
    COMMAND python3 -I -B ${CMAKE_SOURCE_DIR}/releases/R0580_Right_Edge/tests/target/inject_s1_r0580.py --quiet
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0580 the readers mutants - each must be killed by the injected set..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0580_Right_Edge/tests/target/mutate_read_s1_r0580.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the full height - T-TGEOM, T-TALL, T-TALL-EDGE, T-TALL-ORDER, T-TLACE, T-SHORT, T-S512, T-TLADDER, T-TFLIP, T-TBOOT against the real driver, ADR-0058 A6..."
    COMMAND bash ${R0581_TESTS}/run_full_height_tests.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the init ladder - the real am_fb_rpi4_init against a fake firmware, the tall rung first, ADR-0058 A6..."
    COMMAND bash ${R0581_TESTS}/run_init_fh.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the panel on the tall frame - top 150, the same machine lines as the 512 frame, ADR-0086 A6..."
    COMMAND bash ${R0581_TESTS}/run_fh_panel.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the per-field clean - rows 0 to 567 on the tall frame, every store inside the cleaned set..."
    COMMAND bash ${R0581_TESTS}/run_clean_fh.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the replicas - the shipped sink and the two measurement replicas compose the same tall frame, byte for byte..."
    COMMAND bash ${R0581_TESTS}/run_replica_fh.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the frame hash is the same at both heights - the board Oracle compares the same quantity..."
    COMMAND bash ${R0581_TESTS}/run_hash_fh.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 T-TDET - the tall frame is the same in the clock and through the log in any batch, Manifest 4.4..."
    COMMAND bash ${R0581_TESTS}/run_det_fh.sh $<TARGET_FILE:aminds_machine>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the copy range - the log accepts 29 284 0 908 and the tall rows through the log equal the rows in the clock on the three titles..."
    COMMAND bash ${R0581_TESTS}/run_copy_fh.sh $<TARGET_FILE:aminds_machine>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the boot line on the old grammar checkers, the lines of the real function in a real capture..."
    COMMAND bash ${R0581_TESTS}/run_grammar_fh.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the config.txt line max_framebuffer_height and its selftest..."
    COMMAND bash ${R0581_TESTS}/check_config_r0581.sh
    COMMAND bash ${R0581_TESTS}/check_config_r0581.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 structure checks Q1-Q12 and their selftest..."
    COMMAND bash ${R0581_TESTS}/check_full_height.sh
    COMMAND bash ${R0581_TESTS}/check_full_height.sh --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 mutants MT1-MT41 - each must die or be the declared equivalent, M0 must pass..."
    COMMAND bash ${R0581_TESTS}/mutate_full_height.sh $<TARGET_FILE:aminds_machine>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the sitting readers - read_s1_r0581.py and read_s1b_r0581.py selftests, every foreseen failure of S1 injected into both, the readers agree to the digit..."
    COMMAND python3 -I -B ${R0581_TARGET}/read_s1_r0581.py --selftest
    COMMAND python3 -I -B ${R0581_TARGET}/read_s1b_r0581.py --selftest
    COMMAND python3 -I -B ${R0581_TARGET}/inject_s1_r0581.py --quiet
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 the readers mutants - each must be killed by the injected set..."
    COMMAND bash ${R0581_TARGET}/mutate_read_s1_r0581.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0581 round 2 the lightened draw - T-R2-ID every pixel identical to round 1's draw, T-R2-SHAPE and its selftest, T-R2-MUT the quad loop's mutants..."
    COMMAND bash ${R0581_TESTS}/run_r2_identity.sh
    COMMAND python3 -I -B ${R0581_TESTS}/check_r2_draw.py
    COMMAND python3 -I -B ${R0581_TESTS}/check_r2_draw.py --selftest
    COMMAND bash ${R0581_TESTS}/mutate_r2_fh.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0582 the clean on core 2 - T-LAYOUT, T-RANGE, T-ACCT, T-MARK, T-TAKE on the real headers under UBSan, ADR-0084 A-4..."
    COMMAND bash ${R0582_TESTS}/run_clean_cells.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0582 the helper mutants M-ALIGN to M-STAT and M-LAYER - each must be killed, M0 must pass..."
    COMMAND bash ${R0582_TESTS}/mutate_clean_cells.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0582 structure checks K1-K10 - the publication holds no clean, the worker cleans, the grammar agrees - and their selftest..."
    COMMAND python3 -I -B ${R0582_TESTS}/check_clean_core2.py
    COMMAND python3 -I -B ${R0582_TESTS}/check_clean_core2.py --selftest
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0582 the sitting readers - read_s1_r0582.py and read_s1b_r0582.py selftests, every foreseen failure of S1 injected into both, the readers agree to the digit..."
    COMMAND python3 -I -B ${R0582_TARGET}/read_s1_r0582.py --selftest
    COMMAND python3 -I -B ${R0582_TARGET}/read_s1b_r0582.py --selftest
    COMMAND python3 -I -B ${R0582_TARGET}/inject_s1_r0582.py --quiet
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0582 the readers mutants - each must be killed by the injected set, every pair by a case read otherwise than declared..."
    COMMAND bash ${R0582_TARGET}/mutate_read_s1_r0582.sh
    ${R0583_VERIFY}
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0463 EMMC2 block device - identification, divider, transactions, error path and wait hook against a fake controller..."
    COMMAND $<TARGET_FILE:test_sd_rpi4>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0463 SHA-256 - FIPS 180-4 against the NIST example values and sha256sum..."
    COMMAND $<TARGET_FILE:test_sha256>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0463 storage path - the load, the cycle refusals and guards 1-5 against real FAT images from dosfstools and mtools..."
    COMMAND $<TARGET_FILE:test_storage_rpi4>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0480 write-through span test suite..."
    COMMAND $<TARGET_FILE:test_writeback_span>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0482 direct sector write test suite..."
    COMMAND $<TARGET_FILE:test_write_sectors>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0466 run coalescing - one CMD25 run per contiguous fragment, the directory write after the data, runs= and the LBA of a deferred failure..."
    COMMAND $<TARGET_FILE:test_storage_runs>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0463 FatFs vendoring - the pin, ffconf.h with reasons, the kernel-flag build, freestanding memcmp/strchr..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_fatfs_vendoring.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0463 storage confinement - no storage header in src/machine, FatFs only in the Pi 4 image and host HAL tests..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_storage_confinement.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0463 FatFs call sites - one file, the listed calls, the allowed open modes..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_fatfs_call_sites.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0463 output-line spelling - the R0463 prefix, the five printed lines and the 51 code names, each spelled once..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tools/check_r0463_line_spelling.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0395 fixed DMA slot grid check..."
    COMMAND $<TARGET_FILE:test_chipset_slot_grid>
    COMMAND ${CMAKE_COMMAND} -E echo "Running R0391 MOVE matrix page-image check..."
    COMMAND ${CMAKE_COMMAND} -E env python3 ${CMAKE_SOURCE_DIR}/tests/check_move_matrix_derivation.py
    # R0401 / C4 - WHICH ORACLES THIS RUN DID AND DID NOT EXERCISE.
    #
    # R0387's specification S-5 in one sentence: an absence that is not
    # counted is invisible. That rule was written about corpus cases an
    # instrument could not parse; it applies to `verify` itself just as
    # exactly. A clean checkout runs this target, sees a large green
    # PASS count, and has no way to learn it exercised two oracles out
    # of three - and that the missing one is the one that found the
    # real defects across R0367-R0393.
    #
    # Printed UNCONDITIONALLY and last. It does not fail, does not warn
    # alarmingly, and does not go looking for the corpus: its location
    # is supplied by whoever runs the sweep, so "not found here" would
    # be a statement about this machine rather than about the project.
    # The standing fact is what is stated.
    COMMAND ${CMAKE_COMMAND} -E echo ""
    COMMAND ${CMAKE_COMMAND} -E echo "=== Oracles exercised by this run ==="
    COMMAND ${CMAKE_COMMAND} -E echo "  [x] the in-house acceptance suites"
    COMMAND ${CMAKE_COMMAND} -E echo "  [x] MCL68 - the MicroCoreLabs opcode suite, run as a real 68000 program"
    COMMAND ${CMAKE_COMMAND} -E echo "  [ ] SingleStepTests/m68000 - NOT RUN BY THIS TARGET"
    COMMAND ${CMAKE_COMMAND} -E echo "      ~138 MB of third-party data, deliberately not committed."
    COMMAND ${CMAKE_COMMAND} -E echo "      It is the oracle that found most of the real defects in"
    COMMAND ${CMAKE_COMMAND} -E echo "      R0367-R0393, so a green run here is NOT the whole story."
    COMMAND ${CMAKE_COMMAND} -E echo "      Fetch it with tools/fetch_vectors.sh, then sweep it with"
    COMMAND ${CMAKE_COMMAND} -E echo "      tools/vecflat.py piped into build/am68k_vectors."
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Aminds acceptance checks: R0001 through the most recent frozen release. (R0401 replaced an enumeration of several hundred release identifiers that had stopped at R0355 and was wrong the moment any release froze - the exact defect class this release exists to eliminate. CORRECTNESS_CAMPAIGN_STATE.md is authoritative for what is frozen.)"
    DEPENDS test_copper_skip_halt test_copper_skip_halt_ref test_camp_a_motor test_camp_a_motor_ref test_camp_a_motor_xd test_camp_b_cia test_camp_b_cia_ref test_camp_c_pad2 test_camp_c_pad2_ref test_camp_c_off_ref refexport_pad2 refexport_new_pad2 r0578_test_tp_model r0578_test_tp_hash_default r0578_test_tp_hash_tp r0578_test_tp_assign r0578_test_tp_e2e r0577_test_wire_h r0577_test_wire_h_uart r0576_test_pad_fmt r0576_test_pad_sel r0576_pad_xcheck r0576_test_pad_glue r0576_test_ptr_ptt_r r0576_test_ptr_wire_r r0576_test_usbk_glue_r r0576_test_usbk_cells_r r0576_test_usbp_glue_r test_ptr_padrep test_ptr_mouse test_ptr_ptt test_ptr_named test_ptr_wire test_ptr_cells r0574_test_usbp_glue r0574_test_usbp_tags r0574_test_epreset r0574_test_usbk_glue_r r0574_test_usbk_cells_r test_ptr_fmt test_usbk_encode test_usbk_cells test_usbk_cells_off test_usbk_boot test_usbk_wire test_usbk_wire_off test_usbk_filter test_usbk_preinit r0573_test_usbk_glue test_xd_menu test_xd_light test_xd_light_run test_xd_take test_xd_take_hash test_xd_units test_xd_layout test_cores_xd_layout test_usbp_encode test_usbp_seq test_usbh_encode test_usbh_interval test_usbh_enum test_usbh_cells test_usb0_boot test_dm_packet test_dm_old test_dm_firmware test_dm_bridge test_dm_filter test_dm_menu test_dm_catalogue test_dm_swap test_dm_swap_hash test_bus_trace test_chipset_slot_grid test_display_sink test_audio_sink test_collision_lut test_denise_hoists test_denise_serializer_step test_colour_lut test_interlace_presentation test_pmu_arithmetic test_display_window test_sd_rpi4 test_sha256 test_storage_rpi4 test_storage_runs test_pwm_dma_chain test_audio_rs_window test_audio_status_window test_mcl68_suite test_machine_skeleton test_cpu_reset test_cpu_instruction_cycle
            test_cpu_moveq test_cpu_clr test_cpu_not test_cpu_swap test_cpu_ext
            test_cpu_move test_cpu_add test_cpu_sub test_cpu_cmp test_cpu_and
            test_cpu_or test_cpu_eor test_cpu_bra test_cpu_bcc test_cpu_bsr_rts
            test_cpu_scc test_cpu_dbcc test_cpu_addq test_cpu_subq test_cpu_lea
            test_cpu_pea test_cpu_btst test_cpu_bchg test_cpu_bclr test_cpu_bset
            test_cpu_asl test_cpu_asr test_cpu_lsl test_cpu_lsr test_cpu_rol
            test_cpu_ror test_cpu_roxl test_cpu_roxr test_cpu_tst test_cpu_movea
            test_cpu_adda test_cpu_suba test_cpu_cmpa
            test_cpu_addi test_cpu_subi test_cpu_andi test_cpu_ori test_cpu_eori
            test_cpu_cmpi test_cpu_exception test_cpu_trap test_cpu_move_usp
            test_cpu_move_ccr test_cpu_move_sr test_cpu_cmpm test_cpu_jmp_jsr
            test_cpu_link_unlk test_cpu_neg test_cpu_negx test_cpu_addx_subx
            test_cpu_abcd_sbcd test_cpu_nbcd test_cpu_tas test_cpu_rtr
            test_cpu_trapv test_cpu_chk test_cpu_exg test_cpu_reset_stop
            test_cpu_mulu_muls test_cpu_divu_divs test_cpu_movem
            test_cpu_movem_write test_cpu_movem_long test_cpu_movep
            test_cpu_address_error test_cpu_address_error_data
            test_cpu_address_error_add_sub test_cpu_address_error_and_or
            test_cpu_address_error_immediate test_cpu_address_error_single_operand
            test_cpu_address_error_shift_rotate test_cpu_address_error_read_only
            test_cpu_address_error_eor_addq_subq test_cpu_address_error_mul_div_chk
            test_cpu_address_error_move_cmpi_tst test_cpu_address_error_ccr_sr_extend
            test_cpu_address_error_movem test_cpu_address_error_sp_relative
            test_cpu_interrupt test_timing_master_clock
            test_cpu_timing_exposure test_cpu_timing_access_count
            test_cpu_timing_move test_cpu_timing_add test_cpu_timing_sub
            test_cpu_timing_and_or test_cpu_timing_eor test_cpu_timing_cmp
            test_cpu_timing_addi_subi test_cpu_timing_andi_eori_ori
            test_cpu_timing_cmpi test_cpu_timing_moveq
            test_cpu_timing_addq_subq test_cpu_timing_clr_neg_negx_not
            test_cpu_timing_nbcd test_cpu_timing_tas test_cpu_timing_scc
            test_cpu_timing_tst test_cpu_timing_shift_rotate
            test_cpu_timing_bit_manipulation test_cpu_timing_conditional
            test_cpu_timing_jmp_jsr_lea_pea test_cpu_timing_movem
            test_cpu_timing_multiprecision test_cpu_timing_miscellaneous
            test_cpu_timing_movep test_cpu_timing_mul_div
            test_machine_timed_bus test_machine_boundary_poll
            test_memory_map test_cpu_dispatch_index test_cpu_dispatch_restore
            test_cia_core test_machine_cia test_machine_interrupts
            test_esync_access test_iack_esync test_agnus_skeleton test_bitplane_dma
            test_copper test_sprite_dma test_audio_dma test_audio_quiescence
            test_audio_output
            test_disk_dma test_disk_fifo test_disk_fifo_full test_disk_sense
            test_disk_drive
            test_blitter test_blitter_nasty_unit test_idle_claim test_idle_claim_ref test_scroll_delayed_load test_scroll_delayed_load_ref test_spooky_pictures test_spooky_pictures_ref test_sprite_ctrl_line test_sprite_ctrl_line_ref test_ipl_write_latency test_ipl_write_latency_ref test_games_a_wordsync test_games_a_wordsync_ref test_games_b_cia_output test_games_b_cia_output_ref test_games_c_chip_repeat test_games_c_chip_repeat_ref test_games_d_hires_d8 test_games_d_hires_d8_ref test_games_e_ae_pc test_games_e_ae_pc_ref test_games_f_trace test_games_f_trace_ref test_games_g_vposw test_games_g_vposw_ref test_right_edge test_right_edge_ref test_right_edge_cores test_right_edge_b30 test_right_edge_ref_b30 test_right_edge_b36 test_right_edge_ref_b36 test_right_edge_quiet_b15 test_right_edge_quiet_ref_b15 test_right_edge_quiet_b30 test_right_edge_quiet_ref_b30 test_right_edge_quiet_b36 test_right_edge_quiet_ref_b36 test_right_edge_step_b15 test_right_edge_step_b30 test_right_edge_step_b36 test_right_edge_replay_b15 test_right_edge_replay_b30 test_right_edge_replay_b36 test_right_edge_layout test_right_edge_layout_cores test_right_edge_layout_ref test_denise_sprq test_blitter_line_usec test_copper_skip_instant test_refexport test_oracle_frames test_oracle_audio test_oracle_progress test_audio_output_filter test_blitter_line_kickstart
            test_denise_playfield test_denise_sprites
            test_denise_collisions test_denise_quiescence
            test_interlace_timing
            test_serial_uart test_serial_quiescence test_ports test_cia_serial
            test_pointing_model
            test_am_kbd_real test_kbd_cia_integration test_input_bridge
            test_rp2040_firmware test_pad_quirk test_am_keymap
            test_line_loop test_denise_process test_paula_output
            test_hal_boundary test_input_port test_complete_hash test_exporter_record
            test_board_hash test_board_method test_input_halves test_disk_io
            test_disk_io_diff test_refexport_m2 test_refexport_m2_head
            test_swap_unit test_swap_crossing test_swap_seq test_swap_diff
            test_denise_unit test_denise_record_machine r0526_reentry
            test_irq_level test_irq_level_ref test_irq_chain test_irq_chain_ref
            test_irq_copper test_irq_copper_ref test_cores_fa test_cores_layout test_cores_queue test_cores_queue_check test_cores_merge test_cores_reset test_cores_stall test_cores_teardown test_cores_mark test_cores_sinks test_cores_switch test_cores_live test_cores_live_outline test_cores_live_plain test_cores_live_tsan test_cores_teardown_tsan test_cores_wake_lat
            test_lost_pred test_lost_pred_ref test_lost_run test_lost_run_ref
            test_bf_routine test_cores_bf_e2e test_den_worker_asm refexport_new oracle test_k_instrument test_ksw test_probe test_fields_ordinal
            test_audio_lazy_diff test_audio_lazy_diff_ref test_audio_lazy_copper test_audio_lazy_equal
            test_cia_lazy_diff test_cia_lazy_diff_ref test_cia_lazy_barrier test_cia_lazy_equal
            test_den_worker_asm_w32 test_den_worker_asm_w32_at256
            test_digest_skip test_cores_digest_skip test_cores_clx_read test_clx_dump test_cores_clxseq test_cores_marks test_cores_hold test_cores_pfull
            ${R0583_DEPS}
)

# R0583 (ADR-0094 D3, NP-2.2, NP-5.4; RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"): AM_SIMD_NEON IS PRIVATE TO EVERY TARGET THAT
# ASSEMBLES A KERNEL - aminds_machine (above) and every library built from R0541_MACHINE_SOURCES (the cores, xd, tsan, d32 and tp libraries, the
# T-REPLAY library), and R0583's own tests - and to no other target: a harness that compiles am_denise.c or am_paula.c itself stays the scalar
# text. Read from each target's SOURCES after every target exists (this is the file's end), so a library added later from the same list is
# covered without an edit here. Never add_compile_definitions (check_r0583_structure.py N5).
if(AMINDS_SIMD_NEON)
    get_property(_r0583_all DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY BUILDSYSTEM_TARGETS)
    set(_r0583_n 0)
    foreach(_r0583_t IN LISTS _r0583_all)
        get_target_property(_r0583_type ${_r0583_t} TYPE)
        if(_r0583_type MATCHES "^(STATIC_LIBRARY|SHARED_LIBRARY|MODULE_LIBRARY|OBJECT_LIBRARY|EXECUTABLE)$")
            get_target_property(_r0583_src ${_r0583_t} SOURCES)
            if(_r0583_src MATCHES "am_(den|pa)_neon\\.S(;|$)")
                target_compile_definitions(${_r0583_t} PRIVATE AM_SIMD_NEON=1)
                math(EXPR _r0583_n "${_r0583_n} + 1")
            endif()
        endif()
    endforeach()
    message(STATUS "R0583 simd: AM_SIMD_NEON on ${_r0583_n} targets")
endif()
