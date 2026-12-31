/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "ShapeDetails.h"

#include "../Common/Base/FormatUtils.h"
#include "../XlsFile/Format/Logic/Biff_structures/FileMoniker.h"
#include "../XlsFile/Format/Logic/Biff_structures/URLMoniker.h"
#include "../../DesktopEditor/common/Base64.h"

#include <cmath>

namespace
{
	typedef std::vector<const wchar_t*> Names;

	std::wstring Fixed(int nValue)
	{
		return std::to_wstring(nValue) + L"f";
	}
	std::wstring Number(int nFixed)
	{
		return DocFileFormat::FormatUtils::DoubleToWideString(nFixed / 65536.);
	}
	std::wstring Points(int nEmu)
	{
		return DocFileFormat::FormatUtils::DoubleToWideString(nEmu / 12700.) + L"pt";
	}
	std::wstring Bool(bool bValue)
	{
		return bValue ? L"t" : L"f";
	}
	std::wstring Color(int nColor)
	{
		std::wstring sName = DocFileFormat::ShapeDetails::GetColorName(nColor);
		if (!sName.empty())
			return sName;
		const ODRAW::OfficeArtCOLORREF oColor((_UINT32)nColor);
		return oColor.sColorRGB.empty() ? L"" : L"#" + oColor.sColorRGB;
	}
	std::wstring Encode(const std::wstring& sText)
	{
		return DocFileFormat::FormatUtils::XmlEncode(sText);
	}
	void Append(std::wstring& sStyle, const std::wstring& sName, const std::wstring& sValue)
	{
		sStyle += sName + L":" + sValue + L";";
	}
	void Set(XMLTools::XMLElement& oElement, const wchar_t* sName, const std::wstring& sValue)
	{
		if (!sValue.empty())
			oElement.AppendAttribute(sName, sValue);
	}
	// The name for a value that isn't the default
	void SetName(XMLTools::XMLElement& oElement, const wchar_t* sName, const std::optional<int>& oValue, const Names& arNames, int nDefault)
	{
		if (oValue && *oValue != nDefault && *oValue >= 0 && *oValue < (int)arNames.size())
			oElement.AppendAttribute(sName, arNames[*oValue]);
	}
	void SetFlag(XMLTools::XMLElement& oElement, const wchar_t* sName, const std::optional<bool>& oValue, bool bDefault)
	{
		if (oValue && *oValue != bDefault)
			oElement.AppendAttribute(sName, Bool(*oValue));
	}
	// Some values of a vector, those which aren't given stay empty
	template <typename Writer>
	void SetVector(XMLTools::XMLElement& oElement, const wchar_t* sName, const std::vector<std::optional<int>>& arValues, Writer write)
	{
		std::wstring sValue;
		bool bGiven = false;
		for (const std::optional<int>& oValue : arValues)
		{
			sValue += L",";
			if (oValue)
				sValue += write(*oValue);
			bGiven = bGiven || oValue;
		}
		if (bGiven)
			oElement.AppendAttribute(sName, sValue.substr(1));
	}
	std::wstring Plain(int nValue)
	{
		return std::to_wstring(nValue);
	}
	std::wstring ToBase64(const char* pData, int nSize)
	{
		int nLength = NSBase64::Base64EncodeGetRequiredLength(nSize, NSBase64::B64_BASE64_FLAG_NOCRLF);
		std::string sResult(nLength, '\0');
		if (!NSBase64::Base64Encode((const BYTE*)pData, nSize, (BYTE*)&sResult[0], &nLength, NSBase64::B64_BASE64_FLAG_NOCRLF))
			return L"";
		return std::wstring(sResult.begin(), sResult.begin() + nLength);
	}
}

