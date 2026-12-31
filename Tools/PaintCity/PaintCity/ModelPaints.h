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
#ifndef __MODEL_PAINTS_H__
#define __MODEL_PAINTS_H__
#include "Model.h"
#include "PythonMath.h"


#define PI_MODEL	3.141592653589793
#define MODEL_LIST	8


//The colours that most props are made in.
const SPaint	gsSteel		= {92, 110, 106, false};
const SPaint	gsPale		= {132, 146, 136, false};
const SPaint	gsDark		= {36, 48, 52, false};
const SPaint	gsMid		= {62, 80, 80, false};
const SPaint	gsBlack		= {18, 24, 28, false};
const SPaint	gsRubber	= {26, 32, 36, false};
const SPaint	gsCopper	= {120, 84, 60, false};
const SPaint	gsTeal		= {54, 84, 84, false};
const SPaint	gsOlive		= {92, 98, 74, false};
const SPaint	gsSand		= {128, 122, 100, false};
const SPaint	gsNavy		= {52, 64, 80, false};
const SPaint	gsAmber		= {240, 176, 92, false};
const SPaint	gsCyan		= {111, 208, 212, false};
const SPaint	gsPink		= {207, 144, 200, false};
const SPaint	gsRed		= {222, 78, 62, false};
const SPaint	gsWarm		= {244, 170, 84, false};
const SPaint	gsGreen		= {110, 200, 120, false};


typedef SFloat64Vec3	SPoint;


//A few numbers, or colours, that a paint can hold and that are given one after another: SNumbers(2.3, 4.6).
struct SNumbers
{
	int32	iNum;
	float64	af[MODEL_LIST];

	template<class... Args>
	SNumbers(Args... args) : iNum((int32)sizeof...(args)), af{(float64)args...} {}

	float64	Nearest(float64 f) const;									//How far the nearest is from f.
	bool	IsPast(float64 f, float64 fFrom, float64 fTo) const;		//Whether f is between so much and so much more than any.
};


struct SPaints
{
	int32	iNum;
	SPaint	as[MODEL_LIST];

	template<class... Args>
	SPaints(const SPaint& sFirst, Args... args) : iNum((int32)sizeof...(args) + 1), as{sFirst, args...} {}
};


CPaint	FanPaint(float64 x, float64 y, float64 fRadius, const SPaint& sElse);
CPaint	GrillePaint(const SPaint& sBase, float64 fStep, float64 fLow, float64 fHigh, float64 fMargin = 0, float64 fFrom = 0, float64 fTo = 0);
CPaint	PanelPaint(const SPaint& sBase, float64 fStep = 4, const SPaint& sSeam = {48, 62, 64, false});
CPaint	MetalPaint(const SPaint& sColour);
CPaint	MeshPaint(const SPaint& sWire, const SPaint& sBack);

SPaint	PaintGrate(const SPoint& p, const SPoint& n);	//A floor of steel bars.
CSolid*	AddPole(CSolids* pcParts, float64 x, float64 y, float64 fFrom, float64 fTo, float64 fRadius = .35, const CPaint& cPaint = gsSteel, uint16 uiKind = FK_Pole);
CSolid*	AddLamp(CSolids* pcParts, float64 x, float64 y, float64 z, float64 fRadius = .6, const SPaint& sColour = gsRed, uint16 uiKind = FK_WarningBeacon);
void	AddLattice(CSolids* pcParts, float64 x, float64 y, float64 fWideBelow, float64 fWideAbove, float64 fFrom, float64 fTo, float64 fStep);
void	AddYagi(CSolids* pcParts, float64 x, float64 y, float64 z, float64 fLength, int32 iRods, float64 fRod, const SPaint& sColour = {128, 142, 134, false}, float64 fDegrees = 0, bool bTall = false);
SPaint	GetLetters(const char* szText, const SPaint& sColour, float64 fWide, float64 fHigh, float64 u, float64 v, float64 fGap = .5);
CTexture	LettersTexture(const char* szText, const SPaint& sColour, float64 fWide, float64 fHigh, float64 fGap = .5);
const SPaint&	Choice(CPythonRandom* pcRandom, const SPaints& sPaints);


#endif // __MODEL_PAINTS_H__
