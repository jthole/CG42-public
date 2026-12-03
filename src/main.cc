#include <stdio.h>
#include <string.h>
#include <fxlibc/printf.h>
#include <gint/display.h>
#include <gint/gint.h>
#include <gint/keyboard.h>
#include <gint/clock.h>
#include <gint/rtc.h>
#include <gint/timer.h>

constexpr int cg50_exit = KEY_EXIT;
constexpr int cg50_shift = KEY_SHIFT;
constexpr int cg50_list = KEY_1;
constexpr int cg50_mat = KEY_2;
constexpr int cg50_catalog = KEY_4;
constexpr int cg50_format = KEY_5;
constexpr int cg50_up = KEY_UP;
constexpr int cg50_down = KEY_DOWN;

#include "core_main.h"
#include "core_globals.h"
#include "core_display.h"
#include "core_helpers.h"
#include "shell.h"
#include "setup.h"
#include "fraction.h"
#include "session.h"
#include "units.h"

int free42_key_for(int physical_key, bool shifted);
const char *free42_command_for(int physical_key, bool shifted);
bool direct_alpha_active();
bool is_basic_calculation_key(int physical_key);
bool is_number_entry_key(int physical_key);
bool toggle_label_alpha(int physical_key);
const char *free42_alpha_for(int physical_key, bool digits);
int cg42_native_menu_pages(int &page);
const unsigned char *cg42_softkey_glyph(unsigned char c, int &width);
int cg42_program_listing(char *text, int *lengths, int width, int rows);

#include "timer_menu.h"

