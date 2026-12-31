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
#include "CityGangs.h"
#include "TableRows.h"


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
#define OUT_FROM			(13 * 60)	//The first minute that anybody goes out with the others,
#define OUT_SPREAD			(4 * 60)	//the last after that,
#define OUT_LEAST			(6 * 60)	//and for how long they're about,
#define OUT_MORE			(3 * 60)	//with as much more, at most.
#define OUT_ONE_IN			6			//Evenings on which somebody stays away.
#define OUT_STRENGTH		90
#define CORNER_MINUTES		180			//Until those who stand somewhere go somewhere else.
#define CORNER_PEOPLE		10			//Who stand together, about.
#define CORNER_TRIES		24


const SGangName	gasGangNames[GANG_NAMES] =
{
	{"Copper Dogs",		220,	124,	60},
	{"Neon Saints",		255,	64,		200},
	{"Drain Rats",		128,	148,	84},
	{"Blue Knives",		64,		120,	255},
	{"Chrome Lions",	204,	212,	220},
	{"Last Train",		255,	204,	56},
	{"Iron Moths",		156,	112,	172},
	{"Night Shift",		96,		84,		208},
	{"Rust Crows",		172,	72,		40},
	{"Glass Vipers",	72,		232,	160},
	{"Red Lanterns",	255,	52,		48},
	{"Static Kings",	236,	248,	120},
	{"Tin Wolves",		108,	168,	192},
	{"Black Kites",		196,	108,	128},
	{"Ninth Street",	255,	156,	184},
	{"Canal Boys",		48,		196,	232},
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
// Gangs that aren't free are paid for out of their family's front, and pay for what they ask of shops.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FundGang(uint8 uiGang) { mcFamilies.FundGang(uiGang); }
bool CCityBehaviour::AskProtection(SCrime* psCrime) { return mcProtection.AskProtection(psCrime); }


//////////////////////////////////////////////////////////////////////////
//
// A free gang's are all from its own slum, one that's owned has people who live in good flats, and a family's have the best homes.  Nobody with
// a child at home is in a gang, and nobody who has a business is in either.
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
	if (psGang->uiKind == GK_Family)
	{
		if ((uiKind != HK_FamilyFlat) && (uiKind != HK_House) && (uiKind != HK_OpenPlan) && (uiKind != HK_Penthouse))
		{
			return false;
		}
	}
	else if ((psGang->uiKind == GK_Free) ? (GetSlumOf(uiWho) != psGang->uiFrom) : ((uiKind != HK_Studio) && (uiKind != HK_SharedFlat) && (uiKind != HK_FamilyFlat) && (uiKind != HK_House) && (uiKind != HK_OpenPlan)))
	{
		return false;
	}
	for (uiOther = (psGang->uiKind != GK_Family) ? GetHouseholdOf(uiWho)->uiFirst : (uint16)BEHAVIOUR_NONE; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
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
// In game cells, to the nearest of its streets or to its front.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetFarFromGang(uint16 uiWho, uint8 uiGang)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	SInt32Vec2					sHome;
	SGang*						psGang;
	size						ui;
	int32						iFar;

	psGang = GetGang(uiGang);
	sHome = GetHomeCell(uiWho);
	if (psGang->uiKind == GK_Family)
	{
		return GetCellsApart(sHome, msParts.pcHomes->GetShopDoor(mcFamilies.GetFamily(psGang->uiFrom)->uiFront));
	}
	asSquares.Init();
	mcLayers.FindSquaresOf(psGang->uiColour, &asSquares);
	iFar = (asSquares.NumElements() == 0) ? 0 : INT32_MAX;
	for (ui = 0; ui < asSquares.NumElements(); ui++)
	{
		iFar = Lesser(iFar, GetCellsApart(sHome, *asSquares.Get(ui)));
	}
	asSquares.Kill();
	return iFar;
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
	if (GetGang(uiGang)->uiKind == GK_Family)
	{
		mcFamilies.AppendFamilyName(pszDest, mcFamilies.GetFamily(GetGang(uiGang)->uiFrom));
		return;
	}
	pszDest->Append(gasGangNames[GetGang(uiGang)->uiColour].szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whose streets those are, or GANG_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetGangAt(SInt32Vec2 sCell)
{
	uint8	uiColour;
	uint8	uiGang;

	uiColour = mcLayers.GetGang(sCell);
	for (uiGang = 0; (uiColour != GANG_NONE) && (uiGang < NumGangs()); uiGang++)
	{
		if (GetGang(uiGang)->uiColour == uiColour)
		{
			return uiGang;
		}
	}
	return GANG_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're about with the others now, or at their front if they run a family.  Each goes out at a time of their own from the afternoon on, some until long after midnight, and
// stays away now and then.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOutWithGang(uint16 uiWho)
{
	uint32	uiChance;
	uint32	uiMinute;
	uint32	uiFrom;

	if (GetGangOf(uiWho) == GANG_NONE)
	{
		return false;
	}
	if (GetGang(GetGangOf(uiWho))->uiKind == GK_Family)
	{
		return mcFamilies.IsFrontTime(uiWho);
	}
	uiMinute = GetMinuteOfAll() + MINUTES_IN_DAY - OUT_FROM;	//So that a night is all of one day.
	uiChance = HashMix32(muiSeed * 389 + uiWho + uiMinute / MINUTES_IN_DAY * 65599u);
	uiFrom = uiChance % OUT_SPREAD;
	uiMinute %= MINUTES_IN_DAY;
	return (uiMinute >= uiFrom) && (uiMinute < uiFrom + OUT_LEAST + (uiChance >> 10) % OUT_MORE) && ((uiChance >> 20) % OUT_ONE_IN != 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindGangWant(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;

	if ((GetGangOf(uiWho) == GANG_NONE) || (GetCreature(uiWho)->uiLife != CLF_Well) || (GetCreature(uiWho)->uiUnwell != 0) || (psWant->sReason.uiLevel == BL_Reaction) || StaysHome(uiWho) || !IsOutWithGang(uiWho))
	{
		return;
	}
	sWant.Init(PTA_KeepStreets, OUT_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, BEHAVIOUR_NONE);
	if (IsPutOff(uiWho, &sWant))
	{
		return;		//Nobody let them in there a while ago.
	}
	KeepStronger(psWant, &sWant);
	DressFirst(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they stand about now.  Some stand together, and all go somewhere else on their streets after a while, or to where those of somebody they
// have something against begin.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindCorner(uint16 uiWho, SPlace* psDest)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	SInt32Vec2					sCell;
	SInt32Vec2					sTheirs;
	uint32						uiChance;
	uint32						uiCorners;
	uint8						uiGang;
	int32						i;
	bool						bFound;
	bool						bTheirs;

	uiGang = GetGangOf(uiWho);
	if (uiGang == GANG_NONE)
	{
		return false;
	}
	if (GetGang(uiGang)->uiKind == GK_Family)
	{
		return mcFamilies.FindAtFront(uiWho, psDest);
	}
	asSquares.Init();
	mcLayers.FindSquaresOf(GetGang(uiGang)->uiColour, &asSquares);
	uiCorners = (uint32)Greater(GetGang(uiGang)->uiMost / CORNER_PEOPLE, 1);
	uiChance = HashMix32(muiSeed * 397 + uiWho) % uiCorners;
	uiChance = HashMix32(uiChance * 65599u + GetMinuteOfAll() / CORNER_MINUTES + uiGang * 811u);
	bTheirs = FindProwl(uiGang, uiChance, &sTheirs);
	bFound = false;
	for (i = 0; (i < CORNER_TRIES) && !bFound && (asSquares.NumElements() != 0); i++)
	{
		sCell = bTheirs ? sTheirs : *asSquares.Get(uiChance % asSquares.NumElements());
		sCell.x += (int32)((uiChance >> 12) % LAYER_CELLS);
		sCell.y += (int32)((uiChance >> 18) % LAYER_CELLS);
		bFound = mcStanding.CanStand(MakeCellPlace(sCell)) && !msParts.pcPaths->IsRoad(sCell.x, sCell.y);
		*psDest = bFound ? MakeCellPlace(sCell) : *psDest;
		uiChance = HashMix32(uiChance + 1);
	}
	asSquares.Kill();
	return bFound;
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
	int32	iMost;

	iMost = GANG_LEAST + (int32)(HashMix32(mpcPeople->muiSeed * 211 + (uint32)mpcPeople->NumGangs()) % (GANG_MOST + 1 - GANG_LEAST));
	iMost = Lesser(iMost, Greater(mpcPeople->NumWhos() / GANG_PEOPLE_TO_ONE, GANG_LEAST));
	mpcPeople->AddGang(uiKind, (uint8)((mpcPeople->muiSeed + mpcPeople->NumGangs()) % GANG_NAMES), (uint8)iMost, uiFrom);
}


//////////////////////////////////////////////////////////////////////////
//
// They live near its streets, which it has already.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FillGangs(void)
{
	SGang*	psGang;
	uint16	uiWho;
	uint8	uiGang;
	int32	i;

	for (uiGang = 0; uiGang < mpcPeople->NumGangs(); uiGang++)
	{
		psGang = mpcPeople->GetGang(uiGang);
		uiWho = mpcPeople->FindRecruit(uiGang);
		for (i = 0; (i < psGang->uiMost) && (uiWho != BEHAVIOUR_NONE); i++)
		{
			mpcPeople->JoinGang(uiWho, uiGang);
			psGang->iMoney += (psGang->uiKind == GK_Owned) ? MONEY_OWNED : MONEY_FREE;
			uiWho = mpcPeople->FindRecruit(uiGang);
		}
		mpcPeople->ChooseLeader(uiGang);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each has some that lie together: the free ones their part of their slum and what's beside it, and the others where there are the most
// shops, not too near each other.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddStreets(void)
{
	CArrayTemplate<SInt32Vec2>	asMiddles;
	SInt32Vec2					sMiddle;
	uint8						uiGang;

	asMiddles.Init();
	for (uiGang = 0; uiGang < mpcPeople->NumGangs(); uiGang++)
	{
		if (mpcPeople->GetGang(uiGang)->uiKind == GK_Free)
		{
			AddSlumStreets(uiGang);
		}
	}
	for (uiGang = 0; uiGang < mpcPeople->NumGangs(); uiGang++)
	{
		if ((mpcPeople->GetGang(uiGang)->uiKind == GK_Owned) && FindShopStreets(&asMiddles, &sMiddle))
		{
			asMiddles.Add(&sMiddle);
			AddStreetsAround(uiGang, sMiddle, (mpcPeople->NumGangs() > 2) ? STREETS_OWNED_BIG : STREETS_OWNED);
		}
	}
	asMiddles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those from one slum share it out along its longer side.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddSlumStreets(uint8 uiGang)
{
	CInt32Rect*	pcRect;
	SInt32Vec2	sCell;
	SGang*		psGang;
	uint8		uiOther;
	int32		iShare;
	int32		iShares;
	int32		iAlong;
	int32		iLength;

	psGang = mpcPeople->GetGang(uiGang);
	pcRect = &msParts.pcCity->mcLayout.GetBlocks()->Get(psGang->uiFrom)->cRect;
	iShare = 0;
	iShares = 0;
	for (uiOther = 0; uiOther < mpcPeople->NumGangs(); uiOther++)
	{
		if ((mpcPeople->GetGang(uiOther)->uiKind == GK_Free) && (mpcPeople->GetGang(uiOther)->uiFrom == psGang->uiFrom))
		{
			iShare += (uiOther < uiGang) ? 1 : 0;
			iShares++;
		}
	}
	for (sCell.y = LAYER_CELLS / 2; sCell.y < msParts.pcCity->mcLayout.GetDepth(); sCell.y += LAYER_CELLS)
	{
		for (sCell.x = LAYER_CELLS / 2; sCell.x < msParts.pcCity->mcLayout.GetWidth(); sCell.x += LAYER_CELLS)
		{
			if ((sCell.x < pcRect->GetLeft() - STREETS_BESIDE) || (sCell.x >= pcRect->GetRight() + STREETS_BESIDE) || (sCell.y < pcRect->GetTop() - STREETS_BESIDE) || (sCell.y >= pcRect->GetBottom() + STREETS_BESIDE))
			{
				continue;
			}
			iLength = Greater(pcRect->GetWidth(), pcRect->GetHeight());
			iAlong = (pcRect->GetWidth() >= pcRect->GetHeight()) ? sCell.x - pcRect->GetLeft() : sCell.y - pcRect->GetTop();
			iAlong = Lesser(Greater(iAlong, 0), iLength - 1) * iShares / iLength;
			if (iAlong == iShare)
			{
				mpcPeople->mcLayers.SetGang(sCell, psGang->uiColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The square with the most shops in and around it that's nobody's, far enough from the middles of the others'.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::FindShopStreets(CArrayTemplate<SInt32Vec2>* pasMiddles, SInt32Vec2* psDest)
{
	CArrayTemplate<SInt32Vec2>	asShops;
	SInt32Vec2					sCell;
	size						ui;
	int32						iShops;
	int32						iMost;

	asShops.Init();
	for (ui = 0; ui < msParts.pcHomes->NumAreas(); ui++)
	{
		if (msParts.pcHomes->GetArea(ui)->uiKind == HK_Shop)
		{
			sCell = msParts.pcHomes->GetShopDoor((uint16)ui);
			asShops.Add(&sCell);
		}
	}
	iMost = 0;
	for (sCell.y = LAYER_CELLS / 2; sCell.y < msParts.pcCity->mcLayout.GetDepth(); sCell.y += LAYER_CELLS)
	{
		for (sCell.x = LAYER_CELLS / 2; sCell.x < msParts.pcCity->mcLayout.GetWidth(); sCell.x += LAYER_CELLS)
		{
			iShops = (mpcPeople->mcLayers.GetGang(sCell) == GANG_NONE) ? 0 : -1;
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
void CCityFounding::AddStreetsAround(uint8 uiGang, SInt32Vec2 sMiddle, int32 iSquares)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	SInt32Vec2					sCell;
	SInt32Vec2					sBest;
	size						ui;
	uint8						uiColour;
	int32						iBest;
	int32						iSide;

	uiColour = mpcPeople->GetGang(uiGang)->uiColour;
	mpcPeople->mcLayers.SetGang(sMiddle, uiColour);
	asSquares.Init();
	for (iBest = 0; (iBest != INT32_MAX) && (iSquares > 1); iSquares--)
	{
		iBest = INT32_MAX;
		asSquares.ReInit();
		mpcPeople->mcLayers.FindSquaresOf(uiColour, &asSquares);
		for (ui = 0; ui < asSquares.NumElements(); ui++)
		{
			for (iSide = 0; iSide < 4; iSide++)
			{
				sCell.x = asSquares.Get(ui)->x + LAYER_CELLS / 2 + ((iSide == 0) ? LAYER_CELLS : ((iSide == 1) ? -LAYER_CELLS : 0));
				sCell.y = asSquares.Get(ui)->y + LAYER_CELLS / 2 + ((iSide == 2) ? LAYER_CELLS : ((iSide == 3) ? -LAYER_CELLS : 0));
				if ((sCell.x < 0) || (sCell.y < 0) || (sCell.x >= msParts.pcCity->mcLayout.GetWidth()) || (sCell.y >= msParts.pcCity->mcLayout.GetDepth()) || (mpcPeople->mcLayers.GetGang(sCell) != GANG_NONE))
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
			mpcPeople->mcLayers.SetGang(sBest, uiColour);
		}
	}
	asSquares.Kill();
}

