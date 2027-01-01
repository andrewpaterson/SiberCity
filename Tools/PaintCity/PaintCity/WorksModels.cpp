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


const SPaint	gsSheet = {150, 176, 176, false};
const SPaint	gsHot = {255, 138, 54, false};
const SPaint	gsBlue = {92, 160, 236, false};
const SPaint	gsLinen = {150, 178, 180, false};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPaint StripedPaint(const SPaint& sA, const SPaint& sB, float64 fEvery)
{
	return CPaint([=](const SPoint& p, const SPoint& n) { return (PyMod(p.x + p.y + p.z, fEvery) < fEvery / 2) ? sA : sB; });
}


//////////////////////////////////////////////////////////////////////////
//
// A front with a row of round gauges, lit, each with its needle.
//
//////////////////////////////////////////////////////////////////////////
static CPaint DialsPaint(float64 x0, float64 z0, int32 iNum, float64 fEvery, const SPaint& sBack, const SPaints& sColours = SPaints(gsAmber, gsGreen, gsCyan))
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		int32	i;
		float64	u;
		float64	v;

		if (n.y < .5)
		{
			return (n.z > .5) ? Times(sBack, 1.12) : sBack;
		}
		i = (int32)floor((p.x - x0) / fEvery);
		u = PyMod(p.x - x0, fEvery) - fEvery / 2;
		v = p.z - z0;
		if (!((0 <= i) && (i < iNum)) || (u * u + v * v > PySquare(fEvery * .4)))
		{
			return sBack;
		}
		if (u * u + v * v > PySquare(fEvery * .3))
		{
			return gsShopsChrome;
		}
		if ((fabs(u - v * ((i % 2 != 0) ? .7 : -.6)) < .1) && (v > -.1))
		{
			return Rgb(30, 36, 40);
		}
		return sColours.as[i % sColours.iNum];
	});
}


