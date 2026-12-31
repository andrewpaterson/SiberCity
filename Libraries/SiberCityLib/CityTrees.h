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
#ifndef __CITY_TREES_H__
#define __CITY_TREES_H__
#include "ProceduralLib/PlantPlaces.h"
#include "CityFormat.h"


#define CITY_NO_PLACE		-1		//Instead of a place of PlantPlaces.h: every kind of tree there are pictures of is as likely as any other.
#define CITY_PICTURED_TREES	17
#define TREE_PROPS			4		//A large tree's in one of its healths: one for each of its game cells.


//The trees of the place a city is in (PlantPlaces.h), of those there are pictures of: each as common as it was counted there, on the kind of
//ground it was counted on.
class CCityTrees
{
protected:
	SPlaceTree	maasTrees[PGR_NumGrounds][CITY_PICTURED_TREES];
	int32		maiNumTrees[PGR_NumGrounds];

public:
	void	Init(int32 iPlace);
	void	Kill(void);

	bool	HasPlace(void);  //False for no place, and for one none of whose trees there's a picture of.
	//uiChance has to go well past how many trees were counted there, or the last of its kinds are never picked.
	uint16	Pick(EPlantGround eGround, uint32 uiChance, uint32 uiWhich);  //The best of its healths.  Which is which of its pictures, if it has several.
	uint16	PickStreet(uint16 uiProp, uint32 uiChance);  //One of the pavements' small trees in place of another.  Any other prop is as it was.

protected:
	void	Gather(int32 iPlace, EPlantGround eGround);
};


EPlantGround	GetTreeGround(ELotUse eUse);
uint16			GetTreePicture(uint16 uiProp, uint32 uiWhich);  //One of a kind's pictures, which are of two trees or one in three sizes, from its first.
bool			IsStreetTree(uint16 uiProp);  //One of the pavements' small trees, at its best.


#endif // __CITY_TREES_H__

