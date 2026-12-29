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
#include "FigurePicture.h"
#include "PaintedFigure.h"
#include "PaintedPeople.h"
#include "PaintingFiles.h"
#include "PaintedEveryone.h"
#include "PeopleGuides.h"
#include "PeopleGuns.h"
#include "PeopleSheets.h"
#include "PersonCutout.h"
#include "PersonView.h"
#include "Sheet.h"
#include "TextFiles.h"
#include "PeopleSticks.h"


#define STICK_FINER		4				//How much bigger than in the game they're drawn to look at.
#define STICK_STEPS		8
#define STICK_AS_IS		3				//The heading that everybody's figure faces from in front.
#define STICK_TURN		30				//Degrees to a heading.
#define STICK_BACKDROP	0xff544c4a
#define STICK_RIGHT		0xffff6c3c		//Their own right.
#define STICK_LEFT		0xff3050ff
#define STICK_FACE		0xffb0d8f0
#define STICK_HAIR		0xff303a4a
#define STICK_CHEST		0xffe8e8e8
#define STICK_BACK		0xff7c7470
#define STICK_NOSE		0xff00e0ff
#define START_LINE		40				//What's darker is somebody's outline.
#define HEAD_MOVED		1				//Any more, and they were given another hat or their head's held higher.
#define STICK_GROUND	0xff90c830
#define STICK_GUN		0xff30d0ff


static const SPaint	gsStartLine = {13, 15, 22};


//As PixelLab names them, with _ for a space.
enum EStickJoint
{
	SJ_Nose,
	SJ_Neck,
	SJ_RightShoulder,
	SJ_RightElbow,
	SJ_RightHand,
	SJ_LeftShoulder,
	SJ_LeftElbow,
	SJ_LeftHand,
	SJ_RightHip,
	SJ_RightKnee,
	SJ_RightAnkle,
	SJ_LeftHip,
	SJ_LeftKnee,
	SJ_LeftAnkle,
	SJ_RightEye,
	SJ_LeftEye,
	SJ_RightEar,
	SJ_LeftEar,

	SJ_Named,

	SJ_Head = SJ_Named,		//These aren't PixelLab's.
	SJ_RightToe,
	SJ_LeftToe,

	SJ_Max,
};


struct SStick
{
	EStickJoint	eFrom;
	EStickJoint	eTo;
	ARGB32		sColour;
	float64		fThick;		//In pixels of the game.
};


//Somebody turned to a heading.
struct SStickFigure
{
	SFloat64Vec3	asAt[SJ_Max];		//On the picture, with how near each is.
	float64			fTurn;
	float64			fHead;
	SFigureArms		sArms;				//As they are before they're turned.

	bool	IsFaceSeen(void) const { return asAt[SJ_Nose].z > asAt[SJ_Head].z; }
};


static const char* const	gaszJoints[SJ_Named] =
{
	"NOSE", "NECK", "RIGHT_SHOULDER", "RIGHT_ELBOW", "RIGHT_ARM", "LEFT_SHOULDER", "LEFT_ELBOW", "LEFT_ARM", "RIGHT_HIP", "RIGHT_KNEE", "RIGHT_LEG",
	"LEFT_HIP", "LEFT_KNEE", "LEFT_LEG", "RIGHT_EYE", "LEFT_EYE", "RIGHT_EAR", "LEFT_EAR",
};


static const SStick	gasSticks[] =
{
	{SJ_RightShoulder, SJ_RightElbow, STICK_RIGHT, 2},
	{SJ_RightElbow, SJ_RightHand, STICK_RIGHT, 2},
	{SJ_LeftShoulder, SJ_LeftElbow, STICK_LEFT, 2},
	{SJ_LeftElbow, SJ_LeftHand, STICK_LEFT, 2},
	{SJ_RightHip, SJ_RightKnee, STICK_RIGHT, 2.5},
	{SJ_RightKnee, SJ_RightAnkle, STICK_RIGHT, 2.5},
	{SJ_RightAnkle, SJ_RightToe, STICK_RIGHT, 2.5},
	{SJ_LeftHip, SJ_LeftKnee, STICK_LEFT, 2.5},
	{SJ_LeftKnee, SJ_LeftAnkle, STICK_LEFT, 2.5},
	{SJ_LeftAnkle, SJ_LeftToe, STICK_LEFT, 2.5},
};


