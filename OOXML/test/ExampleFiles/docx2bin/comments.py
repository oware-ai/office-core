#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate comments.docx: comments with formatting, bookmarks, a content control, a link, a table,
a list in a text box, a shape and an embedded object.

    python3 comments.py comments.docx
"""
import struct
import sys
import zipfile
import zlib

W = 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'
R = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships'
PACKAGE = 'http://schemas.openxmlformats.org/package/2006/'
MAIN = 'application/vnd.openxmlformats-officedocument.wordprocessingml.'
NAMESPACES = f'xmlns:w="{W}" xmlns:r="{R}" xmlns:v="urn:schemas-microsoft-com:vml" xmlns:o="urn:schemas-microsoft-com:office:office" ' \
    'xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main" xmlns:wp="http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing" ' \
    'xmlns:wps="http://schemas.microsoft.com/office/word/2010/wordprocessingShape"'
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
    '<w:p>' + mark + run('Shapes ') + '<w:r><w:drawing><wp:inline distT="0" distB="0" distL="0" distR="0"><wp:extent cx="1200000" cy="600000"/><wp:docPr id="31" name="Note box"/><wp:cNvGraphicFramePr/>'
    '<a:graphic><a:graphicData uri="http://schemas.microsoft.com/office/word/2010/wordprocessingShape"><wps:wsp><wps:cNvSpPr txBox="1"/><wps:spPr><a:xfrm><a:off x="0" y="0"/><a:ext cx="1200000" cy="600000"/></a:xfrm>'
    '<a:prstGeom prst="wedgeRectCallout"><a:avLst/></a:prstGeom></wps:spPr><wps:txbx><w:txbxContent><w:p><w:pPr><w:numPr><w:ilvl w:val="0"/><w:numId w:val="7"/></w:numPr></w:pPr>' + run('point', '<w:caps/>') + '</w:p></w:txbxContent></wps:txbx><wps:bodyPr/></wps:wsp></a:graphicData></a:graphic></wp:inline></w:drawing></w:r></w:p>'
    '<w:p><w:r><w:pict><v:oval id="ring" style="width:30pt;height:20pt" fillcolor="#ff0000"/></w:pict></w:r></w:p>'
    '<w:p><w:r><w:object w:dxaOrig="1000" w:dyaOrig="500"><v:shape id="obj" style="width:50pt;height:25pt" o:ole=""><v:imagedata r:id="rId2" o:title=""/></v:shape>'
    '<o:OLEObject Type="Embed" ProgID="Package" ShapeID="obj" DrawAspect="Icon" ObjectID="_1" r:id="rId3"/></w:object></w:r></w:p>',
]
png = lambda kind, data: struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
picture = b'\x89PNG\r\n\x1a\n' + png(b'IHDR', struct.pack('>IIBBBBB', 1, 1, 8, 2, 0, 0, 0)) + png(b'IDAT', zlib.compress(b'\0\x40\x80\xc0', 9)) + png(b'IEND', b'')
body = ''.join(f'<w:p><w:bookmarkStart w:id="{i}" w:name="Body{i}"/><w:commentRangeStart w:id="{i}"/>{run(f"text {i}")}<w:commentRangeEnd w:id="{i}"/><w:r><w:commentReference w:id="{i}"/></w:r><w:bookmarkEnd w:id="{i}"/></w:p>' for i in range(len(comments)))

with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED) as package:
    for name, data in {
        '[Content_Types].xml': HEAD + f'<Types xmlns="{PACKAGE}content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
            '<Default Extension="png" ContentType="image/png"/><Default Extension="bin" ContentType="application/vnd.openxmlformats-officedocument.oleObject"/>'
            f'<Override PartName="/word/document.xml" ContentType="{MAIN}document.main+xml"/><Override PartName="/word/comments.xml" ContentType="{MAIN}comments+xml"/><Override PartName="/word/numbering.xml" ContentType="{MAIN}numbering+xml"/></Types>',
        '_rels/.rels': rels(('officeDocument', 'word/document.xml')),
        'word/_rels/document.xml.rels': rels(('comments', 'comments.xml'), ('numbering', 'numbering.xml')),
        'word/_rels/comments.xml.rels': rels(('hyperlink', 'https://example.com/a?b=1&amp;c=2'), ('image', 'media/image1.png'), ('oleObject', 'embeddings/oleObject1.bin')),
        'word/media/image1.png': picture,
        'word/embeddings/oleObject1.bin': b'\xd0\xcf\x11\xe0\xa1\xb1\x1a\xe1' + bytes(504),
        'word/numbering.xml': HEAD + f'<w:numbering xmlns:w="{W}"><w:abstractNum w:abstractNumId="4"><w:multiLevelType w:val="singleLevel"/><w:lvl w:ilvl="0"><w:start w:val="1"/><w:numFmt w:val="upperRoman"/>'
            '<w:lvlText w:val="%1)"/><w:lvlJc w:val="left"/></w:lvl></w:abstractNum><w:num w:numId="7"><w:abstractNumId w:val="4"/></w:num></w:numbering>',
        'word/document.xml': HEAD + f'<w:document xmlns:w="{W}" xmlns:r="{R}"><w:body>{body}<w:sectPr/></w:body></w:document>',
        'word/comments.xml': HEAD + f'<w:comments {NAMESPACES}>' + ''.join(
            f'<w:comment w:id="{i}" w:author="A" w:date="2026-01-01T00:00:00Z" w:initials="A">{content}</w:comment>' for i, content in enumerate(comments)) + '</w:comments>',
    }.items():
        package.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
