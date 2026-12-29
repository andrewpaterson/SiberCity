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
#include "PythonMath.h"
#include "Wardrobe.h"


#define HOOD_BALLS		14		//Of a hood that's down.
#define SPIKES			3		//On each shoulder.
#define NOT_WORN		1		//Tops at the end that nobody wears.
#define NUM_STYLES(as)	((int32)(sizeof(as) / sizeof(SGarment)))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBetween(float64 f, float64 fFrom, float64 fTo)
{
	return (fFrom < f) && (f < fTo);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsPart(const SFigurePoint* psPoint, EBodyBone eBone)
{
	return GetBonePart(psPoint->uiBone) == eBone;
}


//////////////////////////////////////////////////////////////////////////
//
// On the trunk or an arm, and of its cloth.
//
//////////////////////////////////////////////////////////////////////////
static bool IsClothOf(const SFigurePoint* psPoint, EBodyBone eBone)
{
	return IsPart(psPoint, eBone) && (psPoint->uiTag == BT_Cloth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePaddedJacket(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.10, .12, 1.05, BT_Cloth, -.10, .98, .20});
	MakeSleeves(pcFigure, psWearer, {.43, .40, .34, BT_Cloth, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkPaddedJacket(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Trunk) && IsInFront(psPoint, .16))
	{
		return (fabs(psPoint->p.y) > .09) ? BT_Light : BT_Under;
	}
	if (IsPart(psPoint, BB_Collar) && (psPoint->n.z > .55))
	{
		return BT_Light;
	}
	if (IsClothOf(psPoint, BB_Fore) && (psPoint->fAlong > .84))
	{
		return BT_Dark;
	}
	if (IsClothOf(psPoint, BB_Upper) && IsBetween(psPoint->fAlong, .50, .64))
	{
		return BT_Trim;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCroppedJacket(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {0, 0, .96, BT_Under, -.10, .98, 0});
	MakeBody(pcFigure, psWearer, {.10, .10, 1.04, BT_Cloth, .24, .98, .22});
	MakeSleeves(pcFigure, psWearer, {.42, .38, .30, BT_Cloth, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkCroppedJacket(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsClothOf(psPoint, BB_Trunk) && IsInFront(psPoint, .34))
	{
		return (fabs(psPoint->p.y) > .22) ? BT_Light : BT_Under;
	}
	if (IsPart(psPoint, BB_Collar) && (psPoint->n.z > .4))
	{
		return BT_Light;
	}
	if ((psPoint->uiBone == (LEFT_BONE | BB_Upper)) && IsBetween(psPoint->fAlong, .5, .8) && (psPoint->uiTag == BT_Cloth))
	{
		return BT_Dark;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeVest(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {0, 0, 1, BT_Under, -.10, .98, 0});
	MakeBody(pcFigure, psWearer, {.08, .10, 1.06, BT_Cloth, .02, .90, 0});
	MakeSleeves(pcFigure, psWearer, {.31, .28, .24, BT_Under, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkVest(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	fUp;

	if (IsClothOf(psPoint, BB_Trunk))
	{
		fUp = GetUpTrunk(psWearer, psPoint->p);
		if (IsInFront(psPoint, .07))
		{
			return BT_Metal;
		}
		if ((psPoint->n.x > .2) && IsBetween(fabs(psPoint->p.y), .30, .74) && IsBetween(fUp, .22, .44))
		{
			return BT_Dark;
		}
		if (IsBetween(fUp, .50, .58))
		{
			return BT_Trim;
		}
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHoodedTop(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	a;
	int32	i;

	MakeBody(pcFigure, psWearer, {.06, .06, 1.08, BT_Cloth, -.10, .98, 0});
	MakeSleeves(pcFigure, psWearer, {.38, .35, .28, BT_Cloth, 1, BT_Skin, .24});
	for (i = 0; i < HOOD_BALLS; i++)
	{
		a = PyRadians(70 + i * 17);
		pcFigure->Ball(Sum(psWearer->psArms->GetTrunk(1), Vec(cos(a) * .46 - .10, sin(a) * .50, .02)), .26, BT_Cloth, BB_Collar);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkHoodedTop(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	fUp;
	float64	fAcross;

	if (IsPart(psPoint, BB_Trunk))
	{
		fUp = GetUpTrunk(psWearer, psPoint->p);
		fAcross = fabs(psPoint->p.y);
		if ((psPoint->n.x > .5) && IsBetween(fAcross, .12, .20) && (fUp > .70))
		{
			return BT_Trim;
		}
		if ((psPoint->n.x > .3) && (fAcross < .52) && IsBetween(fUp, .16, .20))
		{
			return BT_Dark;
		}
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWorkShirt(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.02, .02, 1.02, BT_Cloth, -.10, .98, .13});
	MakeSleeves(pcFigure, psWearer, {.35, .33, .30, BT_Cloth, 0, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkWorkShirt(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Trunk) && IsInFront(psPoint, .06))
	{
		return BT_Dark;
	}
	if (IsPart(psPoint, BB_Trunk) && (psPoint->n.x > .4) && IsBetween(fabs(psPoint->p.y), .28, .62) && IsBetween(GetUpTrunk(psWearer, psPoint->p), .62, .74))
	{
		return BT_Trim;
	}
	if (IsPart(psPoint, BB_Upper) && (psPoint->fAlong > .88))
	{
		return BT_Trim;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSuitJacket(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.06, .05, 1, BT_Cloth, -.22, .98, .12});
	MakeSleeves(pcFigure, psWearer, {.35, .32, .28, BT_Cloth, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's in the opening of a jacket, which starts that far up the trunk and widens.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOpening(const SWearer* psWearer, const SFigurePoint* psPoint, float64 fFrom, float64 fWiden)
{
	float64	fUp;

	fUp = GetUpTrunk(psWearer, psPoint->p);
	return (IsPart(psPoint, BB_Trunk) || IsPart(psPoint, BB_Collar)) && (psPoint->n.x > .2) && (fUp > fFrom) && (fabs(psPoint->p.y) < (fUp - fFrom) * fWiden);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkSuitJacket(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsOpening(psWearer, psPoint, .48, .62))
	{
		return (fabs(psPoint->p.y) < .07) ? BT_Trim : BT_Under;
	}
	if (IsClothOf(psPoint, BB_Fore) && (psPoint->fAlong > .90))
	{
		return BT_Under;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBlouse(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.02, .03, .94, BT_Cloth, -.10, .98, .12});
	MakeSleeves(pcFigure, psWearer, {.35, .34, .24, BT_Cloth, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkBlouse(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Trunk) && IsInFront(psPoint, .06))
	{
		return BT_Trim;
	}
	if (IsPart(psPoint, BB_Trunk) && (GetUpTrunk(psWearer, psPoint->p) < .12))
	{
		return BT_Dark;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTShirt(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.03, .03, 1.04, BT_Cloth, -.10, .95, 0});
	MakeSleeves(pcFigure, psWearer, {.36, .2, .2, BT_Cloth, -.45, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkTShirt(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Trunk) && (psPoint->n.x > .45) && (fabs(psPoint->p.y) < .42) && IsBetween(GetUpTrunk(psWearer, psPoint->p), .60, .70))
	{
		return BT_Trim;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSchoolBlazer(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.10, .08, 1.12, BT_Cloth, -.18, .98, .13});
	MakeSleeves(pcFigure, psWearer, {.39, .36, .33, BT_Cloth, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkSchoolBlazer(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsOpening(psWearer, psPoint, .50, .7))
	{
		return (fabs(psPoint->p.y) < .07) ? BT_Light : BT_Under;
	}
	if (IsPart(psPoint, BB_Trunk) && (psPoint->n.x > .5) && IsBetween(psPoint->p.y, .26, .48) && IsBetween(GetUpTrunk(psWearer, psPoint->p), .62, .74))
	{
		return BT_Trim;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCardigan(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.06, .10, 1.12, BT_Cloth, -.16, .98, 0});
	MakeSleeves(pcFigure, psWearer, {.36, .35, .31, BT_Cloth, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkCardigan(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Trunk) && IsInFront(psPoint, .20))
	{
		return (fabs(psPoint->p.y) < .13) ? BT_Under : BT_Trim;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTightSuit(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {-.03, -.03, .94, BT_Cloth, -.10, .98, .12});
	MakeSleeves(pcFigure, psWearer, {.31, .28, .23, BT_Cloth, 1, BT_Dark, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkTightSuit(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Trunk) && (psPoint->n.x > .5) && IsBetween(fabs(psPoint->p.y), .20, .30))
	{
		return BT_Light;
	}
	if (IsPart(psPoint, BB_Trunk) && (fabs(psPoint->n.y) > .78))
	{
		return BT_Dark;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMeshTop(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {0, 0, .98, BT_Cloth, -.10, .92, 0});
	MakeSleeves(pcFigure, psWearer, {.29, .26, .21, BT_Cloth, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkMeshTop(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsClothOf(psPoint, BB_Upper) || IsClothOf(psPoint, BB_Fore))
	{
		return MarkMesh(psPoint->p);
	}
	if (IsPart(psPoint, BB_Trunk) && IsInFront(psPoint, .05))
	{
		return BT_Metal;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGangJacket(CFigure* pcFigure, const SWearer* psWearer)
{
	SFloat64Vec3	sSpike;
	int32			iSide;
	int32			i;
	int32			y;

	MakeBody(pcFigure, psWearer, {0, 0, .98, BT_Dark, -.10, .98, 0});
	MakeBody(pcFigure, psWearer, {.11, .11, 1.06, BT_Cloth, .10, .98, .24});
	MakeSleeves(pcFigure, psWearer, {.41, .37, .31, BT_Cloth, .92, BT_Skin, .24});
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		y = gaiSides[iSide];
		for (i = 0; i < SPIKES; i++)
		{
			sSpike = Sum(psWearer->psArms->asSides[iSide].sShoulder, Vec(.26 - i * .22, y * .14, .34));
			pcFigure->Limb(sSpike, Sum(sSpike, Vec(0, y * .08, .24)), .11, .05, BT_Metal, BB_Spike);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkGangJacket(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	fUp;

	if (IsClothOf(psPoint, BB_Trunk) && IsInFront(psPoint, .38))
	{
		return (fabs(psPoint->p.y) > .31) ? BT_Metal : BT_Dark;
	}
	fUp = GetUpTrunk(psWearer, psPoint->p);
	if (IsClothOf(psPoint, BB_Trunk) && (psPoint->n.x < -.5) && IsBetween(fUp, .42, .78) && (fabs(psPoint->p.y) < .42) && IsBetween(PyMod(psPoint->p.y * 2.1 + fUp * 2, .5), .06, .30))
	{
		return BT_Light;
	}
	if (IsClothOf(psPoint, BB_Upper) && IsBetween(psPoint->fAlong, .40, .58))
	{
		return BT_Light;
	}
	if (IsClothOf(psPoint, BB_Fore) && (psPoint->fAlong > .86))
	{
		return BT_Metal;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBare(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {0, 0, 1, BT_Skin, -.10, .94, 0});
	MakeSleeves(pcFigure, psWearer, {.28, .25, .20, BT_Skin, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoat(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.09, .10, 1.06, BT_Cloth, -.10, .98, .24});
	MakeSleeves(pcFigure, psWearer, {.42, .38, .33, BT_Cloth, 1, BT_Dark, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkCoat(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Trunk) && (psPoint->n.x > .2) && (fabs(psPoint->p.y) < .30))
	{
		return (psPoint->p.y < -.18) ? BT_Light : BT_Under;
	}
	if (IsPart(psPoint, BB_Trunk) && IsBetween(GetUpTrunk(psWearer, psPoint->p), .10, .17))
	{
		return BT_Dark;
	}
	if ((psPoint->uiBone == (RIGHT_BONE | BB_Fore)) && (psPoint->fAlong > .3) && (psPoint->n.y > .8))
	{
		return BT_Light;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRobe(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.05, .06, 1.02, BT_Cloth, -.10, .98, .13});
	MakeSleeves(pcFigure, psWearer, {.37, .36, .33, BT_Cloth, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkRobe(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	fUp;

	fUp = GetUpTrunk(psWearer, psPoint->p);
	if ((IsPart(psPoint, BB_Trunk) || IsPart(psPoint, BB_Collar)) && IsInFront(psPoint, .18))
	{
		return (fUp > .25) ? BT_Under : BT_Cloth;
	}
	if (IsPart(psPoint, BB_Trunk) && (psPoint->n.x > .5) && IsBetween(psPoint->p.y, .30, .54) && IsBetween(fUp, .58, .70))
	{
		return BT_Trim;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDress(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.0, .02, .92, BT_Cloth, -.10, .98, 0});
	MakeSleeves(pcFigure, psWearer, {.32, .2, .2, BT_Cloth, -.50, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkDress(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Trunk) && IsBetween(GetUpTrunk(psWearer, psPoint->p), .16, .24))
	{
		return BT_Dark;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBoilerSuit(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.06, .06, 1.10, BT_Cloth, -.10, .98, .18});
	MakeSleeves(pcFigure, psWearer, {.39, .36, .30, BT_Cloth, 1, BT_Dark, .29});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkBoilerSuit(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	fUp;

	if (IsPart(psPoint, BB_Upper) && IsBetween(psPoint->fAlong, .60, .84))
	{
		return BT_Light;
	}
	if (IsPart(psPoint, BB_Trunk))
	{
		fUp = GetUpTrunk(psWearer, psPoint->p);
		if (IsInFront(psPoint, .05))
		{
			return BT_Dark;
		}
		if ((psPoint->n.x > .4) && IsBetween(fabs(psPoint->p.y), .22, .56) && IsBetween(fUp, .58, .70))
		{
			return BT_Dark;
		}
		if (IsBetween(fUp, .02, .09))
		{
			return IsInFront(psPoint, .12) ? BT_Metal : BT_Dark;
		}
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArmour(CFigure* pcFigure, const SWearer* psWearer)
{
	int32	iSide;

	MakeBody(pcFigure, psWearer, {.02, .02, 1, BT_Dark, -.10, .98, 0});
	MakeBody(pcFigure, psWearer, {.12, .12, 1, BT_Cloth, .30, .92, .18});
	MakeSleeves(pcFigure, psWearer, {.34, .34, .31, BT_Cloth, 1, BT_Dark, .28});
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		pcFigure->Ball(Sum(psWearer->psArms->asSides[iSide].sShoulder, Vec(0, 0, .08)), .50, BT_Cloth, BB_Pad);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkArmour(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsClothOf(psPoint, BB_Trunk) && (psPoint->n.x > .3) && (fabs(psPoint->p.y) < .30) && IsBetween(GetUpTrunk(psWearer, psPoint->p), .58, .66))
	{
		return BT_Light;
	}
	if (IsPart(psPoint, BB_Upper) && (psPoint->fAlong > .70))
	{
		return BT_Dark;
	}
	if (IsPart(psPoint, BB_Fore) && IsBetween(psPoint->fAlong, .44, .56))
	{
		return BT_Light;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Heavier than what the police have, with a round plate on each shoulder and a pack that's part of it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeEnforcerArmour(CFigure* pcFigure, const SWearer* psWearer)
{
	int32	iSide;

	MakeBody(pcFigure, psWearer, {.04, .04, 1, BT_Dark, -.10, .98, 0});
	MakeBody(pcFigure, psWearer, {.18, .18, 1, BT_Cloth, .10, .94, .20});
	MakeSleeves(pcFigure, psWearer, {.38, .40, .40, BT_Cloth, 1, BT_Dark, .30});
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		pcFigure->Ball(Sum(psWearer->psArms->asSides[iSide].sShoulder, Vec(0, 0, .12)), .60, BT_Cloth, BB_Pad);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCyberArm(CFigure* pcFigure, const SWearer* psWearer)
{
	const SArmJoints*	psArm;

	MakeBody(pcFigure, psWearer, {0, 0, 1, BT_Cloth, -.10, .94, 0});
	MakeSleeves(pcFigure, psWearer, {.30, .2, .2, BT_Cloth, -.80, BT_Skin, .24});
	psArm = &psWearer->psArms->asSides[0];
	pcFigure->Ball(psArm->sShoulder, .42, BT_Metal, BB_ArmJoint);
	pcFigure->Limb(psArm->sShoulder, psArm->sElbow, .32, .29, BT_Metal, BB_Arm);
	pcFigure->Ball(psArm->sElbow, .34, BT_Dark, BB_ArmElbow);
	pcFigure->Limb(psArm->sElbow, psArm->sHand, .32, .24, BT_Metal, BB_ArmFore);
	pcFigure->Ball(Sum(psArm->sHand, Scale(Less(psArm->sHand, psArm->sElbow), .10)), .27, BT_Dark, BB_ArmHand);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkCyberArm(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_ArmFore) && IsBetween(psPoint->fAlong, .30, .52))
	{
		return BT_Light;
	}
	if (IsPart(psPoint, BB_Arm) && IsBetween(psPoint->fAlong, .45, .60))
	{
		return BT_Dark;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Short, with a high collar: square on a man, and cut in at the waist on a woman.  Its shoulders are pale, and so are a band round the
// chest and one round each arm.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMedicJacket(CFigure* pcFigure, const SWearer* psWearer)
{
	if (psWearer->psBuild->bWoman)
	{
		MakeBody(pcFigure, psWearer, {.02, .05, .84, BT_Cloth, .04, .98, .18});
		MakeSleeves(pcFigure, psWearer, {.34, .31, .26, BT_Cloth, 1, BT_Skin, .23});
		return;
	}
	MakeBody(pcFigure, psWearer, {.08, .09, 1.02, BT_Cloth, -.08, .98, .20});
	MakeSleeves(pcFigure, psWearer, {.40, .36, .31, BT_Cloth, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkMedicJacket(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	fUp;

	if (IsClothOf(psPoint, BB_Upper) && IsBetween(psPoint->fAlong, .52, .80))
	{
		return BT_Under;
	}
	if (IsClothOf(psPoint, BB_Fore) && (psPoint->fAlong > .84))
	{
		return BT_Dark;
	}
	if (IsPart(psPoint, BB_Trunk))
	{
		fUp = GetUpTrunk(psWearer, psPoint->p);
		if (IsBetween(fUp, .36, .52) || (fUp >= .82))
		{
			return BT_Under;
		}
		if (fUp < .02)
		{
			return BT_Dark;
		}
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Loose, and all of one piece.  A dark band goes round the chest and the arms.
//
//////////////////////////////////////////////////////////////////////////
static void MakePrisonOveralls(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {.08, .08, 1.12, BT_Cloth, -.10, .98, .13});
	MakeSleeves(pcFigure, psWearer, {.38, .36, .32, BT_Cloth, 0, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkPrisonOveralls(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	fUp;

	if (IsPart(psPoint, BB_Upper))
	{
		return IsBetween(psPoint->fAlong, .56, .82) ? BT_Dark : BT_None;
	}
	if (IsPart(psPoint, BB_Trunk))
	{
		fUp = GetUpTrunk(psWearer, psPoint->p);
		return IsBetween(fUp, .40, .56) ? BT_Dark : BT_None;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Buttoned to the neck, with boards on the shoulders, two pockets and a belt.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWarderUniform(CFigure* pcFigure, const SWearer* psWearer)
{
	int32	iSide;

	MakeBody(pcFigure, psWearer, {.05, .05, .98, BT_Cloth, -.16, .98, .16});
	MakeSleeves(pcFigure, psWearer, {.36, .34, .30, BT_Cloth, 1, BT_Skin, .24});
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		pcFigure->Ball(Sum(psWearer->psArms->asSides[iSide].sShoulder, Vec(0, 0, .20)), .28, BT_Trim, BB_Pad);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkWarderUniform(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	fUp;

	if (IsPart(psPoint, BB_Fore) && IsBetween(psPoint->fAlong, .74, .90))
	{
		return BT_Trim;
	}
	if (IsPart(psPoint, BB_Trunk))
	{
		fUp = GetUpTrunk(psWearer, psPoint->p);
		if (IsBetween(fUp, .04, .16))
		{
			return IsInFront(psPoint, .14) ? BT_Metal : BT_Dark;
		}
		if ((fUp > .16) && IsInFront(psPoint, .05))
		{
			return BT_Dark;
		}
		if ((psPoint->n.x > .4) && IsBetween(fabs(psPoint->p.y), .24, .56) && IsBetween(fUp, .60, .70))
		{
			return BT_Dark;
		}
	}
	return BT_None;
}


static const SGarment	gasTops[] =
{
	{"padded jacket", MakePaddedJacket, MarkPaddedJacket},
	{"cropped jacket", MakeCroppedJacket, MarkCroppedJacket},
	{"vest", MakeVest, MarkVest},
	{"hooded top", MakeHoodedTop, MarkHoodedTop},
	{"work shirt", MakeWorkShirt, MarkWorkShirt},
	{"suit jacket", MakeSuitJacket, MarkSuitJacket},
	{"blouse", MakeBlouse, MarkBlouse},
	{"t-shirt", MakeTShirt, MarkTShirt},
	{"school blazer", MakeSchoolBlazer, MarkSchoolBlazer},
	{"cardigan", MakeCardigan, MarkCardigan},
	{"tight suit", MakeTightSuit, MarkTightSuit},
	{"mesh top", MakeMeshTop, MarkMeshTop},
	{"gang jacket", MakeGangJacket, MarkGangJacket},
	{"bare", MakeBare, NULL},
	{"medic jacket", MakeMedicJacket, MarkMedicJacket},

	//Only ever worn with the middle that has the same name.
	{"coat", MakeCoat, MarkCoat},
	{"dress", MakeDress, MarkDress},
	{"robe", MakeRobe, MarkRobe},
	{"boiler suit", MakeBoilerSuit, MarkBoilerSuit},
	{"armour", MakeArmour, MarkArmour},
	{"prison overalls", MakePrisonOveralls, MarkPrisonOveralls},
	{"warder uniform", MakeWarderUniform, MarkWarderUniform},
	{"enforcer armour", MakeEnforcerArmour, MarkArmour},

	//Nobody wears one, but one of the painted outfits has it.
	{"cyber arm", MakeCyberArm, MarkCyberArm},
};


const SWardrobe	gsTops = {"Top", gasTops, NUM_STYLES(gasTops), NUM_STYLES(gasTops) - NOT_WORN};

