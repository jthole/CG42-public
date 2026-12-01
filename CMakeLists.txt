cmake_minimum_required(VERSION 3.18)
project(CG42 VERSION 0.3.6 LANGUAGES C CXX)

if(NOT FXSDK_PLATFORM_LONG STREQUAL "fxCG50")
    message(FATAL_ERROR "Use fxsdk build-cg to build the Casio fx-CG50 add-in.")
endif()

include(GenerateG3A)
find_package(Gint REQUIRED)

set(CG42_GINT_LIBRARY "" CACHE FILEPATH "Optional ABI-compatible gint library for fx-CG50")
if(CG42_GINT_LIBRARY)
    if(NOT IS_ABSOLUTE "${CG42_GINT_LIBRARY}" OR NOT EXISTS "${CG42_GINT_LIBRARY}")
        message(FATAL_ERROR "CG42_GINT_LIBRARY must be the absolute path to a local gint archive.")
    endif()
    set_property(TARGET Gint::Gint PROPERTY IMPORTED_LOCATION "${CG42_GINT_LIBRARY}")
endif()

set(FREE42_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../free42-org/free42" CACHE PATH
    "Path to the Free42 source tree")
set(FREE42_COMMON "${FREE42_SOURCE_DIR}/common")
set(CONVERSION_DIR "${CMAKE_CURRENT_BINARY_DIR}/intel-conv")
file(MAKE_DIRECTORY "${CONVERSION_DIR}")
set(CONVERSION_ARCHIVE "${FREE42_SOURCE_DIR}/decimal/intel-conv.tgz")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CONVERSION_ARCHIVE}")
file(ARCHIVE_EXTRACT INPUT "${CONVERSION_ARCHIVE}" DESTINATION "${CONVERSION_DIR}")

set(FREE42_CORE_SOURCES
    core_commands1.cc core_commands3.cc
    core_commands4.cc core_commands5.cc core_commands6.cc core_commands7.cc
    core_helpers.cc
    core_linalg1.cc core_linalg2.cc core_math1.cc core_math2.cc
    core_sto_rcl.cc core_variables.cc shell_spool.cc)
list(TRANSFORM FREE42_CORE_SOURCES PREPEND "${FREE42_COMMON}/")

# fxlibc misformats %.*e. FP_BINARY uses 17 mantissa digits, so spell
# out the two precisions in a build-local copy of Free42's formatter.
set(PHLOAT_SOURCE "${FREE42_COMMON}/core_phloat.cc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${PHLOAT_SOURCE}")
file(READ "${PHLOAT_SOURCE}" phloat)
foreach(offset RANGE 1 2)
    set(old "\"%.*e\", MAX_MANT_DIGITS - ${offset}, d")
    string(FIND "${phloat}" "${old}" match)
    if(match EQUAL -1)
        message(FATAL_ERROR "Free42 formatter changed. Review the fxlibc workaround.")
    endif()
    math(EXPR precision "17 - ${offset}")
    string(REPLACE "${old}" "\"%.${precision}e\", d" phloat "${phloat}")
endforeach()
# fxlibc's decimal scanner can round exact integers to adjacent doubles.
# Free42 already supplies a correctly rounded decimal128-to-double converter.
set(keyboard_scan [=[    char decstr[35];
    int pos = 0;
    if (mant_sign)
        decstr[pos++] = '-';
    for (i = 0; i < MAX_MANT_DIGITS; i++) {
        decstr[pos++] = mantissa[i] + '0';
        if (i == 0)
            decstr[pos++] = '.';
    }
    snprintf(decstr + pos, 35 - pos, "e%d", exp);
    sscanf(decstr, "%le", &res);]=])
set(keyboard_conversion [=[    // The normalized mantissa starts with a nonzero digit.
    if (exp > 308)
        return mant_sign ? 2 : 1;
    if (exp < -324)
        return mant_sign ? 4 : 3;

    unsigned long long coefficient = 0;
    for (i = 0; i < MAX_MANT_DIGITS; i++)
        coefficient = coefficient * 10 + mantissa[i];

    // BID decimal128 on SH: sign and biased exponent in the high word.
    // The 17-digit coefficient fits entirely in the low word.
    const unsigned long long biased_exp = 6176 + exp - (MAX_MANT_DIGITS - 1);
    alignas(16) unsigned long long bid[2] = {
        (static_cast<unsigned long long>(mant_sign) << 63) | (biased_exp << 49),
        coefficient
    };
    bid128_to_binary64(&res, bid);]=])
