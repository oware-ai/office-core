/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "../PPTXFormat/KeptParts.h"
#include "KeptProperties.h"

namespace OOX
{
namespace Spreadsheet
{
	// Child elements of a workbook or a sheet that the editor doesn't use. They are kept and written back as XML
	class CKeptItems
	{
	public:
		// Far away from the numbers that are given one after another. In a workbook and in a sheet
		static const unsigned char c_nType = 200;

		static bool IsWorksheetItem(const std::wstring& sName)
		{
			return L"sheetCalcPr" == sName || L"scenarios" == sName || L"dataConsolidate" == sName || L"customSheetViews" == sName ||
				   L"phoneticPr" == sName || L"ignoredErrors" == sName || L"webPublishItems" == sName ||
				   L"customProperties" == sName || L"smartTags" == sName;
		}
		static bool IsWorkbookItem(const std::wstring& sName)
		{
			return L"functionGroups" == sName || L"customWorkbookViews" == sName || L"webPublishing" == sName || L"webPublishObjects" == sName ||
				   L"smartTagPr" == sName || L"smartTagTypes" == sName || L"fileRecoveryPr" == sName;
		}

		static bool IsWorkbookPrAttribute(const std::wstring& sName)
		{
			return L"allowRefreshQuery" == sName || L"autoCompressPictures" == sName || L"backupFile" == sName ||
				   L"checkCompatibility" == sName || L"defaultThemeVersion" == sName || L"filterPrivacy" == sName ||
				   L"promptedSolutions" == sName || L"publishItems" == sName || L"refreshAllConnections" == sName ||
				   L"saveExternalLinkValues" == sName || L"showBorderUnselectedTables" == sName ||
				   L"showInkAnnotation" == sName || L"showObjects" == sName;
		}

		// The protection of the list of changes. The editor can only change that of the workbook
		static bool IsWorkbookProtectionAttribute(const std::wstring& sName)
		{
			return L"lockRevision" == sName || L"revisionsPassword" == sName || L"revisionsPasswordCharacterSet" == sName ||
				   L"revisionsAlgorithmName" == sName || L"revisionsHashValue" == sName || L"revisionsSaltValue" == sName ||
				   L"revisionsSpinCount" == sName || L"workbookPasswordCharacterSet" == sName;
		}

		// The x14ac prefix isn't known in an item of its own, so dyDescent comes without it
		static bool IsSheetFormatPrAttribute(const std::wstring& sName)
		{
			return L"thickTop" == sName || L"thickBottom" == sName || L"x14ac:dyDescent" == sName;
		}

		static bool IsWorkbookExtension(const std::wstring& sUri)
		{
			return L"{FCE2AD5D-F65C-4FA6-A056-5C36A1767C68}" == sUri // the tables of the data model
				|| L"{140A7094-0E35-4892-8432-C4D2E57EDEB5}" == sUri // workbookPr: chartTrackingRefBase
				|| L"{79F54976-1DA5-4618-B147-4CDE4B953A38}" == sUri // workbookPr: defaultImageDpi, discardImageEditData
				|| L"{B58B0392-4F1F-4190-BB64-5DF3571DCE5F}" == sUri // features of the calculation
				|| L"{7626C862-2A13-11E5-B345-FEFF819CDC9F}" == sUri; // LibreOffice: how texts with references are read
		}

