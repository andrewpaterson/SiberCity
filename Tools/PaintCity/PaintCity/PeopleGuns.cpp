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
#include <string.h>
#include "FigurePicture.h"
#include "PixelWork.h"
#include "PythonMath.h"
#include "PeopleGuns.h"


#define GUN_MIDDLE		.6		//How far along a gun from its grip is where it's judged to be in front of somebody or behind them.
#define GUN_BESIDE		4


static const SPaint		gsGunLine = {13, 15, 22};


//They're all heavy, plain and mechanical.
static const SGunPart	gasPistol[] =
{
	{Vec(-.12, 0, .26), Vec(1.10, 0, .26), .20, .18, BT_Metal},		//Its slide and its barrel,
	{Vec(.02, 0, .08), Vec(-.14, 0, -.36), .17, .18, BT_Dark},		//its grip,
	{Vec(.34, 0, .02), Vec(.52, 0, .08), .10, .10, BT_Dark},		//and its guard.
};
static const SGunPart	gasShotgun[] =
{
	{Vec(-.86, 0, -.22), Vec(-.10, 0, .10), .20, .20, BT_Cloth},	//What's left of its stock,
	{Vec(-.10, 0, .16), Vec(.55, 0, .20), .21, .21, BT_Metal},		//its breech,
	{Vec(.55, 0, .22), Vec(2.10, 0, .24), .19, .19, BT_Metal},		//both barrels,
	{Vec(.80, 0, .02), Vec(1.55, 0, .04), .20, .19, BT_Cloth},		//and what their other hand's on.
};
static const SGunPart	gasAutomatic[] =
{
	{Vec(-1.05, 0, -.06), Vec(-.15, 0, .16), .24, .18, BT_Dark},	//Its stock,
	{Vec(-.15, 0, .20), Vec(1.20, 0, .20), .24, .23, BT_Metal},		//its body,
	{Vec(.10, 0, .52), Vec(.85, 0, .52), .11, .11, BT_Dark},		//the rail along its top,
	{Vec(1.20, 0, .20), Vec(2.55, 0, .20), .15, .14, BT_Dark},		//its barrel,
	{Vec(2.40, 0, .20), Vec(2.62, 0, .20), .19, .19, BT_Metal},
	{Vec(.62, 0, .02), Vec(.76, 0, -.74), .19, .17, BT_Metal},		//its magazine,
	{Vec(.02, 0, .02), Vec(-.12, 0, -.40), .15, .15, BT_Dark},		//and its grip.
};


#define PARTS(as)	as, (int32)(sizeof(as) / sizeof(SGunPart))


static const SGunHold	gasGunHolds[] =
{
	{"Pistol",			PARTS(gasPistol),		Vec(1.95, .06, -.06),	Vec(1.86, -.10, -.18),	0},
	{"Shotgun",			PARTS(gasShotgun),		Vec(.42, .72, -1.34),	Vec(1.58, .60, -1.26),	0},
	{"Automatic",		PARTS(gasAutomatic),	Vec(.42, .72, -1.30),	Vec(1.62, .60, -1.20),	0},
	{"AutomaticLow",	PARTS(gasAutomatic),	Vec(.30, .62, -1.42),	Vec(1.24, .10, -1.72),	28},
};


