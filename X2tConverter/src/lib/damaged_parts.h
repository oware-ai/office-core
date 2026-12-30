/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <set>
#include <string>
#include <vector>

#include "kept_package.h"

// Parts of a document that can't be read. What was in them is not in the editor, and saving makes that final, so the
// editor has to say it. The names wait in the media folder next to Editor.bin, where the editor sees that there are any.
namespace NSDamagedParts
{
	const wchar_t* const c_sFile = L"damagedparts.xml";

	// Without them the document looks the same. The order of calculation is made again when it is missing
	inline bool IsAboutDocument(const std::wstring& sType)
	{
		return std::wstring::npos != sType.find(L"/metadata/") || std::wstring::npos != sType.find(L"/extended-properties")
			|| std::wstring::npos != sType.find(L"/custom-properties") || std::wstring::npos != sType.find(L"/extendedProperties")
			|| std::wstring::npos != sType.find(L"/customProperties") || std::wstring::npos != sType.find(L"/calcChain");
	}
	inline bool IsXml(const std::wstring& sPart)
	{
		const std::wstring sExtension = XmlUtils::GetLower(sPart.substr(sPart.rfind(L'.') + 1));
		return L"xml" == sExtension || L"rels" == sExtension;
	}
	inline bool IsWellFormed(const std::wstring& sPath)
	{
		XmlUtils::CXmlLiteReader oReader;
		if (!oReader.FromFile(sPath))
			return false;
		XmlUtils::XmlNodeType eType = XmlUtils::XmlNodeType_None;
		while (oReader.Read(eType)) {}
		return !oReader.HasError();
	}
	// Follows the relationships from the start of the package. What nothing points to is not a part of the document
	inline void Find(const std::wstring& sDirectory, std::set<std::wstring>& arDamaged)
	{
		std::set<std::wstring> arSeen;
		std::vector<std::wstring> arNext = {NSKeptPackage::c_sPackage};
		while (!arNext.empty())
		{
			const std::wstring sPart = arNext.back();
			arNext.pop_back();

			const std::wstring sRelations = NSKeptPackage::GetRelationsName(sPart);
			const std::wstring sPath      = NSKeptPackage::GetPath(sDirectory, sRelations);
			if (!NSFile::CFileBinary::Exists(sPath))
				continue;
			if (!IsWellFormed(sPath))
				arDamaged.insert(sRelations);

			for (const NSKeptPackage::CRelation& oRelation : NSKeptPackage::ReadRelations(sDirectory, sPart))
			{
				const std::wstring sTarget = oRelation.bExternal || IsAboutDocument(oRelation.sType) ? L"" : NSKeptPackage::Resolve(sPart, oRelation.sTarget);
				// Office itself writes "NULL" for a picture that it doesn't have
				if (sTarget.empty() || L"NULL" == NSFile::GetFileName(sTarget) || !arSeen.insert(sTarget).second)
					continue;
				const std::wstring sFile = NSKeptPackage::GetPath(sDirectory, sTarget);
				if (!NSFile::CFileBinary::Exists(sFile) || (IsXml(sTarget) && !IsWellFormed(sFile)))
					arDamaged.insert(sTarget);
				arNext.push_back(sTarget);
			}
		}
	}

	// sDirectory: the unpacked document, sBin: the file for the editor, arUnpacked: names of what could not be unpacked,
	// bPackage: the document comes as it is from the user's file, not from one of the converters
	inline void Store(const std::wstring& sDirectory, const std::wstring& sBin, const std::vector<std::wstring>& arUnpacked, bool bPackage)
	{
		std::set<std::wstring> arDamaged;
		for (std::wstring sName : arUnpacked)
		{
			for (wchar_t& c : sName)
				c = L'\\' == c ? L'/' : c;
			arDamaged.insert(L"/" + sName);
		}
		if (bPackage)
			Find(sDirectory, arDamaged);
		if (arDamaged.empty())
			return;

		std::wstring sXml = L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><damaged>";
		for (const std::wstring& sPart : arDamaged)
			sXml += L"<part" + NSKeptPackage::Attribute(L"name", sPart) + L"/>";
		sXml += L"</damaged>";

		const std::wstring sMedia = NSDirectory::GetFolderPath(sBin) + FILE_SEPARATOR_STR + L"media";
		NSDirectory::CreateDirectories(sMedia);
		NSFile::CFileBinary::SaveToFile(sMedia + FILE_SEPARATOR_STR + c_sFile, sXml);
	}
}
