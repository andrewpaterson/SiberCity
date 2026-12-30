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
#include <string.h>
#include "FigurePicture.h"
#include "PeopleSheets.h"
#include "PixelWork.h"
#include "PythonMath.h"
#include "TurnedCutout.h"
#include "PeopleGuns.h"


#define GUN_MIDDLE		.6		//How far along a gun from its grip is where it's judged to be in front of somebody or behind them.
#define GUN_BESIDE		4
#define FLASH_FAR		18		//Pixels from a muzzle that none of its flash is further than.
#define FLASH_WIDE		96		//Of each on their sheet, both ways, with the hand that has its gun in the middle: FLASH_WIDTH and the others in PersonThings.h.
#define FLASH_MIDDLE	48
#define FLASH_OVER		255		//How blue it is where it says how near it is, if it's in front of whoever has it.
#define WEAPON_WIDE		48		//Of each on their sheet, with the hand that has it in the middle: WEAPON_WIDTH and the others in PersonThings.h.
#define WEAPON_HIGH		48
#define WEAPON_LEFT		24
#define WEAPON_UP		24
#define WEAPON_LINE		255		//How blue what's only its line is, where it says how near that is.


static const SPaint		gsGunLine = {13, 15, 22};
static const SPoint		gasBesideGun[GUN_BESIDE] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};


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

//The police's.
static const SGunPart	gasTaser[] =
{
	{Vec(-.10, 0, .24), Vec(.62, 0, .24), .24, .24, BT_Trim},		//A fat yellow body,
	{Vec(.70, 0, .24), Vec(.92, 0, .24), .20, .20, BT_Dark},		//what its darts are in,
	{Vec(.02, 0, .04), Vec(-.12, 0, -.38), .17, .18, BT_Dark},		//and its grip.
};
static const SGunPart	gasRubberGun[] =
{
	{Vec(-.90, 0, -.14), Vec(-.12, 0, .12), .22, .19, BT_Dark},		//Its stock,
	{Vec(-.12, 0, .18), Vec(.55, 0, .20), .23, .23, BT_Metal},		//its breech,
	{Vec(.62, 0, .20), Vec(1.75, 0, .20), .28, .28, BT_Trim},		//a wide barrel, for what's as thick as a wrist,
	{Vec(1.75, 0, .20), Vec(1.88, 0, .20), .30, .30, BT_Dark},
	{Vec(.02, 0, .02), Vec(-.12, 0, -.38), .15, .15, BT_Dark},		//and its grip.
};
//These point up from the hand.
static const SGunPart	gasKnife[] =
{
	{Vec(-.24, 0, 0), Vec(.18, 0, 0), .15, .14, BT_Cloth},			//Its handle,
	{Vec(.24, 0, -.14), Vec(.24, 0, .14), .09, .09, BT_Dark},		//its guard,
	{Vec(.32, 0, .02), Vec(1.24, 0, .04), .16, .07, BT_Light},		//and its blade.
};
static const SGunPart	gasPipe[] =
{
	{Vec(-.34, 0, 0), Vec(1.65, 0, 0), .16, .16, BT_Metal},
	{Vec(1.52, 0, 0), Vec(1.74, 0, 0), .25, .25, BT_Dark},			//The joint at its end.
};


//One of a flash's tongues, from its muzzle as a gun's parts are from its grip, in pixels as wide as that where it begins.
struct SFlashTongue
{
	SFloat64Vec3	sTo;
	float64			fWide;
};


//What's within that much of each tongue is that colour, from the outermost in.
struct SFlashColour
{
	float64		fOf;
	SPaint		sPaint;
};


//Where a gun's muzzle is from its grip, and how big its flash is.  None if that's 0.
struct SMuzzle
{
	SFloat64Vec3	sAt;
	float64			fFlash;
};


static const SFlashTongue	gasFlashTongues[] = {{Vec(1.9, 0, 0), 2.6}, {Vec(.75, .62, 0), 1.5}, {Vec(.75, -.62, 0), 1.5}, {Vec(.75, 0, .62), 1.5}, {Vec(.75, 0, -.62), 1.5}};
static const SFlashColour	gasFlashColours[] = {{1, {226, 138, 28}}, {.74, {255, 206, 66}}, {.46, {255, 250, 222}}};

//In the order of gasGunHolds.
static const SMuzzle		gasMuzzles[] =
{
	{Vec(1.16, 0, .26), .85},	{Vec(2.16, 0, .24), 1.2},	{Vec(2.68, 0, .20), 1},		{Vec(2.68, 0, .20), 1},
	{Vec(0, 0, 0), 0},			{Vec(1.94, 0, .20), .7},	{Vec(0, 0, 0), 0},			{Vec(0, 0, 0), 0},
};