namespace {

constexpr int glyph_scale = 3;
constexpr int row_height = 8 * glyph_scale;
constexpr int native_top = 82;
constexpr int display_left = 1;
constexpr int native_width = 131;
constexpr int native_height = 16;
constexpr int native_row_pixels = 8;
constexpr int native_stride = (native_width + 7) / 8;
constexpr int softkey_top = DHEIGHT - row_height;
constexpr int native_key_pitch = 22;
constexpr int native_key_width = 21;
constexpr int program_top = native_top - 2 * row_height;
constexpr int program_rows = 5;
constexpr int program_columns = 22;
constexpr int units_notice_top = 176;

unsigned char native_bitmap[native_height][native_stride];

int timeout_timer = -1;
volatile int timeout_expired = 0;
volatile int off_notice_expired = 0;
volatile int redraw_wakeup = 0;

int wake_for_timer(volatile int *expired)
{
    *expired = 1;
    redraw_wakeup = 1;
    return TIMER_STOP;
}

bool clear_timeout()
{
    if (timeout_timer < 0 && !timeout_expired)
        return false;
    if (timeout_timer >= 0 && !timeout_expired)
        timer_stop(timeout_timer);
    timeout_timer = -1;
    timeout_expired = 0;
    return true;
}

void cancel_timeout_for_key()
{
    if (clear_timeout())
        core_timeout3(false);
}

enum class ShellMenu {
    none, angle, functions, functions_more, functions_extra,
    time_calendar, time_hms, complex, complex_more, units
};

const char *const angle_modes[] = {"DEG", "RAD", "GRAD"};
const char *const function_menus[] = {"STAT", "PROB", "FLAGS", "BASE", "CONV", "MODES"};
const char *const more_menus[] = {"TIME", "PGM.FCN", "CUSTOM", "SOLVE", "INTEG", "ASSIGN"};
const char *const extra_menus[] = {"CPLX", "UNITS"};
const char *const complex_labels[] = {"COMPLEX", "RE", "IM", "\17REC", "\17POL", "ARG"};
const char *const complex_commands[] = {"COMPLEX", "RE", "IM", "→REC", "→POL", "ARG"};
const char *const complex_more[] = {"ABS", "CONJ", "RECT", "POLAR"};
static_assert(sizeof complex_labels == sizeof complex_commands, "Complex labels must match commands");
const char *const time_calendar[] = {"DATE", "DATE+", "DDAYS", "DOW", "TIME"};
const char *const time_hms[] = {"\17HR", "\17HMS", "HMS+", "HMS-"};
const char *const time_hms_commands[] = {"→HR", "→HMS", "HMS+", "HMS-"};
static_assert(sizeof time_hms == sizeof time_hms_commands, "HMS labels must match commands");
// Native SHIFT shortcuts initialize each Free42 menu, including app callbacks.
enum class LauncherChild { none, app, plain, prompt };

struct LauncherShortcut {
    int key;
    LauncherChild child;
};

constexpr LauncherShortcut function_shortcuts[] = {
    {KEY_DIV, LauncherChild::app}, {KEY_MUL, LauncherChild::plain},
    {KEY_6, LauncherChild::plain}, {KEY_4, LauncherChild::app},
    {KEY_5, LauncherChild::plain}, {KEY_CHS, LauncherChild::plain},
};
constexpr LauncherShortcut more_function_shortcuts[] = {
    {0, LauncherChild::none}, {KEY_3, LauncherChild::plain},
    {KEY_2, LauncherChild::plain}, {KEY_7, LauncherChild::app},
    {KEY_8, LauncherChild::app}, {KEY_1, LauncherChild::prompt},
};
static_assert(sizeof function_shortcuts / sizeof *function_shortcuts == sizeof function_menus / sizeof *function_menus,
              "Launcher shortcuts must match labels");
static_assert(sizeof more_function_shortcuts / sizeof *more_function_shortcuts == sizeof more_menus / sizeof *more_menus,
              "Launcher shortcuts must match labels");

bool launcher_child_open(LauncherChild child)
{
    switch (child) {
    case LauncherChild::app: return mode_appmenu != MENU_NONE;
    case LauncherChild::plain: return mode_plainmenu != MENU_NONE;
    case LauncherChild::prompt: return mode_command_entry;
    case LauncherChild::none: return false;
    }
    return false;
}

bool stack_exit_available()
{
    return !program_running() && !flags.f.prgm_mode && !mode_command_entry
        && input_length == 0 && !core_menu();
}

void press_native_shift(bool &enqueued, int &repeat)
{
    core_keydown(KEY_SHIFT, &enqueued, &repeat);
    if (!enqueued)
        core_keyup();
}

const char *editor_direction(int key)
{
    switch (key) {
    case KEY_LEFT: return "←";
    case KEY_RIGHT: return "→";
    case cg50_up: return "↑";
    case cg50_down: return "↓";
    default: return nullptr;
    }
}


struct MenuItems {
    const char *const *labels;
    int count;
};

template<int count>
constexpr MenuItems menu_items(const char *const (&labels)[count])
{
    return {labels, count};
}

struct ShellPage {
    ShellMenu menu;
    MenuItems items;
};

struct ShellPages {
    const ShellPage *pages;
    int count;
};

template<int count>
constexpr ShellPages shell_pages(const ShellPage (&pages)[count])
{
    return {pages, count};
}

constexpr ShellPage angle_pages[] = {
    {ShellMenu::angle, menu_items(angle_modes)},
};
constexpr ShellPage launcher_pages[] = {
    {ShellMenu::functions, menu_items(function_menus)},
    {ShellMenu::functions_more, menu_items(more_menus)},
    {ShellMenu::functions_extra, menu_items(extra_menus)},
};
constexpr ShellPage time_pages[] = {
    {ShellMenu::time_calendar, menu_items(time_calendar)},
    {ShellMenu::time_hms, menu_items(time_hms)},
};

constexpr ShellPage complex_pages[] = {
    {ShellMenu::complex, menu_items(complex_labels)},
    {ShellMenu::complex_more, menu_items(complex_more)},
};

ShellPages find_shell_pages(ShellMenu menu, int &page)
{
    constexpr ShellPages groups[] = {
        shell_pages(angle_pages), shell_pages(launcher_pages), shell_pages(time_pages),
        shell_pages(complex_pages),
    };
    for (const ShellPages &group : groups) {
        for (int i = 0; i < group.count; ++i) {
            if (group.pages[i].menu == menu) {
                page = i;
                return group;
            }
        }
    }
    page = 0;
    return {nullptr, 0};
}

bool time_menu_open(ShellMenu menu)
{
    return menu == ShellMenu::time_calendar || menu == ShellMenu::time_hms;
}

bool complex_menu_open(ShellMenu menu)
{
    return menu == ShellMenu::complex || menu == ShellMenu::complex_more;
}

bool native_pixel(int x, int y)
{
    return (native_bitmap[y][x / 8] & (1u << (x % 8))) != 0;
}

bool native_bitmap_has_softkeys()
{
    // Free42 draws a solid top border at pixel row 9 for each softkey,
    // with a one-pixel gutter. A message can temporarily replace the menu.
    for (int x = 0; x < native_width; ++x) {
        if (native_pixel(x, 9) != (x % native_key_pitch < native_key_width))
            return false;
    }
    return true;
}

void close_free42_menus()
{
    const int error = set_menu_return_err(MENULEVEL_APP, MENU_NONE, true);
    if (error != ERR_NONE)
        display_error(error);
}

void restore_stack_display()
{
    if (core_menu() || native_bitmap_has_softkeys()) {
        close_free42_menus();
        redisplay();
    }
}

void draw_native_rows(int first, int end, int top)
{
    for (int row = first; row < end; ++row) {
        for (int col = 0; col < native_width; ++col) {
            if (!native_pixel(col, row))
                continue;
            const int x = display_left + col * glyph_scale;
            const int y = top + (row - first) * glyph_scale;
            drect(x, y, x + glyph_scale - 1, y + glyph_scale - 1, C_BLACK);
        }
    }
}

int hp_small_text_width(const char *text)
{
    int width = 0;
    for (const char *ch = text; *ch; ++ch) {
        int glyph_width;
        cg42_softkey_glyph(*ch, glyph_width);
        width += glyph_width + 1;
    }
    return width > 0 ? width - 1 : 0;
}

void draw_hp_small_text(int x, int y, const char *text, int x_scale, int y_scale,
                        int color)
{
    for (const char *ch = text; *ch; ++ch) {
        int width;
        const unsigned char *glyph = cg42_softkey_glyph(*ch, width);
        for (int col = 0; col < width; ++col) {
            for (int row = 0; row < 8; ++row) {
                if (glyph[col] & (1u << row)) {
                    const int left = x + col * x_scale;
                    const int top = y + row * y_scale;
                    drect(left, top, left + x_scale - 1, top + y_scale - 1, color);
                }
            }
        }
        x += (width + 1) * x_scale;
    }
}

void draw_shell_menu(const char *const *labels, int count)
{
    constexpr int width = native_key_width * glyph_scale;
    constexpr int available = width - 2;
    for (int i = 0; i < count; ++i) {
        const int x = display_left + i * native_key_pitch * glyph_scale;
        drect(x, softkey_top + glyph_scale, x + width - 1, DHEIGHT - 1, C_BLACK);
        const int columns = hp_small_text_width(labels[i]);
        if (columns == 0 || columns > available)
            continue;
        const int fit = available / columns;
        const int scale = fit < glyph_scale ? fit : glyph_scale;
        const int start = x + (width - columns * scale) / 2;
        draw_hp_small_text(start, softkey_top, labels[i], scale, glyph_scale, C_WHITE);
    }
}

void draw_hp_row(int top, const char *text, int length)
{
    drect(0, top, DWIDTH - 1, top + row_height - 1, C_WHITE);
    for (int i = 0; i < length; ++i) {
        const unsigned char *glyph = get_char(text[i]);
        for (int col = 0; col < 5; ++col) {
            for (int row = 0; row < 8; ++row) {
                if (glyph[col] & (1u << row)) {
                    const int x = display_left + (6 * i + col) * glyph_scale;
                    const int y = top + row * glyph_scale;
                    drect(x, y, x + glyph_scale - 1, y + glyph_scale - 1, C_BLACK);
                }
            }
        }
    }
}

void draw_register(int top, char label, vartype *value)
{
    constexpr int capacity = 22;
    char text[capacity + 1] = {label, '\200'};
    int length = 2;
    if (value != nullptr) {
        const int available = capacity - length + 1;
        length += value->type == TYPE_LIST
            ? full_list_to_string(value, text + length, available)
            : vartype2string(value, text + length, available);
    }
    if (length > capacity) {
        length = capacity;
        text[length - 1] = 26;  // Free42 truncation indicator.
    }

    draw_hp_row(top, text, length);
}

void draw_program_listing()
{
    char text[program_rows * program_columns];
    int lengths[program_rows];
    const int count = cg42_program_listing(text, lengths, program_columns, program_rows);
    for (int row = 0; row < program_rows; ++row) {
        const int length = row < count ? lengths[row] : 0;
        draw_hp_row(program_top + row * row_height, text + row * program_columns,
                    length > program_columns ? program_columns : length);
    }
}

bool draw_unit_x(const char *unit)
{
    constexpr int capacity = 22;
    char text[capacity + 1];
    int length = 0;
    xlabel2buf(text, sizeof text, &length);
    length += vartype2string(stack[sp], text + length, sizeof text - length);
    const int suffix_length = strlen(unit);
    if (length + 1 + suffix_length > capacity)
        return false;

    text[length++] = '_';
    memcpy(text + length, unit, suffix_length);
    draw_hp_row(native_top + row_height, text, length + suffix_length);
    return true;
}

void update_display(bool shifted, ShellMenu shell_menu, const UnitsMenu &units,
                    bool alpha_digits, const char *notice, bool off_notice)
{
    static bool listing_was_visible = false;
    static bool units_notice_visible = false;
    if (units_notice_visible)
        drect(0, units_notice_top, DWIDTH - 1, softkey_top - 1, C_WHITE);
    units_notice_visible = false;
    const bool listing_visible = flags.f.prgm_mode && !program_running()
        && !mode_number_entry && !mode_command_entry && !mode_alpha_entry
        && !alpha_active() && !mode_clall && !flags.f.message && !flags.f.two_line_message
        && timeout_timer < 0 && !timeout_expired;
    if (listing_was_visible && !listing_visible)
        drect(0, program_top, DWIDTH - 1, program_top + program_rows * row_height - 1, C_WHITE);
    listing_was_visible = listing_visible;

    if (listing_visible) {
        draw_program_listing();
    } else if (flags.f.prgm_mode) {
        drect(0, native_top - 2 * row_height, DWIDTH - 1, native_top - 1, C_WHITE);
    } else {
        draw_register(native_top - 2 * row_height, 'T', sp >= 3 ? stack[sp - 3] : nullptr);
        draw_register(native_top - row_height, 'Z', sp >= 2 ? stack[sp - 2] : nullptr);
    }
    drect(0, 0, DWIDTH - 1, 16, C_WHITE);
    dtext(68, 2, C_BLACK, flags.f.grad ? "GRAD" : flags.f.rad ? "RAD" : "DEG");
    if (!listing_visible)
        drect(0, native_top, DWIDTH - 1, native_top + 2 * row_height - 1, C_WHITE);
    drect(0, softkey_top, DWIDTH - 1, DHEIGHT - 1, C_WHITE);

    const bool native_menu = core_menu() && native_bitmap_has_softkeys();
    if (native_menu && !flags.f.prgm_mode && !alpha_active()) {
        // Free42 uses its second row for softkeys and displays X on the first.
        // CG42 has a separate softkey area, so restore Y above the native row.
        draw_register(native_top, flags.f.big_stack ? '2' : '\201',
                      sp >= 1 ? stack[sp - 1] : nullptr);
        draw_native_rows(0, native_row_pixels, native_top + row_height);
    } else if (!listing_visible) {
        draw_native_rows(0, native_menu ? native_row_pixels : native_height, native_top);
    }
    int page = 0;
    int page_count = 0;
    const char *page_keys = "UP/DOWN";
    if (shell_menu == ShellMenu::units) {
        const char *items[6];
        const int count = units.labels(items);
        draw_shell_menu(items, count);
        page = units.page();
        page_count = units.page_count();
    } else if (shell_menu != ShellMenu::none) {
        const ShellPages group = find_shell_pages(shell_menu, page);
        const MenuItems items = group.pages[page].items;
        const int count = shell_menu == ShellMenu::functions_extra && flags.f.prgm_mode
            ? 1 : items.count;
        draw_shell_menu(items.labels, count);
        page_count = group.count;
    } else if (native_menu) {
        draw_native_rows(native_row_pixels, native_height, softkey_top);
        page_count = cg42_native_menu_pages(page);
        const int menu = get_front_menu();
        if (menu == MENU_MATRIX_EDIT1 || menu == MENU_MATRIX_EDIT2)
            page_keys = "SHIFT+UP/DOWN";
    }
    if (page_count > 1) {
        char label[32];
        snprintf(label, sizeof label, "%s  %d/%d", page_keys, page + 1, page_count);
        constexpr int scale = 2;
        draw_hp_small_text(DWIDTH - 8 - hp_small_text_width(label) * scale,
                           0, label, scale, scale, C_BLACK);
    }
    const char *unit_below = nullptr;
    if (shell_menu == ShellMenu::units) {
        const char *unit = units.unit();
        if (unit != nullptr && !draw_unit_x(unit))
            unit_below = unit;
    } else {
        char fraction[23];
        if (fraction_text(fraction))
            draw_hp_row(native_top + row_height, fraction, strlen(fraction));
        fraction_panel();
    }

    if (shifted)
        dtext(1, 2, C_BLACK, "SHIFT");
    if (direct_alpha_active())
        dtext(128, 2, C_BLACK, alpha_digits ? "ALPHA 123" : "ALPHA");
    drect(0, 201, DWIDTH - 1, softkey_top - 1, C_WHITE);
    if (notice != nullptr) {
        dtext(8, 201, C_BLACK, notice);
    } else if (unit_below != nullptr) {
        dtext(8, units_notice_top, C_BLACK, "X unit:");
        dtext(62, units_notice_top, C_BLACK, unit_below);
        units_notice_visible = true;
    }
    if (off_notice) {
        drect(0, 0, DWIDTH - 1, 16, C_WHITE);
        dtext(8, 2, C_BLACK, "OFF unavailable. Use the Casio menu.");
    }
    dupdate();
}

const char *load_notice(SessionLoad result)
{
    if (result == SessionLoad::recovered)
        return "Restored previous session";
    if (result == SessionLoad::unavailable)
        return "Saved session unavailable";
    return nullptr;
}

const char *save_failure_notice(SessionSave result)
{
    switch (result) {
    case SessionSave::saved: return nullptr;
    case SessionSave::open_failed: return "Save failed: cannot open staging file";
    case SessionSave::write_failed: return "Save failed: cannot write staging file";
    case SessionSave::verify_failed: return "Save failed: cannot verify staging file";
    case SessionSave::backup_failed: return "Save failed: cannot update backup";
    case SessionSave::install_failed: return "Save failed: cannot replace save";
    }
    return "Save failed";
}

} // namespace

