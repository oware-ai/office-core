#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate kept_objects.docx and kept_objects.xlsx: ink and 3D models with a picture for other programs.

    python3 kept_objects.py kept_objects.docx ../xlsx2bin/kept_objects.xlsx
"""
import base64,sys,zipfile
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
MODEL='http://schemas.microsoft.com/office/2017/06/relationships/model3d'
OX='application/vnd.openxmlformats-officedocument.'
DML='http://schemas.openxmlformats.org/drawingml/2006/'
MS='http://schemas.microsoft.com/office/'
MC='xmlns:mc="http://schemas.openxmlformats.org/markup-compatibility/2006"'
PNG=base64.b64decode('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg==')
INK=HEAD+'<inkml:ink xmlns:inkml="http://www.w3.org/2003/InkML"><inkml:trace>1 2, 3 4</inkml:trace></inkml:ink>'
def rels(items): return HEAD+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+''.join(f'<Relationship Id="{i}" Type="{t}" Target="{g}"/>' for i,t,g in items)+'</Relationships>'
def types(parts): return HEAD+'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="png" ContentType="image/png"/><Default Extension="glb" ContentType="model/gltf.binary"/>'+''.join(f'<Override PartName="/{n}" ContentType="{t}"/>' for n,t in parts)+'</Types>'
def write(name,files):
    with zipfile.ZipFile(name,'w',zipfile.ZIP_DEFLATED) as z:
        for n,d in files.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)
XFRM='<a:off x="0" y="0"/><a:ext cx="900000" cy="600000"/>'
PIC=f'<pic:pic xmlns:pic="{DML}picture"><pic:nvPicPr><pic:cNvPr id="0" name=""/><pic:cNvPicPr/></pic:nvPicPr><pic:blipFill><a:blip r:embed="rId1"/><a:stretch><a:fillRect/></a:stretch></pic:blipFill><pic:spPr><a:xfrm>{XFRM}</a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom></pic:spPr></pic:pic>'
def drawing(i,name,uri,xml): return f'<w:drawing><wp:inline distT="0" distB="0" distL="0" distR="0"><wp:extent cx="900000" cy="600000"/><wp:docPr id="{i}" name="{name}"/><wp:cNvGraphicFramePr/><a:graphic xmlns:a="{DML}main"><a:graphicData uri="{uri}">{xml}</a:graphicData></a:graphic></wp:inline></w:drawing>'
def both(requires,choice,fallback): return f'<mc:AlternateContent><mc:Choice {requires}>{choice}</mc:Choice><mc:Fallback>{fallback}</mc:Fallback></mc:AlternateContent>'
INKURI=MS+'word/2010/wordprocessingInk'
M3=MS+'drawing/2017/model3d'
# Word itself has the prefixes at the root, and a VML picture for ink
ink=both('Requires="wpi"',drawing(1,'Ink 1',INKURI,f'<w14:contentPart bwMode="auto" r:id="rId2"><w14:nvContentPartPr><w14:cNvContentPartPr/></w14:nvContentPartPr><w14:xfrm>{XFRM}</w14:xfrm></w14:contentPart>'),'<w:pict><v:shapetype id="_x0000_t75" coordsize="21600,21600" o:spt="75" path="m@4@5l@4@11@9@11@9@5xe" filled="f" stroked="f"/><v:shape id="Ink 1" o:spid="_x0000_i1025" type="#_x0000_t75" style="width:70.85pt;height:47.25pt"><v:imagedata r:id="rId1" o:title=""/></v:shape></w:pict>')
model=both(f'xmlns:am3d="{M3}" Requires="am3d"',drawing(2,'Model',M3,f'<am3d:model3d r:embed="rId3"><am3d:spPr><a:xfrm>{XFRM}</a:xfrm></am3d:spPr><am3d:raster rName="Office3DRenderer" rVer="16.0.8326"><am3d:blip r:embed="rId1"/></am3d:raster></am3d:model3d>'),drawing(2,'Model',DML+'picture',PIC))
AX='http://schemas.microsoft.com/office/2006/activeX'
control='<w:object w:dxaOrig="1440" w:dyaOrig="480"><v:shape id="_x0000_i1026" type="#_x0000_t75" style="width:72pt;height:24pt" o:ole=""><v:imagedata r:id="rId1" o:title=""/></v:shape><w:control r:id="rId4" w:name="CheckBox1" w:shapeid="_x0000_i1026"/></w:object>'
# Behind the text, so the place in the stack is negative
ole='<w:object><v:shape id="_x0000_s1027" type="#_x0000_t75" style="position:absolute;margin-left:10pt;margin-top:20pt;width:72pt;height:24pt;z-index:-251657216;mso-position-horizontal-relative:text;mso-position-vertical-relative:text" o:ole=""><v:imagedata r:id="rId1" o:title=""/></v:shape><o:OLEObject Type="Embed" ProgID="Package" ShapeID="_x0000_s1027" DrawAspect="Content" ObjectID="_1471356021" r:id="rId5"/></w:object>'
write(sys.argv[1],{
'[Content_Types].xml':types([('word/document.xml',OX+'wordprocessingml.document.main+xml'),('word/ink/ink1.xml','application/inkml+xml'),('word/activeX/activeX1.xml','application/vnd.ms-office.activeX+xml'),('word/activeX/activeX1.bin','application/vnd.ms-office.activeX'),('word/embeddings/oleObject1.bin',OX+'oleObject')]),
'_rels/.rels':rels([('rId1',REL+'/officeDocument','word/document.xml')]),
'word/document.xml':HEAD+f'<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main" xmlns:r="{REL}" {MC} xmlns:v="urn:schemas-microsoft-com:vml" xmlns:o="urn:schemas-microsoft-com:office:office" xmlns:wp="{DML}wordprocessingDrawing" xmlns:w14="{MS}word/2010/wordml" xmlns:wpi="{INKURI}"><w:body><w:p><w:r>{ink}</w:r></w:p><w:p><w:r>{model}</w:r></w:p><w:p><w:r>{control}</w:r></w:p><w:p><w:r>{ole}</w:r></w:p></w:body></w:document>',
'word/_rels/document.xml.rels':rels([('rId1',REL+'/image','media/image1.png'),('rId2',REL+'/customXml','ink/ink1.xml'),('rId3',MODEL,'media/model3d1.glb'),('rId4',REL+'/control','activeX/activeX1.xml'),('rId5',REL+'/oleObject','embeddings/oleObject1.bin')]),
'word/activeX/activeX1.xml':HEAD+f'<ax:ocx ax:classid="{{8BD21D40-EC42-11CE-9E0D-00AA006002F3}}" ax:persistence="persistStreamInit" r:id="rId1" xmlns:ax="{AX}" xmlns:r="{REL}"/>',
'word/activeX/_rels/activeX1.xml.rels':rels([('rId1',MS+'2006/relationships/activeXControlBinary','activeX1.bin')]),
'word/activeX/activeX1.bin':b'settings of the control','word/embeddings/oleObject1.bin':b'the object',
'word/media/image1.png':PNG,'word/media/model3d1.glb':b'glTF of the model','word/ink/ink1.xml':INK})
M='http://schemas.openxmlformats.org/spreadsheetml/2006/main'
XINK=MS+'excel/2010/spreadsheetDrawing'
cell=lambda t,c,r: f'<xdr:{t}><xdr:col>{c}</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>{r}</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:{t}>'
xink=both(f'xmlns:xdr14="{XINK}" Requires="xdr14"',f'<xdr:contentPart r:id="rId2"><xdr14:nvContentPartPr><xdr14:cNvPr id="2" name="Ink 1"/><xdr14:cNvContentPartPr/></xdr14:nvContentPartPr><xdr14:nvPr macro=""/><xdr14:xfrm><a:off x="609600" y="190500"/><a:ext cx="1219200" cy="381000"/></xdr14:xfrm></xdr:contentPart>','<xdr:pic><xdr:nvPicPr><xdr:cNvPr id="2" name="Ink 1"/><xdr:cNvPicPr/></xdr:nvPicPr><xdr:blipFill><a:blip r:embed="rId1"/><a:stretch><a:fillRect/></a:stretch></xdr:blipFill><xdr:spPr><a:xfrm><a:off x="609600" y="190500"/><a:ext cx="1219200" cy="381000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom></xdr:spPr></xdr:pic>')
write(sys.argv[2],{
'[Content_Types].xml':types([('xl/workbook.xml',OX+'spreadsheetml.sheet.main+xml'),('xl/worksheets/sheet1.xml',OX+'spreadsheetml.worksheet+xml'),('xl/drawings/drawing1.xml',OX+'drawing+xml'),('xl/ink/ink1.xml','application/inkml+xml')]),
'_rels/.rels':rels([('rId1',REL+'/officeDocument','xl/workbook.xml')]),
'xl/workbook.xml':HEAD+f'<workbook xmlns="{M}" xmlns:r="{REL}"><sheets><sheet name="Ink" sheetId="1" r:id="rId1"/></sheets></workbook>',
'xl/_rels/workbook.xml.rels':rels([('rId1',REL+'/worksheet','worksheets/sheet1.xml')]),
'xl/worksheets/sheet1.xml':HEAD+f'<worksheet xmlns="{M}" xmlns:r="{REL}"><sheetData><row r="1"><c r="A1"><v>1</v></c></row></sheetData><drawing r:id="rId1"/></worksheet>',
'xl/worksheets/_rels/sheet1.xml.rels':rels([('rId1',REL+'/drawing','../drawings/drawing1.xml')]),
'xl/drawings/drawing1.xml':HEAD+f'<xdr:wsDr xmlns:xdr="{DML}spreadsheetDrawing" xmlns:a="{DML}main" xmlns:r="{REL}" {MC}><xdr:twoCellAnchor>{cell("from",1,1)}{cell("to",3,3)}{xink}<xdr:clientData/></xdr:twoCellAnchor></xdr:wsDr>',
'xl/drawings/_rels/drawing1.xml.rels':rels([('rId1',REL+'/image','../media/image1.png'),('rId2',REL+'/customXml','../ink/ink1.xml')]),
'xl/media/image1.png':PNG,'xl/ink/ink1.xml':INK})
