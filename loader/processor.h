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

static _Noreturn void continue_as_program(uintptr_t entry_address, uintptr_t stack_address) {
#if defined(__aarch64__)
    register uintptr_t entry_address_safe_from_erasing __asm__("x16") = entry_address;
    __asm__ volatile("mov sp, %[stack]\n"
                     "mov x0, xzr\n"
                     "mov x1, xzr\n"
                     "mov x2, xzr\n"
                     "mov x3, xzr\n"
                     "mov x4, xzr\n"
                     "mov x5, xzr\n"
                     "mov x6, xzr\n"
                     "mov x7, xzr\n"
                     "mov x8, xzr\n"
                     "mov x9, xzr\n"
                     "mov x10, xzr\n"
                     "mov x11, xzr\n"
                     "mov x12, xzr\n"
                     "mov x13, xzr\n"
                     "mov x14, xzr\n"
                     "mov x15, xzr\n"
                     "mov x17, xzr\n"
                     "mov x18, xzr\n"
                     "mov x19, xzr\n"
                     "mov x20, xzr\n"
                     "mov x21, xzr\n"
                     "mov x22, xzr\n"
                     "mov x23, xzr\n"
                     "mov x24, xzr\n"
                     "mov x25, xzr\n"
                     "mov x26, xzr\n"
                     "mov x27, xzr\n"
                     "mov x28, xzr\n"
                     "mov x29, xzr\n"
                     "mov x30, xzr\n"
                     ".irp number, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, "
                     "16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31\n"
                     "movi v\\number\\().2d, #0\n"
                     ".endr\n"
                     "br %[entry]\n"
                     :
                     : [stack] "r"(stack_address), [entry] "r"(entry_address_safe_from_erasing)
                     : "memory");
#else
    __asm__ volatile("mov %[stack], %%rsp\n"
                     "push %[entry]\n"
                     "xor %%eax, %%eax\n"
                     "xor %%ebx, %%ebx\n"
                     "xor %%ecx, %%ecx\n"
                     "xor %%edx, %%edx\n"
                     "xor %%esi, %%esi\n"
                     "xor %%edi, %%edi\n"
                     "xor %%ebp, %%ebp\n"
                     "xor %%r8d, %%r8d\n"
                     "xor %%r9d, %%r9d\n"
                     "xor %%r10d, %%r10d\n"
                     "xor %%r11d, %%r11d\n"
                     "xor %%r12d, %%r12d\n"
                     "xor %%r13d, %%r13d\n"
                     "xor %%r14d, %%r14d\n"
                     "xor %%r15d, %%r15d\n"
                     ".irp number, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15\n"
                     "xorps %%xmm\\number, %%xmm\\number\n"
                     ".endr\n"
                     "ret\n"
                     :
                     : [stack] "r"(stack_address), [entry] "r"(entry_address)
                     : "memory");
#endif
    __builtin_unreachable();
}
