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

// A true/false element that a chart leaves out is off in the files of Office 2007 and on in all others. Office looks at
// AppVersion in docProps/app.xml for this. Saved files have no such version, so the values of Office 2007 have to be given.
// Of the others only those are given that the editor doesn't expect to be on.
namespace OOX
{
	namespace Spreadsheet
	{
		namespace ChartDefaults
		{
			using Names = std::vector<std::wstring>;

			inline bool EndsWith(const std::wstring& text, const std::wstring& end)
			{
				return text.length() >= end.length() && 0 == text.compare(text.length() - end.length(), end.length(), end);
			}
			inline Names GetNames(const std::wstring& name, const std::wstring& parent, const std::set<std::wstring>& children, const bool is2007)
			{
				if (L"dLbls" == name)
				{
					if (children.count(L"delete"))
						return Names();
					return {L"showLegendKey", L"showVal", L"showCatName", L"showSerName", L"showPercent", L"showBubbleSize"};
				}
				if (L"ser" == name && (L"lineChart" == parent || L"scatterChart" == parent))
					return {L"smooth"};
				if (!is2007)
				{
					if (L"chartSpace" == name)
						return {L"date1904"};
					if (L"catAx" == name || L"dateAx" == name || L"valAx" == name || L"serAx" == name)
						return {L"delete"};
					return Names();
				}

				if (L"ser" == name)
				{
					if (L"barChart" == parent || L"bar3DChart" == parent)
						return {L"invertIfNegative"};
					if (L"bubbleChart" == parent)
						return {L"invertIfNegative", L"bubble3D"};
					return Names();
				}
				static const std::map<std::wstring, Names> names = {
					{L"chartSpace", {L"date1904", L"roundedCorners"}},
					{L"chart", {L"autoTitleDeleted", L"plotVisOnly", L"showDLblsOverMax"}},
					{L"title", {L"overlay"}},
					{L"legend", {L"overlay"}},
					{L"lineChart", {L"varyColors", L"marker", L"smooth"}},
					{L"surfaceChart", {L"wireframe"}},
					{L"surface3DChart", {L"wireframe"}},
					{L"catAx", {L"delete", L"auto", L"noMultiLvlLbl"}},
					{L"dateAx", {L"delete", L"auto"}},
					{L"valAx", {L"delete"}},
					{L"serAx", {L"delete"}},
					{L"trendline", {L"dispRSqr", L"dispEq"}},
					{L"errBars", {L"noEndCap"}},
					{L"dTable", {L"showHorzBorder", L"showVertBorder", L"showOutline", L"showKeys"}},
					{L"view3D", {L"rAngAx"}}};
				const auto found = names.find(name);
				if (names.end() != found)
					return found->second;
				return EndsWith(name, L"Chart") && L"stockChart" != name ? Names({L"varyColors"}) : Names();
			}