int main()
{
    __printf_enable_fp();
    dclear(C_WHITE);
    const SessionLoad session = load_session();
    restore_stack_display();
    bool shifted = false;
    ShellMenu shell_menu = ShellMenu::none;
    UnitsMenu units;
    bool alpha_digits = false;
    int alpha_command = CMD_NONE;
    int off_notice_timer = -1;
    const auto redraw = [&](const char *notice = nullptr) {
        const int command = mode_command_entry ? incomplete_command : CMD_NONE;
        if (!direct_alpha_active() || alpha_command != command)
            alpha_digits = false;
        update_display(shifted, shell_menu, units, alpha_digits, notice,
                       off_notice_timer >= 0 && !off_notice_expired);
    };
    redraw(load_notice(session));

    int active_key = 0;
    key_event_t deferred_press{};
    bool enqueued = false;
    bool keep_running = false;
    bool save_and_exit_on_release = false;
    ShellMenu suspended_menu = ShellMenu::none;
    int previous_native_menu = MENU_NONE;
    const auto finish_menu_xeq = [&] {
        if (suspended_menu == ShellMenu::none || keep_running
                || program_running() || mode_command_entry || mode_clall)
            return;

        // Prompts and running programs own the display until they finish.
        // If execution opened a different native menu, leave it in front.
        if (get_front_menu() == previous_native_menu && !flags.f.prgm_mode)
            shell_menu = suspended_menu;
        suspended_menu = ShellMenu::none;
    };

    ShellMenu launcher_parent = ShellMenu::none;
    LauncherChild launcher_child = LauncherChild::none;
    const auto launcher_child_closed = [&] {
        return launcher_child != LauncherChild::none && !keep_running
            && !program_running() && !launcher_child_open(launcher_child);
    };
    const auto finish_launcher_child = [&](bool pressed_exit) {
        // Native submenus and prompts keep their own back behavior. Restore
        // the launcher only after EXIT has closed the launched layer.
        if (!launcher_child_closed())
            return;
        if (pressed_exit && shell_menu == ShellMenu::none && !mode_command_entry)
            shell_menu = launcher_parent;
        launcher_child = LauncherChild::none;
    };

    char alpha_before_entry[sizeof reg_alpha]{};
    int alpha_length_before_entry = 0;
    for (;;) {
        if (!mode_alpha_entry) {
            memcpy(alpha_before_entry, reg_alpha, sizeof reg_alpha);
            alpha_length_before_entry = reg_alpha_length;
        }
        redraw_wakeup = 0;
        if (off_notice_expired) {
            off_notice_expired = 0;
            off_notice_timer = -1;
            redraw();
        }
        key_event_t event = deferred_press;
        if (event.type == KEYEV_DOWN)
            deferred_press = {};
        else if (!timeout_expired && !off_notice_expired)
            event = keep_running ? pollevent() : waitevent(&redraw_wakeup);

        // Free42 only tracks one press. Commit the active key before
        // dispatching the next press, and ignore its later physical release.
        if (event.type == KEYEV_DOWN && active_key != 0) {
            if (save_and_exit_on_release)
                continue;
            deferred_press = event;
            event.type = KEYEV_UP;
            event.key = active_key;
        }
        if (event.type == KEYEV_NONE && timeout_expired) {
            clear_timeout();
            keep_running = core_timeout3(true) || keep_running;
            finish_menu_xeq();
            finish_launcher_child(false);
            redraw();
        } else if (event.type == KEYEV_NONE && keep_running) {
            bool queued;
            int repeat;
            keep_running = core_keydown(0, &queued, &repeat);
            if (!keep_running) {
                finish_menu_xeq();
                finish_launcher_child(false);
                redraw();
            }
        } else if (event.type == KEYEV_UP && event.key == active_key) {
            active_key = 0;
            if (save_and_exit_on_release) {
                save_and_exit_on_release = false;
                shifted = false;
                const SessionSave result = save_session();
                if (result != SessionSave::saved) {
                    redraw(save_failure_notice(result));
                    continue;
                }

                // Keep gint's menu handoff. If Casio resumes this add-in,
                // run the same loader used by a fresh launch.
                sleep_ms(32);
                clearevents();
                // Casio can display the submitted frame before CG42 redraws.
                dclear(C_WHITE);
                dupdate();
                timer_menu_trace trace{};
                cg42_timer_menu(&trace);
                shell_menu = ShellMenu::none;
                units = UnitsMenu{};
                const SessionLoad restored = load_session(true);
                restore_stack_display();
                clearevents();
                deferred_press = {};
                keep_running = false;
                enqueued = false;
                suspended_menu = ShellMenu::none;
                launcher_child = LauncherChild::none;
                alpha_digits = false;
                reset_fraction_ui();
                dclear(C_WHITE);
                redraw(load_notice(restored));
                continue;
            }
            const bool released_shift = event.key == cg50_shift;
            const ShellMenu menu_before_release = shell_menu;
            if (!released_shift && !enqueued)
                keep_running = core_keyup();
            finish_menu_xeq();
            finish_launcher_child(event.key == cg50_exit && !enqueued);
            // SHIFT already drew its annunciator on key-down.
            if (!released_shift || shell_menu != menu_before_release)
                redraw();
        } else if (event.type == KEYEV_DOWN) {
            if (shifted && event.key == cg50_exit) {
                shifted = false;
                active_key = event.key;
                enqueued = true;
                // Wait for programs and editors to reach a normal stopping point.
                if (keep_running || program_running() || mode_pause || mode_getkey
                        || input_length != 0 || flags.f.prgm_mode || matedit_mode >= 2) {
                    redraw();
                    continue;
                }
                cancel_timeout_for_key();
                const bool refresh_display = core_menu() || native_bitmap_has_softkeys()
                    || mode_command_entry || mode_alpha_entry;
                if (mode_number_entry) {
                    // Free42 cancels number entry when the last character is deleted.
                    cmdline_length = 1;
                    bool queued;
                    int repeat;
                    core_keydown(KEY_BSP, &queued, &repeat);
                    core_keyup();
                }
                if (mode_command_entry) {
                    pending_command = CMD_CANCELLED;
                    finish_command_entry(false);
                    pending_command = CMD_NONE;
                }
                if (mode_alpha_entry) {
                    memcpy(reg_alpha, alpha_before_entry, sizeof reg_alpha);
                    reg_alpha_length = alpha_length_before_entry;
                    mode_alpha_entry = false;
                }
                mode_clall = false;
                reset_fraction_ui();
                // Save a consistent main-screen state for both menu systems.
                close_free42_menus();
                shell_menu = ShellMenu::none;
                units = UnitsMenu{};
                suspended_menu = ShellMenu::none;
                launcher_child = LauncherChild::none;
                // Free42 also stores its display bitmap in the session.
                if (refresh_display)
                    redisplay();
                save_and_exit_on_release = true;
                continue;
            }
            if (event.key == cg50_shift) {
                active_key = cg50_shift;
                shifted = !shifted;
                redraw();
                continue;
            }
            if (shifted && event.key == KEY_ALPHA && direct_alpha_active()) {
                alpha_digits = !alpha_digits;
                alpha_command = mode_command_entry ? incomplete_command : CMD_NONE;
                shifted = false;
                enqueued = true;
                active_key = event.key;
                redraw();
                continue;
            }
            if (event.key == KEY_ACON && shifted) {
                shifted = false;
                if (off_notice_timer >= 0 && !off_notice_expired)
                    timer_stop(off_notice_timer);
                off_notice_expired = 0;
                off_notice_timer = timer_configure(TIMER_ANY, 1000000,
                    GINT_CALL(wake_for_timer, &off_notice_expired));
                if (off_notice_timer >= 0)
                    timer_start(off_notice_timer);
                redraw();
                continue;
            }
            if (shell_menu == ShellMenu::units) {
                const int slot = event.key - KEY_F1;
                const bool arrow = event.key == cg50_up || event.key == cg50_down;
                const bool softkey = slot >= 0 && slot < 6;
                if (event.key == cg50_exit || (!shifted && (arrow || softkey))) {
                    if (event.key == cg50_exit) {
                        if (!units.back())
                            shell_menu = ShellMenu::functions_extra;
                    } else if (arrow) {
                        units.turn_page(event.key == cg50_down ? 1 : -1);
                    } else {
                        cancel_timeout_for_key();
                        units.select(slot);
                    }
                    shifted = false;
                    active_key = event.key;
                    enqueued = true; // UNITS handles the entire press.
                    redraw();
                    continue;
                }
                if (!shifted && is_number_entry_key(event.key))
                    units.start_entry();
                else if (!shifted && mode_number_entry && (event.key == KEY_NEG || event.key == KEY_DEL))
                    units.clear_unit();
                else if (!softkey && !arrow) {
                    units = {};
                    shell_menu = ShellMenu::none;
                } else {
                    shifted = false;
                    redraw();
                    continue;
                }
            }
            if (shell_menu != ShellMenu::none && event.key == KEY_XOT && !shifted) {
                suspended_menu = shell_menu;
                previous_native_menu = get_front_menu();
                shell_menu = ShellMenu::none;
            }
            const char *mapped_command = free42_command_for(event.key, shifted);
            const bool basic_key = is_basic_calculation_key(event.key);
            const bool launcher_open = shell_menu == ShellMenu::functions
                || shell_menu == ShellMenu::functions_more || shell_menu == ShellMenu::functions_extra;
            const bool entry_key = is_number_entry_key(event.key)
                || (mode_number_entry && (event.key == KEY_NEG || event.key == KEY_DEL || event.key == KEY_EXE));
            const bool menu_calculation = !shifted && basic_key
                && (time_menu_open(shell_menu) || complex_menu_open(shell_menu)
                    || (launcher_open && !flags.f.prgm_mode && entry_key));
            const bool science_command = mapped_command != nullptr && (shifted || !basic_key);
            const bool arrow = event.key == cg50_up || event.key == cg50_down;
            const bool shifted_program_arrow = shifted && arrow && flags.f.prgm_mode
                && !program_running() && !mode_command_entry && !alpha_active();
            const bool stack_key = event.key == KEY_LEFTP || event.key == KEY_RIGHTP
                || event.key == KEY_COMMA;
            if (shell_menu != ShellMenu::none && shell_menu != ShellMenu::units
                    && !menu_calculation && !stack_key
                    && !science_command && !shifted_program_arrow) {
                int page;
                const ShellPages group = find_shell_pages(shell_menu, page);
                const MenuItems items = group.pages[page].items;
                const int slot = event.key - KEY_F1;
                bool defer_menu_redraw = false;
                enqueued = true; // Shell-only unless a core keydown is dispatched.
                if (event.key == cg50_exit) {
                    if (time_menu_open(shell_menu))
                        shell_menu = ShellMenu::functions_more;
                    else if (complex_menu_open(shell_menu))
                        shell_menu = ShellMenu::functions_extra;
                    else
                        shell_menu = ShellMenu::none;
                } else if (event.key == cg50_up || event.key == cg50_down) {
                    const int step = event.key == cg50_down ? 1 : -1;
                    shell_menu = group.pages[(page + step + group.count) % group.count].menu;
                } else if (slot >= 0 && slot < items.count) {
                    if (shell_menu == ShellMenu::functions_more && slot == 0) {
                        shell_menu = ShellMenu::time_calendar;
                    } else if (shell_menu == ShellMenu::functions_extra) {
                        if (slot == 0) {
                            shell_menu = ShellMenu::complex;
                        } else if (!flags.f.prgm_mode) {
                            if (core_menu() || get_base() != 10 || input_length != 0) {
                                display_error(ERR_RESTRICTED_OPERATION);
                                redisplay();
                            } else {
                                units = {};
                                shell_menu = ShellMenu::units;
                            }
                        }
                    } else {
                        cancel_timeout_for_key();
                        int repeat;
                        if (shell_menu == ShellMenu::functions || shell_menu == ShellMenu::functions_more) {
                            const LauncherShortcut shortcut = shell_menu == ShellMenu::functions
                                ? function_shortcuts[slot] : more_function_shortcuts[slot];
                            launcher_parent = shell_menu;
                            launcher_child = shortcut.child;
                            const bool opening_custom = shell_menu == ShellMenu::functions_more && slot == 2;
                            if (opening_custom && flags.f.prgm_mode) {
                                // Open the menu in the editor instead of inserting CUSTOM.
                                set_plainmenu(MENU_CUSTOM1, "CUSTOM", 6);
                            } else {
                                press_native_shift(enqueued, repeat);
                                keep_running = core_keydown(shortcut.key, &enqueued, &repeat);
                                // Free42 opens CUSTOM on key-up. Leave the launcher
                                // frame on screen until the new softkeys are ready.
                                defer_menu_redraw = opening_custom && !enqueued
                                    && pending_command == CMD_CUSTOM;
                            }
                            shell_menu = ShellMenu::none; // The native layer owns input until it closes.
                        } else {
                            const char *command = items.labels[slot];
                            if (shell_menu == ShellMenu::time_hms)
                                command = time_hms_commands[slot];
                            else if (shell_menu == ShellMenu::complex)
                                command = complex_commands[slot];
                            keep_running = core_keydown_command(command, 0, &enqueued, &repeat);
                        }
                    }
                } else if (!shifted) {
                    continue;
                }
                shifted = false;
                active_key = event.key;
                if (!defer_menu_redraw)
                    redraw();
                continue;
            }
            if (fraction_key(event.key, shifted) || toggle_label_alpha(event.key)) {
                active_key = event.key;
                enqueued = true; // The shell owns this press.
                shifted = false;
                redraw();
                continue;
            }
            if (shifted && event.key == KEY_MENU && !keep_running
                    && !program_running() && !flags.f.prgm_mode
                    && !mode_command_entry && !mode_alpha_entry && !core_menu()) {
                if (clear_timeout())
                    core_timeout3(true);
                shifted = false;
                const char *message = open_setup();
                dclear(C_WHITE);
                redraw(message);
                continue;
            }
            const bool open_angles = shifted && event.key == KEY_XOT;
            const bool open_functions = !shifted && event.key == KEY_MENU;
            if (((open_angles && !flags.f.prgm_mode)
                    || (open_functions && (!flags.f.prgm_mode || !mode_number_entry)))
                    && !mode_command_entry && !mode_clall && !keep_running
                    && !program_running() && !alpha_active()) {
                active_key = event.key;
                enqueued = true;
                shifted = false;
                shell_menu = open_angles ? ShellMenu::angle : ShellMenu::functions;
                redraw();
                continue;
            }

            const bool exiting = event.key == cg50_exit;
            if (exiting && stack_exit_available() && !keep_running
                    && !mode_clall && !mode_alpha_entry && matedit_mode < 2
                    && !fraction_entry_active())
                continue;

            const bool alpha = direct_alpha_active();
            const char *literal = alpha ? free42_alpha_for(event.key, alpha_digits) : nullptr;
            // Free42's shifted arrows browse the stopped program even with
            // a menu in front. Its paging indicator tells us when plain
            // arrows have a menu action worth preserving.
            const bool browse_program = arrow && flags.f.prgm_mode
                && !program_running() && !mode_command_entry && !alpha_active()
                && (shifted || (core_menu() && !mode_updown));
            const int menu = get_front_menu();
            const bool editing_array = (menu == MENU_MATRIX_EDIT1 || menu == MENU_MATRIX_EDIT2)
                && !mode_command_entry && !program_running() && !keep_running;
            const bool page_editor = editing_array && arrow && shifted;
            const bool shifted_menu_key = shifted && event.key >= KEY_F1 && event.key <= KEY_F6
                && ((menu >= MENU_CUSTOM1 && menu <= MENU_CUSTOM3)
                    || (menu == MENU_PGM_FCN1 && event.key == KEY_F6));
            const bool open_array_menu = shifted && !mode_command_entry && !mode_clall
                && !program_running() && !keep_running && !alpha_active();
            const bool open_list = open_array_menu && event.key == cg50_list;
            const bool open_matrix = open_array_menu && event.key == cg50_mat;
            const int logical_key = browse_program || page_editor
                ? (event.key == cg50_up ? KEY_UP : KEY_DOWN)
                : open_list ? KEY_ADD : open_matrix ? KEY_9
                : exiting ? KEY_EXIT
                : free42_key_for(event.key, shifted && !alpha && !shifted_menu_key);
            const char *command = editing_array && !shifted ? editor_direction(event.key) : nullptr;
            if (command == nullptr && !alpha)
                command = mapped_command;

            if (logical_key != 0 || command != nullptr || literal != nullptr) {
                cancel_timeout_for_key();
                // Use Free42's sticky-menu behavior for regular softkey selections.
                if (event.key >= KEY_F1 && event.key <= KEY_F6
                        && mode_plainmenu != MENU_NONE && mode_plainmenu == get_front_menu()
                        && mode_transientmenu == MENU_NONE && !mode_command_entry)
                    mode_plainmenu_sticky = true;
                active_key = event.key;
                int repeat;
                const bool native_alpha_toggle = event.key == KEY_ALPHA && !mode_command_entry;
                const bool direct_menu = open_list || open_matrix || (!alpha &&
                    ((shifted && (event.key == KEY_DEL || event.key == cg50_catalog
                                  || event.key == cg50_format))
                     || (!shifted && event.key == KEY_OPTN)));
                const int old_plain = mode_plainmenu;
                const int old_app = mode_appmenu;
                if (native_alpha_toggle || browse_program || direct_menu || shifted_menu_key
                        || (!alpha && shifted && event.key == KEY_VARS)) {
                    // These CG50 shortcuts are shifted keys in the Free42 core.
                    press_native_shift(enqueued, repeat);
                }
                if (literal != nullptr)
                    keep_running = core_keydown_command(literal, 2, &enqueued, &repeat);
                else if (command != nullptr)
                    keep_running = core_keydown_command(command, 0, &enqueued, &repeat);
                else
                    keep_running = core_keydown(logical_key, &enqueued, &repeat);
                // A direct shortcut can replace the launched menu or overlay it.
                // Only the latter still has a path back through the launcher.
                if (direct_menu && ((launcher_child == LauncherChild::plain && mode_plainmenu != old_plain)
                        || (launcher_child == LauncherChild::app && mode_appmenu != old_app)))
                    launcher_child = LauncherChild::none;
                if (open_list && get_front_menu() == MENU_CATALOG && !mode_command_entry) {
                    set_cat_section(CATSECT_EXT_STR);
                    set_cat_row(2); // The first page with list operations.
                    redisplay();
                }
            }
            shifted = false;
            // EXIT can close a native menu before Free42 repaints its bitmap
            // on key-up. Keep the old frame intact until the new layout is ready.
            const bool defer_exit_redraw = exiting && !enqueued
                && (menu != get_front_menu() || launcher_child_closed());
            if (!defer_exit_redraw)
                redraw();
        }
    }
}

