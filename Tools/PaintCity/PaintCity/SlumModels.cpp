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
#include "StandingPlant.h"


const SPaint	gsTinTeal = {58, 98, 96, false};
const SPaint	gsTinGreen = {86, 104, 78, false};
const SPaint	gsTinGrey = {98, 110, 108, false};
const SPaint	gsTinRust = {112, 74, 54, false};
const SPaint	gsTinPale = {150, 152, 138, false};


//////////////////////////////////////////////////////////////////////////
//
// Odd sheets side by side, so wide each, ribbed one way or not at all.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintTins(float64 u, float64 v, float64 fWide, int32 iSeed)
{
	const SPaint	asTins[] = {gsTinTeal, gsTinGrey, gsTinGreen, gsTinPale, gsTinRust, gsTinGrey};
	SPaint			sTin;
	int32			i;

	i = (int32)(u / fWide);
	if (PyMod(u, fWide) < .22)
	{
		return Rgb(38, 48, 52);
	}
	sTin = asTins[(i * 5 + iSeed) % 6];
	if ((i + iSeed) % 3 != 0)
	{
		return Times(sTin, (PyMod(u, .8) < .32) ? .76 : 1.06);
	}
	return ((PyMod(u, 1.6) < .3) && (PyMod(v, 1.6) < .3)) ? Times(sTin, 1.45) : sTin;
}


//////////////////////////////////////////////////////////////////////////
//
// Dark sheet with a rib every half a fine cell or so, and dirt along the bottom of it.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintRibs(float64 u, float64 v)
{
	SPaint	sSheet;

	sSheet = (PyMod(u, .8) < .3) ? Rgb(28, 42, 44) : Rgb(50, 72, 72);
	return (v < 1.5) ? Times(sSheet, .78) : sSheet;
}


//////////////////////////////////////////////////////////////////////////
//
// The rail round a balcony is whatever sheets there were.
//
//////////////////////////////////////////////////////////////////////////
static void AddScrapBalcony(CModel* pcModel, int32 iSeed)
{
	pcModel->Box(0, 0, 0, 8, 6, .5, [](const SPoint& p, const SPoint& n)
	{
		return ((n.z > .5) && (PyMod(p.x, 1) < .35)) ? Rgb(52, 64, 66) : Rgb(100, 114, 110);
	}, FK_CatwalkGrating);
	pcModel->Box(0, 5.6, .5, 8, 6, 4, [=](const SPoint& p, const SPoint& n) { return PaintTins(p.x, p.z, 2.7, iSeed); }, FK_Railing);
	pcModel->Box(0, 0, .5, .3, 6, 4, [=](const SPoint& p, const SPoint& n) { return PaintTins(p.y, p.z, 2, iSeed + 1); }, FK_Railing);
	pcModel->Box(7.7, 0, .5, 8, 6, 4, [=](const SPoint& p, const SPoint& n) { return PaintTins(p.y, p.z, 2, iSeed + 2); }, FK_Railing);
	pcModel->Box(0, 5.5, 4, 8, 6.1, 4.4, Rgb(126, 138, 132), FK_Railing);
}


//////////////////////////////////////////////////////////////////////////
//
// A steel floor with ribbed sheet round it as high as somebody's waist, and a rail along the top of that.
//
//////////////////////////////////////////////////////////////////////////
static void AddHomeBalcony(CModel* pcModel)
{
	static const SPaint	sRail = Rgb(84, 108, 106);

	pcModel->Box(0, 0, 0, 8, 7, .9, [](const SPoint& p, const SPoint& n)
	{
		return (n.z > .5) ? ((PyMod(p.y, 1.4) < .2) ? Rgb(50, 62, 66) : Rgb(72, 86, 88)) : Rgb(26, 36, 40);
	}, FK_SteelGirder);
	pcModel->Box(0, 6.6, .9, 8, 7, 4.7, [](const SPoint& p, const SPoint& n) { return PaintRibs(p.x, p.z); }, FK_CorrugatedSteel);
	pcModel->Box(0, 0, .9, .4, 7, 4.7, [](const SPoint& p, const SPoint& n) { return PaintRibs(p.y, p.z); }, FK_CorrugatedSteel);
	pcModel->Box(7.6, 0, .9, 8, 7, 4.7, [](const SPoint& p, const SPoint& n) { return PaintRibs(p.y, p.z); }, FK_CorrugatedSteel);
	pcModel->Box(0, 6.5, 4.7, 8, 7, 5, sRail, FK_CorrugatedSteel);
	pcModel->Box(0, 0, 4.7, .5, 6.5, 5, sRail, FK_CorrugatedSteel);
	pcModel->Box(7.5, 0, 4.7, 8, 6.5, 5, sRail, FK_CorrugatedSteel);
}


