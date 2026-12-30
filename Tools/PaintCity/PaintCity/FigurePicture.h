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
#ifndef __FIGURE_PICTURE_H__
#define __FIGURE_PICTURE_H__
#include "Wardrobe.h"


#define FIGURE_WIDE		64		//A whole figure's picture, and where its feet are on it.
#define FIGURE_HIGH		64
#define FIGURE_FEET_X	32
#define FIGURE_FEET_Y	57


//How a figure's looked at, and where on its picture its feet, or the joint it's on, are.
struct SFigureView
{
	bool			bBack;		//From behind.
	int32			iWide;
	int32			iHigh;
	int32			xFeet;
	int32			yFeet;
	SFloat64Vec3	sAt;		//What it's moved by.
	float64			fTurn;		//Degrees that it's turned round where it stands, clockwise from above.
};


struct SFigurePixel
{
	bool			bSeen;
	uint8			uiTag;		//EBodyTag.
	uint8			uiSlot;		//EWardrobeSlot, in a picture that others were put over each other in.
	uint16			uiBone;		//Of the middle of the pixel, with how far along it that is and which way it faces.
	float64			fAlong;
	SFloat64Vec3	sNormal;
	float64			fBright;
	float64			fNear;
	float64			fShade;		//How light it's painted: 1 is its own colour.
};


//One point of the few that are looked at in each pixel.
struct SFigureSample
{
	bool			bSeen;
	float64			fNear;
	SFigurePoint	sPoint;
};


//The nearest of a figure's balls at each point of its picture.
class CFigureSamples
{
protected:
	CArrayTemplate<SFigureSample>	masSamples;
	CArrayTemplate<int32>			maiTouched;			//Each pixel that anything's in, along each row and then the next, in the order that something was first put in it.
	CArrayTemplate<bool>			mabTouched;
	CArrayTemplate<bool>			mabRows;			//Which rows of those have anything in them.  The rest haven't been set to anything.
	SFigureView						msView;
	int32							miFiner;		//Points across each pixel, and down it.
	int32							miWide;
	int32							miHigh;

public:
	void			Init(const SFigureView* psView, int32 iFiner);
	void			Kill(void);

	void			Draw(CFigure* pcFigure, const SGarment* psGarment, const SWearer* psWearer);	//psGarment may be NULL.
	SFigureSample*	Get(int32 xPixel, int32 yPixel, int32 x, int32 y);			//NULL if there's nothing there.
	float64			GetBrightness(SFigureSample* psSample);
	void			GetTouched(CArrayTemplate<int32>* paiDest);					//Added to it.

protected:
	SFigureSample*	StartRow(int32 y);
	void			Touch(int32 x, int32 y);
	void			DrawBall(SBall* psBall, const SGarment* psGarment, const SWearer* psWearer);
	void			Mark(const SGarment* psGarment, const SWearer* psWearer);
};


class CFigurePicture
{
protected:
	CArrayTemplate<SFigurePixel>	masPixels;
	CArrayTemplate<int32>			maiSeen;		//Their places in masPixels, in the order that they were first put in.
	int32							miWide;
	int32							miHigh;

public:
	void			Init(int32 iWide, int32 iHigh);
	void			Kill(void);

	SFigurePixel*	Get(int32 x, int32 y);			//NULL if there's nothing there.
	SFigurePixel*	Add(int32 x, int32 y);
	void			PutOver(CFigurePicture* pcPicture, uint8 uiSlot);		//What's nearer in it than what's here.
	void			Shade(void);					//Sets each fShade, in a few steps with the edges darkened.

	size			NumSeen(void);
	SFigurePixel*	GetSeen(size ui, int32* px, int32* py);
};


void	DrawFigure(CFigurePicture* pcDest, CFigure* pcFigure, const SFigureView* psView, const SGarment* psGarment = NULL, const SWearer* psWearer = NULL);	//Initialises it.
void	DrawGarment(CFigurePicture* pcDest, const SFigureView* psView, const SGarment* psGarment, const SWearer* psWearer);	//The same, for what one makes.
float64	GetSouthEast(const SFigurePixel* psPixel, int32 y, int32 yFeet);		//How much further south and east than its joint a pixel's seen to be, in fine cells.
float64	GetSouthEastOf(float64 fNear, float64 fDown);						//The same of a point that's so near, and so many pixels below its joint.


#endif // __FIGURE_PICTURE_H__

