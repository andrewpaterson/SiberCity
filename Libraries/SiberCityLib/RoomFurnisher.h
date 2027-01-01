/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ROOM_FURNISHER_H__
#define __ROOM_FURNISHER_H__
#include "BaseLib/StdRandom.h"
#include "SupportLib/Int32Rect.h"
#include "CityThreads.h"
#include "RoomFloor.h"
#include "RoomFurnishings.h"


#define THING_CELLS		4		//Game cells that a thing's in at most.
#define WALK_BY				3		//Fine cells: a gap wide enough to walk through.
#define WORTH_BY_CHANCE		60		//At most, between places that are as good.


//Something that's been put in the room being furnished.
struct SFurnished
{
	uint16			uiProp;
	uint16			uiThing;	//The first prop of all that it's a part of, or the same.
	uint8			uiTurn;		//The side its back is to.
	bool			bUsed;		//Someone has to be able to get to it.
	SInt32Vec2		sCorner;	//In the city's fine cells.
	SInt32Vec2		sSize;
};


//Somewhere a thing might go.
struct SFurnishPlace
{
	SInt32Vec2		sCorner;
	uint8			uiTurn;
	int32			iWorth;
	SInt32Vec2		sShift;		//How far all of a thing that's in more game cells than one is from where it's made to be.
};


//Something that's to be put in the city, as CCityGrid::AddProp wants it.
struct SRoomProp
{
	SInt32Vec3		sCell;		//Its game cell and its level.
	SInt32Vec3		sFine;
	uint16			uiProp;		//Its design.
	uint8			uiTurn;
};


//Puts what people live with in the rooms of the buildings that are divided: what each kind of home and of room has, as
//much of it as there's room for.  Wherever something goes, every door of the room can still be walked to from the others and
//everything in it that's used can be got to.
//
//No room's depends on another's, so the city's threads share them out.  Each has a furnisher of its own, that only says what's to
//be put in the city, and it's all put there afterwards in the order of the homes and the rooms.
//
//Beds are first, and a home is for as many as have one: SCityHome::uiBeds is a wish before this and a count after.
class CRoomFurnisher
{
protected:
	CCityGrid*						mpcGrid;
	CCityRooms*						mpcRooms;
	CRoomFloor						mcFloor;
	CRandom							mcRandom;		//Each room's is by its place.
	CArrayTemplate<SFurnished>		masThings;		//The room's.
	SFurnished						masAt[THING_CELLS];		//The last of them that isn't a seat, a game cell of it each,
	int32							miAt;			//and how many of those it has.
	CArrayTemplate<SFurnishPlace>	masPlaces;		//Where the next may go, the best first.
	int32							miLine;			//Which of the room's things the next in a line goes on from, or -1 to begin one,
	int32							miLineStep;		//and how many fine cells along it's best.
	int32							miLast;			//Which of them is the first prop of what was put last.
	uint16							muiCounter;		//What people last had to wait at, or PR_Max.
	CArrayTemplate<CInt32Rect>		macClear;		//Game cells that nothing's to stand on.
	CArrayTemplate<SRoomProp>		masProps;		//What the city's to have, of every room that this furnisher does.
	size							muiRoomProp;	//The first of them that's the room's.
	size							muiThings;		//All that have been put.

public:
	void			Init(CCityGrid* pcGrid, CCityRooms* pcRooms);
	void			Kill(void);

	void			FurnishAll(CCityThreads* pcThreads);
	size			NumThings(void) const;

protected:
	static void		ShareRooms(void* pvShare, size uiFrom, size uiEnd);
	void			FurnishPart(size uiPart);
	void			PutInCity(size uiFrom, size uiEnd);
	void			PutUnderStairs(void);
	bool			PutUnderStair(SInt32Vec2 sCell, ECitySide eBack, uint16 uiProp);
	void			FurnishHome(size uiHome);
	void			Furnish(size uiRoom, int32 iBeds, int32* piPut);
	uint8			GetHomeKind(SCityRoom* psRoom);
	int32			PutBeds(int32 iBeds);
	int32			PutPods(void);
	int32			PutPodRows(SInt32Vec2 sAcross, bool bPut);
	bool			PutPod(int32 x, int32 y, uint8 uiTurn, bool bPut);
	bool			IsPodPlace(int32 x, int32 y, uint8 uiTurn, int32 iAisle);
	bool			PutBed(uint16 uiProp);
	void			PutPlinths(void);
	int32			GetPlinthWorth(int32 x, int32 y, bool bAlongX);
	bool			PutPlinth(int32 x, int32 y, bool bAlongX);
	void			AddShownCar(int32 x, int32 y, bool bAlongX);
	void			PutKind(const SFurnishing* psKind);
	bool			PutOne(uint16 uiProp, EFurnishing eHow, bool bUsed);
	void			PutSeats(uint16 uiProp, int32 iMost, bool bAcross);
	void			PutLoanDesk(void);
	bool			PutSeat(uint16 uiProp, SFurnished* psAt, int32 iSide, int32 iAlong = 0);
	void			KeepLast(uint16 uiProp);
	void			PutRows(uint16 uiProp, int32 iShare, bool bDesks);
	void			PutRowCell(uint16 uiProp, int32 x, int32 y, uint8 uiTurn, bool bDesks);
	SInt32Vec2	GetRowCorner(uint16 uiProp, SInt32Vec2 sCell, uint8 uiTurn, bool bDesks, int32 iAlong);
	bool			IsStretchFree(uint16 uiProp, SInt32Vec2 sFrom, uint8 uiTurn, bool bDesks);
	uint8			GetRowTurn(SCityRoom* psRoom);

