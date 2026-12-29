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
#ifndef __PERSON_MODEL_H__
#define __PERSON_MODEL_H__
#include "PaintedFigure.h"


#define LINE_DARK	30			//The line round someone's no brighter.


//What someone's cut into.  The legs are all that's below the waist, trousers and all.
enum ECutPart
{
	CP_Legs,
	CP_Top,
	CP_Pack,
	CP_Head,

	CP_Max,
	CP_None = CP_Max,
};


struct SNearPaint
{
	SPaint	sPaint;
	float64	fNear;		//How near it is, in fine cells.
};


struct SSeenPaint
{
	uint8	uiPart;		//ECutPart.
	SPaint	sPaint;
	float64	fNear;
};


typedef CPixelMap<SNearPaint>	CNearPixels;
typedef CPixelMap<SSeenPaint>	CSeenPixels;


//The figure of someone, each part of it whole, whatever's in front of it.
struct SPersonModel
{
	CNearPixels	ac[CP_Max];
	bool		bPack;		//Whether they've one on.
};


ECutPart		GetPartOf(EWardrobeSlot eSlot);
SPersonModel	MakeModel(const SPaintedPerson* psPerson, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn = 0);
CNearPixels		MakeModelSlot(const SPaintedPerson* psPerson, EWardrobeSlot eSlot, EFigurePose ePose, int32 iFrame, bool bBack);
CSeenPixels		GetSeen(const SPersonModel& sModel);								//What isn't behind another part.
CPixels			RemoveOutline(const CPixels& cPixels);
SPoint			FindMoved(const CPixels& cPixels, const CSeenPixels& cSeen);		//How far what was painted is from its model.
SPoint			FindPartMoved(const CPixels& cPixels, const CNearPixels& cPart);			//The same of one part.
CPaints			GetPaints(const SShades& sShades);
bool			HasPaint(const CPaints& cPaints, const SPaint& sPaint);
bool			IsShirt(EPaintedPerson ePerson, const SPaint& sPaint);				//Whether a colour that's near a skin's is really what they've on.


#endif // __PERSON_MODEL_H__

