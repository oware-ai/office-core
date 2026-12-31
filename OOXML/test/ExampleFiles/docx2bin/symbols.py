#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate symbols.docx: symbols between text of the same run, and text with its own direction.

    python3 symbols.py symbols.docx
"""
import zipfile,sys
W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'
sym=lambda f,c:f'<w:sym w:font="{f}" w:char="{c}"/>'
r=lambda x,p='<w:rPr><w:sz w:val="40"/></w:rPr>':f'<w:r>{p}{x}</w:r>'
t=lambda s:f'<w:t xml:space="preserve">{s}</w:t>'
P=[r(t('Before ')+sym('Wingdings','F0FC')+t(' after check')),
 r(sym('MS Gothic','2610')+t(' box 2610')), r(sym('Segoe UI Symbol','2612')+t(' box 2612')), r(sym('Wingdings','F09F')+t(' small bullet F09F')), r(sym('Symbol','F0B7')+t(' symbol F0B7')),
 r(sym('Wingdings','F0A0')+sym('Wingdings','F0AD')+t(' small dot and star')),
 r(t('\uf0fc\uf09f\uf0a8'),'<w:rPr><w:rFonts w:ascii="Wingdings" w:hAnsi="Wingdings"/><w:sz w:val="40"/></w:rPr>')+r(t(' as text')),
 r(t('A '))+'<w:bdo w:val="rtl">'+r(t('bdotext'))+'</w:bdo>'+r(t(' B '))+'<w:dir w:val="rtl">'+r(t('dirtext'))+r(t('\u202c'))+'</w:dir>'+r(t(' C')),
 r(t('A \u202ebdotext\u202c B \u202bdirtext\u202c C'))]
z=zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED)
z.writestr('[Content_Types].xml','<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/></Types>')
z.writestr('_rels/.rels','<?xml version="1.0"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="word/document.xml"/></Relationships>')
z.writestr('word/document.xml',f'<?xml version="1.0" encoding="UTF-8" standalone="yes"?><w:document xmlns:w="{W}"><w:body>'+''.join(f'<w:p>{p}</w:p>' for p in P)+'<w:sectPr/></w:body></w:document>')
