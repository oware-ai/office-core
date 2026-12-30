#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate properties.docx: a document with an editing time and properties that its author defined.

    python3 properties.py properties.docx
"""
import sys
import zipfile

OFFICE = 'http://schemas.openxmlformats.org/officeDocument/2006/'
PACKAGE = 'http://schemas.openxmlformats.org/package/2006/'
TYPE = 'application/vnd.openxmlformats-officedocument.'
HEAD = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'

PARTS = [('word/document.xml', 'officeDocument', 'wordprocessingml.document.main+xml'),
         ('docProps/app.xml', 'extended-properties', 'extended-properties+xml'),
         ('docProps/custom.xml', 'custom-properties', 'custom-properties+xml')]
VALUES = [('Client &amp; co', 'lpwstr', '&lt;1&gt;'), ('Whole', 'i4', '-7'), ('Long', 'r8', '0.123456789'),
          ('Short', 'r8', '0.1'), ('Checked', 'bool', 'true'), ('Day', 'filetime', '2020-01-01T10:11:12Z')]

with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED) as package:
    for name, data in {
        '[Content_Types].xml': f'<Types xmlns="{PACKAGE}content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
            + ''.join(f'<Override PartName="/{part}" ContentType="{TYPE}{kind}"/>' for part, _, kind in PARTS) + '</Types>',
        '_rels/.rels': f'<Relationships xmlns="{PACKAGE}relationships">' + ''.join(
            f'<Relationship Id="rId{i}" Type="{OFFICE}relationships/{kind}" Target="{part}"/>' for i, (part, kind, _) in enumerate(PARTS, 1)) + '</Relationships>',
        'word/document.xml': '<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main"><w:body><w:p/><w:sectPr/></w:body></w:document>',
        'docProps/app.xml': f'<Properties xmlns="{OFFICE}extended-properties"><TotalTime>42</TotalTime><Manager>Kim</Manager><Company>Acme</Company></Properties>',
        'docProps/custom.xml': f'<Properties xmlns="{OFFICE}custom-properties" xmlns:vt="{OFFICE}docPropsVTypes">' + ''.join(
            f'<property fmtid="{{D5CDD505-2E9C-101B-9397-08002B2CF9AE}}" pid="{i}" name="{name}"><vt:{kind}>{value}</vt:{kind}></property>'
            for i, (name, kind, value) in enumerate(VALUES, 2)) + '</Properties>',
    }.items():
        package.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), HEAD + data, zipfile.ZIP_DEFLATED)
