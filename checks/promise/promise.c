/*
 * The promise of the loader:
 *
 * 1. If it starts a program, it is exactly the program in the file, with the
 *    loader's own arguments and environment, and with no function to call at
 *    its exit.
 * 2. Otherwise it exits, and runs none of the program.
 * 3. It starts every program that has all of these traits, unless Linux refuses
 *    it memory or the file cannot be read at any position, as with a pipe:
 *    - it is a valid 64-bit ELF file
 *    - it is static: it needs no other file
 *    - it has a fixed address
 *    - it is built for this processor
 *    - its segment table has at most 16 entries, and is itself in a loaded segment
 *    - no loaded segment is empty, or has 2 GiB or more in the file
 *    - no two loaded segments share a memory page
 *    - no loaded segment is both writable and executable, and neither is the stack
 *    - the memory it asks for is free
 *
 * CBMC looks for a file that breaks points 1 and 2. It does not see the jump
 * into the program, or point 3. Both need starts of real programs.
 *
 * The statements below are about a program that was started. If the loader exits,
 * there is no such program, and CBMC drops the case.
 *
 * CBMC chooses the file, the stack, one byte of memory, one segment and one fact.
 * It tries every possible choice, so what holds for the chosen one holds for all.
 *
 * The facts on the stack are Linux's notes about the program it started: where
 * its segment table is, where it starts. Linux wrote them about the loader, so
 * the loader must rewrite these to describe the new program.
 */
#include "promise.h"

int main(void) {
    struct program_file file = program_file_chosen_by_cbmc();
    struct starting_stack stack_from_linux = stack_chosen_by_cbmc();
    struct watched_byte byte_before_start = untouched_byte_chosen_by_cbmc();

    struct starting_stack stack = stack_from_linux;
    struct started_program program = start_with_loader(&file, &stack, byte_before_start);

    promise_file_is_startable(&file.header);
    promise_segment_is_permitted(segment_chosen_by_cbmc_from(&file));
    promise_program_starts_at_its_entry(&program, &file.header, &stack);
    promise_loader_memory_is_untouched(program.byte);
    promise_no_file_byte_is_outside_segments(&file, program.byte);
    promise_memory_matches_segment(program.byte, segment_chosen_by_cbmc_from(&file));
    promise_program_gets_arguments_and_environment_of_loader(&stack, &stack_from_linux);
    promise_facts_on_stack_describe_program(&stack, &stack_from_linux, &file.header, program.byte);
}

void promise_file_is_startable(const Elf64_Ehdr *header) {
    promise(memcmp(header->e_ident, ELFMAG, SELFMAG) == 0, "the file is a program");
    promise(header->e_type == ET_EXEC, "the program has a fixed address");
    promise(header->e_machine == EXPECTED_PROCESSOR, "the program is for this processor");
    promise(header->e_phentsize == sizeof(Elf64_Phdr), "the segment table has the known format");
    promise(header->e_phnum >= 1 && header->e_phnum <= MOST_SEGMENTS,
            "the program has a permitted number of segments");
}

void promise_segment_is_permitted(Elf64_Phdr segment) {
    promise(segment.p_type != PT_INTERP, "the program needs no dynamic linker");
    promise(!(segment.p_type == PT_GNU_STACK && should_be_executable(segment)),
            "the program needs no executable stack");
    if (segment.p_type == PT_LOAD) {
        promise(!(should_be_writable(segment) && should_be_executable(segment)),
                "no segment is both writable and executable");
    }
}

bool should_be_writable(Elf64_Phdr segment) { return segment.p_flags & PF_W; }

bool should_be_executable(Elf64_Phdr segment) { return segment.p_flags & PF_X; }

void promise_program_starts_at_its_entry(const struct started_program *program,
                                         const Elf64_Ehdr *header,
                                         const struct starting_stack *stack) {
    promise(program->entry_address == header->e_entry, "the program starts at its beginning");
    promise(program->stack_address == (uintptr_t)stack,
            "the program gets the stack from its start");
}

void promise_loader_memory_is_untouched(struct watched_byte byte) {
    if (byte.belongs_to_loader) {
        promise(byte.contents == UNTOUCHED, "the loader does not overwrite itself");
    }
}

