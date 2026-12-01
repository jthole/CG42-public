#include <gint/keycodes.h>

// Both headers use KEY_* names. Capture the CG50 codes before Free42's
// macros can replace them.
enum CgKey {
    CG_0 = KEY_0, CG_1 = KEY_1, CG_2 = KEY_2, CG_3 = KEY_3, CG_4 = KEY_4,
    CG_5 = KEY_5, CG_6 = KEY_6, CG_7 = KEY_7, CG_8 = KEY_8, CG_9 = KEY_9,
    CG_DOT = KEY_DOT, CG_ADD = KEY_ADD, CG_SUB = KEY_SUB,
    CG_MUL = KEY_MUL, CG_DIV = KEY_DIV,
    CG_LOG = KEY_LOG, CG_LN = KEY_LN, CG_SIN = KEY_SIN,
    CG_COS = KEY_COS, CG_TAN = KEY_TAN, CG_UP = KEY_UP, CG_DOWN = KEY_DOWN
};

#include "core_display.h"
#include "core_globals.h"
#include "core_main.h"
#include "core_tables.h"

static bool direct_name_prompt()
{
    if (!mode_command_entry || program_running() || incomplete_ind)
        return false;

    switch (incomplete_command) {
    case CMD_STO:
    case CMD_RCL:
    case CMD_ISG:
    case CMD_DSE:
    case CMD_MVAR:
    case CMD_EDITN:
    case CMD_ASSIGNa:
    case CMD_XEQ:
    case CMD_GTO:
    case CMD_LBL:
        return true;
    default:
        return false;
    }
}

bool direct_alpha_active()
{
    return alpha_active() && !program_running()
        && (!mode_command_entry || (direct_name_prompt() && incomplete_alpha));
}

bool toggle_label_alpha(int physical_key)
{
    if (physical_key != KEY_ALPHA || !direct_name_prompt()
            || incomplete_command != CMD_LBL || incomplete_length != 0)
        return false;

    // LBL uses a native hybrid numeric/letter prompt. The ordinary ENTER
    // shortcut into name entry is unavailable for this argument type.
    incomplete_alpha = !incomplete_alpha;
    set_menu(MENULEVEL_COMMAND, MENU_ALPHA1);
    redisplay();
    return true;
}

bool is_number_entry_key(int physical_key)
{
    switch (physical_key) {
    case CG_0: case CG_1: case CG_2: case CG_3: case CG_4:
    case CG_5: case CG_6: case CG_7: case CG_8: case CG_9:
    case CG_DOT: case KEY_EXP:
        return true;
    default:
        return false;
    }
}

bool is_basic_calculation_key(int physical_key)
{
    switch (physical_key) {
    case KEY_NEG: case KEY_DEL: case KEY_EXE:
    case CG_ADD: case CG_SUB: case CG_MUL: case CG_DIV: case KEY_ACON:
        return true;
    default:
        return is_number_entry_key(physical_key);
    }
}

