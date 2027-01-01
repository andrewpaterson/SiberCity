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
#include "CityChance.h"
#include "TableRows.h"
#include "RoomPlanner.h"
#include "ShopCutter.h"
#include "RoomDivider.h"


#define SHOP_STRIP_LEAST	2		//The least depth that shops are cut from along a passage.
#define SHOP_NARROWEST		3
#define SHOP_WIDE_CHANCE	24		//Of 100, for a wide one along a passage.
#define SHOP_BACK_LEAST		4		//Game cells that are worth a back room.
#define SHOP_TOILET_LEAST	10		//That a room has for there to be toilets out of it.
#define OFFICE_WIDE			3		//Game cells of a bank's, along its vault,
#define OFFICE_LEAST		6		//and in all.
#define SHOP_FRONT_LEAST	2		//The least depth of a front, and of what's behind it.
#define STACK_SHOP_CHANCE	22		//Of 100 of the slum's buildings.
#define ARCH_WORKSHOPS		50		//Of 100 arches.  The rest are shops.
#define ARCH_SHRINES		60
#define ARCH_GARAGES		74


//							What's behind.	Least.	Most.	Front.	Weight.	Toilets.
static const SShopKind	gasShopKinds[SHOP_KINDS] =
{
	{RK_NoodleBar,	RK_Galley,		12,		80,		65,		18,		true},
	{RK_Bar,		RK_CardRoom,	18,		130,	58,		12,		true},
	{RK_CornerShop,	RK_Stockroom,	8,		130,	70,		14,		false},
	{RK_PawnShop,	RK_Stockroom,	9,		70,		65,		6,		false},
	{RK_RepairShop,	RK_Stockroom,	8,		80,		72,		8,		false},
	{RK_Laundrette,	RK_None,		10,		70,		100,	6,		false},
	{RK_Changing,	RK_Baths,		40,		260,	42,		4,		true},
	{RK_Barber,		RK_None,		8,		36,		100,	6,		false},
	{RK_Games,		RK_None,		20,		180,	100,	6,		true},
	{RK_Club,		RK_Stockroom,	42,		400,	85,		5,		true},
	{RK_Karaoke,	RK_Booth,		24,		130,	45,		5,		false},
	{RK_Clinic,		RK_Surgery,		14,		80,		45,		5,		true},
	{RK_Pharmacy,	RK_Stockroom,	9,		60,		70,		5,		false},
	{RK_Bank,		RK_Vault,		40,		220,	62,		5,		false},
	{RK_Supermarket,	RK_Stockroom,	40,	400,	82,		5,		true},
	{RK_ToyShop,	RK_Stockroom,	10,		70,		75,		4,		false},
	{RK_CornerShop,	RK_None,		1,		400,	100,	1,		false},	//Where nothing else would go.
};


//What's under the slum's homes, one after another so that there's some of each.
static const SShopKind	gasStackShops[] =
{
	{RK_Bar,		RK_None,		1,		400,	100,	1,		false},
	{RK_CornerShop,	RK_None,		1,		400,	100,	1,		false},
	{RK_PawnShop,	RK_Stockroom,	1,		400,	70,		1,		false},
	{RK_Clinic,		RK_Surgery,		1,		400,	60,		1,		false},
	{RK_Shrine,		RK_None,		1,		400,	100,	1,		false},
	{RK_NoodleBar,	RK_None,		1,		400,	100,	1,		false},
};


//The only things that are ever in a building of their own kind.
static const SShopKind	gsShowroom = {RK_Showroom,	RK_Office,	1,	400,	66,	1,	true};
static const SShopKind	gsScooterShop = {RK_ScooterShop,	RK_Stockroom,	1,	400,	75,	1,	true};


//							What's behind.	Least.	Most.	Front.	Weight.	Toilets.
static const SShopKind	gsArchWorkshop = {RK_Workshop,	RK_PartsStore,	1,	400,	75,	1,	false};
static const SShopKind	gsArchShrine = {RK_Shrine,		RK_None,		1,	400,	100,	1,	false};
static const SShopKind	gsArchGarage = {RK_Garage,		RK_None,		1,	400,	100,	1,	false};


