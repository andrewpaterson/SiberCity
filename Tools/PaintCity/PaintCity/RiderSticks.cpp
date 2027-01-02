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
#include <math.h>
#include <stdio.h>
#include "BaseLib/Chars.h"
#include "SiberCityLib/CityTraffic.h"
#include "Commands.h"
#include "FigurePoses.h"
#include "GridOf.h"
#include "PaintingFiles.h"
#include "PersonView.h"
#include "Sheet.h"
#include "TextFiles.h"
#include "RiderSticks.h"


#define RIDER_FINER		4				//How much bigger than in the game they're drawn to look at.
#define RIDER_ACROSS	6				//Headings to a row: the ones that face us are on the first.
#define RIDER_FIRST		2				//The heading that's drawn first.
#define RIDER_TURN		30				//Degrees to a heading.
#define RIDER_AS_IS		3				//The heading that everybody's figure faces from in front.
#define RIDER_JOINTS	64				//As many as PixelLab takes.
#define RIDER_NAME		40
#define RIDER_ROOT		-1
#define RIDER_FAR_OFF	-1e9
#define MOUNTED_SIZE	160				//Of a picture each way, and where their feet are down it.
#define MOUNTED_FEET_Y	124
#define ON_FOOT_SIZE	96
#define ON_FOOT_FEET_Y	82

#define RIDER_BACKDROP	0xff544c4a
#define RIDER_RIGHT		0xffff6c3c		//Their own right.
#define RIDER_LEFT		0xff3050ff
#define RIDER_SPINE		0xffe8e8e8
#define RIDER_FACE		0xffb0d8f0
#define RIDER_NOSE		0xff00e0ff
#define RIDER_GROUND	0xff90c830
#define HORSE_RIGHT		0xffe8c890		//Paler than a rider's, whose legs are over its.
#define HORSE_LEFT		0xff90b0f0
#define HORSE_SPINE		0xffa09890
#define HORSE_BARREL	0xff706864

#define HORSE_HIGH			9.2			//Its withers, in fine cells.  The rest of it's in parts of that.
#define HORSE_GIRTH			.13			//Half how wide and how deep its barrel is.
#define HORSE_BARREL_LOW	.17			//How far under its back the middle of its barrel is.
#define SEAT_HIGH			9.5
#define SEAT_ALONE			.3			//Where somebody sits along its back.
#define SEAT_FRONT			.9
#define SEAT_BEHIND			-1.3


//Their own side.  Which of them is PixelLab's near one depends on the way that they face.
enum ERigSide
{
	RS_Middle,
	RS_Right,
	RS_Left,
};


struct SRigJoint
{
	const char*	szName;
	int32		iParent;			//In the same table, or RIDER_ROOT.
	const char*	szEstimate;			//PixelLab's own joint that's most like it, or NULL.
	ERigSide	eSide;
	ARGB32		sColour;
	float64		fThick;				//Of the stick from its parent, in pixels of the game.
};


enum EHorseJoint
{
	HJ_Withers,
	HJ_Croup,
	HJ_Neck,
	HJ_Poll,
	HJ_Muzzle,
	HJ_TailBase,
	HJ_TailMiddle,
	HJ_TailTip,
	HJ_Elbow,						//These eight are its right's, and its left's come after.
	HJ_ForeKnee,
	HJ_ForeFetlock,
	HJ_ForeHoof,
	HJ_Stifle,
	HJ_Hock,
	HJ_HindFetlock,
	HJ_HindHoof,

	HJ_Given,
	HJ_Side = HJ_Given - HJ_Elbow,
	HJ_Max = HJ_Given + HJ_Side,
};


enum ERiderJoint
{
	RJ_Pelvis,
	RJ_Neck,
	RJ_Nose,
	RJ_Shoulder,					//These eight are their right's, and their left's come after.
	RJ_Elbow,
	RJ_Hand,
	RJ_Hip,
	RJ_Knee,
	RJ_Ankle,
	RJ_Toe,
	RJ_Ear,

	RJ_Given,
	RJ_Side = RJ_Given - RJ_Shoulder,
	RJ_Max = RJ_Given + RJ_Side,
};


