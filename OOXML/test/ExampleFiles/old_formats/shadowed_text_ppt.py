#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Give the text of shadowed_text.ppt its shadow, which LibreOffice leaves out.

    python3 shadowed_text_ppt.py shadowed_text.ppt shadowed_text.ppt
"""
import struct
import sys

data = open(sys.argv[1], 'rb').read()
# The look of the seven characters of the slide: font, size, colour and position. The shadow takes the place of the position.
before = struct.pack('<IIHHIH', 7, 0x000F0000, 3, 18, 0xFE000000, 0)
after = struct.pack('<IIHHHI', 7, 0x00070010, 0x10, 3, 18, 0xFE000000)
assert data.count(before) == 1
open(sys.argv[2], 'wb').write(data.replace(before, after))