namespace DocFileFormat
{
	ShapeDetails::ShapeDetails(const std::vector<ODRAW::OfficeArtFOPTEPtr>& arOptions, bool bPicture) : m_bPicture(bPicture)
	{
		for (const ODRAW::OfficeArtFOPTEPtr& pOption : arOptions)
		{
			if (!pOption)
				continue;
			const int nId = pOption->opid;
			m_mapOptions[nId] = pOption;

			// The last property of each group is a set of flags: the upper half says which ones are given. A shape can
			// have such a set more than once, each with other flags.
			if (0x3F == (nId & 0x3F))
			{
				const unsigned int nValue = (unsigned int)pOption->op, nGiven = nValue >> 16;
				unsigned int& nFlags = m_mapFlags[nId];
				nFlags = (nFlags & ~(nGiven | (nGiven << 16))) | (nGiven << 16) | (nValue & nGiven);
			}
		}
	}
	std::optional<int> ShapeDetails::Get(int nId) const
	{
		const auto itOption = m_mapOptions.find(nId);
		if (m_mapOptions.end() == itOption)
			return std::nullopt;
		return (int)itOption->second->op;
	}
	std::optional<bool> ShapeDetails::Flag(int nId, int nBit) const
	{
		const auto itFlags = m_mapFlags.find(nId);
		if (m_mapFlags.end() == itFlags || !((itFlags->second >> (16 + nBit)) & 1))
			return std::nullopt;
		return 0 != ((itFlags->second >> nBit) & 1);
	}
	std::wstring ShapeDetails::Text(int nId) const
	{
		const auto itOption = m_mapOptions.find(nId);
		const ODRAW::AnyString* pText = m_mapOptions.end() == itOption ? nullptr : dynamic_cast<const ODRAW::AnyString*>(itOption->second.get());
		return pText ? pText->string_ : L"";
	}
	std::wstring ShapeDetails::GetName() const
	{
		const std::wstring sName = Text(ODRAW::wzName);
		return 0 == sName.find(L"_x0000_") ? L"" : sName;
	}
	std::wstring ShapeDetails::GetPictureLink() const
	{
		const int nFlags = Get(ODRAW::pibFlags).value_or(0);
		std::wstring sLink = Text(ODRAW::pibName);
		// "ooxWord:" stands for a part of the document the picture came from
		if (!(nFlags & 8) || sLink.empty() || 0 == sLink.find(L"ooxWord:"))
			return L"";
		if (sLink.length() > 2 && L':' == sLink[1])
			sLink = L"file:///" + sLink;
		return sLink;
	}
	bool ShapeDetails::IsInline() const
	{
		return Flag(ODRAW::diagramBooleanProperties, 0).value_or(false);
	}

	std::wstring ShapeDetails::GetColorName(int nColor)
	{
		static const Names arSystem = { L"buttonFace", L"windowText", L"menu", L"highlight", L"highlightText", L"captionText", L"activeCaption",
			L"buttonHighlight", L"buttonShadow", L"buttonText", L"grayText", L"inactiveCaption", L"inactiveCaptionText", L"infoBackground",
			L"infoText", L"menuText", L"scrollbar", L"window", L"windowFrame", L"threeDLightShadow" };
		static const Names arFunctions = { L"", L"darken", L"lighten", L"add", L"subtract", L"reverseSubtract", L"blackWhite" };

		if (0x10 != ((nColor >> 24) & 0xFF))
			return L"";
		const size_t nIndex = nColor & 0xFF, nFunction = (nColor >> 8) & 0x0F;
		std::wstring sName;
		if (nIndex < arSystem.size())
			sName = arSystem[nIndex];
		else if (0xF0 == nIndex)
			sName = L"fill";
		else if (0xF2 == nIndex)
			sName = L"line";
		// the flags above the function turn the colour around, they have no name
		if (sName.empty() || nFunction >= arFunctions.size() || 0 != (nColor & 0xF000))
			return L"";
		if (nFunction)
			sName += std::wstring(L" ") + arFunctions[nFunction] + L"(" + std::to_wstring((nColor >> 16) & 0xFF) + L")";
		return sName;
	}

	void ShapeDetails::WriteBlackWhite(XMLTools::CStringXmlWriter& oWriter) const
	{
		using namespace ODRAW;
		static const Names arModes = { L"color", L"auto", L"grayScale", L"lightGrayscale", L"inverseGray", L"grayOutline",
			L"blackTextAndLines", L"highContrast", L"black", L"white", L"undrawn" };
		const std::pair<int, const wchar_t*> arModeIds[] = { { bWMode, L"o:bwmode" }, { bWModePureBW, L"o:bwpure" }, { bWModeBW, L"o:bwnormal" } };
		for (const auto& oMode : arModeIds)
		{
			const int nMode = Get(oMode.first).value_or(1);
			if (nMode >= 0 && nMode < (int)arModes.size() && 1 != nMode)
				oWriter.WriteAttribute(oMode.second, arModes[nMode]);
		}
	}

