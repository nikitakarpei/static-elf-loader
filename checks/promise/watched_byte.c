#include "watched_byte.h"

bool is_within(struct watched_byte byte, uintptr_t start, size_t length) {
    return byte.address >= start && byte.address - start < length;
}

struct watched_byte reserved_empty_byte(struct watched_byte byte, int permissions) {
    byte.is_reserved = true;
    byte.contents = ZERO;
    byte.permissions = permissions;
    return byte;
}

struct watched_byte byte_copied_from_file(struct watched_byte byte, uint64_t file_position) {
    byte.contents = FILE_BYTE;
    byte.file_position = file_position;
    byte.processor_is_outdated = true;
    return byte;
}

struct watched_byte byte_known_to_processor(struct watched_byte byte) {
    byte.processor_is_outdated = false;
    return byte;
}

struct watched_byte byte_with_permissions(struct watched_byte byte, int permissions) {
    byte.permissions = permissions;
    return byte;
}
