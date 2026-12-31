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
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "FoundingGangs.h"
#include "GangNames.h"
#include "CityFamilies.h"
#include "CityPlaces.h"
#include "ShopTables.h"
#include "WorkTables.h"


#define GANGS_PEOPLE_LEAST	500		//There are none in a city with fewer.
#define GANG_PEOPLE_TO_ONE	50		//No gang's more than this part of everybody.
#define FAMILIES_BIG		2		//In a city with two slums.  There's one in others.
#define GANGS_OF_BIG		2		//Each family's gangs there.
#define MONEY_OWNED			450		//For each in one, to begin with.
#define MONEY_FREE			60
#define STREETS_OWNED_BIG	60		//Squares of the map that one of a family's gangs has there,
#define STREETS_OWNED		36		//and elsewhere.
#define STREETS_APART		9		//Squares between the middles of two of those, at least.
#define STREETS_SHOPS_NEAR	2		//Squares around one that its shops are counted in.
#define STREETS_BESIDE		4		//Game cells around a slum that its gangs have too.
#define GRUDGE_FAR			6		//Squares between two gangs' streets for them to know each other from the start,
#define GRUDGE_MOST			45		//and how much there may be between them then.
#define FAMILY_PEOPLE	5	//With the boss: some lieutenants and a bookkeeper.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFoundingGangs::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Before anybody has work, so that nobody has to give any up.  With two slums there are as many as a big city has.  Those that are owned know
// which family they're of, and the free ones which slum.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingGangs::AddGangs(void)
{
	CArrayTemplate<uint16>	auiSlums;
	uint16					ui;
	int32					iOwned;
	int32					iFree;
	int32					i;

	auiSlums.Init();
	for (ui = 0; ui < mpcPeople->GetParts()->pcCity->GetLayout()->GetBlocks()->NumElements(); ui++)
	{
		if (mpcPeople->GetParts()->pcCity->GetLayout()->GetBlocks()->Get(ui)->eDistrict == CD_Slum)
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
void CFoundingGangs::AddGang(uint8 uiKind, uint16 uiFrom)
{
	int32	iMost;

	iMost = GANG_LEAST + (int32)(HashMix32(mpcPeople->GetSeed() * 211 + (uint32)mpcPeople->GetGangs()->Num()) % (GANG_MOST + 1 - GANG_LEAST));
	iMost = Lesser(iMost, Greater(mpcPeople->NumWhos() / GANG_PEOPLE_TO_ONE, GANG_LEAST));
	mpcPeople->GetGangs()->Add(uiKind, (uint8)((mpcPeople->GetSeed() + mpcPeople->GetGangs()->Num()) % GANG_NAMES), (uint8)iMost, uiFrom);
}


//////////////////////////////////////////////////////////////////////////
//
// They live near its streets, which it has already.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingGangs::FillGangs(void)
{
	SGang*	psGang;
	uint16	uiWho;
	uint8	uiGang;
	int32	i;

	for (uiGang = 0; uiGang < mpcPeople->GetGangs()->Num(); uiGang++)
	{
		psGang = mpcPeople->GetGangs()->Get(uiGang);
		uiWho = mpcPeople->GetGangs()->FindRecruit(uiGang);
		for (i = 0; (i < psGang->uiMost) && (uiWho != BEHAVIOUR_NONE); i++)
		{
			mpcPeople->GetGangs()->Join(uiWho, uiGang);
			psGang->iMoney += (psGang->uiKind == GK_Owned) ? MONEY_OWNED : MONEY_FREE;
			uiWho = mpcPeople->GetGangs()->FindRecruit(uiGang);
		}
		mpcPeople->GetGangs()->ChooseLeader(uiGang);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each has some that lie together: the free ones their part of their slum and what's beside it, and the others where there are the most
// shops, not too near each other.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingGangs::AddStreets(void)
{
	CArrayTemplate<SInt32Vec2>	asMiddles;
	SInt32Vec2					sMiddle;
	uint8						uiGang;

	asMiddles.Init();
	for (uiGang = 0; uiGang < mpcPeople->GetGangs()->Num(); uiGang++)
	{
		if (mpcPeople->GetGangs()->Get(uiGang)->uiKind == GK_Free)
		{
			AddSlumStreets(uiGang);
		}
	}
	for (uiGang = 0; uiGang < mpcPeople->GetGangs()->Num(); uiGang++)
	{
		if ((mpcPeople->GetGangs()->Get(uiGang)->uiKind == GK_Owned) && FindShopStreets(&asMiddles, &sMiddle))
		{
			asMiddles.Add(&sMiddle);
			AddStreetsAround(uiGang, sMiddle, (mpcPeople->GetGangs()->Num() > 2) ? STREETS_OWNED_BIG : STREETS_OWNED);
		}
	}
	asMiddles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those from one slum share it out along its longer side.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingGangs::AddSlumStreets(uint8 uiGang)
{
	CInt32Rect*	pcRect;
	SInt32Vec2	sCell;
	SGang*		psGang;
	uint8		uiOther;
	int32		iShare;
	int32		iShares;
	int32		iAlong;
	int32		iLength;

	psGang = mpcPeople->GetGangs()->Get(uiGang);
	pcRect = &mpcPeople->GetParts()->pcCity->GetLayout()->GetBlocks()->Get(psGang->uiFrom)->cRect;
	iShare = 0;
	iShares = 0;
	for (uiOther = 0; uiOther < mpcPeople->GetGangs()->Num(); uiOther++)
	{
		if ((mpcPeople->GetGangs()->Get(uiOther)->uiKind == GK_Free) && (mpcPeople->GetGangs()->Get(uiOther)->uiFrom == psGang->uiFrom))
		{
			iShare += (uiOther < uiGang) ? 1 : 0;
			iShares++;
		}
	}
	for (sCell.y = LAYER_CELLS / 2; sCell.y < mpcPeople->GetParts()->pcCity->GetLayout()->GetDepth(); sCell.y += LAYER_CELLS)
	{
		for (sCell.x = LAYER_CELLS / 2; sCell.x < mpcPeople->GetParts()->pcCity->GetLayout()->GetWidth(); sCell.x += LAYER_CELLS)
		{
			if ((sCell.x < pcRect->GetLeft() - STREETS_BESIDE) || (sCell.x >= pcRect->GetRight() + STREETS_BESIDE) || (sCell.y < pcRect->GetTop() - STREETS_BESIDE) || (sCell.y >= pcRect->GetBottom() + STREETS_BESIDE))
			{
				continue;
			}
			iLength = GetLongSide(pcRect);
			iAlong = IsLongAlongX(pcRect) ? sCell.x - pcRect->GetLeft() : sCell.y - pcRect->GetTop();
			iAlong = Lesser(Greater(iAlong, 0), iLength - 1) * iShares / iLength;
			if (iAlong == iShare)
			{
				mpcPeople->GetLayers()->SetGang(sCell, psGang->uiColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The square with the most shops in and around it that's nobody's, far enough from the middles of the others'.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingGangs::FindShopStreets(CArrayTemplate<SInt32Vec2>* pasMiddles, SInt32Vec2* psDest)
{
	CArrayTemplate<SInt32Vec2>	asShops;
	SInt32Vec2					sCell;
	size						ui;
	int32						iShops;
	int32						iMost;

	asShops.Init();
	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		if (mpcPeople->GetParts()->pcHomes->GetArea(ui)->uiKind == HK_Shop)
		{
			sCell = mpcPeople->GetParts()->pcHomes->GetShopDoor((uint16)ui);
			asShops.Add(&sCell);
		}
	}
	iMost = 0;
	for (sCell.y = LAYER_CELLS / 2; sCell.y < mpcPeople->GetParts()->pcCity->GetLayout()->GetDepth(); sCell.y += LAYER_CELLS)
	{
		for (sCell.x = LAYER_CELLS / 2; sCell.x < mpcPeople->GetParts()->pcCity->GetLayout()->GetWidth(); sCell.x += LAYER_CELLS)
		{
			iShops = (mpcPeople->GetLayers()->GetGang(sCell) == GANG_NONE) ? 0 : -1;
			for (ui = 0; (ui < pasMiddles->NumElements()) && (iShops == 0); ui++)
			{
				iShops = (GetCellsApart(sCell, *pasMiddles->Get(ui)) >= STREETS_APART * LAYER_CELLS) ? 0 : -1;
			}
			for (ui = 0; (ui < asShops.NumElements()) && (iShops >= 0); ui++)
			{
				iShops += (GetCellsApart(sCell, *asShops.Get(ui)) <= STREETS_SHOPS_NEAR * LAYER_CELLS) ? 1 : 0;
			}
			if (iShops > iMost)
			{
				iMost = iShops;
				*psDest = sCell;
			}
		}
	}
	asShops.Kill();
	return iMost > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The squares nearest to one that are nobody's, each beside one that they have already.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingGangs::AddStreetsAround(uint8 uiGang, SInt32Vec2 sMiddle, int32 iSquares)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	SInt32Vec2					sCell;
	SInt32Vec2					sBest;
	size						ui;
	uint8						uiColour;
	int32						iBest;
	int32						iSide;

	uiColour = mpcPeople->GetGangs()->Get(uiGang)->uiColour;
	mpcPeople->GetLayers()->SetGang(sMiddle, uiColour);
	asSquares.Init();
	for (iBest = 0; (iBest != INT32_MAX) && (iSquares > 1); iSquares--)
	{
		iBest = INT32_MAX;
		asSquares.ReInit();
		mpcPeople->GetLayers()->FindSquaresOf(uiColour, &asSquares);
		for (ui = 0; ui < asSquares.NumElements(); ui++)
		{
			for (iSide = 0; iSide < 4; iSide++)
			{
				sCell.x = asSquares.Get(ui)->x + LAYER_CELLS / 2 + ((iSide == 0) ? LAYER_CELLS : ((iSide == 1) ? -LAYER_CELLS : 0));
				sCell.y = asSquares.Get(ui)->y + LAYER_CELLS / 2 + ((iSide == 2) ? LAYER_CELLS : ((iSide == 3) ? -LAYER_CELLS : 0));
				if ((sCell.x < 0) || (sCell.y < 0) || (sCell.x >= mpcPeople->GetParts()->pcCity->GetLayout()->GetWidth()) || (sCell.y >= mpcPeople->GetParts()->pcCity->GetLayout()->GetDepth()) || (mpcPeople->GetLayers()->GetGang(sCell) != GANG_NONE))
				{
					continue;
				}
				if (GetCellsApart(sCell, sMiddle) < iBest)
				{
					iBest = GetCellsApart(sCell, sMiddle);
					sBest = sCell;
				}
			}
		}
		if (iBest != INT32_MAX)
		{
			mpcPeople->GetLayers()->SetGang(sBest, uiColour);
		}
	}
	asSquares.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Gangs that have streets near each other know each other already.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingGangs::AddGrudges(void)
{
	SInt32Vec2	sNearest;
	uint8		uiGang;
	uint8		uiOther;

	for (uiGang = 0; uiGang < mpcPeople->GetGangs()->Num(); uiGang++)
	{
		for (uiOther = (uint8)(uiGang + 1); uiOther < mpcPeople->GetGangs()->Num(); uiOther++)
		{
			if (mpcPeople->GetFeuds()->IsRivals(uiGang, uiOther) && (mpcPeople->GetFeuds()->GetStreetsApart(uiGang, uiOther, &sNearest) <= GRUDGE_FAR))
			{
				mpcPeople->GetFeuds()->AddHeat(uiGang, uiOther, (uint8)(HashMix32(mpcPeople->GetSeed() * 433 + uiGang * 64u + uiOther) % GRUDGE_MOST + 1));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One for each that has a gang.  Once there are corporations, and before any of them has a book.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingGangs::AddFamilies(void)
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
bool CFoundingGangs::FindFront(SFamily* psFamily, uint16* puiBoss)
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
		for (uiArea = 0; uiArea < mpcPeople->GetParts()->pcHomes->NumAreas(); uiArea++)
		{
			psArea = mpcPeople->GetParts()->pcHomes->GetArea(uiArea);
			if ((psArea->uiArea != HA_Shop) || ((psArea->uiServices & (((uint32)1 << SV_Club) | ((uint32)1 << SV_Baths))) == 0) || mpcPeople->GetFamilies()->IsFront(uiArea))
			{
				continue;
			}
			iFar = GetCellsApart(mpcPeople->GetHomeCell(uiOwner), mpcPeople->GetParts()->pcHomes->GetShopDoor(uiArea));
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
uint16 CFoundingGangs::FindWorkshop(void)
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
		iGood = (psKind->uiRoom == RK_Garage) ? 3 : ((psKind->uiRoom == RK_Workshop) ? 2 : ((mpcPeople->GetParts()->pcHomes->GetArea(uiArea)->uiKind == HK_Depot) ? 1 : 0));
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

