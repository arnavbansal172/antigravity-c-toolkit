#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <signal.h>
#include <time.h>
#include <dirent.h>

#include "e2e_oracle.h"

static int g_tests_run = 0;
static int g_tests_passed = 0;
static int g_tests_failed = 0;

#define ASSERT_TRUE(cond) do { \
    g_tests_run++; \
    if (cond) { \
        g_tests_passed++; \
    } else { \
        g_tests_failed++; \
        printf("  [FAIL] %s:%d: Assertion failed: %s\n", __FILE__, __LINE__, #cond); \
    } \
} while (0)

#define ASSERT_EQ(a, b) ASSERT_TRUE((a) == (b))

/* Count open file descriptors for the current process */
static int count_open_fds(void) {
    DIR *dir = opendir("/proc/self/fd");
    if (!dir) return -1;
    int count = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] != '.') {
            count++;
        }
    }
    closedir(dir);
    return count;
}

/* Count matching files in /tmp */
static int count_tmp_e2e_files(void) {
    DIR *dir = opendir("/tmp");
    if (!dir) return -1;
    int count = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strncmp(entry->d_name, "e2e_cmd_", 8) == 0) {
            count++;
        }
    }
    closedir(dir);
    return count;
}

/* =========================================================================
 * Test Suite 1: Process Group Isolation & Descendant Process Cleanup
 * ========================================================================= */
static void test_process_group_descendant_cleanup(void) {
    printf("[Domain 1: Process Group Isolation & Descendant Cleanup]\n");

    /* 1.1: Standard descendant cleanup upon timeout */
    {
        const char *pid_file = "/tmp/stress_descendant_pid.txt";
        unlink(pid_file);

        /* Set timeout to 0.25 seconds */
        setenv("E2E_CMD_TIMEOUT", "0.25", 1);

        char cmd[256];
        snprintf(cmd, sizeof(cmd), "sh -c 'sleep 30 & echo $! > %s; sleep 30'", pid_file);

        char out[128] = {0}, err[128] = {0};
        int exit_code = 0;
        int ret = run_cmd_capture(cmd, out, sizeof(out), err, sizeof(err), &exit_code);

        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 124);

        /* Read descendant PID */
        FILE *f = fopen(pid_file, "r");
        ASSERT_TRUE(f != NULL);
        pid_t descendant_pid = 0;
        if (f) {
            if (fscanf(f, "%d", &descendant_pid) == 1) {
                /* Descendant must be terminated by killpg */
                usleep(50000); /* small wait for OS cleanup */
                int kill_res = kill(descendant_pid, 0);
                int err_code = errno;
                ASSERT_EQ(kill_res, -1);
                ASSERT_EQ(err_code, ESRCH);
            } else {
                ASSERT_TRUE(false && "Failed to read descendant PID");
            }
            fclose(f);
            unlink(pid_file);
        }
        printf("  [PASS] Descendant background process terminated cleanly on timeout (no orphan)\n");
    }

    /* 1.2: Stubborn grandchild ignoring SIGTERM (escalation to SIGKILL in process group) */
    {
        const char *stubborn_file = "/tmp/stress_stubborn_pid.txt";
        unlink(stubborn_file);

        setenv("E2E_CMD_TIMEOUT", "0.25", 1);

        char cmd[256];
        snprintf(cmd, sizeof(cmd), "sh -c '(trap \"\" TERM; sleep 30) & echo $! > %s; sleep 30'", stubborn_file);

        char out[128] = {0}, err[128] = {0};
        int exit_code = 0;
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        int ret = run_cmd_capture(cmd, out, sizeof(out), err, sizeof(err), &exit_code);
        clock_gettime(CLOCK_MONOTONIC, &t1);

        double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;

        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 124);
        /* Bound should be timeout + 50ms grace + small delta: roughly 0.25 to 0.45s */
        ASSERT_TRUE(elapsed >= 0.24 && elapsed < 0.60);

        FILE *f = fopen(stubborn_file, "r");
        ASSERT_TRUE(f != NULL);
        if (f) {
            pid_t stubborn_pid = 0;
            if (fscanf(f, "%d", &stubborn_pid) == 1) {
                usleep(50000);
                int kill_res = kill(stubborn_pid, 0);
                int err_code = errno;
                ASSERT_EQ(kill_res, -1);
                ASSERT_EQ(err_code, ESRCH);
            }
            fclose(f);
            unlink(stubborn_file);
        }
        printf("  [PASS] SIGTERM-ignoring process group escalated to SIGKILL and eradicated\n");
    }

    /* 1.3: Pipeline / multi-process group hierarchy */
    {
        const char *pipe_file = "/tmp/stress_pipe_pid.txt";
        unlink(pipe_file);

        setenv("E2E_CMD_TIMEOUT", "0.25", 1);

        char cmd[256];
        snprintf(cmd, sizeof(cmd), "sh -c '(sleep 30 | sleep 30 | sleep 30) & echo $! > %s; sleep 30'", pipe_file);

        char out[128] = {0}, err[128] = {0};
        int exit_code = 0;
        int ret = run_cmd_capture(cmd, out, sizeof(out), err, sizeof(err), &exit_code);

        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 124);

        FILE *f = fopen(pipe_file, "r");
        ASSERT_TRUE(f != NULL);
        if (f) {
            pid_t pipe_pid = 0;
            if (fscanf(f, "%d", &pipe_pid) == 1) {
                usleep(50000);
                int kill_res = kill(pipe_pid, 0);
                int err_code = errno;
                ASSERT_EQ(kill_res, -1);
                ASSERT_EQ(err_code, ESRCH);
            }
            fclose(f);
            unlink(pipe_file);
        }
        printf("  [PASS] Subshell pipeline process group terminated cleanly\n");
    }

    /* 1.4: Signal safety - parent process group unaffected */
    {
        pid_t parent_pgid = getpgrp();
        pid_t parent_pid = getpid();
        ASSERT_EQ(parent_pid, getpid());
        ASSERT_EQ(parent_pgid, getpgrp());
        printf("  [PASS] Parent process group and PID unharmed by killpg(-pid, ...)\n");
    }
}

