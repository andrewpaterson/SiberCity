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
#include "NeonModels.h"
#include "Models.h"


const SPaint	gsOff = {74, 88, 92, false};


//////////////////////////////////////////////////////////////////////////
//
// Riveted, with a seam where one sheet ends.
//
//////////////////////////////////////////////////////////////////////////
static CPaint PlatePaint(const SPaint& sBase, float64 fEvery = 2.0)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	q;

		if (n.z > .5)
		{
			return Times(sBase, 1.35);
		}
		q = (fabs(n.y) > .5) ? p.x : p.y;
		if (PyMod(p.z, 8) < .2)
		{
			return Times(sBase, .5);
		}
		if ((PyMod(p.z, fEvery) < .3) && (PyMod(q, 1.4) < .3))
		{
			return Times(sBase, 1.6);
		}
		return sBase;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintEdge(const SPoint& p, const SPoint& n)
{
	if (n.z > .5)
	{
		return Rgb(126, 138, 132);
	}
	return ((p.z < .35) || (PyMod(p.x, 8) < .15)) ? Rgb(60, 74, 76) : Rgb(96, 110, 106);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint BandPaint(const SPaint& sBase)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		if (PyMod(p.z, 8) < .5)
		{
			return Times(sBase, 1.45);
		}
		return ((PyMod(p.z, 8) < .8) || ((4.0 < PyMod(p.z, 8)) && (PyMod(p.z, 8) < 4.15))) ? Times(sBase, .5) : sBase;
	});
}


