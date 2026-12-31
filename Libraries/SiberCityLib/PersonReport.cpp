/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BelongingsCard.h"
#include "PersonCard.h"
#include "PersonReport.h"
#include "SubjectCard.h"
#include "Valuables.h"


//////////////////////////////////////////////////////////////////////////
//
// A line such as "Bold, tidy, night owl".
//
//////////////////////////////////////////////////////////////////////////
static void AddTraits(CCardText* pcDest, CPersonCard* pcCard)
{
	CCardText	cLine;
	int32		i;

	cLine.Init();
	for (i = 0; i < pcCard->iTraits; i++)
	{
		cLine.Add((i == 0) ? "" : ", ");
		cLine.Add(pcCard->apszTraits[i]);
	}
	pcDest->AddLine(&cLine);
	cLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Their home, and those they live with.
//
//////////////////////////////////////////////////////////////////////////
static void AddHome(CCardText* pcDest, CCityBehaviour* pcPeople, CPersonCard* pcCard)
{
	SCardMember*	psMember;
	CCardText		cLine;
	size			ui;

	cLine.Init();
	cLine.AddText(&pcCard->cHome);
	for (ui = 0; ui < pcCard->asMembers.NumElements(); ui++)
	{
		psMember = pcCard->asMembers.Get(ui);
		cLine.Add((ui == 0) ? ", with " : ", ");
		cLine.AddName(pcPeople, psMember->uiWho);
		if (psMember->szTie[0] != 0)
		{
			cLine.szText.Append(" (")->Append(psMember->szTie)->Append(")");
		}
	}
	pcDest->AddLine(&cLine);
	cLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AddMoney(CCardText* pcDest, SCardMoney* psMoney)
{
	CCardText	cLine;

	cLine.Init();
	AppendRands(&cLine.szText, psMoney->iTotal);
	cLine.Add(" in money, ");
	AppendRands(&cLine.szText, psMoney->iOnThem);
	cLine.Add(" of it on them, ");
	AppendRands(&cLine.szText, psMoney->iAtHome);
	cLine.Add(" at home and ");
	AppendRands(&cLine.szText, psMoney->iInBank);
	cLine.Add(" in the bank");
	if (psMoney->iRentOwed != 0)
	{
		cLine.Add(", with ");
		AppendRands(&cLine.szText, psMoney->iRentOwed);
		cLine.Add(" of rent owed");
	}
	pcDest->AddLine(&cLine);
	cLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A line such as "Theirs: a watch, a camera", or nothing if there are none.
//
//////////////////////////////////////////////////////////////////////////
static void AddThings(CCardText* pcDest, const char* szWhose, CArrayTemplate<uint8>* pauiThings)
{
	CCardText	cLine;
	size		ui;

	cLine.Init();
	for (ui = 0; ui < pauiThings->NumElements(); ui++)
	{
		cLine.Add((ui == 0) ? szWhose : ", ");
		cLine.Add(GetValuable(*pauiThings->Get(ui))->szName);
	}
	pcDest->AddLine(&cLine);
	cLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What they know of doors, and what they own.
//
//////////////////////////////////////////////////////////////////////////
static void AddBelongings(CCardText* pcDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	CBelongingsCard	cCard;
	CCardText		cLine;
	size			ui;

	cCard.Init();
	cCard.Make(pcPeople, uiWho);
	pcDest->AddLine(&cCard.cTold);
	pcDest->AddLine(&cCard.cPlaces);
	AddThings(pcDest, "Theirs alone: ", &cCard.auiOwn);
	AddThings(pcDest, "At home: ", &cCard.auiThings);
	AddThings(pcDest, "At a pawn shop: ", &cCard.auiPledged);
	pcDest->AddLine(&cCard.cLost);
	for (ui = 0; ui < cCard.auiVehicles.NumElements(); ui++)
	{
		cLine.Init();
		AppendVehicleName(&cLine.szText, pcPeople, *cCard.auiVehicles.Get(ui));
		pcDest->AddLine(&cLine);
		cLine.Kill();
	}
	cCard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonReport(CCardText* pcDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	CPersonCard	cCard;
	CCardText	cLine;

	cCard.Init();
	cCard.Make(pcPeople, uiWho);
	cLine.Init();
	cLine.AddName(pcPeople, uiWho);
	cLine.szText.Append(", ")->Append(cCard.iAge);
	pcDest->AddLine(&cLine);
	cLine.Kill();
	pcDest->AddLine(&cCard.cDoing);
	pcDest->AddLine(&cCard.cReason);
	pcDest->AddLine(&cCard.cMood);
	AddTraits(pcDest, &cCard);
	if (cCard.bHome)
	{
		cLine.Init();
		cCard.AddPost(&cLine);
		pcDest->AddLine(&cLine);
		cLine.Kill();
		AddHome(pcDest, pcPeople, &cCard);
		pcDest->AddLine(&cCard.cPartner);
		AddMoney(pcDest, &cCard.sMoney);
		AddBelongings(pcDest, pcPeople, uiWho);
	}
	cCard.Kill();
}
