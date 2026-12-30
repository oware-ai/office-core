#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate odd_values.xls: a password for changing the file, a negative page number and values other programs write.

    python3 odd_values_xls.py rules.xls odd_values.xls
"""
import struct
import sys

from phonetic_xls import read_records, write_records

records = read_records(sys.argv[1])
fonts = [r for r in records if r[0] == 0x31]
for font, family in zip(fonts, (0x22, 0x12, 3, 0x6E)):      # pitch and family as Windows has them, twice; a family; no family
    font[1] = font[1][:11] + bytes([family]) + font[1][12:]
setup = next(r for r in records if r[0] == 0xA1)
flags = struct.unpack_from('<H', setup[1], 10)[0]
setup[1] = setup[1][:4] + struct.pack('<h', -1) + setup[1][6:10] + struct.pack('<H', flags | 0x80) + setup[1][12:]

name = 'Test'
sharing = struct.pack('<HHHB', 1, 0xCBEB, len(name), 0) + name.encode('latin-1')
code_page = next(i for i, r in enumerate(records) if r[0] == 0x42)
records.insert(code_page, [0x5B, sharing])

# A link to a workbook with a sheet that has a control character in its name
text = lambda value: struct.pack('<HB', len(value), 0) + value.encode('latin-1')
sheet = next(i for i, r in enumerate(records) if r[0] == 0x85)
links = [i for i, r in enumerate(records[:next(i for i, r in enumerate(records) if r[0] == 0x0A)]) if r[0] == 0x17]
link = [0x1AE, struct.pack('<H', 1) + text('\x01other.xls') + text('Odd\x13name')]
if links:
    records.insert(links[0], link)
else:
    records[sheet + 1:sheet + 1] = [link, [0x17, struct.pack('<HHHH', 1, 0, 0, 0)]]
write_records(sys.argv[2], records)
