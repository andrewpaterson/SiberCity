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
#ifndef __AREA_SCENE_H__
#define __AREA_SCENE_H__
#include "AreaChanges.h"
#include "AreaDoors.h"
#include "AreaFans.h"
#include "AreaMarks.h"
#include "AreaMovers.h"
#include "AreaPanes.h"
#include "AreaSways.h"
#include "CellLines.h"
#include "CityAir.h"
#include "CitySmoke.h"
#include "DepthView.h"
#include "SmokeSources.h"
#include "WayLines.h"
#include "WindArrows.h"


class CPictureStore;


//What there is over an area of a city that goes on while it's looked at: people and vehicles, doors, fans, screens and signs, plants in the wind, windows that are lit
//or have somebody in them, what's left lying about, smoke, and the wind as arrows, the edges of the fine cells, how near everything is and the way that somebody has still to go if they're to be seen.  Find comes whenever the area's chosen anew, and Draw as
//often as it's drawn, with what moves where it is between two of the city's ticks.
class CAreaScene
{
protected:
	CAreaMovers		mcMovers;
	CAreaChanges	mcChanges;
	CAreaDoors		mcDoors;
	CAreaFans		mcFans;
	CAreaSways		mcSways;
	CAreaMarks		mcMarks;
	CAreaPanes		mcPanes;
	CCityAir		mcAir;
	CSmokeSources	mcSmokeSources;
	CCitySmoke		mcSmoke;
	CWindArrows		mcArrows;
	CCellLines		mcLines;
	CDepthView		mcDepths;
	CWayLines		mcWay;
	bool			mbArrows;		//There are some, as the wind's been seen.
	bool			mbLines;		//And so are there of these.
	bool			mbWay;			//And there's been a way.
	bool			mbShowWay;
	uint16			muiWayWho;		//Whose it is, as CWayLines::SetWhose has them.
	uint16			muiWayVehicle;
	uint16			muiWayTraffic;
	CCityGrid*		mpcGrid;		//Not held, nor is any of the rest of the city.

public:
	void	Init(CCity* pcCity, CCityBehaviour* pcPeople, CPictureStore* pcStore, const char* szPictures, bool bAirThread = true);	//Whether the air has a thread of its own.
	void	Kill(void);

	void	Find(Ptr<CCityArea> pArea, CCity* pcCity, CCityThreads* pcThreads);
	void	FindMovers(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int64 iMilliseconds);
	void	Draw(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int64 iMilliseconds, float32 fPart, bool bWind, bool bCells, bool bDepths);

	void	SetWay(bool bShow, uint16 uiWho, uint16 uiVehicle, uint16 uiTraffic);		//From the next time that it's drawn.

	CWayPoints*		GetWay(void);		//As it was drawn, or NULL if none's shown.
	CAreaMovers*	GetMovers(void);
};


#endif // __AREA_SCENE_H__
