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
#include <string.h>
#include "RoomPlanner.h"
#include "StoreyWays.h"


#define WAY_WORTH			8		//How many more game cells a new way has to serve than it takes.
#define BESIDE_BIG			4		//How far on each side of the stair there's a corridor for them to be against.
#define RECEPTION_WIDE		4
#define RECEPTION_DEEP		3
#define LOBBY_BESIDE		1		//To each side of its doors,
#define LOBBY_WIDE			5		//but at least as wide as this.
#define LOBBY_DEEP			8		//The most it goes in, if the stairs aren't nearer.
#define MACHINE_WAY			7		//The most a way goes into a machine hall that has no stair.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStoreyWays::Init(CRoomPlanner* pcPlanner)
{
	mpcPlanner = pcPlanner;
	mpcStorey = pcPlanner->GetStorey();
}


//////////////////////////////////////////////////////////////////////////
//
// The ground storey's way starts at the front door if there's no stair.
// Round a stair it's what gets someone from the head of one flight to the
// foot of the next, by the lift, and in a stack no more than that.  Where the
// stair comes out on the roof it's all round it.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyWays::Make(void)
{
	SInt32Vec2	sCore;
	SInt32Vec2	sDoor;
	SInt32Vec2	sLanding;
	bool		bAlongX;
	int32		iMost;
	int32		iDeep;
	int32		iLong;
	int32		iFirst;
	int32		iSide;
	int32		iAlong;
	int32		x;
	int32		y;

	bAlongX = IsStairAlongX(mpcStorey->GetUnit());
	iDeep = UNIT_CORE - ((mpcStorey->GetBuilding()->eKind == BK_Stack) ? 1 : 0);
	iLong = mpcStorey->GetUnit()->iCoreLong;
	iFirst = (mpcStorey->GetUnit()->bRoofHead && (mpcStorey->GetNumber() == mpcStorey->GetUnit()->iStoreys - 1)) ? 0 : 1;
	if (mpcStorey->GetUnit()->bCore)
	{
		sCore = mpcStorey->GetInLot(GetStairCorner(mpcStorey->GetUnit()));
		sCore.Init(sCore.x - 1, sCore.y - 1);
		for (y = bAlongX ? iFirst : 0; y < (bAlongX ? iDeep : iLong); y++)
		{
			for (x = bAlongX ? 0 : iFirst; x < (bAlongX ? iLong : iDeep); x++)
			{
				Mark(SInt32Vec2(sCore.x + x, sCore.y + y));
			}
		}
	}
	if (mpcStorey->GetPlan() == SP_Shop)
	{
		return;	//Everybody comes in through it.
	}
	if (mpcStorey->GetNumber() == 0)
	{
		sDoor = mpcStorey->GetFrontDoor();
		if (!mpcStorey->GetUnit()->bCore)
		{
			Mark(sDoor);
		}
		Connect(sDoor);
		if (mpcStorey->HasLobby())
		{
			MakeLobby(sDoor);
		}
		else if (mpcStorey->IsOffices() || mpcStorey->IsShops())
		{
			MakeReception(sDoor);
		}
	}
	iMost = mpcStorey->IsWideOpen() ? BESIDE_BIG : PLAN_SIDE;
	if (mpcStorey->GetUnit()->bCore && !mpcStorey->IsHouse() && (mpcStorey->GetPlan() != SP_Squat) && (mpcStorey->GetPlan() != SP_Stack))
	{
		if (bAlongX)
		{
			Run(SInt32Vec2(sCore.x - 1, sCore.y + UNIT_CORE - 1), SInt32Vec2(-1, 0), iMost);
			Run(SInt32Vec2(sCore.x + iLong, sCore.y + UNIT_CORE - 1), SInt32Vec2(1, 0), iMost);
		}
		else
		{
			Run(SInt32Vec2(sCore.x + UNIT_CORE - 1, sCore.y - 1), SInt32Vec2(0, -1), iMost);
			Run(SInt32Vec2(sCore.x + UNIT_CORE - 1, sCore.y + iLong), SInt32Vec2(0, 1), iMost);
		}
	}
	if (mpcStorey->GetUnit()->bCore && mpcStorey->GetUnit()->bGlass)
	{
		sLanding = GetSideStep(mpcStorey->GetUnit()->eGlassSide);
		Connect(mpcStorey->GetInLot(SInt32Vec2(mpcStorey->GetUnit()->sGlass.x + sLanding.x, mpcStorey->GetUnit()->sGlass.y + sLanding.y)));
	}
	for (iSide = 0; (mpcStorey->GetNumber() == 0) && !mpcStorey->IsHouse() && !mpcStorey->IsWideOpen() && (iSide < CS_Max); iSide++)
	{
		if (mpcStorey->GetBuilding()->aiBackDoors[iSide] >= 0)
		{
			iAlong = mpcStorey->GetBuilding()->aiBackDoors[iSide] - GetStart(&mpcStorey->GetLot()->cRect, !IsAlongX(iSide));
			Connect(mpcStorey->GetInLot(GetCellInFrom(&mpcStorey->GetLot()->cRect, (ECitySide)iSide, iAlong, 0)));
		}
	}
	if (!mpcStorey->IsHouse() && !mpcStorey->IsWideOpen())
	{
		MakeOver();
	}
	while (!mpcStorey->IsWideOpen() && (mpcStorey->GetPlan() != SP_Stack) && Add(mpcStorey->GetReach()))
	{
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If it's nothing yet.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyWays::Mark(SInt32Vec2 sPlace)
{
	if (mpcStorey->Get(sPlace.x, sPlace.y) == PC_Free)
	{
		mpcStorey->Set(sPlace.x, sPlace.y, PC_Way);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To where a walkway or a bridge goes over a road from this storey.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyWays::MakeOver(void)
{
	SRoomCrossing*	psCrossing;
	size			ui;
	int32			iEnd;

	for (ui = 0; (mpcPlanner->GetCrossings() != NULL) && (ui < mpcPlanner->GetCrossings()->NumPicked()); ui++)
	{
		psCrossing = mpcPlanner->GetCrossings()->GetPicked(ui);
		for (iEnd = 0; (iEnd < 2) && (psCrossing->uiStorey == mpcStorey->GetNumber()); iEnd++)
		{
			if (mpcPlanner->GetLayout()->GetCell(psCrossing->asEnds[iEnd].x, psCrossing->asEnds[iEnd].y)->uiLot == mpcStorey->GetLotNumber())
			{
				Connect(mpcStorey->GetInLot(psCrossing->asEnds[iEnd]));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The way is wide by the front door of an office building or an arcade.  Where there's no
// stair for it to lead to it goes on in, for rooms to be beside it.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyWays::MakeReception(SInt32Vec2 sDoor)
{
	SInt32Vec2	sIn;
	int32		iLong;
	int32		iAcross;
	int32		i;

	sIn = GetSideStep(GetOppositeSide(mpcStorey->GetLot()->eFront));
	for (iAcross = 0; iAcross < RECEPTION_WIDE; iAcross++)
	{
		for (i = 0; i < RECEPTION_DEEP; i++)
		{
			Mark(SInt32Vec2(sDoor.x + sIn.x * i + abs(sIn.y) * (iAcross - 1), sDoor.y + sIn.y * i + abs(sIn.x) * (iAcross - 1)));
		}
	}
	iLong = Lesser(((sIn.x == 0) ? mpcStorey->GetLot()->cRect.GetHeight() : mpcStorey->GetLot()->cRect.GetWidth()) * 2 / 3, RECEPTION_DEEP + MACHINE_WAY);
	for (i = RECEPTION_DEEP; !mpcStorey->GetUnit()->bCore && (i < iLong) && (mpcStorey->Get(sDoor.x + sIn.x * i, sDoor.y + sIn.y * i) == PC_Free); i++)
	{
		mpcStorey->Set(sDoor.x + sIn.x * i, sDoor.y + sIn.y * i, PC_Way);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From behind all of a large building's front doors as far as the stairs and the lifts, if they're not too far in.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyWays::MakeLobby(SInt32Vec2 sDoor)
{
	SBuildingUnit*	psUnit;
	CInt32Rect		cCore;
	SInt32Vec2		sIn;
	SInt32Vec2		sAlong;
	SInt32Vec2		sPlace;
	int32			iBefore;
	int32			iAfter;
	int32			iDeep;
	int32			iAcross;
	int32			i;

	psUnit = mpcStorey->GetUnit();
	sIn = GetSideStep(GetOppositeSide(mpcStorey->GetLot()->eFront));
	sAlong = GetSideAlong(mpcStorey->GetLot()->eFront);
	iBefore = psUnit->iDoorsBefore + LOBBY_BESIDE;
	iAfter = Greater(psUnit->iDoorsAfter + LOBBY_BESIDE, LOBBY_WIDE - 1 - iBefore);
	cCore = GetCoreRect(psUnit);
	sPlace = mpcStorey->GetInLot(SInt32Vec2(cCore.GetLeft(), cCore.GetTop()));
	iDeep = (sIn.x != 0) ? ((sIn.x > 0) ? sPlace.x - sDoor.x : sDoor.x - sPlace.x - cCore.GetWidth() + 1) : ((sIn.y > 0) ? sPlace.y - sDoor.y : sDoor.y - sPlace.y - cCore.GetHeight() + 1);
	iDeep = Lesser(Greater(iDeep, RECEPTION_DEEP), LOBBY_DEEP);
	for (iAcross = -iBefore; iAcross <= iAfter; iAcross++)
	{
		for (i = 0; i < iDeep; i++)
		{
			sPlace.Init(sDoor.x + sIn.x * i + sAlong.x * iAcross, sDoor.y + sIn.y * i + sAlong.y * iAcross);
			if (mpcStorey->Get(sPlace.x, sPlace.y) != PC_Free)
			{
				if (mpcStorey->Get(sPlace.x, sPlace.y) != PC_Way)
				{
					break;		//What's behind it would be by itself.
				}
				continue;
			}
			mpcStorey->Set(sPlace.x, sPlace.y, PC_Way);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Makes a way from a place to the nearest there is, with one corner at
// most if it can.  False if there's none to be got to.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyWays::Connect(SInt32Vec2 sTo)
{
	int32	aiFrom[PLAN_SIDE * PLAN_SIDE];
	int32	aiNext[PLAN_SIDE * PLAN_SIDE];
	SInt32Vec2	sStep;
	int32	iNext;
	int32	iLast;
	int32	iPlace;
	int32	iSide;
	int32	iTurn;
	int32	iAt;
	int32	x;
	int32	y;

	if (mpcStorey->Get(sTo.x, sTo.y) != PC_Free)
	{
		return mpcStorey->Get(sTo.x, sTo.y) == PC_Way;
	}

	//From the place outwards, each cell going on in the direction it was got to from before it turns.
	memset(aiFrom, 0xff, sizeof(aiFrom));
	aiNext[0] = sTo.y * PLAN_SIDE + sTo.x;
	aiFrom[aiNext[0]] = aiNext[0];
	iLast = 1;
	for (iNext = 0; iNext < iLast; iNext++)
	{
		iAt = aiNext[iNext];
		x = iAt % PLAN_SIDE;
		y = iAt / PLAN_SIDE;
		if (mpcStorey->Get(x, y) == PC_Way)
		{
			while (aiFrom[iAt] != iAt)
			{
				iAt = aiFrom[iAt];
				mpcStorey->Set(iAt % PLAN_SIDE, iAt / PLAN_SIDE, PC_Way);
			}
			return true;
		}
		iTurn = 0;
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			iTurn = (aiFrom[iAt] == iAt - sStep.y * PLAN_SIDE - sStep.x) ? iSide : iTurn;
		}
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)((iTurn + iSide) & 3));
			iPlace = iAt + sStep.y * PLAN_SIDE + sStep.x;
			if (((mpcStorey->Get(x + sStep.x, y + sStep.y) == PC_Free) || (mpcStorey->Get(x + sStep.x, y + sStep.y) == PC_Way)) && (aiFrom[iPlace] == -1))
			{
				aiFrom[iPlace] = iAt;
				aiNext[iLast] = iPlace;
				iLast++;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Straight on as far as there's anything, but no more than iMost.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyWays::Run(SInt32Vec2 sFrom, SInt32Vec2 sStep, int32 iMost)
{
	int32	i;

	for (i = 0; (i < iMost) && (mpcStorey->Get(sFrom.x, sFrom.y) == PC_Free); i++)
	{
		mpcStorey->Set(sFrom.x, sFrom.y, PC_Way);
		sFrom.Init(sFrom.x + sStep.x, sFrom.y + sStep.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a way straight in front of a place, any side of it.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyWays::IsNear(int32 x, int32 y, int32 iReach)
{
	SInt32Vec2	sStep;
	int32		iSide;
	int32		i;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		for (i = 1; (i < iReach) && (mpcStorey->Get(x + sStep.x * i, y + sStep.y * i) == PC_Free); i++)
		{
		}
		if (mpcStorey->Get(x + sStep.x * i, y + sStep.y * i) == PC_Way)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How many places beside a new way's cell have no other near them.
//
//////////////////////////////////////////////////////////////////////////
int32 CStoreyWays::CountNear(SInt32Vec2 sWay, SInt32Vec2 sStep, int32 iReach)
{
	SInt32Vec2	sSide;
	int32		iCount;
	int32		iSide;
	int32		i;

	iCount = 0;
	for (iSide = -1; iSide <= 1; iSide += 2)
	{
		sSide.Init(sStep.y * iSide, sStep.x * iSide);
		for (i = 1; (i <= iReach) && (mpcStorey->Get(sWay.x + sSide.x * i, sWay.y + sSide.y * i) == PC_Free); i++)
		{
			iCount += IsNear(sWay.x + sSide.x * i, sWay.y + sSide.y * i, iReach) ? 0 : 1;
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The straight way off those there are that's nearest to the most that has
// none near it, as far as it's any use.  False if none is worth it.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyWays::Add(int32 iReach)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sFrom;
	SInt32Vec2	sBest;
	SInt32Vec2	sBestStep;
	int32		iBest;
	int32		iBestLength;
	int32		iServed;
	int32		iNear;
	int32		iSide;
	int32		i;
	int32		x;
	int32		y;

	iBest = WAY_WORTH - 1;
	iBestLength = 0;
	sBest.Init(0, 0);
	sBestStep.Init(0, 0);
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			for (iSide = 0; (iSide < CS_Max) && (mpcStorey->Get(x, y) == PC_Way); iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				iServed = 0;
				for (i = 1; mpcStorey->Get(x + sStep.x * i, y + sStep.y * i) == PC_Free; i++)
				{
					sFrom.Init(x + sStep.x * i, y + sStep.y * i);
					iNear = CountNear(sFrom, sStep, iReach);
					iServed += iNear;
					if ((iNear > 0) && (iServed - i > iBest))
					{
						iBest = iServed - i;
						iBestLength = i;
						sBest.Init(x, y);
						sBestStep = sStep;
					}
				}
			}
		}
	}
	for (i = 1; i <= iBestLength; i++)
	{
		mpcStorey->Set(sBest.x + sBestStep.x * i, sBest.y + sBestStep.y * i, PC_Way);
	}
	return iBestLength > 0;
}

