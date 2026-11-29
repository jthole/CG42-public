# Add a bounded, read-only listing API beside Free42's private formatter.
set(display_core "${FREE42_COMMON}/core_display.cc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${display_core}")
file(READ "${display_core}" display_source)

set(program_listing [=[
int cg42_program_listing(char *text, int *lengths, int width, int rows) {
    const int4 selected = pc2line(pc);
    int4 cursor = pc;
    int4 last = selected;
    prgm_struct &program = prgms[current_prgm];

    // Look ahead only far enough to decide whether to shift the window
    // upward near END. Line zero is the program-size header.
    const int before = rows / 2;
    const int after = rows - before - 1;
    for (int i = 0; i < after; ++i) {
        if (cursor < 0)
            cursor = 0;
        else if (program.is_end(cursor))
            break;
        else
            cursor += get_command_length(current_prgm, cursor);
        ++last;
    }
    int4 line = last - (rows - 1);
    if (line < 0)
        line = 0;
    cursor = line2pc(line);

    for (int row = 0; row < rows; ++row, ++line) {
        int command = CMD_NONE;
        arg_struct arg;
        const char *orig_number = NULL;
        if (line == 0)
            cursor = 0;
        else
            get_next_command(&cursor, &command, &arg, 0, &orig_number);

        lengths[row] = prgmline2buf(text + row * width, width, line,
                                  line == selected ? 2 : 0,
                                  command, &arg, orig_number);
        if (command == CMD_END)
            return row + 1;
    }
    return rows;
}
]=])

# Reuse Free42's catalog row counts and menu links for the annunciator.
set(menu_pages [=[
int cg42_native_menu_pages(int &page) {
    const int menu = get_front_menu();
    page = 0;
    if (menu == MENU_NONE)
        return 0;
    if (menu == MENU_CATALOG) {
        switch (get_cat_section()) {
        case CATSECT_TOP: return 3;
        case CATSECT_EXT_1: page = 1; return 3;
        case CATSECT_EXT_2: page = 2; return 3;
        default: {
            const int index = get_cat_index();
            if (index < 0)
                return 0;
            page = catalogmenu_row[index];
            return catalogmenu_rows[index];
        }
        }
    }
    if (menu == MENU_VARMENU) {
        page = varmenu_row;
        return varmenu_rows;
    }

    // Local-label mode uses two CUSTOM pages instead of the full ring.
    if (flags.f.local_label && (menu == MENU_CUSTOM1 || menu == MENU_CUSTOM2)) {
        page = menu == MENU_CUSTOM2;
        return 2;
    }

    // The first page of a native ring is its lowest menu ID.
    int first = menu;
    int count = 1;
    for (int m = menus[menu].next; m != menu; m = menus[m].next) {
        // A finite chain or a cycle that omits this menu has no page ring.
        if (m == MENU_NONE || count > MENU_INTEG_PARAMS)
            return 1;
        if (m < first)
            first = m;
        ++count;
    }
    for (int m = first; m != menu; m = menus[m].next)
        ++page;
    return count;
}
]=])

# Read-only access to the same compact glyphs used by Free42's draw_key().
set(softkey_font [=[
const unsigned char *cg42_softkey_glyph(unsigned char c, int &width) {
    if (undefined_char(c) || c == 138)
        c &= 127;
    if (mode_menu_caps && c >= 'a' && c <= 'z')
        c -= 32;
    const int glyph = smallchars_map[c];
    const int offset = smallchars_offset[glyph];
    width = smallchars_offset[glyph + 1] - offset;
    return smallchars + offset;
}
]=])

file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/core_display.cc"
    CONTENT "// Modified by CG42 on 2026-11-28 to expose program listing rows.\n${display_source}\n${program_listing}\n// Modified by CG42 on 2026-11-29 to expose menu paging and compact glyphs.\n${menu_pages}\n${softkey_font}" @ONLY)
