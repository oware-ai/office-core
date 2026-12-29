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

#include "FEAT11.h"
#include "SORTDATA12.h"
#include "AUTOFILTER.h"
#include "CELL.h"
#include "FORMULA.h"

#include "../Biff_records/FeatHdr11.h"
#include "../Biff_records/Feature12.h"
#include "../Biff_records/ContinueFrt11.h"
#include "../Biff_records/List12.h"
#include "../Biff_records/AutoFilter12.h"
#include "../Biff_records/ContinueFrt12.h"
#include "../Biff_records/List12.h"
#include "../Biff_records/SortData.h"
#include "../Biff_records/Formula.h"
#include "../Biff_records/ShrFmla.h"

#include "../Biff_structures/List12BlockLevel.h"
#include "../Biff_structures/List12TableStyleClientInfo.h"
#include "../Biff_structures/List12DisplayName.h"
#include "../Biff_structures/Feat11FieldDataItem.h"
#include "../Biff_structures/AF12Criteria.h"
#include "../Biff_structures/SortCond12.h"

namespace XLS
{


FEAT11::FEAT11()
{
}


FEAT11::~FEAT11()
{
}

class Parenthesis_FEAT11_1: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_FEAT11_1)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_FEAT11_1(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		if(!proc.optional<Feature11>())
		{
			if(!proc.optional<Feature12>())
			{
				return false;
			}
		}
		proc.repeated<List12>(0, 0);

		while (proc.optional<AutoFilter12>())
		{
			proc.repeated<ContinueFrt12>(0, 0);
		}

		proc.repeated<List12>(0, 0);
		proc.optional<SORTDATA12>();
		return true;
	};
};


BaseObjectPtr FEAT11::clone()
{
	return BaseObjectPtr(new FEAT11(*this));
}


/*
FEAT11 = FeatHdr11 *((Feature11 / Feature12) *ContinueFrt11 *List12 [AutoFilter12 *ContinueFrt12] *List12 [SORTDATA12])
*/
const bool FEAT11::loadContent(BinProcessor& proc)
{
	if (!proc.mandatory<FeatHdr11>())
	{
		return false;
	}
	m_FeatHdr11 = elements_.back();
	m_global_info = proc.getGlobalWorkbookInfo();
	elements_.pop_back();
	
	int count = proc.repeated<Parenthesis_FEAT11_1>(0, 0);

	while(!elements_.empty())
	{
		switch(elements_.front()->get_type())
		{
			case typeFeature11: 
			case typeFeature12:
			{
				_data new_data;
				new_data.m_Feature = elements_.front();

				m_arFEAT.push_back(new_data);
			}break;
			case typeList12:
			{
				if (m_arFEAT.back().m_AutoFilter12)
				{
					m_arFEAT.back().m_arList12_2.push_back(elements_.front());
				}
				else
				{
					m_arFEAT.back().m_arList12.push_back(elements_.front());
				}
			}break;
			case typeAutoFilter12:
			{
				m_arFEAT.back().m_AutoFilter12 = elements_.front();
				m_arFEAT.back().m_arAutoFilter12.push_back(elements_.front());
			}break;
			case typeSORTDATA12:
			{
				m_arFEAT.back().m_SORTDATA12 = elements_.front();
			}break;
			default:
				break;
		}
		elements_.pop_front();
	}
	return true;
}

