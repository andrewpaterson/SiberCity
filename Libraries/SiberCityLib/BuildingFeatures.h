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
#ifndef __BUILDING_FEATURES_H__
#define __BUILDING_FEATURES_H__
#include "BuildingPatterns.h"
#include "CityLayout.h"
#include "CityRooms.h"


class CBuildingPlan;
class COpenGround;


//How the outside walls of a building's unit are laid out: columns of windows, in every so many of them one of something else,
//and a storey at the top or the bottom that isn't like the rest.
struct SWallLayout
{
	int32	iBay;			//Game cells from one odd column to the next.  0 if every one of its walls is glass.
	int32	iFirst;
	uint8	uiOdd;			//EWallFront of the odd column, WF_Dark for one like the rest.
	uint8	uiWindow;		//The dark one of its shape of window, and
	uint8	uiOther;		//of every second column's.
	uint8	uiTop;			//The highest storey's, or WF_Dark.
	uint8	uiBottom;
	bool	bWarm;			//Its shops are lit warmly.
	bool	bGarage;		//Its shutters are doors.
};


//What each cell of a building, or of the open ground, is made from: its walls, its openings, its roof, and what's in it.  It's
//worked out from what CBuildingPlan has, and nothing is changed by asking.
class CBuildingFeatures
{
protected:
	CBuildingPlan*		mpcPlan;
	CCityLayout*		mpcLayout;
	CCityRooms*			mpcRooms;		//NULL if no storey is to be divided.
	COpenGround*		mpcOpen;		//NULL until what isn't built on is planned.

public:
	void		Init(CBuildingPlan* pcPlan, CCityLayout* pcLayout, CCityRooms* pcRooms);
	void		SetOpenGround(COpenGround* pcOpen);

	bool		Get(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest);
	bool		GetCore(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest);
	EStairKind	GetStairKind(int32 x, int32 y);

protected:
	void		GetStorey(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest);
	uint8		GetVaultDoors(int32 x, int32 y, int32 iStorey, SRoomCell* psCell);
	bool		GetRoom(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest);
	uint8		GetBars(int32 x, int32 y, int32 iStorey, SRoomCell* psCell);
	bool		HasWallCorner(int32 x, int32 y, int32 iStorey, SRoomCell* psCell, bool* pbBars);
	bool		HasDoubleDoor(int32 x, int32 y);
	bool		HasGlassDoor(int32 x, int32 y);
	bool		HasWallPipe(int32 x, int32 y);
	uint8		GetRoomFront(int32 x, int32 y, int32 iStorey, uint8 uiWalls);
	void		GetBackOpening(int32 x, int32 y, SBuildingFeatures* psDest);
	uint8		GetWallFront(int32 x, int32 y, int32 iStorey);
	void		GetWallLayout(int32 x, int32 y, SWallLayout* psDest);
	uint8		GetLaidFront(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psFeatures);
	uint8		GetIndoorThing(int32 x, int32 y, int32 iStorey);
	ERoofThing	GetPitchedRoof(int32 x, int32 y);
	void		GetShackRoof(int32 x, int32 y, int32 iStoreys, SBuildingFeatures* psDest);
	uint8		GetShackFront(int32 x, int32 y, int32 iStorey, bool bLit);
	void		GetRoof(int32 x, int32 y, SBuildingFeatures* psDest);
	bool		HasOpenThing(int32 x, int32 y);
	void		GetYard(int32 x, int32 y, SBuildingFeatures* psDest);
	void		GetSharedYard(int32 x, int32 y, SBuildingFeatures* psDest);
	void		GetCarPark(int32 x, int32 y, SBuildingFeatures* psDest);
	uint8		GetFences(int32 x, int32 y);
};


#endif // __BUILDING_FEATURES_H__

