/*
 * A program file in the Linux ELF format: what the loader reads from it, and
 * how its parts reach the addresses the program was built for.
 *
 * A function whose name begins with must or require does it, or exits.
 */
#pragma once

#include <elf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "exit_status.h"
#include "processor.h"

#define SEGMENT_LIMIT 16

struct program {
    int file;
    uintptr_t entry_address;
    uintptr_t segment_table_address;
    Elf64_Phdr segments[SEGMENT_LIMIT];
    size_t segment_count;
};

struct page_range {
    char *start;
    size_t length;
};

static void must_read(int file, void *destination, size_t length, off_t offset) {
    ssize_t read_length = pread(file, destination, length, offset);
    if (read_length != (ssize_t)length) {
        _exit(PROGRAM_UNREADABLE);
    }
}

static Elf64_Ehdr read_header_from(int file) {
    Elf64_Ehdr header;
    must_read(file, &header, sizeof(header), 0);
    return header;
}

static void require_loadable(const Elf64_Ehdr *header) {
    bool is_elf_file = memcmp(header->e_ident, ELFMAG, SELFMAG) == 0;
    bool is_fixed_address_program = header->e_type == ET_EXEC;
    bool is_for_this_processor = header->e_machine == PROCESSOR_ELF_MACHINE;
    bool segment_table_fits =
        header->e_phentsize == sizeof(Elf64_Phdr) && header->e_phnum <= SEGMENT_LIMIT;
    bool is_loadable =
        is_elf_file && is_fixed_address_program && is_for_this_processor && segment_table_fits;
    if (!is_loadable) {
        _exit(PROGRAM_REFUSED);
    }
}

static bool holds_instructions(const Elf64_Phdr *segment) { return segment->p_flags & PF_X; }

static bool names_dynamic_linker(const Elf64_Phdr *segment) { return segment->p_type == PT_INTERP; }

static bool is_executable_stack(const Elf64_Phdr *segment) {
    return segment->p_type == PT_GNU_STACK && holds_instructions(segment);
}

static void require_supported_segments(const struct program *program) {
    for (size_t segment_number = 0; segment_number < program->segment_count; segment_number++) {
        const Elf64_Phdr *segment = &program->segments[segment_number];
        if (names_dynamic_linker(segment)) {
            _exit(PROGRAM_REFUSED);
        }
        if (is_executable_stack(segment)) {
            _exit(PROGRAM_REFUSED);
        }
    }
}

static bool belongs_in_memory(const Elf64_Phdr *segment) { return segment->p_type == PT_LOAD; }

static bool holds_file_position(const Elf64_Phdr *segment, uint64_t file_position) {
    return file_position >= segment->p_offset &&
           file_position - segment->p_offset < segment->p_filesz;
}

static uintptr_t require_address_of(uint64_t file_position, const struct program *program) {
    for (size_t segment_number = 0; segment_number < program->segment_count; segment_number++) {
        const Elf64_Phdr *segment = &program->segments[segment_number];
        if (belongs_in_memory(segment) && holds_file_position(segment, file_position)) {
            return segment->p_vaddr + (file_position - segment->p_offset);
        }
    }
    _exit(PROGRAM_REFUSED);
}

static struct program read_program_from(int file) {
    Elf64_Ehdr header = read_header_from(file);
    require_loadable(&header);
    struct program program = {
        .file = file,
        .entry_address = header.e_entry,
        .segment_count = header.e_phnum,
    };
    must_read(file, program.segments, header.e_phnum * sizeof(Elf64_Phdr), header.e_phoff);
    require_supported_segments(&program);
    program.segment_table_address = require_address_of(header.e_phoff, &program);
    return program;
}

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
