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
#ifndef __PAINTED_FIGURE_H__
#define __PAINTED_FIGURE_H__
#include "FigurePicture.h"
#include "PaintedPeople.h"
#include "PixelWork.h"


#define PAINTED_OUTLINE		Rgb(3, 6, 10)


//One of the painted people in a pose.
struct SPaintedPose
{
	SFigureLegs	sLegs;
	SFigureArms	sArms;
	SWearer		sWearer;
};


//A pixel of the figure, and where on it, from the feet, that is.
struct SPlacedPixel
{
	uint8			uiTag;		//EBodyTag.
	uint16			uiBone;
	float64			fBright;
	float64			fNear;
	SFloat64Vec3	sAt;		//From the joint, for the head.
};


typedef CPixelMap<SPlacedPixel>	CPlacedPixels;


//What the figure of someone looks like, and which slot each of its pixels is of: what's in the line round it isn't of any.
struct SDrawnPerson
{
	CPixels		cPixels;
	CSlotMap	cSlots;
};


void			PosePainted(SPaintedPose* psDest, const SPaintedPerson* psPerson, EFigurePose ePose, int32 iFrame);
void			DrawPaintedSlot(CFigurePicture* pcDest, const SPaintedPerson* psPerson, EWardrobeSlot eSlot, SPaintedPose* psPose, bool bBack, float64 fTurn = 0);		//Initialises it.  There's nothing in it if they've nothing on there.
void			DrawPlacedSlot(CPlacedPixels* pcDest, const SPaintedPerson* psPerson, EWardrobeSlot eSlot, SPaintedPose* psPose, bool bBack);		//The same, with where each is, and mesh left as that.
void			DrawPaintedFigure(CFigurePicture* pcDest, CFigure* pcFigure, const SGarment* psGarment, const SWearer* psWearer, const SFloat64Vec3& sAt, bool bBack);
SDrawnPerson	DrawPerson(EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack);
SDrawnPerson	DrawPerson(const SPaintedPerson* psPerson, EFigurePose ePose, int32 iFrame, bool bBack);			//Or somebody who isn't one of them.
SDrawnPerson	DrawTurned(EPaintedPerson ePerson, EFigurePose ePose, bool bBack, float64 fTurn, int32 iFrame = 0);					//So many degrees clockwise of the way they'd face.
SDrawnPerson	DrawPersonsSlot(EPaintedPerson ePerson, EWardrobeSlot eSlot, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn = 0);
SPoint			GetHeadJoint(EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn = 0);		//On their picture.
SPoint			GetHipsPlace(EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn = 0);		//From the feet's.


#endif // __PAINTED_FIGURE_H__

