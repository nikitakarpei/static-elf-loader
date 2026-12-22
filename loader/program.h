/*
 * A program file in the Linux ELF format: what the loader reads from it, and
 * which programs it refuses.
 *
 * A function whose name begins with must or require does it, or exits.
 */
#pragma once

#include <elf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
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