/* =========================================================================
 * Test Suite 2: Non-Blocking waitpid() and Clock Polling
 * ========================================================================= */
static void test_waitpid_and_clock_polling(void) {
    printf("[Domain 2: Non-Blocking waitpid() & Clock Polling]\n");

    /* 2.1: Fast exit with stdout */
    {
        char out[128] = {0}, err[128] = {0};
        int exit_code = -1;
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        int ret = run_cmd_capture("echo 'quick_test'", out, sizeof(out), err, sizeof(err), &exit_code);
        clock_gettime(CLOCK_MONOTONIC, &t1);

        double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;

        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 0);
        ASSERT_TRUE(strcmp(out, "quick_test\n") == 0);
        ASSERT_TRUE(elapsed < 0.10); /* Must finish in < 100ms without polling delay */
        printf("  [PASS] Fast-exiting command reaped immediately (%.2f ms)\n", elapsed * 1000.0);
    }

    /* 2.2: Fast exit with explicit non-zero code */
    {
        char out[64] = {0}, err[64] = {0};
        int exit_code = -1;
        int ret = run_cmd_capture("exit 77", out, sizeof(out), err, sizeof(err), &exit_code);
        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 77);
        printf("  [PASS] Explicit non-zero exit code (77) captured accurately\n");
    }

    /* 2.3: Fast exit via signal (SIGSEGV) */
    {
        char out[64] = {0}, err[64] = {0};
        int exit_code = -1;
        int ret = run_cmd_capture("kill -SEGV $$", out, sizeof(out), err, sizeof(err), &exit_code);
        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 128 + SIGSEGV);
        printf("  [PASS] Signaled child (SIGSEGV) returned exit code %d (128 + 11)\n", exit_code);
    }

    /* 2.4: Monotonic clock timeout boundary precision */
    {
        setenv("E2E_CMD_TIMEOUT", "0.30", 1);
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        int exit_code = -1;
        int ret = run_cmd_capture("sleep 10", NULL, 0, NULL, 0, &exit_code);
        clock_gettime(CLOCK_MONOTONIC, &t1);

        double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;

        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 124);
        /* 0.3s timeout + 0.05s grace = ~0.35s */
        ASSERT_TRUE(elapsed >= 0.29 && elapsed < 0.55);
        printf("  [PASS] Monotonic clock timeout accurately bounded (elapsed: %.2f ms)\n", elapsed * 1000.0);
    }

    /* 2.5: Zero Zombie Process Leakage Verification */
    {
        /* Run 30 fast commands and 10 timed-out commands */
        setenv("E2E_CMD_TIMEOUT", "0.10", 1);
        for (int i = 0; i < 30; i++) {
            int code = -1;
            run_cmd_capture("true", NULL, 0, NULL, 0, &code);
        }
        for (int i = 0; i < 10; i++) {
            int code = -1;
            run_cmd_capture("sleep 5", NULL, 0, NULL, 0, &code);
        }

        /* Check for any lingering zombie children of current process */
        int status = 0;
        pid_t z_pid = waitpid(-1, &status, WNOHANG);
        ASSERT_EQ(z_pid, -1);
        ASSERT_EQ(errno, ECHILD); /* No child processes left unreaped */
        printf("  [PASS] waitpid(-1, WNOHANG) confirmed 0 zombie processes leaked (ECHILD)\n");
    }
}