//By EBodyTag: none, skin, hair, cloth, trim, dark, metal and light.  The cloth's what's not metal, as a stock.
static const SPaint		gasGunColours[BT_Max] = {{}, {}, {}, {104, 74, 56}, {}, {62, 70, 84}, {118, 132, 148}};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SGunHold* FindGunHold(const char* szName)
{
	for (const SGunHold& s : gasGunHolds)
	{
		if (strcmp(s.szName, szName) == 0)
		{
			return &s;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Between them.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetShoulders(const SFigureArms* psArms)
{
	return Scale(Sum(psArms->asSides[0].sShoulder, psArms->asSides[1].sShoulder), .5);
}


//////////////////////////////////////////////////////////////////////////
//
// How big somebody is beside the man, by their arms.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetReach(const SFigureArms* psArms)
{
	const SFigureBuild*	psMan;
	const SArmJoints*	psArm;

	psMan = &gasFigureBuilds[FB_Man];
	psArm = &psArms->asSides[0];
	return (Length(Less(psArm->sElbow, psArm->sShoulder)) + Length(Less(psArm->sHand, psArm->sElbow))) / (psMan->fUpper + psMan->fFore);
}


//////////////////////////////////////////////////////////////////////////
//
// Their elbows are down, and out to their sides.
//
//////////////////////////////////////////////////////////////////////////
void HoldGun(SFigureArms* psArms, const SFigureBuild* psBuild, const SGunHold* psHold)
{
	SArmJoints*		psArm;
	SFloat64Vec3	sFrom;
	SFloat64Vec3	sTo;
	float64			fReach;
	float64			fMost;
	int32			iSide;

	fReach = GetReach(psArms);
	fMost = psBuild->fUpper + psBuild->fFore - .02;
	sFrom = GetShoulders(psArms);
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psArm = &psArms->asSides[iSide];
		psArm->sHand = Sum(sFrom, Scale((gauiSideBones[iSide] == RIGHT_BONE) ? psHold->sGrip : psHold->sFore, fReach));
		sTo = Less(psArm->sHand, psArm->sShoulder);
		if (Length(sTo) > fMost)
		{
			psArm->sHand = Sum(psArm->sShoulder, Scale(sTo, fMost / Length(sTo)));
		}
		psArm->sElbow = BendBones(psArm->sShoulder, psArm->sHand, psBuild->fUpper, psBuild->fFore, Vec(-.4, .5 * gaiSides[iSide], -1));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's in their right hand, whoever they are, and as big.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 GetOnGun(const SFigureArms* psArms, const SGunHold* psHold, const SFloat64Vec3& sFromGrip)
{
	SFloat64Vec3	sHand;
	float64			a;

	a = PyRadians(psHold->fDown);
	sHand = psArms->asSides[(gauiSideBones[0] == RIGHT_BONE) ? 0 : 1].sHand;
	return Sum(sHand, Vec(sFromGrip.x * cos(a) + sFromGrip.z * sin(a), sFromGrip.y, sFromGrip.z * cos(a) - sFromGrip.x * sin(a)));
}


//////////////////////////////////////////////////////////////////////////
//
// With a line round it, as whoever holds it has.
//
//////////////////////////////////////////////////////////////////////////
void DrawGun(CSheet* pcSheet, const SInt32Vec2& sCorner, const SFigureArms* psArms, const SGunHold* psHold, float64 fTurn)
{
	static const SPoint	asBeside[GUN_BESIDE] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
	CFigurePicture		cPicture;
	CFigure				cFigure;
	SFigureView			sView;
	SFigurePixel*		psPixel;
	SFloat64Vec3		sMiddle;
	SPaint				sColour;
	SPaint				sFront;
	int32				x;
	int32				y;
	int32				i;
	size				ui;

	cFigure.Init();
	for (i = 0; i < psHold->iParts; i++)
	{
		const SGunPart&	sPart = psHold->asParts[i];

		cFigure.Limb(GetOnGun(psArms, psHold, sPart.sFrom), GetOnGun(psArms, psHold, sPart.sTo), sPart.fFrom, sPart.fTo, sPart.uiTag);
	}
	sMiddle = TurnRound(GetOnGun(psArms, psHold, Vec(GUN_MIDDLE, 0, 0)), fTurn);
	sFront = (sMiddle.x + sMiddle.y > 0) ? Rgb(255, 255, 255) : Rgb(0, 0, 0);
	sView = {false, FIGURE_WIDE, FIGURE_HIGH, FIGURE_FEET_X, FIGURE_FEET_Y, Vec(0, 0, 0), fTurn};
	DrawFigure(&cPicture, &cFigure, &sView);
	cPicture.Shade();
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		cPicture.GetSeen(ui, &x, &y);
		for (const SPoint& s : asBeside)
		{
			if (cPicture.Get(x + s.x, y + s.y) == NULL)
			{
				pcSheet->SetPaint(sCorner.x + x + s.x, sCorner.y + y + s.y, gsGunLine);
				pcSheet->SetPaint(sCorner.x + x + s.x, sCorner.y + FIGURE_HIGH + y + s.y, sFront);
			}
		}
	}
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		psPixel = cPicture.GetSeen(ui, &x, &y);
		sColour = gasGunColours[psPixel->uiTag];
		pcSheet->SetPaint(sCorner.x + x, sCorner.y + y, Truncate(PyLesser(255, sColour.r * psPixel->fShade), PyLesser(255, sColour.g * psPixel->fShade), PyLesser(255, sColour.b * psPixel->fShade)));
		pcSheet->SetPaint(sCorner.x + x, sCorner.y + FIGURE_HIGH + y, sFront);
	}
	cPicture.Kill();
	cFigure.Kill();
}

