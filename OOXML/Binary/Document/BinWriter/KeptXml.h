/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>
#include <type_traits>

#include "../../../../DesktopEditor/xml/include/xmlutils.h"
#include "../../../DocxFormat/Logic/RunProperty.h"
#include "../../../DocxFormat/Logic/ParagraphProperty.h"
#include "../../../DocxFormat/Logic/SectionProperty.h"
#include "../../../DocxFormat/Logic/TableProperty.h"
#include "../../../DocxFormat/Document.h"
#include "../../../XlsxFormat/KeptProperties.h"

// Child elements of properties that the binary format has no types for. The editor doesn't use them, but keeps them and
// writes them back, so they are sent as XML: one item per element, inside the element it belongs to.
namespace BinDocxRW
{
namespace KeptXml
{
	// Same type for all kinds of properties, far away from the numbers that are given one after another
	const unsigned char c_nType = 200;

	template<typename TFunc> void ForEach(const OOX::Logic::CRunProperty*, TFunc func)
	{
		using T = OOX::Logic::CRunProperty;
		func(&T::m_oBdr);
		func(&T::m_oEastAsianLayout);
		func(&T::m_oEffect);
		func(&T::m_oEm);
		func(&T::m_oEmboss);
		func(&T::m_oFitText);
		func(&T::m_oImprint);
		func(&T::m_oMath);
		func(&T::m_oNoProof);
		func(&T::m_oOutline);
		func(&T::m_oShadow);
		func(&T::m_oSpecVanish);
		func(&T::m_oStylisticSets);
		func(&T::m_oWebHidden);
	}
	template<typename TFunc> void ForEach(const OOX::Logic::CParagraphProperty*, TFunc func)
	{
		using T = OOX::Logic::CParagraphProperty;
		func(&T::m_oAdjustRightInd);
		func(&T::m_oAutoSpaceDE);
		func(&T::m_oAutoSpaceDN);
		func(&T::m_oDivID);
		func(&T::m_oKinsoku);
		func(&T::m_oMirrorIndents);
		func(&T::m_oOverflowPunct);
		func(&T::m_oSuppressAutoHyphens);
		func(&T::m_oSuppressOverlap);
		func(&T::m_oTextAlignment);
		func(&T::m_oTextboxTightWrap);
		func(&T::m_oTextDirection);
		func(&T::m_oTopLinePunct);
		func(&T::m_oWordWrap);
	}
	template<typename TFunc> void ForEach(const OOX::Logic::CSectionProperty*, TFunc func)
	{
		using T = OOX::Logic::CSectionProperty;
		func(&T::m_oFormProt);
		func(&T::m_oNoEndnote);
		func(&T::m_oPaperSrc);
		func(&T::m_oTextDirection);
		func(&T::m_oVAlign);
	}
	template<typename TFunc> void ForEach(const OOX::Logic::CTableRowProperties*, TFunc func)
	{
		using T = OOX::Logic::CTableRowProperties;
		func(&T::m_oDivId);
		func(&T::m_oHidden);
	}

