# Generate dated, marked copies. Keep the upstream source checkout pristine.
function(generate_xroot_file relative anchor replacement)
    set(upstream "${FREE42_COMMON}/${relative}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${upstream}")
    file(READ "${upstream}" source)
    string(FIND "${source}" "${anchor}" match)
    if(match EQUAL -1)
        message(FATAL_ERROR "Free42 ${relative} changed. Review the CG50 XROOT integration.")
    endif()
    string(REPLACE "${anchor}" "${replacement}" source "${source}")
    if(relative STREQUAL "core_tables.cc")
        string(REPLACE "const command_spec cmd_array[] ="
            "int cg50_xroot(arg_struct *);\nint cg50_cbrt(arg_struct *);\nint cg50_imaginary_unit(arg_struct *);\n\nconst command_spec cmd_array[] =" source "${source}")
    endif()
    file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${relative}"
        CONTENT "// Modified by the Free42 CG50 port on 2026-11-27 to add XROOT, CBRT, and the imaginary unit.\n${source}" @ONLY)
endfunction()

generate_xroot_file(core_tables.h "#define CMD_SENTINEL    537"
    "#define CMD_SENTINEL    540")

# These interactive commands reserve no program opcodes.
set(height_row [=[    { /* HEIGHT */      docmd_height,      "HEIGHT",              0x00, 0x00, 0xa2, 0x73,  6, ARG_NONE,   0, 0, NA_T },]=])
set(xroot_row [=[    { /* CG50 XROOT */  cg50_xroot,        "XROOT",               FLAG_NO_PRGM | FLAG_ILLEGAL, 0, 0, 0, 5, ARG_NONE, 2, 0, 0x01 },]=])
set(cbrt_row [=[    { /* CG50 CBRT */   cg50_cbrt,         "CBRT",                FLAG_NO_PRGM | FLAG_ILLEGAL, 0, 0, 0, 4, ARG_NONE, 1, 0, 0x01 },]=])
set(imaginary_row [=[    { /* CG50 i */      cg50_imaginary_unit, "I",              FLAG_NO_PRGM | FLAG_ILLEGAL, 0, 0, 0, 1, ARG_NONE, 0, 0, NA_T },]=])
set(table_end "${height_row}
}")
set(table_with_root "${height_row}
${xroot_row}
${cbrt_row}
${imaginary_row}
}")
generate_xroot_file(core_tables.cc "${table_end}" "${table_with_root}")
