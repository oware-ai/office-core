#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate the sources of nested_table.doc, wrap_side.doc, bookmarks.doc, freeform.ppt, show.ppt, shadowed_text.ppt, rules.xls and charts.xls.

    python3 old_formats.py <folder>
    soffice --headless --convert-to doc nested_table.docx wrap_side.docx bookmarks.docx
    soffice --headless --convert-to ppt freeform.pptx show.pptx shadowed_text.pptx
    soffice --headless --convert-to xls rules.xlsx charts.xlsx
"""
import os
import sys
import zipfile

HEAD = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
OD = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships'
A = 'http://schemas.openxmlformats.org/drawingml/2006/main'
P = 'http://schemas.openxmlformats.org/presentationml/2006/main'
W = 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'
X = 'http://schemas.openxmlformats.org/spreadsheetml/2006/main'
CT = 'application/vnd.openxmlformats-officedocument.'


def save(name, parts, rels):
    """parts: {name: (content type, xml)}, rels: {part: [(type, target)]}"""
    with zipfile.ZipFile(os.path.join(sys.argv[1], name), 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('[Content_Types].xml', HEAD + '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
                   '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
                   + ''.join(f'<Override PartName="/{n}" ContentType="{CT}{t}+xml"/>' for n, (t, _) in parts.items()) + '</Types>')
        for part, items in rels.items():
            folder, base = os.path.split(part)
            z.writestr(os.path.join(folder, '_rels', base + '.rels'), HEAD
                       + '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
                       + ''.join(f'<Relationship Id="rId{i}" Type="{OD}/{t}" Target="{target}"/>' for i, (t, target) in enumerate(items, 1))
                       + '</Relationships>')
        for n, (_, xml) in parts.items():
            z.writestr(n, HEAD + xml)


# A table in the last cell of the text, without a paragraph after it
par = lambda text: f'<w:p><w:r><w:t>{text}</w:t></w:r></w:p>'
cell = lambda content, width: f'<w:tc><w:tcPr><w:tcW w:w="{width}" w:type="dxa"/></w:tcPr>{content}</w:tc>'
table = lambda rows, *widths: ('<w:tbl><w:tblPr><w:tblW w:w="0" w:type="auto"/><w:tblBorders>' + ''.join(f'<w:{side} w:val="single" w:sz="8" w:space="0" w:color="4F81BD"/>' for side in ('top', 'left', 'bottom', 'right')) + '</w:tblBorders></w:tblPr><w:tblGrid>'
                              + ''.join(f'<w:gridCol w:w="{w}"/>' for w in widths) + '</w:tblGrid>'
                              + ''.join('<w:tr>' + ''.join(cell(c, w) for c, w in zip(row, widths)) + '</w:tr>' for row in rows) + '</w:tbl>')
inner = table([[par('Inner 1'), par('Inner 2')], [par('Inner 3'), par('Inner 4')]], 1500, 2500)
save('nested_table.docx', {'word/document.xml': ('wordprocessingml.document.main',
     f'<w:document xmlns:w="{W}"><w:body>{par("Before")}{table([[par("Outer 1"), inner + par("Outer 2")]], 3000, 5000)}<w:sectPr/></w:body></w:document>')},
     {'': [('officeDocument', 'word/document.xml')]})

# Bookmarks that overlap, and end in another order than they start, a tracked change and the numbers of footnotes
start = lambda i, name: f'<w:bookmarkStart w:id="{i}" w:name="{name}"/>'
end = lambda i: f'<w:bookmarkEnd w:id="{i}"/>'
run = lambda text: f'<w:r><w:t xml:space="preserve">{text}</w:t></w:r>'
note = lambda i, content: f'<w:footnote w:id="{i}"' + (' w:type="separator"' if i == 0 else ' w:type="continuationSeparator"' if i == 1 else '') + f'><w:p>{content}</w:p></w:footnote>'
save('bookmarks.docx', {'word/document.xml': ('wordprocessingml.document.main',
     f'<w:document xmlns:w="{W}"><w:body><w:p>{start(1, "Outer")}{run("One ")}{start(2, "First")}{run("two ")}{start(3, "Second")}{run("three ")}{end(2)}{run("four")}</w:p>'
     f'<w:p>{end(3)}{run("Five ")}{start(4, "Short")}{run("six")}{end(4)}{run(" seven")}{end(1)}</w:p>'
     f'<w:p><w:ins w:id="9" w:author="Ann" w:date="2026-09-09T09:09:00Z">{run("Eight")}</w:ins><w:r><w:footnoteReference w:id="2"/></w:r></w:p>'
     f'<w:p>{start(5, "Last")}{run("Nine")}{end(5)}</w:p>'
     '<w:sectPr><w:footnotePr><w:numFmt w:val="lowerRoman"/><w:numStart w:val="3"/></w:footnotePr></w:sectPr></w:body></w:document>'),
     'word/footnotes.xml': ('wordprocessingml.footnotes', f'<w:footnotes xmlns:w="{W}">' + note(0, '<w:r><w:separator/></w:r>')
                            + note(1, '<w:r><w:continuationSeparator/></w:r>') + note(2, '<w:r><w:footnoteRef/></w:r>' + run(' Note')) + '</w:footnotes>'),
     'word/settings.xml': ('wordprocessingml.settings', f'<w:settings xmlns:w="{W}"><w:footnotePr><w:numFmt w:val="lowerRoman"/><w:numStart w:val="3"/>'
                           '<w:footnote w:id="0"/><w:footnote w:id="1"/></w:footnotePr></w:settings>')},
     {'': [('officeDocument', 'word/document.xml')], 'word/document.xml': [('footnotes', 'footnotes.xml'), ('settings', 'settings.xml')]})

# Text only to the right of a text box
WP = 'http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing'
WPS = 'http://schemas.microsoft.com/office/word/2010/wordprocessingShape'
box = (f'<w:p><w:r><w:drawing><wp:anchor distT="0" distB="0" distL="0" distR="0" simplePos="0" relativeHeight="2" behindDoc="0" locked="0" layoutInCell="1" allowOverlap="1">'
       '<wp:simplePos x="0" y="0"/><wp:positionH relativeFrom="column"><wp:posOffset>1000000</wp:posOffset></wp:positionH><wp:positionV relativeFrom="paragraph"><wp:posOffset>0</wp:posOffset></wp:positionV>'
       '<wp:extent cx="1500000" cy="900000"/><wp:wrapSquare wrapText="right"/><wp:docPr id="1" name="Box"/><wp:cNvGraphicFramePr/>'
       f'<a:graphic><a:graphicData uri="{WPS}"><wps:wsp><wps:cNvSpPr txBox="1"/><wps:spPr><a:xfrm><a:off x="0" y="0"/><a:ext cx="1500000" cy="900000"/></a:xfrm>'
       '<a:prstGeom prst="rect"><a:avLst/></a:prstGeom></wps:spPr>'
       f'<wps:txbx><w:txbxContent>{par("In the box")}</w:txbxContent></wps:txbx><wps:bodyPr/></wps:wsp></a:graphicData></a:graphic></wp:anchor></w:drawing></w:r><w:r><w:t>Beside it</w:t></w:r></w:p>')
save('wrap_side.docx', {'word/document.xml': ('wordprocessingml.document.main',
     f'<w:document xmlns:w="{W}" xmlns:wp="{WP}" xmlns:wps="{WPS}" xmlns:a="{A}"><w:body>{box}<w:sectPr/></w:body></w:document>')},
     {'': [('officeDocument', 'word/document.xml')]})

# A freeform with text and one without
points = [(0, 0), (900000, 300000), (700000, 900000), (100000, 700000)]
geometry = ('<a:custGeom><a:avLst/><a:gdLst/><a:ahLst/><a:cxnLst/><a:rect l="0" t="0" r="r" b="b"/><a:pathLst><a:path w="900000" h="900000">'
            + ''.join(f'<a:{"lnTo" if i else "moveTo"}><a:pt x="{x}" y="{y}"/></a:{"lnTo" if i else "moveTo"}>' for i, (x, y) in enumerate(points))
            + '<a:close/></a:path></a:pathLst></a:custGeom>')
shape = lambda i, text: (f'<p:sp><p:nvSpPr><p:cNvPr id="{i}" name="Freeform {i}"/><p:cNvSpPr/><p:nvPr/></p:nvSpPr><p:spPr><a:xfrm><a:off x="{i}000000" y="1000000"/>'
                         f'<a:ext cx="900000" cy="900000"/></a:xfrm>{geometry}<a:solidFill><a:srgbClr val="00B050"/></a:solidFill></p:spPr>'
                         f'<p:txBody><a:bodyPr/><a:p>{text and f"<a:r><a:rPr lang=\"en-US\"/><a:t>{text}</a:t></a:r>"}</a:p></p:txBody></p:sp>')
group = '<p:nvGrpSpPr><p:cNvPr id="1" name=""/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr/>'
tree = lambda tag, shapes, rest: f'<p:{tag} xmlns:a="{A}" xmlns:p="{P}" xmlns:r="{OD}"><p:cSld><p:spTree>{group}{shapes}</p:spTree></p:cSld>{rest}</p:{tag}>'
colours = ''.join(f'<a:{n}><a:srgbClr val="{v}"/></a:{n}>' for n, v in zip(
    'dk1 lt1 dk2 lt2 accent1 accent2 accent3 accent4 accent5 accent6 hlink folHlink'.split(),
    '000000 FFFFFF 1F497D EEECE1 4F81BD C0504D 9BBB59 8064A2 4BACC6 F79646 0000FF 800080'.split()))
font = '<a:latin typeface="Arial"/><a:ea typeface=""/><a:cs typeface=""/>'
fill, line = '<a:solidFill><a:schemeClr val="phClr"/></a:solidFill>', '<a:ln><a:solidFill><a:schemeClr val="phClr"/></a:solidFill></a:ln>'
effect = '<a:effectStyle><a:effectLst/></a:effectStyle>'
theme = (f'<a:theme xmlns:a="{A}" name="T"><a:themeElements><a:clrScheme name="T">{colours}</a:clrScheme><a:fontScheme name="T"><a:majorFont>{font}</a:majorFont>'
         f'<a:minorFont>{font}</a:minorFont></a:fontScheme><a:fmtScheme name="T"><a:fillStyleLst>{fill * 3}</a:fillStyleLst><a:lnStyleLst>{line * 3}</a:lnStyleLst>'
         f'<a:effectStyleLst>{effect * 3}</a:effectStyleLst><a:bgFillStyleLst>{fill * 3}</a:bgFillStyleLst></a:fmtScheme></a:themeElements></a:theme>')
mapping = ('<p:clrMap bg1="lt1" tx1="dk1" bg2="lt2" tx2="dk2" accent1="accent1" accent2="accent2" accent3="accent3" accent4="accent4" accent5="accent5" '
           'accent6="accent6" hlink="hlink" folHlink="folHlink"/><p:sldLayoutIdLst><p:sldLayoutId id="2147483649" r:id="rId1"/></p:sldLayoutIdLst>')
own = '<p:clrMapOvr><a:masterClrMapping/></p:clrMapOvr>'
# Only the slide shows its number, not the whole presentation
number = ('<p:sp><p:nvSpPr><p:cNvPr id="9" name="Slide number"/><p:cNvSpPr><a:spLocks noGrp="1"/></p:cNvSpPr><p:nvPr><p:ph type="sldNum" sz="quarter" idx="9"/></p:nvPr></p:nvSpPr>'
          '<p:spPr><a:xfrm><a:off x="6500000" y="6300000"/><a:ext cx="2000000" cy="360000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom></p:spPr>'
          '<p:txBody><a:bodyPr/><a:p><a:fld id="{A359B368-D1A6-4AB5-87D2-BB589802B32F}" type="slidenum"><a:rPr lang="en-US"/><a:t>1</a:t></a:fld></a:p></p:txBody></p:sp>')
save('freeform.pptx', {
    'ppt/presentation.xml': ('presentationml.presentation.main', f'<p:presentation xmlns:a="{A}" xmlns:p="{P}" xmlns:r="{OD}"><p:sldMasterIdLst><p:sldMasterId id="2147483648" r:id="rId1"/>'
                             '</p:sldMasterIdLst><p:sldIdLst><p:sldId id="256" r:id="rId2"/></p:sldIdLst><p:sldSz cx="9144000" cy="6858000"/><p:notesSz cx="6858000" cy="9144000"/></p:presentation>'),
    'ppt/slides/slide1.xml': ('presentationml.slide', tree('sld', shape(2, 'Text in a freeform') + shape(4, '') + number, own)),
    'ppt/slideLayouts/slideLayout1.xml': ('presentationml.slideLayout', tree('sldLayout', number, own)),
    'ppt/slideMasters/slideMaster1.xml': ('presentationml.slideMaster', tree('sldMaster', number, mapping)),
    'ppt/theme/theme1.xml': ('theme', theme)},
    {'': [('officeDocument', 'ppt/presentation.xml')], 'ppt/presentation.xml': [('slideMaster', 'slideMasters/slideMaster1.xml'), ('slide', 'slides/slide1.xml')],
     'ppt/slides/slide1.xml': [('slideLayout', '../slideLayouts/slideLayout1.xml')], 'ppt/slideLayouts/slideLayout1.xml': [('slideMaster', '../slideMasters/slideMaster1.xml')],
     'ppt/slideMasters/slideMaster1.xml': [('slideLayout', '../slideLayouts/slideLayout1.xml'), ('theme', '../theme/theme1.xml')]})

# Connectors between shapes, shadows in several directions, a custom show, a slide of its own size, transitions, animations and fields, links and languages in a text
def item(i, preset, x, y, more='', text=''):
    return (f'<p:sp><p:nvSpPr><p:cNvPr id="{i}" name="Item {i}"/><p:cNvSpPr/><p:nvPr/></p:nvSpPr><p:spPr><a:xfrm><a:off x="{x}" y="{y}"/><a:ext cx="1000000" cy="800000"/></a:xfrm>'
            f'<a:prstGeom prst="{preset}"><a:avLst/></a:prstGeom><a:solidFill><a:srgbClr val="4F81BD"/></a:solidFill>{more}</p:spPr>'
            f'<p:txBody><a:bodyPr/><a:p><a:r><a:rPr lang="en-US"/><a:t>{text or f"Item {i}"}</a:t></a:r></a:p></p:txBody></p:sp>')


def connector(i, preset, ends, x, y, cx, cy):
    return (f'<p:cxnSp><p:nvCxnSpPr><p:cNvPr id="{i}" name="Connector {i}"/><p:cNvCxnSpPr>{ends}</p:cNvCxnSpPr><p:nvPr/></p:nvCxnSpPr><p:spPr><a:xfrm><a:off x="{x}" y="{y}"/>'
            f'<a:ext cx="{cx}" cy="{cy}"/></a:xfrm><a:prstGeom prst="{preset}"><a:avLst/></a:prstGeom><a:ln w="12700"><a:solidFill><a:srgbClr val="FF0000"/></a:solidFill></a:ln></p:spPr></p:cxnSp>')


def shadow(distance, direction):
    return f'<a:effectLst><a:outerShdw dist="{distance}" dir="{direction}" algn="ctr" rotWithShape="0"><a:srgbClr val="808080"/></a:outerShdw></a:effectLst>'


def effect_node(i, shape, preset, kind, behaviour):
    return (f'<p:par><p:cTn id="{i}" fill="hold"><p:stCondLst><p:cond delay="indefinite"/></p:stCondLst><p:childTnLst><p:par><p:cTn id="{i + 1}" fill="hold"><p:stCondLst><p:cond delay="0"/></p:stCondLst>'
            f'<p:childTnLst><p:par><p:cTn id="{i + 2}" presetID="{preset}" presetClass="{kind}" presetSubtype="0" fill="hold" nodeType="clickEffect"><p:stCondLst><p:cond delay="0"/></p:stCondLst>'
            f'<p:childTnLst>{behaviour(i + 3, f"<p:tgtEl><p:spTgt spid=\"{shape}\"/></p:tgtEl>")}</p:childTnLst></p:cTn></p:par></p:childTnLst></p:cTn></p:par></p:childTnLst></p:cTn></p:par>')


fade = lambda i, target: (f'<p:set><p:cBhvr><p:cTn id="{i}" dur="1" fill="hold"><p:stCondLst><p:cond delay="0"/></p:stCondLst></p:cTn>{target}<p:attrNameLst><p:attrName>style.visibility</p:attrName>'
                          f'</p:attrNameLst></p:cBhvr><p:to><p:strVal val="visible"/></p:to></p:set><p:animEffect transition="in" filter="fade"><p:cBhvr><p:cTn id="{i + 1}" dur="700"/>{target}</p:cBhvr></p:animEffect>')
move = lambda i, target: (f'<p:animMotion origin="layout" path="M 0 0 L 0.25 0.1 E" pathEditMode="relative" ptsTypes="AA"><p:cBhvr><p:cTn id="{i}" dur="2000" fill="hold"/>{target}<p:attrNameLst>'
                          '<p:attrName>ppt_x</p:attrName><p:attrName>ppt_y</p:attrName></p:attrNameLst></p:cBhvr></p:animMotion>')
spin = lambda i, target: (f'<p:animRot by="21600000"><p:cBhvr><p:cTn id="{i}" dur="2000" fill="hold"/>{target}<p:attrNameLst><p:attrName>r</p:attrName></p:attrNameLst></p:cBhvr></p:animRot>')
timing = ('<p:timing><p:tnLst><p:par><p:cTn id="1" dur="indefinite" restart="never" nodeType="tmRoot"><p:childTnLst><p:seq concurrent="1" nextAc="seek"><p:cTn id="2" dur="indefinite" nodeType="mainSeq">'
          f'<p:childTnLst>{effect_node(3, 2, 10, "entr", fade)}{effect_node(10, 3, 0, "path", move)}{effect_node(20, 2, 8, "emph", spin)}</p:childTnLst></p:cTn><p:prevCondLst><p:cond evt="onPrev" delay="0"><p:tgtEl><p:sldTgt/></p:tgtEl></p:cond></p:prevCondLst>'
          '<p:nextCondLst><p:cond evt="onNext" delay="0"><p:tgtEl><p:sldTgt/></p:tgtEl></p:cond></p:nextCondLst></p:seq></p:childTnLst></p:cTn></p:par></p:tnLst></p:timing>')
field = lambda kind, text: f'<a:fld id="{{B897A1C4-0B58-4A4E-9B1C-5E0C1D3A7F20}}" type="{kind}"><a:rPr lang="en-US"/><a:t>{text}</a:t></a:fld>'
words = lambda text: f'<a:r><a:rPr lang="en-US"/><a:t>{text}</a:t></a:r>'
fields = words('5 * 3, slide ') + field('slidenum', '7') + words(' on ') + field('datetime1', '9/9/2026') + words(', the end')
# A link after a line break, a word in another language and an empty last paragraph
jump = '<a:hlinkClick r:id="" action="ppaction://hlinkshowjump?jump=firstslide"/>'
lines = (words('One') + '<a:br><a:rPr lang="en-US"/></a:br>' + words('two ') + f'<a:r><a:rPr lang="en-US">{jump}</a:rPr><a:t>link</a:t></a:r>' + words(' and ') + '<a:r><a:rPr lang="da-DK"/><a:t>dansk</a:t></a:r></a:p>'
         '<a:p><a:endParaRPr lang="en-US" sz="4000"/>')
slides = [
    tree('sld', item(2, 'rect', 500000, 500000) + item(3, 'ellipse', 4000000, 500000) + item(4, 'rect', 4000000, 3000000)
         + connector(5, 'straightConnector1', '<a:stCxn id="2" idx="3"/><a:endCxn id="3" idx="2"/>', 1500000, 900000, 2500000, 0)
         + connector(6, 'bentConnector3', '<a:stCxn id="2" idx="3"/><a:endCxn id="4" idx="1"/>', 1500000, 900000, 2500000, 2500000)
         + connector(7, 'straightConnector1', '', 500000, 4500000, 2000000, 500000), own),
    tree('sld', item(2, 'rect', 500000, 500000, shadow(100000, 5400000)) + item(3, 'rect', 3000000, 500000, shadow(100000, 19800000))
         + item(4, 'rect', 500000, 3000000, shadow(100000, 0)) + item(5, 'rect', 3000000, 3000000, shadow(100000, 12600000)), own + '<p:transition spd="slow" advClick="0" advTm="3000"><p:push dir="u"/></p:transition>' + timing),
    tree('sld', item(2, 'rect', 500000, 500000).replace('<a:r><a:rPr lang="en-US"/><a:t>Item 2</a:t></a:r>', fields)
         + item(3, 'rect', 3000000, 3000000).replace('<a:r><a:rPr lang="en-US"/><a:t>Item 3</a:t></a:r>', lines), own + '<p:transition><p:split orient="vert" dir="in"/></p:transition>').replace('<p:sld ', '<p:sld show="0" ', 1)]
save('show.pptx', {
    'ppt/presentation.xml': ('presentationml.presentation.main', f'<p:presentation xmlns:a="{A}" xmlns:p="{P}" xmlns:r="{OD}" firstSlideNum="5"><p:sldMasterIdLst><p:sldMasterId id="2147483648" r:id="rId1"/>'
                             '</p:sldMasterIdLst><p:sldIdLst><p:sldId id="256" r:id="rId2"/><p:sldId id="257" r:id="rId3"/><p:sldId id="258" r:id="rId4"/></p:sldIdLst><p:sldSz cx="10080625" cy="5670550"/>'
                             '<p:notesSz cx="6858000" cy="9144000"/><p:custShowLst><p:custShow name="Short &amp; sweet" id="0"><p:sldLst><p:sld r:id="rId4"/><p:sld r:id="rId2"/></p:sldLst></p:custShow></p:custShowLst></p:presentation>'),
    'ppt/presProps.xml': ('presentationml.presProps', f'<p:presentationPr xmlns:a="{A}" xmlns:p="{P}" xmlns:r="{OD}"><p:showPr loop="1" showNarration="1" useTimings="0"><p:kiosk restart="120000"/><p:custShow id="0"/>'
                          '<p:penClr><a:srgbClr val="00FF00"/></p:penClr></p:showPr></p:presentationPr>'),
    **{f'ppt/slides/slide{i}.xml': ('presentationml.slide', xml) for i, xml in enumerate(slides, 1)},
    'ppt/slideLayouts/slideLayout1.xml': ('presentationml.slideLayout', tree('sldLayout', '', own)),
    'ppt/slideMasters/slideMaster1.xml': ('presentationml.slideMaster', tree('sldMaster', '', mapping)),
    'ppt/theme/theme1.xml': ('theme', theme)},
    {'': [('officeDocument', 'ppt/presentation.xml')],
     'ppt/presentation.xml': [('slideMaster', 'slideMasters/slideMaster1.xml')] + [('slide', f'slides/slide{i}.xml') for i in (1, 2, 3)] + [('presProps', 'presProps.xml')],
     **{f'ppt/slides/slide{i}.xml': [('slideLayout', '../slideLayouts/slideLayout1.xml')] for i in (1, 2, 3)}, 'ppt/slideLayouts/slideLayout1.xml': [('slideMaster', '../slideMasters/slideMaster1.xml')],
     'ppt/slideMasters/slideMaster1.xml': [('slideLayout', '../slideLayouts/slideLayout1.xml'), ('theme', '../theme/theme1.xml')]})

# A text with a shadow and a font of its own
save('shadowed_text.pptx', {
    'ppt/presentation.xml': ('presentationml.presentation.main', f'<p:presentation xmlns:a="{A}" xmlns:p="{P}" xmlns:r="{OD}"><p:sldMasterIdLst><p:sldMasterId id="2147483648" r:id="rId1"/>'
                             '</p:sldMasterIdLst><p:sldIdLst><p:sldId id="256" r:id="rId2"/></p:sldIdLst><p:sldSz cx="9144000" cy="6858000"/><p:notesSz cx="6858000" cy="9144000"/></p:presentation>'),
    'ppt/slides/slide1.xml': ('presentationml.slide', tree('sld', item(2, 'rect', 500000, 500000).replace('<a:rPr lang="en-US"/>', f'<a:rPr lang="en-US">{shadow(38100, 2700000)}<a:latin typeface="This &amp; That"/></a:rPr>'), own)),
    'ppt/slideLayouts/slideLayout1.xml': ('presentationml.slideLayout', tree('sldLayout', '', own)),
    'ppt/slideMasters/slideMaster1.xml': ('presentationml.slideMaster', tree('sldMaster', '', mapping)),
    'ppt/theme/theme1.xml': ('theme', theme)},
    {'': [('officeDocument', 'ppt/presentation.xml')], 'ppt/presentation.xml': [('slideMaster', 'slideMasters/slideMaster1.xml'), ('slide', 'slides/slide1.xml')],
     'ppt/slides/slide1.xml': [('slideLayout', '../slideLayouts/slideLayout1.xml')], 'ppt/slideLayouts/slideLayout1.xml': [('slideMaster', '../slideMasters/slideMaster1.xml')],
     'ppt/slideMasters/slideMaster1.xml': [('slideLayout', '../slideLayouts/slideLayout1.xml'), ('theme', '../theme/theme1.xml')]})

# LibreOffice writes a record of its own for the colour scale in the middle
rule = lambda column, xml: f'<conditionalFormatting sqref="{column}1:{column}3">{xml}</conditionalFormatting>'
scale = '<colorScale><cfvo type="min"/><cfvo type="max"/><color rgb="FFFF0000"/><color rgb="FF00B050"/></colorScale>'
formulas = ('<row r="5"><c r="A5" t="b"><f>A1=1</f><v>1</v></c><c r="B5"><f t="array" ref="B5:C5">A1:B1*2</f><v>2</v></c><c r="C5"><v>2</v></c></row>'
            '<row r="7"><c r="A7"><f>A1*10</f><v>10</v></c><c r="B7"><v>4</v></c><c r="C7"><v>5</v></c></row>'
            '<row r="8"><c r="A8"/><c r="B8"><f t="dataTable" ref="B8:C8" dt2D="0" dtr="1" r1="A1"/><v>40</v></c><c r="C8"><v>50</v></c></row>')
save('rules.xlsx', {
    'xl/workbook.xml': ('spreadsheetml.sheet.main', f'<workbook xmlns="{X}" xmlns:r="{OD}"><sheets><sheet name="Rules" sheetId="1" r:id="rId1"/></sheets></workbook>'),
    'xl/worksheets/sheet1.xml': ('spreadsheetml.worksheet', f'<worksheet xmlns="{X}"><sheetData>'
        + ''.join(f'<row r="{r}">' + ''.join(f'<c r="{c}{r}"><v>{r}</v></c>' for c in 'ABC') + '</row>' for r in (1, 2, 3)) + formulas + '</sheetData>'
        + rule('A', '<cfRule type="cellIs" dxfId="0" priority="1" operator="greaterThan"><formula>1</formula></cfRule>')
        + rule('B', f'<cfRule type="colorScale" priority="2">{scale}</cfRule>')
        + rule('C', '<cfRule type="expression" dxfId="0" priority="3"><formula>$C1=2</formula></cfRule>') + '</worksheet>'),
    'xl/styles.xml': ('spreadsheetml.styles', f'<styleSheet xmlns="{X}"><fonts count="1"><font><sz val="11"/><name val="Arial"/></font></fonts><fills count="1"><fill><patternFill patternType="none"/></fill></fills>'
        '<borders count="1"><border/></borders><cellXfs count="1"><xf numFmtId="0" fontId="0" fillId="0" borderId="0"/></cellXfs>'
        '<dxfs count="1"><dxf><font><color rgb="FFFF0000"/></font></dxf></dxfs></styleSheet>')},
    {'': [('officeDocument', 'xl/workbook.xml')], 'xl/workbook.xml': [('worksheet', 'worksheets/sheet1.xml'), ('styles', 'styles.xml')]})

# Bars and a line with an axis of its own on the right; the categories cross the values at 5. And 3-D bars on top of each other
C = 'http://schemas.openxmlformats.org/drawingml/2006/chart'
XDR = 'http://schemas.openxmlformats.org/drawingml/2006/spreadsheetDrawing'
def series(n, more=''):
    col = 'BCD'[n]
    return (f'<c:ser><c:idx val="{n}"/><c:order val="{n}"/>{more}<c:cat><c:strRef><c:f>Data!$A$1:$A$3</c:f></c:strRef></c:cat>'
            f'<c:val><c:numRef><c:f>Data!${col}$1:${col}$3</c:f></c:numRef></c:val></c:ser>')
def axis(kind, own, other, pos, crosses, more=''):
    return (f'<c:{kind}><c:axId val="{own}"/><c:scaling><c:orientation val="minMax"/></c:scaling><c:delete val="0"/><c:axPos val="{pos}"/>'
            f'<c:crossAx val="{other}"/><c:{crosses[0]} val="{crosses[1]}"/>{more}</c:{kind}>')
def chart(plot, view=''):
    return (f'<c:chartSpace xmlns:c="{C}" xmlns:a="{A}"><c:chart><c:autoTitleDeleted val="1"/>{view}'
            f'<c:plotArea><c:layout/>{plot}</c:plotArea><c:plotVisOnly val="1"/></c:chart></c:chartSpace>')
between, zero = '<c:crossBetween val="between"/>', ('crosses', 'autoZero')
two = chart('<c:barChart><c:barDir val="col"/><c:grouping val="clustered"/><c:varyColors val="0"/>' + series(0) + '<c:gapWidth val="150"/><c:axId val="1"/><c:axId val="2"/></c:barChart>'
            '<c:lineChart><c:grouping val="standard"/><c:varyColors val="0"/>' + series(1, '<c:marker><c:symbol val="none"/></c:marker>') + '<c:marker val="1"/><c:axId val="3"/><c:axId val="4"/></c:lineChart>'
            + axis('catAx', 1, 2, 'b', ('crossesAt', 5)) + axis('valAx', 2, 1, 'l', zero, between)
            + axis('catAx', 3, 4, 'b', zero) + axis('valAx', 4, 3, 'r', ('crosses', 'max'), between))
deep = chart('<c:bar3DChart><c:barDir val="col"/><c:grouping val="stacked"/><c:varyColors val="0"/>' + series(0) + series(1) + '<c:gapWidth val="150"/><c:shape val="box"/><c:axId val="1"/><c:axId val="2"/><c:axId val="0"/></c:bar3DChart>'
             + axis('catAx', 1, 2, 'b', zero) + axis('valAx', 2, 1, 'l', zero, between), '<c:view3D><c:rotX val="15"/><c:rotY val="20"/><c:rAngAx val="1"/></c:view3D>')
def frame(n):
    cell = lambda name, col, row: f'<xdr:{name}><xdr:col>{col}</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>{row}</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:{name}>'
    return ('<xdr:twoCellAnchor>' + cell('from', 5, n * 16 - 15) + cell('to', 12, n * 16 - 1) + f'<xdr:graphicFrame macro=""><xdr:nvGraphicFramePr><xdr:cNvPr id="{n + 1}" name="Chart {n}"/><xdr:cNvGraphicFramePr/></xdr:nvGraphicFramePr>'
            f'<xdr:xfrm><a:off x="0" y="0"/><a:ext cx="0" cy="0"/></xdr:xfrm><a:graphic><a:graphicData uri="{C}"><c:chart xmlns:c="{C}" r:id="rId{n}"/></a:graphicData></a:graphic></xdr:graphicFrame><xdr:clientData/></xdr:twoCellAnchor>')
rows = ''.join(f'<row r="{r}"><c r="A{r}" t="inlineStr"><is><t>{name}</t></is></c>' + ''.join(f'<c r="{c}{r}"><v>{v}</v></c>' for c, v in zip('BC', values)) + '</row>'
               for r, (name, values) in enumerate([('One', (10, 200)), ('Two', (20, 100)), ('Three', (30, 400))], 1))
save('charts.xlsx', {
    'xl/workbook.xml': ('spreadsheetml.sheet.main', f'<workbook xmlns="{X}" xmlns:r="{OD}"><sheets><sheet name="Data" sheetId="1" r:id="rId1"/></sheets></workbook>'),
    'xl/worksheets/sheet1.xml': ('spreadsheetml.worksheet', f'<worksheet xmlns="{X}" xmlns:r="{OD}"><sheetData>{rows}</sheetData><drawing r:id="rId1"/></worksheet>'),
    'xl/drawings/drawing1.xml': ('drawing', f'<xdr:wsDr xmlns:xdr="{XDR}" xmlns:a="{A}" xmlns:r="{OD}">{frame(1)}{frame(2)}</xdr:wsDr>'),
    'xl/charts/chart1.xml': ('drawingml.chart', two), 'xl/charts/chart2.xml': ('drawingml.chart', deep)},
    {'': [('officeDocument', 'xl/workbook.xml')], 'xl/workbook.xml': [('worksheet', 'worksheets/sheet1.xml')], 'xl/worksheets/sheet1.xml': [('drawing', '../drawings/drawing1.xml')],
     'xl/drawings/drawing1.xml': [('chart', '../charts/chart1.xml'), ('chart', '../charts/chart2.xml')]})
