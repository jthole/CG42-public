/* Adapted 2026-11-30 from Lephenixnoir/gint 2.11.0, src/kernel/osmenu.c.
   Upstream permits use, modification, and sharing.
   Modified 2026-11-30 to capture OS handoff results. */
#include "timer_menu.h"

#include <gint/gint.h>
#include <gint/hardware.h>

int __Timer_Install(int id, void (*handler)(void), int delay);
int __Timer_Start(int id);
int __Timer_Stop(int id);
int __Timer_Deinstall(int id);
int __PutKeyCode(int row, int column, int keycode);
int __GetKeyWait(int *col, int *row, int type, int time, int menu,
    uint16_t *key);
void __ClearKeyBuffer(void);
void gint_copy_vram(void);

static int menu_timer_id;
static volatile bool menu_posted;
static volatile int menu_post_result;

static void post_menu_key(void)
{
    if (isSlim())
        menu_post_result = __PutKeyCode(0x07, 0x0a, 0);
    else
        menu_post_result = __PutKeyCode(0x04, 0x09, 0);

    __Timer_Stop(menu_timer_id);
    __Timer_Deinstall(menu_timer_id);
    menu_posted = true;
}

static int timer_menu_native(void *data)
{
    struct timer_menu_trace *trace = data;
    __ClearKeyBuffer();
    gint_copy_vram();

    menu_posted = false;
    menu_timer_id = __Timer_Install(0, post_menu_key, 0);
    trace->install_result = menu_timer_id;
    if (menu_timer_id <= 0)
        return 0;
    trace->start_result = __Timer_Start(menu_timer_id);

    int column, row;
    uint16_t keycode;
    // Let the native wait return after reselection without a physical key.
    trace->wait_result = __GetKeyWait(&column, &row,
        2 /* KEYWAIT_HALTON_TIMERON */, 1, 0, &keycode);
    if (!menu_posted) {
        __Timer_Stop(menu_timer_id);
        if (!menu_posted)
            __Timer_Deinstall(menu_timer_id);
    }
    trace->callback_fired = menu_posted;
    if (trace->callback_fired)
        trace->post_result = menu_post_result;
    return 0;
}

void cg42_timer_menu(struct timer_menu_trace *trace)
{
    gint_world_switch(GINT_CALL(timer_menu_native, (void *)trace));
}
