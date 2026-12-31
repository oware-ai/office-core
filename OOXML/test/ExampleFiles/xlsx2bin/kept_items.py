#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate kept_items.xlsx: parts of a workbook and of a sheet that the editor has no use for.

    python3 kept_items.py kept_items.xlsx
"""
import sys,zipfile
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
MAIN='http://schemas.openxmlformats.org/spreadsheetml/2006/main'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
MC='http://schemas.openxmlformats.org/markup-compatibility/2006'
X14AC='http://schemas.microsoft.com/office/spreadsheetml/2009/9/ac'
SS='application/vnd.openxmlformats-officedocument.spreadsheetml.'
ID='{55555555-5555-5555-5555-555555555555}'
def rels(items): return HEAD+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+''.join(f'<Relationship Id="rId{i+1}" Type="{REL}/{t}" Target="{g}"/>' for i,(t,g) in enumerate(items))+'</Relationships>'
f={}
f['[Content_Types].xml']=HEAD+f'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="bin" ContentType="{SS}printerSettings"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/xl/customProperty1.bin" ContentType="{SS}customProperty"/><Override PartName="/xl/workbook.xml" ContentType="{SS}sheet.main+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="{SS}worksheet+xml"/><Override PartName="/xl/worksheets/sheet2.xml" ContentType="{SS}worksheet+xml"/><Override PartName="/xl/dialogsheets/sheet1.xml" ContentType="{SS}dialogsheet+xml"/></Types>'
f['_rels/.rels']=rels([('officeDocument','xl/workbook.xml')])
f['xl/workbook.xml']=HEAD+f'<workbook xmlns="{MAIN}" xmlns:r="{REL}"><workbookPr codeName="Book" defaultThemeVersion="166925" filterPrivacy="1" showObjects="placeholders" saveExternalLinkValues="0"/><sheets><sheet name="Kept" sheetId="7" r:id="rId1"/><sheet name="Second" sheetId="9" r:id="rId2"/><sheet name="Dialog" sheetId="12" r:id="rId3"/></sheets><functionGroups builtInGroupCount="19"><functionGroup name="Ours"/></functionGroups><definedNames><definedName name="Noted" comment="What it is for">Kept!$A$1</definedName></definedNames><calcPr calcId="191029"/><oleSize ref="A1:B2"/><customWorkbookViews><customWorkbookView name="My view" guid="{ID}" windowWidth="1000" windowHeight="700" activeSheetId="9"/></customWorkbookViews><webPublishing allowPng="1" css="0" codePage="1252"/></workbook>'
f['xl/_rels/workbook.xml.rels']=rels([('worksheet','worksheets/sheet1.xml'),('worksheet','worksheets/sheet2.xml'),('dialogsheet','dialogsheets/sheet1.xml')])
f['xl/dialogsheets/sheet1.xml']=HEAD+f'<dialogsheet xmlns="{MAIN}"><sheetViews><sheetView showRowColHeaders="0" workbookViewId="0"/></sheetViews><sheetFormatPr defaultColWidth="1" defaultRowHeight="5.25" customHeight="1"/></dialogsheet>'
f['xl/worksheets/sheet2.xml']=HEAD+f'<worksheet xmlns="{MAIN}"><sheetData><row r="1"><c r="A1"><v>1</v></c></row></sheetData></worksheet>'
f['xl/worksheets/_rels/sheet1.xml.rels']=rels([('printerSettings','../printerSettings/printerSettings1.bin'),('customProperty','../customProperty1.bin'),('printerSettings','../printerSettings/printerSettings2.bin')])
f['xl/customProperty1.bin']='value of an add-in'.encode('utf-16le')
f['xl/printerSettings/printerSettings1.bin']='settings of the view'
f['xl/printerSettings/printerSettings2.bin']='settings of the sheet'
margins='<pageMargins left="0.7" right="0.7" top="0.75" bottom="0.75" header="0.3" footer="0.3"/>'
f['xl/worksheets/sheet1.xml']=HEAD+f"""<worksheet xmlns="{MAIN}" xmlns:r="{REL}" xmlns:mc="{MC}" mc:Ignorable="x14ac" xmlns:x14ac="{X14AC}"><sheetFormatPr defaultRowHeight="15" thickBottom="1" x14ac:dyDescent="0.25"/><cols><col min="2" max="2" width="12" customWidth="1" phonetic="1"/></cols><sheetData><row r="1" thickBot="1" x14ac:dyDescent="0.25"><c r="A1"><v>1</v></c></row><row r="2" thickTop="1" ph="1" x14ac:dyDescent="14.4"><c r="A2"><v>2</v></c></row></sheetData><sheetCalcPr fullCalcOnLoad="1"/><protectedRanges><protectedRange name="Range1" sqref="D1:D5"/></protectedRanges><scenarios current="0" show="0"><scenario name="Best case" locked="1" count="1" user="someone" comment="A guess"><inputCells r="A2" val="100"/></scenario></scenarios><dataConsolidate function="average" topLabels="1"><dataRefs count="1"><dataRef ref="A1:A2" sheet="Second"/></dataRefs></dataConsolidate><customSheetViews><customSheetView guid="{ID}" scale="75" showGridLines="0">{margins}<pageSetup paperSize="9" orientation="landscape" r:id="rId1"/></customSheetView></customSheetViews><mergeCells count="1"><mergeCell ref="F1:G1"/></mergeCells><phoneticPr fontId="1" type="Hiragana"/><dataValidations count="1"><dataValidation type="whole" sqref="E1"><formula1>1</formula1><formula2>9</formula2></dataValidation></dataValidations>{margins}<pageSetup paperSize="9" orientation="portrait" r:id="rId3"/><customProperties><customPr name="Add-in &amp; more" r:id="rId2"/></customProperties><cellWatches><cellWatch r="A2"/></cellWatches><ignoredErrors><ignoredError sqref="A1:A2" numberStoredAsText="1"/></ignoredErrors></worksheet>"""
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED) as z:
    for n,d in f.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)
