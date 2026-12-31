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
#include "SiberCityLib/BelongingsCard.h"
#include "SiberCityLib/PersonDescription.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "DeathsPane.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDeathsPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily)
{
	PreInit();

	CCardPage::Init(pWindow, pTheme, pFamily);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDeathsPane::Class(void) { CCardPage::Class(); }
void CDeathsPane::Free(void) { CCardPage::Free(); }


//////////////////////////////////////////////////////////////////////////
//
// Nothing changes while a button's down on it, as what's pressed would go.
//
//////////////////////////////////////////////////////////////////////////
void CDeathsPane::Show(CDeathsCard* pcCard, CCityBehaviour* pcPeople)
{
	Ptr<CComponent>	pDragged;
	SDeathOnCard*	psDeath;
	CRichBlock*		pcBlock;
	CChars			szText;
	size			ui;

	pDragged = mpWindow->GetFocus()->GetDragComponent();
	if (pDragged.IsNotNull() && pDragged->IsWithin(this))
	{
		return;
	}
	Begin();
	if (pcCard->iDied == 0)
	{
		AddDim(AddParagraph(), "Nobody has died yet");
	}
	else
	{
		szText.Init();
		pcCard->AppendCauses(&szText);
		AddDim(AddParagraph(), szText.Text());
		szText.Kill();
	}
	for (ui = 0; ui < pcCard->asDeaths.NumElements(); ui++)
	{
		psDeath = pcCard->asDeaths.Get(ui);
		pcBlock = AddParagraph();
		szText.Init();
		AppendDeadName(&szText, pcPeople, pcPeople->GetEstate()->GetDead(psDeath->uiDead));
		AddLink(pcBlock, szText.Text(), RL_Dead, psDeath->uiDead);
		szText.Set(", ");
		szText.Append((int32)psDeath->uiYears);
		AddText(pcBlock, szText.Text());
		szText.Set("\nFrom ");
		szText.Append(psDeath->szBy)->Append(", ");
		AppendDaysAgo(&szText, psDeath->iDays);
		szText.Append("\n");
		AppendCapital(&szText, psDeath->szPlace);
		AddDim(pcBlock, szText.Text());
		szText.Kill();
	}
	End();
}