//////////////////////////////////////////////////////////////////////////
//
// The home that's a unit's whose front room is that.
//
//////////////////////////////////////////////////////////////////////////
static EHomeKind GetFrontHome(uint8 uiRoom)
{
	switch (uiRoom)
	{
	case RK_Workshop:	return HK_Workshop;
	case RK_Shrine:		return HK_Shrine;
	case RK_Garage:		return HK_Depot;
	default:			return HK_Shop;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CShopCutter::Init(CRoomPlanner* pcPlanner)
{
	mpcPlanner = pcPlanner;
	mpcStorey = pcPlanner->GetStorey();
	memset(maiShops, 0, sizeof(maiShops));
	miStackShops = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The kind there's most want of that would go in as many game cells, as deep as that, with a stair so far in.  A bank has to have a vault, and
// be wide enough for an office beside it.
//
//////////////////////////////////////////////////////////////////////////
const SShopKind* CShopCutter::Pick(int32 iCells, int32 iDeep, int32 iStair)
{
	const SShopKind*	psKind;
	int32				iBest;
	int32				iLeast;
	int32				iWant;
	int32				i;

	iBest = SHOP_KINDS - 1;
	iLeast = INT32_MAX;
	for (i = 0; i < SHOP_KINDS; i++)
	{
		psKind = &gasShopKinds[i];
		iWant = (maiShops[i] * 1600 + mpcPlanner->GetRandom()->Next(0, 1600)) / psKind->uiWeight;
		if ((psKind->uiFront == RK_RepairShop) && (mpcStorey->GetBuilding()->eOpening == WO_Shutter) && (mpcStorey->GetPlan() == SP_Shop))
		{
			iWant = 0;	//It's a garage.
		}
		if ((psKind->uiBack == RK_Booth) && (mpcStorey->GetPlan() == SP_Shop))
		{
			continue;	//Its booths are cut from a strip.
		}
		if ((psKind->uiBack == RK_Vault) && ((iDeep - Greater((iDeep * psKind->uiFrontShare + 50) / 100, iStair) < SHOP_FRONT_LEAST) || (iCells < iDeep * OFFICE_WIDE * 2)))
		{
			continue;
		}
		if ((iCells >= psKind->uiLeast) && (iCells <= psKind->uiMost) && (iWant < iLeast))
		{
			iLeast = iWant;
			iBest = i;
		}
	}
	maiShops[iBest]++;
	return &gasShopKinds[iBest];
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ground storey of the slum's building is a shop, and the next kind there's to be.
//
//////////////////////////////////////////////////////////////////////////
bool CShopCutter::IsStack(void) { return GetChance(mpcStorey->GetLot()->cRect.GetLeft(), mpcStorey->GetLot()->cRect.GetTop(), CH_StackShop) < STACK_SHOP_CHANCE; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const SShopKind* CShopCutter::PickStack(void)
{
	miStackShops++;
	return &gasStackShops[(miStackShops - 1) % NUM_ROWS(gasStackShops)];
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells a place is from the wall with the front door in it.
//
//////////////////////////////////////////////////////////////////////////
int32 CShopCutter::GetFromFront(SInt32Vec2 sDoor, int32 x, int32 y)
{
	SInt32Vec2	sIn;

	sIn = GetSideStep(GetOppositeSide(mpcStorey->GetLot()->eFront));
	return (x - sDoor.x) * sIn.x + (y - sDoor.y) * sIn.y;
}


//////////////////////////////////////////////////////////////////////////
//
// How deep a shop's front is, where its share of all the shop's depth would make it bigger than a room of its kind may be: the rest is
// behind it.  The shop is so many game cells deep, and has so many in all.
//
//////////////////////////////////////////////////////////////////////////
int32 CShopCutter::LimitFront(const SShopKind* psKind, int32 iFront, int32 iDeep, int32 iCells)
{
	int32	iMost;

	iMost = GetRoomMost(psKind->uiFront);
	if ((iMost == 0) || (psKind->uiBack == RK_None) || (iCells == 0))
	{
		return iFront;
	}
	return Lesser(iFront, iMost * iDeep / iCells);
}


//////////////////////////////////////////////////////////////////////////
//
// Its front is what can be got to from the street door as far in as its kind
// goes, and as far as the stair at least, so that whoever lives over it comes
// in that way too.  Each part of the rest is a back room.
//
//////////////////////////////////////////////////////////////////////////
void CShopCutter::CutOne(void)
{
	const SShopKind*	psKind;
	SInt32Vec2			sDoor;
	uint16				uiFront;
	uint16				uiBack;
	uint16				uiHome;
	uint16				uiRoom;
	int32				iCells;
	int32				iDeep;
	int32				iStair;
	int32				iFront;
	int32				iPart;
	int32				x;
	int32				y;

	sDoor = mpcStorey->GetFrontDoor();
	iDeep = 0;
	iStair = 0;
	iCells = 0;
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			iDeep = (mpcStorey->Get(x, y) == PC_Free) ? Greater(iDeep, GetFromFront(sDoor, x, y) + 1) : iDeep;
			iCells += (mpcStorey->Get(x, y) == PC_Free) ? 1 : 0;
			iStair = ((mpcStorey->Get(x, y) == PC_Way) && ((iStair == 0) || (GetFromFront(sDoor, x, y) < iStair))) ? GetFromFront(sDoor, x, y) + 1 : iStair;
		}
	}
	psKind = NULL;
	switch (mpcStorey->GetBuilding()->eKind)
	{
	case BK_Showroom:	psKind = (mpcStorey->GetLot()->eDealer == DL_Scooters) ? &gsScooterShop : &gsShowroom;	break;
	case BK_Stack:		psKind = PickStack();	break;
	default:			psKind = (mpcStorey->GetLot()->eUse == LU_Arch) ? PickArch(iCells, iDeep, iStair) : Pick(iCells, iDeep, iStair);	break;
	}
	iFront = Greater(Greater(LimitFront(psKind, iDeep * psKind->uiFrontShare / 100, iDeep, iCells), iStair), SHOP_FRONT_LEAST);
	iFront = ((psKind->uiBack == RK_None) || (iDeep - iFront < SHOP_FRONT_LEAST)) ? iDeep : iFront;

	uiHome = mpcStorey->AddHome(GetFrontHome(psKind->uiFront), 0);
	uiFront = mpcStorey->AddRoom((ERoomKind)psKind->uiFront, uiHome);
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			if ((mpcStorey->Get(x, y) == PC_Free) && (GetFromFront(sDoor, x, y) < iFront))
			{
				mpcStorey->Set(x, y, PLAN_ONE);
			}
		}
	}
	if (mpcStorey->Get(sDoor.x, sDoor.y) == PLAN_ONE)
	{
		mpcStorey->Flood(sDoor.x, sDoor.y, PLAN_ONE, uiFront);
	}
	mpcStorey->ChangeAll(PLAN_ONE, PC_Free);

	uiBack = CITY_NONE;
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			iPart = (mpcStorey->Get(x, y) == PC_Free) ? mpcStorey->Flood(x, y, PC_Free, PLAN_SEEN) : 0;
			if (iPart >= SHOP_BACK_LEAST)
			{
				uiRoom = mpcStorey->AddRoom(((uiBack == CITY_NONE) && (psKind->uiBack != RK_None)) ? (ERoomKind)psKind->uiBack : RK_Stockroom, uiHome);
				mpcStorey->Flood(x, y, PLAN_SEEN, uiRoom);
				uiBack = (uiBack == CITY_NONE) ? uiRoom : uiBack;
			}
		}
	}

	if ((psKind->uiBack == RK_Vault) && (uiBack != CITY_NONE))
	{
		CutOffices(uiBack, uiFront, uiHome);
	}
	uiRoom = ((uiBack != CITY_NONE) && (mpcStorey->CountCells(uiBack) >= SHOP_TOILET_LEAST)) ? uiBack : uiFront;
	if (psKind->bToilets && (mpcStorey->CountCells(uiRoom) >= SHOP_TOILET_LEAST))
	{
		PutToilets(sDoor, uiRoom, uiFront, uiHome);
	}
	mpcStorey->GetRooms()->Get(uiFront - PC_Room)->bReached = !mpcStorey->GetUnit()->bCore;	//Its door's the street's.
}


