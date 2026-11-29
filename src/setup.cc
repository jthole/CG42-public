#include <gint/display.h>
#include <gint/keyboard.h>

#include "clock_setup.h"
#include "program_transfer.h"
#include "setup.h"

int setup_key()
{
    for (;;) {
        const key_event_t event = waitevent(nullptr);
        if (event.type == KEYEV_DOWN)
            return event.key;
    }
}

const char *open_setup()
{
    for (;;) {
        dclear(C_WHITE);
        dtext(8, 8, C_BLACK, "CG42 Setup");
        dtext(8, 207, C_BLACK, "F1 Clock       F2 Programs");
        dupdate();

        switch (setup_key()) {
        case KEY_F1:
            if (edit_clock())
                return "Clock set";
            break;
        case KEY_F2:
            open_program_transfer();
            break;
        case KEY_EXIT:
            return nullptr;
        }
    }
}
