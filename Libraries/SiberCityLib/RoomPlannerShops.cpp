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
#include "BaseLib/IntegerHelper.h"
#include "CityChance.h"
#include "TableRows.h"
#include "RoomPlanner.h"


#define SHOP_STRIP_LEAST	2		//The least depth that shops are cut from along a passage.
#define SHOP_NARROWEST		3
#define SHOP_WIDE_CHANCE	24		//Of 100, for a wide one along a passage.
#define SHOP_BACK_LEAST		4		//Game cells that are worth a back room.
#define SHOP_TOILET_LEAST	10		//That a room has for there to be toilets out of it.
#define SHOP_FRONT_LEAST	2		//The least depth of a front, and of what's behind it.
#define STACK_SHOP_CHANCE	22		//Of 100 of the slum's buildings.


//							What's behind.	Least.	Most.	Front.	Weight.	Toilets.
static const SShopKind	gasShopKinds[SHOP_KINDS] =
{
	{RK_NoodleBar,	RK_Galley,		12,		80,		65,		18,		true},
	{RK_Bar,		RK_CardRoom,	18,		130,	68,		12,		true},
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
	{RK_Bank,		RK_Vault,		24,		220,	68,		4,		false},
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


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsShops(void) { return (mePlan == SP_Shop) || (mePlan == SP_Arcade); }


//////////////////////////////////////////////////////////////////////////
//
// The kind there's most want of that would go in as many game cells, as deep as that, with a stair so far in.  A bank has to have a vault.
//
//////////////////////////////////////////////////////////////////////////
const SShopKind* CRoomPlanner::PickShop(int32 iCells, int32 iDeep, int32 iStair)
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
		iWant = (maiShops[i] * 1600 + mcRandom.Next(0, 1600)) / psKind->uiWeight;
		if ((psKind->uiFront == RK_RepairShop) && (mpsBuilding->eOpening == WO_Shutter) && (mePlan == SP_Shop))
		{
			iWant = 0;	//It's a garage.
		}
		if ((psKind->uiBack == RK_Booth) && (mePlan == SP_Shop))
		{
			continue;	//Its booths are cut from a strip.
		}
		if ((psKind->uiBack == RK_Vault) && (iDeep - Greater((iDeep * psKind->uiFrontShare + 50) / 100, iStair) < SHOP_FRONT_LEAST))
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
bool CRoomPlanner::IsStackShop(void) { return GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), CH_StackShop) < STACK_SHOP_CHANCE; }


const SShopKind* CRoomPlanner::PickStackShop(void)
{
	miStackShops++;
	return &gasStackShops[(miStackShops - 1) % NUM_ROWS(gasStackShops)];
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells a place is from the wall with the front door in it.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomPlanner::GetFromFront(SInt32Vec2 sDoor, int32 x, int32 y)
{
	SInt32Vec2	sIn;

	sIn = GetSideStep(GetOppositeSide(mpsLot->eFront));
	return (x - sDoor.x) * sIn.x + (y - sDoor.y) * sIn.y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::ChangeAll(uint16 uiFrom, uint16 uiTo)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			if (Get(x, y) == uiFrom)
			{
				Set(x, y, uiTo);
			}
		}
	}
}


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
// Its front is what can be got to from the street door as far in as its kind
// goes, and as far as the stair at least, so that whoever lives over it comes
// in that way too.  Each part of the rest is a back room.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PlanShop(void)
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

	sDoor = GetFrontDoor();
	iDeep = 0;
	iStair = 0;
	iCells = 0;
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			iDeep = (Get(x, y) == PC_Free) ? Greater(iDeep, GetFromFront(sDoor, x, y) + 1) : iDeep;
			iCells += (Get(x, y) == PC_Free) ? 1 : 0;
			iStair = ((Get(x, y) == PC_Way) && ((iStair == 0) || (GetFromFront(sDoor, x, y) < iStair))) ? GetFromFront(sDoor, x, y) + 1 : iStair;
		}
	}
	psKind = NULL;
	switch (mpsBuilding->eKind)
	{
	case BK_Showroom:	psKind = (mpsLot->eDealer == DL_Scooters) ? &gsScooterShop : &gsShowroom;	break;
	case BK_Stack:		psKind = PickStackShop();	break;
	default:			psKind = (mpsLot->eUse == LU_Arch) ? PickArch(iCells, iDeep, iStair) : PickShop(iCells, iDeep, iStair);	break;
	}
	iFront = Greater(Greater(iDeep * psKind->uiFrontShare / 100, iStair), SHOP_FRONT_LEAST);
	iFront = ((psKind->uiBack == RK_None) || (iDeep - iFront < SHOP_FRONT_LEAST)) ? iDeep : iFront;

	uiHome = AddHome(GetFrontHome(psKind->uiFront), 0);
	uiFront = AddRoom((ERoomKind)psKind->uiFront, uiHome);
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			if ((Get(x, y) == PC_Free) && (GetFromFront(sDoor, x, y) < iFront))
			{
				Set(x, y, PLAN_ONE);
			}
		}
	}
	if (Get(sDoor.x, sDoor.y) == PLAN_ONE)
	{
		Flood(sDoor.x, sDoor.y, PLAN_ONE, uiFront);
	}
	ChangeAll(PLAN_ONE, PC_Free);

	uiBack = CITY_NONE;
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			iPart = (Get(x, y) == PC_Free) ? Flood(x, y, PC_Free, PLAN_SEEN) : 0;
			if (iPart >= SHOP_BACK_LEAST)
			{
				uiRoom = AddRoom(((uiBack == CITY_NONE) && (psKind->uiBack != RK_None)) ? (ERoomKind)psKind->uiBack : RK_Stockroom, uiHome);
				Flood(x, y, PLAN_SEEN, uiRoom);
				uiBack = (uiBack == CITY_NONE) ? uiRoom : uiBack;
			}
		}
	}

	uiRoom = ((uiBack != CITY_NONE) && (CountCells(uiBack) >= SHOP_TOILET_LEAST)) ? uiBack : uiFront;
	if (psKind->bToilets && (CountCells(uiRoom) >= SHOP_TOILET_LEAST))
	{
		PutToilets(sDoor, uiRoom, uiFront, uiHome);
	}
	masRooms.Get(uiFront - PC_Room)->bReached = !mpsUnit->bCore;	//Its door's the street's.
}


