/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <string.h>
#include "BaseLib/GlobalMemory.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "CardPage.h"


static const char	gacReportLinks[RL_Max] = { 'p', 'h', 'w', 'v', 'd' };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily)
{
	SRichViewColours	sColours;

	PreInit();

	CRichView::Init(pWindow, pTheme, pFamily, pFamily);
	mpcNext = NULL;
	msDim = pTheme->GetColour(TC_LineNumberActive);
	msBad = pTheme->GetColour(TC_Failure);
	mcGoTo.Init();
	sColours.Init(pTheme);
	sColours.sBackground = pTheme->GetColour(TC_DockIsland);
	SetColours(&sColours);
	GetBody()->SetInsets(CARD_PAGE_INSET, CARD_PAGE_INSET, 0, CARD_PAGE_INSET);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	CRichView::GetLinkEvent()->Add(this, &CCardPage::TargetPressed);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::Class(void)
{
	CRichView::Class();

	U_Pointer(mpcNext);
	U_UInt32(msDim);
	U_UInt32(msBad);
	U_Unknown(CReportLinkEvent, mcGoTo);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::Free(void)
{
	mcGoTo.Kill();
	SafeKill(mpcNext);
	CRichView::Free();
}


CReportLinkEvent* CCardPage::GetGoToEvent(void) { return &mcGoTo; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::Begin(void)
{
	SafeKill(mpcNext);
	mpcNext = NewMalloc<CRichDocument>();
	mpcNext->Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::End(void)
{
	SetDocument(mpcNext);
	mpcNext = NULL;
}


CRichBlock* CCardPage::AddParagraph(void) { return mpcNext->GetRoot()->AddChild(RBK_Paragraph, -1, -1); }
CRichBlock* CCardPage::AddTable(void) { return mpcNext->GetRoot()->AddChild(RBK_Table, -1, -1); }
void CCardPage::AddHeading(const char* szHeading) { AddParagraph()->AddText(szHeading, (uint8)RRS_Bold); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::AddRow(CRichBlock* pcTable, const char* szWhat, const char* szValue, bool bBold)
{
	CRichBlock*	pcRow;
	uint8		uiStyle;

	uiStyle = bBold ? RRS_Bold : 0;
	pcRow = pcTable->AddChild(RBK_TableRow, -1, -1);
	pcRow->AddChild(RBK_TableCell, -1, -1)->AddText(szWhat, uiStyle);
	pcRow->AddChild(RBK_TableCell, -1, -1)->AddText(szValue, uiStyle);
}


void CCardPage::AddText(CRichBlock* pcBlock, const char* szText) { AddPiece(pcBlock, szText, strlen(szText), false); }
void CCardPage::AddDim(CRichBlock* pcBlock, const char* szText) { AddPiece(pcBlock, szText, strlen(szText), true); }
void CCardPage::AddBad(CRichBlock* pcBlock, const char* szText) { pcBlock->AddColouredText(szText, strlen(szText), 0, msBad); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::AddPiece(CRichBlock* pcBlock, const char* szText, size uiLength, bool bDim)
{
	if (bDim)
	{
		pcBlock->AddColouredText(szText, uiLength, 0, msDim);
	}
	else
	{
		pcBlock->AddText(szText, uiLength, (uint8)0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::AddLink(CRichBlock* pcBlock, const char* szName, EReportLink eLink, uint16 uiWho)
{
	CChars	szTarget;

	WriteLink(&szTarget, (uint8)eLink, uiWho);
	pcBlock->AddText(szName, (uint8)0, mpcNext->AddLink(szTarget.Text()));
	szTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A card's links are in the order that they're written in.
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::AddCard(CRichBlock* pcBlock, CCardText* pcText, bool bDim)
{
	const char*		szText;
	SReportLink*	psLink;
	CChars			szTarget;
	size			uiStart;
	size			ui;

	szText = pcText->szText.Text();
	uiStart = 0;
	for (ui = 0; ui < pcText->asLinks.NumElements(); ui++)
	{
		psLink = pcText->asLinks.Get(ui);
		AddPiece(pcBlock, &szText[uiStart], psLink->uiStart - uiStart, bDim);
		WriteLink(&szTarget, psLink->uiLink, psLink->uiWho);
		pcBlock->AddText(&szText[psLink->uiStart], psLink->uiLength, (uint8)0, mpcNext->AddLink(szTarget.Text()));
		szTarget.Kill();
		uiStart = (size)psLink->uiStart + psLink->uiLength;
	}
	AddPiece(pcBlock, &szText[uiStart], pcText->szText.Length() - uiStart, bDim);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::TargetPressed(CRichView* pcView, const char* szTarget)
{
	SReportLink	sLink;

	if (ReadLink(szTarget, &sLink))
	{
		mcGoTo.Call(this, &sLink);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Initialises pszDest.
//
//////////////////////////////////////////////////////////////////////////
void CCardPage::WriteLink(CChars* pszDest, uint8 uiLink, uint16 uiWho)
{
	pszDest->Init();
	pszDest->Append(gacReportLinks[uiLink])->Append((int)uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Only what it is and whose: not where it was in the text.  False if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CCardPage::ReadLink(const char* szTarget, SReportLink* psDest)
{
	char	cLink;
	int		iWho;
	uint8	ui;

	psDest->uiStart = 0;
	psDest->uiLength = 0;
	if ((sscanf(szTarget, "%c%d", &cLink, &iWho) != 2) || (iWho < 0) || (iWho >= BEHAVIOUR_NONE))
	{
		return false;
	}
	psDest->uiWho = (uint16)iWho;
	for (ui = 0; ui < RL_Max; ui++)
	{
		if (gacReportLinks[ui] == cLink)
		{
			psDest->uiLink = ui;
			return true;
		}
	}
	return false;
}

