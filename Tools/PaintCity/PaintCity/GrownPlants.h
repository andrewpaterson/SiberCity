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
#ifndef __GROWN_PLANTS_H__
#define __GROWN_PLANTS_H__
#include "BaseLib/PrimitiveTypes.h"


#define PLANT_RAMP		7		//The most colours that there are of one thing.
#define PLANT_LEAFY		4		//Stages with leaves.
#define PLANT_DYING		3
#define PLANT_DEAD		4
#define PLANT_STAGES	5


//Dark to light, as 0xrrggbb.
struct SPlantRamp
{
	int32	iNum;
	uint32	auiColours[PLANT_RAMP];
};


//Which stages' leaves are told from wood by being yellow or brown, and not only green.
enum EPlantYellow
{
	PY_Dying,
	PY_Thin,		//And dying.
	PY_Always,
};


typedef bool (*PlantColourFunction)(int32 r, int32 g, int32 b);


//The colours that a plant has in the game, and how to tell what a pixel of TreeBuilder's drawing is.
struct SPlantLook
{
	const SPlantRamp*	apsLeaves[PLANT_LEAFY];
	const SPlantRamp*	apsFlowers[PLANT_LEAFY];	//NULL in a stage that has none.
	const SPlantRamp*	psWood;
	const SPlantRamp*	psDead;						//Wood, once it's dead.
	PlantColourFunction	fIsFlower;
	PlantColourFunction	fIsLeaf;					//NULL for one whose leaves are green, or yellow as eYellow says.
	EPlantYellow		eYellow;
	bool				bPale;						//Its bark's light even in its own shade.
};


//A turn's picture in the game, in pixels.
struct SPlantSize
{
	int32	iWide;
	int32	iHigh;
	int32	iFoot;		//The row that the trunk stands on.
	int32	iLayers;
};


struct SGrownTree
{
	const char*			szName;
	const char*			szOptions;		//TreeBuilder's.
	const SPlantSize*	psSize;
	int32				iHigh;			//In pixels.
	bool				bBush;			//It has leaves to the ground.
	int32				iLoose;			//A group of pixels this small that touches nothing is left out.  It's more where whole sprays hang by stalks too thin to show.
	int32				iStem;			//How much of a bush's shows below its leaves.  One with none has a thin one behind them.
	float64				fTwigs;			//How much of a pixel has to be wood for it to show.
	SPlantLook			sLook;
};


struct SGrownHedge
{
	const char*			szName;
	const char*			szOptions;
	int32				iPlants;		//To a game cell.
	SPlantLook			sLook;
};


int32				NumGrownTrees(void);
const SGrownTree*	GetGrownTree(int32 iTree);
const SGrownTree*	FindGrownTree(const char* szName);		//NULL if it isn't one.
int32				NumGrownHedges(void);
const SGrownHedge*	GetGrownHedge(int32 iHedge);
const SGrownHedge*	FindGrownHedge(const char* szName);
const char*			GetPlantStageName(int32 iStage);		//lush, well, thin, dying or dead.


#endif // __GROWN_PLANTS_H__