//////////////////////////////////////////////////////////////////////////
//
// Two game cells out of a room, in the corner that has most round it that's
// not the room, and beside the way or the front if there's one that is.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PutToilets(SInt32Vec2 sDoor, uint16 uiBack, uint16 uiFront, uint16 uiHome)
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
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			for (iTurned = 0; iTurned < 2; iTurned++)
			{
				sNext.Init(x + iTurned, y + 1 - iTurned);
				if ((Get(x, y) != uiBack) || (Get(sNext.x, sNext.y) != uiBack) || (GetFromFront(sDoor, x, y) < SHOP_FRONT_LEAST))
				{
					continue;
				}
				iWorth = 1;
				for (iSide = 0; iSide < CS_Max * 2; iSide++)
				{
					sStep = GetSideStep((ECitySide)(iSide & 3));
					uiBeside = Get(((iSide < CS_Max) ? x : sNext.x) + sStep.x, ((iSide < CS_Max) ? y : sNext.y) + sStep.y);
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
		uiRoom = AddRoom(RK_Toilets, uiHome);
		Set(sBest.x, sBest.y, uiRoom);
		Set(sBestNext.x, sBestNext.y, uiRoom);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One after another along each strip, after the toilets that they share and the
// bins.  What's too narrow for one goes to those beside it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutShops(void)
{
	SPlanStrip	sStrip;
	int32		iFrom;
	int32		iWide;
	int32		iShared;	//Of the toilets and the bins.

	iShared = 0;
	while (FindNextStrip(&sStrip, SHOP_STRIP_LEAST))
	{
		for (iFrom = 0; (iFrom < sStrip.iLength) && !LeaveNarrow(&sStrip, iFrom); iFrom += iWide)
		{
			if ((iShared < 2) && (sStrip.iLength - iFrom >= 2 + SHOP_NARROWEST) && !sStrip.bCore)
			{
				iWide = 2;
				FillRoom(&sStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, AddRoom((iShared == 0) ? RK_Toilets : ((miStorey == 0) ? RK_Bins : RK_Store), CITY_NONE));
				iShared++;
				continue;
			}
			iWide = (mcRandom.Next(0, 99) < SHOP_WIDE_CHANCE) ? mcRandom.Next(7, 11) : mcRandom.Next(SHOP_NARROWEST, 5);
			iWide = FitWidth(&sStrip, iFrom, iWide, SHOP_NARROWEST);
			CutShop(&sStrip, iFrom, iWide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A karaoke's booths are side by side behind its counter.  Any other has one
// room behind, if it's deep enough.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutShop(SPlanStrip* psStrip, int32 iFrom, int32 iWide)
{
	const SShopKind*	psKind;
	uint16				uiHome;
	int32				iCells;
	int32				iDeep;
	int32				iFront;
	int32				iBooth;
	int32				i;

	iCells = 0;
	iDeep = GetDepth(psStrip, iFrom, iWide);
	for (i = iFrom; i < iFrom + iWide; i++)
	{
		iCells += psStrip->aiDepths[i];
	}
	psKind = PickShop(iCells, psStrip->bCore ? 0 : iDeep, 0);		//One by the stair has nothing behind it.
	iFront = Greater((iDeep * psKind->uiFrontShare + 50) / 100, SHOP_FRONT_LEAST);
	iFront = ((psKind->uiBack == RK_None) || (iDeep - iFront < SHOP_FRONT_LEAST) || psStrip->bCore) ? PLAN_SIDE : iFront;
	uiHome = AddHome(HK_Shop, 0);
	FillRoom(psStrip, iFrom, iFrom + iWide, 0, iFront, AddRoom((ERoomKind)psKind->uiFront, uiHome));
	if ((iFront < PLAN_SIDE) && (psKind->uiBack == RK_Booth))
	{
		for (i = 0; i < iWide; i += iBooth)
		{
			iBooth = (iWide - i <= 3) ? iWide - i : 2;
			FillRoom(psStrip, iFrom + i, iFrom + i + iBooth, iFront, PLAN_SIDE, AddRoom(RK_Booth, uiHome));
		}
	}
	else if (iFront < PLAN_SIDE)
	{
		FillRoom(psStrip, iFrom, iFrom + iWide, iFront, PLAN_SIDE, AddRoom((ERoomKind)psKind->uiBack, uiHome));
	}
}
