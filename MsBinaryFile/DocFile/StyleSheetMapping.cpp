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


#include "StyleSheetMapping.h"
#include "BuiltInStyleNames.h"
#include "TableStyleCellMapping.h"

namespace DocFileFormat
{
    std::map<std::wstring, std::wstring>	  StyleSheetMapping::m_mapStyleId;
    NSCriticalSection::CRITICAL_SECTION_SMART StyleSheetMapping::m_mapStyleIdLock;

	StyleSheetMapping::StyleSheetMapping( ConversionContext* ctx ) : AbstractOpenXmlMapping( new XMLTools::CStringXmlWriter() )
	{
		_ctx = ctx;
		m_document = _ctx->_doc;

		for (size_t i = 0; i < 157; ++i)
			mapCheckReservedNames.insert(std::make_pair(StyleIdentifierMap[i], 0));
	}

	/*========================================================================================================*/

	StyleSheetMapping::~StyleSheetMapping()
	{
		RELEASEOBJECT( m_pXmlWriter );
	}

	/*========================================================================================================*/

	void StyleSheetMapping::Apply( IVisitable* visited )
	{
		StyleSheet* sheet = static_cast<StyleSheet*>( visited );

		this->_ctx->_docx->RegisterStyleSheet();

		//start the document
        m_pXmlWriter->WriteNodeBegin( L"w:styles", TRUE );

		//write namespaces
        m_pXmlWriter->WriteAttribute( L"xmlns:w", OpenXmlNamespaces::WordprocessingML );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE, FALSE );

		//document defaults
        m_pXmlWriter->WriteNodeBegin( L"w:docDefaults" );
		writeRunDefaults( sheet );
		writeParagraphDefaults( sheet );
        m_pXmlWriter->WriteNodeEnd( L"w:docDefaults" );

		writeLatentStyles( sheet );

