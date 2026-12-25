# Compiler flags shared by every chem target.
#
# Floating point: the simulation's replays are bit-identical (GAME_SPEC §3,
# determinism). A fused multiply-add rounds a*b+c once, and fast-math licenses
# reassociation; both change results in the last bit, so both are forbidden on
# every chem target (and checked by chem_tests: fma_sensitive).
#
# Warnings are errors. -Wconversion is on by default; pass NO_CONVERSION for
# targets that expand godot-cpp binding macros or doctest's.
include(CheckCXXCompilerFlag)
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    check_cxx_compiler_flag(-Wno-missing-designated-field-initializers CHEM_HAS_WNO_MISSING_DESIGNATED)
endif()

# (Stage 1355, docs/TDD_1355_A_SMALLER_TREE.md) The debug information of a RelWithDebInfo build: "lines", functions, files and lines
# alone (clang's -gline-tables-only, gcc's -g1; MSVC as it was); "full" (make ... DEBUG_INFO=full), -g as CMake sets it, for a
# debugger that shows variables. -g was most of an object's bytes. The sanitizers' tree (Debug) keeps its -g.
set(CHEM_DEBUG_INFO "lines" CACHE STRING "RelWithDebInfo's debug information: lines, or full")
set(CHEM_LINES_FLAG "")
if(CHEM_DEBUG_INFO STREQUAL "lines")
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT MSVC)
        set(CHEM_LINES_FLAG "-gline-tables-only")
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        set(CHEM_LINES_FLAG "-g1")
    endif()
elseif(NOT CHEM_DEBUG_INFO STREQUAL "full")
    message(FATAL_ERROR "CHEM_DEBUG_INFO (make DEBUG_INFO=) is lines or full, not '${CHEM_DEBUG_INFO}'")
endif()

function(chem_apply_flags target)
    cmake_parse_arguments(CHEM "NO_CONVERSION" "" "" ${ARGN})
    if(MSVC)
        target_compile_options(${target} PRIVATE /fp:precise /W4 /WX /permissive-)
    else()
        target_compile_options(${target} PRIVATE
            -ffp-contract=off -fno-fast-math
            $<$<CONFIG:RelWithDebInfo>:-O3>
            -Wall -Wextra -Wpedantic -Werror -Wshadow)
        if(CHEM_LINES_FLAG)
            target_compile_options(${target} PRIVATE $<$<CONFIG:RelWithDebInfo>:${CHEM_LINES_FLAG}>)
        endif()
        if(NOT CHEM_NO_CONVERSION)
            target_compile_options(${target} PRIVATE -Wconversion)
        endif()
        # (Stage 191) LLVM's clang 21 (the Linux probe's) warns of a designated initializer that leaves a member to its
        # default, the kinds' tables' idiom (kinds.cpp); Apple's does not. Only for LLVM's: the Mac's commands as they were
        if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CHEM_HAS_WNO_MISSING_DESIGNATED)
            target_compile_options(${target} PRIVATE -Wno-missing-designated-field-initializers)
        endif()
    endif()
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)
endfunction()

# (Stage 190) The tests' own translation units, lighter than the libraries': the tests call the game's code, built at
# -O3 in its libraries, and their own code is checks and set-up. Their compile was 62 % of a build's CPU (Stage 190's
# measure). CHEM_TEST_OPT and CHEM_TEST_DEBUG (RelWithDebInfo only; the sanitizers' tree keeps its own -O2 -g):
# empty, the libraries' flags.
set(CHEM_TEST_OPT "-O1" CACHE STRING "The test binaries' own optimisation (RelWithDebInfo), e.g. -O0, -O1; empty: -O3")
set(CHEM_TEST_DEBUG "-gline-tables-only" CACHE STRING "The test binaries' own debug info (RelWithDebInfo); empty: -g")
function(chem_test_flags target)
    if(NOT MSVC)
        if(CHEM_TEST_OPT)
            target_compile_options(${target} PRIVATE $<$<CONFIG:RelWithDebInfo>:${CHEM_TEST_OPT}>)
        endif()
        if(CHEM_TEST_DEBUG AND NOT CHEM_DEBUG_INFO STREQUAL "full")
            target_compile_options(${target} PRIVATE $<$<CONFIG:RelWithDebInfo>:${CHEM_TEST_DEBUG}>)
        endif()
    endif()
endfunction()
