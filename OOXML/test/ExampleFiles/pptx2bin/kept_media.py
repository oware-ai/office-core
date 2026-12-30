#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate kept_media.pptx: a video with all settings, written like PowerPoint does it (the link of the video is NULL), a
sound with a start, a linked video with an end a video in a group and an online video. All have the same picture.

    python3 kept_media.py ../../../PPTXFormat/test/ExampleFiles/modern_comments.pptx kept_media.pptx
"""
import re
import sys
import zipfile

source, target = sys.argv[1:]
with zipfile.ZipFile(source) as z:
    files = {n: z.read(n) for n in z.namelist() if not n.endswith('/')}

files = {n: d for n, d in files.items() if 'modernComment' not in n and n != 'ppt/authors.xml'}
drop = lambda pattern, xml: re.sub(r'<(?:Relationship|Override) [^>]*' + pattern + r'[^>]*/>', '', xml)
for name in [n for n in files if n.endswith('.rels')] + ['[Content_Types].xml']:
    files[name] = drop('authors.xml', drop('modernComment', files[name].decode())).encode()

P14 = 'xmlns:p14="http://schemas.microsoft.com/office/powerpoint/2010/main"'
P173 = 'xmlns:p173="http://schemas.microsoft.com/office/powerpoint/2017/3/main"'
CAPTIONS = (f'<p14:extLst><p:ext uri="{{3AFAAA56-56D3-431D-BCD4-E75A35582382}}"><p173:tracksInfo {P173} displayLoc="media"><p173:trackLst>'
    '<p173:track id="{A5B2C3D4-0000-4000-8000-000000000001}" label="Dansk" lang="da-DK" r:embed="rId905"/></p173:trackLst></p173:tracksInfo></p:ext></p14:extLst>')


def picture(number, media, attribute, settings, blip='<a:blip r:embed="rId904"/>'):
    return (f'<p:pic><p:nvPicPr><p:cNvPr id="{number}" name="Media {number}"><a:hlinkClick r:id="" action="ppaction://media"/></p:cNvPr>'
        f'<p:cNvPicPr><a:picLocks noChangeAspect="1"/></p:cNvPicPr><p:nvPr>{media}<p:extLst><p:ext uri="{{D42A27DB-BD31-4B8C-83A1-F6EECF244321}}">'
        f'<p14:modId {P14} val="1"/></p:ext><p:ext uri="{{DAA4B4D4-6D71-4841-9C94-3DE7FCFB9230}}"><p14:media {P14} {attribute}>{settings}'
        f'</p14:media></p:ext></p:extLst></p:nvPr></p:nvPicPr><p:blipFill>{blip}<a:stretch><a:fillRect/></a:stretch></p:blipFill>'
        f'<p:spPr><a:xfrm><a:off x="{number * 1000}" y="0"/><a:ext cx="900000" cy="900000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom></p:spPr></p:pic>')


ONLINE = ('<a:blip r:embed="rId904"><a:extLst><a:ext uri="{C809E66F-F1BF-436E-B5F7-EEA9579F0CBA}"><wp15:webVideoPr '
    'xmlns:wp15="http://schemas.microsoft.com/office/word/2012/wordprocessingDrawing" embeddedHtml="&lt;iframe width=&quot;200&quot;&gt;&lt;/iframe&gt;" h="113" w="200"/>'
    '</a:ext></a:extLst></a:blip>')
slide = next(n for n in sorted(files) if re.fullmatch(r'ppt/slides/slide\d+\.xml', n))
files[slide] = files[slide].replace(b'</p:spTree>', (
    picture(901, '<a:videoFile r:link="rId901"/>', 'r:embed="rId902"', '<p14:trim st="500" end="1000.5"/><p14:fade in="250" out="750"/>'
        '<p14:bmkLst><p14:bmk name="Bookmark 1" time="800"/></p14:bmkLst>' + CAPTIONS)
    + picture(902, '<a:audioFile r:link="rId901"/>', 'r:embed="rId903"', '<p14:trim st="1500"/>')
    + picture(903, '<a:videoFile r:link="rId906"/>', 'r:link="rId907"', '<p14:trim end="2500"/>')
    + '<p:grpSp><p:nvGrpSpPr><p:cNvPr id="910" name="Group"/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr/>'
    + picture(904, '<a:videoFile r:link="rId901"/>', 'r:embed="rId908"', '<p14:fade out="3500"/>') + '</p:grpSp>'
    + re.sub('<p:extLst>.*?</p:extLst>', '', picture(905, '<a:videoFile r:link="rId909"/>', '', '', ONLINE)) + '</p:spTree>').encode())

REL = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships/'
MS = 'http://schemas.microsoft.com/office/'
relations = ''.join(f'<Relationship Id="rId{i}" Type="{t}" Target="{g}"' + (' TargetMode="External"' if e else '') + '/>' for i, t, g, e in [
    (901, REL + 'video', 'NULL', True), (902, MS + '2007/relationships/media', '../media/media1.mp4', False),
    (903, MS + '2007/relationships/media', '../media/media2.wav', False), (904, REL + 'image', '../media/image901.png', False),
    (905, MS + '2017/04/relationships/track', '../media/track1.vtt', False), (906, REL + 'video', 'file:///C:/My%20videos/film.mp4', True),
    (908, MS + '2007/relationships/media', '../media/media3.mp4', False),
    (907, MS + '2007/relationships/media', 'file:///C:/My%20videos/film.mp4', True),
    (909, REL + 'video', 'https://www.youtube.com/embed/abc?feature=oembed&amp;start=5', True)])
name = slide.replace('slides/', 'slides/_rels/') + '.rels'
files[name] = files[name].replace(b'</Relationships>', relations.encode() + b'</Relationships>')
types = files['[Content_Types].xml'].decode()
for extension, kind in [('png', 'image/png'), ('mp4', 'video/mp4'), ('wav', 'audio/wav'), ('vtt', 'text/vtt')]:
    if f'Extension="{extension}"' not in types:
        types = types.replace('<Default ', f'<Default Extension="{extension}" ContentType="{kind}"/><Default ', 1)
files['[Content_Types].xml'] = types.encode()
files['ppt/media/image901.png'] = bytes.fromhex('89504e470d0a1a0a0000000d49484452000000010000000108060000001f15c4890000000d49444154789c6360606060000000050001a5f645400000000049454e44ae426082')
files['ppt/media/media1.mp4'] = b'the video'
files['ppt/media/media3.mp4'] = b'another video'
files['ppt/media/media2.wav'] = b'the sound'
files['ppt/media/track1.vtt'] = b'WEBVTT\n\n00:00.000 --> 00:02.000\nHej\n'

with zipfile.ZipFile(target, 'w', zipfile.ZIP_DEFLATED) as z:
    for name, data in files.items():
        z.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
