/**
 * @file test_logger_rotation.c
 * @brief Size-based rotation test for the legacy logger.
 *
 * Compile with:
 *   gcc -Ifrailbox/include -o frailbox/tests/test_logger_rotation \
 *       frailbox/tests/test_logger_rotation.c frailbox/src/logger.c -lpthread
 *
 * Run with:
 *   ./frailbox/tests/test_logger_rotation
 */

#define _GNU_SOURCE
#define _DEFAULT_SOURCE

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>

#include "../include/logger.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define ASSERT_TRUE(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "ASSERT FAILED: %s\n", message); \
        return 1; \
    } \
} while (0)

static int file_exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

static long file_size(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0) {
        return -1;
    }
    return (long)st.st_size;
}

static void build_path(char *out, size_t out_size, const char *dir,
                       const char *name)
{
    snprintf(out, out_size, "%s/%s", dir, name);
}

static void cleanup_logs(const char *dir)
{
    char path[PATH_MAX];
    build_path(path, sizeof(path), dir, "frailbox.log");
    remove(path);
    for (int i = 1; i <= 4; i++) {
        snprintf(path, sizeof(path), "%s/frailbox.log.%d", dir, i);
        remove(path);
    }
    rmdir(dir);
}

int main(void)
{
    char temp_template[] = "/tmp/frailbox-log-rotation-XXXXXX";
    char *temp_dir = mkdtemp(temp_template);
    ASSERT_TRUE(temp_dir != NULL, "mkdtemp should create temp dir");

    char log_path[PATH_MAX];
    build_path(log_path, sizeof(log_path), temp_dir, "frailbox.log");

    ASSERT_TRUE(setenv("LOG_FILE", log_path, 1) == 0,
                "LOG_FILE env should be set");
    ASSERT_TRUE(setenv("LOG_LEVEL", "info", 1) == 0,
                "LOG_LEVEL env should be set");
    ASSERT_TRUE(setenv("LOG_NO_TIMESTAMPS", "1", 1) == 0,
                "LOG_NO_TIMESTAMPS env should be set");
    ASSERT_TRUE(setenv("LOG_ROTATE_MAX_BYTES", "300", 1) == 0,
                "LOG_ROTATE_MAX_BYTES env should be set");
    ASSERT_TRUE(setenv("LOG_ROTATE_FILES", "3", 1) == 0,
                "LOG_ROTATE_FILES env should be set");

    ASSERT_TRUE(log_init() == 0, "log_init should succeed");

    for (int i = 0; i < 80; i++) {
        LOG_INFO("rotation-retention-test-entry-%03d payload=%s",
                 i, "abcdefghijklmnopqrstuvwxyz");
    }

    log_shutdown();

    char rotated_1[PATH_MAX];
    char rotated_2[PATH_MAX];
    char rotated_3[PATH_MAX];
    char rotated_4[PATH_MAX];
    snprintf(rotated_1, sizeof(rotated_1), "%s.1", log_path);
    snprintf(rotated_2, sizeof(rotated_2), "%s.2", log_path);
    snprintf(rotated_3, sizeof(rotated_3), "%s.3", log_path);
    snprintf(rotated_4, sizeof(rotated_4), "%s.4", log_path);

    ASSERT_TRUE(file_exists(log_path), "active log should exist");
    ASSERT_TRUE(file_exists(rotated_1), "first rotated log should exist");
    ASSERT_TRUE(file_exists(rotated_2), "second rotated log should exist");
    ASSERT_TRUE(file_exists(rotated_3), "third rotated log should exist");
    ASSERT_TRUE(!file_exists(rotated_4), "fourth rotated log should not exist");

    ASSERT_TRUE(file_size(log_path) > 0, "active log should not be empty");
    ASSERT_TRUE(file_size(rotated_1) > 0, "rotated log 1 should not be empty");
    ASSERT_TRUE(file_size(rotated_2) > 0, "rotated log 2 should not be empty");
    ASSERT_TRUE(file_size(rotated_3) > 0, "rotated log 3 should not be empty");

    cleanup_logs(temp_dir);
    return 0;
}
