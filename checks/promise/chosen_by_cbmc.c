/* A variable without a value is how CBMC is told to try every value. */
#include "chosen_by_cbmc.h"

#include <sys/mman.h>

#include "cbmc.h"

struct program_file program_file_chosen_by_cbmc(void) {
    struct program_file file;
    return file;
}

struct starting_stack stack_chosen_by_cbmc(void) {
    struct starting_stack stack;
    consider_only(stack.arguments[0] != NULL && stack.arguments[1] == NULL);
    consider_only(stack.environment[0] != NULL && stack.environment[1] == NULL);
    for (size_t number = 0; number < AMOUNT_OF_FACTS; number++) {
        consider_only(stack.facts[number].a_type != AT_NULL);
    }
    consider_only(stack.facts[AMOUNT_OF_FACTS].a_type == AT_NULL);
    return stack;
}

struct watched_byte untouched_byte_chosen_by_cbmc(void) {
    bool belongs_to_loader = yes_or_no_chosen_by_cbmc();
    return (struct watched_byte){
        .address = address_chosen_by_cbmc(),
        .belongs_to_loader = belongs_to_loader,
        .contents = UNTOUCHED,
        .permissions = belongs_to_loader ? PROT_READ | PROT_WRITE : PROT_NONE,
    };
}

Elf64_Phdr segment_chosen_by_cbmc_from(const struct program_file *file) {
    size_t number;
    consider_only(number < file->header.e_phnum && number < MOST_SEGMENTS);
    return file->table.segments[number];
}

size_t fact_number_chosen_by_cbmc(void) {
    size_t number;
    consider_only(number < AMOUNT_OF_FACTS);
    return number;
}

bool yes_or_no_chosen_by_cbmc(void) {
    bool answer;
    return answer;
}

uintptr_t address_chosen_by_cbmc(void) {
    uintptr_t address;
    return address;
}

/* A failed read returns -1. A file that ends early gives fewer bytes than asked. */
ssize_t failed_or_short_read_chosen_by_cbmc(size_t length) {
    ssize_t read_length;
    consider_only(read_length >= -1 && read_length < (ssize_t)length);
    return read_length;
}
