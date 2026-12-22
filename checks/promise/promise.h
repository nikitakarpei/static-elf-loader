/* The parts of the promise, in the order in which promise.c states them. */
#pragma once

#include <elf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>

#include "chosen_by_cbmc.h"
#include "cbmc.h"
#include "loader_run.h"
#include "watched_byte.h"

void promise_file_is_startable(const Elf64_Ehdr *header);
void promise_segment_is_permitted(Elf64_Phdr segment);
bool should_be_writable(Elf64_Phdr segment);
bool should_be_executable(Elf64_Phdr segment);
void promise_program_starts_at_its_entry(const struct started_program *program,
                                         const Elf64_Ehdr *header,
                                         const struct starting_stack *stack);
void promise_loader_memory_is_untouched(struct watched_byte byte);
void promise_no_file_byte_is_outside_segments(const struct program_file *file,
                                              struct watched_byte byte);
bool is_in_any_segment(struct watched_byte byte, const struct program_file *file);
bool is_in_segment(struct watched_byte byte, Elf64_Phdr segment);
void promise_memory_matches_segment(struct watched_byte byte, Elf64_Phdr segment);
void promise_contents_match_segment(struct watched_byte byte, Elf64_Phdr segment);
void promise_permissions_match_segment(struct watched_byte byte, Elf64_Phdr segment);
bool is_readable(struct watched_byte byte);
bool is_writable(struct watched_byte byte);
bool is_executable(struct watched_byte byte);
bool should_be_readable(Elf64_Phdr segment);
void promise_program_gets_arguments_and_environment_of_loader(
        const struct starting_stack *stack, const struct starting_stack *stack_from_linux);
void promise_facts_on_stack_describe_program(const struct starting_stack *stack,
                                             const struct starting_stack *stack_from_linux,
                                             const Elf64_Ehdr *header, struct watched_byte byte);
void promise_fact_on_stack_describes_program(Elf64_auxv_t fact, Elf64_auxv_t fact_from_linux,
                                             const Elf64_Ehdr *header, struct watched_byte byte);
void promise_segment_table_is_in_memory_at(uintptr_t address, const Elf64_Ehdr *header,
                                           struct watched_byte byte);