#define FLASH_TONGUES	((int32)(sizeof(gasFlashTongues) / sizeof(SFlashTongue)))
#define FLASH_COLOURS	((int32)(sizeof(gasFlashColours) / sizeof(SFlashColour)))

#define PARTS(as)	as, (int32)(sizeof(as) / sizeof(SGunPart))


//In the order of EPersonThing in PersonThings.h, from TH_Pistol.
static const SGunHold	gasGunHolds[] =
{
	{"Pistol",			PARTS(gasPistol),		Vec(1.95, .06, -.06),	Vec(1.86, -.10, -.18),	0},
	{"Shotgun",			PARTS(gasShotgun),		Vec(.42, .72, -1.34),	Vec(1.58, .60, -1.26),	0},
	{"Automatic",		PARTS(gasAutomatic),	Vec(.42, .72, -1.30),	Vec(1.62, .60, -1.20),	0},
	{"AutomaticLow",	PARTS(gasAutomatic),	Vec(.30, .62, -1.42),	Vec(1.24, .10, -1.72),	28},
	{"Taser",			PARTS(gasTaser),		Vec(1.95, .06, -.06),	Vec(1.86, -.10, -.18),	0},
	{"RubberGun",		PARTS(gasRubberGun),	Vec(.42, .72, -1.34),	Vec(1.50, .60, -1.24),	0},
	{"Knife",			PARTS(gasKnife),		Vec(.62, 1.12, 1.62),	Vec(.95, -.55, -.95),	-58},
	{"Pipe",			PARTS(gasPipe),			Vec(.62, 1.12, 1.62),	Vec(.95, -.55, -.95),	-122},
};


#define NUM_WEAPONS	((int32)(sizeof(gasGunHolds) / sizeof(SGunHold)))


