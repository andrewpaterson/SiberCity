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
#ifndef __PEOPLE_PAINT_H__
#define __PEOPLE_PAINT_H__
#include "PeopleOutfits.h"


#define MOST_GARMENTS	24		//In a slot.
#define PAINTED_PARTS	(WS_Max * MOST_GARMENTS * 2)	//From in front and behind.


//A pixel that was painted, by where it is on the body.
struct SPaintedSpot
{
	SFloat64Vec3	sNormal;
	float64			fAlong;
	float64			fBright;	//How much brighter than its colour it was painted.
	uint16			uiBone;
	uint8			uiTag;
};


//What was painted of a garment, from in front or behind.
struct SPaintedPart
{
	float64							fKept;		//How much of it was painted the colour it's meant to be: 0 is none, and it has no spots.
	CArrayTemplate<SPaintedSpot>	asSpots;
};


//What PixelLab painted on people who were standing, carried to every other pose.  What was painted another colour than its model is
//of something else, as clothes get made up, and isn't used.
class CPeoplePaint
{
protected:
	SPaintedPart	masParts[PAINTED_PARTS];

public:
	bool			Init(void);			//False if a sheet can't be read, and it says so.
	void			Kill(void);

	SPaintedPart*	GetPart(EWardrobeSlot eSlot, int32 iGarment, bool bBack);
	void			Carry(CFigurePicture* pcPicture, EWardrobeSlot eSlot, int32 iGarment, bool bBack);		//Puts the light and folds of what was painted in its fShade.

protected:
	void			ReadSheet(CSheet* pcSheet, int32 iSheet);
	void			ReadOutfit(CSheet* pcSheet, int32 iSheet, int32 iOutfit, bool bBack);
	void			KeepBest(SPaintedPart* asRead, const int32* aiPixels, const int32* aiKept, const SPaintedOutfit* psOutfit, bool bBack);
};


bool	ListPaintedParts(int iArguments, char** aszArguments);		//How much of each was painted the colour it's meant to be.


#endif // __PEOPLE_PAINT_H__

