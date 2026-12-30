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
#ifndef __FOOT_PATHS_H__
#define __FOOT_PATHS_H__
#include "BaseLib/Int32Vec3.h"
#include "CityGrid.h"
#include "CityLayout.h"
#include "CityThreads.h"


#define WALK_UNITS		64		//In a fine cell, each way.
#define PERSON_HEIGHT	8		//Fine cells.
#define FOOT_FAR_NONE	0xffff
#define FOOT_MEASURES	64		//Places that how far it is from is kept for.
#define FOOT_WITHINS	8192	//Answers to whether somewhere's near enough that are kept.


//How far it is on foot from one game cell to every other.
struct SFootMeasure
{
	CArrayTemplate<uint16>	auiFar;		//Game cells, FOOT_FAR_NONE where there's no way.
	SInt32Vec2				sFrom;
	uint32					uiUsed;		//When it last was, 0 if nothing's been measured.
};


//Which of a pattern's eight layers have anything solid in them, a bit for each, and which are solid all over.
struct SSolidLayers
{
	uint8	uiAny;
	uint8	uiAll;
};


#define WAY_COSTS		25	//What a step may add to a way's length, from nothing to 24 of these:
#define WAY_SIDE		5	//how long a step to a side is,
#define WAY_CORNER		7	//one to a corner, near enough,
#define WAY_SHUNNED		10	//and what one onto a game cell that's shunned counts as more.


//What looking for a way needs.  Each of the city's threads has its own.
struct SFootSearch
{
	CArrayTemplate<uint32>	auiSearch;		//The search that last came to each game cell.
	CArrayTemplate<uint8>	auiFrom;		//The ECitySide it came from, or CS_Max more than that for the corner between it and the next.
	CArrayTemplate<uint32>	aauiFound[WAY_COSTS];	//Still to look at: those for now, and those on a way that's so much longer.
	uint32					uiSearch;
};


//Where people can walk in a city: its pavements, its alleys and its crossings.
//Several of the city's threads may ask FindWay and IsWithin at once, and anything that only reads.
class CFootPaths
{
protected:
	CCityLayout*				mpcLayout;
	CCityGrid*					mpcGrid;
	SInt32Vec2					msSize;
	CArrayTemplate<uint8>		mauiWalkable;	//For each game cell.
	CArrayTemplate<uint8>		mauiSteps;		//For each, a bit for each ECitySide that can be stepped to, and then for each corner.
	SFootSearch					masSearches[CITY_THREADS_MOST];	//By GetCityThread.
	CArrayTemplate<SFootMeasure>	masMeasures;	//FOOT_MEASURES of them, the last that were asked for.
	SFootMeasure*				mpsMeasured;	//The one that GetMeasured is of.
	uint32						muiMeasured;	//How many times any was asked for.
	CArrayTemplate<uint64>		mauiWithin;		//FOOT_WITHINS answers with what was asked (GetWithinAsked), each where its hash puts it, over whichever was there.
	CArrayTemplate<uint8>		mauiKept;		//Whether what's in the next two is known for each game cell: only for those that people walk and vehicles drive on.
	CArrayTemplate<uint64>		mauiStand;		//A bit for each fine cell of it that there's room for someone in.
	CArrayTemplate<uint8>		mauiBays;		//For each game cell, the ECitySide of the kerb that a scooter stands by in it, and CS_Max if none does.
	CArrayTemplate<SSolidLayers>	masLayers;	//Each of the grid's patterns', only while it's being made.
	CArrayTemplate<int32>		maiHigh;		//Its surface, or SURFACE_VARIES if it isn't the same all over.
	CArrayTemplate<uint8>		mauiTrouble;	//What each game cell's known for,
	CArrayTemplate<uint8>		mauiMarked;		//and how many troubles there are by it now.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCityLayout* pcLayout, CCityGrid* pcGrid, CCityThreads* pcThreads = NULL);
	size		DropCutOff(void);

