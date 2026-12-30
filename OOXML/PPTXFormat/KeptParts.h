/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "../../DesktopEditor/xml/include/xmlutils.h"
#include "../Binary/Presentation/BinaryFileReaderWriter.h"
#include "../Binary/Presentation/XmlWriter.h"

namespace PPTX
{
	// Child elements of a part that the editor has no types for. It doesn't use them, but keeps them and writes them back,
	// so they are sent as XML. Every extension is an item of its own, named "ext".
	class CKeptParts
	{
	public:
		// Far away from the numbers that are given one after another
		static const BYTE c_nRecord = 200;
		static constexpr const wchar_t* c_sEmbeddedFonts = L"embeddedFontLst";
		static constexpr const wchar_t* c_sPublish = L"htmlPubPr"; // its relationship is kept by PresProps
		static constexpr const wchar_t* c_sTags = L"tags"; // a part of its own, see KeptTags.h

		void Read(const std::wstring& sFile, const std::vector<std::wstring>& arNames)
		{
			XmlUtils::CXmlLiteReader oReader;
			if (!oReader.FromFile(sFile) || !oReader.ReadNextNode() || oReader.IsEmptyNode())
				return;

			ReadNamespaces(oReader);
			const int nDepth = oReader.GetDepth();
			while (oReader.ReadNextSiblingNode(nDepth))
			{
				const std::wstring sName = XmlUtils::GetNameNoNS(oReader.GetName());
				if (L"extLst" == sName)
					ReadExtensions(oReader, L"ext");
				else if (L"showPr" == sName)
					ReadShowExtensions(oReader);
				else
				{
					for (const std::wstring& sKept : arNames)
					{
						if (sKept == sName && c_sEmbeddedFonts == sName)
							m_arItems.emplace_back(sName, oReader.GetOuterXml()); // See KeptFonts.h for its relationships
						else if (sKept == sName)
							Add(sName, oReader.GetOuterXml(), c_sPublish == sName);
					}
				}
			}
		}

