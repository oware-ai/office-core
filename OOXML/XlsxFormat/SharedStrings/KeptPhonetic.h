/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <map>
#include <string>

#include "../Styles/Fonts.h"
#include "SharedStrings.h"

namespace OOX
{
namespace Spreadsheet
{
	// How texts are read (furigana). The editor doesn't show it and only keeps it as XML. The settings name a font by its
	// number, and the numbers are others in the saved file, so the font itself is an element in the settings meanwhile
	class CKeptPhonetic
	{
	public:
		explicit CKeptPhonetic(CFonts* pFonts) : m_pFonts(pFonts)
		{
		}
		std::wstring Store(const CPhonetic& oSettings) const
		{
			std::wstring sXml = oSettings.toXML();
			const size_t nFont = oSettings.m_oFontId.IsInit() ? oSettings.m_oFontId->GetValue() : 0;
			if (nullptr == m_pFonts || nFont >= m_pFonts->m_arrItems.size() || nullptr == m_pFonts->m_arrItems[nFont])
				return sXml;
			sXml.erase(sXml.length() - 2); // "/>"
			return sXml + L">" + ToXml(*m_pFonts->m_arrItems[nFont]) + L"</phoneticPr>";
		}
		std::wstring Store(const std::wstring& sSettings) const
		{
			CPhonetic oSettings;
			return Read(sSettings, oSettings) ? Store(oSettings) : L"";
		}
		// For the XML of a whole text, like that of a comment
		std::wstring StoreFont(const std::wstring& sText) const
		{
			const size_t nStart = sText.find(L"<phoneticPr ");
			const size_t nEnd = std::wstring::npos == nStart ? nStart : sText.find(L'>', nStart);
			if (std::wstring::npos == nEnd || L'/' != sText[nEnd - 1])
				return sText;
			return sText.substr(0, nStart) + Store(sText.substr(nStart, nEnd + 1 - nStart)) + sText.substr(nEnd + 1);
		}
		// Empty if there is nothing to keep
		std::wstring Store(const CSi& oText) const
		{
			std::wstring sXml;
			for (WritingElement* pItem : oText.m_arrItems)
			{
				if (nullptr == pItem)
					continue;
				if (OOX::et_x_rPh == pItem->getType())
					sXml += pItem->toXML();
				else if (OOX::et_x_PhoneticPr == pItem->getType())
					sXml += Store(*static_cast<CPhonetic*>(pItem));
			}
			return sXml;
		}

		std::wstring Restore(const std::wstring& sSettings)
		{
			CPhonetic oSettings;
			if (!Read(sSettings, oSettings))
				return L"";
			RestoreFont(oSettings);
			return oSettings.toXML();
		}
		// The fonts are restored later, when the styles are there
		static void Restore(const std::wstring& sXml, CSi& oText)
		{
			CSi oKept;
			if (!Read(L"<si>" + sXml + L"</si>", oKept))
				return;
			for (WritingElement*& pItem : oKept.m_arrItems)
			{
				if (nullptr == pItem || (OOX::et_x_rPh != pItem->getType() && OOX::et_x_PhoneticPr != pItem->getType()))
					continue;
				oText.m_arrItems.push_back(pItem);
				pItem = nullptr;
			}
		}
		void RestoreFonts(CSharedStrings& oTexts)
		{
			for (WritingElement* pText : oTexts.m_arrItems)
			{
				if (nullptr != pText && OOX::et_x_Si == pText->getType())
					RestoreFonts(*static_cast<CSi*>(pText));
			}
		}
		void RestoreFonts(CSi& oText)
		{
			for (WritingElement* pItem : oText.m_arrItems)
			{
				if (nullptr != pItem && OOX::et_x_PhoneticPr == pItem->getType())
					RestoreFont(*static_cast<CPhonetic*>(pItem));
			}
		}

	private:
		static std::wstring ToXml(const CFont& oFont)
		{
			NSStringUtils::CStringBuilder oWriter;
			oFont.toXML(oWriter);
			return oWriter.GetData();
		}
		template<class T> static bool Read(const std::wstring& sXml, T& oElement)
		{
			XmlUtils::CXmlLiteReader oReader;
			if (sXml.empty() || !oReader.FromString(sXml) || !oReader.ReadNextNode())
				return false;
			oElement.fromXML(oReader);
			return true;
		}
		void RestoreFont(CPhonetic& oSettings)
		{
			unsigned int nFont = 0;
			if (nullptr != m_pFonts && !oSettings.m_sFont.empty())
			{
				const auto oFound = m_mapFonts.find(oSettings.m_sFont);
				nFont = m_mapFonts.end() != oFound ? oFound->second : AddFont(oSettings.m_sFont);
			}
			oSettings.m_oFontId.Init();
			oSettings.m_oFontId->SetValue(nFont);
			oSettings.m_sFont.clear();
		}
		unsigned int AddFont(const std::wstring& sFont)
		{
			unsigned int nFont = 0;
			CFont* pFont = new CFont();
			if (Read(sFont, *pFont))
			{
				const std::wstring sXml = ToXml(*pFont);
				while (nFont < m_pFonts->m_arrItems.size() && (nullptr == m_pFonts->m_arrItems[nFont] || sXml != ToXml(*m_pFonts->m_arrItems[nFont])))
					++nFont;
				if (nFont == m_pFonts->m_arrItems.size())
				{
					m_pFonts->AddFont(pFont);
					pFont = nullptr;
				}
			}
			delete pFont;
			m_mapFonts[sFont] = nFont;
			return nFont;
		}

		CFonts* m_pFonts;
		std::map<std::wstring, unsigned int> m_mapFonts;
	};
}
}
