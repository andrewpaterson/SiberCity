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
#include "SiberCityLib/TableRows.h"
#include "PythonMath.h"
#include "ModelPaints.h"
#include "ModelParts.h"
#include "NeonModels.h"
#include "Models.h"


#define FOOT_HIGH	14		//From the pavement to the storey over the ground's, where the rest of a buttress or a pipe starts.
#define RUN_PIPES	3
#define ESCAPE_STEPS	6		//In a flight of a fire escape,
#define ESCAPE_TREADS	12		//Two are seen for each of those.
#define ESCAPE_STOREY	16		//and how far up it goes.
#define ESCAPE_CELLS	16		//Boxes of them in a storey of one, at the most.


const SPaint	gsOff = {74, 88, 92, false};


struct SRunPipe
{
	float64	z;
	float64	r;
	SPaint	sColour;
};


//Of a run of them along a wall, from the lowest up.
static const SRunPipe	gasRunPipes[RUN_PIPES] =
{
	{.95,	.9,		Rgb(88, 108, 104)},
	{2.7,	.6,		Rgb(134, 94, 68)},
	{4.1,	.7,		Rgb(72, 92, 92)},
};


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
//
//////////////////////////////////////////////////////////////////////////
static float64 GetAlongFace(const SPoint& p, const SPoint& n) { return (fabs(n.x) > .5) ? p.y : p.x; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCornice(const SPoint& p, const SPoint& n)
{
	if (n.z > .5)
	{
		return Rgb(132, 144, 136);
	}
	return (PyMod(GetAlongFace(p, n), 2) > .2) ? Rgb(102, 116, 112) : Rgb(52, 66, 70);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintUnderCornice(const SPoint& p, const SPoint& n) { return (PyMod(GetAlongFace(p, n), 2) < 1.2) ? Rgb(84, 98, 96) : Rgb(40, 52, 56); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallCornice(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wall cornice", 1, 1, 2);
	pcModel->Box(0, 0, 1, 8, 2.2, 2, PaintCornice, FK_CopingStone);
	pcModel->Box(0, 0, 0, 8, 1.2, 1.1, PaintUnderCornice, FK_CopingStone);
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
	pcModel->Box(2.4, 0, 0, 5.6, 1.9, FOOT_HIGH, PlatePaint(Rgb(82, 98, 96)), FK_ConcreteColumn);
	pcModel->Box(3.3, 1.8, 0, 4.7, 2.3, FOOT_HIGH, PlatePaint(Rgb(104, 120, 114), 4), FK_SteelGirder);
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
static void MakeWidePipe(CModels* pcModels, const char* szName, const SPaint& sPipe, const SPaint& sJoint)
{
	const int32	aiZ[] = {0, 8};
	const int32	aiZ2[] = {4, 12};
	CModel*		pcModel;
	int32		i;
	int32		z;

	pcModel = pcModels->Add(szName, 1, 1, 2);
	pcModel->Cylinder(2, 4, 1.5, 1.35, 0, 16, BandPaint(sPipe), FK_Conduit);
	for (i = 0; i < 2; i++)
	{
		z = aiZ[i];
		pcModel->Cylinder(2, 4, 1.5, 1.6, z, z + .7, sJoint, FK_Conduit);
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
	pcModel->Cylinder(2, 4, 1.5, 1.35, 0, FOOT_HIGH, BandPaint(Rgb(86, 108, 104)), FK_Conduit);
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
static void MakePipeRun(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;
	float64	z;
	float64	r;
	SPaint	sColour;

	pcModel = pcModels->Add("pipe run", 1, 1, 2);
	for (i = 0; i < RUN_PIPES; i++)
	{
		z = gasRunPipes[i].z;
		r = gasRunPipes[i].r;
		sColour = gasRunPipes[i].sColour;
		pcModel->Cylinder(0, 1, z, r, 0, 8, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 4) < .5) ? Times(sColour, 1.4) : sColour; }, FK_Conduit);
	}
	pcModel->Box(3.6, 0, 0, 4.3, 2, 5, Rgb(56, 70, 72), FK_SteelGirder);
}


//////////////////////////////////////////////////////////////////////////
//
// What goes along a wall where two walls meet. Inside the corner of them it's along both, to the north and the west. Outside, it's only what's
// in the game cell that touches the corner of the building.
//
//////////////////////////////////////////////////////////////////////////
static void MakeEdgeCorners(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wall ledge inside", 1, 1, 1);
	pcModel->Box(0, 0, .2, 8, 1.5, 1.2, PaintEdge, FK_CopingStone);
	pcModel->Box(0, 1.5, .2, 1.5, 8, 1.2, PaintEdge, FK_CopingStone);
	pcModel->Box(0, 0, 0, 8, .9, .3, Rgb(44, 56, 60));
	pcModel->Box(0, 0, 0, .9, 8, .3, Rgb(44, 56, 60));
	pcModel = pcModels->Add("wall ledge outside", 1, 1, 1);
	pcModel->Box(0, 0, .2, 1.5, 1.5, 1.2, PaintEdge, FK_CopingStone);
	pcModel->Box(0, 0, 0, .9, .9, .3, Rgb(44, 56, 60));

	pcModel = pcModels->Add("wall cornice inside", 1, 1, 1);
	pcModel->Box(0, 0, 1, 8, 2.2, 2, PaintCornice, FK_CopingStone);
	pcModel->Box(0, 2.2, 1, 2.2, 8, 2, PaintCornice, FK_CopingStone);
	pcModel->Box(0, 0, 0, 8, 1.2, 1.1, PaintUnderCornice, FK_CopingStone);
	pcModel->Box(0, 1.2, 0, 1.2, 8, 1.1, PaintUnderCornice, FK_CopingStone);
	pcModel = pcModels->Add("wall cornice outside", 1, 1, 1);
	pcModel->Box(0, 0, 1, 2.2, 2.2, 2, PaintCornice, FK_CopingStone);
	pcModel->Box(0, 0, 0, 1.2, 1.2, 1.1, PaintUnderCornice, FK_CopingStone);
}


//////////////////////////////////////////////////////////////////////////
//
// The three pipes of a run round a corner, and where they go into the wall: a steel box that's as good at either end.
//
//////////////////////////////////////////////////////////////////////////
static void MakePipeRunCorners(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;
	float64	z;
	float64	r;
	SPaint	sColour;

	pcModel = pcModels->Add("pipe run outside", 1, 1, 1);
	for (i = 0; i < RUN_PIPES; i++)
	{
		z = gasRunPipes[i].z;
		r = gasRunPipes[i].r;
		sColour = gasRunPipes[i].sColour;
		pcModel->Cylinder(0, 1, z, r, 0, 1, sColour, FK_Conduit);
		pcModel->Cylinder(1, 1, z, r, 0, 1, sColour, FK_Conduit);
		pcModel->Ball(SPoint(1, 1, z), r, Times(sColour, 1.15), FK_Conduit);
	}
	pcModel = pcModels->Add("pipe run end", 1, 1, 2);
	for (i = 0; i < RUN_PIPES; i++)
	{
		sColour = gasRunPipes[i].sColour;
		pcModel->Cylinder(0, 1, gasRunPipes[i].z, gasRunPipes[i].r, 0, 8, [=](const SPoint& p, const SPoint& n) { return ((p.x < .5) || (p.x > 7.5)) ? Times(sColour, 1.4) : sColour; }, FK_Conduit);
	}
	pcModel->Box(1.4, 0, 0, 6.6, 2.4, 5.2, PlatePaint(Rgb(78, 94, 94), 3), FK_SteelGirder);
}


//////////////////////////////////////////////////////////////////////////
//
// Its bands are where they are on a straight piece of it.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintDuct(const SPoint& p, const SPoint& n)
{
	float64	fAlong;

	fAlong = (fabs(n.y) > .5) ? p.x : ((fabs(n.x) > .5) ? p.y : -1);
	if ((fAlong >= 0) && (PyMod(fAlong, 2) < .3))
	{
		return Rgb(34, 47, 44);
	}
	return (n.z > .5) ? Rgb(78, 96, 86) : Rgb(66, 88, 78);
}


//////////////////////////////////////////////////////////////////////////
//
// The same of a duct, whose straight pieces' cells are in Props.cpp. It goes into the wall by a larger box with a hatch.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDuctCorners(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wall duct outside", 1, 1, 1);
	pcModel->Box(0, 0, 0, 3, 3, 3, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(78, 96, 86) : Rgb(66, 88, 78); }, FK_CoolingPipe);
	pcModel = pcModels->Add("wall duct end", 1, 1, 2);
	pcModel->Box(0, 0, 0, 8, 3, 3, PaintDuct, FK_CoolingPipe);
	pcModel->Box(1.2, 0, -.0, 6.8, 3.6, 4, PlatePaint(Rgb(70, 92, 82), 3), FK_CoolingPipe);
	pcModel->Box(2.4, 3.6, .8, 5.6, 3.7, 3.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .8) < .3) ? Rgb(28, 38, 36) : Rgb(88, 108, 98); })->Keep();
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
// How far up a fire escape's flight so many of its steps go: the platform at its head is one step more.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetEscapeStep(int32 iSteps) { return (iSteps * ESCAPE_STOREY + ESCAPE_STEPS / 2) / (ESCAPE_STEPS + 1); }