		void toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter) const
		{
			for (const auto& oItem : m_arItems)
			{
				pWriter->StartRecord(c_nRecord);
				pWriter->WriteBYTE(NSBinPptxRW::g_nodeAttributeStart);
				pWriter->WriteString1(0, oItem.first);
				pWriter->WriteString1(1, oItem.second);
				pWriter->WriteBYTE(NSBinPptxRW::g_nodeAttributeEnd);
				pWriter->EndRecord();
			}
		}
		// After the type of the record
		void fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader)
		{
			const LONG nEnd = pReader->GetPos() + pReader->GetRecordSize() + 4;
			std::pair<std::wstring, std::wstring> oItem;

			pReader->Skip(1); // attribute start
			while (pReader->GetPos() < nEnd)
			{
				const BYTE nAttribute = pReader->GetUChar_TypeNode();
				if (0 == nAttribute)
					oItem.first = pReader->GetString2();
				else if (1 == nAttribute)
					oItem.second = pReader->GetString2();
				else
					break;
			}
			if (!oItem.second.empty())
				m_arItems.push_back(oItem);
			pReader->Seek(nEnd);
		}

		std::wstring Get(const std::wstring& sName) const
		{
			std::wstring sXml;
			for (const auto& oItem : m_arItems)
			{
				if (oItem.first == sName)
					sXml += oItem.second;
			}
			return sXml;
		}
		void Set(const std::wstring& sName, const std::wstring& sXml)
		{
			for (size_t i = m_arItems.size(); i > 0; --i)
			{
				if (m_arItems[i - 1].first == sName)
					m_arItems.erase(m_arItems.begin() + (i - 1));
			}
			if (!sXml.empty())
				m_arItems.emplace_back(sName, sXml);
		}
		void Write(NSBinPptxRW::CXmlWriter* pWriter, const std::wstring& sName) const
		{
			pWriter->WriteString(Get(sName));
		}
		// sOther: extensions that are written from typed values
		void WriteExtLst(NSBinPptxRW::CXmlWriter* pWriter, const std::wstring& sOther = L"", const std::wstring& sPrefix = L"p") const
		{
			const std::wstring sXml = sOther + Get(L"ext");
			if (!sXml.empty())
				pWriter->WriteString(L"<" + sPrefix + L":extLst>" + sXml + L"</" + sPrefix + L":extLst>");
		}

	private:
		std::vector<std::pair<std::wstring, std::wstring>> m_arItems;
		std::vector<std::pair<std::wstring, std::wstring>> m_arNamespaces; // of the part: prefix, uri

		static bool Contains(const std::wstring& sXml, const std::wstring& sText)
		{
			return std::wstring::npos != sXml.find(sText);
		}
		static bool UsesPrefix(const std::wstring& sXml, const std::wstring& sPrefix)
		{
			return Contains(sXml, L"<" + sPrefix + L":") || Contains(sXml, L" " + sPrefix + L":");
		}

		void ReadNamespaces(XmlUtils::CXmlLiteReader& oReader)
		{
			const std::wstring sXmlns = L"xmlns:";
			for (bool bNext = oReader.MoveToFirstAttribute(); bNext; bNext = oReader.MoveToNextAttribute())
			{
				const std::wstring sName = oReader.GetName();
				// These are always declared where the item is written
				if (0 == sName.compare(0, sXmlns.length(), sXmlns) && L"xmlns:a" != sName && L"xmlns:p" != sName)
					m_arNamespaces.emplace_back(sName.substr(sXmlns.length()), oReader.GetText());
			}
			oReader.MoveToElement();
		}
		void Add(const std::wstring& sName, std::wstring sXml, bool bLinks = false)
		{
			if (Detach(sXml, m_arNamespaces, bLinks))
				m_arItems.emplace_back(sName, sXml);
		}
	public:
		// Makes xml independent of the part it was in. False if it has relationships, which can't be kept
		// bLinks: the caller takes care of them
		static bool Detach(std::wstring& sXml, const std::vector<std::pair<std::wstring, std::wstring>>& arNamespaces, bool bLinks = false)
		{
			// The ids of relationships are not the same in the saved file
			const std::wstring sRelationships = L"http://schemas.openxmlformats.org/officeDocument/2006/relationships";
			if (!bLinks && (UsesPrefix(sXml, L"r") || (Contains(sXml, sRelationships) && !Contains(sXml, L"xmlns:r="))))
				return false;

			for (const auto& oNamespace : arNamespaces)
			{
				if (!UsesPrefix(sXml, oNamespace.first))
					continue;
				if (!bLinks && sRelationships == oNamespace.second)
					return false;

				const size_t nPos = sXml.find_first_of(L" >/", 1);
				const size_t nEnd = sXml.find(L'>');
				const std::wstring sDeclaration = L" xmlns:" + oNamespace.first + L"=\"";
				if (std::wstring::npos != nPos && !Contains(sXml.substr(0, nEnd), sDeclaration))
					sXml.insert(nPos, sDeclaration + oNamespace.second + L"\"");
			}
			return true;
		}
		// The part an element is in: files of presentations know it, for other files it is set while they are converted
		template<class T> static const OOX::IFileContainer* GetContainer(const T& oElement, NSBinPptxRW::CBinaryFileWriter* pWriter)
		{
			if (oElement.template parentFileIs<OOX::IFileContainer>())
				return &oElement.template parentFileAs<OOX::IFileContainer>();
			return pWriter->GetRelsPtr();
		}
		// An extension of a drawing. Empty if it can't be written somewhere else
		static std::wstring GetExtension(XmlUtils::CXmlNode& oNode)
		{
			return GetExtension(oNode.GetXml());
		}
		static std::wstring GetExtension(std::wstring sXml)
		{
			if (!Detach(sXml, {}))
				return L"";

			for (size_t nPos = sXml.find(L'<'); std::wstring::npos != nPos; nPos = sXml.find(L'<', nPos + 1))
			{
				const std::wstring sName = sXml.substr(nPos + 1, sXml.find_first_of(L" />", nPos + 2) - nPos - 1);
				const size_t nColon = sName.find(L':');
				if (std::wstring::npos == nColon || L'!' == sName[0] || L'?' == sName[0] || L'/' == sName[0])
					continue;
				const std::wstring sPrefix = sName.substr(0, nColon);
				if (L"a" != sPrefix && !Contains(sXml, L"xmlns:" + sPrefix + L"=\""))
					return L"";
			}
			return sXml;
		}
	private:
		void ReadExtensions(XmlUtils::CXmlLiteReader& oReader, const std::wstring& sKeptName)
		{
			if (oReader.IsEmptyNode())
				return;

			const int nDepth = oReader.GetDepth();
			while (oReader.ReadNextSiblingNode(nDepth))
			{
				const std::wstring sXml = oReader.GetOuterXml();
				// Sections have types
				if (std::wstring::npos == sXml.find(L"{521415D9-36F7-43E2-AB2F-B90AF26B5E84}"))
					Add(sKeptName, sXml);
			}
		}
		void ReadShowExtensions(XmlUtils::CXmlLiteReader& oReader)
		{
			if (oReader.IsEmptyNode())
				return;

			const int nDepth = oReader.GetDepth();
			while (oReader.ReadNextSiblingNode(nDepth))
			{
				if (L"extLst" == XmlUtils::GetNameNoNS(oReader.GetName()))
					ReadExtensions(oReader, L"showPrExt");
			}
		}
	};
} // namespace PPTX
