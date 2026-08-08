cmake_minimum_required(VERSION 3.20)
project(AMinds
    VERSION 0.1.0
    DESCRIPTION "AMinds - Virtual Amiga Platform (R0001: Project Foundation)"
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Werror)

# --- R0001 placeholder target ----------------------------------------------
# This is intentionally the only build target in R0001. Its only job is to
# prove the toolchain and build system work end-to-end. Real emulator
# source code begins in R0002 (see releases/R0001_Project_Foundation/specs/
# repository_layout.md for the reasoning).
add_executable(amcheck src/bootstrap/amcheck.c)

# --- Verification -----------------------------------------------------------
enable_testing()
add_custom_target(verify
    COMMAND ${CMAKE_COMMAND} -E echo "Running repository verification..."
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/verify_repository.sh
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "R0001 acceptance check: deterministic build + repository integrity"
)
