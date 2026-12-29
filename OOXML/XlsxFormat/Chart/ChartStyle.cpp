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

#include "ChartStyle.h"
#include <algorithm>

#include "../../DocxFormat/Drawing/DrawingExt.h"
#include "../../Common/SimpleTypes_Spreadsheet.h"
#include "../../Common/ReadPart.h"

#include "../../PPTXFormat/Logic/RunProperties.h"
#include "../../PPTXFormat/Logic/SpPr.h"
#include "../../PPTXFormat/Logic/BodyPr.h"

namespace OOX
{
	namespace Spreadsheet
	{
		namespace ChartEx
		{
			CStyleEntry::CStyleEntry() {}
			void CStyleEntry::fromXML(XmlUtils::CXmlNode& node) {}
			void CStyleEntry::fromXML(XmlUtils::CXmlLiteReader& oReader)
			{
				m_name = XmlUtils::GetNameNoNS(oReader.GetName());
				readMods(oReader, 0);
				if (oReader.IsEmptyNode())
					return;

				int nParentDepth = oReader.GetDepth();
				while (oReader.ReadNextSiblingNode(nParentDepth))
				{
					std::wstring sName = XmlUtils::GetNameNoNS(oReader.GetName());
					if (L"extLst" == sName)
					{
						m_extLst = oReader;
					}
					else if(L"bodyPr" == sName)
					{
						m_bodyPr = oReader;
					}
					else if (L"spPr" == sName)
					{
						m_spPr = oReader;
					}
					else if (L"defRPr" == sName)
					{
						m_defRPr = oReader;
					}
					else if (L"lineWidthScale" == sName)
					{
						m_lineWidthScale = oReader.GetText2();
					}
					else if (L"lnRef" == sName)
					{
						readMods(oReader, 1);
						m_lnRef.fromXML(oReader);
					}
					else if (L"fillRef" == sName)
					{
						readMods(oReader, 2);
						m_fillRef.fromXML(oReader);
					}
					else if (L"effectRef" == sName)
					{
						readMods(oReader, 3);
						m_effectRef.fromXML(oReader);
					}
					else if (L"fontRef" == sName)
					{
						readMods(oReader, 4);
						m_fontRef.fromXML(oReader);
					}
				}
			}
			void CStyleEntry::toXML(NSStringUtils::CStringBuilder& writer) const
			{
				writer.WriteString(addMods(L"<cs:" + m_name + L">", 0));

				writer.WriteString(addMods(m_lnRef.toXML(), 1));
				if (m_lineWidthScale.IsInit())
					writer.WriteString(L"<cs:lineWidthScale>" + XmlUtils::ToString(*m_lineWidthScale, L"%.15g") + L"</cs:lineWidthScale>");
				writer.WriteString(addMods(m_fillRef.toXML(), 2));
				writer.WriteString(addMods(m_effectRef.toXML(), 3));
				writer.WriteString(addMods(m_fontRef.toXML(), 4));

				if (m_spPr.IsInit())
				{
					m_spPr->m_namespace = L"cs";
					writer.WriteString(m_spPr->toXML());
				}
				if (m_defRPr.IsInit())
				{
					m_defRPr->m_name = L"cs:defRPr";
					writer.WriteString(m_defRPr->toXML());
				}
				if (m_bodyPr.IsInit())
				{
					m_bodyPr->m_namespace = L"cs";
					writer.WriteString(m_bodyPr->toXML());
				}
				writer.WriteString(L"</cs:" + m_name + L">");
			}
			std::wstring CStyleEntry::toXML() const { return L""; }
			std::wstring CStyleEntry::getMods() const
			{
				std::wstring res;
				bool empty = true;
				for (size_t i = 0; i < m_mods.size(); ++i)
				{
					empty = empty && m_mods[i].empty();
					res += (0 == i ? L"" : L"\n") + m_mods[i];
				}
				return empty ? L"" : res;
			}
			void CStyleEntry::setMods(const std::wstring& mods)
			{
				size_t start = 0;
				for (std::wstring& item : m_mods)
				{
					const size_t end = std::min(mods.find(L'\n', start), mods.size());
					item  = mods.substr(start, end - start);
					start = std::min(end + 1, mods.size());
				}
			}
			void CStyleEntry::readMods(XmlUtils::CXmlLiteReader& oReader, size_t index)
			{
				m_mods[index] = OOX::ReadAttribute(oReader, L"mods");
			}
			std::wstring CStyleEntry::addMods(const std::wstring& xml, size_t index) const
			{
				const size_t pos = xml.find_first_of(L" />", 1);
				if (m_mods[index].empty() || std::wstring::npos == pos)
					return xml;
				return xml.substr(0, pos) + L" mods=\"" + XmlUtils::EncodeXmlString(m_mods[index]) + L"\"" + xml.substr(pos);
			}
			EElementType CStyleEntry::getType()
			{
				return et_cs_StyleEntry;
			}
			BYTE CStyleEntry::getTypeStyleEntry()
			{
					 if (m_name == L"axisTitle")	return 1;
				else if (m_name == L"categoryAxis") return 2;
				else if (m_name == L"chartArea")	return 3;
				else if (m_name == L"dataLabel")	return 4;
				else if (m_name == L"dataLabelCallout") return 5;
				else if (m_name == L"dataPoint")	return 6;
				else if (m_name == L"dataPoint3D")	return 7;
				else if (m_name == L"dataPointLine") return 8;
				else if (m_name == L"dataPointMarker") return 9;
				else if (m_name == L"dataPointWireframe") return 10;
				else if (m_name == L"dataTable")	return 11;
				else if (m_name == L"downBar")		return 12;
				else if (m_name == L"dropLine")		return 13;
				else if (m_name == L"errorBar")		return 14;
				else if (m_name == L"floor")		return 15;
				else if (m_name == L"gridlineMajor") return 16;
				else if (m_name == L"gridlineMinor") return 17;
				else if (m_name == L"hiLoLine")		return 18;
				else if (m_name == L"leaderLine")	return 19;
				else if (m_name == L"legend")		return 20;
				else if (m_name == L"plotArea")		return 21;
				else if (m_name == L"plotArea3D")	return 22;
				else if (m_name == L"seriesAxis")	return 23;
				else if (m_name == L"seriesLine")	return 24;
				else if (m_name == L"title")		return 25;
				else if (m_name == L"trendline")	return 26;
				else if (m_name == L"trendlineLabel") return 27;
				else if (m_name == L"upBar")		return 28;
				else if (m_name == L"valueAxis")	return 29;
				else if (m_name == L"wall")			return 30;
				else
					return 0;
			}
			void CStyleEntry::setTypeStyleEntry(BYTE type)
				{
					switch (type)
					{
					case 1: m_name = L"axisTitle"; break;
					case 2: m_name = L"categoryAxis"; break;
					case 3: m_name = L"chartArea"; break;
					case 4: m_name = L"dataLabel"; break;
					case 5: m_name = L"dataLabelCallout"; break;
					case 6: m_name = L"dataPoint"; break;
					case 7: m_name = L"dataPoint3D"; break;
					case 8: m_name = L"dataPointLine"; break;
					case 9: m_name = L"dataPointMarker"; break;
					case 10: m_name = L"dataPointWireframe"; break;
					case 11: m_name = L"dataTable"; break;
					case 12: m_name = L"downBar"; break;
					case 13: m_name = L"dropLine"; break;
					case 14: m_name = L"errorBar"; break;
					case 15: m_name = L"floor"; break;
					case 16: m_name = L"gridlineMajor"; break;
					case 17: m_name = L"gridlineMinor"; break;
					case 18: m_name = L"hiLoLine"; break;
					case 19: m_name = L"leaderLine"; break;
					case 20: m_name = L"legend"; break;
					case 21: m_name = L"plotArea"; break;
					case 22: m_name = L"plotArea3D"; break;
					case 23: m_name = L"seriesAxis"; break;
					case 24: m_name = L"seriesLine"; break;
					case 25: m_name = L"title"; break;
					case 26: m_name = L"trendline"; break;
					case 27: m_name = L"trendlineLabel"; break;
					case 28: m_name = L"upBar"; break;
					case 29: m_name = L"valueAxis"; break;
					case 30: m_name = L"wall"; break;
					default:
						break;
					}
				}

