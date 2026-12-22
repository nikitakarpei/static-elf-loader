"""fetch_from_zip.py <address> <member> <output>: downloads one file of a zip archive, not all of it."""
import io
import shutil
import sys
import time
import urllib.request
import zipfile

ATTEMPTS = 5


def answer_to(request):
    for attempt in range(1, ATTEMPTS + 1):
        try:
            with urllib.request.urlopen(request, timeout=30) as response:
                return response.status, response.headers, response.read()
        except OSError:
            if attempt == ATTEMPTS:
                raise
            time.sleep(attempt)


class RemoteFile(io.RawIOBase):
    def __init__(self, address):
        self.address = address
        self.position = 0
        _, headers, _ = answer_to(urllib.request.Request(address, method="HEAD"))
        self.size = int(headers["Content-Length"])

    def seekable(self):
        return True

    def readable(self):
        return True

    def tell(self):
        return self.position

    def seek(self, offset, origin=io.SEEK_SET):
        start = {io.SEEK_SET: 0, io.SEEK_CUR: self.position, io.SEEK_END: self.size}[origin]
        self.position = start + offset
        return self.position

    def readinto(self, buffer):
        end = min(self.position + len(buffer), self.size)
        if self.position >= end:
            return 0
        wanted = {"Range": f"bytes={self.position}-{end - 1}"}
        status, _, content = answer_to(urllib.request.Request(self.address, headers=wanted))
        if status != 206:
            sys.exit("the server does not send parts of a file")
        buffer[: len(content)] = content
        self.position += len(content)
        return len(content)


address, member, output = sys.argv[1:]
remote_file = io.BufferedReader(RemoteFile(address), buffer_size=1 << 20)
with zipfile.ZipFile(remote_file) as archive, archive.open(member) as source, open(output, "wb") as target:
    shutil.copyfileobj(source, target)
