/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../../../DesktopEditor/common/Directory.h"
#include "../../../DesktopEditor/common/File.h"
#include "../../../DesktopEditor/xml/include/xmlutils.h"
#include "../../../OOXML/Base/Unit.h"
#include "../../../OfficeUtils/src/OfficeUtils.h"

// Parts of a document that nothing in its content points to: sensitivity labels, panes of add-ins, the data model of
// a workbook, the keyboard settings of a document. The editor doesn't use them. Like embedded fonts they wait in the
// media folder next to Editor.bin (one archive for all) and are put into the saved document again.
namespace NSKeptPackage
{
	const wchar_t* const c_sArchive  = L"keptpackage.zip";
	const wchar_t* const c_sManifest = L"manifest.xml";
	// Where relationships start, besides the names of parts
	const wchar_t* const c_sPackage  = L"";
	const wchar_t* const c_sMain     = L"main";

	const wchar_t* const c_sMainRelation = L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument";

	// The converter writes a part for the web settings of a document that has almost nothing in it. This one replaces it
	const wchar_t* const c_sWebSettings = L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/webSettings";

	// Nothing in a presentation points to its printer settings. In documents and sheets the pages do, so they go with them
	const wchar_t* const c_sPrinterSettings = L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/printerSettings";

	struct CRelation
	{
		std::wstring sId, sType, sTarget;
		bool bExternal = false;
	};
	struct CPart
	{
		std::wstring sName, sType; // "/docMetadata/LabelInfo.xml" and its content type
	};
	struct CLink
	{
		std::wstring sFrom;
		CRelation oRelation; // the target is the name of a part
	};
	// A part and what belongs to it. Kept as a whole or not at all
	struct CGroup
	{
		std::vector<CPart> arParts;
		std::vector<CLink> arLinks;
	};

	// Only what is known to be data. Never "all others": these could be macros
	inline bool IsKeptRelation(const std::wstring& sFrom, const std::wstring& sType)
	{
		if (c_sPackage == sFrom)
			return L"http://schemas.microsoft.com/office/2020/02/relationships/classificationlabels" == sType
				|| L"http://schemas.microsoft.com/office/2011/relationships/webextensiontaskpanes" == sType;
		if (c_sMain == sFrom)
			return L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/powerPivotData" == sType
				|| L"http://schemas.microsoft.com/office/2006/relationships/keyMapCustomizations" == sType
				|| c_sWebSettings == sType
				|| c_sPrinterSettings == sType;
		// Of the parts above
		return L"http://schemas.microsoft.com/office/2011/relationships/webextension" == sType
			|| L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/image" == sType;
	}

	inline std::wstring GetPath(const std::wstring& sDirectory, const std::wstring& sPart)
	{
		std::wstring sPath = sDirectory;
		for (wchar_t c : sPart)
			sPath += L'/' == c ? std::wstring(FILE_SEPARATOR_STR) : std::wstring(1, c);
		return sPath;
	}
	inline std::wstring GetRelationsName(const std::wstring& sPart)
	{
		const size_t nSlash = sPart.rfind(L'/');
		return std::wstring::npos == nSlash ? L"/_rels/.rels" : sPart.substr(0, nSlash) + L"/_rels" + sPart.substr(nSlash) + L".rels";
	}
	// The name of the part that a relationship leads to. Empty if it leaves the package
	inline std::wstring Resolve(const std::wstring& sFrom, const std::wstring& sTarget)
	{
		if (sTarget.empty() || std::wstring::npos != sTarget.find_first_of(L"\\:%?#"))
			return L"";

		std::vector<std::wstring> arNames;
		const size_t nSlash = sFrom.rfind(L'/');
		std::wstring sFull = (L'/' == sTarget[0] || std::wstring::npos == nSlash ? L"" : sFrom.substr(0, nSlash)) + L"/" + sTarget + L"/";
		for (size_t nPos = 0, nEnd; std::wstring::npos != (nEnd = sFull.find(L'/', nPos)); nPos = nEnd + 1)
		{
			const std::wstring sName = sFull.substr(nPos, nEnd - nPos);
			if (sName.empty() || L"." == sName)
				continue;
			if (L".." != sName)
				arNames.push_back(sName);
			else if (arNames.empty())
				return L"";
			else
				arNames.pop_back();
		}
		std::wstring sRes;
		for (const std::wstring& sName : arNames)
			sRes += L"/" + sName;
		return sRes;
	}

