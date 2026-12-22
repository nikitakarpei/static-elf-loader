/* Values that CBMC chooses. It tries all of them. */
#pragma once

#include <elf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#include "loader_run.h"
#include "watched_byte.h"

struct program_file program_file_chosen_by_cbmc(void);
struct starting_stack stack_chosen_by_cbmc(void);
struct watched_byte untouched_byte_chosen_by_cbmc(void);
Elf64_Phdr segment_chosen_by_cbmc_from(const struct program_file *file);
size_t fact_number_chosen_by_cbmc(void);

bool yes_or_no_chosen_by_cbmc(void);
uintptr_t address_chosen_by_cbmc(void);
ssize_t failed_or_short_read_chosen_by_cbmc(size_t length);