//What they do with their hands.
enum ERiderHold
{
	RH_Down,						//On foot.
	RH_OneRein,						//The reins in their left, and their right on their thigh.
	RH_BothReins,
	RH_Waist,						//Of whoever's in front.
};


struct SPlacedJoint
{
	char			szName[RIDER_NAME];
	SRigJoint		sJoint;
	SFloat64Vec3	sAt;			//In fine cells, and then on the picture, with how near it is.
};


struct SRiderHead
{
	int32			iJoints;		//Where the first of their joints is.
	SFloat64Vec3	sAt;
	float64			fRadius;
};


//Everybody on one picture, and where each joint is.
struct SRiderRig
{
	SPlacedJoint	asJoints[RIDER_JOINTS];
	SRiderHead		asHeads[FIGURE_SIDES];
	int32			iJoints;
	int32			iHeads;
	int32			iSize;			//Of its picture, each way.
	int32			iFeetY;
	bool			bHorse;
	bool			bRightNear;

	void			Init(bool bMounted);

	void			AddHorse(void);
	void			AddRider(const char* szWho, const SFigureBuild* psBuild, ERiderHold eHold, float64 xSeat);		//On the horse if there's one already.
	void			Turn(int32 iHeading);		//Puts every joint on a pixel of its own.
	SFloat64Vec3	GetTurned(const SFloat64Vec3& sAt, int32 iHeading) const;

protected:
	int32			Add(const char* szWho, const SRigJoint* asFrom, const SFloat64Vec3* asAt, int32 iCount, int32 iParent);
};


struct SRiders
{
	const char*	szName;
	void		(*fMake)(SRiderRig* psDest);
};


//A picture that whatever's nearest is on top of.
class CStickPage
{
protected:
	CSheet				mcSheet;
	CGridOf<float64>	mcNearest;

public:
	void	Init(int32 iWide, int32 iHigh);
	void	Kill(void);

	void	DrawRig(const SInt32Vec2& sCorner, const SRiderRig* psRig, int32 iHeading);		//It's turned already.
	bool	Save(const char* szName);

protected:
	void	DrawBall(const SInt32Vec2& sCorner, const SFloat64Vec3& sAt, float64 fThick, ARGB32 sColour);
	void	DrawStick(const SInt32Vec2& sCorner, const SFloat64Vec3& sFrom, const SFloat64Vec3& sTo, float64 fThick, ARGB32 sColour);
	void	DrawArrow(const SInt32Vec2& sCorner, const SRiderRig* psRig, int32 iHeading);
};


//1.3 times as tall as a grown man and a grown woman, with a smaller head for it and longer legs.
static const SFigureBuild	gsElfLord = {"Lord", 2.45, 2.347, .45, .46, 1.34, 2.85, .42, 1.68, 1.56, .76, false};
static const SFigureBuild	gsElfLady = {"Lady", 2.40, 2.301, .43, .50, 1.12, 2.68, .42, 1.56, 1.42, .73, true};


