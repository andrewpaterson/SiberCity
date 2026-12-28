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
#ifndef __LIMB_PAINTS_H__
#define __LIMB_PAINTS_H__
#include "LimbFigure.h"


//A colour, and whose it is.
struct SLimbColour
{
	bool	bFound;
	SPaint	sPaint;
	uint8	uiWhose;	//EPaintWhose.
};


//One of the pixels that a limb was painted with, and where on it that is.
struct SLimbPaint
{
	SOnLimb	sOn;
	SPaint	sPaint;
	uint8	uiWhose;
};


//A limb as it was painted in one step, where it shows and is like the figure's.
struct SLimbSample
{
	float64				fGood;
	int32				iStep;
	CListOf<SLimbPaint>	cPaints;
};


typedef CListOf<SLimbSample>	CLimbSample;


//Every limb of a part, the step that it came out best in first.
struct SLimbSamples
{
	CLimbSample	ac[LB_Max];
};


SLimbSamples	TakeSamples(EPaintedPerson ePerson, const SGamePerson* psGame, const SLimbSteps* psSteps, EFigurePose ePose, ECutPart ePart);
void			PutFirst(CLimbSample* pcSample, const int32* aiSteps, int32 iSteps);		//Those of some steps before the rest.
CLimbSample		TakeSteps(const CLimbSample& cSample, const int32* aiSteps, int32 iSteps);	//Only those.
CLimbSample		TakeOwn(const CLimbSample& cSample);		//Without what's skin.
SLimbColour		FindPainted(const CLimbSample& cSample, const SOnLimb& sOn);			//The colour that a limb was painted there, from the first of its pictures that has it.
SLimbColour		GetNet(EPaintedPerson ePerson, const SLimbPixel& sPixel, const SPoint& sAt, const SLimbFigure* psFigure);	//A pixel of a mesh sleeve or stocking: skin and thread in turn, by where the limb's joint is, so that they go with it.
SPaint			LightSkin(EPaintedPerson ePerson, float64 fBright);				//Bare skin of somebody's own, as light falls on it.
void			Settle(CGamePixels* pcPixels, const CPointSet& cKeep);				//Single pixels unlike all of those round them, which taking the nearest of what was painted leaves, made like most of those.
bool			IsMostlyBare(const SLimbSteps* psSteps, const SLimbSteps* psMore);	//Whether the figure's hands have nothing on them.  psMore may be NULL.
void			DressLimbs(SGamePerson* psGame, EPaintedPerson ePerson, EFigurePose ePose, const SLimbSteps* psPainted, const SLimbSteps* psShown);	//The top's and the legs' pixels in all of a gait's steps, with each limb painted once.  psPainted is where they were painted, and psShown where they're to be.


#endif // __LIMB_PAINTS_H__