const bool FEAT11::saveContent(BinProcessor& proc)
{
	if(m_FeatHdr11 != nullptr)
		proc.mandatory(*m_FeatHdr11);
	else
		proc.mandatory<FeatHdr11>();
	for(auto i : m_arFEAT)
	{
		if(i.m_Feature != nullptr)
			proc.mandatory(*i.m_Feature);
		for(auto j : i.m_arList12)
			proc.mandatory(*j);
		if(i.m_AutoFilter12 != nullptr)
		{
			proc.mandatory(*i.m_AutoFilter12);
			auto castedPtr = static_cast<AutoFilter12*>(i.m_AutoFilter12.get());
			if(castedPtr->cCriteria > 0 && castedPtr->ft == 0)
			{
				for(auto j : castedPtr->arAF12Criteries)
				{
					CFRecord binDataRec(rt_ContinueFrt12, proc.getGlobalWorkbookInfo());
					j->save(binDataRec);
					ContinueFrt12 tempRecord;
					tempRecord.frtHeader.grbitFrt.fFrtRef = castedPtr->frtRefHeader.grbitFrt.fFrtRef;
					tempRecord.frtHeader.ref8 = castedPtr->frtRefHeader.ref8;
					tempRecord.rgb.resize(binDataRec.getRdPtr());
					auto copyData = binDataRec.getCurStaticData<char>() - binDataRec.getRdPtr();
					memcpy(tempRecord.rgb.data(), copyData, binDataRec.getRdPtr());
					proc.mandatory(tempRecord);
				}
			}
		}
		for(auto j : i.m_arList12_2)
			if(j != nullptr)
				proc.mandatory(*j);
		if(i.m_SORTDATA12 != nullptr)
			proc.mandatory(*i.m_SORTDATA12);
	}

	return true;
}

