#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate modern_comments.pptx: modern comments with all that PowerPoint writes for them.

A comment on a shape with formatted text, a reaction and two replies, and a resolved task on the slide. The slide has a
number that the converter doesn't give to its slides. Two authors have the same name.

    python3 modern_comments.py ../../../PPTXFormat/test/ExampleFiles/modern_comments.pptx modern_comments.pptx
"""
import re
import sys
import zipfile

source, target = sys.argv[1:]
with zipfile.ZipFile(source) as z:
    files = {n: z.read(n) for n in z.namelist() if not n.endswith('/')}

P188 = 'xmlns:p188="http://schemas.microsoft.com/office/powerpoint/2018/8/main"'
NS = ('xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main" '
      'xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships" ' + P188)
PC = 'xmlns:pc="http://schemas.microsoft.com/office/powerpoint/2013/main/command"'
AC = 'xmlns:ac="http://schemas.microsoft.com/office/drawing/2013/main/command"'
guid = lambda n: '{%s-0000-4000-8000-%012d}' % (str(n) * 8, n)
ANNA, BO, BO2 = guid(1), guid(2), guid(3)

author = lambda i, name, initials, user: (f'<p188:author id="{i}" name="{name}" initials="{initials}" '
                                          f'userId="S::{user}" providerId="AD"/>')
files['ppt/authors.xml'] = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    f'<p188:authorLst {NS}>' + author(ANNA, 'Anna &amp; Co', 'A', 'anna@example.com::1') + author(BO, 'Bo Berg', 'BB', 'bo@example.com::2')
    + author(BO2, 'Bo Berg', 'BB', 'bo2@example.com::3') + '</p188:authorLst>').encode()

body = lambda xml: f'<p188:txBody><a:bodyPr/><a:lstStyle/>{xml}</p188:txBody>'
link = ('<a:p><a:r><a:rPr lang="da-DK"><a:hlinkClick r:id="rId7" tooltip="Read r:id"/></a:rPr><a:t>a r:id link</a:t></a:r>'
        '<a:r><a:rPr lang="da-DK"><a:hlinkClick r:id="rId3"/></a:rPr><a:t>mail</a:t></a:r></a:p>')
files['ppt/comments/_rels/modernComment1.xml.rels'] = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">' + ''.join(
        f'<Relationship Id="{i}" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/hyperlink" Target="{t}" TargetMode="External"/>'
        for i, t in (('rId3', 'mailto:anna@example.com?subject=a b'), ('rId7', 'https://example.com/x?a=1&amp;b=&quot;2&quot;#c'))) + '</Relationships>').encode()
reaction = ('<p188:extLst><p:ext xmlns:p="http://schemas.openxmlformats.org/presentationml/2006/main" uri="{57CB4572-C831-44C2-8A1C-0ADB6CCDFE69}">'
            f'<p223:reactions><p223:rxn type="&#x1F44D;"><p223:instance time="2026-10-16T10:09:00.000" authorId="{BO}"/></p223:rxn></p223:reactions></p:ext></p188:extLst>')
files['ppt/comments/modernComment1.xml'] = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    f'<p188:cmLst {NS} xmlns:p223="http://schemas.microsoft.com/office/powerpoint/2022/03/main">'
    f'<p188:cm id="{guid(4)}" authorId="{ANNA}" created="2026-10-16T10:00:00.123">'
    f'<ac:deMkLst {AC}><pc:docMk {PC}/><pc:sldMk {PC} cId="123456" sldId="777"/><ac:spMk id="2" creationId="{guid(5)}"/></ac:deMkLst>'
    f'<p188:pos x="1587500" y="3175001"/>'
    f'<p188:replyLst><p188:reply id="{guid(6)}" authorId="{BO}" created="2026-10-16T10:01:00.456">'
    + body('<a:p><a:r><a:rPr lang="da-DK"/><a:t>First reply</a:t></a:r></a:p>') + '</p188:reply>'
    f'<p188:reply id="{guid(7)}" authorId="{BO2}" created="2026-10-16T10:02:00.789">'
    + body('<a:p><a:r><a:rPr lang="da-DK"/><a:t>Second reply</a:t></a:r></a:p>' + link) + '</p188:reply></p188:replyLst>'
    + body('<a:p><a:r><a:rPr lang="da-DK" b="1"/><a:t>Bold &lt;1&gt;</a:t></a:r><a:r><a:rPr lang="da-DK"/><a:t> </a:t></a:r>'
           '<a:r><a:rPr lang="da-DK"/><a:t>plain</a:t></a:r></a:p><a:p><a:r><a:rPr lang="da-DK"/><a:t>Line two</a:t></a:r></a:p>')
    + reaction + '</p188:cm>'
    f'<p188:cm id="{guid(8)}" authorId="{BO2}" status="resolved" created="2026-10-17T08:00:00.000" startDate="2026-10-17T00:00:00.000" '
    f'dueDate="2026-10-20T00:00:00.000" assignedTo="{ANNA}" complete="50%" title="Check this">'
    f'<pc:sldMkLst {PC}><pc:docMk/><pc:sldMk cId="123456" sldId="777"/></pc:sldMkLst>'
    + body('<a:p><a:r><a:rPr lang="da-DK"/><a:t>A task</a:t></a:r></a:p>') + '</p188:cm></p188:cmLst>').encode()

presentation = files['ppt/presentation.xml'].decode()
files['ppt/presentation.xml'] = re.sub(r'(<p:sldId [^>]*?\bid=")\d+', r'\g<1>777', presentation, count=1).encode()

with zipfile.ZipFile(target, 'w', zipfile.ZIP_DEFLATED) as z:
    for name, data in files.items():
        info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))
        info.compress_type = zipfile.ZIP_DEFLATED
        z.writestr(info, data)
