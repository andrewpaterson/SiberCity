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
#include <stdlib.h>
#include "ModelPaints.h"
#include "DrawnModels.h"
#include "PythonMath.h"
#include "Sheet.h"
#include "Train.h"


#define CAR_LONG		64			//Fine cells, with its front at the end of them.
#define CAR_STRIP		16			//Across what it runs on.
#define CAR_LENGTH		16			//The city draws it in lengths, so that one near a wall or a platform is hidden as far as it should be.
#define CAR_NORTH		2.0			//Its sides.
#define CAR_SOUTH		14.0
#define CAR_FRONT		63.6
#define CAR_BACK		.4
#define TRAIN_BOX		176			//Of a length on its sheet, one of twelve ways round, and where its middle is there.
#define TRAIN_MIDDLE_X	88
#define TRAIN_MIDDLE_Y	112
#define TRAIN_ACROSS	4
#define TRAIN_DOWN		3
#define TRAIN_WAYS		12


static const SPaint	gsCarBody = {112, 124, 124, false};
static const SPaint	gsCarShade = {88, 100, 102, false};
static const SPaint	gsCarSkirt = {42, 50, 54, false};
static const SPaint	gsCarRoof = {76, 88, 90, false};
static const SPaint	gsCarStripe = {196, 82, 56, false};
static const SPaint	gsCarGlass = {18, 26, 32, false};
static const SPaint	gsCarBlack = {14, 18, 22, false};
static const float64	gafPeople[] = {9.4, 13.2, 25.8, 28.8, 30.6, 41.8, 44.8, 46.6, 57.4, 60.4, 62.4};


//What's across an end of a car.
enum ECarEnd
{
	CE_Joined,
	CE_Cab,
	CE_Tail,
};


//Which car a sheet's length is cut from, and where along it.  A length has a door and two windows, but the cab's; the middle two of
//a car are the same picture.
struct STrainSheet
{
	const char*	szName;
	const char*	szCar;
	int32		iAlong;
};


static const STrainSheet	gasTrainSheets[] =
{
	{"train front",		"first",	48},
	{"train middle",	"middle",	16},
	{"train end",		"middle",	0},
	{"train start",		"middle",	48},
	{"train back",		"last",		0},
};


