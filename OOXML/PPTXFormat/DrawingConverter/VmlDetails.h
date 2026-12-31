/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <map>
#include <string>
#include <vector>

#include "../../../DesktopEditor/xml/include/xmlutils.h"
#include "../Logic/Effects/BiLevel.h"
#include "../Logic/Effects/ClrChange.h"
#include "../Logic/Effects/Grayscl.h"
#include "../Logic/Colors/SrgbClr.h"
#include "../Logic/Shape.h"
#include "../Logic/Pic.h"

// Details of VML shapes which have a counterpart in DrawingML
namespace VmlDetails
{
	inline std::wstring ToLower(std::wstring sText)
	{
		std::transform(sText.begin(), sText.end(), sText.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
		return sText;
	}
	inline bool IsTrue(const std::wstring& sValue)
	{
		return L"t" == sValue || L"true" == sValue || L"1" == sValue || L"on" == sValue;
	}
	// "2000", ",500" and "": a number which isn't given is the default one
	inline void GetPair(const std::wstring& sPair, int nDefault, int& nFirst, int& nSecond)
	{
		const size_t nComma = sPair.find(L',');
		const std::wstring sFirst = sPair.substr(0, nComma);
		const std::wstring sSecond = std::wstring::npos == nComma ? L"" : sPair.substr(nComma + 1);
		nFirst = std::wstring::npos == sFirst.find_first_of(L"0123456789") ? nDefault : XmlUtils::GetInteger(sFirst);
		nSecond = std::wstring::npos == sSecond.find_first_of(L"0123456789") ? nDefault : XmlUtils::GetInteger(sSecond);
	}
	// Names are written in any case, and Word writes most dashes as lengths of dash and gap
	inline std::wstring GetDash(const std::wstring& sStyle)
	{
		static const wchar_t* const arNames[][3] = {
			{L"solid", L"", L"solid"}, {L"shortdash", L"3 1", L"sysDash"}, {L"shortdot", L"1 1", L"sysDot"},
			{L"shortdashdot", L"3 1 1 1", L"sysDashDot"}, {L"shortdashdotdot", L"3 1 1 1 1 1", L"sysDashDotDot"},
			{L"dot", L"1 3", L"dot"}, {L"dash", L"4 3", L"dash"}, {L"longdash", L"8 3", L"lgDash"},
			{L"dashdot", L"4 3 1 3", L"dashDot"}, {L"longdashdot", L"8 3 1 3", L"lgDashDot"},
			{L"longdashdotdot", L"8 3 1 3 1 3", L"lgDashDotDot"}};

		const std::wstring sLower = ToLower(sStyle);
		for (const auto& arName : arNames)
		{
			if (sLower == arName[0] || sLower == arName[1])
				return arName[2];
		}
		// other lengths
		return sLower.find_first_of(L"123456789") == std::wstring::npos ? L"solid" : L"dash";
	}
	inline const wchar_t* GetCompound(const std::wstring& sLineStyle)
	{
		const std::wstring sLower = ToLower(sLineStyle);
		if (L"thinthin" == sLower)			return L"dbl";
		if (L"thinthick" == sLower)			return L"thinThick";
		if (L"thickthin" == sLower)			return L"thickThin";
		if (L"thickbetweenthin" == sLower)	return L"tri";
		return L"sng";
	}
	// What a size in percent refers to
	inline std::wstring GetSizeRelative(const std::wstring& sRelative)
	{
		if (L"margin" == sRelative)				return L"margin";
		if (L"left-margin-area" == sRelative)	return L"leftMargin";
		if (L"right-margin-area" == sRelative)	return L"rightMargin";
		if (L"top-margin-area" == sRelative)	return L"topMargin";
		if (L"bottom-margin-area" == sRelative)	return L"bottomMargin";
		if (L"inner-margin-area" == sRelative)	return L"insideMargin";
		if (L"outer-margin-area" == sRelative)	return L"outsideMargin";
		return L"page";
	}
	inline const wchar_t* GetBlackWhite(const std::wstring& sMode)
	{
		const std::wstring sLower = ToLower(sMode);
		if (L"color" == sLower)					return L"clr";
		if (L"auto" == sLower)					return L"auto";
		if (L"grayscale" == sLower)				return L"gray";
		if (L"lightgrayscale" == sLower)		return L"ltGray";
		if (L"inversegray" == sLower)			return L"invGray";
		if (L"grayoutline" == sLower)			return L"grayWhite";
		if (L"blacktextandlines" == sLower)		return L"blackGray";
		if (L"highcontrast" == sLower)			return L"blackWhite";
		if (L"black" == sLower)					return L"black";
		if (L"white" == sLower)					return L"white";
		if (L"undrawn" == sLower)				return L"hidden";
		return nullptr;
	}
	// "19661f" (in 1/65536), "30%" or "0.3"
	inline double GetFraction(const std::wstring& sValue, double dDefault)
	{
		if (std::wstring::npos == sValue.find_first_of(L"0123456789"))
			return dDefault;
		const size_t nStart = sValue.find_first_not_of(L" -+");
		const bool bNegative = std::wstring::npos != sValue.substr(0, nStart).find(L'-');
		std::wstring sNumber = sValue.substr(nStart);
		if (L'.' == sNumber.front())
			sNumber = L"0" + sNumber;
		double dValue = XmlUtils::GetDouble(sNumber.substr(0, sNumber.find_first_of(L"f%")));
		if (std::wstring::npos != sNumber.find(L'f'))
			dValue /= 65536.;
		else if (std::wstring::npos != sNumber.find(L'%'))
			dValue /= 100.;
		return bNegative ? -dValue : dValue;
	}
	inline std::vector<std::wstring> Split(const std::wstring& sList, wchar_t cSeparator)
	{
		std::vector<std::wstring> arParts;
		size_t nStart = 0;
		for (size_t nEnd = sList.find(cSeparator); std::wstring::npos != nEnd; nEnd = sList.find(cSeparator, nStart))
		{
			arParts.push_back(sList.substr(nStart, nEnd - nStart));
			nStart = nEnd + 1;
		}
		arParts.push_back(sList.substr(nStart));
		return arParts;
	}
	inline double GetFractionAt(const std::vector<std::wstring>& arParts, size_t nIndex, double dDefault)
	{
		return nIndex < arParts.size() ? GetFraction(arParts[nIndex], dDefault) : dDefault;
	}
	inline std::wstring GetStyle(const std::wstring& sStyle, const std::wstring& sName)
	{
		for (const std::wstring& sPart : Split(sStyle, L';'))
		{
			const size_t nColon = sPart.find(L':');
			const size_t nStart = sPart.find_first_not_of(L" \t\r\n");
			if (std::wstring::npos == nColon || nStart > nColon || sPart.substr(nStart, nColon - nStart) != sName)
				continue;
			const size_t nValue = sPart.find_first_not_of(L' ', nColon + 1);
			return std::wstring::npos == nValue ? L"" : sPart.substr(nValue);
		}
		return L"";
	}
	// The pattern named by the title of its picture
	inline const wchar_t* GetPattern(const std::wstring& sTitle)
	{
		static const std::map<std::wstring, const wchar_t*> mapPatterns = {
			{L"5%", L"pct5"}, {L"10%", L"pct10"}, {L"20%", L"pct20"}, {L"25%", L"pct25"}, {L"30%", L"pct30"}, {L"40%", L"pct40"},
			{L"50%", L"pct50"}, {L"60%", L"pct60"}, {L"70%", L"pct70"}, {L"75%", L"pct75"}, {L"80%", L"pct80"}, {L"90%", L"pct90"},
			{L"light downward diagonal", L"ltDnDiag"}, {L"light upward diagonal", L"ltUpDiag"}, {L"dark downward diagonal", L"dkDnDiag"},
			{L"dark upward diagonal", L"dkUpDiag"}, {L"wide downward diagonal", L"wdDnDiag"}, {L"wide upward diagonal", L"wdUpDiag"},
			{L"light vertical", L"ltVert"}, {L"light horizontal", L"ltHorz"}, {L"narrow vertical", L"narVert"}, {L"narrow horizontal", L"narHorz"},
			{L"dark vertical", L"dkVert"}, {L"dark horizontal", L"dkHorz"}, {L"dashed downward diagonal", L"dashDnDiag"},
			{L"dashed upward diagonal", L"dashUpDiag"}, {L"dashed horizontal", L"dashHorz"}, {L"dashed vertical", L"dashVert"},
			{L"small confetti", L"smConfetti"}, {L"large confetti", L"lgConfetti"}, {L"zig zag", L"zigZag"}, {L"wave", L"wave"},
			{L"diagonal brick", L"diagBrick"}, {L"horizontal brick", L"horzBrick"}, {L"weave", L"weave"}, {L"plaid", L"plaid"},
			{L"divot", L"divot"}, {L"dotted grid", L"dotGrid"}, {L"dotted diamond", L"dotDmnd"}, {L"shingle", L"shingle"},
			{L"trellis", L"trellis"}, {L"sphere", L"sphere"}, {L"small grid", L"smGrid"}, {L"large grid", L"lgGrid"},
			{L"small checker board", L"smCheck"}, {L"large checker board", L"lgCheck"}, {L"outlined diamond", L"openDmnd"},
			{L"solid diamond", L"solidDmnd"}};
		const auto pFind = mapPatterns.find(ToLower(sTitle));
		return mapPatterns.end() == pFind ? nullptr : pFind->second;
	}
	// "tl", "ctr" and so on from a point between -0.5 and 0.5
	inline std::wstring GetAlign(double dX, double dY)
	{
		const std::wstring sAlign = std::wstring(dY < -0.25 ? L"t" : (dY > 0.25 ? L"b" : L"")) + (dX < -0.25 ? L"l" : (dX > 0.25 ? L"r" : L""));
		return sAlign.empty() ? L"ctr" : sAlign;
	}
	// The scale and the skew of a shadow, and the point which stays where it is
	inline void ReadShadowMatrix(XmlUtils::CXmlNode& oShadow, PPTX::Logic::OuterShdw& oResult)
	{
		const std::wstring sMatrix = oShadow.ReadAttribute(L"matrix");
		if (sMatrix.empty())
			return;

		const double dDegrees = 180. / 3.14159265358979;
		const std::vector<std::wstring> arMatrix = Split(sMatrix, L',');
		const double dScaleX = GetFractionAt(arMatrix, 0, 1), dSkewX = GetFractionAt(arMatrix, 1, 0);
		const double dSkewY = GetFractionAt(arMatrix, 2, 0), dScaleY = GetFractionAt(arMatrix, 3, 1);
		if (std::fabs(dScaleX - 1) > 0.001)
			oResult.sx = static_cast<int>(std::lround(dScaleX * 100000));
		if (std::fabs(dScaleY - 1) > 0.001)
			oResult.sy = static_cast<int>(std::lround(dScaleY * 100000));
		if (std::fabs(dSkewX) > 0.001)
			oResult.kx = static_cast<int>(std::lround(std::atan(dSkewX) * dDegrees * 60000));
		if (std::fabs(dSkewY) > 0.001)
			oResult.ky = static_cast<int>(std::lround(std::atan(dSkewY) * dDegrees * 60000));

		const std::vector<std::wstring> arOrigin = Split(oShadow.ReadAttribute(L"origin"), L',');
		oResult.algn = GetAlign(GetFractionAt(arOrigin, 0, 0), GetFractionAt(arOrigin, 1, 0));
	}
	// The same settings as those of the 3D shapes of old presentations
	inline void ReadExtrusion(XmlUtils::CXmlNode& oNode, const ODRAW::CColor* pColor, double dDepthPt, PPTX::Logic::SpPr& oProps)
	{
		const std::wstring sOrigin = oNode.ReadAttribute(L"viewpointorigin");
		const std::vector<std::wstring> arOrigin = Split(sOrigin, L',');
		const double dX = GetFractionAt(arOrigin, 0, sOrigin.empty() ? 0.5 : 0), dY = GetFractionAt(arOrigin, 1, sOrigin.empty() ? -0.5 : 0);
		std::wstring sView = std::wstring(dY < -0.01 ? L"Top" : (dY > 0.01 ? L"Bottom" : L"")) + (dX < -0.01 ? L"Left" : (dX > 0.01 ? L"Right" : L""));
		if (sView.empty())
			sView = L"Front";

		oProps.scene3d.Init();
		oProps.scene3d->camera.Init();
		oProps.scene3d->camera->prst.set((L"perspective" == ToLower(oNode.ReadAttribute(L"type")) ? L"legacyPerspective" : L"legacyOblique") + sView);

		const std::wstring sRotation = oNode.ReadAttribute(L"rotationangle");
		if (!sRotation.empty())
		{
			const std::vector<std::wstring> arRotation = Split(sRotation, L',');
			auto fAngle = [&arRotation](size_t nIndex)
			{
				const double dAngle = std::fmod(GetFractionAt(arRotation, nIndex, 0), 360.);
				return static_cast<int>(std::lround((dAngle < 0 ? dAngle + 360. : dAngle) * 60000)) % 21600000;
			};
			oProps.scene3d->camera->rot.Init();
			oProps.scene3d->camera->rot->lat = fAngle(0);
			oProps.scene3d->camera->rot->lon = fAngle(1);
			oProps.scene3d->camera->rot->rev = 0;
		}
		oProps.scene3d->lightRig.Init();
		oProps.scene3d->lightRig->rig.set(L"legacyFlat3");
		oProps.scene3d->lightRig->dir.set(L"b");

		oProps.sp3d.Init();
		oProps.sp3d->extrusionH = static_cast<int>(std::lround(dDepthPt * 12700));
		const std::wstring sRender = ToLower(oNode.ReadAttribute(L"render"));
		if (L"wireframe" == sRender || L"boundingcube" == sRender)
			oProps.sp3d->prstMaterial = L"legacyWireframe";
		else if (IsTrue(oNode.ReadAttribute(L"metal")))
			oProps.sp3d->prstMaterial = L"legacyMetal";
		else if (GetFraction(oNode.ReadAttribute(L"specularity"), 0) > 0)
			oProps.sp3d->prstMaterial = L"legacyPlastic";
		else
			oProps.sp3d->prstMaterial = L"legacyMatte";
		for (nullable<PPTX::Logic::Bevel>* pBevel : {&oProps.sp3d->bevelT, &oProps.sp3d->bevelB})
		{
			pBevel->Init();
			(*pBevel)->w = 13500;
			(*pBevel)->h = 13500;
			(*pBevel)->prst = L"angle";
		}
		if (pColor)
		{
			oProps.sp3d->extrusionClr.Color = new PPTX::Logic::SrgbClr();
			oProps.sp3d->extrusionClr.Color->SetRGB(pColor->R, pColor->G, pColor->B);
		}
	}
	// The text of a shape goes on in the next one. mapNext: shape -> next shape, by name
	inline bool GetTextBoxChain(const std::map<std::wstring, std::wstring>& mapNext, const std::wstring& sName, unsigned int& nChain, unsigned int& nPlace)
	{
		std::wstring sFirst = sName;
		nPlace = 0;
		for (size_t nStep = 0; nStep < mapNext.size(); ++nStep)
		{
			const auto pPrevious = std::find_if(mapNext.begin(), mapNext.end(), [&sFirst](const auto& oPair) { return oPair.second == sFirst; });
			if (mapNext.end() == pPrevious)
				break;
			sFirst = pPrevious->first;
			++nPlace;
		}
		const auto pFirst = mapNext.find(sFirst);
		if (mapNext.end() == pFirst)
			return false;
		// other text boxes of the document have low numbers
		nChain = 10000 + static_cast<unsigned int>(std::distance(mapNext.begin(), pFirst));
		return true;
	}
	// A shape in a group, which has no properties of its own in the text
	inline void ReadNames(XmlUtils::CXmlNode& oNode, PPTX::Logic::CNvPr& oProps)
	{
		const std::wstring sName = oNode.ReadAttribute(L"id");
		if (0 != sName.find(L"_x0000_"))
			oProps.name = sName;
		const std::wstring sText = oNode.ReadAttribute(L"alt");
		if (!sText.empty())
			oProps.descr = sText;
		const std::wstring sTitle = oNode.ReadAttribute(L"title");
		if (!sTitle.empty())
			oProps.title = sTitle;
		if (0 == GetStyle(oNode.ReadAttribute(L"style"), L"visibility").find(L"hidden"))
			oProps.hidden = true;
	}
	template <class T>
	void ReadCommonLocks(XmlUtils::CXmlNode& oLock, T& oProps)
	{
		auto fRead = [&oLock](const wchar_t* sName, nullable_bool& oValue)
		{
			if (IsTrue(oLock.ReadAttribute(sName)))
				oValue = true;
		};
		fRead(L"aspectratio", oProps.noChangeAspect);
		fRead(L"rotation", oProps.noRot);
		fRead(L"position", oProps.noMove);
		fRead(L"selection", oProps.noSelect);
		fRead(L"grouping", oProps.noGrp);
		fRead(L"adjusthandles", oProps.noAdjustHandles);
		fRead(L"shapetype", oProps.noChangeShapeType);
		fRead(L"verticies", oProps.noEditPoints);
	}
	inline void ReadLocks(XmlUtils::CXmlNode& oNode, PPTX::Logic::Shape* pShape, PPTX::Logic::Pic* pPicture)
	{
		XmlUtils::CXmlNode oLock = oNode.ReadNode(L"o:lock");
		if (!oLock.IsValid())
			return;
		if (pShape)
		{
			ReadCommonLocks(oLock, pShape->nvSpPr.cNvSpPr);
			if (IsTrue(oLock.ReadAttribute(L"text")))
				pShape->nvSpPr.cNvSpPr.noTextEdit = true;
		}
		if (pPicture)
		{
			ReadCommonLocks(oLock, pPicture->nvPicPr.cNvPicPr);
			if (IsTrue(oLock.ReadAttribute(L"cropping")))
				pPicture->nvPicPr.cNvPicPr.noCrop = true;
		}
	}
	template <class T>
	void AddEffect(PPTX::Logic::Blip& oBlip, T* pEffect)
	{
		PPTX::Logic::UniEffect oEffect;
		oEffect.InitPointer(pEffect);
		oBlip.Effects.push_back(oEffect);
	}
	// oTransparent: the colour of v:imagedata which isn't drawn
	inline void ReadPictureEffects(XmlUtils::CXmlNode& oImage, const ODRAW::CColor* pTransparent, PPTX::Logic::Blip& oBlip)
	{
		if (pTransparent)
		{
			PPTX::Logic::ClrChange* pChange = new PPTX::Logic::ClrChange();
			for (PPTX::Logic::UniColor* pColor : {&pChange->ClrFrom, &pChange->ClrTo})
			{
				pColor->Color = new PPTX::Logic::SrgbClr();
				pColor->Color->SetRGB(pTransparent->R, pTransparent->G, pTransparent->B);
			}
			PPTX::Logic::ColorModifier oAlpha;
			oAlpha.name = L"alpha";
			oAlpha.val = 0;
			pChange->ClrTo.Color->Modifiers.push_back(oAlpha);
			AddEffect(oBlip, pChange);
		}
		if (IsTrue(oImage.ReadAttribute(L"grayscale")))
			AddEffect(oBlip, new PPTX::Logic::Grayscl());
		if (IsTrue(oImage.ReadAttribute(L"bilevel")))
		{
			PPTX::Logic::BiLevel* pBiLevel = new PPTX::Logic::BiLevel();
			pBiLevel->thresh = 50000;
			AddEffect(oBlip, pBiLevel);
		}
	}
}