//////////////////////////////////////////////////////////////////////////
//
// Two game cells out of a room, in the corner that has most round it that's
// not the room, and beside the way or the front if there's one that is.
//
//////////////////////////////////////////////////////////////////////////
void CShopCutter::PutToilets(SInt32Vec2 sDoor, uint16 uiBack, uint16 uiFront, uint16 uiHome)
{
	SInt32Vec2	sBest;
	SInt32Vec2	sBestNext;
	SInt32Vec2	sNext;
	SInt32Vec2	sStep;
	uint16		uiBeside;
	uint16		uiRoom;
	int32		iBest;
	int32		iWorth;
	int32		iTurned;
	int32		iSide;
	int32		x;
	int32		y;

	iBest = 0;
	sBest.Init(0, 0);
	sBestNext.Init(0, 0);
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			for (iTurned = 0; iTurned < 2; iTurned++)
			{
				sNext.Init(x + iTurned, y + 1 - iTurned);
				if ((mpcStorey->Get(x, y) != uiBack) || (mpcStorey->Get(sNext.x, sNext.y) != uiBack) || (GetFromFront(sDoor, x, y) < SHOP_FRONT_LEAST))
				{
					continue;
				}
				iWorth = 1;
				for (iSide = 0; iSide < CS_Max * 2; iSide++)
				{
					sStep = GetSideStep((ECitySide)(iSide & 3));
					uiBeside = mpcStorey->Get(((iSide < CS_Max) ? x : sNext.x) + sStep.x, ((iSide < CS_Max) ? y : sNext.y) + sStep.y);
					iWorth += (uiBeside == PC_Outside) ? 3 : ((uiBeside != uiBack) ? 2 : 0);
					iWorth += ((uiBack != uiFront) && ((uiBeside == uiFront) || (uiBeside == PC_Way))) ? 2 : 0;
				}
				if (iWorth > iBest)
				{
					iBest = iWorth;
					sBest.Init(x, y);
					sBestNext = sNext;
				}
			}
		}
	}
	if (iBest > 0)
	{
		uiRoom = mpcStorey->AddRoom(RK_Toilets, uiHome);
		mpcStorey->Set(sBest.x, sBest.y, uiRoom);
		mpcStorey->Set(sBestNext.x, sBestNext.y, uiRoom);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One after another along each strip, after the toilets that they share and the
// bins.  What's too narrow for one goes to those beside it.
//
//////////////////////////////////////////////////////////////////////////
void CShopCutter::CutAll(void)
{
	SPlanStrip	sStrip;
	int32		iFrom;
	int32		iWide;
	int32		iShared;	//Of the toilets and the bins.

	iShared = 0;
	while (mpcStorey->FindNextStrip(&sStrip, SHOP_STRIP_LEAST))
	{
		for (iFrom = 0; (iFrom < sStrip.iLength) && !mpcStorey->LeaveNarrow(&sStrip, iFrom); iFrom += iWide)
		{
			if ((iShared < 2) && (sStrip.iLength - iFrom >= 2 + SHOP_NARROWEST) && !sStrip.bCore)
			{
				iWide = 2;
				mpcStorey->FillRoom(&sStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, mpcStorey->AddRoom((iShared == 0) ? RK_Toilets : ((mpcStorey->GetNumber() == 0) ? RK_Bins : RK_Store), CITY_NONE));
				iShared++;
				continue;
			}
			iWide = IsLikely(mpcPlanner->GetRandom(), SHOP_WIDE_CHANCE) ? mpcPlanner->GetRandom()->Next(7, 11) : mpcPlanner->GetRandom()->Next(SHOP_NARROWEST, 5);
			iWide = mpcStorey->FitWidth(&sStrip, iFrom, iWide, SHOP_NARROWEST);
			CutFrom(&sStrip, iFrom, iWide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A karaoke's booths are side by side behind its counter.  Any other has one
// room behind, if it's deep enough.
//
//////////////////////////////////////////////////////////////////////////
void CShopCutter::CutFrom(SPlanStrip* psStrip, int32 iFrom, int32 iWide)
{
	const SShopKind*	psKind;
	uint16				uiHome;
	uint16				uiFront;
	uint16				uiBack;
	int32				iCells;
	int32				iDeep;
	int32				iFront;
	int32				iBooth;
	int32				i;

	iCells = 0;
	iDeep = mpcStorey->GetDepth(psStrip, iFrom, iWide);
	for (i = iFrom; i < iFrom + iWide; i++)
	{
		iCells += psStrip->aiDepths[i];
	}
	psKind = Pick(iCells, psStrip->bCore ? 0 : iDeep, 0);		//One by the stair has nothing behind it.
	iFront = Greater(LimitFront(psKind, (iDeep * psKind->uiFrontShare + 50) / 100, iDeep, iCells), SHOP_FRONT_LEAST);
	iFront = ((psKind->uiBack == RK_None) || (iDeep - iFront < SHOP_FRONT_LEAST) || psStrip->bCore) ? PLAN_SIDE : iFront;
	uiHome = mpcStorey->AddHome(HK_Shop, 0);
	uiFront = mpcStorey->AddRoom((ERoomKind)psKind->uiFront, uiHome);
	mpcStorey->FillRoom(psStrip, iFrom, iFrom + iWide, 0, iFront, uiFront);
	if ((iFront < PLAN_SIDE) && (psKind->uiBack == RK_Booth))
	{
		for (i = 0; i < iWide; i += iBooth)
		{
			iBooth = (iWide - i <= 3) ? iWide - i : 2;
			mpcStorey->FillRoom(psStrip, iFrom + i, iFrom + i + iBooth, iFront, PLAN_SIDE, mpcStorey->AddRoom(RK_Booth, uiHome));
		}
	}
	else if (iFront < PLAN_SIDE)
	{
		uiBack = mpcStorey->AddRoom((ERoomKind)psKind->uiBack, uiHome);
		mpcStorey->FillRoom(psStrip, iFrom, iFrom + iWide, iFront, PLAN_SIDE, uiBack);
		if (psKind->uiBack == RK_Vault)
		{
			CutOffices(uiBack, uiFront, uiHome);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bank's manager has an office at one end of what was to be all vault, and in a wide one its clerks have another.  What's left is the vault.
//
//////////////////////////////////////////////////////////////////////////
void CShopCutter::CutOffices(uint16 uiVault, uint16 uiFront, uint16 uiHome)
{
	if (CutOffice(uiVault, uiFront, uiHome, RK_Manager, OFFICE_LEAST))
	{
		CutOffice(uiVault, uiFront, uiHome, RK_Office, OFFICE_LEAST * 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From whichever end leaves both the office and at least so many game cells of the vault beside the front, so that neither's gone through to the
// other.  False if none does.
//
//////////////////////////////////////////////////////////////////////////
bool CShopCutter::CutOffice(uint16 uiVault, uint16 uiFront, uint16 uiHome, ERoomKind eKind, int32 iLeft)
{
	uint16	uiOffice;
	int32	iWidth;
	int32	iDepth;
	int32	iFirst;
	int32	iSide;
	int32	i;
	int32	x;
	int32	y;
	int32	aiCells[2];		//Of the vault's, those that stay and those that go.
	int32	aiBeside[2];	//And those of each that the front's beside.
	bool	bCut;

	iWidth = mpcStorey->GetLot()->cRect.GetWidth();
	iDepth = mpcStorey->GetLot()->cRect.GetHeight();
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iFirst = INT32_MAX;
		for (i = 0; i < iWidth * iDepth; i++)
		{
			iFirst = (mpcStorey->Get(i % iWidth, i / iWidth) == uiVault) ? Lesser(iFirst, GetFromEnd((ECitySide)iSide, i % iWidth, i / iWidth)) : iFirst;
		}
		memset(aiCells, 0, sizeof(aiCells));
		memset(aiBeside, 0, sizeof(aiBeside));
		for (i = 0; i < iWidth * iDepth; i++)
		{
			x = i % iWidth;
			y = i / iWidth;
			if (mpcStorey->Get(x, y) == uiVault)
			{
				bCut = GetFromEnd((ECitySide)iSide, x, y) < iFirst + OFFICE_WIDE;
				aiCells[bCut ? 1 : 0]++;
				aiBeside[bCut ? 1 : 0] += ((mpcStorey->Get(x - 1, y) == uiFront) || (mpcStorey->Get(x + 1, y) == uiFront) || (mpcStorey->Get(x, y - 1) == uiFront) || (mpcStorey->Get(x, y + 1) == uiFront)) ? 1 : 0;
			}
		}
		if ((aiCells[0] < iLeft) || (aiCells[1] < OFFICE_LEAST) || (aiBeside[0] == 0) || (aiBeside[1] < 2))
		{
			continue;
		}
		uiOffice = mpcStorey->AddRoom(eKind, uiHome);
		for (i = 0; i < iWidth * iDepth; i++)
		{
			if ((mpcStorey->Get(i % iWidth, i / iWidth) == uiVault) && (GetFromEnd((ECitySide)iSide, i % iWidth, i / iWidth) < iFirst + OFFICE_WIDE))
			{
				mpcStorey->Set(i % iWidth, i / iWidth, uiOffice);
			}
		}
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a place is from that side of the lot, more or less: it's only for comparing with another.
//
//////////////////////////////////////////////////////////////////////////
int32 CShopCutter::GetFromEnd(ECitySide eSide, int32 x, int32 y)
{
	SInt32Vec2	sIn;

	sIn = GetSideStep(GetOppositeSide(eSide));
	return x * sIn.x + y * sIn.y;
}


//////////////////////////////////////////////////////////////////////////
//
// What an arch of the railway's is.  Those that aren't shops are here.
//
//////////////////////////////////////////////////////////////////////////
const SShopKind* CShopCutter::PickArch(int32 iCells, int32 iDeep, int32 iStair)
{
	int32	iChance;

	iChance = GetChance(mpcStorey->GetLot()->cRect.GetLeft(), mpcStorey->GetLot()->cRect.GetTop(), CH_Arch);
	if (iChance < ARCH_WORKSHOPS)
	{
		return &gsArchWorkshop;
	}
	if (iChance < ARCH_GARAGES)
	{
		return (iChance < ARCH_SHRINES) ? &gsArchShrine : &gsArchGarage;
	}
	return Pick(iCells, iDeep, iStair);
}

