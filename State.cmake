# Expose stream-based state I/O while retaining Free42's initialization,
# validation, and serialization. CG42 owns the storage transaction.
set(state_core "${FREE42_COMMON}/core_main.cc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${state_core}")
file(READ "${state_core}" state_source)

function(adapt_state_core old new)
    string(FIND "${state_source}" "${old}" match)
    if(match EQUAL -1)
        message(FATAL_ERROR "Free42 state API changed. Review the CG42 storage integration.")
    endif()
    string(REPLACE "${old}" "${new}" updated "${state_source}")
    set(state_source "${updated}" PARENT_SCOPE)
endfunction()

function(adapt_state_section first next replacement)
    string(FIND "${state_source}" "${first}" start)
    string(FIND "${state_source}" "${next}" end)
    if(start EQUAL -1 OR end LESS_EQUAL start)
        message(FATAL_ERROR "Free42 state API changed. Review the CG42 storage integration.")
    endif()
    math(EXPR length "${end} - ${start}")
    string(SUBSTRING "${state_source}" "${start}" "${length}" section)
    adapt_state_core("${section}" "${replacement}")
    set(state_source "${state_source}" PARENT_SCOPE)
endfunction()

adapt_state_section("void core_init(" "    bool clear, too_new = false;" [=[bool cg42_core_init(FILE *stream) {
    phloat_init();
    gfile = stream;
    const bool read_saved_state = stream != NULL;

]=])
adapt_state_core("if (!read_saved_state || !load_state(&clear, &too_new)) {"
    "const bool loaded = read_saved_state && load_state(&clear, &too_new);\n    if (!loaded) {")
adapt_state_section("    if (gfile != NULL)\n        fclose(gfile);" "    initialized = true;" "    gfile = NULL;\n\n")
adapt_state_core("                       flags.f.rad || flags.f.grad);\n}\n\nvoid core_save_state"
    "                       flags.f.rad || flags.f.grad);\n    return loaded;\n}\n\nvoid core_save_state")
adapt_state_section("void core_save_state(" "void core_cleanup()" [=[bool cg42_core_save(FILE *stream) {
    if (mode_interruptible != NULL)
        stop_interruptible();
    set_running(false);

    gfile = stream;
    bool success;
    save_state(&success);
    gfile = NULL;
    return success;
}

]=])

include("${CMAKE_CURRENT_LIST_DIR}/RawProgram.cmake")

# Session restore and RAW import decode integer literals through this path.
# Parse plain integers without fxlibc's floating-point scaling.
adapt_state_core([=[    sscanf(buf, "%le", res);
#endif
    if (p_isinf(*res) != 0)]=]
                 [=[    char *end;
    errno = 0;
    const long long integer = strtoll(buf, &end, 10);
    if (end != buf && *end == '\0' && errno != ERANGE)
        *res = static_cast<double>(integer);
    else
        sscanf(buf, "%le", res);
#endif
    if (p_isinf(*res) != 0)]=])

include("${CMAKE_CURRENT_LIST_DIR}/UnaryResult.cmake")

file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/core_main.cc"
    CONTENT "// Modified by CG42 on 2026-11-28 to integrate staged state storage and checked RAW import.\n// Modified by CG42 on 2026-11-29 for exact integer program literals.\n// Modified by CG42 on 2026-03-22 to share unary result completion with the shell.\n${state_source}" @ONLY)
