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

#include "RevisionData.h"
#include "../../DesktopEditor/common/Types.h"

#include <algorithm>

namespace DocFileFormat
{
	RevisionData::~RevisionData()
	{
		RELEASEOBJECT( Changes );
	}

	RevisionData::RevisionData():
	Dttm(), Isbt(0), Type(NoRevision), Changes(nullptr), RsidDel(0), RsidProp(0), Rsid(0)
	{
		this->Changes = new std::vector<SinglePropertyModifier>();
	}

	RevisionData::RevisionData( CharacterPropertyExceptions* chpx ) : Dttm(), Isbt(0), Type(NoRevision), Changes(nullptr), RsidDel(0), RsidProp(0), Rsid(0)
	{
		Changes = new std::vector<SinglePropertyModifier>();

		if (!chpx) return;
		if (!chpx->grpprl)
			return;

		const auto isSet = [](const SinglePropertyModifier& sprm) { return sprm.argumentsSize > 0 && sprm.Arguments[0] != 0; };

		bool inserted = false, deleted = false;
		RevisionMark deletedMark;

		for ( std::vector<SinglePropertyModifier>::iterator iter = chpx->grpprl->begin(); iter != chpx->grpprl->end(); iter++ )
		{
			switch ( (int)iter->OpCode )
			{
				case sprmOldCFRMark:
				case sprmCFRMark:
				{
					inserted = isSet( *iter );
				}break;
				case sprmOldCFStrikeRM:
				case sprmCFRMarkDel:
				{
					deleted = isSet( *iter );
				}break;
				case sprmOldCIbstRMark:
				case sprmCIbstRMark:
				{
					InsertedMark.Isbt = FormatUtils::BytesToInt16( iter->Arguments, 0, iter->argumentsSize );
				}break;
				case sprmCIbstRMarkDel:
				{
					deletedMark.Isbt = FormatUtils::BytesToInt16( iter->Arguments, 0, iter->argumentsSize );
				}break;
				case sprmOldCDttmRMark:
				case sprmCDttmRMark:
				{
					InsertedMark.Dttm = DateAndTime( iter->Arguments, 4 );
				}break;
				case sprmCDttmRMarkDel:
				{
					deletedMark.Dttm = DateAndTime( iter->Arguments, 4 );
				}break;
				case sprmCRsidProp:
				{
					this->RsidProp = FormatUtils::BytesToInt32( iter->Arguments, 0, iter->argumentsSize );
				}break;
				case sprmCRsidText:
				{
					this->Rsid = FormatUtils::BytesToInt32( iter->Arguments, 0, iter->argumentsSize );
				}break;
				case sprmCRsidRMDel:
				{
					this->RsidDel = FormatUtils::BytesToInt32( iter->Arguments, 0, iter->argumentsSize );
				}break;
				default:
					break;
			}
		}

		std::vector<SinglePropertyModifier> later;
		IsChanged = Split( *chpx->grpprl, *Changes, later, ChangedMark );

		if ( deleted )
		{
			// Word 6 and 95 have one author for both
			const bool hasOwnMark = chpx->grpprl->end() != std::find_if( chpx->grpprl->begin(), chpx->grpprl->end(), []( const SinglePropertyModifier& sprm ) { return sprm.OpCode == sprmCIbstRMarkDel; } );
			const RevisionMark& mark = hasOwnMark ? deletedMark : InsertedMark;

			Type = Deleted;
			Isbt = mark.Isbt;
			Dttm = mark.Dttm;
			WasInserted = inserted;
		}
		else if ( inserted )
		{
			Type = Inserted;
			Isbt = InsertedMark.Isbt;
			Dttm = InsertedMark.Dttm;
		}
		else if ( IsChanged )
		{
			Type = Changed;
			Isbt = ChangedMark.Isbt;
			Dttm = ChangedMark.Dttm;
		}
	}

	bool RevisionData::Split( const std::vector<SinglePropertyModifier>& properties, std::vector<SinglePropertyModifier>& before, std::vector<SinglePropertyModifier>& after, RevisionMark& mark )
	{
		const auto isMark = []( const SinglePropertyModifier& sprm )
		{
			switch ( (int)sprm.OpCode )
			{
			case sprmCPropRMark1:
			case sprmCPropRMark2:
			case sprmPPropRMark:
			case sprmPPropRMark90:
			case sprmSPropRMark1:
			case sprmSPropRMark2:
			case sprmTPropRMark:
				return sprm.argumentsSize >= 7;
			default:
				return false;
			}
		};
		before.clear();
		after.clear();

		std::vector<SinglePropertyModifier>::const_reverse_iterator found = std::find_if( properties.rbegin(), properties.rend(), isMark );
		if ( found == properties.rend() || found->Arguments[0] == 0 ) return false;

		mark.Isbt = FormatUtils::BytesToInt16( found->Arguments, 1, found->argumentsSize );
		mark.Dttm = DateAndTime( found->Arguments + 3, 4 );

		before.assign( properties.begin(), found.base() - 1 );
		after.assign( found.base(), properties.end() );
		before.erase( std::remove_if( before.begin(), before.end(), isMark ), before.end() );
		return true;
	}
}
