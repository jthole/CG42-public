#ifndef CG42_TIMER_MENU_H
#define CG42_TIMER_MENU_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

struct timer_menu_trace {
    int install_result;
    int start_result;
    int wait_result;
    bool callback_fired;
    int post_result;
};

void cg42_timer_menu(struct timer_menu_trace *trace);

#ifdef __cplusplus
}
#endif

#endif
