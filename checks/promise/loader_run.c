/*
 * The pretend Linux does only what matters for the promise. The loader calls it
 * through functions whose parameters are fixed, so what Linux remembers between
 * two calls has to be a variable of this file. Nothing outside can see it.
 */
#include "loader_run.h"

#include <stdbool.h>
#include <sys/mman.h>
#include <unistd.h>

#include "chosen_by_cbmc.h"
#include "cbmc.h"
#include "real_loader.h"

#define PAGE_LENGTH 4096
#define MEMORY_END (1UL << 47)

static struct {
    const struct program_file *file;
    int amount_of_reads;
    struct started_program program;
} remembered_by_linux;

struct started_program start_with_loader(const struct program_file *file,
                                         struct starting_stack *stack, struct watched_byte byte) {
    remembered_by_linux.file = file;
    remembered_by_linux.amount_of_reads = 0;
    remembered_by_linux.program.byte = byte;
    start_real_loader(1, stack->arguments, stack->environment);
    return remembered_by_linux.program;
}

/* The loader reads the header first, the segment table second, then segments. */
ssize_t pread(int, void *destination, size_t length, off_t file_position) {
    if (read_fails()) {
        return failed_or_short_read_chosen_by_cbmc(length);
    }
    const struct program_file *file = remembered_by_linux.file;
    remembered_by_linux.amount_of_reads++;
    switch (remembered_by_linux.amount_of_reads) {
    case 1:
        promise(file_position == 0 && length == sizeof(Elf64_Ehdr),
                "the loader reads the whole header");
        *(Elf64_Ehdr *)destination = file->header;
        return length;
    case 2:
        promise(file_position == (off_t)file->header.e_phoff &&
                    length == file->header.e_phnum * sizeof(Elf64_Phdr),
                "the loader reads the whole segment table");
        *(struct segment_table *)destination = file->table;
        return length;
    default:
        return read_segment((uintptr_t)destination, length, file_position);
    }
}

bool read_fails(void) { return yes_or_no_chosen_by_cbmc(); }

ssize_t read_segment(uintptr_t start, size_t length, off_t file_position) {
    struct watched_byte byte = remembered_by_linux.program.byte;
    if (!is_within(byte, start, length)) {
        return length;
    }
    bool is_write_protected = !(byte.permissions & PROT_WRITE);
    if (is_write_protected) {
        return -1;
    }
    uint64_t distance = byte.address - start;
    remembered_by_linux.program.byte = byte_copied_from_file(byte, file_position + distance);
    return length;
}

long sysconf(int) { return PAGE_LENGTH; }

void *mmap(void *start, size_t length, int permissions, int flags, int, off_t) {
    promise(flags == (MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE),
            "the loader asks only for free, empty memory of its own");
    if (!are_possible_pages((uintptr_t)start, length) || linux_refuses()) {
        return MAP_FAILED;
    }
    struct watched_byte byte = remembered_by_linux.program.byte;
    if (!is_within(byte, (uintptr_t)start, length)) {
        return start;
    }
    bool is_taken = byte.belongs_to_loader || byte.is_reserved;
    if (is_taken) {
        return refusal_to_replace(start);
    }
    remembered_by_linux.program.byte = reserved_empty_byte(byte, permissions);
    return start;
}

bool linux_refuses(void) { return yes_or_no_chosen_by_cbmc(); }

bool are_possible_pages(uintptr_t start, size_t length) {
    return start % PAGE_LENGTH == 0 && length > 0 && start < MEMORY_END &&
           length <= MEMORY_END - start;
}

/* Linux before 4.17 does not refuse: it reserves pages somewhere else. */
void *refusal_to_replace(const void *start) {
    void *other_start = (void *)address_chosen_by_cbmc();
    consider_only(other_start != start);
    return linux_refuses() ? MAP_FAILED : other_start;
}

void __builtin___clear_cache(void *start, void *end) {
    size_t length = (uintptr_t)end - (uintptr_t)start;
    struct watched_byte byte = remembered_by_linux.program.byte;
    if (is_within(byte, (uintptr_t)start, length)) {
        remembered_by_linux.program.byte = byte_known_to_processor(byte);
    }
}

int mprotect(void *start, size_t length, int permissions) {
    if (linux_refuses()) {
        return -1;
    }
    struct watched_byte byte = remembered_by_linux.program.byte;
    if (is_within(byte, (uintptr_t)start, length)) {
        remembered_by_linux.program.byte = byte_with_permissions(byte, permissions);
    }
    return 0;
}

void remember_start(uintptr_t entry_address, uintptr_t stack_address) {
    remembered_by_linux.program.entry_address = entry_address;
    remembered_by_linux.program.stack_address = stack_address;
}

_Noreturn void _exit(int) {
    consider_only(false);
    while (true) {
    }
}
