/*
 * Linux gives every starting program a stack of slots, in this order: argument
 * count, arguments, empty, environment, empty, facts about the program. The new
 * program receives the loader's own stack, with the facts rewritten.
 */
#pragma once

#include <elf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "program.h"

static bool is_empty_slot(char *const *slot) { return *slot == NULL; }

static char **slot_after(char **slot) { return slot + 1; }

static char **end_of(char **environment) {
    char **slot = environment;
    while (!is_empty_slot(slot)) {
        slot = slot_after(slot);
    }
    return slot;
}

static Elf64_auxv_t *facts_after(char **environment) {
    char **empty_slot_after_environment = end_of(environment);
    return (Elf64_auxv_t *)slot_after(empty_slot_after_environment);
}

static bool is_end_of_facts(const Elf64_auxv_t *fact) { return fact->a_type == AT_NULL; }

static void rewrite_fact(Elf64_auxv_t *fact, const struct program *program) {
    if (fact->a_type == AT_PHDR) {
        fact->a_un.a_val = program->segment_table_address;
    }
    if (fact->a_type == AT_PHNUM) {
        fact->a_un.a_val = program->segment_count;
    }
    if (fact->a_type == AT_ENTRY) {
        fact->a_un.a_val = program->entry_address;
    }
}

static void rewrite_program_facts(char **environment, const struct program *program) {
    for (Elf64_auxv_t *fact = facts_after(environment); !is_end_of_facts(fact); fact++) {
        rewrite_fact(fact, program);
    }
}

static char **slot_before(char **slot) { return slot - 1; }

static uintptr_t stack_start_below(char **arguments) {
    char **argument_count_slot = slot_before(arguments);
    return (uintptr_t)argument_count_slot;
}
