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
#ifndef __CITY_MAKER_H__
#define __CITY_MAKER_H__
#include "CityGrid.h"
#include "CityLayout.h"
#include "BusLines.h"
#include "CityRecords.h"
#include "CityTrees.h"
#include "CityFans.h"
#include "CityWindows.h"
#include "GroundMaker.h"
#include "PictureList.h"
#include "RoadGraph.h"


//Makes a whole city from a seed: its layout, what's on it as patterns of fine cells, and the list of pictures it needs.
//The same seed, size and place always make the same city.
class CCityMaker
{
public:
	CCityLayout		mcLayout;
	CPatternTable	mcPatterns;
	CCityGrid		mcGrid;
	CPictureList	mcPictures;
	CRoadGraph		mcRoads;
	CBusLines		mcBuses;
	CCityRooms		mcRooms;		//Of the buildings that are divided.
	CCityWindows	mcWindows;		//Of those rooms.
	CCityFans		mcFans;
	CCityRecords	mcRecords;		//What a simulation starts from.
	uint32			muiSeed;
	int32			miRelief;	//How far its ground rises and falls, in fine cells.
	size			muiDoorsCutOff;	//Those the ground outside is too high or too low for.
	size			muiFurnishings;	//What stands in its rooms.
	size			muiCrossingsBlocked;	//Parts of walkways and bridges that something was in the way of.
	bool			mbRoadsGood;		//False if the roads can't be told as nodes and edges, which the traffic and the buses go by.
	size			muiServiceVehicles;	//The city's own, parked where they belong.
	size			muiRoomsCutOff;	//Homes, and rooms that are everybody's, that can't be got to.

public:
	void	Init(void);
	void	Kill(void);

	void	Make(uint32 uiSeed, int32 iWidth = CITY_CELLS_IN_KILOMETRE, int32 iDepth = CITY_CELLS_IN_KILOMETRE, int32 iRelief = CITY_RELIEF, int32 iThreads = 1,
				int32 iPlace = CITY_NO_PLACE);
	void	MakeKinds(uint32 uiSeed);

protected:
	void	InitParts(void);
	void	Build(uint32 uiSeed, int32 iRelief, int32 iThreads, int32 iPlace, bool bScooterShops);
};


#endif // __CITY_MAKER_H__

