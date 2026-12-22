/* The two things we say to CBMC. */
#pragma once

/* CBMC reports an error if it finds a case in which the statement is false. */
#define promise(statement, meaning) __CPROVER_assert(statement, meaning)

/* CBMC drops every case in which the condition is false. */
#define consider_only(condition) __CPROVER_assume(condition)
