#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate phonetic.xlsx: texts with the way they are read (furigana), in a font of its own.

    python3 phonetic.py phonetic.xlsx
"""
import sys,zipfile
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
MAIN='http://schemas.openxmlformats.org/spreadsheetml/2006/main'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
SS='application/vnd.openxmlformats-officedocument.spreadsheetml.'
def rels(items): return HEAD+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+''.join(f'<Relationship Id="rId{i+1}" Type="{REL}/{t}" Target="{g}"/>' for i,(t,g) in enumerate(items))+'</Relationships>'
font=lambda size,name: f'<font><sz val="{size}"/><name val="{name}"/></font>'
f={}
f['[Content_Types].xml']=HEAD+f'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="vml" ContentType="application/vnd.openxmlformats-officedocument.vmlDrawing"/><Override PartName="/xl/comments1.xml" ContentType="{SS}comments+xml"/><Override PartName="/xl/workbook.xml" ContentType="{SS}sheet.main+xml"/><Override PartName="/xl/styles.xml" ContentType="{SS}styles+xml"/><Override PartName="/xl/sharedStrings.xml" ContentType="{SS}sharedStrings+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="{SS}worksheet+xml"/></Types>'
f['_rels/.rels']=rels([('officeDocument','xl/workbook.xml')])
f['xl/workbook.xml']=HEAD+f'<workbook xmlns="{MAIN}" xmlns:r="{REL}"><sheets><sheet name="Sheet1" sheetId="1" r:id="rId1"/></sheets></workbook>'
f['xl/_rels/workbook.xml.rels']=rels([('worksheet','worksheets/sheet1.xml'),('styles','styles.xml'),('sharedStrings','sharedStrings.xml')])
# Fonts 1 and 3 are only for the phonetic texts, font 2 is not used at all
f['xl/styles.xml']=HEAD+f'<styleSheet xmlns="{MAIN}"><fonts count="4">{font(11,"Arial")}{font(6,"Verdana")}{font(9,"Georgia")}{font(5,"Tahoma")}</fonts><fills count="2"><fill><patternFill patternType="none"/></fill><fill><patternFill patternType="gray125"/></fill></fills><borders count="1"><border><left/><right/><top/><bottom/><diagonal/></border></borders><cellStyleXfs count="1"><xf numFmtId="0" fontId="0" fillId="0" borderId="0"/></cellStyleXfs><cellXfs count="1"><xf numFmtId="0" fontId="0" fillId="0" borderId="0" xfId="0"/></cellXfs></styleSheet>'
# The first and the last text are the same, but only one says how it is read
f['xl/sharedStrings.xml']=HEAD+f'<sst xmlns="{MAIN}" count="4" uniqueCount="4"><si><t>\u6771\u4eac\u90fd</t><rPh sb="0" eb="2"><t>\u30c8\u30a6\u30ad\u30e7\u30a6</t></rPh><rPh sb="2" eb="3"><t>\u30c8</t></rPh><phoneticPr fontId="1" type="Hiragana" alignment="center"/></si><si><r><t>\u5927</t></r><r><rPr><b/><sz val="11"/><rFont val="Arial"/></rPr><t>\u962a</t></r><rPh sb="0" eb="2"><t>\u30aa\u30aa\u30b5\u30ab</t></rPh><phoneticPr fontId="3"/></si><si><t>Plain</t><phoneticPr fontId="1"/></si><si><t>\u6771\u4eac\u90fd</t></si></sst>'
# The text of a comment, and of a cell that has its text itself
COMMENT='<r><t>\u795e</t></r><r><t>\u6238</t></r><rPh sb="0" eb="2"><t>\u30b3\u30a6\u30d9</t></rPh><phoneticPr fontId="3"/>'
cells=[f'<c r="A{i+1}" t="s"{" ph=%s1%s"%(chr(34),chr(34)) if i==0 else ""}><v>{i}</v></c>' for i in range(4)]
f['xl/worksheets/sheet1.xml']=HEAD+f'<worksheet xmlns="{MAIN}" xmlns:r="{REL}"><sheetData>'+''.join(f'<row r="{i+1}">{c}</row>' for i,c in enumerate(cells))+f'<row r="5"><c r="A5" ph="1"/></row></sheetData><phoneticPr fontId="3" type="noConversion"/><legacyDrawing r:id="rId2"/></worksheet>'
f['xl/worksheets/_rels/sheet1.xml.rels']=rels([('comments','../comments1.xml'),('vmlDrawing','../drawings/vmlDrawing1.vml')])
f['xl/comments1.xml']=HEAD+f'<comments xmlns="{MAIN}"><authors><author>A</author></authors><commentList><comment ref="B2" authorId="0"><text>{COMMENT}</text></comment></commentList></comments>'
f['xl/drawings/vmlDrawing1.vml']='<xml xmlns:v="urn:schemas-microsoft-com:vml" xmlns:o="urn:schemas-microsoft-com:office:office" xmlns:x="urn:schemas-microsoft-com:office:excel"><v:shapetype id="_x0000_t202" coordsize="21600,21600" o:spt="202" path="m,l,21600r21600,l21600,xe"/><v:shape id="_x0000_s1025" type="#_x0000_t202" style="position:absolute;margin-left:100pt;margin-top:2pt;width:96pt;height:60pt;z-index:1;visibility:hidden" fillcolor="#ffffe1"><v:textbox/><x:ClientData ObjectType="Note"><x:Anchor>2, 0, 1, 0, 4, 0, 5, 0</x:Anchor><x:Row>1</x:Row><x:Column>1</x:Column></x:ClientData></v:shape></xml>'
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED) as z:
    for n,d in f.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)