		// oReader is at the root of the part
		void ReadNamespaces(XmlUtils::CXmlLiteReader& oReader)
		{
			const std::wstring sXmlns = L"xmlns:";
			m_arNamespaces.clear();
			for (bool bNext = oReader.MoveToFirstAttribute(); bNext; bNext = oReader.MoveToNextAttribute())
			{
				const std::wstring sName = oReader.GetName();
				if (0 == sName.compare(0, sXmlns.length(), sXmlns))
					m_arNamespaces.emplace_back(sName.substr(sXmlns.length()), oReader.GetText());
			}
			oReader.MoveToElement();
		}
		// Returns the xml. The reader is at the end of the element then
		// oPart: that is being read. For items with parts of their own
		std::wstring Read(const std::wstring& sName, XmlUtils::CXmlLiteReader& oReader, const CPath& oPart = CPath())
		{
			std::wstring sXml = oReader.GetOuterXml();
			// The settings of a printer (optional) are another part
			if (L"customSheetViews" == sName)
			{
				const std::wstring sStored = KeptProperties::Store(sXml, oPart, KeptProperties::PrinterSettings());
				if (sStored.empty())
					RemoveAttribute(sXml, L"r:id");
				else
					sXml = sStored;
			}
			else if (L"customProperties" == sName)
				sXml = KeptProperties::Store(sXml, oPart);

			if (PPTX::CKeptParts::Detach(sXml, m_arNamespaces))
				Add(sXml);
			return sXml;
		}
		// Makes xml independent of the part it was in. False if that isn't possible
		bool Detach(std::wstring& sXml) const
		{
			return PPTX::CKeptParts::Detach(sXml, m_arNamespaces);
		}
		// Of the page setup of the sheet
		void ReadPrinterSettings(const std::wstring& sId, const CPath& oPart)
		{
			std::wstring sData;
			if (KeptProperties::ReadBase64(oPart, sId, KeptProperties::PrinterSettings().RelationType(), sData))
				Add(L"<printerSettings data=\"" + sData + L"\"/>");
		}
		template<class TId> void RestorePrinterSettings(nullable<TId>& oId, OOX::IFileContainer& oSheet, OOX::Document* pMain) const
		{
			const std::wstring sXml = KeptProperties::Restore(Get(L"printerSettings"), oSheet, pMain, KeptProperties::PrinterSettings());
			size_t nStart = 0, nEnd = 0;
			if (!FindAttribute(sXml, L"r:id", nStart, nEnd))
				return;
			nStart += std::wstring(L" r:id=\"").length();
			oId.Init();
			oId->SetValue(sXml.substr(nStart, nEnd - nStart));
		}
		// Attributes of workbookPr that the editor doesn't use. The reader stays at the element
		void ReadWorkbookPr(XmlUtils::CXmlLiteReader& oReader)
		{
			ReadAttributes(oReader, L"workbookPr", IsWorkbookPrAttribute);
		}
		void ReadWorkbookProtection(XmlUtils::CXmlLiteReader& oReader)
		{
			ReadAttributes(oReader, L"workbookProtection", IsWorkbookProtectionAttribute);
		}
		void ReadSheetFormatPr(XmlUtils::CXmlLiteReader& oReader)
		{
			ReadAttributes(oReader, L"sheetFormatPr", IsSheetFormatPrAttribute);
		}
		std::wstring MergeWorkbookPr(const std::wstring& sXml) const
		{
			return MergeAttributes(sXml, L"workbookPr", IsWorkbookPrAttribute);
		}
		std::wstring MergeWorkbookProtection(const std::wstring& sXml) const
		{
			std::wstring sResult = MergeAttributes(sXml, L"workbookProtection", IsWorkbookProtectionAttribute);
			if (std::wstring::npos == sResult.find(L" workbookPassword=\""))
				RemoveAttribute(sResult, L"workbookPasswordCharacterSet");
			return L"<workbookProtection/>" == sResult ? sXml : sResult;
		}
		std::wstring MergeSheetFormatPr(const std::wstring& sXml) const
		{
			return MergeAttributes(sXml, L"sheetFormatPr", IsSheetFormatPrAttribute);
		}
		template<class TIsKept> void ReadAttributes(XmlUtils::CXmlLiteReader& oReader, const std::wstring& sElement, TIsKept isKept)
		{
			std::wstring sAttributes;
			for (bool bNext = oReader.MoveToFirstAttribute(); bNext; bNext = oReader.MoveToNextAttribute())
			{
				const std::wstring sName = oReader.GetName();
				if (isKept(sName))
					sAttributes += L" " + sName.substr(sName.find(L':') + 1) + L"=\"" + XmlUtils::EncodeXmlString(oReader.GetText()) + L"\"";
			}
			oReader.MoveToElement();
			if (!sAttributes.empty())
				Add(L"<" + sElement + sAttributes + L"/>");
		}
		// sXml: the element that is going to be written, or nothing
		template<class TIsKept> std::wstring MergeAttributes(const std::wstring& sXml, const std::wstring& sElement, TIsKept isKept) const
		{
			const std::wstring sKept = Get(sElement);
			XmlUtils::CXmlLiteReader oReader;
			if (sKept.empty() || !oReader.FromString(sKept) || !oReader.ReadNextNode())
				return sXml;

			std::wstring sResult = sXml.empty() ? L"<" + sElement + L"/>" : sXml;
			for (bool bNext = oReader.MoveToFirstAttribute(); bNext; bNext = oReader.MoveToNextAttribute())
			{
				std::wstring sName = oReader.GetName();
				if (L"dyDescent" == sName)
					sName = L"x14ac:dyDescent";
				const size_t nEnd = sResult.find(L"/>");
				if (isKept(sName) && std::wstring::npos != nEnd && std::wstring::npos == sResult.find(L" " + sName + L"=\""))
					sResult.insert(nEnd, L" " + sName + L"=\"" + XmlUtils::EncodeXmlString(oReader.GetText()) + L"\"");
			}
			return sResult;
		}
		// Returns the whole list for those who read other extensions
		std::wstring ReadExtensions(XmlUtils::CXmlLiteReader& oReader)
		{
			std::wstring sXml = oReader.GetOuterXml();
			PPTX::CKeptParts::Detach(sXml, m_arNamespaces, true);

			XmlUtils::CXmlLiteReader oExtensions;
			if (!oExtensions.FromString(sXml) || !oExtensions.ReadNextNode() || oExtensions.IsEmptyNode())
				return sXml;
			const int nDepth = oExtensions.GetDepth();
			while (oExtensions.ReadNextSiblingNode(nDepth))
			{
				std::wstring sUri;
				for (bool bNext = oExtensions.MoveToFirstAttribute(); bNext; bNext = oExtensions.MoveToNextAttribute())
				{
					if (L"uri" == oExtensions.GetName())
						sUri = oExtensions.GetText();
				}
				oExtensions.MoveToElement();
				if (IsWorkbookExtension(sUri))
					Read(L"ext", oExtensions);
			}
			return sXml;
		}
		// From the binary format
		void Add(const std::wstring& sXml)
		{
			const size_t nEnd = sXml.find_first_of(L" >/", 1);
			if (sXml.empty() || L'<' != sXml[0] || std::wstring::npos == nEnd)
				return;

			const std::wstring sName = sXml.substr(1, nEnd - 1);
			const size_t nColon = sName.find(L':');
			m_arItems.emplace_back(std::wstring::npos == nColon ? sName : sName.substr(nColon + 1), sXml);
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
		const std::vector<std::pair<std::wstring, std::wstring>>& GetItems() const
		{
			return m_arItems;
		}

	private:
		std::vector<std::pair<std::wstring, std::wstring>> m_arItems;		// name, xml
		std::vector<std::pair<std::wstring, std::wstring>> m_arNamespaces;	// of the part: prefix, uri

		// From the space before the name to the closing quote
		static bool FindAttribute(const std::wstring& sXml, const std::wstring& sName, size_t& nStart, size_t& nEnd)
		{
			nStart = sXml.find(L" " + sName + L"=\"");
			nEnd = std::wstring::npos == nStart ? nStart : sXml.find(L'"', nStart + sName.length() + 3);
			return std::wstring::npos != nEnd;
		}
		static void RemoveAttribute(std::wstring& sXml, const std::wstring& sName)
		{
			size_t nStart = 0, nEnd = 0;
			while (FindAttribute(sXml, sName, nStart, nEnd))
				sXml.erase(nStart, nEnd + 1 - nStart);
		}
	};
}
}
