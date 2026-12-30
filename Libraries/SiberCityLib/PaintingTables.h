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
#ifndef __PAINTING_TABLES_H__
#define __PAINTING_TABLES_H__
#include "PeopleTables.h"


//Written by "PaintCity people everyone", as the pictures in Pictures/People/Painted are.  Change them there.


#define PERSON_PAINTINGS		73
#define PAINTING_FRAMES			73
#define PAINTING_HEAD_FRAMES	4		//Upright, lying, bowed, and hanging with no neck to be seen.
#define PAINTING_BIT(x)			((uint32)1 << (x))


//What's cut from a painting of someone.  The legs are what's on them and on the feet, and a dress or a robe is all top.
enum EPaintingPart
{
	PP_Legs,
	PP_Top,
	PP_Pack,
	PP_Head,

	PP_Max,
};


//One of the people painted, and what each of their parts can be worn as, a bit for each style.
struct SPersonPainting
{
	const char*		szName;
	uint8			uiBuild;		//EPersonBuild.
	bool			bAlone;			//Whether the head goes with nothing but the same painting's top.
	bool			bGrey;			//Whether the head's only for whoever's hair is grey, who then has no other.
	uint8			uiCloth;		//The cloth the top and the legs are only worn in, or PERSON_CLOTHS for any.
	uint32			uiHeads;
	uint32			uiTops;
	uint32			uiMiddles;		//The legs are worn as both a middle
	uint32			uiLegs;			//and what's on the feet.
	uint32			uiPacks;
};


//Where the hips are from the feet in a frame, and the head from the hips.  They sway as they were painted to.
struct SPaintingJoints
{
	SPersonJoint	sHips;
	SPersonJoint	sHead;
};


//How a part's frames are laid out on a sheet.
struct SPaintingCell
{
	uint8			uiLeft;			//How far a picture goes from its joint.
	uint8			uiUp;
	uint8			uiWidth;
	uint8			uiHeight;
	uint8			uiFrames;
};


extern const SPersonPose		gasPaintingPoses[PO_Max];		//The legs' frames, and the top's.
extern const SPaintingCell		gasPaintingCells[PP_Max];
extern const SPersonPainting	gasPersonPaintings[PERSON_PAINTINGS];
extern const SPaintingJoints	gaaasPaintingJoints[PERSON_PAINTINGS][PERSON_FACES][PAINTING_FRAMES];


#endif // __PAINTING_TABLES_H__