	void ShapeDetails::WriteAttributes(XMLTools::CStringXmlWriter& oWriter) const
	{
		using namespace ODRAW;
		const auto writeText = [&](const wchar_t* sName, const std::wstring& sText)
		{
			if (!sText.empty())
				oWriter.WriteAttribute(sName, sText);
		};
		const auto writeFlag = [&](const wchar_t* sName, int nId, int nBit, bool bDefault)
		{
			const std::optional<bool> oFlag = Flag(nId, nBit);
			if (oFlag && *oFlag != bDefault)
				oWriter.WriteAttribute(sName, Bool(*oFlag));
		};

		writeText(L"alt", Text(wzDescription));
		writeText(L"title", Text(wzTooltip));

		const auto itLink = m_mapOptions.find(pihlShape);
		if (const PihlShape* pLink = m_mapOptions.end() == itLink ? nullptr : dynamic_cast<const PihlShape*>(itLink->second.get()))
		{
			const OSHARED::HyperlinkObject& oLink = pLink->complex.hyperlink;
			std::wstring sAddress = oLink.moniker;
			if (const OSHARED::URLMoniker* pUrl = dynamic_cast<const OSHARED::URLMoniker*>(oLink.oleMoniker.data.get()))
				sAddress = pUrl->url;
			else if (const OSHARED::FileMoniker* pFile = dynamic_cast<const OSHARED::FileMoniker*>(oLink.oleMoniker.data.get()))
			{
				sAddress = pFile->unicodePath.empty() ? std::wstring(pFile->ansiPath.begin(), pFile->ansiPath.end()) : pFile->unicodePath;
				for (int i = 0; i < pFile->cAnti; ++i)
					sAddress = L"..\\" + sAddress;
			}
			// the strings are stored with the 0 at their end
			const auto trim = [](const std::wstring& sText) { return std::wstring(sText.c_str()); };
			if (!trim(oLink.location).empty())
				sAddress = trim(sAddress) + L"#" + trim(oLink.location);
			writeText(L"href", Encode(trim(sAddress)));
			writeText(L"target", Encode(trim(oLink.targetFrameName)));
		}

		writeFlag(L"print", groupShapeBooleanProperties, 0, true);
		writeFlag(L"o:oned", groupShapeBooleanProperties, 2, false);
		writeFlag(L"o:button", groupShapeBooleanProperties, 3, false);
		writeFlag(L"o:ondblclicknotify", groupShapeBooleanProperties, 4, false);
		writeFlag(L"o:allowoverlap", groupShapeBooleanProperties, 9, true);
		writeFlag(L"o:userdrawn", groupShapeBooleanProperties, 10, false);
		writeFlag(L"insetpen", lineStyleBooleanProperties, 6, false);
		writeFlag(L"o:preferrelative", shapeBoolean, 4, m_bPicture);
		if (m_bPicture)
		{
			writeFlag(L"filled", fillStyleBooleanProperties, 4, false);
			writeFlag(L"stroked", lineStyleBooleanProperties, 3, false);
		}
		writeFlag(L"o:oleicon", shapeBoolean, 5, false);
		writeFlag(L"o:clip", fClippedOK, 0, false);
		writeFlag(L"o:cliptowrap", fClippedOK, 1, false);
		if (Flag(textBooleanProperties, 3).value_or(false))
			oWriter.WriteAttribute(L"o:insetmode", L"auto");

		WriteBlackWhite(oWriter);

		// a horizontal line
		if (Flag(groupShapeBooleanProperties, 11).value_or(false))
		{
			static const Names arAlign = { L"left", L"center", L"right" };
			oWriter.WriteAttribute(L"o:hr", L"t");
			writeFlag(L"o:hrstd", groupShapeBooleanProperties, 13, false);
			writeFlag(L"o:hrnoshade", groupShapeBooleanProperties, 12, false);
			if (const int nPercent = Get(pctHR).value_or(1000); 1000 != nPercent)
				oWriter.WriteAttribute(L"o:hrpct", std::to_wstring(nPercent));
			if (const int nAlign = Get(alignHR).value_or(0); nAlign > 0 && nAlign < (int)arAlign.size())
				oWriter.WriteAttribute(L"o:hralign", arAlign[nAlign]);
		}

		// a drawing canvas or a diagram
		static const Names arEdit = { L"canvas", L"orgchart", L"radial", L"cycle", L"stacked", L"venn", L"bullseye" };
		if (const std::optional<int> oKind = Get(dgmt); oKind && *oKind >= 0 && *oKind < (int)arEdit.size())
			oWriter.WriteAttribute(L"editas", arEdit[*oKind]);
		if (const std::optional<int> oLayout = Get(dgmLayout))
			oWriter.WriteAttribute(L"o:dgmlayout", std::to_wstring(*oLayout));
		if (const std::optional<int> oKind = Get(dgmNodeKind))
			oWriter.WriteAttribute(L"o:dgmnodekind", std::to_wstring(*oKind));

		// the shape as Office 2010 and later draw it
		const auto itBlob = m_mapOptions.find(metroBlob);
		if (const MetroBlob* pBlob = m_mapOptions.end() == itBlob ? nullptr : dynamic_cast<const MetroBlob*>(itBlob->second.get()))
		{
			if (pBlob->data.first && pBlob->data.second > 0)
				oWriter.WriteAttribute(L"o:gfxdata", ToBase64((const char*)pBlob->data.first.get(), pBlob->data.second));
		}
	}

