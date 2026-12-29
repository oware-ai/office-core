#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate page_settings.docx: two sections with the settings of a printer, a locked frame, and rows and cells that say
which parts of the table style they show.

    python3 page_settings.py page_settings.docx
"""
import sys
import zipfile

W = 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'
R = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships'
PACKAGE = 'http://schemas.openxmlformats.org/package/2006/'
MAIN = 'application/vnd.openxmlformats-officedocument.wordprocessingml.'
HEAD = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'

rels = lambda *items: (HEAD + f'<Relationships xmlns="{PACKAGE}relationships">' + ''.join(
    f'<Relationship Id="rId{i}" Type="{R}/{kind}" Target="{target}"/>' for i, (kind, target) in enumerate(items, 1)) + '</Relationships>')
section = lambda i, width: f'<w:sectPr><w:pgSz w:w="{width}" w:h="16838"/><w:printerSettings r:id="rId{i}"/></w:sectPr>'
first_row = '<w:cnfStyle w:val="100000000000" w:firstRow="1" w:lastRow="0"/>'
first_column = '<w:cnfStyle w:val="001000000000" w:firstRow="0" w:firstColumn="1"/>'
body = (
    '<w:p><w:pPr><w:framePr w:w="2000" w:hSpace="142" w:wrap="around" w:vAnchor="text" w:hAnchor="page" w:x="1000" w:y="200" w:anchorLock="1"/></w:pPr>'
    '<w:r><w:t>Locked frame</w:t></w:r></w:p>'
    f'<w:p><w:pPr>{section(1, 11906)}</w:pPr><w:r><w:t>First</w:t></w:r></w:p>'
    '<w:tbl><w:tblPr><w:tblW w:w="0" w:type="auto"/><w:tblLook w:val="04A0"/></w:tblPr><w:tblGrid><w:gridCol w:w="2000"/></w:tblGrid>'
    f'<w:tr><w:trPr>{first_row}</w:trPr><w:tc><w:tcPr>{first_column}<w:tcW w:w="2000" w:type="dxa"/></w:tcPr><w:p><w:r><w:t>Cell</w:t></w:r></w:p></w:tc></w:tr></w:tbl>'
    f'<w:p><w:r><w:t>Second</w:t></w:r></w:p>{section(2, 12240)}')

with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED) as package:
    for name, data in {
        '[Content_Types].xml': HEAD + f'<Types xmlns="{PACKAGE}content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
            f'<Default Extension="bin" ContentType="{MAIN}printerSettings"/><Override PartName="/word/document.xml" ContentType="{MAIN}document.main+xml"/></Types>',
        '_rels/.rels': rels(('officeDocument', 'word/document.xml')),
        'word/_rels/document.xml.rels': rels(('printerSettings', 'printerSettings1.bin'), ('printerSettings', 'printerSettings2.bin')),
        'word/printerSettings1.bin': b'\x00first printer\xff',
        'word/printerSettings2.bin': b'\x00second printer\xff',
        'word/document.xml': HEAD + f'<w:document xmlns:w="{W}" xmlns:r="{R}"><w:body>{body}</w:body></w:document>',
    }.items():
        package.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
