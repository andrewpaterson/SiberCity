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


#define DOOR_SLIDE_TICKS	10		//Until one that's shut is wide open.
#define DOOR_AHEAD			5		//Fine cells from a door that somebody's going to go through, when it opens for them,
#define DOOR_KNOCKING		2		//or this many if they've still to be let in at one.
#define DOOR_BEHIND			2		//and that they've to be past it when it shuts,
#define DOOR_LINGERS		6		//ticks later.
#define SHUTTER_TICKS		40		//Until one that goes up is.
#define SHUTTER_NEAR		10		//Game cells from one that whoever loads a van or a truck there is while it's up.
#define DOOR_LIFT_NEAR		(3 * WALK_UNITS)	//How far from a lift that somebody's going to, or has come out of, they are when it's open.


//A pixel round a door: of the door, if it's one of its when it's shut, and what's seen there when it's open.
struct SDoorPixel
{
	ARGB32	sLeaf;
	ARGB32	sGap;
	int32	iLeaf;			//How near each is, as CAreaDepths has it.
	int32	iGap;
	bool	bLeaf;
	bool	bSeen;			//It's of the door and nothing's in front of it.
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
	bool						bMade;			//Its pixels have been found, as they are when it first opens.
	int32						iOpen;			//Of GetTicks.
	int32						iDrawn;			//The iOpen it was last drawn with.
	int32						iWanted;		//The tick that somebody last wanted it open on.
	SInt32Vec2					sCorner;		//The upper left of its pixels on the area.
	SInt32Vec2					sSize;
	int32						iLeft;			//Where its own begin across those,
	int32						iRight;			//and where they end.
	int32						iTall;			//The most of its own above each other.
	CArrayTemplate<SDoorPixel>	asPixels;		//sSize of them.

	void	Init(void);
	void	Kill(void);
	int32	GetTicks(void) const;
};


//The doors seen in an area, which slide open for whoever walks through them, and shutters and garage doors, which go up while a van or a
//truck's loaded or unloaded there.  Like CAreaChanges' these are pixels of the
//area's own picture, so whatever's drawn over them (CAreaMovers) must be taken off first and put back after.  What's seen
//through one is as near as it really is, so whoever's in a doorway is seen in it.
//
//Nothing more is painted for them: a door's own pixels are slid along its wall, or up it.
class CAreaDoors
{
protected:
	CPictureStore*				mpcStore;
	CArrayTemplate<SAreaDoor>	masDoors;
	int32						miTick;			//That they were last drawn on, or -1.

public:
	void			Init(CPictureStore* pcStore);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea);
	int32			Draw(Ptr<CCityArea> pArea, Ptr<CImage> pImage, CCitySimulation* pcSimulation, int32 iTick);

	size			NumDoors(void) const;
	SAreaDoor*		GetDoor(size uiDoor);
	SAreaDoor*		FindDoor(SInt32Vec2 sFine, int32 iStorey);

protected:
	void			Forget(void);
	void			AddDoor(SAreaPicture* psShown, ECitySide eSide, bool bRises);
	uint8			GetSidesOf(SAreaPicture* psShown, bool bRises);
	SAreaDoor*		FindShutter(int32 x, int32 y, uint8 uiSide, int32 iStorey);
	void			WantShutter(SAreaDoor* psDoor, int32 iTick);
	void			LookAtLoading(CCityBehaviour* pcPeople, int32 iTick);
	bool			IsOf(SAreaDoor* psDoor, SAreaPicture* psShown);
	void			Want(SInt32Vec2 sFine, int32 iStorey, int32 iTick);
	void			LookAtLift(uint16 uiWho, CCitySimulation* pcSimulation, int32 iTick);
	void			LookAtCars(CCitySimulation* pcSimulation, int32 iTick);
	void			LookAhead(SCityWalker* psWalker, int32 iTick);
	int32			WantAlong(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iStorey, int32 iFar, int32 iTick);
	void			MakePixels(SAreaDoor* psDoor, Ptr<CCityArea> pArea);
	void			AddLeaf(SAreaDoor* psDoor, Ptr<CCityArea> pArea, SAreaPicture* psShown, CDepthPicture* pcOpened);
	void			AddBehind(SAreaDoor* psDoor, SAreaPicture* psShown, CColourPicture* pcColours, CDepthPicture* pcDepths);
	SDoorPixel*		GetSlid(SAreaDoor* psDoor, int32 x, int32 y);
	void			DrawDoor(SAreaDoor* psDoor, Ptr<CCityArea> pArea, CImageAccessor* pcColour);
};


#endif // __AREA_DOORS_H__