	void ShapeDetails::WriteBorderColors(XMLTools::CStringXmlWriter& oWriter) const
	{
		const std::pair<int, const wchar_t*> arColors[] = { { ODRAW::borderTopColor, L"o:bordertopcolor" }, { ODRAW::borderLeftColor, L"o:borderleftcolor" },
			{ ODRAW::borderBottomColor, L"o:borderbottomcolor" }, { ODRAW::borderRightColor, L"o:borderrightcolor" } };
		for (const auto& oColor : arColors)
		{
			const std::wstring sColor = Get(oColor.first) ? Color(*Get(oColor.first)) : L"";
			if (!sColor.empty())
				oWriter.WriteAttribute(oColor.second, sColor);
		}
	}

	void ShapeDetails::WriteElements(XMLTools::CStringXmlWriter& oWriter) const
	{
		using namespace ODRAW;
		const auto write = [&](XMLTools::XMLElement& oElement, const wchar_t* sExt)
		{
			if (oElement.GetAttributeCount() > 0)
			{
				oElement.AppendAttribute(L"v:ext", sExt);
				oWriter.WriteString(oElement.GetXMLString());
			}
		};

		if (Flag(perspectiveBooleanProperties, 0).value_or(false))
		{
			XMLTools::XMLElement oSkew(L"o:skew");
			oSkew.AppendAttribute(L"on", L"t");
			SetVector(oSkew, L"offset", { Get(perspectiveOffsetX), Get(perspectiveOffsetY) }, Points);
			SetVector(oSkew, L"origin", { Get(perspectiveOriginX), Get(perspectiveOriginY) }, Number);
			Set(oSkew, L"matrix", GetMatrix(perspectiveScaleXToX, perspectivePerspectiveX));
			write(oSkew, L"edit");
		}

		if (Flag(calloutBooleanProperties, 6).value_or(false))
		{
			XMLTools::XMLElement oCallout(L"o:callout");
			oCallout.AppendAttribute(L"on", L"t");
			SetName(oCallout, L"type", Get(spcot), { L"", L"rightAngle", L"oneSegment", L"twoSegment", L"threeSegment" }, 0);
			SetName(oCallout, L"angle", Get(spcoa), { L"any", L"30", L"45", L"60", L"90", L"auto" }, 0);
			SetName(oCallout, L"drop", Get(spcod), { L"top", L"center", L"bottom", L"user" }, -1);
			SetVector(oCallout, L"gap", { Get(dxyCalloutGap) }, Points);
			SetVector(oCallout, L"distance", { Get(dxyCalloutDropSpecified) }, Points);
			SetVector(oCallout, L"length", { Get(dxyCalloutLengthSpecified) }, Points);
			SetFlag(oCallout, L"lengthspecified", Flag(calloutBooleanProperties, 0), false);
			SetFlag(oCallout, L"dropauto", Flag(calloutBooleanProperties, 1), false);
			SetFlag(oCallout, L"minusy", Flag(calloutBooleanProperties, 2), false);
			SetFlag(oCallout, L"minusx", Flag(calloutBooleanProperties, 3), false);
			SetFlag(oCallout, L"textborder", Flag(calloutBooleanProperties, 4), true);
			SetFlag(oCallout, L"accentbar", Flag(calloutBooleanProperties, 5), false);
			write(oCallout, L"edit");
		}

		static const wchar_t* arLocks[] = { L"grouping", L"adjusthandles", L"text", L"verticies", L"cropping", L"selection", L"position",
			L"aspectratio", L"rotation", L"ungrouping" };
		XMLTools::XMLElement oLock(L"o:lock");
		for (int i = 0; i < 10; ++i)
		{
			if (IsInline() && (6 == i || 8 == i)) // always locked for a shape in the text
				continue;
			// the type of a picture locks the ratio
			SetFlag(oLock, arLocks[i], Flag(protectionBooleanProperties, i), 7 == i && m_bPicture);
		}
		SetFlag(oLock, L"shapetype", Flag(shapeBoolean, 3), false);
		write(oLock, L"edit");

		if (Flag(fIsSignatureLine, 0).value_or(false))
		{
			XMLTools::XMLElement oSignature(L"o:signatureline");
			oSignature.AppendAttribute(L"issignatureline", L"t");
			Set(oSignature, L"id", Text(wzSigSetupId));
			Set(oSignature, L"provid", Text(wzSigSetupProvId));
			Set(oSignature, L"o:suggestedsigner", Text(wzSigSetupSuggSigner));
			Set(oSignature, L"o:suggestedsigner2", Text(wzSigSetupSuggSigner2));
			Set(oSignature, L"o:suggestedsigneremail", Text(wzSigSetupSuggSignerEmail));
			Set(oSignature, L"o:signinginstructions", Text(wzSigSetupSignInst));
			Set(oSignature, L"addlxml", Text(wzSigSetupAddlXml));
			Set(oSignature, L"sigprovurl", Text(wzSigSetupProvUrl));
			SetFlag(oSignature, L"signinginstructionsset", Flag(fIsSignatureLine, 1), false);
			SetFlag(oSignature, L"allowcomments", Flag(fIsSignatureLine, 2), false);
			SetFlag(oSignature, L"showsigndate", Flag(fIsSignatureLine, 3), false);
			write(oSignature, L"edit");
		}

		const auto itInk = m_mapOptions.find(pInkData);
		if (const XmlString* pInk = m_mapOptions.end() == itInk ? nullptr : dynamic_cast<const XmlString*>(itInk->second.get()))
		{
			if (pInk->data.first && pInk->data.second > 0)
			{
				XMLTools::XMLElement oInk(L"o:ink");
				oInk.AppendAttribute(L"i", ToBase64(pInk->data.first.get(), (int)pInk->data.second));
				SetFlag(oInk, L"annotation", Flag(fRenderInk, 3), false);
				oWriter.WriteString(oInk.GetXMLString());
			}
		}
	}