			//------------------------------------------------------------------------------

			CMarkerLayout::CMarkerLayout(){}
			void CMarkerLayout::fromXML(XmlUtils::CXmlNode& node) {}
			void CMarkerLayout::fromXML(XmlUtils::CXmlLiteReader& oReader)
			{
				ReadAttributes(oReader);
			}
			void CMarkerLayout::toXML(NSStringUtils::CStringBuilder& writer) const
			{
				writer.WriteString(L"<cs:dataPointMarkerLayout");
					WritingStringNullableAttrString(L"symbol", m_symbol, m_symbol->ToString())
					WritingStringNullableAttrInt(L"size", m_size, *m_size)
				writer.WriteString(L"/>");
			}
			std::wstring CMarkerLayout::toXML() const { return L""; }
			EElementType CMarkerLayout::getType()
			{
				return et_cs_MarkerLayout;
			}
			void CMarkerLayout::ReadAttributes(XmlUtils::CXmlLiteReader& oReader)
				{
					WritingElement_ReadAttributes_Start_No_NS(oReader)
						WritingElement_ReadAttributes_Read_if(oReader, L"symbol", m_symbol)
						WritingElement_ReadAttributes_Read_else_if(oReader, L"size", m_size)
					WritingElement_ReadAttributes_End_No_NS(oReader)
				}

