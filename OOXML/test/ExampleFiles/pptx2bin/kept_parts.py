#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate kept_parts.pptx: a presentation with the parts that the editor only saves again.

A handout master, custom shows, sections, guides, print and show settings, animations of a master, own colours of a theme,
tags, a decorative shape with 3D settings, and objects with a picture for other programs (3D model, ink, add-in).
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
nums=re.findall(r'<p:sldId id="(\d+)"',p)
p=p.replace('</p:extLst></p:presentation>',f'<p:ext uri="{{521415D9-36F7-43E2-AB2F-B90AF26B5E84}}"><p14:sectionLst xmlns:p14="http://schemas.microsoft.com/office/powerpoint/2010/main"><p14:section name="Intro" id="{{11111111-2222-4333-8444-555555555555}}"><p14:sldIdLst><p14:sldId id="{nums[0]}"/></p14:sldIdLst></p14:section><p14:section name="Rest &amp; end" id="{{66666666-2222-4333-8444-555555555555}}"><p14:sldIdLst><p14:sldId id="{nums[1]}"/></p14:sldIdLst></p14:section></p14:sectionLst></p:ext></p:extLst></p:presentation>')
f['ppt/presentation.xml']=p.encode()
f['ppt/presProps.xml']=f'''<?xml version="1.0" encoding="UTF-8" standalone="yes"?><p:presentationPr {NS} xmlns:p14="http://schemas.microsoft.com/office/powerpoint/2010/main"><p:prnPr prnWhat="handouts3" clrMode="gray" frameSlides="1"/><p:showPr loop="1" showNarration="1"><p:present/><p:custShow id="3"/><p:penClr><a:srgbClr val="00FF00"/></p:penClr><p:extLst><p:ext uri="{{EC167BDD-8182-4AB7-AECC-EB403E3ABB37}}"><p14:laserClr><a:srgbClr val="FF0000"/></p14:laserClr></p:ext></p:extLst></p:showPr><p:clrMru><a:srgbClr val="CCFFCC"/><a:srgbClr val="123456"/></p:clrMru><p:extLst><p:ext uri="{{D31A062A-798A-4329-ABDD-BBA856620510}}"><p14:defaultImageDpi val="32767"/></p:ext></p:extLst></p:presentationPr>'''.encode()
m='ppt/slideMasters/slideMaster1.xml'; s=f[m].decode()
tm='''<p:transition spd="slow"><p:fade/></p:transition><p:timing><p:tnLst><p:par><p:cTn id="1" dur="indefinite" restart="never" nodeType="tmRoot"><p:childTnLst><p:seq concurrent="1" nextAc="seek"><p:cTn id="2" dur="indefinite" nodeType="mainSeq"><p:childTnLst><p:par><p:cTn id="3" fill="hold"><p:stCondLst><p:cond delay="indefinite"/></p:stCondLst><p:childTnLst><p:par><p:cTn id="4" fill="hold"><p:stCondLst><p:cond delay="0"/></p:stCondLst><p:childTnLst><p:par><p:cTn id="5" presetID="1" presetClass="entr" presetSubtype="0" fill="hold" grpId="0" nodeType="clickEffect"><p:stCondLst><p:cond delay="0"/></p:stCondLst><p:childTnLst><p:set><p:cBhvr><p:cTn id="6" dur="1" fill="hold"><p:stCondLst><p:cond delay="0"/></p:stCondLst></p:cTn><p:tgtEl><p:spTgt spid="2"/></p:tgtEl><p:attrNameLst><p:attrName>style.visibility</p:attrName></p:attrNameLst></p:cBhvr><p:to><p:strVal val="visible"/></p:to></p:set></p:childTnLst></p:cTn></p:par></p:childTnLst></p:cTn></p:par></p:childTnLst></p:cTn></p:par></p:childTnLst></p:cTn><p:prevCondLst><p:cond evt="onPrev" delay="0"><p:tgtEl><p:sldTgt/></p:tgtEl></p:cond></p:prevCondLst><p:nextCondLst><p:cond evt="onNext" delay="0"><p:tgtEl><p:sldTgt/></p:tgtEl></p:cond></p:nextCondLst></p:seq></p:childTnLst></p:cTn></p:par></p:tnLst><p:bldLst><p:bldP spid="2" grpId="0"/></p:bldLst></p:timing>'''
s=s.replace('</p:sldLayoutIdLst>','</p:sldLayoutIdLst>'+tm,1)
g=lambda pos:'<p:extLst><p:ext uri="{27BBF7A9-308A-43DC-89C8-2F10F3537804}"><p15:sldGuideLst xmlns:p15="http://schemas.microsoft.com/office/powerpoint/2012/main"><p15:guide id="1" pos="%d"/></p15:sldGuideLst></p:ext></p:extLst>'%pos
f[m]=(re.sub(r'<p:extLst>(?:(?!<p:extLst>).)*</p:extLst>(</p:sldMaster>)',r'\1',s,flags=re.S).replace('</p:sldMaster>',g(777)+'</p:sldMaster>')).encode()
l='ppt/slideLayouts/slideLayout2.xml'; s=f[l].decode()
f[l]=(re.sub(r'<p:extLst>(?:(?!<p:extLst>).)*</p:extLst>(</p:sldLayout>)',r'\1',s,flags=re.S).replace('</p:clrMapOvr>','</p:clrMapOvr>'+tm).replace('</p:sldLayout>',g(888)+'</p:sldLayout>')).encode()
# The line and the effects of a shape that were turned off
HIDDEN='<a:extLst><a:ext uri="{909E8E84-426E-40DD-AFC4-6F175D3DCCD1}"><a14:hiddenFill xmlns:a14="http://schemas.microsoft.com/office/drawing/2010/main"><a:blipFill><a:blip r:embed="rId86"><a:extLst><a:ext uri="{28A0092B-C50C-407E-A947-70E740481C1C}"><a14:useLocalDpi val="0"/></a:ext></a:extLst></a:blip><a:stretch><a:fillRect/></a:stretch></a:blipFill></a14:hiddenFill></a:ext><a:ext uri="{91240B29-F687-4F45-9708-019B960494DF}"><a14:hiddenLine xmlns:a14="http://schemas.microsoft.com/office/drawing/2010/main" w="9525"><a:solidFill><a:srgbClr val="102030"/></a:solidFill></a14:hiddenLine></a:ext><a:ext uri="{AF507438-7753-43E0-B8FC-AC1667EBCBE1}"><a14:hiddenEffects xmlns:a14="http://schemas.microsoft.com/office/drawing/2010/main"><a:effectLst><a:outerShdw dist="35921" dir="2700000"><a:srgbClr val="808080"/></a:outerShdw></a:effectLst></a14:hiddenEffects></a:ext></a:extLst>'
f['ppt/viewProps.xml']=f'<?xml version="1.0" encoding="UTF-8" standalone="yes"?><p:viewPr {NS}><p:normalViewPr showOutlineIcons="0" snapVertSplitter="1" vertBarState="minimized" horzBarState="maximized" preferSingleView="1"><p:restoredLeft sz="15620"/><p:restoredTop sz="80000"/></p:normalViewPr></p:viewPr>'.encode()
n='ppt/slides/slide2.xml'; s=f[n].decode()
DEC='<a:extLst><a:ext uri="{C183D7F6-B498-43B3-948B-1728B52AA6E4}"><adec:decorative xmlns:adec="http://schemas.microsoft.com/office/drawing/2017/decorative" val="1"/></a:ext></a:extLst>'
s=s.replace('</p:spTree>','<p:sp><p:nvSpPr><p:cNvPr id="77" name="Cube">'+DEC+'</p:cNvPr><p:cNvSpPr/><p:nvPr><p:custDataLst><p:tags r:id="rId71"/></p:custDataLst></p:nvPr></p:nvSpPr><p:spPr><a:xfrm><a:off x="100000" y="100000"/><a:ext cx="900000" cy="900000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom><a:solidFill><a:srgbClr val="336699"/></a:solidFill><a:scene3d><a:camera prst="isometricTopUp"/><a:lightRig rig="threePt" dir="t"/></a:scene3d><a:sp3d extrusionH="762000"><a:bevelT w="63500" h="25400"/></a:sp3d>'+HIDDEN+'</p:spPr></p:sp></p:spTree><p:custDataLst><p:tags r:id="rId72"/></p:custDataLst>',1)
if ' xmlns:r=' not in s: s=s.replace('<p:sld ','<p:sld xmlns:r="'+R+'" ',1)
f[n]=s.encode()
n='ppt/slides/_rels/slide2.xml.rels'
f[n]=f[n].replace(b'</Relationships>',f'<Relationship Id="rId71" Type="{R}/tags" Target="../tags/tag5.xml"/><Relationship Id="rId72" Type="{R}/tags" Target="../tags/tag6.xml"/></Relationships>'.encode())
for i,v in ((5,'of the shape &amp; more'),(6,'of the slide')):
    f[f'ppt/tags/tag{i}.xml']=f'<?xml version="1.0" encoding="UTF-8" standalone="yes"?><p:tagLst {NS}><p:tag name="ADDIN" val="{v}"/></p:tagLst>'.encode()
    f['[Content_Types].xml']=f['[Content_Types].xml'].replace(b'</Types>',f'<Override PartName="/ppt/tags/tag{i}.xml" ContentType="application/vnd.openxmlformats-officedocument.presentationml.tags+xml"/></Types>'.encode())