	std::wstring ShapeDetails::GetStyle() const
	{
		using namespace ODRAW;
		std::wstring sStyle;
		const std::pair<int, const wchar_t*> arPercents[] = { { pctHoriz, L"mso-width-percent" }, { pctVert, L"mso-height-percent" },
			{ pctHorizPos, L"mso-left-percent" }, { pctVertPos, L"mso-top-percent" } };
		for (const auto& oPercent : arPercents)
		{
			const int nPercent = Get(oPercent.first).value_or(0);
			if (nPercent && -10001 != nPercent) // -10001 = not relative
				Append(sStyle, oPercent.second, std::to_wstring(nPercent));
		}
		static const Names arHorizontal = { L"margin", L"page", L"left-margin-area", L"right-margin-area", L"inner-margin-area", L"outer-margin-area" };
		static const Names arVertical = { L"margin", L"page", L"top-margin-area", L"bottom-margin-area", L"inner-margin-area", L"outer-margin-area" };
		if (const int nRelative = Get(sizerelh).value_or(1); 1 != nRelative && nRelative >= 0 && nRelative < (int)arHorizontal.size())
			Append(sStyle, L"mso-width-relative", arHorizontal[nRelative]);
		if (const int nRelative = Get(sizerelv).value_or(1); 1 != nRelative && nRelative >= 0 && nRelative < (int)arVertical.size())
			Append(sStyle, L"mso-height-relative", arVertical[nRelative]);
		return sStyle;
	}
	std::wstring ShapeDetails::GetTextboxStyle() const
	{
		using namespace ODRAW;
		std::wstring sStyle;
		switch (Get(txflTextFlow).value_or(0))
		{
			case 1: Append(sStyle, L"layout-flow", L"vertical-ideographic"); break;
			case 2:
				Append(sStyle, L"layout-flow", L"vertical");
				Append(sStyle, L"mso-layout-flow-alt", L"bottom-to-top");
				break;
			case 3:
			case 5: Append(sStyle, L"layout-flow", L"vertical"); break;
			case 4: Append(sStyle, L"layout-flow", L"horizontal-ideographic"); break;
			default: break;
		}
		if (1 == Get(txdir).value_or(0))
			Append(sStyle, L"direction", L"RTL");
		else if (2 == Get(txdir).value_or(0))
			Append(sStyle, L"mso-direction-alt", L"auto");
		if (Get(ccol).value_or(1) > 1)
			Append(sStyle, L"mso-column-count", std::to_wstring(*Get(ccol)));
		if (Get(dzColMargin).value_or(0) > 0)
			Append(sStyle, L"mso-column-margin", Points(*Get(dzColMargin)));
		return sStyle;
	}
	std::wstring ShapeDetails::GetTextPathStyle() const
	{
		using namespace ODRAW;
		std::wstring sStyle;
		static const Names arAlign = { L"stretch-justify", L"center", L"left", L"right", L"letter-justify", L"stretch-justify" };
		if (const int nAlign = Get(gtextAlign).value_or(1); 1 != nAlign && nAlign >= 0 && nAlign < (int)arAlign.size())
			Append(sStyle, L"v-text-align", arAlign[nAlign]);

		const int nFlags = geometryTextBooleanProperties;
		if (Flag(nFlags, 7).value_or(false))
			Append(sStyle, L"v-same-letter-heights", L"t");
		if (Flag(nFlags, 15).value_or(false))
			Append(sStyle, L"v-text-reverse", L"t");
		if (Flag(nFlags, 1).value_or(false))
			Append(sStyle, L"font-variant", L"small-caps");
		if (Flag(nFlags, 2).value_or(false))
			Append(sStyle, L"text-shadow", L"auto");
		if (Flag(nFlags, 3).value_or(false) || Flag(nFlags, 0).value_or(false))
			Append(sStyle, L"text-decoration", std::wstring(Flag(nFlags, 3).value_or(false) ? L"underline" : L"") +
				(Flag(nFlags, 3).value_or(false) && Flag(nFlags, 0).value_or(false) ? L" " : L"") + (Flag(nFlags, 0).value_or(false) ? L"line-through" : L""));
		return sStyle;
	}

