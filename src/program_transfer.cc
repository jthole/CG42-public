#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <gint/display.h>
#include <gint/gint.h>
#include <gint/keyboard.h>

// Free42 defines its own KEY_* macros for these keys.
constexpr int cg_exit = KEY_EXIT;
constexpr int cg_up = KEY_UP;
constexpr int cg_down = KEY_DOWN;
constexpr int digit_keys[] = {
    KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9
};

#include "core_globals.h"
#include "core_main.h"
#include "program_transfer.h"
#include "session.h"
#include "setup.h"

int cg42_import_raw(FILE *stream);
const char *free42_alpha_for(int physical_key, bool digits);

namespace {

constexpr char folder[] = "/CG42PROG";
constexpr char snapshot[] = "/CG42PROG/IMPORT.BAK";
constexpr char staging[] = "/CG42PROG/EXPORT.TMP";
constexpr char backup[] = "/CG42PROG/EXPORT.BAK";
constexpr int filename_limit = 8;
constexpr int rows = 8;

enum Status {
    ok, missing, exists, failed, malformed, duplicate, rollback_failed,
    replacement_failed, snapshot_exists, backup_exists
};

void screen(const char *title, const char *controls)
{
    dclear(C_WHITE);
    dtext(8, 8, C_BLACK, title);
    dtext(8, 207, C_BLACK, controls);
}

void notice(const char *title, const char *message, const char *detail = nullptr)
{
    screen(title, "EXE or EXIT  Back");
    dtext(8, 55, C_BLACK, message);
    if (detail)
        dtext(8, 75, C_BLACK, detail);
    dupdate();
    for (;;) {
        const int key = setup_key();
        if (key == KEY_EXE || key == cg_exit)
            return;
    }
}

bool confirm(const char *title, const char *message, const char *detail)
{
    screen(title, "EXE  Confirm     EXIT  Cancel");
    dtext(8, 55, C_BLACK, message);
    dtext(8, 75, C_BLACK, detail);
    dupdate();
    for (;;) {
        const int key = setup_key();
        if (key == KEY_EXE || key == cg_exit)
            return key == KEY_EXE;
    }
}

Status locate(const char *path)
{
    struct stat info;
    if (stat(path, &info) == 0)
        return S_ISREG(info.st_mode) ? exists : failed;
    return errno == ENOENT ? missing : failed;
}

bool ensure_folder()
{
    struct stat info;
    if (stat(folder, &info) == 0)
        return S_ISDIR(info.st_mode);
    return errno == ENOENT && mkdir(folder, 0777) == 0;
}

struct RawFiles {
    char **names = nullptr;
    int count = 0;

