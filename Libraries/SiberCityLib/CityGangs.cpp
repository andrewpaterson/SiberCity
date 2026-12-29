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
// The city's gangs: how many there are, where they're from, who could be in one and what they're called.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityFounding.h"
#include "TableRows.h"


#define GANGS_PEOPLE_LEAST	500		//There are none in a city with fewer.
#define GANG_LEAST			15
#define GANG_MOST			30
#define GANG_PEOPLE_TO_ONE	50		//No gang's more than this part of everybody.
#define FAMILIES_BIG		2		//In a city with two slums.  There's one in others.
#define GANGS_OF_BIG		2		//Each family's gangs there.
#define GANGS_FREE_BIG		4


static const char* const	gaszGangNames[] =
{
	"Copper Dogs",
	"Neon Saints",
	"Drain Rats",
	"Blue Knives",
	"Chrome Lions",
	"Last Train",
	"Iron Moths",
	"Night Shift",
	"Rust Crows",
	"Glass Vipers",
	"Red Lanterns",
	"Static Kings",
	"Tin Wolves",
	"Black Kites",
	"Ninth Street",
	"Canal Boys",
};


//////////////////////////////////////////////////////////////////////////
//
// Which slum somebody lives in, by its block, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetSlumOf(uint16 uiWho)
{
	CCityLayout*	pcLayout;
	SLayoutLot*		psLot;
	uint16			uiHome;

	uiHome = GetHomeArea(uiWho)->uiHome;
	if (!HasHome(uiWho) || (uiHome == CITY_NONE))
	{
		return CITY_NONE;
	}
	pcLayout = &msParts.pcCity->mcLayout;
	psLot = pcLayout->GetLots()->Get(msParts.pcCity->mcRooms.GetHome(uiHome)->uiLot);
	return (pcLayout->GetDistrictOf(psLot) == CD_Slum) ? (uint16)psLot->uiBlock : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A free gang's are all from its own slum, and one that's owned has people who live in good flats.  Nobody with a child at home is in either,
// and nobody who has a business.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayJoinGang(uint16 uiWho, uint8 uiGang)
{
	SGang*	psGang;
	uint16	uiOther;
	uint8	uiKind;

	if (!CPersonWorld::MayJoinGang(uiWho, uiGang) || !HasHome(uiWho))
	{
		return false;
	}
	psGang = GetGang(uiGang);
	uiKind = GetHomeArea(uiWho)->uiKind;
	if ((psGang->uiKind == GK_Free) ? (GetSlumOf(uiWho) != psGang->uiFrom) : ((uiKind != HK_Studio) && (uiKind != HK_SharedFlat) && (uiKind != HK_FamilyFlat) && (uiKind != HK_House) && (uiKind != HK_OpenPlan)))
	{
		return false;
	}
	for (uiOther = GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		if (GetCreature(uiOther)->uiAge < CAG_Grown)
		{
			return false;
		}
	}
	return (mcOwners.FindCorporationOf(uiWho) == CORPORATION_NONE) && !OwnsPlace(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a shop, a stall or anything else that isn't a corporation's is theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::OwnsPlace(uint16 uiWho)
{
	CArrayTemplate<SOwner>	asOwners;
	size					ui;
	bool					bOwns;

	bOwns = false;
	asOwners.Init();
	mcOwners.AddAll(&asOwners);
	for (ui = 0; ui < asOwners.NumElements(); ui++)
	{
		bOwns = bOwns || ((asOwners.Get(ui)->uiKind == OW_Person) && (asOwners.Get(ui)->uiWhich == uiWho));
	}
	asOwners.Kill();
	return bOwns;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AppendGangName(CChars* pszDest, uint8 uiGang)
{
	pszDest->Append(gaszGangNames[(muiSeed + uiGang) % NUM_ROWS(gaszGangNames)]);
}


//////////////////////////////////////////////////////////////////////////
//
// Before anybody has work, so that nobody has to give any up.  With two slums there are as many as a big city has.  Those that are owned know
// which family they're of, and the free ones which slum.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddGangs(void)
{
	CArrayTemplate<uint16>	auiSlums;
	uint16					ui;
	int32					iOwned;
	int32					iFree;
	int32					i;

	auiSlums.Init();
	for (ui = 0; ui < msParts.pcCity->mcLayout.GetBlocks()->NumElements(); ui++)
	{
		if (msParts.pcCity->mcLayout.GetBlocks()->Get(ui)->eDistrict == CD_Slum)
		{
			auiSlums.Add(&ui);
		}
	}
	if ((mpcPeople->NumWhos() >= GANGS_PEOPLE_LEAST) && (auiSlums.NumElements() != 0))
	{
		iOwned = (auiSlums.NumElements() > 1) ? FAMILIES_BIG * GANGS_OF_BIG : 1;
		iFree = (auiSlums.NumElements() > 1) ? GANGS_FREE_BIG : 1;
		for (i = 0; i < iOwned; i++)
		{
			AddGang(GK_Owned, (uint16)(i / GANGS_OF_BIG));
		}
		for (i = 0; i < iFree; i++)
		{
			AddGang(GK_Free, *auiSlums.Get((size)i % auiSlums.NumElements()));
		}
	}
	auiSlums.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With as many in it as it'd have, if there are.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddGang(uint8 uiKind, uint16 uiFrom)
{
	uint16	uiWho;
	uint8	uiGang;
	int32	iMost;

	iMost = GANG_LEAST + (int32)(HashMix32(mpcPeople->muiSeed * 211 + (uint32)mpcPeople->NumGangs()) % (GANG_MOST + 1 - GANG_LEAST));
	iMost = Lesser(iMost, Greater(mpcPeople->NumWhos() / GANG_PEOPLE_TO_ONE, GANG_LEAST));
	uiGang = mpcPeople->AddGang(uiKind, (uint8)mpcPeople->NumGangs(), (uint8)iMost, uiFrom);
	if (uiGang == GANG_NONE)
	{
		return;
	}
	for (; iMost > 0; iMost--)
	{
		uiWho = mpcPeople->FindRecruit(uiGang);
		if (uiWho == BEHAVIOUR_NONE)
		{
			break;
		}
		mpcPeople->JoinGang(uiWho, uiGang);
	}
	mpcPeople->ChooseLeader(uiGang);
}