//////////////////////////////////////////////////////////////////////////
//
// From the figure that they're painted over, turned to the heading.
//
//////////////////////////////////////////////////////////////////////////
static void PoseSticks(SStickFigure* psDest, const SPaintedPerson* psPerson, EFigurePose ePose, const SGunHold* psHold, int32 iStep, int32 iHeading)
{
	SPaintedPose	sPose;
	SFloat64Vec3	asAt[SJ_Max];
	SFloat64Vec3	sHead;
	float64			fHead;
	int32			iSide;
	int32			iArm;
	int32			iLeg;
	int32			i;

	PosePainted(&sPose, psPerson, ePose, iStep);
	if (psHold != NULL)
	{
		HoldGun(&sPose.sArms, psPerson->GetBuild(), psHold);
	}
	psDest->sArms = sPose.sArms;
	sHead = sPose.sArms.sHead;
	fHead = psPerson->GetBuild()->fHead;
	asAt[SJ_Head] = sHead;
	asAt[SJ_Nose] = Sum(sHead, Vec(fHead, 0, -fHead * .1));
	asAt[SJ_Neck] = sPose.sArms.GetTrunk(1);
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		i = (gauiSideBones[iSide] == RIGHT_BONE) ? 0 : 1;
		iArm = (i == 0) ? SJ_RightShoulder : SJ_LeftShoulder;
		iLeg = (i == 0) ? SJ_RightHip : SJ_LeftHip;
		asAt[iArm] = sPose.sArms.asSides[iSide].sShoulder;
		asAt[iArm + 1] = sPose.sArms.asSides[iSide].sElbow;
		asAt[iArm + 2] = sPose.sArms.asSides[iSide].sHand;
		asAt[iLeg] = sPose.sLegs.asSides[iSide].sHip;
		asAt[iLeg + 1] = sPose.sLegs.asSides[iSide].sKnee;
		asAt[iLeg + 2] = sPose.sLegs.asSides[iSide].sAnkle;
		asAt[SJ_RightToe + i] = sPose.sLegs.asSides[iSide].sToe;
		asAt[SJ_RightEye + i] = Sum(sHead, Vec(fHead * .85, fHead * .42 * gaiSides[iSide], fHead * .15));
		asAt[SJ_RightEar + i] = Sum(sHead, Vec(0, fHead * .95 * gaiSides[iSide], 0));
	}
	psDest->fTurn = (iHeading - STICK_AS_IS) * STICK_TURN;
	psDest->fHead = fHead;
	for (i = 0; i < SJ_Max; i++)
	{
		psDest->asAt[i] = GetOnScreen(TurnRound(asAt[i], psDest->fTurn), false);
		psDest->asAt[i].x += FIGURE_FEET_X;
		psDest->asAt[i].y += FIGURE_FEET_Y;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawDot(CSheet* pcSheet, const SInt32Vec2& sCorner, const SFloat64Vec3& sAt, float64 fRadius, ARGB32 sColour)
{
	float64	fX;
	float64	fY;
	int32	x;
	int32	y;

	fX = sCorner.x + STICK_FINER * sAt.x;
	fY = sCorner.y + STICK_FINER * sAt.y;
	fRadius *= STICK_FINER;
	for (y = (int32)floor(fY - fRadius); y <= (int32)ceil(fY + fRadius); y++)
	{
		for (x = (int32)floor(fX - fRadius); x <= (int32)ceil(fX + fRadius); x++)
		{
			if ((x + .5 - fX) * (x + .5 - fX) + (y + .5 - fY) * (y + .5 - fY) <= fRadius * fRadius)
			{
				pcSheet->Set(x, y, sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawStick(CSheet* pcSheet, const SInt32Vec2& sCorner, const SFloat64Vec3& sFrom, const SFloat64Vec3& sTo, float64 fThick, ARGB32 sColour)
{
	int32	iSteps;
	int32	i;
	float64	f;

	iSteps = (int32)ceil(STICK_FINER * (fabs(sTo.x - sFrom.x) + fabs(sTo.y - sFrom.y))) + 1;
	for (i = 0; i <= iSteps; i++)
	{
		f = (float64)i / iSteps;
		DrawDot(pcSheet, sCorner, Sum(Scale(sFrom, 1 - f), Scale(sTo, f)), fThick / 2, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Their chest is light and their back's dark, so it's plain which of them is seen, and how much of it.
//
//////////////////////////////////////////////////////////////////////////
static void DrawTrunk(CSheet* pcSheet, const SInt32Vec2& sCorner, const SStickFigure* psFigure)
{
	SFloat64Vec3	sTop;
	SFloat64Vec3	sBottom;
	int32			i;
	float64			f;

	for (i = 0; i <= 32; i++)
	{
		f = i / 32.0;
		sTop = Sum(Scale(psFigure->asAt[SJ_RightShoulder], 1 - f), Scale(psFigure->asAt[SJ_LeftShoulder], f));
		sBottom = Sum(Scale(psFigure->asAt[SJ_RightHip], 1 - f), Scale(psFigure->asAt[SJ_LeftHip], f));
		DrawStick(pcSheet, sCorner, sTop, sBottom, 1, psFigure->IsFaceSeen() ? STICK_CHEST : STICK_BACK);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground, pointing the way that they face.
//
//////////////////////////////////////////////////////////////////////////
static void DrawArrow(CSheet* pcSheet, const SInt32Vec2& sCorner, const SStickFigure* psFigure)
{
	SFloat64Vec3	sFeet;
	SFloat64Vec3	sTip;
	SFloat64Vec3	sBarb;
	int32			i;

	sFeet = Vec(FIGURE_FEET_X, FIGURE_FEET_Y, 0);
	sTip = Sum(sFeet, GetOnScreen(TurnRound(Vec(2.4, 0, 0), psFigure->fTurn), false));
	DrawStick(pcSheet, sCorner, sFeet, sTip, 1, STICK_GROUND);
	for (i = -1; i <= 1; i += 2)
	{
		sBarb = Sum(sFeet, GetOnScreen(TurnRound(Vec(1.6, .6 * i, 0), psFigure->fTurn), false));
		DrawStick(pcSheet, sCorner, sBarb, sTip, 1, STICK_GROUND);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawHead(CSheet* pcSheet, const SInt32Vec2& sCorner, const SStickFigure* psFigure)
{
	const SFloat64Vec3*	asAt;
	int32				i;

	asAt = psFigure->asAt;
	DrawDot(pcSheet, sCorner, asAt[SJ_Head], psFigure->fHead * FIGURE_SCALE, psFigure->IsFaceSeen() ? STICK_FACE : STICK_HAIR);
	for (i = SJ_RightEye; i <= SJ_LeftEar; i++)
	{
		if (asAt[i].z > asAt[SJ_Head].z)
		{
			DrawDot(pcSheet, sCorner, asAt[i], .9, ((i - SJ_RightEye) % 2 == 0) ? STICK_RIGHT : STICK_LEFT);
		}
	}
	if (psFigure->IsFaceSeen())
	{
		DrawDot(pcSheet, sCorner, asAt[SJ_Nose], 1.2, STICK_NOSE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's further than their trunk's drawn before it.
//
//////////////////////////////////////////////////////////////////////////
static void DrawSticks(CSheet* pcSheet, const SInt32Vec2& sCorner, const SStickFigure* psFigure)
{
	const SFloat64Vec3*	asAt;
	float64				fMiddle;
	int32				i;

	asAt = psFigure->asAt;
	DrawArrow(pcSheet, sCorner, psFigure);
	for (i = 0; i < 2; i++)
	{
		for (const SStick& s : gasSticks)
		{
			fMiddle = (s.eFrom < SJ_RightHip) ? asAt[SJ_RightShoulder].z + asAt[SJ_LeftShoulder].z : asAt[SJ_RightHip].z + asAt[SJ_LeftHip].z;
			fMiddle -= ((s.eFrom == SJ_RightHip) || (s.eFrom == SJ_RightKnee) || (s.eFrom == SJ_RightAnkle) || (s.eFrom == SJ_RightShoulder) || (s.eFrom == SJ_RightElbow)) ? 2 * asAt[(s.eFrom < SJ_RightHip) ? SJ_RightShoulder : SJ_RightHip].z : 2 * asAt[(s.eFrom < SJ_RightHip) ? SJ_LeftShoulder : SJ_LeftHip].z;
			if ((fMiddle <= 0) == (i == 1))
			{
				DrawStick(pcSheet, sCorner, asAt[s.eFrom], asAt[s.eTo], s.fThick, s.sColour);
			}
		}
		if (i == 0)
		{
			DrawTrunk(pcSheet, sCorner, psFigure);
		}
	}
	DrawStick(pcSheet, sCorner, asAt[SJ_Neck], asAt[SJ_Head], 2, STICK_FACE);
	DrawHead(pcSheet, sCorner, psFigure);
}


//////////////////////////////////////////////////////////////////////////
//
// Every piece of it's a stick, at the angle that it's really seen at.
//
//////////////////////////////////////////////////////////////////////////
static void DrawGunSticks(CSheet* pcSheet, const SInt32Vec2& sCorner, const SStickFigure* psFigure, const SGunHold* psHold)
{
	SFloat64Vec3	asEnds[2];
	int32			i;
	int32			j;

	for (i = 0; i < psHold->iParts; i++)
	{
		asEnds[0] = GetOnGun(&psFigure->sArms, psHold, psHold->asParts[i].sFrom);
		asEnds[1] = GetOnGun(&psFigure->sArms, psHold, psHold->asParts[i].sTo);
		for (j = 0; j < 2; j++)
		{
			asEnds[j] = GetOnScreen(TurnRound(asEnds[j], psFigure->fTurn), false);
			asEnds[j].x += FIGURE_FEET_X;
			asEnds[j].y += FIGURE_FEET_Y;
		}
		DrawStick(pcSheet, sCorner, asEnds[0], asEnds[1], 1.5, STICK_GUN);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Step, heading, joint, across, down and how near.
//
//////////////////////////////////////////////////////////////////////////
static void WriteSticks(CChars* pszDest, const SStickFigure* psFigure, int32 iStep, int32 iHeading)
{
	char	szLine[128];
	int32	i;

	for (i = 0; i < SJ_Named; i++)
	{
		snprintf(szLine, sizeof(szLine), "%i %i %s %.2f %.2f %.3f\n", iStep, iHeading, gaszJoints[i], psFigure->asAt[i].x, psFigure->asAt[i].y, psFigure->asAt[i].z);
		pszDest->Append(szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A row to each step, and a column to each heading.  A gun that they hold is drawn by itself as well.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowPersonsSticks(EPaintedPerson ePerson, EFigurePose ePose, const SGunHold* psHold)
{
	const SPaintedPerson*	psPerson;
	SStickFigure			sFigure;
	CSheet					cSheet;
	CSheet					cGuns;
	CChars					szText;
	const char*				szPose;
	SInt32Vec2				sCorner;
	char					szFile[MOST_PATH];
	int32					iSteps;
	int32					iStep;
	int32					iHeading;
	bool					bResult;

	psPerson = &gasPaintedPeople[ePerson];
	iSteps = ((ePose == FP_Walking) || (ePose == FP_Running)) ? STICK_STEPS : 1;
	cSheet.Init(VEHICLE_HEADINGS * FIGURE_WIDE * STICK_FINER, iSteps * FIGURE_HIGH * STICK_FINER);
	cSheet.Fill(STICK_BACKDROP);
	cGuns.Init(VEHICLE_HEADINGS * FIGURE_WIDE, 2 * FIGURE_HIGH);
	cGuns.Fill(0);
	szPose = (psHold != NULL) ? psHold->szName : gasPosePairs[ePose].szName;
	szText.Init();
	for (iStep = 0; iStep < iSteps; iStep++)
	{
		for (iHeading = 0; iHeading < VEHICLE_HEADINGS; iHeading++)
		{
			PoseSticks(&sFigure, psPerson, ePose, psHold, iStep, iHeading);
			sCorner.Init(iHeading * FIGURE_WIDE * STICK_FINER, iStep * FIGURE_HIGH * STICK_FINER);
			DrawSticks(&cSheet, sCorner, &sFigure);
			if (psHold != NULL)
			{
				DrawGunSticks(&cSheet, sCorner, &sFigure, psHold);
				sCorner.Init(iHeading * FIGURE_WIDE, 0);
				DrawGun(&cGuns, sCorner, &sFigure.sArms, psHold, sFigure.fTurn);
			}
			WriteSticks(&szText, &sFigure, iStep, iHeading);
		}
	}
	snprintf(szFile, sizeof(szFile), LOOK_FOLDER "sticks %s %s.png", psPerson->szName, szPose);
	bResult = cSheet.SaveChanged(szFile);
	snprintf(szFile, sizeof(szFile), LOOK_FOLDER "sticks %s %s.txt", psPerson->szName, szPose);
	bResult = WriteChanged(szFile, &szText) && bResult;
	if (psHold != NULL)
	{
		snprintf(szFile, sizeof(szFile), LOOK_FOLDER "gun %s %s.png", psPerson->szName, szPose);
		bResult = cGuns.SaveChanged(szFile) && bResult;
	}
	szText.Kill();
	cGuns.Kill();
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowSticks(int iArguments, char** aszArguments)
{
	const SGunHold*	psHold;
	EFigurePose		ePose;
	EPaintedPerson	ePerson;
	int32			i;
	bool			bResult;

	psHold = FindGunHold(aszArguments[0]);
	ePose = (psHold != NULL) ? FP_Standing : FindPose(aszArguments[0]);
	if (ePose == FP_Max)
	{
		printf("There isn't a pose called %s.\n", aszArguments[0]);
		return false;
	}
	bResult = true;
	for (i = 1; bResult && (i < iArguments); i++)
	{
		ePerson = FindPerson(aszArguments[i]);
		if (ePerson == PN_None)
		{
			printf("There isn't anybody called %s.\n", aszArguments[i]);
			return false;
		}
		bResult = ShowPersonsSticks(ePerson, ePose, psHold);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 FindTop(const CPixels& cPixels)
{
	int32	iTop;

	iTop = PAIR_WIDE;
	for (const SPixelOf<SPaint>& s : cPixels)
	{
		iTop = Lesser(iTop, s.y);
	}
	return iTop;
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever's nearest of their parts is on top.
//
//////////////////////////////////////////////////////////////////////////
static CPixels PutTogether(const SGameFrame* psFrame, CPixels* pcHead)
{
	CNearMap		cNearest;
	CPixels			cWhole;
	SPoint			asFrom[CP_Max];
	int32			aiNear[CP_Max];
	const int32*	piWas;
	SPoint			sAt;
	int32			iNear;
	int32			i;

	asFrom[CP_Legs] = {0, 0};
	asFrom[CP_Top] = psFrame->sJoints.sHips;
	asFrom[CP_Pack] = psFrame->sJoints.sHips;
	asFrom[CP_Head] = psFrame->sJoints.sHips + psFrame->sJoints.sHead;
	aiNear[CP_Legs] = 0;
	aiNear[CP_Top] = psFrame->sJoints.iHips;
	aiNear[CP_Pack] = psFrame->sJoints.iHips;
	aiNear[CP_Head] = psFrame->sJoints.iHips + psFrame->sJoints.iHead;
	for (i = 0; i < CP_Max; i++)
	{
		for (const SPixelOf<SGamePaint>& s : psFrame->ac[i])
		{
			sAt = s.At() + asFrom[i] + SPoint{FIGURE_FEET_X, FIGURE_FEET_Y};
			iNear = s.t.iNear + aiNear[i];
			piWas = cNearest.Get(sAt);
			if ((piWas == NULL) || (iNear > *piWas))
			{
				cNearest.Set(sAt, iNear);
				cWhole.Set(sAt, s.t.sPaint);
				if (i == CP_Head)
				{
					pcHead->Set(sAt, s.t.sPaint);
				}
			}
		}
	}
	return cWhole;
}


//////////////////////////////////////////////////////////////////////////
//
// The body's as it was painted, as cutting it up and mending it only took from it, and the head's as the game has it.  Whoever's head was
// moved since has the game's body as well, as there's a neck on it.
//
//////////////////////////////////////////////////////////////////////////
static CPixels GetStart(CPaintedEveryone* pcEveryone, EPaintedPerson ePerson, bool bBack)
{
	CPersonCutout	cCutout;
	SPersonPoses	sPoses;
	CPixels			acWhole[FIGURE_SIDES];
	CPixels			acHeads[FIGURE_SIDES];
	CPixels			cPainted;
	int32			iSide;
	bool			bMoved;

	bMoved = false;
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		acWhole[iSide] = PutTogether(pcEveryone->GetGame(ePerson, iSide != 0)->Get(FP_Standing), &acHeads[iSide]);
		bMoved = bMoved || (FindTop(pcEveryone->GetPose(ePerson, FP_Standing, iSide != 0)) - FindTop(acHeads[iSide]) > HEAD_MOVED);
	}
	if (bMoved)
	{
		return acWhole[bBack];
	}
	sPoses = SPersonPoses();
	cCutout.Init(pcEveryone->GetPaintings(), ePerson, bBack, &sPoses);
	cCutout.Cut();
	cPainted = sPoses.ac[FP_Standing];
	KeepBiggest(&cPainted);
	for (const SPixelOf<SPaint>& s : acHeads[bBack])
	{
		cPainted.Set(s.At(), s.t);
	}
	return cPainted;
}


//////////////////////////////////////////////////////////////////////////
//
// Only who's asked for, with an outline all the way round them.
//
//////////////////////////////////////////////////////////////////////////
bool ShowStarts(int iArguments, char** aszArguments)
{
	static const SPoint	asBeside[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
	CPaintedEveryone*	pcEveryone;
	CPixels				cWhole;
	CPixels				cStart;
	EPaintedPerson		ePerson;
	char				szName[PAINTING_NAME];
	int32				i;
	int32				iSide;
	bool				bResult;

	pcEveryone = new CPaintedEveryone;
	bResult = pcEveryone->Init();
	if (bResult)
	{
		pcEveryone->Make(true);
	}
	for (i = 0; bResult && (i < iArguments); i++)
	{
		ePerson = FindPerson(aszArguments[i]);
		if (ePerson == PN_None)
		{
			printf("There isn't anybody called %s.\n", aszArguments[i]);
			bResult = false;
			break;
		}
		for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
		{
			cWhole = GetStart(pcEveryone, ePerson, iSide != 0);
			cStart = cWhole;
			for (const SPixelOf<SPaint>& s : cWhole)
			{
				for (const SPoint& sWay : asBeside)
				{
					if ((MostOf(s.t) > START_LINE) && !cWhole.Has(s.At() + sWay))
					{
						cStart.Set(s.At() + sWay, gsStartLine);
					}
				}
			}
			snprintf(szName, PAINTING_NAME, "made/start %s %s", gasPaintedPeople[ePerson].szName, GetSideName(iSide != 0));
			bResult = SavePage(cStart, PAIR_WIDE, PAIR_WIDE, szName) && bResult;
		}
	}
	pcEveryone->Kill();
	delete pcEveryone;
	return bResult;
}

