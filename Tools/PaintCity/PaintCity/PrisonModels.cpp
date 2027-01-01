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


#define WALL_HIGH		18.0
#define TOWER_SIDE		16.0
#define COIL_STEPS		24
#define COIL_TURNS		5		//In a game cell, so that it goes on into the next.
#define COIL_RADIUS		.9


const SPaint	gsPrisonConcrete = {108, 116, 122, false};
const SPaint	gsPrisonSlab = {130, 138, 142, false};
const SPaint	gsPrisonCap = {74, 88, 92, false};
const SPaint	gsPrisonSteel = {84, 100, 106, false};
const SPaint	gsPrisonRazor = {176, 190, 188, false};
const SPaint	gsPrisonGlass = {52, 92, 104, false};


//////////////////////////////////////////////////////////////////////////
//
// Thick ribs from top to bottom, darker near the ground and streaked under the cap.  u is along it.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintRibs(float64 u, float64 z, float64 fHigh)
{
	float64	fLight;

	fLight = (PyMod(u, 2) < .7) ? .74 : ((PyMod(u, 2) < 1.1) ? 1.12 : 1);
	fLight *= (z < 1.6) ? .72 : ((z < 3) ? .88 : 1);
	if ((z > fHigh - 4 - PyMod(u * 2.3, 3)) && (PyMod(u + .4, 2.7) < .5))
	{
		fLight *= .84;
	}
	return Times(gsPrisonConcrete, fLight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint RibsPaint(float64 fHigh)
{
	return [=](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return gsPrisonSlab;
		}
		return PaintRibs((fabs(n.x) > .5) ? p.y : p.x, p.z, fHigh);
	};
}


//////////////////////////////////////////////////////////////////////////
//
// Razor wire coiled along a wall's top, from one game cell on into the next.
//
//////////////////////////////////////////////////////////////////////////
static void AddCoil(CModel* pcModel, float64 y, float64 z)
{
	SPoint	sFrom;
	SPoint	sTo;
	float64	a;
	int32	i;

	pcModel->Wire(SPoint(0, y, z), SPoint(8, y, z), gsPrisonCap, FK_BarbedWire);
	for (i = 0; i < COIL_STEPS * 2; i++)
	{
		a = i * PI_MODEL * COIL_TURNS / COIL_STEPS;
		sFrom = SPoint(i * 4.0 / COIL_STEPS + .5 * cos(a), y + COIL_RADIUS * sin(a), z + COIL_RADIUS * cos(a));
		a = (i + 1) * PI_MODEL * COIL_TURNS / COIL_STEPS;
		sTo = SPoint((i + 1) * 4.0 / COIL_STEPS + .5 * cos(a), y + COIL_RADIUS * sin(a), z + COIL_RADIUS * cos(a));
		pcModel->Wire(sFrom, sTo, (sin(a) < 0) ? Times(gsPrisonRazor, .62) : ((i % 5 == 0) ? Rgb(222, 230, 226) : gsPrisonRazor), FK_BarbedWire);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the north side of its cell, which is the side it keeps people from.  There's a buttress to each on the inside.
//
//////////////////////////////////////////////////////////////////////////
static void MakePrisonWall(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("prison wall");
	pcModel->Box(0, 0, 0, 8, 1.4, WALL_HIGH - .8, RibsPaint(WALL_HIGH), FK_RibbedConcrete);
	pcModel->Box(0, 0, 0, 8, 2, 1.6, Times(gsPrisonConcrete, .8), FK_Concrete);
	pcModel->Box(3.1, 1.4, 1.6, 4.9, 2, 14, gsPrisonSlab, FK_Concrete);
	pcModel->Box(0, 0, WALL_HIGH - .8, 8, 1.8, WALL_HIGH, [](const SPoint& p, const SPoint& n)
	{
		return (PyMod(p.x, 4) < .25) ? Rgb(48, 58, 62) : ((n.z > .5) ? Times(gsPrisonCap, 1.3) : gsPrisonCap);
	}, FK_RibbedConcrete);
	AddCoil(pcModel, .9, WALL_HIGH + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// As wide as its cells, so nobody gets by between it and the wall.  Its door's to the south and east, inside the wall.
//
//////////////////////////////////////////////////////////////////////////
static void MakePrisonTower(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("prison tower", 2, 2);
	pcModel->Box(0, 0, 0, TOWER_SIDE, TOWER_SIDE, 1.6, Times(gsPrisonConcrete, .78), FK_Concrete);
	pcModel->Box(0, 0, 1.6, TOWER_SIDE, TOWER_SIDE, 20, [](const SPoint& p, const SPoint& n)
	{
		float64	u;

		u = (fabs(n.x) > .5) ? p.y : p.x;
		//Bands of steel round it, and corners that aren't ribbed.
		if (((p.z > 9.6) && (p.z < 10.4)) || (p.z > 19.4))
		{
			return (PyMod(u, 2) < .3) ? Rgb(148, 162, 162) : gsPrisonCap;
		}
		if ((u < 1.4) || (u > TOWER_SIDE - 1.4))
		{
			return Times(gsPrisonSlab, (p.z < 3) ? .82 : .96);
		}
		return PaintRibs(u, p.z, 20);
	}, FK_RibbedConcrete);
	for (i = 0; i < 2; i++)
	{
		//Slits with a lamp behind them, to both sides that are seen.
		pcModel->Box(4 + i * 7, TOWER_SIDE, 13, 4.8 + i * 7, TOWER_SIDE + .02, 17, gsWarm)->Keep();
		pcModel->Box(TOWER_SIDE, 4 + i * 7, 13, TOWER_SIDE + .02, 4.8 + i * 7, 17, gsWarm)->Keep();
	}
	pcModel->Box(6, TOWER_SIDE, 0, 10, TOWER_SIDE + .02, 7.4, [](const SPoint& p, const SPoint& n)
	{
		if ((p.x < 6.4) || (p.x > 9.6) || (p.z > 7))
		{
			return Rgb(44, 54, 58);
		}
		return ((PyMod(p.z, 2.2) < .3) || (fabs(p.x - 8) < .15)) ? Times(gsPrisonSteel, .7) : gsPrisonSteel;
	});
	pcModel->Box(10.6, TOWER_SIDE, 4, 11.4, TOWER_SIDE + .03, 5.2, gsRed)->Keep();
	pcModel->Box(0, 0, 20, TOWER_SIDE, TOWER_SIDE, 22, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return ((PyMod(p.x, 4) < .2) || (PyMod(p.y, 4) < .2)) ? Times(gsPrisonSlab, .8) : gsPrisonSlab;
		}
		return (p.z < 20.4) ? Times(gsPrisonSlab, .6) : gsPrisonSlab;
	}, FK_Concrete);
}


//////////////////////////////////////////////////////////////////////////
//
// The windows go all the way round.  What's lit in it is a desk of lamps.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCabin(const SPoint& p, const SPoint& n)
{
	float64	u;

	if (n.z > .5)
	{
		return gsPrisonSlab;
	}
	u = (fabs(n.x) > .5) ? p.y : p.x;
	if (p.z < 4)
	{
		return (PyMod(u, 1.5) < .5) ? Times(gsPrisonSteel, .74) : gsPrisonSteel;
	}
	if ((PyMod(u - 2, 3) < .35) || (u > 13.65) || (p.z < 4.4) || (p.z > 9.6))
	{
		return Rgb(46, 58, 62);
	}
	if (p.z < 5.6)
	{
		return (PyMod(u * 1.7, 1.3) < .5) ? Rgb(196, 146, 84) : Rgb(64, 84, 86);
	}
	return (PyMod(u - p.z * .6, 4) < .9) ? Rgb(120, 168, 172) : Times(gsPrisonGlass, 1 + (p.z - 5.6) * .1);
}


//////////////////////////////////////////////////////////////////////////
//
// On top of the tower, with the searchlight to the corner that's outside the wall.
//
//////////////////////////////////////////////////////////////////////////
static void MakePrisonCabin(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("prison cabin", 2, 2);
	pcModel->Box(2, 2, 0, 14, 14, 4, PaintCabin, FK_RibbedConcrete);
	pcModel->Box(2, 2, 4, 14, 14, 10, PaintCabin, FK_GlassPane);
	pcModel->Box(1, 1, 10, 15, 15, 11.6, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return ((p.x < 1.6) || (p.y < 1.6) || (p.x > 14.4) || (p.y > 14.4)) ? Times(gsPrisonSteel, 1.25) : ((PyMod(p.x, 2) < .3) ? Times(gsPrisonCap, .86) : gsPrisonCap);
		}
		return gsPrisonSteel;
	}, FK_Concrete);
	AddPole(pcModel, 5.5, 5.5, 11.6, 13.4, .5);
	//A drum that points out and a little down, made of rounds one before the other, with its glass on the front one.
	for (i = 0; i < 7; i++)
	{
		pcModel->Dish(SPoint(6.6 - i * .34, 6.6 - i * .34, 14.5 - i * .1), 1.25 + ((i > 4) ? .15 : 0), SPoint(-.7, -.7, -.2), 95, (i == 5) ? Rgb(150, 164, 164) : ((i % 2 == 0) ? gsPrisonSteel : Times(gsPrisonSteel, .8)), FK_Searchlight);
	}
	pcModel->Ball(SPoint(6.75, 6.75, 14.5), 1.2, gsPrisonSteel, FK_Searchlight);
	pcModel->Ball(SPoint(4.2, 4.2, 13.8), 1.05, Rgb(255, 244, 206), FK_Searchlight)->Keep();
	pcModel->Box(4.6, 6.2, 12.6, 6.2, 6.6, 14.6, gsPrisonCap);
	pcModel->Box(6.2, 4.6, 12.6, 6.6, 6.2, 14.6, gsPrisonCap);
	AddPole(pcModel, 12.4, 12.4, 11.6, 16, .18, gsPale);
	AddLamp(pcModel, 12.4, 12.4, 16, .45);
	pcModel->Box(9, 9.6, 11.6, 11.4, 11.6, 13, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .5) < .2) ? Rgb(46, 56, 60) : Rgb(108, 122, 122); }, FK_ConcreteBarrier);
}


