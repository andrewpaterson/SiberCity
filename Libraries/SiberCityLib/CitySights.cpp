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
#include "ProceduralLib/PersonTasks.h"
#include "CityMaker.h"
#include "CityPlaces.h"
#include "CitySights.h"
#include "IndoorWays.h"


#define SIGHT_BLOCK			16		//Game cells: how far those in the street may be from each other to be together.
#define SIGHT_MOST_COUNTED	12		//People.  More of them are no better.
#define SIGHT_SEEN_COSTS	30		//What a gathering's worth goes down by for each of its kind that's been seen lately.
#define SIGHT_COMING_COSTS	50		//What trouble's does while it's still to happen.


struct SSightKind
{
	const char*	szName;
	const char*	szComing;	//Before it happens.
	int32		iWorth;
	int32		iEach;		//More, for each person there.
};


static const SSightKind		gasSightKinds[SG_Max] =
{
	{"a fight",						"someone going to pick a fight",	1000,	0},
	{"an arrest",					"the police after someone",			900,	0},
	{"a theft",						"someone out to steal",				800,	0},
	{"someone being taken in",		"someone being taken in",			700,	0},
	{"dancing",						NULL,	20,	10},
	{"singing",						NULL,	20,	10},
	{"playing cards",				NULL,	20,	8},
	{"playing the machines",		NULL,	15,	7},
	{"drinking",					NULL,	10,	7},
	{"hanging about",				NULL,	15,	6},
	{"at prayer",					NULL,	10,	6},
	{"eating out",					NULL,	5,	5},
	{"shopping",					NULL,	0,	5},
	{"looking for work",			NULL,	5,	4},
	{"waiting for a bus or a train",	NULL,	5,	4},
	{"in hospital",					NULL,	5,	3},
	{"at work",						NULL,	0,	2},
	{"at school",					NULL,	0,	2},
};


//Those doing one thing in one place.
struct SSightCount
{
	int32	x;			//Of all of them added together, in fine cells.
	int32	y;
	uint16	uiWho;		//The first.
	uint16	uiMany;
};


