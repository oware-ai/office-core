/*
 * Copyright (C) Ascensio System SIA, 2009-2026
 *
 * This program is a free software product. You can redistribute it and/or
 * modify it under the terms of the GNU Affero General Public License (AGPL)
 * version 3 as published by the Free Software Foundation, together with the
 * additional terms provided in the LICENSE file.
 *
 * This program is distributed WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. For
 * details, see the GNU AGPL at: https://www.gnu.org/licenses/agpl-3.0.html
 *
 * You can contact Ascensio System SIA by email at info@onlyoffice.com
 * or by postal mail at 20A-6 Ernesta Birznieka-Upisha Street, Riga,
 * LV-1050, Latvia, European Union.
 *
 * The interactive user interfaces in modified versions of the Program
 * are required to display Appropriate Legal Notices in accordance with
 * Section 5 of the GNU AGPL version 3.
 *
 * No trademark rights are granted under this License.
 *
 * All non-code elements of the Product, including illustrations,
 * icon sets, and technical writing content, are licensed under the
 * Creative Commons Attribution-ShareAlike 4.0 International License:
 * https://creativecommons.org/licenses/by-sa/4.0/legalcode
 *
 * This license applies only to such non-code elements and does not
 * modify or replace the licensing terms applicable to the Program's
 * source code, which remains licensed under the GNU Affero General
 * Public License v3.
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */

/*
 * SPDX-FileCopyrightText: Euro-Office contributors
 * Modified by Euro-Office contributors, see MODIFICATIONS.txt
 */

#include "CommentAuthors.h"
#include "ModernComments.h"

