/*
 * Question 4: Read ground-station labels with spaces, validate complete command tokens,
 * and construct a bounded acknowledgement (32-byte buffers including null terminator).
 * Preserves original input buffer while creating a normalized display copy.
 * Enforces: Trailing unexpected tokens invalidate a command.
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#define BUF_SIZE 32

/* Normalizes src into dst without mutating src: collapses whitespace & uppercases */
void normalize_display_copy(const char *src, char *dst, size_t dst_size) {
    if (dst_size == 0) return;

    size_t j = 0;
    bool in_space = true; /* Trims leading spaces */

    for (size_t i = 0; src[i] != '\0' && src[i] != '\n' && j < dst_size - 1; i++) {
        unsigned char ch = (unsigned char)src[i];
        if (isspace(ch)) {
            if (!in_space && j < dst_size - 1) {
                dst[j++] = ' ';
                in_space = true;
            }
        } else {
            dst[j++] = (char)toupper(ch);
            in_space = false;
        }
    }

    /* Trim trailing single space if present */
    if (j > 0 && dst[j - 1] == ' ') {
        j--;
    }
    dst[j] = '\0';
}

/* Validates command on original input and builds bounded ACK */
bool process_station_command(const char *raw_input, char *norm_display, char *ack_buf) {
    /* 1. Produce normalized copy without touching raw_input */
    normalize_display_copy(raw_input, norm_display, BUF_SIZE);

    /* 2. Parse tokens safely on a temporary copy to preserve raw_input */
    char temp[BUF_SIZE];
    strncpy(temp, raw_input, BUF_SIZE - 1);
    temp[BUF_SIZE - 1] = '\0';

    /* Strip trailing newline if present */
    size_t len = strlen(temp);
    if (len > 0 && temp[len - 1] == '\n') {
        temp[len - 1] = '\0';
    }

    char *cmd = strtok(temp, " \t\r\n");
    char *arg = strtok(NULL, " \t\r\n");
    char *extra = strtok(NULL, " \t\r\n"); /* Check for trailing unexpected tokens */

    if (cmd == NULL || arg == NULL || extra != NULL) {
        snprintf(ack_buf, BUF_SIZE, "ERR: INVALID CMD");
        return false;
    }

    /* Exact case-sensitive command check on original token */
    if (strcmp(cmd, "PING") != 0 && strcmp(cmd, "SYNC") != 0) {
        snprintf(ack_buf, BUF_SIZE, "ERR: UNKNOWN CMD");
        return false;
    }

    snprintf(ack_buf, BUF_SIZE, "ACK:%s[%s]", cmd, arg);
    return true;
}

int main(void) {
    const char *tests[] = {
        "   ",                    /* Blank input */
        "   PING   GS01\n",      /* Leading spaces & trailing newline */
        "PING GS01 EXTRA_TOKEN",  /* Trailing unexpected token -> invalid */
        "ping GS01"               /* Lowercase command -> rejected by exact match */
    };

    char norm_copy[BUF_SIZE];
    char ack[BUF_SIZE];

    for (int i = 0; i < 4; i++) {
        bool valid = process_station_command(tests[i], norm_copy, ack);
        printf("Test %d:\n", i + 1);
        printf("  Original : \"%s\"\n", tests[i]);
        printf("  Display  : \"%s\"\n", norm_copy);
        printf("  Result   : %s -> %s\n\n", valid ? "VALID" : "INVALID", ack);
    }

    return 0;
}