string(FIND "${phloat}" "${keyboard_scan}" match)
if(match EQUAL -1)
    message(FATAL_ERROR "Free42 binary number parser changed. Review the CG42 conversion.")
endif()
string(REPLACE "${keyboard_scan}" "${keyboard_conversion}" phloat "${phloat}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/core_phloat.cc"
    CONTENT "// Modified by the Free42 CG50 port on 2026-11-27 for fxlibc formatting.\n// Modified by CG42 on 2026-11-29 for exact binary keyboard number conversion.\n${phloat}" @ONLY)

include(XRoot.cmake)
include(MenuLayout.cmake)
include(State.cmake)
include(ProgramDisplay.cmake)

# Keep the RAW OFF opcode and the suspicious-OFF guard. Treat an allowed OFF
# as a program stop so the core stays responsive while the add-in is open.
set(OFF_COMMAND_SOURCE "${FREE42_COMMON}/core_commands2.cc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${OFF_COMMAND_SOURCE}")
file(READ "${OFF_COMMAND_SOURCE}" off_commands)
adapt_unary_core(off_commands "OFF command" [=[    set_running(false);
    quitting = true;
    shell_powerdown();
    return ERR_NONE;
}

int docmd_key1g]=] [=[    return ERR_STOP;
}

int docmd_key1g]=])
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/core_commands2.cc"
    CONTENT "// Modified by CG42 on 2026-12-01 to stop programs on OFF without powering down.
${off_commands}" @ONLY)

add_executable(cg42 src/main.cc src/keymap.cc src/xroot.cc src/fraction.cc src/session.cc
    src/clock_setup.cc src/setup.cc src/program_transfer.cc src/units.cc
    "${CMAKE_CURRENT_BINARY_DIR}/core_globals.cc"
    "${CMAKE_CURRENT_BINARY_DIR}/core_main.cc"
    "${CMAKE_CURRENT_BINARY_DIR}/core_keydown.cc"
    "${CMAKE_CURRENT_BINARY_DIR}/core_display.cc"
    "${CMAKE_CURRENT_BINARY_DIR}/core_tables.cc"
    "${CMAKE_CURRENT_BINARY_DIR}/core_phloat.cc"
    "${CMAKE_CURRENT_BINARY_DIR}/core_commands2.cc"
    ${FREE42_CORE_SOURCES} "${CONVERSION_DIR}/intel-conv.cc")
target_include_directories(cg42 PRIVATE "${FREE42_COMMON}" "${CONVERSION_DIR}")
# Use fxlibc C headers directly in the freestanding C++ build.
target_compile_definitions(cg42 PRIVATE FP_BINARY BID_BIG_ENDIAN=1 _GLIBCXX_INCLUDE_NEXT_C_HEADERS)
set_target_properties(cg42 PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
target_compile_options(cg42 PRIVATE -include "${CMAKE_CURRENT_BINARY_DIR}/core_tables.h" -Os -fno-exceptions -fno-rtti)
target_link_libraries(cg42 PRIVATE Gint::Gint m)
option(CG42_TEST_BUILD "Package a side-by-side candidate with separate session files" OFF)
if(CG42_TEST_BUILD)
    target_compile_definitions(cg42 PRIVATE CG42_SESSION_BASENAME="CG42NS")
    set(addin_file "work/diags/no-suspend-light/CG42NS.g3a")
    set(addin_name "CG42 NS")
    set(addin_version "00.03.0701")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/work/diags/no-suspend-light")
else()
    set(addin_file "CG42.g3a")
    set(addin_name "CG42")
    set(addin_version "00.03.0006")
endif()
generate_g3a(TARGET cg42 OUTPUT "${addin_file}" NAME "${addin_name}"
    VERSION "${addin_version}" ICONS assets/icon-unselected.png assets/icon-selected.png)
