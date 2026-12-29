#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate macro_sheet_formats.xlsm: an Excel 4.0 macro sheet with formats that no other sheet uses.

    python3 macro_sheet_formats.py macro_sheet_formats.xlsm
"""
import sys,zipfile
HEAD='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
MAIN='http://schemas.openxmlformats.org/spreadsheetml/2006/main'
REL='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
MACRO='http://schemas.microsoft.com/office/2006/relationships/xlMacrosheet'
SS='application/vnd.openxmlformats-officedocument.spreadsheetml.'
def rels(items): return HEAD+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+''.join(f'<Relationship Id="rId{i+1}" Type="{t if ":" in t else REL+"/"+t}" Target="{g}"/>' for i,(t,g) in enumerate(items))+'</Relationships>'
font=lambda size,name: f'<font><sz val="{size}"/><name val="{name}"/></font>'
fill=lambda color: f'<fill><patternFill patternType="solid"><fgColor rgb="{color}"/></patternFill></fill>'
f={}
f['[Content_Types].xml']=HEAD+f'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Override PartName="/xl/workbook.xml" ContentType="application/vnd.ms-excel.sheet.macroEnabled.main+xml"/><Override PartName="/xl/styles.xml" ContentType="{SS}styles+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="{SS}worksheet+xml"/><Override PartName="/xl/macrosheets/sheet1.xml" ContentType="application/vnd.ms-excel.macrosheet+xml"/></Types>'
f['_rels/.rels']=rels([('officeDocument','xl/workbook.xml')])
f['xl/workbook.xml']=HEAD+f'<workbook xmlns="{MAIN}" xmlns:r="{REL}"><sheets><sheet name="Sheet1" sheetId="1" r:id="rId1"/><sheet name="Macro1" sheetId="2" r:id="rId2"/></sheets></workbook>'
f['xl/_rels/workbook.xml.rels']=rels([('worksheet','worksheets/sheet1.xml'),(MACRO,'macrosheets/sheet1.xml'),('styles','styles.xml')])
f['xl/styles.xml']=HEAD+f'''<styleSheet xmlns="{MAIN}"><numFmts count="1"><numFmt numFmtId="170" formatCode="0.000&quot; kg&quot;"/></numFmts><fonts count="4">{font(11,"Arial")}{font(9,"Georgia")}{font(8,"Verdana")}{font(7,"Tahoma")}</fonts><fills count="4"><fill><patternFill patternType="none"/></fill><fill><patternFill patternType="gray125"/></fill>{fill("FF112233")}{fill("FF445566")}</fills><borders count="2"><border><left/><right/><top/><bottom/><diagonal/></border><border><left/><right/><top/><bottom style="double"><color rgb="FF778899"/></bottom><diagonal/></border></borders><cellStyleXfs count="2"><xf numFmtId="0" fontId="0" fillId="0" borderId="0"/><xf numFmtId="0" fontId="3" fillId="0" borderId="0"/></cellStyleXfs><cellXfs count="5"><xf numFmtId="0" fontId="0" fillId="0" borderId="0" xfId="0"/><xf numFmtId="0" fontId="1" fillId="0" borderId="0" xfId="0" applyFont="1"/><xf numFmtId="170" fontId="2" fillId="2" borderId="1" xfId="0" applyNumberFormat="1" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center"/></xf><xf numFmtId="0" fontId="0" fillId="3" borderId="0" xfId="0" applyFill="1"/><xf numFmtId="9" fontId="3" fillId="0" borderId="0" xfId="1" applyNumberFormat="1"/></cellXfs><cellStyles count="2"><cellStyle name="Normal" xfId="0" builtinId="0"/><cellStyle name="Macro text" xfId="1"/></cellStyles><dxfs count="2"><dxf><font><color rgb="FFABCDEF"/></font></dxf><dxf><font><color rgb="FF13579B"/></font></dxf></dxfs></styleSheet>'''
f['xl/worksheets/sheet1.xml']=HEAD+f'<worksheet xmlns="{MAIN}"><sheetData><row r="1"><c r="A1" s="1"><v>1</v></c></row></sheetData></worksheet>'
f['xl/macrosheets/sheet1.xml']=HEAD+f'<xm:macrosheet xmlns="{MAIN}" xmlns:xm="http://schemas.microsoft.com/office/excel/2006/main"><cols><col min="2" max="2" width="20" style="3" customWidth="1"/></cols><sheetData><row r="1" s="3" customFormat="1"><c r="A1" s="2"><v>1</v></c></row><row r="2"><c r="A2" s="4"><f>RETURN()</f></c><c r="B2" s="99"/></row></sheetData><conditionalFormatting sqref="A1"><cfRule type="expression" dxfId="1" priority="1"><formula>1</formula></cfRule></conditionalFormatting></xm:macrosheet>'
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED) as z:
    for n,d in f.items(): z.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),d,zipfile.ZIP_DEFLATED)
