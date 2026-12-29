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
#include "SiberCityLib/CityLayout.h"
#include "PythonMath.h"
#include "ModelPaints.h"
#include "ModelParts.h"
#include "Clump.h"
#include "PlantPictures.h"
#include "TreeModels.h"
#include "Models.h"


const SPaint	gsSteelEdge = {124, 142, 136, false};
const SPaint	gsPlate = {78, 98, 98, false};


//////////////////////////////////////////////////////////////////////////
//
// Riveted plate, with an edge that catches the light and earth in it.
//
//////////////////////////////////////////////////////////////////////////
static void AddPlanter(CSolids* pcParts, float64 fHigh = 2.2, bool bRust = false)
{
	const CPaint	cSide([=](const SPoint& p, const SPoint& n)
	{
		float64	u;

		if (n.z > .5)
		{
			return gsSteelEdge;
		}
		u = (fabs(n.y) > .5) ? p.x : p.y;
		if (p.z > fHigh - .45)
		{
			return gsSteelEdge;
		}
		if ((PyMod(u, 1.5) < .22) && (PyMod(p.z, .9) < .3))
		{
			return Rgb(150, 166, 158);
		}
		return Times(gsPlate, (p.z < .5) ? .8 : 1);
	});
	const CPaint	cSoil([](const SPoint& p, const SPoint& n) { return Times(Rgb(64, 56, 48), .75 + .5 * Dice(p.x * 2.4, p.y * 2.4, 2)); });
	pcParts->Box(1, 1, 0, 7, 7, fHigh, cSide, FK_PlanterBox);
	pcParts->Box(1.5, 1.5, fHigh - .2, 6.5, 6.5, fHigh + .03, cSoil, FK_PlanterBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintKerb(const SPoint& p, const SPoint& n)
{
	return (n.z > .5) ? Rgb(138, 148, 142) : Rgb(92, 104, 102);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintSoil(const SPoint& p, const SPoint& n)
{
	return Times(Rgb(66, 58, 48), .7 + .6 * Dice(p.x * 2.2, p.y * 2.2, 4));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBase(CSolids* pcParts)
{
	pcParts->Box(.2, 1, 0, 7.8, 7, .9, PaintKerb, FK_CopingStone);
	pcParts->Box(.8, 1.6, .5, 7.2, 6.4, .95, PaintSoil);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBin(const SPoint& p, const SPoint& n)
{
	return (PyMod(p.z, .8) < .16) ? Rgb(150, 166, 158) : Rgb(70, 92, 92);
}


//////////////////////////////////////////////////////////////////////////
//
// Paving left open for a tree whose roots would break a planter: a low
// stone edge with earth in it.
//
//////////////////////////////////////////////////////////////////////////
static void AddTreePit(CSolids* pcParts)
{
	const CPaint	cEdge([](const SPoint& p, const SPoint& n) { return Times(Rgb(122, 126, 122), (n.z > .5) ? 1 : .7); });
	const CPaint	cSoil([](const SPoint& p, const SPoint& n) { return Times(Rgb(64, 56, 48), .75 + .5 * Dice(p.x * 2.4, p.y * 2.4, 2)); });

	pcParts->Box(.8, .8, 0, 7.2, 7.2, .2, cEdge, FK_PlanterBox);
	pcParts->Box(1.3, 1.3, .1, 6.7, 6.7, .25, cSoil, FK_PlanterBox);
}


//////////////////////////////////////////////////////////////////////////
//
// A tree of 2 by 2 game cells on one, in a planter or in the ground.
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetTree(CModels* pcModels, const char* szKind, int32 iStage)
{
	CModel*	pcModel;
	CSolids	cTree;
	CChars	szName;
	bool	bPit;

	szName.Init("street ");
	szName.Append(szKind);
	szName.Append(" ");
	szName.Append(GetTreeStageName(iStage));
	pcModel = pcModels->Add(szName.Text());
	szName.Kill();
	bPit = IsInTreePit(pcModel);
	bPit ? AddTreePit(pcModel) : AddPlanter(pcModel);
	cTree.Init();
	AddTree(&cTree, szKind, iStage);
	cTree.Shrink(.5, bPit ? .1 : 2, .86);
	pcModel->AddAll(&cTree);
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePlanterShrub(CModels* pcModels)
{
	CModel*	pcModel;
	CSolids	cShrub;
	float64	fOut;
	int32	i;

	pcModel = pcModels->Add("planter shrub");
	AddPlanter(pcModel, 1.8);
	cShrub.Init();
	for (i = 0; i < 9; i++)
	{
		fOut = (i != 0) ? 2.6 : 0;
		AddClump(&cShrub, SPoint(8 + cos(i * 1.9) * fOut, 8 + sin(i * 1.9) * fOut, 2.2 + i % 3 * .9), 2.6, Rgb(66, 112, 80), .05, i, SPoint(8, 8, 1));
	}
	cShrub.Shrink(.62, 1.8, .7);
	pcModel->AddAll(&cShrub);
	cShrub.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With dead stalks and what's been dropped in it.
//
//////////////////////////////////////////////////////////////////////////
static void MakePlanterEmpty(CModels* pcModels)
{
	const float64	afX[] = {2.6, 4, 5.4};
	const float64	afY[] = {3, 5, 3.6};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("planter empty");
	AddPlanter(pcModel, 1.8);
	for (i = 0; i < 3; i++)
	{
		pcModel->ThinWire(SPoint(afX[i], afY[i], 1.8), SPoint(afX[i] + .3, afY[i], 2.9), Rgb(110, 98, 66));
	}
	pcModel->Box(4.4, 2.2, 1.8, 5, 2.8, 2.6, Rgb(214, 92, 70));
	pcModel->Box(2.4, 5, 1.8, 3.3, 5.4, 2.1, Rgb(150, 168, 170));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetTrees(CModels* pcModels)
{
	const char*	aszKinds[] = {"plane", "ginkgo", "cherry", "jacaranda", "stinkwood", "hook thorn"};
	int32		iStage;
	int32		i;

	for (i = 0; i < 6; i++)
	{
		for (iStage = 0; iStage < TS_NumStages; iStage++)
		{
			MakeStreetTree(pcModels, aszKinds[i], iStage);
		}
	}
	MakePlanterShrub(pcModels);
	MakePlanterEmpty(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFlowerBed(CModels* pcModels, const char* szName, const char* szSeed, const SPaints& sBlooms)
{
	CPythonRandom	cRandom;
	CModel*			pcModel;
	float64			x;
	float64			y;
	float64			h;
	int32			i;

	pcModel = pcModels->Add(szName);
	AddBase(pcModel);
	cRandom.Init(szSeed);
	for (i = 0; i < 30; i++)
	{
		x = 1.2 + i % 6 * 1.1 + cRandom.Uniform(-.3, .3);
		y = 2 + i / 6 * .95 + cRandom.Uniform(-.2, .2);
		h = cRandom.Uniform(.6, 1.3);
		AddClump(pcModel, SPoint(x, y, 1.1), .55, Rgb(64, 108, 74), .1, i, SPoint(4, 4, 0));
		pcModel->Ball(SPoint(x + .1, y, .95 + h), .32, Choice(&cRandom, sBlooms));
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFlowerBeds(CModels* pcModels)
{
	MakeFlowerBed(pcModels, "flower bed pink", "pink", SPaints(Rgb(222, 116, 160), Rgb(238, 176, 196)));
	MakeFlowerBed(pcModels, "flower bed amber", "amber", SPaints(Rgb(236, 164, 62), Rgb(236, 208, 110)));
	MakeFlowerBed(pcModels, "flower bed violet", "violet", SPaints(Rgb(142, 112, 206), Rgb(196, 170, 232)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDeadFlowerBed(CModels* pcModels)
{
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	float64			x;
	float64			y;
	float64			fRandom;
	float64			fRandom2;
	float64			fRandom3;

	cRandom.Init(8);
	pcModel = pcModels->Add("dead flower bed");
	AddBase(pcModel);
	for (i = 0; i < 20; i++)
	{
		x = cRandom.Uniform(1.2, 6.8);
		y = cRandom.Uniform(1.9, 6);
		fRandom = cRandom.Uniform(-.5, .5);
		fRandom2 = cRandom.Uniform(1.4, 2.4);
		fRandom3 = cRandom.Uniform(.7, 1.1);
		pcModel->ThinWire(SPoint(x, y, .9), SPoint(x + fRandom, y, fRandom2), Times(Rgb(116, 98, 66), fRandom3));
	}
	pcModel->Box(4.4, 3.4, .9, 5.1, 3.9, 1.4, Rgb(186, 196, 188));
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBeds(CModels* pcModels)
{
	MakeFlowerBeds(pcModels);
	MakeDeadFlowerBed(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintRim(const SPoint& p, const SPoint& n)
{
	if (n.z > .5)
	{
		return Rgb(150, 162, 154);
	}
	return (PyMod(atan2(p.y - 8, p.x - 8), .52) < .06) ? Rgb(74, 90, 92) : Rgb(104, 118, 116);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintPool(const SPoint& p, const SPoint& n)
{
	return (Dice(p.x * .9 + p.y * .9, p.x * 2 - p.y * 2) > .84) ? Rgb(112, 176, 186) : Rgb(34, 74, 88);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintDryPool(const SPoint& p, const SPoint& n)
{
	return Times(Rgb(70, 72, 66), .75 + .5 * Dice(p.x * 1.6, p.y * 1.6, 5));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddFountainBasins(CSolids* pcParts, const CPaint& cPool)
{
	pcParts->Cylinder(2, 8, 8, 7.2, 0, 2.2, PaintRim, FK_Concrete);
	pcParts->Cylinder(2, 8, 8, 6.4, 2.15, 2.25, cPool);
	pcParts->Cone(2, 8, 8, 1.3, .9, 2, 6, Rgb(112, 128, 122), FK_ConcreteColumn);
	pcParts->Cone(2, 8, 8, 1.2, 3.3, 5.6, 6.6, [=](const SPoint& p, const SPoint& n) { return (n.z > .5) ? cPool.Get(p, n) : Rgb(96, 112, 110); }, FK_Concrete);
	pcParts->Cylinder(2, 8, 8, .7, 6.4, 8.6, Rgb(130, 146, 138), FK_ConcreteColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// With its water falling from one basin to the other, and lamps under it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWetFountain(CModels* pcModels)
{
	CModel*	pcModel;
	float64	a;
	int32	i;

	pcModel = pcModels->Add("fountain", 2, 2);
	AddFountainBasins(pcModel, PaintPool);
	pcModel->Ball(SPoint(8, 8, 8.8), .7, Rgb(190, 232, 234))->Keep();
	for (i = 0; i < 15; i++)
	{
		a = i * .42;
		pcModel->ThinWire(SPoint(8 + cos(a) * 3.2, 8 + sin(a) * 3.2, 6.4), SPoint(8 + cos(a) * 3.7, 8 + sin(a) * 3.7, 2.4), Rgb(176, 222, 226));
	}
	for (i = 0; i < 6; i++)
	{
		a = (i * 105) / 100.0;
		pcModel->Ball(SPoint(8 + cos(a) * 5.6, 8 + sin(a) * 5.6, 2.3), .35, Rgb(120, 226, 226))->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With weeds and rubbish in it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDryFountain(CModels* pcModels)
{
	const float64	afX[] = {4, 5, 10, 11.6, 9};
	const float64	afY[] = {9, 11, 12, 9, 4.4};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("dry fountain", 2, 2);
	AddFountainBasins(pcModel, PaintDryPool);
	for (i = 0; i < 5; i++)
	{
		pcModel->ThinWire(SPoint(afX[i], afY[i], 2.2), SPoint(afX[i] + .2, afY[i], 3.3), Rgb(92, 112, 74));
	}
	pcModel->Box(10, 9.6, 2.2, 11, 10.3, 2.8, Rgb(186, 92, 72));
	pcModel->Box(5.6, 9, 2.2, 6.3, 9.5, 2.7, Rgb(110, 150, 150));
	pcModel->Wire(SPoint(12.6, 12.4, 2.3), SPoint(13.4, 12.9, .3), Rgb(40, 50, 52), FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFountains(CModels* pcModels)
{
	MakeWetFountain(pcModels);
	MakeDryFountain(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeParkLamp(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("park lamp");
	pcModel->Cone(2, 4, 4, .9, .6, 0, 1, Rgb(84, 102, 100), FK_Pole);
	AddPole(pcModel, 4, 4, .8, 10.5, .28, Rgb(92, 112, 108));
	pcModel->Cylinder(2, 4, 4, .55, 10, 10.6, Rgb(120, 138, 130), FK_Pole);
	pcModel->Ball(SPoint(4, 4, 11.7), 1.25, Rgb(250, 232, 170), FK_FluorescentTube)->Keep();
	pcModel->Cone(2, 4, 4, 1.5, .4, 12.6, 13.4, Rgb(70, 88, 88), FK_Pole);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDeadParkLamp(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("dead park lamp");
	pcModel->Cone(2, 4, 4, .9, .6, 0, 1, Rgb(84, 96, 92), FK_Pole);
	AddPole(pcModel, 4, 4, .8, 10.5, .28, Rgb(92, 100, 94));
	pcModel->Cylinder(2, 4, 4, .55, 10, 10.6, Rgb(112, 122, 114), FK_Pole);
	pcModel->Dish(SPoint(4, 4, 11.5), 1.2, SPoint(-.4, -.2, -1), 105, Rgb(54, 66, 68), FK_Pole);
	pcModel->Wire(SPoint(4, 4, 10.6), SPoint(4.4, 4, 12.2), Rgb(120, 130, 124));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeReeds(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 z;}	asRows[] = {{2.4, 3, 4.4}, {4.8, 2.4, 5}, {5.6, 5, 4.2}, {3.6, 5.2, 4.8}};
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	float64			x;
	float64			y;
	float64			fRandom;
	float64			fRandom2;
	SPaint			sRandom;
	float64			fRandom3;
	float64			z;

	cRandom.Init(9);
	pcModel = pcModels->Add("reeds");
	for (i = 0; i < 34; i++)
	{
		x = cRandom.Uniform(1, 7);
		y = cRandom.Uniform(1.4, 6.6);
		fRandom = cRandom.Uniform(-.5, .5);
		fRandom2 = cRandom.Uniform(2.6, 5.6);
		sRandom = Choice(&cRandom, SPaints(Rgb(86, 124, 82), Rgb(112, 128, 76)));
		fRandom3 = cRandom.Uniform(.75, 1.2);
		pcModel->Wire(SPoint(x, y, 0), SPoint(x + fRandom, y, fRandom2), Times(sRandom, fRandom3), FK_Weed);
	}
	for (i = 0; i < 4; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		z = asRows[i].z;
		pcModel->Cylinder(2, x, y, .22, z, z + .9, Rgb(108, 74, 50));
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLilyPads(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 w; float64 k;}	asRows[] = {{2.4, 3, .9, 1}, {4.2, 4.6, 1.1, .85}, {5.8, 3, .8, 1.15}, {3, 5.8, .7, 1.05}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	w;
	float64	k;

	pcModel = pcModels->Add("lily pads");
	pcModel->Room(1, 1, 0, 7, 7, .6, FK_Weed);
	for (i = 0; i < 4; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		w = asRows[i].w;
		k = asRows[i].k;
		pcModel->Cylinder(2, x, y, w, .1, .22, Times(Rgb(72, 118, 84), k), FK_Weed);
	}
	pcModel->Ball(SPoint(4.2, 4.4, .5), .38, Rgb(232, 160, 192));
	pcModel->Ball(SPoint(5.7, 3, .5), .32, Rgb(236, 208, 216));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeParkBin(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("park bin");
	pcModel->Cylinder(2, 4, 4, 1.15, .3, 3.6, PaintBin, FK_Pole);
	pcModel->Cylinder(2, 4, 4, 1.3, 3.5, 3.9, Rgb(212, 142, 62));
	pcModel->Cylinder(2, 4, 4, .95, 3.7, 3.92, Rgb(24, 32, 34));
	pcModel->Box(3.3, 4.2, 3.8, 4.1, 4.7, 4.5, Rgb(196, 204, 196));
	pcModel->Wire(SPoint(4, 4, 0), SPoint(4, 4, .4), Rgb(60, 74, 74), FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBits(CModels* pcModels)
{
	MakeParkLamp(pcModels);
	MakeDeadParkLamp(pcModels);
	MakeReeds(pcModels);
	MakeLilyPads(pcModels);
	MakeParkBin(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// In parks, and trees along the streets.
//
//////////////////////////////////////////////////////////////////////////
void AddParkModels(CModels* pcModels)
{
	MakeStreetTrees(pcModels);
	MakeBeds(pcModels);
	MakeFountains(pcModels);
	MakeBits(pcModels);
}

