import os, stat, sys

output, tree = sys.argv[1], sys.argv[2]
inode = 0


def entry(archive, name, mode, content=b"", device=(0, 0)):
    global inode
    inode += 1
    fields = [inode, mode, 0, 0, 1, 0, len(content), 0, 0, device[0], device[1], len(name) + 1, 0]
    header = b"070701" + b"".join(b"%08X" % field for field in fields) + name.encode() + b"\0"
    archive.write(header + b"\0" * (-len(header) % 4))
    archive.write(content + b"\0" * (-len(content) % 4))


with open(output, "wb") as archive:
    entry(archive, "dev", stat.S_IFDIR | 0o755)
    entry(archive, "dev/console", stat.S_IFCHR | 0o600, device=(5, 1))
    entry(archive, "dev/null", stat.S_IFCHR | 0o666, device=(1, 3))
    entry(archive, "dev/kmsg", stat.S_IFCHR | 0o666, device=(1, 11))
    for directory, directories, files in os.walk(tree):
        directories.sort()
        relative = os.path.relpath(directory, tree)
        if relative != ".":
            entry(archive, relative, stat.S_IFDIR | 0o755)
        for file in sorted(files):
            path = os.path.join(directory, file)
            with open(path, "rb") as content:
                entry(archive, os.path.normpath(os.path.join(relative, file)), stat.S_IFREG | 0o755, content.read())
    entry(archive, "TRAILER!!!", 0)
