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
#pragma once
#include "TextAttributesEx.h"
#include "../Reader/RoundTripPart.h"
#include "Interactive.h"
#include "Animations.h"

namespace PPT
{
enum ElementType
{
    etGroup     = 0,
    etVideo     = 1,
    etAudio     = 2,
    etPicture   = 3,
    etShape     = 4,
    etText      = 5,
    etTable     = 6,
    etOleObject = 7
};

class CTheme;
class CLayout;
class CSlide;

class CElement;
typedef boost::shared_ptr<CElement> CElementPtr;

class CElement
{
public:
    ElementType			m_etType;

    ODRAW::CDoubleRect			m_rcChildAnchor;
	ODRAW::CDoubleRect			m_rcAnchor;
	ODRAW::CDoubleRect			m_rcGroupAnchor;

    bool				m_bChildAnchorEnabled;
    bool				m_bAnchorEnabled;
    bool				m_bGroupAnchorEnabled;

    double				m_dStartTime;
    double				m_dEndTime;

    CTextInteractiveInfo m_oTextActions;

    std::vector<CInteractiveInfo>	m_arrActions;
    std::vector<CInteractiveInfo>   m_textHyperlinks;

    std::vector<CBulletBlip>        m_arrBlip;

    CAnimationInfo		m_oAnimations;
    CEffects			m_oEffects;

    ODRAW::CPen				m_oPen;
    ODRAW::CBrush				m_oBrush;
    ODRAW::CShadow				m_oShadow;

    int					m_lID;
    int					m_lLayoutID;

    int					m_lPlaceholderID;
    int					m_lPlaceholderType;
    bool				m_bPlaceholderSet;
    int					m_lPlaceholderSizePreset;
    int					m_lPlaceholderUserStr;
    int					m_nFormatDate;
    // the dates, numbers, headers and footers PowerPoint fills in, each stands for a '*' of the text
    struct CTextField
    {
        int type = 0;		// PT_MasterDate, PT_MasterSlideNumber, PT_MasterHeader or PT_MasterFooter
        int index = 0;		// which '*' of the text it is
        int format = -1;	// of a date, -1 if the headers and footers of the slide give it
    };
    std::vector<CTextField>	m_arTextFields;
    bool				m_bOnMaster = false; // on a master or a layout
    // the placeholder of the layout as a newer PowerPoint stored it
    boost::shared_ptr<RoundTripPlaceholder> m_pRoundTripPlaceholder;
    bool                m_bRoundTripAsMaster = false; // in a layout: the same as in the master

    // what can't be done with the shape, the attributes of a:spLocks; not initialized if not given
    boost::optional<std::wstring> m_sLocks;
    // in black and white; empty if not given
    std::wstring        m_sBlackWhiteMode;
    // a connector and the ids and sites of the shapes it is glued to, the id is negative without one
    bool                m_bConnector = false;
    int                 m_lStartID = -1;
    int                 m_lStartSite = 0;
    int                 m_lEndID = -1;
    int                 m_lEndSite = 0;
    // left, top, right, bottom of the text of a freeform, in the coordinates of its path
    std::vector<int>    m_arTextRect;

    double				m_dRotate;			// rotation angle in degrees
    bool				m_bFlipH;			// symmetrical reflection about the horizontal axis
    bool				m_bFlipV;			// symmetrical reflection about the vertical axis

    bool				m_bLine;
    bool				m_bIsFilled;

    bool				m_bIsBackground;
    bool				m_bHaveAnchor;
    bool				m_bHidden;

    CTheme*				m_pTheme;
    CLayout*			m_pLayout;

    std::wstring		m_sName;
    std::wstring		m_sDescription;

    std::wstring		m_sHyperlink;

    std::vector<CElementPtr>*	m_pParentElements;
    std::vector<CElementPtr>	m_pChildElements;

    CElement();
    virtual ~CElement();

    virtual CElementPtr CreateDublicate() = 0;

    virtual void SetProperiesToDublicate(CElementPtr pDublicate);

    void NormalizeCoordsByMetric();
};
}