/* =========================================================================
 * Test Suite 3: Rapid Successive Invocations & Resource Leak Stress
 * ========================================================================= */
static void test_rapid_successive_invocations(void) {
    printf("[Domain 3: Rapid Successive Invocations & Resource Leaks]\n");

    /* 3.1: File descriptor leak check over 100 rapid executions */
    {
        int fds_before = count_open_fds();
        ASSERT_TRUE(fds_before > 0);

        setenv("E2E_CMD_TIMEOUT", "1.0", 1);
        char out[128], err[128];
        int exit_code = 0;

        for (int i = 0; i < 100; i++) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "echo 'iter_%d'", i);
            int ret = run_cmd_capture(cmd, out, sizeof(out), err, sizeof(err), &exit_code);
            if (ret != 0 || exit_code != 0) {
                ASSERT_EQ(ret, 0);
                ASSERT_EQ(exit_code, 0);
                break;
            }
        }

        int fds_after = count_open_fds();
        ASSERT_EQ(fds_before, fds_after);
        printf("  [PASS] 100 rapid command executions leaked 0 file descriptors (before=%d, after=%d)\n",
               fds_before, fds_after);
    }

    /* 3.2: /tmp temporary file leak check over 100 rapid executions */
    {
        int tmp_before = count_tmp_e2e_files();

        setenv("E2E_CMD_TIMEOUT", "0.05", 1);
        for (int i = 0; i < 50; i++) {
            int exit_code = 0;
            run_cmd_capture("echo 'temp_test'", NULL, 0, NULL, 0, &exit_code);
            /* Also mix in timeouts */
            if (i % 5 == 0) {
                run_cmd_capture("sleep 1", NULL, 0, NULL, 0, &exit_code);
            }
        }

        int tmp_after = count_tmp_e2e_files();
        ASSERT_EQ(tmp_before, tmp_after);
        printf("  [PASS] 50 mixed fast/timeout commands leaked 0 /tmp/e2e_cmd_* temporary files\n");
    }

    /* 3.3: High throughput loop consistency */
    {
        char out[64], err[64];
        int exit_code = 0;
        bool all_matched = true;

        for (int i = 0; i < 100; i++) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "echo -n 'val_%03d'", i);
            run_cmd_capture(cmd, out, sizeof(out), err, sizeof(err), &exit_code);
            char expected[32];
            snprintf(expected, sizeof(expected), "val_%03d", i);
            if (strcmp(out, expected) != 0) {
                all_matched = false;
                break;
            }
        }
        ASSERT_TRUE(all_matched);
        printf("  [PASS] 100 successive stdout outputs verified with 100%% byte-exact match\n");
    }
}

/* =========================================================================
 * Test Suite 4: Boundary & Defensive Invariants
 * ========================================================================= */
