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


#include "SettingsMapping.h"
#include "../../OOXML/Common/SchemaOrder.h"
#include "NumberingMapping.h"
#include "EmuValue.h"
#include "OfficeDrawing/DrawingGroup.h"
#include "OfficeDrawing/ShapeOptions.h"
#include "SectionPropertiesMapping.h"
#include "../../OfficeCryptReader/source/CryptTransform.h"

namespace DocFileFormat
{
	std::string DecodeBase64(const std::string & value)
	{
		int nLength = 0;
		unsigned char *pData = nullptr;
		std::string result;

		NSFile::CBase64Converter::Decode(value.c_str(), value.length(), pData, nLength);
		if (pData)
		{
			result = std::string((char*)pData, nLength);
			delete []pData; pData = nullptr;
		}
		return result;
	}
	std::wstring EncodeBase64(const std::string & value)
	{
		int nLength = 0;
		char *pData = nullptr;
		std::string result;

		NSFile::CBase64Converter::Encode((BYTE*)value.c_str(), value.length(), pData, nLength, NSBase64::B64_BASE64_FLAG_NOCRLF);
		if (pData)
		{
			result = std::string(pData, nLength);
			delete []pData; pData = nullptr;
		}
		return std::wstring(result.begin(), result.end());
	}
	SettingsMapping::SettingsMapping (ConversionContext* ctx):  PropertiesMapping(&m_oXmlWriter)
	{
		_ctx = ctx;
	}

	void SettingsMapping::Apply (IVisitable* visited)
	{
		WordDocumentProperties* dop = static_cast<WordDocumentProperties*>( visited );

		_ctx->_docx->RegisterSettings();

		//start w:settings
		m_oXmlWriter.WriteNodeBegin( L"w:settings",  TRUE );
		//write namespaces
		m_oXmlWriter.WriteAttribute( L"xmlns:w",  OpenXmlNamespaces::WordprocessingML );
		m_oXmlWriter.WriteAttribute( L"xmlns:v",  OpenXmlNamespaces::VectorML );
		m_oXmlWriter.WriteAttribute( L"xmlns:o",  OpenXmlNamespaces::Office );
		m_oXmlWriter.WriteAttribute( L"xmlns:m",  L"http://schemas.openxmlformats.org/officeDocument/2006/math" );
		m_oXmlWriter.WriteAttribute( L"xmlns:mc",  L"http://schemas.openxmlformats.org/markup-compatibility/2006" );
		m_oXmlWriter.WriteAttribute( L"xmlns:w14",  L"http://schemas.microsoft.com/office/word/2010/wordml" );
		m_oXmlWriter.WriteAttribute( L"xmlns:w15",  L"http://schemas.microsoft.com/office/word/2012/wordml" );
		m_oXmlWriter.WriteAttribute( L"mc:Ignorable",  L"w14 w15" );
		m_oXmlWriter.WriteNodeEnd( L"",  TRUE, FALSE );

		// what follows is put in the order of the schema at the end
		XMLTools::CStringXmlWriter oDocument;
		std::swap( oDocument, m_oXmlWriter );
		bool bProtected = false;

		if (_ctx->_doc->FIB->m_FibBase.fWriteReservation)
		{
			CRYPT::_ecmaWriteProtectData data;

			WideString* passw = static_cast<WideString*>(_ctx->_doc->AssocNames->operator[]( 17 ));			
			if (passw && !passw->empty())
			{
				CRYPT::ECMAWriteProtect protect;
				protect.SetCryptData(data);
				protect.SetPassword(*passw);

				protect.Generate();
				protect.GetCryptData(data);
			}

			m_oXmlWriter.WriteNodeBegin(L"w:writeProtection", TRUE);
			if (!data.saltValue.empty())
			{
				//m_oXmlWriter.WriteAttribute	( L"w:cryptProviderType", L"rsaAES");
				//m_oXmlWriter.WriteAttribute	( L"w:cryptAlgorithmSid", 14); //sha-512
				//m_oXmlWriter.WriteAttribute	( L"w:cryptAlgorithmType", L"typeAny");
				//m_oXmlWriter.WriteAttribute	( L"w:cryptAlgorithmClass", L"hash");

				m_oXmlWriter.WriteAttribute	( L"w:algorithmName", L"SHA-512");
				m_oXmlWriter.WriteAttribute	( L"w:spinCount", data.spinCount);
				m_oXmlWriter.WriteAttribute	( L"w:hashValue", EncodeBase64(data.hashValue));
				m_oXmlWriter.WriteAttribute	( L"w:saltValue", EncodeBase64(data.saltValue));				
			}
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE, TRUE );
			if (!data.saltValue.empty())
			{
				bProtected = true;
				m_oXmlWriter.WriteNodeBegin(L"w:documentProtection", TRUE);
					m_oXmlWriter.WriteAttribute(L"w:edit", L"readOnly");
					m_oXmlWriter.WriteAttribute(L"w:enforcement", L"1");
					m_oXmlWriter.WriteAttribute(L"w:cryptProviderType", L"rsaAES");
					m_oXmlWriter.WriteAttribute(L"w:cryptAlgorithmClass", L"hash");
					m_oXmlWriter.WriteAttribute(L"w:cryptAlgorithmType", L"typeAny");
					m_oXmlWriter.WriteAttribute(L"w:cryptAlgorithmSid", 14); //sha-512
					m_oXmlWriter.WriteAttribute(L"w:cryptSpinCount", data.spinCount);
					m_oXmlWriter.WriteAttribute(L"w:spinCount", data.spinCount);
					m_oXmlWriter.WriteAttribute(L"w:hash", EncodeBase64(data.hashValue));
					m_oXmlWriter.WriteAttribute(L"w:salt", EncodeBase64(data.saltValue));
				m_oXmlWriter.WriteNodeEnd(L"", TRUE, TRUE);
			}
		}
		//zoom
		m_oXmlWriter.WriteNodeBegin	( L"w:zoom",  TRUE );
		m_oXmlWriter.WriteAttribute	( L"w:percent",  FormatUtils::IntToWideString( dop->wScaleSaved > 0 ? dop->wScaleSaved : 100 ) );

