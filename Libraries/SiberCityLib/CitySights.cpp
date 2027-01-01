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
#include "CityDrives.h"
#include "CityPlaces.h"
#include "CitySights.h"
#include "IndoorWays.h"
#include "TableRows.h"
#include "CityUnits.h"
#include "SightBlobs.h"


#define SIGHT_BLOCK			16		//Game cells: how far those in the street may be from each other to be together.
#define SIGHT_CLOSE			4		//Game cells in a block of CSightBlobs: about as much as is seen at once is three each way.
#define SIGHT_SEEN_COSTS	150		//Of 100: how much more of its worth something has to have for each like it that's been seen lately.


struct SSightKind
{
	uint16		uiTask;		//That those who are part of it are doing, or BEHAVIOUR_NONE if it doesn't go by that.
	const char*	szName;
	const char*	szComing;	//Before it happens, and
	int32		iComing;	//what it's worth then: about as much as a gathering, as it may be long in coming.
	int32		iWorth;
	int32		iEach;		//More, for each there,
	int32		iMost;		//up to so many.  More of them are no better.
	int32		iLeast;		//There, to be worth going to see.
	const char*	szOf;		//What's counted.
};


//By ECitySight.
static const SSightKind		gasSightKinds[] =
{
	{PTA_Fight,			"a fight",						"someone going to pick a fight",		130,	1000,	0,	1,	1,						NULL},
	{PTA_Arrest,		"an arrest",					"the police after someone",				140,	900,	0,	1,	1,						NULL},
	{PTA_HoldOut,		"a stand-off with the police",	"someone who'll hold out",				200,	1100,	0,	1,	1,						NULL},
	{PTA_Job,			"a robbery",					"some on their way to rob a place",		180,	1100,	0,	1,	1,						NULL},
	{PTA_Mug,			"someone being robbed",			"someone out to rob somebody",			130,	1000,	0,	1,	1,						NULL},
	{PTA_Burgle,		"a burglary",					"a burglar on their way",				120,	850,	0,	1,	1,						NULL},
	{PTA_StealCar,		"a car being stolen",			"someone out to steal a car",			120,	850,	0,	1,	1,						NULL},
	{PTA_Protection,	"a gang asking a shop for money",	"a gang on its way to a shop",		110,	800,	0,	1,	1,						NULL},
	{PTA_PickPocket,	"a theft",						"someone out to steal",					100,	800,	0,	1,	1,						NULL},
	{PTA_BeHeld,		"someone being taken in",		"someone being taken in",				120,	0,		0,	1,	1,						NULL},
	{PTA_LieHurt,		"someone badly hurt",			"someone badly hurt",					120,	950,	0,	1,	1,						NULL},
	{PTA_BeDead,		"someone who has died",			"someone who has died",					120,	700,	0,	1,	1,						NULL},
	{BEHAVIOUR_NONE,	"a car chase",					"a car chase",							1050,	1050,	0,	1,	1,						NULL},
	{BEHAVIOUR_NONE,	"lights on, in a hurry",		"lights on, in a hurry",				500,	500,	0,	1,	1,						NULL},
	{PTA_Dance,			"dancing",						NULL,									0,		20,		10,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_Sing,			"singing",						NULL,									0,		20,		10,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_Busk,			"singing for money",			NULL,									0,		90,		0,	1,	1,						"people"},
	{PTA_PlayCards,		"playing cards",				NULL,									0,		20,		8,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_PlayMachine,	"playing the machines",			NULL,									0,		15,		7,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_PlayChess,		"playing chess",				NULL,									0,		50,		10,	6,	2,						"people"},
	{PTA_Picnic,		"a picnic",						NULL,									0,		50,		10,	6,	2,						"people"},
	{PTA_PlayOutside,	"children playing",				NULL,									0,		25,		10,	12,	SIGHT_PEOPLE_LEAST,		"children"},
	{PTA_Drink,			"drinking",						NULL,									0,		10,		7,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_HangAbout,		"hanging about",				NULL,									0,		15,		6,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_KeepStreets,	"a gang on its streets",		NULL,									0,		40,		10,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_PrisonYard,	"in the prison yard",			NULL,									0,		25,		6,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_Pray,			"at prayer",					NULL,									0,		10,		6,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_Farewell,		"a farewell",					NULL,									0,		60,		12,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_EatOut,		"eating out",					NULL,									0,		5,		5,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_Shop,			"shopping",						NULL,									0,		0,		5,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_FindWork,		"looking for work",				NULL,									0,		5,		4,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{BEHAVIOUR_NONE,	"waiting for a bus",			NULL,									0,		5,		4,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{BEHAVIOUR_NONE,	"waiting for a train",			NULL,									0,		0,		2,	12,	SIGHT_PEOPLE_LEAST,		"people"},	//There's often a roof in the way of a platform.
	{PTA_LieInWard,		"in hospital",					NULL,									0,		5,		3,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_Work,			"at work",						NULL,									0,		0,		2,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{PTA_Study,			"at school",					NULL,									0,		0,		2,	12,	SIGHT_PEOPLE_LEAST,		"people"},
	{BEHAVIOUR_NONE,	"a crowd",						NULL,									0,		30,		3,	40,	12,						"people"},
	{BEHAVIOUR_NONE,	"traffic",						NULL,									0,		30,		12,	10,	4,						"vehicles"},
	{BEHAVIOUR_NONE,	"on the motorway",				NULL,									0,		20,		10,	10,	4,						"vehicles"},
};


static_assert(NUM_ROWS(gasSightKinds) == SG_Max, "Each of ECitySight has a row.");


//What's taken to be the same as another.
struct SSightTask
{
	uint16	uiTask;
	uint16	uiAs;
};


static const SSightTask		gasSightTasks[] =
{
	{PTA_Avenge,		PTA_Fight},
	{PTA_JobOutside,	PTA_Job},
	{PTA_JobDrive,		PTA_Job},
	{PTA_EatAtStall,	PTA_EatOut},
	{PTA_PlayOn,		PTA_PlayOutside},
	{PTA_JoinPicnic,	PTA_Picnic},
};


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
	size	ui;
	int32	i;

	for (ui = 0; ui < NUM_ROWS(gasSightTasks); ui++)
	{
		uiTask = (gasSightTasks[ui].uiTask == uiTask) ? gasSightTasks[ui].uiAs : uiTask;
	}
	uiTask = IsArrestTask(uiTask) ? (uint16)PTA_Arrest : uiTask;
	for (i = 0; (i < SG_Max) && ((uiTask == BEHAVIOUR_NONE) || (gasSightKinds[i].uiTask != uiTask)); i++)
	{
	}
	return ((i == SG_Max) && IsCrimeTask(uiTask)) ? SG_Theft : (ECitySight)i;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody making trouble, or being seen to for it.  Once they're in a cell
// that's over.  Nobody's there twice: what they drive comes first.
//
//////////////////////////////////////////////////////////////////////////
static void AddTrouble(CCityBehaviour* pcPeople, uint16 uiWho, ECitySight eKind, CArrayTemplate<SCitySight>* pasDest)
{
	SCitySight	sSight;
	size		ui;

	for (ui = 0; ui < pasDest->NumElements(); ui++)
	{
		if ((pasDest->Get(ui)->uiKind < SG_Gathering) && (pasDest->Get(ui)->uiWho == uiWho))
		{
			return;
		}
	}
	sSight.bComing = pcPeople->GetWalkers()->IsWalking(uiWho);
	sSight.sPlace = sSight.bComing ? pcPeople->GetWalkers()->GetPlace(uiWho) : pcPeople->GetPlace(uiWho);
	if (((eKind == SG_Held) && !sSight.bComing) || (GetPlaceStorey(sSight.sPlace) == CITY_PLACE_INSIDE))
	{
		return;
	}
	sSight.uiWhere = uiWho;
	sSight.sPoint.Init(0, 0, 0);
	sSight.iRaised = 0;
	sSight.iWorth = sSight.bComing ? gasSightKinds[eKind].iComing : gasSightKinds[eKind].iWorth;
	sSight.uiWho = uiWho;
	sSight.uiMany = 1;
	sSight.uiKind = (uint8)eKind;
	sSight.bOpen = false;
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
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetWorthOf(ECitySight eKind, int32 iMany) { return gasSightKinds[eKind].iWorth + Lesser(iMany, gasSightKinds[eKind].iMost) * gasSightKinds[eKind].iEach; }


//////////////////////////////////////////////////////////////////////////
//
// How many levels over the ground somewhere in the open is.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetRaised(CCityBehaviour* pcPeople, SInt32Vec3 sPoint)
{
	return Greater(0, (sPoint.z / WALK_UNITS - pcPeople->GetParts()->pcCity->GetGrid()->GetGroundHeight(sPoint.x / TRAFFIC_CELL, sPoint.y / TRAFFIC_CELL)) / PATTERN_SIZE);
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

	pcWays = pcPeople->GetParts()->pcWays;
	sSight.sPlace = GetSightPlace(pcPeople, psCount->uiWho);
	sMiddle = MakeCityPlace(SInt32Vec2(psCount->x / psCount->uiMany, psCount->y / psCount->uiMany), GetPlaceStorey(sSight.sPlace));
	if ((pcWays->GetRoomAt(sSight.sPlace) != CITY_NONE) && (pcWays->GetRoomAt(sMiddle) == pcWays->GetRoomAt(sSight.sPlace)))
	{
		sSight.sPlace = sMiddle;
	}
	sSight.bOpen = (eKind == SG_Platform) || (eKind == SG_BusQueue);
	sSight.sPoint = pcPeople->GetWalkers()->Get(psCount->uiWho)->sPlace;
	sSight.iRaised = (eKind == SG_Platform) ? GetRaised(pcPeople, sSight.sPoint) : 0;
	sSight.uiWhere = uiWhere;
	sSight.iWorth = GetWorthOf(eKind, psCount->uiMany);
	sSight.uiWho = psCount->uiWho;
	sSight.uiMany = psCount->uiMany;
	sSight.uiKind = (uint8)eKind;
	sSight.bComing = false;
	pasDest->Add(&sSight);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's in the street or a park where they can be seen, whatever they're doing there.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInOpen(CCityBehaviour* pcPeople, uint16 uiWho, SPlace sPlace)
{
	CCityWalkers*	pcWalkers;

	pcWalkers = pcPeople->GetWalkers();
	if (pcWalkers->IsWalking(uiWho) && (!pcWalkers->IsSeen(uiWho) || pcWalkers->IsClimbing(uiWho) || pcWalkers->GetRiding()->IsAtPlatform(uiWho)))
	{
		return false;
	}
	return (GetPlaceStorey(sPlace) == 0) && (pcPeople->GetParts()->pcWays->GetRoomAt(sPlace) == CITY_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever there are a lot of them together, the most of them first.  Where two of those are in one block of the streets, it's the larger.
//
//////////////////////////////////////////////////////////////////////////
static void AddBlobs(CCityBehaviour* pcPeople, CSightBlobs* pcBlobs, ECitySight eKind, CArrayTemplate<SCitySight>* pasDest)
{
	CCityGrid*		pcGrid;
	SSightBlob		sBlob;
	SSightPoint*	psPoint;
	SCitySight		sSight;
	SInt32Vec2		sFine;
	size			uiFirst;
	size			ui;

	pcGrid = pcPeople->GetParts()->pcCity->GetGrid();
	uiFirst = pasDest->NumElements();
	while (pcBlobs->TakeMost(gasSightKinds[eKind].iLeast, &sBlob))
	{
		psPoint = pcBlobs->GetPoint(sBlob.uiPoint);
		sFine.Init(Greater(0, Lesser(psPoint->sPlace.x / WALK_UNITS, pcGrid->GetWidth() * PATTERN_SIZE - 1)), Greater(0, Lesser(psPoint->sPlace.y / WALK_UNITS, pcGrid->GetDepth() * PATTERN_SIZE - 1)));
		sSight.uiWhere = (uint32)(sFine.y / PATTERN_SIZE / SIGHT_BLOCK * (pcGrid->GetWidth() / SIGHT_BLOCK + 1) + sFine.x / PATTERN_SIZE / SIGHT_BLOCK);
		for (ui = uiFirst; (ui < pasDest->NumElements()) && (pasDest->Get(ui)->uiWhere != sSight.uiWhere); ui++)
		{
		}
		if (ui < pasDest->NumElements())
		{
			continue;
		}
		sSight.sPlace = MakeCityPlace(sFine, 0);
		sSight.sPoint = psPoint->sPlace;
		sSight.iRaised = (eKind == SG_Motorway) ? GetRaised(pcPeople, psPoint->sPlace) : 0;
		sSight.iWorth = GetWorthOf(eKind, sBlob.iMany);
		sSight.uiWho = psPoint->uiWho;
		sSight.uiMany = (uint16)sBlob.iMany;
		sSight.uiKind = (uint8)eKind;
		sSight.bComing = false;
		sSight.bOpen = true;
		pasDest->Add(&sSight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's on the roads: where there's the most of it, and whoever drives with their lights on or is chased.  Buses and whoever only passes by
// are counted too.
//
//////////////////////////////////////////////////////////////////////////
static void AddVehicleSights(CCityBehaviour* pcPeople, CArrayTemplate<SCitySight>* pasDest)
{
	CCityTraffic*	pcTraffic;
	SCityVehicle*	psVehicle;
	CSightBlobs		cStreets;
	CSightBlobs		cMotorway;
	SInt32Vec2		sCells;
	uint16			uiDriven;
	uint16			uiDriver;
	size			ui;

	pcTraffic = pcPeople->GetWalkers()->GetTraffic();
	if (pcTraffic == NULL)
	{
		return;
	}
	sCells.Init(pcPeople->GetParts()->pcCity->GetGrid()->GetWidth(), pcPeople->GetParts()->pcCity->GetGrid()->GetDepth());
	cStreets.Init(sCells, SIGHT_CLOSE);
	cMotorway.Init(sCells, SIGHT_CLOSE);
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if (!pcTraffic->IsAbout(psVehicle) || pcTraffic->GetTrips()->IsStanding(psVehicle))
		{
			continue;
		}
		(pcTraffic->IsOnMotorway(psVehicle) ? &cMotorway : &cStreets)->Add(psVehicle->sPlace, BEHAVIOUR_NONE);
		uiDriven = pcTraffic->IsUrgent(psVehicle) ? pcPeople->GetDrives()->FindDriven((uint16)ui) : (uint16)BEHAVIOUR_NONE;
		uiDriver = (uiDriven != BEHAVIOUR_NONE) ? pcPeople->GetDrives()->GetDriver(uiDriven) : (uint16)BEHAVIOUR_NONE;
		if (uiDriver != BEHAVIOUR_NONE)
		{
			AddTrouble(pcPeople, uiDriver, psVehicle->bFlees ? SG_Chase : SG_Urgent, pasDest);
		}
	}
	AddBlobs(pcPeople, &cStreets, SG_Traffic, pasDest);
	AddBlobs(pcPeople, &cMotorway, SG_Motorway, pasDest);
	cMotorway.Kill();
	cStreets.Kill();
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
	CSightBlobs					cCrowds;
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
	cCrowds.Init(SInt32Vec2(pcCity->GetGrid()->GetWidth(), pcCity->GetGrid()->GetDepth()), SIGHT_CLOSE);
	AddVehicleSights(pcPeople, pasDest);
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		eKind = GetSightOf(pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask);
		if (eKind < SG_Gathering)
		{
			AddTrouble(pcPeople, uiWho, eKind, pasDest);
			continue;
		}
		sPlace = pcWalkers->IsWalking(uiWho) ? pcWalkers->GetPlace(uiWho) : pcPeople->GetPlace(uiWho);
		if (IsInOpen(pcPeople, uiWho, sPlace))
		{
			sFine = GetPlaceFine(sPlace);
			cCrowds.Add(GetFineMiddle(sFine, pcCity->GetGrid()->GetGroundHeight(sFine.x / PATTERN_SIZE, sFine.y / PATTERN_SIZE)), uiWho);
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
		if ((int32)asCounts.Get(ui)->uiMany >= gasSightKinds[SG_Gathering + ui % (SG_Max - SG_Gathering)].iLeast)
		{
			AddGathering(pcPeople, asCounts.Get(ui), (ECitySight)(SG_Gathering + ui % (SG_Max - SG_Gathering)), (uint32)(ui / (SG_Max - SG_Gathering)), pasDest);
		}
	}
	AddBlobs(pcPeople, &cCrowds, SG_Crowd, pasDest);
	cCrowds.Kill();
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
	if ((psSight->uiKind >= SG_Gathering) && (psSight->uiMany > 1))
	{
		pszDest->Append(", ")->Append((int)psSight->uiMany)->Append(" ")->Append(gasSightKinds[psSight->uiKind].szOf);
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
			iWorth = psSight->iWorth * 100 / (100 + CountSeen(psSight->uiKind) * SIGHT_SEEN_COSTS);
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

	for (ui = masSeen.NumElements(); ui > 0; ui--)  //The last was seen last.
	{
		if (((uint16)(uiNow - masSeen.Get(ui - 1)->uiAt) > SIGHT_SEEN_MINUTES) && (masSeen.NumElements() - ui >= SIGHT_SEEN_LEAST))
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
// Of the same kind.  All trouble's alike too, or there'd be nothing else to see in a city that's never without it, and its own kind
// counts twice.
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
		iSeen += ((masSeen.Get(ui)->uiKind < SG_Gathering) && (uiKind < SG_Gathering)) ? 1 : 0;
	}
	return iSeen;
}

