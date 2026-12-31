#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate phonetic.xls: texts with the way they are read (furigana) and fonts with the numbers 1 and 5.

    soffice --headless --convert-to xls ../xlsx2bin/phonetic.xlsx
    python3 phonetic_xls.py phonetic.xls phonetic.xls

LibreOffice writes the workbook without the phonetic texts, this adds them.
"""
import struct
import sys

SECTOR = 512
END, FAT = 0xFFFFFFFE, 0xFFFFFFFD


def read_stream(data):
    """The workbook stream of a compound file."""
    def sector(n):
        return data[(n + 1) * SECTOR:(n + 2) * SECTOR]

    def chain(start, table, read):
        out = b''
        while start < 0xFFFFFFFA:
            out += read(start)
            start = table[start]
        return out

    count, directory = struct.unpack_from('<II', data, 44)
    fat = []
    for n in struct.unpack_from('<%dI' % count, data, 76):
        fat += struct.unpack('<128I', sector(n))
    entries = chain(directory, fat, sector)
    found = {}
    for pos in range(0, len(entries), 128):
        size = struct.unpack_from('<H', entries, pos + 64)[0]
        if size:
            found[entries[pos:pos + size - 2].decode('utf-16le')] = struct.unpack_from('<II', entries, pos + 116)
    start, length = found['Workbook']
    if length >= 4096:
        return chain(start, fat, sector)[:length]
    mini = chain(found['Root Entry'][0], fat, sector)
    table = chain(struct.unpack_from('<I', data, 60)[0], fat, sector)
    table = struct.unpack('<%dI' % (len(table) // 4), table)
    return chain(start, table, lambda n: mini[n * 64:n * 64 + 64])[:length]


def write_file(stream):
    """A compound file with only the workbook stream, not in the mini stream."""
    stream = stream.ljust(max(4096, -(-len(stream) // SECTOR) * SECTOR), b'\0')
    count = len(stream) // SECTOR

    def entry(name, kind, child, start, size):
        raw = (name + '\0').encode('utf-16le')
        return raw.ljust(64, b'\0') + struct.pack('<HBBIII', len(raw), kind, 1, 0xFFFFFFFF, 0xFFFFFFFF, child) \
            + bytes(36) + struct.pack('<IQ', start, size)

    fat = [FAT, END] + [n + 3 for n in range(count - 1)] + [END]
    assert len(fat) <= 128
    fat += [0xFFFFFFFF] * (128 - len(fat))
    header = bytes.fromhex('d0cf11e0a1b11ae1') + bytes(16) + struct.pack('<HHHHH', 0x3E, 3, 0xFFFE, 9, 6) + bytes(10) \
        + struct.pack('<IIIIIIII', 1, 1, 0, 4096, END, 0, END, 0) + struct.pack('<I', 0) + b'\xff' * 432
    directory = entry('Root Entry', 5, 1, END, 0) + entry('Workbook', 2, 0xFFFFFFFF, 2, len(stream))
    return header + struct.pack('<128I', *fat) + directory.ljust(SECTOR, b'\0') + stream


def font(name, height):
    return struct.pack('<HHHHHBBBBBB', height * 20, 0, 0x7FFF, 400, 0, 0, 0, 0, 0, len(name), 1) + name.encode('utf-16le')


def text(value, runs=(), phonetic=None):
    """XLUnicodeRichExtendedString"""
    out = struct.pack('<HB', len(value), 1 | (8 if runs else 0) | (4 if phonetic else 0))
    out += struct.pack('<H', len(runs)) if runs else b''
    extra = b''
    if phonetic:
        number, kind, alignment, parts = phonetic
        whole = ''.join(p[2] for p in parts)
        extra = struct.pack('<HHHHH', number, kind | alignment << 2, len(parts), len(whole), len(whole)) + whole.encode('utf-16le')
        first = 0
        for start, length, part in parts:
            extra += struct.pack('<HHH', first, start, length)
            first += len(part)
        extra = struct.pack('<HH', 1, len(extra)) + extra
        out += struct.pack('<I', len(extra))
    return out + value.encode('utf-16le') + b''.join(struct.pack('<HH', *r) for r in runs) + extra


def read_records(name):
    stream = read_stream(open(name, 'rb').read())
    records, pos = [], 0
    while pos + 4 <= len(stream):
        kind, size = struct.unpack_from('<HH', stream, pos)
        records.append([kind, stream[pos + 4:pos + 4 + size]])
        pos += 4 + size
    return records


def write_records(name, records):
    offset, starts = 0, []
    for kind, data in records:
        if kind == 0x809:
            starts.append(offset)
        offset += 4 + len(data)
    sheet = next(r for r in records if r[0] == 0x85)
    sheet[1] = struct.pack('<I', starts[1]) + sheet[1][4:]
    result = b''.join(struct.pack('<HH', kind, len(data)) + data for kind, data in records)
    open(name, 'wb').write(write_file(result))


if __name__ == '__main__':
    records = read_records(sys.argv[1])

    fonts = [i for i, r in enumerate(records) if r[0] == 0x31]
    records[fonts[1]][1] = font('Georgia', 11)      # number 1
    records[fonts[4]][1] = font('Verdana', 6)       # number 5, there is no 4
    sst = next(r for r in records if r[0] == 0xFC)
    sst[1] = struct.pack('<II', 4, 4) \
        + text('\u6771\u4eac\u90fd', phonetic=(5, 2, 2, [(0, 2, '\u30c8\u30a6\u30ad\u30e7\u30a6'), (2, 1, '\u30c8')])) \
        + text('\u5927\u962a', runs=[(1, 1)], phonetic=(1, 1, 1, [(0, 2, '\u30aa\u30aa\u30b5\u30ab')])) \
        + text('Plain') + text('\u6771\u4eac\u90fd')
    cells = [r for r in records if r[0] == 0xFD]
    for number, cell in enumerate(cells):
        cell[1] = cell[1][:6] + struct.pack('<I', number)
    records[:] = [r for r in records if r[0] != 0xFF]      # places in the old table of texts
    # The settings of the sheet, and the cells that show it: A1 and A3
    records.insert(len(records) - 1, [0xEF, struct.pack('<HHH', 5, 3, 2) + struct.pack('<HHHHHHHH', 0, 0, 0, 0, 2, 2, 0, 0)])

    write_records(sys.argv[2], records)
