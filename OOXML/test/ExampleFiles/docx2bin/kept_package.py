#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate kept_package.docx and kept_package.xlsx: parts that nothing in the content points to.

    python3 kept_package.py kept_package.docx ../xlsx2bin/kept_package.xlsx
"""
import sys,zipfile
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
MS='http://schemas.microsoft.com/office/'
OX='application/vnd.openxmlformats-officedocument.'
def rels(items): return HEAD+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+''.join(f'<Relationship Id="{i}" Type="{t}" Target="{g}"/>' for i,t,g in items)+'</Relationships>'
def types(parts): return HEAD+'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Default Extension="png" ContentType="image/png"/><Default Extension="data" ContentType="'+OX+'model+data"/>'+''.join(f'<Override PartName="/{n}" ContentType="{t}"/>' for n,t in parts)+'</Types>'
def write(name,files):
    with zipfile.ZipFile(name,'w',zipfile.ZIP_DEFLATED) as z:
        for n,d in files.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)
W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'
WE=MS+'webextensions/'
write(sys.argv[1],{
'[Content_Types].xml':types([('word/document.xml',OX+'wordprocessingml.document.main+xml'),('docMetadata/LabelInfo.xml','application/vnd.ms-office.classificationlabels+xml'),('word/webextensions/taskpanes.xml','application/vnd.ms-office.webextensiontaskpanes+xml'),('word/webextensions/webextension1.xml','application/vnd.ms-office.webextension+xml'),('word/customizations.xml','application/vnd.ms-word.keyMapCustomizations+xml'),('customUI/customUI.xml','application/xml'),('word/webSettings.xml',OX+'wordprocessingml.webSettings+xml')]),
'_rels/.rels':rels([('rId1',REL+'/officeDocument','word/document.xml'),('rId2',MS+'2020/02/relationships/classificationlabels','docMetadata/LabelInfo.xml'),('rId3',MS+'2011/relationships/webextensiontaskpanes','word/webextensions/taskpanes.xml'),('rId4',MS+'2006/relationships/ui/extensibility','customUI/customUI.xml')]),
'word/document.xml':HEAD+f'<w:document xmlns:w="{W}"><w:body><w:p><w:r><w:t>Labelled</w:t></w:r></w:p></w:body></w:document>',
'word/_rels/document.xml.rels':rels([('rId1',MS+'2006/relationships/keyMapCustomizations','customizations.xml'),('rId2',REL+'/webSettings','webSettings.xml')]),
'word/webSettings.xml':HEAD+f'<w:webSettings xmlns:w="{W}"><w:divs><w:div w:id="15079"><w:bodyDiv w:val="1"/><w:marLeft w:val="0"/><w:marRight w:val="0"/><w:marTop w:val="0"/><w:marBottom w:val="0"/></w:div></w:divs><w:encoding w:val="windows-1252"/><w:pixelsPerInch w:val="120"/></w:webSettings>',
'word/customizations.xml':HEAD+f'<wne:tcg xmlns:wne="{MS}word/2006/wordml"><wne:keymaps><wne:keymap wne:kcmPrimary="0342"><wne:fci wne:fciName="Bold" wne:swArg="0000"/></wne:keymap></wne:keymaps></wne:tcg>',
'docMetadata/LabelInfo.xml':HEAD+f'<clbl:labelList xmlns:clbl="{MS}2020/mipLabelMetadata"><clbl:label id="{{11111111-1111-1111-1111-111111111111}}" enabled="1" method="Standard" siteId="{{22222222-2222-2222-2222-222222222222}}" removed="0"/></clbl:labelList>',
'word/webextensions/taskpanes.xml':HEAD+f'<wetp:taskpanes xmlns:wetp="{WE}taskpanes/2010/11"><wetp:taskpane dockstate="right" visibility="0" width="350" row="4"><wetp:webextensionref xmlns:r="{REL}" r:id="rId1"/></wetp:taskpane></wetp:taskpanes>',
'word/webextensions/_rels/taskpanes.xml.rels':rels([('rId1',MS+'2011/relationships/webextension','webextension1.xml')]),
'word/webextensions/webextension1.xml':HEAD+f'<we:webextension xmlns:we="{WE}webextension/2010/11" id="{{33333333-3333-3333-3333-333333333333}}"><we:reference id="wa000000000" version="1.0.0.0" store="en-US" storeType="OMEX"/><we:alternateReferences/><we:properties/><we:bindings/><we:snapshot xmlns:r="{REL}" r:embed="rId1"/></we:webextension>',
'word/webextensions/_rels/webextension1.xml.rels':rels([('rId1',REL+'/image','/word/media/pane.png')]),
'word/media/pane.png':'picture of the pane',
'customUI/customUI.xml':HEAD+f'<customUI xmlns="{MS}2006/01/customui" onLoad="Macro"/>'})
M='http://schemas.openxmlformats.org/spreadsheetml/2006/main'
write(sys.argv[2],{
'[Content_Types].xml':types([('xl/workbook.xml',OX+'spreadsheetml.sheet.main+xml'),('xl/worksheets/sheet1.xml',OX+'spreadsheetml.worksheet+xml')]),
'_rels/.rels':rels([('rId1',REL+'/officeDocument','xl/workbook.xml')]),
'xl/workbook.xml':HEAD+f'<workbook xmlns="{M}" xmlns:r="{REL}"><sheets><sheet name="Model" sheetId="1" r:id="rId1"/></sheets><extLst><ext uri="{{FCE2AD5D-F65C-4FA6-A056-5C36A1767C68}}" xmlns:x15="{MS}spreadsheetml/2010/11/main"><x15:dataModel><x15:modelTables><x15:modelTable id="Sales_1" name="Sales" connection="WorksheetConnection_Sales"/></x15:modelTables></x15:dataModel></ext></extLst></workbook>',
'xl/_rels/workbook.xml.rels':rels([('rId1',REL+'/worksheet','worksheets/sheet1.xml'),('rId2',REL+'/powerPivotData','model/item.data')]),
'xl/worksheets/sheet1.xml':HEAD+f'<worksheet xmlns="{M}"><sheetData><row r="1"><c r="A1"><v>1</v></c></row></sheetData></worksheet>',
'xl/model/item.data':'the data model'})
