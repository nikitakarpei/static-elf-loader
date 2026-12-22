/*
 * One byte of memory. CBMC chooses its address, and we follow what happens to
 * it. Each function that returns a byte takes the byte as it was, and returns
 * the same byte in the state that the function is named after.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum contents { UNTOUCHED, ZERO, FILE_BYTE };

struct watched_byte {
    uintptr_t address;
    bool belongs_to_loader;
    bool is_reserved;
    enum contents contents;
    uint64_t file_position;
    int permissions;
    bool processor_is_outdated;
};

bool is_within(struct watched_byte byte, uintptr_t start, size_t length);

struct watched_byte reserved_empty_byte(struct watched_byte byte, int permissions);
struct watched_byte byte_copied_from_file(struct watched_byte byte, uint64_t file_position);
struct watched_byte byte_known_to_processor(struct watched_byte byte);
struct watched_byte byte_with_permissions(struct watched_byte byte, int permissions);