	typedef std::map<std::wstring, std::wstring> CAttributes;
	// The elements below the root: name and attributes
	inline std::vector<std::pair<std::wstring, CAttributes>> ReadElements(const std::wstring& sFile)
	{
		std::vector<std::pair<std::wstring, CAttributes>> arRes;
		XmlUtils::CXmlLiteReader oReader;
		if (!NSFile::CFileBinary::Exists(sFile) || !oReader.FromFile(sFile) || !oReader.ReadNextNode() || oReader.IsEmptyNode())
			return arRes;

		const int nDepth = oReader.GetDepth();
		while (oReader.ReadNextSiblingNode(nDepth))
		{
			CAttributes oAttributes;
			for (bool bNext = oReader.MoveToFirstAttribute(); bNext; bNext = oReader.MoveToNextAttribute())
				oAttributes[oReader.GetName()] = oReader.GetText();
			oReader.MoveToElement();
			arRes.emplace_back(XmlUtils::GetNameNoNS(oReader.GetName()), oAttributes);
		}
		return arRes;
	}
	inline std::vector<CRelation> ReadRelations(const std::wstring& sDirectory, const std::wstring& sPart)
	{
		std::vector<CRelation> arRes;
		for (auto& oElement : ReadElements(GetPath(sDirectory, GetRelationsName(sPart))))
		{
			CRelation oRelation;
			oRelation.sId       = oElement.second[L"Id"];
			oRelation.sType     = oElement.second[L"Type"];
			oRelation.sTarget   = oElement.second[L"Target"];
			oRelation.bExternal = L"External" == oElement.second[L"TargetMode"];
			arRes.push_back(oRelation);
		}
		return arRes;
	}
	inline std::wstring FindMainPart(const std::wstring& sDirectory)
	{
		for (const CRelation& oRelation : ReadRelations(sDirectory, c_sPackage))
		{
			if (c_sMainRelation == oRelation.sType && !oRelation.bExternal)
				return Resolve(c_sPackage, oRelation.sTarget);
		}
		return L"";
	}
	class CContentTypes
	{
	public:
		CContentTypes(const std::wstring& sDirectory)
		{
			for (auto& oElement : ReadElements(GetPath(sDirectory, L"/[Content_Types].xml")))
			{
				if (L"Override" == oElement.first)
					m_mapParts[XmlUtils::GetLower(oElement.second[L"PartName"])] = oElement.second[L"ContentType"];
				else if (L"Default" == oElement.first)
					m_mapExtensions[XmlUtils::GetLower(oElement.second[L"Extension"])] = oElement.second[L"ContentType"];
			}
		}
		std::wstring Get(const std::wstring& sPart) const
		{
			const std::wstring sLower = XmlUtils::GetLower(sPart);
			const auto oPart = m_mapParts.find(sLower);
			if (m_mapParts.end() != oPart)
				return oPart->second;
			const auto oExtension = m_mapExtensions.find(sLower.substr(sLower.rfind(L'.') + 1));
			return m_mapExtensions.end() != oExtension ? oExtension->second : L"";
		}
	private:
		std::map<std::wstring, std::wstring> m_mapParts, m_mapExtensions;
	};

	// False if something is missing or not known: a part without all it refers to can make the file unreadable
	inline bool AddPart(const std::wstring& sDirectory, const CContentTypes& oTypes, const std::wstring& sPart, CGroup& oGroup)
	{
		for (const CPart& oPart : oGroup.arParts)
		{
			if (sPart == oPart.sName)
				return true;
		}
		const std::wstring sType = oTypes.Get(sPart);
		if (sPart.empty() || sType.empty() || oGroup.arParts.size() >= 1000 || !NSFile::CFileBinary::Exists(GetPath(sDirectory, sPart)))
			return false;
		oGroup.arParts.push_back({sPart, sType});

		for (const CRelation& oRelation : ReadRelations(sDirectory, sPart))
		{
			CLink oLink = {sPart, oRelation};
			oLink.oRelation.sTarget = Resolve(sPart, oRelation.sTarget);
			if (oRelation.bExternal || !IsKeptRelation(sPart, oRelation.sType) || !AddPart(sDirectory, oTypes, oLink.oRelation.sTarget, oGroup))
				return false;
			oGroup.arLinks.push_back(oLink);
		}
		return true;
	}

	inline std::wstring Attribute(const std::wstring& sName, const std::wstring& sValue)
	{
		return L" " + sName + L"=\"" + XmlUtils::EncodeXmlString(sValue) + L"\"";
	}

