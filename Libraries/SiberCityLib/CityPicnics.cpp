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
//////////////////////////////////////////////////////////////////////////
//
// Picnics, and company at the tables that there are in parks.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityBehaviour.h"
#include "CityPicnics.h"
#include "Props.h"


#define PICNIC_FROM			(11 * 60)	//By daylight.
#define PICNIC_UNTIL		(17 * 60 + 30)
#define PICNIC_FREE			120			//Minutes until they're due anywhere.
#define PICNIC_ONE_IN		3			//How often somebody with time on their hands does with only one other, as CCityOutdoors::IsMindedToGoOut has it.
#define PICNIC_PARTY		2			//With so many who'd come they always do.
#define PICNIC_HUNGER		205			//Whoever's fuller than this doesn't.
#define PICNIC_TOILET		195			//Whoever's further gone than this goes there first.
#define PICNIC_FAR			90			//Game cells on foot from their door.
#define PICNIC_STRENGTH		12			//As a walk or a bench.
#define PICNIC_SEATS		2			//At a table, at least.
#define COMPANY_FAR			18			//Game cells on foot from their door to a table where somebody sits.
#define TABLE_SEATS			4			//One table's are made one after the other, and there are no more than this,
#define TABLE_ACROSS		(8 * WALK_UNITS)	//nor farther from each other, one way or the other.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPicnics::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has the time and could eat packs something and asks others along to a table in a park that nobody's at.  Nobody does it by themselves.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPicnics::FindWant(uint16 uiWho, SWant* psWant)
{
	uint32	uiSpot;
	int32	iCompany;

	if ((mpcPeople->GetMinuteOfDay() < PICNIC_FROM) || (mpcPeople->GetMinuteOfDay() > PICNIC_UNTIL) || mpcPeople->IsDark() || (mpcPeople->GetCreature(uiWho)->uiAge < CAG_Teen) || (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] > PICNIC_HUNGER) || (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Toilet] < PICNIC_TOILET) ||
		mpcPeople->GetWork()->IsDue(uiWho, PICNIC_FREE) || (mpcPeople->GetHolders(mpcPeople->GetCreature(uiWho)->uiHome)->uiLarder == ITEM_NONE))
	{
		return false;
	}
	iCompany = mpcPeople->GetInvites()->CountCompany(uiWho, PTA_Picnic);
	if ((iCompany == 0) || ((iCompany < PICNIC_PARTY) && !mpcPeople->GetOutdoors()->IsMindedToGoOut(uiWho, PICNIC_ONE_IN)))
	{
		return false;
	}
	uiSpot = FindTable(uiWho, PICNIC_FAR, false);
	if (uiSpot == HOME_SPOTS_NONE)
	{
		return false;
	}
	psWant->Init(PTA_Picnic, PICNIC_STRENGTH, mpcPeople->GetSpot(uiSpot)->uiOffer, BL_Need, CN_Fun, BEHAVIOUR_NONE);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A seat at a table near their door where somebody sits already whom they don't mind.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPicnics::FindCompany(uint16 uiWho, SWant* psWant)
{
	uint32	uiSpot;

	uiSpot = FindTable(uiWho, COMPANY_FAR, true);
	if (uiSpot == HOME_SPOTS_NONE)
	{
		return false;
	}
	psWant->Init(PTA_SitOutside, PICNIC_STRENGTH, mpcPeople->GetSpot(uiSpot)->uiOffer, BL_Need, CN_Fun, BEHAVIOUR_NONE);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest seat to their door at a table that isn't a long way round: one that somebody sits at if bCompany is true, or else one for a picnic
// that nobody does.  HOME_SPOTS_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityPicnics::FindTable(uint16 uiWho, int32 iMost, bool bCompany)
{
	CCityHomes*	pcHomes;
	SRoomSpot*	psSpot;
	SInt32Vec2	sHome;
	uint32		uiSpot;
	uint32		uiNearest;
	uint16		uiOutdoors;
	int32		iNearest;
	int32		iFar;

	pcHomes = mpcPeople->GetParts()->pcHomes;
	uiOutdoors = pcHomes->GetOutdoors();
	sHome = mpcPeople->GetHomeCell(uiWho);
	uiNearest = HOME_SPOTS_NONE;
	iNearest = iMost + 1;
	for (uiSpot = pcHomes->FindTaskSpot(uiOutdoors, PTA_SitOutside); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindTaskSpot(uiOutdoors, PTA_SitOutside, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		iFar = GetCellsApart(GetPlaceCell(psSpot->sPlace), sHome);
		if (!psSpot->bAtTable || (iFar >= iNearest) || (GetAt(uiSpot) != BEHAVIOUR_NONE) || !mpcPeople->MayTake(uiWho, psSpot->uiOffer))
		{
			continue;
		}
		if (bCompany ? IsInCompany(uiWho, uiSpot) : ((psSpot->uiProp == PR_PicnicTable) && (CountSeats(uiSpot) >= PICNIC_SEATS)))
		{
			iNearest = iFar;
			uiNearest = uiSpot;
		}
	}
	if ((uiNearest != HOME_SPOTS_NONE) && !mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sHome, GetPlaceCell(mpcPeople->GetSpot(uiNearest)->sPlace), iMost))
	{
		return HOME_SPOTS_NONE;
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityPicnics::IsSameTable(uint32 uiSpot, uint32 uiOther)
{
	SRoomSpot*	psSpot;
	SRoomSpot*	psOther;

	psSpot = mpcPeople->GetSpot(uiSpot);
	psOther = mpcPeople->GetSpot(uiOther);
	return psSpot->bAtTable && psOther->bAtTable && (psSpot->uiProp == psOther->uiProp) && (abs(psSpot->sBody.x - psOther->sBody.x) < TABLE_ACROSS) && (abs(psSpot->sBody.y - psOther->sBody.y) < TABLE_ACROSS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has a seat, there or on their way, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityPicnics::GetAt(uint32 uiSpot)
{
	uint32	uiOffer;
	uint16	uiWho;

	uiOffer = mpcPeople->GetSpot(uiSpot)->uiOffer;
	uiWho = mpcPeople->GetOffers()->Get(uiOffer)->uiHeldBy;
	return ((uiWho != BEHAVIOUR_NONE) && mpcPeople->GetOffers()->IsHeldBy(uiOffer, uiWho, mpcPeople->GetNow())) ? uiWho : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// How many there are at a table that nobody's at, and none if somebody is.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPicnics::CountSeats(uint32 uiSpot)
{
	uint32	uiOther;
	int32	iSeats;

	iSeats = 0;
	for (uiOther = uiSpot - Lesser(uiSpot, TABLE_SEATS - 1); (uiOther < uiSpot + TABLE_SEATS) && (uiOther < mpcPeople->GetParts()->pcHomes->NumSpots()); uiOther++)
	{
		if (!IsSameTable(uiSpot, uiOther))
		{
			continue;
		}
		if (GetAt(uiOther) != BEHAVIOUR_NONE)
		{
			return 0;
		}
		iSeats++;
	}
	return iSeats;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody sits at the same table, and nobody whom they can't abide.  A picnic is for whoever's been asked.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPicnics::IsInCompany(uint16 uiWho, uint32 uiSpot)
{
	uint32	uiOther;
	uint16	uiThem;
	bool	bCompany;

	bCompany = false;
	for (uiOther = uiSpot - Lesser(uiSpot, TABLE_SEATS - 1); (uiOther < uiSpot + TABLE_SEATS) && (uiOther < mpcPeople->GetParts()->pcHomes->NumSpots()); uiOther++)
	{
		uiThem = IsSameTable(uiSpot, uiOther) ? GetAt(uiOther) : (uint16)BEHAVIOUR_NONE;
		if (uiThem == BEHAVIOUR_NONE)
		{
			continue;
		}
		if ((uiThem == uiWho) || (mpcPeople->GetTaskOf(uiThem) != PTA_SitOutside) || (mpcPeople->GetTies()->GetFeeling(uiWho, uiThem) < 0))
		{
			return false;
		}
		bCompany = true;
	}
	return bCompany;
}


//////////////////////////////////////////////////////////////////////////
//
// A free seat at the table that whoever asked them to a picnic has one at.  HOME_SPOTS_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityPicnics::FindSeatBy(uint16 uiWho, uint16 uiHost)
{
	SWant*	psHost;
	uint32	uiSpot;
	uint32	uiOther;

	psHost = &mpcPeople->GetSteps()->Get(uiHost)->sWant;
	if (mpcPeople->GetSteps()->IsFree(uiHost) || (psHost->uiTask != PTA_Picnic) || (psHost->uiOffer == ITEM_NONE))
	{
		return HOME_SPOTS_NONE;
	}
	uiSpot = mpcPeople->GetParts()->pcHomes->GetSpotOfOffer(psHost->uiOffer);
	for (uiOther = uiSpot - Lesser(uiSpot, TABLE_SEATS - 1); (uiOther < uiSpot + TABLE_SEATS) && (uiOther < mpcPeople->GetParts()->pcHomes->NumSpots()); uiOther++)
	{
		if ((uiOther != uiSpot) && IsSameTable(uiSpot, uiOther) && (GetAt(uiOther) == BEHAVIOUR_NONE) && mpcPeople->MayTake(uiWho, mpcPeople->GetSpot(uiOther)->uiOffer))
		{
			return uiOther;
		}
	}
	return HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever asked the others to a picnic at the table that a seat's at, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityPicnics::FindPicnicAt(uint32 uiSpot)
{
	uint32	uiOther;
	uint16	uiThem;

	for (uiOther = uiSpot - Lesser(uiSpot, TABLE_SEATS - 1); (uiOther < uiSpot + TABLE_SEATS) && (uiOther < mpcPeople->GetParts()->pcHomes->NumSpots()); uiOther++)
	{
		uiThem = IsSameTable(uiSpot, uiOther) ? GetAt(uiOther) : (uint16)BEHAVIOUR_NONE;
		if ((uiThem != BEHAVIOUR_NONE) && (mpcPeople->GetTaskOf(uiThem) == PTA_Picnic))
		{
			return uiThem;
		}
	}
	return BEHAVIOUR_NONE;
}

