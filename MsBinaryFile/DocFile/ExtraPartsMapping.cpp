/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "ExtraPartsMapping.h"
#include "BorderCode.h"
#include "PropertiesMapping.h"
#include "WordDocument.h"
#include "WordprocessingDocument.h"

#include "../../DesktopEditor/common/Directory.h"
#include "../../DesktopEditor/common/File.h"
#include "../../DesktopEditor/common/Path.h"
#include "../../DesktopEditor/common/SystemUtils.h"
#include "../../OfficeUtils/src/OfficeUtils.h"

#include <set>

namespace DocFileFormat
{
	namespace
	{
		// The divisions can be inside each other
		struct Division
		{
			int			id = 0;
			int			parent = 0;
			int			type = 0; // 1: block quote, 2: body
			int			margins[4] = { 0, 0, 0, 0 }; // left, right, top, bottom
			std::vector<unsigned char> borders[4];
		};

		class DivisionWriter : public PropertiesMapping
		{
		public:
			explicit DivisionWriter( const std::vector<Division>& arDivisions ) : PropertiesMapping( nullptr ), m_arDivisions( arDivisions )
			{
				for ( size_t i = 0; i < arDivisions.size(); ++i ) m_mapChildren[arDivisions[i].parent].push_back( i );
			}
			std::wstring Get( int nParent, int nDepth = 0 )
			{
				const auto pChildren = m_mapChildren.find( nParent );
				if ( pChildren == m_mapChildren.end() || nDepth > 100 ) return L"";

				static const wchar_t* arMargins[4] = { L"marLeft", L"marRight", L"marTop", L"marBottom" };
				static const std::pair<const wchar_t*, int> arBorders[4] = { { L"w:top", 2 }, { L"w:left", 0 }, { L"w:bottom", 3 }, { L"w:right", 1 } };

				std::wstring sResult;
				for ( size_t nIndex : pChildren->second )
				{
					const Division& division = m_arDivisions[nIndex];
					if ( !m_oWritten.insert( nIndex ).second ) continue;

					sResult += L"<w:div w:id=\"" + std::to_wstring( division.id ) + L"\">";
					if ( division.type == 1 ) sResult += L"<w:blockQuote w:val=\"1\"/>";
					if ( division.type == 2 ) sResult += L"<w:bodyDiv w:val=\"1\"/>";

					for ( int i = 0; i < 4; ++i )
						sResult += std::wstring( L"<w:" ) + arMargins[i] + L" w:val=\"" + std::to_wstring( division.margins[i] ) + L"\"/>";

					sResult += L"<w:divBdr>";
					for ( const auto& border : arBorders )
					{
						std::vector<unsigned char> arCode = division.borders[border.second];
						if ( arCode.size() != 8 )
						{
							sResult += std::wstring( L"<" ) + border.first + L" w:val=\"none\" w:sz=\"0\" w:space=\"0\" w:color=\"auto\"/>";
							continue;
						}
						BorderCode oCode( arCode.data(), 8 );
						XMLTools::XMLElement oBorder( border.first );
						appendBorderAttributes( &oCode, &oBorder );
						sResult += oBorder.GetXMLString();
					}
					sResult += L"</w:divBdr>";

					const std::wstring sChildren = division.id != 0 ? Get( division.id, nDepth + 1 ) : L"";
					if ( !sChildren.empty() ) sResult += L"<w:divsChild>" + sChildren + L"</w:divsChild>";

					sResult += L"</w:div>";
				}
				return sResult;
			}

		private:
			const std::vector<Division>&		m_arDivisions;
			std::map<int, std::vector<size_t>>	m_mapChildren;
			std::set<size_t>					m_oWritten;
		};

		bool SaveBytes( const std::wstring& sFile, const unsigned char* pData, size_t nSize )
		{
			NSFile::CFileBinary oFile;
			if ( !oFile.CreateFileW( sFile ) ) return false;
			oFile.WriteFile( pData, (DWORD)nSize );
			oFile.CloseFile();
			return true;
		}
	}

