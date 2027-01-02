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
#include "SiberCityLib/NeonDesigns.h"
#include "PythonMath.h"
#include "LawStar.h"
#include "ModelPaints.h"
#include "NeonModels.h"


#define CAR_SIGN_WIDE	14
#define CAR_SIGN_HIGH	7
#define LAW_SIGN_UP		3.2		//The middle of the law's sign.
#define LAW_SIGN_ROUND	3.1
#define LAW_SIGN_STAR	2.2


const SPaint	gsBoard = {17, 24, 30, false};
const SPaint	gsFrame = {54, 68, 72, false};
const SPaint	gsDull = {34, 44, 50, false};
const SPaint	gsWhite = {255, 255, 255, false};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetNeonPaint(uint32 uiColour)
{
	return Rgb((int32)(uiColour >> 16), (int32)((uiColour >> 8) & 0xff), (int32)(uiColour & 0xff));
}


//////////////////////////////////////////////////////////////////////////
//
// The colour of a place on a sign: a tube is nearly white along its middle, and its board is lit beside it.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetTubes(float64 u, float64 v, const STubes& sFirst, const STubes& sSecond, const SPaint& sColour, const SPaint& sOther, const SPaint& sBack)
{
	SPaint	sNearest;
	float64	fFirst;
	float64	fSecond;
	float64	f;

	fFirst = sFirst.GetDistance(u, v);
	fSecond = sSecond.GetDistance(u, v);
	f = (fFirst <= fSecond) ? fFirst : fSecond;
	sNearest = (fFirst <= fSecond) ? sColour : sOther;
	if (f < .11)
	{
		return Blend(sNearest, gsWhite, .62);
	}
	if (f < .27)
	{
		return sNearest;
	}
	if (sBack.bOpen)
	{
		return Open();
	}
	return Blend(sBack, sNearest, (f < .55) ? .34 : ((f < 1) ? .16 : .05));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddFlatSign(CSolids* pcParts, const SNeonDesign* psDesign, const STubes& sFirst, const STubes& sSecond, const SPaint& sColour, const SPaint& sOther, bool bLit)
{
	float64	x;

	x = (8 - psDesign->iWide) / 2.0;
	pcParts->Box(x, 0, 0, x + psDesign->iWide, .8, psDesign->iHigh, [=](const SPoint& p, const SPoint& n)
	{
		return (n.y > .5) ? GetTubes(p.x - x, p.z, sFirst, sSecond, sColour, sOther, gsBoard) : gsFrame;
	}, FK_NeonSign)->Keep(bLit);
}


//////////////////////////////////////////////////////////////////////////
//
// Out from the wall on two brackets.
//
//////////////////////////////////////////////////////////////////////////
static void AddBladeSign(CSolids* pcParts, const SNeonDesign* psDesign, const STubes& sFirst, const STubes& sSecond, const SPaint& sColour, const SPaint& sOther, bool bLit)
{
	int32	iWide;
	int32	z;
	int32	i;

	iWide = psDesign->iWide;
	pcParts->Box(3.55, .9, 0, 4.45, .9 + iWide, psDesign->iHigh, [=](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.x) > .5)
		{
			return GetTubes((n.x > 0) ? .9 + iWide - p.y : p.y - .9, p.z, sFirst, sSecond, sColour, sOther, gsBoard);
		}
		return (n.z > .5) ? gsFrame : Blend(gsDull, sColour, .25);
	}, FK_NeonSign)->Keep(bLit);
	for (i = 0; i < 2; i++)
	{
		z = (int32)(psDesign->iHigh * ((i == 0) ? .15 : .8));
		pcParts->Box(3.5, 0, z, 4.5, 1, z + 1, gsFrame, FK_SteelGirder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSign(CSolids* pcParts, const SNeonDesign* psDesign, const SPaint& sColour, const SPaint& sOther, bool bLit)
{
	STubes	sFirst;
	STubes	sSecond;

	sFirst.Init();
	sSecond.Init();
	psDesign->Make(&sFirst, &sSecond);
	if (psDesign->bBlade)
	{
		AddBladeSign(pcParts, psDesign, sFirst, sSecond, sColour, sOther, bLit);
	}
	else
	{
		AddFlatSign(pcParts, psDesign, sFirst, sSecond, sColour, sOther, bLit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddNeonSign(CSolids* pcParts, const char* szDesign, const SPaint& sColour, const SPaint& sOther, bool bLit)
{
	int32	i;

	for (i = 0; i < NE_Designs; i++)
	{
		if (strcmp(gasNeonDesigns[i].szName, szDesign) == 0)
		{
			AddSign(pcParts, &gasNeonDesigns[i], sColour, sOther, bLit);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tube along a wall.
//
//////////////////////////////////////////////////////////////////////////
static void AddTubeAlong(CSolids* pcParts, const SPaint& sColour)
{
	pcParts->Box(0, 0, 0, 8, .5, .9, [=](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) || (p.z < .25))
		{
			return gsDull;
		}
		return ((.45 < p.z) && (p.z < .68)) ? Blend(sColour, gsWhite, .55) : sColour;
	}, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddDoorway(CSolids* pcParts, const SPaint& sColour)
{
	STubes	sFirst;
	STubes	sSecond;

	sFirst.Init();
	sSecond.Init();
	sFirst.AddLine(.5, 0, .5, 10.6, 6.5, 10.6, 6.5, 0);
	pcParts->Picture(SPoint(.5, .25, 0), SPoint(7.5, .25, 0), SPoint(.5, .25, 11.4), [=](float64 u, float64 v) { return GetTubes(u, v, sFirst, sSecond, sColour, sColour, Open()); })->Keep();
	pcParts->Room(0, 0, 0, 1, 1, 12, FK_NeonTube);
	pcParts->Room(7, 0, 0, 8, 1, 12, FK_NeonTube);
	pcParts->Room(1, 0, 10, 7, 1, 12, FK_NeonTube);
}


//////////////////////////////////////////////////////////////////////////
//
// Up the corner of a building, a storey of it: a thin tube in clips, on a dark board.
//
//////////////////////////////////////////////////////////////////////////
static void AddUpright(CSolids* pcParts, const SPaint& sColour)
{
	pcParts->Box(6.9, 0, 0, 8, .2, 16, gsBoard, FK_NeonTube)->Keep();
	pcParts->Box(7.2, .2, 0, 7.75, .7, 16, [=](const SPoint& p, const SPoint& n)
	{
		if (PyMod(p.z, 8) < .6)
		{
			return gsFrame;
		}
		return ((n.y > .5) && (7.35 < p.x) && (p.x < 7.6)) ? Blend(sColour, gsWhite, .5) : sColour;
	}, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CModel* AddNeonModel(CModels* pcModels, const char* szDesign, const char* szColour)
{
	CModel*	pcModel;
	CChars	szName;

	szName.Init("neon ");
	szName.Append(szDesign);
	szName.Append(" ");
	szName.Append(szColour);
	pcModel = pcModels->Add(szName.Text(), 1, 1, 2);
	szName.Kill();
	return pcModel;
}


//////////////////////////////////////////////////////////////////////////
//
// Each design in every colour, one prop after another, so that a design's number and then a colour's says which.
//
//////////////////////////////////////////////////////////////////////////
void AddNeonModels(CModels* pcModels)
{
	const SNeonColour*	psColour;
	int32				iDesign;
	int32				i;

	for (iDesign = 0; iDesign < NE_Designs; iDesign++)
	{
		for (i = 0; i < NEON_COLOURS; i++)
		{
			psColour = &gasNeonColours[i];
			AddSign(AddNeonModel(pcModels, gasNeonDesigns[iDesign].szName, psColour->szName), &gasNeonDesigns[iDesign], GetNeonPaint(psColour->uiColour), GetNeonPaint(psColour->uiOther), true);
		}
	}
	for (i = 0; i < NEON_COLOURS; i++)
	{
		AddTubeAlong(AddNeonModel(pcModels, "tube", gasNeonColours[i].szName), GetNeonPaint(gasNeonColours[i].uiColour));
	}
	for (i = 0; i < NEON_COLOURS; i++)
	{
		AddDoorway(AddNeonModel(pcModels, "doorway", gasNeonColours[i].szName), GetNeonPaint(gasNeonColours[i].uiColour));
	}
	for (i = 0; i < NEON_COLOURS; i++)
	{
		AddUpright(AddNeonModel(pcModels, "upright", gasNeonColours[i].szName), GetNeonPaint(gasNeonColours[i].uiColour));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A car from its side: its body, and its wheels and window.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCarTubes(STubes* psFirst, STubes* psSecond, STubes* psOut)
{
	psFirst->Init();
	psSecond->Init();
	psOut->Init();
	psFirst->AddLine(2.1, 1.7, 1, 1.7, 1, 3.4, 3.1, 3.8, 4.6, 5.9, 8.2, 5.9, 10, 3.8, 12.7, 3.3, 13, 1.7, 11.8, 1.7);
	psFirst->AddLine(5.1, 1.7, 8.8, 1.7);
	psSecond->AddArc(3.6, 1.7, 1, 1, 0, 360);
	psSecond->AddArc(10.3, 1.7, 1, 1, 0, 360);
	psSecond->AddLine(4.5, 3.9, 5.2, 5.1, 7.8, 5.1, 8.8, 3.9, 4.5, 3.9);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, with one wheel out, and some of its roof and its boot.
//
//////////////////////////////////////////////////////////////////////////
static void MakeOldCarTubes(STubes* psFirst, STubes* psSecond, STubes* psOut)
{
	psFirst->Init();
	psSecond->Init();
	psOut->Init();
	psFirst->AddLine(8.2, 5.9, 10, 3.8, 12.7, 3.3, 13, 1.7, 11.8, 1.7);
	psFirst->AddLine(5.1, 1.7, 8.8, 1.7);
	psFirst->AddLine(1, 3.4, 3.1, 3.8, 4.6, 5.9);
	psOut->AddLine(2.1, 1.7, 1, 1.7, 1, 3.4);
	psOut->AddLine(4.6, 5.9, 8.2, 5.9);
	psOut->AddArc(3.6, 1.7, 1, 1, 0, 360);
	psSecond->AddArc(10.3, 1.7, 1, 1, 0, 360);
}


//////////////////////////////////////////////////////////////////////////
//
// Tubes that are out are dull glass.
//
//////////////////////////////////////////////////////////////////////////
static void AddCarSign(CModel* pcModel, const SPaint& sColour, const SPaint& sOther, void (*Make)(STubes*, STubes*, STubes*))
{
	STubes	sFirst;
	STubes	sSecond;
	STubes	sOut;

	Make(&sFirst, &sSecond, &sOut);
	pcModel->Box(1, 0, 0, 1 + CAR_SIGN_WIDE, .8, CAR_SIGN_HIGH, [=](const SPoint& p, const SPoint& n)
	{
		float64	fOut;

		if (n.y < .5)
		{
			return gsFrame;
		}
		fOut = sOut.GetDistance(p.x - 1, p.z);
		if ((fOut < .27) && (fOut < sFirst.GetDistance(p.x - 1, p.z)) && (fOut < sSecond.GetDistance(p.x - 1, p.z)))
		{
			return (fOut < .11) ? Times(gsFrame, 1.5) : gsFrame;
		}
		return GetTubes(p.x - 1, p.z, sFirst, sSecond, sColour, sOther, gsBoard);
	}, FK_NeonSign)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddCarSigns(CModels* pcModels)
{
	AddCarSign(pcModels->Add("neon car", 2, 1), GetNeonPaint(gasNeonColours[1].uiColour), GetNeonPaint(gasNeonColours[1].uiOther), MakeCarTubes);
	AddCarSign(pcModels->Add("neon old car", 2, 1), GetNeonPaint(gasNeonColours[5].uiColour), GetNeonPaint(gasNeonColours[4].uiColour), MakeOldCarTubes);
}


//////////////////////////////////////////////////////////////////////////
//
// A supermarket's: a trolley from its side, and its wheels.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTrolleyTubes(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(.7, 6.1, 1.7, 6.1, 2.6, 2.5, 5.7, 2.5, 6.3, 5.1, 2, 5.1);
	psFirst->AddLine(3.5, 5.1, 3.7, 2.5);
	psFirst->AddLine(4.9, 5.1, 4.8, 2.5);
	psSecond->AddArc(3, 1.1, .5, .5, 0, 360);
	psSecond->AddArc(5.3, 1.1, .5, .5, 0, 360);
}


//////////////////////////////////////////////////////////////////////////
//
// A toy shop's: a tin robot, and its eyes and arms.
//
//////////////////////////////////////////////////////////////////////////
static void MakeRobotTubes(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(2.2, 4.9, 4.8, 4.9, 4.8, 6.5, 2.2, 6.5, 2.2, 4.9);
	psFirst->AddLine(2, 1.9, 5, 1.9, 5, 4.1, 2, 4.1, 2, 1.9);
	psFirst->AddLine(2.7, 1.9, 2.7, .5);
	psFirst->AddLine(4.3, 1.9, 4.3, .5);
	psSecond->AddArc(3, 5.7, .15, .15, 0, 360);
	psSecond->AddArc(4, 5.7, .15, .15, 0, 360);
	psSecond->AddLine(1.2, 4, .9, 2.3);
	psSecond->AddLine(5.8, 4, 6.1, 2.3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddShopNeon(CModels* pcModels)
{
	const SNeonDesign	sTrolley = {"trolley", false, 7, 7, MakeTrolleyTubes};
	const SNeonDesign	sRobot = {"robot", false, 7, 7, MakeRobotTubes};

	AddSign(pcModels->Add("neon trolley", 1, 1, 2), &sTrolley, GetNeonPaint(gasNeonColours[1].uiColour), GetNeonPaint(gasNeonColours[1].uiOther), true);
	AddSign(pcModels->Add("neon robot", 1, 1, 2), &sRobot, GetNeonPaint(gasNeonColours[5].uiColour), GetNeonPaint(gasNeonColours[5].uiOther), true);
}


//////////////////////////////////////////////////////////////////////////
//
// The star of law enforcement on a dark steel disc, in a ring of blue light.
//
//////////////////////////////////////////////////////////////////////////
void AddLawSign(CModels* pcModels)
{
	CModel*			pcModel;
	const SPaint	sBlue = Rgb(66, 150, 236);

	pcModel = pcModels->Add("law star", 1, 1);
	pcModel->Cylinder(1, 4, LAW_SIGN_UP, LAW_SIGN_ROUND, 0, .8, [=](const SPoint& p, const SPoint& n)
	{
		float64	fOut;

		fOut = PyHypot(p.x - 4, p.z - LAW_SIGN_UP);
		if ((n.y < .5) || (fOut > LAW_SIGN_ROUND - .22))
		{
			return Rgb(46, 52, 60);
		}
		if (fOut > LAW_SIGN_ROUND - .58)
		{
			return (p.z > LAW_SIGN_UP) ? Blend(sBlue, gsWhite, .4) : sBlue;
		}
		return GetLawStarPaint(p.x - 4, p.z - LAW_SIGN_UP, LAW_SIGN_STAR, (fOut > LAW_SIGN_ROUND - .8) ? Rgb(30, 62, 104) : Rgb(26, 29, 36));
	}, FK_NeonSign)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// A tree: a round crown of three bows, on a trunk with a branch.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTreeTubes(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddArc(2.5, 7.2, 1.9, 1.9, 75, 290);
	psFirst->AddArc(4, 9.4, 2, 1.9, -5, 185);
	psFirst->AddArc(5.5, 7.2, 1.9, 1.9, -110, 105);
	psSecond->AddLine(3.5, 1, 3.7, 6.8);
	psSecond->AddLine(4.5, 1, 4.3, 7.4);
	psSecond->AddLine(4.4, 4.9, 5.7, 6.8);
}


//////////////////////////////////////////////////////////////////////////
//
// A fish over two waves.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFishTubes(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddArc(4.7, 8, 2.8, 1.9, 0, 360);
	psFirst->AddLine(2, 8, .5, 9.8, .5, 6.2, 2, 8);
	psSecond->AddArc(6.2, 8.4, .4, .4, 0, 360);
	psSecond->AddArc(4.3, 8, .9, 1.3, -60, 60);
	psSecond->AddArc(2, 3.6, 1.3, .9, 180, 360);
	psSecond->AddArc(4.6, 3.6, 1.3, .9, 180, 360);
}


//////////////////////////////////////////////////////////////////////////
//
// A crescent moon and two stars.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMoonTubes(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddArc(3.9, 7.6, 3.3, 3.5, 55, 305);
	psFirst->AddArc(5.2, 7.6, 2.2, 2.95, 74, 286);
	psSecond->AddLine(6, 6.6, 6, 9);
	psSecond->AddLine(4.9, 7.8, 7.1, 7.8);
	psSecond->AddLine(7, 4.1, 7, 5.3);
	psSecond->AddLine(6.4, 4.7, 7.6, 4.7);
}


//////////////////////////////////////////////////////////////////////////
//
// Over a path, with a flower at its top.
//
//////////////////////////////////////////////////////////////////////////
static void MakeArchTubes(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(.45, .4, .45, 10.6);
	psFirst->AddArc(4, 10.6, 3.55, 3.9, 0, 180);
	psFirst->AddLine(7.55, .4, 7.55, 10.6);
	psSecond->AddArc(4, 10.6, 2.9, 2.6, 15, 165);
	psSecond->AddArc(4, 11.3, .55, .8, 0, 360);
}


//////////////////////////////////////////////////////////////////////////
//
// From its front.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBusTubes(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddArc(3, 3, 2.7, 2.7, 0, 360, 28);
	psSecond->AddLine(1.5, 1.9, 1.5, 4.5, 4.5, 4.5, 4.5, 1.9, 1.5, 1.9);
	psSecond->AddLine(1.5, 3.2, 4.5, 3.2);
	psSecond->AddLine(2, 1.9, 2, 1.3);
	psSecond->AddLine(4, 1.9, 4, 1.3);
}


//////////////////////////////////////////////////////////////////////////
//
// From its front, on its rails.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTrainTubes(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(.3, .3, 5.7, .3, 5.7, 7.7, .3, 7.7, .3, .3);
	psSecond->AddLine(1.6, 2.5, 1.6, 5.4);
	psSecond->AddArc(3, 5.4, 1.4, 1.2, 0, 180);
	psSecond->AddLine(4.4, 5.4, 4.4, 2.5, 1.6, 2.5);
	psSecond->AddLine(1.6, 4.1, 4.4, 4.1);
	psSecond->AddLine(2.2, 2.5, 1.3, 1);
	psSecond->AddLine(3.8, 2.5, 4.7, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A P over an arrow down to where cars go in.
//
//////////////////////////////////////////////////////////////////////////
static void MakeParkingTubes(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(2, 5.2, 2, 9.4, 3, 9.4);
	psFirst->AddArc(3, 8.3, 1.3, 1.1, -90, 90);
	psFirst->AddLine(3, 7.2, 2, 7.2);
	psSecond->AddLine(3, 4.4, 3, .9);
	psSecond->AddLine(1.5, 2.4, 3, .8, 4.5, 2.4);
}


//////////////////////////////////////////////////////////////////////////
//
// Seen through from both sides, on a thin steel frame, with room for it where its tubes are.
//
//////////////////////////////////////////////////////////////////////////
static void AddParkSign(CModel* pcModel, const SNeonColour* psColour, void (*Make)(STubes*, STubes*))
{
	const SPaint	sColour = GetNeonPaint(psColour->uiColour);
	const SPaint	sOther = GetNeonPaint(psColour->uiOther);
	STubes			sFirst;
	STubes			sSecond;

	sFirst.Init();
	sSecond.Init();
	Make(&sFirst, &sSecond);
	pcModel->Box(1.6, 3.2, 0, 6.4, 4.8, .6, gsDull, FK_Concrete);
	AddPole(pcModel, 2.6, 3.9, .6, 8.6, .22, gsFrame, FK_Pole);
	AddPole(pcModel, 5.4, 3.9, .6, 8.6, .22, gsFrame, FK_Pole);
	pcModel->Picture(SPoint(0, 4.2, 0), SPoint(8, 4.2, 0), SPoint(0, 4.2, 12), [=](float64 u, float64 v) { return GetTubes(u, v, sFirst, sSecond, sColour, sOther, Open()); })->Keep();
	pcModel->Room(1, 4, 3, 7, 5, 11, FK_NeonTube);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AddParkArch(CModel* pcModel, const SNeonColour* psColour)
{
	const SPaint	sColour = GetNeonPaint(psColour->uiColour);
	const SPaint	sOther = GetNeonPaint(psColour->uiOther);
	STubes			sFirst;
	STubes			sSecond;

	sFirst.Init();
	sSecond.Init();
	MakeArchTubes(&sFirst, &sSecond);
	pcModel->Box(.1, 3.5, 0, .8, 4, 11, gsFrame, FK_Pole);
	pcModel->Box(7.2, 3.5, 0, 7.9, 4, 11, gsFrame, FK_Pole);
	pcModel->Picture(SPoint(0, 4.2, 0), SPoint(8, 4.2, 0), SPoint(0, 4.2, 15), [=](float64 u, float64 v) { return GetTubes(u, v, sFirst, sSecond, sColour, sOther, Open()); })->Keep();
	pcModel->Room(0, 4, 0, 1, 5, 11, FK_NeonTube);
	pcModel->Room(7, 4, 0, 8, 5, 11, FK_NeonTube);
	pcModel->Room(0, 4, 11, 8, 5, 15, FK_NeonTube);
}


//////////////////////////////////////////////////////////////////////////
//
// A board in the middle of its game cell with the same tubes on both of its faces.
//
//////////////////////////////////////////////////////////////////////////
static void AddBoardSign(CModel* pcModel, const SNeonColour* psColour, float64 z, float64 fWide, float64 fHigh, void (*Make)(STubes*, STubes*))
{
	const SPaint	sColour = GetNeonPaint(psColour->uiColour);
	const SPaint	sOther = GetNeonPaint(psColour->uiOther);
	STubes			sFirst;
	STubes			sSecond;
	float64			x;

	sFirst.Init();
	sSecond.Init();
	Make(&sFirst, &sSecond);
	x = (8 - fWide) / 2;
	pcModel->Box(x, 3.5, z, x + fWide, 4.5, z + fHigh, [=](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.y) < .5)
		{
			return gsFrame;
		}
		return GetTubes((n.y > 0) ? p.x - x : x + fWide - p.x, p.z - z, sFirst, sSecond, sColour, sOther, gsBoard);
	}, FK_NeonSign)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// On a pole by the kerb.
//
//////////////////////////////////////////////////////////////////////////
static void AddStopSign(CModels* pcModels, const char* szName, int32 iColour, float64 fHigh, void (*Make)(STubes*, STubes*))
{
	CModel*	pcModel;

	pcModel = pcModels->Add(szName);
	pcModel->Box(2.8, 3, 0, 5.2, 5, .7, gsDull, FK_Concrete);
	AddPole(pcModel, 4, 4, .7, 9, .45, gsFrame, FK_Pole);
	AddBoardSign(pcModel, &gasNeonColours[iColour], 9, 6, fHigh, Make);
}


//////////////////////////////////////////////////////////////////////////
//
// A bowl of noodles on two short legs, for the roof of a stall.
//
//////////////////////////////////////////////////////////////////////////
static void AddStallSign(CModels* pcModels, int32 iColour)
{
	CModel*	pcModel;
	CChars	szName;

	szName.Init("stall neon ");
	szName.Append(gasNeonColours[iColour].szName);
	pcModel = pcModels->Add(szName.Text());
	szName.Kill();
	pcModel->Box(1.6, 3.7, 0, 2.2, 4.3, 1, gsFrame, FK_Pole);
	pcModel->Box(5.8, 3.7, 0, 6.4, 4.3, 1, gsFrame, FK_Pole);
	AddBoardSign(pcModel, &gasNeonColours[iColour], 1, gasNeonDesigns[NE_Bowl].iWide, gasNeonDesigns[NE_Bowl].iHigh, gasNeonDesigns[NE_Bowl].Make);
}


//////////////////////////////////////////////////////////////////////////
//
// Bent by hand over a fire and wired up under the edge of a shack's roof, so that no two bends of it are the same.
//
//////////////////////////////////////////////////////////////////////////
static void AddShackTube(CModels* pcModels, int32 iColour)
{
	static const float64	aafHigh[][9] =
	{
		{1.2,	2.1,	1.9,	.8,		1.1,	2.2,	1.5,	.9,		1.4},
		{2,		1.1,	1.4,	2.2,	1.9,	1,		.9,		2,		1.8},
		{1.5,	1.7,	.7,		1,		2.2,	2,		1.2,	1.6,	.9},
		{.9,	1.6,	2.2,	1.7,	.8,		.9,		2.1,	1.9,	1.1},
	};
	const SPaint	sColour = GetNeonPaint(gasNeonColours[iColour].uiColour);
	CModel*			pcModel;
	CChars			szName;
	STubes			sFirst;
	STubes			sSecond;
	int32			i;

	szName.Init("shack tube ");
	szName.Append(gasNeonColours[iColour].szName);
	pcModel = pcModels->Add(szName.Text());
	szName.Kill();
	sFirst.Init();
	sSecond.Init();
	for (i = 0; i < 9; i++)
	{
		sFirst.AddPoint(.3 + i * .93, aafHigh[iColour % 4][i]);
	}
	sFirst.EndLine();
	pcModel->Wire(SPoint(0, .2, 2.7), SPoint(8, .2, 2.5), gsDull);
	pcModel->Picture(SPoint(0, .5, 0), SPoint(8, .5, 0), SPoint(0, .5, 3), [=](float64 u, float64 v) { return GetTubes(u, v, sFirst, sSecond, sColour, sColour, Open()); })->Keep();
	pcModel->Room(0, 0, 0, 8, 1, 3, FK_NeonTube);
}


//////////////////////////////////////////////////////////////////////////
//
// What stands in parks, by stops, stations and car parks and on stalls, and what shacks have: each in one colour after another, as Props.h has them.
//
//////////////////////////////////////////////////////////////////////////
void AddStandingNeon(CModels* pcModels)
{
	static const struct {const char* szName; void (*Make)(STubes*, STubes*);}	asSigns[] = {{"tree", MakeTreeTubes}, {"fish", MakeFishTubes}, {"moon", MakeMoonTubes}, {"arch", NULL}};
	static const int32	aiColours[] = {0, 1, 3, 5};		//Pink, cyan, green and amber.
	CModel*				pcModel;
	CChars				szName;
	size				ui;
	size				uiColour;

	for (ui = 0; ui < sizeof(asSigns) / sizeof(asSigns[0]); ui++)
	{
		for (uiColour = 0; uiColour < sizeof(aiColours) / sizeof(int32); uiColour++)
		{
			szName.Init("park neon ");
			szName.Append(asSigns[ui].szName)->Append(" ")->Append(gasNeonColours[aiColours[uiColour]].szName);
			pcModel = pcModels->Add(szName.Text());
			szName.Kill();
			if (asSigns[ui].Make != NULL)
			{
				AddParkSign(pcModel, &gasNeonColours[aiColours[uiColour]], asSigns[ui].Make);
			}
			else
			{
				AddParkArch(pcModel, &gasNeonColours[aiColours[uiColour]]);
			}
		}
	}
	AddStopSign(pcModels, "bus stop neon", 1, 6, MakeBusTubes);
	AddStopSign(pcModels, "station neon", 5, 8, MakeTrainTubes);
	AddStopSign(pcModels, "car park neon", 3, 10, MakeParkingTubes);
	for (ui = 0; ui < sizeof(aiColours) / sizeof(int32); ui++)
	{
		AddStallSign(pcModels, aiColours[ui]);
	}
	for (ui = 0; ui < sizeof(aiColours) / sizeof(int32); ui++)
	{
		AddShackTube(pcModels, aiColours[ui]);
	}
}