# Tags of the whole presentation
f['ppt/presentation.xml']=f['ppt/presentation.xml'].replace(b'<p:kinsoku',b'<p:custDataLst><p:tags r:id="rId902"/></p:custDataLst><p:kinsoku',1)
f['ppt/_rels/presentation.xml.rels']=f['ppt/_rels/presentation.xml.rels'].replace(b'</Relationships>',f'<Relationship Id="rId902" Type="{R}/tags" Target="tags/tag7.xml"/></Relationships>'.encode())
f['ppt/tags/tag7.xml']=f'<?xml version="1.0" encoding="UTF-8" standalone="yes"?><p:tagLst {NS}><p:tag name="ADDIN" val="of the presentation"/></p:tagLst>'.encode()
f['[Content_Types].xml']=f['[Content_Types].xml'].replace(b'</Types>',b'<Override PartName="/ppt/tags/tag7.xml" ContentType="application/vnd.openxmlformats-officedocument.presentationml.tags+xml"/></Types>')
MS='http://schemas.microsoft.com/office/'
def pic(i,name,x): return f'<p:pic><p:nvPicPr><p:cNvPr id="{i}" name="{name}"/><p:cNvPicPr/><p:nvPr/></p:nvPicPr><p:blipFill><a:blip r:embed="rId81"/><a:stretch><a:fillRect/></a:stretch></p:blipFill><p:spPr><a:xfrm><a:off x="{x}" y="200000"/><a:ext cx="900000" cy="900000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom></p:spPr></p:pic>'
def both(requires,choice,picture): return f'<mc:AlternateContent xmlns:mc="http://schemas.openxmlformats.org/markup-compatibility/2006"><mc:Choice {requires}>{choice}</mc:Choice><mc:Fallback>{picture}</mc:Fallback></mc:AlternateContent>'
def frame(i,name,x,uri,xml): return f'<p:graphicFrame><p:nvGraphicFramePr><p:cNvPr id="{i}" name="{name}"/><p:cNvGraphicFramePr/><p:nvPr/></p:nvGraphicFramePr><p:xfrm><a:off x="{x}" y="200000"/><a:ext cx="900000" cy="900000"/></p:xfrm><a:graphic><a:graphicData uri="{uri}">{xml}</a:graphicData></a:graphic></p:graphicFrame>'
M3=MS+'drawing/2017/model3d'
objects=both(f'xmlns:am3d="{M3}" Requires="am3d"',frame(81,'Model',1000000,M3,'<am3d:model3d r:embed="rId82"><am3d:spPr><a:xfrm><a:off x="0" y="0"/><a:ext cx="900000" cy="900000"/></a:xfrm></am3d:spPr><am3d:raster rName="Office3DRenderer" rVer="16.0.8326"><am3d:blip r:embed="rId81"/></am3d:raster></am3d:model3d>'),pic(81,'Model',1000000))
# p14 is declared at the root of the slide
objects+=both('Requires="p14"','<p:contentPart p14:bwMode="auto" r:id="rId83"><p14:nvContentPartPr><p14:cNvPr id="82" name="Ink"/><p14:cNvContentPartPr/><p14:nvPr/></p14:nvContentPartPr><p14:xfrm><a:off x="2000000" y="200000"/><a:ext cx="900000" cy="900000"/></p14:xfrm></p:contentPart>',pic(82,'Ink',2000000))
objects+=both(f'xmlns:we="{MS}webextensions/webextension/2010/11" Requires="we"',frame(83,'Add-in',3000000,MS+'webextensions/webextension/2010/11','<we:webextensionref r:id="rId84"/>'),pic(83,'Add-in',3000000))
n='ppt/slides/slide2.xml'; s=f[n].decode().replace('</p:spTree>',objects+'</p:spTree>',1)
if ' xmlns:p14=' not in s[:s.index('<p:cSld')]: s=s.replace('<p:sld ',f'<p:sld xmlns:p14="{MS}powerpoint/2010/main" ',1)
f[n]=s.encode()
n='ppt/slides/_rels/slide2.xml.rels'
f[n]=f[n].replace(b'</Relationships>',f'<Relationship Id="rId81" Type="{R}/image" Target="../media/handout.png"/><Relationship Id="rId82" Type="{MS}2017/06/relationships/model3d" Target="../media/model3d1.glb"/><Relationship Id="rId83" Type="{R}/customXml" Target="../ink/ink1.xml"/><Relationship Id="rId84" Type="{MS}2011/relationships/webextension" Target="../webextensions/webextension1.xml"/></Relationships>'.encode())
f['ppt/media/model3d1.glb']=b'glTF of the model'
f['ppt/ink/ink1.xml']=b'<?xml version="1.0" encoding="UTF-8"?><inkml:ink xmlns:inkml="http://www.w3.org/2003/InkML"><inkml:trace>1 2, 3 4</inkml:trace></inkml:ink>'
f['ppt/webextensions/webextension1.xml']=f'<?xml version="1.0" encoding="UTF-8" standalone="yes"?><we:webextension xmlns:we="{MS}webextensions/webextension/2010/11" id="{{33333333-3333-3333-3333-333333333333}}"><we:reference id="wa000000000" version="1.0.0.0" store="en-US" storeType="OMEX"/><we:alternateReferences/><we:properties/><we:bindings/><we:snapshot xmlns:r="{R}" r:embed="rId1"/></we:webextension>'.encode()
f['ppt/webextensions/_rels/webextension1.xml.rels']=f'<?xml version="1.0"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="{R}/image" Target="../media/handout.png"/></Relationships>'.encode()
f['[Content_Types].xml']=re.sub(rb'(<Types[^>]*>)',rb'\1<Default Extension="glb" ContentType="model/gltf.binary"/>',f['[Content_Types].xml']).replace(b'</Types>',b'<Override PartName="/ppt/ink/ink1.xml" ContentType="application/inkml+xml"/><Override PartName="/ppt/webextensions/webextension1.xml" ContentType="application/vnd.ms-office.webextension+xml"/></Types>')
# An effect that the editor doesn't know with a sound, the namespaces are declared at the root of the slide
sound='<p:sndAc><p:stSnd><p:snd r:embed="rId85" name="bell.wav"/></p:stSnd></p:sndAc>'
n='ppt/slides/slide2.xml'; s=f[n].decode()
s=s.replace('<p:sld ',f'<p:sld xmlns:mc="http://schemas.openxmlformats.org/markup-compatibility/2006" xmlns:p15="{MS}powerpoint/2012/main" ',1) if ' xmlns:p15=' not in s[:s.index('<p:cSld')] else s
if s[:s.index('<p:cSld')].count(' xmlns:mc=')>1: s=s.replace(' xmlns:mc="http://schemas.openxmlformats.org/markup-compatibility/2006"','',1)
f[n]=s.replace('</p:clrMapOvr>',f'</p:clrMapOvr><mc:AlternateContent><mc:Choice Requires="p15"><p:transition spd="slow" p14:dur="6000"><p15:prstTrans prst="curtains"/>{sound}</p:transition></mc:Choice>'
    f'<mc:Fallback><p:transition spd="slow"><p:fade/>{sound}</p:transition></mc:Fallback></mc:AlternateContent>',1).encode()
