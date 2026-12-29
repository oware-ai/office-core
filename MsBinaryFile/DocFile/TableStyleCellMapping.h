/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include "PropertiesMapping.h"

namespace DocFileFormat
{
	// Writes the row and cell properties of a table style or of one of its conditions: w:trPr and w:tcPr
	class TableStyleCellMapping : public PropertiesMapping
	{
	public:
		explicit TableStyleCellMapping( XMLTools::CStringXmlWriter* pWriter ) : PropertiesMapping( pWriter ) {}

		void Write( const std::vector<SinglePropertyModifier>& arProps )
		{
			static const std::pair<int, const wchar_t*> arBorders[] =
			{
				{ sprmTCellBrcTopStyle, L"w:top" },			{ sprmTCellBrcLeftStyle, L"w:left" },
				{ sprmTCellBrcBottomStyle, L"w:bottom" },		{ sprmTCellBrcRightStyle, L"w:right" },
				{ sprmTCellBrcInsideHStyle, L"w:insideH" },	{ sprmTCellBrcInsideVStyle, L"w:insideV" },
				{ sprmTCellBrcTL2BRStyle, L"w:tl2br" },		{ sprmTCellBrcTR2BLStyle, L"w:tr2bl" }
			};
			static const wchar_t* arAlign[] = { L"top", L"center", L"bottom" };

			XMLTools::XMLElement tcPr( L"w:tcPr" ), tcBorders( L"w:tcBorders" ), trPr( L"w:trPr" );

			for ( const auto& border : arBorders )
			{
				const SinglePropertyModifier* pProp = find( arProps, border.first, 8 );
				if ( !pProp ) continue;

				BorderCode oCode( pProp->Arguments, 8 );
				XMLTools::XMLElement oBorder( border.second );
				appendBorderAttributes( &oCode, &oBorder );
				tcBorders.AppendChild( oBorder );
			}
			if ( tcBorders.GetChildCount() > 0 ) tcPr.AppendChild( tcBorders );

			if ( const SinglePropertyModifier* pProp = find( arProps, sprmTCellShdStyle, 10 ) )
				appendShading( &tcPr, ShadingDescriptor( pProp->Arguments, pProp->argumentsSize ) );

			if ( const SinglePropertyModifier* pProp = find( arProps, sprmTCellNoWrapStyle, 1 ) )
				appendFlagElement( &tcPr, *pProp, L"noWrap", true );

			appendMargins( &tcPr, arProps );

			if ( const SinglePropertyModifier* pProp = find( arProps, sprmTCellFitTextStyle, 1 ) )
				appendFlagElement( &tcPr, *pProp, L"tcFitText", true );

			const SinglePropertyModifier* pAlign = find( arProps, sprmTCellVertAlignStyle, 1 );
			if ( pAlign && pAlign->Arguments[0] < 3 )
				appendValueElement( &tcPr, L"vAlign", std::wstring( arAlign[pAlign->Arguments[0]] ), true );

			if ( const SinglePropertyModifier* pProp = find( arProps, sprmTFCantSplit, 1 ) )
				appendFlagElement( &trPr, *pProp, L"cantSplit", true );
			if ( const SinglePropertyModifier* pProp = find( arProps, sprmTTableHeader, 1 ) )
				appendFlagElement( &trPr, *pProp, L"tblHeader", true );

			if ( trPr.GetChildCount() > 0 ) m_pXmlWriter->WriteString( trPr.GetXMLString() );
			if ( tcPr.GetChildCount() > 0 ) m_pXmlWriter->WriteString( tcPr.GetXMLString() );
		}

	private:
		// The last one counts
		static const SinglePropertyModifier* find( const std::vector<SinglePropertyModifier>& arProps, int nCode, int nMinSize )
		{
			for ( auto it = arProps.rbegin(); it != arProps.rend(); ++it )
			{
				if ( (int)it->OpCode == nCode && it->argumentsSize >= nMinSize ) return &*it;
			}
			return nullptr;
		}
		void appendMargins( XMLTools::XMLElement* pParent, const std::vector<SinglePropertyModifier>& arProps )
		{
			static const std::pair<int, const wchar_t*> arSides[] = { { 0x01, L"top" }, { 0x02, L"left" }, { 0x04, L"bottom" }, { 0x08, L"right" } };

			XMLTools::XMLElement tcMar( L"w:tcMar" );
			for ( const auto& side : arSides )
			{
				for ( auto it = arProps.rbegin(); it != arProps.rend(); ++it )
				{
					if ( (int)it->OpCode != sprmTCellPaddingStyle || it->argumentsSize < 6 || !( it->Arguments[2] & side.first ) ) continue;

					appendDxaElement( &tcMar, side.second, FormatUtils::IntToWideString( FormatUtils::BytesToInt16( it->Arguments, 4, it->argumentsSize ) ), true );
					break;
				}
			}
			if ( tcMar.GetChildCount() > 0 ) pParent->AppendChild( tcMar );
		}
	};
}