//////////////////////////////////////////////////////////////////////////
//
// The way through's the first cell of it.  The leaf's slid behind the other's wall, on a rail along the ground.
//
//////////////////////////////////////////////////////////////////////////
static void MakePrisonGate(CModels* pcModels)
{
	const CPaint	cHazard = StripedPaint(gsWorksHazard, gsDark, 1.6);
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("prison gate", 2, 1);
	pcModel->Box(8, 0, 0, 16, 1, 15, RibsPaint(15), FK_RibbedConcrete);
	pcModel->Box(8.2, 1, .4, 15.8, 1.9, 14, [](const SPoint& p, const SPoint& n)
	{
		if ((PyMod(p.z - .4, 4.4) < .5) || (p.x < 8.8) || (p.x > 15.2))
		{
			return Times(gsPrisonSteel, 1.2);
		}
		return (PyMod(p.x, 1.2) < .45) ? Times(gsPrisonSteel, .62) : Times(gsPrisonSteel, .9);
	}, FK_SteelDoor);
	pcModel->Box(0, 0, 0, 1, 2, 15, [=](const SPoint& p, const SPoint& n) { return (p.z < 4) ? cHazard.Get(p, n) : gsPrisonSteel; }, FK_SteelGirder);
	pcModel->Box(0, 0, 15, 16, 2, 18, [=](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Times(gsPrisonCap, 1.3);
		}
		return (p.z < 16) ? cHazard.Get(SPoint(p.x, p.y, p.z), n) : ((PyMod(p.x, 2) < .3) ? Rgb(150, 164, 164) : gsPrisonCap);
	}, FK_SteelGirder);
	pcModel->Box(0, 1.2, 0, 16, 1.6, .2, Rgb(148, 160, 158));
	for (i = 0; i < 2; i++)
	{
		//A lamp each side of it, and the box to speak into on the outside.
		pcModel->Box(3 + i * 2, (i == 0) ? -.02 : 1.98, 16.4, 4 + i * 2, (i == 0) ? 0 : 2.02, 17.3, gsRed)->Keep();
	}
	pcModel->Box(9, -.02, 5, 10.4, 0, 7.4, [](const SPoint& p, const SPoint& n) { return (p.z > 6.4) ? Rgb(118, 214, 206) : ((PyMod(p.z, .5) < .2) ? Rgb(44, 54, 58) : Rgb(140, 152, 150)); });
}


