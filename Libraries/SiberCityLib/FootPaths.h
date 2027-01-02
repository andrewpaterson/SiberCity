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
#include "FootRoom.h"
#include "FootMeasures.h"


class CFileReader;
class CFileWriter;


#define WALK_STEP_HEIGHT	2	//Fine cells that are stepped up or down.
#define WAY_COSTS		25	//What a step may add to a way's length, from nothing to 24 of these:
#define WAY_SIDE		5	//how long a step to a side is,
#define WAY_CORNER		7	//one to a corner, near enough,
#define WAY_SHUNNED		10	//and what one onto a game cell that's shunned counts as more.


//A game cell that a way can begin or end at, and how much further it is from there, in fine cells: indoors, to where somebody really sets out from or goes.
struct SWayEnd
{
	SInt32Vec2	sCell;
	int32		iFar;
};


//What looking for a way needs.  Each of the city's threads has its own.
struct SFootSearch
{
	CArrayTemplate<uint32>	auiSearch;		//The search that last came to each game cell.
	CArrayTemplate<uint8>	auiFrom;		//The ECitySide it came from, CS_Max more than that for the corner between it and the next, or WAY_ENDS where a way ends.
	CArrayTemplate<uint32>	aauiFound[WAY_COSTS];	//Still to look at: those for now, and those on a way that's so much longer.
	uint32					uiSearch;
	int32					iFar;			//How long the way was that it found, in what WAY_SIDE is in, with what's further at its two ends.
};


//What a way's looked for to: every game cell that it may begin at is within these two, and the one that the least is further from adds iSpare to it.
struct SWayGoal
{
	SInt32Vec2	sLeast;
	SInt32Vec2	sMost;
	int32		iSpare;
};


//Where people can walk in a city, its pavements, its alleys, its crossings and the ground that's open to anybody, and the ways over them.
//Its parts are the room that there is to stand (CFootRoom), and how far it is (CFootMeasures).  Several of the city's threads may ask FindWay at once, and anything that only reads.
class CFootPaths
{
protected:
	CCityLayout*				mpcLayout;
	CCityGrid*					mpcGrid;
	SInt32Vec2					msSize;
	CArrayTemplate<uint8>		mauiWalkable;	//For each game cell.
	CArrayTemplate<uint8>		mauiKept;		//For each lot, whether vehicles are kept on it.
	CArrayTemplate<uint8>		mauiSteps;		//For each, a bit for each ECitySide that can be stepped to, and then for each corner.
	SFootSearch					masSearches[CITY_THREADS_MOST];	//By GetCityThread.
	CArrayTemplate<uint8>		mauiTrouble;	//What each game cell's known for,
	CArrayTemplate<uint8>		mauiMarked;		//and how many troubles there are by it now.
	CFootRoom					mcRoom;
	CFootMeasures				mcMeasures;

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			Make(CCityLayout* pcLayout, CCityGrid* pcGrid, CCityThreads* pcThreads = NULL);
	size			DropCutOff(void);

	bool			IsWalkable(int32 x, int32 y);
	bool			IsYard(int32 x, int32 y);
	bool			IsUnderMotorway(int32 x, int32 y);
	ECitySide		GetStepsUp(int32 x, int32 y, int32* piRise);
	bool			CanStep(int32 iFromX, int32 iFromY, int32 iToX, int32 iToY);
	bool			IsInSight(SInt32Vec2 sFrom, SInt32Vec2 sTo);

	bool			FindWay(CArrayTemplate<SInt32Vec2>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo, uint8 uiShuns = 0);
	bool			FindWayBetween(CArrayTemplate<SInt32Vec2>* pasDest, CArrayTemplate<SWayEnd>* pasFrom, CArrayTemplate<SWayEnd>* pasTo, size* puiFrom, size* puiTo);
	int32			GetFoundFar(void);

	size			Reach(SInt32Vec2 sFrom);
	bool			IsReached(int32 x, int32 y);

	void			SetTrouble(int32 x, int32 y, uint8 uiTrouble);
	void			MarkTrouble(SInt32Vec2 sCell, bool bMark);
	void			UnmarkTroubles(void);
	bool			IsMarked(SInt32Vec2 sCell);

	CCityLayout*	GetLayout(void);
	CCityGrid*		GetGrid(void);
	SInt32Vec2*		GetSize(void);
	size			GetIndex(int32 x, int32 y) const;
	const uint8*	GetSteps(void);
	SFootSearch*	GetSearch(void);
	CFootRoom*		GetRoom(void);
	CFootMeasures*	GetMeasures(void);

protected:
	void		FindKept(void);
	void		FindSteps(void);
	void		FindCorners(void);
	bool		CanCutCorner(int32 x, int32 y, int32 iCorner);

	SInt32Vec2	FollowWay(CArrayTemplate<SInt32Vec2>* pasDest, SInt32Vec2 sFrom);
	bool		SearchWay(const SWayEnd* psFrom, size uiFroms, const SWayEnd* psTo, size uiTos, uint8 uiShuns, size* puiFrom);
	int32		BeginEnds(const SWayEnd* psTo, size uiTos, const SWayGoal* psGoal, int32 iFar, CArrayTemplate<uint32>* pauiFound);
	bool		IsShunned(size uiCell, uint8 uiShuns);
};


SInt32Vec3	GetFineMiddle(SInt32Vec2 sFine, int32 iHigh);
SInt32Vec2	GetWalkFine(SInt32Vec3 sPlace);
SInt32Vec2	GetWalkCell(SInt32Vec3 sPlace);
SInt32Vec2	GetFlat(SInt32Vec3 sPlace);
int32		GetLongerWay(SInt32Vec2 sOne, SInt32Vec2 sOther);


#endif // __FOOT_PATHS_H__