//////////////////////////////////////////////////////////////////////////
//
// What somebody doing a task is part of, or SG_Max if it's nothing to go
// and see.
//
//////////////////////////////////////////////////////////////////////////
static ECitySight GetSightOf(uint16 uiTask)
{
	switch (uiTask)
	{
	case PTA_Fight:			return SG_Fight;
	case PTA_Arrest:		return SG_Arrest;
	case PTA_Steal:			return SG_Theft;
	case PTA_BeHeld:		return SG_Held;
	case PTA_Dance:			return SG_Dancing;
	case PTA_Sing:			return SG_Singing;
	case PTA_PlayCards:		return SG_Cards;
	case PTA_PlayMachine:	return SG_Games;
	case PTA_Drink:			return SG_Drinking;
	case PTA_HangAbout:		return SG_HangingAbout;
	case PTA_Pray:			return SG_Prayers;
	case PTA_EatOut:		return SG_EatingOut;
	case PTA_Shop:			return SG_Shopping;
	case PTA_FindWork:		return SG_Queue;
	case PTA_LieInWard:		return SG_Ward;
	case PTA_Work:			return SG_Working;
	case PTA_Study:			return SG_School;
	default:				return SG_Max;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody making trouble, or being seen to for it.  Once they're in a cell
// that's over.
//
//////////////////////////////////////////////////////////////////////////
static void AddTrouble(CCityBehaviour* pcPeople, uint16 uiWho, ECitySight eKind, CArrayTemplate<SCitySight>* pasDest)
{
	SCitySight	sSight;

	sSight.bComing = pcPeople->GetWalkers()->IsWalking(uiWho);
	sSight.sPlace = sSight.bComing ? pcPeople->GetWalkers()->GetPlace(uiWho) : pcPeople->GetPlace(uiWho);
	if (((eKind == SG_Held) && !sSight.bComing) || (GetPlaceStorey(sSight.sPlace) == CITY_PLACE_INSIDE))
	{
		return;
	}
	sSight.uiWhere = uiWho;
	sSight.iWorth = gasSightKinds[eKind].iWorth - (sSight.bComing ? SIGHT_COMING_COSTS : 0);
	sSight.uiWho = uiWho;
	sSight.uiMany = 1;
	sSight.uiKind = (uint8)eKind;
	pasDest->Add(&sSight);
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of them, if that's in the same room, or else where the
// first of them is.
//
//////////////////////////////////////////////////////////////////////////
static void AddGathering(CCityBehaviour* pcPeople, SSightCount* psCount, ECitySight eKind, uint32 uiWhere, CArrayTemplate<SCitySight>* pasDest)
{
	SCitySight		sSight;
	CIndoorWays*	pcWays;
	SPlace			sMiddle;

	pcWays = pcPeople->GetParts()->pcWays;
	sSight.sPlace = (eKind == SG_Waiting) ? pcPeople->GetWalkers()->GetPlace(psCount->uiWho) : pcPeople->GetPlace(psCount->uiWho);
	sMiddle = MakeCityPlace(SInt32Vec2(psCount->x / psCount->uiMany, psCount->y / psCount->uiMany), GetPlaceStorey(sSight.sPlace));
	if (pcWays->GetRoomAt(sMiddle) == pcWays->GetRoomAt(sSight.sPlace))
	{
		sSight.sPlace = sMiddle;
	}
	sSight.uiWhere = uiWhere;
	sSight.iWorth = gasSightKinds[eKind].iWorth + Lesser((int32)psCount->uiMany, SIGHT_MOST_COUNTED) * gasSightKinds[eKind].iEach;
	sSight.uiWho = psCount->uiWho;
	sSight.uiMany = psCount->uiMany;
	sSight.uiKind = (uint8)eKind;
	sSight.bComing = false;
	pasDest->Add(&sSight);
}


//////////////////////////////////////////////////////////////////////////
//
// All there is to see at the moment, in no order.  Whoever's in a building
// that can't be gone into is left out, and so is whoever's still on their
// way to where the others are.
//
//////////////////////////////////////////////////////////////////////////
void FindCitySights(CCityBehaviour* pcPeople, CArrayTemplate<SCitySight>* pasDest)
{
	CArrayTemplate<SSightCount>	asCounts;	//Of every kind of gathering, in every room and then every block.
	CCityMaker*					pcCity;
	CCityWalkers*				pcWalkers;
	SSightCount*				psCount;
	SInt32Vec2					sCell;
	SInt32Vec2					sFine;
	SPlace						sPlace;
	ECitySight					eKind;
	uint32						uiWhere;
	uint32						uiRooms;
	uint32						uiAcross;
	uint16						uiRoom;
	uint16						uiWho;
	size						ui;

	pcCity = pcPeople->GetParts()->pcCity;
	pcWalkers = pcPeople->GetWalkers();
	uiRooms = (uint32)pcCity->mcRooms.NumRooms();
	uiAcross = (uint32)(pcCity->mcGrid.GetWidth() / SIGHT_BLOCK + 1);
	asCounts.Init();
	asCounts.Resize((size)(uiRooms + uiAcross * (pcCity->mcGrid.GetDepth() / SIGHT_BLOCK + 1)) * (SG_Max - SG_Gathering));
	asCounts.Zero();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		eKind = pcPeople->GetSteps()->IsFree(uiWho) ? SG_Max : GetSightOf(pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask);
		if (eKind < SG_Gathering)
		{
			AddTrouble(pcPeople, uiWho, eKind, pasDest);
			continue;
		}
		sPlace = pcPeople->GetPlace(uiWho);
		if (pcWalkers->IsWalking(uiWho))
		{
			eKind = (pcWalkers->Get(uiWho)->uiLeg == WK_AtStop) ? SG_Waiting : SG_Max;
			sPlace = pcWalkers->GetPlace(uiWho);
		}
		if ((eKind == SG_Max) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
		{
			continue;
		}
		sCell = GetPlaceCell(sPlace);
		sFine = GetPlaceFine(sPlace);
		uiRoom = pcPeople->GetParts()->pcWays->GetRoomAt(sPlace);
		uiWhere = (uiRoom != CITY_NONE) ? uiRoom : (uiRooms + (uint32)(sCell.y / SIGHT_BLOCK) * uiAcross + (uint32)(sCell.x / SIGHT_BLOCK));
		psCount = asCounts.Get((size)uiWhere * (SG_Max - SG_Gathering) + (eKind - SG_Gathering));
		psCount->uiWho = (psCount->uiMany == 0) ? uiWho : psCount->uiWho;
		psCount->uiMany++;
		psCount->x += sFine.x;
		psCount->y += sFine.y;
	}
	for (ui = 0; ui < asCounts.NumElements(); ui++)
	{
		if (asCounts.Get(ui)->uiMany >= SIGHT_PEOPLE_LEAST)
		{
			AddGathering(pcPeople, asCounts.Get(ui), (ECitySight)(SG_Gathering + ui % (SG_Max - SG_Gathering)), (uint32)(ui / (SG_Max - SG_Gathering)), pasDest);
		}
	}
	asCounts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What it is, and how many are there if it's a gathering.
//
//////////////////////////////////////////////////////////////////////////
void AppendCitySight(CChars* pszDest, const SCitySight* psSight)
{
	pszDest->Append(psSight->bComing ? gasSightKinds[psSight->uiKind].szComing : gasSightKinds[psSight->uiKind].szName);
	if (psSight->uiKind >= SG_Gathering)
	{
		pszDest->Append(", ")->Append((int)psSight->uiMany)->Append(" people");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySights::Init(void) { masSeen.Init(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySights::Kill(void) { masSeen.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySights::Forget(void)
{
	masSeen.Kill();
	masSeen.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The best there is that hasn't been seen lately.  Once all of it has, it's
// gone round again.  False if nothing's going on.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySights::Next(CCityBehaviour* pcPeople, SCitySight* psDest)
{
	CArrayTemplate<SCitySight>	asSights;
	SCitySight*					psSight;
	SSightSeen					sSeen;
	bool						bFound;
	int32						iWorth;
	int32						iBest;
	int32						iTry;
	size						ui;

	asSights.Init();
	FindCitySights(pcPeople, &asSights);
	ForgetOld(pcPeople->GetNow());
	bFound = false;
	for (iTry = 0; (iTry < 2) && !bFound; iTry++)
	{
		iBest = 0;
		for (ui = 0; ui < asSights.NumElements(); ui++)
		{
			psSight = asSights.Get(ui);
			iWorth = psSight->iWorth - ((psSight->uiKind >= SG_Gathering) ? CountSeen(psSight->uiKind) * SIGHT_SEEN_COSTS : 0);
			if (!IsSeen(psSight) && (!bFound || (iWorth > iBest)))
			{
				*psDest = *psSight;
				iBest = iWorth;
				bFound = true;
			}
		}
		if (!bFound)
		{
			Forget();
		}
	}
	asSights.Kill();
	if (bFound)
	{
		sSeen.uiWhere = psDest->uiWhere;
		sSeen.uiAt = pcPeople->GetNow();
		sSeen.uiKind = psDest->uiKind;
		masSeen.Add(&sSeen);
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySights::ForgetOld(uint16 uiNow)
{
	size	ui;

	for (ui = masSeen.NumElements(); ui > 0; ui--)
	{
		if ((uint16)(uiNow - masSeen.Get(ui - 1)->uiAt) > SIGHT_SEEN_MINUTES)
		{
			masSeen.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCitySights::IsSeen(const SCitySight* psSight)
{
	size	ui;

	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		if ((masSeen.Get(ui)->uiWhere == psSight->uiWhere) && (masSeen.Get(ui)->uiKind == psSight->uiKind))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCitySights::CountSeen(uint8 uiKind)
{
	size	ui;
	int32	iSeen;

	iSeen = 0;
	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		iSeen += (masSeen.Get(ui)->uiKind == uiKind) ? 1 : 0;
	}
	return iSeen;
}