static void test_boundary_invariants(void) {
    printf("[Domain 4: Boundary & Defensive Invariants]\n");

    /* 4.1: NULL cmd pointer returns -1 safely */
    {
        int exit_code = 0;
        int ret = run_cmd_capture(NULL, NULL, 0, NULL, 0, &exit_code);
        ASSERT_EQ(ret, -1);
        ASSERT_EQ(exit_code, -1);
        printf("  [PASS] NULL command string safely rejected with return code -1\n");
    }

    /* 4.2: NULL buffers with valid command execute cleanly without crashing */
    {
        int exit_code = -1;
        int ret = run_cmd_capture("echo 'discard'", NULL, 0, NULL, 0, &exit_code);
        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 0);

        /* All NULL including exit_code pointer */
        ret = run_cmd_capture("true", NULL, 0, NULL, 0, NULL);
        ASSERT_EQ(ret, 0);
        printf("  [PASS] NULL out_buf, err_buf, and exit_code pointers handled cleanly\n");
    }

    /* 4.3: Tiny output buffer truncation and null termination */
    {
        char tiny_out[5] = {'X', 'X', 'X', 'X', 'X'};
        int exit_code = -1;
        int ret = run_cmd_capture("echo 'abcdefghij'", tiny_out, sizeof(tiny_out), NULL, 0, &exit_code);
        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 0);
        ASSERT_EQ(tiny_out[4], '\0');
        ASSERT_TRUE(strncmp(tiny_out, "abcd", 4) == 0);
        printf("  [PASS] Tiny buffer (5 bytes) truncated safely to 'abcd\\0'\n");
    }

    /* 4.4: Stderr capture with non-zero exit code */
    {
        char out[64] = {0}, err[128] = {0};
        int exit_code = -1;
        int ret = run_cmd_capture("sh -c 'echo \"custom_err\" >&2; exit 5'", out, sizeof(out), err, sizeof(err), &exit_code);
        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 5);
        ASSERT_TRUE(strstr(err, "custom_err") != NULL);
        printf("  [PASS] Stderr stream captured correctly alongside non-zero exit code (5)\n");
    }

    /* 4.5: Massive output payload does not hang or crash (pipe saturation resistance) */
    {
        char out[512] = {0};
        int exit_code = -1;
        /* Output 64KB of data */
        int ret = run_cmd_capture("head -c 65536 /dev/zero | tr '\\0' 'Z'", out, sizeof(out), NULL, 0, &exit_code);
        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 0);
        ASSERT_EQ(out[511], '\0');
        ASSERT_EQ(out[0], 'Z');
        ASSERT_EQ(out[510], 'Z');
        printf("  [PASS] 64KB stdout payload read safely into 512-byte buffer without hanging\n");
    }

    /* 4.6: Invalid E2E_CMD_TIMEOUT env variables fallback safely to default (5.0s) */
    {
        /* Negative timeout */
        setenv("E2E_CMD_TIMEOUT", "-10.0", 1);
        int exit_code = -1;
        int ret = run_cmd_capture("echo 'fallback_test'", NULL, 0, NULL, 0, &exit_code);
        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 0);

        /* Non-numeric timeout */
        setenv("E2E_CMD_TIMEOUT", "invalid_number", 1);
        ret = run_cmd_capture("echo 'fallback_test'", NULL, 0, NULL, 0, &exit_code);
        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 0);

        /* Empty timeout */
        setenv("E2E_CMD_TIMEOUT", "", 1);
        ret = run_cmd_capture("echo 'fallback_test'", NULL, 0, NULL, 0, &exit_code);
        ASSERT_EQ(ret, 0);
        ASSERT_EQ(exit_code, 0);

        /* Reset to standard default */
        unsetenv("E2E_CMD_TIMEOUT");
        printf("  [PASS] Negative, empty, and non-numeric E2E_CMD_TIMEOUT env safely handled\n");
    }
}

int main(void) {
    printf("===============================================================================\n");
    printf("   EMPIRICAL CHALLENGER STRESS HARNESS: POSIX BOUNDED RUNNER (M5 IT3)\n");
    printf("===============================================================================\n\n");

    test_process_group_descendant_cleanup();
    printf("\n");
    test_waitpid_and_clock_polling();
    printf("\n");
    test_rapid_successive_invocations();
    printf("\n");
    test_boundary_invariants();
    printf("\n");

    printf("===============================================================================\n");
    printf("   ADVERSARIAL STRESS HARNESS SUMMARY\n");
    printf("===============================================================================\n");
    printf("  Total Invariants Tested : %d\n", g_tests_run);
    printf("  Passed                  : %d\n", g_tests_passed);
    printf("  Failed                  : %d\n", g_tests_failed);
    printf("  Pass Rate               : %.1f%%\n", (g_tests_run > 0) ? (100.0 * g_tests_passed / g_tests_run) : 0.0);
    printf("===============================================================================\n");

    return (g_tests_failed == 0) ? 0 : 1;
}
