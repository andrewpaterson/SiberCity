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
#include "TableRows.h"
#include "RoomPlanner.h"
#include "RoomDivider.h"


#define PART_NARROWEST		3		//Game cells that each part is across at least, the way the room's cut.
#define PART_LEAST_SHARE	3		//A part that's less than one in this many of the kind's most goes to the part beside it,
#define PART_LEAST			6		//or less than this many game cells.
#define CUT_SNAP			2		//Lines either way that a cut is moved, to where the room gets wider or narrower,
#define CUT_STEP_LEAST		2		//by this many game cells at least,
#define CUT_SNAP_SHARE		3		//if that takes no more than one in this many of a slab's game cells from it.
#define SLIVER_LONGEST		1		//Game cells of a slab in a line that go to the slab beside them.
#define STUDIO_MOST			24		//Game cells of a studio that's all one room: a bigger one has a bedroom.
#define STUDIO_SLABS		3		//A bedroom is about one in this many of it.
#define BEDROOM_MOST		20		//Game cells.
#define BEDROOM_WINDOW		1000	//What a window to the outside is worth to where the bedroom is, and
#define BEDROOM_WAY			20		//what each side that it has against the way takes from that.
#define SLAB_NONE			INT16_MIN


//A kind of room, and how many game cells one of it has at most.
struct SRoomMost
{
	uint8	uiRoom;		//ERoomKind.
	uint16	uiMost;
};


//What a room of each of these has for the most part doesn't go by how big it is, so that one that's far bigger is nearly bare.  Each was
//measured over seven towns: the most is about the size that the floor is still as full as the kind's rooms usually are.  A kind that's
//filled in rows, as a factory's floor and a warehouse are, is as full however big it is and isn't here, and nor are the rooms of flats
//and houses, which are the home cutter's to lay out.  A studio isn't one either: it's made into two rooms of other kinds (CutBedroom).
static const SRoomMost	gasRoomMosts[] =
{
	{RK_Squat,		64},
	{RK_Turbines,	160},
	{RK_Changing,	32},
	{RK_Baths,		40},
	{RK_Clinic,		20},
	{RK_Surgery,	24},
	{RK_Bank,		64},
	{RK_Vault,		32},
	{RK_Karaoke,	24},
	{RK_Games,		96},
	{RK_Workshop,	64},
	{RK_Office,		24},
	{RK_Agency,		24},
};


