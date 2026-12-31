#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate lists_and_styles.docx: a list with everything Word notes about it, and the styles Word shows.

    python3 lists_and_styles.py lists_and_styles.docx
"""
import sys,zipfile
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
OX='application/vnd.openxmlformats-officedocument.wordprocessingml.'
W='xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main"'
W15='xmlns:w15="http://schemas.microsoft.com/office/word/2012/wordml" xmlns:mc="http://schemas.openxmlformats.org/markup-compatibility/2006" mc:Ignorable="w15"'
def rels(items): return HEAD+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+''.join(f'<Relationship Id="rId{i}" Type="{REL}/{t}" Target="{g}"/>' for i,(t,g) in enumerate(items,1))+'</Relationships>'
def level(i,attributes): return f'<w:lvl w:ilvl="{i}"{attributes}><w:start w:val="1"/><w:numFmt w:val="decimal"/><w:lvlText w:val="%{i+1}."/><w:lvlJc w:val="left"/></w:lvl>'
parts={'document':'document.main','styles':'styles','numbering':'numbering','settings':'settings'}
files={
'[Content_Types].xml':HEAD+'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'+''.join(f'<Override PartName="/word/{n}.xml" ContentType="{OX}{t}+xml"/>' for n,t in parts.items())+'</Types>',
'_rels/.rels':rels([('officeDocument','word/document.xml')]),
'word/_rels/document.xml.rels':rels([(n,n+'.xml') for n in parts if n!='document']),
'word/document.xml':HEAD+f'<w:document {W}><w:body><w:p><w:pPr><w:numPr><w:ilvl w:val="0"/><w:numId w:val="1"/></w:numPr></w:pPr><w:r><w:t>One</w:t></w:r></w:p></w:body></w:document>',
'word/settings.xml':HEAD+f'<w:settings {W}><w:zoom w:percent="100"/></w:settings>',
# No defaults for characters: those for paragraphs have to stay nevertheless
'word/styles.xml':HEAD+f'<w:styles {W}><w:docDefaults><w:pPrDefault><w:pPr><w:spacing w:after="160"/></w:pPr></w:pPrDefault></w:docDefaults><w:latentStyles w:defLockedState="0" w:defUIPriority="99" w:defSemiHidden="0" w:defUnhideWhenUsed="0" w:defQFormat="0" w:count="376"><w:lsdException w:name="Normal" w:uiPriority="0" w:qFormat="1"/><w:lsdException w:name="Smart Link" w:semiHidden="1" w:unhideWhenUsed="1"/></w:latentStyles><w:style w:type="paragraph" w:default="1" w:styleId="Normal"><w:name w:val="Normal"/></w:style></w:styles>',
'word/numbering.xml':HEAD+f'<w:numbering {W} {W15}><w:abstractNum w:abstractNumId="0" w15:restartNumberingAfterBreak="1"><w:nsid w:val="1A2B3C4D"/><w:multiLevelType w:val="hybridMultilevel"/><w:tmpl w:val="7310EC42"/><w:name w:val="Tasks"/>'+level(0,' w:tplc="0409000F"')+level(1,' w:tplc="040C0019" w:tentative="1"')+'</w:abstractNum><w:num w:numId="1"><w:abstractNumId w:val="0"/></w:num></w:numbering>'}
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED) as z:
    for n,d in files.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)
