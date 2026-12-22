/*
 * Everything that depends on the processor. C cannot say two things: forget the
 * instructions you remember from this memory, and continue as another program
 * on its stack. They are said here, to the processor, and nowhere else.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(__aarch64__)
#define PROCESSOR_ELF_MACHINE EM_AARCH64
#elif defined(__x86_64__)
#define PROCESSOR_ELF_MACHINE EM_X86_64
#else
#error "the loader does not know this processor"
#endif

static void forget_old_instructions(char *start, size_t length) {
    __builtin___clear_cache(start, start + length);
}

/*
 * C programs expect a function to call at their exit in one register, or zero
 * if there is none. The loader has none to give.
 */
static _Noreturn void continue_as_program(uintptr_t entry_address, uintptr_t stack_address) {
#if defined(__aarch64__)
    __asm__ volatile("mov sp, %[stack]\n"
                     "mov x0, xzr\n"
                     "br %[entry]\n"
                     :
                     : [stack] "r"(stack_address), [entry] "r"(entry_address)
                     : "x0", "memory");
#else
    __asm__ volatile("mov %[stack], %%rsp\n"
                     "xor %%edx, %%edx\n"
                     "jmp *%[entry]\n"
                     :
                     : [stack] "r"(stack_address), [entry] "r"(entry_address)
                     : "rdx", "memory");
#endif
    __builtin_unreachable();
}