//////////////////////////////////////////////////////////////////////////
//
// Lit, with lines of what it says.
//
//////////////////////////////////////////////////////////////////////////
static void AddScreen(CSolids* pcParts, float64 x0, float64 y, float64 z0, float64 x1, float64 z1, const SPaint& sColour = gsGreenglow, const SPaint& sBack = Rgb(18, 44, 38), int32 iSeed = 1)
{
	CPythonRandom	cRandom;
	float64			afWide[20];
	int32			i;

	cRandom.Init((uint32)iSeed);
	for (i = 0; i < 20; i++)
	{
		afWide[i] = cRandom.Uniform(.3, .95);
	}
	cRandom.Kill();
	pcParts->Box(x0, y, z0, x1, y + .08, z1, [=](const SPoint& p, const SPoint& n)
	{
		return ((PyMod(p.z - z0, .5) < .24) && ((p.x - x0) / (x1 - x0) < afWide[(int32)((p.z - z0) / .5) % 20])) ? sColour : sBack;
	}, FK_ComputerTerminalDisplay)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLathe(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("lathe");
	pcModel->Box(0, .4, 0, 2, 3, 2.6, ShopsRibbedPaint(gsRig), FK_WorksPanel);
	pcModel->Box(5, .4, 0, 7, 3, 2.6, ShopsRibbedPaint(gsRig), FK_WorksPanel);
	pcModel->Box(0, .4, 2.6, 7, 3, 3.2, gsShopsChrome, FK_WorksPanel);
	pcModel->Box(0, .4, 3.2, 2.2, 2.8, 5.6, gsRig, FK_WorksPanel);
	pcModel->Cylinder(0, 1.7, 4.4, .8, 2.2, 2.8, gsShopsChrome, FK_WorksPanel);
	pcModel->Cylinder(0, 1.7, 4.4, .35, 2.8, 5.4, Rgb(196, 150, 92));
	pcModel->Box(5.4, 1, 3.2, 6.6, 2.4, 4.9, gsShopsGun, FK_WorksPanel);
	pcModel->Box(3.4, 1.6, 3.2, 4.6, 3.3, 3.9, gsBrushed, FK_WorksPanel);
	pcModel->Cylinder(1, 4, 3, .4, 3.3, 3.6, gsShopsChrome);
	pcModel->Box(.3, 2.8, 4.7, 1.9, 2.86, 5.3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .5) < .32) ? gsAmber : gsSlate; })->Keep();
	pcModel->Wire(SPoint(6.6, .8, 3.2), SPoint(6.6, .8, 7), gsShopsChrome, FK_Air, 2);
	pcModel->Wire(SPoint(6.6, .8, 7), SPoint(4.4, 1.6, 6.8), gsShopsChrome, FK_Air, 2);
	pcModel->Cylinder(2, 4.2, 1.7, .6, 6.2, 6.8, gsShopsGun);
	pcModel->Cylinder(2, 4.2, 1.7, .5, 6.1, 6.2, gsLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDrillPress(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("drill press");
	pcModel->Box(0, 0, 0, 3, 3, .6, gsShopsGun, FK_WorksPanel);
	pcModel->Cylinder(2, 1.5, .8, .45, .6, 7, gsShopsChrome, FK_Pole);
	pcModel->Box(.3, .6, 3, 2.7, 2.9, 3.5, gsBrushed, FK_WorksPanel);
	pcModel->Box(.4, 0, 6, 2.6, 2.8, 8.4, gsRig, FK_WorksPanel);
	pcModel->Cylinder(2, 1.5, 2, .3, 4.4, 6, gsShopsChrome);
	pcModel->Cylinder(2, 1.5, 2, .12, 3.6, 4.4, gsShopsChrome);
	pcModel->Wire(SPoint(2.6, 2, 6.8), SPoint(3.4, 2.4, 5.8), gsShopsChrome, FK_Air, 2);
	pcModel->Box(.8, 2.8, 7.2, 1.2, 2.86, 7.6, gsRed)->Keep();
	pcModel->Box(1.6, 2.8, 7.2, 2.2, 2.86, 7.6, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddStampingPress(CSolids* pcParts, float64 zRam)
{
	pcParts->Box(0, 0, 0, 6, 5, 1.6, StripedPaint(), FK_WorksPanel);
	pcParts->Box(0, 0, 1.6, 1.4, 4.6, 9, gsRig, FK_WorksPanel);
	pcParts->Box(4.6, 0, 1.6, 6, 4.6, 9, gsRig, FK_WorksPanel);
	pcParts->Box(1.4, 0, 1.6, 4.6, .6, 9, gsShopsGun, FK_WorksPanel);
	pcParts->Box(0, 0, 9, 6, 4.8, 11.4, ShopsRibbedPaint(gsRig), FK_WorksPanel);
	pcParts->Box(1.4, .8, 1.6, 4.6, 4.2, 2.8, gsBrushed, FK_WorksPanel);
	pcParts->Box(1.5, .8, zRam, 4.5, 4.2, zRam + 1.6, gsShopsChrome, FK_WorksPanel);
	pcParts->Cylinder(2, 2.2, 2.5, .4, zRam + 1.6, 9, gsShopsChrome);
	pcParts->Cylinder(2, 3.8, 2.5, .4, zRam + 1.6, 9, gsShopsChrome);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStampingPress(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("stamping press");
	AddStampingPress(pcModel, 5.4);
	pcModel->Box(1.9, 1.4, 2.8, 4.1, 3.6, 3, gsHot)->Keep();
	pcModel->Box(1, 4.8, 9.6, 5, 4.86, 10.8, LampsPaint(gsShopsGun, 1.2, 9.8, .55, .5, .7, 3))->Keep();
	pcModel->Box(5, 4.6, 3, 5.7, 4.66, 4.4, [](const SPoint& p, const SPoint& n) { return (p.z > 3.8) ? gsRed : gsGreen; })->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeConveyor(CModels* pcModels)
{
	const int32 aiX[] = {0, 1, 6, 7};
	const int32 aiY[] = {0, 3, 4};
	const float64 afX[] = {.6, 6.6};
	const float64 afY[] = {.6, 3.6};
	const struct {float64 x; SPaint sColour;}	asRows[] = {{.7, gsRig}, {3.4, gsBrushed}, {6, gsRig}};
	const struct {float64 x; SPaint sColour;}	asRows2[] = {{1.2, gsGreen}, {3.9, gsAmber}, {6.5, gsGreen}};
	CModel*	pcModel;
	int32	i;
	int32	x;
	int32	j;
	int32	y;
	float64	x2;
	float64	y2;
	SPaint	sColour;

	pcModel = pcModels->Add("conveyor", 1, 1, 2);
	pcModel->Room(0, 0, 2, 8, 5, 4, FK_CatwalkGrating);
	for (i = 0; i < 4; i++)
	{
		x = aiX[i];
		for (j = 0; j < 3; j++)
		{
			y = aiY[j];
			pcModel->Room(x, y, 0, x + 1, y + 1, 2, FK_CatwalkGrating);
		}
	}
	for (i = 0; i < 2; i++)
	{
		x2 = afX[i];
		for (j = 0; j < 2; j++)
		{
			y2 = afY[j];
			pcModel->Box(x2, y2, 0, x2 + .5, y2 + .5, 2.6, gsShopsGun, FK_CatwalkGrating);
		}
	}
	pcModel->Box(0, .3, 2.4, 8, 4.4, 3, gsWorksHazard, FK_CatwalkGrating);
	pcModel->Box(0, .7, 3, 8, 4, 3.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1) > .16) ? Rgb(40, 46, 50) : Rgb(84, 94, 96); }, FK_CatwalkGrating);
	for (i = 0; i < 3; i++)
	{
		x2 = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Box(x2, 1.4, 3.2, x2 + 1.7, 3.2, 4.5, sColour, FK_WorksPanel);
	}
	for (i = 0; i < 3; i++)
	{
		x2 = asRows2[i].x;
		sColour = asRows2[i].sColour;
		pcModel->Box(x2, 2, 4.5, x2 + .5, 2.5, 4.62, sColour)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAssemblyBench(CModels* pcModels)
{
	const float64	afX[] = {0, 6.7};
	const SPaint	asColours[] = {gsRig, Rgb(150, 84, 58), gsRig, gsWorksHazard, gsRig, Rgb(150, 84, 58)};
	CModel*			pcModel;
	int32			i;
	float64			x;
	SPaint			sColour;
	int32			j;

	pcModel = pcModels->Add("assembly bench");
	pcModel->Box(0, .3, 3, 7, 4, 3.5, gsBrushed, FK_Desk);
	AddLegs(pcModel, 0, .3, 7, 4, 3, gsShopsGun, FK_Desk);
	pcModel->Box(.4, .6, .8, 6.6, 3.6, 1.1, gsShopsGun, FK_Desk);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .3, 3.5, x + .3, .6, 7.6, gsShopsGun, FK_Desk);
	}
	pcModel->Box(0, .3, 5.4, 7, 1.4, 5.6, gsShopsGun, FK_Shelf);
	for (i = 0; i < 6; i++)
	{
		sColour = asColours[i];
		pcModel->Box(.5 + i * 1.1, .5, 5.6, 1.3 + i * 1.1, 1.3, 6.3, sColour, FK_CardboardBox);
	}
	pcModel->Box(.2, .7, 7.4, 6.8, 1.2, 7.7, gsIce, FK_FluorescentTube)->Keep();
	pcModel->Box(1, 1.8, 3.5, 3.2, 3.4, 4.1, Rgb(48, 84, 66));
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Box(1.2 + i * .5, 2 + j * .5, 4.1, 1.5 + i * .5, 2.3 + j * .5, 4.3, gsShopsChrome);
		}
	}
	pcModel->Box(4.4, 1.8, 3.5, 6, 3, 4.5, gsShopsGun);
	pcModel->Box(4.6, 3, 3.7, 5.8, 3.06, 4.3, gsGreenglow)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeControlCabinet(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("control cabinet");
	pcModel->Box(0, 0, 0, 6, 2.2, 8.6, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.x, 3) < .15)) ? Times(gsShopsGun, .6) : gsShopsGun; }, FK_FuseBox);
	pcModel->Box(.4, 2.2, 5, 2.6, 2.26, 8, DialsPaint(.4, 7, 2, 1.1, gsSlate))->Keep();
	pcModel->Box(.4, 2.2, 4.2, 2.6, 2.26, 6, LampsPaint(gsSlate, .5, 4.3, .5, .5, .7, 5))->Keep();
	pcModel->Box(3.4, 2.2, 5.6, 5.6, 2.26, 8, [](const SPoint& p, const SPoint& n) { return (fabs(p.z - 6.8 - .6 * sin(p.x * 3)) < .13) ? gsCyan : Rgb(20, 40, 48); })->Keep();
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(3.5 + i * .8, 2.2, 3.4, 3.9 + i * .8, 2.6, 4.6, gsShopsChrome, FK_KnifeSwitch);
	}
	pcModel->Box(0, 0, 8.6, 6, 2.2, 8.9, gsShopsChrome, FK_FuseBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRobotArm(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("robot arm");
	pcModel->Cylinder(2, 3, 3, 2.4, 0, .8, StripedPaint(), FK_WorksPanel);
	pcModel->Cylinder(2, 3, 3, 1.5, .8, 2.6, gsShopsGun, FK_WorksPanel);
	pcModel->Box(2.2, 2.2, 2.6, 3.8, 3.8, 6.4, Rgb(196, 108, 50), FK_WorksPanel);
	pcModel->Ball(SPoint(3, 3, 6.8), 1.1, gsShopsGun, FK_WorksPanel);
	pcModel->Box(2.5, 3, 6.4, 3.5, 6.6, 7.4, Rgb(196, 108, 50), FK_WorksPanel);
	pcModel->Ball(SPoint(3, 6.4, 6.6), .7, gsShopsGun);
	pcModel->Box(2.7, 6.1, 4.4, 3.3, 6.7, 6.4, gsShopsChrome);
	pcModel->Ball(SPoint(3, 6.4, 4.2), .35, Rgb(190, 230, 255))->Keep();
	pcModel->Wire(SPoint(2.2, 2.4, 3), SPoint(2.4, 5, 7.6), Rgb(196, 60, 52), FK_Air, 2);
	pcModel->Box(2.5, 3.8, 3.6, 3.5, 3.86, 4.2, gsCyan)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeToolBoard(CModels* pcModels)
{
	const SPaint	asColours[] = {gsRed, gsShopsChrome, gsWorksHazard, gsShopsChrome, gsRed, gsCyan, gsShopsChrome};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;

	pcModel = pcModels->Add("tool board");
	pcModel->Box(0, 0, 2.6, 7, .4, 8, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.x, .7) < .12) && (PyMod(p.z, .7) < .12)) ? gsSlate : gsShopsGun; }, FK_Shelf);
	pcModel->Box(0, 0, 0, 7, 2, 2.6, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.z, .85) < .12)) ? Times(gsVinyl, .7) : gsVinyl; }, FK_FilingCabinet);
	for (i = 0; i < 7; i++)
	{
		pcModel->Box(.5 + i * .9, .4, 4.2, .75 + i * .9, .6, 7 - i % 3 * .6, gsShopsChrome);
	}
	for (i = 0; i < 7; i++)
	{
		sColour = asColours[i];
		pcModel->Box(.35 + i * .9, .4, 6.6 - i % 3 * .6, .95 + i * .9, .65, 7.2 - i % 3 * .6, sColour);
	}
	pcModel->Box(.2, .2, 8, 6.8, .8, 8.3, gsLamp, FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePartsBins(CModels* pcModels)
{
	const struct {SPaint sColour; SPaint sD;}	asRows[] = {{gsRig, gsShopsChrome}, {gsWorksHazard, gsSlate}, {Rgb(150, 84, 58), gsBrushed}};
	CModel*	pcModel;
	int32	i;
	int32	j;
	SPaint	sColour;
	SPaint	sD;

	pcModel = pcModels->Add("parts bins");
	pcModel->Box(0, 0, 0, 6.6, .4, 7, gsShopsGun, FK_Shelf);
	for (i = 0; i < 5; i++)
	{
		for (j = 0; j < 4; j++)
		{
			sColour = asRows[(i * 2 + j) % 3].sColour;
			sD = asRows[(i * 2 + j) % 3].sD;
			pcModel->Box(.2 + i * 1.3, .4, .3 + j * 1.7, 1.3 + i * 1.3, 2.4 - j * .3, 1.5 + j * 1.7, sColour, FK_CardboardBox);
			pcModel->Box(.35 + i * 1.3, .6, 1.3 + j * 1.7, 1.15 + i * 1.3, 2.2 - j * .3, 1.55 + j * 1.7, sD);
		}
	}
	pcModel->Box(2.6, .4, 7, 4, .5, 7.5, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .45) < .3) ? gsGreenglow : Rgb(18, 44, 38); })->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFurnace(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("furnace");
	pcModel->TakeTiesByPlace();
	pcModel->Box(0, 0, 0, 7, 5.6, 7, [](const SPoint& p, const SPoint& n)
	{
		return ((PyMod(p.z, 2.3) < .16) || ((n.y > .5) && (PyMod(p.x, 3.5) < .16))) ? Times(gsShopsGun, .62) : gsShopsGun;
	}, FK_WorksPanel);
	pcModel->Box(1.4, 5.6, 1.6, 5.6, 6, 5, gsShopsChrome, FK_WorksPanel);
	pcModel->Box(1.9, 6, 2, 5.1, 6.06, 4.6, [](const SPoint& p, const SPoint& n)
	{
		if (PySquare(p.x - 3.5) + PySquare(p.z - 2.6) < 1.2)
		{
			return Rgb(255, 226, 130);
		}
		return (p.z < 4) ? gsHot : Rgb(190, 70, 34);
	}, FK_FireInAnOilDrum)->Keep();
	pcModel->Cylinder(2, 2, 2, 1, 7, 12, gsBrushed, FK_CoolingPipe);
	pcModel->Cylinder(2, 5, 2, .7, 7, 10, gsBrushed, FK_CoolingPipe);
	pcModel->Box(0, 0, 7, 7, 5.6, 7.4, StripedPaint(), FK_WorksPanel);
	pcModel->Box(.4, 5.6, 5.6, 6.6, 5.66, 6.6, DialsPaint(.4, 6.1, 5, 1.24, gsShopsGun, SPaints(gsAmber, gsRed)))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWeldingScreen(CModels* pcModels)
{
	const float64	afX[] = {.2, 6.5};
	const float64	afX2[] = {0, 6.7};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("welding screen");
	pcModel->Box(0, 0, .6, 7, .3, 7, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.4) > .2) ? Rgb(150, 62, 40) : Rgb(96, 40, 32); }, FK_WorksPanel);
	pcModel->Box(0, 0, 7, 7, .4, 7.3, gsShopsChrome, FK_Pole);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + .3, 1.6, .3, gsShopsGun, FK_Pole);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x, 0, 0, x + .3, .3, 7, gsShopsChrome, FK_Pole);
	}
	pcModel->Cylinder(2, 5.4, 1.4, .7, 0, 4.4, gsRig, FK_HalonCylinder);
	pcModel->Cylinder(2, 5.4, 1.4, .3, 4.4, 5, gsShopsChrome);
	pcModel->Box(1.4, .3, 3.4, 3.4, .36, 5.2, [](const SPoint& p, const SPoint& n) { return (fabs(p.x - 2.4) + fabs(p.z - 4.3) < .7) ? Rgb(120, 200, 255) : Rgb(34, 40, 48); })->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMaking(CModels* pcModels)
{
	MakeLathe(pcModels);
	MakeDrillPress(pcModels);
	MakeStampingPress(pcModels);
	MakeConveyor(pcModels);
	MakeAssemblyBench(pcModels);
	MakeControlCabinet(pcModels);
	MakeRobotArm(pcModels);
	MakeToolBoard(pcModels);
	MakePartsBins(pcModels);
	MakeFurnace(pcModels);
	MakeWeldingScreen(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeForklift(CModels* pcModels)
{
	const float64	afX[] = {.2, 4.1};
	const float64	afY[] = {.9, 3.2};
	const float64	afX2[] = {.9, 4.1};
	const float64	afY2[] = {.4, 3.2};
	const float64	afX3[] = {1.2, 3.4};
	const float64	afX4[] = {1.2, 3.3};
	const float64	afX5[] = {.8, 3.6};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("forklift");
	pcModel->Room(1, 3, 0, 4, 7, 1, FK_SteelGirder);
	pcModel->Box(.6, 0, .5, 4.4, 3.4, 2.8, gsWorksHazard, FK_CarBody);
	pcModel->Box(.6, 0, 2.8, 4.4, 1.2, 3.6, gsWorksHazard, FK_CarBody);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Cylinder(0, y, .8, .8, x, x + .7, gsBlack, FK_Wheel);
		}
	}
	pcModel->Box(1.6, 1.4, 2.8, 3.4, 2.8, 3.3, gsSlate, FK_SwivelChair);
	pcModel->Box(1.6, 1.2, 3.3, 3.4, 1.5, 4.8, gsSlate, FK_SwivelChair);
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		for (j = 0; j < 2; j++)
		{
			y = afY2[j];
			pcModel->Wire(SPoint(x, y, 2.8), SPoint(x, y, 7), gsShopsGun, FK_Air, 2);
		}
	}
	pcModel->Box(.6, .2, 7, 4.4, 3.4, 7.3, gsShopsGun, FK_CarBody);
	for (i = 0; i < 2; i++)
	{
		x = afX3[i];
		pcModel->Box(x, 3.6, .3, x + .4, 4, 8.6, gsShopsChrome, FK_SteelGirder);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX4[i];
		pcModel->Box(x, 4, .3, x + .5, 6.8, .6, gsShopsChrome, FK_SteelGirder);
	}
	pcModel->Box(1, 3.8, .3, 4, 4.1, 2.6, gsShopsGun, FK_SteelGirder);
	pcModel->Ball(SPoint(2.5, 1.8, 7.7), .45, gsHot, FK_WarningBeacon)->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX5[i];
		pcModel->Box(x, 3.4, 2, x + .6, 3.5, 2.6, gsLamp, FK_Headlight)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePalletRack(CModels* pcModels)
{
	const float64 afX[] = {0, 7.4};
	const float64 afY[] = {0, 3.4};
	const float64 afY2[] = {0, 3.4};
	const struct {SPaint sColour; float64 h;}	asRows[] = {{gsRig, 2.4}, {gsBrushed, 1.8}, {Rgb(74, 91, 95), 2.6}, {gsShopsGun, 2.2}, {gsRig, 1.6}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	int32	j;
	float64	y;
	SPaint	sColour;
	float64	h;

	pcModel = pcModels->Add("pallet rack", 1, 1, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 0, x + .35, y + .35, 11, Rgb(74, 108, 128), FK_SteelGirder);
		}
	}
	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 2; j++)
		{
			y = afY2[j];
			pcModel->Box(0, y, 3.5 * i + .2, 7.75, y + .35, 3.5 * i + .7, Rgb(206, 110, 50), FK_SteelGirder);
		}
	}
	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 2; j++)
		{
			sColour = asRows[(i * 2 + j * 3) % 5].sColour;
			h = asRows[(i * 2 + j * 3) % 5].h;
			pcModel->Box(.6 + j * 3.5, .4, 3.5 * i + .7, 3.6 + j * 3.5, 3.4, 3.5 * i + .7 + h, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.x + p.y, 1.5) < .16) ? Times(sColour, .7) : sColour; }, FK_CardboardBox);
			pcModel->Box(1 + j * 3.5, 3.4, 3.5 * i + 1.1, 1.6 + j * 3.5, 3.46, 3.5 * i + 1.6, gsHomesPaper)->Keep();
		}
	}
	pcModel->Box(3.3, 3.75, 7.3, 4.5, 3.8, 7.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .4) < .28) ? gsAmber : gsSlate; })->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWrappedPallet(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wrapped pallet", 1, 1, 1);
	pcModel->Box(0, 0, 0, 6, 6, .8, [](const SPoint& p, const SPoint& n) { return ((n.z < .5) && ((.25 < p.z) && (p.z < .6)) && (PyMod(p.x + p.y, 2) < 1.4)) ? gsDark : gsBrushed; }, FK_CardboardBox);
	pcModel->Box(.3, .3, .8, 5.7, 5.7, 4.8, [](const SPoint& p, const SPoint& n)
	{
		if ((PyMod(p.z, 1.35) < .12) || (PyMod(p.x + p.y, 1.8) < .12))
		{
			return Times(gsSheet, .8);
		}
		return Times(gsSheet, .95 + .1 * sin(p.x * 2 + p.z));
	}, FK_CardboardBox);
	pcModel->Box(.3, .3, 4.8, 3, 5.7, 6.1, gsSheet, FK_CardboardBox);
	pcModel->Box(1, 5.7, 2.6, 2.4, 5.76, 3.6, gsHomesPaper)->Keep();
	pcModel->Box(3.6, 5.7, 2.4, 4.6, 5.76, 2.9, gsRed)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFloorScales(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("floor scales");
	pcModel->Box(0, 1.4, 0, 6, 6.4, .6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) && ((.4 < p.x) && (p.x < 5.6)) && ((1.8 < p.y) && (p.y < 6)))
		{
			return gsShopsChrome;
		}
		return StripedPaint().Get(p, n);
	}, FK_WorksPanel);
	pcModel->Box(2.6, .4, 0, 3.4, 1, 6, gsShopsGun, FK_Pole);
	pcModel->Box(1.2, .2, 6, 4.8, 1.2, 8.2, gsSlate, FK_SevenSegmentLEDDisplay);
	pcModel->Box(1.5, 1.2, 6.5, 4.5, 1.26, 7.7, [](const SPoint& p, const SPoint& n)
	{
		if ((PyMod(p.x, .75) < .5) && ((PyMod(p.z, .6) < .2) || (PyMod(p.x, .75) < .16)))
		{
			return Rgb(255, 96, 70);
		}
		return Rgb(52, 20, 20);
	})->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSteelDrums(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 z; SPaint sColour;}	asRows[] =
	{
		{1.5, 1.5, 0, gsRig},
		{4.6, 1.5, 0, Rgb(150, 84, 58)},
		{1.5, 4.6, 0, gsWorksHazard},
		{4.6, 4.6, 0, gsRig},
		{3, 2.4, 3.6, gsRig},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	z;
	SPaint	sColour;

	pcModel = pcModels->Add("steel drums", 1, 1, 1);
	for (i = 0; i < 5; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		z = asRows[i].z;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, y, 1.4, z, z + 3.6, [=](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && (PyMod(p.z, 1.2) < .16)) ? Times(sColour, .62) : sColour; }, FK_HalonCylinder);
	}
	pcModel->Box(2.4, 3.8, 5, 3.6, 3.86, 6, StripedPaint(gsHot, gsDark, .8))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDispatchDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("dispatch desk");
	AddShopsCounter(pcModel, 7, .8, 4, 3.8, gsShopsGun, gsHot);
	pcModel->Box(.6, 1, 3.8, 3.2, 2.6, 6, gsSlate, FK_ComputerTerminalDisplay);
	AddScreen(pcModel, .8, 2.6, 4.2, 3, 5.7, gsAmber, Rgb(44, 30, 18), 4);
	AddPapers(pcModel, 4, 1.6, 3.8, 5, 4);
	pcModel->Box(5.8, 1.2, 3.8, 6.6, 2.4, 5, gsRed, FK_Phone);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStoring(CModels* pcModels)
{
	MakeForklift(pcModels);
	MakePalletRack(pcModels);
	MakeWrappedPallet(pcModels);
	MakeFloorScales(pcModels);
	MakeSteelDrums(pcModels);
	MakeDispatchDesk(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// Its floor and its four posts, with the arms at iArms over the floor.  A lamp on a post is lit while they're up.
//
//////////////////////////////////////////////////////////////////////////
static CModel* MakeLiftPosts(CModels* pcModels, const char* szName, float64 fArms)
{
	const int32	aiX[] = {4, 10};
	const int32	aiY[] = {0, 6};
	CModel*		pcModel;
	int32		i;
	int32		j;
	int32		x;
	int32		y;

	pcModel = pcModels->Add(szName, 2);
	pcModel->TakeTiesByPlace();
	pcModel->Box(0, 0, 0, 15, 7, .3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 2) < .14) ? Times(gsShopsGun, .8) : gsShopsGun; }, FK_SteelRoadPlate);
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		for (j = 0; j < 2; j++)
		{
			y = aiY[j];
			pcModel->Box(x, y, 0, x + 1, y + 1, 11, gsWorksHazard, FK_SteelGirder);
			pcModel->Box(x, y, fArms, x + 1, y + 1.6, fArms + .6, gsShopsChrome, FK_SteelGirder);
		}
	}
	return pcModel;
}


