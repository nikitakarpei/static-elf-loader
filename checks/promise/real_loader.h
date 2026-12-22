/* Where the real loader and the pretend Linux meet. */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

int start_real_loader(int argument_count, char **arguments, char **environment);

/* The loader calls this in place of its jump into the program. */
void remember_start(uintptr_t entry_address, uintptr_t stack_address);

bool read_fails(void);
ssize_t read_segment(uintptr_t start, size_t length, off_t file_position);
bool linux_refuses(void);
bool are_possible_pages(uintptr_t start, size_t length);
void *refusal_to_replace(const void *start);
