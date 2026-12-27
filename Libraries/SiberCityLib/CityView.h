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
#ifndef __CITY_VIEW_H__
#define __CITY_VIEW_H__
#include "CityArea.h"
#include "CitySimulation.h"


#define CITY_VIEW_ALL_LEVELS	41		//The tallest building's storeys and its roof.


//Which part of a city is looked at, and how many of its levels are shown.  Where someone or somewhere indoors is looked at
//their storey's looked down into, and once they aren't there are as many levels again as there were before.
//
//The ground in the middle is always the city's, but for a point that's gone to: one that's high up by the edge is in the middle
//with what's past the city beneath it, until the view's moved.
class CCityView
{
protected:
	SInt32Vec2	msMiddle;
	SInt32Vec2	msOffset;			//Of the area's middle from that cell's, in the area's pixels,
	SInt32Vec2	msPast;				//and how much further it is for somewhere high up by the city's edge, or 0.
	int32		miLevels;
	int32		miStorey;			//The one that's shown for someone or somewhere indoors, or -1.
	int32		miLevelsOutside;	//How many are shown once it isn't.
	bool		mbMoved;			//And the area isn't drawn there yet.

public:
	void		Init(SInt32Vec2 sMiddle, int32 iLevels);

	void		MoveTo(SInt32Vec2 sMiddle, SInt32Vec2 sOffset);
	void		MoveBy(int32 x, int32 y);
	void		SetLevels(int32 iLevels);
	void		ChooseLevels(int32 iLevels, bool bFollows);
	void		ShowStorey(int32 iStorey);
	void		GoToPerson(CCitySimulation* pcSimulation, Ptr<CCityArea> pArea, uint16 uiWho, bool bAlways, bool bCut);
	void		GoToPlace(CCitySimulation* pcSimulation, Ptr<CCityArea> pArea, SPlace sPlace);
	void		GoToPoint(Ptr<CCityArea> pArea, SInt32Vec3 sPoint);
	void		SetMoved(void);
	void		SetDrawn(CCityGrid* pcGrid);
	void		ComeBack(void);

	SInt32Vec2	GetMiddle(void) const;
	SInt32Vec2	GetOffset(void) const;
	int32		GetLevels(void) const;
	int32		GetStorey(void) const;
	bool		IsMoved(void) const;

protected:
	void		Put(SInt32Vec2 sMiddle, SInt32Vec2 sOffset, SInt32Vec2 sPast);
};


#endif // __CITY_VIEW_H__

