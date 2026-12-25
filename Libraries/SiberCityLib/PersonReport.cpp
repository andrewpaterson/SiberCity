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
#include "CityPlaces.h"
#include "HomeTables.h"
#include "PersonReport.h"


//////////////////////////////////////////////////////////////////////////
//
// With "a, b and c" between them.
//
//////////////////////////////////////////////////////////////////////////
static void AppendListed(CChars* pszDest, const char* szWhat, int32 iWhich, int32 iOf)
{
	pszDest->Append((iWhich == 0) ? "" : ((iWhich == iOf - 1) ? " and " : ", "))->Append(szWhat);
}


//////////////////////////////////////////////////////////////////////////
//
// The two or three things someone is more than most are, and their habits.  Nothing for someone who's neither way on
// anything.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonMarks(CChars* pszDest, SCreature* psCreature, SPerson* psPerson)
{
	static const char*	aszHabits[] = { "smokes", "drinks", "gambles" };
	const char*			aszMarks[CSC_Num + PSC_Num + 1 + 3];
	EScaleSide			eSide;
	int32				iMarks;
	int32				i;

	iMarks = 0;
	for (i = 0; i < CSC_Num; i++)
	{
		eSide = GetScaleSide(psCreature->uiScales, (uint8)i);
		if (eSide != SS_Neither)
		{
			aszMarks[iMarks++] = gaaszCreatureScales[i][(eSide == SS_First) ? 0 : 1];
		}
	}
	for (i = 0; i < PSC_Num; i++)
	{
		eSide = GetScaleSide(psPerson->uiScales, (uint8)i);
		if (eSide != SS_Neither)
		{
			aszMarks[iMarks++] = gaaszPersonScales[i][(eSide == SS_First) ? 0 : 1];
		}
	}
	if ((psCreature->iHours >= NIGHT_OWL / 2) || (psCreature->iHours <= -NIGHT_OWL / 2 + 1))
	{
		aszMarks[iMarks++] = (psCreature->iHours > 0) ? "a night owl" : "up early";
	}
	for (i = 0; i < 3; i++)
	{
		if ((psPerson->uiHabits & (HABIT_SMOKES << i)) != 0)
		{
			aszMarks[iMarks++] = aszHabits[i];
		}
	}
	for (i = 0; i < iMarks; i++)
	{
		AppendListed(pszDest, aszMarks[i], i, iMarks);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What kind of home they have, whom they share it with and what they've got between them.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonHome(CChars* pszDest, CCityBehaviour* pcPeople, const SCityParts* psParts, uint16 uiWho)
{
	SHousehold*		psHousehold;
	SCreatureTie*	psTie;
	CChars			szNames;
	uint16			uiOther;
	int32			iOthers;
	int32			iNamed;

	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	if (psHousehold->uiDwelling != BEHAVIOUR_NONE)
	{
		pszDest->Append("lives in the ")->Append(gaszHomeNames[psParts->pcHomes->GetArea(psHousehold->uiDwelling)->uiKind]);
	}
	else
	{
		pszDest->Append("has no home");
	}
	iOthers = psHousehold->uiPeople - 1;
	iNamed = Lesser(iOthers, REPORT_NAMED);
	if (iOthers == 0)
	{
		pszDest->Append(", alone");
	}
	else
	{
		pszDest->Append(", with ");
		uiOther = psHousehold->uiFirst;
		for (iOthers = 0; iOthers < iNamed; uiOther++)
		{
			if (uiOther == uiWho)
			{
				continue;
			}
			szNames.Init();
			pcPeople->AppendName(&szNames, uiOther);
			psTie = pcPeople->GetTies()->Find(uiWho, uiOther);
			if (psTie != NULL)
			{
				szNames.Append(" (")->Append(gaszPersonTies[psTie->uiKind])->Append(")");
			}
			AppendListed(pszDest, szNames.Text(), iOthers, (iNamed < psHousehold->uiPeople - 1) ? iNamed + 1 : iNamed);
			szNames.Kill();
			iOthers++;
		}
		if (iNamed < psHousehold->uiPeople - 1)
		{
			pszDest->Append(" and ")->Append(psHousehold->uiPeople - 1 - iNamed)->Append(" more");
		}
	}
	pszDest->Append((psHousehold->uiPeople > 1) ? "; between them " : "; ")->Append(psHousehold->iMoney)->Append(" in money");
	if (psHousehold->uiWeeksOwed != 0)
	{
		pszDest->Append(", ")->Append((int)psHousehold->uiWeeksOwed)->Append((psHousehold->uiWeeksOwed == 1) ? " week's rent owed" : " weeks' rent owed");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An hour of the day, as 08:30.
//
//////////////////////////////////////////////////////////////////////////
static void AppendMinute(CChars* pszDest, uint16 uiMinute)
{
	pszDest->Append((uiMinute < 600) ? "0" : "")->Append((int)(uiMinute / 60))->Append((uiMinute % 60 < 10) ? ":0" : ":")->Append((int)(uiMinute % 60));
}


//////////////////////////////////////////////////////////////////////////
//
// The lot whose inside a place is, as those are that can't be gone into: it's by the lot's door, out in the street.
// CITY_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindLotAt(CCityRecords* pcRecords, SPlace sPlace)
{
	size	ui;

	for (ui = 0; ui < pcRecords->GetLots()->NumElements(); ui++)
	{
		if (GetInsideOf(pcRecords->GetLot(ui)).Is(sPlace))
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they work or go to school, and when.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonPost(CChars* pszDest, CCityBehaviour* pcPeople, const SCityParts* psParts, uint16 uiWho)
{
	SPost*		psPost;
	SInt32Vec2	sCell;
	uint16		uiPost;
	uint16		uiLot;

	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	if (uiPost == BEHAVIOUR_NONE)
	{
		pszDest->Append((pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown) ? "no work" : "");
		return;
	}
	psPost = pcPeople->GetPost(uiPost);
	sCell = GetPlaceCell(psPost->sPlace);
	uiLot = FindLotAt(&psParts->pcCity->mcRecords, psPost->sPlace);
	pszDest->Append((psPost->uiWage != 0) ? "works at the " : "goes to the ");
	pszDest->Append((uiLot != CITY_NONE) ? gaszLotUseNames[psParts->pcCity->mcLayout.GetLots()->Get(uiLot)->eUse] : "street");
	pszDest->Append(" at ")->Append(sCell.x)->Append(", ")->Append(sCell.y)->Append(", ");
	AppendMinute(pszDest, psPost->sHours.uiFrom);
	pszDest->Append(" to ");
	AppendMinute(pszDest, psPost->sHours.uiTo);
	if (psPost->uiWage != 0)
	{
		pszDest->Append(", for ")->Append((int)psPost->uiWage)->Append(" a day");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of it on two lines: themselves, and their home.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonReport(CChars* pszDest, CCityBehaviour* pcPeople, const SCityParts* psParts, uint16 uiWho)
{
	size	uiLength;

	uiLength = pszDest->Length();
	AppendPersonMarks(pszDest, pcPeople->GetCreature(uiWho), pcPeople->GetPerson(uiWho));
	pszDest->Append((pszDest->Length() > uiLength) ? ".   " : "");
	AppendPersonPost(pszDest, pcPeople, psParts, uiWho);
	pszDest->Append("\n");
	AppendPersonHome(pszDest, pcPeople, psParts, uiWho);
}
