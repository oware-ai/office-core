#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate comments.docx: comments with formatting, bookmarks, a content control, a link and a table.

    python3 comments.py comments.docx
"""
import sys
import zipfile

W = 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'
R = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships'
PACKAGE = 'http://schemas.openxmlformats.org/package/2006/'
MAIN = 'application/vnd.openxmlformats-officedocument.wordprocessingml.'
HEAD = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'

rels = lambda *items: (HEAD + f'<Relationships xmlns="{PACKAGE}relationships">' + ''.join(
    f'<Relationship Id="rId{i}" Type="{R}/{kind}" Target="{target}"{' TargetMode="External"' if kind == "hyperlink" else ""}/>' for i, (kind, target) in enumerate(items, 1)) + '</Relationships>')
run = lambda text, properties='': f'<w:r><w:rPr>{properties}</w:rPr><w:t xml:space="preserve">{text}</w:t></w:r>'
mark = '<w:r><w:annotationRef/></w:r>'
comments = [
    '<w:p>' + mark + run('Please ') + run('check', '<w:b/>') + run(' this') + '<w:bookmarkStart w:id="0" w:name="_GoBack"/><w:bookmarkEnd w:id="0"/></w:p>',
    '<w:p>' + mark + run('Choose ') + '<w:sdt><w:sdtPr><w:alias w:val="Choice"/><w:id w:val="77"/><w:text/></w:sdtPr><w:sdtContent>' + run('one', '<w:i/>') + '</w:sdtContent></w:sdt></w:p>',
    '<w:p>' + mark + run('See ') + '<w:hyperlink r:id="rId1">' + run('the page', '<w:u w:val="single"/>') + '</w:hyperlink></w:p>'
    '<w:tbl><w:tblPr/><w:tblGrid><w:gridCol w:w="1000"/></w:tblGrid><w:tr><w:tc><w:tcPr><w:tcW w:w="1000" w:type="dxa"/></w:tcPr><w:p>' + run('cell', '<w:strike/>') + '</w:p></w:tc></w:tr></w:tbl>'
    '<w:p>' + run('end') + '</w:p>',
]
body = ''.join(f'<w:p><w:bookmarkStart w:id="{i}" w:name="Body{i}"/><w:commentRangeStart w:id="{i}"/>{run(f"text {i}")}<w:commentRangeEnd w:id="{i}"/><w:r><w:commentReference w:id="{i}"/></w:r><w:bookmarkEnd w:id="{i}"/></w:p>' for i in range(len(comments)))

with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED) as package:
    for name, data in {
        '[Content_Types].xml': HEAD + f'<Types xmlns="{PACKAGE}content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
            f'<Override PartName="/word/document.xml" ContentType="{MAIN}document.main+xml"/><Override PartName="/word/comments.xml" ContentType="{MAIN}comments+xml"/></Types>',
        '_rels/.rels': rels(('officeDocument', 'word/document.xml')),
        'word/_rels/document.xml.rels': rels(('comments', 'comments.xml')),
        'word/_rels/comments.xml.rels': rels(('hyperlink', 'https://example.com/a?b=1&amp;c=2')),
        'word/document.xml': HEAD + f'<w:document xmlns:w="{W}" xmlns:r="{R}"><w:body>{body}<w:sectPr/></w:body></w:document>',
        'word/comments.xml': HEAD + f'<w:comments xmlns:w="{W}" xmlns:r="{R}">' + ''.join(
            f'<w:comment w:id="{i}" w:author="A" w:date="2026-01-01T00:00:00Z" w:initials="A">{content}</w:comment>' for i, content in enumerate(comments)) + '</w:comments>',
    }.items():
        package.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
