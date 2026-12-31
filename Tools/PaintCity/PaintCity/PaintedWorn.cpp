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
#include "SiberCityLib/CityNumbers.h"
#include "PaintedGarments.h"
#include "PaintedPeople.h"
#include "PythonMath.h"


#define WORN(e)			((uint16)(WORN_BONE | (e)))
#define BOX_STEP		.12			//How far apart its balls are, at most.
#define SEAM_RADIUS		.055
#define CHILD_WORN		.72			//How big what a child wears is, to what anybody else does.


//Who it's put on, and how big it is to be.
struct SWornOn
{
	CFigure*			pcFigure;
	const SWearer*		psWearer;
	const SFigureArms*	psArms;
	SFloat64Vec3		sUp;		//Along the trunk, and out of its front.
	SFloat64Vec3		sOut;
	float64				fHips;		//Half as wide as they are there.
	float64				k;			//1 for whoever's grown.
};


//A box, from one height up the trunk to another, and from one side to the other.
struct SWornBox
{
	float64	fFrom;
	float64	fTo;
	float64	fForward;
	float64	yFrom;
	float64	yTo;
	float64	fRadius;
	uint8	uiTag;
	uint16	uiBone;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetWornSize(const SWearer* psWearer)
{
	return (psWearer->psBuild->GetHip() > 3) ? 1.0 : CHILD_WORN;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 At(const SWornOn* ps, float64 fUp, float64 fForward, float64 y)
{
	return Sum(ps->psArms->GetTrunk(fUp, fForward * ps->k), Vec(0, y * ps->k, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Part of the way round the trunk, from its front: so far out of it, and to the side.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 Round(const SWornOn* ps, float64 fUp, float64 fForward, float64 y)
{
	return Sum(ps->psArms->GetTrunk(fUp), Sum(Scale(ps->sOut, fForward), Vec(0, y, 0)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PutBall(const SWornOn* ps, const SFloat64Vec3& sAt, float64 fRadius, uint8 uiTag, EWornBone eBone)
{
	ps->pcFigure->Ball(sAt, fRadius * ps->k, uiTag, WORN(eBone));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PutLimb(const SWornOn* ps, const SFloat64Vec3& a, const SFloat64Vec3& b, float64 fRadiusA, float64 fRadiusB, uint8 uiTag, EWornBone eBone)
{
	ps->pcFigure->Limb(a, b, fRadiusA * ps->k, fRadiusB * ps->k, uiTag, WORN(eBone));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PutBox(const SWornOn* ps, const SWornBox& sBox)
{
	int32	iUp;
	int32	iAcross;
	int32	i;
	int32	j;

	iUp = Greater(2, (int32)(fabs(sBox.fTo - sBox.fFrom) * ps->psWearer->psBuild->fTrunk / BOX_STEP) + 1);
	iAcross = Greater(2, (int32)(fabs(sBox.yTo - sBox.yFrom) * ps->k / BOX_STEP) + 1);
	for (i = 0; i < iUp; i++)
	{
		for (j = 0; j < iAcross; j++)
		{
			ps->pcFigure->Ball(At(ps, sBox.fFrom + (sBox.fTo - sBox.fFrom) * i / (iUp - 1), sBox.fForward, sBox.yFrom + (sBox.yTo - sBox.yFrom) * j / (iAcross - 1)), sBox.fRadius * ps->k, sBox.uiTag, WORN(sBox.uiBone), (float64)i / (iUp - 1));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePads(const SWornOn* ps, bool bBoth)
{
	SFloat64Vec3	sShoulder;
	float64			y;
	int32			iSide;

	for (iSide = 0; iSide < (bBoth ? FIGURE_SIDES : 1); iSide++)
	{
		sShoulder = ps->psArms->asSides[iSide].sShoulder;
		y = gaiSides[iSide];
		PutBall(ps, Sum(sShoulder, Sum(Vec(0, y * .08, 0), Scale(ps->sUp, .10))), .48, BT_Steel, WB_Pad);
		PutBall(ps, Sum(sShoulder, Sum(Vec(0, y * .18, 0), Scale(ps->sUp, -.16))), .45, BT_Gun, WB_LowPad);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSpikes(const SWornOn* ps)
{
	SFloat64Vec3	sShoulder;
	SFloat64Vec3	sFrom;
	SFloat64Vec3	sTo;
	float64			y;
	float64			g;
	int32			iSide;
	int32			i;

	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		sShoulder = ps->psArms->asSides[iSide].sShoulder;
		y = gaiSides[iSide];
		for (i = 0; i < 4; i++)
		{
			g = PyRadians(-50 + i * 34);
			sFrom = Sum(Vec(0, y * (.18 + PyMod(.12 * i, .3)), 0), Sum(Scale(ps->sOut, sin(g) * .42), Scale(ps->sUp, .42)));
			sTo = Sum(sFrom, Sum(Scale(ps->sUp, .26), Vec(0, y * .10, 0)));
			PutLimb(ps, Sum(sShoulder, sFrom), Sum(sShoulder, sTo), .12, .05, BT_Steel, WB_Spike);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeScarf(const SWornOn* ps)
{
	float64	g;
	int32	i;

	for (i = 0; i < 24; i++)
	{
		g = i * FIGURE_PI / 12;
		PutBall(ps, Round(ps, 1.02, cos(g) * .50 * ps->k, sin(g) * (.50 + .04) * ps->k), .17, BT_Gun, WB_Scarf);
		PutBall(ps, Round(ps, 1.12, cos(g) * .46 * ps->k, sin(g) * (.46 + .04) * ps->k), .17, BT_Gun, WB_Scarf);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With a chain at the hip.
//
//////////////////////////////////////////////////////////////////////////
static void MakeGangBelt(const SWornOn* ps)
{
	float64	g;
	int32	i;

	for (i = 0; i < 30; i++)
	{
		g = i * FIGURE_PI / 15;
		PutBall(ps, Round(ps, .03, cos(g) * .56 * ps->k, sin(g) * (ps->fHips + .14 * ps->k)), .14, (i % 3 == 0) ? BT_Steel : BT_Dark, WB_Belt);
	}
	PutBall(ps, At(ps, .03, .66, 0), .20, BT_Steel, WB_Buckle);
	for (i = 0; i < 9; i++)
	{
		PutBall(ps, At(ps, -.04 - .10 * sin(i * FIGURE_PI / 8), .52 - .07 * i, ps->fHips + .16), .07, BT_Steel, WB_Chain);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Steel over the right sleeve, from the elbow down, and a steel glove.
//
//////////////////////////////////////////////////////////////////////////
static void MakeGauntlet(const SWornOn* ps)
{
	const SArmJoints*	psArm;

	psArm = &ps->psArms->asSides[0];
	PutLimb(ps, Mix(psArm->sElbow, psArm->sHand, .18), Mix(psArm->sElbow, psArm->sHand, .86), .45, .38, BT_Steel, WB_Gauntlet);
	PutLimb(ps, Mix(psArm->sElbow, psArm->sHand, .44), Mix(psArm->sElbow, psArm->sHand, .45), .43, .43, BT_Light, WB_Band);
	PutBall(ps, Sum(psArm->sHand, Scale(Less(psArm->sHand, psArm->sElbow), .10)), .29, BT_Steel, WB_Glove);
}


//////////////////////////////////////////////////////////////////////////
//
// A terminal on the left forearm, as big as a brick, with a lit screen.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWristTerminal(const SWornOn* ps)
{
	const SArmJoints*	psArm;
	SFloat64Vec3		sOff;
	SFloat64Vec3		sScreen;

	psArm = &ps->psArms->asSides[1];
	sOff = Sum(Vec(0, -.10, 0), Scale(ps->sOut, .10));
	PutLimb(ps, Sum(Mix(psArm->sElbow, psArm->sHand, .34), sOff), Sum(Mix(psArm->sElbow, psArm->sHand, .84), sOff), .34, .33, BT_Steel, WB_Wrist);
	sScreen = Sum(Mix(psArm->sElbow, psArm->sHand, .58), Sum(Scale(sOff, 2.4), Scale(ps->sUp, .10)));
	PutBall(ps, sScreen, .20, BT_Light, WB_Screen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWornBelt(const SWornOn* ps)
{
	float64	g;
	int32	i;

	for (i = 0; i < 26; i++)
	{
		g = i * FIGURE_PI / 13;
		PutBall(ps, Round(ps, .05, cos(g) * .56 * ps->k, sin(g) * (ps->fHips + .12 * ps->k)), .12, BT_Gun, WB_Belt);
	}
	for (i = -1; i <= 1; i += 2)
	{
		PutBox(ps, {-.01, .12, .30, i * (ps->fHips + .10), i * (ps->fHips + .18), .19, BT_Steel, WB_Battery});
	}
	PutBall(ps, At(ps, .05, .62, 0), .15, BT_Steel, WB_Buckle);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChestSet(const SWornOn* ps)
{
	PutBox(ps, {.52, .70, .56, -.34, .16, .15, BT_Gun, WB_Set});
	PutBall(ps, At(ps, .66, .72, -.26), .12, BT_Light, WB_Lamp);
	PutBall(ps, At(ps, .57, .72, .02), .11, BT_Steel, WB_Dial);
	PutLimb(ps, At(ps, .70, .50, .20), At(ps, 1.0, .30, .52), .05, .05, BT_Dark, WB_Lead);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHarness(const SWornOn* ps)
{
	int32	y;

	for (y = -1; y <= 1; y += 2)
	{
		PutLimb(ps, At(ps, .92, .36, y * .56), At(ps, .50, .60, 0), .11, .11, BT_Gun, WB_Strap);
		PutLimb(ps, At(ps, .50, .60, 0), At(ps, .12, .50, -y * .50), .11, .11, BT_Gun, WB_Strap);
		PutLimb(ps, At(ps, .92, -.36, y * .56), At(ps, .50, -.56, 0), .11, .11, BT_Gun, WB_Strap);
		PutLimb(ps, At(ps, .50, -.56, 0), At(ps, .12, -.46, -y * .50), .11, .11, BT_Gun, WB_Strap);
	}
	PutBall(ps, At(ps, .50, .68, 0), .20, BT_Steel, WB_Ring);
	PutBall(ps, At(ps, .50, .84, 0), .10, BT_Light, WB_Lamp);
	PutBall(ps, At(ps, .50, -.66, 0), .20, BT_Steel, WB_Ring);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSteelCollar(const SWornOn* ps)
{
	float64	g;
	int32	i;

	for (i = 0; i < 24; i++)
	{
		g = i * FIGURE_PI / 12;
		PutBall(ps, Round(ps, 1.03, cos(g) * .46 * ps->k, sin(g) * .52 * ps->k), .15, BT_Steel, WB_Collar);
	}
	PutBall(ps, At(ps, 1.02, .62, -.18), .10, BT_Light, WB_Lamp);
	PutBall(ps, At(ps, 1.02, -.62, .0), .10, BT_Light, WB_Lamp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBackBox(const SWornOn* ps)
{
	int32	y;

	PutBox(ps, {.46, .86, -.66, -.36, .36, .17, BT_Gun, WB_BoxSide});
	PutBox(ps, {.48, .84, -.82, -.36, .36, .14, BT_Steel, WB_Box});
	PutBall(ps, At(ps, .70, -.98, -.12), .14, BT_Light, WB_Lamp);
	PutLimb(ps, At(ps, .54, -.97, .02), At(ps, .54, -.97, .34), .04, .04, BT_Gap, WB_Vent);
	PutLimb(ps, At(ps, .59, -.97, .02), At(ps, .59, -.97, .34), .04, .04, BT_Gap, WB_Vent);
	for (y = -1; y <= 1; y += 2)
	{
		PutLimb(ps, At(ps, .84, -.72, y * .30), At(ps, 1.0, -.10, y * .62), .08, .08, BT_Dark, WB_Hose);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBag(const SWornOn* ps)
{
	PutBox(ps, {.36, .74, -.66, -.34, .34, .18, BT_Bag, WB_Bag});
	PutBox(ps, {.36, .50, -.82, -.24, .24, .13, BT_Bag, WB_Pocket});
}


//////////////////////////////////////////////////////////////////////////
//
// From a mask to the chest.
//
//////////////////////////////////////////////////////////////////////////
static void MakeHoses(const SWornOn* ps)
{
	int32	y;

	for (y = -1; y <= 1; y += 2)
	{
		PutLimb(ps, Sum(ps->psArms->sHead, Vec(.55, y * .22, -.42)), At(ps, .62, .60, y * .42), .10, .10, BT_Gun, WB_Hose);
	}
	PutBall(ps, At(ps, .60, .62, .42), .17, BT_Steel, WB_Valve);
	PutBall(ps, At(ps, .60, .62, -.42), .17, BT_Steel, WB_Valve);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSeams(const SWornOn* ps)
{
	const SArmJoints*	psArm;
	SFloat64Vec3		sOff;
	int32				iSide;

	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psArm = &ps->psArms->asSides[iSide];
		sOff = Vec(0, gaiSides[iSide] * .36 * ps->k, 0);
		ps->pcFigure->Limb(Sum(psArm->sShoulder, sOff), Sum(psArm->sElbow, sOff), SEAM_RADIUS, SEAM_RADIUS, BT_Light, WORN(WB_Seam));
	}
	ps->pcFigure->Limb(At(ps, .10, .52, -.30), At(ps, .86, .52, -.42), SEAM_RADIUS, SEAM_RADIUS, BT_Light, WORN(WB_Seam));
}


typedef void (*WornMaker)(const SWornOn* ps);


struct SWornThing
{
	uint32		uiWorn;
	WornMaker	fMake;
};


static const SWornThing	gasWornThings[] =
{
	{WN_Spikes, MakeSpikes}, {WN_Scarf, MakeScarf}, {WN_GangBelt, MakeGangBelt}, {WN_Sleeve, MakeGauntlet}, {WN_Wrist, MakeWristTerminal}, {WN_Belt, MakeWornBelt}, {WN_ChestSet, MakeChestSet},
	{WN_Harness, MakeHarness}, {WN_Collar, MakeSteelCollar}, {WN_BackBox, MakeBackBox}, {WN_Bag, MakeBag}, {WN_Hose, MakeHoses}, {WN_Seams, MakeSeams},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeWorn(CFigure* pcFigure, const SWearer* psWearer, uint32 uiWorn)
{
	SWornOn	s;
	float64	a;

	a = PyRadians(psWearer->psLegs->fLean);
	s = {pcFigure, psWearer, psWearer->psArms, Vec(sin(a), 0, cos(a)), Vec(cos(a), 0, -sin(a)), psWearer->psBuild->fHips + .2, GetWornSize(psWearer)};
	if ((uiWorn & (WN_Pads | WN_OnePad)) != 0)
	{
		MakePads(&s, (uiWorn & WN_OnePad) == 0);
	}
	for (const SWornThing& sThing : gasWornThings)
	{
		if ((uiWorn & sThing.uiWorn) != 0)
		{
			sThing.fMake(&s);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKneePad(const SWornOn* ps, const SLegJoints* psLeg)
{
	SFloat64Vec3	sForward;
	float64			fLength;

	sForward = Less(psLeg->sKnee, Mix(psLeg->sHip, psLeg->sAnkle, .5));
	fLength = Length(sForward);
	sForward = (fLength > .05) ? Scale(sForward, 1 / fLength) : Vec(1, 0, 0);
	PutBall(ps, Sum(psLeg->sKnee, Scale(sForward, .10)), .40, BT_Steel, WB_Knee);
	PutLimb(ps, Mix(psLeg->sHip, psLeg->sKnee, .40), Mix(psLeg->sHip, psLeg->sKnee, .52), .47, .46, BT_Gun, WB_Strap);
}


//////////////////////////////////////////////////////////////////////////
//
// Out from the shin, the way that the toes are.
//
//////////////////////////////////////////////////////////////////////////
static void MakeGreave(const SWornOn* ps, const SLegJoints* psLeg)
{
	SFloat64Vec3	sForward;
	SFloat64Vec3	sAlong;

	sForward = Less(psLeg->sToe, psLeg->sAnkle);
	sAlong = Scale(Less(psLeg->sAnkle, psLeg->sKnee), 1 / Length(Less(psLeg->sAnkle, psLeg->sKnee)));
	sForward = Less(sForward, Scale(sAlong, Dot(sForward, sAlong)));
	sForward = Scale(sForward, 1 / PyGreater(Length(sForward), .01));
	PutLimb(ps, Sum(Mix(psLeg->sKnee, psLeg->sAnkle, .24), Scale(sForward, .14)), Sum(Mix(psLeg->sKnee, psLeg->sAnkle, .86), Scale(sForward, .14)), .34, .29, BT_Steel, WB_Greave);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeWornLow(CFigure* pcFigure, const SWearer* psWearer, uint32 uiWorn)
{
	const SLegJoints*	psLeg;
	SWornOn				s;
	int32				iSide;

	s = {pcFigure, psWearer, psWearer->psArms, Vec(0, 0, 0), Vec(0, 0, 0), 0, GetWornSize(psWearer)};
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psWearer->psLegs->asSides[iSide];
		if ((uiWorn & WN_Knees) != 0)
		{
			MakeKneePad(&s, psLeg);
		}
		if ((uiWorn & WN_Greaves) != 0)
		{
			MakeGreave(&s, psLeg);
		}
		if ((uiWorn & (WN_Knees | WN_Greaves)) != 0)
		{
			PutBall(&s, psLeg->sToe, .30, BT_Steel, WB_Toe);
		}
	}
}

