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
#include "Models.h"


const SPaint	gsPlum = {74, 46, 72, false};
const SPaint	gsBaize = {38, 98, 76, false};
const SPaint	gsShopsPink = {244, 96, 156, false};
const SPaints	gsGoods(Rgb(196, 84, 60), Rgb(206, 172, 84), Rgb(84, 146, 156), Rgb(150, 168, 112), Rgb(188, 180, 156), Rgb(150, 92, 132));


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPaint ShopsRibbedPaint(const SPaint& sColour, float64 fEvery)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Times(sColour, 1.16);
		}
		return ((PyMod(p.x, fEvery) < .2) || (PyMod(p.y, fEvery) < .1)) ? Times(sColour, .66) : sColour;
	});
}


//////////////////////////////////////////////////////////////////////////
//
// Steel, with a tube along the foot of its top.
//
//////////////////////////////////////////////////////////////////////////
void AddShopsCounter(CSolids* pcParts, int32 x1, float64 y0, float64 y1, float64 h, const SPaint& sColour, const SPaint& sGlow, const SPaint& sTop)
{
	pcParts->Box(0, y0, 0, x1, y1 - .4, h - .4, ShopsRibbedPaint(sColour), FK_Counter);
	pcParts->Box(0, y0 - .2, h - .4, x1, y1, h, [=](const SPoint& p, const SPoint& n) { return (n.z > .5) ? sTop : Times(sTop, .7); }, FK_Counter);
	pcParts->Box(.2, y1 - .4, h - 1, x1 - .2, y1 - .2, h - .6, sGlow, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPacks(CSolids* pcParts, float64 x0, float64 y0, float64 z, float64 x1, float64 y1, int32 iSeed, const SNumbers& sH = SNumbers(.8, 1.5), float64 w = .8)
{
	CPythonRandom	cRandom;
	float64			x;
	float64			fRandom;
	SPaint			sRandom;

	cRandom.Init((uint32)iSeed);
	x = x0;
	while (x + w <= x1)
	{
		if (cRandom.Random() < .9)
		{
			fRandom = cRandom.Uniform(sH.af[0], sH.af[1]);
			sRandom = Choice(&cRandom, gsGoods);
			pcParts->Box(x, y0, z, x + w - .12, y1, z + fRandom, sRandom);
		}
		x += w;
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Shelves n high; things(i, z) is what's on each.
//
//////////////////////////////////////////////////////////////////////////
static void AddRack(CSolids* pcParts, int32 x1, float64 d, float64 h, int32 iNum, const SPaint& sColour, LoadRack Load, uint16 uiKind = FK_Shelf)
{
	const float64	afX[] = {0, x1 - .3};
	float64			s;
	int32			i;
	float64			x;

	s = h / iNum;
	pcParts->Box(0, 0, 0, x1, .3, h, Times(sColour, .7), uiKind);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcParts->Box(x, 0, 0, x + .3, d, h, sColour, uiKind);
	}
	for (i = 0; i < iNum; i++)
	{
		pcParts->Box(.3, .3, i * s, x1 - .3, d, i * s + .25, Times(sColour, 1.2), uiKind);
		Load(pcParts, i, i * s + .25);
	}
	pcParts->Box(0, 0, h, x1, d, h + .25, sColour, uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTill(CSolids* pcParts, float64 x, float64 y, float64 z, const SPaint& sGlow = gsGreenglow)
{
	int32	i;
	int32	j;

	pcParts->Box(x, y, z, x + 2.2, y + 1.8, z + 1.1, gsSlate, FK_Keyboard);
	pcParts->Box(x + .1, y, z + 1.1, x + 2.1, y + .7, z + 2.1, gsShopsGun, FK_SevenSegmentLEDDisplay);
	pcParts->Box(x + .4, y + .7, z + 1.35, x + 1.8, y + .78, z + 1.85, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .45) < .3) ? sGlow : Rgb(20, 40, 34); })->Keep();
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcParts->Box(x + .3 + i * .45, y + .9 + j * .4, z + 1.1, x + .6 + i * .45, y + 1.15 + j * .4, z + 1.25, Rgb(206, 200, 178));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddDrum(CSolids* pcParts, float64 x, float64 z, const SPaint& sGlow, const SPaint& sColour = Rgb(188, 194, 184))
{
	pcParts->Cylinder(1, x, z, 1.15, 3.4, 3.6, gsShopsChrome);
	pcParts->Cylinder(1, x, z, .85, 3.6, 3.66, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.x * 2 + p.z * 3, 2) < 1.1) ? sGlow : Times(sGlow, .6); })->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint SidePaint(const SPaint& sColour, const SPaint& sA)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.x) > .5)
		{
			return (PyMod(p.z * 1.2 - p.y * 1.6, 3) < .7) ? Times(sA, .9) : sColour;
		}
		return sColour;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNoodleCounter(CModels* pcModels)
{
	const float64	afX[] = {1.2, 3.4, 5.6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("noodle counter");
	AddShopsCounter(pcModel, 7, .8, 4, 4, gsShopsGun, gsAmber);
	pcModel->Cylinder(2, 1.5, 1.8, .9, 4, 5.2, gsBrushed, FK_NoodleStandHotplate);
	pcModel->Cylinder(2, 1.5, 1.8, .75, 5.2, 5.25, Rgb(212, 176, 108));
	pcModel->Cylinder(2, 3.6, 1.8, .9, 4, 4.9, gsBrushed, FK_NoodleStandHotplate);
	pcModel->Cylinder(2, 3.6, 1.8, .75, 4.9, 4.95, Rgb(196, 92, 60));
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Cone(2, x, 3.2, .35, .55, 4, 4.5, Rgb(182, 70, 62));
	}
	pcModel->Box(5, 1.2, 4, 6.6, 2.4, 5.4, gsSlate, FK_NoodleStandHotplate);
	pcModel->Box(5.2, 2.4, 4.4, 6.4, 2.46, 5, Rgb(255, 140, 66))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWokRange(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{1.8, Rgb(206, 156, 76)}, {5.2, Rgb(128, 142, 74)}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("wok range");
	pcModel->Box(0, 0, 0, 7, 3.4, 3.4, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && ((PyMod(p.x, 3.5) < .2) || (p.z < .5))) ? Times(gsBrushed, .6) : gsBrushed; }, FK_NoodleStandHotplate);
	for (i = 0; i < 2; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Cone(2, x, 1.7, .7, 1.2, 3.4, 4.2, Rgb(44, 44, 46), FK_NoodleStandHotplate);
		pcModel->Cylinder(2, x, 1.7, 1, 4.2, 4.25, sColour);
		pcModel->Box(x - .8, 3.4, 2.7, x + .8, 3.46, 3.1, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .4) < .28) ? Rgb(255, 150, 60) : Rgb(90, 40, 26); })->Keep();
	}
	pcModel->Box(0, 0, 7.4, 7, 3, 8.4, ShopsRibbedPaint(gsShopsGun), FK_VentGrille);
	pcModel->Box(1, 0, 8.4, 6, 2, 9.4, gsShopsGun, FK_VentGrille);
	pcModel->Cylinder(2, 3.5, 1, .8, 9.4, 14, gsBrushed, FK_CoolingPipe);
	pcModel->Box(.6, 2.2, 7.25, 6.4, 2.6, 7.4, gsLamp, FK_FluorescentTube)->Keep();
	pcModel->Box(0, 0, 3.4, 7, .3, 7.4, [](const SPoint& p, const SPoint& n)
	{
		return ((PyMod(p.x, 1.4) < .12) || (PyMod(p.z, 1.4) < .12)) ? Times(gsShopsChrome, .55) : Times(gsShopsChrome, .72);
	}, FK_VentGrille);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStockPots(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{1, gsBrushed}, {2.6, Rgb(176, 78, 60)}, {4.4, gsBrushed}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("stock pots");
	pcModel->Box(0, 0, 2.4, 6, 2.6, 2.7, gsBrushed, FK_Shelf);
	pcModel->Box(0, 0, .5, 6, 2.6, .8, gsBrushed, FK_Shelf);
	AddLegs(pcModel, 0, 0, 6, 2.6, 2.4, gsShopsChrome, FK_Shelf, .3);
	pcModel->Cylinder(2, 1.5, 1.3, 1.1, 2.7, 5, gsShopsChrome, FK_NoodleStandHotplate);
	pcModel->Cylinder(2, 1.5, 1.3, 1.15, 5, 5.3, gsBrushed, FK_NoodleStandHotplate);
	pcModel->Cylinder(2, 4.1, 1.3, 1.2, 2.7, 4.4, Rgb(196, 192, 176), FK_NoodleStandHotplate);
	pcModel->Box(3.8, 2.4, 3, 4.4, 2.56, 3.3, Rgb(255, 120, 60))->Keep();
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, 1.3, .6, .8, 2, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMenuBoard(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("menu board");
	pcModel->Box(0, 0, 4.4, 7, .5, 9, gsSlate, FK_BacklitSignBox);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(.3 + i * 2.2, .5, 4.8, 2.2 + i * 2.2, .56, 8.6, [=](const SPoint& p, const SPoint& n)
		{
			const SPaint	asColours[] = {Rgb(236, 120, 70), Rgb(240, 196, 110), Rgb(120, 200, 196)};

			if (p.z > 7.6)
			{
				return asColours[i];
			}
			if ((PyMod(p.z, .75) < .4) && (PyMod(p.x * 3 + (int32)(p.z / .75) * 2, 5) > 1))
			{
				return Rgb(250, 232, 190);
			}
			return Rgb(112, 60, 44);
		}, FK_BacklitSignBox)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDrinksFridge(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("drinks fridge");
	pcModel->Box(0, 0, 0, 3.4, 2.8, 8.4, [](const SPoint& p, const SPoint& n) { return (p.z < 7.2) ? gsShopsGun : Rgb(178, 60, 56); }, FK_Fridge);
	pcModel->Box(.3, 2.8, .8, 3.1, 2.86, 7, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {Rgb(214, 84, 62), Rgb(236, 206, 120), Rgb(92, 176, 184), Rgb(228, 228, 206)};
		const SPaint	asColours2[] = {Rgb(214, 84, 62), Rgb(236, 206, 120), Rgb(92, 176, 184), Rgb(228, 228, 206)};

		if ((PyMod(p.x, .55) < .4) && (PyMod(p.z, 1.25) > .35))
		{
			return asColours2[PyRemainder((int32)(p.x / .55) + (int32)(p.z / 1.25) * 3, 4)];
		}
		return Rgb(150, 214, 214);
	}, FK_VendingMachine)->Keep();
	pcModel->Box(3, 2.86, 3, 3.2, 3, 5.4, gsShopsChrome);
	pcModel->Box(.5, 2.8, 7.5, 2.9, 2.86, 8.1, Rgb(255, 226, 190))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBarStool(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("bar stool", 1, 1, 1);
	pcModel->Room(0, 0, 0, 2, 2, 4, FK_BarStool);
	pcModel->Cylinder(2, 1, 1, .9, 0, .3, gsShopsChrome, FK_BarStool);
	pcModel->Cylinder(2, 1, 1, .3, .3, 2.8, gsShopsChrome, FK_BarStool);
	pcModel->Cylinder(2, 1, 1, 1, 2.7, 3.3, gsVinyl, FK_BarStool);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFood(CModels* pcModels)
{
	MakeNoodleCounter(pcModels);
	MakeWokRange(pcModels);
	MakeStockPots(pcModels);
	MakeMenuBoard(pcModels);
	MakeDrinksFridge(pcModels);
	MakeBarStool(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBarCounter(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{2.8, gsRed}, {3.5, Rgb(214, 190, 110)}, {4.2, Rgb(70, 128, 144)}};
	const float64 afX[] = {1, 5.8};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("bar counter");
	AddShopsCounter(pcModel, 7, .8, 4, 4.2, gsSlate, gsShopsPink);
	pcModel->Box(2.4, 1.4, 4.2, 4.6, 1.9, 5.6, gsShopsChrome, FK_Counter);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Wire(SPoint(x, 1.9, 5.3), SPoint(x, 2.4, 5.3), gsShopsChrome, FK_Air, 2);
		pcModel->Box(x - .15, 1.6, 5.6, x + .15, 1.8, 6.6, sColour);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 3, .3, 4.2, 5, Rgb(226, 178, 84));
	}
	pcModel->Box(.4, 1.2, 4.2, 1.8, 2, 4.35, gsBrushed);
	pcModel->Box(5.4, 1.3, 4.2, 6.2, 1.7, 5.1, gsLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBottleShelves(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(92, 140, 96), Rgb(176, 96, 50), Rgb(196, 200, 180), Rgb(112, 60, 76), Rgb(70, 122, 144)};
	const float64	afX[] = {0, 6.7};
	CModel*			pcModel;
	int32			i;
	int32			j;
	SPaint			sColour;
	float64			x;

	pcModel = pcModels->Add("bottle shelves");
	pcModel->Box(0, 0, 0, 7, 2, 3, ShopsRibbedPaint(gsShopsGun), FK_Fridge);
	pcModel->Box(0, 0, 3, 7, 1.8, 3.3, gsShopsChrome, FK_Shelf);
	pcModel->Box(.2, .1, 3.4, 6.8, .3, 9, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 1.9) > .3) ? Rgb(252, 176, 92) : Rgb(120, 70, 44); }, FK_BacklitSignBox)->Keep();
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(0, .3, 3.3 + i * 1.9, 7, 1.5, 3.5 + i * 1.9, gsShopsChrome, FK_Shelf);
		for (j = 0; j < 8; j++)
		{
			sColour = asColours[(i * 3 + j * 2) % 5];
			if ((i * 5 + j) % 7 != 0)
			{
				pcModel->Cylinder(2, .7 + j * .8, .9, .26, 3.5 + i * 1.9, 4.5 + i * 1.9, sColour);
				pcModel->Cylinder(2, .7 + j * .8, .9, .1, 4.5 + i * 1.9, 4.95 + i * 1.9, Times(sColour, .7));
			}
		}
	}
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 3, x + .3, 1.6, 9.2, gsSlate, FK_Shelf);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBoothBench(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("booth bench");
	pcModel->Box(0, 0, 0, 6.8, 2.6, 1.4, gsSlate, FK_BoothSeat);
	pcModel->Box(0, 0, 1.4, 6.8, .8, 5.4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.36) < .14) ? Times(gsVinyl, .66) : gsVinyl; }, FK_BoothSeat);
	pcModel->Box(.1, .8, 1.4, 6.7, 2.7, 2.2, Times(gsVinyl, 1.18), FK_BoothSeat);
	pcModel->Box(0, 0, 5.4, 6.8, .9, 5.7, gsShopsChrome, FK_BoothSeat);
	pcModel->Box(.2, 2.6, .5, 6.6, 2.66, .8, gsShopsPink, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBoothTable(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("booth table", 1, 1, 2);
	pcModel->Box(0, 0, 3, 5, 3, 3.4, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? gsSlate : gsShopsChrome; }, FK_Desk);
	pcModel->Box(1.9, .9, 0, 3.1, 2.1, 3, gsShopsGun, FK_Desk);
	pcModel->Cylinder(2, 2.5, 1.5, .4, 3.4, 3.6, gsShopsChrome);
	pcModel->Ball(SPoint(2.5, 1.5, 4), .5, Rgb(255, 178, 96))->Keep();
	pcModel->Cylinder(2, .9, 2.1, .3, 3.4, 4.2, Rgb(226, 178, 84));
	pcModel->Cylinder(2, 4.2, .8, .3, 3.4, 4.2, Rgb(150, 206, 206));
	pcModel->Cylinder(2, 4, 2.2, .45, 3.4, 3.55, gsBrushed, FK_Ashtray);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeJukebox(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{.15, gsShopsPink}, {3.4, gsShopsPink}, {.7, gsCyan}, {2.85, gsCyan}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("jukebox");
	pcModel->Box(0, 0, 0, 4, 2.2, 5.4, gsSlate, FK_Jukebox);
	pcModel->Cylinder(1, 2, 5.2, 2, 0, 2.2, gsShopsGun, FK_Jukebox);
	for (i = 0; i < 4; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Box(x, 2.2, .6, x + .45, 2.3, 5.4, sColour, FK_Jukebox)->Keep();
	}
	pcModel->Cylinder(1, 2, 5.2, 1.75, 2.2, 2.3, [](const SPoint& p, const SPoint& n)
	{
		if (PyHypot(p.x - 2, p.z - 5.2) > 1.35)
		{
			return gsShopsPink;
		}
		return (p.z > 5.2) ? Rgb(250, 200, 120) : Rgb(40, 34, 44);
	}, FK_Jukebox)->Keep();
	pcModel->Box(1.3, 2.2, 3.6, 2.7, 2.28, 4.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .3) < .18) ? Rgb(250, 226, 180) : Rgb(120, 80, 60); })->Keep();
	pcModel->Box(1.3, 2.2, 1, 2.7, 2.4, 3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .5) < .25) ? gsDark : gsShopsChrome; });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePoolTable(CModels* pcModels)
{
	const int32 aiX[] = {1, 7, 13};
	const float64 afY[] = {.8, 5.4};
	const float64 afX[] = {1.3, 7.5, 13.7};
	const float64 afY2[] = {1.2, 6.1};
	const struct {float64 x; float64 y; SPaint sColour;}	asRows[] =
	{
		{4, 3.6, Rgb(232, 228, 206)},
		{9.6, 3.4, Rgb(214, 178, 70)},
		{10.2, 3, Rgb(178, 58, 50)},
		{10.2, 3.8, Rgb(62, 96, 150)},
		{10.8, 3.4, Rgb(40, 40, 44)},
		{7, 5, Rgb(196, 104, 56)},
	};
	CModel*	pcModel;
	int32	i;
	int32	x;
	int32	j;
	float64	y;
	float64	x2;
	SPaint	sColour;

	pcModel = pcModels->Add("pool table", 2, 1, 2);
	pcModel->Box(.6, .5, 2.2, 14.4, 6.8, 3.4, [](const SPoint& p, const SPoint& n) { return (n.z < .5) ? gsSlate : gsShopsChrome; }, FK_PinballTable);
	pcModel->Box(1.3, 1.2, 3.4, 13.7, 6.1, 3.42, gsBaize, FK_PinballTable);
	for (i = 0; i < 3; i++)
	{
		x = aiX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 0, x + 1, y + 1, 2.2, gsShopsGun, FK_PinballTable);
		}
	}
	for (i = 0; i < 3; i++)
	{
		x2 = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY2[j];
			pcModel->Cylinder(2, x2, y, .42, 3.42, 3.48, gsBlack);
		}
	}
	for (i = 0; i < 6; i++)
	{
		x2 = asRows[i].x;
		y = asRows[i].y;
		sColour = asRows[i].sColour;
		pcModel->Ball(SPoint(x2, y, 3.65), .26, sColour);
	}
	pcModel->Wire(SPoint(5, 4.6, 3.7), SPoint(12.4, 5.7, 3.9), Rgb(196, 164, 112), FK_Air, 2);
	pcModel->Box(1.4, 6.8, 2.5, 13.6, 6.86, 2.8, gsCyan, FK_BlueNeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCardTable(CModels* pcModels)
{
	const struct {float64 x; float64 y;}	asRows[] = {{2.4, 1.1}, {3, 1.2}, {1.2, 2.6}, {4.4, 3}, {2.8, 4.4}, {3.3, 4.5}};
	const struct {float64 x; float64 y; float64 h; SPaint sColour;}	asRows2[] =
	{
		{2.4, 2.8, .7, gsRed},
		{3, 2.4, .5, Rgb(70, 130, 150)},
		{3.5, 3.1, .8, Rgb(214, 190, 110)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	h;
	SPaint	sColour;

	pcModel = pcModels->Add("card table", 1, 1, 1);
	pcModel->Cylinder(2, 3, 3, 2.9, 3, 3.4, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyHypot(p.x - 3, p.y - 3) < 2.4)) ? gsBaize : gsShopsGun; }, FK_Desk);
	pcModel->Cylinder(2, 3, 3, .5, .3, 3, gsShopsChrome, FK_Desk);
	pcModel->Cylinder(2, 3, 3, 1.4, 0, .3, gsSlate, FK_Desk);
	for (i = 0; i < 6; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		pcModel->Box(x, y, 3.4, x + .5, y + .7, 3.45, Rgb(228, 224, 204));
	}
	for (i = 0; i < 3; i++)
	{
		x = asRows2[i].x;
		y = asRows2[i].y;
		h = asRows2[i].h;
		sColour = asRows2[i].sColour;
		pcModel->Cylinder(2, x, y, .28, 3.4, 3.4 + h, sColour);
	}
	pcModel->Box(2.7, 3.4, 3.42, 3.2, 3.9, 4.1, gsLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDrinking(CModels* pcModels)
{
	MakeBarCounter(pcModels);
	MakeBottleShelves(pcModels);
	MakeBoothBench(pcModels);
	MakeBoothTable(pcModels);
	MakeJukebox(pcModels);
	MakePoolTable(pcModels);
	MakeCardTable(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGoodsShelves(CModels* pcModels)
{
	const float64	afX[] = {0, 6.75};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("goods shelves", 1, 1, 2);
	pcModel->Box(0, 1.6, 0, 7, 2, 6.4, gsShopsGun, FK_Shelf);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(0, 0, i * 1.55, 7, 3.6, i * 1.55 + .25, gsBrushed, FK_Shelf);
		AddPacks(pcModel, .2, .2, i * 1.55 + .25, 6.8, 1.5, i * 3 + 1, SNumbers(.7, 1.2));
		AddPacks(pcModel, .2, 2.1, i * 1.55 + .25, 6.8, 3.4, i * 7 + 2, SNumbers(.7, 1.2));
	}
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + .25, 3.6, 6.4, gsSlate, FK_Shelf);
	}
	pcModel->Box(.2, 1.5, 6.4, 6.8, 2.1, 6.7, gsIce, FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTillCounter(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("till counter");
	AddShopsCounter(pcModel, 7, .8, 3.8, 3.8, gsShopsGun, gsCyan);
	AddTill(pcModel, 3.8, 1, 3.8);
	pcModel->Box(.4, 2.2, 3.8, 3, 3.4, 5, [](const SPoint& p, const SPoint& n)
	{
		return ((PyMod(p.x, .5) < .4) && (p.z < 4.8)) ? gsGoods.as[PyRemainder((int32)(p.x / .5), 6)] : gsShopsChrome;
	}, FK_Counter);
	pcModel->Box(6.3, 2.4, 3.8, 6.8, 3.2, 5, Rgb(176, 60, 56), FK_CoinSlot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeColdCabinet(CModels* pcModels)
{
	const float64	afX[] = {0, 6.7};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("cold cabinet");
	pcModel->Box(0, 0, 0, 7, 3, 1.6, [](const SPoint& p, const SPoint& n) { return (n.z < .5) ? gsShopsGun : gsBrushed; }, FK_Fridge);
	pcModel->Box(0, 0, 1.6, 7, .4, 8.4, gsShopsGun, FK_Fridge);
	pcModel->Box(0, 0, 8.4, 7, 2.8, 9.2, gsSlate, FK_Fridge);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 1.6, x + .3, 2.8, 8.4, gsShopsGun, FK_Fridge);
	}
	pcModel->Box(.4, 2, 8.2, 6.6, 2.5, 8.4, gsIce, FK_FluorescentTube)->Keep();
	pcModel->Box(.3, .4, 1.7, 6.7, .5, 8.3, Rgb(112, 186, 192))->Keep();
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(.3, .5, 1.6 + i * 2.2, 6.7, 2.2, 1.8 + i * 2.2, gsShopsChrome, FK_Fridge);
		AddPacks(pcModel, .5, .8, 1.8 + i * 2.2, 6.6, 1.9, i + 21, SNumbers(1, 1.6), .7);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMagazineRack(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("magazine rack");
	pcModel->Box(0, 0, 0, 5.4, .4, 6, gsSlate, FK_Shelf);
	for (i = 0; i < 4; i++)
	{
		pcModel->Picture(SPoint(.1, .4 + (3 - i) * .5, .5 + i * 1.4), SPoint(5.3, .4 + (3 - i) * .5, .5 + i * 1.4), SPoint(.1, .1 + (3 - i) * .4, 1.8 + i * 1.4), [=](float64 u, float64 v)
		{
			if (PyMod(u, .87) < .1)
			{
				return gsSlate;
			}
			if (PyRemainder((int32)(u / .87) + i, 5) != 0)
			{
				return (v > .95) ? Rgb(236, 226, 196) : gsGoods.as[PyRemainder((int32)(u / .87) * 5 + i * 2, 6)];
			}
			return gsBrushed;
		}, FK_Shelf);
		pcModel->Box(0, .3, .4 + i * 1.4, 5.4, .8 + (3 - i) * .5, .6 + i * 1.4, gsShopsChrome, FK_Shelf);
	}
	pcModel->Box(.2, .4, 5.8, 5.2, .6, 6.1, gsAmber, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStockCrates(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 z; SPaint sColour;}	asRows[] =
	{
		{0, 0, 0, Rgb(74, 112, 122)},
		{3, .2, 0, Rgb(150, 84, 58)},
		{.2, 2.4, 0, gsShopsGun},
		{0, .1, 1.8, Rgb(150, 84, 58)},
		{3.1, .1, 1.8, Rgb(74, 112, 122)},
		{.1, 0, 3.6, gsShopsGun},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	z;
	SPaint	sColour;

	pcModel = pcModels->Add("stock crates");
	for (i = 0; i < 6; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		z = asRows[i].z;
		sColour = asRows[i].sColour;
		pcModel->Box(x, y, z, x + 2.8, y + 2.2, z + 1.8, [=](const SPoint& p, const SPoint& n)
		{
			if ((fabs(n.z) < .5) && ((.4 < PyMod(p.z, 1.8)) && (PyMod(p.z, 1.8) < 1.4)) && (PyMod(p.x + p.y, .7) < .35))
			{
				return Times(sColour, .5);
			}
			return ((n.z > .5) && (PyMod(p.x, .7) < .3)) ? Times(sColour, .7) : sColour;
		}, FK_CardboardBox);
	}
	pcModel->Box(3.2, 2.7, 0, 5.8, 4.8, 1.5, gsBrushed, FK_JunctionBox);
	pcModel->Box(3.6, 4.8, .8, 4, 4.86, 1.1, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGlassCase(CModels* pcModels)
{
	const float64	afX[] = {0, 6.6};
	const float64	afY[] = {0, 2.8};
	const SPaint	asColours[] = {Rgb(226, 190, 96), gsShopsChrome, Rgb(196, 80, 66), Rgb(226, 190, 96), Rgb(110, 190, 190), gsShopsChrome};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;
	SPaint			sColour;

	pcModel = pcModels->Add("glass case");
	pcModel->Box(0, 0, 0, 6.8, 3, 2.2, ShopsRibbedPaint(gsSlate), FK_Counter);
	pcModel->Box(.2, .2, 2.2, 6.6, 2.8, 2.3, gsPlum, FK_Counter);
	pcModel->Box(0, 0, 4.4, 6.8, 3, 4.6, [](const SPoint& p, const SPoint& n) { return (((.3 < p.x) && (p.x < 6.5)) && ((.3 < p.y) && (p.y < 2.7))) ? Rgb(92, 126, 132) : gsShopsChrome; }, FK_GlassPane);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 2.2, x + .2, y + .2, 4.4, gsShopsChrome, FK_Counter);
		}
	}
	pcModel->Box(.3, 2.6, 4.2, 6.5, 2.8, 4.4, gsIce, FK_FluorescentTube)->Keep();
	for (i = 0; i < 6; i++)
	{
		sColour = asColours[i];
		pcModel->Box(.6 + i * 1, 1.2 + i % 2 * .6, 2.3, 1.2 + i * 1, 1.8 + i % 2 * .6, 2.6 + i * 3 % 4 * .22, sColour);
	}
	pcModel->Room(0, 0, 2.2, 6.8, 3, 4.4, FK_GlassPane);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBarredCounter(CModels* pcModels)
{
	const float64	afZ[] = {4.9, 8.6};
	CModel*			pcModel;
	int32			i;
	float64			z;

	pcModel = pcModels->Add("barred counter");
	AddShopsCounter(pcModel, 7, .8, 3.8, 4, gsShopsGun, Rgb(255, 170, 70));
	AddTill(pcModel, 4, .9, 4, Rgb(255, 130, 70));
	for (i = 0; i < 9; i++)
	{
		pcModel->Wire(SPoint(.3 + i * .8, 3.2, 4), SPoint(.3 + i * .8, 3.2, 8.6), gsShopsChrome, FK_SecurityGrille);
	}
	for (i = 0; i < 2; i++)
	{
		z = afZ[i];
		pcModel->Box(0, 3, z, 7, 3.4, z + .3, gsBrushed, FK_SecurityGrille);
	}
	pcModel->Room(0, 3, 4, 7, 3.4, 8.8, FK_SecurityGrille);
	pcModel->Box(1.2, 2.6, 4, 3, 3.8, 4.2, gsSlate);
	pcModel->Box(2.2, 3.4, 8, 4.8, 3.5, 8.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x * 2 + p.z, 1.3) > .4) ? Rgb(255, 176, 84) : Rgb(110, 50, 34); }, FK_NeonSign)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShelfOfSets(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("shelf of sets");
	pcModel->TakeTiesByPlace();
	AddRack(pcModel, 7, 2.4, 8.6, 3, gsShopsGun, [](CSolids* pcParts, int32 i, float64 z)
	{
		const int32	aiK[] = {0, 1};
		int32		j;
		int32		k;

		if (i == 0)
		{
			AddTv(pcParts, .5, .5, z, 2.8, 2.2, 1.6, gsSlate);
			pcParts->Box(3.6, .5, z, 6.4, 1.9, z + 1.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .5) < .25) ? gsShopsChrome : gsSlate; }, FK_RadioSet);
			pcParts->Box(3.8, .5, z + 1.2, 6.2, 1.8, z + 2, Rgb(124, 60, 48), FK_RadioSet);
		}
		else if (i == 1)
		{
			pcParts->Box(.5, .5, z, 3, 1.9, z + 1.4, gsBrushed, FK_ReelTapeRecorder);
			for (j = 0; j < 2; j++)
			{
				k = aiK[j];
				pcParts->Cylinder(1, 1.1 + k * 1.2, z + .8, .45, 1.9, 2, gsDark);
			}
			pcParts->Box(3.6, .5, z, 6.3, 2, z + 2, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (p.x < 5.6)) ? Rgb(32, 46, 50) : Rgb(156, 148, 122); }, FK_CRTTelevision);
		}
		else if (i == 2)
		{
			pcParts->Box(.5, .5, z, 1.7, 1.8, z + 2, gsSlate, FK_LoudspeakerHorn);
			pcParts->Box(2, .5, z, 4, 1.8, z + 1, Rgb(150, 88, 54), FK_RadioSet);
			pcParts->Box(4.4, .5, z, 6.4, 1.6, z + 1.8, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .5) < .2) ? gsDark : gsBrushed; }, FK_RadioSet);
			pcParts->Box(2.3, 1.8, z + .4, 3.3, 1.86, z + .7, gsAmber)->Keep();
		}
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHallStall(CModels* pcModels)
{
	const struct {float64 x; float64 y; SPaint sColour;}	asRows[] =
	{
		{.3, .8, Rgb(196, 88, 52)},
		{2.5, .8, Rgb(120, 148, 70)},
		{4.7, .8, Rgb(206, 174, 84)},
		{.3, 2.9, Rgb(150, 70, 92)},
		{2.5, 2.9, Rgb(188, 180, 150)},
	};
	const float64 afX[] = {0, 6.7};
	const struct {float64 x; SPaint sColour;}	asRows2[] = {{1.6, Rgb(166, 84, 66)}, {3.2, Rgb(176, 96, 70)}, {4.6, Rgb(166, 84, 66)}};
	CModel*	pcModel;
	int32	j;
	float64	x;
	float64	y;
	SPaint	sColour;
	int32	i;

	pcModel = pcModels->Add("hall stall");
	pcModel->Box(0, .4, 2.6, 7, 5, 3, gsShopsChrome, FK_Counter);
	AddLegs(pcModel, .1, .5, 6.9, 4.9, 2.6, gsShopsGun, FK_Counter, .4);
	pcModel->Box(.2, .6, .6, 6.8, 4.6, .8, gsShopsGun, FK_Counter);
	for (j = 0; j < 5; j++)
	{
		x = asRows[j].x;
		y = asRows[j].y;
		sColour = asRows[j].sColour;
		pcModel->Box(x, y, 3, x + 2, y + 1.9, 3.5, gsSlate, FK_CardboardBox);
		for (i = 0; i < 9; i++)
		{
			pcModel->Ball(SPoint(x + .5 + i % 3 * .5, y + .5 + i / 3 * .5, 3.6), .33, sColour);
		}
	}
	pcModel->Box(4.9, 3, 3, 6.5, 4.4, 3.6, gsShopsGun);
	pcModel->Cylinder(2, 5.7, 3.7, .7, 4.2, 4.3, gsShopsChrome);
	pcModel->Box(5.4, 3.4, 3.6, 6, 4, 4.2, gsBrushed);
	pcModel->Box(5.2, 4.4, 3.1, 6.2, 4.46, 3.5, gsGreenglow)->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .4, 3, x + .3, .7, 9, gsShopsGun, FK_Pole);
	}
	pcModel->Box(0, .4, 8.8, 7, 2.6, 9.1, gsShopsGun, FK_Pole);
	pcModel->Box(.4, 1.8, 8.6, 6.6, 2.3, 8.8, gsLamp, FK_FluorescentTube)->Keep();
	for (i = 0; i < 3; i++)
	{
		x = asRows2[i].x;
		sColour = asRows2[i].sColour;
		pcModel->ThinWire(SPoint(x, 2.4, 8.8), SPoint(x, 2.4, 7.6), gsDark);
		pcModel->Box(x - .4, 2, 6.2, x + .4, 2.6, 7.6, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHallPartsStall(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(196, 92, 58), Rgb(206, 176, 90), Rgb(84, 150, 160), Rgb(150, 168, 112), Rgb(186, 60, 56)};
	const SPaint	asColours2[] = {Rgb(40, 96, 70), Rgb(44, 84, 110)};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;

	pcModel = pcModels->Add("hall parts stall");
	pcModel->Box(0, .4, 2.6, 7, 5, 3, gsBrushed, FK_Counter);
	AddLegs(pcModel, .1, .5, 6.9, 4.9, 2.6, gsShopsGun, FK_Counter, .4);
	pcModel->Box(0, .4, 3, 7, .7, 9, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.x, 1) > .2) && (PyMod(p.z, 1) > .2)) ? gsSlate : gsShopsGun; }, FK_PatchPanel);
	for (i = 0; i < 5; i++)
	{
		sColour = asColours[i];
		pcModel->Cylinder(1, 1 + i * 1.3, 7.6, .5, .7, 1.1, sColour);
	}
	for (i = 0; i < 6; i++)
	{
		pcModel->Box(.4 + i * 1.1, .7, 4.6, 1.2 + i * 1.1, 1, 6, asColours2[i % 2], FK_CardCage);
	}
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(.4 + i * 1, 2.8, 3, 1.2 + i * 1, 4.7, 3.5, [=](const SPoint& p, const SPoint& n)
		{
			const SPaint	asColours[] = {Rgb(226, 190, 96), gsShopsChrome, Rgb(196, 80, 66), Rgb(84, 150, 160)};
			const SPaint	asColours2[] = {Rgb(226, 190, 96), gsShopsChrome, Rgb(196, 80, 66), Rgb(84, 150, 160)};

			return ((n.z > .5) && (.5 < p.z)) ? asColours2[PyRemainder((int32)(p.x * 4) + (int32)(p.y * 4) + i, 4)] : gsSlate;
		}, FK_CardboardBox);
	}
	pcModel->Box(4.6, 2, 3, 6.6, 4, 5, gsShopsGun, FK_ComputerTerminalDisplay);
	pcModel->Box(4.8, 4, 3.4, 6, 4.08, 4.8, [](const SPoint& p, const SPoint& n) { return (fabs(p.z - 4.1 - sin(p.x * 5) * .4) < .2) ? gsGreenglow : Rgb(18, 44, 36); })->Keep();
	pcModel->Box(1, 1.4, 3, 3.4, 2.5, 3.8, Rgb(156, 148, 122), FK_RadioSet);
	pcModel->Box(.4, 1, 8.8, 6.6, 1.5, 9, gsCyan, FK_BlueNeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBuying(CModels* pcModels)
{
	MakeGoodsShelves(pcModels);
	MakeTillCounter(pcModels);
	MakeColdCabinet(pcModels);
	MakeMagazineRack(pcModels);
	MakeStockCrates(pcModels);
	MakeGlassCase(pcModels);
	MakeBarredCounter(pcModels);
	MakeShelfOfSets(pcModels);
	MakeHallStall(pcModels);
	MakeHallPartsStall(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRepairBench(CModels* pcModels)
{
	const float64 afZ[] = {4, 4.6, 5.2};
	const struct {float64 x; float64 h; SPaint sColour;}	asRows[] =
	{
		{4, 5, Rgb(250, 190, 110)},
		{4.8, 4.6, gsShopsChrome},
		{5.5, 5.1, Rgb(250, 190, 110)},
		{6.1, 4.5, Rgb(178, 70, 56)},
	};
	CModel*	pcModel;
	int32	i;
	float64	z;
	float64	x;
	float64	h;
	SPaint	sColour;

	pcModel = pcModels->Add("repair bench");
	pcModel->Room(3.8, 1, 6, 7, 3, 7.5, FK_FluorescentTube);
	pcModel->Room(6, 0, 3.4, 7, 1, 7.5, FK_FluorescentTube);
	pcModel->Box(0, 0, 3, 7, 4, 3.4, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && ((.4 < p.x) && (p.x < 6.6)) && (p.y > 1.6)) ? Rgb(52, 96, 84) : gsBrushed; }, FK_Desk);
	AddLegs(pcModel, 0, .1, 7, 3.9, 3, gsShopsGun, FK_Desk, .4);
	pcModel->Box(.3, .1, 3.4, 3.1, 1.6, 5.6, gsShopsGun, FK_ComputerTerminalDisplay);
	pcModel->Box(.5, 1.6, 3.8, 2, 1.68, 5.4, [](const SPoint& p, const SPoint& n)
	{
		if (fabs(p.z - 4.6 - sin(p.x * 5) * .5) < .18)
		{
			return gsGreenglow;
		}
		return ((PyMod(p.x, .5) < .1) || (PyMod(p.z, .5) < .1)) ? Rgb(26, 58, 48) : Rgb(16, 40, 34);
	})->Keep();
	for (i = 0; i < 3; i++)
	{
		z = afZ[i];
		pcModel->Cylinder(1, 2.5, z, .2, 1.6, 1.9, Rgb(210, 204, 180));
	}
	pcModel->Box(3.4, .3, 3.4, 6.6, 2.2, 5.4, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) || ((n.y > .5) && ((.3 < p.x - 3.4) && (p.x - 3.4 < 2.9)) && (p.z > 3.8)))
		{
			return Open();
		}
		return Rgb(124, 92, 64);
	}, FK_CRTTelevision);
	pcModel->Box(3.6, .5, 3.6, 6.4, 2, 3.8, Rgb(40, 96, 70));
	for (i = 0; i < 4; i++)
	{
		x = asRows[i].x;
		h = asRows[i].h;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, 1.2, .25, 3.8, h, sColour);
	}
	pcModel->Wire(SPoint(1.2, 3, 3.6), SPoint(2.6, 2.6, 4), Rgb(206, 120, 56), FK_Air, 2);
	pcModel->Box(1, 3, 3.5, 1.3, 3.2, 3.7, Rgb(255, 120, 60))->Keep();
	AddPapers(pcModel, 4.6, 2.6, 3.4, 4, 2);
	pcModel->ThinWire(SPoint(6.7, .4, 3.4), SPoint(6.7, .6, 7.2), gsShopsChrome, FK_Air, 2);
	pcModel->ThinWire(SPoint(6.7, .6, 7.2), SPoint(4.6, 2, 7), gsShopsChrome, FK_Air, 2);
	pcModel->Box(3.8, 1.6, 6.5, 5.2, 2.6, 7, Rgb(176, 70, 56), FK_FluorescentTube);
	pcModel->Box(4, 1.8, 6.35, 5, 2.4, 6.5, gsLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePartsDrawers(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("parts drawers");
	pcModel->Box(0, 0, 0, 5, 2.2, 8, DrawersPaint(gsShopsGun, 11, .83, Rgb(206, 190, 144), 8), FK_CardIndexDrawer);
	pcModel->Box(.4, .4, 8, 2.8, 1.8, 8.9, gsBrushed, FK_RadioSet);
	pcModel->Box(.7, 1.8, 8.3, 1.8, 1.86, 8.6, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStackedSets(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("stacked sets");
	AddTv(pcModel, 0, 0, 0, 3.4, 3, 3, Rgb(96, 100, 94), Rgb(44, 62, 66));
	pcModel->Box(3.6, .2, 0, 6.4, 3, 2.6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((3.9 < p.x) && (p.x < 5.6)) && ((.4 < p.z) && (p.z < 2.2)))
		{
			return Rgb(30, 42, 46);
		}
		return Rgb(82, 91, 102);
	}, FK_CRTTelevision);
	pcModel->Box(.2, .2, 3, 3, 2.8, 5.6, Rgb(156, 148, 122), FK_CRTTelevision);
	pcModel->Box(.5, 2.8, 3.4, 2.2, 2.9, 5.2, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {Rgb(214, 230, 226), Rgb(92, 120, 126), Rgb(150, 180, 180)};

		return asColours[PyRemainder((int32)(p.x * 7 + sin(p.z * 40) * 3), 3)];
	})->Keep();
	pcModel->Box(3.4, .3, 2.6, 6, 2.6, 4.4, gsSlate, FK_CRTTelevision);
	pcModel->Box(.6, .4, 5.6, 3, 2.4, 7.4, gsShopsGun, FK_CRTTelevision);
	pcModel->ThinWire(SPoint(4.6, 1, 4.4), SPoint(5.6, .8, 6.6), gsShopsChrome);
	pcModel->ThinWire(SPoint(4.6, 1, 4.4), SPoint(3.8, .8, 6.4), gsShopsChrome);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMending(CModels* pcModels)
{
	MakeRepairBench(pcModels);
	MakePartsDrawers(pcModels);
	MakeStackedSets(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoinWashers(CModels* pcModels)
{
	const float64 afX[] = {0, 3.6};
	const struct {float64 x; SPaint sColour;}	asRows[] = {{0, Rgb(255, 120, 70)}, {3.6, gsGreenglow}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("coin washers");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + 3.4, 3.4, 5, [](const SPoint& p, const SPoint& n)
		{
			if (p.z < .5)
			{
				return Times(gsBrushed, .6);
			}
			return ((p.z < 4) || (n.z > .5)) ? Rgb(188, 194, 184) : gsShopsGun;
		}, FK_VendingMachine);
	}
	AddDrum(pcModel, 1.7, 2.2, Rgb(120, 190, 200));
	AddDrum(pcModel, 5.3, 2.2, Rgb(84, 120, 132));
	for (i = 0; i < 2; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Box(x + .3, 3.4, 4.2, x + 1.1, 3.5, 4.8, gsDark, FK_CoinSlot);
		pcModel->Box(x + 1.6, 3.4, 4.3, x + 2.9, 3.46, 4.7, sColour)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoinDryers(CModels* pcModels)
{
	const struct {float64 x; float64 z; SPaint sColour;}	asRows[] =
	{
		{1.75, 2, Rgb(232, 150, 84)},
		{5.25, 2, Rgb(70, 80, 84)},
		{1.75, 6.5, Rgb(70, 80, 84)},
		{5.25, 6.5, Rgb(232, 150, 84)},
	};
	const float64 afX[] = {1.3, 4.8};
	const float64 afZ[] = {3.6, 8.1};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	z;
	SPaint	sColour;
	int32	j;

	pcModel = pcModels->Add("coin dryers");
	pcModel->Box(0, 0, 0, 7, 3.4, 9, [](const SPoint& p, const SPoint& n)
	{
		return ((n.y > .5) && ((PyMod(p.x, 3.5) < .15) || (PyMod(p.z, 4.5) < .15))) ? Times(gsShopsGun, .6) : gsShopsGun;
	}, FK_VendingMachine);
	for (i = 0; i < 4; i++)
	{
		x = asRows[i].x;
		z = asRows[i].z;
		sColour = asRows[i].sColour;
		AddDrum(pcModel, x, z, sColour);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			z = afZ[j];
			pcModel->Box(x, 3.4, z, x + .9, 3.46, z + .4, gsAmber)->Keep();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFoldingTable(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 h; SPaint sColour;}	asRows[] =
	{
		{.5, .6, 1.2, Rgb(168, 176, 170)},
		{2.4, .8, .8, Rgb(150, 70, 62)},
		{4.8, .6, 1.4, Rgb(84, 124, 140)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	h;
	SPaint	sColour;

	pcModel = pcModels->Add("folding table", 1, 1, 2);
	pcModel->Box(0, 0, 3, 7, 3.8, 3.4, gsShopsChrome, FK_Desk);
	AddLegs(pcModel, .1, .1, 6.9, 3.7, 3, gsShopsGun, FK_Desk, .4);
	pcModel->Box(.2, .3, .8, 6.8, 3.5, 1, gsShopsGun, FK_Desk);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		h = asRows[i].h;
		sColour = asRows[i].sColour;
		pcModel->Box(x, y, 3.4, x + 1.5, y + 1.3, 3.4 + h, [=](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && (PyMod(p.z, .4) < .12)) ? Times(sColour, .7) : sColour; });
	}
	pcModel->Box(2.6, 1.4, 1, 5, 3, 2.3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .5) < .2) ? Times(Rgb(84, 124, 140), .6) : Rgb(84, 124, 140); }, FK_CardboardBox);
	pcModel->Box(.2, 3.8, 3.05, 6.8, 3.86, 3.3, gsCyan, FK_BlueNeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSoapMachine(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("soap machine");
	pcModel->Box(0, 0, 0, 3.2, 1.8, 7.4, Rgb(56, 104, 124), FK_VendingMachine);
	pcModel->Box(.3, 1.8, 4, 2.9, 1.86, 6.9, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {Rgb(236, 226, 196), Rgb(232, 130, 80), Rgb(150, 206, 206)};
		const SPaint	asColours2[] = {Rgb(236, 226, 196), Rgb(232, 130, 80), Rgb(150, 206, 206)};

		if ((PyMod(p.x, .9) > .2) && (PyMod(p.z, 1.4) > .4))
		{
			return asColours2[PyRemainder((int32)(p.x / .9), 3)];
		}
		return Rgb(40, 84, 104);
	}, FK_VendingMachine)->Keep();
	pcModel->Box(.5, 1.8, 1, 2.7, 2.1, 2, gsDark);
	pcModel->Box(2.2, 1.8, 2.7, 2.8, 1.95, 3.6, gsShopsChrome, FK_CoinSlot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWaitingBench(CModels* pcModels)
{
	const float64 afX[] = {.6, 5.8};
	const struct {float64 x; SPaint sColour;}	asRows[] = {{.1, Rgb(74, 104, 112)}, {2.4, Rgb(74, 104, 112)}, {4.7, Rgb(150, 78, 48)}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("waiting bench");
	pcModel->Box(0, .8, 1.4, 6.8, 1.4, 1.8, gsShopsChrome, FK_Bench);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .4, 0, x + .4, 2.2, 1.4, gsShopsGun, FK_Bench);
	}
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Box(x, .3, 1.8, x + 2, 2.5, 2.2, sColour, FK_Bench);
		pcModel->Box(x, .1, 2.1, x + 2, .5, 4.4, sColour, FK_Bench);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBathPool(CModels* pcModels)
{
	const float64	afX[] = {4, 11.6};
	const float64	afX2[] = {4, 11.6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("bath pool", 2, 1, 2);
	pcModel->Box(.4, .4, 0, 15.2, 7, 2.6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) && ((1.2 < p.x) && (p.x < 14.4)) && ((1.2 < p.y) && (p.y < 6.2)))
		{
			return Open();
		}
		if (n.z > .5)
		{
			return gsShopsChrome;
		}
		return ((PyMod(p.x, 1) > .12) && (PyMod(p.z, 1) > .12)) ? Rgb(88, 116, 122) : Rgb(52, 72, 80);
	}, FK_Water);
	pcModel->Box(1.2, 1.2, 0, 14.4, 6.2, 2, [](const SPoint& p, const SPoint& n)
	{
		if (sin(p.x * 2.1 + sin(p.y * 1.7) * 1.4) > .78)
		{
			return Rgb(150, 232, 226);
		}
		return (PySquare(p.x - 7.6) / 36 + PySquare(p.y - 3.7) / 4 < 1) ? Rgb(64, 170, 176) : Rgb(46, 134, 146);
	}, FK_Water)->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, .9, .25, 2.6, 4, gsShopsChrome);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Wire(SPoint(x, .9, 4), SPoint(x, 1.8, 3.8), gsShopsChrome, FK_Air, 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSaunaCabin(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("sauna cabin");
	pcModel->Box(0, 0, 0, 7, 7, 9, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(92, 100, 98);
		}
		if (PyMod(p.z, 1.2) < .18)
		{
			return Times(Rgb(77, 85, 81), .6);
		}
		if ((p.x < .5) || ((p.x > 6.5) && (p.y > 6.5)) || (p.y < .5) || (p.z > 8.3) || (p.z < .5))
		{
			return Rgb(74, 88, 94);
		}
		return Rgb(77, 85, 81);
	}, FK_WoodenFloor);
	pcModel->Box(1.8, 7, .3, 4.6, 7.05, 7.6, gsShopsGun, FK_Door);
	pcModel->Box(2.3, 7.05, 4, 4.1, 7.1, 6.8, Rgb(255, 176, 96), FK_LitGlassPane)->Keep();
	pcModel->Box(4.1, 7.05, 2.6, 4.35, 7.2, 3.8, gsShopsChrome);
	pcModel->Box(5.3, 7, 5, 6.2, 7.06, 5.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .4) < .28) ? Rgb(255, 90, 60) : Rgb(70, 24, 22); }, FK_SevenSegmentLEDDisplay)->Keep();
	pcModel->Cylinder(2, 5.4, 1.6, .6, 9, 12, gsShopsChrome, FK_CoolingPipe);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShowerRow(CModels* pcModels)
{
	const float64	afX[] = {1.2, 3.5, 5.8};
	const float64	afX2[] = {2.25, 4.55};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("shower row");
	pcModel->Box(0, 0, 0, 7, .4, 8, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.x, 1) > .12) && (PyMod(p.z, 1) > .12)) ? Rgb(84, 112, 116) : Rgb(54, 74, 80); }, FK_ShowerTray);
	pcModel->Box(0, .4, 0, 7, 3, .4, [](const SPoint& p, const SPoint& n) { return ((p.y > 2.4) && (PyMod(p.x, .5) < .3)) ? gsDark : gsBrushed; }, FK_ShowerTray);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->ThinWire(SPoint(x, .5, 3), SPoint(x, .5, 7.2), gsShopsChrome, FK_Air, 2);
		pcModel->Wire(SPoint(x, .5, 7.2), SPoint(x, 1.4, 7.2), gsShopsChrome, FK_Air, 2);
		pcModel->Cylinder(2, x, 1.4, .45, 6.9, 7.1, gsShopsChrome, FK_ShowerTray);
		pcModel->Cylinder(1, x, 3.4, .25, .4, .8, gsRed);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x, .4, 0, x + .2, 2.6, 5, Rgb(92, 126, 132), FK_GlassPane);
	}
	pcModel->Box(.3, .4, 7.6, 6.7, .5, 7.9, gsIce, FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWashing(CModels* pcModels)
{
	MakeCoinWashers(pcModels);
	MakeCoinDryers(pcModels);
	MakeFoldingTable(pcModels);
	MakeSoapMachine(pcModels);
	MakeWaitingBench(pcModels);
	MakeBathPool(pcModels);
	MakeSaunaCabin(pcModels);
	MakeShowerRow(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBarberChair(CModels* pcModels)
{
	const float64	afX[] = {0, 3.2};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("barber chair");
	pcModel->Cylinder(2, 1.8, 2, 1.4, 0, .4, gsShopsChrome, FK_SwivelChair);
	pcModel->Cylinder(2, 1.8, 2, .5, .4, 2, gsShopsChrome, FK_SwivelChair);
	pcModel->Box(.4, .8, 2, 3.2, 3.4, 2.7, gsVinyl, FK_SwivelChair);
	pcModel->Box(.5, .3, 2.6, 3.1, .9, 5.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 1) < .12) ? Times(gsVinyl, .7) : gsVinyl; }, FK_SwivelChair);
	pcModel->Box(1.1, .3, 5.7, 2.5, .8, 6.4, gsVinyl, FK_SwivelChair);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .8, 3.6, x + .4, 2.8, 3.9, gsShopsChrome, FK_SwivelChair);
	}
	pcModel->Box(.8, 3.4, .8, 2.8, 4.4, 1.1, gsShopsChrome, FK_SwivelChair);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBarberMirror(CModels* pcModels)
{
	const float64	afX[] = {.1, 5.9};
	const float64	afZ[] = {3.9, 5, 6.1, 7.2, 8.3};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			z;

	pcModel = pcModels->Add("barber mirror");
	pcModel->Box(0, 0, 2.6, 6.4, 1.6, 3, gsShopsChrome, FK_Sink);
	pcModel->Cylinder(2, 3.2, 1, .7, 3, 3.1, Rgb(46, 62, 68));
	pcModel->Box(2.4, .2, 0, 4, 1.2, 2.6, gsShopsGun, FK_Sink);
	pcModel->Box(.4, 0, 3.8, 6, .3, 8.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x + p.z, 3.2) > .5) ? Rgb(120, 158, 164) : Rgb(170, 204, 206); }, FK_MirroredGlass);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 5; j++)
		{
			z = afZ[j];
			pcModel->Box(x, .1, z, x + .45, .5, z + .45, Rgb(255, 232, 180), FK_IndicatorLamp)->Keep();
		}
	}
	AddBottles(pcModel, .6, 2.2, .7, 3, 3, 1);
	pcModel->Box(4.6, .5, 3, 5.6, 1.2, 3.6, Rgb(178, 60, 56));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGameCabinet(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{1.6, Rgb(250, 214, 100)}, {2.1, gsCyan}, {2.6, gsRed}};
	const float64 afX[] = {.9, 1.7};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("game cabinet");
	pcModel->Box(0, 0, 0, 3, 2.8, 3, SidePaint(gsSlate, gsShopsPink), FK_ArcadeCabinet);
	pcModel->Box(0, 0, 3, 3, 1.6, 7, SidePaint(gsSlate, gsShopsPink), FK_ArcadeCabinet);
	pcModel->Box(0, 0, 7, 3, 2.4, 8.2, SidePaint(gsSlate, gsShopsPink), FK_ArcadeCabinet);
	pcModel->Box(0, 1.6, 3, 3, 3.2, 3.5, gsShopsGun, FK_ArcadeCabinet);
	pcModel->Box(.2, 2.4, 7.2, 2.8, 2.46, 8, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x * 2 + p.z * 1.4, 1.5) > .5) ? Rgb(255, 214, 120) : Rgb(214, 60, 110); })->Keep();
	pcModel->Box(.35, 1.6, 4, 2.65, 1.7, 6.7, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {Rgb(110, 236, 140), Rgb(250, 214, 100), Rgb(240, 100, 150)};
		const SPaint	asColours2[] = {Rgb(110, 236, 140), Rgb(250, 214, 100), Rgb(240, 100, 150)};

		if (PyRemainder((int32)(p.x * 4) * 7 + (int32)(p.z * 4) * 5, 9) > 2)
		{
			return Rgb(24, 28, 60);
		}
		return asColours2[PyRemainder((int32)(p.z * 2), 3)];
	}, FK_ArcadeCabinet)->Keep();
	pcModel->Wire(SPoint(.8, 2.4, 3.5), SPoint(.8, 2.4, 4.1), gsRed, FK_Air, 3);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, 2.5, .16, 3.5, 3.65, sColour);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 2.8, 1.4, x + .4, 2.86, 2, Rgb(255, 120, 70), FK_CoinSlot)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePinball(CModels* pcModels)
{
	const float64	afX[] = {0, 2.9};
	const float64	afY[] = {.4, 6};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("pinball");
	pcModel->Room(0, .4, 0, 3.2, 7, 5, FK_PinballTable);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 0, x + .3, y + .3, (y > 3) ? 2.8 : 3.2, gsShopsChrome, FK_PinballTable);
		}
	}
	pcModel->Box(0, .4, 2.6, 3.2, 6.6, 3.8, [](const SPoint& p, const SPoint& n) { return (PyMod(p.y, 1.6) < .5) ? Rgb(176, 60, 62) : gsSlate; }, FK_PinballTable);
	pcModel->Picture(SPoint(.2, 6.4, 3.84), SPoint(3, 6.4, 3.84), SPoint(.2, 1.4, 4.3), [](float64 u, float64 v)
	{
		if (PyRemainder((int32)(u * 2.2) * 5 + (int32)(v * 1.6) * 3, 7) == 0)
		{
			return Rgb(255, 224, 140);
		}
		return (PyRemainder((int32)(u * 2.2) * 5 + (int32)(v * 1.6) * 3, 7) == 3) ? Rgb(240, 90, 130) : Rgb(54, 130, 140);
	}, FK_PinballTable)->Keep();
	pcModel->Box(0, .2, 3.8, 3.2, 1.2, 7.6, gsSlate, FK_PinballTable);
	pcModel->Box(.2, 1.2, 4.6, 3, 1.28, 7.4, [](const SPoint& p, const SPoint& n)
	{
		if ((p.z > 6.6) && (PyMod(p.x, .5) < .34))
		{
			return Rgb(255, 200, 100);
		}
		return (PySquare(p.x - 1.6) + PySquare(p.z - 5.6) < .9) ? Rgb(196, 70, 120) : Rgb(60, 90, 150);
	}, FK_PinballTable)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTableGame(CModels* pcModels)
{
	const float64	afX[] = {-.0, 4.1};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("table game", 1, 1, 2);
	pcModel->Room(0, 0, 0, 5, 4, 3, FK_ArcadeCabinet);
	pcModel->Box(.2, .2, 2.2, 4.4, 3.6, 2.7, gsShopsGun, FK_ArcadeCabinet);
	pcModel->Box(1, .8, 0, 3.6, 3, 2.2, gsSlate, FK_ArcadeCabinet);
	pcModel->Box(1, .8, 2.7, 3.6, 3, 2.74, [](const SPoint& p, const SPoint& n)
	{
		return (PyRemainder((int32)(p.x * 3) * 5 + (int32)(p.y * 3) * 3, 8) < 2) ? Rgb(120, 240, 150) : Rgb(22, 38, 52);
	}, FK_ArcadeCabinet)->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 1.4, 2, x + .5, 2.4, 2.5, gsShopsChrome);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChangeMachine(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("change machine");
	pcModel->Box(0, 0, 0, 3, 2, 7, Rgb(150, 116, 54), FK_VendingMachine);
	pcModel->Box(.4, 2, 2, 2.6, 2.3, 2.8, gsDark, FK_CoinSlot);
	pcModel->Box(.3, 2, 5.6, 2.7, 2.06, 6.7, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x * 3 + p.z * 2, 2) > .7) ? Rgb(255, 236, 180) : Rgb(180, 90, 40); }, FK_VendingMachine)->Keep();
	pcModel->Box(.5, 2, 3.4, 1.3, 2.1, 4.8, gsShopsChrome, FK_CardSlot);
	pcModel->Box(1.8, 2, 3.8, 2.4, 2.06, 4.4, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDeckBooth(CModels* pcModels)
{
	const float64	afX[] = {1.2, 5.8};
	const SPaint	asColours[] = {gsRed, gsAmber, gsGreen, gsCyan};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;

	pcModel = pcModels->Add("deck booth");
	pcModel->Box(0, 1.2, 0, 7, 4.4, 4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.75) < .15) ? Times(gsSlate, .7) : gsSlate; }, FK_ReelToReelTapeDrive);
	pcModel->Box(0, 1, 4, 7, 4.6, 4.3, gsShopsChrome, FK_ReelToReelTapeDrive);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(.3 + i * 1.65, 4.4, .8, 1.6 + i * 1.65, 4.46, 3.4, [=](const SPoint& p, const SPoint& n)
		{
			const SPaint	asColours[] = {gsShopsPink, gsCyan, gsAmber, gsShopsPink};
			const float64	afNumbers[] = {1.8, 2.4, 1.2, 2};
			const SPaint	asColours2[] = {gsShopsPink, gsCyan, gsAmber, gsShopsPink};
			const float64	afNumbers2[] = {1.8, 2.4, 1.2, 2};

			return ((p.z - .8 < afNumbers2[i]) && (PyMod(p.z, .4) < .28)) ? asColours2[i] : Rgb(30, 34, 44);
		})->Keep();
	}
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 2.4, .95, 4.3, 4.6, gsBrushed, FK_ReelTapeRecorder);
		pcModel->Cylinder(2, x, 2.4, .6, 4.6, 4.65, Rgb(63, 72, 70));
		pcModel->Cylinder(2, x, 2.4, .2, 4.65, 4.9, gsShopsChrome);
	}
	pcModel->Box(2.4, 1.4, 4.3, 4.6, 3.6, 4.7, gsShopsGun, FK_FrontPanelWithToggleSwitches);
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 4; j++)
		{
			if ((i + j) % 3 != 0)
			{
				pcModel->Box(2.6 + i * .5, 1.7 + j * .5, 4.7, 2.85 + i * .5, 1.95 + j * .5, 4.8, asColours[(i + j * 3) % 4])->Keep();
			}
		}
	}
	pcModel->ThinWire(SPoint(4.4, 1.4, 4.7), SPoint(4, 2, 6.4), gsShopsChrome);
	pcModel->Ball(SPoint(4, 2, 6.5), .3, gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSpeakerStack(CModels* pcModels)
{
	const struct {float64 z; SPaint sColour;}	asRows[] = {{1.9, gsShopsPink}, {5.5, gsCyan}};
	CModel*	pcModel;
	int32	i;
	float64	z;
	SPaint	sColour;

	pcModel = pcModels->Add("speaker stack");
	pcModel->Box(0, 0, 0, 4.4, 3.2, 11, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 3.7) < .16) ? Times(gsSlate, .6) : gsSlate; }, FK_LoudspeakerHorn);
	for (i = 0; i < 2; i++)
	{
		z = asRows[i].z;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(1, 2.2, z, 1.5, 3.2, 3.4, Rgb(40, 44, 48));
		pcModel->Cylinder(1, 2.2, z, .6, 3.4, 3.55, gsBrushed);
		pcModel->Cylinder(1, 2.2, z, 1.72, 3.18, 3.3, [=](const SPoint& p, const SPoint& n) { return (PyHypot(p.x - 2.2, p.z - z) > 1.55) ? sColour : Open(); })->Keep();
	}
	pcModel->Box(.4, 3.2, 8, 4, 3.5, 10.4, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.x - .4, .6) < .4) && (PyMod(p.z, .6) < .4)) ? gsDark : gsBrushed; }, FK_LoudspeakerHorn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLightTower(CModels* pcModels)
{
	const struct {float64 z; SPaint sColour;}	asRows[] = {{5.4, gsShopsPink}, {7.4, gsCyan}, {9.4, gsAmber}, {11.2, gsGreen}};
	CModel*	pcModel;
	int32	i;
	float64	z;
	SPaint	sColour;

	pcModel = pcModels->Add("light tower");
	pcModel->Cylinder(2, 1.6, 1.6, 1.4, 0, .4, gsSlate, FK_Pole);
	pcModel->Box(1.2, 1.2, .4, 2, 2, 12, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z + p.x + p.y, 1.2) < .5) ? gsSlate : gsShopsChrome; }, FK_Pole);
	for (i = 0; i < 4; i++)
	{
		z = asRows[i].z;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(1, 1.6, z, .8, 1.9, 2.9, gsShopsGun, FK_Searchlight);
		pcModel->Cylinder(1, 1.6, z, .65, 2.9, 2.96, sColour)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoatCounter(CModels* pcModels)
{
	const float64	afX[] = {0, 6.7};
	const SPaint	asColours[] = {Rgb(66, 74, 84), Rgb(112, 50, 58), Rgb(52, 60, 58), Rgb(101, 125, 130), Rgb(66, 74, 84), Rgb(74, 96, 110), Rgb(52, 48, 60)};
	CModel*			pcModel;
	int32			i;
	float64			x;
	SPaint			sColour;

	pcModel = pcModels->Add("coat counter");
	AddShopsCounter(pcModel, 7, 1.8, 4.4, 4, gsSlate, gsCyan);
	pcModel->Wire(SPoint(.3, .5, 7.4), SPoint(6.7, .5, 7.4), gsShopsChrome, FK_Shelf, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + .3, .8, 7.6, gsShopsGun, FK_Shelf);
	}
	for (i = 0; i < 7; i++)
	{
		sColour = asColours[i];
		pcModel->Box(.6 + i * .85, .1, 3, 1.2 + i * .85, 1, 7.2, sColour, FK_Locker);
	}
	pcModel->Box(5, 2.4, 4, 6.4, 3.6, 4.6, Rgb(178, 60, 56), FK_CoinSlot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKaraokeScreen(CModels* pcModels)
{
	const float64	afX[] = {0, 5.9};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("karaoke screen");
	pcModel->Box(0, 0, 0, 7, 2, 2.4, ShopsRibbedPaint(gsSlate), FK_Shelf);
	pcModel->Box(1.2, 0, 2.4, 5.8, 1.8, 6.6, gsShopsGun, FK_CRTTelevision);
	pcModel->Box(1.6, 1.8, 2.9, 5.4, 1.9, 6.2, [](const SPoint& p, const SPoint& n)
	{
		if (((3.2 < p.z) && (p.z < 3.7)) && (PyMod(p.x, .5) < .36))
		{
			return Rgb(250, 240, 200);
		}
		if (p.z < 4.4)
		{
			return Rgb(250, 130, 170);
		}
		return (PySquare(p.x - 3.4) + PySquare(p.z - 5.1) < .5) ? Rgb(255, 178, 110) : Rgb(70, 90, 160);
	}, FK_CRTTelevision)->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 2.4, x + 1.1, 1.6, 7.4, gsSlate, FK_LoudspeakerHorn);
		pcModel->Cylinder(1, x + .55, 3.6, .4, 1.6, 1.7, gsBrushed);
		pcModel->Cylinder(1, x + .55, 5, .4, 1.6, 1.7, gsBrushed);
	}
	pcModel->Box(1, 2, .9, 6, 2.06, 1.3, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {gsAmber, gsRed, gsGreen};
		const SPaint	asColours2[] = {gsAmber, gsRed, gsGreen};

		return (PyMod(p.x, .5) < .3) ? asColours2[PyRemainder((int32)(p.x * 2), 3)] : gsSlate;
	})->Keep();
	pcModel->Box(1.2, 0, 6.6, 5.8, 1, 7, gsShopsChrome);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSongTable(CModels* pcModels)
{
	const struct {float64 x; float64 y;}	asRows[] = {{.6, .7}, {3, 1.9}};
	const struct {float64 x; float64 y; SPaint sColour;}	asRows2[] = {{2.4, .8, Rgb(226, 178, 84)}, {4.2, .9, Rgb(214, 100, 140)}, {1.2, 2.5, Rgb(150, 206, 206)}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	SPaint	sColour;

	pcModel = pcModels->Add("song table", 1, 1, 2);
	pcModel->Box(0, 0, 1.8, 5, 3.4, 2.2, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && ((.3 < p.x) && (p.x < 4.7)) && ((.3 < p.y) && (p.y < 3.1))) ? gsPlum : gsShopsChrome; }, FK_Desk);
	pcModel->Box(1.4, 1, 0, 3.6, 2.4, 1.8, gsSlate, FK_Desk);
	for (i = 0; i < 2; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		pcModel->Wire(SPoint(x, y, 2.4), SPoint(x + .9, y + .5, 2.5), gsDark, FK_Air, 2);
		pcModel->Ball(SPoint(x + 1, y + .55, 2.6), .28, gsShopsChrome);
	}
	for (i = 0; i < 3; i++)
	{
		x = asRows2[i].x;
		y = asRows2[i].y;
		sColour = asRows2[i].sColour;
		pcModel->Cylinder(2, x, y, .28, 2.2, 3, sColour);
	}
	pcModel->Box(1, 3.4, 1.9, 4, 3.46, 2.1, gsShopsPink, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePlaying(CModels* pcModels)
{
	MakeBarberChair(pcModels);
	MakeBarberMirror(pcModels);
	MakeGameCabinet(pcModels);
	MakePinball(pcModels);
	MakeTableGame(pcModels);
	MakeChangeMachine(pcModels);
	MakeDeckBooth(pcModels);
	MakeSpeakerStack(pcModels);
	MakeLightTower(pcModels);
	MakeCoatCounter(pcModels);
	MakeKaraokeScreen(pcModels);
	MakeSongTable(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTreatmentCouch(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("treatment couch");
	pcModel->Box(0, 0, 2.2, 3.2, 7, 2.6, gsShopsChrome, FK_Bunk);
	pcModel->Box(.1, 0, 2.6, 3.1, 7, 3.3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.y, 2.3) > .12) ? Rgb(92, 134, 138) : Rgb(58, 86, 92); }, FK_Bunk);
	pcModel->Box(.4, .2, 3.3, 2.8, 1.6, 3.8, Rgb(188, 192, 180), FK_Bunk);
	AddLegs(pcModel, 0, .4, 3.2, 6.6, 2.2, gsShopsGun, FK_Bunk, .35);
	pcModel->Box(.2, 1, .6, 3, 6, .8, gsShopsGun, FK_Bunk);
	pcModel->Box(.5, 4, .8, 2.2, 5.6, 1.8, gsBrushed, FK_JunctionBox);
	pcModel->Box(3.1, 4.6, 1.2, 3.2, 5, 1.5, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSurgicalChair(CModels* pcModels)
{
	const float64	afX[] = {.2, 3.7};
	const float64	afX2[] = {.2, 3.7};
	CModel*			pcModel;
	int32			i;
	float64			x;
	SPaint			sColour;

	pcModel = pcModels->Add("surgical chair");
	pcModel->Box(.8, 1.4, 0, 3.6, 4, .5, gsShopsGun, FK_SwivelChair);
	pcModel->Cylinder(2, 2.2, 2.8, .7, .5, 2, gsShopsChrome, FK_SwivelChair);
	pcModel->Box(.7, 1.8, 2, 3.7, 4.2, 2.7, Rgb(62, 108, 112), FK_SwivelChair);
	pcModel->Quad(SPoint(.7, 1.8, 2.6), SPoint(3.7, 1.8, 2.6), SPoint(.7, .3, 5.6), Rgb(74, 122, 126), FK_SwivelChair);
	pcModel->Box(.7, .2, 2.7, 3.7, 1.4, 5.4, Rgb(62, 108, 112), FK_SwivelChair);
	pcModel->Box(.9, 4.2, 1.2, 3.5, 6.2, 1.8, Rgb(74, 122, 126), FK_SwivelChair);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 1.6, 3.4, x + .5, 3.8, 3.8, gsShopsChrome, FK_SwivelChair);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x, 2.2, 3.8, x + .5, 2.6, 4, gsDark);
	}
	pcModel->Box(4.6, .3, 0, 6.2, 1.8, 5.8, gsShopsGun, FK_MainframeCabinet);
	pcModel->Box(4.8, 1.8, 4, 6, 1.88, 5.5, [](const SPoint& p, const SPoint& n)
	{
		if (fabs(p.z - 4.7 - (((.9 < PyMod(p.x, 1.2)) && (PyMod(p.x, 1.2) < 1.05)) ? .5 : 0)) < .14)
		{
			return Rgb(255, 110, 90);
		}
		return Rgb(28, 34, 44);
	})->Keep();
	pcModel->Wire(SPoint(5.4, 1, 5.8), SPoint(4.8, 1.2, 8.4), gsShopsChrome, FK_Air, 2);
	pcModel->Wire(SPoint(4.8, 1.2, 8.4), SPoint(2.8, 2.4, 7.8), gsShopsChrome, FK_Air, 2);
	pcModel->Cylinder(2, 2.6, 2.6, 1, 7.2, 7.7, gsShopsChrome, FK_Searchlight);
	pcModel->Cylinder(2, 2.6, 2.6, .8, 7.1, 7.2, Rgb(236, 250, 240))->Keep();
	sColour = Rgb(190, 70, 60);
	pcModel->ThinWire(SPoint(5.6, 1.8, 3), SPoint(3.9, 2.4, 3.9), sColour);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArmLamp(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("arm lamp");
	pcModel->Cylinder(2, 1.4, 1.4, 1.2, 0, .4, gsShopsGun, FK_Pole);
	pcModel->Wire(SPoint(1.4, 1.4, .4), SPoint(1.4, 1.4, 7.6), gsShopsChrome, FK_Pole, 2);
	pcModel->Wire(SPoint(1.4, 1.4, 7.6), SPoint(3.4, 2.4, 7.2), gsShopsChrome, FK_Air, 2);
	pcModel->Cylinder(2, 3.5, 2.5, 1.1, 6.6, 7.1, gsShopsChrome, FK_Searchlight);
	pcModel->Cylinder(2, 3.5, 2.5, .9, 6.5, 6.6, Rgb(236, 250, 240))->Keep();
	pcModel->Box(.8, .8, 3, 2, 2, 4.2, gsShopsGun, FK_JunctionBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeInstrumentCabinet(CModels* pcModels)
{
	const float64	afX[] = {0, 4.75};
	const SPaint	asColours[] = {gsShopsChrome, Rgb(190, 70, 60), Rgb(206, 190, 120), Rgb(84, 150, 160)};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;

	pcModel = pcModels->Add("instrument cabinet");
	pcModel->Box(0, 0, 0, 5, 2.2, 3, DrawersPaint(gsBrushed, 3, 2.5, Rgb(180, 60, 56), 3), FK_FilingCabinet);
	pcModel->Box(0, 0, 3, 5, .3, 8, gsShopsGun, FK_FilingCabinet);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 3, x + .25, 2, 8, gsShopsChrome, FK_FilingCabinet);
	}
	pcModel->Box(0, 0, 8, 5, 2, 8.3, gsShopsChrome, FK_FilingCabinet);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(.25, .3, 3 + i * 1.6, 4.75, 1.8, 3.15 + i * 1.6, Rgb(150, 196, 200), FK_FilingCabinet);
		for (j = 0; j < 6; j++)
		{
			pcModel->Box(.5 + j * .7, .8, 3.15 + i * 1.6, .85 + j * .7, 1.3, 3.8 + i * 1.6 + (j * 3 + i) % 3 * .2, asColours[(i + j * 2) % 4]);
		}
	}
	pcModel->Box(.3, .3, 7.7, 4.7, .6, 7.9, gsIce, FK_FluorescentTube)->Keep();
	pcModel->Box(2.2, 2, 8.4, 2.8, 2.05, 9.6, gsGreen)->Keep();
	pcModel->Box(1.9, 2, 8.7, 3.1, 2.05, 9.3, gsGreen)->Keep();
	pcModel->Box(1.6, .8, 8.3, 3.4, 2, 9.8, gsSlate);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePatientMonitor(CModels* pcModels)
{
	const float64	afX[] = {.4, 2.4};
	const float64	afY[] = {.4, 2};
	const SPaint	asColours[] = {gsRed, gsAmber, gsGreen, gsCyan};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;
	SPaint			sColour;

	pcModel = pcModels->Add("patient monitor");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Cylinder(2, x, y, .35, 0, .5, gsBlack);
		}
	}
	pcModel->Box(0, 0, .5, 2.8, 2.4, .8, gsShopsGun, FK_MainframeCabinet);
	pcModel->Box(1.1, .6, .8, 1.7, 1.2, 4, gsShopsChrome, FK_MainframeCabinet);
	pcModel->Box(0, .1, 4, 2.8, 2, 6.4, gsShopsGun, FK_ComputerTerminalDisplay);
	pcModel->Box(.25, 2, 4.8, 2.55, 2.1, 6.2, [](const SPoint& p, const SPoint& n)
	{
		if (fabs(p.z - 5.4 - (((1 < PyMod(p.x, 1.3)) && (PyMod(p.x, 1.3) < 1.15)) ? .5 : 0)) < .13)
		{
			return gsGreenglow;
		}
		return Rgb(18, 44, 38);
	})->Keep();
	for (i = 0; i < 4; i++)
	{
		sColour = asColours[i];
		pcModel->Box(.4 + i * .6, 2, 4.3, .7 + i * .6, 2.06, 4.6, sColour)->Keep();
	}
	pcModel->Box(.4, .3, 1.6, 2.4, 1.8, 2.8, gsBrushed, FK_MainframeCabinet);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMedicineDrawers(CModels* pcModels)
{
	const struct {float64 a; float64 b; float64 c; float64 d;}	asRows[] = {{3.2, 8.9, 3.8, 10.7}, {2.6, 9.5, 4.4, 10.1}};
	CModel*	pcModel;
	int32	i;
	float64	a;
	float64	b;
	float64	c;
	float64	d;

	pcModel = pcModels->Add("medicine drawers");
	pcModel->Box(0, 0, 0, 7, 2, 8.4, DrawersPaint(Rgb(72, 104, 108), 9, 1, Rgb(214, 210, 186), 8.4), FK_CardIndexDrawer);
	pcModel->Box(0, 0, 8.4, 7, 2.2, 8.8, gsShopsChrome, FK_CardIndexDrawer);
	for (i = 0; i < 2; i++)
	{
		a = asRows[i].a;
		b = asRows[i].b;
		c = asRows[i].c;
		d = asRows[i].d;
		pcModel->Box(a, 2.2, b, c, 2.26, d, gsGreen)->Keep();
	}
	pcModel->Box(2.4, 1.6, 8.8, 4.6, 2.2, 10.9, gsSlate);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePharmacyCounter(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{.8, Rgb(196, 96, 54)}, {1.7, Rgb(214, 210, 186)}, {2.6, Rgb(84, 150, 160)}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("pharmacy counter");
	AddShopsCounter(pcModel, 7, .8, 3.8, 3.8, Rgb(76, 112, 114), gsGreen);
	AddTill(pcModel, 4.2, 1, 3.8);
	pcModel->Box(0, 3, 3.8, 3.8, 3.2, 7, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x + p.z, 2.4) > .4) ? Rgb(112, 150, 152) : Rgb(160, 196, 196); }, FK_GlassPane);
	pcModel->Box(0, 2.9, 7, 7, 3.3, 7.3, gsShopsChrome, FK_Counter);
	pcModel->Box(6.7, 2.9, 3.8, 7, 3.3, 7, gsShopsChrome, FK_Counter);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, 1.8, .35, 3.8, 4.8, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCuring(CModels* pcModels)
{
	MakeTreatmentCouch(pcModels);
	MakeSurgicalChair(pcModels);
	MakeArmLamp(pcModels);
	MakeInstrumentCabinet(pcModels);
	MakePatientMonitor(pcModels);
	MakeMedicineDrawers(pcModels);
	MakePharmacyCounter(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// In shops, bars and launderettes.
//
//////////////////////////////////////////////////////////////////////////
void AddShopModels(CModels* pcModels)
{
	MakeFood(pcModels);
	MakeDrinking(pcModels);
	MakeBuying(pcModels);
	MakeMending(pcModels);
	MakeWashing(pcModels);
	MakePlaying(pcModels);
	MakeCuring(pcModels);
}

