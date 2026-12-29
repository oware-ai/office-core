#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate kept_parts.pptx: a presentation with the parts that the editor only saves again.

A handout master, custom shows, guides, print and show settings, animations of a master, and own colours of a theme.
presentation.xml doesn't list the notes master, as in files of python-pptx.

    python3 kept_parts.py ../../../PPTXFormat/test/ExampleFiles/modern_comments.pptx kept_parts.pptx
"""
import sys,zipfile,re,struct,zlib
src,out=sys.argv[1:]
z=zipfile.ZipFile(src); f={n:z.read(n) for n in z.namelist() if not n.endswith('/') and 'comment' not in n.lower() and 'authors' not in n}
drop=lambda n,p: f.__setitem__(n,re.sub(p,b'',f[n]))
drop('[Content_Types].xml',rb'<Override [^>]*(comments|authors)[^>]*/>')
drop('ppt/_rels/presentation.xml.rels',rb'<Relationship [^>]*authors[^>]*/>')
drop('ppt/slides/_rels/slide1.xml.rels',rb'<Relationship [^>]*comments[^>]*/>')
drop('ppt/slides/slide1.xml',rb'<p:extLst>(?:(?!<p:extLst>).)*commentRel.*?</p:extLst>')
drop('ppt/presentation.xml',rb'<p:notesMasterIdLst>.*?</p:notesMasterIdLst>')
f['ppt/slides/slide2.xml']=f['ppt/slides/slide1.xml']
f['ppt/slides/_rels/slide2.xml.rels']=re.sub(rb'<Relationship [^>]*notesSlide[^>]*/>',b'',f['ppt/slides/_rels/slide1.xml.rels'])
f['[Content_Types].xml']=f['[Content_Types].xml'].replace(b'</Types>',b'<Override PartName="/ppt/slides/slide2.xml" ContentType="application/vnd.openxmlformats-officedocument.presentationml.slide+xml"/></Types>')
f['ppt/_rels/presentation.xml.rels']=f['ppt/_rels/presentation.xml.rels'].replace(b'</Relationships>',b'<Relationship Id="rId901" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/slide" Target="slides/slide2.xml"/></Relationships>')
f['ppt/presentation.xml']=f['ppt/presentation.xml'].replace(b'</p:sldIdLst>',b'<p:sldId id="999" r:id="rId901"/></p:sldIdLst>')
NS='xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships" xmlns:p="http://schemas.openxmlformats.org/presentationml/2006/main"'
def png(c):
    raw=b''.join(b'\0'+bytes(c)*8 for _ in range(8)); ch=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    return b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',8,8,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw))+ch(b'IEND',b'')
f['ppt/media/handout.png']=png((200,30,30))
theme=[n for n in f if re.match(r'ppt/theme/theme\d+\.xml',n)][0]
f[theme]=f[theme].replace(b'<a:extraClrSchemeLst/>',b'<a:extraClrSchemeLst/><a:custClrLst><a:custClr name="Brand"><a:srgbClr val="13579B"/></a:custClr></a:custClrLst>')
f['ppt/theme/theme9.xml']=re.sub(rb'(<a:accent1>).*?(</a:accent1>)',rb'\1<a:srgbClr val="ABCDEF"/>\2',f[theme],flags=re.S)
f['ppt/handoutMasters/handoutMaster1.xml']=f'''<?xml version="1.0" encoding="UTF-8" standalone="yes"?><p:handoutMaster {NS}><p:cSld><p:bg><p:bgRef idx="1001"><a:schemeClr val="bg1"/></p:bgRef></p:bg><p:spTree><p:nvGrpSpPr><p:cNvPr id="1" name=""/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr/><p:sp><p:nvSpPr><p:cNvPr id="2" name="Header"/><p:cNvSpPr><a:spLocks noGrp="1"/></p:cNvSpPr><p:nvPr><p:ph type="hdr" sz="quarter"/></p:nvPr></p:nvSpPr><p:spPr><a:xfrm><a:off x="0" y="0"/><a:ext cx="2971800" cy="457200"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom></p:spPr><p:txBody><a:bodyPr/><a:lstStyle/><a:p><a:r><a:rPr lang="da-DK"/><a:t>HANDOUT HEADER</a:t></a:r></a:p></p:txBody></p:sp><p:pic><p:nvPicPr><p:cNvPr id="7" name="Logo"/><p:cNvPicPr/><p:nvPr/></p:nvPicPr><p:blipFill><a:blip r:embed="rId2"/><a:stretch><a:fillRect/></a:stretch></p:blipFill><p:spPr><a:xfrm><a:off x="5000000" y="100000"/><a:ext cx="500000" cy="500000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom></p:spPr></p:pic></p:spTree></p:cSld><p:clrMap bg1="lt1" tx1="dk1" bg2="lt2" tx2="dk2" accent1="accent1" accent2="accent2" accent3="accent3" accent4="accent4" accent5="accent5" accent6="accent6" hlink="hlink" folHlink="folHlink"/><p:hf hdr="0"/></p:handoutMaster>'''.encode()
R='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
f['ppt/handoutMasters/_rels/handoutMaster1.xml.rels']=f'<?xml version="1.0"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="{R}/theme" Target="../theme/theme9.xml"/><Relationship Id="rId2" Type="{R}/image" Target="../media/handout.png"/></Relationships>'.encode()
ct=f['[Content_Types].xml'].decode()
if 'Extension="png"' not in ct: ct=re.sub(r'(<Types[^>]*>)',r'\1<Default Extension="png" ContentType="image/png"/>',ct)
f['[Content_Types].xml']=ct.replace('</Types>','<Override PartName="/ppt/theme/theme9.xml" ContentType="application/vnd.openxmlformats-officedocument.theme+xml"/><Override PartName="/ppt/handoutMasters/handoutMaster1.xml" ContentType="application/vnd.openxmlformats-officedocument.presentationml.handoutMaster+xml"/></Types>').encode()
rel=f['ppt/_rels/presentation.xml.rels'].decode()
f['ppt/_rels/presentation.xml.rels']=rel.replace('</Relationships>',f'<Relationship Id="rId900" Type="{R}/handoutMaster" Target="handoutMasters/handoutMaster1.xml"/></Relationships>').encode()
p=f['ppt/presentation.xml'].decode()
ids=re.findall(r'<p:sldId [^>]*r:id="(\w+)"',p)
p=p.replace('<p:presentation ','<p:presentation xmlns:p15="http://schemas.microsoft.com/office/powerpoint/2012/main" ',1)
p=p.replace('</p:sldMasterIdLst>','</p:sldMasterIdLst><p:handoutMasterIdLst><p:handoutMasterId r:id="rId900"/></p:handoutMasterIdLst>',1)
notes=re.search(r'<p:notesSz[^>]*/>',p).group(0)
p=p.replace(notes,notes+f'<p:custShowLst><p:custShow name="Short &amp; sweet" id="0"><p:sldLst><p:sld r:id="{ids[1]}"/><p:sld r:id="{ids[0]}"/></p:sldLst></p:custShow><p:custShow name="Two" id="3"><p:sldLst><p:sld r:id="{ids[0]}"/></p:sldLst></p:custShow></p:custShowLst><p:photoAlbum bw="1" frame="frameStyle2"/><p:kinsoku lang="ja-JP" invalStChars="!%)" invalEndChars="$(["/>')
p=re.sub(r'<p:extLst>.*?</p:extLst>','',p,flags=re.S)
p=p.replace('</p:presentation>','<p:modifyVerifier algorithmName="SHA-512" hashValue="AAAA" saltValue="BBBB" spinCount="100000"/><p:extLst><p:ext uri="{EFAFB233-063F-42B5-8137-9DF3F51BA10A}"><p15:sldGuideLst><p15:guide id="1" orient="horz" pos="2160"><p15:clr><a:srgbClr val="A4A3A4"/></p15:clr></p15:guide></p15:sldGuideLst></p:ext></p:extLst></p:presentation>')
f['ppt/presentation.xml']=p.encode()
f['ppt/presProps.xml']=f'''<?xml version="1.0" encoding="UTF-8" standalone="yes"?><p:presentationPr {NS} xmlns:p14="http://schemas.microsoft.com/office/powerpoint/2010/main"><p:prnPr prnWhat="handouts3" clrMode="gray" frameSlides="1"/><p:showPr loop="1" showNarration="1"><p:present/><p:custShow id="3"/><p:penClr><a:srgbClr val="00FF00"/></p:penClr><p:extLst><p:ext uri="{{EC167BDD-8182-4AB7-AECC-EB403E3ABB37}}"><p14:laserClr><a:srgbClr val="FF0000"/></p14:laserClr></p:ext></p:extLst></p:showPr><p:clrMru><a:srgbClr val="CCFFCC"/><a:srgbClr val="123456"/></p:clrMru><p:extLst><p:ext uri="{{D31A062A-798A-4329-ABDD-BBA856620510}}"><p14:defaultImageDpi val="32767"/></p:ext></p:extLst></p:presentationPr>'''.encode()
m='ppt/slideMasters/slideMaster1.xml'; s=f[m].decode()
tm='''<p:transition spd="slow"><p:fade/></p:transition><p:timing><p:tnLst><p:par><p:cTn id="1" dur="indefinite" restart="never" nodeType="tmRoot"><p:childTnLst><p:seq concurrent="1" nextAc="seek"><p:cTn id="2" dur="indefinite" nodeType="mainSeq"><p:childTnLst><p:par><p:cTn id="3" fill="hold"><p:stCondLst><p:cond delay="indefinite"/></p:stCondLst><p:childTnLst><p:par><p:cTn id="4" fill="hold"><p:stCondLst><p:cond delay="0"/></p:stCondLst><p:childTnLst><p:par><p:cTn id="5" presetID="1" presetClass="entr" presetSubtype="0" fill="hold" grpId="0" nodeType="clickEffect"><p:stCondLst><p:cond delay="0"/></p:stCondLst><p:childTnLst><p:set><p:cBhvr><p:cTn id="6" dur="1" fill="hold"><p:stCondLst><p:cond delay="0"/></p:stCondLst></p:cTn><p:tgtEl><p:spTgt spid="2"/></p:tgtEl><p:attrNameLst><p:attrName>style.visibility</p:attrName></p:attrNameLst></p:cBhvr><p:to><p:strVal val="visible"/></p:to></p:set></p:childTnLst></p:cTn></p:par></p:childTnLst></p:cTn></p:par></p:childTnLst></p:cTn></p:par></p:childTnLst></p:cTn><p:prevCondLst><p:cond evt="onPrev" delay="0"><p:tgtEl><p:sldTgt/></p:tgtEl></p:cond></p:prevCondLst><p:nextCondLst><p:cond evt="onNext" delay="0"><p:tgtEl><p:sldTgt/></p:tgtEl></p:cond></p:nextCondLst></p:seq></p:childTnLst></p:cTn></p:par></p:tnLst><p:bldLst><p:bldP spid="2" grpId="0"/></p:bldLst></p:timing>'''
s=s.replace('</p:sldLayoutIdLst>','</p:sldLayoutIdLst>'+tm,1)
g=lambda pos:'<p:extLst><p:ext uri="{27BBF7A9-308A-43DC-89C8-2F10F3537804}"><p15:sldGuideLst xmlns:p15="http://schemas.microsoft.com/office/powerpoint/2012/main"><p15:guide id="1" pos="%d"/></p15:sldGuideLst></p:ext></p:extLst>'%pos
f[m]=(re.sub(r'<p:extLst>(?:(?!<p:extLst>).)*</p:extLst>(</p:sldMaster>)',r'\1',s,flags=re.S).replace('</p:sldMaster>',g(777)+'</p:sldMaster>')).encode()
l='ppt/slideLayouts/slideLayout2.xml'; s=f[l].decode()
f[l]=(re.sub(r'<p:extLst>(?:(?!<p:extLst>).)*</p:extLst>(</p:sldLayout>)',r'\1',s,flags=re.S).replace('</p:clrMapOvr>','</p:clrMapOvr>'+tm).replace('</p:sldLayout>',g(888)+'</p:sldLayout>')).encode()
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as o:
    for n,b in f.items(): o.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),b,zipfile.ZIP_DEFLATED)
