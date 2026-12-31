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

#include "PAGESETUP.h"

#include "../Biff_records/Header.h"
#include "../Biff_records/Footer.h"
#include "../Biff_records/HCenter.h"
#include "../Biff_records/VCenter.h"
#include "../Biff_records/LeftMargin.h"
#include "../Biff_records/RightMargin.h"
#include "../Biff_records/TopMargin.h"
#include "../Biff_records/BottomMargin.h"
#include "../Biff_records/Pls.h"
#include "../Biff_records/Continue.h"
#include "../Biff_records/Setup.h"
#include "../Biff_records/HeaderFooter.h" 
#include "../Biff_records/HorizontalPageBreaks.h"
#include "../Biff_records/VerticalPageBreaks.h"

namespace XLS
{
	PAGESETUP::PAGESETUP() {}
	PAGESETUP::~PAGESETUP() {}

	class Parenthesis_PAGESETUP_1 : public ABNFParenthesis
	{
		BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_PAGESETUP_1)
	public:
		BaseObjectPtr clone()
		{
			return BaseObjectPtr(new Parenthesis_PAGESETUP_1(*this));
		}

		const bool loadContent(BinProcessor& proc)
		{
			//?????????
			//if(!proc.mandatory(Pls(proc.getParent())))
			//{
			return false;
			//}
			//proc.repeated<Continue>(0, 0);
			return true;
		};
	};



	BaseObjectPtr PAGESETUP::clone()
	{
		return BaseObjectPtr(new PAGESETUP(*this));
	}


	// PAGESETUP = Header Footer HCenter VCenter [LeftMargin] [RightMargin] [TopMargin] [BottomMargin] [Pls *Continue] Setup
	const bool PAGESETUP::loadContent(BinProcessor& proc)
	{
		while (true)
		{
			CFRecordType::TypeId type = proc.getNextRecordType();

			if (type == rt_NONE)
			{
				proc.SkipRecord();
				continue; //file(6).xls
				//break;
			}

			switch (type)
			{
			case rt_Header:
			{
				if (proc.optional<Header>())
				{
					m_Header = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_Footer:
			{
				if (proc.optional<Footer>())
				{
					m_Footer = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_HCenter:
			{
				if (proc.optional<HCenter>())
				{
					m_HCenter = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_VCenter:
			{
				if (proc.optional<VCenter>())
				{
					m_VCenter = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_BottomMargin:	proc.optional<BottomMargin>();		break;
			case rt_TopMargin:		proc.optional<TopMargin>();			break;
			case rt_LeftMargin:		proc.optional<LeftMargin>();		break;
			case rt_RightMargin:	proc.optional<RightMargin>();		break;

			case rt_HorizontalPageBreaks: proc.optional<HorizontalPageBreaks>(); break;
			case rt_VerticalPageBreaks: proc.optional<VerticalPageBreaks>(); break;
			
			case rt_Pls:
				{
					if (proc.optional<Pls>())
					{
						m_Pls = elements_.back();
						elements_.pop_back();
					}
				}break;
			case rt_Setup:
			{
				if (proc.optional<Setup>())
				{
					m_Setup = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_HeaderFooter:
			{
				if (proc.optional<HeaderFooter>())
				{
					m_HeaderFooter = elements_.back();
					elements_.pop_back();
				}
			}break;
			default:
				return true;
		}
	}
	return true;
}

const bool PAGESETUP::saveContent(BinProcessor& proc)
{
	if(m_Header != nullptr)
		proc.mandatory(*m_Header);
	else
		proc.mandatory<Header>();
	if(m_Footer != nullptr)
		proc.mandatory(*m_Footer);
	else
		proc.mandatory<Footer>();
	if(m_HCenter != nullptr)
		proc.mandatory(*m_HCenter);
	else
		proc.mandatory<HCenter>();
	if(m_VCenter != nullptr)
		proc.mandatory(*m_VCenter);
	else
		proc.mandatory<VCenter>();

	if(m_LeftMargin != nullptr)
		proc.mandatory(*m_LeftMargin);
	if(m_RightMargin != nullptr)
		proc.mandatory(*m_RightMargin);
	if(m_TopMargin != nullptr)
		proc.mandatory(*m_TopMargin);
	if(m_BottomtMargin != nullptr)
		proc.mandatory(*m_BottomtMargin);

	if(m_Setup != nullptr)
		proc.mandatory(*m_Setup);
	else
		proc.mandatory<Setup>();
	return true;
}

int PAGESETUP::serialize(std::wostream & stream)
{
	return serialize(stream, L"", chart_sheet);
}

int PAGESETUP::serialize(std::wostream & stream, const std::wstring & prefix, bool chart)
{
	if (elements_.empty() && !m_Setup && !m_Header && !m_Footer) return 0;
	
	Setup * setup = dynamic_cast<Setup*>(m_Setup.get());

	double top = 1, bottom = 1, left = 0.75, right = 0.75; // when the file does not say otherwise
	for (const BaseObjectPtr& margin : elements_)
	{
		if (TopMargin* value = dynamic_cast<TopMargin*>(margin.get()))			top		= value->num.data.value;
		if (BottomMargin* value = dynamic_cast<BottomMargin*>(margin.get()))	bottom	= value->num.data.value;
		if (LeftMargin* value = dynamic_cast<LeftMargin*>(margin.get()))		left	= value->num.data.value;
		if (RightMargin* value = dynamic_cast<RightMargin*>(margin.get()))		right	= value->num.data.value;
	}

	CP_XML_WRITER(stream)    
	{
		if (!prefix.empty()) // it comes first in a chart
			serialize_header_footer(stream, prefix);

		CP_XML_NODE(prefix + L"pageMargins")
		{
			CP_XML_ATTR(prefix.empty() ? L"left" : L"l",	STR::double2short(left));
			CP_XML_ATTR(prefix.empty() ? L"right" : L"r",	STR::double2short(right));
			CP_XML_ATTR(prefix.empty() ? L"top" : L"t",	STR::double2short(top));
			CP_XML_ATTR(prefix.empty() ? L"bottom" : L"b",	STR::double2short(bottom));
			CP_XML_ATTR(L"header",	STR::double2short(setup ? setup->numHdr.data.value : 0.5));
			CP_XML_ATTR(L"footer",	STR::double2short(setup ? setup->numFtr.data.value : 0.5));
		}
		if (setup)
			serialize_setup(stream, prefix, chart);

		if (prefix.empty())
			serialize_header_footer(stream, prefix);
	}
	return 0;
}

void PAGESETUP::serialize_setup(std::wostream & stream, const std::wstring & prefix, bool chart)
{
	Setup * setup = dynamic_cast<Setup*>(m_Setup.get());
	if (!setup) return;

	const bool fit = !chart && ((setup->iFitWidth != 1 && setup->iFitWidth < 32768) || (setup->iFitHeight != 1 && setup->iFitHeight < 32768));
	const bool cells = !chart && (setup->fLeftToRight || setup->fNotes || setup->iErrors != 0);

	if (setup->fNoPls && !fit && !cells && setup->iPageStart == 1 && !setup->fUsePage && !setup->fNoColor && !setup->fDraft)
		return;

	CP_XML_WRITER(stream)
	{
		CP_XML_NODE(prefix + L"pageSetup")
		{
			if (false == setup->fNoPls) // these are not set as long as the sheet has no printer
			{
				CP_XML_ATTR(L"paperSize", setup->iPaperSize);
				if (!chart && setup->iScale >= 10 && setup->iScale <= 400)
					CP_XML_ATTR(L"scale", setup->iScale);
				if (!setup->fNoOrient)
					CP_XML_ATTR(L"orientation", setup->fPortrait ? L"portrait" : L"landscape");

				if (setup->iRes != 600)
					CP_XML_ATTR(L"horizontalDpi", setup->iRes);
				if (setup->iVRes != 600)
					CP_XML_ATTR(L"verticalDpi", setup->iVRes);

				if (setup->iCopies > 1)
					CP_XML_ATTR(L"copies", setup->iCopies);
			}
			if (setup->iPageStart != 1)
				CP_XML_ATTR(L"firstPageNumber", static_cast<_UINT32>(static_cast<_INT32>(setup->iPageStart))); // negative numbers as Excel writes them
			if (setup->fUsePage)
				CP_XML_ATTR(L"useFirstPageNumber", true);
			if (setup->fNoColor)
				CP_XML_ATTR(L"blackAndWhite", true);
			if (setup->fDraft)
				CP_XML_ATTR(L"draft", true);

			if (!chart)
			{
				// 0 is as many pages as needed
				if (setup->iFitWidth != 1 && setup->iFitWidth < 32768)
					CP_XML_ATTR(L"fitToWidth", setup->iFitWidth);
				if (setup->iFitHeight != 1 && setup->iFitHeight < 32768)
					CP_XML_ATTR(L"fitToHeight", setup->iFitHeight);
				if (setup->fLeftToRight)
					CP_XML_ATTR(L"pageOrder", L"overThenDown");
				if (setup->fNotes)
					CP_XML_ATTR(L"cellComments", setup->fEndNotes ? L"atEnd" : L"asDisplayed");

				switch (setup->iErrors)
				{
				case 1:	CP_XML_ATTR(L"errors", L"blank");	break;
				case 2:	CP_XML_ATTR(L"errors", L"dash");	break;
				case 3:	CP_XML_ATTR(L"errors", L"NA");		break;
				}
			}
		}
	}
}

void PAGESETUP::serialize_header_footer(std::wostream & stream, const std::wstring & prefix)
{
	Header			*header		= dynamic_cast<Header*>(m_Header.get());
	Footer			*footer		= dynamic_cast<Footer*>(m_Footer.get());
	HeaderFooter	*settings	= dynamic_cast<HeaderFooter*>(m_HeaderFooter.get());

	const std::pair<std::wstring, std::wstring> texts[] =
	{
		{ L"oddHeader",		header		? header->ast.value()				: std::wstring() },
		{ L"oddFooter",		footer		? footer->ast.value()				: std::wstring() },
		{ L"evenHeader",	settings	? settings->strHeaderEven.value()	: std::wstring() },
		{ L"evenFooter",	settings	? settings->strFooterEven.value()	: std::wstring() },
		{ L"firstHeader",	settings	? settings->strHeaderFirst.value()	: std::wstring() },
		{ L"firstFooter",	settings	? settings->strFooterFirst.value()	: std::wstring() }
	};
	bool empty = !settings || (!settings->fHFDiffOddEven && !settings->fHFDiffFirst && settings->fHFScaleWithDoc && settings->fHFAlignMargins);
	for (const auto& text : texts)
		empty = empty && text.second.empty();

	if (empty) return;

	CP_XML_WRITER(stream)
	{
		CP_XML_NODE(prefix + L"headerFooter")
		{
			if (settings && settings->fHFDiffOddEven)	CP_XML_ATTR(L"differentOddEven", 1);
			if (settings && settings->fHFDiffFirst)		CP_XML_ATTR(L"differentFirst", 1);
			if (settings && !settings->fHFScaleWithDoc)	CP_XML_ATTR(L"scaleWithDoc", 0);
			if (settings && !settings->fHFAlignMargins)	CP_XML_ATTR(L"alignWithMargins", 0);

			for (const auto& text : texts)
			{
				if (text.second.empty()) continue;

				CP_XML_NODE(prefix + text.first)
				{
					CP_XML_CONTENT(STR::escape_ST_Xstring(text.second));
				}
			}
		}
	}
}
} // namespace XLS

