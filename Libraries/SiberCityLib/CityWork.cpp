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
//////////////////////////////////////////////////////////////////////////
//
// Who has which post in a city, how long the way to it is, and where work's asked for.  Whom the firms take on is in CityHiring.cpp, and
// who moves home for work in CityMovingToWork.cpp.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityHomes.h"
#include "CityMoney.h"
#include "CityPlaces.h"
#include "HomeTables.h"


#define WAY_LONGER_ONE_IN	6		//The way to work is taken to be longer by one part in so many,
#define WAY_SPARE			10		//and so many minutes,
#define WAY_ALLOWED_MOST	240		//but nobody allows more than this for it.
#define WAY_FOR_OTHERS		60		//Whoever drives others to work goes this much sooner, to wait for them.
#define WORK_OFFICE_FAR		200		//Minutes that they'd go to be found a post.
#define WORK_OFFICE_OPENS	(8 * 60 + 30)
#define WORK_OFFICE_SHUTS	(16 * 60)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWork::Init(CPersonWorld* pcWorld)
{
	CPersonWork::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
	mauiPostSpots.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::Write(CFileWriter* pcFile) { return CPersonWork::Write(pcFile) && mauiPostSpots.Write(pcFile); }
bool CCityWork::Read(CFileReader* pcFile) { return CPersonWork::Read(pcFile) && mauiPostSpots.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWork::Kill(void)
{
	mauiPostSpots.Kill();
	mpcPeople = NULL;
	CPersonWork::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// They find out how long the way there is, against what would be reckoned.  A stall in the street that nobody has is theirs from now on.
//
//////////////////////////////////////////////////////////////////////////
void CCityWork::Give(uint16 uiWho, uint16 uiPost)
{
	CPersonWork::Give(uiWho, uiPost);
	if (mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown)
	{
		mpcPeople->FitNursery(mpcPeople->GetPerson(uiWho)->uiHousehold);
	}
	if (uiPost != BEHAVIOUR_NONE)
	{
		mpcPeople->GetWayTimes()->MeasureToWork(uiWho);
		mpcPeople->TakeOverStall(uiWho, Get(uiPost)->uiWorkplace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's place it is works there for as long as it's theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::Keeps(uint16 uiWho)
{
	uint16	uiArea;

	uiArea = (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? GetOf(uiWho)->uiWorkplace : (uint16)BEHAVIOUR_NONE;
	return (uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetMoney()->GetPlace(uiArea) != NULL) && IsSameOwner(mpcPeople->GetOwning()->GetOfArea(uiArea), MakeOwner(OW_Person, uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// The way to work takes longer than it's reckoned to, with the stairs, the lifts, the crossings and whoever's in the way, and
// they've been there often enough to know.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::GetWayToPost(uint16 uiWho)
{
	uint16	uiTravel;
	uint16	uiDriver;

	uiTravel = CPersonWork::GetWayToPost(uiWho);
	uiTravel = (uint16)Lesser(uiTravel + uiTravel / WAY_LONGER_ONE_IN + WAY_SPARE, WAY_ALLOWED_MOST);
	if (mpcPeople->GetPools()->NumWith(uiWho) > 0)
	{
		return (uint16)(uiTravel + WAY_FOR_OTHERS);
	}
	uiDriver = mpcPeople->GetPools()->GetDriverOf(uiWho);
	return ((uiDriver != BEHAVIOUR_NONE) && mpcPeople->GetPools()->IsExpected(uiWho)) ? (uint16)Lesser(uiTravel, GetWayToPost(uiDriver) - WAY_FOR_OTHERS) : uiTravel;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody takes anyone on who hasn't the money for it: the city has fewer police when it's poor.  When it's founded nobody's money is
// known yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::MayTake(uint16 uiWho, uint16 uiPost)
{
	uint16	uiArea;
	SOwner	sOwner;

	uiArea = Get(uiPost)->uiWorkplace;
	if ((mpcPeople->GetMoney()->NumPlaces() != 0) && (uiArea != POST_NO_WORKPLACE) && (mpcPeople->GetMoney()->GetPlace(uiArea) != NULL))
	{
		sOwner = mpcPeople->GetOwning()->GetOfArea(uiArea);
		if (mpcPeople->GetBusinesses()->IsShut(uiArea) || ((sOwner.uiKind == OW_City) && (mpcPeople->GetMoney()->GetCity()->iMoney < mpcPeople->GetMoney()->GetCity()->iLastCosts)) || ((sOwner.uiKind == OW_Corporation) && (mpcPeople->GetMoney()->GetCorporation(sOwner.uiWhich)->iMoney < 0)) || (mpcPeople->GetMoney()->GetPlace(uiArea)->iTill < 0))
		{
			return false;
		}
	}
	if ((mpcPeople->GetWeapons()->Get(uiWho) != WE_None) && IsUnarmed(Get(uiPost)->uiDress))
	{
		return false;
	}
	return CPersonWork::MayTake(uiWho, uiPost);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest counter where work's to be had, if it's open when they'd be there.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityWork::FindOffice(uint16 uiWho)
{
	SRoomSpot*	psSpot;
	uint32		uiBest;
	uint16		uiFar;
	uint16		uiNearest;
	size		ui;

	if ((mpcPeople->GetDay() % DAYS_IN_WEEK >= 5) || (mpcPeople->GetMinuteOfDay() >= WORK_OFFICE_SHUTS))
	{
		return ITEM_NONE;
	}
	uiBest = ITEM_NONE;
	uiNearest = WORK_OFFICE_FAR + 1;
	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumOffices(); ui++)
	{
		psSpot = mpcPeople->GetSpot(mpcPeople->GetParts()->pcHomes->GetOffice(ui));
		uiFar = mpcPeople->GetDistance(uiWho, mpcPeople->GetPlace(uiWho), psSpot->sPlace);
		if (uiFar < uiNearest)
		{
			uiNearest = uiFar;
			uiBest = psSpot->uiOffer;
		}
	}
	return ((mpcPeople->GetMinuteOfDay() + uiNearest >= WORK_OFFICE_OPENS) && (mpcPeople->GetMinuteOfDay() + uiNearest < WORK_OFFICE_SHUTS)) ? uiBest : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::IsOfficeNear(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumOffices(); ui++)
	{
		if (mpcPeople->GetDistance(uiWho, mpcPeople->GetCreature(uiWho)->sHome, mpcPeople->GetParts()->pcHomes->GetSpot(mpcPeople->GetParts()->pcHomes->GetOffice(ui))->sPlace) <= WORK_OFFICE_FAR)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They've to get home from it too, before the last bus or train.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::GetWayToWork(uint16 uiWho, uint16 uiPost)
{
	uint16	uiWay;

	mpcPeople->GetWayTimes()->SetRideMost(&Get(uiPost)->sHours);
	uiWay = CPersonWork::GetWayToWork(uiWho, uiPost);
	mpcPeople->GetWayTimes()->EndRideMost();
	return uiWay;
}


//////////////////////////////////////////////////////////////////////////
//
// By how far each really is from their home, on foot.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::Find(uint16 uiWho)
{
	uint16	uiPost;

	mpcPeople->GetWayTimes()->SetFromHome(uiWho);
	uiPost = CPersonWork::Find(uiWho);
	mpcPeople->GetWayTimes()->EndFromHome();
	return uiPost;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose work somebody does, or NULL if they've none.
//
//////////////////////////////////////////////////////////////////////////
SPost* CCityWork::GetOf(uint16 uiWho)
{
	uint16	uiPost;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	return (uiPost != BEHAVIOUR_NONE) ? Get(uiPost) : NULL;
}
uint32 CCityWork::GetSpotOf(uint16 uiPost) { return *mauiPostSpots.Get(uiPost); }


//////////////////////////////////////////////////////////////////////////
//
// Neither the law nor a hospital takes on anybody who has a weapon of their own.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::IsUnarmed(uint8 uiDress) { return (uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic) || IsDressOfLaw(uiDress); }


//////////////////////////////////////////////////////////////////////////
//
// A post, and the spot where it's worked at.  HOME_SPOTS_NONE for none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::AddAt(SPlace sPlace, const STimetableEntry* psHours, uint16 uiWage, uint8 uiDress, uint8 uiRank, uint32 uiSpot)
{
	uint16	uiPost;

	uiPost = Add(sPlace, psHours, uiWage, uiDress, uiRank);
	mauiPostSpots.Add(&uiSpot);
	return uiPost;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are driven to work go when whoever drives them does.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::GetSpare(uint16 uiWho)
{
	uint16	uiDriver;

	uiDriver = mpcPeople->GetPools()->GetDriverOf(uiWho);
	return CPersonWork::GetSpare(((uiDriver != BEHAVIOUR_NONE) && mpcPeople->GetPools()->IsExpected(uiWho)) ? uiDriver : uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// They get up sooner for what they have to do first.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::GetToBeReady(uint16 uiWho) { return (uint16)(CPersonWork::GetToBeReady(uiWho) + mpcPeople->GetMeals()->GetMinutesFirst(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// What they take to work with them.  Whoever has no kitchen bought it from a machine on the way.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::GetLunchPrice(uint16 uiWho)
{
	uint16	uiHome;

	uiHome = mpcPeople->GetCreature(uiWho)->uiHome;
	if ((uiHome == BEHAVIOUR_NONE) || (mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiHome, PTA_EatAtHome) == HOME_SPOTS_NONE))
	{
		return PRICE_OF_MACHINE;
	}
	return CPersonWork::GetLunchPrice(uiWho);
}


