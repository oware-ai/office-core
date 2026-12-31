/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <cwctype>
#include <string>

// A note (the comment of Excel before threads) goes through the editor as the XML of its text and of its shape.
// The shape gets only a new id and, when the note was moved, a new place.
namespace OOX
{
namespace Spreadsheet
{
	struct CKeptNote
	{
		std::wstring sText;         // <text>, as in comments.xml
		std::wstring sShape;        // <v:shape>, as in the vml drawing
		std::wstring sImage;        // picture that fills the shape, base64
		std::wstring sImageExt;     // extension of the picture, with the dot
		std::wstring sAuthor;
		bool bTextChanged = false;  // the editor has a new text, sText only gives its formatting
	};

namespace KeptNote
{
	// Replaces what is between the first sBegin and the next sEnd
	inline bool ReplaceBetween(std::wstring& sXml, const std::wstring& sBegin, const std::wstring& sEnd, const std::wstring& sValue, size_t nLimit = std::wstring::npos)
	{
		size_t nStart = sXml.find(sBegin);
		if (std::wstring::npos == nStart || nStart >= nLimit) return false;
		nStart += sBegin.length();

		const size_t nFinish = sXml.find(sEnd, nStart);
		if (std::wstring::npos == nFinish) return false;

		sXml.replace(nStart, nFinish - nStart, sValue);
		return true;
	}
	inline std::wstring GetBetween(const std::wstring& sXml, const std::wstring& sBegin, const std::wstring& sEnd)
	{
		size_t nStart = sXml.find(sBegin);
		if (std::wstring::npos == nStart) return L"";
		nStart += sBegin.length();

		const size_t nFinish = sXml.find(sEnd, nStart);
		return std::wstring::npos == nFinish ? L"" : sXml.substr(nStart, nFinish - nStart);
	}
	// Position and value of an attribute of the first element. Values can be in either kind of quotes
	inline bool FindAttribute(const std::wstring& sXml, const std::wstring& sName, size_t& nStart, size_t& nLength)
	{
		size_t nPos = sXml.find(L'<');
		if (std::wstring::npos == nPos) return false;

		while (++nPos < sXml.length() && L'>' != sXml[nPos])
		{
			if (L'"' != sXml[nPos] && L'\'' != sXml[nPos]) continue;

			const size_t nEnd = sXml.find(sXml[nPos], nPos + 1);
			if (std::wstring::npos == nEnd) return false;

			size_t nNameEnd = nPos;
			while (nNameEnd > 0 && (L'=' == sXml[nNameEnd - 1] || iswspace(sXml[nNameEnd - 1]))) --nNameEnd;

			if (nNameEnd > sName.length() && 0 == sXml.compare(nNameEnd - sName.length(), sName.length(), sName) &&
				iswspace(sXml[nNameEnd - sName.length() - 1]))
			{
				nStart = nPos + 1;
				nLength = nEnd - nStart;
				return true;
			}
			nPos = nEnd;
		}
		return false;
	}
	inline void SetAttribute(std::wstring& sXml, const std::wstring& sName, const std::wstring& sValue)
	{
		size_t nStart = 0, nLength = 0;
		if (FindAttribute(sXml, sName, nStart, nLength))
		{
			sXml.replace(nStart, nLength, sValue);
			return;
		}
		const size_t nNameEnd = sXml.find_first_of(L" \t\r\n/>", 1);
		if (std::wstring::npos != nNameEnd)
			sXml.insert(nNameEnd, L" " + sName + L"=\"" + sValue + L"\"");
	}
	inline void RemoveAttribute(std::wstring& sXml, const std::wstring& sName)
	{
		size_t nStart = 0, nLength = 0;
		if (FindAttribute(sXml, sName, nStart, nLength))
		{
			const size_t nBegin = sXml.rfind(sName, nStart);
			sXml.erase(nBegin, nStart + nLength + 1 - nBegin);
		}
	}
	// Properties like "margin-left:59pt;" in sNew take the place of the same ones in the style of the shape
	inline void MergeStyle(std::wstring& sXml, const std::wstring& sNew)
	{
		size_t nStart = 0, nLength = 0;
		if (!FindAttribute(sXml, L"style", nStart, nLength)) return;

		std::wstring sStyle = sXml.substr(nStart, nLength);
		std::wstring sRes;
		for (size_t nPos = 0; nPos < sStyle.length();)
		{
			size_t nEnd = sStyle.find(L';', nPos);
			if (std::wstring::npos == nEnd) nEnd = sStyle.length();

			std::wstring sName = sStyle.substr(nPos, sStyle.find(L':', nPos) - nPos);
			sName.erase(0, sName.find_first_not_of(L" \t\r\n"));
			if (!sName.empty() && 0 != sNew.compare(0, sName.length() + 1, sName + L":") && std::wstring::npos == sNew.find(L";" + sName + L":"))
				sRes += sStyle.substr(nPos, nEnd - nPos) + L";";
			nPos = nEnd + 1;
		}
		sXml.replace(nStart, nLength, sRes + sNew);
	}
	// The numbers and commas of an anchor. Line breaks in it can be written as entities
	inline std::wstring CleanAnchor(const std::wstring& sValue)
	{
		std::wstring sRes;
		for (size_t i = 0; i < sValue.length(); ++i)
		{
			if (L'&' == sValue[i])
			{
				i = sValue.find(L';', i);
				if (std::wstring::npos == i) break;
			}
			else if (!iswspace(sValue[i]))
				sRes += sValue[i];
		}
		return sRes;
	}
	inline std::wstring PrepareShape(std::wstring sXml, const std::wstring& sId, const std::wstring& sAnchor, const std::wstring& sStyle, unsigned int nRow, unsigned int nCol)
	{
		SetAttribute(sXml, L"id", sId);
		RemoveAttribute(sXml, L"o:spid");
		SetAttribute(sXml, L"type", L"#_x0000_t202");

		if (!sAnchor.empty() && CleanAnchor(GetBetween(sXml, L"<x:Anchor>", L"</x:Anchor>")) != CleanAnchor(sAnchor))
		{
			ReplaceBetween(sXml, L"<x:Anchor>", L"</x:Anchor>", sAnchor);
			MergeStyle(sXml, sStyle);
		}
		ReplaceBetween(sXml, L"<x:Row>", L"</x:Row>", std::to_wstring(nRow));
		ReplaceBetween(sXml, L"<x:Column>", L"</x:Column>", std::to_wstring(nCol));
		return sXml;
	}
} // namespace KeptNote
} // namespace Spreadsheet
} // namespace OOX
