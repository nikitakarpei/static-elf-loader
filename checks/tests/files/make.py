"""Writes the test files. Each program exits with the number in its data segment, plus the
register that must be zero because the program gets no function to call at its exit."""
import pathlib
import struct

PAGE = 0x1000
READ, READ_WRITE, READ_EXECUTE, ALL = 4, 6, 5, 7
HEADERS, DATA, CODE = 0x3F0000, 0x401000, 0x402000
PT_LOAD = 1

EXIT_WITH_DATA_ON_AMD64 = b"\x8b\x3c\x25" + struct.pack("<I", DATA) + b"\x01\xd7\xb8\x3c\0\0\0\x0f\x05"
EXIT_WITH_DATA_ON_ARM64 = struct.pack(
    "<6I",
    0xD2A00801,  # mov x1, #0x400000
    0xF2820001,  # movk x1, #0x1000
    0xB9400021,  # ldr w1, [x1]
    0x0B010000,  # add w0, w0, w1
    0xD2800BA8,  # mov x8, #93
    0xD4000001,  # svc #0
)
PROCESSORS = {"amd64": (62, EXIT_WITH_DATA_ON_AMD64), "arm64": (183, EXIT_WITH_DATA_ON_ARM64)}


def segment(permissions, position, address, file_size, memory_size):
    return struct.pack("<IIQQQQQQ", PT_LOAD, permissions, position, address, address,
                       file_size, memory_size, PAGE)


def page(content):
    return content.ljust(PAGE, b"\0")


def write(name, code_permissions, last_segment):
    for processor, (processor_number, exit_with_data) in PROCESSORS.items():
        content = program(processor_number, exit_with_data, code_permissions, last_segment)
        folder = pathlib.Path(__file__).with_name(processor)
        folder.mkdir(exist_ok=True)
        (folder / name).write_bytes(content)


def program(processor_number, exit_with_data, code_permissions, last_segment):
    segments = [segment(READ, 0, HEADERS, PAGE, PAGE),
                segment(READ_WRITE, 1 * PAGE, DATA, PAGE, PAGE),
                segment(code_permissions, 2 * PAGE, CODE, PAGE, PAGE),
                last_segment]
    header = b"\x7fELF\x02\x01\x01".ljust(16, b"\0") + struct.pack(
        "<HHIQQQIHHHHHH", 2, processor_number, 1, CODE, 64, 0, 0, 64, 56, len(segments), 0, 0, 0)
    content = [header + b"".join(segments), struct.pack("<I", 7), exit_with_data,
               b"", struct.pack("<I", 66)]
    return b"".join(map(page, content))


BEFORE_DATA = DATA - PAGE
harmless = segment(READ, 3 * PAGE, BEFORE_DATA, PAGE, PAGE)
write("startable.elf", READ_EXECUTE, harmless)
write("writable_instructions.elf", ALL, harmless)
write("more_data_than_memory.elf", READ_EXECUTE,
      segment(READ, 3 * PAGE, BEFORE_DATA, 2 * PAGE, PAGE))
write("size_wraps_around.elf", READ_EXECUTE,
      segment(READ, 3 * PAGE + 0x800, BEFORE_DATA + 0x800, PAGE, 2**64 - 0x100))