			// The position after a tag, comment, declaration or CDATA that starts at pos
			inline size_t FindEnd(const std::wstring& xml, const size_t pos)
			{
				const wchar_t* const parts[][2] = {{L"<!--", L"-->"}, {L"<![CDATA[", L"]]>"}, {L"<?", L"?>"}};
				for (const auto& part : parts)
				{
					const std::wstring start = part[0];
					if (0 != xml.compare(pos, start.length(), start))
						continue;
					const size_t end = xml.find(part[1], pos + start.length());
					return std::wstring::npos == end ? end : end + std::wstring(part[1]).length();
				}
				wchar_t quote = 0;
				for (size_t i = pos; i < xml.length(); ++i)
				{
					const wchar_t c = xml[i];
					if (quote)
						quote = c == quote ? 0 : quote;
					else if (L'"' == c || L'\'' == c)
						quote = c;
					else if (L'>' == c)
						return i + 1;
				}
				return std::wstring::npos;
			}
			// xml: of the start tag
			inline bool IsOff(const std::wstring& xml)
			{
				return std::wstring::npos != xml.find(L"\"0\"") || std::wstring::npos != xml.find(L"\"false\"")
					|| std::wstring::npos != xml.find(L"'0'") || std::wstring::npos != xml.find(L"'false'");
			}
			// A chart with one named series has the name as its title, unless the title was deleted. Office adds it on opening.
			// The order of the elements doesn't matter to the classes that read the result.
			// Returns an empty string if this is not the XML of a chart
			inline std::wstring Fill(const std::wstring& xml, const bool is2007)
			{
				struct Element
				{
					std::wstring name; // without the prefix. Empty for elements of other namespaces
					std::set<std::wstring> children;
					size_t contentStart = 0;
				};
				std::vector<Element> elements;
				std::wstring prefix, result;
				size_t written = 0;
				int series = 0, namedSeries = 0;
				bool isTitleDeleted = !is2007, hasName = false;

				for (size_t pos = xml.find(L'<'); std::wstring::npos != pos; pos = xml.find(L'<', pos))
				{
					const size_t end = FindEnd(xml, pos);
					if (std::wstring::npos == end)
						return L"";
					const wchar_t next = xml[pos + 1];
					if (L'!' == next || L'?' == next)
					{
						pos = end;
						continue;
					}

					const bool isEnd   = L'/' == next;
					const bool isEmpty = !isEnd && L'/' == xml[end - 2];
					if (!isEnd)
					{
						const std::wstring fullName = xml.substr(pos + 1, xml.find_first_of(L" \t\r\n/>", pos + 1) - pos - 1);
						const size_t colon = fullName.find(L':');
						const std::wstring ownPrefix = std::wstring::npos == colon ? L"" : fullName.substr(0, colon + 1);
						Element element;
						if (elements.empty())
							prefix = ownPrefix;
						if (prefix == ownPrefix)
							element.name = fullName.substr(ownPrefix.length());
						if (elements.empty() && L"chartSpace" != element.name)
							return L"";
						if (!elements.empty())
							elements.back().children.insert(element.name);
						if (L"autoTitleDeleted" == element.name)
							isTitleDeleted = !IsOff(xml.substr(pos, end - pos));
						element.contentStart = end;
						elements.push_back(element);
					}
					if (isEnd || isEmpty)
					{
						if (elements.empty())
							return L"";
						const Element element = elements.back();
						elements.pop_back();

						std::wstring missing;
						if (L"ser" == element.name)
						{
							++series;
							namedSeries += hasName ? 1 : 0;
							hasName = false;
						}
						else if (L"v" == element.name && !isEmpty && elements.size() >= 2 && pos > element.contentStart)
						{
							// tx/v, or tx/strRef/strCache/pt/v
							const size_t count = elements.size();
							if (L"tx" == elements[count - 1].name && L"ser" == elements[count - 2].name)
								hasName = true;
							else if (count >= 5 && L"pt" == elements[count - 1].name && L"tx" == elements[count - 4].name && L"ser" == elements[count - 5].name)
								hasName = true;
						}
						else if (L"chart" == element.name && !isTitleDeleted && 1 == series && 1 == namedSeries && !element.children.count(L"title"))
							missing = L"<" + prefix + L"title><" + prefix + L"overlay val=\"0\"/></" + prefix + L"title>";
						for (const std::wstring& name : GetNames(element.name, elements.empty() ? L"" : elements.back().name, element.children, is2007))
						{
							if (!element.children.count(name))
								missing += L"<" + prefix + name + (is2007 ? L" val=\"0\"/>" : L" val=\"1\"/>");
						}
						if (!missing.empty())
						{
							result += xml.substr(written, (isEmpty ? end - 2 : pos) - written);
							result += isEmpty ? L">" + missing + L"</" + prefix + element.name + L">" : missing;
							written = isEmpty ? end : pos;
						}
						if (elements.empty())
							return result + xml.substr(written);
					}
					pos = end;
				}
				return L"";
			}

			// chartPath: in the folder of the opened file, for example word/charts/chart1.xml
			inline bool Is2007(const std::wstring& chartPath)
			{
				std::wstring directory = NSFile::GetDirectoryName(chartPath);
				for (int i = 0; i < 3 && !directory.empty(); ++i, directory = NSFile::GetDirectoryName(directory))
				{
					std::wstring app;
					const std::wstring separator = FILE_SEPARATOR_STR;
					const std::wstring path = directory + separator + L"docProps" + separator + L"app.xml";
					if (!NSFile::CFileBinary::Exists(path) || !NSFile::CFileBinary::ReadAllTextUtf8(path, app))
						continue;

					const std::wstring name = L"AppVersion>";
					const size_t pos = app.find(name);
					return std::wstring::npos != pos && 0 == app.compare(pos + name.length(), 3, L"12.");
				}
				return false;
			}
			inline bool Read(const std::wstring& chartPath, XmlUtils::CXmlLiteReader& reader)
			{
				std::wstring xml;
				if (NSFile::CFileBinary::ReadAllTextUtf8(chartPath, xml))
					xml = Fill(xml, Is2007(chartPath));
				return xml.empty() ? reader.FromFile(chartPath) : reader.FromString(xml);
			}
		}
	}
}
