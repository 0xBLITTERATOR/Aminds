#!/usr/bin/env bash
#
# check_storage_confinement.sh - R0463 (ADR-0059 D9; ADR-0060 S3.4).
#
#   1. src/machine/ never includes the storage headers or anything under
#      third_party/fatfs/ (ADR-0059 D9, "in the style of
#      tests/check_pmu_confinement.sh"). include/ is swept too, because it is
#      what src/machine/ includes.
#   2. FatFs is compiled only into the Raspberry Pi 4 image and the host HAL
#      tests (ADR-0060 S3.4, "A CMake reference check enforces this"): a
#      reference to third_party/fatfs may appear in src/hal/rpi4/CMakeLists.txt
#      and, in the root CMakeLists.txt, only on an add_executable,
#      target_sources or target_include_directories line of a test_* target.
#      Any other CMake file that mentions it fails.
#
# Source-level, per file, comments stripped first - the reasons are
# check_pmu_confinement.sh's. AMINDS_CHECK_ROOT points it at another tree.
set -u
ROOT="${AMINDS_CHECK_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
FAIL=0

for t in perl grep sed find; do
    command -v "${t}" >/dev/null 2>&1 || { echo "  [FAIL] required tool '${t}' not found"; exit 1; }
done

echo "=== Checking the storage path is confined to the HAL (R0463, ADR-0059 D9) ==="
HDR='(ff|ffconf|diskio|am_sd_rpi4|am_storage_rpi4|am_sha256)\.h'
N_SWEPT=0
while IFS= read -r f; do
    rel="${f#${ROOT}/}"
    N_SWEPT=$((N_SWEPT + 1))
    CODE=$(perl -0777 -pe 's{/\*.*?\*/}{}gs; s{//[^\n]*}{}g' "${f}")
    NI=$(printf '%s\n' "${CODE}" | LC_ALL=C grep -acE "#[[:space:]]*include[[:space:]]*[<\"]([^\">]*/)?${HDR}[\">]" || true)
    NT=$(printf '%s\n' "${CODE}" | LC_ALL=C grep -ac 'third_party' || true)
    if [ "${NI}" -ne 0 ] || [ "${NT}" -ne 0 ]; then
        echo "  [FAIL] ${rel} includes a storage header (${NI}) or names third_party (${NT})"
        FAIL=1
    fi
done < <(find "${ROOT}/src/machine" "${ROOT}/include" -type f \( -name '*.c' -o -name '*.h' \))
if [ "${N_SWEPT}" -eq 0 ]; then
    echo "  [FAIL] no source found under src/machine/ or include/ - refusing to pass vacuously"
    FAIL=1
elif [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] ${N_SWEPT} files under src/machine/ and include/: no storage header, no third_party"
fi

echo "=== Checking CMake references to third_party/fatfs (R0463, ADR-0060 S3.4) ==="
CFAIL=0
N_REFS=0
while IFS= read -r f; do
    rel="${f#${ROOT}/}"
    # CMake comments run from # to the end of the line.
    while IFS= read -r hit; do
        [ -z "${hit}" ] && continue
        N_REFS=$((N_REFS + 1))
        case "${rel}" in
            src/hal/rpi4/CMakeLists.txt) ;;
            CMakeLists.txt)
                if ! printf '%s\n' "${hit}" | grep -qE '^[0-9]+:[[:space:]]*(add_executable|target_sources|target_include_directories)\(test_[A-Za-z0-9_]+[[:space:]]'; then
                    echo "  [FAIL] CMakeLists.txt:${hit%%:*} references third_party/fatfs outside a test_* target line"
                    CFAIL=1
                fi
                ;;
            *)
                echo "  [FAIL] ${rel}:${hit%%:*} references third_party/fatfs - only the Pi 4 image and host HAL tests may"
                CFAIL=1
                ;;
        esac
    done < <(sed -e 's/#.*$//' "${f}" | grep -n 'third_party/fatfs' || true)
done < <(find "${ROOT}" \( -path "${ROOT}/build*" -o -path "${ROOT}/.git" -o -path "${ROOT}/third_party" -o -path "${ROOT}/.claude" \) -prune -o -type f \( -name 'CMakeLists.txt' -o -name '*.cmake' \) -print)
if [ "${CFAIL}" -eq 0 ]; then
    echo "  [PASS] ${N_REFS} CMake reference(s) to third_party/fatfs, all in the Pi 4 image or on host test_* targets"
else
    FAIL=1
fi
exit "${FAIL}"
