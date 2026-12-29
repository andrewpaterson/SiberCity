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
#define MUG_PRONE		6		//Game cells that being that much readier for it makes up for.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindCrime(SCrime* psDest)
{
	switch (psDest->uiKind)
	{
	case CRM_Mugging:
		return FindMugging(psDest);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody with a child or a baby is either.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayBeRobbed(uint16 uiWho) { return CPersonWorld::MayBeRobbed(uiWho) && !HasChildAlong(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// How many others are out as near to them as that.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::CountAbout(uint16 uiWho, int32 iFar)
{
	SInt32Vec2	sCell;
	uint16		uiOther;
	size		ui;
	int32		iAbout;

	sCell = GetWalkCell(mcWalkers.Get(uiWho)->sPlace);
	iAbout = 0;
	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiOther = mcWalkers.GetWalking(ui);
		iAbout += ((uiOther != uiWho) && IsInStreet(uiOther) && (GetCellsApart(sCell, GetWalkCell(mcWalkers.Get(uiOther)->sPlace)) <= iFar)) ? 1 : 0;
	}
	return iAbout;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's by themselves in a street that doesn't feel safe, and one of those near who'd rob them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindMugging(SCrime* psDest)
{
	uint16	uiWho;
	uint16	uiBy;
	size	ui;
	int32	iScore;
	int32	iBest;

	iBest = INT32_MIN;
	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiWho = mcWalkers.GetWalking(ui);
		if (!IsInStreet(uiWho) || !mcWalkers.IsOnFoot(mcWalkers.Get(uiWho)) || !MayBeRobbed(uiWho))
		{
			continue;
		}
		iScore = (int32)(HashMix32(GetMinuteOfAll() * 65599u + uiWho) % MUG_CHANCE) - mcLayers.GetSafety(GetWalkCell(mcWalkers.Get(uiWho)->sPlace), IsDark());
		if ((iScore <= iBest) || (CountAbout(uiWho, MUG_ALONE_FAR) > MUG_ABOUT_MOST))
		{
			continue;
		}
		uiBy = FindMugger(uiWho);
		if (uiBy != BEHAVIOUR_NONE)
		{
			iBest = iScore;
			psDest->uiWho = uiBy;
			psDest->uiAgainst = uiWho;
		}
	}
	return iBest != INT32_MIN;
}


//////////////////////////////////////////////////////////////////////////
//
// The likeliest of those who aren't far, live elsewhere and don't like them.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindMugger(uint16 uiWho)
{
	SInt32Vec2	sCell;
	uint16		uiBy;
	uint16		uiBest;
	int32		iFar;
	int32		iScore;
	int32		iBest;

	sCell = GetWalkCell(mcWalkers.Get(uiWho)->sPlace);
	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MIN;
	for (uiBy = 0; uiBy < NumWhos(); uiBy++)
	{
		if ((uiBy == uiWho) || (GetPerson(uiBy)->uiHousehold == GetPerson(uiWho)->uiHousehold))
		{
			continue;
		}
		iFar = GetCellsApart(sCell, mcWalkers.IsWalking(uiBy) ? GetWalkCell(mcWalkers.Get(uiBy)->sPlace) : GetPlaceCell(GetPlace(uiBy)));
		if ((iFar > MUG_COMES) || (GetProneness(uiBy) == 0) || (mpTies->GetFeeling(uiBy, uiWho) >= TIE_LIKED) || IsOutOfReach(uiBy) || IsShutIn(uiBy))
		{
			continue;
		}
		iScore = (int32)GetProneness(uiBy) * MUG_PRONE - iFar;
		if (iScore > iBest)
		{
			iBest = iScore;
			uiBest = uiBy;
		}
	}
	return uiBest;
}
