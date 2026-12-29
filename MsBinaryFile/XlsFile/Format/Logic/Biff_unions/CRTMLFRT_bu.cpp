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

#include "CRTMLFRT.h"

#include <cstring>
#include "../Biff_records/CrtMlFrt.h"
#include "../Biff_records/CrtMlFrtContinue.h"

namespace XLS
{


CRTMLFRT::CRTMLFRT()
{
}


CRTMLFRT::~CRTMLFRT()
{
}


BaseObjectPtr CRTMLFRT::clone()
{
	return BaseObjectPtr(new CRTMLFRT(*this));
}


// CRTMLFRT = CrtMlFrt *CrtMlFrtContinue
const bool CRTMLFRT::loadContent(BinProcessor& proc)
{
	if(!proc.mandatory<CrtMlFrt>())
	{
		return false;
	}
	m_CrtMlFrt = elements_.back(); elements_.pop_back();

	std::string sChain;
	size_t nSize = 0;
	if (CrtMlFrt* pFirst = dynamic_cast<CrtMlFrt*>(m_CrtMlFrt.get()))
	{
		sChain	= pFirst->chain_;
		nSize	= pFirst->cbXmltkChain;
	}

	proc.repeated<CrtMlFrtContinue>(0, 0);
	for (const BaseObjectPtr& pItem : elements_)
	{
		if (CrtMlFrtContinue* pRest = dynamic_cast<CrtMlFrtContinue*>(pItem.get()))
			sChain += pRest->chain_;
	}
	elements_.clear();

	if (sChain.size() >= nSize)
		ReadChain(sChain.substr(0, nSize));

	return true;
}

void CRTMLFRT::ReadChain(const std::string& sChain)
{
	const auto Get = [&](size_t nPos, size_t nBytes)
	{
		unsigned long long nValue = 0;
		for (size_t i = 0; i < nBytes && nPos + i < sChain.size(); ++i)
			nValue |= (unsigned long long)(unsigned char)sChain[nPos + i] << (8 * i);
		return nValue;
	};

	size_t nPos = 4; // version, unused, parent
	while (nPos + 4 <= sChain.size())
	{
		const unsigned int	nType	= (unsigned int)Get(nPos, 1);
		const _UINT16		nTag	= (_UINT16)Get(nPos + 2, 2);
		const size_t		nValue	= nPos + 4;
		size_t				nSize	= 0;

		switch (nType)
		{
			case 0:		// end
			case 1:		// start
				break;
			case 2:		// yes or no
				nSize = 2;
				m_mapNumbers.insert(std::make_pair(nTag, (double)Get(nValue, 1)));
				break;
			case 3:
			{
				nSize = 12;
				const unsigned long long nBits = Get(nValue + 4, 8);
				double dValue = 0;
				memcpy(&dValue, &nBits, sizeof(dValue));
				m_mapNumbers.insert(std::make_pair(nTag, dValue));
			}break;
			case 4:
				nSize = 4;
				m_mapNumbers.insert(std::make_pair(nTag, (double)(int)Get(nValue, 4)));
				break;
			case 5:		// text
			{
				const size_t nCount = (size_t)Get(nValue, 4);
				if (nCount > (sChain.size() - nPos) / 2) return;

				nSize = 4 + 2 * nCount;
				std::wstring sValue;
				for (size_t i = 0; i < nCount; ++i)
					sValue += (wchar_t)Get(nValue + 4 + 2 * i, 2);
				m_mapStrings.insert(std::make_pair(nTag, sValue));
			}break;
			case 6:		// a word of a list
				nSize = 2;
				m_mapNumbers.insert(std::make_pair(nTag, (double)Get(nValue, 2)));
				break;
			case 7:		// a stream
				nSize = 4 + (size_t)Get(nValue, 4);
				if (nSize <= sChain.size() - nValue)
					m_mapStreams.insert(std::make_pair(nTag, sChain.substr(nValue + 4, nSize - 4)));
				break;
			default:
				return;
		}
		if (nSize > sChain.size() - nValue) return;
		nPos = nValue + nSize;
	}
}

bool CRTMLFRT::GetNumber(const std::vector<BaseObjectPtr>& arRecords, Setting eSetting, double& dValue)
{
	for (const BaseObjectPtr& pItem : arRecords)
	{
		const CRTMLFRT* pRecord = dynamic_cast<const CRTMLFRT*>(pItem.get());
		if (!pRecord) continue;

		const auto pFind = pRecord->m_mapNumbers.find(eSetting);
		if (pFind != pRecord->m_mapNumbers.end())
		{
			dValue = pFind->second;
			return true;
		}
	}
	return false;
}

bool CRTMLFRT::GetString(const std::vector<BaseObjectPtr>& arRecords, Setting eSetting, std::wstring& sValue)
{
	for (const BaseObjectPtr& pItem : arRecords)
	{
		const CRTMLFRT* pRecord = dynamic_cast<const CRTMLFRT*>(pItem.get());
		if (!pRecord) continue;

		const auto pFind = pRecord->m_mapStrings.find(eSetting);
		if (pFind != pRecord->m_mapStrings.end())
		{
			sValue = pFind->second;
			return true;
		}
	}
	return false;
}
bool CRTMLFRT::GetStream(const std::vector<BaseObjectPtr>& arRecords, Setting eSetting, std::string& sValue)
{
	for (const BaseObjectPtr& pItem : arRecords)
	{
		const CRTMLFRT* pRecord = dynamic_cast<const CRTMLFRT*>(pItem.get());
		if (!pRecord) continue;

		const auto pFind = pRecord->m_mapStreams.find(eSetting);
		if (pFind != pRecord->m_mapStreams.end())
		{
			sValue = pFind->second;
			return true;
		}
	}
	return false;
}

} // namespace XLS

