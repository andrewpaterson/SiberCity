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
#include "SiberCityLib/PersonDescription.h"
#include "SiberCityLib/Valuables.h"
#include "SiberCityLib/VehicleCard.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "BelongingsPane.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily)
{
	PreInit();

	CGridContainer::Init(pWindow);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	mcGoTo.Init();
	OTMallocHeld<CCardPage>(mpPeople, pWindow, pTheme, pFamily);
	mpPeople->GetGoToEvent()->Add(this, &CBelongingsPane::LinkPressed);
	OTMallocHeld<CCardPage>(mpThings, pWindow, pTheme, pFamily);
	mpThings->GetGoToEvent()->Add(this, &CBelongingsPane::LinkPressed);
	AddComponent(mpPeople, 0, 0, 1, 1, 1, 1);
	AddComponent(mpThings, 1, 0, 1, 1, 1, 1);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsPane::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpPeople);
	M_Pointer(mpThings);
	U_Unknown(CReportLinkEvent, mcGoTo);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsPane::Free(void)
{
	mcGoTo.Kill();
	CGridContainer::Free();
}


CReportLinkEvent* CBelongingsPane::GetGoToEvent(void) { return &mcGoTo; }


//////////////////////////////////////////////////////////////////////////
//
// Nothing changes while a button's down on it, as what's pressed would go.
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsPane::Show(CBelongingsCard* pcCard, CCityBehaviour* pcPeople)
{
	Ptr<CComponent>	pDragged;

	pDragged = mpWindow->GetFocus()->GetDragComponent();
	if (pDragged.IsNotNull() && pDragged->IsWithin(this))
	{
		return;
	}
	ShowPeople(pcCard, pcPeople);
	mpThings->Begin();
	ShowDoors(pcCard, pcPeople);
	ShowThings(pcCard, pcPeople);
	mpThings->End();
}


