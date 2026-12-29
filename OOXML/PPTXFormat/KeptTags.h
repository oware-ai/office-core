/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>

#include "../../DesktopEditor/common/Directory.h"
#include "../../DesktopEditor/common/File.h"
#include "../../DesktopEditor/xml/include/xmlutils.h"
#include "../Binary/Presentation/BinaryFileReaderWriter.h"
#include "../Binary/Presentation/XmlWriter.h"
#include "../DocxFormat/ContentTypes.h"
#include "../DocxFormat/IFileContainer.h"
#include "../DocxFormat/UnknowTypeFile.h"
#include "KeptParts.h"

namespace PPTX
{
	// Names and values that add-ins (think-cell for example) store with slides and shapes. The editor doesn't use them.
	// A part with tags is small and has no relationships, so all of it goes through the editor
	class CKeptTags
	{
	public:
		static constexpr const wchar_t* c_sRelationType = L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/tags";

		class CFile : public OOX::UnknowTypeFile
		{
		public:
			CFile(OOX::Document* pMain, const OOX::CPath& oPath) : OOX::UnknowTypeFile(pMain, oPath), m_sPath(oPath.GetPath())
			{
			}
			std::wstring m_sPath;
		};

		// oNode: the parent of custDataLst
		void Read(XmlUtils::CXmlNode& oNode)
		{
			XmlUtils::CXmlNode oTags = oNode.ReadNodeNoNS(L"custDataLst").ReadNodeNoNS(L"tags");
			if (oTags.IsValid())
				m_sId = oTags.GetAttribute(L"r:id");
		}
		void toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter, const OOX::IFileContainer* pContainer) const
		{
			const std::wstring sXml = GetXml(pContainer);
			if (sXml.empty())
				return;

			pWriter->StartRecord(CKeptParts::c_nRecord);
			pWriter->WriteString(sXml);
			pWriter->EndRecord();
		}
		// After the type of the record
		void fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader)
		{
			const LONG nEnd = pReader->GetPos() + pReader->GetRecordSize() + 4;
			const std::wstring sXml = pReader->GetString2();
			pReader->Seek(nEnd);
			Restore(sXml, pReader, L"../tags/");
		}
		// All of the part
		std::wstring GetXml(const OOX::IFileContainer* pContainer) const
		{
			if (m_sId.empty() || !pContainer)
				return L"";

			smart_ptr<OOX::File> pFile = pContainer->Find(OOX::RId(m_sId));
			const CFile* pTags = dynamic_cast<const CFile*>(pFile.GetPointer());
			std::wstring sXml;
			return pTags && NSFile::CFileBinary::ReadAllTextUtf8(pTags->m_sPath, sXml) && IsTags(sXml) ? sXml : L"";
		}
		// Makes a part of it for the part that is being written. sFolderOfTags: from there
		void Restore(const std::wstring& sXml, NSBinPptxRW::CBinaryFileReader* pReader, const std::wstring& sFolderOfTags)
		{
			if (!IsTags(sXml) || !pReader->m_pRels || !pReader->m_pRels->m_pManager || !pReader->m_pRels->m_pManager->m_pContentTypes)
				return;

			const std::wstring sFolder = pReader->m_pRels->m_pManager->GetDstFolder() + FILE_SEPARATOR_STR + L"tags";
			NSDirectory::CreateDirectory(sFolder);

			std::wstring sName;
			int nIndex = 0;
			do
			{
				sName = L"tag" + std::to_wstring(++nIndex) + L".xml";
			}
			while (NSFile::CFileBinary::Exists(sFolder + FILE_SEPARATOR_STR + sName));

			if (!NSFile::CFileBinary::SaveToFile(sFolder + FILE_SEPARATOR_STR + sName, sXml))
				return;

			pReader->m_pRels->m_pManager->m_pContentTypes->Registration(L"application/vnd.openxmlformats-officedocument.presentationml.tags+xml", L"/ppt/tags", sName);
			m_sId = L"rId" + std::to_wstring(pReader->m_pRels->WriteRels(c_sRelationType, sFolderOfTags + sName, L""));
		}
		void toXmlWriter(NSBinPptxRW::CXmlWriter* pWriter) const
		{
			if (!m_sId.empty())
				pWriter->WriteString(L"<p:custDataLst>" + GetElement() + L"</p:custDataLst>");
		}
		std::wstring GetElement() const
		{
			return m_sId.empty() ? L"" : L"<p:tags r:id=\"" + m_sId + L"\"/>";
		}

	private:
		std::wstring m_sId;

		static bool IsTags(const std::wstring& sXml)
		{
			XmlUtils::CXmlNode oRoot;
			return !sXml.empty() && oRoot.FromXmlString(sXml) && L"tagLst" == XmlUtils::GetNameNoNS(oRoot.GetName());
		}
	};
} // namespace PPTX