	void			FindPlaces(uint16 uiProp, EFurnishing eHow);
	void			FindWallPlaces(uint16 uiProp, EFurnishing eHow, int32 x, int32 y, ECitySide eSide);
	void			FindLongWallPlaces(uint16 uiProp, EFurnishing eHow, int32 x, int32 y, ECitySide eSide);
	void			FindMiddlePlaces(uint16 uiProp, EFurnishing eHow, int32 x, int32 y);
	void			AddPlace(SInt32Vec2 sCorner, uint8 uiTurn, int32 iWorth);
	void			AddPlace(SFurnishPlace* psPlace);
	int32			GetWorth(uint16 uiProp, EFurnishing eHow, SInt32Vec2 sCorner, uint8 uiTurn);
	int32			CountEnds(SInt32Vec2 sCorner, SInt32Vec2 sSize, uint8 uiTurn);
	int32			GetOpenWorth(int32 x, int32 y);
	int32			GetLineWorth(uint16 uiProp, SInt32Vec2 sCorner, uint8 uiTurn);
	int32			GetBedsideWorth(uint16 uiProp, SInt32Vec2 sCorner, uint8 uiTurn);
	SFurnished*		FindLast(uint16 uiProp);
	bool			TryPlace(uint16 uiProp, bool bUsed, SFurnishPlace* psPlace);
	int32			MakeParts(SFurnished* pasDest, uint16 uiProp, bool bUsed, const SFurnishPlace* psPlace);
	bool			PutParts(SFurnished* pasParts, int32 iParts);
	void			AddParts(const SFurnished* pasParts, int32 iParts, uint16 uiProp);
	void			Mark(SFurnished* psThing, bool bThere);
	bool			CanFit(SFurnished* psThing);
	bool			CanPut(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner);
	bool			IsAllReached(SInt32Vec2 sCorner, SInt32Vec2 sSize);
	bool			IsThingReached(SFurnished* psThing);
	bool			IsSideReached(SFurnished* psThing, int32 iSide, bool bAllAlong = false);

	bool			IsWallAt(int32 x, int32 y, ECitySide eSide);
	bool			IsBarsAt(int32 x, int32 y, ECitySide eSide);
	bool			IsHungUp(uint16 uiProp);
	bool			IsStripFilled(int32 x, int32 y, ECitySide eSide);
	bool			FindWayIn(SInt32Vec2* psCell, ECitySide* peSide);
	SInt32Vec2		GetBayCell(ECitySide eWayIn, int32 iFar, int32 iAcross);
	void			PutBays(uint16 uiProp, int32 iMost);
	int32			PutBayRow(uint16 uiProp, ECitySide eWayIn, int32 iWayIn, int32 iFar, int32 iMost, bool bPut);
	void			KeepClear(SInt32Vec2 sOne, SInt32Vec2 sOther);
	void			KeepVaultClear(void);
	bool			IsKeptClear(int32 x, int32 y);
	int32			GetBayWorth(uint16 uiProp, SInt32Vec2 sCorner);
	void			FindQueuePlaces(uint16 uiProp);
	void			FindScreenPlaces(uint16 uiProp);
	void			FindArmPlaces(uint16 uiProp);
	void			FindKitchenPlaces(uint16 uiProp);
	bool			IsTooNearTable(uint16 uiProp, int32 x, int32 y);
	int32			GetSpreadWorth(uint16 uiProp, int32 x, int32 y);
	SInt32Vec2		GetInFront(SFurnished* psThing, SInt32Vec2 sSize, int32 iGap, int32 iAlong = 0);
};


int32	GetBedPlaces(uint16 uiProp);


#endif // __ROOM_FURNISHER_H__