	std::wstring ShapeDetails::GetMatrix(int nFirst, int nPerspective) const
	{
		std::wstring sMatrix;
		bool bGiven = false;
		for (int i = 0; i < 4; ++i)
		{
			const std::optional<int> oValue = Get(nFirst + i);
			sMatrix += (i ? L"," : L"") + (oValue ? Fixed(*oValue) : L"");
			bGiven = bGiven || oValue;
		}
		const std::optional<int> oX = Get(nPerspective), oY = Get(nPerspective + 1);
		if (oX || oY)
		{
			bGiven = true;
			for (const std::optional<int>& oValue : { oX, oY })
				sMatrix += L"," + std::to_wstring(std::llround(oValue.value_or(0) / 16777216. * 1e16)) + L"e-16";
		}
		return bGiven ? sMatrix : L"";
	}

	void ShapeDetails::CompleteFill(XMLTools::XMLElement& oFill) const
	{
		using namespace ODRAW;
		if (Get(fillFocus) || Get(fillToLeft) || Get(fillToTop) || Get(fillToRight) || Get(fillToBottom))
		{
			const int nWidth = Get(fillToRight).value_or(0) - Get(fillToLeft).value_or(0);
			const int nHeight = Get(fillToBottom).value_or(0) - Get(fillToTop).value_or(0);
			if (nWidth > 0 || nHeight > 0)
				oFill.AppendAttribute(L"focussize", (nWidth > 0 ? Fixed(nWidth) : L"") + L"," + (nHeight > 0 ? Fixed(nHeight) : L""));
			else if (Get(fillFocus))
				oFill.AppendAttribute(L"focussize", L"");
		}
		static const Names arMethods = { L"none", L"linear", L"sigma", L"linear sigma" };
		if (const std::optional<int> oShade = Get(fillShadeType))
			oFill.AppendAttribute(L"method", arMethods[*oShade & 3]);
		SetFlag(oFill, L"o:detectmouseclick", Flag(fillStyleBooleanProperties, 0), false);

		const int nType = Get(fillType).value_or(0);
		if (nType < 1 || nType > 3) // not a picture
			return;
		if (Get(fillWidth) || Get(fillHeight))
			SetVector(oFill, L"size", { Get(fillWidth), Get(fillHeight) }, Points);
		const int nSize = Get(fillDztype).value_or(0);
		if (nSize >= 4 && nSize <= 7)
			oFill.AppendAttribute(L"aspect", L"atMost");
		else if (nSize >= 8 && nSize <= 11)
			oFill.AppendAttribute(L"aspect", L"atLeast");
		SetVector(oFill, L"origin", { Get(fillOriginX), Get(fillOriginY) }, Fixed);
		SetVector(oFill, L"position", { Get(fillShapeOriginX), Get(fillShapeOriginY) }, Fixed);
		SetFlag(oFill, L"alignshape", Flag(fillStyleBooleanProperties, 2), true);
	}
	void ShapeDetails::CompleteStroke(XMLTools::XMLElement& oStroke) const
	{
		using namespace ODRAW;
		if (const int nOpacity = Get(lineOpacity).value_or(0x10000); 0x10000 != nOpacity)
			oStroke.AppendAttribute(L"opacity", Fixed(nOpacity));
		if (Get(lineBackColor))
			Set(oStroke, L"color2", Color(*Get(lineBackColor)));
		SetName(oStroke, L"filltype", Get(lineType), { L"solid", L"pattern", L"tile", L"frame" }, 0);
		Set(oStroke, L"o:title", Text(lineFillBlipName));
		SetName(oStroke, L"joinstyle", Get(lineJoinStyle), { L"bevel", L"miter", L"round" }, -1);
		SetName(oStroke, L"endcap", Get(lineEndCapStyle), { L"round", L"square", L"flat" }, 2);
		if (Get(lineMiterLimit))
			oStroke.AppendAttribute(L"miterlimit", Number(*Get(lineMiterLimit)));
	}
	void ShapeDetails::CompleteShadow(XMLTools::XMLElement& oShadow) const
	{
		using namespace ODRAW;
		if (Get(shadowHighlight))
			Set(oShadow, L"color2", Color(*Get(shadowHighlight)));
		SetFlag(oShadow, L"obscured", Flag(shadowStyleBooleanProperties, 0), false);
		Set(oShadow, L"matrix", GetMatrix(shadowScaleXToX, shadowPerspectiveX));
	}
	void ShapeDetails::CompleteExtrusion(XMLTools::XMLElement& oExtrusion) const
	{
		using namespace ODRAW;
		if (Get(c3DShininess))
			oExtrusion.AppendAttribute(L"shininess", Plain(*Get(c3DShininess)));
		SetVector(oExtrusion, L"edge", { Get(c3DEdgeThickness) }, Points);
		SetVector(oExtrusion, L"foredepth", { Get(C3DExtrudeForward) }, Points);
		SetName(oExtrusion, L"plane", Get(c3DExtrudePlane), { L"XY", L"ZX", L"YZ" }, 0);
		if (Get(c3DExtrusionColor))
			Set(oExtrusion, L"color", Color(*Get(c3DExtrusionColor)));
		SetFlag(oExtrusion, L"lightface", Flag(threeDObjectBooleanProperties, 0), true);
		if (Flag(threeDObjectBooleanProperties, 1).value_or(false))
			oExtrusion.AppendAttribute(L"colormode", L"custom");
		SetFlag(oExtrusion, L"metal", Flag(threeDObjectBooleanProperties, 2), false);

		SetVector(oExtrusion, L"rotationangle", { Get(c3DXRotationAngle), Get(c3DYRotationAngle) }, Number);
		SetVector(oExtrusion, L"orientation", { Get(c3DRotationAxisX), Get(c3DRotationAxisY), Get(c3DRotationAxisZ) }, Plain);
		if (Get(c3DRotationAngle))
			oExtrusion.AppendAttribute(L"orientationangle", Number(*Get(c3DRotationAngle)));
		if (Get(c3DRotationCenterX) || Get(c3DRotationCenterY) || Get(c3DRotationCenterZ))
			oExtrusion.AppendAttribute(L"rotationcenter", (Get(c3DRotationCenterX) ? Number(*Get(c3DRotationCenterX)) : L"") + L"," +
				(Get(c3DRotationCenterY) ? Number(*Get(c3DRotationCenterY)) : L"") + L"," + (Get(c3DRotationCenterZ) ? Points(*Get(c3DRotationCenterZ)) : L""));
		SetName(oExtrusion, L"render", Get(c3DRenderMode), { L"solid", L"wireFrame", L"boundingCube" }, 0);
		if (Get(c3DTolerance))
			oExtrusion.AppendAttribute(L"facet", Fixed(*Get(c3DTolerance)));
		SetVector(oExtrusion, L"viewpoint", { Get(c3DXViewpoint), Get(c3DYViewpoint), Get(c3DZViewpoint) }, Points);
		SetVector(oExtrusion, L"viewpointorigin", { Get(c3DOriginX), Get(c3DOriginY) }, Fixed);
		if (Get(c3DSkewAngle))
			oExtrusion.AppendAttribute(L"skewangle", Number(*Get(c3DSkewAngle)));
		if (Get(c3DSkewAmount))
			oExtrusion.AppendAttribute(L"skewamt", Plain(*Get(c3DSkewAmount)) + L"%");
		SetVector(oExtrusion, L"lightposition", { Get(c3DKeyX), Get(c3DKeyY), Get(c3DKeyZ) }, Plain);
		SetVector(oExtrusion, L"lightlevel", { Get(c3DKeyIntensity) }, Fixed);
		SetVector(oExtrusion, L"lightposition2", { Get(c3DFillX), Get(c3DFillY), Get(c3DFillZ) }, Plain);
		SetVector(oExtrusion, L"lightlevel2", { Get(c3DFillIntensity) }, Fixed);

		const int nFlags = threeDStyleBooleanProperties;
		SetFlag(oExtrusion, L"lightharsh2", Flag(nFlags, 0), false);
		SetFlag(oExtrusion, L"lightharsh", Flag(nFlags, 1), true);
		if (!Flag(nFlags, 2).value_or(true))
			oExtrusion.AppendAttribute(L"type", L"perspective");
		SetFlag(oExtrusion, L"autorotationcenter", Flag(nFlags, 3), false);
		SetFlag(oExtrusion, L"lockrotationcenter", Flag(nFlags, 4), true);
	}
	void ShapeDetails::CompleteTextPath(XMLTools::XMLElement& oTextPath) const
	{
		SetFlag(oTextPath, L"xscale", Flag(ODRAW::geometryTextBooleanProperties, 6), false);
		SetFlag(oTextPath, L"fitpath", Flag(ODRAW::geometryTextBooleanProperties, 8), false);
	}
	void ShapeDetails::CompleteImage(XMLTools::XMLElement& oImage) const
	{
		using namespace ODRAW;
		if (Get(pictureTransparent))
			Set(oImage, L"chromakey", Color(*Get(pictureTransparent)));
		if (const std::optional<int> oColor = Get(pictureRecolor); oColor && 0x20000000 != *oColor)
			Set(oImage, L"recolortarget", Color(*oColor));
		if (Get(pictureDblCrMod))
			Set(oImage, L"embosscolor", Color(*Get(pictureDblCrMod)));
		SetFlag(oImage, L"bilevel", Flag(blipBooleanProperties, 1), false);
		SetFlag(oImage, L"grayscale", Flag(blipBooleanProperties, 2), false);
	}
	void ShapeDetails::CompletePath(XMLTools::XMLElement& oPath) const
	{
		using namespace ODRAW;
		SetFlag(oPath, L"arrowok", Flag(lineStyleBooleanProperties, 4), false);
		SetFlag(oPath, L"fillok", Flag(geometryBooleanProperties, 0), true);
		SetFlag(oPath, L"gradientshapeok", Flag(geometryBooleanProperties, 1), false);
		SetFlag(oPath, L"textpathok", Flag(geometryBooleanProperties, 2), false);
		SetFlag(oPath, L"strokeok", Flag(geometryBooleanProperties, 3), true);
		SetFlag(oPath, L"o:extrusionok", Flag(geometryBooleanProperties, 4), true);
		SetFlag(oPath, L"shadowok", Flag(geometryBooleanProperties, 5), true);
		SetName(oPath, L"o:connecttype", Get(cxk), { L"none", L"segments", L"custom", L"rect" }, -1);
		SetVector(oPath, L"limo", { Get(xLimo), Get(yLimo) }, Plain);
	}
}
