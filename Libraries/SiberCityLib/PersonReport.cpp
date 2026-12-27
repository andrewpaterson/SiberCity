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
#include "ShopTables.h"


#define REPORT_HABITS	4		//Those that aren't of a day.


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
	static const char*	aszHabits[] = { "smokes", "drinks", "gambles", "prays" };
	const char*			aszMarks[CSC_Num + PSC_Num + 1 + REPORT_HABITS];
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
	for (i = 0; i < REPORT_HABITS; i++)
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
// Whom they're going out with if they don't live together, and that they're to move.
//
//////////////////////////////////////////////////////////////////////////
static void AppendCouple(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	SCouple*	psCouple;
	SMove*		psMove;
	uint16		uiPartner;

	psMove = pcPeople->FindMove(uiWho);
	uiPartner = pcPeople->GetPartner(uiWho);
	if (psMove != NULL)
	{
		pszDest->Append((psMove->uiWith != BEHAVIOUR_NONE) ? "; moving in with " : "; moving out");
		if (psMove->uiWith != BEHAVIOUR_NONE)
		{
			pcPeople->AppendName(pszDest, psMove->uiWith, pasLinks);
		}
	}
	else if ((uiPartner != BEHAVIOUR_NONE) && (pcPeople->GetPerson(uiPartner)->uiHousehold != pcPeople->GetPerson(uiWho)->uiHousehold))
	{
		psCouple = pcPeople->FindCouple(uiWho);
		if (pcPeople->FindMove(uiPartner) != NULL)
		{
			pszDest->Append("; ");
			pcPeople->AppendName(pszDest, uiPartner, pasLinks);
			pszDest->Append(" is moving in with them");
			return;
		}
		pszDest->Append(((psCouple != NULL) && pcPeople->IsLookingForHome(psCouple)) ? "; looking for a place with " : "; going out with ");
		pcPeople->AppendName(pszDest, uiPartner, pasLinks);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What kind of home they have, whom they share it with and what they've got between them.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonHome(CChars* pszDest, CCityBehaviour* pcPeople, const SCityParts* psParts, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	SHousehold*		psHousehold;
	SCreatureTie*	psTie;
	uint16			uiOther;
	int32			iOthers;
	int32			iNamed;
	size			uiStart;

	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	if (psHousehold->uiDwelling != BEHAVIOUR_NONE)
	{
		pszDest->Append("lives in the ");
		uiStart = pszDest->Length();
		pszDest->Append(gaszHomeNames[psParts->pcHomes->GetArea(psHousehold->uiDwelling)->uiKind]);
		AddReportLink(pasLinks, pszDest, uiStart, RL_Home, uiWho);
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
		iOthers = 0;
		for (uiOther = psHousehold->uiFirst; iOthers < iNamed; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
		{
			if (uiOther == uiWho)
			{
				continue;
			}
			AppendListed(pszDest, "", iOthers, (iNamed < psHousehold->uiPeople - 1) ? iNamed + 1 : iNamed);
			pcPeople->AppendName(pszDest, uiOther, pasLinks);
			psTie = pcPeople->GetTies()->Find(uiWho, uiOther);
			if (psTie != NULL)
			{
				pszDest->Append(" (")->Append(gaszPersonTies[psTie->uiKind])->Append(")");
			}
			iOthers++;
		}
		if (iNamed < psHousehold->uiPeople - 1)
		{
			pszDest->Append(" and ")->Append(psHousehold->uiPeople - 1 - iNamed)->Append(" more");
		}
	}
	AppendCouple(pszDest, pcPeople, uiWho, pasLinks);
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
// Where they work or go to school, and when.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonPost(CChars* pszDest, CCityBehaviour* pcPeople, const SCityParts* psParts, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	const SWorkKind*	psKind;
	SPost*				psPost;
	SInt32Vec2			sCell;
	uint16				uiPost;
	uint16				uiLot;
	size				uiStart;

	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	if (uiPost == BEHAVIOUR_NONE)
	{
		pszDest->Append((pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown) ? "no work" : "");
		return;
	}
	psPost = pcPeople->GetPost(uiPost);
	sCell = GetPlaceCell(psPost->sPlace);
	uiLot = pcPeople->GetLotOfPost(uiPost);
	psKind = pcPeople->GetWorkOf(uiPost);
	if (psKind != NULL)
	{
		pszDest->Append(psKind->szName)->Append(" at the ");
	}
	else
	{
		pszDest->Append((psPost->uiWage != 0) ? "works at the " : "goes to the ");
	}
	uiStart = pszDest->Length();
	pszDest->Append(((uiLot != CITY_NONE) && ((psKind == NULL) || (psKind->uiOpens != SV_Stall))) ? gaszLotUseNames[psParts->pcCity->mcLayout.GetLots()->Get(uiLot)->eUse] : "street");
	pszDest->Append(" at ")->Append(sCell.x)->Append(", ")->Append(sCell.y);
	AddReportLink(pasLinks, pszDest, uiStart, RL_Post, uiWho);
	pszDest->Append(", ");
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
void AppendPersonReport(CChars* pszDest, CCityBehaviour* pcPeople, const SCityParts* psParts, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	size	uiLength;

	uiLength = pszDest->Length();
	AppendPersonMarks(pszDest, pcPeople->GetCreature(uiWho), pcPeople->GetPerson(uiWho));
	pszDest->Append((pszDest->Length() > uiLength) ? ".   " : "");
	AppendPersonPost(pszDest, pcPeople, psParts, uiWho, pasLinks);
	pszDest->Append("\n");
	AppendPersonHome(pszDest, pcPeople, psParts, uiWho, pasLinks);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a link's to.  They may have lost their home or their work since it was written: then it's where they are, as it is
// for a person.
//
//////////////////////////////////////////////////////////////////////////
SPlace GetReportLinkPlace(CCityBehaviour* pcPeople, const SReportLink* psLink)
{
	uint16	uiPost;

	uiPost = pcPeople->GetPerson(psLink->uiWho)->uiPost;
	if ((psLink->uiLink == RL_Home) && (pcPeople->GetHouseholdOf(psLink->uiWho)->uiDwelling != BEHAVIOUR_NONE))
	{
		return pcPeople->GetCreature(psLink->uiWho)->sHome;
	}
	if ((psLink->uiLink == RL_Post) && (uiPost != BEHAVIOUR_NONE))
	{
		return pcPeople->GetPost(uiPost)->sPlace;
	}
	return pcPeople->GetPlace(psLink->uiWho);
}