n='ppt/slides/_rels/slide2.xml.rels'
f[n]=f[n].replace(b'</Relationships>',f'<Relationship Id="rId85" Type="{R}/audio" Target="../media/audio1.wav"/></Relationships>'.encode())
f['ppt/media/audio1.wav']=b'RIFF of the bell'
f['[Content_Types].xml']=re.sub(rb'(<Types[^>]*>)',rb'\1<Default Extension="wav" ContentType="audio/x-wav"/>',f['[Content_Types].xml'])
# A picture that is linked too, compressed, and with the original of its artistic effect
n='ppt/slides/slide2.xml'; s=f[n].decode()
s=s.replace('</p:spTree>','<p:pic><p:nvPicPr><p:cNvPr id="86" name="Original"/><p:cNvPicPr preferRelativeResize="0"><a:picLocks noChangeAspect="1" noChangeArrowheads="1"/></p:cNvPicPr><p:nvPr/></p:nvPicPr><p:blipFill dpi="150" rotWithShape="1"><a:blip r:embed="rId86" r:link="rId87" cstate="print"><a:grayscl/><a:extLst><a:ext uri="{BEBA8EAE-BF5A-486C-A8C5-ECC9F3942E4B}"><a14:imgProps xmlns:a14="http://schemas.microsoft.com/office/drawing/2010/main"><a14:imgLayer r:embed="rId88"><a14:imgEffect><a14:artisticBlur/></a14:imgEffect></a14:imgLayer></a14:imgProps></a:ext><a:ext uri="{28A0092B-C50C-407E-A947-70E740481C1C}"><a14:useLocalDpi xmlns:a14="http://schemas.microsoft.com/office/drawing/2010/main" val="0"/></a:ext></a:extLst></a:blip><a:stretch><a:fillRect/></a:stretch></p:blipFill><p:spPr><a:xfrm><a:off x="4000000" y="200000"/><a:ext cx="900000" cy="900000"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom></p:spPr></p:pic></p:spTree>',1)
f[n]=s.encode()
n='ppt/slides/_rels/slide2.xml.rels'
f[n]=f[n].replace(b'</Relationships>',f'<Relationship Id="rId86" Type="{R}/image" Target="../media/handout.png"/><Relationship Id="rId87" Type="{R}/image" Target="file:///C:\\Pictures\\a%20&amp;%20b.png" TargetMode="External"/><Relationship Id="rId88" Type="http://schemas.microsoft.com/office/2007/relationships/hdphoto" Target="../media/hdphoto1.wdp"/></Relationships>'.encode())
f['ppt/media/hdphoto1.wdp']=b'the original'
f['[Content_Types].xml']=re.sub(rb'(<Types[^>]*>)',rb'\1<Default Extension="wdp" ContentType="image/vnd.ms-photo"/>',f['[Content_Types].xml'])
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as o:
    for n,b in f.items(): o.writestr(zipfile.ZipInfo(n,(2026,1,1,0,0,0)),b,zipfile.ZIP_DEFLATED)
