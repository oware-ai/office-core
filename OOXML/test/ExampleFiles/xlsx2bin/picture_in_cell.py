#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate picture_in_cell.xlsx: two pictures placed in cells, as Excel for Microsoft 365 writes them.

    python3 picture_in_cell.py picture_in_cell.xlsx
"""
import struct,sys,zipfile,zlib
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
MAIN='http://schemas.openxmlformats.org/spreadsheetml/2006/main'
RICH='http://schemas.microsoft.com/office/spreadsheetml/2017/richdata'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
MS='http://schemas.microsoft.com/office/'
def png(c):
    raw=b''.join(b'\0'+bytes(c)*8 for _ in range(8)); ch=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    return b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',8,8,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw))+ch(b'IEND',b'')
def rels(items): return HEAD+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+''.join(f'<Relationship Id="rId{i+1}" Type="{t}" Target="{g}"/>' for i,(t,g) in enumerate(items))+'</Relationships>'
f={}
f['[Content_Types].xml']=HEAD+'''<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Default Extension="png" ContentType="image/png"/><Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/><Override PartName="/xl/metadata.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheetMetadata+xml"/><Override PartName="/xl/richData/richValueRel.xml" ContentType="application/vnd.ms-excel.richvaluerel+xml"/><Override PartName="/xl/richData/rdrichvalue.xml" ContentType="application/vnd.ms-excel.rdrichvalue+xml"/><Override PartName="/xl/richData/rdrichvaluestructure.xml" ContentType="application/vnd.ms-excel.rdrichvaluestructure+xml"/></Types>'''
f['_rels/.rels']=rels([(REL+'/officeDocument','xl/workbook.xml')])
f['xl/workbook.xml']=HEAD+f'<workbook xmlns="{MAIN}" xmlns:r="{REL}"><sheets><sheet name="Pictures" sheetId="1" r:id="rId1"/></sheets></workbook>'
f['xl/_rels/workbook.xml.rels']=rels([(REL+'/worksheet','worksheets/sheet1.xml'),(REL+'/sheetMetadata','metadata.xml'),(MS+'2022/10/relationships/richValueRel','richData/richValueRel.xml'),(MS+'2017/06/relationships/rdRichValue','richData/rdrichvalue.xml'),(MS+'2017/06/relationships/rdRichValueStructure','richData/rdrichvaluestructure.xml')])
f['xl/worksheets/sheet1.xml']=HEAD+f'<worksheet xmlns="{MAIN}"><sheetData><row r="1"><c r="A1" t="e" vm="1"><v>#VALUE!</v></c><c r="B1"><v>1</v></c></row><row r="2"><c r="A2" t="e" vm="2"><v>#VALUE!</v></c><c r="B2" t="e"><v>#VALUE!</v></c></row></sheetData></worksheet>'
bk=lambda i: f'<bk><extLst><ext uri="{{3e2802c4-a4d2-4d8b-9148-e3be6c30e623}}"><xlrd:rvb i="{i}"/></ext></extLst></bk>'
f['xl/metadata.xml']=HEAD+f'<metadata xmlns="{MAIN}" xmlns:xlrd="{RICH}"><metadataTypes count="1"><metadataType name="XLRICHVALUE" minSupportedVersion="120000" copy="1" pasteAll="1" pasteValues="1" merge="1" splitFirst="1" rowColShift="1" clearFormats="1" clearComments="1" assign="1" coerce="1"/></metadataTypes><futureMetadata name="XLRICHVALUE" count="2">{bk(0)}{bk(1)}</futureMetadata><valueMetadata count="2"><bk><rc t="1" v="0"/></bk><bk><rc t="1" v="1"/></bk></valueMetadata></metadata>'
f['xl/richData/rdrichvalue.xml']=HEAD+f'<rvData xmlns="{RICH}" count="2"><rv s="0"><v>0</v><v>5</v></rv><rv s="0"><v>1</v><v>5</v></rv></rvData>'
f['xl/richData/rdrichvaluestructure.xml']=HEAD+f'<rvStructures xmlns="{RICH}" count="1"><s t="_localImage"><k n="_rvRel:LocalImageIdentifier" t="i"/><k n="CalcOrigin" t="i"/></s></rvStructures>'
f['xl/richData/richValueRel.xml']=HEAD+f'<richValueRels xmlns="http://schemas.microsoft.com/office/spreadsheetml/2022/richvaluerel" xmlns:r="{REL}"><rel r:id="rId1"/><rel r:id="rId2"/></richValueRels>'
f['xl/richData/_rels/richValueRel.xml.rels']=rels([(REL+'/image','../media/image1.png'),(REL+'/image','../media/image2.png')])
f['xl/media/image1.png']=png((200,30,30)); f['xl/media/image2.png']=png((30,30,200))
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED) as z:
    for n,d in f.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)
