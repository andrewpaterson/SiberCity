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
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "LinkText.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkText::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily, float32 fPixelSize, bool bBold, ARGB32 sColour)
{
	STextStyle	sStyle;

	PreInit();

	CTextArea::Init(pWindow, pTheme, pFamily, "");
	masLinks.Init();
	msLinkColour = pTheme->GetColour(TC_Accent);
	mcGoTo.Init();
	sStyle.Init(bBold, false, fPixelSize, sColour);
	SetStyle(&sStyle);
	SetWordWrap(true);
	SetEditable(false);
	SetMarkColours(pTheme->GetColour(TC_TextSelection), sColour);
	SetAlignment(CSH_Stretch, CSV_Top);
	SetDesiredSize(-1, 0);
	SetPlainLinks(true);
	SetLinkEvent(true);
	CTextArea::GetLinkEvent()->Add(this, &CLinkText::TextPressed);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkText::Class(void)
{
	CTextArea::Class();

	U_Unknown(CArrayTemplate<SReportLink>, masLinks);
	U_UInt32(msLinkColour);
	U_Unknown(CReportLinkEvent, mcGoTo);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkText::Free(void)
{
	mcGoTo.Kill();
	masLinks.Kill();
	CTextArea::Free();
}


CReportLinkEvent* CLinkText::GetGoToEvent(void) { return &mcGoTo; }


//////////////////////////////////////////////////////////////////////////
//
// With links to the same people and places too.
//
//////////////////////////////////////////////////////////////////////////
bool CLinkText::IsShown(CCardText* pcText)
{
	SReportLink*	psShown;
	SReportLink*	psLink;
	size			ui;

	if ((StringCompare(GetText(), pcText->szText.Text()) != 0) || (masLinks.NumElements() != pcText->asLinks.NumElements()))
	{
		return false;
	}
	for (ui = 0; ui < masLinks.NumElements(); ui++)
	{
		psShown = masLinks.Get(ui);
		psLink = pcText->asLinks.Get(ui);
		if ((psShown->uiStart != psLink->uiStart) || (psShown->uiLength != psLink->uiLength) || (psShown->uiLink != psLink->uiLink) || (psShown->uiWho != psLink->uiWho))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Text that's shown already is left as it is, with whatever's selected of it.
//
//////////////////////////////////////////////////////////////////////////
void CLinkText::Show(CCardText* pcText)
{
	SReportLink*	psLink;
	size			ui;

	if (IsShown(pcText))
	{
		return;
	}
	SetText(pcText->szText.Text());
	ClearLinkRanges();
	masLinks.ReInit();
	for (ui = 0; ui < pcText->asLinks.NumElements(); ui++)
	{
		psLink = pcText->asLinks.Get(ui);
		masLinks.Add(psLink);
		AddSpan(psLink->uiStart, psLink->uiLength, msLinkColour);
		AddLinkRange(psLink->uiStart, (size)psLink->uiStart + psLink->uiLength);
	}
	SetDesiredSize(-1, pcText->Empty() ? 0 : -1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkText::Show(CCardText* pcText, ARGB32 sColour)
{
	if (GetColour() != sColour)
	{
		SetColour(sColour);
	}
	Show(pcText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkText::TextPressed(CTextArea* pcArea, size uiPosition)
{
	SReportLink*	psLink;
	SReportLink		sLink;
	size			ui;

	for (ui = 0; ui < masLinks.NumElements(); ui++)
	{
		psLink = masLinks.Get(ui);
		if ((uiPosition >= psLink->uiStart) && (uiPosition < (size)psLink->uiStart + psLink->uiLength))
		{
			sLink = *psLink;
			mcGoTo.Call(this, &sLink);
			return;
		}
	}
}