    ~RawFiles()
    {
        for (int i = 0; i < count; ++i)
            free(names[i]);
        free(names);
    }
};

int compare_names(const void *a, const void *b)
{
    return strcmp(*static_cast<char *const *>(a), *static_cast<char *const *>(b));
}

int list_raw_files(RawFiles *files)
{
    if (!ensure_folder())
        return failed;
    DIR *dir = opendir(folder);
    if (!dir)
        return failed;
    Status status = ok;
    int capacity = 0;
    for (;;) {
        errno = 0;
        const dirent *entry = readdir(dir);
        if (!entry) {
            if (errno != 0)
                status = failed;
            break;
        }
        const char *name = entry->d_name;
        const size_t len = strlen(name);
        if (entry->d_type != DT_REG || len <= 4 || strcasecmp(name + len - 4, ".raw") != 0)
            continue;
        if (files->count == capacity) {
            capacity += 16;
            auto names = static_cast<char **>(realloc(files->names, capacity * sizeof(char *)));
            if (!names) {
                status = failed;
                break;
            }
            files->names = names;
        }
        char *copy = strdup(name);
        if (!copy) {
            status = failed;
            break;
        }
        files->names[files->count++] = copy;
    }
    closedir(dir);
    if (files->count > 1)
        qsort(files->names, files->count, sizeof(char *), compare_names);
    return status;
}

int pick(const char *title, int count, char *const *files, const char *programs)
{
    int selected = 0;
    int first = 0;
    for (;;) {
        screen(title, "Up/Down  Select     EXE  Open     EXIT  Back");
        if (selected < first)
            first = selected;
        if (selected >= first + rows)
            first = selected - rows + 1;
        const char *program = programs;
        if (program)
            for (int i = 0; i < first; ++i)
                program += strlen(program) + 1;
        for (int row = 0; row < rows && first + row < count; ++row) {
            const int y = 30 + 21 * row;
            if (first + row == selected)
                drect(4, y - 2, 379, y + 15, C_RGB(27, 27, 27));
            dtext(8, y, C_BLACK, program ? program : files[first + row]);
            if (program)
                program += strlen(program) + 1;
        }
        dupdate();

        switch (setup_key()) {
        case cg_up:
            if (selected > 0)
                --selected;
            break;
        case cg_down:
            if (selected + 1 < count)
                ++selected;
            break;
        case KEY_EXE:
            return selected;
        case cg_exit:
            return -1;
        }
    }
}

// Labels are in program order. Compare each imported global label with
// the labels that precede it, including earlier labels from the same file.
bool has_duplicate_labels(int first_imported)
{
    for (int i = 0; i < labels_count; ++i) {
        const label_struct &label = labels[i];
        if (label.prgm < first_imported || label.length == 0)
            continue;
        for (int j = 0; j < i; ++j) {
            if (label.length == labels[j].length
                    && memcmp(label.name, labels[j].name, label.length) == 0)
                return true;
        }
    }
    return false;
}

int finish_import(int keep)
{
    if (!keep && !restore_transfer_snapshot(snapshot))
        return rollback_failed;
    return remove(snapshot) == 0 ? ok : snapshot_exists;
}

int import_file(const char *name, int *count)
{
    char path[sizeof folder + 256];
    if (snprintf(path, sizeof path, "%s/%s", folder, name) >= static_cast<int>(sizeof path)
            || locate(path) != exists)
        return failed;

    switch (locate(snapshot)) {
    case exists: return snapshot_exists;
    case missing: break;
    default: return failed;
    }
    FILE *file = fopen(path, "rb");
    if (!file)
        return failed;
    if (!write_transfer_snapshot(snapshot)) {
        fclose(file);
        remove(snapshot);
        return failed;
    }

    const int first_imported = prgms_count - (prgms[prgms_count - 1].size == 2);
    *count = cg42_import_raw(file);
    const bool parsed = fclose(file) == 0 && *count > 0;
    if (!parsed) {
        const int result = finish_import(false);
        return result == ok ? malformed : result;
    }
    return has_duplicate_labels(first_imported) ? duplicate : finish_import(true);
}

void import_programs()
{
    constexpr char title[] = "Import programs";
    RawFiles files;
    if (gint_world_switch(GINT_CALL(list_raw_files, &files)) != ok) {
        notice(title, "Could not read /CG42PROG");
        return;
    }
    if (files.count == 0) {
        notice(title, "No .raw files in /CG42PROG");
        return;
    }
    const int selected = pick(title, files.count, files.names, nullptr);
    if (selected < 0 || !confirm(title, "Append programs from this file?", files.names[selected]))
        return;
    int count;
    int result = gint_world_switch(GINT_CALL(import_file, files.names[selected], &count));
    if (result == duplicate) {
        const bool keep = confirm(title, "Duplicate global labels found.",
                                  "Keep the imported programs?");
        result = gint_world_switch(GINT_CALL(finish_import, static_cast<int>(keep)));
        if (result == ok && !keep)
            return;
    }
    switch (result) {
    case ok: {
        char message[48];
        snprintf(message, sizeof message, "Imported %d program%s.", count, count == 1 ? "" : "s");
        notice(title, message);
        break;
    }
    case malformed:
        notice(title, "Incomplete or unreadable RAW file.", "Original calculator state restored.");
        break;
    case rollback_failed:
        notice(title, "Could not restore calculator state.", "Recovery copy: /CG42PROG/IMPORT.BAK");
        break;
    case snapshot_exists:
        notice(title, "Import backup remains on storage.", "Check /CG42PROG/IMPORT.BAK");
        break;
    default:
        notice(title, "Could not prepare program import.");
        break;
    }
}

bool verify_export(long expected_length)
{
    FILE *file = fopen(staging, "rb");
    if (!file)
        return false;
    const unsigned char end[] = {0xc0, 0, 0x0d};
    unsigned char tail[sizeof end];
    const bool complete = expected_length >= static_cast<long>(sizeof end)
        && fseek(file, 0, SEEK_END) == 0 && ftell(file) == expected_length
        && fseek(file, expected_length - static_cast<long>(sizeof end), SEEK_SET) == 0
        && fread(tail, 1, sizeof tail, file) == sizeof tail
        && memcmp(tail, end, sizeof tail) == 0;
    return fclose(file) == 0 && complete;
}

int export_file(const char *path, int index, int replace)
{
    if (!ensure_folder())
        return failed;
    const Status destination = locate(path);
    if (destination == exists && !replace)
        return exists;
    if (destination != missing && destination != exists)
        return failed;
    if (destination == exists && locate(backup) != missing)
        return backup_exists;
    if (remove(staging) != 0 && errno != ENOENT)
        return failed;

    FILE *file = fopen(staging, "wb");
    if (!file)
        return failed;
    gfile = file;
    core_export_programs(1, &index, nullptr);
    gfile = nullptr;
    const bool written = !ferror(file) && fflush(file) == 0;
    const long length = ftell(file);
    if (fclose(file) != 0 || !written || !verify_export(length)) {
        remove(staging);
        return failed;
    }

    if (destination == exists && rename(path, backup) != 0) {
        remove(staging);
        return failed;
    }
    if (rename(staging, path) != 0) {
        remove(staging);
        if (destination == exists && rename(backup, path) != 0)
            return replacement_failed;
        return failed;
    }
    if (destination == exists && remove(backup) != 0)
        return backup_exists;
    return ok;
}

bool choose_filename(char (&name)[filename_limit + 1])
{
    bool alpha = true;
    bool replace_suggestion = true;
    for (;;) {
        screen("Export filename", "ALPHA  A-Z/0-9    DEL  Erase    EXE  Save");
        char preview[32];
        snprintf(preview, sizeof preview, "%s.raw", name);
        dtext(8, 55, C_BLACK, preview);
        dtext(8, 80, C_BLACK, alpha ? "Letters" : "Digits");
        dtext(8, 186, C_BLACK, "EXIT  Cancel");
        dupdate();
        const int key = setup_key();
        size_t size = strlen(name);
        if (key == cg_exit)
            return false;
        if (key == KEY_EXE && size != 0)
            return true;
        if (key == KEY_ALPHA) {
            alpha = !alpha;
            continue;
        }
        if (key == KEY_DEL) {
            if (size > 0)
                name[size - 1] = 0;
            replace_suggestion = false;
            continue;
        }
        char ch = 0;
        if (alpha) {
            const char *letter = free42_alpha_for(key, false);
            if (letter && letter[0] >= 'A' && letter[0] <= 'Z' && !letter[1])
                ch = letter[0];
        } else {
            for (int digit = 0; digit < 10; ++digit)
                if (digit_keys[digit] == key)
                    ch = '0' + digit;
        }
        if (ch != 0) {
            if (replace_suggestion)
                size = 0;
            if (size < filename_limit) {
                name[size] = ch;
                name[size + 1] = 0;
            }
            replace_suggestion = false;
        }
    }
}

void export_program()
{
    constexpr char title[] = "Export program";
    char *programs = core_list_programs();
    if (!programs) {
        notice(title, "Could not list calculator programs.");
        return;
    }
    unsigned count = 0;
    for (int i = 0; i < 4; ++i)
        count = (count << 8) | static_cast<unsigned char>(programs[i]);
    if (count == 0) {
        free(programs);
        notice(title, "No calculator programs.");
        return;
    }
    const int index = pick(title, count, nullptr, programs + 4);
    free(programs);
    if (index < 0)
        return;

    char name[filename_limit + 1] = "PROGRAM";
    for (int i = 0; i < labels_count; ++i) {
        const label_struct &label = labels[i];
        if (label.prgm != index || label.length == 0)
            continue;
        int size = 0;
        for (int j = 0; j < label.length; ++j) {
            const int ch = toupper(static_cast<unsigned char>(label.name[j]));
            if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9'))
                name[size++] = static_cast<char>(ch);
        }
        if (size > 0)
            name[size] = 0;
        break;
    }
    if (!choose_filename(name))
        return;
    char path[sizeof folder + filename_limit + 5];
    snprintf(path, sizeof path, "%s/%s.raw", folder, name);
    int result = gint_world_switch(GINT_CALL(export_file, path, index, 0));
    if (result == exists) {
        if (!confirm(title, "Replace this storage file?", path))
            return;
        result = gint_world_switch(GINT_CALL(export_file, path, index, 1));
    }
    switch (result) {
    case ok:
        notice(title, "Program exported.", path);
        break;
    case backup_exists:
        notice(title, "Export backup remains on storage.", "Check /CG42PROG/EXPORT.BAK");
        break;
    case replacement_failed:
        notice(title, "Could not restore original destination.", "Recovery copy: /CG42PROG/EXPORT.BAK");
        break;
    default:
        notice(title, "Could not save the program.", path);
        break;
    }
}

} // namespace

void open_program_transfer()
{
    for (;;) {
        screen("CG42 Programs", "F1 Import       F2 Export       EXIT Back");
        dupdate();
        switch (setup_key()) {
        case KEY_F1:
            import_programs();
            break;
        case KEY_F2:
            export_program();
            break;
        case cg_exit:
            return;
        }
    }
}