	// sDirectory: the unpacked document, sBin: the file for the editor, arDamaged: names of parts that are not complete
	inline void Store(const std::wstring& sDirectory, const std::wstring& sBin, const std::vector<std::wstring>& arDamaged = {})
	{
		const CContentTypes oTypes(sDirectory);
		const std::wstring sMain = FindMainPart(sDirectory);
		std::vector<CGroup> arGroups;
		for (const std::wstring& sFrom : {std::wstring(c_sPackage), std::wstring(c_sMain)})
		{
			const std::wstring sSource = c_sMain == sFrom ? sMain : sFrom;
			if (c_sMain == sFrom && sMain.empty())
				continue;
			for (const CRelation& oRelation : ReadRelations(sDirectory, sSource))
			{
				if (oRelation.bExternal || !IsKeptRelation(sFrom, oRelation.sType))
					continue;
				if (c_sPrinterSettings == oRelation.sType && 0 != sSource.find(L"/ppt/"))
					continue;
				CGroup oGroup;
				CLink oLink = {sFrom, oRelation};
				oLink.oRelation.sTarget = Resolve(sSource, oRelation.sTarget);
				if (!AddPart(sDirectory, oTypes, oLink.oRelation.sTarget, oGroup))
					continue;
				if (std::any_of(oGroup.arParts.begin(), oGroup.arParts.end(), [&](const CPart& oPart) { return arDamaged.end() != std::find(arDamaged.begin(), arDamaged.end(), GetPath(L"", oPart.sName).substr(1)); }))
					continue;
				oGroup.arLinks.push_back(oLink);
				arGroups.push_back(oGroup);
			}
		}
		if (arGroups.empty())
			return;

		const std::wstring sSeparator = FILE_SEPARATOR_STR;
		const std::wstring sMedia     = NSDirectory::GetFolderPath(sBin) + sSeparator + L"media";
		const std::wstring sTemp      = NSDirectory::CreateDirectoryWithUniqueName(NSDirectory::GetFolderPath(sBin));
		if (sTemp.empty())
			return;

		bool bRes = true;
		int nFile = 0;
		std::wstring sXml = L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><package>";
		for (size_t i = 0; i < arGroups.size(); ++i)
		{
			const std::wstring sGroup = Attribute(L"group", std::to_wstring(i));
			for (const CPart& oPart : arGroups[i].arParts)
			{
				const std::wstring sFile = std::to_wstring(nFile++);
				bRes = bRes && NSFile::CFileBinary::Copy(GetPath(sDirectory, oPart.sName), sTemp + sSeparator + sFile);
				sXml += L"<part" + sGroup + Attribute(L"name", oPart.sName) + Attribute(L"type", oPart.sType) + Attribute(L"file", sFile) + L"/>";
			}
			for (const CLink& oLink : arGroups[i].arLinks)
				sXml += L"<link" + sGroup + Attribute(L"from", oLink.sFrom) + Attribute(L"id", oLink.oRelation.sId)
					+ Attribute(L"type", oLink.oRelation.sType) + Attribute(L"target", oLink.oRelation.sTarget) + L"/>";
		}
		sXml += L"</package>";
		bRes = bRes && NSFile::CFileBinary::SaveToFile(sTemp + sSeparator + c_sManifest, sXml);
		if (bRes)
		{
			NSDirectory::CreateDirectories(sMedia);
			COfficeUtils oUtils(NULL);
			oUtils.CompressFileOrDirectory(sTemp, sMedia + sSeparator + c_sArchive);
		}
		NSDirectory::DeleteDirectory(sTemp);
	}