//////////////////////////////////////////////////////////////////////////
//
// Each has their name and what they are to them, and under it what's felt and why, and how long it is since.
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsPane::ShowPeople(CBelongingsCard* pcCard, CCityBehaviour* pcPeople)
{
	SKnownPerson*	psKnown;
	CRichBlock*		pcBlock;
	CChars			szText;
	size			ui;

	mpPeople->Begin();
	mpPeople->AddHeading("People");
	if (pcCard->asPeople.NumElements() == 0)
	{
		mpPeople->AddDim(mpPeople->AddParagraph(), "Doesn't know anybody");
	}
	for (ui = 0; ui < pcCard->asPeople.NumElements(); ui++)
	{
		psKnown = pcCard->asPeople.Get(ui);
		pcBlock = mpPeople->AddParagraph();
		szText.Init();
		AppendPersonName(&szText, pcPeople, psKnown->uiWho);
		mpPeople->AddLink(pcBlock, szText.Text(), RL_Person, psKnown->uiWho);
		szText.Set("   ");
		szText.Append(psKnown->szTie);
		mpPeople->AddText(pcBlock, szText.Text());
		szText.Set("\n");
		szText.Append(psKnown->szFeeling);
		if (psKnown->szWhy[0] != 0)
		{
			szText.Append(". ")->Append(psKnown->szWhy);
		}
		if (psKnown->iDays != CARD_AT_HOME)
		{
			szText.Append(". Last in touch ");
			AppendDaysAgo(&szText, psKnown->iDays);
		}
		mpPeople->AddDim(pcBlock, szText.Text());
		szText.Kill();
	}
	mpPeople->End();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsPane::ShowDoors(CBelongingsCard* pcCard, CCityBehaviour* pcPeople)
{
	SKnownDoor*	psDoor;
	CRichBlock*	pcBlock;
	CChars		szText;
	size		ui;

	mpThings->AddHeading("Doors");
	if (pcCard->szEveryDoor != NULL)
	{
		mpThings->AddText(mpThings->AddParagraph(), pcCard->szEveryDoor);
	}
	else if (pcCard->asDoors.NumElements() == 0)
	{
		mpThings->AddDim(mpThings->AddParagraph(), "Doesn't know any codes");
	}
	for (ui = 0; ui < pcCard->asDoors.NumElements(); ui++)
	{
		psDoor = pcCard->asDoors.Get(ui);
		pcBlock = mpThings->AddParagraph();
		szText.Init();
		mpThings->AddText(pcBlock, psDoor->szPlace);
		if (psDoor->uiWhose != BEHAVIOUR_NONE)
		{
			mpThings->AddText(pcBlock, " of ");
			AppendPersonName(&szText, pcPeople, psDoor->uiWhose);
			mpThings->AddLink(pcBlock, szText.Text(), RL_Person, psDoor->uiWhose);
		}
		szText.Set("\n");
		szText.Append(psDoor->szHow)->Append("   ");
		AppendCode(&szText, psDoor->uiCode);
		mpThings->AddDim(pcBlock, szText.Text());
		szText.Kill();
	}
	if (!pcCard->cTold.Empty())
	{
		mpThings->AddCard(mpThings->AddParagraph(), &pcCard->cTold, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsPane::ShowThings(CBelongingsCard* pcCard, CCityBehaviour* pcPeople)
{
	CRichBlock*	pcBlock;
	CChars		szVehicle;
	size		ui;

	mpThings->AddHeading("Owns");
	if (!pcCard->cPlaces.Empty())
	{
		mpThings->AddCard(mpThings->AddParagraph(), &pcCard->cPlaces);
	}
	if (pcCard->auiOwn.NumElements() > 0)
	{
		AddThings(mpThings->AddParagraph(), &pcCard->auiOwn);
	}
	if (!pcCard->cShared.Empty())
	{
		mpThings->AddCard(mpThings->AddParagraph(), &pcCard->cShared, true);
	}
	if (pcCard->cPlaces.Empty() && (pcCard->auiOwn.NumElements() == 0) && (pcCard->auiThings.NumElements() == 0) && (pcCard->auiPledged.NumElements() == 0) && pcCard->cLost.Empty() && (pcCard->auiVehicles.NumElements() == 0))
	{
		mpThings->AddDim(mpThings->AddParagraph(), "Nothing of any worth");
		return;
	}
	for (ui = 0; ui < pcCard->auiVehicles.NumElements(); ui++)
	{
		szVehicle.Init();
		AppendVehicleName(&szVehicle, pcPeople, *pcCard->auiVehicles.Get(ui));
		mpThings->AddLink(mpThings->AddParagraph(), szVehicle.Text(), RL_Vehicle, *pcCard->auiVehicles.Get(ui));
		szVehicle.Kill();
	}
	if (pcCard->auiThings.NumElements() > 0)
	{
		AddThings(mpThings->AddParagraph(), &pcCard->auiThings);
	}
	if (pcCard->auiPledged.NumElements() > 0)
	{
		pcBlock = mpThings->AddParagraph();
		mpThings->AddDim(pcBlock, "At the pawn shop\n");
		AddThings(pcBlock, &pcCard->auiPledged);
	}
	if (!pcCard->cLost.Empty())
	{
		mpThings->AddCard(mpThings->AddParagraph(), &pcCard->cLost, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line each.
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsPane::AddThings(CRichBlock* pcBlock, CArrayTemplate<uint8>* pauiThings)
{
	CChars	szThings;
	size	ui;

	szThings.Init();
	for (ui = 0; ui < pauiThings->NumElements(); ui++)
	{
		szThings.Append((ui > 0) ? "\n" : "");
		AppendWithoutArticle(&szThings, GetValuable(*pauiThings->Get(ui))->szName);
	}
	mpThings->AddText(pcBlock, szThings.Text());
	szThings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsPane::LinkPressed(CComponent* pcFrom, const SReportLink* psLink) { mcGoTo.Call(this, psLink); }

