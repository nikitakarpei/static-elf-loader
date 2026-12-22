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

static void report_to_kernel_log(void) {
    freopen("/dev/kmsg", "w", stdout);
    setvbuf(stdout, NULL, _IOLBF, BUFSIZ);
}

static _Noreturn void become_loader_of(const char *loader, const char *file) {
    int opened_file = open(file, O_RDONLY);
    dup2(opened_file, STDIN_FILENO);
    execl(loader, loader, (char *)NULL);
    _exit(NOT_STARTED);
}

static int exit_status_of(const char *loader, const char *file) {
    pid_t child = fork();
    if (child == 0) {
        become_loader_of(loader, file);
    }
    int ending;
    waitpid(child, &ending, 0);
    return WIFEXITED(ending) ? WEXITSTATUS(ending) : -WTERMSIG(ending);
}

static bool gives(int expected_status, const char *loader, const char *file) {
    int status = exit_status_of(loader, file);
    bool is_expected = status == expected_status;
    printf("%s: %s gave %d to %s\n", is_expected ? "ok" : "FAILED", file, status, loader);
    return is_expected;
}

static bool all_tests_pass(void) {
    bool results[] = {
        gives(0, "/loader", "/clean_registers"),
        gives(0, "/fills_registers.loader", "/clean_registers"),
        gives(1, "/leaves_a_register.loader", "/clean_registers"),
        gives(1, "/leaves_a_vector_register.loader", "/clean_registers"),
        gives(7, "/loader", "/startable.elf"),
        gives(101, "/loader", "/more_data_than_memory.elf"),
        gives(101, "/loader", "/size_wraps_around.elf"),
        gives(101, "/loader", "/writable_instructions.elf"),
    };
    for (size_t number = 0; number < sizeof(results) / sizeof(results[0]); number++) {
        if (!results[number]) {
            return false;
        }
    }
    return true;
}

int main(void) {
    report_to_kernel_log();
    if (all_tests_pass()) {
        printf("all tests passed\n");
    }
    reboot(RB_POWER_OFF);
}
