/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../../DesktopEditor/xml/include/xmlutils.h"
#include "../Base/Unit.h"
#include "../DocxFormat/External/HyperLink.h"
#include "../DocxFormat/Rels.h"
#include "../Binary/Presentation/BinaryFileReaderWriter.h"
#include "KeptParts.h"

namespace PPTX
{
	// What the editor doesn't know about a modern comment (namespace p188) or a reply to one. It gets the record with the
	// comment and gives it back unchanged, together with what it does know. The second half is what was sent to the editor,
	// so that only what was really changed there is written anew.
	class CKeptComment
	{
	public:
		static const BYTE c_nRecord = 200;

		bool bRead = false;

		std::wstring sAnchor;	// xml: what the comment belongs to
		std::wstring sBody;		// xml: the formatted text
		std::wstring sExtLst;	// xml: reactions, tasks, ...
		std::wstring sComplete;	// percentage
		std::wstring sX, sY;	// EMU, from the corner of what the comment belongs to

		std::wstring sSentText;
		std::wstring sSentDate;
		std::wstring sSentAuthor;
		std::wstring sSentSolved;
		std::wstring sSentX, sSentY;

		void toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter) const
		{
			if (!bRead)
				return;

			pWriter->StartRecord(c_nRecord);
			pWriter->WriteBYTE(NSBinPptxRW::g_nodeAttributeStart);
			const auto arFields = Fields(*this);
			for (size_t i = 0; i < arFields.size(); ++i)
				pWriter->WriteString1((int)i, *arFields[i]);
			pWriter->WriteBYTE(NSBinPptxRW::g_nodeAttributeEnd);
			pWriter->EndRecord();
		}
		// After the type of the record
		void fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader)
		{
			const LONG nEnd = pReader->GetPos() + pReader->GetRecordSize() + 4;
			const auto arFields = Fields(*this);

			pReader->Skip(1); // attribute start
			while (pReader->GetPos() < nEnd)
			{
				const BYTE nAttribute = pReader->GetUChar_TypeNode();
				if (nAttribute >= arFields.size())
					break;
				*arFields[nAttribute] = pReader->GetString2();
			}
			bRead = true;
			pReader->Seek(nEnd);
		}

	private:
		template<typename T>
		static auto Fields(T& o) -> std::vector<decltype(&o.sAnchor)>
		{
			return {&o.sAnchor, &o.sBody, &o.sExtLst, &o.sComplete, &o.sX, &o.sY,
				&o.sSentText, &o.sSentDate, &o.sSentAuthor, &o.sSentSolved, &o.sSentX, &o.sSentY};
		}
	};

	namespace ModernComments
	{
		// The editor's own unit for the position of a comment is 1/576 inch
		const double c_dEmuInUnit = 1587.5;

		inline long long ToNumber(const std::wstring& sNumber)
		{
			return std::wcstoll(sNumber.c_str(), nullptr, 10);
		}
		inline int ToUnits(const std::wstring& sEmu)
		{
			return (int)std::lround(ToNumber(sEmu) / c_dEmuInUnit);
		}

		inline std::wstring ToGuid(std::wstring sId)
		{
			for (wchar_t& c : sId)
			{
				if (c >= L'a' && c <= L'f')
					c -= L'a' - L'A';
			}
			if (36 == sId.length())
				sId = L"{" + sId + L"}";
			if (38 != sId.length() || L'{' != sId.front() || L'}' != sId.back())
				return L"";
			return 37 == sId.find_first_not_of(L"0123456789ABCDEF-", 1) ? sId : L"";
		}
		inline std::wstring NewGuid()
		{
			return L"{" + XmlUtils::GenerateGuid() + L"}";
		}

		// 2026-10-16T10:00:00.123 -> 2026-10-16T10:00:00Z. The dates of modern comments are in UTC
		inline std::wstring ToEditorDate(const std::wstring& sDate)
		{
			return sDate.length() < 19 ? sDate : sDate.substr(0, 19) + L"Z";
		}

		// Data of the editor in a comment: "teamlab_data:" and then type;length;value; for every value
		enum EData { User = 0, Name = 1, Solved = 2, Date = 3, Guid = 4 };

		inline size_t Utf16Length(const std::wstring& sText)
		{
			size_t nLength = sText.length();
			if (sizeof(wchar_t) > 2)
			{
				for (const wchar_t c : sText)
					nLength += (unsigned long)c > 0xFFFF ? 1 : 0;
			}
			return nLength;
		}
		inline std::wstring WriteData(const std::map<int, std::wstring>& mapData)
		{
			std::wstring sResult = L"teamlab_data:";
			for (const auto& oItem : mapData)
			{
				if (!oItem.second.empty())
					sResult += std::to_wstring(oItem.first) + L";" + std::to_wstring(Utf16Length(oItem.second)) + L";" + oItem.second + L";";
			}
			return sResult;
		}
		inline std::map<int, std::wstring> ReadData(const std::wstring& sData)
		{
			std::map<int, std::wstring> mapData;
			const std::wstring sPrefix = L"teamlab_data:";
			if (0 != sData.compare(0, sPrefix.length(), sPrefix))
				return mapData;

			size_t nPos = sPrefix.length();
			auto ReadNumber = [&](size_t& nValue)
			{
				const size_t nStart = nPos;
				for (nValue = 0; nPos < sData.length() && sData[nPos] >= L'0' && sData[nPos] <= L'9' && nPos - nStart < 9; ++nPos)
					nValue = nValue * 10 + (sData[nPos] - L'0');
				return nPos > nStart && nPos < sData.length() && L';' == sData[nPos++];
			};
			size_t nType = 0, nLength = 0;
			while (ReadNumber(nType) && ReadNumber(nLength))
			{
				std::wstring sValue;
				for (size_t nRead = 0; nRead < nLength && nPos < sData.length(); ++nPos)
				{
					sValue += sData[nPos];
					nRead += Utf16Length(sData.substr(nPos, 1));
				}
				mapData[(int)nType] = sValue;
				++nPos;
			}
			return mapData;
		}

		inline std::wstring TrimEnd(std::wstring sText)
		{
			while (!sText.empty() && (L'\n' == sText.back() || L'\r' == sText.back()))
				sText.pop_back();
			return sText;
		}

		inline std::wstring CreateBody(const std::wstring& sText)
		{
			std::wstring sXml = L"<p188:txBody><a:bodyPr/><a:lstStyle/>";
			for (size_t nStart = 0; nStart <= sText.length();)
			{
				const size_t nEnd = std::min(sText.find(L'\n', nStart), sText.length());
				std::wstring sLine = sText.substr(nStart, nEnd - nStart);
				if (!sLine.empty() && L'\r' == sLine.back())
					sLine.pop_back();
				sXml += sLine.empty() ? L"<a:p/>" : L"<a:p><a:r><a:rPr/><a:t>" + XmlUtils::EncodeXmlString(sLine) + L"</a:t></a:r></a:p>";
				nStart = nEnd + 1;
			}
			return sXml + L"</p188:txBody>";
		}
		inline std::wstring CreateSlideAnchor(const std::wstring& sCreationId, const std::wstring& sSlideId)
		{
			return L"<pc:sldMkLst xmlns:pc=\"http://schemas.microsoft.com/office/powerpoint/2013/main/command\"><pc:docMk/><pc:sldMk"
				+ (sCreationId.empty() ? L"" : L" cId=\"" + sCreationId + L"\"") + L" sldId=\"" + sSlideId + L"\"/></pc:sldMkLst>";
		}
		// The slides get new numbers in every saved file
		inline void SetSlideId(std::wstring& sAnchor, const std::wstring& sSlideId)
		{
			for (size_t nPos = sAnchor.find(L"sldMk "); std::wstring::npos != nPos; nPos = sAnchor.find(L"sldMk ", nPos + 1))
			{
				const std::wstring sAttribute = L" sldId=\"";
				const size_t nStart = sAnchor.find(sAttribute, nPos);
				if (std::wstring::npos == nStart || nStart > sAnchor.find(L'>', nPos))
					continue;
				const size_t nValue = nStart + sAttribute.length();
				sAnchor.replace(nValue, sAnchor.find(L'"', nValue) - nValue, sSlideId);
			}
		}
		// Calls oReplace with the value of every r:id. False if it returns false or if there are other relationships
		template<typename T>
		bool ReplaceLinks(std::wstring& sXml, T&& oReplace)
		{
			const std::wstring sAttribute = L"r:id=\"";
			for (size_t nPos = sXml.find(L" r:"); std::wstring::npos != nPos; nPos = sXml.find(L" r:", nPos))
			{
				// text can have the same letters
				const size_t nTag = sXml.rfind(L'<', nPos), nTagEnd = sXml.rfind(L'>', nPos);
				if (std::wstring::npos == nTag || (std::wstring::npos != nTagEnd && nTagEnd > nTag))
				{
					++nPos;
					continue;
				}
				const std::wstring sTag = sXml.substr(nTag, nPos - nTag);
				if (0 != std::count(sTag.begin(), sTag.end(), L'"') % 2)
				{
					// inside of the value of an attribute, like a tooltip
					++nPos;
					continue;
				}
				const size_t nValue = nPos + 1 + sAttribute.length();
				const size_t nEnd = sXml.find(L'"', nValue);
				if (0 != sXml.compare(nPos + 1, sAttribute.length(), sAttribute) || std::wstring::npos == nEnd
					|| (0 != sTag.compare(0, 13, L"<a:hlinkClick") && 0 != sTag.compare(0, 17, L"<a:hlinkMouseOver")))
					return false;

				std::wstring sValue = sXml.substr(nValue, nEnd - nValue);
				if (!sValue.empty() && !oReplace(sValue))
					return false;
				sXml.replace(nValue, nEnd - nValue, sValue);
				nPos = nValue + sValue.length();
			}
			return true;
		}
		// The ids of relationships are not the same in the saved file: the kept text has the addresses in their place
		inline bool LinksToAddresses(std::wstring& sXml, OOX::CRels& oRels)
		{
			std::wstring sResult = sXml;
			const bool bResult = ReplaceLinks(sResult, [&oRels](std::wstring& sValue)
			{
				OOX::Rels::CRelationShip* pRelation = nullptr;
				oRels.GetRel(OOX::RId(sValue), &pRelation);
				if (!pRelation || !pRelation->IsExternal())
					return false;
				sValue = XmlUtils::EncodeXmlString(pRelation->Target().m_strFilename);
				return !sValue.empty();
			});
			if (bResult)
				sXml = sResult;
			return bResult;
		}
		// arLinks: addresses, the first one is rId1
		inline void AddressesToLinks(std::wstring& sXml, std::vector<std::wstring>& arLinks)
		{
			ReplaceLinks(sXml, [&arLinks](std::wstring& sValue)
			{
				for (const auto& oEntity : std::vector<std::pair<std::wstring, std::wstring>>{{L"&lt;", L"<"}, {L"&gt;", L">"},
					{L"&quot;", L"\""}, {L"&apos;", L"'"}, {L"&#39;", L"'"}, {L"&amp;", L"&"}})
					XmlUtils::replace_all(sValue, oEntity.first, oEntity.second);
				arLinks.push_back(sValue);
				sValue = L"rId" + std::to_wstring(arLinks.size());
				return true;
			});
		}

	} // namespace ModernComments
} // namespace PPTX
