#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate threaded_comments.xlsx: a thread with mentions and a link.

    python3 threaded_comments.py threaded_comments.xlsx
"""
import sys,zipfile
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
MAIN='http://schemas.openxmlformats.org/spreadsheetml/2006/main'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
TC='http://schemas.microsoft.com/office/spreadsheetml/2018/threadedcomments'
TC2='http://schemas.microsoft.com/office/spreadsheetml/2020/threadedcomments2'
MSREL='http://schemas.microsoft.com/office/2017/10/relationships'
SS='application/vnd.openxmlformats-officedocument.spreadsheetml.'
MS='application/vnd.ms-excel.'
def guid(n): return '{%08X-0000-4000-8000-%012X}' % (n,n)
def rels(items): return HEAD+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+''.join(f'<Relationship Id="rId{i+1}" Type="{t}" Target="{g}"/>' for i,(t,g) in enumerate(items))+'</Relationships>'
ANNA,BO,CARL=guid(1),guid(2),guid(3)
FIRST,REPLY=guid(16),guid(17)
f={}
f['[Content_Types].xml']=HEAD+f'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Default Extension="vml" ContentType="application/vnd.openxmlformats-officedocument.vmlDrawing"/><Override PartName="/xl/workbook.xml" ContentType="{SS}sheet.main+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="{SS}worksheet+xml"/><Override PartName="/xl/comments1.xml" ContentType="{SS}comments+xml"/><Override PartName="/xl/threadedComments/threadedComment1.xml" ContentType="{MS}threadedcomments+xml"/><Override PartName="/xl/persons/person.xml" ContentType="{MS}person+xml"/></Types>'
f['_rels/.rels']=rels([(REL+'/officeDocument','xl/workbook.xml')])
f['xl/workbook.xml']=HEAD+f'<workbook xmlns="{MAIN}" xmlns:r="{REL}"><sheets><sheet name="Sheet1" sheetId="1" r:id="rId1"/></sheets></workbook>'
f['xl/_rels/workbook.xml.rels']=rels([(REL+'/worksheet','worksheets/sheet1.xml'),(MSREL+'/person','persons/person.xml')])
f['xl/worksheets/sheet1.xml']=HEAD+f'<worksheet xmlns="{MAIN}" xmlns:r="{REL}"><sheetData><row r="2"><c r="B2"><v>1</v></c></row></sheetData><legacyDrawing r:id="rId1"/></worksheet>'
f['xl/worksheets/_rels/sheet1.xml.rels']=rels([(REL+'/vmlDrawing','../drawings/vmlDrawing1.vml'),(REL+'/comments','../comments1.xml'),(MSREL+'/threadedComment','../threadedComments/threadedComment1.xml')])
f['xl/comments1.xml']=HEAD+f'<comments xmlns="{MAIN}"><authors><author>tc={FIRST}</author></authors><commentList><comment ref="B2" authorId="0" shapeId="0"><text><t>[Threaded comment]</t></text></comment></commentList></comments>'
f['xl/drawings/vmlDrawing1.vml']='<xml xmlns:v="urn:schemas-microsoft-com:vml" xmlns:o="urn:schemas-microsoft-com:office:office" xmlns:x="urn:schemas-microsoft-com:office:excel"><v:shapetype id="_x0000_t202" coordsize="21600,21600" o:spt="202" path="m,l,21600r21600,l21600,xe"/><v:shape id="_x0000_s1025" type="#_x0000_t202" style="position:absolute;margin-left:110pt;margin-top:7pt;width:108pt;height:60pt;z-index:1;visibility:hidden" fillcolor="#ffffe1"><v:textbox/><x:ClientData ObjectType="Note"><x:MoveWithCells/><x:SizeWithCells/><x:Anchor>2, 15, 0, 10, 4, 31, 4, 9</x:Anchor><x:AutoFill>False</x:AutoFill><x:Row>1</x:Row><x:Column>1</x:Column></x:ClientData></v:shape></xml>'
link='https://example.com/plan'
f['xl/threadedComments/threadedComment1.xml']=HEAD+f"""<ThreadedComments xmlns="{TC}" xmlns:x="{MAIN}"><threadedComment ref="B2" dT="2026-01-05T09:30:00.00" personId="{ANNA}" id="{FIRST}" done="0"><text>@Bo Berg and @Carl Dahl: see {link}</text><mentions><mention mentionpersonId="{BO}" mentionId="{guid(32)}" startIndex="0" length="8"/><mention mentionpersonId="{CARL}" mentionId="{guid(33)}" startIndex="13" length="10"/></mentions><extLst><x:ext xmlns:xltc2="{TC2}" uri="{{F7C98A9C-CBB3-438F-8F68-D28B6AF4A901}}"><xltc2:checksum>1</xltc2:checksum><xltc2:hyperlink startIndex="29" length="{len(link)}" url="{link}"/></x:ext></extLst></threadedComment><threadedComment ref="B2" dT="2026-01-05T10:00:00.00" personId="{BO}" id="{REPLY}" parentId="{FIRST}"><text>Thanks @Anna Lund</text><mentions><mention mentionpersonId="{ANNA}" mentionId="{guid(34)}" startIndex="7" length="10"/></mentions></threadedComment></ThreadedComments>"""
f['xl/persons/person.xml']=HEAD+f'<personList xmlns="{TC}" xmlns:x="{MAIN}">'+''.join(f'<person displayName="{n}" id="{i}" userId="{u}" providerId="AD"/>' for n,i,u in (('Anna Lund',ANNA,'S::anna@example.com::1'),('Bo Berg',BO,'S::bo@example.com::2'),('Carl Dahl',CARL,'S::carl@example.com::3')))+'</personList>'
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED) as z:
    for n,d in f.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)
