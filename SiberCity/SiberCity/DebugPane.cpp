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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "DebugPane.h"


#define DEBUG_PANE_GAP		6		//Round the button.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily)
{
	PreInit();

	CGridContainer::Init(pWindow);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	mszText.Init();
	OTMallocHeld<CCardPage>(mpPage, pWindow, pTheme, pFamily);
	OTMallocHeld<CButton>(mpCopy, pWindow, pTheme, BL_Small, Ptr<CImageCel>(), "Copy");
	mpCopy->SetAlignment(CSH_Left, CSV_Center);
	AddComponent(mpPage, 0, 0, 3, 1, 1, 1);
	AddGap(0, 1, DEBUG_PANE_GAP, DEBUG_PANE_GAP);
	AddComponent(mpCopy, 1, 2);
	AddGap(0, 3, DEBUG_PANE_GAP, DEBUG_PANE_GAP);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugPane::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpPage);
	M_Pointer(mpCopy);
	U_String(mszText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugPane::Free(void)
{
	mszText.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Each section's a paragraph, so that what's in it can be marked and copied by itself too.
//
//////////////////////////////////////////////////////////////////////////
void CDebugPane::Show(CDebugCard* pcCard, bool bAny)
{
	CRichBlock*	pcBlock;
	size		ui;

	mszText.Set("");
	pcCard->AppendText(&mszText);

	mpPage->Begin();
	if (!bAny)
	{
		mpPage->AddDim(mpPage->AddParagraph(), "Click on somebody, a wall or a thing.");
	}
	pcBlock = NULL;
	for (ui = 0; ui < pcCard->aszWhat.NumElements(); ui++)
	{
		if (pcCard->aszValues.Get(ui)->Empty())
		{
			mpPage->AddHeading(pcCard->aszWhat.Get(ui)->Text());
			pcBlock = NULL;
			continue;
		}
		if (pcBlock == NULL)
		{
			pcBlock = mpPage->AddParagraph();
		}
		else
		{
			mpPage->AddText(pcBlock, "\n");
		}
		mpPage->AddDim(pcBlock, pcCard->aszWhat.Get(ui)->Text());
		mpPage->AddDim(pcBlock, ":  ");
		mpPage->AddText(pcBlock, pcCard->aszValues.Get(ui)->Text());
	}
	mpPage->End();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugPane::Copy(void) { mpWindow->GetClipboard()->SetText(mszText.Text()); }
Ptr<CButton> CDebugPane::GetCopyButton(void) { return mpCopy; }

