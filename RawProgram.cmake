# Add completion reporting to Free42's decoder for CG42 file transfers.
# The native state loader still uses the original entry point and semantics.
adapt_state_core([=[void core_import_programs(int num_progs, const char *raw_file_name) {]=]
                 [=[static void import_programs(int num_progs, const char *raw_file_name, int *completed) {
    int ends = 0;]=])
adapt_state_core([=[        if (byte1 == EOF)
            goto done;
        cmd = hp42tofree42[byte1];]=]
                 [=[        if (byte1 == EOF) {
            if (completed != NULL && pending_end && xstr_len == 0 && !ferror(gfile))
                *completed = ends;
            goto done;
        }
        cmd = hp42tofree42[byte1];]=])
adapt_state_core([=[                    numbuf[numlen++] = byte1;
                    byte1 = fgetc(gfile);]=]
                 [=[                    if (numlen == sizeof numbuf - 1 && completed != NULL)
                        goto done;
                    numbuf[numlen++] = byte1;
                    byte1 = fgetc(gfile);]=])
adapt_state_core([=[        if (pending_end) {
            goto_dot_dot(true);
            pending_end = false;
        }
        if (cmd == CMD_END) {]=]
                 [=[        if (pending_end) {
            if (!goto_dot_dot(true) && completed != NULL)
                goto done;
            pending_end = false;
        }
        if (cmd == CMD_END) {
            ++ends;]=])
adapt_state_core([=[            store_command_after(&pc, cmd, &arg, numbuf);
            free(xstr_buf);
            xstr_buf = NULL;
            xstr_len = 0;
        }
    }

    done:
    rebuild_label_table();]=]
                 [=[            if (!store_command_after(&pc, cmd, &arg, numbuf) && completed != NULL)
                goto done;
            free(xstr_buf);
            xstr_buf = NULL;
            xstr_len = 0;
        }
    }

    done:
    rebuild_label_table();]=])
adapt_state_core([=[static int real2buf(char *buf, phloat x, const char *format = NULL, bool force_decimal = true) {]=]
                 [=[void core_import_programs(int num_progs, const char *raw_file_name) {
    import_programs(num_progs, raw_file_name, NULL);
}

int cg42_import_raw(FILE *stream) {
    int completed = 0;
    gfile = stream;
    import_programs(0, NULL, &completed);
    gfile = NULL;
    return completed;
}

static int real2buf(char *buf, phloat x, const char *format = NULL, bool force_decimal = true) {]=])

# The desktop decoder accepts some malformed variants. Bound arguments
# before CG42 can insert them into Free42's smaller program structures.
adapt_state_core([=[static void decode_string(unsigned char *buf, int *cmd, arg_struct *arg, char **xstr_buf, int *xstr_len) {]=]
                 [=[static void decode_string(unsigned char *buf, int *cmd, arg_struct *arg,
                          char **xstr_buf, int *xstr_len, bool checked = false) {]=])
adapt_state_core([=[            char *newbuf = (char *) realloc(*xstr_buf, *xstr_len + arg->length);]=]
                 [=[            if (checked && *xstr_len + arg->length > 65535) {
                *cmd = CMD_CANCELLED;
                return;
            }
            char *newbuf = (char *) realloc(*xstr_buf, *xstr_len + arg->length);]=])
adapt_state_core([=[                /* ASSIGN */
                str_len = byte1 - 0xf2;]=]
                 [=[                /* ASSIGN */
                if (checked && byte1 < 0xf2) {
                    *cmd = CMD_CANCELLED;
                    return;
                }
                str_len = byte1 - 0xf2;]=])
adapt_state_core([=[                /* KEYG/KEYX name, KEYG/KEYX IND name */
                str_len = byte1 - 0xf2;]=]
                 [=[                /* KEYG/KEYX name, KEYG/KEYX IND name */
                if (checked && byte1 < 0xf2) {
                    *cmd = CMD_CANCELLED;
                    return;
                }
                str_len = byte1 - 0xf2;]=])
adapt_state_core([=[                decode_string(buf, &cmd, &arg, &xstr_buf, &xstr_len);
                if (cmd == CMD_CANCELLED)
                    goto done;]=]
                 [=[                decode_string(buf, &cmd, &arg, &xstr_buf, &xstr_len, completed != NULL);
                if (cmd == CMD_CANCELLED)
                    goto done;]=])
adapt_state_core([=[                parse_number_line(numbuf, &arg.val_d);
                cmd = CMD_NUMBER;
                arg.type = ARGTYPE_DOUBLE;
            } else if (byte1 == 0x1d || byte1 == 0x1e) {]=]
                 [=[                arg.val_d = 0;
                if (!parse_number_line(numbuf, &arg.val_d) && completed != NULL)
                    goto done;
                cmd = CMD_NUMBER;
                arg.type = ARGTYPE_DOUBLE;
            } else if (byte1 == 0x1d || byte1 == 0x1e) {]=])
adapt_state_core([=[        if (pending_end) {
            if (!goto_dot_dot(true) && completed != NULL)]=]
                 [=[        if (completed != NULL) {
            const bool global = cmd == CMD_LBL && arg.type == ARGTYPE_STR;
            if ((global && (arg.length == 0 || arg.length > sizeof labels[0].name))
                    || (cmd != CMD_XSTR && xstr_len != 0))
                goto done;
            if (labels_count + pending_end + global > labels_capacity) {
                int capacity = labels_capacity + 50;
                label_struct *storage = (label_struct *) realloc(labels, capacity * sizeof(label_struct));
                if (storage == NULL)
                    goto done;
                labels = storage;
                labels_capacity = capacity;
            }
        }
        if (pending_end) {
            if (!goto_dot_dot(true) && completed != NULL)]=])
