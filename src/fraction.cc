#include <stdio.h>
#include <gint/display.h>
#include <gint/keycodes.h>

constexpr int cg50_exit = KEY_EXIT;
constexpr int cg50_0 = KEY_0;
constexpr int cg50_1 = KEY_1;
constexpr int cg50_3 = KEY_3;
constexpr int cg50_4 = KEY_4;
constexpr int cg50_6 = KEY_6;
constexpr int cg50_7 = KEY_7;
constexpr int cg50_9 = KEY_9;

#include "fraction.h"
#include "core_main.h"
#include "core_display.h"
#include "core_globals.h"
#include "core_helpers.h"
#include "core_variables.h"

namespace {

// The gint matrix codes in each run of digits are contiguous.
int digit_for(int key)
{
    if (key >= cg50_7 && key <= cg50_9)
        return 7 + key - cg50_7;
    if (key >= cg50_4 && key <= cg50_6)
        return 4 + key - cg50_4;
    if (key >= cg50_1 && key <= cg50_3)
        return 1 + key - cg50_1;
    return key == cg50_0 ? 0 : -1;
}

constexpr int maximum_denominator = 9999;
constexpr int maximum_entry = 999999;
constexpr double maximum_display_magnitude = 1000000.0;

struct Field {
    int value;
    int digits;
};

struct FractionEntry {
    Field fields[3];
    int first; // Whole part is index 0, numerator 1, denominator 2.
    int selected;
    bool active;
    bool negative;
    const char *error;
};

enum class FractionView { decimal, mixed, improper };

FractionEntry entry{};
FractionView view = FractionView::decimal;
double viewed_value;
bool viewed_during_entry;

bool normal_decimal_context()
{
    return !program_running() && !flags.f.prgm_mode && !mode_command_entry
        && !mode_alpha_entry && !core_menu() && get_base() == 10;
}

bool real_x(double &value)
{
    if (sp < 0 || stack[sp]->type != TYPE_REAL)
        return false;
    value = reinterpret_cast<const vartype_real *>(stack[sp])->x;
    return isfinite(value);
}

void start_entry(bool mixed)
{
    entry = {};
    entry.first = mixed ? 0 : 1;
    entry.selected = entry.first;
    entry.active = true;

    // Continue an in-progress integer as the first field, if it fits.
    // The live core entry stays intact until EXE.
    double value;
    if (mode_number_entry && real_x(value) && fabs(value) <= maximum_entry
            && trunc(value) == value) {
        const int magnitude = static_cast<int>(fabs(value));
        int digits = 1;
        for (int rest = magnitude; rest >= 10; rest /= 10)
            ++digits;
        entry.fields[entry.first] = {magnitude, digits};
        entry.negative = signbit(value);
        ++entry.selected;
    }
}

void confirm_entry()
{
    if (entry.fields[2].value == 0) {
        entry.error = "Enter a nonzero denominator";
        entry.selected = 2;
        return;
    }
    if (entry.fields[1].digits == 0) {
        entry.error = "Enter a numerator";
        entry.selected = 1;
        return;
    }

    const int denominator = entry.fields[2].value;
    const double numerator = static_cast<double>(entry.fields[0].value) * denominator
        + entry.fields[1].value;
    const double value = numerator / denominator;
    vartype *result = new_real(entry.negative ? -value : value);
    if (result == nullptr) {
        entry.error = "Insufficient memory";
        return;
    }

    if (mode_number_entry && sp >= 0) {
        // The first typed digit has already applied stack lift.
        free_vartype(stack[sp]);
        stack[sp] = result;
    } else if (recall_result(result) != ERR_NONE) {
        entry.error = "Insufficient memory";
        return;
    }

    mode_number_entry = false;
    mode_varmenu = false;
    flags.f.stack_lift_disable = 0;
    flags.f.numeric_data_input = 1;
    flags.f.message = 0;
    flags.f.two_line_message = 0;
    entry.active = false;
    view = FractionView::decimal;
    redisplay();
}

void edit_entry(int key)
{
    const int digit = digit_for(key);
    Field &field = entry.fields[entry.selected];
    entry.error = nullptr;

    if (digit >= 0) {
        const int limit = entry.selected == 2 ? 4 : 6;
        if (field.digits < limit) {
            field.value = 10 * field.value + digit;
            ++field.digits;
        }
        return;
    }

    switch (key) {
    case KEY_LEFT:
        if (entry.selected > entry.first)
            --entry.selected;
        break;
    case KEY_RIGHT:
        if (entry.selected < 2)
            ++entry.selected;
        break;
    case KEY_DEL:
        if (field.digits > 0) {
            field.value /= 10;
            --field.digits;
        }
        break;
    case KEY_NEG: entry.negative = !entry.negative; break;
    case KEY_EXE: confirm_entry(); break;
    case cg50_exit: entry.active = false; break;
    }
}

struct Ratio {
    unsigned long long numerator;
    unsigned long long denominator;
};

double quotient(Ratio ratio)
{
    return static_cast<double>(ratio.numerator) / ratio.denominator;
}

// Compute convergents of the continued fraction. If the next one exceeds
// the bound, compare the previous convergent with the last one that fits
// along that step.
Ratio bounded_ratio(double value)
{
    Ratio previous{0, 1};
    Ratio current{1, 0};
    double remainder = value;

    for (;;) {
        const double term = floor(remainder);
        if (current.denominator != 0) {
            const auto limit = (maximum_denominator - previous.denominator)
                / current.denominator;
            if (term > static_cast<double>(limit)) {
                const Ratio edge{
                    previous.numerator + limit * current.numerator,
                    previous.denominator + limit * current.denominator
                };
                return fabs(quotient(edge) - value) < fabs(quotient(current) - value)
                    ? edge : current;
            }
        }
        const auto integral = static_cast<unsigned long long>(term);
        const Ratio next{
            previous.numerator + integral * current.numerator,
            previous.denominator + integral * current.denominator
        };
        if (remainder == term || quotient(next) == value)
            return next;
        previous = current;
        current = next;
        remainder = 1.0 / (remainder - term);
    }
}

} // namespace

