/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>

#include "KeptObject.h"
#include "Logic/ExtP.h"

namespace PPTX
{
	// The settings of a video or a sound: where it starts and ends, how it fades, its bookmarks and captions. The editor
	// doesn't use them, they stay with the picture of the video. Files with captions wait in the media folder.
	class CKeptMedia
	{
	public:
		static const BYTE c_nRecord = 202;

		static void toPPTY(const Logic::Ext* pExt, NSBinPptxRW::CBinaryFileWriter* pWriter, const OOX::IFileContainer* pContainer)
		{
			if (!pExt || (pExt->media_settings.empty() && !pExt->link_outside))
				return;
			std::wstring sXml = CKeptObject::StoreXml(c_sStart + pExt->media_settings + c_sEnd, pContainer, pWriter);
			if (sXml.empty()) // captions that can't be kept
				sXml = CKeptObject::StoreXml(c_sStart + RemoveExtensions(pExt->media_settings) + c_sEnd, pContainer, pWriter);
			if (sXml.empty())
				return;

			pWriter->StartRecord(c_nRecord);
			pWriter->WriteString(sXml);
			pWriter->EndRecord();
		}
		// After the type of the record
		void fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader)
		{
			const LONG nEnd = pReader->GetPos() + pReader->GetRecordSize() + 4;
			m_sXml = pReader->GetString2();
			pReader->Seek(nEnd);
		}
		bool IsInit() const
		{
			return !m_sXml.empty();
		}
		// What is in the element of the video
		std::wstring Restore(NSBinPptxRW::CBinaryFileReader* pReader) const
		{
			if (m_sXml.empty())
				return L"";
			std::wstring sXml = GetContent(CKeptObject::RestoreXml(m_sXml, pReader));
			return sXml.empty() ? CKeptObject::RestoreXml(RemoveExtensions(GetContent(m_sXml)), pReader) : sXml;
		}

		// The editor has one text for the file: it carries the name in the media folder or the address of a linked video
		static std::wstring GetLinkText(const std::wstring& sAddress)
		{
			return c_sLink + sAddress;
		}
		// Texts of links from before they were marked have only the address
		static bool ReadLinkText(std::wstring& sText)
		{
			const std::wstring sLink = c_sLink;
			if (0 == sText.compare(0, sLink.size(), sLink))
			{
				sText.erase(0, sLink.size());
				return true;
			}
			return std::wstring::npos != sText.find(L"://");
		}

	private:
		static constexpr const wchar_t* c_sLink  = L"mediaLink:";
		static constexpr const wchar_t* c_sStart = L"<p14:media xmlns:p14=\"http://schemas.microsoft.com/office/powerpoint/2010/main\">";
		static constexpr const wchar_t* c_sEnd   = L"</p14:media>";
		std::wstring m_sXml;

		static std::wstring GetContent(const std::wstring& sXml)
		{
			const size_t nStart = sXml.find(L'>');
			const size_t nEnd   = sXml.rfind(c_sEnd);
			return std::wstring::npos == nEnd || nEnd < nStart ? L"" : sXml.substr(nStart + 1, nEnd - nStart - 1);
		}
		static std::wstring RemoveExtensions(const std::wstring& sXml)
		{
			return sXml.substr(0, sXml.find(L"<p14:extLst"));
		}
	};
}