void shell_blitter(const char *bits, int stride, int, int, int, int)
{
    // The callback supplies the full bitmap even for a partial update.
    for (int row = 0; row < native_height; ++row)
        memcpy(native_bitmap[row], bits + row * stride, native_stride);
}

// These callbacks provide only what the in-memory keypad build needs.
const char *shell_platform() { return "Casio fx-CG50"; }
void shell_beeper(int) {}
void shell_annunciators(int, int, int, int, int, int) {}
// Yield after each program instruction so the outer loop can poll for R/S.
bool shell_wants_cpu() { return true; }
void shell_delay(int duration) { sleep_ms(duration); }
void shell_request_timeout3(int delay)
{
    clear_timeout();
    // The interrupt only sets a flag. The event loop calls Free42.
    timeout_timer = timer_configure(TIMER_ANY, static_cast<uint64_t>(delay) * 1000,
                                    GINT_CALL(wake_for_timer, &timeout_expired));
    if (timeout_timer >= 0)
        timer_start(timeout_timer);
    else
        timeout_expired = 1; // Keep PSE from stalling if no timer is available.
}
uint8 shell_get_mem() { return 0; }
bool shell_low_battery() { return false; }
void shell_powerdown() {}
int8 shell_random_seed() { return 1; }
uint4 shell_milliseconds() { return 0; }
const char *shell_number_format() { return "."; }
int shell_date_format() { return 0; }
bool shell_clk24() { return true; }
void shell_print(const char *, int, const char *, int, int, int, int, int) {}
void shell_get_time_date(uint4 *time, uint4 *date, int *weekday)
{
    rtc_time_t now;
    rtc_get_time(&now);
    if (time != nullptr)
        *time = now.hours * 1000000u + now.minutes * 10000u
            + now.seconds * 100u + now.ticks * 100u / 128u;
    // gint returns the RTC month register as 1–12 despite the header comment.
    if (date != nullptr)
        *date = now.year * 10000u + now.month * 100u + now.month_day;
    if (weekday != nullptr)
        *weekday = now.week_day;
}
void shell_message(const char *message)
{
    dtext(8, 178, C_BLACK, message);
    dupdate();
}
void shell_log(const char *) {}