void reset_fraction_ui()
{
    entry = {};
    view = FractionView::decimal;
}

bool fraction_entry_active()
{
    return entry.active;
}

bool fraction_key(int key, bool shifted)
{
    if (entry.active) {
        edit_entry(key);
        return true;
    }
    if ((key != KEY_FRAC && key != KEY_FD) || !normal_decimal_context())
        return false;

    if (key == KEY_FRAC) {
        start_entry(shifted);
    } else if (!shifted && view != FractionView::decimal) {
        view = FractionView::decimal;
    } else if (real_x(viewed_value)) {
        view = shifted ? FractionView::improper : FractionView::mixed;
        viewed_during_entry = mode_number_entry != 0;
    }
    return true;
}

bool fraction_text(char (&text)[23])
{
    if (view == FractionView::decimal)
        return false;
    double value;
    if (!real_x(value) || value != viewed_value || (mode_number_entry != 0) != viewed_during_entry) {
        view = FractionView::decimal;
        return false;
    }
    if (!normal_decimal_context() || flags.f.two_line_message)
        return false;

    const double magnitude = fabs(value);
    if (magnitude >= maximum_display_magnitude)
        return false;

    const Ratio ratio = bounded_ratio(magnitude);
    const double estimate = quotient(ratio);
    const double tolerance = 1e-7 * (magnitude < 1.0 ? magnitude : 1.0);
    if (fabs(estimate - magnitude) > tolerance)
        return false;

    const char *approx = estimate == magnitude ? "" : "~";
    const char *sign = value < 0 ? "-" : "";
    int length;
    if (view == FractionView::mixed && ratio.numerator > ratio.denominator
            && ratio.numerator % ratio.denominator != 0) {
        length = snprintf(text, sizeof text, "x\200%s%s%llu %llu/%llu", approx, sign,
                          ratio.numerator / ratio.denominator,
                          ratio.numerator % ratio.denominator, ratio.denominator);
    } else {
        length = snprintf(text, sizeof text, "x\200%s%s%llu/%llu",
                          approx, sign, ratio.numerator, ratio.denominator);
    }
    return length > 0 && length < static_cast<int>(sizeof text);
}

void fraction_panel()
{
    static bool was_visible = false;
    if (!entry.active && !was_visible)
        return;
    drect(0, 134, DWIDTH - 1, 195, C_WHITE);
    was_visible = entry.active;
    if (!entry.active)
        return;

    dtext(8, 135, C_BLACK, entry.negative ? "Fraction (-)" : "Fraction");
    const char *const labels[] = {"Whole", "Numerator", "Denominator"};
    for (int i = entry.first; i <= 2; ++i) {
        const int x = 8 + (i - entry.first) * 128;
        const Field &field = entry.fields[i];
        dtext(x, 153, C_BLACK, labels[i]);
        char value[8] = "_";
        if (field.digits != 0) {
            value[field.digits] = '\0';
            int rest = field.value;
            for (int j = field.digits - 1; j >= 0; --j) {
                value[j] = '0' + rest % 10;
                rest /= 10;
            }
        }
        dtext(x, 169, C_BLACK, value);
        if (entry.selected == i)
            dline(x, 181, x + 92, 181, C_BLACK);
    }
    if (entry.error != nullptr)
        dtext(8, 184, C_BLACK, entry.error);
}