	void ExtraPartsMapping::Write()
	{
		if ( m_pContext->_doc->nWordVersion > 0 ) return;

		NSDirectory::CreateDirectory( m_pContext->_docx->m_strOutputPath + FILE_SEPARATOR_STR + L"word" );

		WriteTheme();
		WriteCustomXml();
		WriteWebSettings();
	}

	void ExtraPartsMapping::WriteTheme()
	{
		const FileInformationBlock* pFib = m_pContext->_doc->FIB;
		std::vector<unsigned char> arData;
		if ( !m_pContext->_doc->ReadTableData( pFib->m_FibWord2007.fcOssTheme, pFib->m_FibWord2007.lcbOssTheme, arData ) ) return;

		// The theme is a package of its own
		if ( arData.size() < 4 || arData[0] != 'P' || arData[1] != 'K' ) return;

		std::wstring sTemp = m_pContext->_doc->m_sTempFolder;
		if ( sTemp.empty() ) sTemp = NSFile::CFileBinary::GetTempPath();
		sTemp = NSDirectory::CreateDirectoryWithUniqueName( sTemp );
		if ( sTemp.empty() ) return;

		COfficeUtils oUtils( nullptr );
		const std::wstring sSource = sTemp + FILE_SEPARATOR_STR + L"theme" + FILE_SEPARATOR_STR + L"theme" + FILE_SEPARATOR_STR;

		if ( S_OK == oUtils.ExtractToDirectory( arData.data(), arData.size(), sTemp, nullptr, 0 ) && NSFile::CFileBinary::Exists( sSource + L"theme1.xml" ) )
		{
			WordprocessingDocument* pPackage = m_pContext->_docx;
			const std::wstring sFolder = pPackage->m_strOutputPath + FILE_SEPARATOR_STR + L"word" + FILE_SEPARATOR_STR + L"theme";
			const std::wstring sRels = sSource + L"_rels" + FILE_SEPARATOR_STR + L"theme1.xml.rels";

			NSDirectory::CreateDirectory( sFolder );
			NSFile::CFileBinary::Copy( sSource + L"theme1.xml", sFolder + FILE_SEPARATOR_STR + L"theme1.xml" );

			std::wstring sRelations;
			if ( NSFile::CFileBinary::Exists( sRels ) && NSFile::CFileBinary::ReadAllTextUtf8( sRels, sRelations ) )
			{
				// The pictures stay beside the theme, their names could be in use for pictures of the document
				const std::wstring sMedia = sFolder + FILE_SEPARATOR_STR + L"media";
				NSDirectory::CreateDirectory( sMedia );
				for ( const std::wstring& sFile : NSDirectory::GetFiles( sTemp + FILE_SEPARATOR_STR + L"theme" + FILE_SEPARATOR_STR + L"media" ) )
				{
					std::wstring sExtension = NSFile::GetFileExtention( sFile );
					NSFile::CFileBinary::Copy( sFile, sMedia + FILE_SEPARATOR_STR + NSFile::GetFileName( sFile ) );
					pPackage->DocumentContentTypesFile._defaultTypes.insert( std::make_pair( sExtension, L"image/" + ( sExtension == L"jpg" ? std::wstring( L"jpeg" ) : sExtension ) ) );
				}
				for ( size_t nPos = 0; ( nPos = sRelations.find( L"\"../media/", nPos ) ) != std::wstring::npos; ++nPos )
					sRelations.replace( nPos, 10, L"\"media/" );

				NSDirectory::CreateDirectory( sFolder + FILE_SEPARATOR_STR + L"_rels" );
				NSFile::CFileBinary::SaveToFile( sFolder + FILE_SEPARATOR_STR + L"_rels" + FILE_SEPARATOR_STR + L"theme1.xml.rels", sRelations );
			}
			pPackage->AddPart( L"word", L"theme/theme1.xml", OpenXmlContentTypes::Theme, OpenXmlRelationshipTypes::Theme, L"" );
		}
		NSDirectory::DeleteDirectory( sTemp );
	}

