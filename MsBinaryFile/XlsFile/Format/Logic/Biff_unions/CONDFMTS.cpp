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

#include "CONDFMTS.h"
#include "CONDFMT.h"
#include "CONDFMT12.h"

#include "../Biff_records/CFEx.h"
#include "../Biff_records/CF12.h"
#include "../Biff_records/CF.h"
#include "../Biff_records/CondFmt.h"
#include "../Biff_records/CondFmt12.h"

namespace XLS
{


CONDFMTS::CONDFMTS()
{
}


CONDFMTS::~CONDFMTS()
{
}


class Parenthesis_CONDFMTS_1: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_CONDFMTS_1)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_CONDFMTS_1(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		return proc.optional<CONDFMT>() ||
				proc.optional<CONDFMT12>();
	};
};

class Parenthesis_CONDFMTS_2: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_CONDFMTS_2)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_CONDFMTS_2(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		if(!proc.mandatory<CFEx>())
		{
			return false;
		}
		CellRef ref;
		CF12 cf (ref);
		proc.optional(cf); 
		return true;
	};
};



BaseObjectPtr CONDFMTS::clone()
{
	return BaseObjectPtr(new CONDFMTS(*this));
}


// CONDFMTS = *(CONDFMT / CONDFMT12) *(CFEx [CF12])
const bool CONDFMTS::loadContent(BinProcessor& proc)
{
	bool res = false;
	
	int count = proc.repeated<Parenthesis_CONDFMTS_1>(0, 0);
	if (count > 0) res = true;
	while(count > 0)
	{
		m_arCONDFMT.insert(m_arCONDFMT.begin(), elements_.back());
		elements_.pop_back();
		count--;
	}

	count = proc.repeated<Parenthesis_CONDFMTS_2>(0, 0);
	if (count > 0) res = true;
	
	while(!elements_.empty())
	{
		if (elements_.front()->get_type() == typeCFEx)
		{
			_data_ex data_ex;
			data_ex.ex = elements_.front();
			m_arCFEx.push_back(data_ex);
		}
		else
		{
			if (!m_arCFEx.empty())
				m_arCFEx.back().cf12 = elements_.front();
		}
		elements_.pop_front();
	}
//----------------------------------------------------------------------------
	for (size_t i = 0 ; i < m_arCFEx.size(); i++)
	{
		CFEx * cfEx = dynamic_cast<CFEx *>(m_arCFEx[i].ex.get());
		if (!cfEx) continue;

		CF12 * cf12 = cfEx->fIsCF12 ? dynamic_cast<CF12 *>(m_arCFEx[i].cf12.get()) : NULL;

		for (size_t j = 0 ; j < m_arCONDFMT.size(); j++)
		{
			CONDFMT		* format	= dynamic_cast<CONDFMT *>(m_arCONDFMT[j].get());
			CONDFMT12	* format12	= dynamic_cast<CONDFMT12 *>(m_arCONDFMT[j].get());
			CondFmt		* condFmt	= format ? dynamic_cast<CondFmt *>(format->m_CondFmt.get()) : NULL;
			CondFmt12	* condFmt12	= format12 ? dynamic_cast<CondFmt12 *>(format12->m_CondFmt12.get()) : NULL;

			if (condFmt && condFmt->nID == cfEx->nID)
			{
				if (cf12)
				{// a further rule for the same cells: the fourth and later ones, and kinds that older programs don't know
					cf12->rgce1.set_base_ref(condFmt->getLocation());
					cf12->rgce2.set_base_ref(condFmt->getLocation());
					cf12->fmlaActive.set_base_ref(condFmt->getLocation());

					format->m_arCF.push_back(m_arCFEx[i].cf12);
				}
				else if (!cfEx->fIsCF12 && cfEx->content.icf < format->m_arCF.size())
				{// the rest of a rule
					CF * cf = dynamic_cast<CF *>(format->m_arCF[cfEx->content.icf].get());
					if (cf) cf->m_CFEx = m_arCFEx[i].ex;
				}
				break;
			}
			if (condFmt12 && cf12 && condFmt12->mainCF.nID == cfEx->nID)
			{
				format12->m_arCF12.push_back(m_arCFEx[i].cf12);
				break;
			}
		}
	}
	return res;
}

const bool CONDFMTS::saveContent(BinProcessor& proc)
{
    for(auto i : m_arCONDFMT)
        if(i != nullptr)
            proc.mandatory(*i);
    for(auto i : m_arCFEx)
    {
        if(i.ex != nullptr)
            proc.mandatory(*i.ex);
        if(i.cf12 != nullptr)
            proc.mandatory(*i.cf12);
    }
    return true;
}

void CONDFMTS::append(const CONDFMTS& other)
{
	m_arCONDFMT.insert(m_arCONDFMT.end(), other.m_arCONDFMT.begin(), other.m_arCONDFMT.end());
	m_arCFEx.insert(m_arCFEx.end(), other.m_arCFEx.begin(), other.m_arCFEx.end());
}

int CONDFMTS::serialize(std::wostream & stream)
{
	if (m_arCONDFMT.empty()) return 0;

	for (size_t i = 0 ; i < m_arCONDFMT.size(); i++)
	{
		if (!m_arCONDFMT[i]) continue;
		m_arCONDFMT[i]->serialize(stream);
	}

	return 0;
}
} // namespace XLS

