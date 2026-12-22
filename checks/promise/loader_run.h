/* One run of the real loader on a pretend Linux: what goes in, what comes out. */
#pragma once

#include <elf.h>
#include <stdint.h>

#include "watched_byte.h"

#define MOST_SEGMENTS 16
#define AMOUNT_OF_FACTS 4

struct segment_table {
    Elf64_Phdr segments[MOST_SEGMENTS];
};

struct program_file {
    Elf64_Ehdr header;
    struct segment_table table;
};

/* One argument, one environment entry and four facts stand for any amount. */
struct starting_stack {
    uintptr_t argument_count;
    char *arguments[2];
    char *environment[2];
    Elf64_auxv_t facts[AMOUNT_OF_FACTS + 1];
};

struct started_program {
    uintptr_t entry_address;
    uintptr_t stack_address;
    struct watched_byte byte;
};

/*
 * Returns only if the loader starts the program. If the loader exits, nothing
 * was started, and CBMC drops the case. The loader changes the stack in place.
 */
struct started_program start_with_loader(const struct program_file *file,
                                         struct starting_stack *stack, struct watched_byte byte);
