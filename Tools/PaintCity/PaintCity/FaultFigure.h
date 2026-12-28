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
#ifndef __FAULT_FIGURE_H__
#define __FAULT_FIGURE_H__
#include "LimbFigure.h"


#define NEAR_LIMB		13			//How far something of a person's may be from the figure and still be a limb's, squared.
#define NO_LIMB_NEAR	99			//And how far it is if it's further than that.


//What a colour is, coarsely enough that shading alone doesn't change it.
enum EPixelKind
{
	PK_White,
	PK_Lit,
	PK_Skin,
	PK_Hair,
	PK_Green,
	PK_Brown,
	PK_Grey,
	PK_Dark,

	PK_Max,
};


//So many pixels of each kind, or so many more than is usual.
struct SKindSizes
{
	uint32	uiKinds;			//A bit for each that's known.
	float64	af[PK_Max];

			SKindSizes();
	void	Add(EPixelKind eKind, float64 f);
	bool	Has(int32 iKind) const { return (uiKinds & (1 << iKind)) != 0; }
	float64	Get(int32 iKind) const { return af[iKind]; }
	float64	GetAll(void) const;
};


//A pixel of the figure that someone was painted over.
struct SFigurePaint
{
	uint8	uiLimb;		//ELimb: a shin's is its foot's too.
	uint8	uiTag;		//EBodyTag.
	SPaint	sPaint;
	float64	fNear;
};


struct SLimbNear
{
	uint8	uiLimb;		//ELimb, or LB_None if none's near.
	int32	iFar;		//Squared.
};


typedef CPixelMap<SFigurePaint>	CFigurePaints;
typedef CPixelMap<SLimbNear>	CLimbsNear;


//Someone as the game draws them, and the figure they were painted over, moved to where they are.
struct SBesideFigure
{
	CGamePixels		acGame[CP_Max];			//Where the figure's drawn.
	CSlotMap		cFront;					//Which part of them, an ECutPart, is in front at each place.
	CFigurePaints	acFigure[CP_Max];
	CSlotMap		cFigureFront;
	CLimbsNear		acLimbs[CP_Max];		//Which limb each pixel of their legs and top is of.

	bool			IsInFront(ECutPart ePart, const SPoint& sAt) const;
	bool			IsFigureInFront(ECutPart ePart, const SPoint& sAt) const;
};


EPixelKind	GetKind(const SPaint& sPaint, uint8 uiWhose = PW_Own);
float64		GetEyeCatch(int32 iKind);				//How much more a pixel of one kind catches the eye than another.
const char*	GetKindName(int32 iKind);
const char*	GetLimbName(ELimb eLimb);
void		DrawFigurePaints(SBesideFigure* psDest, EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack);		//Only acFigure.
float64		Median(CListOf<float64> cNumbers);		//There has to be one.
CListOf<CPoints>	FindBits(CPointSet cPoints);		//Those that touch, at corners too.
void		PutBeside(SBesideFigure* psDest, const SGamePerson* psGame, EPaintedPerson ePerson, EFigurePose ePose, int32 iStep, bool bBack, bool bFarFist);		//iStep's from 1, or 0 for a pose.  bFarFist is with the figure's far fist where it's up beside the head.


#endif // __FAULT_FIGURE_H__

