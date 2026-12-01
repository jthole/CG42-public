#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <gint/gint.h>

#include "core_main.h"
#include "session.h"

bool cg42_core_init(FILE *stream);
bool cg42_core_save(FILE *stream);

namespace {

#ifndef CG42_SESSION_BASENAME
#define CG42_SESSION_BASENAME "CG42"
#endif
constexpr char primary[] = "/" CG42_SESSION_BASENAME ".sav";
constexpr char backup[] = "/" CG42_SESSION_BASENAME ".bak";
constexpr char staging[] = "/" CG42_SESSION_BASENAME ".tmp";
bool remove_if_present(const char *path)
{
    return remove(path) == 0 || errno == ENOENT;
}

enum class Candidate { missing, unusable, loaded };

// The CG42 tag precedes the Free42 payload. A little-endian CRC-32
// follows it. Older CG42 saves consist solely of the Free42 payload.
constexpr char state_tag[] = {'C', 'G', '4', '2'};
constexpr long tag_size = sizeof state_tag;
constexpr long checksum_size = 4;

bool has_state_footer(FILE *file, long start, long end)
{
    unsigned char header[8], footer[8];
    return end - start >= static_cast<long>(sizeof header + sizeof footer)
        && fseek(file, start, SEEK_SET) == 0
        && fread(header, 1, sizeof header, file) == sizeof header
        && memcmp(header, FREE42_MAGIC_STR, 4) == 0
        && fseek(file, end - static_cast<long>(sizeof footer), SEEK_SET) == 0
        && fread(footer, 1, sizeof footer, file) == sizeof footer
        && memcmp(header, footer, sizeof header) == 0;
}

bool payload_checksum(FILE *file, long end, uint32_t &checksum)
{
    if (end < tag_size || fseek(file, tag_size, SEEK_SET) != 0)
        return false;

    uint32_t crc = UINT32_MAX;
    unsigned char buffer[512];
    for (long remaining = end - tag_size; remaining > 0;) {
        const size_t count = remaining < static_cast<long>(sizeof buffer)
            ? static_cast<size_t>(remaining) : sizeof buffer;
        if (fread(buffer, 1, count, file) != count)
            return false;
        for (size_t i = 0; i < count; ++i) {
            crc ^= buffer[i];
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0);
        }
        remaining -= count;
    }
    checksum = ~crc;
    return true;
}

bool valid_state(FILE *file)
{
    char tag[tag_size];
    if (fread(tag, 1, sizeof tag, file) != sizeof tag
            || fseek(file, 0, SEEK_END) != 0)
        return false;

    const long size = ftell(file);
    if (size < tag_size)
        return false;
    if (memcmp(tag, state_tag, sizeof tag) != 0)
        return has_state_footer(file, 0, size) && fseek(file, 0, SEEK_SET) == 0;

    const long end = size - checksum_size;
    uint32_t actual;
    unsigned char stored[checksum_size];
    if (!has_state_footer(file, tag_size, end) || !payload_checksum(file, end, actual)
            || fread(stored, 1, sizeof stored, file) != sizeof stored)
        return false;

    for (int i = 0; i < checksum_size; ++i) {
        if (stored[i] != static_cast<unsigned char>(actual >> (8 * i)))
            return false;
    }
    return fseek(file, tag_size, SEEK_SET) == 0;
}

Candidate restore(const char *path, bool &initialized)
{
    FILE *file = fopen(path, "rb");
    if (file == nullptr)
        return errno == ENOENT ? Candidate::missing : Candidate::unusable;

    bool loaded = false;
    if (valid_state(file)) {
        if (initialized)
            core_cleanup();
        loaded = cg42_core_init(file);
        initialized = true;
    }
    fclose(file);
    return loaded ? Candidate::loaded : Candidate::unusable;
}

bool primary_loaded;

int restore_from_storage(int replace_live_session)
{
    if (replace_live_session)
        core_cleanup();
    bool initialized = false;
    const Candidate first = restore(primary, initialized);
    primary_loaded = first == Candidate::loaded;
    if (primary_loaded)
        return static_cast<int>(SessionLoad::restored);

    const Candidate previous = restore(backup, initialized);
    if (previous == Candidate::loaded)
        return static_cast<int>(SessionLoad::recovered);
    if (!initialized)
        cg42_core_init(nullptr);
    return static_cast<int>(first == Candidate::missing && previous == Candidate::missing
        ? SessionLoad::fresh : SessionLoad::unavailable);
}

SessionSave write_snapshot(const char *path)
{
    FILE *file = fopen(path, "w+b");
    if (file == nullptr)
        return SessionSave::open_failed;

    // fxlibc's fclose does not report a failed flush.
    bool written = fwrite(state_tag, 1, sizeof state_tag, file) == sizeof state_tag
        && cg42_core_save(file) && fflush(file) == 0;
    if (written) {
        const long end = ftell(file);
        uint32_t crc;
        written = has_state_footer(file, tag_size, end) && payload_checksum(file, end, crc);
        if (written) {
            unsigned char stored[checksum_size];
            for (int i = 0; i < checksum_size; ++i)
                stored[i] = static_cast<unsigned char>(crc >> (8 * i));
            written = fseek(file, end, SEEK_SET) == 0
                && fwrite(stored, 1, sizeof stored, file) == sizeof stored
                && fflush(file) == 0;
        }
    }
    if (fclose(file) != 0 || !written)
        return SessionSave::write_failed;

    file = fopen(path, "rb");
    if (file == nullptr)
        return SessionSave::verify_failed;
    const bool complete = valid_state(file);
    return fclose(file) == 0 && complete ? SessionSave::saved : SessionSave::verify_failed;
}

int save_to_storage()
{
    const SessionSave staged = write_snapshot(staging);
    if (staged != SessionSave::saved)
        return static_cast<int>(staged);

    // Move the known-good primary aside only after the new snapshot is
    // closed. A failed final rename still leaves that backup restorable.
    if (primary_loaded) {
        if (!remove_if_present(backup) || rename(primary, backup) != 0)
            return static_cast<int>(SessionSave::backup_failed);
        primary_loaded = false;
    } else if (!remove_if_present(primary)) {
        return static_cast<int>(SessionSave::install_failed);
    }
    if (rename(staging, primary) != 0)
        return static_cast<int>(SessionSave::install_failed);
    primary_loaded = true;
    return static_cast<int>(SessionSave::saved);
}

} // namespace

SessionLoad load_session(bool replace_live_session)
{
    return static_cast<SessionLoad>(
        gint_world_switch(GINT_CALL(restore_from_storage, static_cast<int>(replace_live_session))));
}

SessionSave save_session()
{
    return static_cast<SessionSave>(gint_world_switch(GINT_CALL(save_to_storage)));
}

bool write_transfer_snapshot(const char *path)
{
    return write_snapshot(path) == SessionSave::saved;
}

bool restore_transfer_snapshot(const char *path)
{
    bool initialized = true;
    return restore(path, initialized) == Candidate::loaded;
}