	bool		IsWalkable(int32 x, int32 y);
	bool		IsYard(int32 x, int32 y);
	bool		CanStep(int32 iFromX, int32 iFromY, int32 iToX, int32 iToY);
	bool		FindWay(CArrayTemplate<SInt32Vec2>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo, uint8 uiShuns = 0);
	void		SetTrouble(int32 x, int32 y, uint8 uiTrouble);
	void		MarkTrouble(SInt32Vec2 sCell, bool bMark);
	void		UnmarkTroubles(void);
	bool		IsMarked(SInt32Vec2 sCell);
	bool		IsInSight(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	size		Reach(SInt32Vec2 sFrom);
	bool		IsReached(int32 x, int32 y);
	void		Measure(SInt32Vec2 sFrom);
	void		Measure(CArrayTemplate<SInt32Vec2>* pasFrom, size uiFrom);
	uint16		GetMeasured(SInt32Vec2 sTo);
	bool		IsWithin(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iCells);
	int32		GetSurface(int32 iFineX, int32 iFineY);
	SInt32Vec3	GetSpot(SInt32Vec2 sCell, SInt32Vec2 sKeep);
	bool		CanStand(SInt32Vec2 sFine);
	bool		IsRoad(int32 x, int32 y);
	bool		CanStandInRoad(SInt32Vec2 sFine);
	bool		CanStandInPrison(SInt32Vec2 sFine);
	bool		IsStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo);

protected:
	size		GetIndex(int32 x, int32 y) const;
	bool		SearchWay(SInt32Vec2 sFrom, SInt32Vec2 sTo, uint8 uiShuns);
	bool		SearchWithin(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iMost);
	bool		IsShunned(size uiCell, uint8 uiShuns);
	bool		CanCutCorner(int32 x, int32 y, int32 iCorner);
	int32		FindSurface(int32 iFineX, int32 iFineY);
	int32		FindHigh(int32 x, int32 y);
	bool		IsClear(int32 iFineX, int32 iFineY);
	void		FindBays(void);
	bool		IsInBay(int32 iFineX, int32 iFineY);
	bool		HasRoom(int32 iFineX, int32 iFineY);
	bool		HasSpot(int32 x, int32 y);
	bool		IsOpen(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iHigh);
	bool		IsStretchOpen(SInt32Vec2 sOne, SInt32Vec2 sOther, bool bAcross, int32 iHigh);
	void		FindLayers(void);
	bool		IsLayerEven(int32 x, int32 y, int32 iFineZ, bool* pbSolid);
	bool		IsAir(int32 x, int32 y, int32 iFineZ, int32 iHigh);
	void		FindRoom(int32 y);
	uint64		FindRoomOnLevel(int32 x, int32 y, int32 iHigh);
	static void	ShareRoom(void* pvPaths, size uiFrom, size uiEnd);
	SFootSearch*	GetSearch(void);
	void		FindSteps(void);
	void		FindCorners(void);
	void		ForgetMeasures(void);
	void		ForgetWithin(void);
	uint64		GetWithinAsked(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iCells) const;
	SFootMeasure*	FindMeasure(SInt32Vec2 sFrom);
	SFootMeasure*	TakeMeasure(SInt32Vec2 sFrom);
	void		MeasureTogether(CArrayTemplate<SFootMeasure*>* papsMeasures);
	void		FillMeasure(SFootMeasure* psMeasure, uint32* puiReached) const;
	static void	RunMeasureJob(void* pvJob);
};


SInt32Vec3	GetFineMiddle(SInt32Vec2 sFine, int32 iHigh);
SInt32Vec2	GetWalkFine(SInt32Vec3 sPlace);
SInt32Vec2	GetWalkCell(SInt32Vec3 sPlace);
SInt32Vec2	GetFlat(SInt32Vec3 sPlace);
int32		GetLongerWay(SInt32Vec2 sOne, SInt32Vec2 sOther);


#endif // __FOOT_PATHS_H__

