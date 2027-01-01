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
#include "BaseLib/Chars.h"
#include "BaseLib/PrimitiveTypes.h"


#define PLANT_RAMP		7		//The most colours that there are of one thing.
#define PLANT_LEAFY		4		//Stages with leaves.
#define PLANT_DYING		3
#define PLANT_DEAD		4
#define PLANT_STAGES	5
#define TREE_SIZES		3		//The most that a tree is drawn in.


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
	float64	fTimes;		//How many times as high as the smallest one the tree is.
};


struct SGrownTree
{
	const char*			szName;
	const char*			szOptions;					//TreeBuilder's, but for its age.
	const SPlantSize*	apsSizes[TREE_SIZES];		//The smallest first.  NULL for no more.
	int32				aiAges[TREE_SIZES];			//Older in a larger one, so that its leaves are as large.
	int32				iHigh;			//The smallest's, in pixels.
	bool				bBush;			//It has leaves to the ground.
	int32				iLoose;			//A group of pixels this small that touches nothing is left out.  It's more where whole sprays hang by stalks too thin to show.
	int32				iStem;			//How much of a bush's shows below its leaves.  One with none has a thin one behind them.
	float64				fTwigs;			//How much of a pixel has to be wood for it to show.
	SPlantLook			sLook;
};


//One that there's a picture of.  A tree there are two of has "birch" and "birch 2" for the smallest, "birch 3" and "birch 4" for the next, and so on.
struct SSizedTree
{
	CChars				szName;
	const SGrownTree*	psTree;
	const SPlantSize*	psSize;
	int32				iAge;
	int32				iHigh;
};


struct SGrownHedge
{
	const char*			szName;
	const char*			szOptions;
	int32				iPlants;		//To a game cell.
	SPlantLook			sLook;
};


//A small plant that stands in a prop's model, in a pot or tied to a stake (StandingPlant.h).
struct SGrownPot
{
	const char*			szName;
	const char*			szOptions;
	int32				iHigh;			//In pixels, from its foot.
	float64				fTwigs;
	bool				bStages;		//It has pictures of it well, thin and dead, and not only lush.
	SPlantLook			sLook;
};


int32				NumSizedTrees(void);
void				GetSizedTree(SSizedTree* psDest, int32 iTree);	//Its name is to be killed.
const SGrownTree*	FindGrownTree(const char* szName);				//Of one of its sizes.  NULL if it isn't one.
const char*			FindTreeNumber(const char* szName);				//The " 2" at the end of birch 2, or the end of one without.
int32				NumGrownHedges(void);
const SGrownHedge*	GetGrownHedge(int32 iHedge);
int32				NumGrownPots(void);
const SGrownPot*	GetGrownPot(int32 iPot);
const SGrownHedge*	FindGrownHedge(const char* szName);
const char*			GetPlantStageName(int32 iStage);		//lush, well, thin, dying or dead.


#endif // __GROWN_PLANTS_H__