//////////////////////////////////////////////////////////////////////////
//
// Whether a passenger is there, against the light behind.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSat(float64 x, float64 z)
{
	size	ui;

	for (ui = 0; ui < sizeof(gafPeople) / sizeof(float64); ui++)
	{
		if ((PySquare(x - gafPeople[ui]) + PySquare(z - 8.3) < .62) || ((fabs(x - gafPeople[ui]) < 1.05) && (z < 7.5)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// x from the door's back edge.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCarDoor(float64 x, float64 fFrom, float64 fTo, float64 z)
{
	if ((x - fFrom < .25) || (fTo - x < .25) || (fabs(x - (fFrom + fTo) / 2) < .16))
	{
		return gsCarBlack;
	}
	return ((PyLesser(fabs(x - fFrom - 1.35), fabs(fTo - x - 1.35)) < .75) && (6.2 < z) && (z < 9.8)) ? Rgb(226, 146, 76) : Rgb(96, 108, 110);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsCarWindow(float64 x)
{
	const float64	afWindows[] = {8, 12.2};
	int32			iLength;
	int32			i;

	for (iLength = 0; iLength < CAR_LONG; iLength += CAR_LENGTH)
	{
		for (i = 0; i < 2; i++)
		{
			if ((iLength + afWindows[i] <= x) && (x <= iLength + afWindows[i] + 3.2))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCarSide(const SPoint& p, const SPoint& n, bool bCab)
{
	int32	iLength;

	if (fabs(n.y) < .5)
	{
		return (!bCab || (n.x < 0)) ? gsCarShade : gsCarBody;
	}
	for (iLength = 0; iLength < CAR_LONG; iLength += CAR_LENGTH)
	{
		if ((iLength + 1.6 <= p.x) && (p.x <= iLength + 6.6))
		{
			return PaintCarDoor(p.x, iLength + 1.6, iLength + 6.6, p.z);
		}
	}
	if ((6.2 < p.z) && (p.z < 9.8))
	{
		if (bCab && (p.x > 55.5))
		{
			if ((59 < p.x) && (p.x < 62))
			{
				return gsCarGlass;
			}
		}
		else if (IsCarWindow(p.x))
		{
			return IsSat(p.x, p.z) ? gsCarBlack : Rgb(238, 158, 82);
		}
	}
	if ((4.6 < p.z) && (p.z < 5.5))
	{
		return gsCarStripe;
	}
	return ((p.z < 4.4) && (PyMod(p.z * 2.4, 1) < .42)) ? gsCarShade : gsCarBody;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCarEnd(const SPoint& p, const SPoint& n, ECarEnd eEnd)
{
	float64	y;
	float64	z;

	if (fabs(n.x) < .5)
	{
		return gsCarSkirt;
	}
	y = p.y - 8;
	z = p.z;
	if (eEnd == CE_Joined)
	{
		if ((fabs(y) < 1.2) && (6 < z) && (z < 9.6))
		{
			return Rgb(226, 146, 76);
		}
		return ((fabs(y) < 1.9) && (z < 10.4)) ? Rgb(28, 34, 38) : gsCarShade;
	}
	if ((6.1 < z) && (z < 10) && (fabs(y) < 4.9) && (fabs(fabs(y) - 1.7) > .2))
	{
		return (PyMod(y * 1.3 + z, 7) > .9) ? gsCarGlass : Rgb(52, 74, 84);
	}
	if ((10.4 < z) && (z < 11.3) && (fabs(y) < 3.2))
	{
		return (eEnd == CE_Cab) ? Rgb(236, 150, 70) : Rgb(120, 60, 48);
	}
	if ((3.1 < z) && (z < 4.3) && (3.4 < fabs(y)) && (fabs(y) < 5))
	{
		return (eEnd == CE_Cab) ? Rgb(246, 226, 160) : Rgb(214, 62, 50);
	}
	return ((4.6 < z) && (z < 5.5)) ? gsCarStripe : gsCarBody;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddCarBody(CModel* pcModel, bool bFirst, bool bLast)
{
	const float64	afSides[] = {CAR_NORTH, CAR_SOUTH};
	const float64	afIn[] = {1.6, -1.6};
	const float64	afEnds[] = {CAR_BACK, CAR_FRONT};
	int32			i;

	pcModel->Box(CAR_BACK, CAR_NORTH, 1.6, CAR_FRONT, CAR_SOUTH, 11.6, [=](const SPoint& p, const SPoint& n) { return PaintCarSide(p, n, bFirst); });
	pcModel->Box(1.5, CAR_NORTH + 1, .4, 62.5, CAR_SOUTH - 1, 1.8, gsCarSkirt);
	pcModel->Box(CAR_BACK, CAR_NORTH + 1.6, 11.6, CAR_FRONT, CAR_SOUTH - 1.6, 13, gsCarRoof);
	for (i = 0; i < 2; i++)
	{
		pcModel->Picture(SPoint(CAR_BACK, afSides[i], 11.6), SPoint(CAR_FRONT, afSides[i], 11.6), SPoint(CAR_BACK, afSides[i] + afIn[i], 13), [](float64 u, float64 v) { return (PyMod(u, 4) < .3) ? gsCarShade : gsCarRoof; });
	}
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(afEnds[i] - .02, CAR_NORTH, 11.4, afEnds[i] + .02, CAR_SOUTH, 11.6, gsCarShade);
	}
	pcModel->Box(CAR_FRONT - .1, CAR_NORTH + .1, 1.6, CAR_FRONT + .1, CAR_SOUTH - .1, 11.6, [=](const SPoint& p, const SPoint& n) { return PaintCarEnd(p, n, bFirst ? CE_Cab : CE_Joined); });
	pcModel->Box(CAR_BACK - .1, CAR_NORTH + .1, 1.6, CAR_BACK + .1, CAR_SOUTH - .1, 11.6, [=](const SPoint& p, const SPoint& n) { return PaintCarEnd(p, n, bLast ? CE_Tail : CE_Joined); });
}


//////////////////////////////////////////////////////////////////////////
//
// On the roof: a unit on each length with its fans, ribs between, and a conduit along one side.
//
//////////////////////////////////////////////////////////////////////////
static void AddCarRoof(CModel* pcModel, bool bFirst)
{
	const float64	afUnits[] = {8, 24, 40, bFirst ? 53.0 : 56.0};
	const float64	afFans[] = {-2.4, 2.4};
	const float64	afRibs[] = {.8, 15.6, 31.6, 47.4, 61.6};
	float64			fMiddle;
	int32			i;
	int32			j;

	for (i = 0; i < 4; i++)
	{
		pcModel->Box(afUnits[i] - 5, 5, 13, afUnits[i] + 5, 11, 14.2, [](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && (PyMod(p.z, .5) < .2)) ? Rgb(66, 78, 80) : Rgb(92, 104, 104); });
		for (j = 0; j < 2; j++)
		{
			fMiddle = afUnits[i] + afFans[j];
			pcModel->Cylinder(2, fMiddle, 8, 1.7, 14.2, 14.35, [=](const SPoint& p, const SPoint& n) { return (PyHypot(p.x - fMiddle, p.y - 8) > .5) ? Rgb(24, 30, 34) : Rgb(70, 82, 84); });
		}
	}
	for (i = 0; i < 5; i++)
	{
		pcModel->Box(afRibs[i], 4.4, 13, afRibs[i] + .7, 11.6, 13.25, gsCarShade);
	}
	pcModel->Box(2, 11, 13, 62, 11.5, 13.45, Rgb(54, 62, 64));
}


//////////////////////////////////////////////////////////////////////////
//
// The first has a cab at its front, and the last one at its back.
//
//////////////////////////////////////////////////////////////////////////
static void AddCar(CModels* pcModels, const char* szName, bool bFirst, bool bLast)
{
	const float64	afWheels[] = {7, 12, 52, 57};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add(szName, CAR_LONG / MODEL_CELLS, CAR_STRIP / MODEL_CELLS);
	AddCarBody(pcModel, bFirst, bLast);
	AddCarRoof(pcModel, bFirst);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(afWheels[i] - 1.6, CAR_SOUTH - 1.6, 0, afWheels[i] + 1.6, CAR_SOUTH - .6, 1.7, gsCarBlack);
		pcModel->Box(afWheels[i] - 1.6, CAR_NORTH + .6, 0, afWheels[i] + 1.6, CAR_NORTH + 1.6, 1.7, gsCarBlack);
	}
	if (!bFirst)
	{
		pcModel->Box(CAR_FRONT, 5, 2.4, 64, 11, 11, Rgb(26, 32, 36));
	}
	if (!bLast)
	{
		pcModel->Box(0, 5, 2.4, CAR_BACK, 11, 11, Rgb(26, 32, 36));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A little lighter than it's modelled, and darker where the train ends and not where a length does.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetCarPaint(CModelView* pcView, int32 x, int32 y)
{
	SPaint	sPaint;

	sPaint = pcView->Get(x, y)->sColour;
	sPaint = Rgb(ClampByte((int32)(sPaint.r * 1.06)), ClampByte((int32)(sPaint.g * 1.06)), ClampByte((int32)(sPaint.b * 1.06)));
	return pcView->IsEdge(x, y) ? Truncate(sPaint.r * .4 + 4, sPaint.g * .4 + 4, sPaint.b * .4 + 4) : sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place on a car is on the length: what sticks out past an end of the car is on the length that's there.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnLength(float64 fAlong, int32 iAlong)
{
	return ((iAlong <= fAlong) && (fAlong < iAlong + CAR_LENGTH)) || ((iAlong == CAR_LONG - CAR_LENGTH) && (fAlong >= CAR_LONG)) || ((iAlong == 0) && (fAlong < 0));
}


//////////////////////////////////////////////////////////////////////////
//
// The length's middle is on the rails. False if it doesn't fit.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawLength(CSheet* pcSheet, CModelView* pcView, int32 iTurn, int32 iAlong)
{
	SFloat64Vec3	sMiddle;
	int32			iWay;
	int32			xMiddle;
	int32			yMiddle;
	int32			xBox;
	int32			yBox;
	int32			x;
	int32			y;

	iWay = (3 + 3 * iTurn) % TRAIN_WAYS;
	sMiddle = TurnPoint(iTurn, SFloat64Vec3(iAlong + CAR_LENGTH / 2, CAR_STRIP / 2, 0), CAR_LONG, CAR_STRIP);
	xMiddle = PyRound((sMiddle.x - sMiddle.y) * 5);
	yMiddle = PyRound((sMiddle.x + sMiddle.y) * 2.5);
	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			if (!pcView->IsSeen(x, y) || !IsOnLength(pcView->Get(x, y)->fAlong, iAlong))
			{
				continue;
			}
			xBox = x - xMiddle + TRAIN_MIDDLE_X;
			yBox = y - yMiddle + TRAIN_MIDDLE_Y;
			if ((xBox < 0) || (xBox >= TRAIN_BOX) || (yBox < 0) || (yBox >= TRAIN_BOX))
			{
				return false;
			}
			pcSheet->SetPaint(iWay % TRAIN_ACROSS * TRAIN_BOX + xBox, iWay / TRAIN_ACROSS * TRAIN_BOX + yBox, GetCarPaint(pcView, x, y));
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawTrainSheet(const STrainSheet* psSheet, SDrawnModel* psCar, const char* szFolder)
{
	CSheet	cSheet;
	CChars	szFile;
	bool	bResult;
	int32	iTurn;

	cSheet.Init(TRAIN_ACROSS * TRAIN_BOX, TRAIN_DOWN * TRAIN_BOX);
	bResult = true;
	for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
	{
		bResult = DrawLength(&cSheet, &psCar->acViews[iTurn], iTurn, psSheet->iAlong) && bResult;
	}
	if (!bResult)
	{
		printf("%s doesn't fit its boxes\n", psSheet->szName);
	}
	szFile.Init(szFolder);
	szFile.Append("/")->Append(psSheet->szName)->Append(".png");
	bResult = bResult && cSheet.SaveChanged(szFile.Text());
	szFile.Kill();
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawTrain(int iArguments, char** aszArguments)
{
	CModels			cModels;
	CDrawnModels	cDrawn;
	bool			bResult;
	size			ui;

	cModels.Init();
	AddCar(&cModels, "first", true, false);
	AddCar(&cModels, "middle", false, false);
	AddCar(&cModels, "last", false, true);
	cDrawn.Init(&cModels);
	bResult = true;
	for (ui = 0; ui < sizeof(gasTrainSheets) / sizeof(STrainSheet); ui++)
	{
		bResult = DrawTrainSheet(&gasTrainSheets[ui], cDrawn.Get(gasTrainSheets[ui].szCar), (iArguments > 0) ? aszArguments[0] : PICTURES_FOLDER "Vehicles") && bResult;
	}
	cDrawn.Kill();
	cModels.Kill();
	return bResult;
}

