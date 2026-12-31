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


#define NEON_FLAT		9
#define NEON_BLADES		4
#define NEON_LONG		2


struct SDistrictWalls;


//A storey of a game cell's wall on one of the sides that's seen, with open air outside it.
struct SWallCell
{
	int32				x;
	int32				y;
	ECitySide			eSide;
	int32				iStorey;
	int32				iAlong;			//Along the wall, from the lot's corner.
	SInt32Vec2			sBeside;		//The game cell outside it, and
	ECityGround			eBeside;		//what's on the ground there.
	SBuildingFeatures	sFeatures;		//Of the storey's lower level.
};


//Where something that's hung goes, and what's done to the wall behind it.
struct SHangPlace
{
	int32	iUp;		//From the bottom of the storey, in fine cells.
	int32	iShift;		//Along the wall from where it usually is.
	bool	bSolid;		//It's over a window, that has to go.
};


//Hangs on the buildings what stands out from them or crosses between them: balconies, galleries, fire escapes, awnings,
//ledges, buttresses, pipes, some as thick as a person, signs, screens, and cables over alleys.  They're all props, so no
//pattern of the city is different for them.  It's done once the ground has its heights.
//
//Only a wall that faces south or east is seen, so only those have any.  Nothing is hung where there isn't room for it, or
//over another building's ground, or lower than a person over ground that's walked on.
//
//Nothing's over a window's glass but what goes with one or is stood on, as an awning and a balcony are.  What's small goes to the nearest clear
//wall in its game cell, what's large has the window behind it built up, and what can have neither isn't hung (BuildingFittingsGlass.cpp).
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
	SInt32Vec2			msCradle;		//The game cell whose wall the lot's cradle hangs on, or -1, -1,
	ECitySide			meCradle;		//and which wall.
	SLotBuilding*		mpsBuilding;
	CArrayTemplate<SInt32Vec3>	masCrossed;	//Each game cell over which there's a walkway or a bridge, and the height of its floor.

public:
	void	Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid, CCityRooms* pcRooms);
	void	Kill(void);

	void	HangAll(void);
	int32	PutGalleyFans(CCityRooms* pcRooms);
	int32	PutWorksFans(CCityRooms* pcRooms);
	int32	PutGalleyVents(CCityRooms* pcRooms);
	void	FindWindows(CCityRooms* pcRooms, CCityWindows* pcDest);		//Once they all have what's on them.

protected:
	int32	GetLotChance(int32 iWhat);
	bool	IsWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	IsWallAbove(int32 x, int32 y, ECitySide eSide);
	bool	IsByGlassLift(int32 x, int32 y);
	bool	IsBeforeGlassLift(SInt32Vec2 sCell);
	bool	IsUnderCradle(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	IsClearWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	IsHome(void);
	bool	IsIndustry(void);
	const SDistrictWalls*	GetDistrictWalls(void);
	int32	GetNeonChance(int32 iMost);
	uint16	GetNeon(const SWallCell* psWall, ENeon eNeon, int32 iWhat);
	uint16	GetNeon(int32 x, int32 y, ECitySide eSide, ENeon eNeon, int32 iWhat);

	bool	HasRoom(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, int32 iShift, uint16 uiProp);
	bool	CanHang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp);
	void	GetGlass(int32 x, int32 y, ECitySide eSide, int32 iLevel, SGlazing* psDest);
	void	AddWindow(CCityWindows* pcDest, uint16 uiRoom, uint8 uiRoomKind, SInt32Vec3 sPlace, ECitySide eSide);
	bool	PutFanIn(CCityRooms* pcRooms, size uiRoom);
	int32	PutFansAlong(CCityRooms* pcRooms, size uiRoom, ECitySide eSide);
	bool	CanPutFan(CCityRooms* pcRooms, size uiRoom, int32 x, int32 y, ECitySide eSide, bool* pbWall);
	bool	IsFanHidden(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	HasFanIn(CCityRooms* pcRooms, size uiRoom);
	bool	PutVentFor(CCityRooms* pcRooms, uint16 uiRoom, SInt32Vec2 sDuct, bool bFlat);
	bool	PutVentAt(int32 x, int32 y, bool bFlat);
	bool	IsClearRoof(int32 x, int32 y, bool bFlat);
	bool	IsByFireEscape(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	IsBarred(const SCityWindow* psWindow, uint8 uiRoomKind);
	bool	IsOverGlass(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, int32 iShift, uint16 uiProp);
	bool	CanBuildUp(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp);
	void	BuildUp(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp);
	bool	FindClearPlace(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp, SHangPlace* psDest);
	bool	FindPlace(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp, SHangPlace* psDest);
	void	FindCrossings(CCityRooms* pcRooms);
	bool	IsOnCrossing(int32 x, int32 y, int32 iHeight, uint16 uiProp);
	bool	Hang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp);
	bool	HangStoreys(int32 x, int32 y, ECitySide eSide, uint16 uiFoot, uint16 uiProp);
	bool	Hang(const SWallCell* psWall, int32 iUp, uint16 uiProp);
	void	HangAbove(const SWallCell* psWall, int32 iUp, uint16 uiProp);

	void	ShapeWall(int32 x, int32 y, ECitySide eSide);
	void	StandAgainst(const SWallCell* psWall, uint16 uiFoot, uint16 uiMore);
	bool	FindWall(int32 x, int32 y, ECitySide eSide, int32 iStorey, SWallCell* psDest);
	void	FitWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	void	EdgeWall(const SWallCell* psWall);
	void	FitHomeWall(const SWallCell* psWall);
	void	FitWorkWall(const SWallCell* psWall);
	void	HangWallLamp(const SWallCell* psWall);
	void	HangCradle(void);
	bool	HangCradle(ECitySide eSide);
	bool	IsDarkAt(int32 x, int32 y, int32 iStorey);
	bool	IsDarkAbove(int32 x, int32 y);
	void	FitShopFront(const SWallCell* psWall);
	void	LightWall(const SWallCell* psWall);
	void	WetUnder(const SWallCell* psWall);
	void	PasteWall(const SWallCell* psWall);
	void	FitPipes(const SWallCell* psWall);
	void	HangGalleries(void);
	void	HangFireEscape(ECitySide eSide);
	void	HangTallSign(void);

	void	FitStack(void);
	void	HangStackSign(void);
	void	HangStackLadder(void);
	void	FitStackWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	IsSlumAlley(SLayoutRoad* psRoad);
	void	CrossSlum(size uiRoad);

	void	HangLawStar(void);
	void	HangDealerSigns(void);
	bool	HangDealerSign(ECitySide eSide, uint16 uiProp);
	void	HangScreen(void);
	void	PutWorks(void);
	void	Cross(size uiRoad);
	bool	CrossAt(SLayoutRoad* psRoad, int32 iAlong, int32 iStorey, int32 iUp, uint16 uiProp, uint16 uiFirst = PR_Max);
};


#endif // __BUILDING_FITTINGS_H__

