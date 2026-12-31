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
// Who could be robbed and who'd do it, for what CPersonWorld draws of each day's crimes.
//
//////////////////////////////////////////////////////////////////////////
#include "CityBehaviour.h"


#define MUG_COMES		14		//Game cells that a robber comes from.
#define MUG_ALONE_FAR	5		//Nobody's robbed with more than
#define MUG_ABOUT_MOST	2		//so many others as near as this.
#define MUG_CHANCE		96		//How much of who it is is chance, where 255 is how safe a street can be.
#define MUG_PRONE		3		//Game cells that being that much readier for it makes up for.
#define MUG_GOES_OUT	12		//Minutes that somebody who's at home takes to be out in the street.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityCrimes::Init(CPersonWorld* pcWorld)
{
	CPersonCrimes::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::Find(SCrime* psDest)
{
	switch (psDest->uiKind)
	{
	case CRM_Mugging:
		return FindMugging(psDest);
	case CRM_PickPocket:
		return FindPickPocket(psDest);
	case CRM_ShopTheft:
		return FindShopTheft(psDest);
	case CRM_Burglary:
		return mpcPeople->GetBurglaries()->Find(psDest);
	case CRM_CarTheft:
		return mpcPeople->GetStolenCars()->FindCarTheft(psDest);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody with a child or a baby is either.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::MayBeRobbed(uint16 uiWho) { return CPersonCrimes::MayBeRobbed(uiWho) && !mpcPeople->GetChildren()->HasAlong(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// How many others are out as near to them as that.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityCrimes::CountAbout(uint16 uiWho, int32 iFar)
{
	SInt32Vec2	sCell;
	uint16		uiOther;
	size		ui;
	int32		iAbout;

	sCell = GetWalkCell(mpcPeople->GetWalkers()->Get(uiWho)->sPlace);
	iAbout = 0;
	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiOther = mpcPeople->GetWalkers()->GetWalking(ui);
		iAbout += ((uiOther != uiWho) && mpcPeople->IsInStreet(uiOther) && (GetCellsApart(sCell, GetWalkCell(mpcPeople->GetWalkers()->Get(uiOther)->sPlace)) <= iFar)) ? 1 : 0;
	}
	return iAbout;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's by themselves in a street that doesn't feel safe, and one of those near who'd rob them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::FindMugging(SCrime* psDest)
{
	CArrayTemplate<uint16>	auiProne;
	uint16					uiWho;
	uint16					uiBy;
	size					ui;
	int32					iScore;
	int32					iBest;

	auiProne.Init();
	FindProne(&auiProne);
	iBest = INT32_MIN;
	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiWho = mpcPeople->GetWalkers()->GetWalking(ui);
		if (!mpcPeople->IsInStreet(uiWho) || !mpcPeople->GetWalkers()->IsOnFoot(mpcPeople->GetWalkers()->Get(uiWho)) || !MayBeRobbed(uiWho) || IsAimedAt(uiWho))
		{
			continue;
		}
		iScore = (int32)(HashMix32(mpcPeople->GetMinuteOfAll() * 65599u + uiWho) % MUG_CHANCE) - mpcPeople->GetLayers()->GetSafety(GetWalkCell(mpcPeople->GetWalkers()->Get(uiWho)->sPlace), mpcPeople->IsDark());
		if ((iScore <= iBest) || (CountAbout(uiWho, MUG_ALONE_FAR) > MUG_ABOUT_MOST))
		{
			continue;
		}
		uiBy = FindMugger(uiWho, (int16)(mpcPeople->GetSteps()->Get(uiWho)->uiEnds - mpcPeople->GetNow()), &auiProne);
		if (uiBy != BEHAVIOUR_NONE)
		{
			iBest = iScore;
			psDest->uiWho = uiBy;
			psDest->uiAgainst = uiWho;
		}
	}
	auiProne.Kill();
	return iBest != INT32_MIN;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody who'd do something of the kind now.  No visitor does, here or gone home.
//
//////////////////////////////////////////////////////////////////////////
void CCityCrimes::FindProne(CArrayTemplate<uint16>* pauiDest)
{
	uint16	uiWho;

	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if ((GetProneness(uiWho) != 0) && (mpcPeople->GetVisitors()->Find(uiWho) == NULL) && !mpcPeople->IsOutOfReach(uiWho) && !mpcPeople->IsShutIn(uiWho))
		{
			pauiDest->Add(&uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The likeliest of those who can be there in fewer minutes than iLeft, live elsewhere and don't like them.  It's mostly somebody who's out
// already.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCrimes::FindMugger(uint16 uiWho, int32 iLeft, CArrayTemplate<uint16>* pauiProne)
{
	SInt32Vec2	sCell;
	uint16		uiBy;
	uint16		uiBest;
	size		ui;
	int32		iFar;
	int32		iMinutes;
	int32		iScore;
	int32		iBest;

	sCell = mpcPeople->GetWhereabouts(uiWho);
	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MIN;
	for (ui = 0; ui < pauiProne->NumElements(); ui++)
	{
		uiBy = *pauiProne->Get(ui);
		if (!WouldRob(uiBy, uiWho))
		{
			continue;
		}
		iFar = GetCellsApart(sCell, mpcPeople->GetWhereabouts(uiBy));
		iMinutes = (iFar * WALK_CELL_TICKS + TICKS_IN_MINUTE - 1) / TICKS_IN_MINUTE + (mpcPeople->IsHome(uiBy) ? MUG_GOES_OUT : 0);
		if ((iFar > MUG_COMES) || (iMinutes >= iLeft))
		{
			continue;
		}
		iScore = (int32)GetProneness(uiBy) * MUG_PRONE - iMinutes;
		if ((iScore > iBest) && ((int32)mpcPeople->GetDistanceTo(uiBy, uiWho) < iLeft))		//By the streets it may be a long way round.
		{
			iBest = iScore;
			uiBest = uiBy;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's at one of that kind there already, or on their way to it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::IsAt(uint8 uiKind, uint16 uiWhat)
{
	size	ui;

	for (ui = 0; ui < Num(); ui++)
	{
		if ((Get(ui)->uiKind == uiKind) && (Get(ui)->uiWhat == uiWhat))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Gangs that aren't free are paid for out of their family's front, and pay for what they ask of shops.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::AskProtection(SCrime* psCrime) { return mpcPeople->GetProtection()->AskProtection(psCrime); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityCrimes::StartCar(SCrime* psCrime) { return mpcPeople->GetStolenCars()->StartCar(psCrime); }


