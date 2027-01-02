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
#include "SavedView.h"


#define CITY_VIEW_ALL_LEVELS	CITY_AREA_ALL_LEVELS
#define CITY_VIEW_LOWEST_LEVEL	(-DEEPEST_STOREYS * LEVELS_IN_STOREY)	//Of those there can be under the ground's, which is 0.
#define CITY_VIEW_NO_STOREY		(-DEEPEST_STOREYS - 1)					//Nobody and nowhere indoors is looked at.


//Which part of a city is looked at, and how many of its levels are shown.  Where someone or somewhere indoors is looked at
//their storey's looked down into, and once they aren't there are as many levels again as there were before.
//
//The levels are over the ground in the middle, or while a storey's shown over the ground of the building it's in, which can be
//some way from there: what's in the middle of the area is the storey, and the ground there is behind it.
//
//The ground in the middle is always the city's, but for what's high up by its far edges: a point there that's gone to, or a tower
//whose top the view's moved up to, is in the middle with what's past the city beneath it.
//
//Under the ground it's the same a storey at a time: -1 level is the first storey down, looked down into, and -3 the one under that.  It
//stays down there as it's moved, and comes up for whoever or whatever is gone to over the ground.
//
//Each building has a storey fewer shown the further in front it is (CAreaSteps), from what's in the middle on one storey: the ground
//there, or the storey of whoever or whatever was last gone to.  That's the same however many levels are then chosen by hand, so that each
//storey more or fewer is one for every building, and none is ever passed over.  As the view's moved away by hand it comes down to the ground.
class CCityView
{
protected:
	SInt32Vec2	msMiddle;
	SInt32Vec2	msOffset;			//Of the area's middle from that cell's, in the area's pixels,
	SInt32Vec2	msPast;				//and how much further it is for somewhere high up by the city's edge, or 0.
	int32		miPastLevels;		//How many levels were shown when it went there.
	int32		miLevels;
	int32		miGround;			//The height of the ground they're over, or CITY_AREA_OWN_GROUND.
	SInt32Vec2	msOpened;			//Whose building that storey's of, for CCityArea::SetOpened.
	int32		miStorey;			//The one that's shown for someone or somewhere indoors, or CITY_VIEW_NO_STOREY.
	int32		miLevelsOutside;	//How many are shown once it isn't.
	int32		miMiddleStorey;		//What's in the middle is on it,
	int32		miMovedFor;			//and how far the view's been moved by hand since it last came down one, in game cells.
	bool		mbMoved;			//And the area isn't drawn there yet.

public:
	void		Init(SInt32Vec2 sMiddle, int32 iLevels);
	void		GetSaved(SSavedView* psDest) const;		//Its part of it.
	void		SetSaved(const SSavedView* psView);

	void		MoveTo(SInt32Vec2 sMiddle, SInt32Vec2 sOffset);
	void		MoveBy(Ptr<CCityArea> pArea, int32 x, int32 y);
	void		MoveFrom(Ptr<CCityArea> pArea, const CCityView* pcFrom, SInt32Vec2 sBy);
	void		KeepOver(Ptr<CCityArea> pArea);
	void		SetLevels(int32 iLevels);
	void		ChooseLevels(int32 iLevels, bool bFollows);
	void		ComeUp(void);
	void		ShowStorey(int32 iStorey, int32 iGround = CITY_AREA_OWN_GROUND, SInt32Vec2 sOpened = SInt32Vec2(CITY_AREA_NOT_OPENED, CITY_AREA_NOT_OPENED));
	void		GoToPerson(CCitySimulation* pcSimulation, Ptr<CCityArea> pArea, uint16 uiWho, bool bAlways, bool bCut);
	bool		ShowStoreyOf(CCitySimulation* pcSimulation, uint16 uiWho, bool bCut, SInt32Vec3* psDest);	//The levels up to somebody's, and where they are.  False if they're not shown.
	void		GoToPlace(CCitySimulation* pcSimulation, Ptr<CCityArea> pArea, SPlace sPlace);
	void		GoToPoint(Ptr<CCityArea> pArea, SInt32Vec3 sPoint);
	void		SetMoved(void);
	void		SetDrawn(CCityGrid* pcGrid);
	void		ComeBack(void);

	SInt32Vec2	GetMiddle(void) const;
	SInt32Vec2	GetOffset(void) const;
	int32		GetLevels(void) const;
	int32		GetGround(void) const;
	SInt32Vec2	GetOpened(void) const;
	int32		GetStorey(void) const;
	int32		GetMiddleStorey(void) const;
	bool		IsMoved(void) const;
	bool		IsUnderGround(void) const;

protected:
	void		SetGround(int32 iGround);
	void		ComeDown(SInt32Vec2 sMiddle);
	void		Put(SInt32Vec2 sMiddle, SInt32Vec2 sOffset, SInt32Vec2 sPast);
};


#endif // __CITY_VIEW_H__