//////////////////////////////////////////////////////////////////////////
//
// What's on them is at their ends, so that there's room in the middle to come out of the door and stand.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBalconies(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("scrap balcony", 1, 1, 2);
	AddScrapBalcony(pcModel, 0);
	pcModel->Cylinder(2, 1.6, 4.1, .9, .5, 5, Rgb(122, 96, 70), FK_PlanterBox);
	pcModel->Room(1, 3, 5, 3, 5, 7, FK_Leaves);
	AddStandingPlant(pcModel, "small clipped box", SPoint(1.5, 4.2, 4.8), 1);
	pcModel->Box(5.6, 1, .5, 7.5, 3, 5.2, Rgb(96, 88, 66), FK_CardboardBox);

	pcModel = pcModels->Add("scrap balcony washing", 1, 1, 2);
	AddScrapBalcony(pcModel, 2);
	pcModel->Wire(SPoint(.4, 5.8, 4), SPoint(.4, 5.8, 11), gsSteel, FK_Pole, 2);
	pcModel->Wire(SPoint(7.6, 5.8, 4), SPoint(7.6, 5.8, 11), gsSteel, FK_Pole, 2);
	pcModel->Wire(SPoint(.4, 5.8, 10.8), SPoint(7.6, 5.8, 10.8), Rgb(150, 156, 144), FK_Pole);
	AddCloth(pcModel, .9, 1.9, 6, 10.7, 4, Rgb(150, 142, 120));
	AddCloth(pcModel, 3.2, 1.5, 6, 10.7, 3, Rgb(146, 84, 66));
	AddCloth(pcModel, 5.2, 2, 6, 10.7, 4.8, Rgb(76, 104, 116));

	pcModel = pcModels->Add("balcony", 1, 1, 2);
	AddHomeBalcony(pcModel);

	pcModel = pcModels->Add("balcony plants", 1, 1, 2);
	AddHomeBalcony(pcModel);
	pcModel->Box(.6, 2.4, .9, 2.4, 6.2, 3.4, Rgb(104, 82, 62), FK_PlanterBox);
	pcModel->Room(0, 2, 3, 3, 6, 8, FK_Leaves);
	AddStandingPlant(pcModel, "clipped box", SPoint(1.6, 4.9, 3.3), 1);
	AddStandingPlant(pcModel, "small clipped box", SPoint(1.5, 3, 3.3), 1);
	pcModel->Cylinder(2, 6.1, 5, .8, .9, 2.8, Rgb(132, 88, 64), FK_PlanterBox);
	pcModel->Room(5, 4, 3, 7, 6, 6, FK_Leaves);
	AddStandingPlant(pcModel, "small clipped box", SPoint(6.1, 5, 2.7), 1);

	pcModel = pcModels->Add("balcony washing", 1, 1, 2);
	AddHomeBalcony(pcModel);
	pcModel->Wire(SPoint(.4, 6.8, 5), SPoint(.4, 6.8, 11), gsSteel, FK_Pole, 2);
	pcModel->Wire(SPoint(7.6, 6.8, 5), SPoint(7.6, 6.8, 11), gsSteel, FK_Pole, 2);
	pcModel->Wire(SPoint(.4, 6.8, 10.8), SPoint(7.6, 6.8, 10.8), Rgb(150, 156, 144), FK_Pole);
	AddCloth(pcModel, .9, 1.6, 7, 10.7, 3.8, Rgb(156, 146, 124));
	AddCloth(pcModel, 2.9, 1.6, 7, 10.7, 4.8, Rgb(84, 104, 124));
	AddCloth(pcModel, 4.9, .9, 7, 10.7, 3, Rgb(138, 84, 78));
	AddCloth(pcModel, 6, 1.3, 7, 10.7, 4.2, Rgb(104, 124, 96));

	pcModel = pcModels->Add("balcony cooler", 1, 1, 2);
	AddHomeBalcony(pcModel);
	pcModel->Box(.6, 1.4, .9, 2.6, 5.8, 6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.x > .5) && (p.z > 1.6) && (p.z < 5.4) && (p.y > 2) && (p.y < 5.2))
		{
			return (PyMod(p.z, .8) < .3) ? Rgb(44, 54, 50) : Rgb(92, 106, 94);
		}
		return Rgb(122, 134, 118);
	}, FK_MachineRoomAirConditioner);
	pcModel->Wire(SPoint(6.2, 6.7, 5), SPoint(6.2, 6.7, 6.6), gsSteel, FK_SteelGirder, 2);
	pcModel->Cylinder(1, 6.2, 7.4, 1.5, 6.3, 6.8, [](const SPoint& p, const SPoint& n)
	{
		return ((n.y > .5) && (fabs(p.x - 6.2) + fabs(p.z - 7.4) < .5)) ? Rgb(70, 78, 70) : Rgb(144, 154, 130);
	}, FK_MicrowaveDish);
}


