/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SMALL_PLANTS_H__
#define __SMALL_PLANTS_H__
#include "Guide.h"
#include "PropPictures.h"
#include "SwayLayers.h"
#include "PlantHalves.h"
#include "PlantPot.h"


#define PLANT_LONG		46		//Pixels: as high as a person.  What's longer has a lower and an upper part.
#define PLANT_WIDE		32		//A wider bush has two parts, side by side.


//A prop that's all one small plant, which the wind bends from its foot.
struct SSmallPlant
{
	uint16	uiProp;
	bool	bBush;			//It's as wide as it's high, and not blades or stalks.
	bool	bScattered;		//It's stalks that come up all over its game cell, and not out of one place.
	bool	bHalves;		//It's cut down its middle, between its stems, and each half bends by itself.
	bool	bPot;			//It's in a box of earth, which stays still.
	bool	bBare;			//It has no leaves for the wind to catch, so it goes half as far.
};


//Makes a layer of what's painted of a small plant's own picture, or one of each half of it, and says how much of each of its springs' movement is seen where
//on it.
//
//One that's long or wide has a second spring, which is a layer with no picture (SWH_PlantPart).  What's between the two moves by some of both, so nothing
//comes apart.
class CPlantCutter
{
protected:
	CColourPicture*	mpcPicture;		//Not held.
	CDepthPicture*	mpcDepths;
	CPlantHalves	mcHalves;
	CPlantPot		mcPot;
	bool			mbScattered;
	bool			mbHalves;
	bool			mbPot;
	bool			mbBush;
	bool			mbLong;
	bool			mbWide;
	int32			miNearer;		//How much nearer than its picture says it is, for where it is in its game cell.
	SInt32Vec2		msFrom;			//What's painted of the picture begins here, and
	SInt32Vec2		msSize;			//is this large: the plant, and its box if it's in one.
	SInt32Vec2		msCorner;		//Where that is from the game cell's corner, on the screen.
	SInt32Vec2		msMiddle;		//The game cell's middle, from there.
	int32			miTop;			//The rows that the plant goes from and
	int32			miFoot;			//to, which is the one under it.
	int32			miLeft;
	int32			miRight;

public:
	void	Cut(CSwayView* pcDest, const SSmallPlant* psPlant, SPropPicture* psPicture, CDepthPicture* pcDepths, SInt32Vec2 sHome);

protected:
	bool	IsPlant(int32 x, int32 y);
	bool	FindSides(void);
	bool	IsIn(int32 x, int32 y, bool bRight);
	void	AddPot(CSwayView* pcDest);
	void	AddLayers(CSwayView* pcDest, bool bRight);
	int32	FindBend(void);
	void	SetCorners(SSwayLayer* psLayer);
};


size				NumSmallPlants(void);
const SSmallPlant*	GetSmallPlant(size uiPlant);


#endif // __SMALL_PLANTS_H__

