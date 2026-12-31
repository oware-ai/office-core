#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate rare_content.xlsx, .docx and .pptx: valid content that hardly any file has.

    python3 rare_content.py
"""
import os,zipfile
HERE=os.path.dirname(os.path.abspath(__file__))
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
A='http://schemas.openxmlformats.org/drawingml/2006/main'
PACKAGE='http://schemas.openxmlformats.org/package/2006/'
def rels(items): return HEAD+f'<Relationships xmlns="{PACKAGE}relationships">'+''.join(f'<Relationship Id="rId{i}" Type="{REL}/{t}" Target="{g}"/>' for i,(t,g) in enumerate(items,1))+'</Relationships>'
def types(parts): return HEAD+f'<Types xmlns="{PACKAGE}content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'+''.join(f'<Override PartName="/{n}" ContentType="application/vnd.openxmlformats-officedocument.{t}+xml"/>' for n,t in parts)+'</Types>'
def save(name,files):
    with zipfile.ZipFile(os.path.join(HERE,*name.split('/')),'w',zipfile.ZIP_DEFLATED) as z:
        for n,d in files.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)

S='http://schemas.openxmlformats.org/spreadsheetml/2006/main'
save('xlsx2bin/rare_content.xlsx',{
'[Content_Types].xml':types([('xl/workbook.xml','spreadsheetml.sheet.main'),('xl/worksheets/sheet1.xml','spreadsheetml.worksheet'),('xl/connections.xml','spreadsheetml.connections')]),
'_rels/.rels':rels([('officeDocument','xl/workbook.xml')]),
'xl/_rels/workbook.xml.rels':rels([('worksheet','worksheets/sheet1.xml'),('connections','connections.xml')]),
'xl/workbook.xml':HEAD+f'<workbook xmlns="{S}" xmlns:r="{REL}"><workbookPr/><workbookProtection workbookPassword="CBEB" revisionsPassword="CBEA" lockStructure="1" lockRevision="1"/><sheets><sheet name="One" sheetId="1" r:id="rId1"/></sheets><calcPr calcId="191029"/><smartTagPr embed="1" show="noIndicator"/><smartTagTypes><smartTagType namespaceUri="urn:x" name="place" url="http://example.com"/></smartTagTypes><fileRecoveryPr autoRecover="0"/></workbook>',
'xl/worksheets/sheet1.xml':HEAD+f'<worksheet xmlns="{S}"><sheetData><row r="1"><c r="A1"><v>1</v></c></row><row r="2"><c r="A2"><v>45001</v></c></row></sheetData><autoFilter ref="A1:A2"><filterColumn colId="0"><filters calendarType="hijri"><filter val="45001"/></filters></filterColumn></autoFilter><pageMargins left="0.7" right="0.7" top="0.75" bottom="0.75" header="0.3" footer="0.3"/><smartTags><cellSmartTags r="A2"><cellSmartTag type="0"><cellSmartTagPr key="k" val="v"/></cellSmartTag></cellSmartTags></smartTags></worksheet>',
'xl/connections.xml':HEAD+f'<connections xmlns="{S}"><connection id="1" name="q" type="1" refreshedVersion="6" credentials="stored" singleSignOnId="x"><dbPr connection="DSN=x" command="SELECT ?"/><parameters count="1"><parameter name="p" sqlType="4" parameterType="cell" refreshOnChange="1" cell="One!$A$1"/></parameters></connection><connection id="2" name="w" type="4" refreshedVersion="6"><webPr parsePre="1" url="http://example.com/?a=1&amp;b=2" htmlTables="1"><tables count="2"><s v="t"/><x v="2"/></tables></webPr></connection><connection id="3" name="t" type="6" refreshedVersion="6"><textPr codePage="850" sourceFile="C:\\a.txt" delimiter="|"><textFields count="1"><textField type="DMY"/></textFields></textPr></connection></connections>'})

W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'
WPS='http://schemas.microsoft.com/office/word/2010/wordprocessingShape'
size=lambda w,h: f'<w:sectPr><w:pgSz w:w="{w}" w:h="{h}" w:code="{{}}"/><w:pgMar w:top="1440" w:right="1440" w:bottom="1440" w:left="1440" w:header="708" w:footer="708" w:gutter="0"/></w:sectPr>'
save('docx2bin/rare_content.docx',{
'[Content_Types].xml':types([('word/document.xml','wordprocessingml.document.main'),('word/settings.xml','wordprocessingml.settings')]),
'_rels/.rels':rels([('officeDocument','word/document.xml')]),
'word/_rels/document.xml.rels':rels([('settings','settings.xml')]),
'word/settings.xml':HEAD+f'<w:settings xmlns:w="{W}"><w:writeProtection w:recommended="1"/><w:revisionView w:markup="0"/></w:settings>',
'word/document.xml':HEAD+f'<w:document xmlns:w="{W}" xmlns:wp="http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing" xmlns:a="{A}" xmlns:wps="{WPS}"><w:body>'
    '<w:p><w:r><w:t xml:space="preserve">Year </w:t><w:yearLong/><w:t xml:space="preserve"> day </w:t><w:dayShort/></w:r><w:r><w:rPr><w:oMath/></w:rPr><w:t>math</w:t></w:r></w:p>'
    f'<w:p><w:r><w:drawing><wp:inline distT="0" distB="0" distL="0" distR="0"><wp:extent cx="900000" cy="600000"/><wp:docPr id="11" name="Box"/><a:graphic><a:graphicData uri="{WPS}"><wps:wsp normalEastAsianFlow="1"><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x="0" y="0"/><a:ext cx="900000" cy="600000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom><a:solidFill><a:hslClr hue="14400000" sat="100000" lum="50000"/></a:solidFill></wps:spPr><wps:txbx><w:txbxContent><w:p/></w:txbxContent></wps:txbx><wps:bodyPr vert="eaVert"/></wps:wsp></a:graphicData></a:graphic></wp:inline></w:drawing></w:r></w:p>'
    '<w:p><w:pPr>'+size(16838,11906).format(9)+'</w:pPr></w:p>'+size(10319,14571).format(13)+'</w:body></w:document>'})

with zipfile.ZipFile(os.path.join(HERE,'pptx2bin','kept_parts.pptx')) as z: deck={n:z.read(n) for n in z.namelist()}
box='''<p:sp><p:nvSpPr><p:cNvPr id="911" name="Dashes"/><p:cNvSpPr/><p:nvPr/></p:nvSpPr><p:spPr><a:xfrm><a:off x="100000" y="100000"/><a:ext cx="900000" cy="900000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom><a:solidFill><a:hslClr hue="1800000" sat="100000" lum="50000"><a:alpha val="40000"/></a:hslClr></a:solidFill><a:ln w="12700"><a:solidFill><a:srgbClr val="010203"/></a:solidFill><a:custDash><a:ds d="100000" sp="200000"/><a:ds d="700000" sp="300000"/></a:custDash></a:ln></p:spPr><p:txBody><a:bodyPr/><a:lstStyle/><a:p><a:r><a:rPr lang="en-US" u="sng"><a:uLn w="25400"><a:solidFill><a:srgbClr val="FF0000"/></a:solidFill><a:prstDash val="dash"/></a:uLn></a:rPr><a:t>line</a:t></a:r><a:r><a:rPr lang="en-US" u="sng"><a:uLnTx/></a:rPr><a:t>text</a:t></a:r></a:p></p:txBody></p:sp>'''
link='<a:hlinkClick r:id="" action="ppaction://hlinkshowjump?jump=endshow" history="0" highlightClick="1"><a:snd r:embed="rId950" name="click.wav"/></a:hlinkClick>'
space='<a:scene3d><a:camera prst="orthographicFront"/><a:lightRig rig="threePt" dir="t"/></a:scene3d><a:sp3d extrusionH="57150"/>'
box+=f'''<p:sp><p:nvSpPr><p:cNvPr id="912" name="End">{link}</p:cNvPr><p:cNvSpPr/><p:nvPr/></p:nvSpPr><p:spPr><a:xfrm><a:off x="1100000" y="100000"/><a:ext cx="900000" cy="900000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom><a:gradFill flip="xy" rotWithShape="1"><a:gsLst><a:gs pos="0"><a:srgbClr val="FF0000"/></a:gs><a:gs pos="100000"><a:srgbClr val="00FF00"/></a:gs></a:gsLst><a:lin ang="0" scaled="0"/><a:tileRect r="-50000"/></a:gradFill></p:spPr><p:txBody><a:bodyPr>{space}</a:bodyPr><a:lstStyle/><a:p><a:r><a:rPr lang="en-US">{link}</a:rPr><a:t>end</a:t></a:r></a:p></p:txBody></p:sp>'''
slide='ppt/slides/slide1.xml'
relations='ppt/slides/_rels/slide1.xml.rels'
deck[relations]=deck[relations].replace(b'</Relationships>',f'<Relationship Id="rId950" Type="{REL}/audio" Target="../media/audio1.wav"/></Relationships>'.encode())
deck[slide]=deck[slide].replace(b'</p:spTree>',box.encode()+b'</p:spTree>',1)

publish='<p:htmlPubPr showSpeakerNotes="0" title="A &amp; B" r:id="rId7"><p:sldRg st="1" end="1"/></p:htmlPubPr>'
deck['ppt/presProps.xml']=deck['ppt/presProps.xml'].replace(b'<p:prnPr',publish.encode()+b'<p:prnPr',1).replace(b'<p:present/>',b'<p:browse showScrollbar="0"/>',1)
deck['ppt/_rels/presProps.xml.rels']=(HEAD+f'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId7" Type="{REL}/htmlPubSaveAs" Target="http://www.example.com/deck.htm?a=1&amp;b=2" TargetMode="External"/></Relationships>').encode()

STYLE='{11111111-2222-3333-4444-555555555555}'
def line(tag,color,dash='<a:prstDash val="solid"/>',cmpd='sng'): return f'<a:{tag} w="25400" cap="flat" cmpd="{cmpd}" algn="ctr"><a:solidFill><a:srgbClr val="{color}"/></a:solidFill>{dash}</a:{tag}>'
space='<a:cell3D prstMaterial="metal"><a:bevel w="1000" h="2000" prst="angle"/><a:lightRig rig="flat" dir="t"/></a:cell3D>'
shadow='<a:effectLst><a:outerShdw blurRad="50800" dist="38100" dir="2700000"><a:srgbClr val="123456"/></a:outerShdw></a:effectLst>'
def cell(attributes,content=''): return f'<a:tc><a:txBody><a:bodyPr/><a:lstStyle/><a:p/></a:txBody><a:tcPr {attributes}>{content}</a:tcPr></a:tc>'
table=f'''<p:graphicFrame><p:nvGraphicFramePr><p:cNvPr id="913" name="Table"/><p:cNvGraphicFramePr/><p:nvPr/></p:nvGraphicFramePr><p:xfrm><a:off x="100000" y="1100000"/><a:ext cx="4000000" cy="1000000"/></p:xfrm><a:graphic><a:graphicData uri="http://schemas.openxmlformats.org/drawingml/2006/table"><a:tbl><a:tblPr rtl="1" firstRow="1"><a:solidFill><a:srgbClr val="0A0B0C"/></a:solidFill>{shadow}<a:tableStyleId>{STYLE}</a:tableStyleId></a:tblPr><a:tblGrid><a:gridCol w="2000000"/><a:gridCol w="2000000"/></a:tblGrid><a:tr h="1000000">'''
table+=cell('vert="wordArtVert" anchor="just" anchorCtr="1" horzOverflow="overflow"',line('lnL','0000FF','<a:prstDash val="sysDashDotDot"/>')+line('lnT','0000FF',cmpd='dbl')+line('lnTlToBr','FF0000')+line('lnBlToTr','00FF00')+space+'<a:solidFill><a:srgbClr val="0D0E0F"/></a:solidFill>')
table+=cell('vert="mongolianVert" anchor="dist"')+'</a:tr></a:tbl></a:graphicData></a:graphic></p:graphicFrame>'
deck[slide]=deck[slide].replace(b'</p:spTree>',table.encode()+b'</p:spTree>',1)
style=f'''<a:tblStyle styleId="{STYLE}" styleName="A &amp; &lt;B&gt;"><a:tblBg><a:effect>{shadow}</a:effect></a:tblBg><a:wholeTbl><a:tcTxStyle b="on"><a:font><a:latin typeface="Georgia"/><a:ea typeface=""/><a:cs typeface=""/></a:font><a:srgbClr val="111111"/></a:tcTxStyle><a:tcStyle><a:tcBdr><a:tl2br>{line('ln','020202')}</a:tl2br></a:tcBdr>{space}</a:tcStyle></a:wholeTbl></a:tblStyle>'''
deck['ppt/tableStyles.xml']=(HEAD+f'<a:tblStyleLst xmlns:a="{A}" def="{STYLE}">{style}</a:tblStyleLst>').encode()
save('pptx2bin/rare_content.pptx',deck)