//What's between a bunk's trays is clear, for whoever's lying on them, and there's a stool every four cells along a table.
static const SModelBox	gasBunkCells[] =
{
	{BED_BACK, 0, 0, BED_BACK + 1, 4, 9, FK_Bunk}, {BED_END - 1, 0, 0, BED_END, 4, 9, FK_Bunk}, {BED_BACK + 1, 0, 1, BED_END - 1, 3, 3, FK_Bunk}, {BED_BACK + 1, 0, 6, BED_END - 1, 3, 8, FK_Bunk},
};
static const SModelBox	gasTableCells[] =
{
	{0, 2, 3, 16, 6, 4, FK_Desk}, {3, 3, 0, 5, 5, 3, FK_SteelGirder}, {11, 3, 0, 13, 5, 3, FK_SteelGirder}, {10, 3, 4, 11, 4, 5, FK_Desk},
	{1, 0, 0, 3, 3, 3, FK_Desk}, {5, 0, 0, 7, 3, 3, FK_Desk}, {9, 0, 0, 11, 3, 3, FK_Desk}, {13, 0, 0, 15, 3, 3, FK_Desk},
	{1, 5, 0, 3, 8, 3, FK_Desk}, {5, 5, 0, 7, 8, 3, FK_Desk}, {9, 5, 0, 11, 8, 3, FK_Desk}, {13, 5, 0, 15, 8, 3, FK_Desk},
};


