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
#ifndef __LIMB_FIGURE_H__
#define __LIMB_FIGURE_H__
#include "GameParts.h"
#include "PersonModel.h"


//In the order of their names, which is what goes first of two that a place is as near to as each other.
enum ELimb
{
	LB_Body,
	LB_LeftArm,			//Down to the elbow, and the hand's from there.
	LB_LeftFoot,
	LB_LeftHand,
	LB_LeftShin,
	LB_LeftThigh,
	LB_RightArm,
	LB_RightFoot,
	LB_RightHand,
	LB_RightShin,
	LB_RightThigh,
	LB_Seat,
	LB_Skirt,

	LB_Max,
	LB_None = LB_Max,
};


#define LIMB_BIT(e)		(1u << (e))
#define ARM_BITS		(LIMB_BIT(LB_LeftArm) | LIMB_BIT(LB_RightArm))
#define HAND_BITS		(LIMB_BIT(LB_LeftHand) | LIMB_BIT(LB_RightHand))
#define SEAT_BITS		(LIMB_BIT(LB_Seat) | LIMB_BIT(LB_Skirt) | LIMB_BIT(LB_LeftThigh) | LIMB_BIT(LB_RightThigh))


//What a pixel of the figure is of, and where on it that is.
struct SLimbPixel
{
	uint8			uiLimb;		//ELimb.
	uint8			uiTag;		//EBodyTag.
	float64			fBright;
	float64			fNear;
	SFloat64Vec3	sAt;
};


typedef CPixelMap<SLimbPixel>	CLimbPixels;


struct SLimbEnds
{
	SFloat64Vec3	sFrom;
	SFloat64Vec3	sTo;
};


//Someone's figure in one step, with each part of it whole, and where every limb is.
struct SLimbFigure
{
	bool		bBack;
	CLimbPixels	ac[CP_Max];
	SLimbEnds	as[LB_Max];		//The trunk's is from the hips to the neck, and the seat's from the hips.
};


//Someone's steps, from 1.
struct SLimbSteps
{
	SLimbFigure	as[FIGURE_STEPS];

	const SLimbFigure*	Get(int32 iStep) const { return &as[iStep - 1]; }
};


//How far along a limb a place on it is, in pixels, and how far across it as it's seen.
struct SOnLimb
{
	float64	fAlong;
	float64	fAcross;
};


void		DrawLimbs(SLimbFigure* psDest, EPaintedPerson ePerson, EFigurePose ePose, int32 iStep, bool bBack, bool bLowered);	//bLowered is with the arm that swings ahead hanging lower, when it's a walk from behind.
void		DrawLimbSteps(SLimbSteps* psDest, EPaintedPerson ePerson, EFigurePose ePose, bool bBack, bool bLowered);
ELimb		GetLimb(ECutPart ePart, uint16 uiBone);			//The limb a bone's on, or LB_None for what's worn on whichever it's nearest.
SOnLimb		GetOnLimb(const SLimbPixel& sPixel, const SLimbFigure* psFigure);
CPointSet	FindHand(const CLimbPixels& cTop, const SLimbFigure* psFigure, ELimb eHand);		//The end of a forearm: the figure's sleeves cover most of its hands.
SPoint		FindFit(const CPointSet& a, const CPointSet& b);		//How far the pixels a are from the pixels b.
bool		IsArm(uint8 uiLimb);
bool		IsHand(uint8 uiLimb);
bool		IsBare(uint8 uiTag);		//Skin, or mesh over it.


#endif // __LIMB_FIGURE_H__

