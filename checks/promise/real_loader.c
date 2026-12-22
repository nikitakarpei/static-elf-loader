/* The loader itself, unchanged, except that its jump is only remembered. */
#include "real_loader.h"

#include "processor.h"

#define continue_as_program remember_start
#define main start_real_loader
#include "main.c"