//////////////////////////////////////////////////////////////////////////
//
// Up along the wall in the hole in the platforms, its foot so high.  Its cells are added to asCells: returns how many there are then.
//
//////////////////////////////////////////////////////////////////////////
static int32 AddEscapeFlight(CModel* pcModel, SModelBox* asCells, int32 iCells, int32 iFoot)
{
	const float64	afY[] = {2.2, 3.8};
	int32			i;
	int32			iTop;
	float64			z;

	for (i = 0; i < ESCAPE_STEPS; i++)
	{
		iTop = iFoot + GetEscapeStep(i + 1);
		asCells[iCells] = {i + 1, 2, Greater(iFoot + GetEscapeStep(i), 0), i + 2, 4, iTop, FK_FireEscapeStep};
		iCells++;
	}
	for (i = 0; i < ESCAPE_TREADS; i++)
	{
		z = iFoot + 14.0 * (i + 1) / ESCAPE_TREADS;
		pcModel->Box(1 + i * .5, 2.2, z - .4, 1.7 + i * .5, 3.8, z, PaintGrate, FK_FireEscapeStep);
	}
	for (i = 0; i < 2; i++)
	{
		pcModel->Wire(SPoint(.9, afY[i], Greater(iFoot, 0) + .3), SPoint(7.2, afY[i], iFoot + 14.6), Rgb(88, 110, 106), FK_FireEscapeStep, 2);
		pcModel->Wire(SPoint(1.2, afY[i], iFoot + 5.4), SPoint(5, afY[i], iFoot + 14), Rgb(126, 152, 144), FK_Railing);
		AddPole(pcModel, 1.3, afY[i], Greater(iFoot, 0), iFoot + 5.5, .15, Rgb(112, 138, 132), FK_Railing);
		AddPole(pcModel, 4.2, afY[i], iFoot + 7, iFoot + 12.2, .15, Rgb(112, 138, 132), FK_Railing);
	}
	return iCells;
}