//////////////////////////////////////////////////////////////////////////
//
// On the arms, where a vehicle's wheels hang, and the lamps at its front.  What's used under it is on the floor.
//
//////////////////////////////////////////////////////////////////////////
static void AddLiftedWheels(CModel* pcModel)
{
	const float64	afX[] = {3.2, 11.8};
	const float64	afY[] = {1, 5.4};
	const float64	afY2[] = {1.7, 4.7};
	int32			i;
	int32			j;

	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Cylinder(1, afX[i], 5, 1.1, afY[j], afY[j] + .8, gsBlack, FK_Wheel);
		}
	}
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(13.9, afY2[i], 5.5, 14.05, afY2[i] + .8, 6, Rgb(255, 240, 190), FK_Headlight)->Keep();
	}
	pcModel->Box(10.2, 7, 2, 10.8, 7.06, 2.8, gsGreen)->Keep();
	pcModel->Cylinder(2, 7.5, 3.6, .6, .3, 1.8, gsWorksHazard, FK_HalonCylinder);
	pcModel->Box(7, 4.2, 1, 8, 4.3, 1.5, gsLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeVehicleLift(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = MakeLiftPosts(pcModels, "vehicle lift", 4.4);
	pcModel->Box(1, 1.4, 5, 14, 5.8, 6.4, Rgb(70, 108, 114), FK_CarBody);
	pcModel->Box(3.6, 1.7, 6.4, 11, 5.5, 8, [](const SPoint& p, const SPoint& n)
	{
		return ((n.z < .5) && ((6.7 < p.z) && (p.z < 7.8)) && (PyMod(p.x, 3.6) > .4)) ? Rgb(32, 44, 52) : Rgb(70, 108, 114);
	}, FK_CarBody);
	AddLiftedWheels(pcModel);
}


//////////////////////////////////////////////////////////////////////////
//
// With a van on it, and with nothing on it and its arms down.
//
//////////////////////////////////////////////////////////////////////////
static void MakeOtherLifts(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = MakeLiftPosts(pcModels, "vehicle lift van", 4.4);
	pcModel->Box(1, 1.4, 5, 14, 5.8, 6.6, Rgb(104, 82, 58), FK_CarBody);
	pcModel->Box(1, 1.5, 6.6, 12.6, 5.7, 9.4, [](const SPoint& p, const SPoint& n)
	{
		if ((n.x > .5) && (7 < p.z) && (p.z < 8.9))
		{
			return Rgb(32, 44, 52);
		}
		return ((n.z < .5) && (7 < p.z) && (p.z < 8.6) && (p.x > 9.8) && (p.x < 12.2)) ? Rgb(32, 44, 52) : ((PyMod(p.x, 3) < .16) ? Rgb(82, 64, 46) : Rgb(104, 82, 58));
	}, FK_CarBody);
	AddLiftedWheels(pcModel);

	pcModel = MakeLiftPosts(pcModels, "vehicle lift empty", .4);
	pcModel->Box(10.2, 7, 2, 10.8, 7.06, 2.8, gsShopsGun)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFuelPump(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("fuel pump");
	pcModel->Box(0, 0, 0, 3.4, 2.4, .5, gsBrushed, FK_PetrolPump);
	pcModel->Box(.2, .2, .5, 3.2, 2.2, 6, Rgb(170, 60, 48), FK_PetrolPump);
	pcModel->Box(.2, .2, 6, 3.2, 2.2, 7.6, gsSlate, FK_PetrolPump);
	pcModel->Box(.5, 2.2, 6.2, 2.9, 2.26, 7.3, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.z, .55) < .36) && (PyMod(p.x, .5) < .34)) ? gsAmber : Rgb(54, 34, 20); })->Keep();
	pcModel->Box(.6, 2.2, 4, 2.8, 2.26, 5.4, Rgb(240, 230, 190))->Keep();
	pcModel->Wire(SPoint(3.2, 1, 5), SPoint(4, 1.4, 2), gsBlack, FK_Air, 2);
	pcModel->Wire(SPoint(4, 1.4, 2), SPoint(3.3, 1.6, 3.4), gsBlack, FK_Air, 2);
	pcModel->Box(3.2, 1.2, 3.2, 3.6, 1.8, 4.4, gsShopsChrome);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAirCompressor(CModels* pcModels)
{
	const float64	afX[] = {.8, 4.8};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("air compressor");
	pcModel->TakeTiesByPlace();
	pcModel->Cylinder(0, 1.6, 1.9, 1.3, 0, 6, gsRig, FK_HalonCylinder);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .4, 0, x + .5, 2.8, .8, gsShopsGun, FK_HalonCylinder);
	}
	pcModel->Box(1, .6, 3.2, 3.6, 2.6, 5, gsShopsGun, FK_Generator);
	pcModel->Cylinder(0, 1.6, 4.2, .9, 3.7, 4.2, gsShopsChrome, FK_Generator);
	pcModel->Box(4.4, 1, 3.2, 5.4, 2.2, 4.4, gsSlate);
	pcModel->Cylinder(1, 4.9, 3.9, .45, 2.2, 2.3, Rgb(240, 226, 170))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMending(CModels* pcModels)
{
	MakeVehicleLift(pcModels);
	MakeOtherLifts(pcModels);
	MakeFuelPump(pcModels);
	MakeAirCompressor(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChargeDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("charge desk");
	AddShopsCounter(pcModel, 7, .4, 4, 4.8, gsSlate, gsBlue, gsShopsGun);
	pcModel->Box(.4, 1, 4.8, 2.8, 2.6, 6.9, gsShopsGun, FK_ComputerTerminalDisplay);
	AddScreen(pcModel, .6, 2.6, 5.1, 2.6, 6.6, gsBlue, Rgb(18, 30, 48), 6);
	pcModel->Box(3.6, 1.6, 4.8, 5.4, 3, 5, Rgb(150, 60, 50));
	AddPapers(pcModel, 3.8, 1.6, 5, 8, 2);
	pcModel->ThinWire(SPoint(6.2, 1.6, 4.8), SPoint(6.2, 1.6, 6.8), gsShopsChrome, FK_Air, 2);
	pcModel->Ball(SPoint(6.2, 1.6, 7), .4, gsShopsGun);
	pcModel->Box(1.6, 4, 2, 5.4, 4.06, 3.4, [](const SPoint& p, const SPoint& n)
	{
		return ((fabs(p.x - 3.5) + fabs(p.z - 2.7) < .8) || (fabs(p.z - 2.7) < .14)) ? Rgb(110, 170, 240) : Rgb(30, 42, 62);
	}, FK_BacklitSignBox)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRadioConsole(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;
	int32	j;

	pcModel = pcModels->Add("radio console");
	pcModel->Box(0, 0, 0, 7, 3.6, 3.2, ShopsRibbedPaint(gsShopsGun), FK_RadioSet);
	pcModel->Box(0, 0, 3.2, 7, 1.6, 7.4, gsSlate, FK_RadioSet);
	pcModel->Box(.3, 1.6, 5.4, 3.3, 1.66, 7.1, [](const SPoint& p, const SPoint& n)
	{
		if ((PyMod(p.x, .75) < .1) || (PyMod(p.z, .55) < .1))
		{
			return Rgb(52, 74, 60);
		}
		return (PyRemainder((int32)(p.x / .75) * 3 + (int32)(p.z / .55) * 5, 7) == 0) ? Rgb(240, 90, 70) : Rgb(24, 40, 36);
	}, FK_MonitorBank)->Keep();
	pcModel->Box(3.7, 1.6, 4, 6.7, 1.66, 7, LampsPaint(gsSlate, 3.8, 4.1, .5, .5, .6, 9))->Keep();
	pcModel->Box(.3, 1.6, 3.6, 3.3, 1.66, 5, DialsPaint(.3, 4.3, 3, 1, gsSlate, SPaints(gsAmber)))->Keep();
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Box(.6 + i * .6, 2 + j * .5, 3.2, 1 + i * .6, 2.3 + j * .5, 3.4, Rgb(170, 178, 170));
		}
	}
	pcModel->ThinWire(SPoint(5.8, 2.4, 3.2), SPoint(5.2, 2.8, 4.8), gsShopsChrome, FK_Air, 2);
	pcModel->Ball(SPoint(5.1, 2.9, 5), .3, gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCellBunk(CModels* pcModels)
{
	const int32		aiX[] = {BED_BACK, BED_END - 1};
	const float64	afX[] = {BED_BACK + .4, BED_END - .8};
	CModel*			pcModel;
	int32			i;
	int32			x;
	float64			x2;

	pcModel = pcModels->Add("cell bunk", 2);
	pcModel->Room(BED_BACK, 0, 1, BED_END, 3, 2, FK_Bunk);
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		pcModel->Room(x, 0, 0, x + 1, 3, 1, FK_Bunk);
	}
	pcModel->Box(BED_BACK, 0, 1.4, BED_END, 3, 1.8, gsBrushed, FK_Bunk);
	pcModel->Box(BED_BACK + .1, .1, 1.8, BED_END - .1, 2.9, 2.2, Rgb(72, 82, 78), FK_Bunk);
	pcModel->Box(BED_BACK + .2, .4, 2.2, BED_BACK + 1.9, 2.6, 2.6, Rgb(112, 122, 112), FK_Bunk);
	for (i = 0; i < 2; i++)
	{
		x2 = afX[i];
		pcModel->Box(x2, 0, 0, x2 + .4, 3, 1.4, gsShopsGun, FK_Bunk);
	}
	pcModel->Box(BED_END - 1.6, 3, 1.4, BED_END - .6, 3.06, 1.75, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSteelToilet(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("steel toilet");
	pcModel->Box(0, 0, 0, 2.6, 1, 5, gsBrushed, FK_Toilet);
	pcModel->Box(.2, 0, 5, 2.4, 1.4, 5.4, gsShopsChrome, FK_Toilet);
	pcModel->Cylinder(2, 1.3, 1.8, 1.1, 0, 1.8, gsBrushed, FK_Toilet);
	pcModel->Cylinder(2, 1.3, 1.8, .7, 1.8, 1.84, gsDark);
	pcModel->Box(1.1, 1, 4, 1.5, 1.06, 4.4, gsRed)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeEvidenceCage(CModels* pcModels)
{
	const SPaint	asColours[] = {gsHomesPaper, Rgb(150, 84, 58), gsRig, gsSheet};
	const int32		aiZ[] = {0, 4, 8};
	CModel*			pcModel;
	int32			i;
	int32			j;
	SPaint			sColour;
	int32			z;

	pcModel = pcModels->Add("evidence cage");
	pcModel->Box(0, 0, 0, 7, .4, 8, gsShopsGun, FK_Shelf);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(0, .4, i * 2, 7, 2.6, i * 2 + .25, gsShopsGun, FK_Shelf);
		for (j = 0; j < 6; j++)
		{
			sColour = asColours[(i + j * 3) % 4];
			pcModel->Box(.4 + j * 1.1, .7, i * 2 + .25, 1.3 + j * 1.1, 2.2, i * 2 + .8 + (i * 3 + j * 2) % 4 * .25, sColour, FK_CardboardBox);
		}
	}
	for (i = 0; i < 9; i++)
	{
		pcModel->Wire(SPoint(.2 + i * .82, 2.9, 0), SPoint(.2 + i * .82, 2.9, 8), gsShopsChrome, FK_SecurityGrille);
	}
	for (i = 0; i < 3; i++)
	{
		z = aiZ[i];
		pcModel->Box(0, 2.7, z, 7, 3.1, z + .3, gsShopsChrome, FK_SecurityGrille);
	}
	pcModel->Room(0, 2.6, 0, 7, 3.1, 8.3, FK_SecurityGrille);
	pcModel->Box(5.4, 2.9, 3.4, 6.6, 3.4, 5, gsSlate, FK_KeypadLock);
	pcModel->Box(5.6, 3.4, 4.2, 6.4, 3.46, 4.7, gsRed)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRiotRack(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("riot rack");
	pcModel->Box(0, 0, 0, 7, .4, 8, gsSlate, FK_Locker);
	pcModel->Box(0, .4, 0, 7, 2, .6, gsShopsGun, FK_Locker);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(.3 + i * 1.75, .8, .6, 1.7 + i * 1.75, 1.1, 4.6, [=](const SPoint& p, const SPoint& n)
		{
			return ((fabs(p.x - 1 - i * 1.75) < .55) && ((1.4 < p.z) && (p.z < 4.2))) ? Rgb(76, 104, 118) : Rgb(36, 48, 60);
		}, FK_Locker);
		pcModel->Ball(SPoint(1 + i * 1.75, 1.2, 6.1), .75, Rgb(36, 46, 58), FK_Locker);
		pcModel->Box(.55 + i * 1.75, 1.75, 5.8, 1.45 + i * 1.75, 1.95, 6.3, gsBlue)->Keep();
	}
	pcModel->Box(0, .4, 5, 7, 1.8, 5.3, gsShopsGun, FK_Locker);
	pcModel->Box(0, 0, 7.6, 7, 1.6, 8, gsShopsGun, FK_Locker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeInterviewTable(CModels* pcModels)
{
	const float64	afX[] = {2.1, 3.1};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("interview table", 1, 1, 2);
	pcModel->Room(0, 0, 2, 6, 4, 3, FK_Desk);
	pcModel->Box(0, 0, 2.8, 6, 4, 3.2, gsBrushed, FK_Desk);
	pcModel->Box(2.4, 1.4, 0, 3.6, 2.6, 2.8, gsShopsGun, FK_Desk);
	pcModel->Box(1.6, 1.2, 3.2, 3.6, 2.6, 4, gsSlate, FK_ReelTapeRecorder);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 1.9, .4, 4, 4.1, gsShopsChrome);
	}
	pcModel->Box(3.6, 1.6, 3.4, 3.66, 2.2, 3.8, gsRed)->Keep();
	pcModel->Box(4.6, 1.8, 3.2, 5.2, 2.4, 3.4, gsShopsChrome);
	pcModel->Wire(SPoint(4.9, 2.1, 3.4), SPoint(4.6, 1.8, 5.8), gsShopsChrome, FK_Air, 2);
	pcModel->Cylinder(2, 4.4, 1.8, .6, 5.6, 6, gsShopsGun);
	pcModel->Cylinder(2, 4.4, 1.8, .5, 5.5, 5.6, Rgb(250, 246, 220))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWantedScreen(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;
	int32	j;

	pcModel = pcModels->Add("wanted screen");
	pcModel->Box(0, 0, 2.6, 7, .6, 8.2, gsSlate, FK_WallOfCRTs);
	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Box(.3 + i * 2.2, .6, 5.6 - j * 2.6, 2.2 + i * 2.2, .66, 7.9 - j * 2.6, [=](const SPoint& p, const SPoint& n)
			{
				if (PySquare(p.x - 1.25 - i * 2.2) + PySquare(p.z - 7 + j * 2.6) < .28)
				{
					return Rgb(236, 180, 130);
				}
				if ((p.z < 6.4 - j * 2.6) && (fabs(p.x - 1.25 - i * 2.2) < .65))
				{
					return Rgb(120, 150, 190);
				}
				return ((i + j * 2) % 3 == 0) ? Rgb(60, 30, 34) : Rgb(28, 44, 60);
			}, FK_WallOfCRTs)->Keep();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePolice(CModels* pcModels)
{
	MakeChargeDesk(pcModels);
	MakeRadioConsole(pcModels);
	MakeCellBunk(pcModels);
	MakeSteelToilet(pcModels);
	MakeEvidenceCage(pcModels);
	MakeRiotRack(pcModels);
	MakeInterviewTable(pcModels);
	MakeWantedScreen(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHospitalBed(CModels* pcModels)
{
	const float64	afX[] = {.05, 3.55};
	const float64	afX2[] = {.4, 3.2};
	const float64	afY[] = {BED_BACK + .5, BED_END - .4};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("hospital bed", 1, 2);
	pcModel->Box(0, BED_BACK, 1.6, 3.6, BED_END, 2, gsShopsChrome, FK_Bunk);
	pcModel->Box(.1, BED_BACK + .1, 2, 3.5, BED_END - .1, 2.8, [](const SPoint& p, const SPoint& n)
	{
		if (p.y < BED_BACK + 3.2)
		{
			return gsLinen;
		}
		return (PyMod(p.y, 1.7) > .14) ? Rgb(74, 126, 130) : Rgb(56, 98, 104);
	}, FK_Bunk);
	pcModel->Box(.5, BED_BACK + .3, 2.8, 3.1, BED_BACK + 2, 3.3, Rgb(186, 200, 196), FK_Bunk);
	pcModel->Box(0, BED_BACK, 0, 3.6, BED_BACK + .3, 5, gsBrushed, FK_Bunk);
	pcModel->Box(0, BED_END - .2, 0, 3.6, BED_END, 3.6, gsBrushed, FK_Bunk);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Wire(SPoint(x, BED_BACK + 3, 3.6), SPoint(x, BED_BACK + 7, 3.6), gsShopsChrome, FK_Air, 2);
		pcModel->Wire(SPoint(x, BED_BACK + 3, 2), SPoint(x, BED_BACK + 3, 3.6), gsShopsChrome);
		pcModel->Wire(SPoint(x, BED_BACK + 7, 2), SPoint(x, BED_BACK + 7, 3.6), gsShopsChrome);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Cylinder(2, x, y, .3, 0, .6, gsBlack);
		}
	}
	pcModel->Box(1.2, BED_END, 2.4, 2.4, BED_END + .06, 3.2, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDripStand(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("drip stand", 1, 1, 2);
	pcModel->Cylinder(2, 1.2, 1.2, 1.1, 0, .3, gsShopsGun, FK_Pole);
	pcModel->Wire(SPoint(1.2, 1.2, .3), SPoint(1.2, 1.2, 7.6), gsShopsChrome, FK_Pole, 2);
	pcModel->Wire(SPoint(.4, 1.2, 7.4), SPoint(2, 1.2, 7.4), gsShopsChrome, FK_Air, 2);
	pcModel->Box(0, .9, 5.4, .8, 1.5, 7.2, Rgb(170, 220, 224));
	pcModel->Box(1.6, .9, 5.8, 2.4, 1.5, 7.2, Rgb(206, 92, 80));
	pcModel->Box(.5, .8, 3, 1.9, 2, 4.4, gsSlate, FK_MainframeCabinet);
	pcModel->Box(.7, 2, 3.6, 1.7, 2.06, 4.1, gsCyan)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWardScreen(CModels* pcModels)
{
	const float64	afX[] = {0, 6.7};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("ward screen", 1, 1, 2);
	pcModel->Room(0, 0, 0, 1, 2, 1, FK_Pole);
	pcModel->Room(6, 0, 0, 7, 2, 1, FK_Pole);
	pcModel->Room(0, 0, 1, 7, 1, 7, FK_Pole);
	pcModel->Box(0, 0, 6.8, 7, .4, 7.1, gsShopsChrome, FK_Pole);
	pcModel->Box(0, .1, 1, 7, .3, 6.8, [](const SPoint& p, const SPoint& n) { return Times(Rgb(96, 140, 142), .86 + .16 * sin(p.x * 4.4)); }, FK_Pole);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + .3, .4, 6.8, gsShopsChrome, FK_Pole);
		pcModel->Box(x, 0, 0, x + .3, 1.6, .3, gsShopsChrome, FK_Pole);
	}
	pcModel->Box(3, .3, 4.4, 4, .4, 5.4, [](const SPoint& p, const SPoint& n) { return ((fabs(p.x - 3.5) < .16) || (fabs(p.z - 4.9) < .16)) ? gsGreen : Rgb(206, 214, 206); })->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNursesStation(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("nurses station");
	AddShopsCounter(pcModel, 7, .4, 4, 4, gsRig, gsGreen);
	pcModel->Box(.4, .8, 4, 2.4, 2.2, 5.8, gsShopsGun, FK_ComputerTerminalDisplay);
	AddScreen(pcModel, .6, 2.2, 4.3, 2.2, 5.5, gsGreenglow, Rgb(18, 44, 38), 11);
	pcModel->Box(3, .8, 4, 6.6, 1.8, 5.8, gsSlate, FK_MonitorBank);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(3.2 + i * 1.15, 1.8, 4.4, 4.1 + i * 1.15, 1.86, 5.5, [=](const SPoint& p, const SPoint& n)
		{
			if (fabs(p.z - 4.9 - (((.35 < PyMod(p.x + i * .3, .9)) && (PyMod(p.x + i * .3, .9) < .5)) ? .35 : 0)) < .12)
			{
				return gsGreenglow;
			}
			return Rgb(18, 40, 40);
		}, FK_MonitorBank)->Keep();
	}
	AddPapers(pcModel, 3.4, 2.2, 4, 3, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOperatingTable(CModels* pcModels)
{
	const float64	afA[] = {.5, 2.6, 4.7};
	CModel*			pcModel;
	int32			i;
	float64			a;

	pcModel = pcModels->Add("operating table");
	pcModel->Box(2.4, 2.6, 0, 4.6, 4.4, .5, gsShopsGun, FK_Bunk);
	pcModel->Box(2.9, 3, .5, 4.1, 4, 2.6, gsShopsChrome, FK_Bunk);
	pcModel->Box(0, 2, 2.6, 7, 5, 3.3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 2.4) > .12) ? Rgb(78, 134, 132) : gsShopsChrome; }, FK_Bunk);
	pcModel->Box(.3, 2.6, 3.3, 1.5, 4.4, 3.7, gsLinen, FK_Bunk);
	pcModel->Wire(SPoint(6, .4, 0), SPoint(6, .4, 9), gsShopsChrome, FK_Pole, 2);
	pcModel->Wire(SPoint(6, .4, 9), SPoint(3.6, 3, 8.4), gsShopsChrome, FK_Air, 2);
	pcModel->Cylinder(2, 3.4, 3.4, 1.9, 7.6, 8.4, gsBrushed, FK_Searchlight);
	pcModel->Cylinder(2, 3.4, 3.4, 1.6, 7.5, 7.6, Rgb(240, 252, 244))->Keep();
	for (i = 0; i < 3; i++)
	{
		a = afA[i];
		pcModel->Cylinder(2, 3.4 + 1.1 * cos(a), 3.4 + 1.1 * sin(a), .4, 8.4, 8.6, gsIce)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBodyScanner(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("body scanner");
	pcModel->Cylinder(1, 3.5, 3.6, 3.5, 1, 5, [](const SPoint& p, const SPoint& n) { return (fabs(n.y) > .5) ? Times(gsSheet, 1.05) : gsSheet; }, FK_MainframeCabinet);
	pcModel->Box(0, 1, 0, 7, 5, 3.6, Times(gsSheet, .82), FK_MainframeCabinet);
	pcModel->Cylinder(1, 3.5, 3.6, 2.1, 5, 5.1, [](const SPoint& p, const SPoint& n) { return (PyHypot(p.x - 3.5, p.z - 3.6) > 1.75) ? gsCyan : Rgb(16, 24, 30); })->Keep();
	pcModel->Box(2, 4.8, 1.8, 5, 7, 2.4, gsShopsChrome, FK_Bunk);
	pcModel->Box(2.2, 4.8, 2.4, 4.8, 7, 2.8, Rgb(74, 126, 130), FK_Bunk);
	pcModel->Box(5.6, 5, 5.2, 6.4, 5.06, 6, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLinenTrolley(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("linen trolley");
	AddCastors(pcModel, .5, .5, 4.5, 2.5);
	pcModel->Box(0, 0, .5, 5, 3, .9, gsShopsChrome, FK_Shelf);
	pcModel->Box(.2, .2, .9, 4.8, 2.8, 4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x + p.z, 1.2) < .14) ? Times(gsRig, .8) : gsRig; }, FK_CardboardBox);
	pcModel->Box(0, 0, 4, 5, 3, 4.2, gsShopsChrome, FK_Shelf);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(.4 + i * 1.5, .4, 4.2, 1.7 + i * 1.5, 2.6, 4.7 + i % 2 * .4, gsLinen);
	}
	pcModel->Box(2, 3, 3, 3, 3.06, 3.4, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNursing(CModels* pcModels)
{
	MakeHospitalBed(pcModels);
	MakeDripStand(pcModels);
	MakeWardScreen(pcModels);
	MakeNursesStation(pcModels);
	MakeOperatingTable(pcModels);
	MakeBodyScanner(pcModels);
	MakeLinenTrolley(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSchoolDesk(CModels* pcModels)
{
	const float64	afX[] = {.1, 3.55};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("school desk");
	pcModel->Room(0, 0, 2, 4, 3, 3, FK_Desk);
	pcModel->Box(0, .2, 2.6, 4, 2.6, 3, gsBrushed, FK_Desk);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .3, 0, x + .35, 2.4, 2.6, gsShopsGun, FK_Desk);
	}
	pcModel->Box(.7, .3, 3, 3.3, 1.3, 5, gsSlate, FK_ComputerTerminalDisplay);
	pcModel->Box(.7, 1.3, 3, 3.3, 2.3, 3.3, gsShopsGun, FK_Keyboard);
	pcModel->Box(1, .24, 3.4, 3, .3, 4.7, gsGreenglow)->Keep();
	AddScreen(pcModel, .95, 1.3, 3.4, 3.05, 4.7, gsGreenglow, Rgb(18, 44, 38), 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLessonScreen(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("lesson screen");
	pcModel->Box(0, 0, 3, 7, .7, 8.6, gsSlate, FK_CRTTelevision);
	pcModel->Box(.4, .7, 3.5, 6.6, .76, 8.2, [](const SPoint& p, const SPoint& n)
	{
		if ((PyMod(p.z - 3.5, .9) < .3) && (p.x < 1 + PyRemainder((int32)(p.z * 1.12) * 37, 5)))
		{
			return Rgb(120, 224, 200);
		}
		if ((PySquare(p.x - 5) + PySquare(p.z - 6) < 1) && (PySquare(p.x - 5) + PySquare(p.z - 6) > .6))
		{
			return Rgb(240, 196, 110);
		}
		return Rgb(22, 48, 52);
	}, FK_CRTTelevision)->Keep();
	pcModel->Box(0, .7, 2.7, 7, 1.2, 3, gsShopsChrome, FK_Shelf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTeachersConsole(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("teachers console");
	pcModel->Box(0, .3, 0, 6, 3.6, 3.3, ShopsRibbedPaint(gsShopsGun), FK_Desk);
	pcModel->Box(0, .2, 3.3, 6, 3.8, 3.7, gsShopsChrome, FK_Desk);
	pcModel->Box(.4, .8, 3.7, 2.6, 2.4, 5.8, gsSlate, FK_ComputerTerminalDisplay);
	AddScreen(pcModel, .6, .72, 4, 2.4, 5.5, gsAmber, Rgb(44, 30, 18), 15);
	pcModel->Box(3.2, .3, 1.2, 5.6, .36, 2.8, LampsPaint(gsSlate, 3.3, 1.3, .5, .5, .5, 7))->Keep();
	AddPapers(pcModel, 3.4, 1.4, 3.7, 9, 3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePlayBlocks(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("play blocks", 1, 1, 1);
	pcModel->Box(0, 0, 0, 7, 7, .3, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {Rgb(56, 108, 114), Rgb(150, 70, 60), Rgb(170, 136, 64), Rgb(74, 74, 110)};

		return asColours[PyRemainder((int32)floor(p.x / 3.5) + (int32)floor(p.y / 3.5) * 2, 4)];
	}, FK_Lino);
	pcModel->Box(.6, .6, .3, 2.6, 2.6, 2.3, Rgb(190, 84, 66), FK_CardboardBox);
	pcModel->Box(3, .8, .3, 5, 2.4, 1.6, Rgb(70, 146, 152), FK_CardboardBox);
	pcModel->Cylinder(2, 4, 4.6, 1, .3, 2, Rgb(206, 160, 66), FK_CardboardBox);
	pcModel->Ball(SPoint(1.6, 4.6, 1.1), .8, Rgb(112, 170, 110));
	pcModel->Box(5.2, 4.4, .3, 6.6, 6, 1.2, Rgb(110, 84, 150), FK_CardboardBox);
	pcModel->Box(.9, 2.6, .9, 2.3, 2.66, 1.8, Rgb(255, 214, 130))->Keep();
	pcModel->Box(3.3, 2.4, .6, 4.7, 2.46, 1.3, gsIce)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeClimbingFrame(CModels* pcModels)
{
	const struct {float64 x; float64 y; SPaint sColour;}	asRows[] = {{.4, .4, gsRed}, {6.4, .4, gsCyan}, {.4, 4.4, gsWorksHazard}, {6.4, 4.4, gsRed}};
	const float64 afY[] = {.4, 4.4};
	const float64 afZ[] = {2, 4.2, 6.4};
	const float64 afX[] = {.4, 2.4, 4.4, 6.4};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	SPaint	sColour;
	int32	j;
	float64	z;

	pcModel = pcModels->Add("climbing frame", 1, 1, 2);
	for (i = 0; i < 4; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		sColour = asRows[i].sColour;
		pcModel->Wire(SPoint(x, y, 0), SPoint(x, y, 6.4), sColour, FK_Railing, 2);
	}
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		for (j = 0; j < 3; j++)
		{
			z = afZ[j];
			pcModel->Wire(SPoint(.4, y, z), SPoint(6.4, y, z), gsShopsChrome, FK_Railing, 2);
		}
	}
	for (i = 0; i < 4; i++)
	{
		x = afX[i];
		pcModel->Wire(SPoint(x, .4, 6.4), SPoint(x, 4.4, 6.4), gsShopsChrome, FK_Railing, 2);
	}
	pcModel->Room(0, 0, 0, 7, 5, 6.6, FK_Railing);
	pcModel->Box(3, 4.3, 6.2, 4, 4.7, 6.8, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAltar(CModels* pcModels)
{
	const float64	afX[] = {1, 1.9, 5.1, 6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("altar");
	pcModel->Box(0, 0, 0, 7, 3.4, 2.4, ShopsRibbedPaint(gsSlate), FK_Counter);
	pcModel->Box(.6, 0, 2.4, 6.4, 2.4, 4, gsShopsGun, FK_Counter);
	pcModel->Box(1.6, 0, 4, 5.4, .5, 9.4, gsSlate, FK_NeonSign);
	pcModel->Cylinder(1, 3.5, 7, 1.6, .5, .6, [](const SPoint& p, const SPoint& n) { return (PyHypot(p.x - 3.5, p.z - 7) > 1.25) ? Rgb(255, 120, 80) : Rgb(60, 24, 30); })->Keep();
	pcModel->Ball(SPoint(3.5, .8, 6.6), .7, Rgb(214, 176, 96));
	pcModel->Box(2.7, .6, 4, 4.3, 1.6, 6, Rgb(196, 156, 84));
	for (i = 0; i < 4; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 1.6, .22, 4, 4.9, Rgb(206, 70, 60));
		pcModel->Ball(SPoint(x, 1.6, 5.1), .2, Rgb(255, 224, 140))->Keep();
	}
	for (i = 0; i < 3; i++)
	{
		pcModel->ThinWire(SPoint(3.2 + i * .3, 2.9, 2.6), SPoint(3.2 + i * .3, 2.9, 4), Rgb(170, 90, 60));
	}
	pcModel->Cylinder(2, 3.5, 2.9, .7, 2.4, 3, gsShopsChrome);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCandleRack(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;
	int32	j;

	pcModel = pcModels->Add("candle rack");
	pcModel->Box(0, 0, 0, 5, .4, 4.4, gsShopsGun, FK_Shelf);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(0, .4 + i * .7, 3.2 - i * 1, 5, 1.1 + i * .7, 3.4 - i * 1, gsShopsChrome, FK_Shelf);
		for (j = 0; j < 6; j++)
		{
			if ((i * 3 + j) % 5 != 0)
			{
				pcModel->Cylinder(2, .5 + j * .8, .75 + i * .7, .2, 3.4 - i, 3.9 - i + (i + j) % 3 * .2, Rgb(206, 190, 150));
				pcModel->Ball(SPoint(.5 + j * .8, .75 + i * .7, 4.15 - i + (i + j) % 3 * .2), .17, Rgb(255, 206, 110))->Keep();
			}
		}
	}
	pcModel->Room(0, 0, 0, 5, 2.6, 4.4, FK_Shelf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOfferingBox(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("offering box");
	pcModel->Box(0, 0, 0, 3.4, 2.2, 3.2, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.x, 1.7) < .14)) ? Times(gsVinyl, .6) : gsVinyl; }, FK_CoinSlot);
	pcModel->Box(0, 0, 3.2, 3.4, 2.2, 3.5, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyMod(p.x, .6) < .3)) ? gsDark : gsShopsChrome; }, FK_CoinSlot);
	pcModel->Box(1.1, 2.2, 1.4, 2.3, 2.26, 2.4, Rgb(255, 176, 84))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKneelingBench(CModels* pcModels)
{
	const int32		aiX[] = {0, 6};
	const float64	afX[] = {.4, 6.2};
	CModel*			pcModel;
	int32			i;
	int32			x;
	float64			x2;

	pcModel = pcModels->Add("kneeling bench", 1, 1, 2);
	pcModel->Room(0, 0, 1, 7, 2, 2, FK_Bench);
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		pcModel->Room(x, 0, 0, x + 1, 2, 1, FK_Bench);
	}
	pcModel->Box(0, .2, 1.2, 7, 1.8, 1.7, gsVinyl, FK_Bench);
	for (i = 0; i < 2; i++)
	{
		x2 = afX[i];
		pcModel->Box(x2, .3, 0, x2 + .4, 1.7, 1.2, gsShopsGun, FK_Bench);
	}
	pcModel->Box(1, 1.8, 1.25, 6, 1.86, 1.45, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLearning(CModels* pcModels)
{
	MakeSchoolDesk(pcModels);
	MakeLessonScreen(pcModels);
	MakeTeachersConsole(pcModels);
	MakePlayBlocks(pcModels);
	MakeClimbingFrame(pcModels);
	MakeAltar(pcModels);
	MakeCandleRack(pcModels);
	MakeOfferingBox(pcModels);
	MakeKneelingBench(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTransformer(CModels* pcModels)
{
	const float64	afX[] = {1.4, 3.2, 5};
	const float64	afX2[] = {1.4, 3.2, 5};
	CModel*			pcModel;
	int32			j;
	float64			x;
	int32			i;

	pcModel = pcModels->Add("transformer");
	pcModel->Box(0, 0, 0, 6.4, 5.4, 1, StripedPaint(), FK_Transformer);
	pcModel->Box(.4, .4, 1, 6, 5, 6.4, [](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && (PyMod(p.x + p.y, .8) < .3)) ? Times(gsRig, .6) : gsRig; }, FK_Transformer);
	pcModel->Box(.2, .2, 6.4, 6.2, 5.2, 6.8, gsShopsGun, FK_Transformer);
	for (j = 0; j < 3; j++)
	{
		x = afX[j];
		for (i = 0; i < 5; i++)
		{
			pcModel->Cylinder(2, x, 2.7, .5 - .08 * (i % 2), 6.8 + i * .5, 7.3 + i * .5, Rgb(150, 100, 76), FK_Insulator);
		}
	}
	for (i = 0; i < 3; i++)
	{
		x = afX2[i];
		pcModel->Ball(SPoint(x, 2.7, 9.6), .35, Rgb(150, 200, 255))->Keep();
	}
	pcModel->Box(2.2, 5, 3, 4.2, 5.06, 4.8, [](const SPoint& p, const SPoint& n)
	{
		return ((fabs(p.x - 3.2) < (4.8 - p.z) * .55) && !((fabs(p.x - 3.2) < .12) && (p.z < 4.1))) ? gsWorksHazard : gsDark;
	})->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSwitchgear(CModels* pcModels)
{
	const SPaint	asColours[] = {gsAmber, gsGreen, gsAmber, gsRed};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("switchgear");
	pcModel->Box(0, 0, 0, 7.6, 2.8, 9, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.x, 1.9) < .14)) ? Times(gsShopsGun, .6) : gsShopsGun; }, FK_FuseBox);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(.3 + i * 1.9, 2.8, 6.8, 1.7 + i * 1.9, 2.86, 8.4, DialsPaint(.3 + i * 1.9, 7.6, 1, 1.4, gsSlate, SPaints(asColours[i])))->Keep();
		pcModel->Box(.8 + i * 1.9, 2.8, 4, 1.2 + i * 1.9, 3.3, 5.8, (i % 2 != 0) ? gsRed : gsShopsChrome, FK_KnifeSwitch);
		pcModel->Box(.5 + i * 1.9, 2.8, 2.6, .9 + i * 1.9, 2.86, 3, gsGreen)->Keep();
		pcModel->Box(1.1 + i * 1.9, 2.8, 2.6, 1.5 + i * 1.9, 2.86, 3, (i == 2) ? gsRed : Times(gsRed, .4))->Keep();
	}
	pcModel->Box(0, 0, 9, 7.6, 2.8, 9.4, gsShopsChrome, FK_FuseBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeControlDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("control desk");
	pcModel->Box(0, 0, 0, 7, 3.8, 2.8, ShopsRibbedPaint(gsShopsGun), FK_FrontPanelWithToggleSwitches);
	pcModel->Picture(SPoint(0, 3.8, 3), SPoint(7, 3.8, 3), SPoint(0, 1.8, 4.4), [](float64 u, float64 v)
	{
		const SPaint	asColours[] = {gsAmber, gsRed, gsGreen, gsCyan};
		const SPaint	asColours2[] = {gsAmber, gsRed, gsGreen, gsCyan};

		if ((PyMod(u, .6) < .34) && (PyMod(v, .5) < .3))
		{
			if (PyRemainder((int32)(u / .6) * 7 + (int32)(v / .5) * 3, 5) < 2)
			{
				return asColours2[PyRemainder((int32)(u / .6) * 3 + (int32)(v / .5) * 5, 4)];
			}
			return Rgb(150, 160, 154);
		}
		return gsSlate;
	}, FK_FrontPanelWithToggleSwitches)->Keep();
	pcModel->Box(0, 0, 2.8, 7, 2, 4.4, gsShopsGun, FK_FrontPanelWithToggleSwitches);
	pcModel->Box(0, 0, 4.4, 7, 1, 7.6, gsSlate, FK_MonitorBank);
	pcModel->Box(.3, 1, 4.8, 4.2, 1.06, 7.3, [](const SPoint& p, const SPoint& n) { return ((fabs(p.z - 6 - .5 * sin(p.x * 2.4)) < .13) || (fabs(p.z - 5.2) < .06)) ? gsCyan : Rgb(20, 38, 48); }, FK_MonitorBank)->Keep();
	pcModel->Box(4.5, 1, 4.8, 6.7, 1.06, 7.3, DialsPaint(4.5, 6.1, 2, 1.1, gsSlate))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTurbine(CModels* pcModels)
{
	const float64	afX[] = {11, 14.7};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("turbine", 2);
	pcModel->Box(0, .4, 0, 15.4, 6.8, 1.4, StripedPaint(gsWorksHazard, gsShopsGun, 2), FK_Generator);
	pcModel->Cylinder(0, 3.6, 4.2, 3, 1, 9, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.6) < .2) ? Times(gsRig, .62) : gsRig; }, FK_Generator);
	pcModel->Cylinder(0, 3.6, 4.2, 2.2, 9, 11, gsShopsChrome, FK_Generator);
	pcModel->Box(11, 1.2, 1.4, 15, 6, 6.4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .9) < .24) ? Times(gsShopsGun, .6) : gsShopsGun; }, FK_Generator);
	pcModel->Cylinder(2, 3, 3.6, .9, 6.8, 13, gsBrushed, FK_SteamPipe);
	pcModel->Cylinder(2, 6.6, 3.6, .7, 6.8, 11, gsBrushed, FK_SteamPipe);
	pcModel->Box(11.6, 6, 3.4, 14.4, 6.06, 5.6, DialsPaint(11.6, 4.5, 2, 1.4, gsSlate))->Keep();
	pcModel->Box(9.2, 5.8, 3.6, 10.8, 6, 4.2, gsHot)->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .8, 6.6, x + .3, 6.4, 6.9, gsShopsChrome);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWaterPump(CModels* pcModels)
{
	const float64	afX[] = {.6, 2.6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("water pump");
	pcModel->Box(0, .4, 0, 7, 5, .8, gsShopsGun, FK_Generator);
	pcModel->Cylinder(0, 2.6, 2.6, 1.6, 0, 3.4, gsRig, FK_Generator);
	pcModel->Cylinder(0, 2.6, 2.6, .5, 3.4, 4.2, gsShopsChrome);
	pcModel->Cylinder(1, 5.4, 2.8, 1.8, 1.4, 4, Rgb(64, 116, 140), FK_SteamPipe);
	pcModel->Cylinder(2, 5.4, 2.6, .8, 4.4, 9, Rgb(64, 116, 140), FK_SteamPipe);
	pcModel->Cylinder(2, 5.4, 2.6, 1.1, 6, 6.5, gsShopsChrome, FK_SteamPipe);
	pcModel->Cylinder(1, 5.4, 2.8, .8, 4, 4.4, Rgb(232, 224, 190))->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .8, .8, x + .4, 4.4, 1.4, gsDark);
	}
	pcModel->Box(1, 4.1, 2.4, 1.6, 4.3, 3, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeValvePipes(CModels* pcModels)
{
	const struct {float64 z; SPaint sColour;}	asRows[] = {{1.4, Rgb(64, 116, 140)}, {4, Rgb(150, 84, 58)}, {6.6, gsBrushed}};
	const float64 afZ[] = {1.4, 4, 6.6};
	const float64 afX[] = {.6, 5.8};
	const struct {float64 x; float64 z; SPaint sColour;}	asRows2[] = {{3.5, 1.4, gsRed}, {2.4, 4, gsWorksHazard}, {4.4, 6.6, gsRed}};
	const float64 afX2[] = {0, 6.7};
	CModel*	pcModel;
	int32	i;
	float64	z;
	SPaint	sColour;
	int32	j;
	float64	x;

	pcModel = pcModels->Add("valve pipes");
	for (i = 0; i < 3; i++)
	{
		z = asRows[i].z;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(0, 1.6, z, .8, 0, 7, sColour, FK_SteamPipe);
	}
	for (i = 0; i < 3; i++)
	{
		z = afZ[i];
		for (j = 0; j < 2; j++)
		{
			x = afX[j];
			pcModel->Cylinder(0, 1.6, z, 1.1, x, x + .5, gsShopsChrome, FK_SteamPipe);
		}
	}
	for (i = 0; i < 3; i++)
	{
		x = asRows2[i].x;
		z = asRows2[i].z;
		sColour = asRows2[i].sColour;
		pcModel->Cylinder(1, x, z, .9, 2.8, 3, [=](const SPoint& p, const SPoint& n) { return ((PyHypot(p.x - x, p.z - z) > .55) || (fabs(p.x - x) < .12)) ? sColour : Open(); }, FK_ValveWheel);
		pcModel->Wire(SPoint(x, 2.2, z), SPoint(x, 3, z), gsShopsChrome, FK_Air, 2);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x, 0, 0, x + .3, 1.2, 7.4, gsShopsGun, FK_SteelGirder);
	}
	pcModel->Box(5, 2.4, 3.6, 5.8, 2.46, 4.4, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSettlingTank(CModels* pcModels)
{
	const float64	afX[] = {2.9, 4.1};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			z;

	pcModel = pcModels->Add("settling tank");
	pcModel->Cylinder(2, 3.5, 3.5, 3.4, 0, 9, [](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && (PyMod(p.z, 3) < .2)) ? Times(gsRig, .66) : gsRig; }, FK_HalonCylinder);
	pcModel->Cylinder(2, 3.5, 3.5, 2.4, 9, 9.8, gsShopsGun, FK_HalonCylinder);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Wire(SPoint(x, 7, 0), SPoint(x, 7, 9), gsShopsChrome, FK_LadderRung);
	}
	for (z = 1; z < 9; z++)
	{
		pcModel->Wire(SPoint(2.9, 7, z), SPoint(4.1, 7, z), gsShopsChrome);
	}
	pcModel->Box(4.6, 6.3, 2, 5.2, 6.75, 7.4, [](const SPoint& p, const SPoint& n) { return (p.z < 5.2) ? gsCyan : Rgb(24, 40, 46); })->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePowering(CModels* pcModels)
{
	MakeTransformer(pcModels);
	MakeSwitchgear(pcModels);
	MakeControlDesk(pcModels);
	MakeTurbine(pcModels);
	MakeWaterPump(pcModels);
	MakeValvePipes(pcModels);
	MakeSettlingTank(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// In workshops, clinics, schools and power rooms.
//
//////////////////////////////////////////////////////////////////////////
void AddWorksModels(CModels* pcModels)
{
	MakeMaking(pcModels);
	MakeStoring(pcModels);
	MakeMending(pcModels);
	MakePolice(pcModels);
	MakeNursing(pcModels);
	MakeLearning(pcModels);
	MakePowering(pcModels);
}