//By EBodyTag: none, skin, hair, cloth, trim, dark, metal and light.  The cloth's what's not metal, as a stock, and the trim's what the police mark theirs with.
static const SPaint		gasGunColours[BT_Max] = {{}, {}, {}, {104, 74, 56}, {206, 168, 52}, {62, 70, 84}, {118, 132, 148}, {206, 216, 224}};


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
//
//////////////////////////////////////////////////////////////////////////
const SGunHold* GetGunHold(EArmPose ePose)
{
	static const char*	aszHolds[AP_Raising - AP_Aiming + 1] = {"Pistol", "Shotgun", "AutomaticLow", "Knife"};

	return FindGunHold(aszHolds[ePose - AP_Aiming]);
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
//
//////////////////////////////////////////////////////////////////////////
static void MakeGun(CFigure* pcFigure, const SFigureArms* psArms, const SGunHold* psHold)
{
	int32	i;

	pcFigure->Init();
	for (i = 0; i < psHold->iParts; i++)
	{
		const SGunPart&	sPart = psHold->asParts[i];

		pcFigure->Limb(GetOnGun(psArms, psHold, sPart.sFrom), GetOnGun(psArms, psHold, sPart.sTo), sPart.fFrom, sPart.fTo, sPart.uiTag);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetGunPaint(const SFigurePixel* psPixel)
{
	SPaint	sColour;

	sColour = gasGunColours[psPixel->uiTag];
	return Truncate(PyLesser(255, sColour.r * psPixel->fShade), PyLesser(255, sColour.g * psPixel->fShade), PyLesser(255, sColour.b * psPixel->fShade));
}


//////////////////////////////////////////////////////////////////////////
//
// With a line round it, as whoever holds it has.
//
//////////////////////////////////////////////////////////////////////////
void DrawGun(CSheet* pcSheet, const SInt32Vec2& sCorner, const SFigureArms* psArms, const SGunHold* psHold, float64 fTurn)
{
	CFigurePicture		cPicture;
	CFigure				cFigure;
	SFigureView			sView;
	SFigurePixel*		psPixel;
	SFloat64Vec3		sMiddle;
	SPaint				sFront;
	int32				x;
	int32				y;
	size				ui;

	MakeGun(&cFigure, psArms, psHold);
	sMiddle = TurnRound(GetOnGun(psArms, psHold, Vec(GUN_MIDDLE, 0, 0)), fTurn);
	sFront = (sMiddle.x + sMiddle.y > 0) ? Rgb(255, 255, 255) : Rgb(0, 0, 0);
	sView = {false, FIGURE_WIDE, FIGURE_HIGH, FIGURE_FEET_X, FIGURE_FEET_Y, Vec(0, 0, 0), fTurn};
	DrawFigure(&cPicture, &cFigure, &sView);
	cPicture.Shade();
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		cPicture.GetSeen(ui, &x, &y);
		for (const SPoint& s : gasBesideGun)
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
		pcSheet->SetPaint(sCorner.x + x, sCorner.y + y, GetGunPaint(psPixel));
		pcSheet->SetPaint(sCorner.x + x, sCorner.y + FIGURE_HIGH + y, sFront);
	}
	cPicture.Kill();
	cFigure.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its colours in the sheet's left half, and in its right half how near each pixel is, as a thing's that's carried is.  Its line's there to
// be drawn on whoever's behind it.
//
//////////////////////////////////////////////////////////////////////////
static void DrawWeapon(CSheet* pcSheet, int32 iWeapon, int32 iFace)
{
	const STurnedWay*	psWay;
	CFigurePicture		cPicture;
	CFigure				cFigure;
	SFigureArms			sArms;
	SFigureView			sView;
	SFigurePixel*		psPixel;
	int32				iNear;
	int32				xSheet;
	int32				xNear;
	int32				ySheet;
	int32				x;
	int32				y;
	size				ui;

	memset(&sArms, 0, sizeof(sArms));
	psWay = &gasTurnedWays[(iFace < FIGURE_SIDES) ? iFace : gauiTurnedCells[iFace - FIGURE_SIDES]];
	MakeGun(&cFigure, &sArms, &gasGunHolds[iWeapon]);
	sView = {psWay->bBack, WEAPON_WIDE, WEAPON_HIGH, WEAPON_LEFT, WEAPON_UP, Vec(0, 0, 0), psWay->fTurn};
	DrawFigure(&cPicture, &cFigure, &sView);
	cPicture.Shade();
	xSheet = iWeapon * WEAPON_WIDE;
	xNear = xSheet + NUM_WEAPONS * WEAPON_WIDE;
	ySheet = iFace * WEAPON_HIGH;
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		psPixel = cPicture.GetSeen(ui, &x, &y);
		if ((x == 0) || (y == 0) || (x == WEAPON_WIDE - 1) || (y == WEAPON_HIGH - 1))
		{
			printf("%s goes to the edge\n", gasGunHolds[iWeapon].szName);
			continue;
		}
		iNear = Greater(1, Lesser(WEAPON_LINE - 1, (int32)(PERSON_NEAR_AT_JOINT + GetSouthEast(psPixel, y, WEAPON_UP) * PERSON_NEAR + .5)));
		pcSheet->SetPaint(xSheet + x, ySheet + y, GetGunPaint(psPixel));
		pcSheet->SetPaint(xNear + x, ySheet + y, Rgb(iNear, iNear, iNear));
		for (const SPoint& s : gasBesideGun)
		{
			if (cPicture.Get(x + s.x, y + s.y) == NULL)
			{
				pcSheet->SetPaint(xSheet + x + s.x, ySheet + y + s.y, gsGunLine);
				pcSheet->SetPaint(xNear + x + s.x, ySheet + y + s.y, Rgb(iNear, iNear, WEAPON_LINE));
			}
		}
	}
	cPicture.Kill();
	cFigure.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a point of a gun that's in a hand is from that, in pixels, and how near.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetFromHand(const SGunHold* psHold, const STurnedWay* psWay, const SFloat64Vec3& sFromGrip)
{
	SFigureArms	sArms;

	memset(&sArms, 0, sizeof(sArms));
	return GetOnScreen(TurnRound(GetOnGun(&sArms, psHold, sFromGrip), psWay->fTurn), psWay->bBack);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of gasFlashColours a point's in, from the muzzle, or -1 for none.
//
//////////////////////////////////////////////////////////////////////////
static int32 FindFlashColour(const SFloat64Vec3* asTongues, float64 fFlash, float64 x, float64 y)
{
	float64	fAlong;
	float64	fLong;
	float64	fOf;
	int32	iFound;
	int32	iColour;
	int32	i;

	iFound = -1;
	for (iColour = 0; iColour < FLASH_COLOURS; iColour++)
	{
		fOf = gasFlashColours[iColour].fOf;
		for (i = 0; i < FLASH_TONGUES; i++)
		{
			fLong = asTongues[i].x * asTongues[i].x + asTongues[i].y * asTongues[i].y;
			fAlong = (fLong > .01) ? (x * asTongues[i].x + y * asTongues[i].y) / fLong : 0;
			fAlong = (fAlong < 0) ? 0 : ((fAlong > fOf) ? fOf : fAlong);
			if (hypot(x - asTongues[i].x * fAlong, y - asTongues[i].y * fAlong) <= gasFlashTongues[i].fWide * fFlash * (fOf - fAlong) + .35)
			{
				iFound = iColour;
			}
		}
	}
	return iFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Its colours in the sheet's left half, with the hand that has it in the middle, and in its right half how near its muzzle is, and whether that's in
// front of whoever has it.
//
//////////////////////////////////////////////////////////////////////////
static void DrawFlash(CSheet* pcSheet, int32 iWeapon, int32 iFace)
{
	const STurnedWay*	psWay;
	const SGunHold*		psHold;
	const SMuzzle*		psMuzzle;
	SFloat64Vec3		asTongues[FLASH_TONGUES];
	SFloat64Vec3		sMuzzle;
	int32				iColour;
	int32				iNear;
	int32				xAt;
	int32				yAt;
	int32				x;
	int32				y;
	int32				i;

	psMuzzle = &gasMuzzles[iWeapon];
	if (psMuzzle->fFlash == 0)
	{
		return;
	}
	psWay = &gasTurnedWays[(iFace < FIGURE_SIDES) ? iFace : gauiTurnedCells[iFace - FIGURE_SIDES]];
	psHold = &gasGunHolds[iWeapon];
	sMuzzle = GetFromHand(psHold, psWay, psMuzzle->sAt);
	for (i = 0; i < FLASH_TONGUES; i++)
	{
		asTongues[i] = Less(GetFromHand(psHold, psWay, Sum(psMuzzle->sAt, Scale(gasFlashTongues[i].sTo, psMuzzle->fFlash))), sMuzzle);
	}
	iNear = Greater(1, Lesser(FLASH_OVER - 1, (int32)(PERSON_NEAR_AT_JOINT + GetSouthEastOf(sMuzzle.z, sMuzzle.y) * PERSON_NEAR + .5)));
	for (y = -FLASH_FAR; y <= FLASH_FAR; y++)
	{
		for (x = -FLASH_FAR; x <= FLASH_FAR; x++)
		{
			xAt = (int32)floor(sMuzzle.x) + x;
			yAt = (int32)floor(sMuzzle.y) + y;
			iColour = FindFlashColour(asTongues, psMuzzle->fFlash, xAt + .5 - sMuzzle.x, yAt + .5 - sMuzzle.y);
			if (iColour < 0)
			{
				continue;
			}
			xAt += FLASH_MIDDLE;
			yAt += FLASH_MIDDLE;
			if ((xAt < 0) || (yAt < 0) || (xAt >= FLASH_WIDE) || (yAt >= FLASH_WIDE))
			{
				printf("%s's flash goes past the edge\n", psHold->szName);
				continue;
			}
			xAt += iWeapon * FLASH_WIDE;
			yAt += iFace * FLASH_WIDE;
			pcSheet->SetPaint(xAt, yAt, gasFlashColours[iColour].sPaint);
			pcSheet->SetPaint(xAt + NUM_WEAPONS * FLASH_WIDE, yAt, Rgb(iNear, iNear, (asTongues[0].z > 0) ? FLASH_OVER : iNear));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool MakePeopleWeapons(int iArguments, char** aszArguments)
{
	CSheet	cWeapons;
	CSheet	cFlashes;
	int32	iWeapon;
	int32	iFace;
	bool	bResult;

	cWeapons.Init(WEAPON_WIDE * NUM_WEAPONS * 2, WEAPON_HIGH * (FIGURE_SIDES + TURNED_FACES));
	cWeapons.Fill(COLOUR_CLEAR);
	cFlashes.Init(FLASH_WIDE * NUM_WEAPONS * 2, FLASH_WIDE * (FIGURE_SIDES + TURNED_FACES));
	cFlashes.Fill(COLOUR_CLEAR);
	for (iWeapon = 0; iWeapon < NUM_WEAPONS; iWeapon++)
	{
		for (iFace = 0; iFace < FIGURE_SIDES + TURNED_FACES; iFace++)
		{
			DrawWeapon(&cWeapons, iWeapon, iFace);
			DrawFlash(&cFlashes, iWeapon, iFace);
		}
	}
	bResult = cWeapons.SaveChanged(PICTURES_FOLDER "People/Weapons.png") && cFlashes.SaveChanged(PICTURES_FOLDER "People/Flashes.png");
	cFlashes.Kill();
	cWeapons.Kill();
	return bResult;
}