//////////////////////////////////////////////////////////////////////////
//
// Neon that's gone out.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDeadSigns(CModels* pcModels)
{
	const char*	aszDesigns[] = {"bowl", "words", "arrow", "blade words", "blade bars"};
	CModel*		pcModel;
	CChars		szName;
	int32		i;

	for (i = 0; i < 5; i++)
	{
		szName.Init("dead ");
		szName.Append(aszDesigns[i]);
		pcModel = pcModels->Add(szName.Text(), 1, 1, 2);
		szName.Kill();
		AddNeonSign(pcModel, aszDesigns[i], gsOff, Rgb(58, 72, 76), false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallLedge(CModels* pcModels)
{
	const float64	afX[] = {1.8, 5.8};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("wall ledge", 1, 1, 2);
	pcModel->Box(0, 0, .2, 8, 1.5, 1.2, PaintEdge, FK_CopingStone);
	pcModel->Box(0, 0, 0, 8, .9, .3, Rgb(44, 56, 60));
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, -.0, x + .4, 1.2, .5, Rgb(70, 84, 84));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallCornice(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wall cornice", 1, 1, 2);
	pcModel->Box(0, 0, 1, 8, 2.2, 2, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(132, 144, 136);
		}
		return (PyMod(p.x, 2) > .2) ? Rgb(102, 116, 112) : Rgb(52, 66, 70);
	}, FK_CopingStone);
	pcModel->Box(0, 0, 0, 8, 1.2, 1.1, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 2) < 1.2) ? Rgb(84, 98, 96) : Rgb(40, 52, 56); }, FK_CopingStone);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallButtress(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wall buttress", 1, 1, 2);
	pcModel->Box(2.4, 0, 0, 5.6, 1.9, 16, PlatePaint(Rgb(82, 98, 96)), FK_ConcreteColumn);
	pcModel->Box(3.3, 1.8, 0, 4.7, 2.3, 16, PlatePaint(Rgb(104, 120, 114), 4), FK_SteelGirder);
	pcModel->Box(2, 0, 7.6, 6, 2.4, 8.4, Rgb(112, 126, 120), FK_SteelGirder);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeButtressFoot(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("buttress foot", 1, 1, 2);
	pcModel->Box(2.4, 0, 0, 5.6, 1.9, 16, PlatePaint(Rgb(82, 98, 96)), FK_ConcreteColumn);
	pcModel->Box(3.3, 1.8, 0, 4.7, 2.3, 16, PlatePaint(Rgb(104, 120, 114), 4), FK_SteelGirder);
	pcModel->Box(1.4, 0, 0, 6.6, 2.9, 2.6, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(124, 134, 128);
		}
		if ((PyMod(p.x + p.y + p.z, 1.6) < .7) && (p.z > 1.4))
		{
			return Rgb(214, 158, 64);
		}
		return (p.z > 1.4) ? Rgb(40, 48, 50) : Rgb(88, 100, 98);
	}, FK_Concrete);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWidePipe(CModels* pcModels)
{
	const int32	aiZ[] = {0, 8};
	const int32	aiZ2[] = {4, 12};
	CModel*		pcModel;
	int32		i;
	int32		z;

	pcModel = pcModels->Add("wide pipe", 1, 1, 2);
	pcModel->Cylinder(2, 4, 1.5, 1.35, 0, 16, BandPaint(Rgb(86, 108, 104)), FK_Conduit);
	for (i = 0; i < 2; i++)
	{
		z = aiZ[i];
		pcModel->Cylinder(2, 4, 1.5, 1.6, z, z + .7, Rgb(118, 136, 128), FK_Conduit);
	}
	for (i = 0; i < 2; i++)
	{
		z = aiZ2[i];
		pcModel->Box(2.2, 0, z, 5.8, .8, z + .6, Rgb(58, 72, 74));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWidePipeFoot(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wide pipe foot", 1, 1, 2);
	pcModel->Cylinder(2, 4, 1.5, 1.35, 0, 16, BandPaint(Rgb(86, 108, 104)), FK_Conduit);
	pcModel->Cylinder(2, 4, 1.5, 1.9, 0, 1, Rgb(104, 118, 112), FK_Conduit);
	pcModel->Cylinder(2, 4, 1.5, 1.6, 8, 8.7, Rgb(118, 136, 128), FK_Conduit);
	pcModel->Cylinder(1, 4, 5, 1.0, 2.6, 3.2, Rgb(206, 92, 62));
	pcModel->Cylinder(1, 4, 5, .5, 2.8, 3.25, Rgb(120, 48, 40));
	pcModel->Box(5.4, .4, 5.6, 6.6, 1.6, 7.6, Rgb(96, 110, 104), FK_JunctionBox);
	pcModel->Ball(SPoint(6, 1.7, 7), .25, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWarmPipe(CModels* pcModels)
{
	const int32	aiZ[] = {0, 8};
	const int32	aiZ2[] = {4, 12};
	CModel*		pcModel;
	int32		i;
	int32		z;

	pcModel = pcModels->Add("warm pipe", 1, 1, 2);
	pcModel->Cylinder(2, 4, 1.5, 1.35, 0, 16, BandPaint(Rgb(132, 92, 66)), FK_Conduit);
	for (i = 0; i < 2; i++)
	{
		z = aiZ[i];
		pcModel->Cylinder(2, 4, 1.5, 1.6, z, z + .7, Rgb(164, 122, 88), FK_Conduit);
	}
	for (i = 0; i < 2; i++)
	{
		z = aiZ2[i];
		pcModel->Box(2.2, 0, z, 5.8, .8, z + .6, Rgb(58, 72, 74));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePipeRun(CModels* pcModels)
{
	const struct {float64 z; float64 r; SPaint sColour;}	asRows[] = {{.95, .9, Rgb(88, 108, 104)}, {2.7, .6, Rgb(134, 94, 68)}, {4.1, .7, Rgb(72, 92, 92)}};
	CModel*	pcModel;
	int32	i;
	float64	z;
	float64	r;
	SPaint	sColour;

	pcModel = pcModels->Add("pipe run", 1, 1, 2);
	for (i = 0; i < 3; i++)
	{
		z = asRows[i].z;
		r = asRows[i].r;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(0, 1, z, r, 0, 8, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 4) < .5) ? Times(sColour, 1.4) : sColour; }, FK_Conduit);
	}
	pcModel->Box(3.6, 0, 0, 4.3, 2, 5, Rgb(56, 70, 72), FK_SteelGirder);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShopRecess(CModels* pcModels)
{
	const float64	afX[] = {0, 7.3};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("shop recess", 1, 1, 2);
	pcModel->Box(0, 0, 9.4, 8, 3.6, 10.4, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(72, 88, 88) : Rgb(112, 126, 120); }, FK_CorrugatedSteel);
	pcModel->Box(.6, .4, 9.1, 7.4, 3.2, 9.45, Rgb(255, 226, 160), FK_FluorescentTube)->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + .7, 3.6, 9.5, PlatePaint(Rgb(78, 94, 92), 3), FK_ConcreteColumn);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Under the outer edge of a fire escape's lowest platform, which is over its top, and in the same steel.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDropLadder(CModels* pcModels)
{
	const float64	afX[] = {2.3, 5.3};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("drop ladder", 1, 1, 2);
	pcModel->Room(2, 4, 0, 6, 5, 6, FK_LadderRung);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 4.3, 0, x + .4, 4.7, 6, Rgb(112, 138, 132), FK_LadderRung);
	}
	for (i = 0; i < 6; i++)
	{
		pcModel->Box(2.7, 4.35, i + .35, 5.3, 4.65, i + .7, Rgb(88, 110, 106), FK_LadderRung);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAllWalls(CModels* pcModels)
{
	MakeDeadSigns(pcModels);
	MakeWallLedge(pcModels);
	MakeWallCornice(pcModels);
	MakeWallButtress(pcModels);
	MakeButtressFoot(pcModels);
	MakeWidePipe(pcModels);
	MakeWidePipeFoot(pcModels);
	MakeWarmPipe(pcModels);
	MakePipeRun(pcModels);
	MakeShopRecess(pcModels);
	MakeDropLadder(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// On the outsides of buildings.
//
//////////////////////////////////////////////////////////////////////////
void AddWallModels(CModels* pcModels)
{
	MakeAllWalls(pcModels);
}

