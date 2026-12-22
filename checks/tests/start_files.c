/*
 * The first and only program of a small computer in QEMU. It gives test files
 * to the loader, reports how each one ended, and turns the computer off. The
 * reports go to the kernel log, which both processors print.
 */
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/reboot.h>
#include <sys/wait.h>
#include <unistd.h>

#define NOT_STARTED 99

static void send_output_to_kernel_log(void) {
    freopen("/dev/kmsg", "w", stdout);
    setvbuf(stdout, NULL, _IOLBF, BUFSIZ);
}

static char *arguments[] = {"loader", "one", "two", NULL};
static char *one_entry[] = {"FIRST=1", NULL};
static char *two_entries[] = {"FIRST=1", "SECOND=2", NULL};

static _Noreturn void become_loader_of(const char *file, char **environment) {
    int opened_file = open(file, O_RDONLY);
    dup2(opened_file, STDIN_FILENO);
    execve("/loader", arguments, environment);
    _exit(NOT_STARTED);
}

static int exit_status_of(const char *file, char **environment) {
    pid_t child = fork();
    if (child == 0) {
        become_loader_of(file, environment);
    }
    int ending;
    waitpid(child, &ending, 0);
    return WIFEXITED(ending) ? WEXITSTATUS(ending) : -WTERMSIG(ending);
}

static bool gives(int expected_status, const char *file, char **environment) {
    int status = exit_status_of(file, environment);
    bool is_expected = status == expected_status;
    printf("%s: %s gave %d\n", is_expected ? "ok" : "FAILED", file, status);
    return is_expected;
}

static bool all_tests_pass(void) {
    bool results[] = {
        gives(0, "/c_program", one_entry),
        gives(0, "/c_program", two_entries),
        gives(7, "/startable.elf", one_entry),
        gives(100, "/dev/null", one_entry),
        gives(101, "/more_data_than_memory.elf", one_entry),
        gives(101, "/size_wraps_around.elf", one_entry),
        gives(101, "/writable_instructions.elf", one_entry),
    };
    for (size_t number = 0; number < sizeof(results) / sizeof(results[0]); number++) {
        if (!results[number]) {
            return false;
        }
    }
    return true;
}

int main(void) {
    send_output_to_kernel_log();
    if (all_tests_pass()) {
        printf("all tests passed\n");
    }
    reboot(RB_POWER_OFF);
}
