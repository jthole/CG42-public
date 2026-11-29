#pragma once

enum class SessionLoad { fresh, restored, recovered, unavailable };

enum class SessionSave { saved, open_failed, write_failed, verify_failed, backup_failed, install_failed };

SessionLoad load_session(bool replace_live_session = false);
SessionSave save_session();

// Called from the OS world by the program transfer transaction.
bool write_transfer_snapshot(const char *path);
bool restore_transfer_snapshot(const char *path);