int free42_key_for(int physical_key, bool shifted)
{
    if (physical_key == KEY_ALPHA) {
        if (direct_name_prompt() && incomplete_length == 0) {
            const bool name_only = incomplete_command == CMD_MVAR
                || incomplete_command == CMD_EDITN || incomplete_command == CMD_ASSIGNa;
            return incomplete_alpha && !name_only ? KEY_BSP : KEY_ENTER;
        }
        if (!mode_command_entry && !program_running())
            return KEY_ENTER; // Sent with native SHIFT to open or close ALPHA.
        return 0;
    }

    if (shifted) {
        switch (physical_key) {
        case KEY_VARS: return KEY_RUN; // Sent with native SHIFT for PRGM.
        case KEY_ARROW: return KEY_STO;
        case KEY_DEL: return KEY_BSP; // Native shifted backspace opens CLEAR.
        case CG_4: return KEY_ADD; // Native SHIFT+PLUS opens CATALOG.
        case CG_5: return KEY_E;   // Native SHIFT+E opens DISP.
        default: return 0;
        }
    }

    if (core_menu()) {
        switch (physical_key) {
        // HP-42S uses its first six logical keys for menu selection.
        case KEY_F1: return KEY_SIGMA;
        case KEY_F2: return KEY_INV;
        case KEY_F3: return KEY_SQRT;
        case KEY_F4: return KEY_LOG;
        case KEY_F5: return KEY_LN;
        case KEY_F6: return KEY_XEQ;
        case CG_UP: return KEY_UP;
        case CG_DOWN: return KEY_DOWN;
        }
    }

    // Native program-mode arrows move the editor cursor without execution.
    if (flags.f.prgm_mode && !program_running() && !mode_command_entry) {
        if (physical_key == CG_UP)
            return KEY_UP;
        if (physical_key == CG_DOWN)
            return KEY_DOWN;
    }

    switch (physical_key) {
    case CG_0: return KEY_0;
    case CG_1: return KEY_1;
    case CG_2: return KEY_2;
    case CG_3: return KEY_3;
    case CG_4: return KEY_4;
    case CG_5: return KEY_5;
    case CG_6: return KEY_6;
    case CG_7: return KEY_7;
    case CG_8: return KEY_8;
    case CG_9: return KEY_9;
    case CG_DOT: return KEY_DOT;
    case CG_ADD: return KEY_ADD;
    case CG_SUB: return KEY_SUB;
    case CG_MUL: return KEY_MUL;
    case CG_DIV: return KEY_DIV;
    case KEY_LEFTP: return KEY_SWAP;
    case KEY_RIGHTP: return KEY_RDN;
    case KEY_OPTN: return KEY_ADD; // Native SHIFT+PLUS opens CATALOG.
    case KEY_VARS: return KEY_RCL;
    case KEY_ARROW: return KEY_RUN;
    case KEY_EXP: return KEY_E;
    case KEY_NEG: return KEY_CHS;
    case KEY_EXE: return KEY_ENTER;
    case KEY_DEL: return KEY_BSP;
    default: return 0;
    }
}

const char *free42_command_for(int physical_key, bool shifted)
{
    switch (physical_key) {
    case KEY_XOT: return shifted ? nullptr : "XEQ";
    case KEY_SQUARE: return shifted ? "SQRT" : "X^2";
    case KEY_POWER: return shifted ? "XROOT" : "Y^X";
    case CG_LOG: return shifted ? "10^X" : "LOG";
    case CG_LN: return shifted ? "E^X" : "LN";
    case CG_SIN: return shifted ? "ASIN" : "SIN";
    case CG_COS: return shifted ? "ACOS" : "COS";
    case CG_TAN: return shifted ? "ATAN" : "TAN";
    case KEY_LEFTP: return shifted ? "CBRT" : nullptr;
    case KEY_RIGHTP: return shifted ? "1/X" : nullptr;
    case KEY_COMMA: return shifted ? nullptr : "R^";
    case KEY_EXE: return shifted ? "LASTX" : nullptr;
    case KEY_EXP: return shifted ? "PI" : nullptr;
    case CG_0: return shifted ? "I" : nullptr;
    case KEY_ACON: return shifted ? nullptr : "CLX";
    default: return nullptr;
    }
}

const char *free42_alpha_for(int physical_key, bool digits)
{
    switch (physical_key) {
    case KEY_XOT: return "A";
    case CG_LOG: return "B";
    case CG_LN: return "C";
    case CG_SIN: return "D";
    case CG_COS: return "E";
    case CG_TAN: return "F";
    case KEY_FRAC: return "G";
    case KEY_FD: return "H";
    case KEY_LEFTP: return "I";
    case KEY_RIGHTP: return "J";
    case KEY_COMMA: return "K";
    case KEY_ARROW: return "L";
    case CG_7: return digits ? "7" : "M";
    case CG_8: return digits ? "8" : "N";
    case CG_9: return digits ? "9" : "O";
    case CG_4: return digits ? "4" : "P";
    case CG_5: return digits ? "5" : "Q";
    case CG_6: return digits ? "6" : "R";
    case CG_MUL: return "S";
    case CG_DIV: return "T";
    case CG_1: return digits ? "1" : "U";
    case CG_2: return digits ? "2" : "V";
    case CG_3: return digits ? "3" : "W";
    case CG_ADD: return "X";
    case CG_SUB: return "Y";
    case CG_0: return digits ? "0" : "Z";
    case CG_DOT: return " ";
    case KEY_EXP: return "\"";
    default: return nullptr;
    }
}