	void ExtraPartsMapping::WriteCustomXml()
	{
		StructuredStorageReader* pReader = m_pContext->_doc->GetStorage();
		POLE::Storage* pStorage = pReader ? pReader->GetStorage() : nullptr;
		if ( !pStorage || !pStorage->isDirectory( L"MsoDataStore" ) ) return;

		auto readStream = [&]( const std::wstring& sName, std::vector<unsigned char>& arData )
		{
			arData.clear();
			if ( !pStorage->exists( sName ) ) return false;

			POLE::Stream oStream( pStorage, sName );
			if ( oStream.size() == 0 ) return false;

			arData.resize( (size_t)oStream.size() );
			return oStream.read( arData.data(), oStream.size() ) == oStream.size();
		};
		WordprocessingDocument* pPackage = m_pContext->_docx;
		const std::wstring sFolder = pPackage->m_strOutputPath + FILE_SEPARATOR_STR + L"customXml";

		int nCount = 0;
		for ( const std::wstring& sEntry : pStorage->entries( L"MsoDataStore" ) )
		{
			std::vector<unsigned char> arItem, arProperties;
			if ( !readStream( L"MsoDataStore/" + sEntry + L"/Item", arItem ) ) continue;

			const std::wstring sNumber = std::to_wstring( ++nCount );
			NSDirectory::CreateDirectory( sFolder );
			SaveBytes( sFolder + FILE_SEPARATOR_STR + L"item" + sNumber + L".xml", arItem.data(), arItem.size() );
			pPackage->AddPart( L"", L"../customXml/item" + sNumber + L".xml", L"", OpenXmlRelationshipTypes::CustomXml, L"" );

			if ( !readStream( L"MsoDataStore/" + sEntry + L"/Properties", arProperties ) ) continue;

			SaveBytes( sFolder + FILE_SEPARATOR_STR + L"itemProps" + sNumber + L".xml", arProperties.data(), arProperties.size() );
			pPackage->AddPart( L"customXml", L"itemProps" + sNumber + L".xml", OpenXmlContentTypes::CustomXmlProperties, L"", L"" );

			NSDirectory::CreateDirectory( sFolder + FILE_SEPARATOR_STR + L"_rels" );
			NSFile::CFileBinary::SaveToFile( sFolder + FILE_SEPARATOR_STR + L"_rels" + FILE_SEPARATOR_STR + L"item" + sNumber + L".xml.rels",
				L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><Relationships xmlns=\"" + std::wstring( OpenXmlNamespaces::RelationshipsPackage ) +
				L"\"><Relationship Id=\"rId1\" Type=\"" + OpenXmlRelationshipTypes::CustomXmlProperties + L"\" Target=\"itemProps" + sNumber + L".xml\"/></Relationships>" );
		}
	}

