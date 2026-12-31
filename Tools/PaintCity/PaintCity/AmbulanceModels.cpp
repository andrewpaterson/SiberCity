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
#include "SiberCityLib/CityNumbers.h"
#include "PythonMath.h"
#include "ModelPaints.h"
#include "Models.h"


#define STRETCHER_TOP		6.2
#define STRETCHER_MIDDLE	4.0		//Of its game cell, from side to side.


const SPaint	gsStretcherSteel = {150, 166, 170, false};
const SPaint	gsStretcherShade = {84, 100, 106, false};
const SPaint	gsSheet = {168, 182, 186, false};


//Half of someone lying on their back along y, by how far down they are from the top of their head: 0 to 1.
struct SCoveredPart
{
	float64		fFrom;
	float64		fTo;
	float64		fAside;			//Of the middle of each half from theirs, in fine cells for whoever's grown,
	float64		fRadiusFrom;	//and how big it is round.
	float64		fRadiusTo;
};
static const SCoveredPart	gasCovered[] =
{
	{.12,	.26,	.66,	.62,	.80},
	{.26,	.52,	.60,	.80,	.70},
	{.52,	.90,	.46,	.70,	.50},
	{.88,	1.0,	.46,	.56,	.60},
};


//////////////////////////////////////////////////////////////////////////
//
// Its padding's top is where whoever lies on it does, and nothing stands up over that.  The bar it's pushed by is at the south.
//
//////////////////////////////////////////////////////////////////////////
static void MakeStretcher(CModels* pcModels)
{
	const float64	afX[] = {STRETCHER_MIDDLE - 1.5, STRETCHER_MIDDLE + 1.5};
	const float64	afY[] = {1.2, 6.4};
	CModel*			pcModel;
	int32			i;
	int32			j;

	pcModel = pcModels->Add("stretcher");
	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Cylinder(0, afY[j], .5, .5, afX[i] - .15, afX[i] + .15, gsBlack, FK_Bunk);
		}
		pcModel->Wire(SPoint(afX[i], afY[0], .7), SPoint(afX[i], afY[1] - .6, 5), gsStretcherSteel, FK_Bunk, 2);
		pcModel->Wire(SPoint(afX[i], afY[1], .7), SPoint(afX[i], afY[0] + .6, 5), gsStretcherShade, FK_Bunk, 2);
	}
	pcModel->Box(afX[0], 1, .9, afX[1], 1.3, 1.2, gsStretcherShade, FK_Bunk);
	pcModel->Box(afX[0], 6.3, .9, afX[1], 6.6, 1.2, gsStretcherShade, FK_Bunk);
	pcModel->Box(STRETCHER_MIDDLE - 1.8, .3, 5, STRETCHER_MIDDLE + 1.8, 7.2, 5.4, gsStretcherSteel, FK_Bunk);
	pcModel->Box(STRETCHER_MIDDLE - 1.6, .4, 5.4, STRETCHER_MIDDLE + 1.6, 7.1, STRETCHER_TOP, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) && (p.y < 1.9))
		{
			return gsSheet;
		}
		if (((2.6 < p.y) && (p.y < 3)) || ((4.9 < p.y) && (p.y < 5.3)))
		{
			return Rgb(34, 44, 50);
		}
		return (n.z > .5) ? Rgb(62, 112, 118) : Rgb(48, 88, 96);
	}, FK_Bunk);
	for (i = 0; i < 2; i++)
	{
		pcModel->Wire(SPoint(STRETCHER_MIDDLE - 1.2 + i * 2.4, 7.2, 5.2), SPoint(STRETCHER_MIDDLE - 1.2 + i * 2.4, 7.9, 6), gsStretcherSteel, FK_Bunk);
	}
	pcModel->Wire(SPoint(STRETCHER_MIDDLE - 1.2, 7.9, 6), SPoint(STRETCHER_MIDDLE + 1.2, 7.9, 6), gsBlack, FK_Bunk, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// In folds from their head to their feet, and darker where it turns under.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintSheet(const SPoint& p, const SPoint& n)
{
	float64	fLight;

	fLight = (PyMod(p.x + p.y * .22, 1.1) < .24) ? .88 : 1;
	fLight *= (p.z < .35) ? .78 : 1;
	return Times(gsSheet, fLight);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody on their back with a sheet over all of them, their head to the north.  fLong's in fine cells.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCovered(CModels* pcModels, const char* szName, float64 fLong)
{
	CModel*	pcModel;
	float64	fScale;
	float64	fNorth;
	float64	fRadius;
	float64	fSide;
	float64	x;
	int32	i;

	pcModel = pcModels->Add(szName);
	fScale = fLong / 6.6;
	fNorth = 3.8 - fLong / 2;
	pcModel->Ball(SPoint(STRETCHER_MIDDLE, fNorth + fLong * .09, .8 * fScale), .8 * fScale, PaintSheet, FK_Bunk);
	pcModel->Box(STRETCHER_MIDDLE - .95 * fScale, fNorth - .2, 0, STRETCHER_MIDDLE + .95 * fScale, fNorth + fLong * .2, .35, PaintSheet, FK_Bunk);
	for (const SCoveredPart& s : gasCovered)
	{
		fRadius = PyGreater(s.fRadiusFrom, s.fRadiusTo) * fScale;
		for (i = 0; i < 2; i++)
		{
			x = STRETCHER_MIDDLE + (i * 2 - 1) * s.fAside * fScale;
			pcModel->Cone(1, x, fRadius, s.fRadiusFrom * fScale, s.fRadiusTo * fScale, fNorth + s.fFrom * fLong, fNorth + s.fTo * fLong, PaintSheet, FK_Bunk);
		}
		//Between the two it's pulled straight, and it lies on the ground beside them.
		fSide = s.fAside * fScale;
		pcModel->Box(STRETCHER_MIDDLE - fSide, fNorth + s.fFrom * fLong, 0, STRETCHER_MIDDLE + fSide, fNorth + s.fTo * fLong, fRadius * 1.8, PaintSheet, FK_Bunk);
		fSide += fRadius + .3;
		pcModel->Box(STRETCHER_MIDDLE - fSide, fNorth + s.fFrom * fLong, 0, STRETCHER_MIDDLE + fSide, fNorth + s.fTo * fLong + ((s.fTo == 1) ? .25 : 0), .35, PaintSheet, FK_Bunk);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Dark and dull, and darker still where it's thin, at its edge.  What's within its cells is all there is to see of it.
//
//////////////////////////////////////////////////////////////////////////
static void AddBlood(CModel* pcModel, float64 x, float64 y, float64 fRadius)
{
	pcModel->Cylinder(2, x, y, fRadius, 0, .05, Rgb(46, 22, 26), FK_OilStain);
	if (fRadius > .5)
	{
		pcModel->Cylinder(2, x - .1, y - .1, fRadius - .3, .05, .06, Rgb(62, 24, 28), FK_OilStain);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A little of it, and only ever on the ground.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBloodPatches(CModels* pcModels)
{
	static const SModelBox	asCells[] = {{2, 2, 0, 7, 6, 1, FK_OilStain}};
	CModel*					pcModel;

	pcModel = pcModels->Add("blood patch");
	AddBlood(pcModel, 3.8, 3.9, 1.1);
	AddBlood(pcModel, 4.7, 4.5, .8);
	AddBlood(pcModel, 3.2, 4.7, .5);
	AddBlood(pcModel, 5.6, 3.7, .25);
	pcModel->TakeCells(asCells, 1);

	pcModel = pcModels->Add("long blood patch");
	AddBlood(pcModel, 2.8, 3.7, .55);
	AddBlood(pcModel, 3.7, 4, .8);
	AddBlood(pcModel, 4.7, 4, .6);
	AddBlood(pcModel, 5.5, 4.4, .35);
	AddBlood(pcModel, 6.3, 4.5, .2);
	pcModel->TakeCells(asCells, 1);

	pcModel = pcModels->Add("blood spots");
	AddBlood(pcModel, 3.6, 3.6, .6);
	AddBlood(pcModel, 4.7, 4.2, .35);
	AddBlood(pcModel, 3.6, 4.9, .3);
	AddBlood(pcModel, 5.6, 4.9, .22);
	AddBlood(pcModel, 5.1, 3, .2);
	pcModel->TakeCells(asCells, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddAmbulanceModels(CModels* pcModels)
{
	MakeStretcher(pcModels);
	MakeCovered(pcModels, "covered body", 6.6);
	MakeCovered(pcModels, "covered child", 4.6);
	MakeBloodPatches(pcModels);
}
