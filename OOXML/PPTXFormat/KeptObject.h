/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <cstdlib>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../../DesktopEditor/common/Directory.h"
#include "../../DesktopEditor/common/File.h"
#include "../../DesktopEditor/xml/include/xmlutils.h"
#include "../Binary/Presentation/BinaryFileReaderWriter.h"
#include "../Common/ReadPart.h"
#include "../DocxFormat/ContentTypes.h"
#include "../DocxFormat/Rels.h"
#include "../DocxFormat/IFileContainer.h"
#include "KeptParts.h"
#include "Logic/CNvPr.h"
#include "Logic/Xfrm.h"

namespace PPTX
{
	// Ink, 3D models and add-ins on a slide, on a sheet or in a text. The editor shows the picture that the file has for programs that don't
	// know these objects. The object stays with that picture and is written again next to it. Its files wait in the media
	// folder, like embedded fonts: in the XML that goes through the editor their names replace the relationships.
	class CKeptObject
	{
	public:
		// For readers that go forward only. sRequires: of mc:Choice
		static bool IsKept(const std::wstring& sRequires)
		{
			std::wistringstream oStream(sRequires);
			for (std::wstring sPrefix; oStream >> sPrefix;)
			{
				if (L"wpi" == sPrefix || L"xdr14" == sPrefix || L"am3d" == sPrefix || L"aink" == sPrefix || L"we" == sPrefix)
					return true;
			}
			return false;
		}
		// oAlternate: mc:AlternateContent
		void Read(XmlUtils::CXmlNode& oAlternate)
		{
			XmlUtils::CXmlNode oChoice = oAlternate.ReadNodeNoNS(L"Choice");
			if (!oChoice.IsValid())
				return;

			ReadChoice(oChoice.GetXml());
		}
		void ReadChoice(const std::wstring& sXml)
		{
			for (const wchar_t* sElement : {L":model3d ", L":contentPart ", L":webextensionref "})
			{
				if (std::wstring::npos != sXml.find(sElement))
				{
					m_sXml = Declare(sXml);
					return;
				}
			}
		}
		void toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter, const nullable<Logic::Xfrm>& oXfrm, const OOX::IFileContainer* pContainer) const
		{
			if (m_sXml.empty() || !pContainer || pContainer->m_sReadPath.empty())
				return;

			const std::wstring sXml = Store(m_sXml, pContainer->m_sReadPath, pWriter->m_pCommon->m_pMediaManager->m_strDstMedia);
			if (sXml.empty())
				return;

			std::wstring sPosition;
			for (int nValue : GetPosition(oXfrm))
				sPosition += std::to_wstring(nValue) + L" ";

			pWriter->StartRecord(CKeptParts::c_nRecord);
			pWriter->WriteString(sXml);
			pWriter->WriteString(sPosition);
			pWriter->EndRecord();
		}
		// After the type of the record
		void fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader)
		{
			const LONG nEnd = pReader->GetPos() + pReader->GetRecordSize() + 4;
			const std::wstring sXml = pReader->GetString2();
			std::wistringstream oPosition(pReader->GetString2());
			for (int nValue; oPosition >> nValue;)
				m_arPosition.push_back(nValue);
			pReader->Seek(nEnd);

			if (pReader->m_pRels && pReader->m_pRels->m_pManager && pReader->m_pRels->m_pManager->m_pContentTypes)
				m_sXml = ReplaceIds(sXml, [&](const std::wstring& sName) { return Restore(sName, pReader); });
		}
		// The object for programs that know it. Empty if there is none. Moved and named like the picture
		std::wstring GetChoice(const Logic::CNvPr& oProperties, const nullable<Logic::Xfrm>& oXfrm) const
		{
			std::wstring sXml = GetMovedXml(oXfrm);
			const size_t nProperties = FindElement(sXml, L"cNvPr");
			if (std::wstring::npos == nProperties)
				return L"";

			SetAttribute(sXml, nProperties, L"id", std::to_wstring(oProperties.id));
			SetAttribute(sXml, nProperties, L"name", XmlUtils::EncodeXmlString(oProperties.name));
			if (oProperties.descr.IsInit())
				SetAttribute(sXml, nProperties, L"descr", XmlUtils::EncodeXmlString(oProperties.descr.get()));
			return sXml;
		}
		// In a text the position is around the object, in w:drawing: sStart and sEnd
		std::wstring GetChoice(const nullable<Logic::Xfrm>& oXfrm, const std::wstring& sStart, const std::wstring& sEnd) const
		{
			const std::wstring sXml = GetMovedXml(oXfrm), sEndTag = L"</a:graphic>";
			const size_t nChoice  = sXml.find(L'>');
			const size_t nGraphic = sXml.find(L"<a:graphic ");
			const size_t nEnd     = sXml.find(sEndTag);
			if (std::wstring::npos == nGraphic || std::wstring::npos == nEnd || nEnd < nGraphic || nGraphic < nChoice || nEnd != sXml.rfind(sEndTag))
				return L"";
			return sXml.substr(0, nChoice + 1) + sStart + sXml.substr(nGraphic, nEnd + sEndTag.length() - nGraphic) + sEnd + L"</mc:Choice>";
		}

		// Xml that is saved again as it is, with the names of its files. Empty if it can't be kept
		static std::wstring StoreXml(const std::wstring& sSource, const OOX::IFileContainer* pContainer, NSBinPptxRW::CBinaryFileWriter* pWriter)
		{
			std::wstring sXml = Declare(sSource);
			const size_t nPos = sXml.find_first_of(L" >");
			if (0 == sXml.find(L"<mc:") && std::wstring::npos == sXml.substr(0, sXml.find(L'>')).find(L"xmlns:mc="))
				sXml.insert(nPos, L" xmlns:mc=\"http://schemas.openxmlformats.org/markup-compatibility/2006\"");
			if (std::wstring::npos == sXml.find(L" r:"))
				return sXml;
			if (!pContainer || pContainer->m_sReadPath.empty() || !pWriter->m_pCommon || !pWriter->m_pCommon->m_pMediaManager)
				return L"";
			return Store(sXml, pContainer->m_sReadPath, pWriter->m_pCommon->m_pMediaManager->m_strDstMedia);
		}
		static std::wstring RestoreXml(const std::wstring& sXml, NSBinPptxRW::CBinaryFileReader* pReader)
		{
			if (std::wstring::npos == sXml.find(L" r:"))
				return sXml;
			if (!pReader->m_pRels || !pReader->m_pRels->m_pManager || !pReader->m_pRels->m_pManager->m_pContentTypes)
				return L"";
			return ReplaceIds(sXml, [&](const std::wstring& sName) { return Restore(sName, pReader); });
		}
		// Of a transition: p:sndAc
		static std::wstring GetSound(const std::wstring& sTransition)
		{
			const std::wstring sEndTag = L"</p:sndAc>";
			const size_t nStart = sTransition.find(L"<p:sndAc");
			const size_t nEnd = sTransition.find(sEndTag);
			return std::wstring::npos == nEnd || nEnd < nStart ? L"" : sTransition.substr(nStart, nEnd + sEndTag.length() - nStart);
		}

		static std::wstring RemoveSounds(std::wstring sTransition)
		{
			for (std::wstring sSound = GetSound(sTransition); !sSound.empty(); sSound = GetSound(sTransition))
				sTransition.erase(sTransition.find(sSound), sSound.length());
			return sTransition;
		}

	private:
		std::wstring m_sXml; // mc:Choice
		std::vector<int> m_arPosition; // of the picture in the opened file

		struct CKind
		{
			const wchar_t* sName;     // start of the name in the media folder
			const wchar_t* sRelation;
			const wchar_t* sFolder;   // in the saved file, below ppt, word or xl
			const wchar_t* sType;     // content type. Empty if the extension tells it
		};
		// Only what is known to be data
		static const std::vector<CKind>& GetKinds()
		{
			static const std::vector<CKind> arKinds =
			{
				{L"keptmodel", L"http://schemas.microsoft.com/office/2017/06/relationships/model3d", L"media", L"model/gltf.binary"},
				{L"keptink", L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/customXml", L"ink", L"application/inkml+xml"},
				{L"keptaddin", L"http://schemas.microsoft.com/office/2011/relationships/webextension", L"webextensions", L"application/vnd.ms-office.webextension+xml"},
				{L"keptimage", L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/image", L"media", L""},
				{L"kepttrack", L"http://schemas.microsoft.com/office/2017/04/relationships/track", L"media", L"text/vtt"},
				{L"keptaudio", L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/audio", L"media", L""},
				{L"keptphoto", L"http://schemas.microsoft.com/office/2007/relationships/hdphoto", L"media", L"image/vnd.ms-photo"},
				{L"keptcontrol", L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/control", L"activeX", L"application/vnd.ms-office.activeX+xml"},
				{L"keptcontroldata", L"http://schemas.microsoft.com/office/2006/relationships/activeXControlBinary", L"activeX", L"application/vnd.ms-office.activeX"}
			};
			return arKinds;
		}

		// Prefixes are often declared at the root of the part
		static std::wstring Declare(std::wstring sXml)
		{
			static const std::map<std::wstring, std::wstring> mapKnown =
			{
				{L"a", L"http://schemas.openxmlformats.org/drawingml/2006/main"},
				{L"xdr", L"http://schemas.openxmlformats.org/drawingml/2006/spreadsheetDrawing"},
				{L"xdr14", L"http://schemas.microsoft.com/office/excel/2010/spreadsheetDrawing"},
				{L"w", L"http://schemas.openxmlformats.org/wordprocessingml/2006/main"},
				{L"w14", L"http://schemas.microsoft.com/office/word/2010/wordml"},
				{L"wp", L"http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing"},
				{L"wp14", L"http://schemas.microsoft.com/office/word/2010/wordprocessingDrawing"},
				{L"wpi", L"http://schemas.microsoft.com/office/word/2010/wordprocessingInk"},
				{L"a14", L"http://schemas.microsoft.com/office/drawing/2010/main"},
				{L"a15", L"http://schemas.microsoft.com/office/drawing/2012/main"},
				{L"a16", L"http://schemas.microsoft.com/office/drawing/2014/main"},
				{L"am3d", L"http://schemas.microsoft.com/office/drawing/2017/model3d"},
				{L"aink", L"http://schemas.microsoft.com/office/drawing/2016/ink"},
				{L"p14", L"http://schemas.microsoft.com/office/powerpoint/2010/main"},
				{L"p15", L"http://schemas.microsoft.com/office/powerpoint/2012/main"},
				{L"p173", L"http://schemas.microsoft.com/office/powerpoint/2017/3/main"},
				{L"p159", L"http://schemas.microsoft.com/office/powerpoint/2015/09/main"},
				{L"we", L"http://schemas.microsoft.com/office/webextensions/webextension/2010/11"},
				{L"wetp", L"http://schemas.microsoft.com/office/webextensions/taskpanes/2010/11"}
			};
			std::wstring sDeclarations;
			for (const std::wstring& sPrefix : GetPrefixes(sXml))
			{
				// These are declared in every part, mc with the new element
				if (L"p" == sPrefix || L"r" == sPrefix || L"mc" == sPrefix || L"xml" == sPrefix || std::wstring::npos != sXml.find(L"xmlns:" + sPrefix + L"=\""))
					continue;
				const auto oKnown = mapKnown.find(sPrefix);
				if (mapKnown.end() == oKnown)
					return L"";
				sDeclarations += L" xmlns:" + sPrefix + L"=\"" + oKnown->second + L"\"";
			}
			const size_t nPos = sXml.find_first_of(L" >");
			return std::wstring::npos == nPos ? L"" : sXml.insert(nPos, sDeclarations);
		}
		// Of elements, attributes and the attribute Requires
		static std::vector<std::wstring> GetPrefixes(const std::wstring& sXml)
		{
			std::map<std::wstring, bool> mapPrefixes;
			for (size_t nStart = sXml.find(L'<'); std::wstring::npos != nStart; nStart = sXml.find(L'<', nStart + 1))
			{
				const std::wstring sTag = sXml.substr(nStart + 1, sXml.find(L'>', nStart) - nStart - 1);
				bool bValue = false;
				std::wstring sName;
				for (wchar_t c : sTag)
				{
					if (L'"' == c)
						bValue = !bValue;
					if (bValue || L'"' == c || L'/' == c || L' ' == c || L'=' == c)
						sName.clear();
					else if (L':' != c)
						sName += c;
					else if (L"xmlns" != sName)
						mapPrefixes[sName] = true;
				}
			}
			const std::wstring sRequires = L" Requires=\"";
			const size_t nRequires = sXml.find(sRequires);
			if (std::wstring::npos != nRequires)
			{
				const size_t nValue = nRequires + sRequires.length();
				std::wistringstream oStream(sXml.substr(nValue, sXml.find(L'"', nValue) - nValue));
				for (std::wstring sPrefix; oStream >> sPrefix;)
					mapPrefixes[sPrefix] = true;
			}
			std::vector<std::wstring> arRes;
			for (const auto& oPrefix : mapPrefixes)
				arRes.push_back(oPrefix.first);
			return arRes;
		}

		// All attributes with the prefix r. Empty if one of them gets no new value
		static std::wstring ReplaceIds(std::wstring sXml, const std::function<std::wstring(const std::wstring&)>& getId)
		{
			for (size_t nPos = sXml.find(L" r:"); std::wstring::npos != nPos; nPos = sXml.find(L" r:", nPos + 1))
			{
				const size_t nStart = sXml.find(L"=\"", nPos);
				const size_t nEnd   = std::wstring::npos == nStart ? nStart : sXml.find(L'"', nStart + 2);
				if (std::wstring::npos == nEnd)
					return L"";
				if (nEnd == nStart + 2)
					continue; // points to nothing
				const std::wstring sId = getId(sXml.substr(nStart + 2, nEnd - nStart - 2));
				if (sId.empty())
					return L"";
				sXml.replace(nStart + 2, nEnd - nStart - 2, sId);
			}
			return sXml;
		}
		static std::wstring Store(const std::wstring& sXml, const std::wstring& sPart, const std::wstring& sMedia)
		{
			OOX::CRels oRels((OOX::CPath(sPart)));
			std::map<std::wstring, std::wstring> mapNames;
			return ReplaceIds(sXml, [&](const std::wstring& sId) -> std::wstring
			{
				if (mapNames.count(sId))
					return mapNames[sId];
				OOX::Rels::CRelationShip* pRelation = nullptr;
				oRels.GetRel(OOX::RId(sId), &pRelation);
				if (!pRelation)
					return L"";
				if (pRelation->IsExternal())
					return mapNames[sId] = StoreLink(pRelation->Type(), pRelation->Target().GetPath());
				for (const CKind& oKind : GetKinds())
				{
					if (oKind.sRelation == pRelation->Type())
						return mapNames[sId] = StoreFile(oKind, (OOX::CPath(sPart).GetDirectory() / pRelation->Target()).GetPath(), sPart, sMedia);
				}
				return L"";
			});
		}
		// A sound or picture outside the file: only its address is kept
		static const wchar_t* GetLinkStart()
		{
			return L"keptlink:";
		}
		static std::wstring GetLinkRelation(const std::wstring& sKind)
		{
			if (L"track" == sKind)
				return L"http://schemas.microsoft.com/office/2017/04/relationships/track";
			return L"audio" == sKind || L"image" == sKind ? L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/" + sKind : L"";
		}
		static std::wstring StoreLink(const std::wstring& sRelation, const std::wstring& sTarget)
		{
			const std::wstring sKind = sRelation.substr(sRelation.rfind(L'/') + 1);
			if (sTarget.empty() || GetLinkRelation(sKind) != sRelation)
				return L"";
			return GetLinkStart() + sKind + L":" + XmlUtils::EncodeXmlString(sTarget);
		}
		// sLink is still encoded. It comes back from the editor, so it can be anything
		static std::wstring RestoreLink(const std::wstring& sLink, NSBinPptxRW::CBinaryFileReader* pReader)
		{
			const size_t nKind   = std::wstring(GetLinkStart()).length();
			const size_t nTarget = sLink.find(L':', nKind);
			if (std::wstring::npos == nTarget || nTarget + 1 == sLink.length() || std::wstring::npos != sLink.find_first_of(L"<>\""))
				return L"";
			const std::wstring sRelation = GetLinkRelation(sLink.substr(nKind, nTarget - nKind));
			if (sRelation.empty())
				return L"";
			return L"rId" + std::to_wstring(pReader->m_pRels->WriteRels(sRelation, sLink.substr(nTarget + 1), L"External"));
		}
		static std::wstring StoreFile(const CKind& oKind, const std::wstring& sSource, const std::wstring& sPart, const std::wstring& sMedia)
		{
			const std::wstring sExtension = XmlUtils::GetLower(NSFile::GetFileExtention(sSource));
			std::wstring sName;
			int nIndex = 0;
			do
			{
				sName = oKind.sName + std::to_wstring(++nIndex) + L"." + sExtension;
			}
			while (NSFile::CFileBinary::Exists(sMedia + FILE_SEPARATOR_STR + sName));

			if (!FindKind(sName) || !OOX::IsInPackage(sSource, sPart) || !NSFile::CFileBinary::Exists(sSource) || !NSFile::CFileBinary::Copy(sSource, sMedia + FILE_SEPARATOR_STR + sName))
				return L"";
			if (std::wstring(L"keptaddin") == oKind.sName && !RemoveSnapshot(sMedia + FILE_SEPARATOR_STR + sName))
				return L"";
			if (std::wstring(L"keptcontrol") == oKind.sName && !StoreFilesOf(sSource, sMedia + FILE_SEPARATOR_STR + sName, sMedia))
				return L"";
			return sName;
		}
		// A control has its data in parts of its own. sCopy gets their names instead of ids
		static bool StoreFilesOf(const std::wstring& sSource, const std::wstring& sCopy, const std::wstring& sMedia)
		{
			std::wstring sXml;
			if (!NSFile::CFileBinary::ReadAllTextUtf8(sSource, sXml))
				return false;
			sXml = Store(sXml, sSource, sMedia);
			return !sXml.empty() && NSFile::CFileBinary::SaveToFile(sCopy, sXml);
		}
		static bool RestoreFilesOf(const std::wstring& sSource, const std::wstring& sFolder, const std::wstring& sName, NSBinPptxRW::CBinaryFileReader* pReader)
		{
			std::wstring sXml, sRels;
			if (!NSFile::CFileBinary::ReadAllTextUtf8(sSource, sXml))
				return false;
			int nId = 0;
			sXml = ReplaceIds(sXml, [&](const std::wstring& sFile) -> std::wstring
			{
				const CKind* pKind = FindKind(sFile);
				// A control in a control would never end
				if (!pKind || std::wstring(L"keptcontrol") == pKind->sName || !CopyFile(*pKind, sFile, pReader))
					return L"";
				const std::wstring sId = L"rId" + std::to_wstring(++nId);
				sRels += L"<Relationship Id=\"" + sId + L"\" Type=\"" + pKind->sRelation + L"\" Target=\"../" + pKind->sFolder + L"/" + sFile + L"\"/>";
				return sId;
			});
			if (sXml.empty() || !NSFile::CFileBinary::SaveToFile(sFolder + FILE_SEPARATOR_STR + sName, sXml))
				return false;
			if (sRels.empty())
				return true;
			const std::wstring sRelsFolder = sFolder + FILE_SEPARATOR_STR + L"_rels";
			NSDirectory::CreateDirectory(sRelsFolder);
			return NSFile::CFileBinary::SaveToFile(sRelsFolder + FILE_SEPARATOR_STR + sName + L".rels",
				L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
				+ sRels + L"</Relationships>");
		}
		// The preview of an add-in is in another part. It makes a new one when it is shown
		static bool RemoveSnapshot(const std::wstring& sFile)
		{
			std::wstring sXml;
			if (!NSFile::CFileBinary::ReadAllTextUtf8(sFile, sXml))
				return false;
			const size_t nStart = sXml.find(L"<we:snapshot");
			if (std::wstring::npos != nStart)
			{
				const std::wstring sEndTag = L"</we:snapshot>";
				const size_t nTagEnd = sXml.find(L'>', nStart);
				if (std::wstring::npos == nTagEnd)
					return false;
				const size_t nEnd = L'/' == sXml[nTagEnd - 1] ? nTagEnd + 1 : sXml.find(sEndTag, nTagEnd) + sEndTag.length();
				if (nEnd <= nTagEnd)
					return false;
				sXml.erase(nStart, nEnd - nStart);
			}
			return std::wstring::npos == sXml.find(L" r:") && NSFile::CFileBinary::SaveToFile(sFile, sXml);
		}
		// The name comes back from the editor, so it can be anything
		static const CKind* FindKind(const std::wstring& sName)
		{
			for (const CKind& oKind : GetKinds())
			{
				const std::wstring sStart = oKind.sName;
				const size_t nDot = sName.find(L'.');
				if (std::wstring::npos == nDot || nDot <= sStart.length() || 0 != sName.compare(0, sStart.length(), sStart)
					|| std::wstring::npos != sName.substr(0, nDot).find_first_not_of(L"0123456789", sStart.length()))
					continue;
				const std::wstring sExtension = sName.substr(nDot + 1);
				if (!sExtension.empty() && std::wstring::npos == sExtension.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789"))
					return &oKind;
			}
			return nullptr;
		}
		static std::wstring Restore(const std::wstring& sName, NSBinPptxRW::CBinaryFileReader* pReader)
		{
			if (0 == sName.find(GetLinkStart()))
				return RestoreLink(sName, pReader);
			const CKind* pKind = FindKind(sName);
			if (!pKind || !CopyFile(*pKind, sName, pReader))
				return L"";
			const std::wstring sUp = XMLWRITER_DOC_TYPE_DOCX == pReader->m_nDocumentType ? L"" : L"../";
			return L"rId" + std::to_wstring(pReader->m_pRels->WriteRels(pKind->sRelation, sUp + pKind->sFolder + L"/" + sName, L""));
		}
		// From the media folder into the saved file
		static bool CopyFile(const CKind& oKind, const std::wstring& sName, NSBinPptxRW::CBinaryFileReader* pReader)
		{
			const std::wstring sSource = pReader->m_strFolder + FILE_SEPARATOR_STR + L"media" + FILE_SEPARATOR_STR + sName;
			if (!NSFile::CFileBinary::Exists(sSource))
				return false;

			NSBinPptxRW::CImageManager2* pManager = pReader->m_pRels->m_pManager;
			const bool bText = XMLWRITER_DOC_TYPE_DOCX == pReader->m_nDocumentType;
			const std::wstring sRoot = bText ? L"word" : XMLWRITER_DOC_TYPE_XLSX == pReader->m_nDocumentType ? L"xl" : L"ppt";
			const std::wstring sParts = NSDirectory::GetFolderPath(pManager->GetDstMedia());
			if (NSFile::GetFileName(sParts) != sRoot)
				return false;
			const std::wstring sFolder = sParts + FILE_SEPARATOR_STR + oKind.sFolder;
			// A copy of the picture has the same file
			if (!NSFile::CFileBinary::Exists(sFolder + FILE_SEPARATOR_STR + sName))
			{
				NSDirectory::CreateDirectory(sFolder);
				const bool bCopied = std::wstring(L"keptcontrol") == oKind.sName ? RestoreFilesOf(sSource, sFolder, sName, pReader)
					: NSFile::CFileBinary::Copy(sSource, sFolder + FILE_SEPARATOR_STR + sName);
				if (!bCopied)
					return false;
				if (std::wstring(oKind.sType).empty())
					pManager->m_pContentTypes->AddDefault(sName.substr(sName.find(L'.') + 1));
				else
					pManager->m_pContentTypes->Registration(oKind.sType, L"/" + sRoot + L"/" + oKind.sFolder, sName);
			}
			return true;
		}

		// The first element with this name, whatever its prefix is
		static size_t FindElement(const std::wstring& sXml, const std::wstring& sName)
		{
			for (size_t nPos = sXml.find(L":" + sName); std::wstring::npos != nPos; nPos = sXml.find(L":" + sName, nPos + 1))
			{
				const size_t nEnd = nPos + 1 + sName.length();
				const size_t nStart = sXml.rfind(L'<', nPos);
				if (std::wstring::npos != nStart && nEnd < sXml.length() && std::wstring::npos != std::wstring(L" />").find(sXml[nEnd])
					&& std::wstring::npos == sXml.substr(nStart + 1, nPos - nStart - 1).find_first_of(L"/ >"))
					return nStart;
			}
			return std::wstring::npos;
		}
		static void SetAttribute(std::wstring& sXml, size_t nElement, const std::wstring& sName, const std::wstring& sValue)
		{
			const std::wstring sAttribute = L" " + sName + L"=\"";
			const size_t nTagEnd = sXml.find(L'>', nElement);
			const size_t nPos    = sXml.find(sAttribute, nElement);
			if (nPos < nTagEnd)
			{
				const size_t nValue = nPos + sAttribute.length();
				sXml.replace(nValue, sXml.find(L'"', nValue) - nValue, sValue);
			}
			else
				sXml.insert(sXml.find_first_of(L" />", nElement + 1), sAttribute + sValue + L"\"");
		}

		std::wstring GetMovedXml(const nullable<Logic::Xfrm>& oXfrm) const
		{
			std::wstring sXml = m_sXml;
			const std::vector<int> arPosition = GetPosition(oXfrm);
			if (!sXml.empty() && !IsSamePosition(arPosition))
				SetPosition(sXml, arPosition);
			return sXml;
		}
		// Left, top, width, height, rotation, flips
		static std::vector<int> GetPosition(const nullable<Logic::Xfrm>& oXfrm)
		{
			if (!oXfrm.IsInit())
				return {};
			return {oXfrm->offX.get_value_or(0), oXfrm->offY.get_value_or(0), oXfrm->extX.get_value_or(0), oXfrm->extY.get_value_or(0),
					oXfrm->rot.get_value_or(0), oXfrm->flipH.get_value_or(false) ? 1 : 0, oXfrm->flipV.get_value_or(false) ? 1 : 0};
		}
		// The editor counts in millimetres, which changes the last digit
		bool IsSamePosition(const std::vector<int>& arPosition) const
		{
			if (arPosition.size() != m_arPosition.size())
				return arPosition.empty();
			for (size_t i = 0; i < arPosition.size(); ++i)
			{
				if (std::abs(arPosition[i] - m_arPosition[i]) > (i < 5 ? 10 : 0))
					return false;
			}
			return true;
		}
		static void SetPosition(std::wstring& sXml, const std::vector<int>& arPosition)
		{
			const size_t nStart = FindElement(sXml, L"xfrm");
			if (std::wstring::npos == nStart)
				return;

			const std::wstring sName   = sXml.substr(nStart + 1, sXml.find_first_of(L" />", nStart + 1) - nStart - 1);
			const std::wstring sEndTag = L"</" + sName + L">";
			const size_t nTagEnd = sXml.find(L'>', nStart);
			const size_t nEnd    = L'/' == sXml[nTagEnd - 1] ? nTagEnd + 1 : sXml.find(sEndTag, nTagEnd) + sEndTag.length();

			std::wstring sNew = L"<" + sName;
			if (0 != arPosition[4])
				sNew += L" rot=\"" + std::to_wstring(arPosition[4]) + L"\"";
			if (arPosition[5])
				sNew += L" flipH=\"1\"";
			if (arPosition[6])
				sNew += L" flipV=\"1\"";
			sNew += L"><a:off x=\"" + std::to_wstring(arPosition[0]) + L"\" y=\"" + std::to_wstring(arPosition[1]) + L"\"/><a:ext cx=\""
				+ std::to_wstring(arPosition[2]) + L"\" cy=\"" + std::to_wstring(arPosition[3]) + L"\"/>" + sEndTag;
			if (nEnd > nTagEnd)
				sXml.replace(nStart, nEnd - nStart, sNew);
		}
	};
} // namespace PPTX