	std::wstring ExtraPartsMapping::GetDivisions() const
	{
		const FileInformationBlock* pFib = m_pContext->_doc->FIB;
		std::vector<unsigned char> arData;
		if ( !m_pContext->_doc->ReadTableData( pFib->m_FibWord2002.fcPlcfPgp, pFib->m_FibWord2002.lcbPlcfPgp, arData ) || arData.size() < 2 ) return L"";

		auto readNumber = [&]( size_t nPos, int nBytes )
		{
			unsigned int nValue = 0;
			for ( int i = 0; i < nBytes; ++i ) nValue |= (unsigned int)arData[nPos + i] << ( 8 * i );
			return (int)nValue;
		};
		std::vector<Division> arDivisions;
		size_t nPos = 2;

		for ( int nCount = readNumber( 0, 2 ); nCount > 0 && nPos + 14 <= arData.size(); --nCount )
		{
			Division division;
			division.id		= readNumber( nPos, 4 );
			division.parent	= readNumber( nPos + 4, 4 );
			// 4 bytes: how many tables the division is in
			const int nFlags = readNumber( nPos + 12, 2 );
			nPos += 14;

			if ( nFlags != 0 )
			{
				if ( nPos + 2 > arData.size() ) break;
				const size_t nEnd = nPos + 2 + readNumber( nPos, 2 );
				nPos += 2;
				if ( nEnd > arData.size() ) break;

				for ( int i = 0; i < 4; ++i )
				{
					if ( !( nFlags & ( 1 << i ) ) || nPos + 4 > nEnd ) continue;
					division.margins[i] = readNumber( nPos, 4 );
					nPos += 4;
				}
				for ( int i = 0; i < 4; ++i )
				{
					if ( !( nFlags & ( 0x10 << i ) ) || nPos + 8 > nEnd ) continue;
					division.borders[i].assign( arData.begin() + nPos, arData.begin() + nPos + 8 );
					nPos += 8;
				}
				if ( ( nFlags & 0x100 ) && nPos + 2 <= nEnd ) division.type = readNumber( nPos, 2 );

				nPos = nEnd;
			}
			arDivisions.push_back( division );
		}
		return DivisionWriter( arDivisions ).Get( 0 );
	}

	void ExtraPartsMapping::WriteWebSettings()
	{
		const WordDocumentProperties* pProps = m_pContext->_doc->DocProperties;
		const std::wstring sDivisions = GetDivisions();
		std::wstring sSettings;

		if ( !sDivisions.empty() ) sSettings += L"<w:divs>" + sDivisions + L"</w:divs>";
		if ( pProps && pProps->fWebOptionsInit )
		{
			static const wchar_t* arScreens[] = { L"544x376", L"640x480", L"720x512", L"800x600", L"1024x768", L"1152x882", L"1152x900", L"1280x1024",
				L"1600x1200", L"1800x1440", L"1920x1200" };

			if ( pProps->verCompat & 0x0100 )				sSettings += L"<w:optimizeForBrowser/>";
			if ( pProps->fRelyOnVML_WebOpt )			sSettings += L"<w:relyOnVML/>";
			if ( pProps->fAllowPNG_WebOpt )				sSettings += L"<w:allowPNG/>";
			if ( !pProps->fRelyOnCss_WebOpt )			sSettings += L"<w:doNotRelyOnCSS/>";
			if ( !pProps->fOrganizeInFolder_WebOpt )	sSettings += L"<w:doNotOrganizeInFolder/>";
			if ( !pProps->fUseLongFileNames_WebOpt )	sSettings += L"<w:doNotUseLongFileNames/>";
			if ( pProps->iPixelsPerInch_WebOpt > 0 && pProps->iPixelsPerInch_WebOpt != 96 )
				sSettings += L"<w:pixelsPerInch w:val=\"" + std::to_wstring( pProps->iPixelsPerInch_WebOpt ) + L"\"/>";
			if ( pProps->screenSize_WebOpt >= 0 && pProps->screenSize_WebOpt < 11 && pProps->screenSize_WebOpt != 4 )
				sSettings += std::wstring( L"<w:targetScreenSz w:val=\"" ) + arScreens[pProps->screenSize_WebOpt] + L"\"/>";
		}
		if ( sSettings.empty() ) return;

		WordprocessingDocument* pPackage = m_pContext->_docx;
		pPackage->AddPart( L"word", L"webSettings.xml", WordprocessingMLContentTypes::WebSettings, OpenXmlRelationshipTypes::WebSettings, L"" );
		NSFile::CFileBinary::SaveToFile( pPackage->m_strOutputPath + FILE_SEPARATOR_STR + L"word" + FILE_SEPARATOR_STR + L"webSettings.xml",
			L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><w:webSettings xmlns:w=\"" + std::wstring( OpenXmlNamespaces::WordprocessingML ) + L"\">" +
			sSettings + L"</w:webSettings>" );
	}
}