namespace PPTX
{
	namespace Logic
	{
		void CommentAuthor::fromXML(XmlUtils::CXmlNode& node)
		{
			XmlMacroReadAttributeBase(node, L"id", id);
			if (!bModern && id.IsInit())
			{
				idx = XmlUtils::GetInteger(*id);
			}
			XmlMacroReadAttributeBase(node, L"lastIdx", last_idx);
			XmlMacroReadAttributeBase(node, L"clrIdx", clr_idx);
			XmlMacroReadAttributeBase(node, L"name", name);
			XmlMacroReadAttributeBase(node, L"initials", initials);
			XmlMacroReadAttributeBase(node, L"userId", userId);
			XmlMacroReadAttributeBase(node, L"providerId", providerId);
			if (!bModern)
				ReadPresence(node);
		}
		// p:extLst/p:ext/p15:presenceInfo: the account of the author
		void CommentAuthor::ReadPresence(XmlUtils::CXmlNode& node)
		{
			XmlUtils::CXmlNode oExtLst = node.ReadNodeNoNS(L"extLst");
			if (!oExtLst.IsValid())
				return;
			std::vector<XmlUtils::CXmlNode> oExts;
			oExtLst.GetNodes(L"*", oExts);
			for (XmlUtils::CXmlNode& oExt : oExts)
			{
				XmlUtils::CXmlNode oPresence = oExt.ReadNodeNoNS(L"presenceInfo");
				if (!oPresence.IsValid())
					continue;
				XmlMacroReadAttributeBase(oPresence, L"userId", userId);
				XmlMacroReadAttributeBase(oPresence, L"providerId", providerId);
			}
		}
		std::wstring CommentAuthor::toXML() const
		{
			return L"";
		}
		void CommentAuthor::toXmlWriter(NSBinPptxRW::CXmlWriter* pWriter) const
		{
			if (bModern)
			{
				// All but the initials are required
				const std::wstring sName = name.get_value_or(L"");
				pWriter->StartNode(L"p188:author");
				pWriter->StartAttributes();
				pWriter->WriteAttribute2(L"id", id.IsInit() ? *id : ModernComments::NewGuid());
				pWriter->WriteAttribute2(L"name", sName);
				if (initials.IsInit())
					pWriter->WriteAttribute2(L"initials", *initials);
				pWriter->WriteAttribute2(L"userId", userId.get_value_or(sName));
				pWriter->WriteAttribute2(L"providerId", providerId.get_value_or(L"None"));
				pWriter->EndAttributes();
				pWriter->EndNode(L"p188:author");
				return;
			}
			pWriter->StartNode(L"p:cmAuthor");

			pWriter->StartAttributes();
			if (!bModern && idx.IsInit())
			{
				pWriter->WriteAttribute(L"id", *idx);
			}
			else if (id.IsInit())
			{
				pWriter->WriteAttribute(L"id", *id);
			}
			else if (idx.IsInit())
			{
				pWriter->WriteAttribute(L"id", std::to_wstring(*idx));
			}
			pWriter->WriteAttribute2(L"name", name);
			pWriter->WriteAttribute(L"initials", initials);
			if (last_idx.IsInit())
			{
				pWriter->WriteAttribute(L"lastIdx", last_idx);
			}
			else if(!bModern)
			{
				pWriter->WriteAttribute(L"lastIdx", 2147483647);
			}
			if (clr_idx.IsInit())
			{
				pWriter->WriteAttribute(L"clrIdx", clr_idx);
			}
			else if (!bModern)
			{
				pWriter->WriteAttribute(L"clrIdx", 0);
			}
			pWriter->EndAttributes();
			// Both attributes are required
			if (userId.IsInit() && providerId.IsInit())
			{
				pWriter->WriteString(L"<p:extLst><p:ext uri=\"{19B8F6BF-5375-455C-9EA6-DF929625EA0E}\"><p15:presenceInfo"
					L" xmlns:p15=\"http://schemas.microsoft.com/office/powerpoint/2012/main\"");
				pWriter->WriteAttribute2(L"userId", *userId);
				pWriter->WriteAttribute2(L"providerId", *providerId);
				pWriter->WriteString(L"/></p:ext></p:extLst>");
			}

			pWriter->EndNode(L"p:cmAuthor");
		}
		void CommentAuthor::toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter) const
		{
			pWriter->WriteBYTE(NSBinPptxRW::g_nodeAttributeStart);
				pWriter->WriteInt2(0, idx);
				pWriter->WriteInt2(1, last_idx);
				pWriter->WriteInt2(2, clr_idx);
				pWriter->WriteString2(3, name);
				pWriter->WriteString2(4, initials);
				pWriter->WriteString2(5, id);
				pWriter->WriteString2(6, userId);
				pWriter->WriteString2(7, providerId);
				// #175 (review): no extra attributes inside an author record:
				// readers that do not know a tag skip it without consuming its
				// value bytes and desync. The modern marker lives in a
				// separate record at the authors-list level instead
				// (see Authors::toPPTY).
				pWriter->WriteBYTE(NSBinPptxRW::g_nodeAttributeEnd);
		}
		void CommentAuthor::fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader)
		{
			LONG _end_rec = pReader->GetPos() + pReader->GetRecordSize() + 4;

			pReader->Skip(1); // start attributes

			while (true)
			{
				BYTE _at = pReader->GetUChar_TypeNode();
				if (_at == NSBinPptxRW::g_nodeAttributeEnd)
					break;

				switch (_at)
				{
				case 0:
					idx = pReader->GetLong();
					break;
				case 1:
					last_idx = pReader->GetLong();
					break;
				case 2:
					clr_idx = pReader->GetLong();
					break;
				case 3:
					name = pReader->GetString2();
					break;
				case 4:
					initials = pReader->GetString2();
					break;
				case 5:
					id = pReader->GetString2();
					break;
				case 6:
					userId = pReader->GetString2();
					break;
				case 7:
					providerId = pReader->GetString2();
					break;
				default:
					break;
				}
			}

			pReader->Seek(_end_rec);
			
			if (false == bModern && false == idx.IsInit())
			{
			// #175 (review): bin written before the modern marker record
			// existed - an author with no idx is modern. This also
				// keeps non-GUID modern ids (e.g. author1) modern, which the
				// old GUID-shape ('-') heuristic flipped to classic.
				bModern = true;
			}
		}
		void CommentAuthor::FillParentPointersForChilds()
		{
		}
	}

	Authors::Authors(OOX::Document* pMain) : WrapperFile(pMain)
	{
	}
	Authors::Authors(OOX::Document* pMain, const OOX::CPath& filename, FileMap& map) : WrapperFile(pMain)
	{
		read(filename, map);
	}
	Authors::~Authors()
	{
	}
	void Authors::read(const OOX::CPath& filename, FileMap& map)
	{
		XmlUtils::CXmlNode oNode;
		oNode.FromXmlFile(filename.m_strFilename);

		if (XmlUtils::GetNamespace(oNode.GetName()) == L"p188")
			bModern = true;

		std::vector<XmlUtils::CXmlNode> oNodes;
		oNode.GetNodes(L"*", oNodes);

		for (size_t i = 0; i < oNodes.size(); ++i)
		{
			XmlUtils::CXmlNode& oCm = oNodes[i];

			std::wstring strName = XmlUtils::GetNameNoNS(oCm.GetName());

			if (strName == L"author" || strName == L"cmAuthor")
			{
				m_arAuthors.emplace_back();

				if (XmlUtils::GetNamespace(oCm.GetName()) == L"p188")
					m_arAuthors.back().bModern = true;
				
				m_arAuthors.back().fromXML(oCm);
			}
		}
	}
	void Authors::write(const OOX::CPath& filename, const OOX::CPath& directory, OOX::CContentTypes& content)const
	{
		WrapperFile::write(filename, directory, content);
	}
	const PPTX::Logic::CommentAuthor* Authors::Find(const nullable_int& idx) const
	{
		if (!idx.IsInit())
			return nullptr;
		for (const auto* pAuthors : {&m_arFromEditor, &m_arAuthors})
		{
			for (const PPTX::Logic::CommentAuthor& oAuthor : *pAuthors)
			{
				if (oAuthor.idx.IsInit() && *oAuthor.idx == *idx)
					return &oAuthor;
			}
		}
		return nullptr;
	}
	std::wstring Authors::GetId(const std::wstring& sName, const std::wstring& sUserId)
	{
		PPTX::Logic::CommentAuthor* pFound = nullptr;
		for (PPTX::Logic::CommentAuthor& oAuthor : m_arAuthors)
		{
			if (oAuthor.name.get_value_or(L"") != sName)
				continue;
			const bool bSameUser = !sUserId.empty() && oAuthor.userId.get_value_or(L"") == sUserId;
			if (!pFound || bSameUser)
				pFound = &oAuthor;
			if (bSameUser)
				break;
		}
		if (!pFound)
		{
			m_arAuthors.emplace_back();
			pFound = &m_arAuthors.back();
			pFound->name = sName;
			pFound->userId = sUserId.empty() ? sName : sUserId;
			pFound->providerId = std::wstring(L"None");
			for (const PPTX::Logic::CommentAuthor& oAuthor : m_arFromEditor)
			{
				if (oAuthor.name.get_value_or(L"") == sName)
					pFound->initials = oAuthor.initials;
			}
		}
		if (!pFound->id.IsInit())
			pFound->id = ModernComments::NewGuid();
		return *pFound->id;
	}
	const OOX::FileType Authors::type() const
	{
		if (bModern) 	return OOX::Presentation::FileTypes::ModernCommentAuthors;
		else			return OOX::Presentation::FileTypes::CommentAuthors;
	}
	const OOX::CPath Authors::DefaultDirectory() const
	{
		return type().DefaultDirectory();
	}
	const OOX::CPath Authors::DefaultFileName() const
	{
		return type().DefaultFileName();
	}
	void Authors::toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter) const
	{
		// #175 (review): the modern marker is a standalone record
		// (type 1) at the authors-list level, ahead of the author array.
		// Unknown record types are skipped by record length by every
		// PPTY reader, current sdkjs included; extra attributes inside
		// an author record are not (their value bytes are only consumed
		// by readers that know the tag).
		if (bModern)
		{
			pWriter->StartRecord(1);
			pWriter->WriteBYTE(1);
			pWriter->EndRecord();
		}
		pWriter->WriteRecordArray(0, 0, m_arAuthors);
	}
	void Authors::toXmlWriter(NSBinPptxRW::CXmlWriter* pWriter) const
	{
		pWriter->StartNode(bModern ? L"p188:authorLst" : L"p:cmAuthorLst");

		pWriter->StartAttributes();
		pWriter->WriteAttribute(L"xmlns:a", PPTX::g_Namespaces.a.m_strLink);
		pWriter->WriteAttribute(L"xmlns:r", PPTX::g_Namespaces.r.m_strLink);
		pWriter->WriteAttribute(L"xmlns:p", PPTX::g_Namespaces.p.m_strLink);
		if (bModern)
			pWriter->WriteAttribute(L"xmlns:p188", L"http://schemas.microsoft.com/office/powerpoint/2018/8/main");
		pWriter->EndAttributes();

		for (auto author : m_arAuthors)
		{
			author.bModern = bModern;
			author.toXmlWriter(pWriter);
		}

		pWriter->EndNode(bModern ? L"p188:authorLst" : L"p:cmAuthorLst");
	}
	void Authors::fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader)
	{
		LONG end = pReader->GetPos() + pReader->GetRecordSize() + 4;
		std::vector<PPTX::Logic::CommentAuthor> arOfFile;
		bool bFromEditor = false;

		while (pReader->GetPos() < end)
		{
			BYTE _rec = pReader->GetUChar();

			switch (_rec)
			{
				case 2: // The list of the file, which the editor gives back
				{
					const LONG end_rec = pReader->GetPos() + pReader->GetRecordSize() + 4;
					bFromEditor = true;
					for (ULONG lCount = pReader->GetULong(); lCount > 0 && pReader->GetPos() < end_rec; --lCount)
					{
						pReader->Skip(1);
						arOfFile.emplace_back();
						arOfFile.back().fromPPTY(pReader);
					}
					pReader->Seek(end_rec);
				}break;
				case 1:
				{
					// #175 (review): modern marker record at the
					// authors-list level (see toPPTY); readers that do not
					// know it skip it by record length.
					LONG end_rec = pReader->GetPos() + pReader->GetRecordSize() + 4;
					bModern = (0 != pReader->GetUChar());
					pReader->Seek(end_rec);
				}break;
				case 0:
				{
					pReader->Skip(4); // len
					ULONG lCount = pReader->GetULong();

					for (ULONG i = 0; i < lCount; ++i)
					{
						pReader->Skip(1);

						m_arAuthors.emplace_back();
						m_arAuthors.back().fromPPTY(pReader);

						if (m_arAuthors.back().bModern)
							bModern = true;
					}					
				}break;
				default:
				{
					pReader->SkipRecord();
					break;
				}
			}
		}
		pReader->Seek(end);

		if (bFromEditor)
		{
			m_arFromEditor.swap(m_arAuthors);
			m_arAuthors.swap(arOfFile);
		}

		// #175 (review): the legacy idx minting loop that lived here is
		// unreachable: every author of a classic authors part carries an
		// idx from the XML, and the !idx fallback in
		// CommentAuthor::fromPPTY keeps that true for legacy bins as well.
	}

} // namespace PPTX
