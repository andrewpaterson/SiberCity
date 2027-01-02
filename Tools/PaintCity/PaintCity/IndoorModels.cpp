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


const SPaint	gsSteelblue = {84, 104, 116, false};
const SPaint	gsIndoorsOlive = {98, 108, 84, false};
const SPaint	gsOrange = {206, 112, 58, false};
const SPaint	gsIndoorsTeal = {66, 118, 118, false};
const SPaint	gsPlum = {104, 72, 110, false};
const SPaint	gsIndoorsRubber = {44, 52, 56, false};


//////////////////////////////////////////////////////////////////////////
//
// A trace across a dark tube that's w by h.
//
//////////////////////////////////////////////////////////////////////////
static CTexture ScopeTexture(float64 w, float64 h, const SPaint& sColour, const SPaint& sBack = Rgb(16, 40, 36), float64 fWaves = 1.5, float64 fHigh = .5)
{
	return CTexture([=](float64 u, float64 v)
	{
		if (fabs(v - h / 2 - sin(u * fWaves * 2.2) * h * fHigh * .6) < .2)
		{
			return sColour;
		}
		return ((PyMod(u, .8) < .1) || (PyMod(v, .8) < .1)) ? Times(sBack, 1.5) : sBack;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddCastors(CSolids* pcParts, float64 x0, float64 y0, float64 x1, float64 y1)
{
	const float64	afX[] = {x0, x1};
	const float64	afY[] = {y0, y1};
	int32			i;
	int32			j;

	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcParts->Cylinder(2, afX[i], afY[j], .35, 0, .5, gsBlack);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
static void AddFace(CSolids* pcParts, float64 x0, float64 z0, float64 w, float64 h, float64 y, const CTexture& cPaint, bool bKeep = true)
{
	pcParts->Picture(SPoint(x0, y, z0), SPoint(x0 + w, y, z0), SPoint(x0, y, z0 + h), [=](float64 u, float64 v) { return cPaint.Get(u, v); })->Keep(bKeep);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddKnobs(CSolids* pcParts, float64 x0, float64 x1, float64 z, float64 y, int32 iNum, const SPaint& sColour)
{
	int32	i;

	for (i = 0; i < iNum; i++)
	{
		pcParts->Box(x0 + (x1 - x0) * (i + .5) / iNum - .14, y, z - .14, x0 + (x1 - x0) * (i + .5) / iNum + .14, y + .14, z + .14, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddFlat(CSolids* pcParts, int32 x1, int32 y1, const CPaint& cPaint)
{
	pcParts->Box(0, 0, 0, x1, y1, .16, cPaint);
	pcParts->Room(0, 0, 0, x1, y1, 1, FK_PatternedCarpet);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintStripes(const SPoint& p, const SPoint& n)
{
	const SPaint	asColours[] = {Rgb(112, 58, 62), Rgb(66, 56, 82), Rgb(150, 104, 62), Rgb(66, 56, 82), Rgb(58, 88, 94)};

	if (n.z < .5)
	{
		return Rgb(52, 46, 58);
	}
	if ((p.y < .35) || (p.y > 6.65))
	{
		return (PyMod(p.x, .5) < .25) ? Rgb(150, 140, 116) : Rgb(60, 52, 64);
	}
	return asColours[PyRemainder((int32)(p.y / .66), 5)];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintDiamonds(const SPoint& p, const SPoint& n)
{
	float64	d;

	if (n.z < .5)
	{
		return Rgb(34, 50, 56);
	}
	if (PyLesser(PyLesser(PyLesser(p.x, p.y), 7 - p.x), 5 - p.y) < .4)
	{
		return Rgb(138, 118, 78);
	}
	d = fabs(PyMod(p.x - .4, 2.07) - 1.03) + fabs(PyMod(p.y - .4, 2.1) - 1.05);
	if (d < .45)
	{
		return Rgb(176, 102, 66);
	}
	return (d < .95) ? Rgb(44, 78, 84) : Rgb(62, 98, 100);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBench(CSolids* pcParts, float64 x1, float64 d, const SPaint& sColour = gsIndoorsGun, float64 h = 3.4)
{
	pcParts->Box(0, 0, h - .5, x1, d, h, GrainPaint(sColour), FK_Desk);
	AddLegs(pcParts, .1, .1, x1 - .1, d - .1, h - .5, gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintPanel(const SPoint& p, const SPoint& n)
{
	if ((p.z < .5) || (p.z > 8) || (PyMod(p.z, 2.6) < .22) || (PyMod(p.x, 2.2) < .25))
	{
		return Rgb(76, 84, 86);
	}
	return (PyMod(p.x + p.z, 2.4) < .7) ? Rgb(108, 78, 92) : Rgb(148, 142, 124);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddMug(CSolids* pcParts, float64 x, float64 y, float64 z, const SPaint& sColour = Rgb(182, 176, 150))
{
	pcParts->Cylinder(2, x, y, .28, z, z + .55, sColour);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddShell(CSolids* pcParts, const CPaint& cCol, float64 h = 8.6)
{
	pcParts->Box(0, 0, 0, 5.4, 2.8, h, cCol, FK_Locker);
	pcParts->Box(0, 0, h, 5.6, 3, 9, gsIndoorsGun, FK_Locker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddFridge(CSolids* pcParts, const SPaint& sColour, float64 fSplit, const SPaint& sTrim)
{
	pcParts->Box(0, 0, 0, 3.2, 3, 7.2, [=](const SPoint& p, const SPoint& n)
	{
		if (n.y < .5)
		{
			return Times(sColour, .95);
		}
		if ((fabs(p.z - fSplit) < .13) || (p.z < .4))
		{
			return Rgb(52, 62, 64);
		}
		if (((2.5 < p.x) && (p.x < 2.8)) && ((fSplit - 2 < p.z) && (p.z < fSplit + 1.2)) && (fabs(p.z - fSplit) > .4))
		{
			return sTrim;
		}
		return sColour;
	}, FK_Fridge);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddWheel(CSolids* pcParts, float64 x)
{
	pcParts->Cylinder(0, 1.4, 1.4, 1.35, x, x + .2, [](const SPoint& p, const SPoint& n)
	{
		if (PyHypot(p.y - 1.4, p.z - 1.4) > 1.05)
		{
			return gsInk;
		}
		return (PyMod(atan2(p.z - 1.4, p.y - 1.4) * 2.5, 1) < .2) ? Rgb(150, 160, 156) : Rgb(62, 72, 76);
	}, FK_SwivelChair);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRugStripes(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("rug stripes", 1, 1, 2);
	AddFlat(pcModel, 7, 7, PaintStripes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRugDiamonds(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("rug diamonds", 1, 1, 2);
	AddFlat(pcModel, 7, 5, PaintDiamonds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRugRound(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("rug round", 1, 1, 1);
	pcModel->Cylinder(2, 3.5, 3.5, 3.4, 0, .16, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {Rgb(116, 66, 74), Rgb(74, 58, 88), Rgb(154, 116, 74), Rgb(74, 58, 88)};

		return asColours[PyRemainder((int32)(PyHypot(p.x - 3.5, p.y - 3.5) / .85), 4)];
	});
	pcModel->Room(0, 0, 0, 7, 7, 1, FK_PatternedCarpet);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRubberMat(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("rubber mat", 1, 1, 2);
	AddFlat(pcModel, 5, 3, [](const SPoint& p, const SPoint& n)
	{
		return ((n.z > .5) && (PyMod(p.x, .7) < .3) && (PyMod(p.y, .7) < .3)) ? Times(gsIndoorsRubber, 1.5) : gsIndoorsRubber;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFloorCables(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(58, 66, 70), Rgb(150, 82, 56), Rgb(58, 66, 70), Rgb(74, 110, 116)};
	const float64	afX[] = {1.6, 3.4, 5.2};
	CPythonRandom	cRandom;
	CModel*			pcModel;
	SPoint			as[5];
	int32			i;
	int32			j;

	pcModel = pcModels->Add("floor cables", 1, 1, 2);
	pcModel->Room(0, 2, 0, 7, 5, .7, FK_CableTray);
	cRandom.Init((uint32)4);
	for (i = 0; i < 4; i++)
	{
		as[0] = SPoint(0, 2.2 + i * .7, .5);
		for (j = 0; j < 3; j++)
		{
			as[j + 1] = SPoint(afX[j], 2.2 + i * .7 + cRandom.Uniform(-.8, .8), .5);
		}
		as[4] = SPoint(7, 2.4 + i * .6, .5);
		for (j = 0; j < 4; j++)
		{
			pcModel->ThinWire(as[j], as[j + 1], asColours[i], FK_Air, 2);
		}
	}
	cRandom.Kill();
	pcModel->Box(2.8, 2.9, 0, 4.2, 3.8, .8, Rgb(92, 104, 100), FK_CableTray);
	pcModel->Box(3, 3.8, .3, 3.3, 3.9, .5, gsRed)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFloorGrate(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("floor grate", 1, 1, 2);
	AddFlat(pcModel, 6, 4, [](const SPoint& p, const SPoint& n)
	{
		if (PyLesser(PyLesser(PyLesser(p.x, p.y), 6 - p.x), 4 - p.y) < .35)
		{
			return Rgb(118, 132, 126);
		}
		return ((PyMod(p.x, .6) < .28) || (PyMod(p.y, 2) < .2)) ? Rgb(96, 112, 108) : Rgb(14, 20, 24);
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFloorDrain(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("floor drain", 1, 1, 1);
	AddFlat(pcModel, 3, 3, [](const SPoint& p, const SPoint& n)
	{
		if ((1.05 < PyHypot(p.x - 1.5, p.y - 1.5)) && (PyHypot(p.x - 1.5, p.y - 1.5) < 1.35))
		{
			return Rgb(122, 134, 128);
		}
		return ((PyHypot(p.x - 1.5, p.y - 1.5) < 1.05) && (PyMod(p.x, .5) < .26)) ? Rgb(18, 24, 28) : Rgb(92, 106, 104);
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRobotVacuum(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("robot vacuum", 1, 1, 1);
	pcModel->Cylinder(2, 1.5, 1.5, 1.35, 0, .9, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyHypot(p.x - 1.5, p.y - 1.5) < .7)) ? Rgb(92, 104, 106) : Rgb(56, 66, 72); }, FK_CableTray);
	pcModel->Box(1.3, 1.3, .9, 1.7, 1.7, 1.1, gsGlowcyan)->Keep();
	pcModel->ThinWire(SPoint(.6, .7, .9), SPoint(.6, .7, 2), gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFoodTray(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("food tray", 1, 1, 1);
	pcModel->Box(0, 0, 0, 2.6, 1.8, .6, [](const SPoint& p, const SPoint& n)
	{
		return (PyLesser(PyLesser(PyLesser(p.x, p.y), 2.6 - p.x), 1.8 - p.y) < .15) ? Rgb(110, 124, 124) : Rgb(76, 90, 94);
	}, FK_CableTray);
	pcModel->Cylinder(2, .8, .9, .5, .6, .8, Rgb(150, 116, 74));
	pcModel->Cylinder(2, 1.9, .8, .3, .6, 1.2, gsBone);
}


//////////////////////////////////////////////////////////////////////////
//
// What's walked over (IsFlat, Props.cpp).
//
//////////////////////////////////////////////////////////////////////////
static void MakeFloors(CModels* pcModels)
{
	MakeRugStripes(pcModels);
	MakeRugDiamonds(pcModels);
	MakeRugRound(pcModels);
	MakeRubberMat(pcModels);
	MakeFloorCables(pcModels);
	MakeFloorGrate(pcModels);
	MakeFloorDrain(pcModels);
	MakeRobotVacuum(pcModels);
	MakeFoodTray(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeClothesPile(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(86, 98, 116), Rgb(146, 84, 62), Rgb(150, 148, 132), Rgb(76, 84, 70), Rgb(110, 74, 104), Rgb(60, 66, 72), Rgb(156, 122, 70)};
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	SPaint			sColour;
	float64			fRandom;
	float64			fRandom2;
	float64			fRandom3;
	float64			fRandom4;

	cRandom.Init(9);
	pcModel = pcModels->Add("clothes pile", 1, 1, 1);
	for (i = 0; i < 7; i++)
	{
		sColour = asColours[i];
		fRandom = cRandom.Uniform(.8, 2.6);
		fRandom2 = cRandom.Uniform(.8, 2.2);
		fRandom3 = cRandom.Uniform(.2, .9);
		fRandom4 = cRandom.Uniform(.5, .8);
		pcModel->Ball(SPoint(fRandom, fRandom2, fRandom3), fRandom4, sColour, FK_Rubbish);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRadiator(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("radiator");
	pcModel->Box(.3, .2, .7, 5.7, 1, 4.2, [](const SPoint& p, const SPoint& n) { return ((n.z < .5) && (PyMod(p.x, .7) < .24)) ? Times(gsBone, .55) : Times(gsBone, .92); }, FK_CoolingPipe);
	pcModel->Wire(SPoint(.5, .6, 0), SPoint(.5, .6, 1), gsCopper, FK_Air, 2);
	pcModel->Wire(SPoint(5.5, .6, 0), SPoint(5.5, .6, 1), gsCopper, FK_Air, 2);
	pcModel->Box(5.6, .4, 3.2, 6, .9, 3.7, gsRed2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePipeStack(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("pipe stack");
	pcModel->Cylinder(2, 1, 1, .8, 0, 13, [](const SPoint& p, const SPoint& n) { return Times(gsIndoorsTeal, (PyMod(p.z, 4) < .4) ? 1.35 : .8); }, FK_CoolingPipe);
	pcModel->Cylinder(2, 2.7, .9, .55, 0, 13, [](const SPoint& p, const SPoint& n) { return Times(gsCopper, (PyMod(p.z, 5) < .4) ? 1.3 : .85); }, FK_CoolingPipe);
	pcModel->Cylinder(2, 3.9, .8, .4, 0, 13, gsSteel, FK_CoolingPipe);
	pcModel->Cylinder(1, 2.7, 5, .75, 1.5, 1.9, gsRed2);
	pcModel->Box(.4, 0, 8.5, 4.4, .5, 9.1, gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFuseCabinet(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{.8, gsSteel}, {2.4, Rgb(150, 82, 56)}};
	CModel*	pcModel;
	int32	i;
	int32	j;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("fuse cabinet");
	pcModel->Box(0, 0, 3, 3.4, 1.2, 8, [](const SPoint& p, const SPoint& n)
	{
		if (n.y < .5)
		{
			return Times(gsIndoorsGun, 1.25);
		}
		return (((.4 < p.x) && (p.x < 3)) && ((3.6 < p.z) && (p.z < 7.4))) ? Rgb(36, 46, 50) : Times(gsIndoorsGun, 1.25);
	}, FK_FuseBox);
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 3; j++)
		{
			pcModel->Box(.6 + i * .6, 1.2, 4 + j * 1.1, .95 + i * .6, 1.4, 4.7 + j * 1.1, ((i + j) % 3 != 0) ? Rgb(206, 196, 160) : gsRed2);
		}
	}
	for (i = 0; i < 2; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Wire(SPoint(x, .5, 0), SPoint(x, .5, 3), sColour, FK_Conduit, 2);
	}
	pcModel->Box(1.5, 1.2, 7.5, 1.9, 1.35, 7.8, gsGreenglow)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAirDuct(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("air duct");
	pcModel->Box(0, 0, 0, 5.6, 2.6, 8, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((4.6 < p.z) && (p.z < 7.4)) && ((.7 < p.x) && (p.x < 4.9)) && (PyMod(p.z, .6) < .3))
		{
			return Times(gsSteelblue, .6);
		}
		return (PyMod(p.z, 4) < .15) ? Rgb(44, 56, 62) : gsSteelblue;
	}, FK_VentGrille);
	pcModel->Box(1, .3, 8, 4.6, 2.2, 13, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 1.6) < .2) ? Times(gsSteel, .7) : gsSteel; }, FK_VentGrille);
	pcModel->Box(.8, 2.6, 1.6, 2.2, 2.8, 3, gsInk);
	pcModel->Box(1, 2.8, 2.4, 1.3, 2.9, 2.7, gsAmber)->Keep();
	pcModel->Box(1.6, 2.8, 2.4, 1.9, 2.9, 2.7, gsGreenglow)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDehumidifier(CModels* pcModels)
{
	const float64	afX[] = {.5, 2.7};
	const float64	afY[] = {.4, 1.8};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("dehumidifier");
	pcModel->Box(.2, 0, .5, 3, 2.2, 4.6, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && ((1.8 < p.z) && (p.z < 4)) && (PyMod(p.z, .5) < .24)) ? Times(gsCream, .5) : gsCream; }, FK_CoolingPipe);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Ball(SPoint(x, y, .3), .3, gsDark);
		}
	}
	pcModel->Box(2.3, 2.2, 1, 2.6, 2.3, 1.3, gsGlowcyan)->Keep();
	pcModel->ThinWire(SPoint(1.6, .4, 4.6), SPoint(1.6, .4, 5.6), gsDark);
	pcModel->ThinWire(SPoint(1.6, .4, 5.6), SPoint(1.6, 1.6, 5.6), gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDripBucket(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("drip bucket", 1, 1, 1);
	pcModel->Cone(2, 1.2, 1.2, .75, 1.05, 0, 1.9, Rgb(112, 126, 130), FK_Bin);
	pcModel->Cylinder(2, 1.2, 1.2, .85, 1.9, 1.95, Rgb(60, 92, 108));
	pcModel->ThinWire(SPoint(1.2, 1.2, 1.9), SPoint(1.2, 1.2, 13), Rgb(92, 122, 134));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeServices(CModels* pcModels)
{
	MakeClothesPile(pcModels);
	MakeRadiator(pcModels);
	MakePipeStack(pcModels);
	MakeFuseCabinet(pcModels);
	MakeAirDuct(pcModels);
	MakeDehumidifier(pcModels);
	MakeDripBucket(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHomeComputer(CModels* pcModels)
{
	const SPaint	asColours[] = {gsRed, gsAmber};
	CModel*			pcModel;
	int32			i;
	int32			j;

	pcModel = pcModels->Add("home computer");
	AddBench(pcModel, 6.6, 3.4);
	pcModel->Box(.5, .3, 3.4, 5.9, 1.9, 4.9, [](const SPoint& p, const SPoint& n) { return ((n.y < .5) || (p.z > 4.6)) ? Rgb(150, 154, 140) : Rgb(44, 52, 56); }, FK_ComputerTerminalDisplay);
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Box(.9 + i * .55, 1.9, 4 + j * .4, 1.15 + i * .55, 2, 4.18 + j * .4, ((i * 5 + j * 3) % 4 != 0) ? asColours[(i * 3 + j) % 2] : Rgb(70, 30, 30))->Keep();
		}
	}
	pcModel->Box(1.4, .3, 4.9, 4.2, 1.8, 7, Rgb(112, 118, 110), FK_CRTTelevision);
	AddFace(pcModel, 1.7, 5.2, 2.2, 1.5, 1.82, [](float64 u, float64 v)
	{
		return ((PyMod(v, .4) > .18) && (PyMod(u * 1.9 + (int32)(v / .4) * 1.1, 2.3) > .7)) ? gsGreenglow : Rgb(18, 44, 34);
	});
	pcModel->Box(4.6, .5, 4.9, 5.6, 1.7, 5.7, Rgb(150, 84, 56));
	pcModel->Box(1.2, 2.2, 3.4, 4.4, 3.2, 3.8, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .5) < .32) ? Rgb(50, 56, 58) : Rgb(164, 160, 140); }, FK_Keyboard);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeReelRecorder(CModels* pcModels)
{
	const float64	afX[] = {1.25, 3.15};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("reel recorder");
	pcModel->Box(0, .1, 0, 4.4, 2.3, 2.6, DoorsPaint(gsIndoorsGun, SNumbers(2.2)), FK_Shelf);
	pcModel->Box(.2, .3, 2.6, 4.2, 2, 6.4, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? Rgb(62, 72, 76) : Rgb(110, 120, 116); }, FK_ReelTapeRecorder);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(1, x, 5.2, .85, 2, 2.2, i != 0 ? Rgb(176, 180, 164) : Rgb(150, 96, 62));
		pcModel->Cylinder(1, x, 5.2, .3, 2.2, 2.3, gsInk);
	}
	AddKnobs(pcModel, .6, 2.4, 3.4, 2, 3);
	pcModel->Box(2.7, 2, 3.1, 3.9, 2.1, 3.7, gsGlowamber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSynthesiser(CModels* pcModels)
{
	const struct {float64 x; float64 d;}	asRows[] = {{.8, .6}, {6, -.6}};
	const struct {float64 x; float64 d;}	asRows2[] = {{.8, .6}, {6, -.6}};
	const SPaint asColours[] = {Rgb(206, 116, 60), Rgb(110, 190, 186), Rgb(196, 188, 150)};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	d;
	int32	j;

	pcModel = pcModels->Add("synthesiser");
	for (i = 0; i < 2; i++)
	{
		x = asRows[i].x;
		d = asRows[i].d;
		pcModel->Wire(SPoint(x, .6, 0), SPoint(x + d, 2.4, 3), gsPale, FK_Pole, 2);
	}
	for (i = 0; i < 2; i++)
	{
		x = asRows2[i].x;
		d = asRows2[i].d;
		pcModel->Wire(SPoint(x, 2.4, 0), SPoint(x + d, .6, 3), gsPale, FK_Pole, 2);
	}
	pcModel->Box(0, .3, 3, 7, 3, 3.8, Rgb(54, 62, 68), FK_Desk);
	pcModel->Box(0, .2, 3.8, 7, 1.4, 6, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? Rgb(40, 48, 54) : Rgb(90, 100, 100); }, FK_Desk);
	for (i = 0; i < 15; i++)
	{
		pcModel->Box(.3 + i * .42, 1.8, 3.8, .3 + i * .42 + .36, 3, 4, ((i % 7 != 1) && (i % 7 != 3) && (i % 7 != 5)) ? Rgb(196, 192, 172) : Rgb(28, 30, 34));
	}
	for (i = 0; i < 9; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Box(.5 + i * .55, 1.4, 4.3 + j * .7, .7 + i * .55, 1.6, 4.5 + j * .7, asColours[(i + j) % 3]);
		}
	}
	for (i = 0; i < 4; i++)
	{
		pcModel->ThinWire(SPoint(1 + i, 1.5, 4.4), SPoint(2.2 + i * 1.1, 1.5, 5.4), (i % 2 != 0) ? Rgb(214, 122, 62) : Rgb(90, 170, 170));
	}
	pcModel->Box(5.7, 1.4, 4.4, 6.6, 1.5, 5.2, gsGlowpink)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHamRadio(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("ham radio");
	AddBench(pcModel, 6, 3);
	pcModel->Box(.4, .3, 3.4, 3.6, 2, 5.6, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? Rgb(52, 62, 62) : Rgb(98, 110, 102); }, FK_RadioSet);
	pcModel->Box(.7, 2, 4.6, 2.2, 2.1, 5.2, gsGlowamber)->Keep();
	pcModel->Cylinder(1, 2.9, 4.9, .45, 2, 2.2, Rgb(170, 172, 156));
	AddKnobs(pcModel, .6, 3.4, 4, 2, 5);
	pcModel->Box(3.9, .4, 3.4, 5.6, 1.8, 4.8, Rgb(78, 90, 96), FK_RadioSet);
	pcModel->Cylinder(1, 4.75, 4.1, .5, 1.8, 1.9, gsInk);
	pcModel->ThinWire(SPoint(5, 1, 4.8), SPoint(5.3, .5, 9.5), gsPale);
	pcModel->ThinWire(SPoint(4.2, 2.6, 3.4), SPoint(4.2, 2.6, 4.7), gsDark, FK_Air, 2);
	pcModel->Ball(SPoint(4.2, 2.6, 4.9), .3, Rgb(132, 140, 132));
	pcModel->Box(1, 2.2, 3.4, 2.4, 2.9, 3.6, Rgb(164, 158, 134));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOscilloscope(CModels* pcModels)
{
	const float64	afX[] = {.3, 2.9};
	const float64	afY[] = {.3, 2.3};
	const float64	afX2[] = {.4, 2.8};
	const float64	afY2[] = {.4, 2.2};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("oscilloscope");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Wire(SPoint(x, y, .4), SPoint(x, y, 5), gsPale, FK_Pole, 2);
		}
	}
	pcModel->Box(.1, .1, 1, 3.1, 2.5, 1.4, gsIndoorsGun, FK_Shelf);
	pcModel->Box(.4, .4, 1.4, 2.7, 2.2, 2.6, Rgb(116, 84, 60));
	pcModel->Box(.1, .1, 3.4, 3.1, 2.5, 3.8, gsIndoorsGun, FK_Shelf);
	pcModel->Box(.2, .2, 3.8, 3, 2.3, 6.2, Rgb(104, 122, 122), FK_MonitorBank);
	AddFace(pcModel, .4, 4.2, 1.5, 1.6, 2.32, ScopeTexture(1.5, 1.6, gsGreenglow));
	AddKnobs(pcModel, 2, 2.9, 4.5, 2.3, 2);
	AddKnobs(pcModel, 2, 2.9, 5.4, 2.3, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		for (j = 0; j < 2; j++)
		{
			y = afY2[j];
			pcModel->Ball(SPoint(x, y, .25), .25, gsInk);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDeadSets(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 z; float64 w; float64 h; SPaint sColour;}	asRows[] =
	{
		{0, .2, 0, 3.4, 2.8, Rgb(92, 100, 98)},
		{3.5, .1, 0, 3, 2.4, Rgb(116, 112, 96)},
		{.4, 0, 2.8, 2.9, 2.3, Rgb(72, 84, 90)},
		{3.6, .2, 2.4, 2.7, 2.2, Rgb(100, 92, 84)},
		{1.6, .1, 5.1, 2.8, 2.2, Rgb(84, 98, 98)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	z;
	float64	w;
	float64	h;
	SPaint	sColour;

	pcModel = pcModels->Add("dead sets");
	for (i = 0; i < 5; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		z = asRows[i].z;
		w = asRows[i].w;
		h = asRows[i].h;
		sColour = asRows[i].sColour;
		pcModel->Box(x, y, z, x + w, y + 2, z + h, sColour, FK_CRTTelevision);
		pcModel->Picture(SPoint(x + .3, y + 2.02, z + .35), SPoint(x + w - .8, y + 2.02, z + .35), SPoint(x + .3, y + 2.02, z + h - .35), [](float64 u, float64 v) { return (fabs(u - v) < .3) ? Rgb(74, 88, 92) : Rgb(30, 40, 44); });
	}
	pcModel->ThinWire(SPoint(2.6, .8, 7.3), SPoint(1.6, .8, 8.9), gsPale);
	pcModel->ThinWire(SPoint(2.8, .8, 7.3), SPoint(4, .8, 8.7), gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMachines(CModels* pcModels)
{
	MakeHomeComputer(pcModels);
	MakeReelRecorder(pcModels);
	MakeSynthesiser(pcModels);
	MakeHamRadio(pcModels);
	MakeOscilloscope(pcModels);
	MakeDeadSets(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFloorNeon(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("floor neon");
	pcModel->Box(.4, .2, 0, 4.6, 1.6, .5, gsDark, FK_LampPost);
	pcModel->Wire(SPoint(1, .8, .5), SPoint(1, .8, 6), Rgb(92, 104, 104), FK_LampPost, 2);
	pcModel->Wire(SPoint(4, .8, .5), SPoint(4, .8, 6), Rgb(92, 104, 104), FK_LampPost, 2);
	AddFace(pcModel, .3, 1.6, 4.4, 4.6, .95, [](float64 u, float64 v)
	{
		if (fabs(PyHypot(u - 2.2, v - 2.5) - 1.7) < .22)
		{
			return gsGlowpink;
		}
		if (((fabs(v - 2.5 - (u - 2.2) * .8) < .24) || (fabs(v - 2.5 + (u - 2.2) * .8) < .24)) && (PyHypot(u - 2.2, v - 2.5) < 1.2))
		{
			return gsGlowcyan;
		}
		return Open();
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLavaLamp(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("lava lamp", 1, 1, 1);
	pcModel->Box(0, 0, 0, 2.2, 2.2, 2.4, GrainPaint(Rgb(86, 98, 98)), FK_Shelf);
	pcModel->Cone(2, 1.1, 1.1, .55, .4, 2.4, 3.1, Rgb(150, 152, 140));
	pcModel->Cone(2, 1.1, 1.1, .5, .3, 3.1, 5.3, [](const SPoint& p, const SPoint& n) { return (sin(p.z * 3.1 + p.x) > .25) ? Rgb(255, 120, 70) : Rgb(188, 70, 128); }, FK_StreetLamp)->Keep();
	pcModel->Cone(2, 1.1, 1.1, .32, .2, 5.3, 5.8, Rgb(150, 152, 140));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFishTank(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("fish tank");
	pcModel->Box(0, .1, 0, 5, 2.3, 2.8, DoorsPaint(gsIndoorsGun, SNumbers(1.7, 3.4)), FK_Shelf);
	pcModel->Box(.1, .2, 2.8, 4.9, 2.2, 5.6, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(96, 206, 214);
		}
		if ((PyMod(p.x * 2.1, 1.5) < .28) && (p.z < 4.4 + sin(p.x * 5) * .5))
		{
			return Rgb(58, 120, 92);
		}
		if (p.z < 3.2)
		{
			return Rgb(150, 132, 96);
		}
		return ((PyMod(p.x * 1.3 + p.z * 2.7, 3.4) < .3) && (p.z > 3.6)) ? Rgb(255, 154, 76) : Rgb(40, 122, 146);
	}, FK_Water)->Keep();
	pcModel->Box(.1, .2, 5.6, 4.9, 2.2, 6, gsDark, FK_Shelf);
	pcModel->Box(.4, 2.2, 5.5, 4.6, 2.3, 5.7, Rgb(190, 246, 246))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGrowShelf(CModels* pcModels)
{
	const float64	afX[] = {0, 4.5};
	const float64	afY[] = {0, 1.7};
	const float64	afZ[] = {.6, 2.9, 5.2};
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	float64			x;
	int32			j;
	float64			y;
	float64			z;
	float64			fRandom;
	float64			fRandom2;

	cRandom.Init(3);
	pcModel = pcModels->Add("grow shelf");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 0, x + .3, y + .3, 7.6, gsSteel, FK_Shelf);
		}
	}
	for (j = 0; j < 3; j++)
	{
		z = afZ[j];
		pcModel->Box(0, 0, z, 4.8, 2, z + .25, gsSteel, FK_Shelf);
		pcModel->Box(.3, .3, z + .25, 4.5, 1.8, z + .8, Rgb(70, 62, 56), FK_PottedPlant);
		for (i = 0; i < 6; i++)
		{
			fRandom = cRandom.Random();
			fRandom2 = cRandom.Uniform(.75, 1.25);
			pcModel->Ball(SPoint(.7 + i * .62, .7 + i % 2 * .6, z + 1.1 + fRandom * .4), .42, Times(Rgb(86, 156, 84), fRandom2), FK_PottedPlant);
		}
		pcModel->Box(.4, .8, z + 2.1, 4.4, 1.2, z + 2.3, Rgb(214, 120, 255))->Keep();
	}
	pcModel->Box(0, 0, 7.4, 4.8, 2, 7.6, gsSteel, FK_Shelf);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePaperLamp(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("paper lamp", 1, 1, 1);
	pcModel->Box(.2, .2, 0, 2, 2, .3, gsDark, FK_LampPost);
	pcModel->Box(.3, .3, .3, 1.9, 1.9, 5, [](const SPoint& p, const SPoint& n)
	{
		if (((PyLesser(p.x - .3, 1.9 - p.x) < .14) && (PyLesser(p.y - .3, 1.9 - p.y) < .14)) || (PyMod(p.z - .3, 1.55) < .14))
		{
			return Rgb(62, 70, 72);
		}
		return Rgb(255, 214, 142);
	}, FK_StreetLamp)->Keep();
	pcModel->Box(.2, .2, 5, 2, 2, 5.3, gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLights(CModels* pcModels)
{
	MakeFloorNeon(pcModels);
	MakeLavaLamp(pcModels);
	MakeFishTank(pcModels);
	MakeGrowShelf(pcModels);
	MakePaperLamp(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLaundryBasket(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("laundry basket", 1, 1, 1);
	pcModel->Cone(2, 1.3, 1.3, .95, 1.2, 0, 2.8, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.z, .7) < .24) && (PyMod(p.x - p.y, .7) < .4)) ? Rgb(52, 66, 72) : Rgb(112, 130, 134); }, FK_Bin);
	pcModel->Ball(SPoint(1, 1.2, 2.9), .7, Rgb(150, 148, 132));
	pcModel->Ball(SPoint(1.8, 1.5, 2.8), .55, Rgb(146, 84, 62));
	pcModel->ThinWire(SPoint(2.2, 2.2, 2.8), SPoint(2.5, 2.6, 1.2), Rgb(86, 98, 116), FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeIroningBoard(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("ironing board", 1, 1, 2);
	pcModel->Wire(SPoint(1, 1, 0), SPoint(5, 1, 3.4), gsPale, FK_Pole, 2);
	pcModel->Wire(SPoint(5, 1, 0), SPoint(1, 1, 3.4), gsPale, FK_Pole, 2);
	pcModel->Box(.2, .3, 3.4, 5.9, 1.8, 3.8, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x + p.y, 1.2) < .6) ? Rgb(92, 118, 126) : Rgb(150, 154, 142); }, FK_Bench);
	pcModel->Box(4.4, .6, 3.8, 5.7, 1.4, 4.2, gsSteel);
	pcModel->Box(4.6, .8, 4.2, 5.6, 1.2, 4.8, gsRed2);
	pcModel->ThinWire(SPoint(5.6, 1, 4.6), SPoint(6, .4, 6.4), gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeVacuumCleaner(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("vacuum cleaner");
	pcModel->Cylinder(0, 1.2, 1.1, 1, .4, 3.2, Rgb(170, 76, 52), FK_Bin);
	pcModel->Cylinder(0, 1.2, 1.1, .75, 3.2, 3.6, gsPale);
	pcModel->Box(.8, .3, 0, 2.8, 2.1, .4, gsDark);
	pcModel->ThinWire(SPoint(3.6, 1.2, 1.2), SPoint(4.4, 1.2, 2.6), gsInk, FK_Air, 2);
	pcModel->ThinWire(SPoint(4.4, 1.2, 2.6), SPoint(4.2, .6, 5), gsInk, FK_Air, 2);
	pcModel->ThinWire(SPoint(4.2, .6, 5), SPoint(4.6, 1.8, .4), gsPale, FK_Air, 2);
	pcModel->Box(3.9, 1.6, 0, 5, 2.3, .4, gsInk, FK_Bin);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeRubbishBin(CModels* pcModels, const char* szName)
{
	CModel*	pcModel;

	pcModel = pcModels->Add(szName, 1, 1, 1);
	pcModel->Cone(2, 1, 1, .8, .95, 0, 3, [](const SPoint& p, const SPoint& n) { return (p.z > 2.6) ? Times(Rgb(86, 100, 104), .7) : Rgb(86, 100, 104); }, FK_Bin);
	pcModel->Cylinder(2, 1, 1, .95, 3, 3.3, Rgb(116, 130, 130));
	pcModel->Box(.7, 1.8, .1, 1.3, 2.2, .4, gsInk);
	pcModel->Box(1.2, .8, 3.3, 1.9, 1.4, 3.6, Rgb(162, 156, 134));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFoldingScreen(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("folding screen");
	pcModel->Box(0, 0, 0, 2.3, .5, 8.4, PaintPanel, FK_InsidePartition);
	pcModel->Box(2.3, .5, 0, 4.6, 1, 8.4, PaintPanel, FK_InsidePartition);
	pcModel->Box(4.6, 0, 0, 6.9, .5, 8.4, PaintPanel, FK_InsidePartition);
	pcModel->Room(0, 0, 0, 7, 1, 8, FK_InsidePartition);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBathroomCabinet(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("bathroom cabinet");
	pcModel->Box(0, 0, 5.4, 3, 1, 8.2, gsHomesEnamel, FK_MirroredGlass);
	pcModel->Picture(SPoint(.2, 1.02, 5.6), SPoint(2.8, 1.02, 5.6), SPoint(.2, 1.02, 8), [](float64 u, float64 v)
	{
		if (fabs(u - 1.3) < .08)
		{
			return Rgb(62, 74, 78);
		}
		return (PyMod(u + v, 2.4) < .5) ? Rgb(184, 202, 198) : Rgb(132, 158, 162);
	});
	pcModel->Box(.4, .4, 8.2, 2.6, .9, 8.5, Rgb(246, 240, 206))->Keep();
	pcModel->Box(.2, 0, 4.4, 2.8, .8, 4.7, gsSteel);
	AddBottles(pcModel, .5, 2.5, .4, 4.7, 5, .6);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWeightsBench(CModels* pcModels)
{
	const float64	afX[] = {.9, 3.4};
	const float64	afX2[] = {.1, 4.1};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("weights bench");
	pcModel->Box(1.4, .6, 1.6, 3.2, 6, 2.1, Rgb(44, 50, 56), FK_Bench);
	pcModel->Box(2, 1, 0, 2.6, 1.6, 1.6, gsSteel, FK_Bench);
	pcModel->Box(2, 5, 0, 2.6, 5.6, 1.6, gsSteel, FK_Bench);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 1, 0, x + .35, 1.4, 4.4, gsSteel, FK_Pole);
	}
	pcModel->Wire(SPoint(-.0, 1.2, 4.5), SPoint(4.6, 1.2, 4.5), gsPale, FK_Air, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Cylinder(0, 1.2, 4.5, 1.1, x, x + .4, gsInk);
	}
	pcModel->Cylinder(2, 4, 4.6, .7, 0, .5, gsInk, FK_Bench);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSewingMachine(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("sewing machine");
	pcModel->Box(0, 0, 2.8, 5, 2.6, 3.2, GrainPaint(Rgb(98, 110, 108)), FK_Desk);
	AddLegs(pcModel, .1, .1, 4.9, 2.5, 2.8, gsInk);
	pcModel->Wire(SPoint(.8, 1.3, .5), SPoint(4.2, 1.3, .5), gsInk, FK_Air, 2);
	pcModel->Box(1, .8, 3.2, 1.8, 1.6, 4.9, Rgb(52, 62, 66), FK_Desk);
	pcModel->Box(1, .8, 4.6, 3.8, 1.6, 5.2, Rgb(52, 62, 66), FK_Desk);
	pcModel->Box(3.2, .8, 3.2, 3.8, 1.6, 4.6, Rgb(52, 62, 66));
	pcModel->Cylinder(0, 1.2, 4.6, .6, .7, .95, gsSteel);
	pcModel->Quad(SPoint(2, 1, 3.25), SPoint(4.8, 1, 3.25), SPoint(2, 2.6, 3.25), gsRustCloth);
	pcModel->Quad(SPoint(3, 2.62, 1.6), SPoint(4.8, 2.62, 1.6), SPoint(3, 2.62, 3.2), Times(gsRustCloth, .8));
	pcModel->Box(3.3, 1.6, 4.3, 3.7, 1.7, 4.5, Rgb(255, 226, 150))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHousehold(CModels* pcModels)
{
	MakeLaundryBasket(pcModels);
	MakeIroningBoard(pcModels);
	MakeVacuumCleaner(pcModels);
	MakeRubbishBin(pcModels, "rubbish bin");
	MakeFoldingScreen(pcModels);
	MakeBathroomCabinet(pcModels);
	MakeWeightsBench(pcModels);
	MakeSewingMachine(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeToyBox(CModels* pcModels)
{
	const float64	afX[] = {4.6, 5.2};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("toy box");
	pcModel->Box(0, 0, 0, 4, 2.4, 2.2, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {gsOrange, gsIndoorsTeal, Rgb(176, 150, 70)};
		const SPaint	asColours2[] = {gsOrange, gsIndoorsTeal, Rgb(176, 150, 70)};

		if (p.z > 1.9)
		{
			return Rgb(62, 74, 82);
		}
		if ((n.y > .5) && ((.5 < p.z) && (p.z < 1.5)))
		{
			return asColours2[PyRemainder((int32)(p.x / 1.35), 3)];
		}
		return Rgb(84, 100, 110);
	}, FK_CardboardBox);
	pcModel->Ball(SPoint(1, 1.2, 2.5), .6, gsRed2);
	pcModel->Box(1.9, .7, 2, 2.9, 1.7, 3, Rgb(96, 176, 170));
	pcModel->Cylinder(2, 3.3, 1.3, .3, 2, 3.4, Rgb(206, 170, 76));
	pcModel->Box(4.3, .8, 0, 5.4, 1.5, .7, gsOrange, FK_CardboardBox);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Ball(SPoint(x, 1.5, .2), .22, gsInk);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHighChair(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("high chair");
	AddLegs(pcModel, .1, .1, 2.5, 2.5, 3.4, gsSteel, FK_SwivelChair, .35);
	pcModel->Box(.4, .4, 3.2, 2.2, 2, 3.6, gsIndoorsTeal, FK_SwivelChair);
	pcModel->Box(.4, .3, 3.6, 2.2, .6, 6, gsIndoorsTeal, FK_SwivelChair);
	pcModel->Box(.1, 1.8, 4.4, 2.5, 2.9, 4.7, gsBone, FK_SwivelChair);
	pcModel->Cylinder(2, 1, 2.3, .3, 4.7, 5, gsOrange);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePram(CModels* pcModels)
{
	const float64	afX[] = {.3, 2.4};
	const float64	afY[] = {1, 3.8};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("pram");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Cylinder(0, y, .7, .65, x, x + .2, gsInk, FK_Pole);
		}
	}
	pcModel->Box(.4, .6, 1.4, 2.5, 4.2, 2.8, Rgb(74, 84, 116), FK_Bench);
	pcModel->Box(.4, .6, 2.8, 2.5, 2, 4.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.y, .7) > .15) ? Rgb(92, 102, 136) : Rgb(58, 66, 92); }, FK_Bench);
	pcModel->Box(.6, 2.2, 2.8, 2.3, 4, 3, Rgb(176, 172, 150));
	pcModel->ThinWire(SPoint(.6, 4.2, 2.6), SPoint(.6, 5.4, 4.2), gsPale, FK_Air, 2);
	pcModel->ThinWire(SPoint(2.3, 4.2, 2.6), SPoint(2.3, 5.4, 4.2), gsPale, FK_Air, 2);
	pcModel->ThinWire(SPoint(.6, 5.4, 4.2), SPoint(2.3, 5.4, 4.2), gsPale, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChildren(CModels* pcModels)
{
	MakeToyBox(pcModels);
	MakeHighChair(pcModels);
	MakePram(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// On both arms of a sofa that's x1 wide and d deep.
//
//////////////////////////////////////////////////////////////////////////
static void AddSteelEnds(CSolids* pcParts, float64 x1, float64 d, float64 w)
{
	pcParts->Box(0, .3, 0, w, d, 3.3, gsPale, FK_BoothSeat);
	pcParts->Box(x1 - w, .3, 0, x1, d, 3.3, gsPale, FK_BoothSeat);
}


//////////////////////////////////////////////////////////////////////////
//
// Sofas on 7 by 4: a black vinyl one with steel ends, and one in a patched green cord.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSofa2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("sofa 2");
	pcModel->TakeCellsOf(pcModels->Get("sofa"));
	AddSofa(pcModel, 7, 3.4, Rgb(58, 66, 74), 3, 3.8, .5);
	AddSteelEnds(pcModel, 7, 3.4, .25);
	pcModel->Box(4.6, 1.3, 2.2, 5.9, 2, 3.2, Rgb(190, 102, 64));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSofa3(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("sofa 3");
	pcModel->TakeCellsOf(pcModels->Get("sofa"));
	AddSofa(pcModel, 7, 3.4, Rgb(92, 116, 100), 2, 4.2, 1);
	pcModel->Picture(SPoint(1.4, 1.1, 2.4), SPoint(3.2, 1.1, 2.4), SPoint(1.4, 1.25, 4.24), [](float64 u, float64 v) { return (PyRemainder((int32)(u * 2) + (int32)(v * 2), 2) != 0) ? Rgb(150, 120, 76) : Rgb(112, 70, 74); });
	pcModel->Quad(SPoint(3.7, 3.52, 1.3), SPoint(5, 3.52, 1.3), SPoint(3.7, 3.52, 2.2), Rgb(124, 112, 78));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArmchair2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("armchair 2");
	pcModel->TakeCellsOf(pcModels->Get("armchair"));
	AddSofa(pcModel, 3.8, 3.6, Rgb(86, 78, 116), 1, 4.4, .8);
	pcModel->Box(1.1, 1.3, 2.2, 2.6, 1.9, 3.4, Rgb(170, 154, 90));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArmchair3(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("armchair 3");
	pcModel->TakeCellsOf(pcModels->Get("armchair"));
	AddSofa(pcModel, 3.8, 3.6, Rgb(72, 104, 110), 1, 4.2, .6);
	AddSteelEnds(pcModel, 3.8, 3.6, .3);
	pcModel->Box(0, 0, 3.6, 3.8, .6, 4.4, Rgb(72, 104, 110), FK_BoothSeat);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSingleBed2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("single bed 2", 1, 2);
	pcModel->TakeCellsOf(pcModels->Get("single bed"));
	AddBed(pcModel, 4, Rgb(112, 72, 78), Rgb(56, 64, 70));
	pcModel->Picture(SPoint(.05, BED_BACK + 4, 2.7), SPoint(3.95, BED_BACK + 4, 2.7), SPoint(.05, BED_BACK + 9, 2.7), [](float64 u, float64 v) { return (PyRemainder((int32)u + (int32)v, 2) != 0) ? Rgb(150, 132, 96) : Rgb(112, 72, 78); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSingleBed3(CModels* pcModels)
{
	const float64	afX[] = {.5, 1.5, 2.5, 3.5};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("single bed 3", 1, 2);
	pcModel->TakeCellsOf(pcModels->Get("single bed"));
	AddBed(pcModel, 4, Rgb(90, 110, 86), Rgb(104, 114, 118), 1.5, 1, Rgb(66, 80, 70));
	for (i = 0; i < 4; i++)
	{
		x = afX[i];
		pcModel->Wire(SPoint(x, BED_BACK + .2, 1), SPoint(x, BED_BACK + .2, 5), gsPale);
	}
	pcModel->Wire(SPoint(0, BED_BACK + .2, 5), SPoint(4, BED_BACK + .2, 5), gsPale, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSingleBed4(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("single bed 4", 1, 2);
	pcModel->TakeCellsOf(pcModels->Get("single bed"));
	AddBed(pcModel, 4, Rgb(58, 74, 122), Rgb(176, 88, 54));
	pcModel->Picture(SPoint(.05, BED_BACK + 3.4, 2.7), SPoint(3.95, BED_BACK + 3.4, 2.7), SPoint(.05, BED_BACK + 9.9, 2.7), [](float64 u, float64 v) { return (PyHypot(PyMod(u, 1.3) - .6, PyMod(v, 1.3) - .6) < .2) ? Rgb(240, 214, 130) : Open(); });
	pcModel->Box(.2, BED_BACK + .1, 4, 1, BED_BACK + .45, 5.4, Rgb(196, 190, 164), FK_Bunk);
	pcModel->Box(3, BED_BACK + .1, 4, 3.8, BED_BACK + .45, 5.4, Rgb(196, 190, 164), FK_Bunk);
	pcModel->Ball(SPoint(3.2, BED_BACK + 1.9, 3.4), .45, Rgb(150, 104, 66));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenTable2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen table 2", 1, 1, 1);
	pcModel->TakeCellsOf(pcModels->Get("kitchen table"));
	pcModel->Box(0, 0, 3, 4, 4, 3.4, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return (PyRemainder((int32)(p.x * 1.5) + (int32)(p.y * 1.5), 2) != 0) ? Rgb(62, 72, 78) : Rgb(142, 148, 138);
		}
		return gsPale;
	}, FK_Desk);
	AddLegs(pcModel, .1, .1, 3.9, 3.9, 3, gsPale);
	pcModel->Box(.6, 2.4, 3.4, 2, 3.4, 3.5, Rgb(164, 158, 134));
	AddMug(pcModel, 2.9, 1.2, 3.4, gsIndoorsTeal);
	pcModel->Cylinder(2, 1.4, 1.1, .3, 3.4, 4.6, Rgb(96, 150, 104));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenTable3(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen table 3", 1, 1, 1);
	pcModel->TakeCellsOf(pcModels->Get("kitchen table"));
	pcModel->Box(0, 0, 3, 4, 4, 3.4, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) && (PyLesser(PyLesser(PyLesser(p.x, p.y), 4 - p.x), 4 - p.y) > .3))
		{
			return Rgb(158, 82, 60);
		}
		return Rgb(74, 84, 88);
	}, FK_Desk);
	AddLegs(pcModel, .1, .1, 3.9, 3.9, 3, gsDark);
	pcModel->Cylinder(2, 2, 2, .7, 3.4, 4.3, Rgb(118, 134, 130));
	AddMug(pcModel, .9, 2.9, 3.4);
	AddMug(pcModel, 3.1, 1, 3.4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenChair2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen chair 2");
	pcModel->TakeCellsOf(pcModels->Get("kitchen chair"));
	AddChair(pcModel, 0, 0, Rgb(168, 84, 56));
	pcModel->Box(.3, 0, 2.8, 1.7, .42, 4, Rgb(120, 58, 44));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenChair3(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen chair 3");
	pcModel->TakeCellsOf(pcModels->Get("kitchen chair"));
	AddChair(pcModel, 0, 0, Rgb(82, 96, 72));
	pcModel->Quad(SPoint(.05, .05, 2.5), SPoint(1.95, .05, 2.5), SPoint(.05, 1.95, 2.5), Rgb(152, 142, 104));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWardrobe2(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("wardrobe 2");
	pcModel->TakeCellsOf(pcModels->Get("wardrobe"));
	AddShell(pcModel, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((fabs(p.x - 1.8) < .12) || (fabs(p.x - 3.6) < .12) || (p.z < .4)))
		{
			return Times(Rgb(96, 116, 112), .55);
		}
		if ((n.y > .5) && ((6.6 < p.z) && (p.z < 7.8)) && (PyMod(p.z, .4) < .2) && ((.4 < PyMod(p.x, 1.8)) && (PyMod(p.x, 1.8) < 1.4)))
		{
			return Rgb(44, 56, 60);
		}
		return Rgb(96, 116, 112);
	});
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(1.35 + i * 1.8, 2.8, 4, 1.55 + i * 1.8, 3, 4.8, gsPale);
	}
	pcModel->Room(1, 0, 9, 4, 3, 10, FK_CardboardBox);
	pcModel->Box(1, .4, 9, 3.6, 2.4, 9.9, Rgb(112, 82, 62));
	pcModel->Room(1, 1, 10, 3, 2, 11, FK_CardboardBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWardrobe3(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wardrobe 3");
	pcModel->TakeCellsOf(pcModels->Get("wardrobe"));
	AddShell(pcModel, DoorsPaint(Rgb(84, 66, 84), SNumbers(2.7)));
	pcModel->Picture(SPoint(.4, 2.83, 1), SPoint(2.4, 2.83, 1), SPoint(.4, 2.83, 8), [](float64 u, float64 v) { return (PyMod(u + v, 3) < .5) ? Rgb(178, 198, 198) : Rgb(116, 142, 150); });
	pcModel->Picture(SPoint(3, 2.83, 5.4), SPoint(4.6, 2.83, 5.4), SPoint(3, 2.83, 7.6), [](float64 u, float64 v) { return (PyMod(u + v, 1.4) < .3) ? gsGlowpink : Rgb(60, 44, 76); });
	pcModel->Room(1, 0, 9, 4, 3, 10, FK_CardboardBox);
	pcModel->Box(.8, .5, 9, 3.4, 2.2, 10.4, Rgb(116, 126, 128));
	pcModel->Room(1, 1, 10, 3, 2, 11, FK_CardboardBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStudyDesk2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("study desk 2");
	pcModel->TakeCellsOf(pcModels->Get("study desk"));
	AddDesk(pcModel, 6, 3, Rgb(74, 88, 98));
	pcModel->Box(.6, .3, 3.5, 3.4, 1.8, 5.6, Rgb(104, 112, 108), FK_Desk);
	AddFace(pcModel, .9, 3.9, 1.8, 1.4, 1.82, [](float64 u, float64 v) { return ((PyMod(v, .4) > .18) && (PyMod(u * 2 + (int32)(v / .4), 2.1) > .6)) ? gsGlowamber : Rgb(46, 32, 22); });
	pcModel->Box(1, 2, 3.5, 3, 2.8, 3.8, gsInk);
	AddBooks(pcModel, 4, 5.8, .2, .9, 3.5, 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStudyDesk3(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("study desk 3");
	pcModel->TakeCellsOf(pcModels->Get("study desk"));
	AddDesk(pcModel, 6, 3, Rgb(92, 88, 84));
	pcModel->Picture(SPoint(.6, .8, 3.54), SPoint(3.8, .8, 3.54), SPoint(.6, 2.7, 3.54), [](float64 u, float64 v) { return ((PyMod(u, .5) < .07) || (PyMod(v, .5) < .07)) ? Rgb(118, 164, 178) : Rgb(52, 92, 116); });
	pcModel->Box(4.3, .4, 3.5, 5.6, 1.6, 4.4, Rgb(150, 74, 58));
	pcModel->ThinWire(SPoint(.6, .4, 3.5), SPoint(.9, .5, 5.6), gsPale, FK_Air, 2);
	pcModel->Ball(SPoint(1.3, .9, 5.5), .45, Rgb(206, 236, 240))->Keep();
	pcModel->Cylinder(2, 4.6, 2.4, .25, 3.5, 4.2, Rgb(170, 164, 140));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFridge2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("fridge 2");
	pcModel->TakeCellsOf(pcModels->Get("fridge"));
	AddFridge(pcModel, Rgb(86, 116, 116), 5.2, gsPale);
	pcModel->Box(.5, .4, 7.2, 1.6, 1.6, 8.2, Rgb(164, 158, 134));
	pcModel->Cylinder(2, 2.3, 1.2, .45, 7.2, 8, Rgb(150, 92, 62));
	pcModel->Room(0, 0, 7, 3, 3, 8, FK_Fridge);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFridge3(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("fridge 3");
	pcModel->TakeCellsOf(pcModels->Get("fridge"));
	AddFridge(pcModel, Rgb(160, 92, 58), 4.6, Rgb(210, 196, 150));
	pcModel->Box(.4, 3, 5.4, 1.2, 3.06, 6.3, gsHomesPaper);
	pcModel->Box(1.4, 3, 5.8, 2, 3.06, 6.4, Rgb(120, 170, 176));
	pcModel->Box(.5, .4, 7.2, 2.6, 1.8, 7.8, gsInk);
	pcModel->Room(0, 0, 7, 3, 3, 8, FK_Fridge);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTelevision2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("television 2");
	pcModel->TakeCellsOf(pcModels->Get("television"));
	pcModel->Box(0, .1, .8, 4.6, 2.3, 1.4, gsPale, FK_Shelf);
	AddLegs(pcModel, .1, .2, 4.5, 2.2, .8, gsPale, FK_Shelf);
	AddTv(pcModel, .2, 0, 1.4, 4.2, 3, 2, Rgb(170, 84, 56), Rgb(150, 206, 236));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTelevision3(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("television 3");
	pcModel->TakeCellsOf(pcModels->Get("television"));
	pcModel->Box(0, .1, 0, 4.6, 2.3, 1.4, Rgb(72, 84, 88), FK_Shelf);
	AddTv(pcModel, .2, 0, 1.4, 4.2, 3, 2, Rgb(150, 150, 136), Rgb(150, 226, 150));
	pcModel->Box(.4, .4, 4.4, 2, 1.4, 4.9, gsInk);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDesigns(CModels* pcModels)
{
	MakeSofa2(pcModels);
	MakeSofa3(pcModels);
	MakeArmchair2(pcModels);
	MakeArmchair3(pcModels);
	MakeSingleBed2(pcModels);
	MakeSingleBed3(pcModels);
	MakeSingleBed4(pcModels);
	MakeKitchenTable2(pcModels);
	MakeKitchenTable3(pcModels);
	MakeKitchenChair2(pcModels);
	MakeKitchenChair3(pcModels);
	MakeWardrobe2(pcModels);
	MakeWardrobe3(pcModels);
	MakeStudyDesk2(pcModels);
	MakeStudyDesk3(pcModels);
	MakeFridge2(pcModels);
	MakeFridge3(pcModels);
	MakeTelevision2(pcModels);
	MakeTelevision3(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// Schools.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBlackboard(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("blackboard");
	pcModel->Box(0, 0, 3, 7, .4, 8, [](const SPoint& p, const SPoint& n)
	{
		if ((p.x < .25) || (p.x > 6.75) || (p.z < 3.3) || (p.z > 7.75))
		{
			return Rgb(128, 138, 130);
		}
		if (((PyMod(p.z, .9) < .14) && (PyMod(p.x * 2.3 + (int32)(p.z / .9) * 1.7, 3.1) > 1) && (p.x < 4.4)) || (fabs(PyHypot(p.x - 5.6, p.z - 5.6) - .8) < .1))
		{
			return Rgb(206, 212, 200);
		}
		return Rgb(34, 58, 54);
	}, FK_Poster);
	pcModel->Box(.3, .4, 3, 6.7, .8, 3.2, gsPale);
	pcModel->Box(1, .4, 3.2, 1.8, .8, 3.5, Rgb(150, 116, 84));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeScienceBench(CModels* pcModels)
{
	const struct {float64 x; float64 r; float64 h; SPaint sColour;}	asRows[] =
	{
		{2.6, .35, 1.1, Rgb(96, 190, 150)},
		{3.4, .28, 1.6, Rgb(150, 190, 200)},
		{4.1, .4, .8, Rgb(214, 130, 70)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	r;
	float64	h;
	SPaint	sColour;

	pcModel = pcModels->Add("science bench");
	pcModel->Box(0, .2, 0, 7, 2.8, 3.6, DoorsPaint(Rgb(78, 98, 104), SNumbers(2.3, 4.6)), FK_Counter);
	pcModel->Box(0, 0, 3.6, 7, 3, 4, gsInk, FK_Counter);
	AddBasin(pcModel, .4, .7, 4, 1.4, 1.5);
	AddTap(pcModel, 1.1, .3, 4);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		r = asRows[i].r;
		h = asRows[i].h;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, 1.2, r, 4, 4 + h, sColour);
	}
	pcModel->Wire(SPoint(5, .7, 4), SPoint(5, .7, 6.4), gsPale, FK_Air, 2);
	pcModel->ThinWire(SPoint(5, .7, 5.8), SPoint(5.8, 1, 5.8), gsPale);
	pcModel->Ball(SPoint(5.8, 1.1, 5.3), .45, Rgb(118, 176, 214));
	pcModel->Cylinder(2, 5.8, 1.1, .15, 4, 4.5, gsSteel);
	pcModel->Box(5.7, 1, 4.5, 5.9, 1.2, 4.8, Rgb(110, 170, 255))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGlobe(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("globe", 1, 1, 1);
	pcModel->Cone(2, 1.3, 1.3, .9, .4, 0, .5, gsIndoorsGun, FK_LampPost);
	pcModel->Wire(SPoint(1.3, 1.3, .5), SPoint(1.3, 1.3, 2.6), gsPale, FK_LampPost, 2);
	pcModel->Ball(SPoint(1.3, 1.3, 3.8), 1.2, [](const SPoint& p, const SPoint& n) { return (sin(p.x * 3 + p.z * 1.4) + cos(p.z * 2.7 - p.y) > .5) ? Rgb(112, 140, 92) : Rgb(58, 102, 136); }, FK_StreetLamp);
	pcModel->Wire(SPoint(1.3, 1.3, 5), SPoint(1.3, 1.3, 5.3), gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoatPegs(CModels* pcModels)
{
	const SPaint	asColours[] = {gsOrange, gsSteelblue, Rgb(156, 140, 72), gsPlum, gsIndoorsTeal};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;

	pcModel = pcModels->Add("coat pegs");
	pcModel->Box(0, 0, 4.6, 7, .4, 5.2, gsIndoorsGun, FK_Shelf);
	for (i = 0; i < 5; i++)
	{
		sColour = asColours[i];
		pcModel->Box(.3 + i * 1.35, .3, 2.4 + i % 2 * .4, 1.25 + i * 1.35, 1, 4.8, sColour, FK_Shelf);
	}
	pcModel->Box(0, 0, .7, 7, 1.2, 1, gsSteel, FK_Bench);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(.5 + i * 1.5, .3, 0, 1.2 + i * 1.5, 1.1, .5, Rgb(62, 58, 56));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWheelchair(CModels* pcModels)
{
	const float64	afX[] = {.1, 2.6};
	const float64	afX2[] = {.5, 2.5};
	const float64	afX3[] = {.7, 2.3};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("wheelchair");
	AddWheel(pcModel, 0);
	AddWheel(pcModel, 2.8);
	pcModel->Box(.3, .6, 1.8, 2.7, 2.8, 2.2, gsIndoorsTeal, FK_SwivelChair);
	pcModel->Box(.3, .5, 2.2, 2.7, .8, 4.6, gsIndoorsTeal, FK_SwivelChair);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .8, 3, x + .3, 2.6, 3.2, gsInk);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->ThinWire(SPoint(x, .5, 4.4), SPoint(x, -.0, 4.8), gsPale, FK_Air, 2);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX3[i];
		pcModel->ThinWire(SPoint(x, 2.8, 1.8), SPoint(x, 3.7, .4), gsPale, FK_Air, 2);
	}
	pcModel->Box(.6, 3.4, .2, 2.4, 3.9, .5, gsSteel, FK_SwivelChair);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePrivacyCurtain(CModels* pcModels)
{
	const float64	afX[] = {.2, 6.8};
	const float64	afX2[] = {.4, 6.6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("privacy curtain");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Wire(SPoint(x, .5, 0), SPoint(x, .5, 9), gsPale, FK_Pole, 2);
	}
	pcModel->Wire(SPoint(.2, .5, 9), SPoint(6.8, .5, 9), gsPale, FK_Air, 2);
	pcModel->Box(.4, .3, 1.2, 5.4, .8, 8.8, [](const SPoint& p, const SPoint& n) { return Times(Rgb(92, 150, 148), .7 + .4 * fabs(sin(p.x * 3.4))); }, FK_InsidePartition);
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x - .4, 0, 0, x + .4, 1, .3, gsSteel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWeighingScales(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("weighing scales");
	pcModel->Box(0, .4, 0, 2.4, 2.8, .6, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && ((.3 < p.x) && (p.x < 2.1)) && ((.8 < p.y) && (p.y < 2.6))) ? gsInk : gsHomesEnamel; }, FK_Sink);
	pcModel->Box(.8, 0, .6, 1.6, .7, 6, gsHomesEnamel, FK_Sink);
	pcModel->Box(-.0, .1, 6, 2.4, .7, 7, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.x, .3) < .1)) ? Rgb(58, 70, 72) : gsHomesEnamel; }, FK_Sink);
	pcModel->Box(1.5, .7, 6.3, 1.9, .9, 6.8, gsRed2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWasteBin(CModels* pcModels)
{
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	float64			fRandom;
	float64			fRandom2;
	float64			fRandom3;
	float64			fRandom4;

	cRandom.Init(12);
	pcModel = pcModels->Add("waste bin", 1, 1, 1);
	pcModel->Cone(2, 1, 1, .7, .95, 0, 2.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .5) < .2) ? Rgb(34, 42, 46) : Rgb(108, 120, 120); }, FK_Bin);
	for (i = 0; i < 4; i++)
	{
		fRandom = cRandom.Uniform(-.4, .4);
		fRandom2 = cRandom.Uniform(-.4, .4);
		fRandom3 = cRandom.Random();
		fRandom4 = cRandom.Uniform(.85, 1.1);
		pcModel->Ball(SPoint(1 + fRandom, 1 + fRandom2, 2.2 + fRandom3 * .3), .35, Times(Rgb(176, 172, 154), fRandom4));
	}
	pcModel->Ball(SPoint(2.2, 1.7, .3), .3, Rgb(168, 164, 146));
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePartitionScreen(CModels* pcModels)
{
	const float64	afX[] = {.4, 6.1};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("partition screen");
	pcModel->Box(0, 0, .5, 7, .7, 6.6, [](const SPoint& p, const SPoint& n)
	{
		if ((p.z > 6.3) || (p.x < .2) || (p.x > 6.8))
		{
			return Rgb(110, 122, 120);
		}
		if ((n.y > .5) && ((((1 < p.x) && (p.x < 2.2)) && ((4 < p.z) && (p.z < 5.4))) || (((4 < p.x) && (p.x < 5)) && ((4.4 < p.z) && (p.z < 5.2)))))
		{
			return Rgb(164, 158, 134);
		}
		return (PyMod(p.x + p.z, .8) < .3) ? Times(gsSteelblue, .85) : Times(gsSteelblue, .75);
	}, FK_InsidePartition);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + .5, 1, .5, gsSteel, FK_InsidePartition);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCableReel(CModels* pcModels)
{
	const float64	afX[] = {0, 2.5};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("cable reel", 1, 1, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(0, 1.5, 1.5, 1.45, x, x + .3, Rgb(96, 108, 104), FK_CableTray);
	}
	pcModel->Cylinder(0, 1.5, 1.5, 1, .3, 2.5, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .4) < .26) ? Rgb(150, 82, 56) : Rgb(92, 46, 38); }, FK_CableTray);
	pcModel->ThinWire(SPoint(1.4, 2.4, 1), SPoint(2.2, 3.6, .2), Rgb(150, 82, 56), FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Shops.
//
//////////////////////////////////////////////////////////////////////////
static void MakeShopBaskets(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("shop baskets", 1, 1, 2);
	for (i = 0; i < 7; i++)
	{
		pcModel->Box(.1 + i % 2 * .15, .1, i * .55, 2.7 + i % 2 * .15, 2.1, i * .55 + .5, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .3) < .1) ? Rgb(40, 50, 54) : ((i % 3 == 1) ? Rgb(70, 118, 122) : Rgb(178, 66, 56)); }, FK_Shelf);
	}
	pcModel->ThinWire(SPoint(.3, 1, 3.9), SPoint(2.6, 1, 4.8), gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSaleBin(CModels* pcModels)
{
	const float64	afX[] = {.3, 1.3, 2.4, 3.4};
	const float64	afY[] = {.3, 1.3, 2.4};
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	float64			x;
	int32			j;
	float64			y;
	float64			fRandom;
	SPaint			sRandom;

	cRandom.Init(21);
	pcModel = pcModels->Add("sale bin");
	pcModel->Box(0, 0, .6, 4.6, 3.6, 3, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z < .5) && ((1.6 < p.z) && (p.z < 2.6)))
		{
			return Rgb(212, 68, 58);
		}
		return ((PyMod(p.x, .7) < .2) || (PyMod(p.z, .7) < .2)) ? Rgb(130, 142, 138) : Rgb(60, 72, 76);
	}, FK_Shelf);
	AddLegs(pcModel, .1, .1, 4.5, 3.5, .6, gsSteel, FK_Shelf);
	for (i = 0; i < 4; i++)
	{
		x = afX[i];
		for (j = 0; j < 3; j++)
		{
			y = afY[j];
			fRandom = cRandom.Random();
			sRandom = Choice(&cRandom, SPaints(Rgb(96, 176, 170), Rgb(206, 160, 76), Rgb(150, 96, 160), Rgb(176, 84, 64), Rgb(170, 168, 148)));
			pcModel->Box(x, y, 2.8, x + .8, y + .7, 3.2 + fRandom * .7, sRandom);
		}
	}
	pcModel->Wire(SPoint(.3, .2, 3), SPoint(.3, .2, 5.6), gsPale, FK_Air, 2);
	pcModel->Box(.1, .1, 5.4, 2.4, .4, 6.8, Rgb(212, 68, 58), FK_Poster);
	pcModel->Box(.4, .4, 5.8, 2.1, .45, 6.4, Rgb(240, 224, 170));
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMannequin(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("mannequin", 1, 1, 1);
	pcModel->Cylinder(2, 1.2, 1.2, .8, 0, .3, gsSteel, FK_LampPost);
	pcModel->Wire(SPoint(1.2, 1.2, .3), SPoint(1.2, 1.2, 2.6), gsPale, FK_LampPost, 2);
	pcModel->Cone(2, 1.2, 1.2, .65, .45, 2.6, 4.2, Rgb(62, 74, 92), FK_LampPost);
	pcModel->Cone(2, 1.2, 1.2, .45, .72, 4.2, 6.2, Rgb(150, 82, 56), FK_LampPost);
	pcModel->Cylinder(2, 1.2, 1.2, .2, 6.2, 6.8, gsBone);
	pcModel->Ball(SPoint(1.2, 1.2, 7.3), .5, gsBone, FK_LampPost);
	pcModel->ThinWire(SPoint(.5, 1.2, 6), SPoint(.3, 1.5, 4.2), Rgb(150, 82, 56), FK_Air, 2);
	pcModel->ThinWire(SPoint(1.9, 1.2, 6), SPoint(2.1, 1.5, 4.2), Rgb(150, 82, 56), FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Police.
//
//////////////////////////////////////////////////////////////////////////
static void MakeHeightChart(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("height chart");
	pcModel->Box(0, 0, 0, 5, .4, 10, [](const SPoint& p, const SPoint& n)
	{
		if ((PyMod(p.z, 1) < .14) && ((PyMod(p.z, 2) < .2) || (p.x < 2)))
		{
			return gsInk;
		}
		return ((p.x > .2) && (p.x < 4.8)) ? Rgb(174, 172, 156) : gsSteel;
	}, FK_Poster);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(4, .4, 1.4 + i * 2, 4.7, .45, 2 + i * 2, gsInk);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHoldingBench(CModels* pcModels)
{
	const float64	afX[] = {.4, 3.2, 6.1};
	const float64	afX2[] = {.4, 6.6};
	const float64	afX3[] = {1.8, 3.6, 5.2};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("holding bench");
	pcModel->Box(0, .2, 1.5, 7, 2, 1.9, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.75) > .14) ? Rgb(120, 134, 132) : Rgb(56, 68, 72); }, FK_Bench);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Box(x, .4, 0, x + .5, 1.8, 1.5, gsIndoorsGun, FK_Bench);
	}
	pcModel->Wire(SPoint(.4, .3, 4), SPoint(6.6, .3, 4), gsPale, FK_Pole, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Wire(SPoint(x, .3, 1.9), SPoint(x, .3, 4), gsPale, FK_Air, 2);
	}
	for (i = 0; i < 3; i++)
	{
		x = afX3[i];
		pcModel->ThinWire(SPoint(x, .4, 4), SPoint(x + .2, .7, 2.9), Rgb(176, 184, 178));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTallyMarks(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("tally marks");
	pcModel->Room(0, 0, 4, 4, .6, 6.4, FK_Poster);
	pcModel->Picture(SPoint(.2, .12, 4), SPoint(3.8, .12, 4), SPoint(.2, .12, 6.4), [](float64 u, float64 v)
	{
		if (((PyMod(v, 1.2) < .9) && (PyMod(u, .3) < .11) && (PyMod(u, 1.8) < 1.2)) || ((PyMod(v, 1.2) < .9) && (fabs(PyMod(u, 1.8) - PyMod(v, 1.2) * 1.3) < .08)))
		{
			return Rgb(166, 172, 160);
		}
		return Open();
	})->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// On a plate that's screwed to the wall, under a hood.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCellLamp(CModels* pcModels)
{
	const struct {const char* szKind; SPaint sColour;}	asRows[] = {{"red", Rgb(255, 70, 58)}, {"green", Rgb(112, 246, 130)}};
	CModel*		pcModel;
	int32		i;
	const char*	szKind;
	SPaint		sColour;
	CChars		szName;

	for (i = 0; i < 2; i++)
	{
		szKind = asRows[i].szKind;
		sColour = asRows[i].sColour;
		szName.Init("cell lamp ");
		szName.Append(szKind);
		pcModel = pcModels->Add(szName.Text());
		szName.Kill();
		pcModel->Box(0, 0, 8.6, 1.8, .25, 11, gsSteel, FK_StreetLamp);
		pcModel->Box(.2, .25, 10.3, 1.6, .95, 10.7, gsInk, FK_StreetLamp);
		pcModel->Ball(SPoint(.9, .6, 9.7), .5, sColour, FK_StreetLamp)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePlaces(CModels* pcModels)
{
	MakeBlackboard(pcModels);
	MakeScienceBench(pcModels);
	MakeGlobe(pcModels);
	MakeCoatPegs(pcModels);
	MakeWheelchair(pcModels);
	MakePrivacyCurtain(pcModels);
	MakeWeighingScales(pcModels);
	MakeWasteBin(pcModels);
	MakePartitionScreen(pcModels);
	MakeCableReel(pcModels);
	MakeShopBaskets(pcModels);
	MakeSaleBin(pcModels);
	MakeMannequin(pcModels);
	MakeHeightChart(pcModels);
	MakeHoldingBench(pcModels);
	MakeTallyMarks(pcModels);
	MakeCellLamp(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// What's in any building.
//
//////////////////////////////////////////////////////////////////////////
void AddIndoorModels(CModels* pcModels)
{
	MakeFloors(pcModels);
	MakeServices(pcModels);
	MakeMachines(pcModels);
	MakeLights(pcModels);
	MakeHousehold(pcModels);
	MakeChildren(pcModels);
	MakeDesigns(pcModels);
	MakePlaces(pcModels);
}

