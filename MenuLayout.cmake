# Keep native menu IDs and the source export unchanged.
set(menu_core "${FREE42_COMMON}/core_globals.cc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${menu_core}")
file(READ "${menu_core}" menu_source)

function(adapt_menu description original replacement)
    string(FIND "${menu_source}" "${original}" match)
    if(match EQUAL -1)
        message(FATAL_ERROR "Free42 ${description} changed. Review the CG42 menu layout.")
    endif()
    string(REPLACE "${original}" "${replacement}" updated "${menu_source}")
    set(menu_source "${updated}" PARENT_SCOPE)
endfunction()

set(stat_slot [=[    { /* MENU_STAT2 */ MENU_NONE, MENU_STAT1, MENU_STAT1,
                      { { 0x2000 + CMD_ALLSIGMA,   0, "" },
                        { 0x2000 + CMD_LINSIGMA,   0, "" },
                        { 0x1000 + CMD_NULL,       0, "" },]=])
string(REPLACE "CMD_NULL" "CMD_CLSIGMA" stat_clsigma "${stat_slot}")
adapt_menu("STAT page two" "${stat_slot}" "${stat_clsigma}")

# Put the period in PUNC. Move the quote to MISC's spare space slot,
# since the CG50 decimal key already types a space in ALPHA.
adapt_menu("ALPHA punctuation" [=[                        { MENU_NONE, 1, "\"" } } },
    { /* MENU_ALPHA_PUNC2 */]=]
    [=[                        { MENU_NONE, 1, "."  } } },
    { /* MENU_ALPHA_PUNC2 */]=])
adapt_menu("ALPHA miscellaneous symbols" [=[                        { MENU_NONE, 1, " "   } } },
    { /* MENU_ALPHA_MISC2 */]=]
    [=[                        { MENU_NONE, 1, "\""  } } },
    { /* MENU_ALPHA_MISC2 */]=])

file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/core_globals.cc"
    CONTENT "// Modified by CG42 on 2026-11-29 for STAT CLΣ and the ALPHA symbol layout.\n${menu_source}" @ONLY)