static const SRigJoint	gasHorse[HJ_Max] =
{
	{"withers", RIDER_ROOT, "NECK", RS_Middle, HORSE_SPINE, 0},
	{"croup", HJ_Withers, NULL, RS_Middle, HORSE_SPINE, 3},
	{"neck", HJ_Withers, NULL, RS_Middle, HORSE_SPINE, 6},
	{"poll", HJ_Neck, NULL, RS_Middle, HORSE_SPINE, 5},
	{"muzzle", HJ_Poll, "NOSE", RS_Middle, RIDER_FACE, 4},
	{"tail_base", HJ_Croup, NULL, RS_Middle, HORSE_SPINE, 3},
	{"tail_middle", HJ_TailBase, NULL, RS_Middle, RIDER_SPINE, 2},
	{"tail_tip", HJ_TailMiddle, NULL, RS_Middle, RIDER_SPINE, 2},
	{"right_fore_elbow", HJ_Withers, "RIGHT SHOULDER", RS_Right, HORSE_RIGHT, 3},
	{"right_fore_knee", HJ_Elbow, "RIGHT ELBOW", RS_Right, HORSE_RIGHT, 2.5},
	{"right_fore_fetlock", HJ_ForeKnee, NULL, RS_Right, HORSE_RIGHT, 2},
	{"right_fore_hoof", HJ_ForeFetlock, "RIGHT ARM", RS_Right, HORSE_RIGHT, 3},
	{"right_hind_stifle", HJ_Croup, "RIGHT HIP", RS_Right, HORSE_RIGHT, 3},
	{"right_hind_hock", HJ_Stifle, "RIGHT KNEE", RS_Right, HORSE_RIGHT, 2.5},
	{"right_hind_fetlock", HJ_Hock, NULL, RS_Right, HORSE_RIGHT, 2},
	{"right_hind_hoof", HJ_HindFetlock, "RIGHT LEG", RS_Right, HORSE_RIGHT, 3},
	{"left_fore_elbow", HJ_Withers, "LEFT SHOULDER", RS_Left, HORSE_LEFT, 3},
	{"left_fore_knee", HJ_Elbow + HJ_Side, "LEFT ELBOW", RS_Left, HORSE_LEFT, 2.5},
	{"left_fore_fetlock", HJ_ForeKnee + HJ_Side, NULL, RS_Left, HORSE_LEFT, 2},
	{"left_fore_hoof", HJ_ForeFetlock + HJ_Side, "LEFT ARM", RS_Left, HORSE_LEFT, 3},
	{"left_hind_stifle", HJ_Croup, "LEFT HIP", RS_Left, HORSE_LEFT, 3},
	{"left_hind_hock", HJ_Stifle + HJ_Side, "LEFT KNEE", RS_Left, HORSE_LEFT, 2.5},
	{"left_hind_fetlock", HJ_Hock + HJ_Side, NULL, RS_Left, HORSE_LEFT, 2},
	{"left_hind_hoof", HJ_HindFetlock + HJ_Side, "LEFT LEG", RS_Left, HORSE_LEFT, 3},
};


//Down its middle and then its right legs, in parts of how high it is.
static const SFloat64Vec3	gasHorseAt[HJ_Given] =
{
	{.27, 0, 1.00},
	{-.33, 0, .99},
	{.43, 0, 1.26},
	{.53, 0, 1.51},
	{.78, 0, 1.25},
	{-.47, 0, .92},
	{-.62, 0, .62},
	{-.62, 0, .20},
	{.27, .10, .57},
	{.30, .10, .32},
	{.29, .09, .11},
	{.32, .09, .02},
	{-.28, .11, .57},
	{-.47, .10, .34},
	{-.43, .10, .11},
	{-.40, .10, .02},
};