			//------------------------------------------------------------------------------

			CChartStyle::CChartStyle() {}
			CChartStyle::~CChartStyle()
			{
				for (size_t i = 0; i < m_arStyleEntries.size(); ++i)
					if (m_arStyleEntries[i]) delete m_arStyleEntries[i];

				m_arStyleEntries.clear();
			}
			void CChartStyle::fromXML(XmlUtils::CXmlNode& node) {}
			void CChartStyle::fromXML(XmlUtils::CXmlLiteReader& oReader)
			{
				ReadAttributes(oReader);

				if (oReader.IsEmptyNode())
					return;

				int nParentDepth = oReader.GetDepth();
				while (oReader.ReadNextSiblingNode(nParentDepth))
				{
					std::wstring sName = XmlUtils::GetNameNoNS(oReader.GetName());
					if (L"extLst" == sName)
					{
						m_extLst = oReader;
					}
					else if (L"dataPointMarkerLayout" == sName)
					{
						m_dataPointMarkerLayout = oReader;
					}
					else
					{
						CStyleEntry* pStyleEntry = new CStyleEntry();
						*pStyleEntry = oReader;
						m_arStyleEntries.push_back(pStyleEntry);
					}
				}
			}
			void CChartStyle::toXML(NSStringUtils::CStringBuilder& writer) const
			{
				writer.WriteString(L"<cs:chartStyle");
					WritingStringAttrString(L"xmlns:cs", L"http://schemas.microsoft.com/office/drawing/2012/chartStyle");
					WritingStringAttrString(L"xmlns:a", L"http://schemas.openxmlformats.org/drawingml/2006/main");
					WritingStringNullableAttrInt(L"id", m_id, *m_id)
				writer.WriteString(L">");

				for (size_t i = 0; i < m_arStyleEntries.size(); ++i)
					m_arStyleEntries[i]->toXML(writer);

				if (m_dataPointMarkerLayout.IsInit())
				{
					m_dataPointMarkerLayout->toXML(writer);
				}
				if (m_extLst.IsInit())
				{
					writer.WriteString(m_extLst->toXML());
				}
				writer.WriteString(L"</cs:chartStyle>");
			}
			std::wstring CChartStyle::toXML() const
			{
				NSStringUtils::CStringBuilder writer;
				toXML(writer);
				return writer.GetData();
			}
			EElementType CChartStyle::getType() const
			{
				return et_cs_ChartStyle;
			}
			void CChartStyle::ReadAttributes(XmlUtils::CXmlLiteReader& oReader)
				{
					WritingElement_ReadAttributes_Start_No_NS(oReader)
						WritingElement_ReadAttributes_Read_if(oReader, L"id", m_id)
					WritingElement_ReadAttributes_End_No_NS(oReader)
				}

		}
	}
}

