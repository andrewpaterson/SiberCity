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
#include "ModelParts.h"
#include "Models.h"


#define TANK_X			4.0
#define TANK_Y			3.5
#define TANK_RADIUS		2.55
#define TANK_BOTTOM		2.0
#define TANK_TOP		11.4


const SPaint	gsTankSteel = {104, 122, 128, false};
const SPaint	gsTankShade = {58, 72, 78, false};
const SPaint	gsTankFluid = {196, 124, 62, false};
const SPaint	gsTankGrown = {134, 66, 72, false};
const SPaint	gsTankVein = {176, 98, 92, false};
const SPaint	gsMedicRed = {132, 44, 44, false};
const SPaint	gsMedicBand = {204, 208, 198, false};
const SPaint	gsFoam = {176, 186, 178, false};


//////////////////////////////////////////////////////////////////////////
//
// Warm and lighter up its middle, with bubbles that rise at one side.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintFluid(const SPoint& p, const SPoint& n)
{
	float64	fLight;

	fLight = .72 + .05 * (p.z - TANK_BOTTOM);
	fLight *= ((n.x > .2) && (n.x < .45)) ? 1.3 : 1;
	fLight *= (PyMod(p.z * 1.3 + p.x * 2.1, 2.3) < .2) ? 1.2 : 1;
	return Times(gsTankFluid, fLight);
}