static const SRigJoint	gasRider[RJ_Max] =
{
	{"pelvis", RIDER_ROOT, NULL, RS_Middle, RIDER_SPINE, 0},
	{"neck", RJ_Pelvis, "NECK", RS_Middle, RIDER_SPINE, 3},
	{"nose", RJ_Neck, "NOSE", RS_Middle, RIDER_NOSE, 0},
	{"right_shoulder", RJ_Neck, "RIGHT SHOULDER", RS_Right, RIDER_SPINE, 2},
	{"right_elbow", RJ_Shoulder, "RIGHT ELBOW", RS_Right, RIDER_RIGHT, 2},
	{"right_hand", RJ_Elbow, "RIGHT ARM", RS_Right, RIDER_RIGHT, 2},
	{"right_hip", RJ_Pelvis, "RIGHT HIP", RS_Right, RIDER_SPINE, 2},
	{"right_knee", RJ_Hip, "RIGHT KNEE", RS_Right, RIDER_RIGHT, 2.5},
	{"right_ankle", RJ_Knee, "RIGHT LEG", RS_Right, RIDER_RIGHT, 2.5},
	{"right_toe", RJ_Ankle, NULL, RS_Right, RIDER_RIGHT, 2.5},
	{"right_ear", RJ_Neck, "RIGHT EAR", RS_Right, RIDER_RIGHT, 0},
	{"left_shoulder", RJ_Neck, "LEFT SHOULDER", RS_Left, RIDER_SPINE, 2},
	{"left_elbow", RJ_Shoulder + RJ_Side, "LEFT ELBOW", RS_Left, RIDER_LEFT, 2},
	{"left_hand", RJ_Elbow + RJ_Side, "LEFT ARM", RS_Left, RIDER_LEFT, 2},
	{"left_hip", RJ_Pelvis, "LEFT HIP", RS_Left, RIDER_SPINE, 2},
	{"left_knee", RJ_Hip + RJ_Side, "LEFT KNEE", RS_Left, RIDER_LEFT, 2.5},
	{"left_ankle", RJ_Knee + RJ_Side, "LEFT LEG", RS_Left, RIDER_LEFT, 2.5},
	{"left_toe", RJ_Ankle + RJ_Side, NULL, RS_Left, RIDER_LEFT, 2.5},
	{"left_ear", RJ_Neck, "LEFT EAR", RS_Left, RIDER_LEFT, 0},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::Init(bool bMounted)
{
	iJoints = 0;
	iHeads = 0;
	iSize = bMounted ? MOUNTED_SIZE : ON_FOOT_SIZE;
	iFeetY = bMounted ? MOUNTED_FEET_Y : ON_FOOT_FEET_Y;
	bHorse = false;
	bRightNear = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns where its first joint is.  That one hangs from iParent, which is RIDER_ROOT if nobody's under them.
//
//////////////////////////////////////////////////////////////////////////
int32 SRiderRig::Add(const char* szWho, const SRigJoint* asFrom, const SFloat64Vec3* asAt, int32 iCount, int32 iParent)
{
	SPlacedJoint*	psJoint;
	int32			iFirst;
	int32			i;

	iFirst = iJoints;
	for (i = 0; i < iCount; i++)
	{
		psJoint = &asJoints[iJoints];
		iJoints++;
		psJoint->sJoint = asFrom[i];
		psJoint->sJoint.iParent = (asFrom[i].iParent == RIDER_ROOT) ? iParent : iFirst + asFrom[i].iParent;
		psJoint->sAt = asAt[i];
		snprintf(psJoint->szName, RIDER_NAME, "%s_%s", szWho, asFrom[i].szName);
	}
	return iFirst;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::AddHorse(void)
{
	SFloat64Vec3	asAt[HJ_Max];
	int32			i;

	for (i = 0; i < HJ_Given; i++)
	{
		asAt[i] = Scale(gasHorseAt[i], HORSE_HIGH);
		if (i >= HJ_Elbow)
		{
			asAt[i + HJ_Side] = Vec(asAt[i].x, -asAt[i].y, asAt[i].z);
		}
	}
	Add("horse", gasHorse, asAt, HJ_Max, RIDER_ROOT);
	bHorse = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetHandOnHorse(ERiderHold eHold, float64 xSeat, int32 y)
{
	if (eHold == RH_Waist)
	{
		return Vec(SEAT_FRONT + .2, y * .85, SEAT_HIGH + 1.2);
	}
	if (eHold == RH_BothReins)
	{
		return Vec(xSeat + 1.9, y * .3, SEAT_HIGH + 1);
	}
	if (y > 0)
	{
		return Vec(xSeat + 1.25, 1.15, SEAT_HIGH + .05);
	}
	return Vec(xSeat + 1.9, -.1, SEAT_HIGH + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Their ears are long, up and back.
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::AddRider(const char* szWho, const SFigureBuild* psBuild, ERiderHold eHold, float64 xSeat)
{
	SFigureLegs		sLegs;
	SFigureArms		sArms;
	SFloat64Vec3	asAt[RJ_Max];
	SFloat64Vec3*	asSide;
	int32			iSide;
	int32			iFirst;
	int32			y;

	PoseLegs(&sLegs, psBuild, LP_Standing, 0);
	if (bHorse)
	{
		sLegs.sHips = Vec(xSeat, 0, SEAT_HIGH);
	}
	PoseArms(&sArms, psBuild, AP_Down, 0, sLegs.fLean, sLegs.sHips);
	asAt[RJ_Pelvis] = sArms.sHips;
	asAt[RJ_Neck] = sArms.GetTrunk(1);
	asAt[RJ_Nose] = Sum(sArms.sHead, Vec(psBuild->fHead, 0, -psBuild->fHead * .1));
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		asSide = (gauiSideBones[iSide] == RIGHT_BONE) ? asAt : &asAt[RJ_Side];
		y = gaiSides[iSide];
		asSide[RJ_Shoulder] = sArms.asSides[iSide].sShoulder;
		asSide[RJ_Ear] = Sum(sArms.sHead, Vec(-psBuild->fHead * .5, psBuild->fHead * 1.7 * y, psBuild->fHead * .55));
		if (bHorse)
		{
			asSide[RJ_Hand] = GetHandOnHorse(eHold, xSeat, y);
			asSide[RJ_Elbow] = BendBones(asSide[RJ_Shoulder], asSide[RJ_Hand], psBuild->fUpper, psBuild->fFore, Vec(-.5, y * .7, -1));
			asSide[RJ_Hip] = Sum(sLegs.sHips, Vec(0, y * psBuild->fHips, 0));
			asSide[RJ_Ankle] = Vec(xSeat + .25, y * 1.7, SEAT_HIGH - (psBuild->fThigh + psBuild->fShin) * .84);
			asSide[RJ_Knee] = BendBones(asSide[RJ_Hip], asSide[RJ_Ankle], psBuild->fThigh, psBuild->fShin, Vec(1, y * .7, 0));
			asSide[RJ_Toe] = Sum(asSide[RJ_Ankle], Vec(1.1, y * .25, -.1));
		}
		else
		{
			asSide[RJ_Hand] = sArms.asSides[iSide].sHand;
			asSide[RJ_Elbow] = sArms.asSides[iSide].sElbow;
			asSide[RJ_Hip] = sLegs.asSides[iSide].sHip;
			asSide[RJ_Ankle] = sLegs.asSides[iSide].sAnkle;
			asSide[RJ_Knee] = sLegs.asSides[iSide].sKnee;
			asSide[RJ_Toe] = sLegs.asSides[iSide].sToe;
		}
	}
	iFirst = Add(szWho, gasRider, asAt, RJ_Max, bHorse ? HJ_Withers : RIDER_ROOT);
	asHeads[iHeads].iJoints = iFirst;
	asHeads[iHeads].sAt = sArms.sHead;
	asHeads[iHeads].fRadius = psBuild->fHead;
	iHeads++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 SRiderRig::GetTurned(const SFloat64Vec3& sAt, int32 iHeading) const
{
	return Sum(GetOnScreen(TurnRound(sAt, (iHeading - RIDER_AS_IS) * RIDER_TURN), false), Vec(iSize / 2, iFeetY, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// PixelLab's plugin keeps a joint as a pixel, and moves one of two that are on the same one.  It's done here so that what's drawn and
// what's written are what it has: whichever's later goes to the nearest that's free.
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::Turn(int32 iHeading)
{
	CGridOf<bool>	cTaken;
	SFloat64Vec3	sRight;
	SFloat64Vec3*	psAt;
	int32			xAt;
	int32			yAt;
	int32			xBest;
	int32			yBest;
	int32			iBest;
	int32			i;
	int32			x;
	int32			y;

	cTaken.Init(iSize, iSize, false, true);
	for (i = 0; i < iJoints; i++)
	{
		psAt = &asJoints[i].sAt;
		*psAt = GetTurned(*psAt, iHeading);
		xAt = (int32)floor(psAt->x);
		yAt = (int32)floor(psAt->y);
		xBest = xAt;
		yBest = yAt;
		iBest = cTaken.Get(xAt, yAt) ? iSize * iSize : 0;
		for (y = -3; y <= 3; y++)
		{
			for (x = -3; x <= 3; x++)
			{
				if ((x * x + y * y < iBest) && !cTaken.Get(xAt + x, yAt + y))
				{
					iBest = x * x + y * y;
					xBest = xAt + x;
					yBest = yAt + y;
				}
			}
		}
		cTaken.Set(xBest, yBest, true);
		psAt->x = xBest;
		psAt->y = yBest;
	}
	for (i = 0; i < iHeads; i++)
	{
		asHeads[i].sAt = GetTurned(asHeads[i].sAt, iHeading);
	}
	sRight = TurnRound(Vec(0, 1, 0), (iHeading - RIDER_AS_IS) * RIDER_TURN);
	bRightNear = Dot(sRight, FIGURE_VIEW) > 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::Init(int32 iWide, int32 iHigh)
{
	mcSheet.Init(iWide, iHigh);
	mcSheet.Fill(RIDER_BACKDROP);
	mcNearest.Init(iWide, iHigh, RIDER_FAR_OFF, -RIDER_FAR_OFF);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::Kill(void)
{
	mcSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Darker at its edge, so that it's plain when one's in front of another.
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::DrawBall(const SInt32Vec2& sCorner, const SFloat64Vec3& sAt, float64 fThick, ARGB32 sColour)
{
	float64	fX;
	float64	fY;
	float64	fRadius;
	float64	fAway;
	float64	fNear;
	int32	x;
	int32	y;

	fX = sCorner.x + RIDER_FINER * (sAt.x + .5);
	fY = sCorner.y + RIDER_FINER * (sAt.y + .5);
	fRadius = RIDER_FINER * fThick / 2;
	for (y = (int32)floor(fY - fRadius); y <= (int32)ceil(fY + fRadius); y++)
	{
		for (x = (int32)floor(fX - fRadius); x <= (int32)ceil(fX + fRadius); x++)
		{
			fAway = (x + .5 - fX) * (x + .5 - fX) + (y + .5 - fY) * (y + .5 - fY);
			if (fAway > fRadius * fRadius)
			{
				continue;
			}
			fNear = sAt.z + sqrt(fRadius * fRadius - fAway) / (RIDER_FINER * FIGURE_SCALE);
			if (fNear > mcNearest.Get(x, y))
			{
				mcNearest.Set(x, y, fNear);
				mcSheet.Set(x, y, ScaleColour(sColour, ((fThick >= 2) && (fAway > (fRadius - 1) * (fRadius - 1))) ? 60 : 100, 100));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::DrawStick(const SInt32Vec2& sCorner, const SFloat64Vec3& sFrom, const SFloat64Vec3& sTo, float64 fThick, ARGB32 sColour)
{
	int32	iSteps;
	int32	i;

	iSteps = (int32)ceil(RIDER_FINER * (fabs(sTo.x - sFrom.x) + fabs(sTo.y - sFrom.y))) + 1;
	for (i = 0; i <= iSteps; i++)
	{
		DrawBall(sCorner, Mix(sFrom, sTo, (float64)i / iSteps), fThick, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground, pointing the way that they face.
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::DrawArrow(const SInt32Vec2& sCorner, const SRiderRig* psRig, int32 iHeading)
{
	SFloat64Vec3	sTip;
	float64			fLong;
	int32			i;

	fLong = psRig->bHorse ? 9 : 3.2;
	sTip = psRig->GetTurned(Vec(fLong, 0, 0), iHeading);
	DrawStick(sCorner, psRig->GetTurned(Vec(0, 0, 0), iHeading), sTip, 1, RIDER_GROUND);
	for (i = -1; i <= 1; i += 2)
	{
		DrawStick(sCorner, psRig->GetTurned(Vec(fLong - 1, .8 * i, 0), iHeading), sTip, 1, RIDER_GROUND);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::DrawRig(const SInt32Vec2& sCorner, const SRiderRig* psRig, int32 iHeading)
{
	const SPlacedJoint*	psJoint;
	SFloat64Vec3		sLow;
	const SRiderHead*	psHead;
	int32				i;

	DrawArrow(sCorner, psRig, iHeading);
	if (psRig->bHorse)
	{
		sLow = Vec(0, 0, -HORSE_BARREL_LOW * HORSE_HIGH);
		DrawStick(sCorner, psRig->GetTurned(Sum(Scale(gasHorseAt[HJ_Withers], HORSE_HIGH), sLow), iHeading), psRig->GetTurned(Sum(Scale(gasHorseAt[HJ_Croup], HORSE_HIGH), sLow), iHeading),
			2 * HORSE_GIRTH * HORSE_HIGH * FIGURE_SCALE, HORSE_BARREL);
	}
	for (i = 0; i < psRig->iJoints; i++)
	{
		psJoint = &psRig->asJoints[i];
		if ((psJoint->sJoint.iParent != RIDER_ROOT) && (psJoint->sJoint.fThick > 0))
		{
			DrawStick(sCorner, psRig->asJoints[psJoint->sJoint.iParent].sAt, psJoint->sAt, psJoint->sJoint.fThick, psJoint->sJoint.sColour);
		}
	}
	for (i = 0; i < psRig->iHeads; i++)
	{
		psHead = &psRig->asHeads[i];
		psJoint = &psRig->asJoints[psHead->iJoints];
		DrawStick(sCorner, psJoint[RJ_Neck].sAt, psHead->sAt, 2, RIDER_SPINE);
		DrawBall(sCorner, psHead->sAt, 2 * psHead->fRadius * FIGURE_SCALE, RIDER_FACE);
		DrawStick(sCorner, psHead->sAt, psJoint[RJ_Ear].sAt, 1.5, RIDER_RIGHT);
		DrawStick(sCorner, psHead->sAt, psJoint[RJ_Ear + RJ_Side].sAt, 1.5, RIDER_LEFT);
		DrawBall(sCorner, psJoint[RJ_Nose].sAt, 2.5, RIDER_NOSE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStickPage::Save(const char* szName)
{
	char	szFile[MOST_PATH];

	snprintf(szFile, sizeof(szFile), LOOK_FOLDER "%s.png", szName);
	return mcSheet.SaveChanged(szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLord(SRiderRig* psDest)
{
	psDest->Init(true);
	psDest->AddHorse();
	psDest->AddRider("lord", &gsElfLord, RH_OneRein, SEAT_ALONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLady(SRiderRig* psDest)
{
	psDest->Init(true);
	psDest->AddHorse();
	psDest->AddRider("lady", &gsElfLady, RH_BothReins, SEAT_ALONE);
}


//////////////////////////////////////////////////////////////////////////
//
// On one horse, with her behind him.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBoth(SRiderRig* psDest)
{
	psDest->Init(true);
	psDest->AddHorse();
	psDest->AddRider("lord", &gsElfLord, RH_OneRein, SEAT_FRONT);
	psDest->AddRider("lady", &gsElfLady, RH_Waist, SEAT_BEHIND);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHorse(SRiderRig* psDest)
{
	psDest->Init(true);
	psDest->AddHorse();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLordOnFoot(SRiderRig* psDest)
{
	psDest->Init(false);
	psDest->AddRider("lord", &gsElfLord, RH_Down, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLadyOnFoot(SRiderRig* psDest)
{
	psDest->Init(false);
	psDest->AddRider("lady", &gsElfLady, RH_Down, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMan(SRiderRig* psDest)
{
	psDest->Init(false);
	psDest->AddRider("man", &gasFigureBuilds[FB_Man], RH_Down, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWoman(SRiderRig* psDest)
{
	psDest->Init(false);
	psDest->AddRider("woman", &gasFigureBuilds[FB_Woman], RH_Down, 0);
}


static const SRiders	gasRiders[] =
{
	{"lord", MakeLord},
	{"lady", MakeLady},
	{"both", MakeBoth},
	{"horse", MakeHorse},
	{"lord-on-foot", MakeLordOnFoot},
	{"lady-on-foot", MakeLadyOnFoot},
};


//Side by side, to see how big they are.
static const SRiders	gasSizes[] =
{
	{"man", MakeMan},
	{"lord-on-foot", MakeLordOnFoot},
	{"woman", MakeWoman},
	{"lady-on-foot", MakeLadyOnFoot},
	{"horse", MakeHorse},
	{"lord", MakeLord},
};


//////////////////////////////////////////////////////////////////////////
//
// What kind it is and its picture's size, and each joint with what it hangs from and which of PixelLab's it's like.
//
//////////////////////////////////////////////////////////////////////////
static void WriteRig(CChars* pszDest, const SRiderRig* psRig)
{
	const SPlacedJoint*	psJoint;
	const char*			szParent;
	const char*			szEstimate;
	char				szLine[256];
	int32				i;

	snprintf(szLine, sizeof(szLine), "rig %s %i\n", psRig->bHorse ? "four-legged" : "person", psRig->iSize);
	pszDest->Append(szLine);
	for (i = 0; i < psRig->iJoints; i++)
	{
		psJoint = &psRig->asJoints[i];
		szParent = (psJoint->sJoint.iParent == RIDER_ROOT) ? "-" : psRig->asJoints[psJoint->sJoint.iParent].szName;
		szEstimate = psJoint->sJoint.szEstimate;
		if ((szEstimate == NULL) || (psRig->bHorse && (i >= HJ_Max)))
		{
			//PixelLab's four-legged animal has nobody on it.
			szEstimate = "-";
		}
		snprintf(szLine, sizeof(szLine), "joint %s %s %s\n", psJoint->szName, szParent, szEstimate);
		pszDest->Append(szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Heading, joint, across, down, and which side of them's nearest.
//
//////////////////////////////////////////////////////////////////////////
static void WriteHeading(CChars* pszDest, const SRiderRig* psRig, int32 iHeading)
{
	const SPlacedJoint*	psJoint;
	const char*			szSide;
	char				szLine[128];
	int32				i;

	for (i = 0; i < psRig->iJoints; i++)
	{
		psJoint = &psRig->asJoints[i];
		szSide = "mid";
		if (psJoint->sJoint.eSide != RS_Middle)
		{
			szSide = ((psJoint->sJoint.eSide == RS_Right) == psRig->bRightNear) ? "near" : "far";
		}
		snprintf(szLine, sizeof(szLine), "at %i %s %i %i %s\n", iHeading, psJoint->szName, (int32)psJoint->sAt.x, (int32)psJoint->sAt.y, szSide);
		pszDest->Append(szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ShowRiders(const SRiders* psRiders)
{
	SRiderRig	sRig;
	CStickPage	cPage;
	CChars		szText;
	SInt32Vec2	sCorner;
	char		szName[PAINTING_NAME];
	char		szFile[MOST_PATH];
	int32		iHeading;
	int32		iPlace;
	int32		iCell;
	bool		bResult;

	psRiders->fMake(&sRig);
	iCell = sRig.iSize * RIDER_FINER;
	cPage.Init(RIDER_ACROSS * iCell, VEHICLE_HEADINGS / RIDER_ACROSS * iCell);
	szText.Init();
	WriteRig(&szText, &sRig);
	for (iHeading = 0; iHeading < VEHICLE_HEADINGS; iHeading++)
	{
		psRiders->fMake(&sRig);
		sRig.Turn(iHeading);
		iPlace = (iHeading + VEHICLE_HEADINGS - RIDER_FIRST) % VEHICLE_HEADINGS;
		sCorner.Init(iPlace % RIDER_ACROSS * iCell, iPlace / RIDER_ACROSS * iCell);
		cPage.DrawRig(sCorner, &sRig, iHeading);
		WriteHeading(&szText, &sRig, iHeading);
	}
	snprintf(szName, sizeof(szName), "riders %s", psRiders->szName);
	bResult = cPage.Save(szName);
	snprintf(szFile, sizeof(szFile), LOOK_FOLDER "%s.txt", szName);
	bResult = WriteChanged(szFile, &szText) && bResult;
	szText.Kill();
	cPage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The elves beside the people whom they're 1.3 times as tall as, all with their feet on one line.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowSizes(void)
{
	SRiderRig	sRig;
	CStickPage	cPage;
	SInt32Vec2	sCorner;
	int32		iAcross;
	bool		bResult;

	iAcross = 0;
	for (const SRiders& s : gasSizes)
	{
		s.fMake(&sRig);
		iAcross += sRig.iSize;
	}
	cPage.Init(iAcross * RIDER_FINER, MOUNTED_SIZE * RIDER_FINER);
	iAcross = 0;
	for (const SRiders& s : gasSizes)
	{
		s.fMake(&sRig);
		sRig.Turn(RIDER_AS_IS);
		sCorner.Init(iAcross * RIDER_FINER, (MOUNTED_FEET_Y - sRig.iFeetY) * RIDER_FINER);
		cPage.DrawRig(sCorner, &sRig, RIDER_AS_IS);
		iAcross += sRig.iSize;
	}
	bResult = cPage.Save("riders sizes");
	cPage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowRiderSticks(int iArguments, char** aszArguments)
{
	bool	bResult;

	bResult = ShowSizes();
	for (const SRiders& s : gasRiders)
	{
		if (IsAsked(s.szName, iArguments, aszArguments))
		{
			bResult = ShowRiders(&s) && bResult;
		}
	}
	return bResult;
}

