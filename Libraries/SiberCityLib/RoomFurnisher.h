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
#include "RoomFloor.h"


//How a thing is put in a room.
enum EFurnishing
{
	FU_Wall,		//Its back to a wall.  If there are to be more than one they're FU_Line, but for what's best spread about.
	FU_Corner,		//The same, and in a corner if there's one free.
	FU_Beside,		//The same, and next to the last thing that was put, as a cooker is to a sink.
	FU_Opposite,	//The same, facing the last thing: a television and a sofa.
	FU_Middle,		//Out in the room, all of it that's more than a game cell too.
	FU_Before,		//In front of the last thing, with room to get by.
	FU_Seat,		//Up against the last thing, facing it: at each side of a table, or the front of a desk.
	FU_Across,		//The same, on the far side of a desk from its own seat.
	FU_Manned,		//A counter a little out from a wall, with a seat or room to stand behind it.
	FU_Rows,		//In rows across the room, uiMost of 100 of the places there are.
	FU_DeskRows,	//The same, with a seat to each.
	FU_Ahead,		//Its back to the wall that those sat in the rows look to.
	FU_Line,		//Its back to a wall, in a line with the others like it: evenly spaced, with a gap now and then.
	FU_AtBed,		//Its back to a wall and next to a bed, one to each.
	FU_ByDoor,		//Its back to a wall, as near the door as there's room.
};


//One of the things there may be in a kind of room.
struct SFurnishing
{
	uint8			uiRoom;		//ERoomKind.
	uint32			uiHomes;	//A bit for each EHomeKind that has it, or 0 for them all.
	uint16			uiProp;
	EFurnishing		eHow;
	uint8			uiChance;	//Of 100.
	uint8			uiLeast;	//Not in a room of fewer game cells than this.
	uint8			uiMost;		//How many there are at most.
	uint8			uiEach;		//If not 0, there's one for every this many game cells, up to uiMost.
};


//Something that's been put in the room being furnished.
struct SFurnished
{
	uint16			uiProp;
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
};


//Puts what people live with in the rooms of the buildings that are divided: what each kind of home and of room has, as
//much of it as there's room for.  Wherever something goes, every door of the room can still be walked to from the others and
//everything in it that's used can be got to.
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
	SFurnished						masAt[4];		//The last of them that isn't a seat, a game cell of it each,
	int32							miAt;			//and how many of those it has.
	CArrayTemplate<SFurnishPlace>	masPlaces;		//Where the next may go, the best first.
	int32							miLine;			//Which of the room's things the next in a line goes on from, or -1 to begin one,
	int32							miLineStep;		//and how many fine cells along it's best.
	size							muiThings;		//All that have been put.

public:
	void			Init(CCityGrid* pcGrid, CCityRooms* pcRooms);
	void			Kill(void);

	void			FurnishAll(void);
	size			NumThings(void) const;

protected:
	void			Furnish(size uiRoom, int32 iBeds, int32* piPut);
	uint8			GetHomeKind(SCityRoom* psRoom);
	int32			PutBeds(int32 iBeds);
	int32			PutPods(void);
	int32			PutPodRows(SInt32Vec2 sAcross, bool bPut);
	bool			PutPod(int32 x, int32 y, uint8 uiTurn, bool bPut);
	bool			IsPodPlace(int32 x, int32 y, uint8 uiTurn, int32 iAisle);
	bool			PutBed(uint16 uiProp);
	void			PutKind(const SFurnishing* psKind);
	bool			PutOne(uint16 uiProp, EFurnishing eHow, bool bUsed);
	int32			PutSeats(uint16 uiProp, int32 iMost, bool bAcross);
	bool			PutSeat(uint16 uiProp, SFurnished* psAt, int32 iSide, int32 iAlong = 0);
	void			KeepLast(uint16 uiProp);
	void			PutRows(uint16 uiProp, int32 iShare, bool bDesks);
	void			PutRowCell(uint16 uiProp, int32 x, int32 y, uint8 uiTurn, bool bDesks);
	bool			IsStretchFree(uint16 uiProp, SInt32Vec2 sFrom, uint8 uiTurn);
	uint8			GetRowTurn(SCityRoom* psRoom);

	void			FindPlaces(uint16 uiProp, EFurnishing eHow);
	void			FindWallPlaces(uint16 uiProp, EFurnishing eHow, int32 x, int32 y, ECitySide eSide);
	void			FindMiddlePlaces(uint16 uiProp, int32 x, int32 y);
	void			AddPlace(SInt32Vec2 sCorner, uint8 uiTurn, int32 iWorth);
	int32			GetWorth(uint16 uiProp, EFurnishing eHow, SInt32Vec2 sCorner, uint8 uiTurn);
	int32			GetLineWorth(uint16 uiProp, SInt32Vec2 sCorner, uint8 uiTurn);
	int32			GetBedsideWorth(uint16 uiProp, SInt32Vec2 sCorner, uint8 uiTurn);
	SFurnished*		FindLast(uint16 uiProp);
	bool			TryPlace(uint16 uiProp, bool bUsed, SFurnishPlace* psPlace);
	void			Mark(SFurnished* psThing, bool bThere);
	bool			CanFit(SFurnished* psThing);
	bool			FindStart(SInt32Vec2* psFrom);
	bool			IsAllReached(SInt32Vec2 sCorner, SInt32Vec2 sSize);
	bool			IsThingReached(SFurnished* psThing);
	bool			IsSideReached(SFurnished* psThing, int32 iSide, bool bAllAlong = false);

	bool			IsWallAt(int32 x, int32 y, ECitySide eSide);
	bool			IsStripFilled(int32 x, int32 y, ECitySide eSide);
	SInt32Vec2		GetInFront(SFurnished* psThing, SInt32Vec2 sSize, int32 iGap);
};


int32	GetBedPlaces(uint16 uiProp);


#endif // __ROOM_FURNISHER_H__

