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
#include "SupportLib/FontFamily.h"
#include "SupportLib/ImageColourConverter.h"
#include "WindowLib/Window.h"
#include "AreaCanvasDraw.h"
#include "PersonPane.h"


#define PERSON_PANE_INSET	8		//Round the report.


static const char	gacReportLinks[RL_Max] = { 'p', 'h', 'w' };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontColours> pFont)
{
	SRichViewColours	sColours;
	Ptr<CFontFamily>	pFamily;

	PreInit();

	CGridContainer::Init(pWindow);
	SetAlignment(CSH_Stretch, CSV_Stretch);

	mpImage = CImageColourConverter::ConvertColour(LT_Transient, MakePreviewImage(), pWindow->GetColourOrder());
	OTMallocHeld<CAreaCanvasDraw>(mpPictureDraw, (ARGB32)COLOUR_BLACK);
	mpPictureDraw->SetCel(OTMalloc<CImageCel>(mpImage));
	OTMallocHeld<CCanvas>(mpPicture, pWindow, mpPictureDraw);
	mpPicture->SetDesiredSize(PERSON_PICTURE_WIDTH * PERSON_PANE_TIMES, PERSON_PICTURE_HEIGHT * PERSON_PANE_TIMES);
	mpPicture->SetAlignment(CSH_Left, CSV_Top);

	pFamily = OTMalloc<CFontFamily>(pFont);
	OTMallocHeld<CRichView>(mpReport, pWindow, pTheme, pFamily, pFamily);
	sColours.Init(pTheme);
	sColours.sBackground = pTheme->GetColour(TC_DockIsland);
	mpReport->SetColours(&sColours);
	mpReport->GetBody()->SetInsets(0, PERSON_PANE_INSET, PERSON_PANE_INSET, PERSON_PANE_INSET);
	mpReport->SetAlignment(CSH_Stretch, CSV_Stretch);

	AddComponent(mpPicture, 0, 0, 1, 1, 0, 1);
	AddComponent(mpReport, 1, 0, 1, 1, 1, 1);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpPicture);
	M_Pointer(mpPictureDraw);
	M_Pointer(mpImage);
	M_Pointer(mpReport);
}


CRichViewLinkEvent* CPersonPane::GetLinkEvent(void) { return mpReport->GetLinkEvent(); }


//////////////////////////////////////////////////////////////////////////
//
// As they are now, or nobody for BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowPicture(CAreaMovers* pcMovers, CCityBehaviour* pcPeople, uint16 uiWho)
{
	pcMovers->DrawPreview(mpImage, pcPeople, uiWho);
	mpPicture->Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a button's down that was pressed on the report, to select some of it or on a link.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPane::IsReportPressed(void)
{
	Ptr<CComponent>	pDragged;

	pDragged = mpWindow->GetFocus()->GetDragComponent();
	return pDragged.IsNotNull() && pDragged->IsWithin(mpReport);
}


//////////////////////////////////////////////////////////////////////////
//
// Each of its lines is a paragraph.  Nothing changes while the report's pressed, as what's pressed would go: the next one
// is shown once it's let go.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowReport(const char* szReport, CArrayTemplate<SReportLink>* pasLinks)
{
	CRichDocument*	pcDocument;
	const char*		szEnd;
	size			uiStart;
	size			uiEnd;
	size			uiLength;

	if (IsReportPressed())
	{
		return;
	}
	pcDocument = NewMalloc<CRichDocument>();
	pcDocument->Init();
	uiLength = strlen(szReport);
	for (uiStart = 0; uiStart < uiLength; uiStart = uiEnd + 1)
	{
		szEnd = strchr(&szReport[uiStart], '\n');
		uiEnd = (szEnd != NULL) ? (size)(szEnd - szReport) : uiLength;
		if (uiEnd > uiStart)
		{
			AddLine(pcDocument, szReport, uiStart, uiEnd, pasLinks);
		}
	}
	mpReport->SetDocument(pcDocument);
}


//////////////////////////////////////////////////////////////////////////
//
// The links are in the order they're written in, and none goes over the end of a line.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::AddLine(CRichDocument* pcDocument, const char* szReport, size uiStart, size uiEnd, CArrayTemplate<SReportLink>* pasLinks)
{
	CRichBlock*		pcBlock;
	SReportLink*	psLink;
	CChars			szTarget;
	size			ui;

	pcBlock = pcDocument->GetRoot()->AddChild(RBK_Paragraph, -1, -1);
	for (ui = 0; ui < pasLinks->NumElements(); ui++)
	{
		psLink = pasLinks->Get(ui);
		if ((psLink->uiStart >= uiStart) && (psLink->uiStart < uiEnd))
		{
			if (psLink->uiStart > uiStart)
			{
				pcBlock->AddText(&szReport[uiStart], psLink->uiStart - uiStart, (uint8)0);
			}
			WriteLink(&szTarget, psLink);
			pcBlock->AddText(&szReport[psLink->uiStart], psLink->uiLength, (uint8)0, pcDocument->AddLink(szTarget.Text()));
			szTarget.Kill();
			uiStart = (size)psLink->uiStart + psLink->uiLength;
		}
	}
	if (uiStart < uiEnd)
	{
		pcBlock->AddText(&szReport[uiStart], uiEnd - uiStart, (uint8)0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Initialises pszDest.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::WriteLink(CChars* pszDest, const SReportLink* psLink)
{
	pszDest->Init();
	pszDest->Append(gacReportLinks[psLink->uiLink])->Append((int)psLink->uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Only what it is and whose: not where it was in the report.  False if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPane::ReadLink(const char* szTarget, SReportLink* psDest)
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

