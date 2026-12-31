#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate chart_extensions.xlsx: a bar chart with what Excel 2013 and later store in extensions: labels with the text
of cells in the shape of a callout with leader lines, the size of a label, a color for negative values, a hidden series
and the ids of a series and a point. The style of the chart says what may be changed, and has a line width and scRGB colors.

    python3 chart_extensions.py chart_extensions.xlsx
"""
import sys, zipfile
HEAD = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
MAIN = 'http://schemas.openxmlformats.org/spreadsheetml/2006/main'
REL = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships'
A = 'http://schemas.openxmlformats.org/drawingml/2006/main'
C = 'http://schemas.openxmlformats.org/drawingml/2006/chart'
XDR = 'http://schemas.openxmlformats.org/drawingml/2006/spreadsheetDrawing'
C14 = 'http://schemas.microsoft.com/office/drawing/2007/8/2/chart'
C15 = 'http://schemas.microsoft.com/office/drawing/2012/chart'
C16 = 'http://schemas.microsoft.com/office/drawing/2014/chart'
CT = 'application/vnd.openxmlformats-officedocument.'
def rels(items): return HEAD + '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">' + ''.join(f'<Relationship Id="rId{i}" Type="{REL}/{t}" Target="{g}"/>' for i, (t, g) in enumerate(items, 1)) + '</Relationships>'
def ext(uri, prefix, namespace, xml): return f'<c:ext uri="{{{uri}}}" xmlns:{prefix}="{namespace}">{xml}</c:ext>'
def unique(n): return ext('C3380CC4-5D6E-409C-BE32-E72D297353CC', 'c16', C16, f'<c16:uniqueId val="{{0000000{n}-1111-2222-3333-444444444444}}"/>')
def invert(color): return ext('6F2FDCE9-48DA-4B69-8628-5D25D57E5C99', 'c14', C14, f'<c14:invertSolidFillFmt><c14:spPr xmlns:c14="{C14}"><a:solidFill><a:srgbClr val="{color}"/></a:solidFill></c14:spPr></c14:invertSolidFillFmt>')
def label(xml): return ext('CE6537A1-D6FC-4f65-9D91-7224C49458BB', 'c15', C15, xml)
def filtering(xml): return ext('02D57815-91ED-43cb-92C2-25804820EDAC', 'c15', C15, xml)
def lst(*items): return '<c:extLst>' + ''.join(items) + '</c:extLst>'
def cache(values): return f'<c:ptCount val="{len(values)}"/>' + ''.join(f'<c:pt idx="{i}"><c:v>{v}</c:v></c:pt>' for i, v in enumerate(values))
show = '<c:showLegendKey val="0"/><c:showVal val="0"/><c:showCatName val="0"/><c:showSerName val="0"/><c:showPercent val="0"/><c:showBubbleSize val="0"/>'
fill = '<c:spPr><a:solidFill><a:srgbClr val="00B050"/></a:solidFill></c:spPr>'

point = f'<c:dPt><c:idx val="1"/><c:invertIfNegative val="1"/><c:bubble3D val="0"/>{fill}{lst(invert("FF0000"), unique(1))}</c:dPt>'
one = ('<c:dLbl><c:idx val="0"/><c:layout><c:manualLayout><c:x val="0.05"/><c:y val="-0.05"/></c:manualLayout></c:layout><c:tx><c:rich><a:bodyPr/><a:p>'
       '<a:fld id="{AAAAAAAA-1111-2222-3333-444444444444}" type="CELLRANGE"><a:rPr lang="en-US"/><a:pPr/><a:t>[CELLRANGE]</a:t></a:fld><a:endParaRPr lang="en-US"/></a:p></c:rich></c:tx>' + show
       + lst(label('<c15:layout><c:manualLayout><c:w val="0.2"/><c:h val="0.1"/></c:manualLayout></c15:layout><c15:dlblFieldTable/><c15:showDataLabelsRange val="1"/>'), unique(2)) + '</c:dLbl>')
labels = (f'<c:dLbls>{one}<c:spPr><a:noFill/></c:spPr>{show}'
          + lst(label(f'<c15:spPr xmlns:c15="{C15}"><a:prstGeom prst="wedgeRectCallout"><a:avLst/></a:prstGeom></c15:spPr><c15:showDataLabelsRange val="1"/><c15:showLeaderLines val="1"/>'
                      '<c15:leaderLines><c:spPr><a:ln w="9525"><a:solidFill><a:srgbClr val="123456"/></a:solidFill></a:ln></c:spPr></c15:leaderLines>')) + '</c:dLbls>')
values = "<c:val><c:numRef>" + lst(filtering("<c15:fullRef><c15:sqref>'R &amp; D'!$A$1:$A$4</c15:sqref></c15:fullRef>")) + "<c:f>'R &amp; D'!$A$1:$A$3</c:f><c:numCache><c:formatCode>General</c:formatCode>" + cache([1, -8, 17]) + '</c:numCache></c:numRef></c:val>'
series = (f'<c:ser><c:idx val="0"/><c:order val="0"/>{fill}<c:invertIfNegative val="1"/>{point}{labels}{values}'
          + lst(filtering("<c15:datalabelsRange><c15:f>'R &amp; D'!$B$1:$B$3</c15:f><c15:dlblRangeCache>" + cache(['one', 'two', 'three']) + '</c15:dlblRangeCache></c15:datalabelsRange>'), invert('FF00FF'), unique(3)) + '</c:ser>')
def hidden(n): return (f'<c15:ser><c:idx val="{n}"/><c:order val="{n}"/><c:invertIfNegative val="0"/><c:val><c:numRef>'
                       + lst(filtering("<c15:formulaRef><c15:sqref>'R &amp; D'!$C$1:$C$3</c15:sqref></c15:formulaRef>")) + '<c:numCache><c:formatCode>General</c:formatCode>' + cache([n, 7]) + '</c:numCache></c:numRef></c:val></c15:ser>')
group = lst(filtering(''.join(f'<c15:filteredBarSeries>{hidden(n)}</c15:filteredBarSeries>' for n in (1, 2))))
axis = '<c:scaling><c:orientation val="minMax"/></c:scaling><c:delete val="0"/>'
chart = (f'<c:chartSpace xmlns:c="{C}" xmlns:a="{A}" xmlns:r="{REL}"><c:chart><c:autoTitleDeleted val="1"/><c:plotArea><c:layout/><c:barChart><c:barDir val="col"/><c:grouping val="clustered"/><c:varyColors val="0"/>{series}'
         f'<c:gapWidth val="100"/><c:axId val="111"/><c:axId val="222"/>{group}</c:barChart><c:catAx><c:axId val="111"/>{axis}<c:axPos val="b"/><c:crossAx val="222"/></c:catAx>'
         f'<c:valAx><c:axId val="222"/>{axis}<c:axPos val="l"/><c:crossAx val="111"/></c:valAx></c:plotArea><c:plotVisOnly val="1"/></c:chart></c:chartSpace>')

cell = lambda r, v: f'<c r="{r}"><v>{v}</v></c>' if not isinstance(v, str) else f'<c r="{r}" t="inlineStr"><is><t>{v}</t></is></c>'
rows = ''.join(f'<row r="{i}">{cell(f"A{i}", a)}{cell(f"B{i}", b)}{cell(f"C{i}", c)}</row>' for i, (a, b, c) in enumerate([(1, 'one', 1), (-8, 'two', 7), (17, 'three', 2), (5, 'four', 3)], 1))
parts = {
    'xl/workbook.xml': ('spreadsheetml.sheet.main', f'<workbook xmlns="{MAIN}" xmlns:r="{REL}"><sheets><sheet name="R &amp;amp; D" sheetId="1" r:id="rId1"/></sheets></workbook>'.replace('&amp;amp;', '&amp;')),
    'xl/worksheets/sheet1.xml': ('spreadsheetml.worksheet', f'<worksheet xmlns="{MAIN}" xmlns:r="{REL}"><sheetData>{rows}</sheetData><drawing r:id="rId1"/></worksheet>'),
    'xl/drawings/drawing1.xml': ('drawing', f'<xdr:wsDr xmlns:xdr="{XDR}" xmlns:a="{A}"><xdr:twoCellAnchor><xdr:from><xdr:col>4</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>1</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:from>'
        '<xdr:to><xdr:col>12</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>18</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:to><xdr:graphicFrame macro=""><xdr:nvGraphicFramePr><xdr:cNvPr id="2" name="Chart"/><xdr:cNvGraphicFramePr/></xdr:nvGraphicFramePr>'
        f'<xdr:xfrm><a:off x="0" y="0"/><a:ext cx="0" cy="0"/></xdr:xfrm><a:graphic><a:graphicData uri="{C}"><c:chart xmlns:c="{C}" xmlns:r="{REL}" r:id="rId1"/></a:graphicData></a:graphic></xdr:graphicFrame><xdr:clientData/></xdr:twoCellAnchor></xdr:wsDr>'),
    'xl/charts/chart1.xml': ('drawingml.chart', chart)}
CS = 'http://schemas.microsoft.com/office/drawing/2012/chartStyle'
ref = lambda name, mods='', color='': f'<cs:{name}Ref idx="0"{mods}>{color}</cs:{name}Ref>' if color else f'<cs:{name}Ref idx="0"{mods}/>'
style = (f'<cs:chartStyle xmlns:cs="{CS}" xmlns:a="{A}" id="201">'
         '<cs:axisTitle>' + ref('ln') + ref('fill') + ref('effect') + '<cs:fontRef idx="minor"/></cs:axisTitle>'
         '<cs:chartArea mods="allowNoFillOverride allowNoLineOverride">' + ref('ln', ' mods="ignoreCSTransforms"') + '<cs:lineWidthScale>1.5</cs:lineWidthScale>'
         + ref('fill', color='<a:scrgbClr r="50000" g="0" b="100000"/>') + ref('effect') + '<cs:fontRef idx="minor"/></cs:chartArea></cs:chartStyle>')
links = {'': [('officeDocument', 'xl/workbook.xml')], 'xl/workbook.xml': [('worksheet', 'worksheets/sheet1.xml')], 'xl/worksheets/sheet1.xml': [('drawing', '../drawings/drawing1.xml')], 'xl/drawings/drawing1.xml': [('chart', '../charts/chart1.xml')],
         'xl/charts/chart1.xml': [('chartStyle', 'style1.xml')]}
f = {'[Content_Types].xml': HEAD + '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
     + ''.join(f'<Override PartName="/{n}" ContentType="{CT}{t}+xml"/>' for n, (t, _) in parts.items())
     + '<Override PartName="/xl/charts/style1.xml" ContentType="application/vnd.ms-office.chartstyle+xml"/></Types>'}
for part, items in links.items():
    folder, _, base = part.rpartition('/')
    f[(folder + '/' if folder else '') + f'_rels/{base}.rels'] = rels(items).replace(REL + '/chartStyle', 'http://schemas.microsoft.com/office/2011/relationships/chartStyle')
f.update({n: HEAD + xml for n, (_, xml) in parts.items()})
f['xl/charts/style1.xml'] = HEAD + style
with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED) as z:
    for n, d in f.items(): z.writestr(zipfile.ZipInfo(n, (2026, 1, 1, 0, 0, 0)), d, zipfile.ZIP_DEFLATED)
