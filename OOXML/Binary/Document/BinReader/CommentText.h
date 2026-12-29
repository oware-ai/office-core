/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <algorithm>
#include <cwchar>
#include <string>
#include <vector>

#include "../../../../DesktopEditor/xml/include/xmlutils.h"
#include "../../../Base/Unit.h"

namespace Writers
{
	// The editor has only the text of a comment. When it was edited there, only what differs is changed in the content
	// that the comment has in the file, so formatting, links and pictures stay.
	class CCommentText
	{
	public:
		// sXml: the paragraphs and tables, as this converter writes them. Empty if the text can't be changed in them
		static std::wstring Change(const std::wstring& sXml, const std::wstring& sFrom, std::wstring sTo)
		{
			sTo.erase(std::remove(sTo.begin(), sTo.end(), L'\r'), sTo.end());
			CCommentText oText(sXml);
			if (!oText.Read() || oText.GetText() != sFrom)
				return L"";
			return oText.Replace(sFrom, sTo) ? oText.m_sXml : L"";
		}

	private:
		enum class EKind { text, element, paragraph };
		struct CPiece
		{
			EKind        eKind;
			size_t       nStart; // text: with the tags, element: all of it, paragraph: the end of the last one up to the content of this one
			size_t       nEnd;
			std::wstring sText;
			bool         bLink;  // in a link
			bool         bApart; // there is something between this paragraph and the last one
		};
		struct CEdit
		{
			size_t       nStart;
			size_t       nEnd;
			std::wstring sNew;
		};

		explicit CCommentText(const std::wstring& sXml) : m_sXml(sXml) {}

		static std::wstring GetName(const std::wstring& sTag)
		{
			return sTag.substr(1, sTag.find_first_of(L" />", 2) - 1);
		}
		static std::wstring Decode(const std::wstring& sText)
		{
			static const std::vector<std::pair<std::wstring, wchar_t>> arEntities = {
				{L"&lt;", L'<'}, {L"&gt;", L'>'}, {L"&quot;", L'"'}, {L"&apos;", L'\''}, {L"&#39;", L'\''}, {L"&#xA;", L'\n'}, {L"&#xD;", L'\r'}, {L"&#x9;", L'\t'}, {L"&amp;", L'&'}};
			std::wstring sResult;
			for (size_t i = 0; i < sText.length(); ++i)
			{
				const auto pEntity = std::find_if(arEntities.begin(), arEntities.end(), [&](const std::pair<std::wstring, wchar_t>& oEntity)
				{
					return 0 == sText.compare(i, oEntity.first.length(), oEntity.first);
				});
				sResult += arEntities.end() == pEntity ? sText[i] : pEntity->second;
				if (arEntities.end() != pEntity)
					i += pEntity->first.length() - 1;
			}
			return sResult;
		}
		static std::wstring Encode(const std::wstring& sText)
		{
			std::wstring sResult = L"<w:t xml:space=\"preserve\">";
			for (size_t nStart = 0, nEnd = 0; std::wstring::npos != nEnd; nStart = nEnd + 1)
			{
				nEnd = sText.find(L'\n', nStart);
				sResult += XmlUtils::EncodeXmlString(sText.substr(nStart, std::wstring::npos == nEnd ? nEnd : nEnd - nStart));
				if (std::wstring::npos != nEnd)
					sResult += L"</w:t><w:br/><w:t xml:space=\"preserve\">";
			}
			return sResult + L"</w:t>";
		}

		// The same characters as OOX::CComment::getText
		bool Read()
		{
			size_t nLastEnd = std::wstring::npos;
			bool bLink = false;
			for (size_t nPos = m_sXml.find(L'<'); std::wstring::npos != nPos; nPos = m_sXml.find(L'<', nPos))
			{
				size_t nEnd = m_sXml.find(L'>', nPos);
				if (std::wstring::npos == nEnd)
					return false;
				const std::wstring sTag = m_sXml.substr(nPos, ++nEnd - nPos);
				const std::wstring sName = GetName(sTag);
				const bool bEmpty = L'/' == sTag[sTag.length() - 2];

				if (L"w:p" == sName)
				{
					if (bEmpty)
						return false;
					if (0 == m_sXml.compare(nEnd, 7, L"<w:pPr>") || 0 == m_sXml.compare(nEnd, 7, L"<w:pPr "))
						nEnd = SkipElement(nEnd, L"w:pPr");
					// Text can't be joined across tables, then there is something between the paragraphs
					if (std::wstring::npos != nLastEnd)
						m_arPieces.push_back({EKind::paragraph, nLastEnd, nEnd, L"\n", false, nLastEnd + 6 != nPos});
					m_arEnds.push_back(m_sXml.find(L"</w:p>", nEnd));
				}
				else if (L"/w:p" == sName)
					nLastEnd = nPos;
				else if (L"w:hyperlink" == sName || L"/w:hyperlink" == sName)
					bLink = L'/' != sName[0];
				else if (L"w:t" == sName && !bEmpty)
				{
					const size_t nTextEnd = m_sXml.find(L"</w:t>", nEnd);
					if (std::wstring::npos == nTextEnd)
						return false;
					m_arPieces.push_back({EKind::text, nPos, nTextEnd + 6, Decode(m_sXml.substr(nEnd, nTextEnd - nEnd)), bLink, false});
					nEnd = nTextEnd + 6;
				}
				else if (L"w:tab" == sName || L"w:br" == sName || L"w:cr" == sName || L"w:noBreakHyphen" == sName)
				{
					nEnd = SkipElement(nPos, sName);
					m_arPieces.push_back({EKind::element, nPos, nEnd, std::wstring(1, L"w:tab" == sName ? L' ' : L"w:noBreakHyphen" == sName ? L'\x2013' : L'\n'), bLink, false});
				}
				else if (L"w:sym" == sName)
				{
					const size_t nChar = sTag.find(L"w:char=\"");
					if (std::wstring::npos == nChar)
						return false;
					nEnd = SkipElement(nPos, sName);
					const wchar_t cSymbol = 0x0FFF & std::wcstoul(sTag.c_str() + nChar + 8, nullptr, 16);
					m_arPieces.push_back({EKind::element, nPos, nEnd, std::wstring(1, cSymbol), bLink, false});
				}
				else if (L"w:rPr" == sName || L"w:tblPr" == sName || L"w:trPr" == sName || L"w:tcPr" == sName || L"w:drawing" == sName || L"w:pict" == sName || L"w:object" == sName || L"mc:AlternateContent" == sName)
					nEnd = SkipElement(nPos, sName);

				if (std::wstring::npos == nEnd)
					return false;
				nPos = nEnd;
			}
			return !m_arEnds.empty();
		}
		size_t SkipElement(size_t nPos, const std::wstring& sName) const
		{
			const size_t nTagEnd = m_sXml.find(L'>', nPos);
			if (std::wstring::npos == nTagEnd || L'/' == m_sXml[nTagEnd - 1])
				return std::wstring::npos == nTagEnd ? nTagEnd : nTagEnd + 1;
			const std::wstring sEnd = L"</" + sName + L">";
			const size_t nEnd = m_sXml.find(sEnd, nTagEnd);
			return std::wstring::npos == nEnd ? nEnd : nEnd + sEnd.length();
		}
		std::wstring GetText() const
		{
			std::wstring sResult;
			for (const CPiece& oPiece : m_arPieces)
				sResult += oPiece.sText;
			return sResult;
		}