		if ( dop->zkSaved != 0 )
		{
			m_oXmlWriter.WriteAttribute( L"w:val",  FormatUtils::MapValueToWideString( dop->zkSaved, &ZoomTypeMap[0][0], 4, 9 ) );
		}
		m_oXmlWriter.WriteNodeEnd( L"",  TRUE );

		if (dop->fDispBkSpSaved)
		{
			m_oXmlWriter.WriteNodeBegin	( L"w:displayBackgroundShape",  TRUE );
			m_oXmlWriter.WriteNodeEnd	( L"",  TRUE );
		}

		if (!bProtected)
		{
			writeProtection( dop );
		}
		writeDocumentFlags( dop );

		//embed system fonts
		if( !dop->fDoNotEmbedSystemFont )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:embedSystemFonts",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		//mirror margins
		if ( dop->fMirrorMargins )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:mirrorMargins",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		//evenAndOddHeaders 
		if ( dop->fFacingPages )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:evenAndOddHeaders",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		//proof state
        // whether the text was checked isn't written, the next program checks it again

		//stylePaneFormatFilter
		if ( dop->grfFmtFilter != 0 )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:stylePaneFormatFilter",  TRUE );
			m_oXmlWriter.WriteAttribute( L"w:val",  FormatUtils::IntToFormattedWideString( dop->grfFmtFilter, L"%04x" ) );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		//default tab stop
		m_oXmlWriter.WriteNodeBegin( L"w:defaultTabStop",  TRUE );
		m_oXmlWriter.WriteAttribute( L"w:val",  FormatUtils::IntToWideString( dop->dxaTab ) );
		m_oXmlWriter.WriteNodeEnd( L"",  TRUE );

		//drawing grid
		if( dop->dogrid != nullptr )
		{
			writeValue( L"drawingGridHorizontalSpacing", FormatUtils::IntToWideString( dop->dogrid->dxaGrid ) );
			writeValue( L"drawingGridVerticalSpacing", FormatUtils::IntToWideString( dop->dogrid->dyaGrid ) );

			m_oXmlWriter.WriteNodeBegin( L"w:displayHorizontalDrawingGridEvery",  TRUE );
			m_oXmlWriter.WriteAttribute( L"w:val",  FormatUtils::IntToWideString( dop->dogrid->dxGridDisplay ) );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );

			m_oXmlWriter.WriteNodeBegin( L"w:displayVerticalDrawingGridEvery",  TRUE );
			m_oXmlWriter.WriteAttribute( L"w:val",  FormatUtils::IntToWideString( dop->dogrid->dyGridDisplay ) );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );

			if ( !dop->dogrid->fFollowMargins )
			{
				m_oXmlWriter.WriteNodeBegin( L"w:doNotUseMarginsForDrawingGridOrigin",  TRUE );
				m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
				writeValue( L"drawingGridHorizontalOrigin", FormatUtils::IntToWideString( dop->dogrid->xaGrid ) );
				writeValue( L"drawingGridVerticalOrigin", FormatUtils::IntToWideString( dop->dogrid->yaGrid ) );
			}
		}

		//typography
		if ( dop->doptypography != nullptr )
		{
			if ( !dop->doptypography->fKerningPunct )
			{
				m_oXmlWriter.WriteNodeBegin( L"w:noPunctuationKerning",  TRUE );
				m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
			}
            {
                m_oXmlWriter.WriteNodeBegin(L"w:characterSpacingControl", TRUE);

                const wchar_t* spacingValue = L"doNotCompress";

                switch(dop->doptypography->iJustification)
                {
                case 1:
                    spacingValue = L"compressPunctuation";
                    break;
                case 2:
                    spacingValue = L"compressPunctuationAndJapaneseKana";
                    break;
                default: break;
                }

                m_oXmlWriter.WriteAttribute(L"w:val", spacingValue);
                m_oXmlWriter.WriteNodeEnd(L"", TRUE);
            }
		}

		writeNoteSettings( dop );

		writeCompatibilitySettings( dop );

		writeRsidList();
		writeVariables();
		writeMathSettings( dop );
		writeThemeSettings();
		writeShapeDefaults();

		const std::wstring sSettings = OOX::SchemaOrder::Sort( L"w:settings", m_oXmlWriter.GetXmlString() );
		std::swap( oDocument, m_oXmlWriter );
		m_oXmlWriter.WriteString( sSettings );

		//close w:settings
		m_oXmlWriter.WriteNodeEnd( L"w:settings" );

		this->_ctx->_docx->SettingsXML = std::wstring( m_oXmlWriter.GetXmlString() ); 
	}

	void SettingsMapping::appendNoteSettings(XMLTools::XMLElement& oNotePr, short nPosition, short nFormat, short nStart, short nRestart)
	{
		appendValueElement( &oNotePr, L"pos", FormatUtils::MapValueToWideString( nPosition, &NotePositionMap[0][0], 4, 12 ), true );
		appendValueElement( &oNotePr, L"numFmt", NumberingMapping::GetNumberFormatWideString( nFormat ), true );

		if ( nStart != 0 )
		{
			appendValueElement( &oNotePr, L"numStart", FormatUtils::IntToWideString( nStart ), true );
		}
		if ( nRestart > 0 && nRestart < 3 )
		{
			appendValueElement( &oNotePr, L"numRestart", FormatUtils::MapValueToWideString( nRestart, &FootnoteRestartCodeMap[0][0], 3, 11 ), true );
		}
	}

	void SettingsMapping::writeFlag(const wchar_t* sName, bool bValue)
	{
		if ( bValue ) m_oXmlWriter.WriteString( std::wstring( L"<w:" ) + sName + L"/>" );
	}

	void SettingsMapping::writeValue(const wchar_t* sName, const std::wstring& sValue)
	{
		m_oXmlWriter.WriteString( std::wstring( L"<w:" ) + sName + L" w:val=\"" + FormatUtils::XmlEncode( sValue, true ) + L"\"/>" );
	}

	std::wstring SettingsMapping::getStyleId(int istd)
	{
		const StyleSheet* pStyles = _ctx->_doc->Styles;
		if ( !pStyles || istd < 0 || istd >= (int)pStyles->Styles->size() || !pStyles->Styles->at( istd ) ) return L"";

		return StyleSheetMapping::MakeStyleId( pStyles->Styles->at( istd ) );
	}

	void SettingsMapping::writeDocumentFlags(const WordDocumentProperties* dop)
	{
		writeFlag( L"removePersonalInformation",		dop->fFilterPrivacy );
		writeFlag( L"removeDateAndTime",				dop->fFilterDttm );
		writeFlag( L"printPostScriptOverText",			dop->fPrintPostScriptOverText );
		writeFlag( L"printFractionalCharacterWidth",	dop->fPrintFractionalWidth );
		writeFlag( L"printFormsData",					dop->fPrintFormData );
		writeFlag( L"embedTrueTypeFonts",				dop->fEmbedFonts );
		writeFlag( L"saveSubsetFonts",					dop->fSubsetFonts );
		writeFlag( L"saveFormsData",					dop->fSaveFormData );
		writeFlag( L"gutterAtTop",						dop->iGutterPos != 0 );
		writeFlag( L"hideSpellingErrors",				dop->fHideSpelling );
		writeFlag( L"hideGrammaticalErrors",			dop->fHideGrammar );
		writeFlag( L"linkStyles",						dop->fLinkStyles );
		writeFlag( L"trackRevisions",					dop->fRevMarking );
		writeFlag( L"doNotShadeFormData",				!dop->fShadeFormData );

		if ( dop->bHasLayoutFlags )
		{
			writeFlag( L"alignBordersAndEdges",			dop->fSnapBorder );
			writeFlag( L"bordersDoNotSurroundHeader",	!dop->fIncludeHeader );
			writeFlag( L"bordersDoNotSurroundFooter",	!dop->fIncludeFooter );
		}
		if ( dop->fAutoHyphen )
		{
			writeFlag( L"autoHyphenation", true );
		}
		writeFlag( L"doNotHyphenateCaps", !dop->fHyphCapitals );
		if ( dop->cConsecHypLim != 0 )
		{
			writeValue( L"consecutiveHyphenLimit", FormatUtils::IntToWideString( dop->cConsecHypLim ) );
		}
		if ( dop->dxaHotZ != 360 )
		{
			writeValue( L"hyphenationZone", FormatUtils::IntToWideString( dop->dxaHotZ ) );
		}

		std::wstring sStyle = dop->istdClickTypePara > 0 ? getStyleId( dop->istdClickTypePara ) : L"";
		if ( !sStyle.empty() ) writeValue( L"clickAndTypeStyle", sStyle );

		if ( dop->doptypography )
		{
			writeFlag( L"printTwoOnOne",				dop->doptypography->f2on1 );
			writeFlag( L"strictFirstAndLastChars",		dop->doptypography->fJapaneseUseLevel2 );

			static const wchar_t* arLanguages[] = { L"ja-JP", L"zh-CN", L"ko-KR", L"zh-TW" };
			const int nLanguage = dop->doptypography->iCustomKsu;
			if ( dop->doptypography->iLevelOfKinsoku == 2 && nLanguage >= 1 && nLanguage <= 4 )
			{
				// the characters the user doesn't want at the end and at the start of a line
				const std::pair<const wchar_t*, std::wstring> arRules[] =
				{
					{ L"w:noLineBreaksAfter", dop->doptypography->rgxchLPunct.substr( 0, (std::max)( 0, (int)dop->doptypography->cchLeadingPunct ) ) },
					{ L"w:noLineBreaksBefore", dop->doptypography->rgxchFPunct.substr( 0, (std::max)( 0, (int)dop->doptypography->cchFollowingPunct ) ) }
				};
				for ( const auto& rule : arRules )
				{
					if ( rule.second.empty() ) continue;
					m_oXmlWriter.WriteNodeBegin( rule.first, TRUE );
					m_oXmlWriter.WriteAttribute( L"w:lang", arLanguages[nLanguage - 1] );
					m_oXmlWriter.WriteAttribute( L"w:val", FormatUtils::XmlEncode( rule.second, true ) );
					m_oXmlWriter.WriteNodeEnd( L"", TRUE );
				}
			}
		}
		if ( dop->bHasDop2002 )
		{
			writeFlag( L"doNotValidateAgainstSchema",	!dop->fValidateXML );
			writeFlag( L"saveInvalidXml",				dop->fSaveIfInvalidXML );
			writeFlag( L"doNotDemarcateInvalidXml",		!dop->fShowXMLErrors );
			writeFlag( L"alwaysMergeEmptyNamespace",	dop->fAlwaysMergeEmptyNamespace );
			writeFlag( L"doNotEmbedSmartTags",			!dop->fEmbedFactoids );
			writeFlag( L"bookFoldPrinting",				dop->fFolioPrint && !dop->fReverseFolio );
			writeFlag( L"bookFoldRevPrinting",			dop->fReverseFolio );

			if ( dop->iFolioPages != 0 )
			{
				writeValue( L"bookFoldPrintingSheets", FormatUtils::IntToWideString( dop->iFolioPages ) );
			}
			sStyle = dop->istdTableDflt < 4095 ? getStyleId( dop->istdTableDflt ) : L"";
			if ( !sStyle.empty() ) writeValue( L"defaultTableStyle", sStyle );
		}
		if ( dop->bHasDop2003 )
		{
			writeFlag( L"autoFormatOverride",			dop->fAutoFmtOverride );
			writeFlag( L"styleLockTheme",				dop->fStyleLockTheme );
			writeFlag( L"styleLockQFSet",				dop->fStyleLockQFSet );
			writeFlag( L"ignoreMixedContent",			dop->fIgnoreMixedContent );
			writeFlag( L"alwaysShowPlaceholderText",	dop->fShowPlaceholderText );
		}
		if ( dop->bHasDop2007 )
		{
			writeFlag( L"doNotTrackMoves",				!dop->fRMTrackMoves );
			writeFlag( L"doNotTrackFormatting",			!dop->fRMTrackFormatting );
			writeFlag( L"doNotAutoCompressPictures",	!dop->fAutoCompressPictures );
			if ( dop->nStyleSort != 1 )
			{
				writeValue( L"stylePaneSortMethod", FormatUtils::IntToFormattedWideString( dop->nStyleSort, L"%04x" ) );
			}
		}
		writeFlag( L"doNotIncludeSubdocsInStats",		!dop->fWCFtnEdn );

		if ( dop->fDiscardImageData ) m_oXmlWriter.WriteString( L"<w14:discardImageEditingData/>" );
		if ( dop->nImageDPI != 220 )
		{
			m_oXmlWriter.WriteString( L"<w14:defaultImageDpi w14:val=\"" + FormatUtils::IntToWideString( dop->nImageDPI ) + L"\"/>" );
		}
	}

	void SettingsMapping::writeProtection(const WordDocumentProperties* dop)
	{
		static const wchar_t* arEdit[] = { L"trackedChanges", L"comments", L"forms", L"readOnly" };

		int nEdit = -1;
		bool bEnforced = false;
		bool bFormatting = false;

		if ( dop->bHasDop2003 )
		{
			// the kind is there for a protection that isn't in use, too
			nEdit = dop->fEnforceDocProt ? dop->iDocProtCur : -1;
			bEnforced = ( nEdit == 2 && dop->fProtEnabled ) || ( nEdit == 0 && dop->fLockRev ) || ( ( nEdit == 1 || nEdit == 3 ) && dop->fLockAtn );
			bFormatting = dop->fStyleLock;
		}
		if ( nEdit < 0 || !dop->bHasDop2003 )
		{
			if ( dop->fProtEnabled )	{ nEdit = 2; bEnforced = true; }
			else if ( dop->fLockAtn )	{ nEdit = 1; bEnforced = true; }
			else if ( dop->fLockRev )	{ nEdit = 0; bEnforced = true; }
		}

		const bool bEdit = nEdit >= 0 && nEdit <= 3;
		if ( !bEdit && !bFormatting ) return;

		m_oXmlWriter.WriteNodeBegin( L"w:documentProtection", TRUE );
		if ( bEdit )		m_oXmlWriter.WriteAttribute( L"w:edit", arEdit[nEdit] );
		if ( bFormatting )	m_oXmlWriter.WriteAttribute( L"w:formatting", L"1" );
		m_oXmlWriter.WriteAttribute( L"w:enforcement", bEnforced ? L"1" : L"0" );

		if ( dop->lKeyProtDoc != 0 )
		{
			// The password isn't in the file, only a key made from it. The hash is made from the text of that key
			const _UINT32 nKey = (_UINT32)dop->lKeyProtDoc;
			const _UINT32 nReversed = ( nKey >> 24 ) | ( ( nKey >> 8 ) & 0xFF00 ) | ( ( nKey << 8 ) & 0xFF0000 ) | ( nKey << 24 );

			CRYPT::_ecmaWriteProtectData data;
			CRYPT::ECMAWriteProtect protect;
			protect.SetCryptData( data );
			protect.SetPassword( FormatUtils::IntToFormattedWideString( (int)nReversed, L"%08X" ) );
			protect.Generate();
			protect.GetCryptData( data );

			m_oXmlWriter.WriteAttribute( L"w:cryptProviderType", L"rsaAES" );
			m_oXmlWriter.WriteAttribute( L"w:cryptAlgorithmClass", L"hash" );
			m_oXmlWriter.WriteAttribute( L"w:cryptAlgorithmType", L"typeAny" );
			m_oXmlWriter.WriteAttribute( L"w:cryptAlgorithmSid", L"14" ); // SHA-512
			m_oXmlWriter.WriteAttribute( L"w:cryptSpinCount", FormatUtils::IntToWideString( data.spinCount ) );
			m_oXmlWriter.WriteAttribute( L"w:hash", EncodeBase64( data.hashValue ) );
			m_oXmlWriter.WriteAttribute( L"w:salt", EncodeBase64( data.saltValue ) );
		}
		m_oXmlWriter.WriteNodeEnd( L"", TRUE );
	}

	void SettingsMapping::writeVariables()
	{
		const FileInformationBlock* fib = _ctx->_doc->FIB;
		std::vector<unsigned char> arData;
		if ( _ctx->_doc->nWordVersion > 0 || !_ctx->_doc->ReadTableData( fib->m_FibWord97.fcStwUser, fib->m_FibWord97.lcbStwUser, arData ) ) return;

		// a table with the names, then the values in the same order. Lengths are in characters
		size_t nPos = 0;
		auto readNumber = [&]( unsigned int& nValue )
		{
			if ( nPos + 2 > arData.size() ) return false;
			nValue = arData[nPos] | ( arData[nPos + 1] << 8 );
			nPos += 2;
			return true;
		};
		auto readText = [&]( std::wstring& sText )
		{
			unsigned int nLength = 0;
			if ( !readNumber( nLength ) || nPos + (size_t)nLength * 2 > arData.size() ) return false;
			sText = NSFile::CUtf8Converter::GetWStringFromUTF16( (unsigned short*)( arData.data() + nPos ), (LONG)nLength );
			nPos += (size_t)nLength * 2;
			return true;
		};
		unsigned int nMark = 0, nCount = 0, nExtra = 0;
		if ( !readNumber( nMark ) || nMark != 0xFFFF || !readNumber( nCount ) || !readNumber( nExtra ) ) return;

		std::vector<std::wstring> arNames;
		for ( unsigned int i = 0; i < nCount; ++i )
		{
			std::wstring sName;
			if ( !readText( sName ) ) return;
			nPos += nExtra;
			arNames.push_back( sName );
		}
		std::wstring sVariables;
		for ( const std::wstring& sName : arNames )
		{
			std::wstring sValue;
			if ( !readText( sValue ) ) break;
			sVariables += L"<w:docVar w:name=\"" + FormatUtils::XmlEncode( sName, true ) + L"\" w:val=\"" + FormatUtils::XmlEncode( sValue, true ) + L"\"/>";
		}
		if ( !sVariables.empty() ) m_oXmlWriter.WriteString( L"<w:docVars>" + sVariables + L"</w:docVars>" );
	}

	void SettingsMapping::writeMathSettings(const WordDocumentProperties* dop)
	{
		if ( !dop->bHasDop2007 ) return;

		static const wchar_t* arBreak[]		= { L"before", L"after", L"repeat" };
		static const wchar_t* arBreakSub[]	= { L"--", L"+-", L"-+" };
		static const wchar_t* arAlign[]		= { L"centerGroup", L"center", L"left", L"right" };

		const unsigned int nFlags = dop->nMathFlags;
		const unsigned int nBreak = nFlags & 3, nBreakSub = ( nFlags >> 2 ) & 3, nAlign = ( nFlags >> 4 ) & 7;

		std::wstring sFont = L"Cambria Math";
		if ( _ctx->_doc->FontTable && dop->nMathFont < _ctx->_doc->FontTable->Data.size() )
		{
			const FontFamilyName* pFont = dynamic_cast<FontFamilyName*>( _ctx->_doc->FontTable->Data[dop->nMathFont] );
			if ( pFont && !pFont->xszFtn.empty() ) sFont = pFont->xszFtn;
		}
		auto add = [&]( const wchar_t* sName, const std::wstring& sValue )
		{
			m_oXmlWriter.WriteString( std::wstring( L"<m:" ) + sName + L" m:val=\"" + FormatUtils::XmlEncode( sValue, true ) + L"\"/>" );
		};
		m_oXmlWriter.WriteString( L"<m:mathPr>" );
		add( L"mathFont",	sFont );
		add( L"brkBin",		arBreak[nBreak < 3 ? nBreak : 0] );
		add( L"brkBinSub",	arBreakSub[nBreakSub < 3 ? nBreakSub : 0] );
		add( L"smallFrac",	( nFlags & 0x0100 ) ? L"1" : L"0" );
		add( L"dispDef",	( nFlags & 0x1000 ) ? L"1" : L"0" );
		add( L"lMargin",	FormatUtils::IntToWideString( dop->nMathLeft ) );
		add( L"rMargin",	FormatUtils::IntToWideString( dop->nMathRight ) );
		add( L"defJc",		arAlign[nAlign >= 1 && nAlign <= 4 ? nAlign - 1 : 0] );
		if ( nFlags & 0x0800 )	add( L"wrapIndent", FormatUtils::IntToWideString( dop->nMathWrapIndent ) );
		else					m_oXmlWriter.WriteString( L"<m:wrapRight/>" );
		add( L"intLim",		( nFlags & 0x0200 ) ? L"undOvr" : L"subSup" );
		add( L"naryLim",	( nFlags & 0x0400 ) ? L"undOvr" : L"subSup" );
		m_oXmlWriter.WriteString( L"</m:mathPr>" );
	}

	void SettingsMapping::writeShapeDefaults()
	{
		OfficeArtContent* pArt = _ctx->_doc->GetOfficeArt();
		const DrawingGroup* pGroup = pArt ? pArt->GetDrawingGroup() : nullptr;
		const ShapeOptions* pOptions = pGroup ? pGroup->FirstChildWithType<ShapeOptions>() : nullptr;
		if ( !pOptions ) return;

		std::wstring sAttributes, sFill, sStroke;
		for ( const ODRAW::OfficeArtFOPTEPtr& pOption : pOptions->Options )
		{
			if ( !pOption ) continue;
			if ( pOption->opid == ODRAW::fillColor || pOption->opid == ODRAW::lineColor )
			{
				const bool bFill = pOption->opid == ODRAW::fillColor;
				ODRAW::OfficeArtCOLORREF oColor( (_UINT32)pOption->op );
				_ctx->_doc->CorrectColor( oColor, 0xffffff, bFill ? 1 : 5 );
				if ( oColor.sColorRGB.empty() ) continue;

				sAttributes += ( bFill ? L" fillcolor=\"#" : L" strokecolor=\"#" ) + oColor.sColorRGB + L"\"";
				( bFill ? sFill : sStroke ) += L" color=\"#" + oColor.sColorRGB + L"\"";
			}
			else if ( pOption->opid == ODRAW::lineWidth )
			{
				const std::wstring sWidth = FormatUtils::DoubleToWideString( EmuValue( (int)pOption->op ).ToPoints() ) + L"pt\"";
				sAttributes += L" strokeweight=\"" + sWidth;
				sStroke += L" weight=\"" + sWidth;
			}
			else if ( const auto* pFillFlags = dynamic_cast<ODRAW::FillStyleBooleanProperties*>( pOption.get() ) )
			{
				if ( pFillFlags->fUsefFilled && !pFillFlags->fFilled )
				{
					sAttributes += L" fill=\"f\"";
					sFill += L" on=\"f\"";
				}
			}
			else if ( const auto* pLineFlags = dynamic_cast<ODRAW::LineStyleBooleanProperties*>( pOption.get() ) )
			{
				if ( pLineFlags->fUsefLine && !pLineFlags->fLine )
				{
					sAttributes += L" stroke=\"f\"";
					sStroke += L" on=\"f\"";
				}
			}
		}
		if ( sAttributes.empty() ) return;

		const std::wstring sDefaults = L"<o:shapedefaults v:ext=\"edit\" spidmax=\"" + std::to_wstring( pArt->m_uLastShapeId + 1 ) + L"\"" + sAttributes + L">" +
			( sFill.empty() ? L"" : L"<v:fill" + sFill + L"/>" ) + ( sStroke.empty() ? L"" : L"<v:stroke" + sStroke + L"/>" ) + L"</o:shapedefaults>";

		if ( pArt->HasHeaderDrawings() ) m_oXmlWriter.WriteString( L"<w:hdrShapeDefaults>" + sDefaults + L"</w:hdrShapeDefaults>" );
		m_oXmlWriter.WriteString( L"<w:shapeDefaults>" + sDefaults + L"</w:shapeDefaults>" );
	}

	void SettingsMapping::writeThemeSettings()
	{
		const FileInformationBlock* fib = _ctx->_doc->FIB;
		std::vector<unsigned char> arData;
		if ( _ctx->_doc->nWordVersion > 0 ) return;

		const std::wstring sLang	= _ctx->_doc->m_lcidConverter.get_wstring( fib->m_FibNew.lidThemeOther );
		const std::wstring sAsia	= _ctx->_doc->m_lcidConverter.get_wstring( fib->m_FibNew.lidThemeFE );
		const std::wstring sComplex	= _ctx->_doc->m_lcidConverter.get_wstring( fib->m_FibNew.lidThemeCS );

		if ( !sLang.empty() || !sAsia.empty() || !sComplex.empty() )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:themeFontLang", TRUE );
			if ( !sLang.empty() )		m_oXmlWriter.WriteAttribute( L"w:val", sLang );
			if ( !sAsia.empty() )		m_oXmlWriter.WriteAttribute( L"w:eastAsia", sAsia );
			if ( !sComplex.empty() )	m_oXmlWriter.WriteAttribute( L"w:bidi", sComplex );
			m_oXmlWriter.WriteNodeEnd( L"", TRUE );
		}

		if ( !_ctx->_doc->ReadTableData( fib->m_FibWord2007.fcColorSchemeMapping, fib->m_FibWord2007.lcbColorSchemeMapping, arData ) ) return;

		XmlUtils::CXmlNode oMap;
		if ( !oMap.FromXmlString( NSFile::CUtf8Converter::GetUnicodeStringFromUTF8( arData.data(), (LONG)arData.size() ) ) ) return;

		static const std::pair<const wchar_t*, const wchar_t*> arNames[] =
		{
			{ L"bg1", L"bg1" }, { L"tx1", L"t1" }, { L"bg2", L"bg2" }, { L"tx2", L"t2" },
			{ L"accent1", L"accent1" }, { L"accent2", L"accent2" }, { L"accent3", L"accent3" }, { L"accent4", L"accent4" },
			{ L"accent5", L"accent5" }, { L"accent6", L"accent6" }, { L"hlink", L"hyperlink" }, { L"folHlink", L"followedHyperlink" }
		};
		static const std::map<std::wstring, std::wstring> mapColors =
		{
			{ L"dk1", L"dark1" }, { L"lt1", L"light1" }, { L"dk2", L"dark2" }, { L"lt2", L"light2" }, { L"hlink", L"hyperlink" }, { L"folHlink", L"followedHyperlink" },
			{ L"accent1", L"accent1" }, { L"accent2", L"accent2" }, { L"accent3", L"accent3" }, { L"accent4", L"accent4" },
			{ L"accent5", L"accent5" }, { L"accent6", L"accent6" }
		};
		std::wstring sMapping;
		for ( const auto& name : arNames )
		{
			const auto pColor = mapColors.find( oMap.GetAttribute( name.first ) );
			if ( pColor != mapColors.end() ) sMapping += std::wstring( L" w:" ) + name.second + L"=\"" + pColor->second + L"\"";
		}
		if ( !sMapping.empty() ) m_oXmlWriter.WriteString( L"<w:clrSchemeMapping" + sMapping + L"/>" );
	}

	void SettingsMapping::writeNoteSettings(const WordDocumentProperties* dop)
	{
		XMLTools::XMLElement footnotePr( L"w:footnotePr" );
		appendNoteSettings( footnotePr, dop->Fpc, dop->nfcFtnRef, dop->nFtn, dop->rncFtn );

		for ( const wchar_t* sId : { L"-1", L"0" } )
		{
			XMLTools::XMLElement separator( L"w:footnote" );
			separator.AppendAttribute( L"w:id", sId );
			footnotePr.AppendChild( separator );
		}
		m_oXmlWriter.WriteString( footnotePr.GetXMLString() );

		XMLTools::XMLElement endnotePr( L"w:endnotePr" );
		appendNoteSettings( endnotePr, dop->Epc, dop->nfcEdnRef, dop->nEdn, dop->rncEdn );
		if ( _ctx->_doc->HasEndnotesPart() )
		{
			for ( const wchar_t* sId : { L"-1", L"0" } )
			{
				XMLTools::XMLElement separator( L"w:endnote" );
				separator.AppendAttribute( L"w:id", sId );
				endnotePr.AppendChild( separator );
			}
		}
		m_oXmlWriter.WriteString( endnotePr.GetXMLString() );
	}

	void SettingsMapping::writeRsidList()
	{
		//convert the rsid list
		m_oXmlWriter.WriteNodeBegin( L"w:rsids" );

		for ( std::set<std::wstring>::iterator iter = this->_ctx->AllRsids.begin(); iter != this->_ctx->AllRsids.end(); iter++ )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:rsid",  TRUE );
			m_oXmlWriter.WriteAttribute( L"w:val",  iter->c_str() );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		m_oXmlWriter.WriteNodeEnd( L"w:rsids" );
	}

	void SettingsMapping::writeCompatibilitySettings(const WordDocumentProperties* dop)
	{
		//compatibility settings
		XMLTools::CStringXmlWriter oDocument;
		std::swap( oDocument, m_oXmlWriter );

		//some settings must always be written

		if ( dop->fUseNormalStyleForList )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:useNormalStyleForList",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontUseIndentAsNumberingTabStop )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotUseIndentAsNumberingTabStop",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fFELineBreak11 )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:useAltKinsokuLineBreakRules",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fAllowSpaceOfSameStyleInTable )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:allowSpaceOfSameStyleInTable",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fWW11IndentRules )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotSuppressIndentation",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontAutofitConstrainedTables )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotAutofitConstrainedTables",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fAutofitLikeWW11 )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:autofitToFirstFixedWidthCell",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fUnderlineTabInNumList )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:underlineTabInNumList",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fHangulWidthLikeWW11 )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:displayHangulFixedWidth",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fSplitPgBreakAndParaMark )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:splitPgBreakAndParaMark",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontVertAlignCellWithSp )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotVertAlignCellWithSp",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontBreakConstrainedForcedTables )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotBreakConstrainedForcedTable",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontVertAlignInTxbx )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotVertAlignInTxbx",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fWord11KerningPairs )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:useAnsiKerningPairs",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fCachedColBalance )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:cachedColBalance",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		//others are saved in the file
		if ( !dop->fDontAdjustLineHeightInTable )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:adjustLineHeightInTable",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fAlignTablesRowByRow )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:alignTablesRowByRow",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fApplyBreakingRules )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:applyBreakingRules",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fUseAutoSpaceForFullWidthAlpha )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:autoSpaceLikeWord95",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( !dop->fDntBlnSbDbWid )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:balanceSingleByteDoubleByteWidth",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fConvMailMergeEsc )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:convMailMergeEsc",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontBreakWrappedTables )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotBreakWrappedTables",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( !dop->fExpShRtn )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotExpandShiftReturn",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( !dop->fLeaveBackslashAlone )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotLeaveBackslashAlone",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontSnapToGridInCell )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotSnapToGridInCell",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontUseAsianBreakRules )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotUseEastAsianBreakRules",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontUseHTMLParagraphAutoSpacing )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotUseHTMLParagraphAutoSpacing",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontWrapTextWithPunct )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:doNotWrapTextWithPunct",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fFtnLayoutLikeWW8 )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:footnoteLayoutLikeWW8",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fForgetLastTabAlign )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:forgetLastTabAlignment",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fGrowAutofit )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:growAutofit",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fLayoutRawTableWidth )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:layoutRawTableWidth",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fLayoutTableRowsApart )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:layoutTableRowsApart",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fLineWrapLikeWord6 )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:lineWrapLikeWord6",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fMWSmallCaps )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:mwSmallCaps",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fNoColumnBalance )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:noColumnBalance",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fNoLeading )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:noLeading",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fNoSpaceRaiseLower )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:noSpaceRaiseLower",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fNoTabForInd )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:noTabHangInd",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fPrintBodyBeforeHdr )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:printBodyTextBeforeHeader",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fMapPrintTextColor )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:printColBlack",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fDontAllowFieldEndSelect )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:selectFldWithFirstOrLastChar",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fSpLayoutLikeWW8 )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:shapeLayoutLikeWW8",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fShowBreaksInFrames )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:showBreaksInFrames",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		// the bit says that no space is made
		if ( !dop->fMakeSpaceForUL )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:spaceForUL",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fTruncDxaExpand )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:spacingInWholePoints",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fSubOnSize )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:subFontBySize",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fSuppressSpbfAfterPageBreak )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:suppressSpBfAfterPgBrk",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fSuppressTopSpacing )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:suppressTopSpacing",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fSwapBordersFacingPgs )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:swapBordersFacingPages",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( !dop->fDntULTrlSpc )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:ulTrailSpace",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fPrintMet )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:usePrinterMetrics",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fUseWord2002TableStyleRules )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:useWord2002TableStyleRules",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fUserWord97LineBreakingRules )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:useWord97LineBreakRules",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fWPJust )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:wpJustification",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fWPSpace )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:wpSpaceWidth",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		if ( dop->fWrapTrailSpaces )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:wrapTrailSpaces",  TRUE );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		m_oXmlWriter.WriteNodeBegin( L"w:compatSetting", TRUE);
			m_oXmlWriter.WriteAttribute( L"w:name",  L"compatibilityMode" );
			m_oXmlWriter.WriteAttribute( L"w:uri",  L"http://schemas.microsoft.com/office/word" );
			m_oXmlWriter.WriteAttribute( L"w:val",  L"11" );
		m_oXmlWriter.WriteNodeEnd( L"",  TRUE );

		// Word tells it from the default font for East Asian text
		const StyleSheet* pStyles = _ctx->_doc->Styles;
		if ( pStyles && pStyles->stshi && pStyles->stshi->rgftcStandardChpStsh.size() > 1 && _ctx->_doc->FontTable )
		{
			const size_t nFont = pStyles->stshi->rgftcStandardChpStsh[1];
			const FontFamilyName* pFont = nFont < _ctx->_doc->FontTable->Data.size() ? dynamic_cast<FontFamilyName*>( _ctx->_doc->FontTable->Data[nFont] ) : nullptr;
			writeFlag( L"useFELayout", pFont && ( ( pFont->chs >= 128 && pFont->chs <= 130 ) || pFont->chs == 134 || pFont->chs == 136 ) );
		}
		writeFlag( L"useSingleBorderforContiguousCells",	dop->fOrigWordTableRules );
		writeFlag( L"noExtraLineSpacing",				dop->fExactOnTop );
		writeFlag( L"suppressBottomSpacing",				dop->fExtraAfter );
		writeFlag( L"suppressSpacingAtTopOfPage",		dop->fSuppressTopSpacingMac5 );
		writeFlag( L"suppressTopSpacingWP",				dop->f2ptExtLeadingOnly );
		writeFlag( L"truncateFontHeightsLikeWP6",		dop->fTruncFontHeight );
		writeFlag( L"doNotSuppressParagraphBorders",	dop->fWW6BorderRules );

		// how these versions hyphenate at the end of a page
		for ( const wchar_t* sName : { L"allowHyphenationAtTrackBottom", L"useWord2013TrackBottomHyphenation" } )
		{
			m_oXmlWriter.WriteNodeBegin( L"w:compatSetting", TRUE );
			m_oXmlWriter.WriteAttribute( L"w:name",  sName );
			m_oXmlWriter.WriteAttribute( L"w:uri",  L"http://schemas.microsoft.com/office/word" );
			m_oXmlWriter.WriteAttribute( L"w:val",  L"1" );
			m_oXmlWriter.WriteNodeEnd( L"",  TRUE );
		}

		const std::wstring sSettings = OOX::SchemaOrder::Sort( L"w:compat", m_oXmlWriter.GetXmlString() );
		std::swap( oDocument, m_oXmlWriter );
		m_oXmlWriter.WriteNodeBegin( L"w:compat" );
		m_oXmlWriter.WriteString( sSettings );
		m_oXmlWriter.WriteNodeEnd( L"w:compat" );
	}
}
