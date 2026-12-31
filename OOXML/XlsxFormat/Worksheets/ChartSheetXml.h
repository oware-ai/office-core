/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "../../../DesktopEditor/common/File.h"
#include "../../../DesktopEditor/xml/include/xmlutils.h"
#include "../../Base/Unit.h"

// The editor has only worksheets. A sheet that was read from a chart sheet and still holds nothing but its chart
// is written as a worksheet too, and then turned back into a chart sheet here
namespace OOX
{
	namespace Spreadsheet
	{
		namespace ChartSheetXml
		{
			// How the binary format marks a chart sheet
			enum EFlags
			{
				flagChartSheet = 1,
				flagZoomToFit  = 2
			};

			inline std::wstring GetAttributes(XmlUtils::CXmlNode& node, const std::set<std::wstring>& allowed)
			{
				std::vector<std::wstring> names, values;
				node.GetAllAttributes(names, values);
				std::wstring result;
				for (size_t i = 0; i < names.size(); ++i)
				{
					if (allowed.count(names[i]))
						result += L" " + names[i] + L"=\"" + XmlUtils::EncodeXmlString(values[i]) + L"\"";
				}
				return result;
			}

			// Returns an empty string if this is not the XML of a worksheet
			inline std::wstring FromWorksheet(const std::wstring& xml, const bool isZoomToFit)
			{
				// Elements that a chart sheet has too, with the attributes that they have there
				static const std::map<std::wstring, std::set<std::wstring>> limited = {
					{L"sheetPr", {L"codeName", L"published"}},
					{L"sheetView", {L"tabSelected", L"zoomScale", L"workbookViewId"}},
					{L"sheetProtection", {L"algorithmName", L"hashValue", L"saltValue", L"spinCount", L"password", L"content", L"objects"}},
					{L"pageSetup", {L"paperSize", L"paperHeight", L"paperWidth", L"firstPageNumber", L"orientation", L"usePrinterDefaults",
						L"blackAndWhite", L"draft", L"useFirstPageNumber", L"horizontalDpi", L"verticalDpi", L"copies", L"r:id"}}};
				static const std::set<std::wstring> same = {L"customSheetViews", L"pageMargins", L"headerFooter", L"drawing", L"legacyDrawing",
					L"legacyDrawingHF", L"picture", L"webPublishItems"};

				const size_t start = xml.find(L"<worksheet");
				const size_t startEnd = std::wstring::npos == start ? start : xml.find(L'>', start);
				XmlUtils::CXmlNode root;
				std::vector<XmlUtils::CXmlNode> nodes;
				if (std::wstring::npos == startEnd || !root.FromXmlString(xml) || !root.GetChilds(nodes))
					return L"";

				const std::wstring name = L"worksheet";
				std::wstring result = xml.substr(0, start + 1) + L"chartsheet" + xml.substr(start + 1 + name.length(), startEnd - start - name.length());
				for (XmlUtils::CXmlNode& node : nodes)
				{
					const std::wstring nodeName = node.GetName();
					if (same.count(nodeName))
					{
						result += node.GetXml();
					}
					else if (L"sheetPr" == nodeName)
					{
						XmlUtils::CXmlNode color;
						result += L"<sheetPr" + GetAttributes(node, limited.at(nodeName)) + L">";
						if (node.GetNode(L"tabColor", color))
							result += color.GetXml();
						result += L"</sheetPr>";
					}
					else if (L"sheetViews" == nodeName)
					{
						result += L"<sheetViews>";
						for (XmlUtils::CXmlNode& view : node.GetNodes(L"sheetView"))
							result += L"<sheetView" + GetAttributes(view, limited.at(L"sheetView")) + (isZoomToFit ? L" zoomToFit=\"1\"/>" : L"/>");
						result += L"</sheetViews>";
					}
					else if (limited.count(nodeName))
					{
						result += L"<" + nodeName + GetAttributes(node, limited.at(nodeName)) + L"/>";
					}
				}
				return result + L"</chartsheet>";
			}
			inline void ConvertFile(const std::wstring& path, const bool isZoomToFit)
			{
				std::wstring xml;
				if (NSFile::CFileBinary::ReadAllTextUtf8(path, xml))
					xml = FromWorksheet(xml, isZoomToFit);
				if (!xml.empty())
					NSFile::CFileBinary::SaveToFile(path, xml);
			}
		}
	}
}