//////////////////////////////////////////////////////////////////////////
//
// A storey high, to go on from one to the next.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallLadder(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("wall ladder", 1, 1, 2);
	pcModel->Room(2, 0, 0, 6, 2, 16, FK_FireEscapeStep);
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(2.3 + i * 3, .9, 0, 2.7 + i * 3, 1.4, 16, gsBrushed, FK_Railing);
		pcModel->Box(2.3 + i * 3, 0, 3, 2.7 + i * 3, 1, 3.4, gsMid);
		pcModel->Box(2.3 + i * 3, 0, 11, 2.7 + i * 3, 1, 11.4, gsMid);
	}
	for (i = 0; i < 8; i++)
	{
		pcModel->Box(2.7, 1, i * 2 + .8, 5.3, 1.3, i * 2 + 1.2, gsShopsChrome, FK_FireEscapeStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The power's taken from where it can be got.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMeterTangle(CModels* pcModels)
{
	const float64	afX[] = {.8, 3, 5.4};
	const float64	afZ[] = {5, 6.2, 4.6};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("meter tangle", 1, 1, 2);
	pcModel->Room(0, 0, 0, 8, 2, 12, FK_CableBundle);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(afX[i], 0, afZ[i], afX[i] + 1.8, 1.3, afZ[i] + 2.6, (i == 1) ? Rgb(120, 128, 118) : Rgb(84, 98, 98), FK_JunctionBox);
		pcModel->Box(afX[i] + .4, 1.3, afZ[i] + 1.4, afX[i] + 1.4, 1.35, afZ[i] + 2.2, (i == 1) ? gsAmber : Rgb(196, 206, 188))->Keep();
		pcModel->Wire(SPoint(afX[i] + .5, .8, afZ[i]), SPoint(afX[i] + .2, .8, .4), Rgb(24, 30, 34), FK_Air, 2);
		pcModel->Wire(SPoint(afX[i] + 1.3, .8, afZ[i]), SPoint(afX[(i + 1) % 3] + 1, .9, 2.2), Rgb(120, 70, 54), FK_Air, 1);
		pcModel->Wire(SPoint(afX[i] + .9, .6, afZ[i] + 2.6), SPoint(4 + (i - 1) * .7, .6, 11.8), Rgb(24, 30, 34), FK_Air, 2);
	}
	pcModel->Wire(SPoint(0, .8, 9.6), SPoint(4, .8, 8.8), Rgb(24, 30, 34), FK_Air, 2);
	pcModel->Wire(SPoint(4, .8, 8.8), SPoint(8, .8, 9.6), Rgb(24, 30, 34), FK_Air, 2);
	pcModel->Wire(SPoint(0, .7, 2.8), SPoint(8, .7, 1.6), Rgb(64, 96, 100), FK_Air, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeScrapAwnings(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("awning tin", 1, 1, 2);
	pcModel->Room(0, 0, 0, 8, 4, 2, FK_CorrugatedSteel);
	pcModel->Picture(SPoint(-.2, 4, .5), SPoint(8.2, 3.6, .7), SPoint(0, 0, 2), [](float64 u, float64 v) { return PaintTins(PyGreater(u, 0), v, 2.9, 1); }, FK_CorrugatedSteel);
	pcModel->Wire(SPoint(.6, .1, 2), SPoint(.6, 3.6, .7), Rgb(44, 54, 56), FK_Air, 1);

	pcModel = pcModels->Add("awning rags", 1, 1, 2);
	pcModel->Room(0, 0, 0, 8, 4, 2, FK_Leaves);
	pcModel->Picture(SPoint(0, 3.9, .5), SPoint(8, 3.9, .5), SPoint(0, 0, 2), [](float64 u, float64 v)
	{
		const SPaint	asCloths[] = {{138, 66, 58, false}, {120, 104, 72, false}, {88, 72, 92, false}, {146, 78, 58, false}};

		return ((PyMod(u, 2) < .15) || (fabs(v - 2) < .1)) ? Rgb(70, 48, 48) : asCloths[((int32)(u / 2) + ((v > 2) ? 1 : 0)) % 4];
	}, FK_Leaves);
	pcModel->Picture(SPoint(0, 3.9, -.3), SPoint(8, 3.9, -.3), SPoint(0, 3.9, .6), [](float64 u, float64 v) { return (PyMod(u, 1) * .8 > v + .25) ? Open() : Rgb(118, 56, 50); });
}


//////////////////////////////////////////////////////////////////////////
//
// Herbs grown in old tins under a window.
//
//////////////////////////////////////////////////////////////////////////
static void MakeHerbTins(CModels* pcModels)
{
	const SPaint	asTins[] = {{150, 76, 58, false}, {150, 152, 138, false}, {70, 108, 108, false}, {168, 134, 76, false}};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("herb tins", 1, 1, 2);
	pcModel->Box(.4, 0, 0, 7.6, 1.8, .4, gsMid, FK_SteelGirder);
	for (i = 0; i < 4; i++)
	{
		x = 1.4 + i * 1.75;
		pcModel->Cylinder(2, x, 1, .65, .4, 1.8, asTins[i], FK_PlanterBox);
		pcModel->Ball(SPoint(x, 1, 2.5), (i & 1) ? .95 : .75, (i & 1) ? Rgb(82, 124, 74) : Rgb(66, 104, 78), FK_Leaves);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ends of a stack's roof's sheets, each as long as it happened to be, out over its walls and round its corners, and a plank that holds some down.
//
//////////////////////////////////////////////////////////////////////////
static void MakeRaggedEaves(CModels* pcModels)
{
	const float64	aafOut[2][3] = {{2.5, 3, 2.2}, {3, 2.1, 2.7}};
	const char*		aszNames[] = {"ragged eaves", "ragged eaves two"};
	CModel*			pcModel;
	int32			i;
	int32			j;

	for (i = 0; i < 2; i++)
	{
		pcModel = pcModels->Add(aszNames[i]);
		for (j = 0; j < 3; j++)
		{
			pcModel->Box(j * 2.7, 0, 0, PyLesser(j * 2.7 + 2.7, 8), aafOut[i][j], .98,
				[=](const SPoint& p, const SPoint& n) { return Times(PaintTins(p.x, p.y, 2.7, i * 2 + 1), (n.z < .5) ? .55 : .9); }, FK_TinRoof);
		}
	}
	pcModel = pcModels->Add("ragged eaves corner");
	pcModel->Box(0, 0, 0, 2.6, 2.8, .98, [](const SPoint& p, const SPoint& n) { return Times(PaintTins(p.x, p.y, 2.7, 4), (n.z < .5) ? .55 : .9); }, FK_TinRoof);
}


//////////////////////////////////////////////////////////////////////////
//
// Shops' signs, made by whoever has the shop.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSlumSigns(CModels* pcModels)
{
	const float64	afBall[] = {2.2, 5.8, 4};
	CModel*			pcModel;
	int32			i;

	//A glass in pink tube on a dented sheet.
	pcModel = pcModels->Add("slum bar sign", 1, 1, 2);
	pcModel->Box(.6, 0, 0, 7.4, .8, 6.4, [](const SPoint& p, const SPoint& n) { return PaintTins(p.x, p.z, 3.4, 3); }, FK_BacklitSignBox);
	pcModel->ThinWire(SPoint(1.8, .9, 5.4), SPoint(4, .9, 3.2), gsGlowpink, FK_Air, 2)->Keep();
	pcModel->ThinWire(SPoint(6.2, .9, 5.4), SPoint(4, .9, 3.2), gsGlowpink, FK_Air, 2)->Keep();
	pcModel->ThinWire(SPoint(1.8, .9, 5.4), SPoint(6.2, .9, 5.4), gsGlowpink, FK_Air, 2)->Keep();
	pcModel->ThinWire(SPoint(4, .9, 3.2), SPoint(4, .9, 1.2), gsGlowpink, FK_Air, 2)->Keep();
	pcModel->ThinWire(SPoint(2.8, .9, 1), SPoint(5.2, .9, 1), gsGlowpink, FK_Air, 2)->Keep();
	pcModel->Ball(SPoint(4, 1, 4.6), .45, gsGlowcyan)->Keep();

	//Three lit balls on a bracket.
	pcModel = pcModels->Add("pawn sign", 1, 1, 2);
	pcModel->Room(1, 0, 0, 7, 3, 6, FK_BacklitSignBox);
	pcModel->Box(1.2, 0, 5.2, 6.8, .8, 5.8, Rgb(74, 90, 90), FK_SteelGirder);
	pcModel->Box(3.8, 0, 5.2, 4.2, 2.6, 5.6, Rgb(74, 90, 90), FK_SteelGirder);
	for (i = 0; i < 3; i++)
	{
		pcModel->Wire(SPoint(afBall[i], 1.5, 5.2), SPoint(afBall[i], 1.5, (i == 2) ? 2 : 4), gsMid);
		pcModel->Ball(SPoint(afBall[i], 1.5, (i == 2) ? 1.3 : 3.4), 1.05, gsGlowamber, FK_StreetLamp)->Keep();
	}

	//A lamp box with a cross, cracked at one corner.
	pcModel = pcModels->Add("medic sign", 1, 1, 2);
	pcModel->Box(1.4, 0, 0, 6.6, 1.2, 5.6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y < .5) || (p.x < 1.8) || (p.x > 6.2) || (p.z < .4) || (p.z > 5.2))
		{
			return Rgb(70, 86, 86);
		}
		if (((fabs(p.x - 4) < .6) && (fabs(p.z - 2.8) < 1.8)) || ((fabs(p.z - 2.8) < .6) && (fabs(p.x - 4) < 1.8)))
		{
			return Rgb(236, 255, 250);
		}
		return Rgb(58, 166, 158);
	}, FK_BacklitSignBox)->Keep();
	pcModel->Box(1.1, 0, 5.6, 6.9, 1.6, 6, Rgb(84, 98, 96), FK_CorrugatedSteel);
}


//////////////////////////////////////////////////////////////////////////
//
// Bars over a shop's window, with a shelf of what's for sale outside them by day.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWindowCage(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("window cage", 1, 1, 2);
	pcModel->Room(0, 0, 0, 8, 2, 9, FK_Railing);
	pcModel->Box(0, 0, 8.4, 8, 1.4, 9, Rgb(92, 106, 102), FK_SteelGirder);
	pcModel->Box(0, 0, 0, 8, 1.8, .6, Rgb(92, 106, 102), FK_SteelGirder);
	for (i = 0; i < 6; i++)
	{
		pcModel->Wire(SPoint(.4 + i * 1.44, 1.2, .6), SPoint(.4 + i * 1.44, 1.2, 8.4), Rgb(134, 146, 138), FK_Air, 1);
	}
	pcModel->Wire(SPoint(0, 1.2, 5), SPoint(8, 1.2, 5), Rgb(134, 146, 138), FK_Air, 1);
	pcModel->Box(.6, .2, .6, 2.6, 1, 2.4, Rgb(116, 100, 76));
	pcModel->Box(.9, 1, 1, 1.9, 1.05, 2, gsScreen)->Keep();
	pcModel->Cylinder(1, 4, 1.5, .8, .2, .9, Rgb(168, 134, 76));
	pcModel->Box(5.4, .2, .6, 7.2, 1, 1.6, Rgb(84, 98, 104));
	pcModel->Cylinder(2, 6.3, .6, .3, 1.6, 2.8, gsShopsChrome);
}


//////////////////////////////////////////////////////////////////////////
//
// From one building to another over an alley, a game cell of it along x: what the walkway is elsewhere.
//
//////////////////////////////////////////////////////////////////////////
static void AddScrapDeck(CModel* pcModel, int32 iSeed)
{
	int32	i;

	pcModel->Box(0, 2, 0, 8, 6, .7, [=](const SPoint& p, const SPoint& n)
	{
		if (n.z < .5)
		{
			return Rgb(64, 76, 78);
		}
		if (PyMod(p.x + iSeed, 4) < .3)
		{
			return Rgb(40, 50, 52);
		}
		return Times((((int32)(p.x + iSeed) / 4) & 1) ? Rgb(112, 122, 116) : Rgb(86, 102, 102), (PyMod(p.x + p.y, 1) < .4) ? .84 : 1);
	}, FK_CatwalkGrating);
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(0, 2 + i * 3.7, 4, 8, 2.3 + i * 3.7, 4.4, (i == 0) ? Rgb(120, 132, 126) : Rgb(136, 104, 72), FK_Railing);
		pcModel->Wire(SPoint(0, 2.1 + i * 3.7, 2.2), SPoint(8, 2.1 + i * 3.7, 2.2), Rgb(98, 110, 106), FK_Air, 1);
		pcModel->Box(.2, 2 + i * 3.7, .7, .6, 2.3 + i * 3.7, 4, Rgb(110, 122, 116), FK_Railing);
		pcModel->Box(4.2, 2 + i * 3.7, .7, 4.6, 2.3 + i * 3.7, 4, Rgb(110, 122, 116), FK_Railing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeScrapWalkways(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("scrap walkway", 1, 1, 2);
	AddScrapDeck(pcModel, 0);
	pcModel->Box(4.8, 5.7, .8, 7.8, 6, 3.8, [](const SPoint& p, const SPoint& n) { return PaintTins(p.x, p.z, 3, 0); }, FK_Railing);

	//It comes to a wall at the west, under a bit of roof.
	pcModel = pcModels->Add("scrap walkway end", 1, 1, 4);
	AddScrapDeck(pcModel, 4);
	pcModel->Box(0, 1.6, .7, .5, 2.2, 11, Rgb(90, 104, 102), FK_SteelGirder);
	pcModel->Box(0, 5.8, .7, .5, 6.4, 11, Rgb(90, 104, 102), FK_SteelGirder);
	pcModel->Picture(SPoint(0, 1, 11.6), SPoint(0, 7, 11.6), SPoint(3.4, 1, 10.6), [](float64 u, float64 v) { return PaintTins(u, v, 2.4, 2); }, FK_CorrugatedSteel);
	pcModel->Room(0, 1, 10, 3, 7, 12, FK_CorrugatedSteel);
	pcModel->Ball(SPoint(.9, 4, 10), .5, gsLamp, FK_StreetLamp)->Keep();

	//A storey high, under the middle of a long one.
	pcModel = pcModels->Add("walkway trestle", 1, 1, 2);
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(3.5, 2.2 + i * 3, 0, 4.3, 2.9 + i * 3, 16, Rgb(92, 106, 104), FK_SteelGirder);
		pcModel->Box(3, 1.9 + i * 3, 0, 4.8, 3.2 + i * 3, .6, Rgb(112, 118, 110), FK_Concrete);
		pcModel->Wire(SPoint(3.9, 2.6, 1 + i * 7.4), SPoint(3.9, 5.6, 7.6 + i * 7.4), Rgb(126, 84, 60), FK_Air, 2);
		pcModel->Wire(SPoint(3.9, 5.6, 1 + i * 7.4), SPoint(3.9, 2.6, 7.6 + i * 7.4), Rgb(104, 118, 114), FK_Air, 2);
	}
	pcModel->Box(3.3, 1.8, 15.2, 4.5, 6.4, 16, Rgb(112, 124, 118), FK_SteelGirder);

	pcModel = pcModels->Add("washing across", 1, 1, 2);
	pcModel->Room(0, 3, 0, 8, 5, 6, FK_OverheadCable);
	pcModel->Wire(SPoint(0, 4, 5.4), SPoint(8, 4, 5.4), Rgb(150, 156, 144), FK_OverheadCable);
	AddCloth(pcModel, .4, 1.6, 4, 5.3, 3.6, Rgb(150, 142, 120));
	AddCloth(pcModel, 2.4, 1.1, 4, 5.3, 2.6, Rgb(140, 78, 62));
	AddCloth(pcModel, 3.9, 2, 4, 5.3, 4.6, Rgb(72, 100, 112));
	AddCloth(pcModel, 6.3, 1.3, 4, 5.3, 3, Rgb(150, 122, 74));
}


//////////////////////////////////////////////////////////////////////////
//
// What an alley shares.  They're used from the south.
//
//////////////////////////////////////////////////////////////////////////
static void MakeShared(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("alley tap");
	pcModel->Box(1, 1, 0, 7, 6.6, .7, [](const SPoint& p, const SPoint& n)
	{
		return ((n.z > .5) && ((2 < p.x) && (p.x < 6)) && ((3 < p.y) && (p.y < 6))) ? Rgb(56, 84, 90) : Rgb(106, 114, 108);
	}, FK_Concrete);
	pcModel->Box(2.4, 1.2, .7, 5.6, 2.2, 6.6, [](const SPoint& p, const SPoint& n) { return PaintTins(p.x, p.z, 1.6, 2); }, FK_JunctionBox);
	pcModel->Cylinder(2, 4, 2.6, .4, .7, 6, gsCopper, FK_Conduit);
	pcModel->Cylinder(1, 4, 5.6, .35, 2.6, 4.4, gsBrushed, FK_Conduit);
	pcModel->Box(3.8, 4, 4.4, 4.2, 4.4, 5.6, gsShopsChrome);
	pcModel->Cylinder(1, 4, 6.6, .6, 2.2, 2.6, gsRed2);
	pcModel->Wire(SPoint(4, 4.2, 4.4), SPoint(4, 4.2, 1.8), Rgb(150, 214, 220))->Keep();
	pcModel->Cylinder(2, 4, 4.4, 1, .7, 2.2, Rgb(74, 116, 122), FK_Bin);
	pcModel->Cylinder(2, 6.2, 3.4, .7, .7, 2, Rgb(150, 96, 62));

	pcModel = pcModels->Add("alley toilet");
	pcModel->Box(.6, .6, 0, 7.4, 6.4, .8, Rgb(98, 106, 102), FK_Concrete);
	pcModel->Box(1, 1, .8, 7, 6, 12.4, [](const SPoint& p, const SPoint& n)
	{
		if (n.y > .5)
		{
			if (((2.1 < p.x) && (p.x < 5.9)) && (p.z < 10.6))
			{
				if ((p.x < 2.4) || (p.x > 5.6) || (p.z > 10.3))
				{
					return Rgb(34, 44, 48);
				}
				return ((p.z > 8) && (p.z < 9.4) && (PyMod(p.z, .6) < .3)) ? Rgb(30, 40, 44) : ((fabs(p.x - 4) < .12) ? Rgb(60, 80, 82) : Rgb(108, 128, 124));
			}
			return Times(gsTinTeal, (PyMod(p.x, .8) < .32) ? .78 : 1.05);
		}
		return PaintTins((n.y < -.5) ? p.x : p.y, p.z, 2.6, 0);
	}, FK_PatchedSheet);
	pcModel->Picture(SPoint(.5, 6.8, 12.2), SPoint(7.5, 6.8, 12.2), SPoint(.5, .5, 13.2), [](float64 u, float64 v) { return PaintTins(u, v, 3.5, 1); }, FK_CorrugatedSteel);
	pcModel->Cylinder(2, 6, 1.6, .4, 12.4, 15.6, gsMid, FK_SteamPipe);
	pcModel->Box(5, 6, 9.2, 5.4, 6.05, 9.6, gsGreenglow)->Keep();
	pcModel->Box(3.2, 6, 11, 4.8, 6.5, 11.6, gsLamp, FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// On the slum's roofs.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSlumRoofs(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("tin tank");
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(1.6 + (i & 1) * 4, 1.6 + (i >> 1) * 4, 0, 2.4 + (i & 1) * 4, 2.4 + (i >> 1) * 4, 2, gsMid, FK_SteelGirder);
	}
	pcModel->Box(1.2, 1.2, 2, 6.8, 6.8, 2.5, Rgb(76, 90, 90), FK_SteelGirder);
	pcModel->Cylinder(2, 4, 4, 2.6, 2.5, 8.4, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(134, 146, 140);
		}
		if (PyMod(p.z, 2) < .3)
		{
			return Rgb(78, 92, 92);
		}
		if ((PyMod(p.z, 2) < .7) && (PyMod(atan2(n.y, n.x) * 2.6, .7) < .24))
		{
			return Rgb(150, 162, 156);
		}
		return (PyMod(atan2(n.y, n.x) + .2, 1.3) < .05) ? Rgb(88, 102, 100) : ((PyMod(p.x * 1.7 + p.z * .3, 2.2) < .3) ? Rgb(106, 120, 116) : Rgb(116, 130, 126));
	}, FK_CoolingPipe);
	pcModel->Cone(2, 4, 4, 2.7, .5, 8.4, 9.4, Rgb(96, 110, 108), FK_CoolingPipe);
	pcModel->Cylinder(2, 3.4, 3.4, .7, 9.2, 9.7, Rgb(70, 84, 86), FK_CoolingPipe);
	pcModel->Box(3.2, 6.4, 3.2, 4, 6.75, 7.6, Rgb(52, 66, 70));
	pcModel->Box(3.4, 6.7, 3.6, 3.8, 6.8, 6.2, Rgb(112, 196, 200))->Keep();
	pcModel->Box(6.4, 3.2, 2.6, 6.8, 3.6, 8.6, gsTinRust, FK_Conduit);
	pcModel->Box(6.4, 3.2, 8.2, 7, 3.6, 8.6, gsTinRust);
	pcModel->Wire(SPoint(6.2, 5, 3), SPoint(7.4, 5.6, .2), gsCopper, FK_Conduit, 2);

	//Loose sheets kept down by whatever's heavy.
	pcModel = pcModels->Add("roof scrap");
	pcModel->Picture(SPoint(.4, 6.4, .3), SPoint(5.6, 7.2, .5), SPoint(1, .8, .5), [](float64 u, float64 v) { return PaintTins(u, v, 2.6, 1); }, FK_CorrugatedSteel);
	pcModel->Picture(SPoint(3.4, 5.6, .9), SPoint(7.6, 4.6, 1.2), SPoint(3, 1, 1), [](float64 u, float64 v) { return PaintTins(u, v, 4.4, 2); }, FK_CorrugatedSteel);
	pcModel->Cylinder(2, 2.6, 4.6, 1.1, .5, 1.5, gsRubber, FK_Wheel);
	pcModel->Cylinder(2, 2.6, 4.6, .5, 1.5, 1.55, Rgb(96, 104, 100));
	pcModel->Box(5.2, 2, 1.1, 6.8, 3.2, 2, Rgb(108, 116, 110), FK_Concrete);

	pcModel = pcModels->Add("roof herb bath");
	pcModel->Box(.8, 2, .5, 7.2, 5.6, 2.8, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return ((p.x > 1.2) && (p.x < 6.8) && (p.y > 2.4) && (p.y < 5.2)) ? Rgb(58, 52, 44) : Rgb(188, 190, 174);
		}
		return Rgb(158, 162, 148);
	}, FK_PlanterBox);
	pcModel->Box(1.2, 2.4, 0, 2, 5.2, .5, gsMid);
	pcModel->Box(6, 2.4, 0, 6.8, 5.2, .5, gsMid);
	for (i = 0; i < 4; i++)
	{
		pcModel->Ball(SPoint(1.9 + i * 1.4, 3.8 + ((i & 1) ? .4 : -.4), 3.3), (i & 1) ? .95 : .8, (i & 1) ? Rgb(86, 128, 74) : Rgb(66, 104, 78), FK_Leaves);
	}
	pcModel->Wire(SPoint(1.6, 3.8, 2.8), SPoint(1.6, 3.8, 6.4), gsBrushed, FK_Pole);
	pcModel->Wire(SPoint(6.4, 3.8, 2.8), SPoint(6.4, 3.8, 6.4), gsBrushed, FK_Pole);
	pcModel->Wire(SPoint(1.6, 3.8, 6.2), SPoint(6.4, 3.8, 6.2), gsBrushed, FK_Pole);
}


//////////////////////////////////////////////////////////////////////////
//
// On the slum's walls.
//
//////////////////////////////////////////////////////////////////////////
void AddSlumWallModels(CModels* pcModels)
{
	MakeBalconies(pcModels);
	MakeWallLadder(pcModels);
	MakeMeterTangle(pcModels);
	MakeScrapAwnings(pcModels);
	MakeHerbTins(pcModels);
	MakeSlumSigns(pcModels);
	MakeWindowCage(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// In its alleys and on its roofs.
//
//////////////////////////////////////////////////////////////////////////
void AddSlumModels(CModels* pcModels)
{
	MakeScrapWalkways(pcModels);
	MakeShared(pcModels);
	MakeSlumRoofs(pcModels);
	MakeRaggedEaves(pcModels);
}

