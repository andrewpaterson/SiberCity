/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "BaseLib/IntegerHelper.h"
#include "Carriers.h"
#include "CityAccidents.h"
#include "CityBehaviour.h"
#include "CityTraffic.h"
#include "FootPaths.h"
#include "FootRoom.h"
#include "SavedItems.h"


#define ACCIDENT_LOOKS		2		//Ticks between looks at those who stand at a kerb.
#define ACCIDENT_ONE_IN		1400		//Of the looks at which somebody could misjudge a gap, how many they do.
#define ACCIDENT_LONGEST	80		//Ticks until somebody who's run out is over the road, or has thought better of it.
#define ACCIDENT_SLOWEST	40		//Nobody's hurt by what goes no faster, a tick.
#define ACCIDENT_STANDS		300		//Ticks that what has hit somebody stands there: ten minutes.
#define ACCIDENT_THROWN		(3 * TRAFFIC_CELL / 2)	//How far on they come down,
#define ACCIDENT_LANDS		3		//and the game cells from there that the pavement may be.
#define ACCIDENT_GRAVE		8		//One in as many is hurt so badly that they die, and twice as many of those who are hit
#define ACCIDENT_FAST		120		//by what goes faster than this, a tick, as on a main road, and again by something heavy.
#define ACCIDENT_GRAVE_MOST	4		//Minutes that they live, before anybody can come.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityAccidents::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masMisjudged.Init();
	miNearly = 0;
	miHit = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityAccidents::Kill(void)
{
	masMisjudged.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityAccidents::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItems(pcFile, &masMisjudged));
	ReturnOnFalse(pcFile->WriteInt32(miNearly));
	return pcFile->WriteInt32(miHit);
}
bool CCityAccidents::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadItems(pcFile, &masMisjudged, UINT16_MAX));
	ReturnOnFalse(pcFile->ReadInt32(&miNearly));
	return pcFile->ReadInt32(&miHit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityAccidents::NumNearly(void) const { return miNearly; }
int32 CCityAccidents::NumHit(void) const { return miHit; }


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's grown waits by themselves to run across a road.
//
//////////////////////////////////////////////////////////////////////////
bool CCityAccidents::MightMisjudge(uint16 uiWho, SCityWalker* psWalker)
{
	return (psWalker->uiLeg == WK_Street) && (psWalker->uiStood > 0) && !psWalker->sPassing.bMisjudges && (mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown) && mpcPeople->GetWalkers()->GetRoadside()->IsWaitingToJaywalk(psWalker) && mpcPeople->GetHurt()->CanGoDown(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What would hit somebody who waits at a kerb for a gap, if they went now.  CITY_NONE if they'd be over, or wouldn't go.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityAccidents::FindDanger(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;

	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	if (!MightMisjudge(uiWho, psWalker))
	{
		return CITY_NONE;
	}
	mpcPeople->GetWalkers()->GetRoadside()->FindKerbs(psWalker, &sFrom, &sTo);
	return mpcPeople->GetParts()->pcTraffic->GetPeople()->FindToHit(sFrom, sTo, psWalker->uiPace * RUN_FASTER);
}


//////////////////////////////////////////////////////////////////////////
//
// They go, and nothing that comes sees them.
//
//////////////////////////////////////////////////////////////////////////
void CCityAccidents::Misjudge(uint16 uiWho, uint16 uiTraffic)
{
	SMisjudged	sMisjudged;

	mpcPeople->GetWalkers()->Get(uiWho)->sPassing.bMisjudges = true;
	sMisjudged.uiWho = uiWho;
	sMisjudged.uiTraffic = uiTraffic;
	sMisjudged.uiTicks = 0;
	masMisjudged.Add(&sMisjudged);
}


//////////////////////////////////////////////////////////////////////////
//
// Once in a while one of those who wait at a kerb goes in front of what's coming.
//
//////////////////////////////////////////////////////////////////////////
void CCityAccidents::LookForGaps(void)
{
	uint16	uiTraffic;
	uint16	uiWho;
	size	ui;

	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiWho = mpcPeople->GetWalkers()->GetWalking(ui);
		uiTraffic = FindDanger(uiWho);
		if (uiTraffic == CITY_NONE)
		{
			continue;
		}
		miNearly++;
		if (HashMix32(HashMix32(mpcPeople->GetSeed() * 389 + uiWho) + mpcPeople->GetTicks()) % ACCIDENT_ONE_IN == 0)
		{
			Misjudge(uiWho, uiTraffic);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere on the pavement that's nearest to where they're thrown.
//
//////////////////////////////////////////////////////////////////////////
bool CCityAccidents::FindLanding(SCityWalker* psWalker, SCityVehicle* psVehicle, SInt32Vec2* psDest)
{
	CFootPaths*	pcPaths;
	SInt32Vec2	sHeading;
	SInt32Vec2	sPlace;
	SInt32Vec2	sCell;
	int32		iLong;
	int32		iFar;
	int32		iNearest;
	int32		x;
	int32		y;

	pcPaths = mpcPeople->GetWalkers()->GetPaths();
	mpcPeople->GetParts()->pcTraffic->GetPeople()->GetPlaceAhead(psVehicle, 0, 0, &sHeading);
	iLong = Greater(GetSquareRoot(sHeading.x * sHeading.x + sHeading.y * sHeading.y), 1);
	sPlace.Init(psWalker->sPlace.x + sHeading.x * ACCIDENT_THROWN / iLong, psWalker->sPlace.y + sHeading.y * ACCIDENT_THROWN / iLong);
	iNearest = INT32_MAX;
	for (y = -ACCIDENT_LANDS; y <= ACCIDENT_LANDS; y++)
	{
		for (x = -ACCIDENT_LANDS; x <= ACCIDENT_LANDS; x++)
		{
			sCell.Init(sPlace.x / TRAFFIC_CELL + x, sPlace.y / TRAFFIC_CELL + y);
			iFar = GetLongerWay(sPlace, SInt32Vec2(sCell.x * TRAFFIC_CELL + TRAFFIC_CELL / 2, sCell.y * TRAFFIC_CELL + TRAFFIC_CELL / 2));
			if ((iFar < iNearest) && pcPaths->IsWalkable(sCell.x, sCell.y) && !mpcPeople->GetWalkers()->GetWayRooms()->IsInTraffic(sCell) && !pcPaths->GetRoom()->IsRoad(sCell.x, sCell.y))
			{
				iNearest = iFar;
				*psDest = sCell;
			}
		}
	}
	return iNearest != INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// One in how many of those that it hits dies.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityAccidents::GetGraveOneIn(EVehicleKind eKind, int32 iSpeed)
{
	int32	iOneIn;

	iOneIn = ACCIDENT_GRAVE;
	if (iSpeed > ACCIDENT_FAST)
	{
		iOneIn /= 2;
	}
	if ((eKind == VK_Truck) || (eKind == VK_Bus) || (eKind == VK_RubbishTruck) || (eKind == VK_ArmouredVan))
	{
		iOneIn /= 2;
	}
	return iOneIn;
}


//////////////////////////////////////////////////////////////////////////
//
// They're thrown to the pavement and are badly hurt.  Whoever drove sends for help.
//
//////////////////////////////////////////////////////////////////////////
void CCityAccidents::Hit(uint16 uiWho, SCityVehicle* psVehicle)
{
	SCityWalker*	psWalker;
	SInt32Vec2		sLanding;
	SHurt*			psHurt;

	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	if (!mpcPeople->GetHurt()->CanBeKnockedDown(uiWho) || !FindLanding(psWalker, psVehicle, &sLanding))
	{
		return;
	}
	if (!mpcPeople->GetHurt()->KnockDown(uiWho, sLanding, GetHeadingSide(psVehicle->uiHeading)))
	{
		return;
	}
	psHurt = mpcPeople->GetHurt()->Find(uiWho);
	psHurt->uiFlags |= HURT_CALLED;
	if (HashMix32(mpcPeople->GetSeed() * 397 + uiWho + mpcPeople->GetTicks()) % GetGraveOneIn((EVehicleKind)psVehicle->uiKind, psVehicle->iSpeed) == 0)
	{
		psHurt->uiUntil = (uint16)(mpcPeople->GetNow() + ACCIDENT_GRAVE_MOST);
	}
	psVehicle->uiShaken = ACCIDENT_STANDS;
	miHit++;
}


//////////////////////////////////////////////////////////////////////////
//
// Until what's coming is over them, or they're over the road.  False once it's settled.
//
//////////////////////////////////////////////////////////////////////////
bool CCityAccidents::PassMisjudged(SMisjudged* psMisjudged)
{
	CCityTraffic*	pcTraffic;
	SCityWalker*	psWalker;
	SCityVehicle*	psVehicle;

	pcTraffic = mpcPeople->GetParts()->pcTraffic;
	psWalker = mpcPeople->GetWalkers()->Get(psMisjudged->uiWho);
	psVehicle = pcTraffic->GetVehicle(psMisjudged->uiTraffic);
	if (!mpcPeople->GetWalkers()->IsWalking(psMisjudged->uiWho) || !psWalker->sPassing.bMisjudges)
	{
		return false;
	}
	psMisjudged->uiTicks++;
	if ((psMisjudged->uiTicks > ACCIDENT_LONGEST) || !pcTraffic->IsAbout(psVehicle))
	{
		psWalker->sPassing.bMisjudges = false;
		return false;
	}
	if (pcTraffic->GetPeople()->IsOver(psVehicle, GetFlat(psWalker->sPlace)))
	{
		psWalker->sPassing.bMisjudges = false;
		if ((psVehicle->iSpeed > ACCIDENT_SLOWEST) && pcTraffic->GetPeople()->IsRunInto(psVehicle, 0, GetFlat(psWalker->sPlace)))
		{
			Hit(psMisjudged->uiWho, psVehicle);
		}
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody is hit before anybody's watching.
//
//////////////////////////////////////////////////////////////////////////
void CCityAccidents::Tick(void)
{
	size	ui;

	if ((mpcPeople->GetParts()->pcTraffic == NULL) || mpcPeople->IsRunningUp())
	{
		return;
	}
	for (ui = masMisjudged.NumElements(); ui > 0; ui--)
	{
		if (!PassMisjudged(masMisjudged.Get(ui - 1)))
		{
			masMisjudged.RemoveAt(ui - 1);
		}
	}
	if (mpcPeople->GetTicks() % ACCIDENT_LOOKS == 0)
	{
		LookForGaps();
	}
}

