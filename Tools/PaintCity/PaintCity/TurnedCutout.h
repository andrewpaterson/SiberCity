/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TURNED_CUTOUT_H__
#define __TURNED_CUTOUT_H__
#include "SiberCityLib/PersonPaintings.h"
#include "PeopleGuides.h"


//A way that somebody's painted sitting with their hands in their lap.
struct STurnedWay
{
	uint8	uiHeading;		//Of VEHICLE_HEADINGS.
	bool	bBack;
	float64	fTurn;			//Clockwise from how they're painted in every other pose, from in front or from behind.
};


extern const STurnedWay	gasTurnedWays[GUIDE_CELLS];			//The first two are those of every other pose.  The other headings are these in a mirror.
extern const uint8		gauiTurnedCells[TURNED_FACES];		//Which of them each of the ways between is.


bool	MakeTurnedGuide(const CPaintings* pcPaintings, EPaintedPerson ePerson);		//guides/<name> turned x.png.
bool	MakeTurnedStanding(const CPaintings* pcPaintings, EPaintedPerson ePerson);	//guides/<name> standing turned x.png.
bool	MakeTurnedSteps(const CPaintings* pcPaintings, EPaintedPerson ePerson);		//guides/<name> walk turned x.png, and run: the first step of each.  They're to have been painted standing.
bool	MakeTurnedStarts(const CPaintings* pcPaintings, EPaintedPerson ePerson);	//walks/<name> Walking turned <face> x.png, and Running, out of those once they're painted.
bool	IsPaintedTurned(const CPaintings* pcPaintings, EPaintedPerson ePerson);
CPixels	GetPaintedTurned(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay);								//Where the figure of them is.
CPixels	SwapTurnedArms(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay, EFigurePose ePose, EFigurePose eBase, const CPixels& cBase);		//cBase, which is eBase, with ePose's arms.
bool	IsTurnedStanding(const CPaintings* pcPaintings, EPaintedPerson ePerson);
CPixels	GetTurnedStanding(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iFace);
bool	IsTurnedGait(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iFace, EFigurePose ePose);
CPixels	GetTurnedStep(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iFace, EFigurePose ePose, int32 iStep);		//From 1.


#endif // __TURNED_CUTOUT_H__

