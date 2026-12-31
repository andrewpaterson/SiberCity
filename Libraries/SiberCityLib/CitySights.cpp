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
#include "City.h"
#include "CityPlaces.h"
#include "CitySights.h"
#include "IndoorWays.h"
#include "TableRows.h"
#include "CityUnits.h"


#define SIGHT_BLOCK			16		//Game cells: how far those in the street may be from each other to be together.
#define SIGHT_MOST_COUNTED	12		//People.  More of them are no better.
#define SIGHT_SEEN_COSTS	30		//What something's worth goes down by for each of its kind that's been seen lately.


struct SSightKind
{
	uint16		uiTask;		//That those who are part of it are doing, or BEHAVIOUR_NONE for those who only wait.
	const char*	szName;
	const char*	szComing;	//Before it happens, and
	int32		iComing;	//what it's worth then: about as much as a gathering, as it may be long in coming.
	int32		iWorth;
	int32		iEach;		//More, for each person there.
};


//By ECitySight.
static const SSightKind		gasSightKinds[] =
{
	{PTA_Fight,			"a fight",						"someone going to pick a fight",		130,	1000,	0},
	{PTA_Arrest,		"an arrest",					"the police after someone",				140,	900,	0},
	{PTA_PickPocket,	"a theft",						"someone out to steal",					100,	800,	0},
	{PTA_BeHeld,		"someone being taken in",		"someone being taken in",				120,	0,		0},
	{PTA_LieHurt,		"someone badly hurt",			"someone badly hurt",					120,	950,	0},
	{PTA_Dance,			"dancing",						NULL,									0,		20,		10},
	{PTA_Sing,			"singing",						NULL,									0,		20,		10},
	{PTA_PlayCards,		"playing cards",				NULL,									0,		20,		8},
	{PTA_PlayMachine,	"playing the machines",			NULL,									0,		15,		7},
	{PTA_Drink,			"drinking",						NULL,									0,		10,		7},
	{PTA_HangAbout,		"hanging about",				NULL,									0,		15,		6},
	{PTA_Pray,			"at prayer",					NULL,									0,		10,		6},
	{PTA_Farewell,		"a farewell",					NULL,									0,		60,		12},
	{PTA_EatOut,		"eating out",					NULL,									0,		5,		5},
	{PTA_Shop,			"shopping",						NULL,									0,		0,		5},
	{PTA_FindWork,		"looking for work",				NULL,									0,		5,		4},
	{BEHAVIOUR_NONE,	"waiting for a bus",			NULL,									0,		5,		4},
	{BEHAVIOUR_NONE,	"waiting for a train",			NULL,									0,		0,		2},	//There's often a roof in the way of a platform.
	{PTA_LieInWard,		"in hospital",					NULL,									0,		5,		3},
	{PTA_Work,			"at work",						NULL,									0,		0,		2},
	{PTA_Study,			"at school",					NULL,									0,		0,		2},
};


static_assert(NUM_ROWS(gasSightKinds) == SG_Max, "Each of ECitySight has a row.");


//Those doing one thing in one place.
struct SSightCount
{
	int32	x;			//Of all of them added together, in fine cells.
	int32	y;
	uint16	uiWho;		//The first, or the highest on a platform.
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
	int32	i;

