/*
 * Puts the segments of a program at the addresses it was built for, each with
 * the permissions that its file asks for.
 */
#pragma once

#include <elf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>

#include "exit_status.h"
#include "processor.h"
#include "program.h"

struct page_range {
    char *start;
    size_t length;
};

static uintptr_t page_start_of(uintptr_t address, uintptr_t page_size) {
    return address - address % page_size;
}

static struct page_range pages_covering(const Elf64_Phdr *segment) {
    uintptr_t page_size = sysconf(_SC_PAGESIZE);
    uintptr_t start_address = page_start_of(segment->p_vaddr, page_size);
    uintptr_t last_address = segment->p_vaddr + segment->p_memsz - 1;
    uintptr_t end_address = page_start_of(last_address, page_size) + page_size;
    return (struct page_range){
        .start = (char *)start_address,
        .length = end_address - start_address,
    };
}

static int exact_empty_mapping_flags(void) {
    return MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE;
}

static void must_map_empty_pages(struct page_range pages) {
    void *mapped_start = mmap(pages.start, pages.length, PROT_READ | PROT_WRITE,
                              exact_empty_mapping_flags(), -1, 0);
    if (mapped_start != pages.start) {
        _exit(PROGRAM_NOT_PLACED);
    }
}

static void must_copy_segment(const struct program *program, const Elf64_Phdr *segment) {
    must_read(program->file, (void *)segment->p_vaddr, segment->p_filesz, segment->p_offset);
}

static bool is_readable(const Elf64_Phdr *segment) { return segment->p_flags & PF_R; }

static bool is_writable(const Elf64_Phdr *segment) { return segment->p_flags & PF_W; }

static int permissions_of(const Elf64_Phdr *segment) {
    int read_permission = is_readable(segment) ? PROT_READ : PROT_NONE;
    int write_permission = is_writable(segment) ? PROT_WRITE : PROT_NONE;
    int execute_permission = holds_instructions(segment) ? PROT_EXEC : PROT_NONE;
    return read_permission | write_permission | execute_permission;
}

static void must_set_permissions(struct page_range pages, const Elf64_Phdr *segment) {
    int protect_result = mprotect(pages.start, pages.length, permissions_of(segment));
    if (protect_result != 0) {
        _exit(PROGRAM_NOT_PLACED);
    }
}

static bool has_more_data_than_memory(const Elf64_Phdr *segment) {
    return segment->p_filesz > segment->p_memsz;
}

static bool runs_past_last_address(const Elf64_Phdr *segment) {
    return segment->p_vaddr + segment->p_memsz < segment->p_vaddr;
}

static bool has_writable_instructions(const Elf64_Phdr *segment) {
    return is_writable(segment) && holds_instructions(segment);
}

static void require_placeable(const Elf64_Phdr *segment) {
    if (has_more_data_than_memory(segment)) {
        _exit(PROGRAM_REFUSED);
    }
    if (runs_past_last_address(segment)) {
        _exit(PROGRAM_REFUSED);
    }
    if (has_writable_instructions(segment)) {
        _exit(PROGRAM_REFUSED);
    }
}

static void place_segment(const struct program *program, const Elf64_Phdr *segment) {
    require_placeable(segment);
    struct page_range pages = pages_covering(segment);
    must_map_empty_pages(pages);
    must_copy_segment(program, segment);
    if (holds_instructions(segment)) {
        make_processor_reread(pages.start, pages.length);
    }
    must_set_permissions(pages, segment);
}

static void place_in_memory(const struct program *program) {
    for (size_t segment_number = 0; segment_number < program->segment_count; segment_number++) {
        const Elf64_Phdr *segment = &program->segments[segment_number];
        if (belongs_in_memory(segment)) {
            place_segment(program, segment);
        }
    }
}
