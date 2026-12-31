# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Checkboxes that move and size with the cells in different ways.
Usage: python3 control_placement.py control_placement.xlsx

The name of a checkbox says what its anchor and its VML have: M - MoveWithCells, Z - SizeWithCells.
X - there is only the VML, as in files from Excel 2007. X_vml has more settings there, anchor_vml in its controlPr.
The labels are plain text, except for these two.
"""
import zipfile,sys
LABELS={'anchorM_vml':'<div style="text-align:center"><font face="Arial" size="200" color="#FF0000"><b>Q&amp;A</b></font></div>',
'anchorZ_vml':'<div style="text-align:left">\n <font face="Arial" size="160" color="#000000"><i><u>under</u></i></font></div>'}
M,Z='<x:MoveWithCells/>','<x:SizeWithCells/>'
V=[('anchor_vml','',''),('anchorM_vml',' moveWithCells="1"',''),('anchorZ_vml',' sizeWithCells="1"',''),('anchorMZ_vml',' moveWithCells="1" sizeWithCells="1"',''),
('anchor_vmlM','',M),('anchor_vmlZ','',Z),('anchor_vmlMZ','',M+Z),('anchorM_vmlZ',' moveWithCells="1"',Z),('anchorM_vmlMZ',' moveWithCells="1"',M+Z),('anchorMZ_vmlMZ',' moveWithCells="1" sizeWithCells="1"',M+Z),
('X_vml',None,''),('X_vmlM',None,M),('X_vmlZ',None,Z),('X vmlMZ',None,M+Z)]
MORE={'X_vml':"<x:Checked>2</x:Checked><x:FmlaLink>'P&amp;L'!$A$1</x:FmlaLink><x:FmlaMacro>[0]!Run</x:FmlaMacro><x:PrintObject>False</x:PrintObject><x:Locked>False</x:Locked><x:Disabled/><x:RecalcAlways/><x:VTEdit>2</x:VTEdit><x:ListItem>R&amp;D</x:ListItem><x:ListItem>Sales</x:ListItem>"}
PR={'anchor_vml':' dde="1" uiObject="1" cf="bitmap" linkedCell="A1" listFillRange="B1:B3"'}
R='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
ct='<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Default Extension="vml" ContentType="application/vnd.openxmlformats-officedocument.vmlDrawing"/><Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>'
ctl=vml=rel=''; parts={}
for i,(n,a,v) in enumerate(V):
    sid=1025+i; r=3*i
    fr=lambda t,c,rr:'<%s><xdr:col>%d</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>%d</xdr:row><xdr:rowOff>0</xdr:rowOff></%s>'%(t,c,rr,t)
    if a is not None:
        ctl+='<mc:AlternateContent xmlns:mc="http://schemas.openxmlformats.org/markup-compatibility/2006"><mc:Choice Requires="x14"><control shapeId="%d" r:id="rIdc%d" name="%s"><controlPr defaultSize="0" autoFill="0" autoLine="0" autoPict="0"%s><anchor%s>%s%s</anchor></controlPr></control></mc:Choice></mc:AlternateContent>'%(sid,i,n,PR.get(n,''),a,fr('from',2,r),fr('to',4,r+2))
        ct+='<Override PartName="/xl/ctrlProps/ctrlProp%d.xml" ContentType="application/vnd.ms-excel.controlproperties+xml"/>'%i
        rel+='<Relationship Id="rIdc%d" Type="%s/ctrlProp" Target="../ctrlProps/ctrlProp%d.xml"/>'%(i,R,i)
        parts['xl/ctrlProps/ctrlProp%d.xml'%i]='<?xml version="1.0" encoding="UTF-8" standalone="yes"?><formControlPr xmlns="http://schemas.microsoft.com/office/spreadsheetml/2009/9/main" objectType="CheckBox" lockText="1" noThreeD="1"/>'
    vml+='<v:shape id="%s" o:spid="_x0000_s%d" type="#_x0000_t201" style="position:absolute;margin-left:96pt;margin-top:%dpt;width:96pt;height:30pt;z-index:%d" filled="f" stroked="f"><v:textbox>%s</v:textbox><x:ClientData ObjectType="Checkbox">%s<x:Anchor>2, 0, %d, 0, 4, 0, %d, 0</x:Anchor><x:AutoFill>False</x:AutoFill>%s<x:NoThreeD/></x:ClientData></v:shape>'%(n.replace(' ','_x0020_'),sid,15*r,i+1,LABELS.get(n,'<div style="text-align:left">'+n+'</div>'),v,r,r+2,MORE.get(n,''))
parts['[Content_Types].xml']=ct+'</Types>'
parts['_rels/.rels']='<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="%s/officeDocument" Target="xl/workbook.xml"/></Relationships>'%R
parts['xl/workbook.xml']='<?xml version="1.0" encoding="UTF-8" standalone="yes"?><workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="%s"><sheets><sheet name="S" sheetId="1" r:id="rId1"/></sheets></workbook>'%R
parts['xl/_rels/workbook.xml.rels']='<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="%s/worksheet" Target="worksheets/sheet1.xml"/></Relationships>'%R
parts['xl/worksheets/sheet1.xml']='<?xml version="1.0" encoding="UTF-8" standalone="yes"?><worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="%s" xmlns:xdr="http://schemas.openxmlformats.org/drawingml/2006/spreadsheetDrawing" xmlns:x14="http://schemas.microsoft.com/office/spreadsheetml/2009/9/main" xmlns:mc="http://schemas.openxmlformats.org/markup-compatibility/2006"><sheetData/><legacyDrawing r:id="rId1"/><mc:AlternateContent><mc:Choice Requires="x14"><controls>%s</controls></mc:Choice></mc:AlternateContent></worksheet>'%(R,ctl)
parts['xl/worksheets/_rels/sheet1.xml.rels']='<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="%s/vmlDrawing" Target="../drawings/vmlDrawing1.vml"/>%s</Relationships>'%(R,rel)
parts['xl/drawings/vmlDrawing1.vml']='<xml xmlns:v="urn:schemas-microsoft-com:vml" xmlns:o="urn:schemas-microsoft-com:office:office" xmlns:x="urn:schemas-microsoft-com:office:excel"><o:shapelayout v:ext="edit"><o:idmap v:ext="edit" data="1"/></o:shapelayout><v:shapetype id="_x0000_t201" coordsize="21600,21600" o:spt="201" path="m,l,21600r21600,l21600,xe"/>'+vml+'</xml>'
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED) as z:
    for n in ['[Content_Types].xml']+[k for k in parts if k!='[Content_Types].xml']: z.writestr(n,parts[n])