//////////////////////////////////////////////////////////////////////////
//
// Something that's grown on the top and has sent its roots down the steel behind.
//
//////////////////////////////////////////////////////////////////////////
static void AddGrown(CModel* pcModel)
{
	static const SPoint	asBulbs[] = {SPoint(4, 3.2, 12.6), SPoint(2.7, 2.7, 12.3), SPoint(5.4, 2.8, 12.4), SPoint(3.4, 4.6, 12.2), SPoint(4.9, 4.4, 12.2)};
	static const SPoint	asRoots[] = {SPoint(1.3, 1.8, 12), SPoint(1, 1.4, 9), SPoint(1.3, 1.6, 6), SPoint(.9, 1.8, 3.4), SPoint(1.5, 2.6, 1.6)};
	int32				i;

	for (i = 0; i < 5; i++)
	{
		pcModel->Ball(asBulbs[i], (i == 0) ? 1.05 : .8, [](const SPoint& p, const SPoint& n)
		{
			return (PyMod(p.x * 1.7 + p.y * 1.3 + p.z, 1.1) < .24) ? gsTankVein : gsTankGrown;
		}, FK_Shelf);
	}
	for (i = 0; i < 4; i++)
	{
		pcModel->Wire(asRoots[i], asRoots[i + 1], gsTankGrown, FK_Shelf, 2);
		pcModel->Wire(SPoint(8 - asRoots[i].x, asRoots[i].y, asRoots[i].z), SPoint(8 - asRoots[i + 1].x, asRoots[i + 1].y, asRoots[i + 1].z), gsTankVein, FK_Shelf, 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Upright, with their arms a little out and their feet hanging, in a pale suit from their neck to their knees.  The
// fluid's hollow in front of them, or they'd not be seen.
//
//////////////////////////////////////////////////////////////////////////
static void AddFloating(CModel* pcModel)
{
	const SPaint	sSkin = {214, 158, 112, false};
	const SPaint	sSuit = {122, 146, 140, false};
	const SPaint	sHair = {74, 48, 40, false};
	float64			y;
	int32			i;
	int32			iSide;

	y = TANK_Y + 1.9;			//The nearest of them.
	pcModel->Cylinder(2, TANK_X, TANK_Y, TANK_RADIUS, TANK_BOTTOM, TANK_BOTTOM + .1, Times(gsTankFluid, .5), FK_Shelf);
	pcModel->Cylinder(2, TANK_X, 2.4, 2.2, TANK_BOTTOM, TANK_TOP, PaintFluid, FK_Shelf);
	pcModel->Ball(SPoint(TANK_X, y - .72, 8.9), .72, sSkin);
	pcModel->Ball(SPoint(TANK_X, y - .84, 9.3), .74, sHair);
	pcModel->Cone(2, TANK_X, y - .75, .62, .8, 6.2, 8.1, sSuit);
	pcModel->Cone(2, TANK_X, y - .7, .68, .62, 5.4, 6.2, sSuit);
	for (i = 0; i < 2; i++)
	{
		iSide = i * 2 - 1;
		pcModel->Cylinder(2, TANK_X + iSide * 1.6, 3.7, .95, TANK_BOTTOM, TANK_TOP, PaintFluid, FK_Shelf);
		pcModel->Wire(SPoint(TANK_X + iSide * .8, y - .3, 7.8), SPoint(TANK_X + iSide * 1.2, y - .2, 6.6), sSuit, FK_Air, 3);
		pcModel->Wire(SPoint(TANK_X + iSide * 1.2, y - .2, 6.6), SPoint(TANK_X + iSide * 1.05, y, 5.8), sSkin, FK_Air, 2);
		pcModel->Cone(2, TANK_X + iSide * .36, y - .5, .32, .4, 4.2, 5.5, sSuit);
		pcModel->Cone(2, TANK_X + iSide * .36, y - .4, .2, .28, 2.5, 4.2, sSkin);
	}
	pcModel->Wire(SPoint(TANK_X + .5, y - .1, 7.9), SPoint(TANK_X + 1.3, y - .5, 11.3), gsTankVein, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// With its back to a wall at the north.  Somebody's in it or nobody is, and it takes up the same cells.
//
//////////////////////////////////////////////////////////////////////////
static void MakeHealingTank(CModels* pcModels, const char* szName, bool bFull)
{
	static const SModelBox	asCells[] = {{1, 0, 0, 7, 7, 14, FK_Shelf}};
	CModel*					pcModel;

	pcModel = pcModels->Add(szName);
	pcModel->Box(1.2, 0, 0, 6.8, 1, 12.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 2.6) < .22) ? gsTankShade : Times(gsTankSteel, .85); }, FK_Shelf);
	pcModel->Cylinder(2, TANK_X, TANK_Y, 3.1, 0, .7, gsTankShade, FK_Shelf);
	pcModel->Cylinder(2, TANK_X, TANK_Y, 2.85, .7, TANK_BOTTOM - .3, [](const SPoint& p, const SPoint& n) { return (PyMod(atan2(n.y, n.x) * 3.2, 1) < .2) ? gsTankShade : gsTankSteel; }, FK_Shelf);
	pcModel->Cylinder(2, TANK_X, TANK_Y, 3, TANK_BOTTOM - .3, TANK_BOTTOM, gsShopsChrome, FK_Shelf);
	pcModel->Cylinder(2, TANK_X, TANK_Y, 3, TANK_TOP, TANK_TOP + .4, gsShopsChrome, FK_Shelf);
	pcModel->Cylinder(2, TANK_X, TANK_Y, 2.8, TANK_TOP + .4, TANK_TOP + .9, gsTankShade, FK_Shelf);
	AddGrown(pcModel);
	if (bFull)
	{
		AddFloating(pcModel);
	}
	else
	{
		pcModel->Cylinder(2, TANK_X, TANK_Y, TANK_RADIUS, TANK_BOTTOM, TANK_TOP, PaintFluid, FK_Shelf);
	}
	pcModel->TakeCells(asCells, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Put down open, with what's living in its glasses to be seen.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMedicBag(CModels* pcModels)
{
	const SPaint	asGlasses[] = {gsTankFluid, Rgb(150, 54, 54), Rgb(182, 196, 186), gsTankFluid};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("medic bag");
	pcModel->Box(2.4, 3.2, 0, 5.6, 5, 1.5, [](const SPoint& p, const SPoint& n) { return ((p.z > .6) && (p.z < 1) && (fabs(n.z) < .5)) ? gsMedicBand : gsMedicRed; }, FK_CardboardBox);
	pcModel->Box(2.6, 3.4, 1.5, 5.4, 4.8, 1.55, Rgb(46, 40, 44));
	pcModel->Quad(SPoint(2.4, 3.2, 1.5), SPoint(5.6, 3.2, 1.5), SPoint(2.4, 2.5, 2.9), Times(gsMedicRed, .82), FK_CardboardBox);
	for (i = 0; i < 4; i++)
	{
		pcModel->Cylinder(2, 2.95 + i * .7, 4 + i % 2 * .3, .24, 1.5, 2 + i % 2 * .2, asGlasses[i]);
	}
	pcModel->Wire(SPoint(3, 5, 1.3), SPoint(5, 5.1, 1.3), gsBlack);
}


//////////////////////////////////////////////////////////////////////////
//
// Set where it was sprayed, a little proud of the ground.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSealingFoam(CModels* pcModels)
{
	static const SModelBox	asCells[] = {{2, 2, 0, 7, 6, 1, FK_OilStain}};
	static const SPoint		asBlobs[] = {SPoint(3.6, 3.8, .9), SPoint(4.6, 4.3, .8), SPoint(3.4, 4.8, .5), SPoint(5.5, 3.9, .45), SPoint(4.4, 3.1, .5)};
	CModel*					pcModel;

	pcModel = pcModels->Add("sealing foam");
	for (const SPoint& s : asBlobs)
	{
		pcModel->Cylinder(2, s.x, s.y, s.z, 0, .16, Times(gsFoam, .8), FK_OilStain);
		pcModel->Cylinder(2, s.x - .06, s.y - .06, s.z - .2, .16, .3, gsFoam, FK_OilStain);
	}
	pcModel->TakeCells(asCells, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddHealingModels(CModels* pcModels)
{
	MakeHealingTank(pcModels, "healing tank", false);
	MakeHealingTank(pcModels, "full healing tank", true);
	MakeMedicBag(pcModels);
	MakeSealingFoam(pcModels);
}
