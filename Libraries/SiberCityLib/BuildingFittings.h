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
#ifndef __BUILDING_FITTINGS_H__
#define __BUILDING_FITTINGS_H__
#include "CityWindows.h"
#include "BuildingBuilder.h"
#include "CityRooms.h"
#include "NeonDesigns.h"
#include "PropPlacer.h"
#include "WindowGlass.h"
#include "RoomFloor.h"
#include "WallHanger.h"
#include "WallFittings.h"
#include "WallRuns.h"
#include "FanFittings.h"


#define NEON_FLAT		9
#define NEON_BLADES		4
#define NEON_LONG		2


//What's on the walls of each kind of district.
struct SDistrictWalls
{
	int32	iNeon;		//Of 100: how much of the most neon there could be there is.
	int32	iDead;		//Of 100: how many signs have gone out, more where nobody has the money to mend them.
	int32	iPosters;	//Of 100: how many cells of wall have a poster or something sprayed on, and twice that in an alley.
};


//Hangs on the buildings what stands out from them or crosses between them: balconies, galleries, fire escapes, awnings,
//ledges, buttresses, pipes, some as thick as a person, signs, screens, and cables over alleys.  They're all props, so no
//pattern of the city is different for them.  It's done once the ground has its heights.
//
//Only a wall that faces south or east is seen, so only those have any.
class CBuildingFittings
{
protected:
	CCityLayout*		mpcLayout;
	CBuildingBuilder*	mpcBuildings;
	CBuildingPlan*		mpcPlan;
	CCityGrid*			mpcGrid;
	CPropPlacer			mcPlacer;

	//The lot being fitted.
	SLayoutLot*			mpsLot;
	SLotBuilding*		mpsBuilding;
	CWallHanger			mcHanger;
	CWallFittings		mcWalls;
	CWallRuns			mcRuns;
	CFanFittings		mcFans;
	CCityRooms*			mpcRooms;
	CRoomFloor			mcFloor;		//A room that a fire escape might have a door to.

public:
	void					Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid, CCityRooms* pcRooms);
	void					Kill(void);

	void					HangAll(void);
	uint16					GetShopSign(int32 x, int32 y, int32 iStorey);		//The neon that the shop there has of its own, or PR_Max.
	void					FindWindows(CCityRooms* pcRooms, CCityWindows* pcDest);		//Once they all have what's on them.

	bool					IsHome(void);
	bool					IsIndustry(void);
	int32					GetLotChance(int32 iWhat);
	const SDistrictWalls*	GetDistrictWalls(void);
	int32					GetNeonChance(int32 iMost);
	uint16					GetNeon(const SWallCell* psWall, ENeon eNeon, int32 iWhat);
	uint16					GetNeon(int32 x, int32 y, ECitySide eSide, ENeon eNeon, int32 iWhat);

	bool					IsByFireEscape(int32 x, int32 y, ECitySide eSide, int32 iStorey);

	CCityLayout*			GetLayout(void);
	CBuildingBuilder*		GetBuildings(void);
	CBuildingPlan*			GetPlan(void);
	CCityGrid*				GetGrid(void);
	CPropPlacer*			GetPlacer(void);
	SLayoutLot*				GetLot(void);
	SLotBuilding*			GetBuilding(void);
	CWallHanger*			GetHanger(void);
	CWallFittings*			GetWalls(void);
	CFanFittings*			GetFans(void);
	bool					HangBalcony(int32 x, int32 y, ECitySide eSide, int32 iStorey, uint16 uiProp);

protected:
	void	HangCradle(void);
	bool	HangCradle(ECitySide eSide);
	void	HangGalleries(void);
	void	HangFireEscape(ECitySide eSide);
	int32	GetEscapeWorth(int32 x, int32 y, ECitySide eSide);
	bool	HasRoomForFlight(int32 x, int32 y, ECitySide eSide);
	bool	CanHaveEscapeDoor(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	void	PutFireEscape(int32 x, int32 y, ECitySide eSide);
	void	HangTallSign(void);
	void	HangLawStar(void);
	void	HangDealerSigns(void);
	bool	HangDealerSign(ECitySide eSide, uint16 uiProp);
	void	HangShopSigns(ECitySide eSide);
	int32	GetShopFront(int32 x, int32 y, ECitySide eSide, SInt32Vec2 sStep);
	void	HangScreen(void);
	void	PutWorks(void);

	void	FitStack(void);
	void	HangStackSign(void);
	void	HangStackLadder(void);
	void	FitStackEaves(int32 x, int32 y);
	void	FitStackWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);

	void	Cross(size uiRoad);
	bool	CrossAt(SLayoutRoad* psRoad, int32 iAlong, int32 iStorey, int32 iUp, uint16 uiProp, uint16 uiFirst = PR_Max);
	bool	IsSlumAlley(SLayoutRoad* psRoad);
	void	CrossSlum(size uiRoad);

	void	AddWindow(CCityWindows* pcDest, uint16 uiRoom, uint8 uiRoomKind, SInt32Vec3 sPlace, ECitySide eSide);
	void	BarWindows(CCityRooms* pcRooms, CCityWindows* pcWindows);
	int32	GetBarsChance(const SCityWindow* psWindow, uint8 uiRoomKind);
};


#endif // __BUILDING_FITTINGS_H__

