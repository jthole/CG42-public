# Share Free42's runtime number-entry and operation completion paths with UNITS.
function(adapt_unary_core variable description original replacement)
    set(source "${${variable}}")
    string(FIND "${source}" "${original}" first)
    string(FIND "${source}" "${original}" last REVERSE)
    if(first EQUAL -1 OR NOT first EQUAL last)
        message(FATAL_ERROR "Free42 ${description} changed. Review the CG42 unary result bridge.")
    endif()
    string(REPLACE "${original}" "${replacement}" source "${source}")
    set(${variable} "${source}" PARENT_SCOPE)
endfunction()

set(keydown_core "${FREE42_COMMON}/core_keydown.cc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${keydown_core}")
file(READ "${keydown_core}" keydown_source)

# The program editor still stores number literals in its existing key path.
set(trace_flag "(flags.f.trace_print || flags.f.normal_print)")
set(entry_exit [=[        /* Leaving number entry mode */
        mode_number_entry = false;
        if (flags.f.prgm_mode) {]=])
adapt_unary_core(keydown_source "number-entry finalization" "${entry_exit}"
    [=[        /* Leaving number entry mode */
        if (flags.f.prgm_mode) {
            mode_number_entry = false;]=])
adapt_unary_core(keydown_source "runtime number-entry trace"
    "        } else if (${trace_flag}\n                && flags.f.printer_exists)\n            deferred_print = 1;\n        if (flags.f.big_stack"
    "        } else {\n            cg42_finish_number_entry();\n        }\n        if (flags.f.big_stack")
adapt_unary_core(keydown_source "keyboard entry handler" "static void keydown2(int shift, int key) {"
    "void cg42_finish_number_entry() {\n    mode_number_entry = false;\n    if (${trace_flag} && flags.f.printer_exists)\n        deferred_print = 1;\n}\n\nstatic void keydown2(int shift, int key) {")

file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/core_keydown.cc"
    CONTENT "// Modified by CG42 on 2026-03-22 to share runtime number-entry finalization with the shell.\n${keydown_source}" @ONLY)

set(completion [=[    if (quitting)
        return false;

    if (error == ERR_INTERRUPTIBLE) {
        set_annunciators(-1, -1, -1, 1, -1, -1);
        pending_command = CMD_NONE;
        return true;
    }

    handle_error(error);
    pending_command = CMD_NONE;
    if (!mode_getkey && !mode_pause)
        redisplay();
    return (mode_running && !mode_getkey && !mode_pause) || keybuf_head != keybuf_tail;]=])
adapt_unary_core(state_source "operation completion" "${completion}"
    "    return finish_keyup(error);")
set(bridge [=[
void cg42_finish_number_entry();

bool cg42_replace_real_x(phloat result, int error) {
    if (!initialized || quitting || mode_running || mode_pause || mode_getkey
            || mode_interruptible != NULL || keybuf_head != keybuf_tail
            || (pending_command != CMD_NONE && pending_command != CMD_CANCELLED)
            || flags.f.prgm_mode || mode_command_entry || mode_alpha_entry
            || input_length != 0 || core_menu())
        return false;

    no_keystrokes_yet = false;
    flags.f.prev_progmenu = false;
    flags.f.shift_state = false;
    flags.f.message = 0;
    flags.f.two_line_message = 0;
    mode_varmenu = false;
    if (mode_number_entry)
        cg42_finish_number_entry();
    if (deferred_print)
        print_command(CMD_NULL, NULL);

    mode_disable_stack_lift = false;
    if (error == ERR_NONE) {
        vartype *replacement = new_real(result);
        if (replacement == NULL)
            error = ERR_INSUFFICIENT_MEMORY;
        else
            unary_result(replacement);
    }
    finish_keyup(error);
    return error == ERR_NONE;
}
]=])
adapt_unary_core(state_source "key-release handler" "bool core_keyup() {"
    "static bool finish_keyup(int error) {\n${completion}\n}\n${bridge}\nbool core_keyup() {")
