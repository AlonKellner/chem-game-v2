# chem-game-v2 native toolchain.
#
#   chem_core   static, engine-free (namespace chem): the simulation kernel   core/
#   chem_lab    its objects (no archive), engine-free (namespace lab): the lab layer            game/
#   chem_capi   the C API (chem_api.h), static and shared                     capi/
#   chem_gd     shared GDExtension: the Godot host on the C API               hosts/godot/ -> engines/godot/bin
#   chem_tests / lab_tests   doctest executables, a ctest entry a source file   tests/, tests/game/
#   chem_datagen  embeds data/ in chem_core, refusing unbalanced reactions       datagen/
#   chem_tool   the headless host                                             hosts/headless/
#   chemsim     the lab from a shell, for anyone (Stage 711, T-HEAD)          hosts/chemsim/
#
# Configure/build from the repo root (docs/WORKFLOW.md):
#   make core      # tests and tools alone (native/build-core, no godot-cpp)
#   make check     # core + ctest
#   make native    # the extension (native/build, no tests) for Godot
cmake_minimum_required(VERSION 3.25)
project(chem_native LANGUAGES CXX)

option(CHEM_BUILD_TESTS "Build the doctest executables and register ctest tests" ON)
option(CHEM_BUILD_EXTENSION "Build godot-cpp and the chem_gd GDExtension library" ON)
set(CHEM_SANITIZE "" CACHE STRING "Comma-separated -fsanitize= list for every target, e.g. address,undefined")
set(CHEM_EXTENSION_OUTPUT_DIR "${CMAKE_SOURCE_DIR}/../engines/godot/bin" CACHE PATH
    "Where the GDExtension library is written (engines/godot/chem.gdextension points at engines/godot/bin)")

# ccache when installed. Content-keyed, so a branch switch or a stash that
# restores a file compiles nothing twice. Stage 68: one cache for every worktree,
# the project's own (CHEM_CCACHE_DIR, its own size; the user's ccache untouched),
# with paths under the worktree's root made relative and the working directory
# left out (base_dir, hash_dir), so a worktree compiles what another already has.
get_filename_component(CHEM_WORKTREE_ROOT "${CMAKE_SOURCE_DIR}/.." ABSOLUTE)
if(APPLE)
    set(CHEM_CACHE_HOME "$ENV{HOME}/Library/Caches/chem-game-v2")
elseif(DEFINED ENV{XDG_CACHE_HOME})
    set(CHEM_CACHE_HOME "$ENV{XDG_CACHE_HOME}/chem-game-v2")
else()
    set(CHEM_CACHE_HOME "$ENV{HOME}/.cache/chem-game-v2")
endif()
set(CHEM_CCACHE_DIR "${CHEM_CACHE_HOME}/ccache" CACHE PATH "the project's ccache, shared by its worktrees")
set(CHEM_CCACHE_SIZE "80G" CACHE STRING "the project's ccache's size")
# (Stage 1005, docs/TDD_1005_CCACHE_ROOM.md) 40G was full (37.2G, some 230 cleanups a day): what one tree compiled was
# evicted before the next took it. A build configured before keeps its cache's 40G unless moved here; a size given
# on the command line (CI: 1500M) is kept
if(CHEM_CCACHE_SIZE STREQUAL "40G")
    set(CHEM_CCACHE_SIZE "80G" CACHE STRING "the project's ccache's size" FORCE)
endif()
option(CHEM_CCACHE_SHARED "compile through the project's shared ccache" ON)
find_program(CHEM_CCACHE ccache)
if(CHEM_CCACHE AND CHEM_CCACHE_SHARED)
    # (a normal variable, over a launcher an older configure left in the cache; the compiler's version in the key,
    # as /usr/bin/c++ is a shim whose mtime and content do not change with the compiler)
    # (Stage 1005) the size in the cache's own ccache.conf, not on each compile's line: a size changed again changes no
    # compile command, so no tree recompiles for it
    file(MAKE_DIRECTORY "${CHEM_CCACHE_DIR}")
    set(_conf "max_size = ${CHEM_CCACHE_SIZE}\n")
    if(EXISTS "${CHEM_CCACHE_DIR}/ccache.conf")
        file(READ "${CHEM_CCACHE_DIR}/ccache.conf" _had)
    endif()
    if(NOT "${_had}" STREQUAL "${_conf}")
        file(WRITE "${CHEM_CCACHE_DIR}/ccache.conf" "${_conf}")
    endif()
    foreach(lang CXX C)
        set(CMAKE_${lang}_COMPILER_LAUNCHER "${CMAKE_COMMAND};-E;env;CCACHE_DIR=${CHEM_CCACHE_DIR};CCACHE_BASEDIR=${CHEM_WORKTREE_ROOT};CCACHE_NOHASHDIR=1;CCACHE_COMPILERCHECK=string:${CMAKE_CXX_COMPILER_ID}-${CMAKE_CXX_COMPILER_VERSION};${CHEM_CCACHE}")
    endforeach()
elseif(CHEM_CCACHE AND NOT DEFINED CMAKE_CXX_COMPILER_LAUNCHER)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CHEM_CCACHE}" CACHE STRING "compiler launcher (ccache)")
endif()

# A link is a function of its objects: macOS writes each object's mtime into the
# binary's debug map; zeroed, relinking the same objects gives the same bytes.
# The gates' result cache keys on the binaries (tools/gate_cache.py).
if(APPLE AND NOT DEFINED CMAKE_CXX_LINKER_LAUNCHER)
    set(CMAKE_CXX_LINKER_LAUNCHER "${CMAKE_COMMAND};-E;env;ZERO_AR_DATE=1" CACHE STRING "linker launcher (deterministic links)")
    set(CMAKE_C_LINKER_LAUNCHER "${CMAKE_COMMAND};-E;env;ZERO_AR_DATE=1" CACHE STRING "linker launcher (deterministic links)")
endif()
# And no path of the worktree in an object (Stage 68): the debug info's directory is "." (the sources' paths are
# relative, ccache's base_dir). A binary's debug map still names its objects by their whole paths: relative ones
# (-oso_prefix) left a sanitizer's report and atos without a line; the gates' cache reads a binary with its
# worktree's root left out (tools/gate_cache.py), so two worktrees on one commit still share their results.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-fdebug-compilation-dir=.)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# (Stage 212) Windows: the C library's getenv and kin as on every other platform (not "deprecated"); doctest prints
# through <ostream>, which MSVC's library does not bring in with <string_view>
if(WIN32)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS DOCTEST_CONFIG_USE_STD_HEADERS _USE_MATH_DEFINES)
endif()

