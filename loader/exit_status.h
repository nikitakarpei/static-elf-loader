/* The loader writes nothing: the exit status is all it says when it stops. */
#pragma once

enum exit_status {
    PROGRAM_UNREADABLE = 100,
    PROGRAM_REFUSED = 101,
    PROGRAM_NOT_PLACED = 102,
};
