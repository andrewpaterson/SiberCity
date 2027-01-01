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
#ifndef __CITY_H__
#define __CITY_H__
#include "BaseLib/DataOnDisk.h"
#include "CityGrid.h"
#include "CityLayout.h"
#include "BusLines.h"
#include "CityRecords.h"
#include "CityFans.h"
#include "CityWindows.h"
#include "PictureList.h"
#include "RoadGraph.h"


//What was counted as a city was made, which nothing goes by afterwards but its reports, and whoever looks at bRoadsGood.
struct SCityMade
{
	size	uiDoorsCutOff;			//Those the ground outside is too high or too low for.
	size	uiYardGates;			//Those put in yards that a fire escape comes down in, to let whoever has out,
	size	uiGateSteps;			//and how many of them got steps such as a door has.
	size	uiFurnishings;			//What stands in its rooms.
	size	uiCrossingsBlocked;		//Parts of walkways and bridges that something was in the way of.
	size	uiServiceVehicles;		//The city's own, parked where they belong.
	size	uiRoomsCutOff;			//Homes, and rooms that are everybody's, that can't be got to.
	bool	bNumbersFit;			//False if there's more of something in it than its number can tell apart, so that some have another's.
	bool	bRoadsGood;				//False if the roads can't be told as nodes and edges, which the traffic and the buses go by.
};


//What a city is made from: the same again makes the same city (RemakeCity).
struct SCityRecipe
{
	uint32	uiSeed;
	int32	iWidth;			//In game cells.
	int32	iDepth;
	int32	iRelief;		//As high as its ground might rise, which may be more than it does.
	int32	iPlace;			//Whose trees it has, of PlantPlaces.h.
};

DATA_OF_FIXED_WIDTH(SCityRecipe, 20);


//A city as it stands: its layout, what's on it as patterns of fine cells, the pictures it needs, and what a simulation starts from.
//
//It owns all of these, and whatever's told of it holds a pointer to it, so it has to outlive them.  MakeCity fills one in.
class CCity
{
protected:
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
	int32			miRelief;		//How far its ground rises and falls, in fine cells.
	SCityMade		msMade;
	SCityRecipe		msRecipe;		//Nothing in a city that MakeCity didn't make.

public:
	void			Init(void);
	void			Kill(void);

	void			Clear(int32 iWidth, int32 iDepth);		//In game cells.  Its layout is empty and it has no parts until Begin.
	void			Begin(uint32 uiSeed);
	void			SetRelief(int32 iRelief);
	void			SetRecipe(const SCityRecipe* psRecipe);

	CCityLayout*	GetLayout(void);
	CPatternTable*	GetPatterns(void);
	CCityGrid*		GetGrid(void);
	CPictureList*	GetPictures(void);
	CRoadGraph*		GetRoads(void);
	CBusLines*		GetBuses(void);
	CCityRooms*		GetRooms(void);
	CCityWindows*	GetWindows(void);
	CCityFans*		GetFans(void);
	CCityRecords*	GetRecords(void);
	uint32			GetSeed(void);
	int32			GetRelief(void);
	SCityMade*		GetMade(void);
	const SCityRecipe*	GetRecipe(void);
	uint32			GetHash(void);

protected:
	void			InitParts(void);
};


#endif // __CITY_H__

