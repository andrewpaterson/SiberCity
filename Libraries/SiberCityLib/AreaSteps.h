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
#ifndef __AREA_STEPS_H__
#define __AREA_STEPS_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityGrid.h"
#include "CityRecords.h"
#include "CityRooms.h"


#define AREA_STEP	8		//Game cells to the back, as x + y, for each storey more that's shown.


//What's cut off at one height, whatever it's over.
struct SAreaStep
{
	int32	iSteps;			//How many storeys more than in the middle are shown of it.
	int32	iNear;			//The x + y of a building's middle,
	int32	iNearest;		//and of its nearest corner.
	int32	iFrom;			//A line's first row or column of game cells, if it's along x or y,
	int32	iTo;			//and past its last.
	int32	iHeight;		//What it runs at, in fine cells, and
	int32	iGround;		//its ground's.
	uint16	auiOf[2];		//The buildings that a walkway or a bridge goes from and to, or both lines where one goes over the other.
	bool	bAlongX;
};


//How much of the city is shown over each place in it: what's behind the middle of the area has a storey more for each AREA_STEP
//that it's further back, and what's in front has fewer, so that neither hides what's looked at.
//
//All of a building has as many, by where its middle is, and what's in the middle of the area has as many as are asked for.  The
//railway and the motorway go right across the city, so they'd be in pieces if they went down in steps: each is all there or all
//gone.  A walkway or a bridge goes with the lower of its two buildings, and what's over a street with the higher one beside it, as
//it hangs on that.
class CAreaSteps
{
protected:
	CCityGrid*					mpcGrid;
	CArrayTemplate<SAreaStep>	masSteps;		//The lots' by their numbers, then the lines', where one goes over the other, and the crossings'.
	CArrayTemplate<uint16>		mauiCells;		//Which of them each of the city's game cells has, or CITY_NONE in a street.
	size						muiLots;
	size						muiLines;
	uint16						muiOver;		//Where the motorway goes over the railway, or CITY_NONE.
	int32						miMostInFront;	//Of the storeys more that buildings have some of which is in front of the middle.

public:
	void	Init(void);
	void	Kill(void);

	void	Make(CCityGrid* pcGrid, CCityRecords* pcRecords, CCityRooms* pcRooms);
	void	Find(SInt32Vec2 sMiddle, int32 iLevels, int32 iGround);

	bool	IsEmpty(void) const;
	uint16	GetIndex(int32 x, int32 y);
	int32	Get(int32 x, int32 y);
	int32	GetMostInFront(void) const;

protected:
	void		AddLots(CCityRecords* pcRecords);
	void		AddLines(CCityRecords* pcRecords);
	uint16		AddLine(const SCityLine* psLine);
	bool		IsIn(const SCityLine* psLine, int32 x, int32 y);
	void		AddCrossings(CCityRooms* pcRooms);
	SAreaStep*	Add(uint16* puiIndex);
	void		Mark(int32 iX, int32 iY, int32 iWidth, int32 iDepth, uint16 uiIndex);
	void		FindLines(SInt32Vec2 sMiddle, int32 iLevels, int32 iGround);
	void		LowerInFront(SInt32Vec2 sMiddle, int32 iLevels);
};


int32	GetStepsBack(int32 iBack);
int32	GetStoreysLower(int32 iGround, int32 iThere);


#endif // __AREA_STEPS_H__