get_property(CHEM_IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT CHEM_IS_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

# Sanitizers apply to everything configured below this line, godot-cpp included,
# so instrumented and uninstrumented code never mix in one binary.
if(CHEM_SANITIZE)
    add_compile_options(-fsanitize=${CHEM_SANITIZE} -fno-omit-frame-pointer)
    add_compile_definitions(CHEM_SANITIZED=1) # costs are measured there, not bounded
    add_link_options(-fsanitize=${CHEM_SANITIZE})
endif()
# (Stage 761) A build-time generator runs unsanitized in a sanitizers' tree: what it makes is kept by its inputs (the same
# bits on every machine, Stage 257), the lab's own code is sanitized where the tests run it, and a flame rung solved under
# the sanitizers took hours (remote run 51063197151: cancelled at 90 min, after 85 min of chem_flamegen)
function(chem_unsanitized target)
    if(CHEM_SANITIZE)
        foreach(prop COMPILE_OPTIONS LINK_OPTIONS)
            get_target_property(opts ${target} ${prop})
            if(opts)
                list(FILTER opts EXCLUDE REGEX "^-fsanitize=|^-fno-omit-frame-pointer$")
                set_target_properties(${target} PROPERTIES ${prop} "${opts}")
            endif()
        endforeach()
    endif()
endfunction()

# (Stage 118) The coverage tree (native/build-cov; tools/impact.py, make impact-map): every entry's reach, the sources
# it ran and the data it read, so the result cache keys an entry by what it reached (docs/WORKFLOW.md)
option(CHEM_COVERAGE "Build with clang's source-based coverage, each test entry run by tools/cov_launcher.sh" OFF)
if(CHEM_COVERAGE)
    add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
    add_link_options(-fprofile-instr-generate)
endif()

include(cmake/fp.cmake)

# (Stage 251) The web: the extension a side module of Godot's threaded web template (Emscripten 4.0.20, wasm32, shared
# memory; godot-cpp's web platform). Every object takes threads (shared memory is all or none) and wasm's own
# exceptions (godot-cpp's setjmp is wasm's, which JavaScript's exceptions cannot sit beside), as the lab catches them
# wherever a JSON's shape is refused. The template's main module has no exceptions' runtime (no __cxa_throw, no
# personality): the side module carries its own, Emscripten's libc++abi and libunwind for wasm's exceptions (4.0.20
# names them "legacyexcept": the legacy instructions, the template's own), linked
# in (CHEM_WEB_EH_LIBS, found once Emscripten's cache has them). The generators run on the machine that builds:
# CHEM_HOST_TOOLS is a native tree's (`chem_datagen`, `chem_glassgen` built there first).
if(EMSCRIPTEN)
    add_compile_options(-pthread -fwasm-exceptions -sSUPPORT_LONGJMP=wasm)
    add_link_options(-pthread -fwasm-exceptions -sSUPPORT_LONGJMP=wasm)
    if(NOT CHEM_WEB_EH_LIBS)
        # a main module that throws, built once with these flags: Emscripten's cache then holds the PIC libraries
        set(probe "${CMAKE_BINARY_DIR}/eh_probe")
        file(MAKE_DIRECTORY "${probe}")
        file(WRITE "${probe}/probe.cpp" "#include <stdexcept>\nint main(int n, char **) { try { if (n > 5) throw std::runtime_error(\"x\"); } catch (const std::exception &) { return 1; } return 0; }\n")
        execute_process(COMMAND "${CMAKE_CXX_COMPILER}" -O2 -pthread -fwasm-exceptions -sSUPPORT_LONGJMP=wasm -sMAIN_MODULE=2 -fPIC
                "${probe}/probe.cpp" -o "${probe}/probe.js" RESULT_VARIABLE probe_failed)
        if(probe_failed)
            message(FATAL_ERROR "the web's exceptions probe did not build")
        endif()
        execute_process(COMMAND "${CMAKE_CXX_COMPILER}" --cflags OUTPUT_VARIABLE em_cflags)
        string(REGEX MATCH "--sysroot=([^ ]+)" _ "${em_cflags}")
        set(em_sysroot "${CMAKE_MATCH_1}")
        file(GLOB abi "${em_sysroot}/lib/wasm32-emscripten/pic/libc++abi*-mt*wasmexcept*.a" "${em_sysroot}/lib/wasm32-emscripten/pic/libc++abi*-mt*legacyexcept*.a")
        file(GLOB unwind "${em_sysroot}/lib/wasm32-emscripten/pic/libunwind*-mt*wasmexcept*.a" "${em_sysroot}/lib/wasm32-emscripten/pic/libunwind*-mt*legacyexcept*.a")
        if(NOT abi OR NOT unwind)
            file(GLOB all "${em_sysroot}/lib/wasm32-emscripten/pic/*.a")
            message(FATAL_ERROR "no PIC libc++abi/libunwind for wasm's exceptions with threads under ${em_sysroot}: ${all}")
        endif()
        # (the release's, not the debug's: that one names __throw_exception_with_stack_trace and __assert_fail, which the
        # template's release main module has not)
        list(FILTER abi EXCLUDE REGEX "-debug")
        list(FILTER unwind EXCLUDE REGEX "-debug")
        if(NOT abi OR NOT unwind)
            message(FATAL_ERROR "no release (non-debug) libc++abi/libunwind for wasm's exceptions under ${em_sysroot}")
        endif()
        list(GET abi 0 abi)
        list(GET unwind 0 unwind)
        set(CHEM_WEB_EH_LIBS "${abi};${unwind}" CACHE STRING "the side module's own exceptions' runtime (Stage 251)")
        message(STATUS "the web's exceptions' runtime: ${CHEM_WEB_EH_LIBS}")
    endif()
    set(CHEM_HOST_TOOLS "" CACHE PATH "a native build tree holding chem_datagen and chem_glassgen (the web's generators)")
    if(NOT CHEM_HOST_TOOLS)
        message(FATAL_ERROR "the web build runs its generators from a native tree: -DCHEM_HOST_TOOLS=<native/build-...>")
    endif()
    set(CHEM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
endif()

# -------------------------------------------------------------------- chem_core
file(GLOB CHEM_CORE_SOURCES CONFIGURE_DEPENDS core/src/*.cpp)

# The game's data, embedded (data/elements.json, species.json, reactions.json):
# chem_datagen derives the element counts from the formulas and builds the tables
# through the core's own validation, so a reaction that does not balance in every
# element and in charge fails the build (GAME_SPEC §4.3). The generated tables
# repeat the proof as a static_assert.
get_filename_component(CHEM_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../data" ABSOLUTE)
set(CHEM_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
if(EMSCRIPTEN)
    add_executable(chem_datagen IMPORTED)
    set_target_properties(chem_datagen PROPERTIES IMPORTED_LOCATION "${CHEM_HOST_TOOLS}/chem_datagen")
else()
    # (Stage 478) the tables' reader (native/tables) is what reads the data here, compiled in with the core's sources it
    # stands on: the species' validation, the core's math and the media
    add_executable(chem_datagen datagen/datagen.cpp tables/src/tables.cpp tables/src/media.cpp tables/src/phases.cpp tables/src/salts.cpp tables/src/acids.cpp tables/src/groups.cpp core/src/species.cpp core/src/math.cpp core/src/media.cpp # (Stage 341: species.cpp fits with chem::log)
        core/src/thermo.cpp core/src/excess.cpp core/src/excess_pitzer.cpp core/src/excess_born.cpp core/src/excess_nrtl.cpp core/src/excess_redlich_kister.cpp core/src/excess_neutral.cpp core/src/conduit.cpp core/src/emulsion.cpp # (Stage 563: a salt's constant from how much water holds, by the activities)
        game/src/sha256.cpp) # (Stage 1225: the official model's identity, its files' SHA-256)
    target_include_directories(chem_datagen PRIVATE core/include datagen tables/include game/include)
    target_include_directories(chem_datagen SYSTEM PRIVATE extern)
    chem_apply_flags(chem_datagen)
endif()
# (Stage 1805) every optics table a medium reads ("table": its csv) is embedded too: a csv edited alone embeds again
file(GLOB CHEM_OPTICS_TABLES CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/optics/*.csv")
add_custom_command(
    OUTPUT "${CHEM_GEN_DIR}/builtin_tables.cpp" "${CHEM_GEN_DIR}/builtin_optics.cpp" "${CHEM_GEN_DIR}/builtin_flow.cpp" "${CHEM_GEN_DIR}/include/chem/builtin_ids.hpp"
        "${CHEM_GEN_DIR}/flame.json" "${CHEM_GEN_DIR}/lab_include/lab/flame_data.hpp" # (Stage 1293: data/flame.json worked out from the tables)
    COMMAND chem_datagen "${CHEM_DATA_DIR}" "${CHEM_GEN_DIR}"
    DEPENDS chem_datagen "${CHEM_DATA_DIR}/flame.json" "${CHEM_DATA_DIR}/walls.json" "${CHEM_DATA_DIR}/elements.json" "${CHEM_DATA_DIR}/species.json" "${CHEM_DATA_DIR}/reactions.json" "${CHEM_DATA_DIR}/solutions.json" "${CHEM_DATA_DIR}/liquids.json" "${CHEM_DATA_DIR}/flow.json" "${CHEM_DATA_DIR}/electrodes.json" "${CHEM_DATA_DIR}/estimators.json"
            "${CHEM_DATA_DIR}/optics/media.json" "${CHEM_DATA_DIR}/optics/cie_1931_2deg.csv" "${CHEM_DATA_DIR}/optics/d65.csv"
            "${CHEM_DATA_DIR}/optics/flame_ch.csv" "${CHEM_DATA_DIR}/optics/flame_c2.csv" "${CHEM_DATA_DIR}/optics/flame_co2.csv" # (Stage 498)
            "${CHEM_DATA_DIR}/optics/flame_soot.csv" # (Stage 535)
            ${CHEM_OPTICS_TABLES} # (Stage 1805)
    COMMENT "Embedding the species and reactions (data/), every reaction balanced")

add_library(chem_core STATIC ${CHEM_CORE_SOURCES} "${CHEM_GEN_DIR}/builtin_tables.cpp" "${CHEM_GEN_DIR}/builtin_optics.cpp" "${CHEM_GEN_DIR}/builtin_flow.cpp")
target_include_directories(chem_core PUBLIC core/include "${CHEM_GEN_DIR}/include")
set_target_properties(chem_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
# CHEM_ASSERT policy (core/include/chem/error.hpp): abort in Debug, report through
# the error sink and continue otherwise. PUBLIC so every consumer agrees with core.
target_compile_definitions(chem_core PUBLIC "CHEM_ASSERT_ABORTS=$<IF:$<CONFIG:Debug>,1,0>")
chem_apply_flags(chem_core)

# ------------------------------------------------------------------ chem_tables
# (Stage 478, GAME_SPEC §4.1 "A table set") The tables' reader: the data's files read into a table set, at build
# (chem_datagen, above, compiles its sources) and in play (a lab opened on a set read while the game runs).
file(GLOB CHEM_TABLES_SOURCES CONFIGURE_DEPENDS tables/src/*.cpp)
add_library(chem_tables STATIC ${CHEM_TABLES_SOURCES})
target_include_directories(chem_tables PUBLIC tables/include)
target_include_directories(chem_tables SYSTEM PRIVATE extern)
target_link_libraries(chem_tables PUBLIC chem_core)
set_target_properties(chem_tables PROPERTIES POSITION_INDEPENDENT_CODE ON)
chem_apply_flags(chem_tables)

# --------------------------------------------------------------------- chem_lab
# The glassware table (data/glassware.json, GAME_SPEC §12.3), embedded as text; read again when it changes.
file(READ "${CHEM_DATA_DIR}/glassware.json" CHEM_GLASSWARE_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/glassware.json")
configure_file(game/glassware_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/glassware_data.hpp" @ONLY)
# Boiling's bubbles' data (data/boiling.json, GAME_SPEC §11, Stage 45), embedded the same way.
file(READ "${CHEM_DATA_DIR}/boiling.json" CHEM_BOILING_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/boiling.json")
configure_file(game/boiling_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/boiling_data.hpp" @ONLY)
# (Stage 715) The lab's sounds' data (data/sound.json, GAME_SPEC §13.22), embedded the same way.
file(READ "${CHEM_DATA_DIR}/sound.json" CHEM_SOUND_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/sound.json")
configure_file(game/sound_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/sound_data.hpp" @ONLY)
# (Stage 745) every glassware size's shell modes (data/glass_modes.json: chem_tool glass-modes makes it), embedded the same way.
file(READ "${CHEM_DATA_DIR}/glass_modes.json" CHEM_GLASS_MODES_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/glass_modes.json")
configure_file(game/glass_modes_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/glass_modes_data.hpp" @ONLY)
# A liquid's surface's data (data/surface.json, GAME_SPEC §11, Stage 165), embedded the same way.
file(READ "${CHEM_DATA_DIR}/surface.json" CHEM_SURFACE_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/surface.json")
configure_file(game/surface_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/surface_data.hpp" @ONLY)
# The drops' data (data/drops.json, GAME_SPEC §11 Drops, Stage 174), embedded the same way.
file(READ "${CHEM_DATA_DIR}/drops.json" CHEM_DROPS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/drops.json")
configure_file(game/drops_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/drops_data.hpp" @ONLY)
# A vessel's wall as rings (data/walls.json, GAME_SPEC §6, Stage 53), embedded the same way.
file(READ "${CHEM_DATA_DIR}/walls.json" CHEM_WALLS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/walls.json")
configure_file(game/walls_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/walls_data.hpp" @ONLY)
# A thermal camera's palettes and gains (data/thermal.json, GAME_SPEC §13, Stage 48), embedded the same way.
file(READ "${CHEM_DATA_DIR}/thermal.json" CHEM_THERMAL_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/thermal.json")
configure_file(game/thermal_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/thermal_data.hpp" @ONLY)
# A flame's lines and bands (data/flame.json, GAME_SPEC §12, Stage 82): (Stage 1293) embedded by chem_datagen, above, with
# what it derives from the tables (its fuels' molar masses, diffusivities and boiling points; its air's viscosity) worked out.
# Heat shimmer's constants (data/shimmer.json, GAME_SPEC §12.5 Heat shimmer, Stage 319), embedded the same way (apart
# from data/flame.json, so they are not chem_flamegen's: a change to them solves no flame again).
file(READ "${CHEM_DATA_DIR}/shimmer.json" CHEM_SHIMMER_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/shimmer.json")
configure_file(game/shimmer_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/shimmer_data.hpp" @ONLY)
# A precipitate's flocs (data/flocs.json, GAME_SPEC §11 A precipitate's flocs, Stage 316), embedded the same way.
file(READ "${CHEM_DATA_DIR}/flocs.json" CHEM_FLOCS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/flocs.json")
configure_file(game/flocs_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/flocs_data.hpp" @ONLY)
# A precipitate's grains' refractive index (data/grains.json, GAME_SPEC §12, Stage 457), embedded the same way.
file(READ "${CHEM_DATA_DIR}/grains.json" CHEM_GRAINS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/grains.json")
configure_file(game/grains_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/grains_data.hpp" @ONLY)
# The bench centrifuge (data/centrifuges.json, GAME_SPEC §13 centrifuge, Stage 468), embedded the same way.
file(READ "${CHEM_DATA_DIR}/centrifuges.json" CHEM_CENTRIFUGES_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/centrifuges.json")
configure_file(game/centrifuges_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/centrifuges_data.hpp" @ONLY)
# A buoyant plume's laws (data/plume.json, GAME_SPEC §12.5 Heat shimmer, Stage 319), embedded the same way.
file(READ "${CHEM_DATA_DIR}/plume.json" CHEM_PLUME_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/plume.json")
configure_file(game/plume_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/plume_data.hpp" @ONLY)
# Discharge lamps' lines (data/lamps.json, GAME_SPEC §12.5, Stage 85), embedded the same way.
file(READ "${CHEM_DATA_DIR}/lamps.json" CHEM_LAMPS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/lamps.json")
configure_file(game/lamps_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/lamps_data.hpp" @ONLY)
# The author mode's palette (data/palette.json, GAME_SPEC §13.11, Stage 220), embedded the same way.
file(READ "${CHEM_DATA_DIR}/palette.json" CHEM_PALETTE_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/palette.json")
configure_file(game/palette_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/palette_data.hpp" @ONLY)
# What each thing in the supplies cabinet is (data/about.json, GAME_SPEC §13.1 Supplies, Stage 246), embedded the same way.
file(READ "${CHEM_DATA_DIR}/about.json" CHEM_ABOUT_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/about.json")
configure_file(game/about_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/about_data.hpp" @ONLY)
# (Stage 1432) The given calculators and the constants a formula names (data/calculators.json, GAME_SPEC §13.34), embedded the same way.
file(READ "${CHEM_DATA_DIR}/calculators.json" CHEM_CALCULATORS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/calculators.json")
configure_file(game/calculators_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/calculators_data.hpp" @ONLY)
# The physics knobs' catalogue (data/knobs.json, GAME_SPEC §13.19, Stage 269), embedded the same way.
file(READ "${CHEM_DATA_DIR}/knobs.json" CHEM_KNOBS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/knobs.json")
configure_file(game/knobs_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/knobs_data.hpp" @ONLY)
# What a hot thing does to the hands that hold it (data/burn.json, GAME_SPEC §13.24, Stage 1551), embedded the same way.
file(READ "${CHEM_DATA_DIR}/burn.json" CHEM_BURN_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/burn.json")
configure_file(game/burn_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/burn_data.hpp" @ONLY)

# What a gas does to the person at the bench (data/breath.json, GAME_SPEC §13.24, Stage 1220), embedded the same way.
file(READ "${CHEM_DATA_DIR}/breath.json" CHEM_BREATH_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/breath.json")
configure_file(game/breath_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/breath_data.hpp" @ONLY)
# The lights' colour names' areas (data/light_names.json, GAME_SPEC §13.18, Stage 1152), embedded the same way.
file(READ "${CHEM_DATA_DIR}/light_names.json" CHEM_LIGHT_NAMES_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/light_names.json")
configure_file(game/light_names_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/light_names_data.hpp" @ONLY)
# The colour names' reference colours (data/colour_names.json, GAME_SPEC §13.18, Stage 273; tools/colour_names.py), embedded the same way.
file(READ "${CHEM_DATA_DIR}/colour_names.json" CHEM_COLOUR_NAMES_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/colour_names.json")
configure_file(game/colour_names_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/colour_names_data.hpp" @ONLY)
# (Stage 1240) The screen's font's advances (data/font_metrics.json, GAME_SPEC §13.25; tools/font_metrics.py), embedded the same way.
file(READ "${CHEM_DATA_DIR}/font_metrics.json" CHEM_FONT_METRICS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/font_metrics.json")
configure_file(game/font_metrics_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/font_metrics_data.hpp" @ONLY)
# (Stage 1423) Each substance's structure picture (data/structure_pictures.json, GAME_SPEC §13.26; made by chem_tool structures
# from the SMILES of data/species.json and data/structures.json), embedded the same way.
# Pieces of 30,000 bytes: a string literal past 65,536 is more than a compiler must take (-Woverlength-strings); the file is
# ASCII, so no piece cuts a character.
file(READ "${CHEM_DATA_DIR}/structure_pictures.json" chem_structure_pictures)
string(LENGTH "${chem_structure_pictures}" chem_structure_pictures_n)
set(CHEM_STRUCTURE_PICTURES_PIECES "")
set(chem_at 0)
while(chem_at LESS chem_structure_pictures_n)
    string(SUBSTRING "${chem_structure_pictures}" ${chem_at} 30000 chem_piece)
    string(APPEND CHEM_STRUCTURE_PICTURES_PIECES "R\"pictures(${chem_piece})pictures\",\n")
    math(EXPR chem_at "${chem_at} + 30000")
endwhile()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/structure_pictures.json")
configure_file(game/structure_pictures_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/structure_pictures_data.hpp" @ONLY)
# (Stage 1173) The metal chart (data/metal_chart.json, GAME_SPEC §13.29; made by chem_tool metal-chart from the engine's own
# equilibria), embedded the same way.
file(READ "${CHEM_DATA_DIR}/metal_chart.json" CHEM_METAL_CHART_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/metal_chart.json")
configure_file(game/metal_chart_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/metal_chart_data.hpp" @ONLY)
# (Stage 1368) The acid chart (data/acid_chart.json, GAME_SPEC §13.30; made by chem_tool acid-chart from the engine's own
# equilibria) and the measured constants it shows beside its own (data/acid_constants.json), embedded the same way.
file(READ "${CHEM_DATA_DIR}/acid_chart.json" CHEM_ACID_CHART_JSON)
file(READ "${CHEM_DATA_DIR}/acid_constants.json" CHEM_ACID_CONSTANTS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/acid_chart.json" "${CHEM_DATA_DIR}/acid_constants.json")
configure_file(game/acid_chart_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/acid_chart_data.hpp" @ONLY)
# The substances' names for a reader (data/names.json, docs/TDD_1163_SUBSTANCE_NAMES.md, Stage 1163), embedded the same way.
file(READ "${CHEM_DATA_DIR}/names.json" CHEM_NAMES_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/names.json")
configure_file(game/names_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/names_data.hpp" @ONLY)
# (Stage 1867) The reactions' names for a reader (data/reaction_names.json, GAME_SPEC §13.24), embedded the same way, in parts: a
# compiler takes no string over 16 KB (MSVC).
file(READ "${CHEM_DATA_DIR}/reaction_names.json" CHEM_REACTION_NAMES_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/reaction_names.json")
string(LENGTH "${CHEM_REACTION_NAMES_JSON}" CHEM_REACTION_NAMES_LENGTH)
set(CHEM_REACTION_NAMES_PARTS "")
set(CHEM_REACTION_NAMES_AT 0)
while(CHEM_REACTION_NAMES_AT LESS CHEM_REACTION_NAMES_LENGTH)
    string(SUBSTRING "${CHEM_REACTION_NAMES_JSON}" ${CHEM_REACTION_NAMES_AT} 8000 CHEM_REACTION_NAMES_PART)
    string(APPEND CHEM_REACTION_NAMES_PARTS "R\"names(${CHEM_REACTION_NAMES_PART})names\",\n")
    math(EXPR CHEM_REACTION_NAMES_AT "${CHEM_REACTION_NAMES_AT} + 8000")
endwhile()
configure_file(game/reaction_names_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/reaction_names_data.hpp" @ONLY)
# (Stage 1254) The elements' names, atomic numbers and weights for the element's card (data/elements.json, GAME_SPEC §13.26), embedded the same way.
file(READ "${CHEM_DATA_DIR}/elements.json" CHEM_ELEMENTS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/elements.json")
configure_file(game/elements_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/elements_data.hpp" @ONLY)
# (Stage 1277) The compendium's category labels' rules (data/labels.json, GAME_SPEC §13.27), embedded the same way.
file(READ "${CHEM_DATA_DIR}/labels.json" CHEM_LABELS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/labels.json")
configure_file(game/labels_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/labels_data.hpp" @ONLY)
# (Stage 1622) The named mixtures (data/mixtures.json, GAME_SPEC §13.27), embedded the same way.
file(READ "${CHEM_DATA_DIR}/mixtures.json" CHEM_MIXTURES_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/mixtures.json")
configure_file(game/mixtures_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/mixtures_data.hpp" @ONLY)
# The instruments' resolutions and errors (data/instruments.json, GAME_SPEC §13, Readings; Stage 50), embedded the same way.
file(READ "${CHEM_DATA_DIR}/instruments.json" CHEM_INSTRUMENTS_JSON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_DATA_DIR}/instruments.json")
configure_file(game/instruments_data.hpp.in "${CHEM_GEN_DIR}/lab_include/lab/instruments_data.hpp" @ONLY)
# Every shape of the glassware table made at build time (Stage 68): chem_glassgen compiles glassware.cpp as the lab
# does, makes each shape, and writes it out to the last bit; glass::find takes them (making them was more than half a
# short test's time, and the game's opening). test_glassware.cpp holds each to glass::make.
if(EMSCRIPTEN)
    add_executable(chem_glassgen IMPORTED)
    set_target_properties(chem_glassgen PROPERTIES IMPORTED_LOCATION "${CHEM_HOST_TOOLS}/chem_glassgen")
else()
    # (Stage 257) with the core's math: the shapes through chem::portable, the same bits on every machine that builds
    add_executable(chem_glassgen datagen/glassgen.cpp game/src/glassware.cpp core/src/math.cpp)
    target_include_directories(chem_glassgen PRIVATE game/include core/include "${CHEM_GEN_DIR}/lab_include")
    target_include_directories(chem_glassgen SYSTEM PRIVATE extern)
    target_compile_definitions(chem_glassgen PRIVATE CHEM_GLASSGEN=1)
    set_target_properties(chem_glassgen PROPERTIES POSITION_INDEPENDENT_CODE ON) # (compiled as chem_lab's)
    chem_apply_flags(chem_glassgen)
    chem_unsanitized(chem_glassgen)
endif()
set(CHEM_GLASSWARE_BUILT "${CHEM_GEN_DIR}/lab_include/lab/glassware_built.inc")
add_custom_command(
    OUTPUT "${CHEM_GLASSWARE_BUILT}"
    COMMAND chem_glassgen "${CHEM_GLASSWARE_BUILT}"
    DEPENDS chem_glassgen "${CHEM_DATA_DIR}/glassware.json"
    COMMENT "Making every shape of the glassware table (data/glassware.json)")
# (Stage 1429, GAME_SPEC §13 A balloon's shape) a balloon's rubber simulated on each mouth at each volume of
# data/balloon.json at build time: chem_balloongen compiles the membrane's solver (balloon_solve.cpp) as the lab does, and
# writes each shape's few numbers out to the last bit; balloon.cpp reads them back. test_balloon.cpp holds the solver to its
# source and the numbers to the solver.
if(EMSCRIPTEN)
    add_executable(chem_balloongen IMPORTED)
    set_target_properties(chem_balloongen PROPERTIES IMPORTED_LOCATION "${CHEM_HOST_TOOLS}/chem_balloongen")
else()
    add_executable(chem_balloongen datagen/balloongen.cpp game/src/balloon_solve.cpp core/src/math.cpp)
    target_include_directories(chem_balloongen PRIVATE game/include core/include)
    target_include_directories(chem_balloongen SYSTEM PRIVATE extern)
    set_target_properties(chem_balloongen PROPERTIES POSITION_INDEPENDENT_CODE ON) # (compiled as chem_lab's)
    chem_apply_flags(chem_balloongen)
    chem_unsanitized(chem_balloongen)
endif()
set(CHEM_BALLOON_BUILT "${CHEM_GEN_DIR}/lab_include/lab/balloon_built.inc")
add_custom_command(
    OUTPUT "${CHEM_BALLOON_BUILT}"
    COMMAND chem_balloongen "${CHEM_BALLOON_BUILT}" --data "${CHEM_DATA_DIR}/balloon.json" --walls "${CHEM_DATA_DIR}/instruments.json"
    DEPENDS chem_balloongen "${CHEM_DATA_DIR}/balloon.json" "${CHEM_DATA_DIR}/instruments.json"
    COMMENT "A balloon's shapes on each mouth at each volume (data/balloon.json)"
    VERBATIM)
# Every burner's ladder of flame fields solved at build time (Stage 313, GAME_SPEC §12.5): chem_flamegen compiles
# the solver (flame_solve.cpp, Stage 481: apart from the ladders' reading) as the lab does, solves each rung (side by
# side), and writes them out to the last bit;
# flame_field::table() takes them. test_flame_field.cpp holds what they measured to their sources.
if(EMSCRIPTEN)
    add_executable(chem_flamegen IMPORTED)
    set_target_properties(chem_flamegen PROPERTIES IMPORTED_LOCATION "${CHEM_HOST_TOOLS}/chem_flamegen")
else()
    add_executable(chem_flamegen datagen/flamegen.cpp game/src/flame_solve.cpp game/src/flame_solve_data.cpp core/src/math.cpp game/src/sha256.cpp
        "${CHEM_GEN_DIR}/lab_include/lab/flame_data.hpp") # (Stage 1293: chem_datagen's)
    # (Stage 481) the solver's sources, from the repository's root: their text is each rung's key (with what of the
    # data it read); its self-test holds that they include nothing of the repository's the list leaves out
    target_include_directories(chem_flamegen PRIVATE game/include core/include "${CHEM_GEN_DIR}/lab_include")
    target_include_directories(chem_flamegen SYSTEM PRIVATE extern)
    set_target_properties(chem_flamegen PROPERTIES POSITION_INDEPENDENT_CODE ON) # (compiled as chem_lab's)
    find_package(Threads REQUIRED)
    target_link_libraries(chem_flamegen PRIVATE Threads::Threads)
    chem_apply_flags(chem_flamegen)
    chem_unsanitized(chem_flamegen)
endif()
# (Stage 716) drops' plumes solved ahead of time, as the flames are: chem_plumegen compiles the solver
# (drop_plume_solve.cpp) and its packing as the lab does; each run kept by what it is made of (their source text, the
# data's solve and the run's numbers), in the generators' cache beside the flames' rungs (tools/flame_fields.py
# --kind plume: solved on the runners and shared, as theirs); `--one` a drop alone (the design's sheets)
if(EMSCRIPTEN)
    add_executable(chem_plumegen IMPORTED)
    set_target_properties(chem_plumegen PROPERTIES IMPORTED_LOCATION "${CHEM_HOST_TOOLS}/chem_plumegen")
else()
    add_executable(chem_plumegen datagen/plumegen.cpp game/src/drop_plume_solve.cpp game/src/drop_plume_pack.cpp core/src/math.cpp game/src/sha256.cpp)
    target_include_directories(chem_plumegen PRIVATE game/include core/include)
    target_include_directories(chem_plumegen SYSTEM PRIVATE extern)
    set_target_properties(chem_plumegen PROPERTIES POSITION_INDEPENDENT_CODE ON) # (compiled as chem_lab's)
    find_package(Threads REQUIRED)
    target_link_libraries(chem_plumegen PRIVATE Threads::Threads)
    chem_apply_flags(chem_plumegen)
endif()
set(CHEM_FLAME_FIELD_BUILT "${CHEM_GEN_DIR}/lab_include/lab/flame_field_built.inc")
# (Stage 354) The solve is the build's longest step on a runner (10 to 13 minutes of 4 cores): (Stage 481,
# docs/TDD_481_FLAME_SOLVE_KEYS.md) each rung is kept by what it is made of (the solver's source text, the values of
# data/flame.json it read, its burner, parameter and floor), so a change the solver never reads solves nothing, and the
# same rung serves every machine and worktree; only what the cache lacks is solved (`make flame-fields`: on the
# runners). Inside the compiler cache's directory, so CI's cache of it carries it too.
# CHEM_GEN_CACHE=off: always solved; check: always solved, and held to the cache's (verify-main's weekly run).
set(CHEM_GEN_CACHE_DIR "${CHEM_CCACHE_DIR}/chem-gen" CACHE PATH "the generators' outputs kept by their inputs (Stages 354, 481)")
add_custom_command(
    OUTPUT "${CHEM_FLAME_FIELD_BUILT}"
    COMMAND chem_flamegen "${CHEM_FLAME_FIELD_BUILT}" --data "${CHEM_GEN_DIR}/flame.json" # (Stage 1293: worked out)
        --cache "${CHEM_GEN_CACHE_DIR}/flame-rungs" --root "${CMAKE_SOURCE_DIR}/.."
    DEPENDS chem_flamegen "${CHEM_GEN_DIR}/flame.json"
    COMMENT "Every burner's ladder of flame fields (data/flame.json): its rungs from the cache, or solved"
    VERBATIM)
set(CHEM_DROP_PLUME_BUILT "${CHEM_GEN_DIR}/lab_include/lab/drop_plume_built.inc")
add_custom_command(
    OUTPUT "${CHEM_DROP_PLUME_BUILT}"
    COMMAND chem_plumegen "${CHEM_DROP_PLUME_BUILT}" --data "${CHEM_DATA_DIR}/drop_plume.json"
        --cache "${CHEM_GEN_CACHE_DIR}/plume-rungs" --root "${CMAKE_SOURCE_DIR}/.."
    DEPENDS chem_plumegen "${CHEM_DATA_DIR}/drop_plume.json"
    COMMENT "Every run of a drop's plume (data/drop_plume.json): from the cache, or solved"
    VERBATIM)
# The renderer's key (Stage 86): a hash of the files a supply's picture is rendered by, in each picture's key, so the
# pictures built ahead are captured again once the renderer changes (ui.cpp's own part, what bodies a view composes,
# is the key's version, "pictures"). A new file of the optics is taken in by its name.
file(GLOB CHEM_RENDERER_FILES CONFIGURE_DEPENDS RELATIVE "${CMAKE_SOURCE_DIR}/.."
    "${CMAKE_SOURCE_DIR}/game/shader/*" "${CMAKE_SOURCE_DIR}/game/src/optics_*" "${CMAKE_SOURCE_DIR}/game/include/lab/optics_*"
    "${CMAKE_SOURCE_DIR}/game/src/colour.cpp" "${CMAKE_SOURCE_DIR}/game/include/lab/colour.hpp"
    "${CMAKE_SOURCE_DIR}/game/src/contents.cpp" "${CMAKE_SOURCE_DIR}/game/include/lab/contents.hpp"
    "${CMAKE_SOURCE_DIR}/game/src/glassware.cpp" "${CMAKE_SOURCE_DIR}/game/include/lab/glassware.hpp"
    "${CMAKE_SOURCE_DIR}/game/src/balloon*" "${CMAKE_SOURCE_DIR}/game/include/lab/balloon*" "${CHEM_DATA_DIR}/balloon.json"
    "${CMAKE_SOURCE_DIR}/core/src/optics.cpp" "${CMAKE_SOURCE_DIR}/core/include/chem/optics.hpp"
    "${CMAKE_SOURCE_DIR}/core/src/math.cpp" "${CMAKE_SOURCE_DIR}/core/include/chem/math.hpp"
    "${CHEM_DATA_DIR}/optics/*")
list(SORT CHEM_RENDERER_FILES)
set(CHEM_RENDERER_NAMES ${CHEM_RENDERER_FILES} "generated/builtin_optics.cpp" "generated/glassware_built.inc" "generated/flame_field_built.inc" "generated/drop_plume_built.inc" "generated/balloon_built.inc")
list(TRANSFORM CHEM_RENDERER_FILES PREPEND "${CMAKE_SOURCE_DIR}/../")
list(APPEND CHEM_RENDERER_FILES "${CHEM_GEN_DIR}/builtin_optics.cpp" "${CHEM_GLASSWARE_BUILT}" "${CHEM_FLAME_FIELD_BUILT}" "${CHEM_DROP_PLUME_BUILT}" "${CHEM_BALLOON_BUILT}")
set(CHEM_RENDERER_KEY "${CHEM_GEN_DIR}/lab_include/lab/renderer_key.hpp")
# (Stage 1472, docs/TDD_1472_A_LONG_COMMAND.md) the lists read from a file, never the command's own words: Windows's cmd.exe
# takes 8191 characters, and a new spectrum's two names passed them (ctest custom_command_length holds every such command)
set(CHEM_RENDERER_LIST "${CHEM_GEN_DIR}/renderer_files.cmake")
file(GENERATE OUTPUT "${CHEM_RENDERER_LIST}" CONTENT "set(NAMES [==[${CHEM_RENDERER_NAMES}]==])\nset(FILES [==[${CHEM_RENDERER_FILES}]==])\n")
add_custom_command(
    OUTPUT "${CHEM_RENDERER_KEY}"
    COMMAND ${CMAKE_COMMAND} "-DOUT=${CHEM_RENDERER_KEY}" "-DLISTS=${CHEM_RENDERER_LIST}"
            -P "${CMAKE_SOURCE_DIR}/cmake/renderer_key.cmake"
    DEPENDS ${CHEM_RENDERER_FILES} "${CHEM_RENDERER_LIST}" "${CMAKE_SOURCE_DIR}/cmake/renderer_key.cmake"
    COMMENT "The renderer's key (the files a supply's picture is rendered by)"
    VERBATIM)
# (Stage 242) the per-pixel source's per-thread globals set to their initialisers, as the GPU begins an invocation:
# written from the source's own declarations, for the CPU's builds of it (optics_pixel_host.inc)
set(CHEM_OPTICS_GLOBALS "${CHEM_GEN_DIR}/lab_include/lab/optics_globals_fresh.inc")
add_custom_command(
    OUTPUT "${CHEM_OPTICS_GLOBALS}"
    COMMAND ${CMAKE_COMMAND} "-DOUT=${CHEM_OPTICS_GLOBALS}" "-DSOURCE=${CMAKE_SOURCE_DIR}/game/shader/optics_pixel.glsl" -P "${CMAKE_SOURCE_DIR}/cmake/optics_globals.cmake"
    DEPENDS "${CMAKE_SOURCE_DIR}/game/shader/optics_pixel.glsl" "${CMAKE_SOURCE_DIR}/cmake/optics_globals.cmake"
    COMMENT "The per-pixel source's per-thread globals, as an invocation begins with them"
    VERBATIM)
file(GLOB CHEM_LAB_SOURCES CONFIGURE_DEPENDS game/src/*.cpp)
# (Stage 822) GAME_SPEC §18's ids and names, as the lab names a failure by them: made from GAME_SPEC.md as it builds
# (written only when they change: the version line's every land rebuilds nothing), so no stage that adds an invariant
# leaves another's copy behind
find_package(Python3 COMPONENTS Interpreter REQUIRED)
set(CHEM_CATALOGUE_NAMES "${CHEM_GEN_DIR}/lab_include/catalogue_names.inc")
add_custom_command(
    OUTPUT "${CHEM_CATALOGUE_NAMES}"
    COMMAND Python3::Interpreter -I "${CMAKE_SOURCE_DIR}/../tools/catalogue_names.py" --out "${CHEM_CATALOGUE_NAMES}"
    DEPENDS "${CMAKE_SOURCE_DIR}/../GAME_SPEC.md" "${CMAKE_SOURCE_DIR}/../tools/catalogue_names.py"
    COMMENT "GAME_SPEC §18's names"
    VERBATIM)
# (Stage 1355, docs/TDD_1355_A_SMALLER_TREE.md) linked from its objects, never from an archive: libchem_lab.a was every object a
# second time in each build tree (0.7 GB, 83 GB over the machine's 116). chem_lab names the objects and what they need, for
# whatever links it, itself or through chem_capi (whose own archive does not take them).
add_library(chem_lab_objects OBJECT ${CHEM_LAB_SOURCES} "${CHEM_GLASSWARE_BUILT}" "${CHEM_BALLOON_BUILT}" "${CHEM_FLAME_FIELD_BUILT}" "${CHEM_DROP_PLUME_BUILT}" "${CHEM_RENDERER_KEY}" "${CHEM_OPTICS_GLOBALS}" "${CHEM_CATALOGUE_NAMES}")
# (Stage 1939) a refusal the world marks [[nodiscard]] (a drain's rate) is read where it is asked, or the lab does not build
target_compile_options(chem_lab_objects PRIVATE "$<IF:$<CXX_COMPILER_ID:MSVC>,/we4834,-Werror=unused-result>")
target_include_directories(chem_lab_objects PUBLIC game/include "${CHEM_GEN_DIR}/lab_include")
# (Stage 1778, GAME_SPEC §18 DL1) Godot's rule for a polygon, to the last bit: its areas summed as Godot's own build sums them, a product
# rounded before it is added (fused, 7,069 of 300,000 pieces were answered otherwise)
if(NOT MSVC)
    set_source_files_properties(game/src/drawable.cpp PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
endif()
# (Stage 247, `make pass-cpu-profile`) the per-pixel source's functions kept as functions in the single-precision
# build: only what is marked inline is put in line (the arithmetic's own small helpers are; the source's functions
# are not), so a sampler's call trees name the source's functions. A tree of its own (native/build-prof): never a
# build that is played or tested.
option(CHEM_PASS_PROFILE "The per-pixel source's functions not inlined in the single-precision build, for a sampler" OFF)
if(CHEM_PASS_PROFILE)
    set_source_files_properties(game/src/optics_single.cpp PROPERTIES COMPILE_OPTIONS "-finline-hint-functions;-fno-optimize-sibling-calls")
endif()
target_include_directories(chem_lab_objects SYSTEM PUBLIC extern)
target_link_libraries(chem_lab_objects PUBLIC chem_core chem_tables)
set_target_properties(chem_lab_objects PROPERTIES POSITION_INDEPENDENT_CODE ON)
chem_apply_flags(chem_lab_objects)
add_library(chem_lab INTERFACE)
target_include_directories(chem_lab INTERFACE game/include "${CHEM_GEN_DIR}/lab_include")
target_include_directories(chem_lab SYSTEM INTERFACE extern)
target_link_libraries(chem_lab INTERFACE $<TARGET_OBJECTS:chem_lab_objects> chem_core chem_tables)

# -------------------------------------------------------------------- chem_capi
# The game for any engine or host: static (chem_tool, the Godot adapter) and
# shared (C, ctypes, P/Invoke hosts).
file(GLOB CHEM_CAPI_SOURCES CONFIGURE_DEPENDS capi/src/*.cpp)
add_library(chem_capi STATIC ${CHEM_CAPI_SOURCES})
target_include_directories(chem_capi PUBLIC capi/include)
target_link_libraries(chem_capi PRIVATE chem_lab)
set_target_properties(chem_capi PROPERTIES POSITION_INDEPENDENT_CODE ON)
chem_apply_flags(chem_capi)
add_library(chem_capi_shared SHARED ${CHEM_CAPI_SOURCES})
target_include_directories(chem_capi_shared PUBLIC capi/include)
target_link_libraries(chem_capi_shared PRIVATE chem_lab)
set_target_properties(chem_capi_shared PROPERTIES OUTPUT_NAME chem_capi CXX_VISIBILITY_PRESET hidden)
# (Stage 212) Windows: the DLL's import library its own name, not the static library's chem_capi.lib
set_target_properties(chem_capi_shared PROPERTIES ARCHIVE_OUTPUT_NAME chem_capi_dll)
chem_apply_flags(chem_capi_shared)

# the headless host, on the C API alone
file(GLOB CHEM_TOOL_SOURCES CONFIGURE_DEPENDS hosts/headless/*.cpp)
add_executable(chem_tool ${CHEM_TOOL_SOURCES})
target_link_libraries(chem_tool PRIVATE chem_capi chem_lab) # the studies drive the core directly
chem_apply_flags(chem_tool)
# (the studies that open the repository's benches and tutorials: chem_tool study speed) The repository's root found
# at run time, from where the binary is (Stage 68: tests/support/repo_root.hpp), so no flag names the worktree
function(chem_repo_root_at_run_time target)
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests/support/repo_root.cpp")
    target_compile_definitions(${target} PRIVATE "CHEM_REPO_ROOT=chem_repo_root()")
    target_compile_options(${target} PRIVATE -include "${CMAKE_CURRENT_SOURCE_DIR}/tests/support/repo_root.hpp")
endfunction()
chem_repo_root_at_run_time(chem_tool)
if(EMSCRIPTEN)
    # (Stage 254, R-CORE-3) chem_tool for wasm32, run by Node: the page's compiler, flags and libc (the same Emscripten,
    # musl's libm), so its sessions' digests are the page's. The repository's files through Node's own (NODERAWFS),
    # the environment passed in (node_env.js), main on a thread of its own so that it may wait on others, a step's
    # stack as a native thread's. (Stage 896) Its first memory 64 MB: its static data and main's 8 MB stack passed the
    # 16 MB default (wasm-ld: "initial memory too small, 25325856 bytes needed"); it grows from there as before.
    target_link_options(chem_tool PRIVATE -sENVIRONMENT=node -sNODERAWFS=1 -sPROXY_TO_PTHREAD=1 -sEXIT_RUNTIME=1
        -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB -sMAXIMUM_MEMORY=4GB -sSTACK_SIZE=8MB -sDEFAULT_PTHREAD_STACK_SIZE=8MB
        "--pre-js=${CMAKE_CURRENT_SOURCE_DIR}/hosts/headless/node_env.js")
    set_property(TARGET chem_tool APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/hosts/headless/node_env.js")
endif()

# (Stage 711, T-HEAD-2, R-HEAD-1) chemsim: the lab from a shell for anyone (docs/TDD_710_CHEMSIM_COMMANDS.md), on the C API
# and the formats' check; the repository not read at run time. Its name a build variable (TDD 710 §7.4: "for now").
set(CHEMSIM_NAME "chemsim" CACHE STRING "the headless binary's name")
file(GLOB CHEMSIM_SOURCES CONFIGURE_DEPENDS hosts/chemsim/*.cpp)
add_executable(chemsim ${CHEMSIM_SOURCES})
target_link_libraries(chemsim PRIVATE chem_capi chem_lab)
target_compile_definitions(chemsim PRIVATE "CHEMSIM_NAME=\"${CHEMSIM_NAME}\"")
set_target_properties(chemsim PROPERTIES OUTPUT_NAME "${CHEMSIM_NAME}")
chem_apply_flags(chemsim)
# (Stage 734, T-HEAD-5) the lab folders' templates (chemsim init, new): the data's own benches and scripts, built in (the
# binary reads no repository)
set(CHEMSIM_TEMPLATE_FILES benches/demo.json sessions/demo.json benches/pressure.json sessions/pressure.json benches/titration.json
    benches/distillation.json)
set(chemsim_templates "")
foreach(f ${CHEMSIM_TEMPLATE_FILES})
    file(READ ${CMAKE_SOURCE_DIR}/../data/${f} chemsim_text)
    string(APPEND chemsim_templates "{ \"${f}\", R\"chemsim(${chemsim_text})chemsim\" },\n")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/../data/${f})
endforeach()
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/chemsim_generated/chemsim_templates.inc CONTENT "${chemsim_templates}" @ONLY)
target_include_directories(chemsim PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/chemsim_generated)

# ---------------------------------------------------------------------- chem_gd
if(CHEM_BUILD_EXTENSION)
    # godot-cpp options (names from extern/godot-cpp/cmake/godotcpp.cmake).
    set(GODOTCPP_TARGET "template_debug" CACHE STRING "godot-cpp target: template_debug|template_release|editor")
    set(GODOTCPP_API_VERSION "4.7" CACHE STRING "Bundled extension_api-<ver>.json to generate bindings from")
    set(GODOTCPP_PRECISION "single" CACHE STRING "Must match the engine build (this project is single precision)")
    set(GODOTCPP_USE_HOT_RELOAD ON CACHE BOOL "hot reload support in the bindings (chem.gdextension has reloadable = false)")
    set(GODOTCPP_SYSTEM_HEADERS ON CACHE BOOL "godot-cpp headers are not held to the chem warning flags")
    # (Stage 212) Windows with LLVM's clang (its GNU driver, the MSVC ABI): the C++ runtime as a DLL, as every other
    # target here takes it (/MD; godot-cpp's default, the static one, would not link beside them)
    if(WIN32)
        set(GODOTCPP_USE_STATIC_CPP OFF CACHE BOOL "Link MinGW/MSVC C++ runtime libraries statically")
    endif()
    if(EMSCRIPTEN) # (Stage 251) the bindings with exceptions as the rest, threads on (the threaded template's)
        set(GODOTCPP_DISABLE_EXCEPTIONS OFF CACHE BOOL "" FORCE)
        set(GODOTCPP_THREADS ON CACHE BOOL "" FORCE)
    endif()
    add_subdirectory(extern/godot-cpp SYSTEM)
    # (Stage 212) and its method binds typed, as godot-cpp does for MSVC's own front ends: the MSVC ABI sizes a pointer
    # to a member by its class, so one cast through an incomplete class does not compile
    if(WIN32 AND NOT MSVC)
        target_compile_definitions(godot-cpp PUBLIC TYPED_METHOD_BIND)
        # its link options there are MinGW's (-lstdc++, --no-undefined, the static runtime): not lld-link's on the MSVC ABI
        set_property(TARGET godot-cpp PROPERTY INTERFACE_LINK_OPTIONS "")
        set_property(TARGET godot-cpp PROPERTY LINK_OPTIONS "")
    endif()

    file(GLOB CHEM_GD_SOURCES CONFIGURE_DEPENDS hosts/godot/*.cpp)
    add_library(chem_gd SHARED ${CHEM_GD_SOURCES})
    target_link_libraries(chem_gd PRIVATE chem_capi godot-cpp)

    get_target_property(GODOTCPP_SUFFIX godot-cpp GODOTCPP_SUFFIX)
    set_target_properties(chem_gd PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        POSITION_INDEPENDENT_CODE ON
        PREFIX "lib"
        OUTPUT_NAME "chem_gd${GODOTCPP_SUFFIX}"
        # the genex wrapper keeps multi-config generators from appending a config dir
        LIBRARY_OUTPUT_DIRECTORY "$<1:${CHEM_EXTENSION_OUTPUT_DIR}>"
        RUNTIME_OUTPUT_DIRECTORY "$<1:${CHEM_EXTENSION_OUTPUT_DIR}>"
        ARCHIVE_OUTPUT_DIRECTORY "$<1:${CHEM_EXTENSION_OUTPUT_DIR}>"
        PDB_OUTPUT_DIRECTORY "$<1:${CHEM_EXTENSION_OUTPUT_DIR}>")
    # -Wconversion stays off here: godot-cpp's binding templates narrow freely
    # inside macros that expand in our translation units.
    chem_apply_flags(chem_gd NO_CONVERSION)
    if(EMSCRIPTEN) # (Stage 251) a side module the template loads (chem.gdextension's web.release.threads.wasm32)
        set_target_properties(chem_gd PROPERTIES SUFFIX ".wasm")
        target_link_options(chem_gd PRIVATE -sSIDE_MODULE=1 -sWASM_BIGINT)
        target_link_libraries(chem_gd PRIVATE ${CHEM_WEB_EH_LIBS})
    endif()
endif()

# ------------------------------------------------------------------------ tests
if(CHEM_BUILD_TESTS)
    enable_testing()
    get_filename_component(CHEM_REPO_ROOT "${CMAKE_SOURCE_DIR}/.." ABSOLUTE)

    # the core's tests
    file(GLOB CHEM_TEST_SOURCES CONFIGURE_DEPENDS tests/*.cpp)
    # (Stage 901) CHEM_TEST_FILES (names, ;-separated): those of the test files alone, for one filter's run (tools/remote.py)
    set(CHEM_TEST_FILES "" CACHE STRING "Test sources to build alone (empty: every one)")
    if(CHEM_TEST_FILES)
        foreach(source ${CHEM_TEST_SOURCES})
            get_filename_component(file ${source} NAME)
            if(NOT file IN_LIST CHEM_TEST_FILES)
                list(REMOVE_ITEM CHEM_TEST_SOURCES ${source})
            endif()
        endforeach()
    endif()
    add_executable(chem_tests ${CHEM_TEST_SOURCES})
    target_link_libraries(chem_tests PRIVATE chem_core)
    # vendored single headers: <doctest/doctest.h>, <nlohmann/json.hpp>
    target_include_directories(chem_tests SYSTEM PRIVATE extern)
    target_include_directories(chem_tests PRIVATE tests/support datagen)
    chem_repo_root_at_run_time(chem_tests)
    chem_apply_flags(chem_tests NO_CONVERSION)
    chem_test_flags(chem_tests) # (Stage 190) its own code lighter than the libraries' (cmake/fp.cmake)
    # A ctest entry for each test case (doctest's --first and --last within its file, counted from
    # the source's lines that start with TEST_CASE): the cases of a file run side by side, so no file is the
    # run's last minutes alone (the gates, Stage 40). Each case keeps to one thread (LAB_THREADS=1: side by
    # side the cases fill the machine, and a thread more a case mostly waits; docs/TDD_40_GATES.md). Marks on
    # the lines before a test case: `// ctest: parts N`, N entries, each with LAB_PART=i/N (the case does the
    # i-th share of its heaviest loop, tests/support/part.hpp; under the sanitizers only the first part runs, on
    # four threads);
    # `// ctest: threads N`, N threads, and ctest
    # counts it as N processors; `// ctest: fixture setup NAME`, the case makes the fixture NAME (its files in the
    # tree's fixtures/NAME, tests/support/fixtures.hpp), and `// ctest: fixture NAME`, the case starts from it: ctest
    # runs the setup first, and whenever a case that needs it runs (Stage 68: a simulation played once for the cases
    # that share it); (Stage 962) `// ctest: checks`, the case needs the lab's invariant checks: LAB_CHECK=1 in every
    # tree, the sanitizers' too (whose LAB_CHECK=0 turns them off for every other case). Each file's count is checked
    # against doctest's own (.count), each entry runs a
    # case (FAIL on none), and an edit to a file configures again (CMAKE_CONFIGURE_DEPENDS).
    function(chem_add_cases target)
        set(all "")
        foreach(source ${ARGN})
            get_filename_component(stem ${source} NAME_WE)
            if(stem STREQUAL "test_main")
                continue()
            endif()
            string(REGEX REPLACE "^test_" "" short ${stem})
            list(APPEND all "*${stem}.cpp")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${source})
            file(STRINGS ${source} lines REGEX "^(TEST_CASE\\(|// ctest: (parts|threads) [0-9]+|// ctest: fixture |// ctest: checks$)")
            set(case 0)
            set(parts 1)
            set(threads 1)
            set(fixture_setup "")
            set(fixture_needed "")
            set(checks "")
            foreach(line IN LISTS lines)
                if(line STREQUAL "// ctest: checks")
                    set(checks ";LAB_CHECK=1")
                elseif(line MATCHES "^// ctest: parts ([0-9]+)")
                    set(parts ${CMAKE_MATCH_1})
                elseif(line MATCHES "^// ctest: threads ([0-9]+)")
                    set(threads ${CMAKE_MATCH_1})
                elseif(line MATCHES "^// ctest: fixture setup ([a-z_0-9]+)")
                    set(fixture_setup ${CMAKE_MATCH_1})
                elseif(line MATCHES "^// ctest: fixture ([a-z_0-9]+)")
                    set(fixture_needed ${CMAKE_MATCH_1})
                elseif(line MATCHES "^TEST_CASE\\(")
                    math(EXPR case "${case} + 1")
                    math(EXPR last "${parts} - 1")
                    if(CHEM_SANITIZE AND parts GREATER 1)
                        # the sanitizers want the code's paths: a parted case's first part (a random share of its
                        # loop), on four threads
                        set(last 0)
                        set(threads 4)
                    endif()
                    foreach(part RANGE ${last})
                        if(parts GREATER 1)
                            set(name ${target}.${short}.${case}.${part})
                            set(environment "LAB_THREADS=${threads};LAB_PART=${part}/${parts}${checks}")
                        else()
                            set(name ${target}.${short}.${case})
                            set(environment "LAB_THREADS=${threads}${checks}")
                        endif()
                        add_test(NAME ${name} COMMAND ${target} --source-file=*${stem}.cpp --first=${case} --last=${case})
                        set_tests_properties(${name} PROPERTIES ENVIRONMENT "${environment}" PROCESSORS ${threads} FAIL_REGULAR_EXPRESSION "test cases: +0 [|]")
                        # (Stage 118) who the case is, apart from its place in the file (an entry's name is its place: a
                        # case added above moves it): its file and title, for the measured costs kept by entry
                        string(MD5 case_id "${stem}:${line}:${part}")
                        string(SUBSTRING "${case_id}" 0 16 case_id)
                        set_tests_properties(${name} PROPERTIES LABELS "case:${case_id}")
                        if(fixture_setup)
                            set_tests_properties(${name} PROPERTIES FIXTURES_SETUP ${fixture_setup})
                        endif()
                        if(fixture_needed)
                            set_tests_properties(${name} PROPERTIES FIXTURES_REQUIRED ${fixture_needed})
                        endif()
                    endforeach()
                    set(parts 1)
                    set(threads 1)
                    set(fixture_setup "")
                    set(fixture_needed "")
                    set(checks "")
                endif()
            endforeach()
            add_test(NAME ${target}.${short}.count COMMAND ${target} --count --source-file=*${stem}.cpp)
            set_tests_properties(${target}.${short}.count PROPERTIES PASS_REGULAR_EXPRESSION "passing the current filters: ${case}\n")
        endforeach()
        list(JOIN all "," excluded)
        add_test(NAME ${target}.every_file_runs COMMAND ${target} --count --source-file-exclude=${excluded})
        set_tests_properties(${target}.every_file_runs PROPERTIES PASS_REGULAR_EXPRESSION "passing the current filters: 0")
    endfunction()
    # (Stage 68: an entry a case, as the lab's: a file of the core's tests was one entry, the longest 212 s)
    chem_add_cases(chem_tests ${CHEM_TEST_SOURCES})

    # the lab layer's tests
    file(GLOB LAB_TEST_SOURCES CONFIGURE_DEPENDS tests/game/*.cpp)
    if(CHEM_TEST_FILES)
        foreach(source ${LAB_TEST_SOURCES})
            get_filename_component(file ${source} NAME)
            if(NOT file IN_LIST CHEM_TEST_FILES)
                list(REMOVE_ITEM LAB_TEST_SOURCES ${source})
            endif()
        endforeach()
    endif()
    add_executable(lab_tests ${LAB_TEST_SOURCES})
    target_link_libraries(lab_tests PRIVATE chem_lab)
    target_include_directories(lab_tests SYSTEM PRIVATE extern)
    target_include_directories(lab_tests PRIVATE tests/support)
    chem_repo_root_at_run_time(lab_tests)
    chem_apply_flags(lab_tests NO_CONVERSION)
    chem_test_flags(lab_tests) # (Stage 190) its own code lighter than the libraries' (cmake/fp.cmake)
    chem_add_cases(lab_tests ${LAB_TEST_SOURCES})

    # Data that breaks a conservation law does not build: chem_datagen refuses
    # each of these (tests/data/bad_*), so the custom command above would fail.
    # (Stage 71) each refused for its own reason: the generator's message is checked, so a fixture that fails earlier
    # (a species file a later stage's rules refuse) does not pass for the wrong one
    set(DATAGEN_REFUSALS
        "unbalanced_element=does not balance in every element"
        "unbalanced_charge=does not balance in every element and in charge"
        "unknown_species=species H2O\\(g\\) is not in the species table"
        "ambiguous_species=species C2H6O\\(g\\) names 2 species \\(ethanol_vapour, dimethyl_ether\\): name one by its id"
        "same_structure=species C2H6O\\(g\\) is listed twice \\(ethanol_vapour, spirit\\)"
        "isomer_untold=isomers are told apart by a smiles each, or by a form"
        "smiles_not_its_formula=does not hold its formula's atoms and charge"
        "smiles_malformed=a '\\(' without its '\\)'"
        "ion_not_a_particle=is no dissolved species that is a particle of its own"
        "bad_formula=unexpected"
        "driver_order_alone=a driver's order is positive"
        "unknown_diffusion=which no species is made of"
        "written_not_the_reaction=is not the reaction in formula units"
        "secondary_alone=secondary nucleation has its rate and its order"
        "barrier_with_order=a nucleation barrier takes the place of a nucleation order"
        "solution_order_not_dissolved=a species its rate goes with is not a dissolved one"
        "half_unbalanced=does not balance in every element and in charge with its electrons"
        "half_electrons_given=a half-reaction is written as its reduction")
    foreach(refusal ${DATAGEN_REFUSALS})
        string(FIND "${refusal}" "=" at)
        string(SUBSTRING "${refusal}" 0 ${at} bad)
        math(EXPR from "${at} + 1")
        string(SUBSTRING "${refusal}" ${from} -1 says)
        add_test(NAME datagen_refuses_${bad}
            COMMAND chem_datagen ${CMAKE_SOURCE_DIR}/tests/data/bad_${bad} ${CMAKE_CURRENT_BINARY_DIR}/datagen_refused/${bad})
        set_tests_properties(datagen_refuses_${bad} PROPERTIES PASS_REGULAR_EXPRESSION "${says}")
    endforeach()
    # (Stage 470) and data that names its species by id builds: isomers, a solid's forms, an isomeric ion in a salt
    add_test(NAME datagen_takes_isomers
        COMMAND chem_datagen ${CMAKE_SOURCE_DIR}/tests/data/good_isomers ${CMAKE_CURRENT_BINARY_DIR}/datagen_taken/isomers)

    # the C API: a C11 host compiles against chem_api.h and links the shared library
    enable_language(C)
    add_executable(capi_c_smoke tests/capi/smoke.c)
    set_target_properties(capi_c_smoke PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_compile_options(capi_c_smoke PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_link_libraries(capi_c_smoke PRIVATE chem_capi_shared)
    add_test(NAME capi_c_smoke COMMAND capi_c_smoke)
    # (Stage 711, T-HEAD-2) chemsim run as a person runs it: its output and its exit code, a case an entry
    # (Stage 739, T-HEAD-6) chemsim's tarball made from this build and used, unpacked away from the repository
    add_test(NAME chemsim_dist COMMAND Python3::Interpreter -I ${CMAKE_SOURCE_DIR}/../tools/chemsim_dist.py --bin $<TARGET_FILE:chemsim> --out ${CMAKE_CURRENT_BINARY_DIR}/chemsim_dist --smoke)
    set_property(TEST chemsim_dist APPEND PROPERTY LABELS "reads:tools/chemsim_dist.py" "reads:GAME_SPEC.md" "reads:LICENSE" "reads:THIRD_PARTY.md" "reads:data/LICENSE.md" "reads:data/CREDITS.md" "reads:data/smell")
    add_test(NAME chemsim_dist_self_test COMMAND Python3::Interpreter -I ${CMAKE_SOURCE_DIR}/../tools/chemsim_dist.py --self-test)
    foreach(c help version species reactions check run run_out exits examples resume until save words every shell tty folder config completion man)
        add_test(NAME chemsim_${c} COMMAND sh ${CMAKE_SOURCE_DIR}/tests/headless/chemsim.sh $<TARGET_FILE:chemsim> ${CMAKE_SOURCE_DIR}/.. ${c})
        set_property(TEST chemsim_${c} APPEND PROPERTY LABELS "reads:native/tests/headless" "reads:data/sessions" "reads:data/benches" "reads:bench/sessions")
    endforeach()
    add_test(NAME chem_tool_version COMMAND chem_tool version)
    add_test(NAME chem_tool_tables COMMAND chem_tool tables)
    # (Stage 1432, GAME_SPEC §13.34) chem_tool calc: a given calculator over values set in other units, a formula alone in a
    # unit asked, and a refusal saying why (g + mL)
    add_test(NAME chem_tool_calc COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" calc --given 'Making a solution' --set 'concentration=0.1 M' --set 'volume=0.25 L' --set 'molar mass=249.68 g/mol' > calc_given.txt && grep -q '\"value\": 6.24' calc_given.txt && grep -q '\"CA1\": \"holds\"' calc_given.txt && \"$<TARGET_FILE:chem_tool>\" calc --formula '2 x M(CaCO3)' --unit g/mol | grep -q '\"value\": 200.17' && ! \"$<TARGET_FILE:chem_tool>\" calc --formula 'a + b' --set 'a=1 g' --set 'b=1 mL' > calc_refused.txt && grep -q 'a mass and a volume cannot be added' calc_refused.txt")
    # (Stage 745, GAME_SPEC §13.22) data/glass_modes.json, every glassware size's shell modes, is the solver's table made again
    add_test(NAME glass_modes_drift COMMAND chem_tool glass-modes --check ${CHEM_REPO_ROOT}/data/glass_modes.json)
    # (Stage 1423, GAME_SPEC §13.26, §18 ST1) data/structure_pictures.json, each substance's structure picture, is the layout made again
    add_test(NAME structures_drift COMMAND chem_tool structures --check ${CHEM_REPO_ROOT}/data/structure_pictures.json --data ${CHEM_REPO_ROOT}/data)
    # (Stage 1173, GAME_SPEC §13.29, §18 MC1) data/metal_chart.json, the notebook's metal chart, is the engine's speciation made again
    add_test(NAME metal_chart_drift COMMAND chem_tool metal-chart --check ${CHEM_REPO_ROOT}/data/metal_chart.json)
    # (Stage 1368, GAME_SPEC §13.30, §18 AB1) data/acid_chart.json, the notebook's acid chart, is the engine's equilibria made again
    add_test(NAME acid_chart_drift COMMAND chem_tool acid-chart --check ${CHEM_REPO_ROOT}/data/acid_chart.json)
    # (Stage 510, GAME_SPEC §4.1 "Where a value comes from") every value of the data with its class, source, pack and terms:
    # none without (1); one substance's; a name of nothing refused
    add_test(NAME chem_tool_provenance COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" tables --provenance --data ../../data && \"$<TARGET_FILE:chem_tool>\" tables --provenance malachite --data ../../data | grep -q 'estimated, pack official' && ! \"$<TARGET_FILE:chem_tool>\" tables --provenance unobtainium --data ../../data")
    set_property(TEST chem_tool_provenance APPEND PROPERTY LABELS "reads:data")
    # (Stage 1433, GAME_SPEC §13.35, RT1) a reference table printed with its sources: the densities whole; as a bench gives
    # them (its named rows alone); the metals and the dyes; a table the bench does not give, and one
    # that is none, fail
    add_test(NAME chem_tool_reference COMMAND sh -c "printf '{\"format\": \"chem-bench/2\", \"room\": {\"celsius\": 20}, \"items\": [], \"tools\": [{\"reference:densities\": [\"aluminium\", \"water\", \"salt water\"]}]}' > reference_bench.json && \"$<TARGET_FILE:chem_tool>\" reference densities --data ../../data > reference_all.txt && grep -q '^  lead | 11.34 g/mL' reference_all.txt && \"$<TARGET_FILE:chem_tool>\" reference densities --bench reference_bench.json --data ../../data > reference_given.txt && grep -q '^  salt water, 20 % | ' reference_given.txt && ! grep -q '^  lead ' reference_given.txt && \"$<TARGET_FILE:chem_tool>\" reference solubility --data ../../data | grep -q '^  table salt | ' && \"$<TARGET_FILE:chem_tool>\" reference metals --data ../../data | grep -q '^  magnesium | Mg2+, giving up 2 electrons' && \"$<TARGET_FILE:chem_tool>\" reference dyes --data ../../data | grep -q '^  methyl orange | ' && ! \"$<TARGET_FILE:chem_tool>\" reference solubility --bench reference_bench.json --data ../../data && ! \"$<TARGET_FILE:chem_tool>\" reference colours --data ../../data")
    set_property(TEST chem_tool_reference APPEND PROPERTY LABELS "reads:data")
    # (Stage 519, GAME_SPEC §4.1 "Estimators") each estimator held to a tenth over its recorded hold-out on the rows the
    # record holds; and a record that says half the error is refused by the method it names (so the check can fail)
    add_test(NAME estimates_holdout COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" estimate --check ../../bench/estimates/holdout.json --data ../../data && sed '/\"kopp\"/,/\"rms\"/s/\"rms\": [0-9.]*/\"rms\": 1.0/' ../../bench/estimates/holdout.json > holdout_better.json && ! \"$<TARGET_FILE:chem_tool>\" estimate --check holdout_better.json --data ../../data 2>estimates_worse.txt && grep -q '^worse: kopp: rms' estimates_worse.txt")
    set_property(TEST estimates_holdout APPEND PROPERTY LABELS "reads:data" "reads:bench/estimates")
    # (Stage 478, GAME_SPEC §4.1 "A table set") the pressure session played on a table set read now from data/ through
    # the C API (cg_tables_add, cg_tables_load, cg_lab_open_on), against the record the build's own tables made: digest
    # for digest; and a folder that is no table set refused by the file it lacks
    add_test(NAME chem_tool_tables_in_play COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" bench ../../data/sessions/pressure.json --tables ../../data --check ../../bench/sessions/pressure.jsonl && ! \"$<TARGET_FILE:chem_tool>\" bench ../../data/sessions/pressure.json --tables ../../data/benches 2>refused_tables.txt && grep -q 'elements.json' refused_tables.txt")
    set_property(TEST chem_tool_tables_in_play APPEND PROPERTY LABELS "reads:data" "reads:bench/sessions")
    # (Stage 186, GAME_SPEC §18: D5) a play recorded through the screen as a journal, then replayed by chem_tool: every
    # record reproduced (Stage 200, D9: and through a screen, from its inputs and frames); the cost play's first 900 frames: the bench set up, the bottle carried, poured by hand (a journal made each time: one across builds is advisory, so none is kept as a golden)
    add_test(NAME chem_tool_replay COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" record ../../data/benches/lab.json ../../data/plays/cost.json journal_cost.jsonl --frames 900 && \"$<TARGET_FILE:chem_tool>\" replay journal_cost.jsonl && \"$<TARGET_FILE:chem_tool>\" replay journal_cost.jsonl --screen")
    # (Stage 1218) a puzzle played by text is a puzzle: its report and the puzzles' list say it is solved, and its journal
    # replays through a screen that has the puzzles too; one left undone is not solved
    add_test(NAME chem_tool_play_puzzle COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" play pour_apart --script ../tests/headless/puzzle_1.txt --journal puzzle_1.jsonl --report puzzle_1.json > puzzle_1.out && grep -Eq 'Puzzles: 1 of [0-9]+ solved' puzzle_1.out && grep -q '\"solved\": true' puzzle_1.json && \"$<TARGET_FILE:chem_tool>\" replay puzzle_1.jsonl --screen --catalogue ../../data/experiments.json && head -4 ../tests/headless/puzzle_1.txt > puzzle_1_part.txt && \"$<TARGET_FILE:chem_tool>\" play pour_apart --script puzzle_1_part.txt --report puzzle_1_part.json > /dev/null && grep -q '\"solved\": false' puzzle_1_part.json")
    # (Stage 1298) what it reads, by file too: a land's gate leaves an entry over its limit to main's unless its labels say
    # the change reaches it (tools/gate_cache.py reached_key, reached_by)
    set_property(TEST chem_tool_play_puzzle APPEND PROPERTY LABELS "reads:data" "reads:data/puzzles.json" "reads:native/tests/headless/puzzle_1.txt")
    # (Stage 1300) a part played alone ends at its point, or at the first moment past it, and says that it missed it
    add_test(NAME chem_tool_pace_end COMMAND Python3::Interpreter -I ${CMAKE_SOURCE_DIR}/../tools/pace_end_check.py $<TARGET_FILE:chem_tool>)
    set_property(TEST chem_tool_pace_end APPEND PROPERTY LABELS "reads:data" "reads:bench/verify" "reads:tools/pace_end_check.py")
    # (Stage 223) every experiment's trust page written, in HTML and in Word (D16); an id not in the catalogue refused
    add_test(NAME chem_tool_trust COMMAND sh -c "rm -rf trust_pages && \"$<TARGET_FILE:chem_tool>\" trust --data ../../data --out trust_pages --format html && test $(ls trust_pages | wc -l) -ge 80 && grep -q 'How far to trust it' trust_pages/trust_beer.html && \"$<TARGET_FILE:chem_tool>\" trust beer --data ../../data --out trust_pages --format docx && test -s trust_pages/trust_beer.docx && ! \"$<TARGET_FILE:chem_tool>\" trust no_such_experiment --data ../../data --out trust_pages")
    set_property(TEST chem_tool_trust APPEND PROPERTY LABELS "reads:data")
    # (Stage 332, GAME_SPEC §13.7 Each reason's share, §18 D34) data/shares.json held to the golden records' report lines
    # and to D34, nothing played
    # (Stage 416) but those bench/verify/shares_pending.txt names: their golden record moved on the branch, their shares
    # are measured again on main after the land (tools/shares.py follow), held to D34 alone till then
    add_test(NAME shares_drift COMMAND "$<TARGET_FILE:chem_tool>" shares --drift ../../data/shares.json --golden ../../bench/verify --pending ../../bench/verify/shares_pending.txt)
    set_property(TEST shares_drift APPEND PROPERTY LABELS "reads:data" "reads:bench/verify")
    # (Stage 416) a pending experiment passes with no golden record to hold it to; the same refused without the list, and
    # a list that cannot be read refused
    add_test(NAME shares_drift_pending COMMAND sh -c "printf '# why\\nbeer  # moved on stage-416\\n' > shares_pending_beer.txt && \"$<TARGET_FILE:chem_tool>\" shares beer --drift ../../data/shares.json --golden no_such_golden --pending shares_pending_beer.txt | grep -q '^pending  beer:' && ! \"$<TARGET_FILE:chem_tool>\" shares beer --drift ../../data/shares.json --golden no_such_golden && ! \"$<TARGET_FILE:chem_tool>\" shares beer --drift ../../data/shares.json --pending no_such_list.txt")
    set_property(TEST shares_drift_pending APPEND PROPERTY LABELS "reads:data")
    # (Stage 236, GAME_SPEC §18: D20) each level's identity: a line a level, its id, 64 hex digits and its title; the same twice
    add_test(NAME chem_tool_levels COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" levels --data ../../data > levels_a.txt && \"$<TARGET_FILE:chem_tool>\" levels --data ../../data > levels_b.txt && cmp levels_a.txt levels_b.txt && test $(wc -l < levels_a.txt) -ge 70 && grep -Eq '^dilution [0-9a-f]{64} Diluting an acid$' levels_a.txt && ! \"$<TARGET_FILE:chem_tool>\" levels --data no_such_folder")
    set_property(TEST chem_tool_levels APPEND PROPERTY LABELS "reads:data")
    # (Stage 245, GAME_SPEC §13.15, D24) a pack made of two levels and read back: each with the identity chem_tool levels gives it
    add_test(NAME chem_tool_pack COMMAND sh -c "rm -rf pack_test && mkdir pack_test && cd pack_test && \"$<TARGET_FILE:chem_tool>\" pack make ../../../data sample demo dilution && \"$<TARGET_FILE:chem_tool>\" pack check sample.zip > check.txt && \"$<TARGET_FILE:chem_tool>\" levels --data ../../../data | grep -E '^(demo|dilution) ' | sed 's|^|sample/|' > levels.txt && cmp check.txt levels.txt && ! \"$<TARGET_FILE:chem_tool>\" pack check levels.txt")
    set_property(TEST chem_tool_pack APPEND PROPERTY LABELS "reads:data")
    # (Stage 198) a session's lab as a bench before it runs (Lab::bench): the demo's first two commands in its setup
    add_test(NAME chem_tool_bench_out COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" run ../../data/sessions/demo.json --quiet --bench demo_arranged.json && grep -q '\"tip\"' demo_arranged.json && grep -q '\"setup\"' demo_arranged.json")
    # (Stage 254, R-CORE-3) a session's lab saved after a command (run --save-at): it loads, and its digest is the one
    # the same run records for that command (its record's first line's 64 hex digits: this build's, on any machine)
    add_test(NAME chem_tool_save_at COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" run ../../data/sessions/pressure.json --quiet --record pressure_run.jsonl --save-at 0 pressure_at_0.json && \"$<TARGET_FILE:chem_tool>\" state pressure_at_0.json > pressure_at_0.txt && grep -qF \"digest $(head -1 pressure_run.jsonl | grep -oE '[0-9a-f]{64}'); saved again as chem-save/2, the same lab\" pressure_at_0.txt")
    # (Stage 199) every experiment of the catalogue checked and opened (chem_tool verify --static); one played in its three modes
    add_test(NAME chem_tool_verify COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" verify --static --catalogue ../../data/experiments.json && \"$<TARGET_FILE:chem_tool>\" verify dilution --catalogue ../../data/experiments.json")
    # (Stage 689) the tutorials a step of which passed with a thing left where a later step needs it gone: none does now
    add_test(NAME chem_tool_skips COMMAND "$<TARGET_FILE:chem_tool>" skips buffer antacid carbonate_curve conductivity quota vinegar yield --catalogue ../../data/experiments.json)
    # (Stage 204) each experiment's strict run held to its golden record (bench/verify/ID.jsonl): 0 the same digest for
    # digest, 3 a digest moved with every reading within its resolution (the outcome as it was); the long tier's
    file(READ "${CHEM_REPO_ROOT}/data/experiments.json" CHEM_EXPERIMENTS_JSON)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_REPO_ROOT}/data/experiments.json")
    string(JSON chem_experiments_n LENGTH "${CHEM_EXPERIMENTS_JSON}" experiments)
    math(EXPR chem_experiments_last "${chem_experiments_n} - 1")
    # (Stage 1066, docs/TDD_1066_TITRATION_FREE.md) every experiment with a tap (a bench item whose glassware is a burette
    # or a separating funnel) and a report row the pupil answers, played free too: its clock is not held as a step passes,
    # so a tap left open at 60x runs on past what the step waits for, as for a student. Found from the data.
    string(JSON chem_free_n LENGTH "${CHEM_EXPERIMENTS_JSON}" experiments)
    math(EXPR chem_free_last "${chem_free_n} - 1")
    set(chem_free_reads "")
    foreach(k RANGE ${chem_free_last})
        string(JSON chem_free_id GET "${CHEM_EXPERIMENTS_JSON}" experiments ${k} id)
        string(JSON chem_free_tutorial ERROR_VARIABLE chem_free_none GET "${CHEM_EXPERIMENTS_JSON}" experiments ${k} tutorial)
        string(JSON chem_free_bench ERROR_VARIABLE chem_free_no_bench GET "${CHEM_EXPERIMENTS_JSON}" experiments ${k} bench)
        # (Stage 1160) a tutorial of null is read as an empty name, with no error: data/ itself, which exists, and which
        # Linux and macOS read as nothing where Windows ends the configure
        if(chem_free_none OR chem_free_no_bench OR "${chem_free_tutorial}" STREQUAL "" OR "${chem_free_bench}" STREQUAL ""
           OR NOT EXISTS "${CHEM_REPO_ROOT}/data/${chem_free_tutorial}")
            continue()
        endif()
        list(APPEND chem_free_reads "${CHEM_REPO_ROOT}/data/${chem_free_tutorial}") # (no bench: chemsim's templates list some, and ninja refuses a file listed twice)
        file(READ "${CHEM_REPO_ROOT}/data/${chem_free_tutorial}" chem_free_steps)
        file(READ "${CHEM_REPO_ROOT}/data/${chem_free_bench}" chem_free_items)
        if(chem_free_items MATCHES "\"glassware\"[ \t]*:[ \t]*\"(burette|separating_funnel)\"" AND chem_free_steps MATCHES "\"answer\"[ \t]*:")
            add_test(NAME lab_verify_free.${chem_free_id} COMMAND "$<TARGET_FILE:chem_tool>" verify ${chem_free_id} --catalogue ../../data/experiments.json --modes free)
            set_property(TEST lab_verify_free.${chem_free_id} APPEND PROPERTY LABELS "reads:data")
            if(CHEM_SANITIZE)
                set_tests_properties(lab_verify_free.${chem_free_id} PROPERTIES TIMEOUT 3600)
            else()
                set_tests_properties(lab_verify_free.${chem_free_id} PROPERTIES TIMEOUT 900)
            endif()
        endif()
    endforeach()
    list(REMOVE_DUPLICATES chem_free_reads)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${chem_free_reads})
    # (Stage 1066) that it fires: titration with its clock at 60x again, as before the stage, runs past the end point
    file(READ "${CHEM_REPO_ROOT}/data/tutorials/titration.json" chem_free_old)
    string(REPLACE "\"speed:10\"" "\"speed:60\"" chem_free_fast "${chem_free_old}")
    if(chem_free_fast STREQUAL chem_free_old)
        message(FATAL_ERROR "lab_verify_free_fires: data/tutorials/titration.json has no speed:10 click to set back to 60x")
    endif()
    file(WRITE "${CMAKE_BINARY_DIR}/verify_free/titration.json" "${chem_free_fast}")
    file(WRITE "${CMAKE_BINARY_DIR}/verify_free/experiments.json" "{\"format\": \"chem-experiments/1\", \"experiments\": [{\"id\": \"titration\", \"title\": \"a titration, its clock at 60x\", \"summary\": \"\", \"bench\": \"${CHEM_REPO_ROOT}/data/benches/titration.json\", \"tutorial\": \"titration.json\"}]}\n")
    add_test(NAME lab_verify_free_fires COMMAND "$<TARGET_FILE:chem_tool>" verify titration --catalogue "${CMAKE_BINARY_DIR}/verify_free/experiments.json" --modes free)
    set_property(TEST lab_verify_free_fires APPEND PROPERTY LABELS "reads:data")
    set_tests_properties(lab_verify_free_fires PROPERTIES PASS_REGULAR_EXPRESSION "the base run in")
    # (Stage 299) bench/verify/parts.json: the experiments whose strict run is checked in N parts, each from the record's
    # point (verify --part K, a ctest entry each: verify_golden.ID.K) beside its person run (verify_golden.ID.person)
    file(READ "${CHEM_REPO_ROOT}/bench/verify/parts.json" CHEM_VERIFY_PARTS_JSON)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHEM_REPO_ROOT}/bench/verify/parts.json")
    # (Stage 399, docs/TDD_399_PLAYED_ONCE.md) an experiment with a pace record (data/pace.json) is played once for its
    # golden record and its pace: its strict run takes pace's samples as it plays (verify --pace-out, the same play digest
    # for digest), held to the record by tools/check_pace.py --from; a part's alike. Not in a sanitizer's tree (Stage 157:
    # no pace there): the golden record alone
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CHEM_REPO_ROOT}/data/pace.json)
    file(READ ${CHEM_REPO_ROOT}/data/pace.json pace_json)
    set(chem_paced_ids "")
    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/pace)
    set(chem_pace_check "cd \"${CHEM_REPO_ROOT}\" && \"$<TARGET_FILE:Python3::Interpreter>\" -I tools/check_pace.py \"$<TARGET_FILE:chem_tool>\"")
    foreach(k RANGE ${chem_experiments_last})
        string(JSON chem_experiment_id GET "${CHEM_EXPERIMENTS_JSON}" experiments ${k} id)
        string(JSON chem_experiment_tutorial ERROR_VARIABLE chem_no_tutorial TYPE "${CHEM_EXPERIMENTS_JSON}" experiments ${k} tutorial)
        if(chem_no_tutorial OR chem_experiment_tutorial STREQUAL "NULL")
            continue()
        endif()
        string(JSON chem_verify_parts ERROR_VARIABLE chem_not_parted GET "${CHEM_VERIFY_PARTS_JSON}" ${chem_experiment_id})
        # (Stage 399) its pace record, and in as many parts as its golden record's
        string(JSON chem_pace_record ERROR_VARIABLE chem_not_paced GET "${pace_json}" experiments ${chem_experiment_id})
        string(JSON chem_pace_parts ERROR_VARIABLE chem_pace_not_parted LENGTH "${pace_json}" experiments ${chem_experiment_id} parts)
        if(chem_pace_not_parted)
            set(chem_pace_parts 0)
        endif()
        set(chem_paced OFF)
        if(NOT chem_not_paced AND NOT CHEM_SANITIZE)
            if(NOT chem_not_parted AND chem_verify_parts GREATER 1)
                if(chem_pace_parts EQUAL chem_verify_parts)
                    set(chem_paced ON)
                endif()
            elseif(chem_pace_parts LESS 2)
                set(chem_paced ON)
            endif()
        endif()
        if(chem_paced)
            list(APPEND chem_paced_ids ${chem_experiment_id})
        endif()
        if(NOT chem_not_parted AND chem_verify_parts GREATER 1)
            math(EXPR chem_verify_last "${chem_verify_parts} - 1")
            foreach(part RANGE ${chem_verify_last})
                if(chem_paced)
                    set(chem_pace_file "${CMAKE_BINARY_DIR}/pace/${chem_experiment_id}.${part}.json")
                    add_test(NAME verify_golden.${chem_experiment_id}.${part} COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" verify ${chem_experiment_id} --catalogue ../../data/experiments.json --check ../../bench/verify --part ${part} --pace-out \"${chem_pace_file}\"; c=$?; [ $c = 0 ] || [ $c = 3 ] || exit 1; ${chem_pace_check} ${chem_experiment_id} --part ${part} --from \"${chem_pace_file}\"")
                    set_property(TEST verify_golden.${chem_experiment_id}.${part} APPEND PROPERTY LABELS "reads:bench/verify" "reads:data" "reads:tools/check_pace.py")
                else()
                    add_test(NAME verify_golden.${chem_experiment_id}.${part} COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" verify ${chem_experiment_id} --catalogue ../../data/experiments.json --check ../../bench/verify --part ${part}; c=$?; [ $c = 0 ] || [ $c = 3 ]")
                    set_property(TEST verify_golden.${chem_experiment_id}.${part} APPEND PROPERTY LABELS "reads:bench/verify" "reads:data")
                endif()
            endforeach()
            add_test(NAME verify_golden.${chem_experiment_id}.person COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" verify ${chem_experiment_id} --catalogue ../../data/experiments.json --modes person --times-check ../../data/times.json; c=$?; [ $c = 0 ] || [ $c = 3 ]")
            set_property(TEST verify_golden.${chem_experiment_id}.person APPEND PROPERTY LABELS "reads:bench/verify" "reads:data")
            continue()
        endif()
        # (Stage 1188, docs/TDD_1188_PERSON_BESIDE.md) an experiment of many steps (its pace record's) plays its person run in an
        # entry of its own, as one in parts does: both in one took 757 s of its 900 on a runner, and was cut there (ethanol_rises)
        string(JSON chem_steps ERROR_VARIABLE chem_no_steps GET "${pace_json}" experiments ${chem_experiment_id} all_steps)
        set(chem_times " --times-check ../../data/times.json")
        if(NOT chem_no_steps AND chem_steps GREATER_EQUAL 5000)
            set(chem_times "")
            add_test(NAME verify_golden.${chem_experiment_id}.person COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" verify ${chem_experiment_id} --catalogue ../../data/experiments.json --modes person --times-check ../../data/times.json; c=$?; [ $c = 0 ] || [ $c = 3 ]")
            set_property(TEST verify_golden.${chem_experiment_id}.person APPEND PROPERTY LABELS "reads:bench/verify" "reads:data")
        endif()
        if(chem_paced)
            set(chem_pace_file "${CMAKE_BINARY_DIR}/pace/${chem_experiment_id}.json")
            add_test(NAME verify_golden.${chem_experiment_id} COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" verify ${chem_experiment_id} --catalogue ../../data/experiments.json --check ../../bench/verify${chem_times} --pace-out \"${chem_pace_file}\"; c=$?; [ $c = 0 ] || [ $c = 3 ] || exit 1; ${chem_pace_check} ${chem_experiment_id} --from \"${chem_pace_file}\"")
            set_property(TEST verify_golden.${chem_experiment_id} APPEND PROPERTY LABELS "reads:bench/verify" "reads:data" "reads:tools/check_pace.py")
        else()
            add_test(NAME verify_golden.${chem_experiment_id} COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" verify ${chem_experiment_id} --catalogue ../../data/experiments.json --check ../../bench/verify${chem_times}; c=$?; [ $c = 0 ] || [ $c = 3 ]")
            set_property(TEST verify_golden.${chem_experiment_id} APPEND PROPERTY LABELS "reads:bench/verify" "reads:data")
        endif()
        # (Stage 229) and its time at a person's pace against data/times.json (a tenth's move: 3; beyond: a failure)
        # (Stage 288, GAME_SPEC §13.18, D31) and its tutorial played to its end by keys alone, at a person's pace
        add_test(NAME verify_keys.${chem_experiment_id} COMMAND "$<TARGET_FILE:chem_tool>" verify ${chem_experiment_id} --catalogue ../../data/experiments.json --modes keys)
        set_property(TEST verify_keys.${chem_experiment_id} APPEND PROPERTY LABELS "reads:data")
        # (a keys way that never ends: failed, not a runner held) (Stage 579) the sanitizers' an hour: they run ten to thirty
        # times the release tree (Stage 363), and hydrogen_volume's 78 s took 705 s alone on a runner, past 900 on a shard
        if(CHEM_SANITIZE)
            set_tests_properties(verify_keys.${chem_experiment_id} PROPERTIES TIMEOUT 3600)
        else()
            set_tests_properties(verify_keys.${chem_experiment_id} PROPERTIES TIMEOUT 900)
        endif()
    endforeach()
    # the demo, played through the C API with every invariant on every step,
    # reproduces its golden record digest for digest (GAME_SPEC §18: D4)
    # (The demo session against its record: lab_tests.demo_record, Stage 68, which plays it once for the gates, every
    # invariant at every step, its digests, results and notices held; `make sessions-check` plays it through chem_tool.
    # The C API's checked path in the gates is the pressure session's.)
    # the pressure session (Stage 28) against its golden record, through the C API, every invariant checked (Stage
    # 68: until then only `make sessions-check` played it)
    add_test(NAME pressure_session COMMAND chem_tool run ../../data/sessions/pressure.json --quiet --check ../../bench/sessions/pressure.jsonl)
    # (Stage 158, Stage 160) and with its open cells settled by the step's own settling alone (LAB_SOLVE=0: the lab's
    # solve off), every invariant checked at every step: the way that stays for what the solve leaves is kept working
    add_test(NAME pressure_session_unsolved COMMAND chem_tool run ../../data/sessions/pressure.json --quiet)
    # (Stage 1446) a bench with a balance run to its closing report, not quiet: the results printed by each item, a kind
    # reported by its components among them (it aborted on the balance's row, which has no "submitted")
    add_test(NAME chem_tool_run_balance COMMAND chem_tool run ../../native/tests/data/sessions/balance.json)
    # (Stage 1469) every bench in data/benches run by chem_tool run, a short wait each, to its closing report, its totals
    # unchanged; found in the directory itself, every failure named; and its self-test (a broken bench, an empty one)
    add_test(NAME chem_tool_run_every_bench COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/run_every_bench.py $<TARGET_FILE:chem_tool>)
    add_test(NAME chem_tool_run_every_bench_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/run_every_bench.py $<TARGET_FILE:chem_tool> --self-test)
    set_property(TEST chem_tool_run_every_bench chem_tool_run_every_bench_self_test APPEND PROPERTY LABELS "reads:tools/run_every_bench.py" "reads:data")
    set_property(TEST pressure_session_unsolved PROPERTY ENVIRONMENT "LAB_SOLVE=0")
    # (Stage 465) the study's limits on a ray (LAB_NODES and the rest, `chem_tool study pass --limits`): none asked, the
    # single build's frames; one asked, fewer rays
    add_test(NAME pass_limits COMMAND bash ${CHEM_REPO_ROOT}/tools/test_pass_limits.sh "$<TARGET_FILE:chem_tool>")
    set_tests_properties(pass_limits PROPERTIES PROCESSORS 3)
    set_property(TEST pass_limits APPEND PROPERTY LABELS "reads:tools/test_pass_limits.sh" "reads:data")
    # (Stage 1953) the scene a play gives the pass is the same at every run of one program: nothing in it is made of an
    # address in memory or of bytes never set (docs/TDD_1953_A_TAG_FROM_AN_ADDRESS.md)
    add_test(NAME scene_every_run COMMAND bash ${CHEM_REPO_ROOT}/tools/test_scene_every_run.sh "$<TARGET_FILE:chem_tool>")
    set_tests_properties(scene_every_run PROPERTIES PROCESSORS 4)
    set_property(TEST scene_every_run APPEND PROPERTY LABELS "reads:tools/test_scene_every_run.sh" "reads:data")
    # (Stage 702) a coloured liquid's surface seen from below, under the game's ray limits, is not a stripe of yellow: a
    # ray cut at a limit takes its turn and its chord through the liquid (docs/TDD_702_THE_MENISCUS_STRIPE.md)
    add_test(NAME meniscus_stripe COMMAND bash ${CHEM_REPO_ROOT}/tools/test_meniscus_stripe.sh "$<TARGET_FILE:chem_tool>")
    set_tests_properties(meniscus_stripe PROPERTIES PROCESSORS 2)
    set_property(TEST meniscus_stripe APPEND PROPERTY LABELS "reads:tools/test_meniscus_stripe.sh" "reads:data")
    add_test(NAME chem_tool_study_cooling COMMAND chem_tool study cooling)
    add_test(NAME chem_tool_study_decomposition COMMAND chem_tool study decomposition)
    add_test(NAME chem_tool_study_balloon COMMAND chem_tool study balloon)
    add_test(NAME chem_tool_study_distillation COMMAND chem_tool study distillation)
    add_test(NAME chem_tool_study_dissolution COMMAND chem_tool study dissolution)
    add_test(NAME chem_tool_study_crystals COMMAND chem_tool study crystals)
    add_test(NAME chem_tool_study_solution_heat COMMAND chem_tool study solution_heat)
    add_test(NAME chem_tool_study_neutralisation COMMAND chem_tool study neutralisation)
    add_test(NAME chem_tool_study_precipitation COMMAND chem_tool study precipitation)
    add_test(NAME chem_tool_study_conductivity COMMAND chem_tool study conductivity)
    add_test(NAME chem_tool_study_precipitates COMMAND chem_tool study precipitates)
    add_test(NAME chem_tool_study_flow COMMAND chem_tool study flow)
    add_test(NAME chem_tool_study_tubes COMMAND chem_tool study tubes)
    add_test(NAME chem_tool_study_spectrum COMMAND chem_tool study spectrum)
    add_test(NAME chem_tool_study_tilt COMMAND chem_tool study tilt)
    add_test(NAME chem_tool_study_vortex COMMAND chem_tool study vortex)

    # The engine-free layers name no game engine.
    foreach(layer core tables game capi hosts/headless)
        string(REPLACE "/" "_" layer_name "${layer}")
        add_test(NAME ${layer_name}_no_engine
            COMMAND "${CMAKE_COMMAND}" -DCHEM_LAYER_DIR=${CMAKE_SOURCE_DIR}/${layer}
                    -P ${CMAKE_SOURCE_DIR}/tools/check_no_engine.cmake)
    endforeach()
    # the core computes its own transcendental functions (bit-identical replays)
    add_test(NAME core_no_libm
        COMMAND "${CMAKE_COMMAND}" -DCHEM_LAYER_DIR=${CMAKE_SOURCE_DIR}/core
                -P ${CMAKE_SOURCE_DIR}/tools/check_no_libm.cmake)
    # (Stage 478) the tables' reader too: a set read in play is the build's, bit for bit, on every platform
    add_test(NAME tables_no_libm
        COMMAND "${CMAKE_COMMAND}" -DCHEM_LAYER_DIR=${CMAKE_SOURCE_DIR}/tables
                -P ${CMAKE_SOURCE_DIR}/tools/check_no_libm.cmake)
    # (Stage 257, R-CORE-3) the lab's too, but for the renderer's files (pixels alone): chem::portable, the same bits on
    # the Mac, Linux and wasm
    add_test(NAME lab_no_libm
        COMMAND "${CMAKE_COMMAND}" -DCHEM_LAYER_DIR=${CMAKE_SOURCE_DIR}/game "-DCHEM_EXCLUDE=/(optics_[a-z_]*|colour|prism_demo)\\.(cpp|hpp)$"
                -P ${CMAKE_SOURCE_DIR}/tools/check_no_libm.cmake)
    # (Stage 288) the screen's text_of reads doubles alone: no %d, %s or * in its formats
    add_test(NAME text_of_doubles
        COMMAND "${CMAKE_COMMAND}" -DCHEM_LAYER_DIR=${CMAKE_SOURCE_DIR}/game -P ${CMAKE_SOURCE_DIR}/tools/check_text_of.cmake)
    # the renderer's key is its files' names and contents, nothing else (Stage 86)
    add_test(NAME renderer_key_moves
        COMMAND "${CMAKE_COMMAND}" -DSCRIPT=${CMAKE_SOURCE_DIR}/cmake/renderer_key.cmake
                -DWORK=${CMAKE_CURRENT_BINARY_DIR}/renderer_key_test -P ${CMAKE_SOURCE_DIR}/tools/check_renderer_key.cmake)
    # the Godot adapter knows the game through chem_api.h alone
    add_test(NAME godot_adapter_includes
        COMMAND "${CMAKE_COMMAND}" -DCHEM_ADAPTER_DIR=${CMAKE_SOURCE_DIR}/hosts/godot
                -P ${CMAKE_SOURCE_DIR}/tools/check_adapter_includes.cmake)

    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    # the Godot host's GDScript stays under budget
    add_test(NAME gdscript_budget COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_gdscript_budget.py)
    # (Stage 1731) a tool's script leaves the player's own files (user://) alone
    add_test(NAME tool_scripts COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_tool_scripts.py)
    add_test(NAME tool_scripts_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_tool_scripts.py --self-test)
    # (Stage 1733) and one that opens the game itself does it on a folder of its own
    add_test(NAME own_user_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/own_user.py --self-test)
    foreach(t tool_scripts tool_scripts_self_test own_user_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools" "reads:engines/godot/tools")
    endforeach()
    # (Stage 552) the core asks a mixture's excess through its models' interface: no other source reads a model's parameters
    add_test(NAME excess_behind_interface COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_excess_interface.py)
    add_test(NAME excess_behind_interface_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_excess_interface.py --self-test)
    foreach(t excess_behind_interface excess_behind_interface_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_excess_interface.py" "reads:native/core/src")
    endforeach()
    # (Stage 574) the core asks a rated reaction's law through the list of laws: no other source names one
    add_test(NAME rates_behind_interface COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_rate_interface.py)
    add_test(NAME rates_behind_interface_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_rate_interface.py --self-test)
    foreach(t rates_behind_interface rates_behind_interface_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_rate_interface.py" "reads:native/core/src")
    endforeach()
    # (Stage 165) the per-pixel source names nothing by a word GLSL reserves: only a window compiles it as GLSL
    add_test(NAME shader_words COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_shader_words.py)
    add_test(NAME shader_words_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_shader_words.py --self-test)
    foreach(t shader_words shader_words_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_shader_words.py" "reads:native/game/shader")
    endforeach()
    # (Stage 242) the per-pixel source's size held: its lines, functions, large functions' call sites, each entry written out
    add_test(NAME shader_budget COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_shader_budget.py)
    add_test(NAME shader_budget_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_shader_budget.py --self-test)
    foreach(t shader_budget shader_budget_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_shader_budget.py" "reads:tools/shader_budget.json" "reads:native/game/shader")
    endforeach()
    # (Stage 247) the per-thread globals' statements under their declarations' conditionals: the generator on made-up sources
    # (Stage 354) a generator's output from the cache: a miss runs it, a hit does not and is the same bytes, an object
    # changed misses, off and check run it, check stops on a cache that is not what it makes, a failed run keeps nothing
    add_test(NAME cached_gen_self_test COMMAND ${CMAKE_COMMAND} "-DDIR=${CMAKE_BINARY_DIR}/cached_gen_self_test" "-DGEN=${CMAKE_SOURCE_DIR}/cmake/cached_gen.cmake" -P "${CMAKE_SOURCE_DIR}/cmake/cached_gen_test.cmake")
    # (Stage 481) the flame generator's rung cache: cold solves every rung, warm none and the same bytes; the look's data
    # and the metals' lines solve nothing; a rung added is solved alone; the solver's data or source solves again; off,
    # check (and its stop), the missing columns and a column alone, the oldest pruned; the key's sources' includes
    if(NOT EMSCRIPTEN)
        add_test(NAME flamegen_self_test COMMAND chem_flamegen --self-test --root "${CMAKE_SOURCE_DIR}/..")
        set_property(TEST flamegen_self_test APPEND PROPERTY LABELS "reads:native/game/src/flame_solve.cpp"
            "reads:native/game/include/lab/flame_solve.hpp" "reads:native/core/include/chem/math.hpp" "reads:native/core/src/math.cpp")
    endif()
    add_test(NAME optics_globals_self_test COMMAND ${CMAKE_COMMAND} "-DDIR=${CMAKE_BINARY_DIR}/optics_globals_self_test" "-DGENERATOR=${CMAKE_SOURCE_DIR}/cmake/optics_globals.cmake" -P "${CMAKE_SOURCE_DIR}/cmake/optics_globals_test.cmake")
    set_property(TEST optics_globals_self_test APPEND PROPERTY LABELS "reads:native/cmake/optics_globals.cmake" "reads:native/cmake/optics_globals_test.cmake")
    # (Stage 247) the CPU profile's reading of a sampler's call trees, on a made-up one
    add_test(NAME pass_profile_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/pass_profile.py --self-test)
    set_property(TEST pass_profile_self_test APPEND PROPERTY LABELS "reads:tools/pass_profile.py" "reads:tools/check_shader_budget.py" "reads:native/game/shader")
    # (Stage 252) what of the source the study's plays run: the reading of the coverage's lines, on a made-up source
    add_test(NAME pass_coverage_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/pass_coverage.py --self-test)
    set_property(TEST pass_coverage_self_test APPEND PROPERTY LABELS "reads:tools/pass_coverage.py" "reads:tools/check_shader_budget.py" "reads:native/game/shader")
    # (Stage 259) every pass of the optical shader compiled off the GPU by glslang, as the Godot host assembles it, and
    # its SPIR-V's size held (tools/pass_budget.json); with no glslang or spirv-opt: skipped on a person's machine,
    # failed on a Linux runner (Stage 272: the gates' runners; macOS's, the smoke's alone, has neither)
    add_test(NAME shader_compiles COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/pass_compile.py)
    set_property(TEST shader_compiles PROPERTY SKIP_RETURN_CODE 77)
    add_test(NAME pass_compile_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/pass_compile.py --self-test)
    # (the device's cold compile of each pass, read from the host's lines: make compile-cost, on a GPU)
    add_test(NAME compile_cost_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/compile_cost.py --self-test)
    set_property(TEST compile_cost_self_test APPEND PROPERTY LABELS "reads:tools/compile_cost.py" "reads:tools/gpu_snapshot.py")
    # (Stage 442) the screenshots' O4 against the record of the pixels that stand off
    add_test(NAME o4_record_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/o4_record.py --self-test)
    set_property(TEST o4_record_self_test APPEND PROPERTY LABELS "reads:tools/o4_record.py" "reads:bench/o4/screenshots.json")
    # (Stage 578) how torn a play's moves are shown, against the record of what stands (O50): the tool's own test here; the
    # play measured and held is carry_record (below, the long tier)
    add_test(NAME carry_record_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/carry_record.py --self-test)
    set_property(TEST carry_record_self_test APPEND PROPERTY LABELS "reads:tools/carry_record.py" "reads:bench/carry")
    # (Stage 578, GAME_SPEC §18: O50) a bottle carried by hand, every frame of its moves held to the truth of its scene on
    # the pass's own frames: O50 in every move (straight and, Stage 1737, turned; its known-wrong frames let be), and no mark more torn than its row of the record (make carry-check)
    add_test(NAME carry_record COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" study carry --play data/plays/carried.json --step 6 --json carry_run.json && \"$<TARGET_FILE:Python3::Interpreter>\" -I ../../tools/carry_record.py check carry_run.json")
    set_property(TEST carry_record APPEND PROPERTY LABELS "reads:data" "reads:bench/carry" "reads:tools/carry_record.py")
    set_tests_properties(carry_record PROPERTIES PROCESSORS 4 ENVIRONMENT "LAB_THREADS=4")
    if(CHEM_SANITIZE)
        # (Stage 884) under ASan alone: it passes alone (run 51158599773) and passed its time limit only beside others'
        # load on main's ASan runs; its limit is not lifted (that would loosen it), it runs with the machine to itself
        set_tests_properties(carry_record PROPERTIES RUN_SERIAL TRUE)
    endif()
    # (Stage 583) a bottle carried in front of two others: what a move changed over another body held to its row too
    add_test(NAME carry_record_over COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" study carry --play data/plays/carried_over.json --step 6 --json carry_over_run.json && \"$<TARGET_FILE:Python3::Interpreter>\" -I ../../tools/carry_record.py check carry_over_run.json")
    set_property(TEST carry_record_over APPEND PROPERTY LABELS "reads:data" "reads:bench/carry" "reads:tools/carry_record.py")
    set_tests_properties(carry_record_over PROPERTIES PROCESSORS 4 ENVIRONMENT "LAB_THREADS=4")
    # (Stage 1737) a bottle tilted to pour into a beaker beside another, held and righted, the room whole in view: a body that
    # turns, carried by its turn, held to O50 and its rows (its near marks, at twice the scale: carry_record_poured_near)
    add_test(NAME carry_record_poured COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" study carry --play data/plays/poured.json --marks 'tilt far,held far,upright far' --step 6 --json carry_poured_run.json && \"$<TARGET_FILE:Python3::Interpreter>\" -I ../../tools/carry_record.py check carry_poured_run.json")
    set_property(TEST carry_record_poured APPEND PROPERTY LABELS "reads:data" "reads:bench/carry" "reads:tools/carry_record.py")
    set_tests_properties(carry_record_poured PROPERTIES PROCESSORS 4 ENVIRONMENT "LAB_THREADS=4")
    # (Stage 1765) its close-up marks, at twice the scale, held to a record of their own (bench/carry/poured_near.json): O50
    # in every frame but the known ones (tools/carry_record.py KNOWN_WRONG, each the user's word), and every row as recorded
    add_test(NAME carry_record_poured_near COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" study carry --play data/plays/poured.json --marks 'tilt near,held near,upright near' --step 6 --json carry_poured_near_run.json && \"$<TARGET_FILE:Python3::Interpreter>\" -I ../../tools/carry_record.py check carry_poured_near_run.json --record ../../bench/carry/poured_near.json")
    set_property(TEST carry_record_poured_near APPEND PROPERTY LABELS "reads:data" "reads:bench/carry" "reads:tools/carry_record.py")
    set_tests_properties(carry_record_poured_near PROPERTIES PROCESSORS 4 ENVIRONMENT "LAB_THREADS=4")
    if(CHEM_COVERAGE)
        # (Stage 925) in the coverage tree alone, one thread: on four the optics loop's shared counters are fought over
        # (a GitHub runner: carry_record not done in 3300 s on four threads, done in 1398 s on one), so the map never had
        # them and main's gates ran both at every change. The pool's own lines are carry_torn_without's (four threads).
        # Under ASan and in the gates the four threads stay: they are part of what these two test.
        set_tests_properties(carry_record carry_record_over carry_record_poured carry_record_poured_near PROPERTIES PROCESSORS 1 ENVIRONMENT "LAB_THREADS=1")
    endif()
    # and its self-test: with no carry (the pass as it was before Stage 578) the close-up carry is torn past O50, and said so
    add_test(NAME carry_torn_without COMMAND sh -c "\"$<TARGET_FILE:chem_tool>\" study carry --play data/plays/carried.json --marks close --step 6 --carry 0 > carry_without.txt && grep -q '^carry carried close: O50 does not hold' carry_without.txt")
    set_property(TEST carry_torn_without APPEND PROPERTY LABELS "reads:data")
    set_tests_properties(carry_torn_without PROPERTIES PROCESSORS 4 ENVIRONMENT "LAB_THREADS=4")
    # (Stage 545) what changes at once in each experiment, against the record of what stands (SM1)
    add_test(NAME smooth_record_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/smooth_record.py --self-test)
    set_property(TEST smooth_record_self_test APPEND PROPERTY LABELS "reads:tools/smooth_record.py" "reads:data/experiments.json")
    # (Stage 657) a red walk's rows attributed to their lands (smooth-blame.yml)
    add_test(NAME smooth_blame_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/smooth_blame.py --self-test)
    set_property(TEST smooth_blame_self_test APPEND PROPERTY LABELS "reads:tools/smooth_blame.py" "reads:tools/smooth_record.py")
    # (Stage 286) a GPU run's snapshot of the project: taken, its path given, removed after, old ones pruned
    add_test(NAME gpu_snapshot_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/gpu_snapshot.py --self-test)
    set_property(TEST gpu_snapshot_self_test APPEND PROPERTY LABELS "reads:tools/gpu_snapshot.py")
    # (Stage 272) each pass's milliseconds by a play's mark (make pass-times, on a GPU): the reading of the host's lines,
    # and those lines as the host and the play's script print them
    add_test(NAME pass_times_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/pass_times.py --self-test)
    # (Stage 1079) asleep against awake: the probe's lines and ps's CPU times read
    add_test(NAME sleep_cost_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/sleep_cost.py --self-test)
    set_property(TEST sleep_cost_self_test APPEND PROPERTY LABELS "reads:tools/sleep_cost.py")
    # (Stage 465) the ray limits' page: two pictures' pixels apart, a table's gain, the pairs written
    add_test(NAME limits_page_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/limits_page.py --self-test)
    set_property(TEST limits_page_self_test APPEND PROPERTY LABELS "reads:tools/limits_page.py")
    # (Stage 311) every experiment's frames as a person plays it (make census, on a GPU): the series' reading, the census's
    # play from its template, and the host's series as it prints them
    add_test(NAME census_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/census.py --self-test)
    set_property(TEST census_self_test APPEND PROPERTY LABELS "reads:tools/census.py" "reads:data/plays/census.json" "reads:data/plays/census_close.json" "reads:data/experiments.json" "reads:native/hosts/godot/chem_lab.cpp" "reads:data/times.json" "reads:tools/quiet_godot.m")
    set_property(TEST pass_times_self_test APPEND PROPERTY LABELS "reads:tools/pass_times.py" "reads:tools/gpu_snapshot.py" "reads:native/game/shader/optics_pixel.glsl" "reads:native/hosts/godot/chem_lab.cpp" "reads:engines/godot/tools/play.gd")
    foreach(t shader_compiles pass_compile_self_test compile_cost_self_test pass_times_self_test gpu_snapshot_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/pass_compile.py" "reads:tools/pass_budget.json" "reads:native/game/shader"
            "reads:native/hosts/godot/optics_compute.cpp" "reads:native/hosts/godot/optics_compute.hpp")
    endforeach()
    # (Stage 242) the pass at two commits held to each other: the verdict's rules, on made-up runs
    # (Stage 254) two builds' saves compared field by field
    add_test(NAME save_diff_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/save_diff.py --self-test)
    add_test(NAME pass_ab_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/pass_ab.py --self-test)
    set_property(TEST pass_ab_self_test APPEND PROPERTY LABELS "reads:tools/pass_ab.py")
    # every number in data/ has a known origin, measured ones held to their source by a test (CLAUDE.md)
    # the supplies' pictures from a store every tree shares, by key: none captured twice (Stage 93)
    add_test(NAME pictures_store COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/test_pictures.py $<TARGET_FILE:chem_tool>)
    add_test(NAME data_sources COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_sources.py)
    # (Stage 1450) a branch's changes in data/ said in data/sources.json (the check itself runs in the commit gate's verdict
    # job, which has main's history; here its self-test: the 999 mPa s row of water fails, a train of two sourced passes)
    add_test(NAME data_source_changes_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_source_changes.py --self-test)
    set_property(TEST data_source_changes_self_test APPEND PROPERTY LABELS "reads:tools/check_source_changes.py" "reads:tools/check_sources.py")
    # (Stage 510) the game's reader of data/sources.json (native/tables) finds the entry this checker does, for every value
    add_test(NAME data_sources_twin COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_sources.py --twin $<TARGET_FILE:chem_tool>)
    # (Stage 273, GAME_SPEC §13.18) the colour names' reference colours are what Kelly 1958 and the renotation make
    # a flame's light (Stage 498): its tables are what their sources' constants make
    add_test(NAME flame_light_source COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/flame_light.py --check)
    add_test(NAME flame_light_source_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/flame_light.py --self-test)
    foreach(t flame_light_source flame_light_source_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/flame_light.py" "reads:data/optics/flame_ch.csv" "reads:data/optics/flame_c2.csv" "reads:data/optics/flame_co2.csv" "reads:data/optics/flame_soot.csv")
    endforeach()
    # (Stage 684, docs/roadmap/SMELL.md step 4) the table of smells: every species that can be in the air has a row or is
    # odourless, its rows whole, its licence and credits beside it; a copy without data/smell passes, and nothing smells
    add_test(NAME smell_rows COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/smell_rows.py)
    add_test(NAME smell_rows_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/smell_rows.py --self-test)
    foreach(t smell_rows smell_rows_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/smell_rows.py" "reads:tools/smell/lab_smells.json" "reads:data/smell" "reads:data/species.json")
    endforeach()
    # (Stage 1992) the host's shader of a smell's disc is what its tool writes from the research's text of the bands
    add_test(NAME smell_shader COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/smell_shader.py)
    add_test(NAME smell_shader_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/smell_shader.py --self-test)
    foreach(t smell_shader smell_shader_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/smell_shader.py" "reads:tools/smell/viz/bands.glsl" "reads:engines/godot/shaders/smell_glyph.gdshader")
    endforeach()
    add_test(NAME colour_names_source COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/colour_names.py --check)
    add_test(NAME colour_names_source_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/colour_names.py --self-test)
    foreach(t colour_names_source colour_names_source_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/colour_names.py" "reads:data/colour_names.json" "reads:data/colour/kelly_1958.csv" "reads:data/colour/munsell_all.csv")
    endforeach()
    # (Stage 1240) the screen's font's advances are what its fonts hold (data/fonts/, tools/font_metrics.py)
    add_test(NAME font_metrics_source COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/font_metrics.py --check)
    add_test(NAME font_metrics_source_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/font_metrics.py --self-test)
    foreach(t font_metrics_source font_metrics_source_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/font_metrics.py" "reads:data/font_metrics.json" "reads:data/fonts")
    endforeach()
    # (Stage 675) water's and air's property rows are what the IAPWS releases, Lemmon and Jacobsen and NASA Glenn make
    add_test(NAME water_air_rows COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/water_air.py)
    add_test(NAME water_air_rows_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/water_air.py --self-test)
    foreach(t water_air_rows water_air_rows_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/water_air.py" "reads:data/liquids.json" "reads:data/walls.json")
    endforeach()
    # (Stage 785) every knob's code and id its own, and knobs.hpp's (the inbox's request 405)
    add_test(NAME knob_codes COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/knob_codes.py)
    add_test(NAME knob_codes_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/knob_codes.py --self-test)
    foreach(t knob_codes knob_codes_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/knob_codes.py" "reads:data/knobs.json" "reads:native/game/include/lab/knobs.hpp")
    endforeach()
    # (Stage 674) data/CREDITS.md is what data/sources.json writes (tools/credits.py --write)
    add_test(NAME credits_drift COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/credits.py)
    add_test(NAME credits_drift_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/credits.py --self-test)
    foreach(t credits_drift credits_drift_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/credits.py" "reads:data/sources.json" "reads:data/CREDITS.md" "reads:data/LICENSE.md")
    endforeach()
    # (Stage 1040) the works cited, by id: data/references.json resolves every id, each work cited, each entry migrated or
    # on the shrink-only todo list (tools/references.py)
    add_test(NAME references COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/references.py)
    add_test(NAME references_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/references.py --self-test)
    foreach(t references references_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/references.py" "reads:data/references.json" "reads:data/references_todo.json" "reads:data/sources.json" "reads:docs" "reads:native" "reads:tools")
    endforeach()
    set_property(TEST credits_drift credits_drift_self_test APPEND PROPERTY LABELS "reads:data/references.json" "reads:tools/references.py")
    # (Stage 223) GAME_SPEC §20 is what data/simplifications.json writes (tools/simplifications.py --write)
    add_test(NAME simplifications_drift COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/simplifications.py)
    add_test(NAME simplifications_drift_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/simplifications.py --self-test)
    foreach(t simplifications_drift simplifications_drift_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/simplifications.py" "reads:data/simplifications.json" "reads:GAME_SPEC.md")
    endforeach()
    # (Stage 1475) every known wrong in the tests (a WARN, may_fail, one said, a known_wrong list) has its row in
    # native/tests/known_wrongs.json, with its id named in the test, an owner and the user's word; and its self-test
    add_test(NAME known_wrongs COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/known_wrongs.py --check)
    add_test(NAME known_wrongs_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/known_wrongs.py --self-test)
    foreach(t known_wrongs known_wrongs_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/known_wrongs.py" "reads:native/tests" "reads:tools/carry_record.py") # (Stage 1597: a tool's own rows)
    endforeach()
    # (Stage 1750) every written puzzle is shipped and compared with its text, or has a reason, an owner and a date
    add_test(NAME written_puzzles COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/written_puzzles.py --check)
    add_test(NAME written_puzzles_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/written_puzzles.py --self-test)
    set_property(TEST written_puzzles APPEND PROPERTY LABELS "reads:tools/written_puzzles.py" "reads:docs/roadmap/PUZZLE_WALKTHROUGHS.md" "reads:docs/roadmap/puzzles_written.json" "reads:data/puzzles.json" "reads:data/puzzles")
    set_property(TEST written_puzzles_self_test APPEND PROPERTY LABELS "reads:tools/written_puzzles.py")
    # (Stage 1937) every puzzle and its goals, by name, as the data has them; what a stage takes away of main's is named in its document
    add_test(NAME puzzle_goals COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/puzzle_goals.py)
    add_test(NAME puzzle_goals_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/puzzle_goals.py --self-test)
    set_property(TEST puzzle_goals APPEND PROPERTY LABELS "reads:tools/puzzle_goals.py" "reads:native/tests/data/puzzle_goals.txt" "reads:data/puzzles.json" "reads:data/puzzles" "reads:docs")
    set_property(TEST puzzle_goals_self_test APPEND PROPERTY LABELS "reads:tools/puzzle_goals.py")
    # (Stage 1443) the living docs cite only tests that exist (tools/check_doc_tests.py): a renamed or removed TEST_CASE
    # left GAME_SPEC.md, docs/DATA_SOURCES.md and docs/WORKFLOW.md naming eight tests that were not there
    add_test(NAME doc_test_names COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_doc_tests.py)
    add_test(NAME doc_test_names_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_doc_tests.py --self-test)
    foreach(t doc_test_names doc_test_names_self_test)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_doc_tests.py" "reads:GAME_SPEC.md" "reads:docs" "reads:native/tests" "reads:native/core/include" "reads:native/game/include" "reads:native/tables/include" "reads:native/capi/include" "reads:native/hosts")
    endforeach()
    # one gate at a time on the machine: the queue every worktree's heavy runs wait in (docs/WORKFLOW.md)
    add_test(NAME gate_queue COMMAND bash ${CHEM_REPO_ROOT}/tools/test_gate_queue.sh)
    set_property(TEST gate_queue APPEND PROPERTY LABELS "reads:tools/gate_queue.sh") # (Stage 1543: keyed, so a gate can tell)
    # (Stage 189) the long runs' scheduler class (tools/qos.sh): each class runs its command, an unknown one refused
    add_test(NAME qos COMMAND bash ${CHEM_REPO_ROOT}/tools/test_qos.sh)
    set_property(TEST qos APPEND PROPERTY LABELS "reads:tools/qos.sh" "reads:tools/test_qos.sh")
    # the result cache's key of the repo's data is its content's: the same edited, staged and committed
    # (Stage 690) the engine's evaluation's scorer: its numbers and rules, one case played (docs/EVALUATION.md §4 to §7)
    add_test(NAME evaluate_scorer COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/test_evaluate.py $<TARGET_FILE:chem_tool>)
    set_property(TEST evaluate_scorer APPEND PROPERTY LABELS "reads:tools/evaluate.py" "reads:tools/test_evaluate.py" "reads:docs/evaluation")
    add_test(NAME gate_cache_fingerprint COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/test_gate_cache.py)
    # (Stage 1819) the compositions the vessels' titles are measured by: their rows' rules (GAME_SPEC §13.1)
    add_test(NAME names_cases COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/names_cases.py)
    add_test(NAME names_cases_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/names_cases.py --self-test)
    set_property(TEST names_cases names_cases_self_test APPEND PROPERTY LABELS "reads:tools/names_cases.py" "reads:data/names_cases.json" "reads:data/names_cases_held.json" "reads:data/species.json" "reads:data/puzzles" "reads:data/benches")
    add_test(NAME data_sources_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_sources.py --self-test)
    # (Stage 134) every bench the screen's shape, 30 rows at least unless it says why (GAME_SPEC §13, A taller bench)
    add_test(NAME bench_shape COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_bench_shape.py)
    add_test(NAME bench_shape_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_bench_shape.py --self-test)
    foreach(t bench_shape bench_shape_self_test)
        set_tests_properties(${t} PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT})
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_bench_shape.py" "reads:data/benches")
    endforeach()
    # (Stage 148) the lab layer names the built-in tables in one file: a lab's lookups are in its own (GAME_SPEC §13, A lab's tables)
    add_test(NAME game_tables COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_game_tables.py)
    add_test(NAME game_tables_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_game_tables.py --self-test)
    foreach(t game_tables game_tables_self_test)
        set_tests_properties(${t} PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT})
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_game_tables.py" "reads:native/game")
    endforeach()
    # (Stage 177, GAME_SPEC §18 D6) every member of a struct of the lab's state is declared in a record: saved, or
    # derived with what makes it again (tools/check_lab_state.py, from `chem_tool state`)
    add_test(NAME lab_state_declared COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_lab_state.py $<TARGET_FILE:chem_tool>)
    add_test(NAME lab_state_declared_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_lab_state.py $<TARGET_FILE:chem_tool> --self-test)
    # (Stage 180, GAME_SPEC §13) a refusal is a reason: each id one set of words, each name in them given its value
    add_test(NAME lab_reasons COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_lab_reasons.py)
    add_test(NAME lab_reasons_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_lab_reasons.py --self-test)
    # (Stage 182, GAME_SPEC §13) a kind written as its components is asked by its entry, never tested by name
    add_test(NAME lab_kinds COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_lab_kinds.py)
    add_test(NAME lab_kinds_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_lab_kinds.py --self-test)
    foreach(t lab_kinds lab_kinds_self_test)
        set_tests_properties(${t} PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT})
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_lab_kinds.py" "reads:native/game/src")
    endforeach()
    # (Stage 420, GAME_SPEC §6 Its field) standard gravity is one constant: a column's laws read its own field
    add_test(NAME one_gravity COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_one_gravity.py)
    add_test(NAME one_gravity_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_one_gravity.py --self-test)
    foreach(t one_gravity one_gravity_self_test)
        set_tests_properties(${t} PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT})
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_one_gravity.py" "reads:native/core" "reads:native/game"
            "reads:native/capi" "reads:native/datagen" "reads:native/hosts")
    endforeach()
    foreach(t lab_reasons lab_reasons_self_test)
        set_tests_properties(${t} PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT})
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_lab_reasons.py" "reads:native/game/src")
    endforeach()
    foreach(t lab_state_declared lab_state_declared_self_test)
        set_tests_properties(${t} PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT})
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_lab_state.py" "reads:native/game" "reads:native/core/include/chem/world.hpp")
    endforeach()
    # (Stage 119) what a script entry reads, for the result cache (tools/gate_cache.py: a `reads:PATH` label each, repo
    # paths; a binary of the tree in its command is keyed by its content): unchanged, it is not run again. An entry
    # with none runs at every gate. Every file it reads must be named, or a stale pass is kept.
    set_property(TEST pictures_store APPEND PROPERTY LABELS "reads:tools/test_pictures.py" "reads:tools/pictures.py" "reads:data")
    # (Stage 147) a session whose digests differ from its record told by its readings: within their resolution, or beyond
    add_test(NAME session_record COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/test_session_record.py $<TARGET_FILE:chem_tool>)
    # (Stage 604) its record made as it begins: bench/sessions not read
    set_property(TEST session_record APPEND PROPERTY LABELS "reads:tools/test_session_record.py" "reads:data")
    # (Stage 132) each experiment's pace held to its record: its guided steps (the run's own), loosely its CPU's
    # (tools/check_pace.py; data/pace.json, recorded from tools/pace_survey.py by `check_pace.py --record`)
    add_test(NAME pace_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_pace.py --self-test)
    set_property(TEST pace_self_test APPEND PROPERTY LABELS "reads:tools/check_pace.py")
    # (Stage 820) the pace of a record in parts is of its points as they are: told in a second, before any play
    add_test(NAME pace_points COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_pace.py --points)
    set_property(TEST pace_points APPEND PROPERTY LABELS "reads:tools/check_pace.py" "reads:data" "reads:bench/verify")
    # (Stage 921) every experiment with a golden record has a pace record, or its reason written (data/pace.json "unpaced")
    add_test(NAME pace_covered COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_pace.py --covered)
    set_property(TEST pace_covered APPEND PROPERTY LABELS "reads:data/pace.json" "reads:data/experiments.json" "reads:bench/verify" "reads:tools/check_pace.py")
    string(JSON pace_count LENGTH "${pace_json}" experiments)
    # (Stage 157) none in a sanitizer's tree: its CPU is several times the release build's the record was taken on, and
    # the steps alone are the release tree's to hold (main's verification, 2026-12-03: 24 entries under their floors
    # there, ammine's 18 minutes)
    if(pace_count GREATER 0 AND NOT CHEM_SANITIZE)
        math(EXPR pace_last "${pace_count} - 1")
        foreach(i RANGE ${pace_last})
            string(JSON pace_id MEMBER "${pace_json}" experiments ${i})
            if(pace_id IN_LIST chem_paced_ids)
                continue() # (Stage 399) held in its golden record's play (verify_golden.ID)
            endif()
            # (Stage 299) a record in parts (the golden record's: bench/verify/parts.json), an entry a part
            string(JSON pace_parts ERROR_VARIABLE pace_not_parted LENGTH "${pace_json}" experiments ${pace_id} parts)
            if(NOT pace_not_parted AND pace_parts GREATER 1)
                math(EXPR pace_parts_last "${pace_parts} - 1")
                foreach(part RANGE ${pace_parts_last})
                    add_test(NAME pace_${pace_id}.${part} COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_pace.py $<TARGET_FILE:chem_tool> ${pace_id} --part ${part})
                    set_tests_properties(pace_${pace_id}.${part} PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT})
                    set_property(TEST pace_${pace_id}.${part} APPEND PROPERTY LABELS "reads:tools/check_pace.py" "reads:data" "reads:bench/verify")
                endforeach()
                continue()
            endif()
            add_test(NAME pace_${pace_id} COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_pace.py $<TARGET_FILE:chem_tool> ${pace_id})
            set_tests_properties(pace_${pace_id} PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT})
            set_property(TEST pace_${pace_id} APPEND PROPERTY LABELS "reads:tools/check_pace.py" "reads:data")
        endforeach()
    endif()
    # (Stage 525) a step and a frame cost what is held, not what the table knows: two plays and a frame on a table ten
    # times the size. (None in a sanitizer's tree: its times are no release build's)
    add_test(NAME table_cost_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_table_cost.py --self-test)
    set_property(TEST table_cost_self_test APPEND PROPERTY LABELS "reads:tools/check_table_cost.py")
    if(NOT CHEM_SANITIZE)
        add_test(NAME table_cost COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_table_cost.py $<TARGET_FILE:chem_tool>)
        set_tests_properties(table_cost PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT})
        set_property(TEST table_cost APPEND PROPERTY LABELS "reads:tools/check_table_cost.py" "reads:data" "reads:bench/verify/parts.json")
    endif()
    # (Stage 173) the tool's convergence rows (tools/converge_survey.py reads them): two points of a small experiment,
    # each with its short steps, its spread and each scale's steps and distance
    add_test(NAME pace_converge COMMAND chem_tool pace dilution --no-samples --to 2 --converge 1,s10,1@0.5)
    set_tests_properties(pace_converge PROPERTIES WORKING_DIRECTORY ${CHEM_REPO_ROOT}
        PASS_REGULAR_EXPRESSION "\"converge\":\\[\\{\"at\":.*\"1@0\\.5\":\\{.*\"short\":[0-9]+.*\"spread\":")
    set_property(TEST pace_converge APPEND PROPERTY LABELS "reads:data" "reads:bench/verify/parts.json")
    foreach(t data_sources data_sources_self_test data_sources_twin)
        set_property(TEST ${t} APPEND PROPERTY LABELS "reads:tools/check_sources.py" "reads:data" "reads:docs/DATA_SOURCES.md"
            "reads:native/tests" "reads:engines/godot/tests")
    endforeach()
    # (Stage 118) merging main without hand work: the drivers in a scratch repository, and CHANGELOG.md as git's
    # union leaves it (docs/WORKFLOW.md, "Merging main")
    add_test(NAME merge_drivers COMMAND bash ${CHEM_REPO_ROOT}/tools/test_merge_drivers.sh)
    # (Stage 1405) run_tests_parallel.sh: the Godot suite's home made and removed; not made, nothing run and nothing removed
    add_test(NAME suite_home COMMAND bash ${CHEM_REPO_ROOT}/tools/test_suite_home.sh)
    set_property(TEST suite_home APPEND PROPERTY LABELS "reads:run_tests_parallel.sh" "reads:tools/test_suite_home.sh")
    # (Stage 275) both sides' added lines kept in the documents each stage adds to; an edit by both stays a conflict
    add_test(NAME merge_changelog_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/merge_changelog.py --self-test)
    add_test(NAME merge_records_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/merge_records.py --self-test)
    add_test(NAME merge_sections_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/merge_sections.py --self-test)
    add_test(NAME merge_added_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/merge_added.py --self-test)
    add_test(NAME records_fan_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/records_fan.py --self-test)
    add_test(NAME records_scope_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/records_scope.py --self-test)
    add_test(NAME merge_lines_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/merge_lines.py --self-test)
    add_test(NAME changelog_form COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/lint_changelog.py)
    add_test(NAME changelog_form_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/lint_changelog.py --self-test)
    # (Stage 1300) no conflict marker in any tracked file (no reads: label on purpose: whatever changed, it runs)
    add_test(NAME no_conflict_markers COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/lint_changelog.py --markers)
    # (Stage 643) a CI job's partial checkout holds every script it runs and every one of tools/ those import
    add_test(NAME workflow_imports COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/workflow_imports.py ${CHEM_REPO_ROOT})
    set_tests_properties(workflow_imports PROPERTIES LABELS "reads:.github/workflows;reads:tools")
    # (Stage 1394) GitHub refusing every request: a workflow step's outputs still hold only name=value lines
    add_test(NAME ci_outputs COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/ci/outputs_test.py)
    set_tests_properties(ci_outputs PROPERTIES LABELS "reads:.github;reads:tools")
    # (Stage 1885) main's own checks spaced, none dropped
    add_test(NAME main_spacing_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/main_spacing.py --self-test)
    set_tests_properties(main_spacing_self_test PROPERTIES LABELS "reads:tools")
    add_test(NAME workflow_imports_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/workflow_imports.py --self-test)
    add_test(NAME free_play_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/free_play.py --self-test)  # (Stage 1068)
    set_property(TEST free_play_self_test APPEND PROPERTY LABELS "reads:data")
    # main's full verification, when merges have stopped for ten minutes (the user's rule)
    add_test(NAME verify_main_rule COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/verify_main.py --self-test)
    # (Stage 119) which branches' pre-lands a land makes again on the new main, and which records it forgets
    add_test(NAME land_refresh COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/land.py self-test)
    # (Stage 1516) no merge on the branch since main lost a line its drivers' merge dropped with no conflict (1475's merge
    # with main lost an endforeach() of this file); a shallow checkout (a train's shard) deepened first, never skipped
    add_test(NAME merges_keep_lines COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/land.py merges-lost ${CHEM_REPO_ROOT})
    # (Stage 192) tools/ci.py's pure parts: a check's name, a land's gated run, the shadow log's agreement
    # (Stage 1472) no generated command near the 8191 characters Windows's cmd.exe takes, its self-test first
    if(CMAKE_GENERATOR MATCHES "Ninja")
        add_test(NAME custom_command_length COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/command_length.py ${CMAKE_BINARY_DIR}/build.ninja)
        set_property(TEST custom_command_length APPEND PROPERTY LABELS "reads:tools/command_length.py" "reads:native/CMakeLists.txt")
    endif()
    # (Stage 1385) tools/gh_direct.py: no script asks GitHub but through tools/ci.py, its self-test first
    add_test(NAME gh_direct COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/gh_direct.py check)
    add_test(NAME ci_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/ci.py --self-test)
    add_test(NAME split_build_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/split_build.py --self-test)  # (Stage 1034)
    # (Stage 396) tools/train_shape.py: a self-test in a train's checkout (one commit, no main) and environment
    add_test(NAME train_shape_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/train_shape.py --self-test)
    # (Stage 406) tools/ci/apt_install.sh: a Linux runner's packages, the index read again where its mirror left it empty
    add_test(NAME apt_install_self_test COMMAND bash ${CHEM_REPO_ROOT}/tools/ci/apt_install.sh --self-test)
    set_property(TEST apt_install_self_test APPEND PROPERTY LABELS "reads:tools/ci/apt_install.sh")
    # (Stage 1389) tools/ci/kit_unpack.sh: a shard's kit that arrived cut short fetched once more, and once alone
    add_test(NAME kit_unpack_self_test COMMAND bash ${CHEM_REPO_ROOT}/tools/ci/kit_unpack.sh --self-test)
    set_property(TEST kit_unpack_self_test APPEND PROPERTY LABELS "reads:tools/ci/kit_unpack.sh")
    # (Stage 365) tools/gen_cache.py: the generators' cache on GitHub saved only where a build added an entry
    add_test(NAME gen_cache_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/gen_cache.py --self-test)
    # (Stage 505) tools/flame_fields.py: the flame fields' rungs shared with GitHub's builds (its store, on a repository
    # of its own here), what a caller is told, the cache they are kept in
    add_test(NAME flame_fields_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/flame_fields.py --self-test)
    # (Stage 283) tools/docs_only.py: documents alone need no commit gate
    add_test(NAME docs_only_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/docs_only.py --self-test)
    # (Stage 599) tools/inbox.py: sign-off requests, their verdicts, the user's kept
    add_test(NAME inbox_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/inbox.py --self-test)
    # (Stage 1591) tools/review_gate.py: a stage that needs a review and has none that passes is neither signed nor landed
    add_test(NAME review_gate_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/review_gate.py --self-test)
    add_test(NAME changed_tests_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/changed_tests.py)
    # (Stage 1632) tools/review_audit.py: the reviews' daily audit, its scorecard, what became of each block
    add_test(NAME review_audit_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/review_audit.py --self-test)
    # (Stage 1726) tools/meter.py: what 1 % of the week's usage costs by family of models, fitted to the monitor's readings
    add_test(NAME meter_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/meter.py --self-test)
    # (Stage 1674) tools/landing_kind.py: a landing told as the game's, a fix or tooling by the files it changed
    add_test(NAME landing_kind_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/landing_kind.py --self-test)
    # (Stage 1642) tools/review_shadow.py: twenty unreviewed Opus stages read after they landed
    add_test(NAME review_shadow_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/review_shadow.py --self-test)
    # (Stage 1788) tools/review_landed.py: what landed is read after main's runs, its findings in one ledger, repairs first
    add_test(NAME review_landed_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/review_landed.py --self-test)
    # (Stage 1599) tools/kernel_run.py: a kernel stage's ask names its run of every puzzle and experiment
    add_test(NAME kernel_run_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/kernel_run.py --self-test)
    # (Stage 1697) tools/fail_first.py: a stage's new test cases run on main without it
    add_test(NAME fail_first_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/fail_first.py --self-test)
    # (Stage 1627) tools/ask_gate.py: a sign-off's gate looked for, not taken from its author's words
    add_test(NAME ask_gate_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/ask_gate.py --self-test)
    # (Stage 1947) tools/left_tests.py: what a gate left out for its time and the stage is about, run by name before the ask
    add_test(NAME left_tests_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/left_tests.py --self-test)
    # (Stage 822) GAME_SPEC §18's ids and names, as the lab names a failure by them (made as it builds)
    add_test(NAME catalogue_names_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/catalogue_names.py --self-test)
    add_test(NAME said_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/said.py --self-test)
    # (Stage 629) tools/status.py: each session's one line, every one shown with its branch's train and open requests
    add_test(NAME status_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/status.py --self-test)
    # (Stage 730) tools/stuck.py: the idle sessions whose wait has ended, for the Judge
    add_test(NAME stuck_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/stuck.py --self-test)
    # (Stage 709) tools/usage.py: the week's use of the plan by session, from the sessions' transcripts
    add_test(NAME usage_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/usage.py --self-test)
    # (Stage 849) tools/errors.py: the ledger of what is red, stuck or wasting: every kind fires on its signal alone
    add_test(NAME errors_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/errors.py --self-test)
    # (Stage 1438) tools/gestures.py: what is owed and since when, and data/gestures.json as it writes it
    add_test(NAME gestures_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/gestures.py --self-test)
    add_test(NAME gestures_list COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/gestures.py check)
    # (Stage 1706) tools/plays.py: the landed changes a player has still to play, and the weekly rounds
    add_test(NAME plays_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/plays.py --self-test)
    # (Stage 1125) one maintenance of the shared repository at a time
    add_test(NAME git_upkeep_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/git_upkeep.py --self-test)
    # (Stage 686) the game kept open between a session's shell calls, played by text
    add_test(NAME play_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/play.py --self-test)
    # (Stage 688) a model plays as a beginner (by hand only): its tool, its limits and what it may know, with no model
    add_test(NAME beginner_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/beginner.py --self-test)
    # (Stage 597) tools/approvals.py: readings recorded beyond their resolution, listed for the user (make approvals)
    add_test(NAME approvals_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/approvals.py --self-test)
    # (Stage 638) tools/asan_frames.py: the units that hold generated functions compiled as the asan tree does, each
    # generated function's frame held to 32 KB, every other there to 384 KB (Stage 606's class), before a land; keyed by
    # what makes those frames: the generators, their data, those units and their tables' headers
    add_test(NAME asan_frames_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/asan_frames.py --self-test)
    if(NOT CHEM_SANITIZE AND NOT EMSCRIPTEN AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_test(NAME asan_frames COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/asan_frames.py run ${CMAKE_BINARY_DIR} --jobs 2)
        set_tests_properties(asan_frames PROPERTIES PROCESSORS 2 LABELS
            "reads:tools/asan_frames.py;reads:native/datagen;reads:data;reads:native/game/src/flame_field.cpp;reads:native/game/src/glassware.cpp;reads:native/game/include/lab/flame_field.hpp;reads:native/game/include/lab/flame_solve.hpp;reads:native/game/include/lab/glassware.hpp")
    endif()
    # (Stage 276) tools/train.py's pure parts: the queue's order, halving, a train's outcome
    add_test(NAME train_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/train.py --self-test)
    # (Stage 628) tools/alarms.py: main's known failures and branches out of the queue past their hours, to the Inbox and the owner
    add_test(NAME alarms_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/alarms.py --self-test)
    add_test(NAME session_hooks_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/session_hooks.py --self-test)  # (Stage 741)
    # (Stage 776) tools/main_holds.py: the land's Mac-only holds (pace, GPU carry) on main after the land
    add_test(NAME main_holds_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/main_holds.py --self-test)
    # (Stage 292) tools/worktrees.py: each kind of worktree (landed, a landed stage's pre-land tree, fresh, the train's,
    # elsewhere, open, with work of its own), what prune makes of it, on a repository of its own
    add_test(NAME worktrees_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/worktrees.py --self-test)
    # (Stage 210) tools/remote.py's pure parts: what runs where, items to shards, a run's outcome, what stays here
    add_test(NAME remote_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/remote.py --self-test)
    # (Stage 724) a whole SM1 walk goes through tools/smooth_record.py's guard, over data/experiments.json's experiments
    set_property(TEST remote_self_test APPEND PROPERTY LABELS "reads:tools/smooth_record.py" "reads:data/experiments.json")
    # (Stage 1481) a person's words given to make (RE=, WHY=, RUN=, SUMMARY= ...) reach the tool as written, read from
    # `make -n` itself: make took `$|` and `$5` for its own variables
    add_test(NAME make_passes_words COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/check_make_words.py)
    set_property(TEST make_passes_words APPEND PROPERTY LABELS "reads:Makefile" "reads:tools/check_make_words.py")
    # (Stage 726) tools/branch_cleanup.py: a merged branch deleted, an unmerged one kept, one in use kept, a landed one's
    add_test(NAME branch_cleanup_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/branch_cleanup.py --self-test)
    # (Stage 678) tools/reads_audit.py: which files a cached entry opened that its key does not name (run by hand, on Linux)
    add_test(NAME reads_audit_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/reads_audit.py --self-test)
    # (Stage 678) tools/pace_daily.py: when the long experiments' daily hold is due, what it keeps, whose alarm it raises
    add_test(NAME pace_daily_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/pace_daily.py --self-test)
    # (Stage 682) tools/remote_hold.py: a remote run held on this Mac for the trains, whose turn it is, the keeper's looks
    add_test(NAME remote_hold_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/remote_hold.py --self-test)
    add_test(NAME dev_kpi_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/dev_kpi.py --self-test)
    # (Stage 332) tools/shares.py: each reason's share merged from the runners' files, by id
    add_test(NAME shares_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/shares.py --self-test)
    # (Stage 194) tools/converge_survey.py: a remote survey's groups, its shards' rows merged, two surveys compared
    add_test(NAME converge_survey_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/converge_survey.py --self-test)
    # (Stage 239) tools/package.py: every res:// file the host reads in each export preset, the tests out; the MSI's version
    add_test(NAME package_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/package.py --self-test)
    # (Stage 364) tools/commit_gate.py: a push's commit gate run, skipped, or on fewer shards while a train runs
    # (Stage 1118) tools/pace_arm.py: a branch's pace held in its gate, main's own counted beside it
    add_test(NAME pace_arm_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/pace_arm.py --self-test)
    add_test(NAME commit_gate_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/commit_gate.py --self-test)
    # (Stage 1477) the gate's checks that need no build, before a session asks for it: each ctest's own command
    add_test(NAME quick_checks_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/quick_checks.py --self-test)
    # (Stage 210) tools/slots.py: the machine's slots taken and freed, a build's and a run's estimates, the report
    add_test(NAME slots_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/slots.py --self-test)
    set_property(TEST slots_self_test APPEND PROPERTY LABELS "reads:tools/slots.py") # (Stage 1543)
    # (Stage 1586) who plays on this Mac, and what our processes take of its memory
    add_test(NAME playing_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/playing.py --self-test)
    add_test(NAME memory_cap_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/memory_cap.py --self-test)
    # (Stage 516) tools/quiet_godot.py: an application run by a tool on the GPU shows no window, takes no focus, at no one's pace
    add_test(NAME quiet_godot_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/quiet_godot.py --self-test)
    # (Stage 448) tools/peers.py: a stage number claimed once, the lands said once at a worktree's make
    add_test(NAME peers_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/peers.py --self-test)
    # an entry's key by what it reached moves exactly when something it reached moved (tools/impact.py)
    add_test(NAME impact_keys COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/test_impact.py)
    # the API file godot-cpp generates its bindings from describes the installed binary
    add_test(NAME godot_api_matches_binary
        COMMAND Python3::Interpreter -I ${CMAKE_SOURCE_DIR}/tools/check_api.py
                ${CMAKE_SOURCE_DIR}/godot-api/extension_api.json
                ${CMAKE_SOURCE_DIR}/extern/godot-cpp/gdextension/extension_api-4-7.json)
    # (Stage 118) in the coverage tree, each entry by its launcher (its own profile and its own log of what it opened)
    if(CHEM_COVERAGE)
        enable_language(C)
        add_library(trace_reads SHARED tests/support/trace_reads.c)
        set_target_properties(trace_reads PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
        target_compile_options(trace_reads PRIVATE -fno-profile-instr-generate -fno-coverage-mapping)
        target_link_libraries(trace_reads PRIVATE ${CMAKE_DL_LIBS})  # (Stage 274: Linux's dlsym)
        # (the launcher is the executables' own, TEST_LAUNCHER, and an entry's name is in its environment)
        foreach(exe IN ITEMS chem_tests lab_tests chem_tool)
            set_property(TARGET ${exe} PROPERTY TEST_LAUNCHER ${CHEM_REPO_ROOT}/tools/cov_launcher.sh)
        endforeach()
        get_property(chem_every_test DIRECTORY PROPERTY TESTS)
        foreach(t IN LISTS chem_every_test)
            set_property(TEST ${t} APPEND PROPERTY ENVIRONMENT CHEM_CTEST_NAME=${t})
            # (Stage 772) an entry no launcher runs (a script that runs chem_tool: the golden records, the carry's; a command
            # that names it by its file) says its profile and its reads the same way; the launcher sets its own over these
            set_property(TEST ${t} APPEND PROPERTY ENVIRONMENT
                "LLVM_PROFILE_FILE=${CMAKE_BINARY_DIR}/Testing/impact/${t}/%p.profraw"
                "CHEM_TRACE_READS_FILE=${CMAKE_BINARY_DIR}/Testing/impact/${t}/reads.txt")
            if(NOT APPLE)
                set_property(TEST ${t} APPEND PROPERTY ENVIRONMENT "LD_PRELOAD=${CMAKE_BINARY_DIR}/libtrace_reads.so")
            endif()
        endforeach()
    endif()
endif()
