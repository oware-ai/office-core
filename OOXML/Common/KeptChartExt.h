/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include "SchemaOrder.h"

#include <string>
#include <utility>

// Extensions of a chart (c:ext) go through the editor as they are in the file. The editor knows a few of their elements,
// these are replaced when the chart is saved.
namespace OOX
{
	namespace KeptChartExt
	{
		// Adds the namespaces that the chart part declares, so the extension can be read on its own
		inline std::wstring Declare(std::wstring sXml)
		{
			static const std::pair<const wchar_t*, const wchar_t*> arNamespaces[] = {
				{ L"c",     L"http://schemas.openxmlformats.org/drawingml/2006/chart" },
				{ L"a",     L"http://schemas.openxmlformats.org/drawingml/2006/main" },
				{ L"r",     L"http://schemas.openxmlformats.org/officeDocument/2006/relationships" },
				{ L"mc",    L"http://schemas.openxmlformats.org/markup-compatibility/2006" },
				{ L"c14",   L"http://schemas.microsoft.com/office/drawing/2007/8/2/chart" },
				{ L"c15",   L"http://schemas.microsoft.com/office/drawing/2012/chart" },
				{ L"c16",   L"http://schemas.microsoft.com/office/drawing/2014/chart" },
				{ L"c16r2", L"http://schemas.microsoft.com/office/drawing/2015/06/chart" },
				{ L"c16r3", L"http://schemas.microsoft.com/office/drawing/2017/03/chart" } };

			for (const auto& oNamespace : arNamespaces)
			{
				const std::wstring sPrefix = oNamespace.first;
				const std::wstring sDeclaration = L" xmlns:" + sPrefix + L"=\"";
				const size_t nName = sXml.find_first_of(L" \t\r\n/>", 1);
				const bool bUsed = std::wstring::npos != sXml.find(L"<" + sPrefix + L":") || std::wstring::npos != sXml.find(L" " + sPrefix + L":");
				if (std::wstring::npos != nName && bUsed && std::wstring::npos == sXml.substr(0, sXml.find(L'>')).find(sDeclaration))
					sXml.insert(nName, sDeclaration + oNamespace.second + L"\"");
			}
			return sXml;
		}

		// The ids of relationships are not the same in the saved file
		inline bool HasRelationships(const std::wstring& sXml)
		{
			return std::wstring::npos != sXml.find(L"http://schemas.openxmlformats.org/officeDocument/2006/relationships")
				&& (std::wstring::npos != sXml.find(L" r:") || std::wstring::npos == sXml.find(L"xmlns:r="));
		}

		// Replaces the child sName ("c15:layout") of an extension, or adds it in front of the others
		// (bFirst) or behind them. Empty sChild: removes it.
		inline std::wstring SetChild(const std::wstring& sExt, const std::wstring& sName, const std::wstring& sChild, bool bFirst)
		{
			const size_t nStart = sExt.find(L'>') + 1;
			const size_t nEnd = sExt.rfind(L"</");
			if (0 == nStart || std::wstring::npos == nEnd || nEnd < nStart)
				return sExt;

			for (size_t nPos = nStart; nPos < nEnd;)
			{
				const size_t nNext = SchemaOrder::FindEnd(sExt, nPos);
				if (std::wstring::npos == nNext)
					break;
				if (sExt.substr(nPos + 1, sExt.find_first_of(L" \t\r\n/>", nPos + 1) - nPos - 1) == sName)
					return sExt.substr(0, nPos) + sChild + sExt.substr(nNext);
				nPos = nNext;
			}
			const size_t nInsert = bFirst ? nStart : nEnd;
			return sExt.substr(0, nInsert) + sChild + sExt.substr(nInsert);
		}
	}
}
