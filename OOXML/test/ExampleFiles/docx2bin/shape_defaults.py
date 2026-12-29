#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate shape_defaults.docx: new shapes are filled with a picture, and the template is another file.

    python3 shape_defaults.py shape_defaults.docx
"""
import base64
import sys
import zipfile

W = 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'
R = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships'
PACKAGE = 'http://schemas.openxmlformats.org/package/2006/'
MAIN = 'application/vnd.openxmlformats-officedocument.wordprocessingml.'
HEAD = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
PNG = base64.b64decode('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg==')

rels = lambda *items: (HEAD + f'<Relationships xmlns="{PACKAGE}relationships">' + ''.join(
    f'<Relationship Id="rId{i}" Type="{R}/{kind}" Target="{target}"{mode}/>' for i, (kind, target, mode) in enumerate(items, 1)) + '</Relationships>')
defaults = lambda name, id: (f'<w:{name}><o:shapedefaults v:ext="edit" spidmax="2050"><v:fill r:id="{id}" o:title="Paper" type="tile"/>'
    f'<v:stroke weight="3pt"/></o:shapedefaults></w:{name}>')

with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED) as package:
    for name, data in {
        '[Content_Types].xml': HEAD + f'<Types xmlns="{PACKAGE}content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
            f'<Default Extension="png" ContentType="image/png"/><Override PartName="/word/document.xml" ContentType="{MAIN}document.main+xml"/>'
            f'<Override PartName="/word/settings.xml" ContentType="{MAIN}settings+xml"/></Types>',
        '_rels/.rels': rels(('officeDocument', 'word/document.xml', '')),
        'word/_rels/document.xml.rels': rels(('settings', 'settings.xml', '')),
        'word/document.xml': HEAD + f'<w:document xmlns:w="{W}"><w:body><w:p><w:r><w:t>Text</w:t></w:r></w:p><w:sectPr/></w:body></w:document>',
        'word/_rels/settings.xml.rels': rels(('attachedTemplate', 'file:///C:/Templates/Letter.dotx', ' TargetMode="External"'), ('image', 'media/image1.png', '')),
        'word/settings.xml': HEAD + f'<w:settings xmlns:w="{W}" xmlns:r="{R}" xmlns:o="urn:schemas-microsoft-com:office:office" xmlns:v="urn:schemas-microsoft-com:vml">'
            '<w:attachedTemplate r:id="rId1"/>' + defaults('hdrShapeDefaults', 'rId2') + defaults('shapeDefaults', 'rId2') + '</w:settings>',
        'word/media/image1.png': PNG,
    }.items():
        package.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