//////////////////////////////////////////////////////////////////////////
//
// A storey of one: along the wall past the doors, and outside that a hole for the flight from below, with the flight on up in it unless it's the
// highest.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFireEscape(CModels* pcModels, bool bTop)
{
	static const SModelBox	asPlatform[] =
	{
		{0,	0,	0,	8,	2,	1,	FK_CatwalkGrating},
		{0,	2,	0,	1,	5,	1,	FK_CatwalkGrating},
		{7,	2,	0,	8,	5,	1,	FK_CatwalkGrating},
		{1,	4,	0,	7,	5,	1,	FK_CatwalkGrating},
		{0,	4,	1,	1,	5,	5,	FK_Railing},
		{7,	4,	1,	8,	5,	5,	FK_Railing},
		{0,	4,	4,	8,	5,	5,	FK_Railing},
	};
	static const SModelBox	asGuard[] =
	{
		{1,	2,	0,	2,	3,	5,	FK_Railing},
		{6,	2,	0,	7,	3,	5,	FK_Railing},
		{1,	2,	4,	7,	3,	5,	FK_Railing},
	};
	static SModelBox		aasCells[2][ESCAPE_CELLS];
	const float64			afX[] = {.3, 7.7};
	CModel*					pcModel;
	int32					iCells;
	int32					i;

	pcModel = pcModels->Add(bTop ? "fire escape top" : "fire escape", 1, 1, 2);
	for (iCells = 0; iCells < (int32)NUM_ROWS(asPlatform); iCells++)
	{
		aasCells[bTop][iCells] = asPlatform[iCells];
		if (asPlatform[iCells].uiKind == FK_CatwalkGrating)
		{
			pcModel->Box(asPlatform[iCells].x0, asPlatform[iCells].y0, .4, asPlatform[iCells].x1, asPlatform[iCells].y1, 1, PaintGrate, FK_CatwalkGrating);
		}
	}
	if (bTop)
	{
		for (i = 0; i < (int32)NUM_ROWS(asGuard); i++)
		{
			aasCells[bTop][iCells] = asGuard[i];
			iCells++;
		}
		pcModel->Wire(SPoint(1.3, 2.3, 4.9), SPoint(6.7, 2.3, 4.9), Rgb(126, 152, 144), FK_Railing);
		AddPole(pcModel, 1.3, 2.3, 1, 4.9, .18, Rgb(112, 138, 132), FK_Railing);
		AddPole(pcModel, 6.7, 2.3, 1, 4.9, .18, Rgb(112, 138, 132), FK_Railing);
	}
	else
	{
		iCells = AddEscapeFlight(pcModel, aasCells[bTop], iCells, 1);
	}
	for (i = 0; i < 2; i++)
	{
		pcModel->Wire(SPoint(afX[i], .2, 4.9), SPoint(afX[i], 4.7, 4.9), Rgb(126, 152, 144), FK_Railing);
		pcModel->Wire(SPoint(afX[i], .2, 3), SPoint(afX[i], 4.7, 3), Rgb(88, 110, 106), FK_Railing);
		pcModel->Wire(SPoint(.3, 4.7, 3 + i * 1.9), SPoint(7.7, 4.7, 3 + i * 1.9), (i == 0) ? Rgb(88, 110, 106) : Rgb(126, 152, 144), FK_Railing);
		AddPole(pcModel, afX[i], 4.7, 1, 5, .2, Rgb(112, 138, 132), FK_Railing);
	}
	pcModel->TakeCells(aasCells[bTop], iCells);
}