//////////////////////////////////////////////////////////////////////////
//
// Two steel trays bolted to the wall on their long side.
//
//////////////////////////////////////////////////////////////////////////
static void MakePrisonBunk(CModels* pcModels)
{
	const float64	afZ[] = {1.6, 6.4};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("prison bunk", 2);
	pcModel->TakeCells(gasBunkCells, sizeof(gasBunkCells) / sizeof(SModelBox));
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(BED_BACK, 0, afZ[i], BED_END, 3, afZ[i] + .6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.4) < .25) ? Times(gsPrisonSteel, .7) : gsPrisonSteel; }, FK_Bunk);
		pcModel->Box(BED_BACK + .2, .2, afZ[i] + .6, BED_END - .2, 2.8, afZ[i] + 1.3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.2) < .3) ? Rgb(88, 104, 112) : Rgb(116, 132, 136); }, FK_Bunk);
		pcModel->Box(BED_BACK + .4, .4, afZ[i] + 1.3, BED_BACK + 2.1, 2.6, afZ[i] + 1.8, Rgb(168, 172, 160));
		pcModel->Box(BED_BACK + 3.8, .15, afZ[i] + .5, BED_END - .15, 2.9, afZ[i] + 1.5, (i == 0) ? Rgb(150, 88, 52) : Rgb(136, 80, 50));
	}
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(BED_BACK + i * 9.6, 0, 0, BED_BACK + i * 9.6 + .4, .4, 9, gsPrisonCap, FK_Bunk);
		pcModel->Box(BED_BACK + i * 9.6, 2.6, 0, BED_BACK + i * 9.6 + .4, 3, 8.6, gsBrushed, FK_Bunk);
	}
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(BED_END - 1.6, 2.9, 3 + i * 1.4, BED_END - .2, 3.1, 3.3 + i * 1.4, gsPale);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of one piece and bolted down: the stools are on arms from its foot.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCanteenTable(CModels* pcModels)
{
	const float64	afX[] = {2, 6, 10, 14};
	CModel*			pcModel;
	int32			i;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("canteen table", 2, 1);
	pcModel->TakeCells(gasTableCells, sizeof(gasTableCells) / sizeof(SModelBox));
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(3.2 + i * 8, 3.4, 0, 4.8 + i * 8, 4.6, 3.2, gsPrisonCap, FK_SteelGirder);
	}
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 2; j++)
		{
			y = 1 + j * 6;
			pcModel->Box(afX[i] - .2, (j == 0) ? 1 : 4, .5, afX[i] + .2, (j == 0) ? 4 : 7, .9, gsPrisonCap);
			pcModel->Cylinder(2, afX[i], y, .3, .5, 1.7, gsPrisonCap);
			pcModel->Cylinder(2, afX[i], y, .95, 1.7, 2.1, gsShopsChrome, FK_Desk);
		}
	}
	pcModel->Box(0, 2.6, 3.2, 16, 5.4, 3.8, [](const SPoint& p, const SPoint& n)
	{
		if (n.z < .5)
		{
			return Rgb(96, 110, 112);
		}
		return (PyMod(p.x, 8) < .2) ? Rgb(96, 110, 112) : ((PyMod(p.x + p.y * .7, 5) < .7) ? Rgb(176, 188, 186) : Rgb(146, 160, 158));
	}, FK_Desk);
	pcModel->Box(2.4, 4, 3.8, 4.4, 5.2, 3.95, Rgb(172, 120, 66));
	pcModel->Cylinder(2, 10.4, 3.4, .4, 3.8, 4.7, Rgb(196, 200, 188));
	pcModel->Box(12, 3, 3.8, 14, 4.2, 3.95, Rgb(172, 120, 66));
}


