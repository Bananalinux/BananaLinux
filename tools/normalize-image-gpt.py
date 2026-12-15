#!/usr/bin/env python3
"""Keep GPT's usable bound clear of the unlisted Rockchip loader."""
import os
from pathlib import Path
import struct
import sys
import zlib

SECTOR = 512
LOADER_LBA = 64


def read_header(image, lba):
    image.seek(lba * SECTOR)
    header = bytearray(image.read(SECTOR))
    if len(header) != SECTOR or header[:8] != b"EFI PART":
        raise ValueError("missing GPT header")
    size, checksum = struct.unpack_from("<II", header, 12)
    if not 92 <= size <= SECTOR:
        raise ValueError("unexpected GPT header size")
    current, peer, first, last = struct.unpack_from("<QQQQ", header, 24)
    data = bytearray(header[:size])
    struct.pack_into("<I", data, 16, 0)
    if current != lba or zlib.crc32(data) != checksum:
        raise ValueError("invalid GPT header")
    table, count, entry_size, crc = struct.unpack_from("<QIII", header, 72)
    if not (count and entry_size >= 128 and count * entry_size <= (LOADER_LBA - 2) * SECTOR):
        raise ValueError("unexpected GPT layout")
    image.seek(table * SECTOR)
    entries = image.read(count * entry_size)
    if len(entries) != count * entry_size or zlib.crc32(entries) != crc:
        raise ValueError("invalid GPT entry array")
    return header, (size, peer, first, last, table, count, entry_size), entries


def normalize(path):
    if path.is_symlink() or not path.is_file():
        raise ValueError("expected a regular raw image file")
    with path.open("r+b") as image:
        length = os.fstat(image.fileno()).st_size
        if length % SECTOR:
            raise ValueError("unaligned raw image")
        disk_last = length // SECTOR - 1
        primary, a, entries = read_header(image, 1)
        if a[1] != disk_last:
            raise ValueError("backup GPT is not at the end of the image")
        backup, b, mirrored = read_header(image, disk_last)
        table_sectors = (len(entries) + SECTOR - 1) // SECTOR
        canonical = 2 + table_sectors
        if (b[1] != 1 or a[2:4] != b[2:4] or a[5:] != b[5:] or entries != mirrored
                or primary[56:72] != backup[56:72] or a[4] != 2
                or b[4] + table_sectors != disk_last or a[3] >= b[4]
                or not canonical <= LOADER_LBA or not canonical <= a[2] <= a[3]):
            raise ValueError("primary and backup GPT layout do not match")
        for i in range(0, len(entries), a[6]):
            if any(entries[i:i + 16]):
                first, last = struct.unpack_from("<QQ", entries, i + 32)
                if not a[2] <= first <= last <= a[3]:
                    raise ValueError("partition outside the original usable range")
        if a[2] == canonical:
            return
        # Only the two header fields and their CRCs change. Leave the disk
        # GUID, arrays, partition types/flags, and every payload byte intact.
        for lba, h, m in ((1, primary, a), (disk_last, backup, b)):
            struct.pack_into("<Q", h, 40, canonical)
            struct.pack_into("<I", h, 16, 0)
            struct.pack_into("<I", h, 16, zlib.crc32(h[:m[0]]))
            image.seek(lba * SECTOR)
            image.write(h)
        image.flush()
        for lba in (1, disk_last):
            _, m, table = read_header(image, lba)
            if m[2] != canonical or table != entries:
                raise ValueError("GPT normalization readback failed")
    print(f"{path}: GPT first usable LBA {a[2]} -> {canonical}")


if __name__ == "__main__":
    normalize(Path(sys.argv[1]))
