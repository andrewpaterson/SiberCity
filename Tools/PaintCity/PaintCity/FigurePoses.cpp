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
#include "PeopleGuns.h"
#include "FigurePoses.h"
#include "PythonMath.h"


#define FALLEN_BACK		1.2	//How far behind their feet they lie, so that they stay in the picture: six pixels across and three up.
#define FOOT_LENGTH		.62
#define HEEL_BACK		.12
#define LIE_HIGH		.45		//How high the hips are of someone who's lying down.
#define KNEES_FORWARD	.55		//Of where they were standing, once they're on them.


//How somebody goes, for someone as tall as the man.
struct SGait
{
	float64	fStep;
	float64	fLift;
	float64	fDrop;		//How much lower the hips are than when they're standing, and how much they go up and down.
	float64	fBob;
	float64	fLean;
	float64	fToe;		//How a toe points as it leaves the ground.
};


//Where a foot is, how high its ankle is and how its toe points.
struct SFoot
{
	float64	x;
	float64	z;
	float64	fToe;
};


//How an arm's swung from its shoulder, how much further its forearm is, and how far out each is, in degrees.
struct SArmSwing
{
	float64	fUpper;
	float64	fFore;
	float64	fOut;
	float64	fIn;
};


//The child is two thirds as high as the man, and their head isn't.
const SFigureBuild	gasFigureBuilds[FB_Max] =
{
	{"Man", 1.80, 1.72, .36, .40, 1.12, 2.24, .30, 1.32, 1.20, .66, false},
	{"Woman", 1.76, 1.68, .34, .42, .94, 2.12, .30, 1.22, 1.10, .64, true},
	{"Child", 1.08, 1.04, .28, .30, .72, 1.44, .20, .86, .78, .56, false},
};
const uint16		gauiSideBones[FIGURE_SIDES] = {RIGHT_BONE, LEFT_BONE};
const int32			gaiSides[FIGURE_SIDES] = {1, -1};
const int32			gaiLegFrames[LP_Max] = {1, 1, FIGURE_STEPS, FIGURE_STEPS, FIGURE_STEPS, 1, 1, 1, 1, 1, 1, 1, 1, 1};


//Each arm's as if it were their right, which is the first.  Whatever's done with one hand is done with their left, which shows past them
//from in front and from behind.
static const SArmSwing	gaasWorkSwings[AP_Max - AP_TypingRight][FIGURE_SIDES] =
{
	{{26, 78, 3, -16}, {6, 62, 3, -16}},		//Typing, by whose hand is up.
	{{6, 62, 3, -16}, {26, 78, 3, -16}},
	{{8, 92, 6, -26}, {8, 92, 6, -26}},			//Holding something close, and out to somebody.
	{{52, 36, 2, -10}, {52, 36, 2, -10}},
	{{2, 14, 9, -5}, {22, 58, 2, -4}},			//A pan, low and as it's tossed.
	{{2, 14, 9, -5}, {30, 88, 2, -4}},
	{{14, 66, 3, -18}, {88, 78, 8, -4}},		//A hammer by the head, and halfway down, with what's struck held.
	{{14, 66, 3, -18}, {54, 62, 4, -6}},
	{{14, 66, 3, -18}, {30, 44, 3, -8}},
	{{2, 14, 9, -5}, {118, 14, 2, -4}},			//A lever that's up.
	{{14, 82, 3, -26}, {12, 88, 3, -34}},		//On a board that's held.
	{{14, 82, 3, -26}, {18, 94, 6, -14}},
	{{-26, 92, 14, 6}, {-30, 96, 14, -1}},		//Round and round on a counter that's 1.5 under their shoulders, with their other hand on it.
	{{-26, 92, 14, 6}, {2, 65, 15, 31}},
	{{-26, 92, 14, 6}, {18, 45, 13, 0}},
	{{-26, 92, 14, 6}, {0, 67, 13, -33}},
	{{82, 22, 2, -8}, {104, 26, 2, -8}},		//Onto a shelf.
	{{4, 22, 2, -12}, {8, 24, 4, -12}},			//Over somebody who's lying or sitting.  No further forward, or from behind a hand's beside their head.
	{{-2, 30, 2, -18}, {22, 12, 6, -4}},
	{{4, 22, 2, -12}, {-14, 78, 4, -20}},
	{{16, 44, 4, -30}, {24, 40, 4, -26}},		//With both hands on a torch.
	{{2, 46, 6, -34}, {2, 46, 6, -34}},			//Hands together, low in front.
	{{58, 44, 10, -30}, {40, 58, 14, -34}},		//Round somebody.
	{{128, 104, 30, -34}, {128, 104, 30, -34}},	//Both hands over their head, that's down,
	{{96, 74, 52, 8}, {96, 74, 52, 8}},		//and both up.
	{}, {}, {}, {},								//With a weapon, which says where they are.
	{{-10, 62, 14, -40}, {-6, 66, 14, -40}},		//Falling: both hands at their belly,
	{{-22, 12, 6, 2}, {6, 14, 10, 2}},		//one of them coming away,
	{{-24, 4, 6, 4}, {-20, 4, 6, 4}},			//both on the ground,
	{{4, 66, 28, -20}, {-6, 84, 34, -10}},		//and their forearms along it.
	{{8, 56, 5, -34}, {10, 58, 5, -34}},		//Hands together in their lap.
};


