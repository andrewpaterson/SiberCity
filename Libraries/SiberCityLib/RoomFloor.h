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
#ifndef __ROOM_FLOOR_H__
#define __ROOM_FLOOR_H__
#include "CityGrid.h"
#include "CityRooms.h"


#define SQUEEZE_COST	4	//How many times as far going where there isn't room all round someone counts as.
#define FLOOR_COSTS		(SQUEEZE_COST + 2)	//How much longer a step can make a way is less than this.


enum EFloorCell
{
	FLOOR_FREE,
	FLOOR_FILLED,
	FLOOR_NARROW,	//Free, but someone can only squeeze by.  Only a storey's are marked.
};


//What's in the way in each pattern, a bit for each fine cell across and then down.  Each is looked at once, the first time that
//it matters, and any number of floors can share what's been found.
class CFloorPatterns
{
protected:
	CPatternTable*				mpcPatterns;
	CArrayTemplate<uint64>		mauiFilled;		//By the pattern, its turn and whether it's a room's.
	CArrayTemplate<uint8>		mauiKnown;		//Which of those have been found.

public:
	void	Init(CPatternTable* pcPatterns);
	void	Kill(void);

	uint64	GetFilled(STurnedPattern sPattern, bool bRoom);
};


//Where on a room's floor someone can stand and what they can walk to, a fine cell at a time: past its walls and what stands
//in it.  Someone takes up a square of three fine cells, and is where the middle of it is.  Places are in the city's fine cells.
//
//One room is loaded at a time, or a whole storey of a lot, whose inside doors are walked through (FindWay).  A thing can be
//tried in it before the city has it.
class CRoomFloor
{
protected:
	CCityGrid*					mpcGrid;
	CCityRooms*					mpcRooms;
	SCityRoom*					mpsRoom;		//NULL if it's a storey.
	uint16						muiLot;
	int32						miStorey;
	SInt32Vec2					msCorner;		//Its north west, and
	SInt32Vec2					msSize;			//how many fine cells it's across and deep, some of them other rooms'.
	CFloorPatterns				mcOwnPatterns;	//For when none were given to it.
	CFloorPatterns*				mpcPatterns;
	CArrayTemplate<uint8>		mauiFilled;		//EFloorCell: filled if there's something on it, or it isn't the room's.
	CArrayTemplate<uint8>		mauiReached;	//Or for a way, 1 + the ECitySide that each was come to from.
	CArrayTemplate<uint8>		mauiKept;		//What was reached when that was last kept.
	CArrayTemplate<SInt32Vec2>	masDoors;
	CArrayTemplate<SInt32Vec2>	masQueue;
	CArrayTemplate<uint32>		amauiFound[FLOOR_COSTS];
	SInt32Vec2					msAvoided;		//What the way that's being looked for isn't to go within miAvoided of, if that isn't 0.
	int32						miAvoided;
	CArrayTemplate<uint16>		mauiUnits;		//A storey's, by game cell: whose home, firm or shop it is, CITY_NONE where anybody may go.
	uint16						muiFromUnit;	//Whose the ends of the way that's being looked for are.  It's not to go through anybody else's,
	uint16						muiToUnit;
	bool						mbOthers;		//unless this is set.

public:
	void			Init(CCityGrid* pcGrid, CCityRooms* pcRooms, CFloorPatterns* pcPatterns = NULL);
	void			Kill(void);

	void			Load(size uiRoom);
	void			LoadStorey(size uiLot, int32 iStorey);
	uint16			GetLot(void) const;
	int32			GetStorey(void) const;
	SCityRoom*		GetRoom(void) const;
	bool			IsInRoom(int32 x, int32 y);
	uint16			GetSideKind(int32 x, int32 y, ECitySide eSide);

	bool			IsFree(SInt32Vec2 sPlace);
	bool			CanStand(SInt32Vec2 sPlace);
	size			NumDoors(void) const;
	SInt32Vec2		GetDoor(size uiDoor);
	SInt32Vec2		GetMiddle(void);
	bool			FindStart(SInt32Vec2* psDest, bool bClear);
	bool			FindStand(SInt32Vec2 sNear, SInt32Vec2* psDest, bool bReached = false);
	bool			FindWay(CArrayTemplate<SInt32Vec2>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo, SInt32Vec2 sAvoided = SInt32Vec2(0, 0), int32 iAvoided = 0);

	bool			CanPut(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner);
	bool			CanLay(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner);
	void			Put(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner, bool bThere = true);

	void			Reach(SInt32Vec2 sFrom, bool bSqueeze = false, bool bOthers = true);
	void			ReachPast(SInt32Vec2 sFrom, SInt32Vec2 sCorner, SInt32Vec2 sSize);
	void			KeepReached(void);
	void			PutBackReached(void);
	bool			IsReached(SInt32Vec2 sPlace);
	bool			IsRoomReached(size uiRoom);

protected:
	void			LoadCells(SInt32Vec2 sCorner, SInt32Vec2 sSize);
	void			LoadCell(int32 x, int32 y);
	void			LoadUnits(void);
	uint16			FindUnit(int32 x, int32 y);
	uint16			GetUnit(SInt32Vec2 sPlace) const;
	bool			IsOthers(SInt32Vec2 sPlace) const;
	bool			CanGoOn(SInt32Vec2 sPlace, SInt32Vec2 sNext) const;
	bool			IsClear(const uint8* puiFilled) const;
	bool			IsJoinedRound(size uiLost, SInt32Vec2 sCorner, SInt32Vec2 sEnd);
	bool			SearchWay(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	void			Tighten(CArrayTemplate<SInt32Vec2>* pasWay, SInt32Vec2 sFrom);
	bool			IsStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	bool			IsAvoided(SInt32Vec2 sPlace) const;
	void			AddDoor(int32 x, int32 y, ECitySide eSide);
	size			GetIndex(SInt32Vec2 sPlace) const;
	bool			IsInside(SInt32Vec2 sPlace) const;
};


#endif // __ROOM_FLOOR_H__

