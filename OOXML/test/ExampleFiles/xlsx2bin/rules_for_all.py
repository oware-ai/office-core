#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate rules_for_all.xlsx: data validation and a data bar, both in the sheet and in its extensions.

    python3 rules_for_all.py rules_for_all.xlsx
"""
import sys,zipfile
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
MAIN='http://schemas.openxmlformats.org/spreadsheetml/2006/main'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
SS='application/vnd.openxmlformats-officedocument.spreadsheetml.'
ID='{6D8A1B2C-0000-4000-8000-000000000001}'
def rels(items): return HEAD+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+''.join(f'<Relationship Id="rId{i+1}" Type="{REL}/{t}" Target="{g}"/>' for i,(t,g) in enumerate(items))+'</Relationships>'
f={}
f['[Content_Types].xml']=HEAD+f'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/xl/workbook.xml" ContentType="{SS}sheet.main+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="{SS}worksheet+xml"/><Override PartName="/xl/worksheets/sheet2.xml" ContentType="{SS}worksheet+xml"/></Types>'
f['_rels/.rels']=rels([('officeDocument','xl/workbook.xml')])
f['xl/workbook.xml']=HEAD+f'<workbook xmlns="{MAIN}" xmlns:r="{REL}"><sheets><sheet name="Rules" sheetId="1" r:id="rId1"/><sheet name="Lists" sheetId="2" r:id="rId2"/></sheets></workbook>'
f['xl/_rels/workbook.xml.rels']=rels([('worksheet','worksheets/sheet1.xml'),('worksheet','worksheets/sheet2.xml')])
f['xl/worksheets/sheet2.xml']=HEAD+f'<worksheet xmlns="{MAIN}"><sheetData><row r="1"><c r="A1"><v>1</v></c></row></sheetData></worksheet>'
bar=f'<cfRule type="dataBar" priority="1"><dataBar><cfvo type="min"/><cfvo type="max"/><color rgb="FF638EC6"/></dataBar><extLst><ext uri="{{B025F937-C7B1-47D3-B67F-A62EFF666E3E}}" xmlns:x14="http://schemas.microsoft.com/office/spreadsheetml/2009/9/main"><x14:id>{ID}</x14:id></ext></extLst></cfRule>'
x14bar=f'<x14:cfRule type="dataBar" id="{ID}"><x14:dataBar minLength="0" maxLength="100" gradient="0"><x14:cfvo type="autoMin"/><x14:cfvo type="autoMax"/><x14:negativeFillColor rgb="FFFF0000"/><x14:axisColor rgb="FF000000"/></x14:dataBar></x14:cfRule>'
f['xl/worksheets/sheet1.xml']=HEAD+f"""<worksheet xmlns="{MAIN}"><sheetData><row r="1"><c r="A1"><v>1</v></c></row><row r="2"><c r="A2"><v>-2</v></c></row></sheetData><conditionalFormatting sqref="A1:A2">{bar}</conditionalFormatting><dataValidations count="3"><dataValidation type="whole" allowBlank="1" sqref="B1"><formula1>1</formula1><formula2>9</formula2></dataValidation><dataValidation type="list" allowBlank="1" sqref="B2"><formula1>"Stop!,Go"</formula1></dataValidation><dataValidation type="custom" sqref="B3"><formula1>A1=#REF!</formula1></dataValidation></dataValidations><extLst><ext uri="{{78C0D931-6437-407d-A8EE-F0AAD7539E65}}" xmlns:x14="http://schemas.microsoft.com/office/spreadsheetml/2009/9/main"><x14:conditionalFormattings><x14:conditionalFormatting xmlns:xm="http://schemas.microsoft.com/office/excel/2006/main">{x14bar}<xm:sqref>A1:A2</xm:sqref></x14:conditionalFormatting></x14:conditionalFormattings></ext><ext uri="{{CCE6A557-97BC-4b89-ADB6-D9C93CAAB3DF}}" xmlns:x14="http://schemas.microsoft.com/office/spreadsheetml/2009/9/main"><x14:dataValidations xmlns:xm="http://schemas.microsoft.com/office/excel/2006/main" count="1"><x14:dataValidation type="list" allowBlank="1"><x14:formula1><xm:f>Lists!$A$1:$A$3</xm:f></x14:formula1><xm:sqref>B4</xm:sqref></x14:dataValidation></x14:dataValidations></ext></extLst></worksheet>"""
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED) as z:
    for n,d in f.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)
