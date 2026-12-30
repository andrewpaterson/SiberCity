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