static const SGait	gsWalk = {.84, .55, .16, .10, 3, -24};
static const SGait	gsDawdle = {.52, .30, .07, .05, 5, -24};
static const SGait	gsRun = {1.02, 1.50, .34, .20, 13, -38};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 SFigureBuild::GetHip(void) const
{
	return fThigh + fShin + fAnkle - .04;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SFigureBuild::IsGrown(void) const
{
	return GetHip() > 3;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 SFigureArms::GetTrunk(float64 fUp, float64 fForward) const
{
	return Sum(Sum(sHips, Scale(sUp, fTrunk * fUp)), Scale(sOut, fForward));
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground for the first half of a walk, and swung forward for the rest.
//
//////////////////////////////////////////////////////////////////////////
static void Stride(SFoot* psDest, const SGait* psGait, float64 fShort, float64 fAnkle, int32 iPhase)
{
	float64	fStep;
	float64	t;
	int32	p;

	fStep = psGait->fStep * fShort;
	p = PyRemainder(iPhase, FIGURE_STEPS);
	if (p < FIGURE_STEPS / 2)
	{
		psDest->x = fStep * (2 - p);
		psDest->z = fAnkle;
		psDest->fToe = 0;
		return;
	}
	t = (p - 4) / 4.0;
	psDest->x = fStep * (-2 + 4 * (t * t * (3 - 2 * t)));
	psDest->z = fAnkle + psGait->fLift * fShort * sin(FIGURE_PI * PyLesser(1, t * 1.15));
	psDest->fToe = psGait->fToe * (1 - t) + 16 * t * (1 - t) * 4 * ((t > .5) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const SGait* GetGait(ELegPose ePose)
{
	switch (ePose)
	{
	case LP_Walking:	return &gsWalk;
	case LP_Dawdling:	return &gsDawdle;
	case LP_Running:	return &gsRun;
	default:			return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the hips and both feet are, but for someone who's lying down.
//
//////////////////////////////////////////////////////////////////////////
static void PlaceFeet(SFigureLegs* psDest, SFoot* asFeet, const SFigureBuild* psBuild, ELegPose ePose, int32 iFrame)
{
	const SGait*	psGait;
	float64			fShort;
	float64			fAnkle;
	float64			fHigh;

	fAnkle = psBuild->fAnkle;
	fHigh = psBuild->GetHip();
	psDest->sHips = Vec(0, 0, 0);
	psDest->fLean = 0;
	asFeet[0] = {.10, fAnkle, 0};
	asFeet[1] = {-.06, fAnkle, 0};
	psGait = GetGait(ePose);
	if (psGait != NULL)
	{
		fShort = fHigh / gasFigureBuilds[FB_Man].GetHip();
		Stride(&asFeet[0], psGait, fShort, fAnkle, iFrame);
		Stride(&asFeet[1], psGait, fShort, fAnkle, iFrame + FIGURE_STEPS / 2);
		fHigh -= psGait->fDrop * fShort + psGait->fBob * fShort * cos(iFrame * FIGURE_PI / 2);
		psDest->fLean = psGait->fLean;
		psDest->sHips.x = -.05;
	}
	else if (ePose == LP_Sitting)
	{
		fHigh = psBuild->IsGrown() ? 2.25 : 1.9;
		asFeet[0] = {psBuild->fThigh - .08, fAnkle, 0};
		asFeet[1] = {psBuild->fThigh - .18, fAnkle, 0};
	}
	else if (ePose == LP_Crouching)
	{
		fHigh = psBuild->GetHip() * .4;
		asFeet[0] = {.75, fAnkle, 0};
		asFeet[1] = {-.55, fAnkle + .35, -45};
		psDest->fLean = 24;
	}
	else if (ePose == LP_Leaning)
	{
		psDest->sHips.x = -.35;
		asFeet[0] = {.55, fAnkle, 0};
		asFeet[1] = {.05, fAnkle, 0};
		fHigh -= .10;
		psDest->fLean = -5;
	}
	else if (ePose == LP_Bending)
	{
		psDest->sHips.x = -.65;
		fHigh -= .12;
		psDest->fLean = 40;
	}
	else if (ePose == LP_Stooping)
	{
		psDest->sHips.x = -.40;
		fHigh -= .06;
		psDest->fLean = 24;
	}
	else if (ePose == LP_FallingHit)
	{
		psDest->sHips.x = -.62;
		fHigh -= .26;
		psDest->fLean = 52;
		asFeet[1].x = -.36;
	}
	else if (ePose == LP_FallingKneeling)
	{
		psDest->sHips.x = -.40;
		fHigh = psBuild->fThigh * .86;
		asFeet[0] = {KNEES_FORWARD - psBuild->fShin, fAnkle + .30, -60};
		asFeet[1] = {KNEES_FORWARD - .15 - psBuild->fShin, fAnkle + .30, -60};
		psDest->fLean = 48;
	}
	else if (ePose == LP_FallingOnHands)
	{
		psDest->sHips.x = .05;
		fHigh = psBuild->fThigh * .98 + .2;
		asFeet[0] = {KNEES_FORWARD + .1 - psBuild->fShin, fAnkle + .10, -70};
		asFeet[1] = {KNEES_FORWARD - .25 - psBuild->fShin, fAnkle + .10, -70};
		psDest->fLean = 68;
	}
	psDest->sHips.z = fHigh;
}


//////////////////////////////////////////////////////////////////////////
//
// On their back, their head to -x.
//
//////////////////////////////////////////////////////////////////////////
static void LieDown(SFigureLegs* psDest, const SFigureBuild* psBuild)
{
	SLegJoints*	psLeg;
	float64		fLeg;
	int32		iSide;
	int32		y;

	fLeg = psBuild->fThigh + psBuild->fShin;
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psDest->asSides[iSide];
		y = gaiSides[iSide];
		psLeg->sHip = Vec(0, y * psBuild->fHips, LIE_HIGH);
		psLeg->sKnee = Vec(psBuild->fThigh, y * .42, .55);
		psLeg->sAnkle = Vec(fLeg, y * .40, .40);
		psLeg->sToe = Vec(fLeg + .15, y * .5, 1.0);
		psLeg->sHeel = Vec(fLeg + .1, y * .4, .25);
	}
	psDest->sHips = Vec(0, 0, LIE_HIGH);
	psDest->fLean = LYING_LEAN;
}


//////////////////////////////////////////////////////////////////////////
//
// On their front, their head to +x and off the ground.
//
//////////////////////////////////////////////////////////////////////////
static void LieAsFallen(SFigureLegs* psDest, const SFigureBuild* psBuild)
{
	SLegJoints*	psLeg;
	float64		xHips;
	float64		xAnkle;
	int32		iSide;
	int32		y;

	xHips = psBuild->fThigh * .3 - FALLEN_BACK;
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psDest->asSides[iSide];
		y = gaiSides[iSide];
		xAnkle = xHips - psBuild->fThigh - psBuild->fShin + ((y > 0) ? .1 : .25);
		psLeg->sHip = Vec(xHips, y * psBuild->fHips, LIE_HIGH);
		psLeg->sKnee = Vec(xHips - psBuild->fThigh, y * ((y > 0) ? .44 : .62), .34);
		psLeg->sAnkle = Vec(xAnkle, y * ((y > 0) ? .46 : .74), .34);
		psLeg->sToe = Vec(xAnkle - FOOT_LENGTH * .9, y * .62, .14);
		psLeg->sHeel = Vec(xAnkle - .1, y * .46, .52);
	}
	psDest->sHips = Vec(xHips, 0, LIE_HIGH);
	psDest->fLean = FALLEN_LEAN;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsFalling(EFigurePose ePose)
{
	return (FP_FallingHit <= ePose) && (ePose <= FP_Fallen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsAtWork(EFigurePose ePose)
{
	return (FP_SittingTypingRight <= ePose) && (ePose <= FP_StandingRaising);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsOneHanded(EArmPose ePose)
{
	return ((AP_PanLow <= ePose) && (ePose <= AP_Pulling)) || ((AP_WipingNear <= ePose) && (ePose <= AP_WipingIn));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsHoldingWeapon(EArmPose ePose)
{
	return (AP_Aiming <= ePose) && (ePose <= AP_Raising);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PoseLegs(SFigureLegs* psDest, const SFigureBuild* psBuild, ELegPose ePose, int32 iFrame)
{
	SFoot			asFeet[FIGURE_SIDES];
	SLegJoints*		psLeg;
	SFloat64Vec3	sTo;
	float64			fWide;
	float64			fLength;
	float64			fMost;
	float64			a;
	int32			iSide;
	int32			y;

	if (ePose == LP_Lying)
	{
		LieDown(psDest, psBuild);
		return;
	}
	if (ePose == LP_Fallen)
	{
		LieAsFallen(psDest, psBuild);
		return;
	}
	PlaceFeet(psDest, asFeet, psBuild, ePose, iFrame);
	fWide = ((ePose == LP_Standing) || (ePose == LP_Sitting) || (ePose == LP_Leaning) || (ePose == LP_Bending) || (ePose == LP_Stooping)) ? .46 : .34;
	fMost = psBuild->fThigh + psBuild->fShin - .02;
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psDest->asSides[iSide];
		y = gaiSides[iSide];
		psLeg->sHip = Sum(psDest->sHips, Vec(0, y * psBuild->fHips, 0));
		psLeg->sAnkle = Vec(asFeet[iSide].x, y * fWide, asFeet[iSide].z);
		sTo = Less(psLeg->sAnkle, psLeg->sHip);
		fLength = Length(sTo);
		if (fLength > fMost)
		{
			psLeg->sAnkle = Sum(psLeg->sHip, Scale(sTo, fMost / fLength));
		}
		psLeg->sKnee = BendBones(psLeg->sHip, psLeg->sAnkle, psBuild->fThigh, psBuild->fShin, Vec(1, y * .12, 0));
		a = PyRadians(asFeet[iSide].fToe);
		psLeg->sToe = Sum(psLeg->sAnkle, Vec(FOOT_LENGTH * cos(a), y * .08, FOOT_LENGTH * sin(a) - psBuild->fAnkle * FOOT_LENGTH));
		psLeg->sHeel = Sum(psLeg->sAnkle, Vec(-HEEL_BACK, 0, -psBuild->fAnkle * FOOT_LENGTH));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SwingArm(SArmSwing* psDest, EArmPose ePose, int32 y, float64 fWave, float64 fLean)
{
	*psDest = {2, 12, 9.0 * y, -5.0 * y};
	if (ePose == AP_Swinging)
	{
		*psDest = {-y * fWave * 24 + 2, 16 + PyGreater(0, -y * fWave) * 14, 9.0 * y, -5.0 * y};
	}
	else if (ePose == AP_Pumping)
	{
		*psDest = {-y * fWave * 46 - 4, 88, 9.0 * y, -5.0 * y};
	}
	else if (ePose == AP_Forward)
	{
		*psDest = {14, 72, 3.0 * y, -18.0 * y};
	}
	else if (ePose == AP_InPockets)
	{
		*psDest = {-20, 42, 17.0 * y, -30.0 * y};
	}
	else if ((ePose == AP_ToHead) && (y > 0))
	{
		*psDest = {38, 122, 10, -26};
	}
	else if ((ePose == AP_Reaching) && (y > 0))
	{
		*psDest = {62, 18, 2, -5};
	}
	else if (ePose >= AP_TypingRight)
	{
		*psDest = gaasWorkSwings[ePose - AP_TypingRight][(y > 0) ? 0 : 1];
		psDest->fOut *= y;
		psDest->fIn *= y;
	}
	if (fLean == LYING_LEAN)
	{
		//Beside them, on what they lie on.
		psDest->fUpper = 122;
		psDest->fFore = 6;
		psDest->fOut = 5.0 * y;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shoulders go against the hips.
//
//////////////////////////////////////////////////////////////////////////
static float64 TurnShoulder(EArmPose ePose, int32 y, float64 fWave)
{
	switch (ePose)
	{
	case AP_Swinging:	return -y * fWave * .16;
	case AP_Pumping:	return -y * fWave * .26;
	default:			return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PoseArms(SFigureArms* psDest, const SFigureBuild* psBuild, EArmPose ePose, int32 iFrame, float64 fLean, const SFloat64Vec3& sHips)
{
	SArmJoints*	psArm;
	SArmSwing	sSwing;
	float64		a;
	float64		fWave;
	int32		iSide;
	int32		y;

	a = PyRadians(fLean);
	psDest->sHips = sHips;
	psDest->sUp = Vec(sin(a), 0, cos(a));
	psDest->sOut = Vec(cos(a), 0, -sin(a));
	psDest->fTrunk = psBuild->fTrunk;
	psDest->sOverNeck = Sum(psDest->GetTrunk(1.0 + psBuild->fNeck / psBuild->fTrunk), Vec(0, 0, psBuild->fHead * .82));
	psDest->sHead = psDest->sOverNeck;
	if ((AP_FallingHit <= ePose) && (ePose <= AP_Fallen))
	{
		//Hanging, between their shoulders.
		psDest->sHead = Sum(psDest->GetTrunk(1.02, .16), Vec(0, 0, psBuild->fHead * ((ePose == AP_Fallen) ? .55 : -.10)));
	}
	fWave = cos(iFrame * FIGURE_PI / 4);
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psArm = &psDest->asSides[iSide];
		y = gaiSides[iSide];
		SwingArm(&sSwing, ePose, y, fWave, fLean);
		psArm->sShoulder = Sum(psDest->GetTrunk(.93), Vec(TurnShoulder(ePose, y, fWave), y * (psBuild->fShoulders - .16), 0));
		psArm->sElbow = Sum(psArm->sShoulder, HangBone(psBuild->fUpper, sSwing.fUpper + fLean * .4, sSwing.fOut));
		psArm->sHand = Sum(psArm->sElbow, HangBone(psBuild->fFore, sSwing.fUpper + sSwing.fFore + fLean * .4, sSwing.fIn));
	}
	if (IsHoldingWeapon(ePose))
	{
		HoldGun(psDest, psBuild, GetGunHold(ePose));
	}
}