	// <w:rPr><w:em w:val="dot"/></w:rPr> has no namespaces, so it can't be parsed on its own
	inline std::wstring AddNamespaces(std::wstring xml)
	{
		const size_t pos = xml.find_first_of(L" >/", 1);
		if (std::wstring::npos != pos)
			xml.insert(pos, L" xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\""
							L" xmlns:w14=\"http://schemas.microsoft.com/office/word/2010/wordml\""
							L" xmlns:m=\"http://schemas.openxmlformats.org/officeDocument/2006/math\""
							L" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"");
		return xml;
	}

	// <w:trPr><w:hidden/></w:trPr> -> <w:hidden/>
	inline std::wstring GetInnerXml(const std::wstring& xml)
	{
		const size_t start = xml.find(L'>');
		const size_t end   = xml.rfind(L"</");
		return std::wstring::npos == start || std::wstring::npos == end || end <= start ? L"" : xml.substr(start + 1, end - start - 1);
	}

	// The color of an underline. The binary format has only its kind
	inline bool HasUnderlineColor(const ComplexTypes::Word::CUnderline& underline)
	{
		return underline.m_oColor.IsInit() || underline.m_oThemeColor.IsInit();
	}

	template<typename TOut> void WriteSpecial(const OOX::Logic::CRunProperty& pr, TOut out)
	{
		if (pr.m_oU.IsInit() && HasUnderlineColor(pr.m_oU.get()))
		{
			OOX::Logic::CRunProperty element;
			element.m_oU = pr.m_oU;
			out(element.toXML());
		}
		if (pr.m_oRuby.IsInit())
			out(L"<w:rPr>" + pr.m_oRuby->toXML() + L"</w:rPr>");
	}
	template<typename TOut> void WriteSpecial(const OOX::Logic::CParagraphProperty& pr, TOut out)
	{
		// The other values of the frame have types
		if (pr.m_oFramePr.IsInit() && pr.m_oFramePr->m_oAnchorLock.IsInit())
		{
			OOX::Logic::CParagraphProperty element;
			element.m_oFramePr.Init();
			element.m_oFramePr->m_oAnchorLock = pr.m_oFramePr->m_oAnchorLock;
			out(element.toXML());
		}
	}
	// The number of the paper goes with the size it is for
	template<typename TOut> void WriteSpecial(const OOX::Logic::CSectionProperty& pr, TOut out)
	{
		if (!pr.m_oPgSz.IsInit() || !pr.m_oPgSz->m_oCode.IsInit())
			return;
		OOX::Logic::CSectionProperty element;
		element.m_oPgSz = pr.m_oPgSz;
		out(element.toXML());
	}
	template<typename TPr, typename TOut> void WriteSpecial(const TPr&, TOut) {}

	template<typename TPr, typename TOut> void ForEachXml(const TPr& pr, TOut out)
	{
		ForEach(&pr, [&](auto member)
		{
			if (!(pr.*member).IsInit())
				return;

			TPr element;
			element.*member = pr.*member;
			out(element.toXML());
		});
		WriteSpecial(pr, out);
	}
	// For properties that are written as type, length type, value
	template<typename TStream, typename TPr> void WriteProperties(TStream& stream, const TPr& pr)
	{
		ForEachXml(pr, [&](const std::wstring& xml)
		{
			stream.WriteBYTE(c_nType);
			stream.WriteBYTE(6); // c_oSerPropLenType::Variable
			stream.WriteStringW(xml);
		});
	}
	// For properties that are written as type, length, value
	template<typename TWriter, typename TPr> void WriteItems(TWriter& writer, const TPr& pr)
	{
		ForEachXml(pr, [&](const std::wstring& xml)
		{
			const int pos = writer.WriteItemStart(c_nType);
			writer.m_oStream.WriteStringW3(xml);
			writer.WriteItemEnd(pos);
		});
	}

	inline void ReadSpecial(OOX::Logic::CRunProperty& pr, const OOX::Logic::CRunProperty& element)
	{
		if (element.m_oRuby.IsInit())
			pr.m_oRuby = element.m_oRuby;

		if (!element.m_oU.IsInit() || !pr.m_oU.IsInit())
			return;

		pr.m_oU->m_oColor      = element.m_oU->m_oColor;
		pr.m_oU->m_oThemeColor = element.m_oU->m_oThemeColor;
		pr.m_oU->m_oThemeShade = element.m_oU->m_oThemeShade;
		pr.m_oU->m_oThemeTint  = element.m_oU->m_oThemeTint;
	}
	inline void ReadSpecial(OOX::Logic::CParagraphProperty& pr, const OOX::Logic::CParagraphProperty& element)
	{
		if (element.m_oFramePr.IsInit() && pr.m_oFramePr.IsInit())
			pr.m_oFramePr->m_oAnchorLock = element.m_oFramePr->m_oAnchorLock;
	}
	inline void ReadSpecial(OOX::Logic::CSectionProperty& pr, const OOX::Logic::CSectionProperty& element)
	{
		if (!element.m_oPgSz.IsInit() || !pr.m_oPgSz.IsInit())
			return;

		// One twentieth of a point is lost when the editor counts in millimeters
		const auto isSame = [](const auto& side1, const auto& side2)
		{
			return side1.IsInit() && side2.IsInit() && std::abs(side1->ToTwips() - side2->ToTwips()) <= 2;
		};
		const auto& size = element.m_oPgSz.get();
		const auto& result = pr.m_oPgSz.get();
		if ((isSame(size.m_oW, result.m_oW) && isSame(size.m_oH, result.m_oH)) || (isSame(size.m_oW, result.m_oH) && isSame(size.m_oH, result.m_oW)))
			pr.m_oPgSz->m_oCode = size.m_oCode;
	}
	template<typename TPr> void ReadSpecial(TPr&, const TPr&) {}

	// The background of the pages is a drawing for the editor. These attributes have no place in it:
	// <w:background><v:background o:bwmode="white"/><v:fill recolor="t"/></w:background>
	inline std::wstring GetAttribute(const std::wstring& xml, const std::wstring& tag, const std::wstring& name)
	{
		const size_t start = xml.find(L"<" + tag + L" ");
		if (std::wstring::npos == start)
			return L"";
		const std::wstring key = L" " + name + L"=\"";
		const size_t pos = xml.find(key, start);
		const size_t end = std::wstring::npos == pos ? pos : xml.find(L'"', pos + key.size());
		return std::wstring::npos == end || xml.find(L'>', start) < pos ? L"" : xml.substr(pos, end + 1 - pos);
	}
	template<typename TFunc> void ForEachBackgroundAttribute(TFunc func)
	{
		func(L"v:background", L"o:bwmode");
		func(L"v:background", L"o:bwpure");
		func(L"v:background", L"o:bwnormal");
		func(L"v:background", L"o:targetscreensize");
		func(L"v:fill", L"o:title");
		func(L"v:fill", L"recolor");
	}
	// Empty if there is nothing to keep
	inline std::wstring GetBackground(const std::wstring& xml)
	{
		std::wstring background, fill;
		ForEachBackgroundAttribute([&](const std::wstring& tag, const std::wstring& name)
		{
			(L"v:fill" == tag ? fill : background) += GetAttribute(xml, tag, name);
		});
		return background.empty() && fill.empty() ? L""
			: L"<w:background><v:background" + background + L"/><v:fill" + fill + L"/></w:background>";
	}
	inline void RestoreBackground(std::wstring& xml, const std::wstring& kept)
	{
		ForEachBackgroundAttribute([&](const std::wstring& tag, const std::wstring& name)
		{
			const std::wstring value = GetAttribute(kept, tag, name);
			const size_t start = xml.find(L"<" + tag + L" ");
			if (value.empty() || std::wstring::npos == start)
				return;

			const std::wstring old = GetAttribute(xml, tag, name);
			if (old.empty())
				xml.insert(start + 1 + tag.size(), value);
			else
				xml.replace(xml.find(old, start), old.size(), value);
		});
	}

	// The settings of a printer are a part that a section points to
	const wchar_t* const c_sPrinterStart = L"<w:sectPr><printerSettings data=\"";
	const wchar_t* const c_sPrinterEnd   = L"\"/></w:sectPr>";

	inline std::wstring GetPrinterSettings(const OOX::Logic::CSectionProperty& pr, const OOX::IFileContainer* container)
	{
		const OOX::CDocument* document = dynamic_cast<const OOX::CDocument*>(container);
		std::wstring data;
		if (!document || !pr.m_oPrinterSettings.IsInit() || !pr.m_oPrinterSettings->m_oId.IsInit()
			|| !OOX::Spreadsheet::KeptProperties::ReadBase64(document->m_oReadPath, pr.m_oPrinterSettings->m_oId->GetValue(),
				OOX::Spreadsheet::KeptProperties::PrinterSettings().RelationType(), data))
			return L"";
		return c_sPrinterStart + data + c_sPrinterEnd;
	}
	// False if it is something else
	inline bool ReadPrinterSettings(const std::wstring& xml, std::vector<BYTE>& data)
	{
		const std::wstring start = c_sPrinterStart, end = c_sPrinterEnd;
		return xml.size() > start.size() + end.size() && 0 == xml.compare(0, start.size(), start)
			&& OOX::Spreadsheet::KeptProperties::Decode(xml.substr(start.size(), xml.size() - start.size() - end.size()), data);
	}

	template<typename TPr> void Read(TPr& pr, const std::wstring& xml)
	{
		XmlUtils::CXmlLiteReader reader;
		if (xml.empty() || !reader.FromString(AddNamespaces(xml)) || !reader.ReadNextNode())
			return;

		TPr element;
		element.fromXML(reader);
		ForEach(&pr, [&](auto member)
		{
			if ((element.*member).IsInit())
				pr.*member = element.*member;
		});
		ReadSpecial(pr, element);
	}
}
}