//////////////////////////////////////////////////////////////////////////
//
// How many game cells a room of a kind has at most, or 0 if it may be any size.
//
//////////////////////////////////////////////////////////////////////////
int32 GetRoomMost(uint8 uiKind)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasRoomMosts); ui++)
	{
		if (gasRoomMosts[ui].uiRoom == uiKind)
		{
			return gasRoomMosts[ui].uiMost;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomDivider::Init(CRoomPlanner* pcPlanner)
{
	mpcPlanner = pcPlanner;
	mpcStorey = pcPlanner->GetStorey();
	miParts = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Every room of the storey that's some firm's or home's and over its kind's most.  A part that's still over it, as it may be where the
// room wasn't a rectangle, is divided in its turn: the parts of a room come straight after it.  A room that's everybody's is left, as
// each of those has to be beside the way.
//
//////////////////////////////////////////////////////////////////////////
void CRoomDivider::Divide(void)
{
	SPlanRoom*	psRoom;
	size		ui;
	int32		iMost;
	int32		iTries;

	iTries = 0;
	ui = 0;
	while (ui < mpcStorey->GetRooms()->NumElements())
	{
		if (IsBigStudio((uint16)(PC_Room + ui)))
		{
			CutBedroom((uint16)(PC_Room + ui));
		}
		psRoom = mpcStorey->GetRooms()->Get(ui);
		iMost = GetRoomMost(psRoom->uiKind);
		if ((iMost != 0) && (psRoom->uiHome != CITY_NONE) && (iTries < DIVIDER_PARTS_MOST) && (mpcStorey->CountCells((uint16)(PC_Room + ui)) > iMost) && DivideRoom((uint16)(PC_Room + ui), iMost))
		{
			iTries++;	//What's left of it may still be over.
		}
		else
		{
			iTries = 0;
			ui++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if it can't be: it's too narrow for two parts.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomDivider::DivideRoom(uint16 uiCell, int32 iMost)
{
	SPlanRoom	sRoom;
	int32		iCells;
	int32		iFirst;
	int32		iPart;
	int32		x;
	int32		y;

	iCells = mpcStorey->CountCells(uiCell);
	CutAcross(uiCell, Lesser((iCells + iMost - 1) / iMost, DIVIDER_PARTS_MOST));
	FindParts();
	while (JoinSmallest(Greater(iMost / PART_LEAST_SHARE, PART_LEAST)))
	{
	}
	if (miParts < 2)
	{
		return false;
	}

	//The part with the door from the street, or the first of them, is still the room: the rest are new ones after it.
	iFirst = FindFirstPart(uiCell);
	sRoom = *mpcStorey->GetRooms()->Get(uiCell - PC_Room);
	sRoom.bReached = false;
	for (iPart = 1; iPart < miParts; iPart++)
	{
		mpcStorey->AddRoomAfter(uiCell, &sRoom);
	}
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			iPart = GetPart(x, y);
			if ((iPart >= 0) && (iPart != iFirst))
			{
				mpcStorey->Set(x, y, (uint16)(uiCell + 1 + ((iPart < iFirst) ? iPart : (iPart - 1))));
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoomDivider::IsBigStudio(uint16 uiCell)
{
	SPlanRoom*	psRoom;

	psRoom = mpcStorey->GetRooms()->Get(uiCell - PC_Room);
	return (psRoom->uiKind == RK_Studio) && (psRoom->uiHome != CITY_NONE) && (mpcPlanner->GetCityRooms()->GetHome(psRoom->uiHome)->uiKind == HK_Studio) && (mpcStorey->CountCells(uiCell) > STUDIO_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the parts that a studio's cut into is its bedroom, and all the others are still one room, with its kitchen.  It stays a studio if
// there's none that would do.
//
//////////////////////////////////////////////////////////////////////////
void CRoomDivider::CutBedroom(uint16 uiCell)
{
	SPlanRoom	sRoom;
	int32		iBedroom;
	int32		x;
	int32		y;

	CutAcross(uiCell, STUDIO_SLABS);
	FindParts();
	while (JoinSmallest(PART_LEAST))
	{
	}
	iBedroom = FindBedroom(uiCell);
	if (iBedroom == -1)
	{
		return;
	}
	mpcStorey->GetRooms()->Get(uiCell - PC_Room)->uiKind = RK_OpenPlan;
	sRoom = *mpcStorey->GetRooms()->Get(uiCell - PC_Room);
	sRoom.uiKind = RK_Bedroom;
	sRoom.bReached = false;
	mpcStorey->AddRoomAfter(uiCell, &sRoom);
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			if (GetPart(x, y) == iBedroom)
			{
				mpcStorey->Set(x, y, (uint16)(uiCell + 1));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The best of the parts, or -1 if there's none.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomDivider::FindBedroom(uint16 uiCell)
{
	int32	iPart;
	int32	iBest;
	int32	iWorth;
	int32	iMost;

	iBest = -1;
	iMost = INT32_MIN;
	for (iPart = 0; iPart < miParts; iPart++)
	{
		if ((miParts < 2) || (maiCells[iPart] > BEDROOM_MOST) || !IsRestJoined(iPart))
		{
			continue;
		}
		iWorth = GetBedroomWorth(uiCell, iPart);
		if (iWorth > iMost)
		{
			iMost = iWorth;
			iBest = iPart;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// One with a window, away from the way, that leaves about two in three of the studio.  INT32_MIN if the rest would have no side against the
// way and this has, as whoever comes in would come into the bedroom.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomDivider::GetBedroomWorth(uint16 uiCell, int32 iPart)
{
	SInt32Vec2	sStep;
	uint16		uiBeside;
	int32		iSide;
	int32		iWays;		//Sides of this part against the way,
	int32		iOthers;	//and of the rest.
	int32		x;
	int32		y;
	bool		bWindow;

	iWays = 0;
	iOthers = 0;
	bWindow = false;
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			for (iSide = 0; (iSide < CS_Max) && (GetPart(x, y) >= 0); iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				uiBeside = mpcStorey->Get(x + sStep.x, y + sStep.y);
				iWays += ((uiBeside == PC_Way) && (GetPart(x, y) == iPart)) ? 1 : 0;
				iOthers += ((uiBeside == PC_Way) && (GetPart(x, y) != iPart)) ? 1 : 0;
				bWindow = bWindow || ((uiBeside == PC_Outside) && (GetPart(x, y) == iPart));
			}
		}
	}
	if ((iWays > 0) && (iOthers == 0))
	{
		return INT32_MIN;
	}
	return (bWindow ? BEDROOM_WINDOW : 0) - iWays * BEDROOM_WAY - abs(maiCells[iPart] * STUDIO_SLABS - mpcStorey->CountCells(uiCell));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all the other parts are beside each other without it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomDivider::IsRestJoined(int32 iPart)
{
	SInt32Vec2	sStep;
	uint32		uiJoined;		//A bit for each part that's been got to.
	int32		iOther;
	int32		iSide;
	int32		iJoined;
	int32		x;
	int32		y;
	bool		bMore;

	uiJoined = 1u << ((iPart == 0) ? 1 : 0);
	do
	{
		bMore = false;
		for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
			{
				for (iSide = 0; (iSide < CS_Max) && (GetPart(x, y) >= 0) && ((uiJoined >> GetPart(x, y)) & 1); iSide++)
				{
					sStep = GetSideStep((ECitySide)iSide);
					iOther = GetPart(x + sStep.x, y + sStep.y);
					if ((iOther >= 0) && (iOther != iPart) && !((uiJoined >> iOther) & 1))
					{
						uiJoined |= 1u << iOther;
						bMore = true;
					}
				}
			}
		}
	}
	while (bMore);

	iJoined = 0;
	for (iOther = 0; iOther < miParts; iOther++)
	{
		iJoined += ((uiJoined >> iOther) & 1) ? 1 : 0;
	}
	return iJoined == miParts - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Marks each of the room's game cells with the slab it's in, as -1 less its number: so many slabs across the longer side of all the room,
// each with about as many game cells as the next and no narrower than a part may be.
//
//////////////////////////////////////////////////////////////////////////
void CRoomDivider::CutAcross(uint16 uiCell, int32 iSlabs)
{
	int32	aiCuts[DIVIDER_PARTS_MOST + 1];		//The line that each slab begins at, and where the last ends.
	int32	iSlab;
	int32	iAlong;
	int32	x;
	int32	y;

	Measure(uiCell);
	iSlabs = Greater(Lesser(iSlabs, (miFullTo - miFullFrom) / PART_NARROWEST), 1);
	FindCuts(aiCuts, iSlabs);
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			maiParts[y * PLAN_SIDE + x] = SLAB_NONE;
			if (mpcStorey->Get(x, y) == uiCell)
			{
				iAlong = mbAlongX ? (x - msFirst.x) : (y - msFirst.y);
				for (iSlab = 0; aiCuts[iSlab + 1] <= iAlong; iSlab++)
				{
				}
				maiParts[y * PLAN_SIDE + x] = (int16)(-1 - iSlab);
			}
		}
	}
	JoinSlivers();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the room is, which way it's longer, and how many game cells of it there are in each line across that.
//
//////////////////////////////////////////////////////////////////////////
void CRoomDivider::Measure(uint16 uiCell)
{
	SInt32Vec2	sEnd;
	int32		iWidest;
	int32		i;
	int32		x;
	int32		y;

	msFirst.Init(PLAN_SIDE, PLAN_SIDE);
	sEnd.Init(0, 0);
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			if (mpcStorey->Get(x, y) == uiCell)
			{
				msFirst.Init(Lesser(msFirst.x, x), Lesser(msFirst.y, y));
				sEnd.Init(Greater(sEnd.x, x + 1), Greater(sEnd.y, y + 1));
			}
		}
	}
	mbAlongX = sEnd.x - msFirst.x >= sEnd.y - msFirst.y;
	miLength = mbAlongX ? (sEnd.x - msFirst.x) : (sEnd.y - msFirst.y);
	miCells = 0;
	memset(maiAlong, 0, sizeof(maiAlong));
	for (y = msFirst.y; y < sEnd.y; y++)
	{
		for (x = msFirst.x; x < sEnd.x; x++)
		{
			if (mpcStorey->Get(x, y) == uiCell)
			{
				maiAlong[mbAlongX ? (x - msFirst.x) : (y - msFirst.y)]++;
				miCells++;
			}
		}
	}

	//A line at either end with less than half of what the widest has is no width for a part: a few game cells beside the stair.
	iWidest = 0;
	for (i = 0; i < miLength; i++)
	{
		iWidest = Greater(iWidest, maiAlong[i]);
	}
	for (miFullFrom = 0; maiAlong[miFullFrom] * 2 < iWidest; miFullFrom++)
	{
	}
	for (miFullTo = miLength; maiAlong[miFullTo - 1] * 2 < iWidest; miFullTo--)
	{
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where each slab begins.  A slab ends where it has its share of the room, or a line or two from that where the room gets wider or
// narrower, as it does at the stair: a wall that goes on from the stair's is straight, and leaves no strip beside it.  It isn't moved
// where that would leave a slab with little of its share, as it would where the room is on both sides of the stair.
//
//////////////////////////////////////////////////////////////////////////
void CRoomDivider::FindCuts(int32* paiCuts, int32 iSlabs)
{
	int32	aiBefore[PLAN_SIDE + 1];	//How many of the room's game cells are before each line.
	int32	iSlab;
	int32	iCut;
	int32	iBest;
	int32	iStep;
	int32	i;

	aiBefore[0] = 0;
	for (i = 0; i < miLength; i++)
	{
		aiBefore[i + 1] = aiBefore[i] + maiAlong[i];
	}
	paiCuts[0] = 0;
	iSlab = 1;
	for (i = 0; (i < miLength) && (iSlab < iSlabs); i++)
	{
		if ((aiBefore[i] + maiAlong[i] / 2) * iSlabs >= miCells * iSlab)
		{
			iBest = IsCut(i, paiCuts[iSlab - 1], iSlabs - iSlab) ? i : -1;
			iStep = CUT_STEP_LEAST - 1;
			for (iCut = i - CUT_SNAP; iCut <= i + CUT_SNAP; iCut++)
			{
				if (IsCut(iCut, paiCuts[iSlab - 1], iSlabs - iSlab) && (abs(maiAlong[iCut] - maiAlong[iCut - 1]) > iStep) && (abs(aiBefore[iCut] - aiBefore[i]) * iSlabs * CUT_SNAP_SHARE <= miCells))
				{
					iStep = abs(maiAlong[iCut] - maiAlong[iCut - 1]);
					iBest = iCut;
				}
			}
			if (iBest != -1)
			{
				paiCuts[iSlab] = iBest;
				iSlab++;
			}
		}
	}
	for (i = iSlab; i <= DIVIDER_PARTS_MOST; i++)
	{
		paiCuts[i] = PLAN_SIDE;		//The last slab goes on to the room's end.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a slab may begin at a line: it leaves the one before it wide enough, and width enough for those that are still to come.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomDivider::IsCut(int32 iCut, int32 iLast, int32 iSlabsLeft) { return (iCut - Greater(iLast, miFullFrom) >= PART_NARROWEST) && (miFullTo - iCut >= PART_NARROWEST * iSlabsLeft); }


//////////////////////////////////////////////////////////////////////////
//
// A single game cell of a slab in a line along the room, with another slab's beside it, is that one's: a row of them would be a strip
// too narrow to be any use, such as is left beside the stair where the wall doesn't go on from the stair's own.
//
//////////////////////////////////////////////////////////////////////////
void CRoomDivider::JoinSlivers(void)
{
	SInt32Vec2	sAlong;
	SInt32Vec2	sAt;
	int16		iSlab;
	int16		iBefore;	//The slab of the run before this one in the line, or SLAB_NONE if there's none right beside it.
	int16		iAfter;
	int32		iLine;
	int32		iRun;		//How long it is.
	int32		iBeforeRun;
	int32		i;
	int32		iFrom;
	bool		bToBefore;

	sAlong.Init(mbAlongX ? 1 : 0, mbAlongX ? 0 : 1);
	for (iLine = 0; iLine < PLAN_SIDE; iLine++)
	{
		iBefore = SLAB_NONE;
		iBeforeRun = 0;
		for (iFrom = 0; iFrom < miLength; iFrom += iRun)
		{
			sAt.Init(mbAlongX ? (msFirst.x + iFrom) : iLine, mbAlongX ? iLine : (msFirst.y + iFrom));
			iSlab = GetPart(sAt.x, sAt.y);
			for (iRun = 1; (iFrom + iRun < miLength) && (GetPart(sAt.x + sAlong.x * iRun, sAt.y + sAlong.y * iRun) == iSlab); iRun++)
			{
			}
			iAfter = (iFrom + iRun < miLength) ? GetPart(sAt.x + sAlong.x * iRun, sAt.y + sAlong.y * iRun) : (int16)SLAB_NONE;
			bToBefore = (iBefore != SLAB_NONE) && ((iAfter == SLAB_NONE) || (iBeforeRun > SLIVER_LONGEST));
			if ((iSlab != SLAB_NONE) && (iRun <= SLIVER_LONGEST) && ((iBefore != SLAB_NONE) || (iAfter != SLAB_NONE)))
			{
				iSlab = bToBefore ? iBefore : iAfter;
				for (i = 0; i < iRun; i++)
				{
					maiParts[(sAt.y + sAlong.y * i) * PLAN_SIDE + sAt.x + sAlong.x * i] = iSlab;
				}
			}
			iBeforeRun = (iSlab == iBefore) ? (iBeforeRun + iRun) : iRun;
			iBefore = iSlab;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A part is all of a slab that's joined together.
//
//////////////////////////////////////////////////////////////////////////
void CRoomDivider::FindParts(void)
{
	int32	x;
	int32	y;

	miParts = 0;
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			if ((maiParts[y * PLAN_SIDE + x] < 0) && (maiParts[y * PLAN_SIDE + x] != SLAB_NONE))
			{
				maiCells[miParts] = 0;
				FillPart(x, y, maiParts[y * PLAN_SIDE + x], (int16)miParts);
				miParts++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From a place, and counted.
//
//////////////////////////////////////////////////////////////////////////
void CRoomDivider::FillPart(int32 x, int32 y, int16 iSlab, int16 iPart)
{
	int32		aiNext[PLAN_SIDE * PLAN_SIDE];
	SInt32Vec2	sStep;
	int32		iNext;
	int32		iLast;
	int32		iSide;

	aiNext[0] = y * PLAN_SIDE + x;
	maiParts[y * PLAN_SIDE + x] = iPart;
	iLast = 1;
	for (iNext = 0; iNext < iLast; iNext++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			x = aiNext[iNext] % PLAN_SIDE + sStep.x;
			y = aiNext[iNext] / PLAN_SIDE + sStep.y;
			if (GetPart(x, y) == iSlab)
			{
				maiParts[y * PLAN_SIDE + x] = iPart;
				aiNext[iLast] = y * PLAN_SIDE + x;
				iLast++;
			}
		}
	}
	maiCells[iPart] += iLast;
}


//////////////////////////////////////////////////////////////////////////
//
// Which part a place is of, a slab that isn't a part yet, or SLAB_NONE if it isn't of the room or the lot.
//
//////////////////////////////////////////////////////////////////////////
int16 CRoomDivider::GetPart(int32 x, int32 y)
{
	if ((x < 0) || (y < 0) || (x >= mpcStorey->GetLot()->cRect.GetWidth()) || (y >= mpcStorey->GetLot()->cRect.GetHeight()))
	{
		return SLAB_NONE;
	}
	return maiParts[y * PLAN_SIDE + x];
}


//////////////////////////////////////////////////////////////////////////
//
// The smallest part, if it's too small to be a room, goes to the part that it has the most sides against, and the last part takes its
// number.  False if none is too small, or there's only one.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomDivider::JoinSmallest(int32 iLeast)
{
	int32		aiBeside[PLAN_SIDE * PLAN_SIDE];	//How many sides it has against each other part.
	SInt32Vec2	sStep;
	int32		iSmallest;
	int32		iBest;
	int32		iPart;
	int32		iSide;
	int32		x;
	int32		y;

	iSmallest = 0;
	for (iPart = 1; iPart < miParts; iPart++)
	{
		iSmallest = (maiCells[iPart] < maiCells[iSmallest]) ? iPart : iSmallest;
	}
	if ((miParts < 2) || (maiCells[iSmallest] >= iLeast))
	{
		return false;
	}
	memset(aiBeside, 0, sizeof(int32) * miParts);
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			for (iSide = 0; (iSide < CS_Max) && (GetPart(x, y) == iSmallest); iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				iPart = GetPart(x + sStep.x, y + sStep.y);
				if ((iPart >= 0) && (iPart != iSmallest))
				{
					aiBeside[iPart]++;
				}
			}
		}
	}
	iBest = -1;
	for (iPart = 0; iPart < miParts; iPart++)
	{
		iBest = ((aiBeside[iPart] > 0) && ((iBest == -1) || (aiBeside[iPart] > aiBeside[iBest]))) ? iPart : iBest;
	}
	if (iBest == -1)
	{
		return false;	//It can't be: the room's all joined together.
	}
	maiCells[iBest] += maiCells[iSmallest];
	maiCells[iSmallest] = maiCells[miParts - 1];
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			iPart = GetPart(x, y);
			if (iPart == iSmallest)
			{
				maiParts[y * PLAN_SIDE + x] = (int16)((iBest == miParts - 1) ? iSmallest : iBest);
			}
			else if (iPart == miParts - 1)
			{
				maiParts[y * PLAN_SIDE + x] = (int16)iSmallest;
			}
		}
	}
	miParts--;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The part that stays the room it was: the one with the storey's front door in it, which a shop's front is come into by, or the first.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomDivider::FindFirstPart(uint16 uiCell)
{
	SInt32Vec2	sDoor;

	if (mpcStorey->GetNumber() != 0)
	{
		return 0;
	}
	sDoor = mpcStorey->GetFrontDoor();
	return ((mpcStorey->Get(sDoor.x, sDoor.y) == uiCell) && (GetPart(sDoor.x, sDoor.y) >= 0)) ? GetPart(sDoor.x, sDoor.y) : 0;
}