static bool isNameChar(wchar_t c)
{
	return c > 127 || (c >= L'0' && c <= L'9') || (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') || c == L'_' || c == L'.' || c == L'$' || c == L'\\' || c == L'?';
}
// Splits a reference to a cell, a column or a row; a part it doesn't have stays empty
static bool splitReference(const std::wstring& word, std::wstring& column, std::wstring& row)
{
	size_t i = 0;
	if (i < word.size() && word[i] == L'$') ++i;
	while (i < word.size() && word[i] >= L'A' && word[i] <= L'Z') ++i;

	const size_t letters = i - (word[0] == L'$' ? 1 : 0);
	column	= letters > 0 ? word.substr(0, i) : L"";
	row		= letters > 0 ? word.substr(i) : word;

	size_t digit = !row.empty() && row[0] == L'$' ? 1 : 0;
	if (!row.empty() && (digit == row.size() || row.size() - digit > 7)) return false;
	for (; digit < row.size(); ++digit)
	{
		if (row[digit] < L'0' || row[digit] > L'9') return false;
	}
	return letters < 4 && (letters > 0 || !row.empty());
}
// A formula as a table keeps it: how it is some rows higher up, with the sheet of its cells named
static std::wstring moveFormula(const std::wstring& formula, int rows_up, const std::wstring& sheet)
{
	std::wstring result;
	for (size_t i = 0; i < formula.size(); )
	{
		const wchar_t c = formula[i];
		size_t end = i + 1;

		if (c == L'"' || c == L'\'')
		{// quoted, where a doubled mark simply starts the next piece
			end = formula.find(c, end);
			end = end == std::wstring::npos ? formula.size() : end + 1;
		}
		else if (c == L'[')
		{
			for (int depth = 1; end < formula.size() && depth > 0; ++end)
			{
				if (formula[end] == L'\'')		++end;
				else if (formula[end] == L'[')	++depth;
				else if (formula[end] == L']')	--depth;
			}
			if (end > formula.size()) end = formula.size();
		}
		else if (isNameChar(c))
		{
			while (end < formula.size() && isNameChar(formula[end])) ++end;

			const std::wstring	word	= formula.substr(i, end - i);
			const wchar_t		before	= i > 0 ? formula[i - 1] : 0;
			const wchar_t		after	= end < formula.size() ? formula[end] : 0;
			std::wstring column, row;

			if (after != L'(' && after != L'!' && after != L'[' && splitReference(word, column, row) &&
				((!column.empty() && !row.empty()) || before == L':' || after == L':'))
			{
				if (!row.empty() && row[0] != L'$')
				{
					const int number = std::stoi(row) - rows_up;
					if (number < 1) return L"";
					row = std::to_wstring(number);
				}
				if (before != L'!' && before != L':') result += sheet + L"!";
				result += column + row;
				i = end;
				continue;
			}
		}
		result += formula.substr(i, end - i);
		i = end;
	}
	return result;
}
// The formula that a calculated column is filled with. The file says only that there is one,
// so it is the one that most of the column's cells have.
std::wstring FEAT11::columnFormula(const CellRangeRef& cells, int column) const
{
	const size_t index_sheet = m_global_info ? m_global_info->current_sheet : 0;
	if (index_sheet < 1 || index_sheet > m_global_info->sheets_info.size()) return L"";

	GlobalWorkbookInfo::_sheet_info& sheet = m_global_info->sheets_info[index_sheet - 1];

	bool plain = !sheet.name.empty() && !(sheet.name[0] >= L'0' && sheet.name[0] <= L'9');
	std::wstring name;
	for (size_t i = 0; i < sheet.name.size(); ++i)
	{
		if (!isNameChar(sheet.name[i]) || sheet.name[i] == L'$' || sheet.name[i] == L'?' || sheet.name[i] == L'\\') plain = false;
		name += sheet.name[i];
		if (sheet.name[i] == L'\'') name += L'\'';
	}
	std::wstring letters, digits;
	if (!plain || splitReference(name, letters, digits)) name = L"'" + name + L"'";

	std::map<std::wstring, int> found;
	for (auto it = sheet.mapRows.lower_bound(cells.getRowFirst()); it != sheet.mapRows.end() && it->first <= cells.getRowLast(); ++it)
	{
		auto cell = it->second.mapCells.find(cells.getColumnFirst() + column);
		if (cell == it->second.mapCells.end()) continue;

		CELL* content = dynamic_cast<CELL*>(cell->second.get());
		FORMULA* formula = content && !content->elements_.empty() ? dynamic_cast<FORMULA*>(content->elements_.front().get()) : nullptr;
		if (!formula || formula->m_ArrayFormula || formula->m_TableFormula) continue;

		std::wstring text;
		int count = 1;
		if (ShrFmla* shared = dynamic_cast<ShrFmla*>(formula->m_SharedFormula.get()))
		{
			text	= shared->formula.getAssembledFormula();
			count	= shared->ref_.getRowLast() - shared->ref_.getRowFirst() + 1;
		}
		else if (Formula* own = dynamic_cast<Formula*>(formula->m_Formula.get()))
		{
			text = own->formula.getAssembledFormula();
		}
		if (!text.empty()) text = moveFormula(text, it->first - cells.getRowFirst(), name);
		if (!text.empty()) found[text] += count;
	}
	std::wstring result;
	int most = 0;
	for (auto it = found.begin(); it != found.end(); ++it)
	{
		if (it->second > most) { most = it->second; result = it->first; }
	}
	return result;
}
int FEAT11::serialize(std::wostream & strm, size_t index)
{
	FeatHdr11 * feature = dynamic_cast<FeatHdr11*>(m_FeatHdr11.get());

	Feature11		*feature11	= dynamic_cast<Feature11*>(m_arFEAT[index].m_Feature.get());
	Feature12		*feature12	= dynamic_cast<Feature12*>(m_arFEAT[index].m_Feature.get());

	SORTDATA12		*sort		= dynamic_cast<SORTDATA12*>(m_arFEAT[index].m_SORTDATA12.get());

	if (feature12 && !feature11)
	{
		feature11 = &feature12->feature11;
	}
	
	List12BlockLevel			*block_level = NULL;
	List12TableStyleClientInfo	*table_style = NULL;
	List12DisplayName			*display_name = NULL;

	for (size_t i = 0; i < m_arFEAT[index].m_arList12.size(); i++)
	{
		List12* list_prop = dynamic_cast<List12*>(m_arFEAT[index].m_arList12[i].get());
		if (!list_prop) continue;

		if (!block_level)	block_level		= dynamic_cast<List12BlockLevel*>			(list_prop->rgbList12.get());
		if (!table_style)	table_style		= dynamic_cast<List12TableStyleClientInfo*>	(list_prop->rgbList12.get());
		if (!display_name)	display_name	= dynamic_cast<List12DisplayName*>			(list_prop->rgbList12.get());
	}
//----------------------------------------------------------------------------------------------------------------------------------
	std::wstring display, comment;
	if (display_name)
	{
		display = display_name->stListName.value();
		comment	= display_name->stListComment.value();
	}
	CP_XML_WRITER(strm)
	{
		CP_XML_NODE(L"table")
		{
			CP_XML_ATTR(L"xmlns", L"http://schemas.openxmlformats.org/spreadsheetml/2006/main");	

			if (feature11)
			{
				if (display.empty()) display = feature11->rgbFeat.rgbName.value();

				CP_XML_ATTR(L"id",				feature11->rgbFeat.idList);
				CP_XML_ATTR(L"name",			feature11->rgbFeat.rgbName.value());
				CP_XML_ATTR(L"displayName",		display);
				CP_XML_ATTR(L"ref",				feature11->sqref);

				if (feature11->rgbFeat.crwHeader < 1 )
				{//ZXC_5693030.xls marker_mc.xls
					CP_XML_ATTR(L"headerRowCount",	0); 
				}
				if (feature11->rgbFeat.crwTotals > 0)
				{
					CP_XML_ATTR(L"totalsRowCount",	feature11->rgbFeat.crwTotals);
				}
				else if (!feature11->rgbFeat.fShownTotalRow)
				{
					CP_XML_ATTR(L"totalsRowShown",	0);
				}
				if (feature11->rgbFeat.fShowInsertRow)		CP_XML_ATTR(L"insertRow", 1);
				if (feature11->rgbFeat.fInsertRowInsCells)	CP_XML_ATTR(L"insertRowShift", 1);
				if (feature11->rgbFeat.fPublished)			CP_XML_ATTR(L"published", 1);
				
				if (!comment.empty()) 
					CP_XML_ATTR(L"comment", comment);

				if (block_level)
				{
					if (!block_level->stHeader.value().empty())	CP_XML_ATTR(L"headerRowCellStyle", block_level->stHeader.value());
					if (!block_level->stData.value().empty())	CP_XML_ATTR(L"dataCellStyle", block_level->stData.value());
					if (!block_level->stAgg.value().empty())	CP_XML_ATTR(L"totalsRowCellStyle", block_level->stAgg.value());

					if (block_level->dxfHeader.dxfId_ >= 0)			CP_XML_ATTR(L"headerRowDxfId", block_level->dxfHeader.dxfId_);
					if (block_level->dxfData.dxfId_ >= 0)			CP_XML_ATTR(L"dataDxfId", block_level->dxfData.dxfId_);
					if (block_level->dxfAgg.dxfId_ >= 0)			CP_XML_ATTR(L"totalsRowDxfId", block_level->dxfAgg.dxfId_);
					if (block_level->dxfBorder.dxfId_ >= 0)			CP_XML_ATTR(L"tableBorderDxfId", block_level->dxfBorder.dxfId_);
					if (block_level->dxfHeaderBorder.dxfId_ >= 0)	CP_XML_ATTR(L"headerRowBorderDxfId", block_level->dxfHeaderBorder.dxfId_);
					if (block_level->dxfAggBorder.dxfId_ >= 0)		CP_XML_ATTR(L"totalsRowBorderDxfId", block_level->dxfAggBorder.dxfId_);	
				}
				// The cells with data, without the names and the totals
				CellRangeRef cells(feature11->sqref);
				CellRef last(cells.getRowLast() - (int)feature11->rgbFeat.crwTotals, cells.getColumnLast(), true, true);

				if (feature11->rgbFeat.fAutoFilter)
				{
					CP_XML_NODE(L"autoFilter")
					{
						CP_XML_ATTR(L"ref", CellRangeRef(cells.getTopLeftCell(), last).toString());

						std::map<int, FilterColumn> columns;
						for (size_t i = 0; i < feature11->rgbFeat.arFieldData.size(); i++)
						{
							Feat11FieldDataItem* field = dynamic_cast<Feat11FieldDataItem*>(feature11->rgbFeat.arFieldData[i].get());
							if (!field) continue;

							if (field->AutoFilter.cbAutoFilter > 0 && field->AutoFilter.cbAutoFilter < 2080)
								columns[(int)i].filter = &field->AutoFilter.recAutoFilter;
							if (field->fAutoFilterHidden)
								columns[(int)i].hidden = true;
						}
						for (size_t i = 0; i < m_arFEAT[index].m_arAutoFilter12.size(); i++)
						{
							AutoFilter12* filter = dynamic_cast<AutoFilter12*>(m_arFEAT[index].m_arAutoFilter12[i].get());
							if (filter) columns[filter->iEntry].newer.push_back(filter);
						}
						for (auto it = columns.begin(); it != columns.end(); ++it)
						{
							it->second.serialize(CP_XML_STREAM(), it->first);
						}
					}
				}
				if (sort)
				{
					sort->serialize(CP_XML_STREAM());
				}
				cells = CellRangeRef(CellRef(cells.getRowFirst() + (int)feature11->rgbFeat.crwHeader, cells.getColumnFirst(), true, true), last);

				CP_XML_NODE(L"tableColumns")
				{
					CP_XML_ATTR(L"count", feature11->rgbFeat.arFieldData.size());
					for (size_t i = 0; i < feature11->rgbFeat.arFieldData.size(); i++)
					{
						Feat11FieldDataItem* field = dynamic_cast<Feat11FieldDataItem*>(feature11->rgbFeat.arFieldData[i].get());
						if(!field) continue;

						CP_XML_NODE(L"tableColumn")
						{
							CP_XML_ATTR(L"id", field->idField);
							CP_XML_ATTR(L"name", field->strCaption.value());

							if (!field->strTotal.value().empty())
								CP_XML_ATTR(L"totalsRowLabel", field->strTotal.value());	
							
							if (field->dxfFmtAgg.bExist && field->dxfFmtAgg.dxfId_ >= 0)
							{
								CP_XML_ATTR(L"totalsRowDxfId", field->dxfFmtAgg.dxfId_);  
							}
							if (field->dxfFmtInsertRow.bExist && field->dxfFmtInsertRow.dxfId_ >= 0)
							{
								CP_XML_ATTR(L"dataDxfId", field->dxfFmtInsertRow.dxfId_);  
							}
							switch(field->ilta)
							{
							case 0x00000000: break;
							case 0x00000001: CP_XML_ATTR(L"totalsRowFunction", L"average");	break;
							case 0x00000002: CP_XML_ATTR(L"totalsRowFunction", L"count");	break;
							case 0x00000003: CP_XML_ATTR(L"totalsRowFunction", L"countNums"); break;
							case 0x00000004: CP_XML_ATTR(L"totalsRowFunction", L"max");		break;
							case 0x00000005: CP_XML_ATTR(L"totalsRowFunction", L"min");		break;
							case 0x00000006: CP_XML_ATTR(L"totalsRowFunction", L"sum");		break;
							case 0x00000007: CP_XML_ATTR(L"totalsRowFunction", L"stdDev");	break;
							case 0x00000008: CP_XML_ATTR(L"totalsRowFunction", L"var");		break;
							case 0x00000009: CP_XML_ATTR(L"totalsRowFunction", L"custom");	break;
							}
							const std::wstring calculated = field->fmla.bFmlaExist ? field->fmla.fmla.getAssembledFormula() :
								(field->fAutoCreateCalcCol ? columnFormula(cells, (int)i) : L"");
							if (!calculated.empty())
							{
								CP_XML_NODE(L"calculatedColumnFormula")
								{
									CP_XML_STREAM() << XmlUtils::EncodeXmlString(calculated);
								}
							}
							if (field->fLoadTotalFmla)
							{
								CP_XML_NODE(L"totalsRowFormula")
								{
									if (field->fLoadTotalArray)
									{
										CP_XML_ATTR(L"array", 1);
										CP_XML_STREAM() << XmlUtils::EncodeXmlString(field->totalArrayFmla.getAssembledFormula());
									}
									else 
										CP_XML_STREAM() << XmlUtils::EncodeXmlString(field->totalFmla.getAssembledFormula());
								}
							}
						}
					}
				}
			}

			if (table_style)
			{
				CP_XML_NODE(L"tableStyleInfo")
				{
					CP_XML_ATTR(L"name",			table_style->stListStyleName.value());	
					CP_XML_ATTR(L"showFirstColumn", table_style->fFirstColumn);	
					CP_XML_ATTR(L"showLastColumn",	table_style->fLastColumn);	
					CP_XML_ATTR(L"showRowStripes",	table_style->fRowStripes);	
					CP_XML_ATTR(L"showColumnStripes", table_style->fColumnStripes);	
				}
			}
		}
	}
	return 0;
}
} // namespace XLS

