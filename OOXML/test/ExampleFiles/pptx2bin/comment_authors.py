#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate comment_authors.pptx: a comment from before modern comments, its author with an account, and one without.

    python3 comment_authors.py ../../../PPTXFormat/test/ExampleFiles/modern_comments.pptx comment_authors.pptx
"""
import re
import sys
import zipfile

source, target = sys.argv[1:]
with zipfile.ZipFile(source) as z:
    files = {n: z.read(n) for n in z.namelist() if not n.endswith('/')}

HEAD = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
P = 'xmlns:p="http://schemas.openxmlformats.org/presentationml/2006/main"'
P15 = 'xmlns:p15="http://schemas.microsoft.com/office/powerpoint/2012/main"'
REL = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships/'
TYPE = 'application/vnd.openxmlformats-officedocument.presentationml.'

# The modern comments go, the old ones come in their place
files = {n: d for n, d in files.items() if 'modernComment' not in n and n != 'ppt/authors.xml'}
drop = lambda pattern, xml: re.sub(r'<(?:Relationship|Override) [^>]*' + pattern + r'[^>]*/>', '', xml)
for name in [n for n in files if n.endswith('.rels')] + ['[Content_Types].xml']:
    files[name] = drop('authors.xml', drop('modernComment', files[name].decode())).encode()
slide = next(n for n in files if re.fullmatch(r'ppt/slides/_rels/slide\d+\.xml\.rels', n))
link = lambda name, kind, to: files.update({name: files[name].replace(
    b'</Relationships>', f'<Relationship Id="rIdOld" Type="{REL}{kind}" Target="{to}"/></Relationships>'.encode())})
link('ppt/_rels/presentation.xml.rels', 'commentAuthors', 'commentAuthors.xml')
link(slide, 'comments', '../comments/comment1.xml')
files['[Content_Types].xml'] = files['[Content_Types].xml'].replace(b'</Types>', (
    f'<Override PartName="/ppt/commentAuthors.xml" ContentType="{TYPE}commentAuthors+xml"/>'
    f'<Override PartName="/ppt/comments/comment1.xml" ContentType="{TYPE}comments+xml"/></Types>').encode())
files['ppt/commentAuthors.xml'] = (HEAD + f'<p:cmAuthorLst {P}><p:cmAuthor id="3" name="Anna &amp; Co" initials="XY" lastIdx="7" clrIdx="4">'
    '<p:extLst><p:ext uri="{19B8F6BF-5375-455C-9EA6-DF929625EA0E}">'
    f'<p15:presenceInfo {P15} userId="S::anna@example.com::1 &amp; 2" providerId="AD"/></p:ext></p:extLst></p:cmAuthor>'
    '<p:cmAuthor id="5" name="Bo Berg" initials="BB" lastIdx="1" clrIdx="1"/></p:cmAuthorLst>').encode()
files['ppt/comments/comment1.xml'] = (HEAD + f'<p:cmLst {P}><p:cm authorId="3" dt="2026-10-16T10:00:00.123" idx="7"><p:pos x="10" y="20"/>'
    '<p:text>Old comment</p:text></p:cm></p:cmLst>').encode()

with zipfile.ZipFile(target, 'w', zipfile.ZIP_DEFLATED) as z:
    for name, data in files.items():
        info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))
        info.compress_type = zipfile.ZIP_DEFLATED
        z.writestr(info, data)
