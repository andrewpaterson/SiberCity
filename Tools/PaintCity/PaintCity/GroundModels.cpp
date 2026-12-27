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
#include "Models.h"


const SPaint	gsGrass = {62, 92, 68, false};
const SPaint	gsDry = {104, 102, 66, false};
const SPaint	gsEarth = {74, 68, 58, false};
const SPaint	gsStone = {104, 116, 112, false};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCoping(const SPoint& p, const SPoint& n)
{
	if (p.z > 2.9)
	{
		return Times(Rgb(126, 136, 130), (n.z > .5) ? 1 : .8);
	}
	if ((PyMod(p.z, 1.5) < .14) || (PyMod(p.x + ((PyMod(p.z, 3) < 1.5) ? 2 : 0), 4) < .16))
	{
		return Rgb(58, 70, 72);
	}
	return Rgb(92, 104, 102);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawNet(float64 u, float64 v)
{
	return ((PyMod(u + v, 1.1) < .2) || (PyMod(u - v, 1.1) < .2)) ? Rgb(112, 130, 124) : Open();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawTorn(float64 u, float64 v)
{
	return ((u < 2.2 + sin(v * 2) * .5) || (u > 6.2 + cos(v * 3) * .4)) ? DrawNet(u, v) : Open();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintMud(const SPoint& p, const SPoint& n)
{
	return (Dice(p.x, p.y, 8) < .88) ? Times(Rgb(66, 58, 48), .72 + .6 * Dice(p.x * 1.8, p.y * 1.8, 1)) : Rgb(76, 92, 94);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSlab(CSolids* pcParts, float64 x, float64 y, float64 w, int32 d, float64 z, float64 t)
{
	pcParts->Picture(SPoint(x, y, z), SPoint(x + w, y, z + t), SPoint(x, y + d, z), [](float64 u, float64 v) { return ((u < .14) || (v < .14)) ? Rgb(150, 160, 152) : Rgb(112, 124, 120); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLowWall(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("low wall");
	pcModel->Box(0, .2, 0, 8, 1.4, 2.9, PaintCoping, FK_Concrete);
	pcModel->Box(0, 0, 2.9, 8, 1.6, 3.5, PaintCoping, FK_CopingStone);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBrokenWall(CModels* pcModels)
{
	const float64	afHigh[] = {3, 3, 2.4, 1.6, .7, .5, 1.8, 2.8};
	const struct {float64 x; float64 y; float64 w; float64 fLight;}	asBricks[] = {{3.6, 2, .9, .9}, {5, 2.8, .7, 1.1}, {4.4, 4, .5, .8}, {6, 1.8, .6, 1}};
	CModel*			pcModel;
	float64			x;
	float64			y;
	float64			w;
	int32			i;

	pcModel = pcModels->Add("broken wall");
	for (i = 0; i < 8; i++)
	{
		pcModel->Box(i, .2, 0, i + 1, 1.4, afHigh[i], PaintCoping, FK_Concrete);
	}
	for (i = 0; i < 4; i++)
	{
		x = asBricks[i].x;
		y = asBricks[i].y;
		w = asBricks[i].w;
		pcModel->Box(x, y, 0, x + w, y + w, w, Times(Rgb(92, 104, 102), asBricks[i].fLight));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHedge(CModels* pcModels, const char* szName, const char* szSeed, int32 iClumps, const SPaint& sColour, float64 fHole, bool bWell)
{
	CPythonRandom	cRandom;
	CModel*			pcModel;
	SPoint			q;
	float64			fRadius;
	int32			x;
	int32			i;

	pcModel = pcModels->Add(szName);
	if (bWell)
	{
		pcModel->Box(0, .8, 0, 8, 1.3, 1.6, Rgb(52, 48, 44), FK_TreeTrunk);
	}
	else
	{
		pcModel->Box(0, .9, 0, 8, 1.2, .8, Rgb(62, 58, 52), FK_TreeTrunk);
	}
	cRandom.Init(szSeed);
	for (i = 0; i < iClumps; i++)
	{
		q.x = (i > 8) ? cRandom.Uniform(.5, 7.5) : i * .92 + .3;
		q.y = 1.2 + cRandom.Uniform(-.25, .35);
		q.z = cRandom.Uniform(.8, 3.7);
		fRadius = cRandom.Uniform(.75, 1.05);
		AddClump(pcModel, q, fRadius, Times(sColour, cRandom.Uniform(.85, 1.12)), fHole, i, SPoint(4, 1.1, .8));
	}
	for (x = 1; x < 8; x++)
	{
		q.x = x + cRandom.Uniform(-.8, .8);
		q.y = 1.2;
		q.z = cRandom.Uniform(2.4, 4.2);
		pcModel->ThinWire(SPoint(x, 1, 0), q, Rgb(74, 66, 58));
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHedges(CModels* pcModels)
{
	MakeHedge(pcModels, "hedge well", "well", 46, Rgb(56, 98, 70), .05, true);
	MakeHedge(pcModels, "hedge thin", "thin", 30, Rgb(88, 102, 64), .22, false);
	MakeHedge(pcModels, "hedge dying", "dying", 17, Rgb(118, 92, 56), .36, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeParkRailing(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;
	float64	x;

	pcModel = pcModels->Add("park railing");
	for (i = 0; i < 10; i++)
	{
		x = i * .8;
		pcModel->Wire(SPoint(x + .25, .6, .2), SPoint(x + .25, .6, 4.6), Rgb(74, 94, 92), FK_Railing);
	}
	pcModel->Wire(SPoint(0, .6, 1), SPoint(8, .6, 1), Rgb(96, 118, 112), FK_Railing, 2);
	pcModel->Wire(SPoint(0, .6, 4.1), SPoint(8, .6, 4.1), Rgb(120, 140, 132), FK_Railing, 2);
	AddPole(pcModel, .4, .6, 0, 5.2, .32, Rgb(84, 104, 100), FK_Railing);
	pcModel->Ball(SPoint(.4, .6, 5.5), .45, Rgb(120, 140, 132));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGuardRail(CModels* pcModels)
{
	const float64	afX[] = {.8, 4.8};
	const int32		aiX[] = {1, 5};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			x2;

	pcModel = pcModels->Add("guard rail");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .8, 0, x + .5, 1.3, 3, Rgb(86, 102, 100), FK_Pole);
	}
	pcModel->Box(0, 1.3, 1.9, 8, 1.7, 3.3, [](const SPoint& p, const SPoint& n)
	{
		if ((.35 < PyMod(p.z - 1.9, .7)) && (PyMod(p.z - 1.9, .7) < .6))
		{
			return Rgb(150, 162, 154);
		}
		return (PyMod(p.x, 8) > .2) ? Rgb(112, 128, 122) : Rgb(60, 74, 76);
	}, FK_ConcreteBarrier);
	for (i = 0; i < 2; i++)
	{
		x2 = aiX[i];
		pcModel->Box(x2, 1.7, 2.5, x2 + .5, 1.78, 2.8, Rgb(238, 160, 70))->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRazorFence(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("razor fence");
	AddPole(pcModel, .4, .7, 0, 7.6, .28, Rgb(92, 110, 106));
	pcModel->Picture(SPoint(0, .7, .2), SPoint(8, .7, .2), SPoint(0, .7, 6.4), DrawNet, FK_ChainLinkFence);
	pcModel->Wire(SPoint(0, .7, 6.4), SPoint(8, .7, 6.4), Rgb(132, 148, 140), FK_ChainLinkFence, 2);
	for (i = 0; i < 16; i++)
	{
		if (i % 2 == 0)
		{
			pcModel->ThinWire(SPoint(i * .5 + .5 * cos(i * 1.3), .7 + .5 * sin(i * 1.3), 7.1 + .5 * sin(i * 1.3)), SPoint((i + 1) * .5 + .5 * cos(i * 1.3 + 1.3), .7 + .5 * sin(i * 1.3 + 1.3), 7.1 + .5 * sin(i * 1.3 + 1.3)), Rgb(168, 182, 174), FK_BarbedWire);
		}
		else
		{
			pcModel->Wire(SPoint(i * .5 + .5 * cos(i * 1.3), .7 + .5 * sin(i * 1.3), 7.1 + .5 * sin(i * 1.3)), SPoint((i + 1) * .5 + .5 * cos(i * 1.3 + 1.3), .7 + .5 * sin(i * 1.3 + 1.3), 7.1 + .5 * sin(i * 1.3 + 1.3)), Rgb(168, 182, 174), FK_BarbedWire);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTornFence(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("torn fence");
	AddPole(pcModel, .4, .7, 0, 6.6, .28, Rgb(92, 104, 100));
	pcModel->Picture(SPoint(0, .7, .2), SPoint(8, .7, .2), SPoint(0, .7, 6), DrawTorn, FK_ChainLinkFence);
	pcModel->Wire(SPoint(0, .7, 6), SPoint(3.4, .7, 5.7), Rgb(120, 134, 126), FK_ChainLinkFence, 2);
	pcModel->ThinWire(SPoint(3.4, .7, 5.7), SPoint(5.4, 1.4, 3.8), Rgb(112, 126, 118));
	pcModel->Picture(SPoint(2.6, .8, .1), SPoint(6, .8, .1), SPoint(3, 4, .5), DrawNet);
	AddPole(pcModel, 7, .7, 0, 5, .2, Rgb(104, 92, 80));
}


//////////////////////////////////////////////////////////////////////////
//
// Each along its north side.
//
//////////////////////////////////////////////////////////////////////////
static void MakeEdges(CModels* pcModels)
{
	MakeLowWall(pcModels);
	MakeBrokenWall(pcModels);
	MakeHedges(pcModels);
	MakeParkRailing(pcModels);
	MakeGuardRail(pcModels);
	MakeRazorFence(pcModels);
	MakeTornFence(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// The darker the less there's of the sky in it.
//
//////////////////////////////////////////////////////////////////////////
static CPaint WetPaint(float64 k)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		return (Dice(p.x * 1.1 + p.y * 1.1, p.x * .45 - p.y * .45, 3) < .9) ? Rgb(26 + (int32)(20 * k), 42 + (int32)(26 * k), 52 + (int32)(30 * k)) : Rgb(74, 104, 112);
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPool(CSolids* pcParts, float64 x, float64 y, float64 fRadius, float64 k = .4)
{
	pcParts->Cylinder(2, x, y, fRadius, 0, .36, WetPaint(k), FK_Water);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePuddles(CModels* pcModels)
{
	const SPaint	asOil[] = {Rgb(78, 56, 104), Rgb(52, 104, 122), Rgb(124, 74, 112)};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("puddle");
	AddPool(pcModel, 3.4, 3.6, 1.9);
	AddPool(pcModel, 5.2, 4.4, 1.4);
	AddPool(pcModel, 4.4, 5, 1.2);

	pcModel = pcModels->Add("long puddle");
	AddPool(pcModel, 1.6, 3.6, 1.2);
	AddPool(pcModel, 3.3, 4, 1.5);
	AddPool(pcModel, 5.2, 4, 1.2);
	AddPool(pcModel, 6.6, 4.4, .9);

	pcModel = pcModels->Add("oily puddle");
	AddPool(pcModel, 3.8, 4, 2, .15);
	AddPool(pcModel, 5.4, 3.4, 1.2, .15);
	for (i = 0; i < 3; i++)
	{
		pcModel->Cylinder(2, 3.8 + i * .5, 3.9 - i * .1, 1.1 - i * .26, .36, .38, asOil[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMud(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 w;}	asRows[] = {{3.6, 3.8, 2.6}, {5.6, 4.6, 1.9}, {3, 5.6, 1.6}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	w;

	pcModel = pcModels->Add("mud");
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		w = asRows[i].w;
		pcModel->Cylinder(2, x, y, w, 0, .36, PaintMud, FK_Earth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBrokenGlass(CModels* pcModels)
{
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	float64			x;
	float64			y;
	float64			w;

	cRandom.Init(12);
	pcModel = pcModels->Add("broken glass");
	pcModel->Room(2, 3, 0, 6, 5, .36, FK_Rubbish);
	for (i = 0; i < 34; i++)
	{
		x = cRandom.Uniform(1, 7);
		y = cRandom.Uniform(1.6, 6.6);
		w = cRandom.Uniform(.15, .5);
		pcModel->Box(x, y, .05, x + w, y + w * .6, .12, Choice(&cRandom, SPaints(Rgb(170, 206, 204), Rgb(120, 164, 166), Rgb(206, 232, 226))));
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBrokenPaving(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 a; float64 b;}	asRows[] =
	{
		{.7, 1, .1, .4},
		{3, .9, 0, -.0},
		{5.2, 1, .3, -.3},
		{.8, 3.2, 0, 0},
		{5.1, 3.4, .1, .6},
		{.7, 5.2, .2, -.2},
		{3, 5.1, .1, .3},
	};
	const struct {float64 x; float64 y;}	asRows2[] = {{3.1, 3.3}, {3.6, 4.2}, {4.6, 3.8}, {4.8, 4.8}, {2.8, 5}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	a;
	float64	b;

	pcModel = pcModels->Add("broken paving");
	pcModel->Box(.6, .8, 0, 7.4, 7.2, .36, PaintMud, FK_PavingSlab);
	for (i = 0; i < 7; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		a = asRows[i].a;
		b = asRows[i].b;
		AddSlab(pcModel, x, y, 2.1, 2, .4 + a, b);
	}
	for (i = 0; i < 5; i++)
	{
		x = asRows2[i].x;
		y = asRows2[i].y;
		pcModel->ThinWire(SPoint(x, y, .4), SPoint(x + .2, y, 1.4), Rgb(78, 112, 78));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDitch(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(150, 74, 58), Rgb(92, 120, 126), Rgb(60, 70, 74)};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;

	pcModel = pcModels->Add("ditch");
	pcModel->Box(0, 2.4, 0, 8, 5.8, .36, [](const SPoint& p, const SPoint& n)
	{
		if ((3 < p.y + sin(p.x) * .3) && (p.y + sin(p.x) * .3 < 5.2))
		{
			return Rgb(22, 28, 30);
		}
		return Times(gsEarth, .8 + .4 * Dice(p.x * 2, p.y * 2, 2));
	}, FK_Earth);
	for (i = 0; i < 9; i++)
	{
		pcModel->Box(i * .9, 5.6 + sin(i) * .3, 0, i * .9 + 1, 6.6, .7 + .4 * (i % 2), Times(gsEarth, 1.1), FK_Earth);
	}
	for (i = 0; i < 3; i++)
	{
		sColour = asColours[i];
		pcModel->ThinWire(SPoint(0, 3.4 + i * .5, .5), SPoint(8, 3.6 + i * .5, .5), sColour, FK_Air, 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDeadRails(CModels* pcModels)
{
	const float64 afY[] = {1.6, 6};
	const float64 afX[] = {.6, 2.8, 5, 7};
	const struct {float64 x; float64 y;}	asRows[] = {{1.8, 3}, {2.2, 5}, {4.2, 3.6}, {4.4, 4.6}, {6.4, 2.6}, {6.2, 5.2}};
	CModel*	pcModel;
	int32	i;
	float64	y;
	float64	x;

	pcModel = pcModels->Add("dead rails");
	pcModel->Room(0, 1, 0, 8, 7, .6, FK_SteelGirder);
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		pcModel->Box(0, y, 0, 8, y + .4, .5, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(138, 124, 108) : Rgb(78, 66, 58); });
	}
	for (i = 0; i < 4; i++)
	{
		x = afX[i];
		pcModel->Box(x, 1, 0, x + .7, 7, .3, Rgb(62, 60, 56));
	}
	for (i = 0; i < 6; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		pcModel->ThinWire(SPoint(x, y, .1), SPoint(x + .2, y, 1.3), Rgb(84, 104, 72));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLitGrating(CModels* pcModels)
{
	const float64	afY[] = {1.8, 5.9};
	CModel*			pcModel;
	int32			i;
	float64			y;

	pcModel = pcModels->Add("lit grating");
	pcModel->Box(1, 2, 0, 7, 6, .36, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.x, .8) < .36) || (fabs(p.y - 4) < .16)) ? Rgb(34, 44, 46) : Rgb(244, 176, 96); }, FK_FluorescentTube)->Keep();
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		pcModel->Box(1, y, 0, 7, y + .3, .45, Rgb(112, 126, 120));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCyanGrating(CModels* pcModels)
{
	const float64	afY[] = {1.8, 5.9};
	CModel*			pcModel;
	int32			i;
	float64			y;

	pcModel = pcModels->Add("cyan grating");
	pcModel->Box(1, 2, 0, 7, 6, .36, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.x, .8) < .36) || (fabs(p.y - 4) < .16)) ? Rgb(30, 42, 46) : Rgb(104, 214, 218); }, FK_FluorescentTube)->Keep();
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		pcModel->Box(1, y, 0, 7, y + .3, .45, Rgb(112, 126, 120));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLying(CModels* pcModels)
{
	MakePuddles(pcModels);
	MakeMud(pcModels);
	MakeBrokenGlass(pcModels);
	MakeBrokenPaving(pcModels);
	MakeDitch(pcModels);
	MakeDeadRails(pcModels);
	MakeLitGrating(pcModels);
	MakeCyanGrating(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground: kerbs, hedges and what lies about.
//
//////////////////////////////////////////////////////////////////////////
void AddGroundModels(CModels* pcModels)
{
	MakeEdges(pcModels);
	MakeLying(pcModels);
}

