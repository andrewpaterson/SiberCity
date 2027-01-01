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
#ifndef __PLANT_PIXELS_H__
#define __PLANT_PIXELS_H__
#include "GrownPlants.h"
#include "PixelWork.h"
#include "Sheet.h"


#define DRAWN_SCALE		4		//TreeBuilder's pixels to one of its own at scale 1.
#define DRAWN_TURNS		4		//Side by side in its picture.
#define TREE_TURN_WIDE	188		//A turn of one plant's drawing at scale 1,
#define TREE_TURN_HIGH	224
#define TREE_FOOT_X		94		//and where its trunk stands in it.
#define TREE_FOOT_Y		180
#define PLANT_INK		Rgb(12, 16, 16)


enum EPlantKind
{
	PK_Leaf,
	PK_Flower,
	PK_Wood,
	PK_Kinds,
};


//A pixel of a plant that has the game's size, but not its colours yet.
struct SPlantPixel
{
	float64		fLight;		//Of 255.
	EPlantKind	eKind;
};


typedef CPixelMap<SPlantPixel>	CPlantPixels;


//Which part of a drawing goes where when it's made the game's size.
struct SPlantCut
{
	SPlantSize	sSize;			//What it's to be.
	int32		iTurnWide;		//A turn of the drawing at scale 1,
	float64		fFootAcross;	//and where its trunk stands in that.
	int32		iFootDown;
	float64		fFactor;
	int32		iUp;			//How far up it goes, so that a bush's leaves don't hang below its foot.
};


//From how dark to how light each kind is in all of a stage's turns, and from which row to which there are leaves, so that no layer or turn is lighter than its
//neighbours.
struct SPlantShades
{
	float64	afLow[PK_Kinds];
	float64	afHigh[PK_Kinds];
	int32	iTop;
	int32	iBottom;		//The row after the last.
};


bool			FindDrawn(CSheet* pcDrawing, int32 iTurn, SPoint* psFrom, SPoint* psTo);		//What a turn has in it, from the turn's own corner.  False if that's nothing.
bool			IsDrawn(CSheet* pcDrawing, int32 x, int32 y);
CPlantPixels	ShrinkPlant(const SPlantLook* psLook, float64 fTwigs, int32 iStage, CSheet* pcDrawing, int32 iTurn, const SPlantCut& sCut);
SPlantShades	GetPlantShades(const CPlantPixels* acTurns);
CPixels			ColourPlant(const SPlantLook* psLook, int32 iStage, const CPlantPixels& cPlant, const SPlantShades& sShades, bool bSloped);	//How high up a leaf is goes by
																							//the ground beside it if it's sloped, which goes down to the right.
SPaint			GetRampPaint(const SPlantRamp* psRamp, int32 iTone);


#endif // __PLANT_PIXELS_H__

