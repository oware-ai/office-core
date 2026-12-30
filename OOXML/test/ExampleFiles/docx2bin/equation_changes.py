#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Euro-Office contributors
# SPDX-License-Identifier: AGPL-3.0-only
"""Generate equation_changes.docx: tracked changes in equations, a matrix and every other kind of equation.

    python3 equation_changes.py equation_changes.docx
"""
import zipfile,sys
W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'
M='http://schemas.openxmlformats.org/officeDocument/2006/math'
A='w:id="{}" w:author="Test Author" w:date="2026-01-01T00:00:00Z"'
t=lambda s:f'<m:t>{s}</m:t>'
r=lambda s:f'<m:r><w:rPr><w:rFonts w:ascii="Cambria Math" w:hAnsi="Cambria Math"/></w:rPr>{t(s)}</m:r>'
rev=lambda n,i,x:f'<w:{n} {A.format(i)}>{x}</w:{n}>'
matrix='<m:m><m:mPr><m:mcs><m:mc><m:mcPr><m:count m:val="2"/><m:mcJc m:val="center"/></m:mcPr></m:mc></m:mcs></m:mPr><m:mr><m:e>'+r('p')+'</m:e><m:e>'+r('q')+'</m:e></m:mr></m:m>'
P=['<m:oMath>'+x+'</m:oMath>' for x in (
 r('a')+rev('del',1,r('b'))+rev('ins',2,r('c')),
 # How older versions wrote them
 '<m:r>'+rev('del',3,t('d'))+'</m:r><m:r>'+rev('ins',4,t('e'))+'</m:r><m:r>'+rev('ins',5,rev('del',6,t('f')))+'</m:r>',
 matrix)]
c='<m:ctrlPr><w:rPr><w:rFonts w:ascii="Cambria Math" w:hAnsi="Cambria Math"/></w:rPr></m:ctrlPr>'
v=lambda s:''.join('<m:{} m:val="{}"/>'.format(*p.split('=')) for p in s.split())
el=lambda n,pr,args:f'<m:{n}><m:{n}Pr>{v(pr)}{c}</m:{n}Pr>'+''.join(f'<m:{a}>'+r(a).replace('<m:r>','<m:r><m:rPr><m:sty m:val="p"/></m:rPr>')+f'</m:{a}>' for a in args.split())+f'</m:{n}>'
P+=['<m:oMath>'+el(*x)+'</m:oMath>' for x in (
 ('acc','chr=~','e'),('bar','pos=top','e'),('box','opEmu=1 noBreak=1 diff=1 aln=1','e'),
 ('borderBox','hideTop=1 hideBot=1 hideLeft=1 hideRight=1 strikeH=1 strikeV=1 strikeBLTR=1 strikeTLBR=1','e'),
 ('d','begChr=[ sepChr=; endChr=] grow=0 shp=match','e e'),('eqArr','baseJc=top maxDist=1 objDist=1 rSpRule=3 rSp=5','e e'),
 ('f','type=skw','num den'),('func','','fName e'),('groupChr','chr=- pos=top vertJc=bot','e'),('limLow','','e lim'),('limUpp','','e lim'),
 ('nary','chr=S limLoc=undOvr grow=1 subHide=0 supHide=0','sub sup e'),('phant','show=0 zeroWid=1 zeroAsc=1 zeroDesc=1 transp=1','e'),
 ('rad','degHide=0','deg e'),('sPre','','sub sup e'),('sSub','','e sub'),('sSubSup','alnScr=1','e sub sup'),('sSup','','e sup'))]
P+=['<m:oMath><m:r><m:rPr><m:lit/><m:scr m:val="script"/><m:sty m:val="b"/><m:brk m:alnAt="1"/><m:aln/></m:rPr>'+t('n')+'</m:r></m:oMath>']
z=zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED)
z.writestr('[Content_Types].xml','<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/></Types>')
z.writestr('_rels/.rels','<?xml version="1.0"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="word/document.xml"/></Relationships>')
z.writestr('word/document.xml',f'<?xml version="1.0" encoding="UTF-8" standalone="yes"?><w:document xmlns:w="{W}" xmlns:m="{M}"><w:body>'+''.join(f'<w:p>{p}</w:p>' for p in P)+'<w:sectPr/></w:body></w:document>')
