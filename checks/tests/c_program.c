/*
 * An ordinary C program, which checks what the loader gave it. Its exit status
 * is zero, or the number of the first check that failed.
 */
#include <elf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/auxv.h>

extern const Elf64_Ehdr __ehdr_start;
extern void _start(void);

static char zeroed_data[100000];
static _Thread_local int thread_data = 42;

static bool has_arguments(int count, char **arguments) {
    return count == 3 && strcmp(arguments[1], "one") == 0 && strcmp(arguments[2], "two") == 0;
}

static bool has_environment(char **environment) {
    return environment[0] != NULL && strcmp(environment[0], "FIRST=1") == 0;
}

static bool finds_itself(void) {
    uintptr_t segment_table = (uintptr_t)&__ehdr_start + __ehdr_start.e_phoff;
    return getauxval(AT_PHDR) == segment_table && getauxval(AT_PHNUM) == __ehdr_start.e_phnum &&
           getauxval(AT_ENTRY) == (uintptr_t)_start;
}

static bool is_zeroed(const char *data, size_t length) {
    for (size_t position = 0; position < length; position++) {
        if (data[position] != 0) {
            return false;
        }
    }
    return true;
}

int main(int argument_count, char **arguments, char **environment) {
    bool results[] = {
        has_arguments(argument_count, arguments),
        has_environment(environment),
        finds_itself(),
        is_zeroed(zeroed_data, sizeof(zeroed_data)),
        thread_data == 42,
    };
    for (size_t number = 0; number < sizeof(results) / sizeof(results[0]); number++) {
        if (!results[number]) {
            return number + 1;
        }
    }
    return 0;
}