	uiTask = (uint16)(IsCrimeTask(uiTask) ? (uint16)PTA_PickPocket : uiTask);
	uiTask = IsArrestTask(uiTask) ? (uint16)PTA_Arrest : ((uiTask == PTA_EatAtStall) ? (uint16)PTA_EatOut : uiTask);
	for (i = 0; (i < SG_Max) && ((uiTask == BEHAVIOUR_NONE) || (gasSightKinds[i].uiTask != uiTask)); i++)
	{
	}
	return (ECitySight)i;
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
	sSight.iRaised = 0;
	sSight.iWorth = sSight.bComing ? gasSightKinds[eKind].iComing : gasSightKinds[eKind].iWorth;
	sSight.uiWho = uiWho;
	sSight.uiMany = 1;
	sSight.uiKind = (uint8)eKind;
	pasDest->Add(&sSight);
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody is, but for whoever's waiting for a bus or a train, who's
// wherever they're standing and not where they'd set off from.
//
//////////////////////////////////////////////////////////////////////////
static SPlace GetSightPlace(CCityBehaviour* pcPeople, uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = pcPeople->GetWalkers()->Get(uiWho);
	return (psWalker->uiLeg == WK_AtStop) ? MakeCityPlace(GetWalkFine(psWalker->sPlace), 0) : pcPeople->GetPlace(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of them, if they're in a room and that's in it too, or else
// where the first of them is.
//
//////////////////////////////////////////////////////////////////////////
static void AddGathering(CCityBehaviour* pcPeople, SSightCount* psCount, ECitySight eKind, uint32 uiWhere, CArrayTemplate<SCitySight>* pasDest)
{
	SCitySight		sSight;
	CIndoorWays*	pcWays;
	SPlace			sMiddle;
	SInt32Vec2		sCell;

	pcWays = pcPeople->GetParts()->pcWays;
	sSight.sPlace = GetSightPlace(pcPeople, psCount->uiWho);
	sMiddle = MakeCityPlace(SInt32Vec2(psCount->x / psCount->uiMany, psCount->y / psCount->uiMany), GetPlaceStorey(sSight.sPlace));
	if ((pcWays->GetRoomAt(sSight.sPlace) != CITY_NONE) && (pcWays->GetRoomAt(sMiddle) == pcWays->GetRoomAt(sSight.sPlace)))
	{
		sSight.sPlace = sMiddle;
	}
	sSight.iRaised = 0;
	if (eKind == SG_Platform)
	{
		sCell = GetPlaceCell(sSight.sPlace);
		sSight.iRaised = pcPeople->GetWalkers()->Get(psCount->uiWho)->sPlace.z / WALK_UNITS;
		sSight.iRaised = (sSight.iRaised - pcPeople->GetParts()->pcCity->GetGrid()->GetGroundHeight(sCell.x, sCell.y)) / PATTERN_SIZE;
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
	CCity*						pcCity;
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
	uiRooms = (uint32)pcCity->GetRooms()->NumRooms();
	uiAcross = (uint32)(pcCity->GetGrid()->GetWidth() / SIGHT_BLOCK + 1);
	asCounts.Init();
	asCounts.Resize((size)(uiRooms + uiAcross * (pcCity->GetGrid()->GetDepth() / SIGHT_BLOCK + 1)) * (SG_Max - SG_Gathering));
	asCounts.Zero();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		eKind = GetSightOf(pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask);
		if (eKind < SG_Gathering)
		{
			AddTrouble(pcPeople, uiWho, eKind, pasDest);
			continue;
		}
		sPlace = GetSightPlace(pcPeople, uiWho);
		if (pcWalkers->IsWalking(uiWho))
		{
			eKind = !pcWalkers->GetRiding()->IsAtStop(uiWho) ? SG_Max : (pcWalkers->GetRiding()->IsAtPlatform(uiWho) ? SG_Platform : SG_BusQueue);
		}
		if ((eKind == SG_Max) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
		{
			continue;
		}
		sCell = GetPlaceCell(sPlace);
		sFine = GetPlaceFine(sPlace);
		uiRoom = ((eKind != SG_BusQueue) && (eKind != SG_Platform)) ? pcPeople->GetParts()->pcWays->GetRoomAt(sPlace) : (uint16)CITY_NONE;
		uiWhere = (uiRoom != CITY_NONE) ? uiRoom : (uiRooms + (uint32)(sCell.y / SIGHT_BLOCK) * uiAcross + (uint32)(sCell.x / SIGHT_BLOCK));
		psCount = asCounts.Get((size)uiWhere * (SG_Max - SG_Gathering) + (eKind - SG_Gathering));
		if ((psCount->uiMany == 0) || ((eKind == SG_Platform) && (pcWalkers->Get(uiWho)->sPlace.z > pcWalkers->Get(psCount->uiWho)->sPlace.z)))
		{
			psCount->uiWho = uiWho;  //Not one who's still on the way up.
		}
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
	masSeen.ReInit();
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
			iWorth = psSight->iWorth - CountSeen(psSight->uiKind) * SIGHT_SEEN_COSTS;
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

