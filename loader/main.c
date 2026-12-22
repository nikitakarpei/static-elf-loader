/*
 * Starts the program on standard input inside this process. Android refuses to
 * start a downloaded file, so the loader does that part of the system's work.
 */
#include <unistd.h>

#include "initial_stack.h"
#include "placement.h"
#include "processor.h"
#include "program.h"

int main(int, char **arguments, char **environment) {
    struct program program = read_program_from(STDIN_FILENO);
    place_in_memory(&program);
    rewrite_program_facts(environment, &program);
    continue_as_program(program.entry_address, stack_start_below(arguments));
}
