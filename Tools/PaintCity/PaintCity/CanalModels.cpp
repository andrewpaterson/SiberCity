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
#include "Prism.h"
#include "Models.h"


const SPaint	gsHull = {58, 72, 78, false};
const SPaint	gsHullLow = {104, 56, 46, false};
const SPaint	gsDeck = {92, 98, 92, false};
const SPaint	gsTarp = {66, 84, 86, false};
const SPaint	gsRust = {122, 82, 60, false};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintHull(const SPoint& p, const SPoint& n)
{
	if (n.z > .5)
	{
		return (PyMod(p.x + p.y * .1, 2.6) > .2) ? gsDeck : Times(gsDeck, .8);
	}
	if (p.z < 1.1)
	{
		return gsHullLow;
	}
	if ((3 < p.z) && (p.z < 3.5))
	{
		return Rgb(150, 144, 116);
	}
	return (PyMod(p.x, 4) < .25) ? Times(gsHull, .82) : gsHull;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTyre(CSolids* pcParts, int32 x)
{
	pcParts->Cylinder(1, x, 2.2, 1.25, 15.2, 15.9, [=](const SPoint& p, const SPoint& n) { return (PyHypot(p.x - x, p.z - 2.2) > .55) ? Rgb(20, 26, 30) : Rgb(44, 54, 58); });
}


//////////////////////////////////////////////////////////////////////////
//
// A freight container's side.
//
//////////////////////////////////////////////////////////////////////////
static CPaint RibbedPaint(const SPaint& sColour, float64 w = 1.1, const SPaint& sEdge = Open())
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	q;

		q = (fabs(n.y) > .5) ? p.x : p.y;
		if ((fabs(n.z) < .5) && ((PyMod(p.z, 8) < .5) || (PyMod(p.z, 8) > 7.4)))
		{
			return Times(sColour, .7);
		}
		if ((fabs(n.z) < .5) && (PyMod(q, w) < w * .4))
		{
			return Times(sColour, .8);
		}
		return ((n.z > .5) && (PyMod(p.x, 2.2) < .5)) ? Times(sColour, .9) : sColour;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintShack(const SPoint& p, const SPoint& n)
{
	float64	q;
	SPaint	sColour;

	if (n.y > .5)
	{
		if (((2.6 < p.x) && (p.x < 5.8)) && (p.z < 7.4))
		{
			return ((p.x < 3.6) && (p.z > 1)) ? Rgb(242, 166, 86) : Rgb(124, 78, 54);
		}
		if (((9 < p.x) && (p.x < 13)) && ((3.6 < p.z) && (p.z < 6.8)))
		{
			return ((fabs(p.x - 11) < .2) || (fabs(p.z - 5.2) < .16)) ? Rgb(30, 38, 42) : Rgb(238, 156, 82);
		}
	}
	q = (fabs(n.y) > .5) ? p.x : p.y;
	sColour = (PyMod(q, 7) < 3.2) ? gsRust : ((PyMod(q, 7) < 5.4) ? Rgb(82, 98, 96) : Rgb(110, 104, 84));
	return (PyMod(q, .9) < .36) ? Times(sColour, .8) : sColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawCover(float64 u, float64 v)
{
	return (PyMod(u, 3.2) < .35) ? Times(gsTarp, .74) : gsTarp;
}


//////////////////////////////////////////////////////////////////////////
//
// An hour and a place that nobody can read.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBoard(const SPoint& p, const SPoint& n)
{
	int32	x;
	int32	z;

	if (fabs(n.y) < .5)
	{
		return gsDark;
	}
	x = (int32)(p.x * 2.4);
	z = (int32)((p.z - 7.6) * 2.4);
	return ((1 <= z) && (z <= 4) && ((x * 7 + z * 3 + x * z) % 5 < 2)) ? Rgb(24, 40, 46) : Rgb(150, 214, 212);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBargeBow(CModels* pcModels)
{
	const float64	afX[] = {0, 5, 10, 13.6, 15.4, 13.6, 10, 5, 0};
	const float64	afY[] = {1, 1, 2.6, 5.2, 8, 10.8, 13.4, 15, 15};
	CModel*			pcModel;
	float64			afDeckX[9];
	float64			afDeckY[9];
	int32			i;

	pcModel = pcModels->Add("barge bow", 2, 2);
	for (i = 0; i < 9; i++)
	{
		afDeckX[i] = afX[i] * .92;
		afDeckY[i] = 8 + (afY[i] - 8) * .93;
	}
	AddPrism(pcModel, 9, afX, afY, 0, 4, PaintHull, FK_RivetedPlate);
	AddPrism(pcModel, 9, afDeckX, afDeckY, 4, 4.5, Rgb(108, 116, 108), FK_RivetedPlate);
	pcModel->Box(1, 4.6, 4.5, 6, 11.4, 5.6, [](const SPoint& p, const SPoint& n) { return (n.z < .5) ? Rgb(54, 66, 68) : Rgb(80, 94, 94); }, FK_RivetedPlate);
	pcModel->Cylinder(1, 9, 5.4, .8, 6, 10, Rgb(70, 82, 82), FK_SteelGirder);
	pcModel->Cylinder(1, 9, 5.4, 1, 6.6, 9.4, Rgb(36, 44, 46));
	pcModel->Cylinder(2, 12, 6.4, .35, 4, 6, gsDark, FK_Bollard);
	pcModel->Cylinder(2, 12, 9.6, .35, 4, 6, gsDark, FK_Bollard);
	AddTyre(pcModel, 3);
	pcModel->Wire(SPoint(14.8, 8, 4.4), SPoint(14.8, 8, 8.6), gsSteel, FK_Pole);
	pcModel->Ball(SPoint(14.8, 8, 8.9), .5, Rgb(250, 226, 150))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBargeHold(CModels* pcModels)
{
	const float64	afX[] = {3.4, 9.8};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("barge hold", 2, 2);
	pcModel->Box(0, 1, 0, 16, 15, 4, PaintHull, FK_RivetedPlate);
	pcModel->Box(0, 3, 4, 16, 13, 5, Rgb(54, 66, 68), FK_RivetedPlate);
	pcModel->Picture(SPoint(0, 3, 5), SPoint(16, 3, 5), SPoint(0, 8, 7.6), DrawCover, FK_CardboardBox);
	pcModel->Picture(SPoint(0, 13, 5), SPoint(16, 13, 5), SPoint(0, 8, 7.6), DrawCover, FK_CardboardBox);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->ThinWire(SPoint(x, 13.05, 5.05), SPoint(x, 8, 7.7), Rgb(150, 128, 86));
	}
	AddTyre(pcModel, 4);
	AddTyre(pcModel, 12);
}


//////////////////////////////////////////////////////////////////////////
//
// A hold full of it.
//
//////////////////////////////////////////////////////////////////////////
static void AddScrap(CSolids* pcParts)
{
	const SPaints	sColours(gsRust, Rgb(84, 98, 98), Rgb(62, 76, 80), Rgb(146, 100, 62), Rgb(104, 108, 96));
	CPythonRandom	cRandom;
	float64			x1;
	float64			y1;
	float64			z1;
	int32			x;
	int32			y;

	cRandom.Init((uint32)11);
	for (x = 1; x < 14; x += 2)
	{
		for (y = 4; y <= 10; y += 2)
		{
			x1 = x + cRandom.Uniform(1.6, 3.6);
			y1 = y + cRandom.Uniform(1.4, 3);
			z1 = 4.6 + cRandom.Uniform(.6, 2.8);
			pcParts->Box(x, y, 4, x1, y1, z1, Choice(&cRandom, sColours), FK_Rubbish);
		}
	}
	cRandom.Kill();
	pcParts->Cylinder(0, 6, 6.4, .5, 2, 7, gsSteel);
	pcParts->Cylinder(0, 9, 6.4, .5, 7, 12, gsCopper);
	pcParts->Cylinder(0, 5.4, 6.4, .5, 9, 14, gsSteel);
	pcParts->Cylinder(2, 7, 7.4, 1.5, 6.2, 7.2, gsRubber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBargeScrap(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("barge scrap", 2, 2);
	pcModel->TakeTiesByPlace();
	pcModel->Box(0, 1, 0, 16, 15, 4, PaintHull, FK_RivetedPlate);
	pcModel->Box(0, 2.6, 4, 16, 3.4, 5.4, Rgb(54, 66, 68), FK_RivetedPlate);
	pcModel->Box(0, 12.6, 4, 16, 13.4, 5.4, Rgb(70, 82, 82), FK_RivetedPlate);
	AddScrap(pcModel);
	AddTyre(pcModel, 4);
	AddTyre(pcModel, 12);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintWheelhouse(const SPoint& p, const SPoint& n)
{
	if ((n.y > .5) && (7 < p.z) && (p.z < 9.6) && (PyMod(p.x, 3) > .4))
	{
		return Rgb(246, 180, 98);
	}
	if ((n.x > .5) && (7 < p.z) && (p.z < 9.6) && (PyMod(p.y, 3) > .4))
	{
		return Rgb(26, 36, 42);
	}
	if (p.z > 9.9)
	{
		return Rgb(74, 88, 88);
	}
	return (p.z < 5.6) ? Rgb(132, 74, 58) : Rgb(116, 126, 116);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBargeStern(CModels* pcModels)
{
	const float64	afX[] = {3, 16, 16, 3, 1, 1};
	const float64	afY[] = {1, 1, 15, 15, 12.6, 3.4};
	CModel*			pcModel;

	pcModel = pcModels->Add("barge stern", 2, 2);
	AddPrism(pcModel, 6, afX, afY, 0, 4, PaintHull, FK_RivetedPlate);
	pcModel->Box(6.4, 3.6, 4, 14, 12.4, 10.4, PaintWheelhouse, FK_RivetedPlate);
	pcModel->Box(5.8, 3, 10.4, 14.6, 13, 11, Rgb(74, 88, 88), FK_RivetedPlate);
	pcModel->Cylinder(2, 4.4, 6, .8, 4, 11.6, Rgb(52, 62, 66), FK_SteamPipe);
	pcModel->Cylinder(2, 4.4, 6, .95, 10.4, 11, Rgb(190, 86, 60));
	pcModel->Wire(SPoint(9, 8, 11), SPoint(9, 8, 16), gsSteel, FK_Pole);
	pcModel->ThinWire(SPoint(7.4, 8, 14.6), SPoint(10.6, 8, 14.6), gsSteel);
	pcModel->Ball(SPoint(9, 8, 16.3), .45, gsRed)->Keep();
	pcModel->Wire(SPoint(2, 14.2, 4), SPoint(2, 14.2, 6.6), gsSteel);
	pcModel->Wire(SPoint(2, 14.2, 6.6), SPoint(6, 14.4, 6.6), gsSteel);
	pcModel->Wire(SPoint(6, 14.4, 6.6), SPoint(6, 14.4, 4), gsSteel);
	pcModel->Ball(SPoint(12, 13.2, 9), .5, Rgb(250, 226, 150))->Keep();
	AddTyre(pcModel, 6);
	AddTyre(pcModel, 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCraneCab(const SPoint& p, const SPoint& n)
{
	if ((n.y > .5) && (5.6 < p.x) && (p.x < 9.4) && (9.4 < p.z) && (p.z < 12.4))
	{
		return Rgb(244, 176, 96);
	}
	if ((n.x > .5) && (6 < p.y) && (p.y < 11) && (9.4 < p.z) && (p.z < 12.4))
	{
		return Rgb(28, 38, 44);
	}
	return (p.z > 8.4) ? Rgb(178, 128, 58) : Rgb(120, 88, 48);
}


//////////////////////////////////////////////////////////////////////////
//
// Up and out over the water, with its hook.
//
//////////////////////////////////////////////////////////////////////////
static void AddJib(CSolids* pcParts)
{
	const SPaint	sColour = Rgb(178, 128, 58);
	const float64	fFromX = 8;
	const float64	fFromZ = 13;
	const float64	fToX = 23.4;
	const float64	fToZ = 21.4;
	const float64	afSides[] = {7, 9.4};
	const float64	afLaces[] = {7.1, 9.5};
	float64			y;
	int32			i;
	int32			j;

	for (i = 0; i < 2; i++)
	{
		y = afSides[i];
		pcParts->Quad(SPoint(fFromX, y, fFromZ), SPoint(fToX, y, fToZ), SPoint(fFromX, y, fFromZ + .8), sColour, FK_SteelGirder);
	}
	for (i = 0; i < 2; i++)
	{
		y = afSides[i];
		pcParts->Quad(SPoint(fFromX, y, fFromZ - 2), SPoint(fToX, y, fToZ - .6), SPoint(fFromX, y, fFromZ - 1.4), Times(sColour, .8), FK_SteelGirder);
	}
	for (j = 0; j < 2; j++)
	{
		y = afLaces[j];
		for (i = 0; i < 9; i++)
		{
			pcParts->ThinWire(SPoint(fFromX + (fToX - fFromX) * i / 9, y, fFromZ + (fToZ - fFromZ) * i / 9 + .2), SPoint(fFromX + (fToX - fFromX) * (i + 1) / 9, y, fFromZ + (fToZ - fFromZ) * (i + 1) / 9 - 1.3 + i * .1), Times(sColour, .9));
		}
	}
	for (i = 0; i < 2; i++)
	{
		y = afLaces[i];
		pcParts->Wire(SPoint(fFromX, y, fFromZ + .4), SPoint(fToX, y, fToZ + .4), sColour, FK_SteelGirder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDockCrane(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("dock crane", 3, 2);
	pcModel->TakeTiesByPlace();
	pcModel->Box(1, 2, 0, 11, 14, 1.2, [](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && (PyMod(p.x + p.y, 2) < 1)) ? Rgb(190, 146, 70) : Rgb(70, 78, 78); }, FK_Concrete);
	pcModel->Cone(2, 6, 8, 2.8, 2.2, 1.2, 7, Rgb(84, 98, 98), FK_SteelGirder);
	pcModel->Cylinder(2, 6, 8, 3.4, 7, 7.8, gsDark, FK_SteelGirder);
	pcModel->Box(1.4, 5, 7.8, 10, 11.4, 13, PaintCraneCab, FK_RivetedPlate);
	pcModel->Box(.6, 5.6, 7.8, 1.6, 10.8, 11.6, Rgb(62, 72, 74), FK_Concrete);
	pcModel->Box(1.2, 4.8, 13, 10.2, 11.6, 13.5, Rgb(74, 84, 82), FK_RivetedPlate);
	AddJib(pcModel);
	pcModel->Wire(SPoint(3, 8.2, 13.5), SPoint(4, 8.2, 20), gsSteel, FK_SteelGirder, 2);
	pcModel->ThinWire(SPoint(4, 8.2, 20), SPoint(23, 8.2, 21.6), gsBlack);
	pcModel->ThinWire(SPoint(4, 8.2, 20), SPoint(1.4, 8.2, 13.2), gsBlack);
	pcModel->ThinWire(SPoint(23, 8.2, 21), SPoint(23, 8.2, 9.4), gsBlack);
	pcModel->Box(22.4, 7.6, 8, 23.6, 8.8, 9.6, Rgb(190, 146, 70), FK_SteelGirder);
	pcModel->Ball(SPoint(23.2, 8.2, 21.8), .5, gsRed)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// A freight container, its doors at its east end.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFreight(CModels* pcModels, const char* szName, const SPaint& sColour, const SPaint& sMark, uint16 uiKind)
{
	const CPaint	cSide(RibbedPaint(sColour));
	CModel*			pcModel;

	pcModel = pcModels->Add(szName, 3, 1);
	pcModel->Box(.6, .6, 0, 23.4, 7.4, 8, [=](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && (4 < p.x) && (p.x < 9) && (4.8 < p.z) && (p.z < 6.2))
		{
			return (PyMod(p.x * 1.6, 1) < .62) ? sMark : Times(sColour, .9);
		}
		if (n.x > .5)
		{
			return ((fabs(p.y - 4) < .2) || (fabs(fabs(p.y - 4) - 1.6) < .14)) ? Rgb(60, 70, 72) : Times(sColour, .95);
		}
		return cSide.Get(p, n);
	}, uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeContainers(CModels* pcModels)
{
	MakeFreight(pcModels, "rust container", Rgb(128, 74, 54), Rgb(196, 176, 140), FK_RustedCorrugatedSteel);
	MakeFreight(pcModels, "teal container", Rgb(56, 92, 94), Rgb(190, 196, 176), FK_CorrugatedSteel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShack(CModels* pcModels)
{
	const int32	aiX[] = {3, 8};
	CModel*		pcModel;
	int32		i;
	int32		x;

	pcModel = pcModels->Add("shack", 2, 2);
	pcModel->Box(1, 2.6, 0, 15, 12, 8.6, PaintShack, FK_PatchedSheet);
	pcModel->Picture(SPoint(.2, 13.4, 8.2), SPoint(15.8, 13.4, 8.2), SPoint(.2, 1.6, 10.4), [](float64 u, float64 v) { return Times((PyMod(u, 9) < 4) ? gsRust : Rgb(84, 98, 96), (PyMod(u, .9) < .36) ? .8 : 1); }, FK_PatchedSheet);
	pcModel->Cylinder(2, 12.6, 5, .5, 8.6, 13.4, Rgb(56, 64, 66), FK_SteamPipe);
	pcModel->Cylinder(2, 12.6, 5, .8, 13.4, 13.8, gsDark);
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		pcModel->Box(x, 5, 9.6, x + 1.6, 6.6, 10.6, Rgb(60, 70, 72));
	}
	pcModel->Box(6.6, 12.2, 0, 8.6, 14, 2.4, Rgb(120, 96, 62), FK_CardboardBox);
	pcModel->Cylinder(2, 13.6, 13.4, .9, 0, 2.8, Rgb(92, 60, 50), FK_Rust);
	pcModel->Ball(SPoint(6.4, 12.6, 7.4), .55, Rgb(250, 210, 130))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePlatformSign(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("platform sign");
	AddPole(pcModel, 1.5, 4.5, 0, 10.2, .45, gsSteel, FK_Pole);
	AddPole(pcModel, 6.5, 4.5, 0, 10.2, .45, gsSteel, FK_Pole);
	pcModel->Box(.6, 4.6, 7.4, 7.4, 5, 10.2, PaintBoard, FK_BacklitSignBox)->Keep();
	pcModel->Box(.5, 4.1, 10.2, 7.5, 5, 10.5, gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAllLines(CModels* pcModels)
{
	MakeBargeBow(pcModels);
	MakeBargeHold(pcModels);
	MakeBargeScrap(pcModels);
	MakeBargeStern(pcModels);
	MakeDockCrane(pcModels);
	MakeContainers(pcModels);
	MakeShack(pcModels);
	MakePlatformSign(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// Railway lines, barges and what's beside the canal.
//
//////////////////////////////////////////////////////////////////////////
void AddCanalModels(CModels* pcModels)
{
	MakeAllLines(pcModels);
}

