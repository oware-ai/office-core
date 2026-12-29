#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate links.docx: links that open in a new window and at a place, a master document with a subdocument, and
bookmarks and moved text that cover columns of a table.

    python3 links.py links.docx
"""
import sys
import zipfile

W = 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'
R = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships'
PACKAGE = 'http://schemas.openxmlformats.org/package/2006/'
MAIN = 'application/vnd.openxmlformats-officedocument.wordprocessingml.'
HEAD = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'

rels = lambda *items: (HEAD + f'<Relationships xmlns="{PACKAGE}relationships">' + ''.join(
    f'<Relationship Id="rId{i}" Type="{R}/{kind}" Target="{target}"{' TargetMode="External"' if kind != "officeDocument" else ""}/>' for i, (kind, target) in enumerate(items, 1)) + '</Relationships>')
link = lambda attributes, text: f'<w:hyperlink {attributes}><w:r><w:t>{text}</w:t></w:r></w:hyperlink>'
body = (
    '<w:p>' + link('r:id="rId1" w:tgtFrame="_blank" w:docLocation="part 2" w:history="1"', 'New window') + '</w:p>'
    '<w:p>' + link('r:id="rId1"', 'No history') + '</w:p>'
    '<w:p><w:r><w:t>Before</w:t></w:r><w:subDoc r:id="rId2"/><w:r><w:t>After</w:t></w:r></w:p>'
    '<w:p><w:ins w:id="1" w:author="A" w:date="2026-01-01T00:00:00Z"><w:subDoc r:id="rId2"/></w:ins></w:p>'
    '<w:tbl><w:tblPr/><w:tblGrid><w:gridCol w:w="1000"/><w:gridCol w:w="1000"/><w:gridCol w:w="1000"/></w:tblGrid><w:tr>'
    '<w:tc><w:p><w:bookmarkStart w:id="5" w:name="Columns" w:displacedByCustomXml="next" w:colFirst="1" w:colLast="2"/><w:r><w:t>1</w:t></w:r></w:p></w:tc>'
    '<w:tc><w:p><w:moveToRangeStart w:id="6" w:name="move1" w:author="A" w:date="2026-01-01T00:00:00Z" w:colFirst="0" w:colLast="1"/><w:r><w:t>2</w:t></w:r><w:moveToRangeEnd w:id="6" w:displacedByCustomXml="prev"/></w:p></w:tc>'
    '<w:tc><w:p><w:r><w:t>3</w:t></w:r></w:p></w:tc></w:tr></w:tbl>'
    '<w:p><w:bookmarkEnd w:id="5" w:displacedByCustomXml="prev"/></w:p><w:sectPr/>')

with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED) as package:
    for name, data in {
        '[Content_Types].xml': HEAD + f'<Types xmlns="{PACKAGE}content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
            f'<Override PartName="/word/document.xml" ContentType="{MAIN}document.main+xml"/></Types>',
        '_rels/.rels': rels(('officeDocument', 'word/document.xml')),
        'word/_rels/document.xml.rels': rels(('hyperlink', 'https://example.com/a?b=1&amp;c=2'), ('subDocument', 'Chapter%20one.docx')),
        'word/document.xml': HEAD + f'<w:document xmlns:w="{W}" xmlns:r="{R}"><w:body>{body}</w:body></w:document>',
    }.items():
        package.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
