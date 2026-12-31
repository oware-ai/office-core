#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate quick_saved.doc and split_cells.xls.

    python3 quick_saved.py source quick.rtf
    soffice --headless --convert-to doc quick.rtf
    python3 quick_saved.py doc quick.doc quick_saved.doc
    python3 quick_saved.py xls phonetic.xls split_cells.xls

Quick saving left the text of a document where it was and only wrote where each piece of it is now, together with
the changes of its properties. split_cells.xls has its merged cells between the cells of a row.
"""
import struct
import sys

SECTOR = 512
FREE, END, FAT = 0xFFFFFFFF, 0xFFFFFFFE, 0xFFFFFFFD
PARTS = ['Begin ', 'moved ', 'cell words', 'Second cell', 'end of it', 'Changed look', 'Text at the end']


def read_streams(data):
    """The streams of a compound file by name."""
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
    table = chain(struct.unpack_from('<I', data, 60)[0], fat, sector)
    table = struct.unpack('<%dI' % (len(table) // 4), table)
    mini = chain(struct.unpack_from('<I', entries, 116)[0], fat, sector)
    streams = {}
    for pos in range(0, len(entries), 128):
        size, kind = struct.unpack_from('<HB', entries, pos + 64)
        if kind == 2:
            start, length = struct.unpack_from('<II', entries, pos + 116)
            content = chain(start, fat, sector) if length >= 4096 else chain(start, table, lambda n: mini[n * 64:n * 64 + 64])
            streams[entries[pos:pos + size - 2].decode('utf-16le')] = content[:length]
    return streams


def write_file(streams):
    """A compound file with the given streams, none of them in the mini stream."""
    fat, content, entries = [FAT, END], b'', []

    def entry(name, kind, following, child, start, size):
        raw = (name + '\0').encode('utf-16le')
        return raw.ljust(64, b'\0') + struct.pack('<HBBIII', len(raw), kind, 1, FREE, following, child) + bytes(36) + struct.pack('<IQ', start, size)

    for number, (name, stream) in enumerate(streams, 1):
        stream = stream.ljust(max(4096, -(-len(stream) // SECTOR) * SECTOR), b'\0')
        start, count = len(fat), len(stream) // SECTOR
        fat += [start + n + 1 for n in range(count - 1)] + [END]
        content += stream
        entries.append(entry(name, 2, number + 1 if number < len(streams) else FREE, FREE, start, len(stream)))
    assert len(fat) <= 128 and len(entries) < 4
    header = bytes.fromhex('d0cf11e0a1b11ae1') + bytes(16) + struct.pack('<HHHHH', 0x3E, 3, 0xFFFE, 9, 6) + bytes(10) \
        + struct.pack('<IIIIIIII', 1, 1, 0, 4096, END, 0, END, 0) + struct.pack('<I', 0) + b'\xff' * 432
    directory = entry('Root Entry', 5, FREE, 1, END, 0) + b''.join(entries)
    return header + struct.pack('<128I', *(fat + [FREE] * (128 - len(fat)))) + directory.ljust(SECTOR, b'\0') + content


def document(streams):
    word, table = bytearray(streams['WordDocument']), streams['1Table']
    first, last = struct.unpack_from('<II', word, 24)
    text = word[first:last].decode('utf-16le')

    def piece(start, end, change=0):
        at = text.index(start)
        return at, text.index(end, at) + len(end), change

    # The names of the properties are the ones of the specification
    bold = 0x55 << 1 | 1 << 8                                           # sprmCFBold on
    centred = struct.pack('<HBHBBBhB', 0x2461, 1, 0xC615, 5, 0, 1, 2880, 1)  # sprmPJc, sprmPChgTabs: one in the middle at 2 inches
    pieces = [
        piece(PARTS[0], PARTS[0]),              # the beginning of a paragraph
        piece(PARTS[1], PARTS[1]),              # words that were in a cell
        piece(PARTS[4], PARTS[4], bold),
        piece('\r', '\r'),                      # the end of the paragraph
        piece(PARTS[1], PARTS[1]),              # the same words again, now at the beginning
        piece(PARTS[4], '\r'),
        piece(PARTS[5], '\r', 1),               # the first list of changes
        piece(PARTS[2], PARTS[3] + '\x07'),     # cells without the end of their row
        piece(PARTS[6], '\r'),
    ]
    places, position = [0], 0
    for start, end, _ in pieces:
        position += end - start
        places.append(position)
    plan = struct.pack('<%dI' % len(places), *places) + b''.join(struct.pack('<HIH', 0, first + start * 2, change) for start, _, change in pieces)
    plan = b'\x01' + struct.pack('<H', len(centred)) + centred + b'\x02' + struct.pack('<I', len(plan)) + plan

    pair = 154 + 8 * 33                         # fcClx, lcbClx
    struct.pack_into('<II', word, pair, len(table), len(plan))
    struct.pack_into('<H', word, 10, struct.unpack_from('<H', word, 10)[0] | 4)
    struct.pack_into('<I', word, 0x4C, position)
    sections = struct.unpack_from('<I', word, 154 + 8 * 6)[0]
    table = bytearray(table + plan)
    struct.pack_into('<I', table, sections + 4, position)
    # Names are the same in upper and lower case
    return write_file([('WORDDOCUMENT', bytes(word)), ('1table', bytes(table))])


def workbook(streams):
    stream, records, pos = streams['Workbook'], [], 0
    while pos + 4 <= len(stream):
        kind, size = struct.unpack_from('<HH', stream, pos)
        records.append([kind, stream[pos + 4:pos + 4 + size]])
        pos += 4 + size
    at = next(i for i, r in enumerate(records) if r[0] == 0xFD) + 1
    row, xf = struct.unpack_from('<H2xH', records[at - 1][1])
    merged = lambda place: [0xE5, struct.pack('<HHHHH', 1, place, place, 0, 1)]
    records[at:at] = [
        merged(20), [0xBD, struct.pack('<HHHIHIH', row, 5, xf, 7 << 2 | 2, xf, 8 << 2 | 2, 6)],     # MulRk
        merged(21), [0x27E, struct.pack('<HHHI', row, 7, xf, 9 << 2 | 2)],                          # RK
        merged(22), [0x203, struct.pack('<HHHd', row, 8, xf, 10.5)],                                # Number
        merged(23), [0x205, struct.pack('<HHHBB', row, 9, xf, 1, 0)],                               # BoolErr
        merged(24), [0x06, struct.pack('<HHHdHIH', row, 10, xf, 12, 0, 0, 3) + struct.pack('<BH', 0x1E, 12)],  # Formula
    ]
    offset, starts = 0, []
    for kind, data in records:
        if kind == 0x809:
            starts.append(offset)
        offset += 4 + len(data)
    sheet = next(r for r in records if r[0] == 0x85)
    sheet[1] = struct.pack('<I', starts[1]) + sheet[1][4:]
    return write_file([('Workbook', b''.join(struct.pack('<HH', kind, len(data)) + data for kind, data in records))])


if sys.argv[1] == 'source':
    begin, moved, cell, second, end, look, last = PARTS
    row = r'\trowd\trgaph70\cellx3000\cellx6000\pard\intbl '
    open(sys.argv[2], 'w').write(r'{\rtf1\ansi{\fonttbl{\f0 Arial;}}\f0\fs22 ' + begin + r'\par ' + row + moved + cell + r'\cell ' + second
                                 + r'\cell\row\pard ' + end + r'\par ' + look + r'\par ' + last + r'\par}')
else:
    make = document if sys.argv[1] == 'doc' else workbook
    result = make(read_streams(open(sys.argv[2], 'rb').read()))
    open(sys.argv[3], 'wb').write(result)