		bool Replace(const std::wstring& sFrom, const std::wstring& sTo)
		{
			const auto isLow = [](const std::wstring& sText, size_t nPos) { return nPos < sText.length() && 0xDC00 == (sText[nPos] & 0xFFFFFC00); };
			const size_t nMin = (std::min)(sFrom.length(), sTo.length());
			size_t nPrefix = 0, nSuffix = 0;
			while (nPrefix < nMin && sFrom[nPrefix] == sTo[nPrefix])
				++nPrefix;
			if (nPrefix > 0 && (isLow(sFrom, nPrefix) || isLow(sTo, nPrefix)))
				--nPrefix;
			while (nSuffix < nMin - nPrefix && sFrom[sFrom.length() - 1 - nSuffix] == sTo[sTo.length() - 1 - nSuffix])
				++nSuffix;
			if (nSuffix > 0 && isLow(sFrom, sFrom.length() - nSuffix))
				--nSuffix;

			const size_t nLast = sFrom.length() - nSuffix;
			std::wstring sInsert = sTo.substr(nPrefix, sTo.length() - nSuffix - nPrefix);

			std::vector<CEdit> arEdits;
			size_t nPos = 0, nParagraph = 0;
			for (const CPiece& oPiece : m_arPieces)
			{
				const size_t nStart = nPos, nEnd = nPos += oPiece.sText.length();
				if (EKind::paragraph == oPiece.eKind && nStart >= nPrefix && !sInsert.empty())
				{
					// Nothing in this paragraph could take the text
					AddRun(arEdits, nParagraph, sInsert);
				}
				if (EKind::paragraph == oPiece.eKind)
					++nParagraph;

				const size_t nFirstDeleted = (std::max)(nStart, nPrefix), nLastDeleted = (std::min)(nEnd, nLast);
				const bool bDelete = nFirstDeleted < nLastDeleted;
				if (EKind::text != oPiece.eKind)
				{
					if (bDelete && oPiece.bApart)
						return false;
					if (EKind::element == oPiece.eKind && nStart == nPrefix && !sInsert.empty())
					{
						arEdits.push_back({oPiece.nStart, oPiece.nStart, Encode(sInsert)});
						sInsert.clear();
					}
					if (bDelete)
						arEdits.push_back({oPiece.nStart, oPiece.nEnd, L""});
					continue;
				}
				// Text after a link doesn't belong to it
				const bool bInsert = !sInsert.empty() && nStart <= nPrefix && nPrefix <= nEnd && !(oPiece.bLink && nPrefix == nEnd && !bDelete);
				if (!bDelete && !bInsert)
					continue;
				std::wstring sText = oPiece.sText;
				if (bDelete)
					sText.erase(nFirstDeleted - nStart, nLastDeleted - nFirstDeleted);
				if (bInsert)
				{
					sText.insert(nPrefix - nStart, sInsert);
					sInsert.clear();
				}
				arEdits.push_back({oPiece.nStart, oPiece.nEnd, Encode(sText)});
			}
			if (!sInsert.empty())
				AddRun(arEdits, nParagraph, sInsert);

			std::stable_sort(arEdits.begin(), arEdits.end(), [](const CEdit& oFirst, const CEdit& oSecond) { return oFirst.nStart < oSecond.nStart; });
			for (auto pEdit = arEdits.rbegin(); pEdit != arEdits.rend(); ++pEdit)
				m_sXml.replace(pEdit->nStart, pEdit->nEnd - pEdit->nStart, pEdit->sNew);
			return true;
		}
		void AddRun(std::vector<CEdit>& arEdits, size_t nParagraph, std::wstring& sText) const
		{
			arEdits.push_back({m_arEnds[nParagraph], m_arEnds[nParagraph], L"<w:r>" + Encode(sText) + L"</w:r>"});
			sText.clear();
		}

		std::wstring        m_sXml;
		std::vector<CPiece> m_arPieces;
		std::vector<size_t> m_arEnds; // of the paragraphs
	};
}