//////////////////////////////////////////////////////////////////////////
//
// One side of the glass: whoever's visited has another that's turned round, back to back with it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeVisitingBooth(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("visiting booth");
	pcModel->Box(1, 0, 4, 7, .4, 10, [](const SPoint& p, const SPoint& n)
	{
		if ((p.z < 4.4) || (p.z > 9.6))
		{
			return gsPrisonCap;
		}
		if ((fabs(p.x - 4) < .9) && (fabs(p.z - 5.4) < .5))
		{
			return (PyMod(p.x, .5) < .25) ? Rgb(40, 50, 54) : Rgb(120, 134, 134);
		}
		return (PyMod(p.x - p.z * .6, 3.4) < .7) ? Rgb(136, 184, 186) : Rgb(66, 110, 120);
	}, FK_GlassPane);
	pcModel->Box(1, 0, 0, 7, .6, 3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.5) < .3) ? Times(gsPrisonSteel, .7) : Times(gsPrisonSteel, .9); }, FK_Desk);
	pcModel->Box(1, 0, 3, 7, 2.8, 3.6, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(146, 160, 158) : Rgb(98, 112, 114); }, FK_Desk);
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(i * 7.2, 0, 0, i * 7.2 + .8, 3.8, 10, [](const SPoint& p, const SPoint& n)
		{
			return ((p.z > 9.6) || (p.y > 3.4)) ? Rgb(132, 146, 144) : ((PyMod(p.z, 1.6) < .2) ? Rgb(66, 82, 84) : Rgb(80, 100, 102));
		}, FK_Desk);
	}
	//The telephone's on the side to the west, where it's seen.
	pcModel->Box(.8, 1.4, 5.4, 1.3, 2.6, 7.8, Rgb(52, 60, 62), FK_Phone);
	pcModel->Box(1.3, 1.7, 5.6, 1.7, 2.3, 7.7, Rgb(196, 92, 56));
	pcModel->ThinWire(SPoint(1.5, 2, 5.6), SPoint(1.2, 2.4, 3.8), Rgb(150, 162, 160));
	pcModel->Box(1.3, 1.1, 8.3, 1.35, 1.5, 8.7, gsGreen)->Keep();
	pcModel->Cylinder(2, 4, 6, .35, 0, 1.8, gsPrisonCap, FK_Desk);
	pcModel->Cylinder(2, 4, 6, 1.1, 1.8, 2.2, gsShopsChrome, FK_Desk);
}


//////////////////////////////////////////////////////////////////////////
//
// Over the gate, with its words to the north, which is outside.
//
//////////////////////////////////////////////////////////////////////////
static void MakePrisonSign(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("prison sign");
	pcModel->Box(0, .2, .3, 8, 1, 4, [](const SPoint& p, const SPoint& n)
	{
		if ((p.x < .3) || (p.x > 7.7) || (p.z < .6) || (p.z > 3.7))
		{
			return gsPrisonSteel;
		}
		return (n.y > .5) ? ((PyMod(p.x, 2) < .3) ? Rgb(56, 68, 72) : Rgb(70, 84, 88)) : Rgb(30, 38, 42);
	}, FK_WorksPanel);
	pcModel->Picture(SPoint(7.2, .18, 1.1), SPoint(.8, .18, 1.1), SPoint(7.2, .18, 3.3), LettersTexture("bdfa", Rgb(255, 122, 78), 6.4, 2.2, .5))->Keep();
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(1.5 + i * 4.4, .2, 0, 2.1 + i * 4.4, .8, .3, gsPrisonCap);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddPrisonModels(CModels* pcModels)
{
	MakePrisonWall(pcModels);
	MakePrisonTower(pcModels);
	MakePrisonCabin(pcModels);
	MakePrisonGate(pcModels);
	MakePrisonBunk(pcModels);
	MakeCanteenTable(pcModels);
	MakeVisitingBooth(pcModels);
	MakePrisonSign(pcModels);
}

