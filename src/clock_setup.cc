#include <stdio.h>
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/rtc.h>

#include "clock_setup.h"
#include "setup.h"

namespace {

constexpr int digit_keys[] = {
    KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9
};
constexpr int digit_offsets[] = {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 17, 18};
constexpr int last_digit = sizeof digit_offsets / sizeof *digit_offsets - 1;

bool valid_date(const rtc_time_t &time)
{
    const int year = time.year;
    const int month = time.month;
    const int day = time.month_day;
    const int date = year * 10000 + month * 100 + day;
    if (date < 15821015 || date > 43200910 || month < 1 || month > 12 || day < 1)
        return false;

    constexpr int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return day <= days[month - 1] + (month == 2 && leap);
}

bool valid_time(const rtc_time_t &time)
{
    return time.hours < 24 && time.minutes < 60 && time.seconds < 60;
}

// Gregorian Julian day number, in the same range as Free42 date arithmetic.
int day_number(const rtc_time_t &time)
{
    const int adjustment = (static_cast<int>(time.month) - 14) / 12;
    return 1461 * (time.year + 4800 + adjustment) / 4
        + 367 * (time.month - 2 - 12 * adjustment) / 12
        - 3 * ((time.year + 4900 + adjustment) / 100) / 4 + time.month_day - 32075;
}

int64_t clock_seconds(const rtc_time_t &time)
{
    return static_cast<int64_t>(day_number(time)) * 86400
        + time.hours * 3600 + time.minutes * 60 + time.seconds;
}

int read_digits(const char *text, int count)
{
    int value = 0;
    for (int i = 0; i < count; ++i)
        value = value * 10 + text[i] - '0';
    return value;
}

bool set_clock(const char *text, const char *&error)
{
    rtc_time_t time{};
    time.year = read_digits(text, 4);
    time.month = read_digits(text + 5, 2);
    time.month_day = read_digits(text + 8, 2);
    time.hours = read_digits(text + 11, 2);
    time.minutes = read_digits(text + 14, 2);
    time.seconds = read_digits(text + 17, 2);

    if (!valid_date(time)) {
        error = "Enter a valid date";
        return false;
    }
    if (!valid_time(time)) {
        error = "Enter a valid 24-hour time";
        return false;
    }

    time.week_day = (day_number(time) + 1) % 7;
    rtc_set_time(&time);

    rtc_time_t actual;
    rtc_get_time(&actual);
    if (valid_date(actual) && valid_time(actual)) {
        const int64_t elapsed = clock_seconds(actual) - clock_seconds(time);
        if ((elapsed == 0 || elapsed == 1)
                && actual.week_day == (day_number(actual) + 1) % 7)
            return true;
    }

    error = "Clock did not accept the setting";
    return false;
}

void draw_editor(const char *text, int cursor, const char *error)
{
    constexpr int left = 20;
    constexpr int pitch = 17;
    dclear(C_WHITE);
    dtext(left, 20, C_BLACK, "Set Clock");
    dtext(left, 47, C_BLACK, "YYYY-MM-DD   HH:MM:SS (24-hour)");
    for (int i = 0; text[i] != 0; ++i) {
        const int x = left + i * pitch;
        const bool selected = i == digit_offsets[cursor];
        if (selected)
            drect(x, 71, x + pitch - 1, 91, C_BLACK);
        dtext_opt(x + pitch / 2, 81, selected ? C_WHITE : C_BLACK, C_NONE,
                  DTEXT_CENTER, DTEXT_MIDDLE, text + i, 1);
    }
    if (error != nullptr)
        dtext(left, 109, C_BLACK, error);
    dtext(left, 161, C_BLACK, "LEFT/RIGHT move   0-9 replace digit");
    dtext(left, 182, C_BLACK, "EXE set clock   EXIT cancel");
    dupdate();
}

} // namespace

bool edit_clock()
{
    rtc_time_t now;
    rtc_get_time(&now);
    // gint reads and writes the RTC month register directly (1–12).
    char text[20] = "2000-01-01 00:00:00";
    if (valid_date(now) && valid_time(now))
        snprintf(text, sizeof text, "%04u-%02u-%02u %02u:%02u:%02u",
                 static_cast<unsigned>(now.year), static_cast<unsigned>(now.month),
                 static_cast<unsigned>(now.month_day), static_cast<unsigned>(now.hours),
                 static_cast<unsigned>(now.minutes), static_cast<unsigned>(now.seconds));

    int cursor = 0;
    const char *error = nullptr;
    for (;;) {
        draw_editor(text, cursor, error);
        const int key = setup_key();

        switch (key) {
        case KEY_EXIT:
            return false;
        case KEY_EXE:
            if (set_clock(text, error))
                return true;
            break;
        case KEY_LEFT:
            if (cursor > 0)
                --cursor;
            break;
        case KEY_RIGHT:
            if (cursor < last_digit)
                ++cursor;
            break;
        default:
            for (int digit = 0; digit < 10; ++digit) {
                if (key != digit_keys[digit])
                    continue;
                text[digit_offsets[cursor]] = '0' + digit;
                if (cursor < last_digit)
                    ++cursor;
                error = nullptr;
                break;
            }
            break;
        }
    }
}