void promise_no_file_byte_is_outside_segments(const struct program_file *file,
                                              struct watched_byte byte) {
    if (!is_in_any_segment(byte, file)) {
        promise(byte.contents != FILE_BYTE, "no byte of the file is outside its segment");
    }
}

bool is_in_any_segment(struct watched_byte byte, const struct program_file *file) {
    for (size_t number = 0; number < file->header.e_phnum; number++) {
        if (is_in_segment(byte, file->table.segments[number])) {
            return true;
        }
    }
    return false;
}

bool is_in_segment(struct watched_byte byte, Elf64_Phdr segment) {
    return segment.p_type == PT_LOAD && is_within(byte, segment.p_vaddr, segment.p_memsz);
}

void promise_memory_matches_segment(struct watched_byte byte, Elf64_Phdr segment) {
    if (is_in_segment(byte, segment)) {
        promise_contents_match_segment(byte, segment);
        promise_permissions_match_segment(byte, segment);
    }
}

void promise_contents_match_segment(struct watched_byte byte, Elf64_Phdr segment) {
    uint64_t distance = byte.address - segment.p_vaddr;
    bool comes_from_file = distance < segment.p_filesz;
    if (comes_from_file) {
        promise(byte.contents == FILE_BYTE, "a byte of the file is in memory");
        promise(byte.file_position == segment.p_offset + distance,
                "it is the right byte of the file");
    } else {
        promise(byte.contents == ZERO, "the rest of a segment is zero");
    }
}

void promise_permissions_match_segment(struct watched_byte byte, Elf64_Phdr segment) {
    promise(is_readable(byte) == should_be_readable(segment),
            "memory is readable only if the file says so");
    promise(is_writable(byte) == should_be_writable(segment),
            "memory is writable only if the file says so");
    promise(is_executable(byte) == should_be_executable(segment),
            "memory is executable only if the file says so");
    if (should_be_executable(segment)) {
        promise(!byte.processor_is_outdated, "the processor sees new instructions");
    }
}

bool is_readable(struct watched_byte byte) { return byte.permissions & PROT_READ; }

bool is_writable(struct watched_byte byte) { return byte.permissions & PROT_WRITE; }

bool is_executable(struct watched_byte byte) { return byte.permissions & PROT_EXEC; }

bool should_be_readable(Elf64_Phdr segment) { return segment.p_flags & PF_R; }

void promise_program_gets_arguments_and_environment_of_loader(
        const struct starting_stack *stack, const struct starting_stack *stack_from_linux) {
    promise(stack->argument_count == stack_from_linux->argument_count,
            "the argument count is unchanged");
    promise(stack->arguments[0] == stack_from_linux->arguments[0] && stack->arguments[1] == NULL,
            "the arguments are unchanged");
    promise(stack->environment[0] == stack_from_linux->environment[0] &&
                stack->environment[1] == NULL,
            "the environment is unchanged");
}

void promise_facts_on_stack_describe_program(const struct starting_stack *stack,
                                             const struct starting_stack *stack_from_linux,
                                             const Elf64_Ehdr *header, struct watched_byte byte) {
    size_t number = fact_number_chosen_by_cbmc();
    promise_fact_on_stack_describes_program(stack->facts[number], stack_from_linux->facts[number],
                                            header, byte);
    promise(stack->facts[AMOUNT_OF_FACTS].a_type == AT_NULL, "the facts still end");
}

void promise_fact_on_stack_describes_program(Elf64_auxv_t fact, Elf64_auxv_t fact_from_linux,
                                             const Elf64_Ehdr *header, struct watched_byte byte) {
    uint64_t value = fact.a_un.a_val;
    promise(fact.a_type == fact_from_linux.a_type, "facts keep their order");
    switch (fact.a_type) {
    case AT_PHDR:
        promise_segment_table_is_in_memory_at(value, header, byte);
        break;
    case AT_PHNUM:
        promise(value == header->e_phnum, "the segment count is right");
        break;
    case AT_ENTRY:
        promise(value == header->e_entry, "the start address is right");
        break;
    default:
        promise(value == fact_from_linux.a_un.a_val, "other facts are unchanged");
    }
}

void promise_segment_table_is_in_memory_at(uintptr_t address, const Elf64_Ehdr *header,
                                           struct watched_byte byte) {
    if (byte.address == address) {
        promise(byte.contents == FILE_BYTE && byte.file_position == header->e_phoff,
                "the program finds its segment table where the stack says");
    }
}