	// Before the end tag of the root. False if there is no such file
	inline bool Append(const std::wstring& sFile, const std::wstring& sRoot, const std::wstring& sXml)
	{
		std::wstring sText;
		if (!NSFile::CFileBinary::ReadAllTextUtf8(sFile, sText))
			return false;
		const size_t nPos = sText.rfind(L"</" + sRoot + L">");
		if (std::wstring::npos == nPos)
			return false;
		sText.insert(nPos, sXml);
		return NSFile::CFileBinary::SaveToFile(sFile, sText);
	}
	inline bool AddRelation(const std::wstring& sDirectory, const std::wstring& sPart, CRelation oRelation, bool bNewId)
	{
		const std::wstring sFile = GetPath(sDirectory, GetRelationsName(sPart));
		if (bNewId)
		{
			std::set<std::wstring> arIds;
			for (const CRelation& oOther : ReadRelations(sDirectory, sPart))
				arIds.insert(oOther.sId);
			int nId = 1;
			while (arIds.count(L"rIdKept" + std::to_wstring(nId)))
				++nId;
			oRelation.sId = L"rIdKept" + std::to_wstring(nId);
		}
		else if (!NSFile::CFileBinary::Exists(sFile))
		{
			NSDirectory::CreateDirectories(NSDirectory::GetFolderPath(sFile));
			NSFile::CFileBinary::SaveToFile(sFile, L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
				L"<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\"></Relationships>");
		}
		return Append(sFile, L"Relationships", L"<Relationship" + Attribute(L"Id", oRelation.sId) + Attribute(L"Type", oRelation.sType)
			+ Attribute(L"Target", oRelation.sTarget) + L"/>");
	}
	// False if the document doesn't have such a part
	inline bool ReplacePart(const std::wstring& sTemp, const std::wstring& sDirectory, const std::wstring& sMain, const CGroup& oGroup, const std::vector<std::wstring>& arFiles)
	{
		if (1 != oGroup.arParts.size() || 1 != oGroup.arLinks.size() || c_sMain != oGroup.arLinks[0].sFrom || c_sWebSettings != oGroup.arLinks[0].oRelation.sType
			|| arFiles[0].empty() || std::wstring::npos != arFiles[0].find_first_not_of(L"0123456789"))
			return false;
		for (const CRelation& oRelation : ReadRelations(sDirectory, sMain))
		{
			const std::wstring sPart = oRelation.bExternal || c_sWebSettings != oRelation.sType ? L"" : Resolve(sMain, oRelation.sTarget);
			if (!sPart.empty())
				return NSFile::CFileBinary::Exists(sTemp + FILE_SEPARATOR_STR + arFiles[0])
					&& NSFile::CFileBinary::Copy(sTemp + FILE_SEPARATOR_STR + arFiles[0], GetPath(sDirectory, sPart));
		}
		return false;
	}
	inline void RestoreGroup(const std::wstring& sTemp, const std::wstring& sDirectory, const std::wstring& sMain, const CGroup& oGroup, const std::vector<std::wstring>& arFiles)
	{
		if (ReplacePart(sTemp, sDirectory, sMain, oGroup, arFiles))
			return;
		for (size_t i = 0; i < oGroup.arParts.size(); ++i)
		{
			const std::wstring& sName = oGroup.arParts[i].sName;
			if (sName != Resolve(c_sPackage, sName) || arFiles[i].empty() || std::wstring::npos != arFiles[i].find_first_not_of(L"0123456789")
				|| !NSFile::CFileBinary::Exists(sTemp + FILE_SEPARATOR_STR + arFiles[i]) || NSFile::CFileBinary::Exists(GetPath(sDirectory, sName)))
				return;
		}
		std::wstring sTypes;
		for (size_t i = 0; i < oGroup.arParts.size(); ++i)
		{
			const std::wstring sPath = GetPath(sDirectory, oGroup.arParts[i].sName);
			NSDirectory::CreateDirectories(NSDirectory::GetFolderPath(sPath));
			if (!NSFile::CFileBinary::Copy(sTemp + FILE_SEPARATOR_STR + arFiles[i], sPath))
				return;
			sTypes += L"<Override" + Attribute(L"PartName", oGroup.arParts[i].sName) + Attribute(L"ContentType", oGroup.arParts[i].sType) + L"/>";
		}
		if (!Append(GetPath(sDirectory, L"/[Content_Types].xml"), L"Types", sTypes))
			return;
		for (const CLink& oLink : oGroup.arLinks)
		{
			const bool bPart = c_sPackage != oLink.sFrom && c_sMain != oLink.sFrom;
			AddRelation(sDirectory, c_sMain == oLink.sFrom ? sMain : oLink.sFrom, oLink.oRelation, !bPart);
		}
	}
	// sBin: the file from the editor, sDirectory: the document before it is packed
	inline void Restore(const std::wstring& sBin, const std::wstring& sDirectory)
	{
		const std::wstring sSeparator = FILE_SEPARATOR_STR;
		const std::wstring sArchive   = NSDirectory::GetFolderPath(sBin) + sSeparator + L"media" + sSeparator + c_sArchive;
		if (!NSFile::CFileBinary::Exists(sArchive))
			return;
		const std::wstring sMain = FindMainPart(sDirectory);
		const std::wstring sTemp = sMain.empty() ? L"" : NSDirectory::CreateDirectoryWithUniqueName(NSDirectory::GetFolderPath(sBin));
		if (sTemp.empty())
			return;

		COfficeUtils oUtils(NULL);
		if (S_OK == oUtils.ExtractToDirectory(sArchive, sTemp, NULL, 0))
		{
			std::map<std::wstring, std::pair<CGroup, std::vector<std::wstring>>> mapGroups;
			for (auto& oElement : ReadElements(sTemp + sSeparator + c_sManifest))
			{
				CAttributes& oAttributes = oElement.second;
				auto& oGroup = mapGroups[oAttributes[L"group"]];
				if (L"part" == oElement.first)
				{
					oGroup.first.arParts.push_back({oAttributes[L"name"], oAttributes[L"type"]});
					oGroup.second.push_back(oAttributes[L"file"]);
				}
				else if (IsKeptRelation(oAttributes[L"from"], oAttributes[L"type"]))
				{
					CRelation oRelation;
					oRelation.sId     = oAttributes[L"id"];
					oRelation.sType   = oAttributes[L"type"];
					oRelation.sTarget = oAttributes[L"target"];
					oGroup.first.arLinks.push_back({oAttributes[L"from"], oRelation});
				}
			}
			for (const auto& oGroup : mapGroups)
				RestoreGroup(sTemp, sDirectory, sMain, oGroup.second.first, oGroup.second.second);
		}
		NSDirectory::DeleteDirectory(sTemp);
	}
}
