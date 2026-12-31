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
// The families that a city begins with, for its gangs that aren't free.
//
//////////////////////////////////////////////////////////////////////////
#include "CityBehaviour.h"
#include "CityFamilies.h"
#include "CityFounding.h"
#include "CityPlaces.h"
#include "ShopTables.h"
#include "WorkTables.h"


#define FAMILY_PEOPLE	5	//With the boss: some lieutenants and a bookkeeper.


//////////////////////////////////////////////////////////////////////////
//
// One for each that has a gang.  Once there are corporations, and before any of them has a book.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddFamilies(void)
{
	SFamily		sFamily;
	SFamily*	psFamily;
	SGang*		psGang;
	uint16		uiBoss;
	uint16		uiRecruit;
	uint16		uiFamilies;
	uint8		uiGang;
	int32		i;

	uiFamilies = 0;
	for (uiGang = 0; uiGang < mpcPeople->GetGangs()->Num(); uiGang++)
	{
		psGang = mpcPeople->GetGangs()->Get(uiGang);
		uiFamilies = ((psGang->uiKind == GK_Owned) && (psGang->uiFrom >= uiFamilies)) ? (uint16)(psGang->uiFrom + 1) : uiFamilies;
	}
	for (; uiFamilies > 0; uiFamilies--)
	{
		memset(&sFamily, 0xff, sizeof(SFamily));
		if (!FindFront(&sFamily, &uiBoss))
		{
			break;
		}
		sFamily.uiNamed = mpcPeople->GetNamed(uiBoss);
		sFamily.uiWorkshop = FindWorkshop();
		sFamily.uiGang = mpcPeople->GetGangs()->Add(GK_Family, GANG_NONE, FAMILY_PEOPLE, (uint16)mpcPeople->GetFamilies()->NumFamilies());
		psFamily = mpcPeople->GetFamilies()->AddFamily(&sFamily);
		mpcPeople->GetGangs()->PutIn(uiBoss, sFamily.uiGang);
		mpcPeople->GetGangs()->Get(sFamily.uiGang)->uiLeader = uiBoss;
		for (i = 1; i < FAMILY_PEOPLE; i++)
		{
			uiRecruit = mpcPeople->GetGangs()->FindRecruit(sFamily.uiGang);
			if (uiRecruit != BEHAVIOUR_NONE)
			{
				mpcPeople->GetGangs()->Join(uiRecruit, sFamily.uiGang);
			}
		}
		mpcPeople->GetGangs()->Get(sFamily.uiGang)->iMoney = mpcPeople->GetFamilies()->GetGangCost(sFamily.uiGang) * FUNDS_MOST;
		mpcPeople->GetFamilies()->PayHelpers(psFamily);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A club or a bathhouse, and whoever has a corporation, isn't a boss yet and lives the nearest to it, whose it is from now on.  Not whoever has
// the greatest one, unless that's all there is.  False if there's no more of either.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::FindFront(SFamily* psFamily, uint16* puiBoss)
{
	SHomeArea*	psArea;
	uint16		uiArea;
	uint16		uiCorporation;
	uint16		uiOwner;
	size		uiNum;
	int32		iFar;
	int32		iBest;

	*puiBoss = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	uiNum = mpcPeople->GetOwners()->NumCorporations();
	for (uiCorporation = (uint16)((uiNum > 1) ? 1 : 0); uiCorporation < uiNum; uiCorporation++)
	{
		uiOwner = mpcPeople->GetOwners()->GetCorporation(uiCorporation)->uiOwner;
		if ((mpcPeople->GetGangs()->GetOf(uiOwner) != GANG_NONE) || (mpcPeople->GetCreature(uiOwner)->uiAge != CAG_Grown) || !mpcPeople->HasHome(uiOwner))
		{
			continue;
		}
		for (uiArea = 0; uiArea < msParts.pcHomes->NumAreas(); uiArea++)
		{
			psArea = msParts.pcHomes->GetArea(uiArea);
			if ((psArea->uiArea != HA_Shop) || ((psArea->uiServices & (((uint32)1 << SV_Club) | ((uint32)1 << SV_Baths))) == 0) || mpcPeople->GetFamilies()->IsFront(uiArea))
			{
				continue;
			}
			iFar = GetCellsApart(mpcPeople->GetHomeCell(uiOwner), msParts.pcHomes->GetShopDoor(uiArea));
			if (iFar < iBest)
			{
				iBest = iFar;
				psFamily->uiFront = uiArea;
				*puiBoss = uiOwner;
			}
		}
	}
	if (*puiBoss == BEHAVIOUR_NONE)
	{
		return false;
	}
	mpcPeople->GetOwners()->SetOfArea(psFamily->uiFront, MakeOwner(OW_Corporation, mpcPeople->GetOwners()->FindCorporationOf(*puiBoss)));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere that isn't another family's: with a mechanic if there is one, or else a workshop, or a depot.  BEHAVIOUR_NONE without any.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFounding::FindWorkshop(void)
{
	const SWorkKind*	psKind;
	uint16				uiPost;
	uint16				uiArea;
	uint16				uiFound;
	size				ui;
	int32				iGood;
	int32				iBest;

	uiFound = BEHAVIOUR_NONE;
	iBest = 0;
	for (uiPost = 0; uiPost < mpcPeople->GetWork()->Num(); uiPost++)
	{
		psKind = mpcPeople->GetWorkOf(uiPost);
		uiArea = mpcPeople->GetWork()->Get(uiPost)->uiWorkplace;
		if ((psKind == NULL) || (uiArea == BEHAVIOUR_NONE))
		{
			continue;
		}
		iGood = (psKind->uiRoom == RK_Garage) ? 3 : ((psKind->uiRoom == RK_Workshop) ? 2 : ((msParts.pcHomes->GetArea(uiArea)->uiKind == HK_Depot) ? 1 : 0));
		for (ui = 0; ui < mpcPeople->GetFamilies()->NumFamilies(); ui++)
		{
			iGood = (mpcPeople->GetFamilies()->GetFamily(ui)->uiWorkshop == uiArea) ? 0 : iGood;
		}
		if (iGood > iBest)
		{
			iBest = iGood;
			uiFound = uiArea;
		}
	}
	return uiFound;
}