//////////////////////////////////////////////////////////////////////////
//
// From the ground, which is as high as the floor inside, to the lowest platform, with a post under the corner of that.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFireEscapeFoot(CModels* pcModels)
{
	static SModelBox	asCells[ESCAPE_CELLS];
	CModel*				pcModel;
	int32				iCells;

	pcModel = pcModels->Add("fire escape foot", 1, 1, 2);
	iCells = AddEscapeFlight(pcModel, asCells, 0, -1);
	asCells[iCells] = {7, 4, 0, 8, 5, ESCAPE_STOREY - 2, FK_Railing};
	pcModel->Box(7.3, 4.3, 0, 7.8, 4.8, ESCAPE_STOREY - 2, Rgb(112, 138, 132), FK_Railing);
	pcModel->TakeCells(asCells, iCells + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Up through the hole in a fire escape's lowest platform, which is over its top, and in the same steel.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDropLadder(CModels* pcModels)
{
	const float64	afX[] = {3.3, 6.3};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("drop ladder", 1, 1, 2);
	pcModel->Room(3, 2, 0, 7, 3, 6, FK_LadderRung);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 2.3, 0, x + .4, 2.7, 6, Rgb(112, 138, 132), FK_LadderRung);
	}
	for (i = 0; i < 6; i++)
	{
		pcModel->Box(3.7, 2.35, i + .35, 6.3, 2.65, i + .7, Rgb(88, 110, 106), FK_LadderRung);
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
	MakeWidePipe(pcModels, "wide pipe", Rgb(86, 108, 104), Rgb(118, 136, 128));
	MakeWidePipeFoot(pcModels);
	MakeWidePipe(pcModels, "warm pipe", Rgb(132, 92, 66), Rgb(164, 122, 88));
	MakePipeRun(pcModels);
	MakeEdgeCorners(pcModels);
	MakePipeRunCorners(pcModels);
	MakeDuctCorners(pcModels);
	MakeShopRecess(pcModels);
	MakeFireEscape(pcModels, false);
	MakeFireEscape(pcModels, true);
	MakeFireEscapeFoot(pcModels);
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