		//write the default styles
		if ( (sheet->Styles->size() < 12) || (sheet->Styles->at( 11 ) == nullptr ))
		{
			//NormalTable
			writeNormalTableStyle();
		}
		int count_styles = 0;
		for ( size_t i = 0; i < sheet->Styles->size(); ++i)
		{
			StyleSheetDescription* style = sheet->Styles->at(i);
			if (!style) continue;

			count_styles++;
			
			if (count_styles > 4080) // TODO - skip/remap equal styles
				break;

			m_pXmlWriter->WriteNodeBegin(L"w:style", true);

			m_pXmlWriter->WriteAttribute(L"w:type", FormatUtils::MapValueToWideString(style->stk, &StyleKindMap[0][0], 5, 10));

			// the default styles have fixed numbers: Normal, Default Paragraph Font, Normal Table and No List
			const int sti = (int)style->sti;
			if (sti == 0 || sti == 65 || sti == 105 || sti == 107)
			{
				m_pXmlWriter->WriteAttribute(L"w:default", L"1");
			}
			else if (style->sti == User)
			{
				m_pXmlWriter->WriteAttribute(L"w:customStyle", L"1");
			}
			m_pXmlWriter->WriteAttribute(L"w:styleId", FormatUtils::XmlEncode(MakeStyleId(style)));
			m_pXmlWriter->WriteNodeEnd(L"", true, false);

			std::wstring sAliases;
			std::wstring sName = FormatUtils::XmlEncode(getStyleName(style), true);
			m_pXmlWriter->WriteNodeBegin(L"w:name", true);
			if (style->sti == StyleIdentifier::Normal)
				m_pXmlWriter->WriteAttribute(L"w:val", L"Normal");
			else
			{
				std::size_t pos = sName.find(L",");
				if (pos != std::wstring::npos)
				{
					sAliases = sName.substr(pos + 1);
					sName = sName.substr(0, pos);
				}
				m_pXmlWriter->WriteAttribute(L"w:val", sName);
			}
			m_pXmlWriter->WriteNodeEnd(L"", true);

			if (!sAliases.empty())
			{
				m_pXmlWriter->WriteNodeBegin(L"w:aliases", true);
				m_pXmlWriter->WriteAttribute(L"w:val", sAliases);
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			else
			if (style->sti == StyleIdentifier::Normal && sName != L"Normal") // ??? < sti < 159
			{
				m_pXmlWriter->WriteNodeBegin(L"w:aliases", true);
				m_pXmlWriter->WriteAttribute(L"w:val", sName);
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}

			if ((style->istdBase != 4095) && (style->istdBase < sheet->Styles->size()))
			{
				m_pXmlWriter->WriteNodeBegin(L"w:basedOn", true);
				m_pXmlWriter->WriteAttribute(L"w:val", FormatUtils::XmlEncode(MakeStyleId(sheet->Styles->at(style->istdBase))));
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}

			if (style->istdNext < sheet->Styles->size())
			{
				m_pXmlWriter->WriteNodeBegin(L"w:next", true);
				m_pXmlWriter->WriteAttribute(L"w:val", FormatUtils::XmlEncode(MakeStyleId(sheet->Styles->at(style->istdNext))));
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}

			if (style->istdLink != 0 && style->istdLink < sheet->Styles->size()) // 0: not linked
			{
				m_pXmlWriter->WriteNodeBegin(L"w:link", true);
				m_pXmlWriter->WriteAttribute(L"w:val", FormatUtils::XmlEncode(MakeStyleId(sheet->Styles->at(style->istdLink))));
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			if (style->fAutoRedef)
			{
				m_pXmlWriter->WriteNodeBegin(L"w:autoRedefine", true);
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			if (style->fHidden)
			{
				m_pXmlWriter->WriteNodeBegin(L"w:hidden", true);
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			if (style->uiPriority > 0)
			{
				m_pXmlWriter->WriteNodeBegin(L"w:uiPriority", true);
				m_pXmlWriter->WriteAttribute(L"w:val", std::to_wstring(style->uiPriority));
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			const bool bOnlyOldHidden = style->fSemiHidden && style->fUnhideWhenUsed && IsHiddenForOldVersions(sti);

			if (style->fSemiHidden && !bOnlyOldHidden)
			{
				m_pXmlWriter->WriteNodeBegin(L"w:semiHidden", true);
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			if (style->fUnhideWhenUsed && !bOnlyOldHidden)
			{
				m_pXmlWriter->WriteNodeBegin(L"w:unhideWhenUsed", true);
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			if (style->fQFormat)
			{
				m_pXmlWriter->WriteNodeBegin(L"w:qFormat", true);
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			if (style->fLocked)
			{
				m_pXmlWriter->WriteNodeBegin(L"w:locked", true);
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			if (style->rsid > 0)
			{
				m_pXmlWriter->WriteNodeBegin(L"w:rsid", true);
				m_pXmlWriter->WriteAttribute(L"w:val", FormatUtils::IntToFormattedWideString(style->rsid, L"%08X"));
				m_pXmlWriter->WriteNodeEnd(L"", true);
			}
			//write paragraph properties
			if (style->papx != nullptr)
			{
				bool isBidi = false;
				ParagraphPropertiesMapping* ppMappingnew = new ParagraphPropertiesMapping(m_pXmlWriter, _ctx, m_document, nullptr, isBidi, false);
				style->papx->Convert(ppMappingnew);
				RELEASEOBJECT(ppMappingnew);
			}

			//write character properties
			if (style->chpx != nullptr)
			{
				RevisionData rev;
				rev.Type = NoRevision;
				CharacterPropertiesMapping* cpMapping = new CharacterPropertiesMapping(m_pXmlWriter, m_document, &rev, style->papx, true, false);
				style->chpx->Convert(cpMapping);
				RELEASEOBJECT(cpMapping);
			}
			//write table properties
			if (style->tapx != nullptr)
			{
				std::vector<short> tableGrid;
				TablePropertiesMapping* tpMapping = new TablePropertiesMapping(m_pXmlWriter, sheet, &tableGrid, false);
				style->tapx->Convert(tpMapping);
				RELEASEOBJECT(tpMapping);
			}
			if (style->stk == table_style)
			{
				writeConditionalFormatting(sheet, style);
			}
			m_pXmlWriter->WriteNodeEnd(L"w:style");
		}

        m_pXmlWriter->WriteNodeEnd( L"w:styles" );

		this->_ctx->_docx->StyleSheetXML = std::wstring( m_pXmlWriter->GetXmlString() );
	}

	/*========================================================================================================*/

	/// Generates a style id for custom style names or returns the build-in identifier for build-in styles.
	std::wstring StyleSheetMapping::MakeStyleId( StyleSheetDescription* std )
	{
		std::wstring ret;

		if ( std != nullptr )
		{
			if ( ( std->sti != User ) && ( std->sti != Null ) )
			{
				//use the identifier
				if ( std->sti < 159 )
				{
					ret = std::wstring( StyleIdentifierMap[std->sti] );
				}
				else
				{
					ret = FormatUtils::IntToWideString( std->sti );
				}
			}
			else
			{
				//if no identifier is set, use the unique id.
				std::map<std::wstring, std::wstring>::const_iterator findResult = m_mapStyleId.find(std->xstzName);
				if( findResult != m_mapStyleId.end() )
				{
					ret = findResult->second;
				}
				else
				{
					//generate new
					m_mapStyleIdLock.Enter();
					int nIndex = m_mapStyleId.size();
                    ret = L"UserStyle_" + FormatUtils::IntToWideString( nIndex );
					std::pair< std::wstring, std::wstring > p( std->xstzName, ret);
					m_mapStyleId.insert(p);
					m_mapStyleIdLock.Leave();
				}
			}
		}

		return ret;
	}

	/*========================================================================================================*/

	void StyleSheetMapping::writeRunDefaults( StyleSheet* sheet )
	{
		if ((sheet->stshi) && (!sheet->stshi->rgftcStandardChpStsh.empty()))
		{
			m_pXmlWriter->WriteNodeBegin( L"w:rPrDefault" );
			m_pXmlWriter->WriteNodeBegin( L"w:rPr" );

			//write default fonts
			m_pXmlWriter->WriteNodeBegin( L"w:rFonts", TRUE );

			FontFamilyName* ffnAscii = static_cast<FontFamilyName*>( m_document->FontTable->operator [] ( sheet->stshi->rgftcStandardChpStsh[0] ) );
			if (ffnAscii)
				m_pXmlWriter->WriteAttribute( L"w:ascii", FormatUtils::XmlEncode(ffnAscii->xszFtn, true));

			FontFamilyName* ffnAsia = static_cast<FontFamilyName*>( m_document->FontTable->operator [] ( sheet->stshi->rgftcStandardChpStsh[1] ) );
			if (ffnAsia)
				m_pXmlWriter->WriteAttribute( L"w:eastAsia", FormatUtils::XmlEncode(ffnAsia->xszFtn, true));

			FontFamilyName* ffnAnsi = static_cast<FontFamilyName*>( m_document->FontTable->operator [] ( sheet->stshi->rgftcStandardChpStsh[2] ) );
			if (ffnAnsi)
				m_pXmlWriter->WriteAttribute( L"w:hAnsi", FormatUtils::XmlEncode(ffnAnsi->xszFtn, true));

			FontFamilyName* ffnComplex = static_cast<FontFamilyName*>( m_document->FontTable->operator [] ( sheet->stshi->rgftcStandardChpStsh[3] ) );
			if (ffnComplex)
				m_pXmlWriter->WriteAttribute( L"w:cs", FormatUtils::XmlEncode(ffnComplex->xszFtn, true));

			m_pXmlWriter->WriteNodeEnd( L"", TRUE, FALSE );
			m_pXmlWriter->WriteNodeEnd( L"w:rFonts" );

			std::wstring langcode = m_document->m_lcidConverter.get_wstring(m_document->FIB->m_FibBase.lid);

			m_pXmlWriter->WriteNodeBegin( L"w:lang", TRUE );
			m_pXmlWriter->WriteAttribute( L"w:val", langcode);
			m_pXmlWriter->WriteNodeEnd( L"", TRUE, FALSE );
			m_pXmlWriter->WriteNodeEnd( L"w:lang" );

			m_pXmlWriter->WriteNodeEnd( L"w:rPr" );
			m_pXmlWriter->WriteNodeEnd( L"w:rPrDefault" );
		}
	}

	/*========================================================================================================*/

	void StyleSheetMapping::writeLatentStyles( StyleSheet* sheet )
	{
		if ( !sheet->stshi || sheet->stshi->mpstilsd.empty() ) return;

		const std::vector<LSD>& arStyles = sheet->stshi->mpstilsd;

		m_pXmlWriter->WriteNodeBegin( L"w:latentStyles", TRUE );
		m_pXmlWriter->WriteAttribute( L"w:defLockedState", L"0" );
		m_pXmlWriter->WriteAttribute( L"w:defUIPriority", L"99" );
		m_pXmlWriter->WriteAttribute( L"w:defSemiHidden", L"0" );
		m_pXmlWriter->WriteAttribute( L"w:defUnhideWhenUsed", L"0" );
		m_pXmlWriter->WriteAttribute( L"w:defQFormat", L"0" );
		m_pXmlWriter->WriteAttribute( L"w:count", FormatUtils::IntToWideString( (int)arStyles.size() ) );
		m_pXmlWriter->WriteNodeEnd( L"", TRUE, FALSE );

		for ( int sti = 0; sti < (int)arStyles.size() && sti < BuiltInStyleCount; ++sti )
		{
			const LSD& style = arStyles[sti];
			const bool bOnlyOldHidden = style.fSemiHidden && style.fUnhideWhenUsed && IsHiddenForOldVersions( sti );
			const bool bSemiHidden = style.fSemiHidden && !bOnlyOldHidden;
			const bool bUnhideWhenUsed = style.fUnhideWhenUsed && !bOnlyOldHidden;

			if ( !style.fLocked && !bSemiHidden && !bUnhideWhenUsed && !style.fQFormat && style.iPriority == 99 ) continue;

			m_pXmlWriter->WriteNodeBegin( L"w:lsdException", TRUE );
			m_pXmlWriter->WriteAttribute( L"w:name", BuiltInStyleNames[sti] );
			if ( style.fLocked )		m_pXmlWriter->WriteAttribute( L"w:locked", L"1" );
			if ( style.iPriority != 99 )	m_pXmlWriter->WriteAttribute( L"w:uiPriority", FormatUtils::IntToWideString( style.iPriority ) );
			if ( bSemiHidden )			m_pXmlWriter->WriteAttribute( L"w:semiHidden", L"1" );
			if ( bUnhideWhenUsed )		m_pXmlWriter->WriteAttribute( L"w:unhideWhenUsed", L"1" );
			if ( style.fQFormat )		m_pXmlWriter->WriteAttribute( L"w:qFormat", L"1" );
			m_pXmlWriter->WriteNodeEnd( L"", TRUE );
		}
		m_pXmlWriter->WriteNodeEnd( L"w:latentStyles" );
	}

	void StyleSheetMapping::writeConditionalFormatting( StyleSheet* sheet, StyleSheetDescription* style )
	{
		static const std::pair<int, const wchar_t*> arConditions[] =
		{
			{ 0x0001, L"firstRow" },	{ 0x0002, L"lastRow" },		{ 0x0004, L"firstCol" },	{ 0x0008, L"lastCol" },
			{ 0x0010, L"band1Vert" },	{ 0x0020, L"band2Vert" },	{ 0x0040, L"band1Horz" },	{ 0x0080, L"band2Horz" },
			{ 0x0100, L"neCell" },		{ 0x0200, L"nwCell" },		{ 0x0400, L"seCell" },		{ 0x0800, L"swCell" }
		};
		// the properties for one condition are in one property that has the condition and a list of properties
		auto collect = []( const PropertyExceptions* pProps, int nCode, int nCondition )
		{
			std::vector<SinglePropertyModifier> arResult;
			if ( !pProps || !pProps->grpprl ) return arResult;

			for ( const SinglePropertyModifier& prop : *pProps->grpprl )
			{
				if ( (int)prop.OpCode != nCode || prop.argumentsSize <= 2 ) continue;
				if ( FormatUtils::BytesToUInt16( prop.Arguments, 0, prop.argumentsSize ) != nCondition ) continue;

				PropertyExceptions oInner( prop.Arguments + 2, prop.argumentsSize - 2, 0 );
				if ( oInner.grpprl ) arResult.insert( arResult.end(), oInner.grpprl->begin(), oInner.grpprl->end() );
			}
			return arResult;
		};
		if ( style->tapx && style->tapx->grpprl )
		{
			TableStyleCellMapping oCell( m_pXmlWriter );
			oCell.Write( *style->tapx->grpprl );
		}
		for ( const auto& condition : arConditions )
		{
			const std::vector<SinglePropertyModifier> arTable		= collect( style->tapx, sprmTCnf, condition.first );
			const std::vector<SinglePropertyModifier> arParagraph	= collect( style->papx, sprmPCnf, condition.first );
			const std::vector<SinglePropertyModifier> arCharacter	= collect( style->chpx, sprmCCnf, condition.first );

			if ( arTable.empty() && arParagraph.empty() && arCharacter.empty() ) continue;

			m_pXmlWriter->WriteNodeBegin( L"w:tblStylePr", TRUE );
			m_pXmlWriter->WriteAttribute( L"w:type", condition.second );
			m_pXmlWriter->WriteNodeEnd( L"", TRUE, FALSE );

			if ( !arParagraph.empty() )
			{
				ParagraphPropertyExceptions oProps( arParagraph );
				ParagraphPropertiesMapping oMapping( m_pXmlWriter, _ctx, m_document, nullptr, false, false );
				oProps.Convert( &oMapping );
			}
			if ( !arCharacter.empty() )
			{
				RevisionData oRevision;
				oRevision.Type = NoRevision;
				CharacterPropertyExceptions oProps( nullptr, 0, 0 );
				*oProps.grpprl = arCharacter;
				CharacterPropertiesMapping oMapping( m_pXmlWriter, m_document, &oRevision, nullptr, true, false );
				oProps.Convert( &oMapping );
			}
			if ( !arTable.empty() )
			{
				std::vector<short> arGrid;
				TablePropertyExceptions oProps( nullptr, 0, 0 );
				*oProps.grpprl = arTable;
				TablePropertiesMapping oMapping( m_pXmlWriter, sheet, &arGrid, false );
				oProps.Convert( &oMapping );

				TableStyleCellMapping oCell( m_pXmlWriter );
				oCell.Write( arTable );
			}
			m_pXmlWriter->WriteNodeEnd( L"w:tblStylePr" );
		}
	}

	/*========================================================================================================*/

	void StyleSheetMapping::writeParagraphDefaults( StyleSheet* sheet )
	{
		(void)sheet;
		//if there is no pPrDefault, Word will not used the default paragraph settings.
		//writing an empty pPrDefault will cause Word to load the default paragraph settings.
        m_pXmlWriter->WriteNodeBegin( L"w:pPrDefault" );

        m_pXmlWriter->WriteNodeEnd( L"w:pPrDefault" );
	}

	/*========================================================================================================*/

	/// Chooses the correct style name.
	/// Word 2007 needs the identifier instead of the stylename for translating it into the UI language.
	std::wstring StyleSheetMapping::getStyleName( StyleSheetDescription* std )
	{
		std::wstring id;
		std::wstring name;

		if ( std != nullptr )
		{
			name =  std->xstzName;

			if ( (int)std->sti >= 0 && (int)std->sti < BuiltInStyleCount )
			{
				// what follows the first comma are other names the user gave the style
				const size_t pos = name.find( L"," );
				name = BuiltInStyleNames[(int)std->sti] + ( pos != std::wstring::npos ? name.substr( pos ) : std::wstring() );
			}

			if ( ( std->sti != User ) && ( std->sti != Null ) )
			{
				//use the identifier
				if ( std->sti < 159 )
				{
					id = std::wstring( StyleIdentifierMap[std->sti] );
				}
				else
				{
					id = FormatUtils::IntToWideString( std->sti );
				}
			}
			else
			{
				std::map<std::wstring, std::wstring>::const_iterator findResult = m_mapStyleId.find(name);
				if (mapCheckReservedNames.find(name) != mapCheckReservedNames.end())
				{
					name += L"1";
				}
				if( findResult != m_mapStyleId.end() )
				{
					id = findResult->second;
				}
				else
				{
					//generate new
					m_mapStyleIdLock.Enter();
					int nIndex = m_mapStyleId.size();
                    id = L"UserStyle_" + FormatUtils::IntToWideString( nIndex );
					std::pair< std::wstring, std::wstring > p( name, id);
					m_mapStyleId.insert(p);
					m_mapStyleIdLock.Leave();
				}
			}
		}
		if (name.empty())
			name = id;

		return name;
	}

	/*========================================================================================================*/

	/// Writes the "NormalTable" default style
	void StyleSheetMapping::writeNormalTableStyle()
	{
        m_pXmlWriter->WriteNodeBegin( L"w:style", TRUE );

        m_pXmlWriter->WriteAttribute( L"w:type", L"table" );
        m_pXmlWriter->WriteAttribute( L"w:default", L"1" );
        m_pXmlWriter->WriteAttribute( L"w:styleId", L"TableNormal" );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE, FALSE );

        m_pXmlWriter->WriteNodeBegin( L"w:name", TRUE );
        m_pXmlWriter->WriteAttribute( L"w:val", L"Normal Table" );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeBegin( L"w:uiPriority", TRUE );
        m_pXmlWriter->WriteAttribute( L"w:val", L"99" );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeBegin( L"w:semiHidden", TRUE );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeBegin( L"w:unhideWhenUsed", TRUE );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeBegin( L"w:qFormat", TRUE );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeBegin( L"w:tblPr" );

        m_pXmlWriter->WriteNodeBegin( L"w:tblInd", TRUE );
        m_pXmlWriter->WriteAttribute( L"w:w", L"0" );
        m_pXmlWriter->WriteAttribute( L"w:type", L"dxa" );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeBegin( L"w:tblCellMar" );

        m_pXmlWriter->WriteNodeBegin( L"w:top", TRUE );
        m_pXmlWriter->WriteAttribute( L"w:w", L"0" );
        m_pXmlWriter->WriteAttribute( L"w:type", L"dxa" );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeBegin( L"w:left", TRUE );
        m_pXmlWriter->WriteAttribute( L"w:w", L"108" );
        m_pXmlWriter->WriteAttribute( L"w:type", L"dxa" );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeBegin( L"w:bottom", TRUE );
        m_pXmlWriter->WriteAttribute( L"w:w", L"0" );
        m_pXmlWriter->WriteAttribute( L"w:type", L"dxa" );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeBegin( L"w:right", TRUE );
        m_pXmlWriter->WriteAttribute( L"w:w", L"108" );
        m_pXmlWriter->WriteAttribute( L"w:type", L"dxa" );
        m_pXmlWriter->WriteNodeEnd( L"", TRUE );

        m_pXmlWriter->WriteNodeEnd( L"w:tblCellMar" );
        m_pXmlWriter->WriteNodeEnd( L"w:tblPr" );
        m_pXmlWriter->WriteNodeEnd( L"w:style" );
	}
}
