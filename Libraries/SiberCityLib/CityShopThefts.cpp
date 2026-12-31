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
// Which shop something's taken from without being paid for, by whom, and who minds it.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "ShopTables.h"
#include "WorkTables.h"


#define THIEF_COMES			30		//Game cells that somebody comes from to steal from a shop.
#define THIEF_PRONE			4		//Game cells that being that much readier for it makes up for.
#define THIEF_GOES_OUT		12		//Minutes that somebody who's at home takes to be out in the street.
#define THIEF_WALKS_MOST	45		//Minutes that they'd walk for it.


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's there who minds it, there's something to take and nobody's at it already.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::IsShopToSteal(uint16 uiShop, SPlace* psDest)
{
	SHomeArea*	psArea;
	uint32		uiSpot;

	psArea = mpcPeople->GetArea(uiShop);
	if ((psArea->uiArea != HA_Shop) || mpcPeople->GetParts()->pcHomes->IsStall(uiShop))
	{
		return false;
	}
	if ((mpcPeople->GetShelf(uiShop) != ITEM_NONE) && mpcPeople->IsOpen(uiShop, SV_Goods))
	{
		uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiShop, PTA_BuyThing);
	}
	else if ((mpcPeople->GetShelf(uiShop) == ITEM_NONE) && mpcPeople->IsOpen(uiShop, SV_Food))
	{
		uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiShop, PAT_Goods);
	}
	else
	{
		return false;
	}
	if (uiSpot == HOME_SPOTS_NONE)
	{
		return false;
	}
	if (IsAt(CRM_ShopTheft, uiShop))
	{
		return false;
	}
	*psDest = mpcPeople->GetSpot(uiSpot)->sPlace;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Any shop that's open, by chance, that somebody who'd steal from it isn't far from.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::FindShopTheft(SCrime* psDest)
{
	CArrayTemplate<uint16>	auiProne;
	SPlace					sPlace;
	uint32					uiScore;
	uint32					uiBest;
	uint16					uiShop;
	uint16					uiBy;
	SCrime					sShop;
	bool					bGuard;

	auiProne.Init();
	FindProne(&auiProne);
	uiBest = 0;
	for (uiShop = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); uiShop < mpcPeople->GetParts()->pcHomes->NumAreas(); uiShop++)
	{
		uiScore = (HashMix32(mpcPeople->GetMinuteOfAll() * 65599u + uiShop) >> 1) + 1;
		if ((uiScore <= uiBest) || !IsShopToSteal(uiShop, &sPlace))
		{
			continue;
		}
		uiBy = FindShopThief(sPlace, &auiProne);
		sShop.Init(CRM_ShopTheft);
		sShop.uiWhat = uiShop;
		if ((uiBy != BEHAVIOUR_NONE) && (mpcPeople->FindKeeper(&sShop, &bGuard) != BEHAVIOUR_NONE))	//They may have gone out since it was open.
		{
			uiBest = uiScore;
			psDest->uiWho = uiBy;
			psDest->uiWhat = uiShop;
			psDest->sPlace = sPlace;
		}
	}
	auiProne.Kill();
	return uiBest != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A pawn shop buys what was stolen unless it's an honest person's, who'd ask, or a corporation's.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::IsFence(uint16 uiShop)
{
	SOwner	sOwner;

	sOwner = mpcPeople->GetOwnerOfArea(uiShop);
	return (sOwner.uiKind == OW_Person) && (GetScaleSide(mpcPeople->GetPerson(sOwner.uiWhich)->uiScales, PSC_Honest) != SS_First);
}


//////////////////////////////////////////////////////////////////////////
//
// The likeliest of those who aren't too far from there.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCrimes::FindShopThief(SPlace sShop, CArrayTemplate<uint16>* pauiProne)
{
	uint16	uiBy;
	uint16	uiBest;
	size	ui;
	int32	iFar;
	int32	iScore;
	int32	iBest;

	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MIN;
	for (ui = 0; ui < pauiProne->NumElements(); ui++)
	{
		uiBy = *pauiProne->Get(ui);
		iFar = GetCellsApart(GetPlaceCell(sShop), mpcPeople->GetWalkers()->IsWalking(uiBy) ? GetWalkCell(mpcPeople->GetWalkers()->Get(uiBy)->sPlace) : GetPlaceCell(mpcPeople->GetPlace(uiBy)));
		iScore = (int32)GetProneness(uiBy) * THIEF_PRONE - iFar - (mpcPeople->IsHome(uiBy) ? THIEF_GOES_OUT : 0);
		if ((iFar <= THIEF_COMES) && (iScore > iBest) && (mpcPeople->GetDistance(uiBy, mpcPeople->GetPlace(uiBy), sShop) <= THIEF_WALKS_MOST))
		{
			iBest = iScore;
			uiBest = uiBy;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// A guard if there's one there, or else whoever serves, though they may be eating.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindKeeper(SCrime* psCrime, bool* pbGuard)
{
	const SWorkKind*	psKind;
	SPost*				psPost;
	uint16				uiPost;
	uint16				uiFound;

	uiFound = BEHAVIOUR_NONE;
	*pbGuard = false;
	for (uiPost = 0; uiPost < GetWork()->Num(); uiPost++)
	{
		psPost = GetWork()->Get(uiPost);
		if ((psPost->uiWorkplace != psCrime->uiWhat) || (psPost->uiWho == BEHAVIOUR_NONE) || !GetWork()->IsDue(psPost->uiWho, 0) || !IsAtShop(psPost->uiWho, psCrime->uiWhat))
		{
			continue;
		}
		psKind = GetWorkOf(uiPost);
		if ((psKind != NULL) && ((psKind->uiOpens != SV_None) || (psKind->uiTask == PTA_Rounds)))
		{
			*pbGuard = psKind->uiOpens == SV_None;
			uiFound = psPost->uiWho;
			if (*pbGuard)
			{
				return uiFound;
			}
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindShelfOf(uint16 uiShop) { return GetShelf(uiShop); }
