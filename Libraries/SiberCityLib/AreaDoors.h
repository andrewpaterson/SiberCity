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
#ifndef __AREA_DOORS_H__
#define __AREA_DOORS_H__
#include "CityArea.h"
#include "CitySimulation.h"
#include "CityUnits.h"


#define DOOR_SLIDE_TICKS	10		//Until one that's shut is wide open.
#define DOOR_AHEAD			5		//Fine cells from a door that somebody's going to go through, when it opens for them,
#define DOOR_KNOCKING		2		//or this many if they've still to be let in at one.
#define DOOR_BEHIND			2		//and that they've to be past it when it shuts,
#define DOOR_LINGERS		6		//ticks later.
#define SHUTTER_TICKS		40		//Until one that goes up is.
#define SHUTTER_NEAR		10		//Game cells from one that whoever loads a van or a truck there is while it's up.
#define DOOR_LIFT_NEAR		(3 * WALK_UNITS)	//How far from a lift that somebody's going to, or has come out of, they are when it's open.


//One of the area's pictures that has any doors in it, and how it is with them as far open as they are.
struct SDoorPicture
{
	size			uiShown;			//Which of what's shown on the area it is.
	int32			aiDoors[CS_Max];	//Which door is on each side of it, or -1.
	CColourPicture	acOpened[CS_Max];	//It with that door wide open, of no size until it first opens,
	CDepthPicture	acDepths[CS_Max];	//and its depths then.
	size			uiLook;				//That of the area's picture that it was last made from.
	CRunPicture		cRuns;
	bool			bRuns;				//There are any.
	bool			bOld;				//They're to be made again.

	void	Init(size uiShownPicture);
	void	Kill(void);
};


//A door in an area, on one side of a game cell of one storey.
struct SAreaDoor
{
	uint16						uiX;
	uint16						uiY;
	int16						iStorey;
	uint8						uiSide;			//ECitySide.
	bool						bBack;			//It slides north or west, and not south or east.
	bool						bDouble;		//In two halves that slide apart.
	bool						bRises;			//A game cell's part of a shutter or a garage door, which goes up.
	int32						iOpen;			//Of GetTicks.
	int32						iMade;			//The iOpen its pictures were last made with.
	bool						bOld;			//One of them's to be made again.
	int32						iWanted;		//The tick that somebody last wanted it open on.
	size						uiFirst;		//The first of the pictures that it may be in,
	size						uiLast;			//and the last.
	SInt32Vec2					sCorner;		//The upper left of its pixels on the area.
	SInt32Vec2					sSize;
	int32						iLeft;			//Where its own begin across those,
	int32						iRight;			//and where they end.
	int32						iTall;			//The most of its own above each other.
	CArrayTemplate<ARGB32>		asLeaf;			//sSize of them, clear where it isn't when it's shut.

	void	Init(void);
	void	Kill(void);
	int32	GetTicks(void) const;
};


//The doors seen in an area, which slide open for whoever walks through them, and shutters and garage doors, which go up while a van or a
//truck's loaded or unloaded there.  The pictures that an open one is in are drawn as they are then, so what's seen through
//it is as near as it really is, and whoever's in a doorway is seen in it.
//
//Nothing more is painted for them: a door's own pixels are slid along its wall, or up it.
class CAreaDoors
{
protected:
	CPictureStore*					mpcStore;
	CArrayTemplate<SAreaDoor>		masDoors;
	CArrayTemplate<SDoorPicture>	masPictures;
	int32							miTick;		//That they last moved on, or -1.

public:
	void			Init(CPictureStore* pcStore);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea);
	int32			Choose(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);

	size			NumDoors(void) const;
	SAreaDoor*		GetDoor(size uiDoor);
	SAreaDoor*		FindDoor(SInt32Vec2 sFine, int32 iStorey);

protected:
	void			Forget(void);
	size			AddDoor(SAreaPicture* psShown, ECitySide eSide, bool bRises);
	uint8			GetSidesOf(SAreaPicture* psShown, bool bRises);
	SAreaDoor*		FindShutter(int32 x, int32 y, uint8 uiSide, int32 iStorey);
	void			WantShutter(SAreaDoor* psDoor, int32 iTick);
	void			LookAtLoading(CCityBehaviour* pcPeople, int32 iTick);
	void			Want(SInt32Vec2 sFine, int32 iStorey, int32 iTick);
	void			LookAtLift(uint16 uiWho, CCitySimulation* pcSimulation, int32 iTick);
	void			LookAtCars(CCitySimulation* pcSimulation, int32 iTick);
	void			LookAhead(SCityWalker* psWalker, int32 iTick);
	int32			WantAlong(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iStorey, int32 iFar, int32 iTick);
	void			LookAtAll(CCitySimulation* pcSimulation, int32 iTick);
	void			MoveDoors(int32 iTick);
	bool			IsOld(CAreaDrawer* pcDrawer, SDoorPicture* psPicture);
	void			FindOld(CAreaDrawer* pcDrawer);
	int32			MakeOld(Ptr<CCityArea> pArea);
	bool			IsLeaf(Ptr<CCityArea> pArea, SDoorPicture* psPicture, int32 iSide, int32 x, int32 y);
	void			OpenWide(Ptr<CCityArea> pArea, SDoorPicture* psPicture, int32 iSide);
	void			MakeLeaf(Ptr<CCityArea> pArea, SAreaDoor* psDoor, int32 iDoor);
	void			MeasureLeaf(SAreaDoor* psDoor);
	ARGB32			GetSlid(SAreaDoor* psDoor, int32 x, int32 y);
	void			OpenSide(Ptr<CCityArea> pArea, SDoorPicture* psPicture, int32 iSide, CColourPicture* pcColours, CDepthPicture* pcDepths);
	void			MakePicture(Ptr<CCityArea> pArea, SDoorPicture* psPicture);
};


#endif // __AREA_DOORS_H__

