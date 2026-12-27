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


const SPaint	gsGrey = {118, 128, 122, false};
const SPaint	gsOffice = {104, 114, 104, false};
const SPaint	gsBeige = {150, 142, 118, false};
const SPaint	gsBlue = {70, 96, 116, false};
const SPaint	gsOrange = {196, 108, 56, false};
const SPaint	gsPanel = {74, 90, 96, false};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddPapers(CSolids* pcParts, float64 x, float64 y, float64 z, int32 iSeed, int32 iNum)
{
	CPythonRandom	cRandom;
	int32			i;
	float64			fRandom;
	SPaint			sRandom;

	cRandom.Init((uint32)iSeed);
	for (i = 0; i < iNum; i++)
	{
		fRandom = cRandom.Random();
		sRandom = Choice(&cRandom, SPaints(gsHomesPaper, Rgb(182, 178, 158), Rgb(146, 160, 150)));
		pcParts->Box(x + i * .5, y + fRandom * .4, z, x + i * .5 + 1.1, y + 1.3, z + .12 + i * .06, sRandom);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTelephone(CSolids* pcParts, float64 x, float64 y, float64 z, const SPaint& sColour = Rgb(62, 66, 66))
{
	pcParts->Box(x, y, z, x + 1.3, y + 1.1, z + .6, sColour, FK_Phone);
	pcParts->Box(x - .1, y + .1, z + .7, x + 1.4, y + .5, z + 1, Times(sColour, 1.3), FK_Phone);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTypewriter(CSolids* pcParts, float64 x, float64 y, float64 z, const SPaint& sColour = gsOrange)
{
	pcParts->Box(x, y, z, x + 2.4, y + 1.2, z + 1, sColour, FK_Keyboard);
	pcParts->Box(x, y + 1.2, z, x + 2.4, y + 2, z + .45, [=](const SPoint& p, const SPoint& n)
	{
		return ((n.z > .5) && (PyMod(p.x, .5) < .3) && (PyMod(p.y, .4) < .25)) ? Rgb(212, 206, 182) : Times(sColour, .75);
	}, FK_Keyboard);
	pcParts->Box(x + .4, y + .2, z + 1, x + 2, y + .35, z + 2, Rgb(196, 194, 176));
	pcParts->Cylinder(0, y + .5, z + 1.1, .25, x - .2, x + 2.6, gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
// A cabinet's front of n drawers up, w fine cells wide, each with a handle and a label.
//
//////////////////////////////////////////////////////////////////////////
CPaint DrawersPaint(const SPaint& sColour, int32 iNum, float64 w, const SPaint& sLab, float64 fTop)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	h;
		float64	u;

		if (n.y < .5)
		{
			return (n.z > .5) ? Times(sColour, 1.08) : sColour;
		}
		h = fTop / iNum;
		u = w != 0 ? PyMod(p.x, w) : p.x;
		if ((PyMod(p.z, h) < .18) || ((w != 0) && (u < .13)))
		{
			return Times(sColour, .5);
		}
		if ((PyMod(p.z, h) > h * .6) && ((((w != 0) ? w : 3) * .3 < u) && (u < ((w != 0) ? w : 3) * .7)))
		{
			return (PyMod(p.z, h) > h * .78) ? sLab : Times(sColour, 1.45);
		}
		return sColour;
	});
}


//////////////////////////////////////////////////////////////////////////
//
// Rows of small lamps on a front, some lit.
//
//////////////////////////////////////////////////////////////////////////
CPaint LampsPaint(const SPaint& sColour, float64 x0, float64 z0, float64 dx, float64 dz, float64 fOn, int32 iSeed, const SPaints& sColours)
{
	struct SLamps
	{
		SPaint	as[24][40];
	};
	SLamps			sLamps;
	CPythonRandom	cRandom;
	int32			i;
	int32			j;

	cRandom.Init((uint32)iSeed);
	for (i = 0; i < 24; i++)
	{
		for (j = 0; j < 40; j++)
		{
			sLamps.as[i][j] = (cRandom.Random() < fOn) ? Choice(&cRandom, sColours) : Times(sColour, .55);
		}
	}
	cRandom.Kill();
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	u;
		float64	v;

		u = (p.x - x0) / dx;
		v = (p.z - z0) / dz;
		if ((u < 0) || (v < 0))
		{
			return sColour;
		}
		if ((PyMod(u, 1) < .55) && (PyMod(v, 1) < .6))
		{
			return ((u < 24) && (v < 40)) ? sLamps.as[(int32)u][(int32)v] : sColour;
		}
		return Times(sColour, .7);
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddCabinet(CSolids* pcParts, float64 x0, int32 y0, float64 x1, float64 y1, float64 h, const SPaint& sColour, const CPaint& cFront = Open(), uint16 uiKind = FK_MainframeCabinet)
{
	pcParts->Box(x0, y0, 0, x1, y1, h, [=](const SPoint& p, const SPoint& n)
	{
		if (cFront.IsSet() && (n.y > .5))
		{
			return cFront.Get(p, n);
		}
		if (n.z > .5)
		{
			return Times(sColour, 1.12);
		}
		return (p.z < .5) ? Times(sColour, .7) : sColour;
	}, uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOfficeDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("office desk");
	AddDesk(pcModel, 6.6, 3.4, gsOffice);
	AddPapers(pcModel, .6, .8, 3.5, 2);
	AddTelephone(pcModel, 4.6, .4, 3.5);
	pcModel->Box(2.6, .4, 3.5, 3.9, 1.6, 4.1, Rgb(62, 76, 79));
	pcModel->Box(2.6, .4, 4.2, 3.9, 1.6, 4.5, gsHomesPaper);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTypingDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("typing desk");
	AddDesk(pcModel, 6.6, 3.4, gsOffice);
	AddTypewriter(pcModel, 1.2, .6, 3.5);
	AddPapers(pcModel, 4.4, .7, 3.5, 4, 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeScreenedDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("screened desk");
	pcModel->Box(0, 0, 0, 7, .4, 6.6, [](const SPoint& p, const SPoint& n) { return ((p.z > 6.2) || (p.x < .25) || (p.x > 6.75)) ? Rgb(150, 144, 122) : Rgb(73, 90, 93); }, FK_Desk);
	pcModel->Box(0, .4, 0, .35, 3.8, 6.6, [](const SPoint& p, const SPoint& n) { return ((p.z > 6.2) || (p.y > 3.5)) ? Rgb(150, 144, 122) : Rgb(73, 90, 93); }, FK_Desk);
	pcModel->Box(.35, .4, 3, 6.8, 3.4, 3.5, GrainPaint(gsBeige), FK_Desk);
	pcModel->Box(5, .6, .2, 6.6, 3.2, 3, gsOffice, FK_Desk);
	AddTerminal(pcModel, 1.4, .5, 3.5);
	AddPapers(pcModel, 5, 1.4, 3.5, 6);
	pcModel->Box(4.9, .42, 4.8, 6.2, .48, 5.8, gsHomesPaper);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePoolTerminal(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("pool terminal");
	pcModel->Box(0, 0, 3, 5.6, 3.6, 3.4, gsGrey, FK_TerminalStand);
	pcModel->Box(2.2, .8, 0, 3.4, 2.4, 3, Times(gsGrey, .6), FK_TerminalStand);
	pcModel->Box(.8, .4, 0, 4.8, 2.8, .4, gsDark, FK_TerminalStand);
	AddTerminal(pcModel, 1.2, .1, 3.4);
	pcModel->Box(.1, .6, 3.4, 1, 1.8, 3.6, gsHomesPaper);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSupervisorConsole(CModels* pcModels)
{
	const float64	afX[] = {.5, 2.6, 4.7};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("supervisor console");
	pcModel->Box(0, .8, 0, 7, 3.6, 3.4, gsPanel, FK_FrontPanelWithToggleSwitches);
	pcModel->Box(0, 0, 0, 7, 1.4, 6.4, LampsPaint(gsPanel, .4, 3.6, .55, .45, .5, 3), FK_FrontPanelWithToggleSwitches);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Box(x, 1.4, 4.4, x + 1.8, 1.55, 5.9, [](const SPoint& p, const SPoint& n) { return Times(gsGreenglow, (PyMod(p.z, .5) < .2) ? .7 : 1); })->Keep();
	}
	pcModel->Picture(SPoint(.3, 1.6, 3.42), SPoint(6.7, 1.6, 3.42), SPoint(.3, 3.4, 3.42), [](float64 u, float64 v)
	{
		const SPaint	asColours[] = {Rgb(214, 84, 62), Rgb(222, 190, 112), Rgb(150, 170, 160)};
		const SPaint	asColours2[] = {Rgb(214, 84, 62), Rgb(222, 190, 112), Rgb(150, 170, 160)};

		return ((PyMod(u, .75) < .35) && (PyMod(v, .6) < .3)) ? asColours2[PyRemainder((int32)(u * 1.3), 3)] : Rgb(52, 64, 70);
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeManagerDesk(CModels* pcModels)
{
	const float64	afX[] = {.3, 4.9};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("manager desk");
	pcModel->Box(0, 0, 3, 7, 4.2, 3.6, GrainPaint(Rgb(70, 78, 74)), FK_Desk);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .4, 0, x + 1.8, 3.8, 3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 1) < .15) ? Times(Rgb(60, 68, 66), .6) : Rgb(60, 68, 66); }, FK_Desk);
	}
	pcModel->Box(2.1, .4, .6, 4.9, .7, 3, Rgb(72, 46, 36), FK_Desk);
	pcModel->Box(2.2, 1, 3.6, 4.8, 2.9, 3.7, Rgb(56, 82, 74));
	AddTelephone(pcModel, 5.2, .8, 3.6, Rgb(150, 60, 46));
	pcModel->ThinWire(SPoint(1.1, .8, 3.6), SPoint(1.1, .8, 5.2), gsPale, FK_Air, 2);
	pcModel->Box(.4, .5, 5.1, 2, 1.2, 5.6, Rgb(92, 190, 132))->Keep();
	AddPapers(pcModel, .6, 1.9, 3.6, 8, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHighBackedChair(CModels* pcModels)
{
	const float64	afX[] = {0, 2.6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("high backed chair");
	pcModel->Room(0, 0, 0, 3, 3, 2, FK_SwivelChair);
	pcModel->Cylinder(2, 1.5, 1.5, 1.2, 0, .4, gsDark, FK_SwivelChair);
	pcModel->Cylinder(2, 1.5, 1.5, .3, .4, 1.8, gsPale);
	pcModel->Box(.2, .3, 1.8, 2.8, 2.8, 2.6, Rgb(92, 56, 44), FK_SwivelChair);
	pcModel->Box(.2, 0, 2.4, 2.8, .6, 6.4, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.z, 1.2) < .14) || (PyMod(p.x, 1.3) < .1)) ? Times(Rgb(104, 62, 48), .7) : Rgb(104, 62, 48); }, FK_SwivelChair);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .5, 3, x + .4, 2.4, 3.8, gsDark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSecretaryDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("secretary desk");
	AddDesk(pcModel, 6.8, 3.6, Rgb(85, 95, 107));
	AddTypewriter(pcModel, .7, .7, 3.5, Rgb(92, 132, 134));
	pcModel->Box(3.8, .6, 3.5, 5.2, 1.7, 4.3, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.x, .4) < .2)) ? gsDark : Rgb(150, 144, 120); }, FK_IntercomGrille);
	pcModel->Box(4, 1.7, 4, 4.4, 1.76, 4.2, gsRed)->Keep();
	AddTelephone(pcModel, 5.3, .6, 3.5, Rgb(178, 164, 124));
	pcModel->Cylinder(2, 4.4, 2.8, .3, 3.5, 4.4, Rgb(120, 148, 144));
	pcModel->Ball(SPoint(4.4, 2.8, 4.9), .5, Rgb(206, 116, 140));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLeftDesk(CModels* pcModels)
{
	const float64	afX[] = {.6, 5};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("left desk");
	pcModel->Box(.4, .6, 0, 5.6, 1.2, 3.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.8) < .2) ? Times(gsOffice, .6) : Times(gsOffice, .85); }, FK_Desk);
	pcModel->Box(.2, 1.2, 0, 5.8, 3.8, .5, GrainPaint(Times(gsOffice, .9)), FK_Desk);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 1.2, .5, x + .4, 3.6, .9, gsDark, FK_Desk);
	}
	pcModel->Box(2, 2, .5, 4, 3.2, 1.5, Times(gsCream, .8), FK_Keyboard);
	AddPapers(pcModel, .8, 4, 0, 5, 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDesks(CModels* pcModels)
{
	MakeOfficeDesk(pcModels);
	MakeTypingDesk(pcModels);
	MakeScreenedDesk(pcModels);
	MakePoolTerminal(pcModels);
	MakeSupervisorConsole(pcModels);
	MakeManagerDesk(pcModels);
	MakeHighBackedChair(pcModels);
	MakeSecretaryDesk(pcModels);
	MakeLeftDesk(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFilingCabinets(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("filing cabinets");
	pcModel->Box(0, 0, 0, 6, 3, 8, DrawersPaint(gsOffice, 4, 3), FK_FilingCabinet);
	AddHomesCrate(pcModel, .6, .5, 8, 2.2, 1.9, 1.2, Rgb(107, 120, 134));
	AddPapers(pcModel, 3.6, .8, 8, 3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCardIndex(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("card index");
	pcModel->Box(0, 0, .8, 5, 2.4, 6, DrawersPaint(Rgb(86, 94, 98), 5, 1, Rgb(206, 190, 144), 6), FK_CardIndexDrawer);
	AddLegs(pcModel, .1, .1, 4.9, 2.3, .8, gsDark, FK_CardIndexDrawer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSafe(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("safe");
	pcModel->Box(0, 0, .3, 3.6, 3.2, 4.6, [](const SPoint& p, const SPoint& n)
	{
		return ((n.y > .5) && ((p.x < .3) || (p.x > 3.3) || (p.z < .7) || (p.z > 4.3))) ? Rgb(40, 52, 54) : Rgb(66, 86, 84);
	}, FK_FilingCabinet);
	pcModel->Box(.1, .1, 0, 3.5, 3, .3, gsDark, FK_FilingCabinet);
	pcModel->Cylinder(1, 1.4, 2.7, .55, 3.2, 3.5, Rgb(206, 176, 104));
	pcModel->Cylinder(1, 2.6, 2.4, .4, 3.2, 3.6, gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoatStand(CModels* pcModels)
{
	const struct {int32 a; int32 b;}	asRows[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	CModel*	pcModel;
	int32	i;
	int32	a;
	int32	b;

	pcModel = pcModels->Add("coat stand", 1, 1, 1);
	pcModel->Cylinder(2, 1.4, 1.4, 1.1, 0, .4, gsWalnut, FK_Pole);
	pcModel->Wire(SPoint(1.4, 1.4, .4), SPoint(1.4, 1.4, 7.6), gsWalnut, FK_Pole, 2);
	for (i = 0; i < 4; i++)
	{
		a = asRows[i].a;
		b = asRows[i].b;
		pcModel->ThinWire(SPoint(1.4, 1.4, 7), SPoint(1.4 + a, 1.4 + b, 7.8), gsWalnut, FK_Air, 2);
	}
	pcModel->Box(1.4, 1.2, 2.8, 2.7, 2.4, 6.8, Rgb(78, 88, 96), FK_Pole);
	pcModel->Cone(2, 1, 1.2, .8, .5, 7.5, 8.2, Rgb(62, 54, 50));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRollingShelves(CModels* pcModels)
{
	const float64	afX[] = {0, 2.2, 4.6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("rolling shelves");
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, .4, x + 2, 4.6, 8.4, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? Rgb(118, 132, 124) : Rgb(92, 106, 100); }, FK_Shelf);
		pcModel->Cylinder(1, x + 1, 4.4, .7, 4.6, 4.9, [=](const SPoint& p, const SPoint& n)
		{
			if ((fabs(p.x - x - 1) < .18) || (fabs(p.z - 4.4) < .18) || (PyHypot(p.x - x - 1, p.z - 4.4) > .5))
			{
				return Rgb(196, 90, 62);
			}
			return Rgb(118, 132, 124);
		});
		pcModel->Box(x + .6, 4.6, 6.4, x + 1.4, 4.66, 7.4, gsHomesPaper);
	}
	pcModel->Box(0, 0, 0, 7, 5, .4, gsDark, FK_Shelf);
}


//////////////////////////////////////////////////////////////////////////
//
// A shelf's worth, with some gone.
//
//////////////////////////////////////////////////////////////////////////
static void AddArchiveBoxes(CSolids* pcParts, float64 x0, float64 x1, float64 y0, float64 y1, float64 z, int32 iSeed, float64 h)
{
	const float64	afX[] = {x0 + .05, x0 + 1.85, x0 + 3.65};
	CPythonRandom	cRandom;
	float64			x;
	int32			i;
	bool			bThere;

	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		cRandom.Init((uint32)(iSeed * 5 + (int32)x));
		bThere = cRandom.Random() < .85;
		cRandom.Kill();
		if (bThere)
		{
			cRandom.Init((uint32)(iSeed * 9 + (int32)x));
			AddHomesCrate(pcParts, x, y0, z, 1.6, y1 - y0, h, Choice(&cRandom, SPaints(Rgb(146, 122, 84), Rgb(132, 108, 76), Rgb(156, 134, 98))));
			cRandom.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArchiveBoxes(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("archive boxes");
	AddShelves(pcModel, 6, 2.6, 8, 4, Rgb(108, 118, 112), 6, AddArchiveBoxes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePigeonholes(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("pigeonholes");
	pcModel->Box(0, .1, 2.4, 7, 2, 8, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && (PyMod(p.x, 1.4) > .18) && (PyMod(p.z, 1.1) > .2) && (PyRemainder((int32)(p.x / 1.4) * 5 + (int32)(p.z / 1.1) * 3, 4) != 0))
		{
			return Rgb(42, 47, 46);
		}
		if ((n.y > .5) && (PyMod(p.x, 1.4) > .18) && ((.2 < PyMod(p.z, 1.1)) && (PyMod(p.z, 1.1) < .7)))
		{
			return gsHomesPaper;
		}
		return Rgb(98, 112, 109);
	}, FK_PostBox);
	pcModel->Box(0, 0, 0, 7, 2.6, 2.4, DoorsPaint(Rgb(69, 85, 89), SNumbers(2.3, 4.6)), FK_Shelf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTapeRack(CModels* pcModels)
{
	CModel*	pcModel;
	int32	j;
	int32	i;

	pcModel = pcModels->Add("tape rack");
	pcModel->Box(0, 0, 0, 7, 1.8, 9, Rgb(72, 86, 92), FK_Shelf);
	for (j = 0; j < 5; j++)
	{
		for (i = 0; i < 5; i++)
		{
			if ((i * 7 + j * 3) % 9 != 0)
			{
				pcModel->Cylinder(1, 1 + i * 1.25, 1.3 + j * 1.75, .72, 1.8, 2.2, [=](const SPoint& p, const SPoint& n)
				{
					const SPaint	asColours[] = {Rgb(184, 176, 148), Rgb(92, 146, 152), Rgb(190, 122, 70), Rgb(150, 156, 144)};
					const SPaint	asColours2[] = {Rgb(184, 176, 148), Rgb(92, 146, 152), Rgb(190, 122, 70), Rgb(150, 156, 144)};

					return (PyHypot(p.x - 1 - i * 1.25, p.z - 1.3 - j * 1.75) < .28) ? Rgb(44, 50, 52) : asColours2[(i * 3 + j * 5) % 4];
				});
			}
		}
	}
	for (j = 0; j < 5; j++)
	{
		pcModel->Box(0, 1.8, .4 + j * 1.75, 7, 2.3, .55 + j * 1.75, gsSteel, FK_Shelf);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKeeping(CModels* pcModels)
{
	MakeFilingCabinets(pcModels);
	MakeCardIndex(pcModels);
	MakeSafe(pcModels);
	MakeCoatStand(pcModels);
	MakeRollingShelves(pcModels);
	MakeArchiveBoxes(pcModels);
	MakePigeonholes(pcModels);
	MakeTapeRack(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDiskDrives(CModels* pcModels)
{
	const float64	afX[] = {0, 3.6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("disk drives");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + 3.2, 3.6, 4, [=](const SPoint& p, const SPoint& n)
		{
			if (n.z < .5)
			{
				if (p.z < .5)
				{
					return Times(gsBlue, .7);
				}
				return (p.z > 3.1) ? Rgb(204, 198, 174) : gsBlue;
			}
			return Rgb(204, 198, 174);
		}, FK_DiskPackDrive);
		pcModel->Cylinder(2, x + 1.6, 1.7, 1.25, 4, 4.5, Rgb(96, 130, 138), FK_DiskPackDrive);
		pcModel->Cylinder(2, x + 1.6, 1.7, .35, 4.5, 4.9, Rgb(210, 204, 180));
		pcModel->Box(x + .4, 3.6, 3.3, x + .8, 3.66, 3.6, gsGreen)->Keep();
		pcModel->Box(x + 1.1, 3.6, 3.3, x + 1.5, 3.66, 3.6, gsAmber)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLinePrinter(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("line printer");
	pcModel->Box(0, 0, .4, 5.4, 3.4, 4.4, [](const SPoint& p, const SPoint& n) { return ((n.z < .5) && (p.z < 1.4)) ? Times(gsBeige, .72) : gsBeige; }, FK_LinePrinter);
	pcModel->Box(.3, .3, 4.4, 5.1, 2.6, 5.4, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? Rgb(54, 66, 68) : Times(gsBeige, 1.1); }, FK_LinePrinter);
	pcModel->Picture(SPoint(.8, 2.62, 4.5), SPoint(4.4, 2.62, 4.5), SPoint(.8, 4.2, 2.2), [](float64 u, float64 v) { return (PyMod(v, .8) < .4) ? Rgb(150, 176, 156) : Rgb(196, 194, 172); });
	pcModel->Box(.6, 3.6, 0, 4.6, 5, 1.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .3) < .18) ? Rgb(196, 194, 172) : Rgb(150, 160, 146); }, FK_FanFoldPaperStack);
	pcModel->Box(4.5, 2.6, 4.8, 4.9, 2.68, 5.1, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCardReader(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{.6, gsRed}, {1.2, gsGreen}, {1.8, gsAmber}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("card reader");
	pcModel->Box(0, 0, 0, 5, 3, 3.6, [](const SPoint& p, const SPoint& n) { return (p.z < .5) ? Times(gsGrey, .65) : gsGrey; }, FK_PunchCardReader);
	pcModel->Box(.3, .5, 3.6, 2, 2.4, 5.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .24) < .14) ? Rgb(206, 190, 146) : Rgb(176, 158, 114); }, FK_CardHopper);
	pcModel->Box(2.4, .4, 3.6, 4.7, 2.6, 4.2, Rgb(60, 74, 78), FK_PunchCardReader);
	pcModel->Box(2.8, .8, 4.2, 4.2, 2.2, 4.8, Rgb(206, 190, 146));
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Box(x, 3, 2.8, x + .35, 3.06, 3.1, sColour)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOperatorsConsole(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("operators console");
	pcModel->Box(0, 1.6, 2.6, 7, 4.2, 3.2, gsGrey, FK_FrontPanelWithToggleSwitches);
	pcModel->Box(.2, .4, 0, 6.8, 2.2, 2.6, Times(gsBlue, .85), FK_FrontPanelWithToggleSwitches);
	pcModel->Box(0, 0, 2.6, 7, 1.6, 6, LampsPaint(gsBlue, .3, 3, .42, .4, .55, 7), FK_FrontPanelWithToggleSwitches);
	pcModel->Box(.4, 2, 3.2, 3, 3.6, 4, gsCream, FK_TeletypePrinter);
	pcModel->Box(.8, 2.2, 4, 2.6, 2.5, 5, Rgb(196, 194, 172));
	pcModel->Picture(SPoint(3.6, 1.9, 3.22), SPoint(6.6, 1.9, 3.22), SPoint(3.6, 3.9, 3.22), [](float64 u, float64 v)
	{
		const SPaint	asColours[] = {Rgb(206, 84, 62), Rgb(222, 190, 112), Rgb(116, 176, 168), Rgb(196, 194, 172)};
		const SPaint	asColours2[] = {Rgb(206, 84, 62), Rgb(222, 190, 112), Rgb(116, 176, 168), Rgb(196, 194, 172)};

		return ((PyMod(u, .5) < .28) && (PyMod(v, .5) < .28)) ? asColours2[PyRemainder((int32)(u / .5), 4)] : Rgb(44, 56, 62);
	});
	AddLegs(pcModel, .2, 2.4, 6.8, 4, 2.6, gsDark, FK_FrontPanelWithToggleSwitches);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTeletype(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("teletype");
	pcModel->Box(0, 0, 3, 4, 3, 5, gsCream, FK_TeletypePrinter);
	pcModel->Box(.4, .6, 0, 3.6, 2.4, 3, Times(gsCream, .7), FK_TeletypePrinter);
	pcModel->Box(.2, 3, 3, 3.8, 3.8, 3.6, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyMod(p.x, .5) < .3) && (PyMod(p.y, .4) < .25)) ? Rgb(56, 60, 58) : gsCream; }, FK_Keyboard);
	pcModel->Box(.9, .8, 5, 3.1, 1, 6.8, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .5) < .15) ? Rgb(120, 128, 118) : Rgb(196, 194, 172); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePaperBoxes(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("paper boxes", 1, 1, 2);
	AddHomesCrate(pcModel, 0, 0, 0, 3, 2.8, 1.6, Rgb(152, 132, 96));
	AddHomesCrate(pcModel, 3.2, .2, 0, 3, 2.8, 1.6, Rgb(140, 120, 86));
	AddHomesCrate(pcModel, .2, .1, 1.6, 3, 2.8, 1.6, Rgb(158, 140, 104));
	pcModel->Box(3.6, .6, 1.6, 5.8, 2.4, 2.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .3) < .18) ? Rgb(196, 194, 172) : Rgb(150, 160, 146); }, FK_FanFoldPaperStack);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChiller(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("chiller");
	pcModel->Box(0, 0, .4, 7, 3.4, 8.6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((.5 < p.x) && (p.x < 6.5)) && (((1 < p.z) && (p.z < 4)) || ((6.6 < p.z) && (p.z < 8))) && (PyMod(p.z, .6) < .32))
		{
			return Rgb(32, 42, 46);
		}
		return Rgb(128, 142, 136);
	}, FK_MachineRoomAirConditioner);
	pcModel->Box(.2, .2, 0, 6.8, 3.2, .4, gsDark, FK_MachineRoomAirConditioner);
	pcModel->Box(2.4, 3.4, 4.7, 4.4, 3.46, 5.9, Rgb(56, 72, 78));
	pcModel->Box(2.7, 3.46, 5, 3.5, 3.52, 5.6, gsCyan)->Keep();
	pcModel->Cylinder(2, 6, 1.4, .5, 8.6, 11, Rgb(100, 130, 134), FK_CoolingPipe);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFireGas(CModels* pcModels)
{
	const int32	aiX[] = {1, 3, 5};
	CModel*		pcModel;
	int32		i;
	int32		x;

	pcModel = pcModels->Add("fire gas");
	for (i = 0; i < 3; i++)
	{
		x = aiX[i];
		pcModel->Cylinder(2, x, 1, .9, .3, 6, [](const SPoint& p, const SPoint& n) { return ((4.6 < p.z) && (p.z < 5.2)) ? Rgb(206, 196, 162) : Rgb(166, 58, 46); }, FK_HalonCylinder);
		pcModel->Cylinder(2, x, 1, .4, 6, 6.8, gsPale, FK_HalonCylinder);
	}
	pcModel->Box(0, 0, 3, 6, .3, 3.4, gsSteel);
	pcModel->ThinWire(SPoint(1, 1, 6.9), SPoint(5, 1, 6.9), gsCopper, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLiftedFloor(CModels* pcModels)
{
	const struct {float64 y; float64 d; SPaint sColour;}	asRows[] =
	{
		{1.4, .8, Rgb(190, 92, 58)},
		{2.4, 1.8, Rgb(196, 172, 96)},
		{3.8, -.8, Rgb(84, 140, 150)},
		{5, .7, Rgb(150, 156, 144)},
	};
	CModel*	pcModel;
	int32	i;
	float64	y;
	float64	d;
	SPaint	sColour;

	pcModel = pcModels->Add("lifted floor", 1, 1, 2);
	pcModel->Box(0, 0, 0, 7, 7, 1, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) && ((.6 < p.x) && (p.x < 6.4)) && ((.6 < p.y) && (p.y < 6.4)))
		{
			return Rgb(22, 30, 34);
		}
		return Rgb(118, 132, 126);
	}, FK_RibbonCable);
	for (i = 0; i < 4; i++)
	{
		y = asRows[i].y;
		d = asRows[i].d;
		sColour = asRows[i].sColour;
		pcModel->ThinWire(SPoint(.8, y, 1.1), SPoint(6.2, y + d, 1.1), sColour, FK_Air, 2);
	}
	pcModel->Box(.4, 5.6, 1, 6, 6.6, 3.8, [](const SPoint& p, const SPoint& n) { return ((fabs(n.y) > .5) && (PyMod(p.x, 1) < .15)) ? Times(Rgb(118, 132, 126), .8) : Rgb(118, 132, 126); }, FK_RaisedFloorTile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSwitchRack(CModels* pcModels)
{
	const float64 afX[] = {0, 2.4, 4.8};
	const struct {float64 x; SPaint sColour;}	asRows[] = {{0, gsGreen}, {2.4, gsAmber}, {4.8, gsGreen}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("switch rack");
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		AddCabinet(pcModel, x, 0, x + 2.2, 2.6, 9.4, Rgb(108, 116, 104), [=](const SPoint& p, const SPoint& n)
		{
			if (PyMod(p.z, 1.2) < .2)
			{
				return Rgb(52, 60, 58);
			}
			if (PyRemainder((int32)(p.x * 3) + (int32)(p.z / 1.2) * 2, 5) == 0)
			{
				return Rgb(196, 156, 84);
			}
			return (PyMod(p.x, .35) < .18) ? Rgb(150, 154, 136) : Rgb(70, 80, 78);
		}, FK_CardCage);
	}
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Box(x + .3, 2.6, 8.6, x + .7, 2.66, 9, sColour)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCableFrame(CModels* pcModels)
{
	const float64	afX[] = {0, 2.2, 4.4, 6.6};
	const float64	afZ[] = {.6, 2.6, 4.6, 6.6, 8.6};
	CModel*			pcModel;
	int32			i;
	float64			x;
	float64			z;

	pcModel = pcModels->Add("cable frame");
	pcModel->TakeTiesByPlace();
	for (i = 0; i < 4; i++)
	{
		x = afX[i];
		pcModel->Box(x, .4, 0, x + .35, 2.8, 9, gsSteel, FK_PatchPanel);
	}
	for (i = 0; i < 5; i++)
	{
		z = afZ[i];
		pcModel->Box(0, .8, z, 7, 1.2, z + .3, gsSteel, FK_PatchPanel);
	}
	pcModel->Box(.1, 1.2, .6, 6.9, 1.6, 8.6, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {Rgb(186, 96, 58), Rgb(196, 172, 104), Rgb(92, 140, 146), Rgb(70, 78, 78), Rgb(150, 150, 134)};

		return asColours[PyRemainder((int32)(p.x * 2.7 + sin(p.z * 1.3) * 1.4), 5)];
	}, FK_RibbonCable);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTestDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("test desk");
	AddDesk(pcModel, 6.6, 3.4, Rgb(94, 103, 108));
	pcModel->Box(.3, .2, 3.5, 4.2, 1.8, 6.4, LampsPaint(Rgb(84, 96, 92), .7, 3.8, .6, .6, .3, 11), FK_PatchPanel);
	pcModel->Cylinder(1, 5.4, 5, .85, 1.6, 1.8, Rgb(206, 200, 176));
	pcModel->Box(4.6, .3, 3.5, 6.3, 1.6, 6, Times(gsCream, .85), FK_PatchPanel);
	AddTelephone(pcModel, 4.4, 2.2, 3.5, Rgb(70, 74, 70));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSwitchboard(CModels* pcModels)
{
	const SPaint	asColours[] =
	{
		Rgb(206, 96, 62),
		Rgb(196, 176, 112),
		Rgb(120, 170, 172),
		Rgb(206, 96, 62),
		Rgb(196, 176, 112),
		Rgb(120, 170, 172),
		Rgb(150, 150, 134),
	};
	const SPaint	asColours2[] = {gsAmber, gsGreen, gsAmber, gsRed, gsGreen};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;

	pcModel = pcModels->Add("switchboard");
	pcModel->Box(0, .1, 0, 7, 1.6, 7.6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && (p.z > 3.8))
		{
			return ((PyMod(p.x, .5) < .28) && (PyMod(p.z, .5) < .28)) ? Rgb(38, 36, 36) : Rgb(66, 82, 85);
		}
		return Rgb(68, 76, 72);
	}, FK_PatchPanel);
	pcModel->Box(0, 1.6, 0, 7, 3.4, 3.4, Rgb(66, 82, 85), FK_Desk);
	for (i = 0; i < 7; i++)
	{
		sColour = asColours[i];
		pcModel->ThinWire(SPoint(.8 + i * .9, 2.2, 3.5), SPoint(.6 + i * 5 % 7 * .9, 1.7, 4.4 + i * 3 % 5 * .55), sColour);
	}
	for (i = 0; i < 7; i++)
	{
		pcModel->Box(.7 + i * .9, 2, 3.4, .95 + i * .9, 2.3, 3.7, gsPale);
	}
	for (i = 0; i < 5; i++)
	{
		sColour = asColours2[i];
		pcModel->Box(.5 + i * 1.3, 1.6, 7, .8 + i * 1.3, 1.68, 7.25, sColour)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMachines(CModels* pcModels)
{
	MakeDiskDrives(pcModels);
	MakeLinePrinter(pcModels);
	MakeCardReader(pcModels);
	MakeOperatorsConsole(pcModels);
	MakeTeletype(pcModels);
	MakePaperBoxes(pcModels);
	MakeChiller(pcModels);
	MakeFireGas(pcModels);
	MakeLiftedFloor(pcModels);
	MakeSwitchRack(pcModels);
	MakeCableFrame(pcModels);
	MakeTestDesk(pcModels);
	MakeSwitchboard(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePhotocopier(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("photocopier");
	pcModel->Box(0, 0, .3, 5.4, 3.2, 4.2, [](const SPoint& p, const SPoint& n)
	{
		return ((n.y > .5) && (((1 < p.z) && (p.z < 1.15)) || ((2.2 < p.z) && (p.z < 2.35)))) ? Rgb(62, 74, 78) : gsBeige;
	}, FK_LinePrinter);
	pcModel->Box(.4, .2, 4.2, 4, 3, 4.8, Rgb(72, 84, 86), FK_LinePrinter);
	pcModel->Box(4.2, 1.8, 4.2, 5.2, 2.8, 4.5, Rgb(52, 60, 62));
	pcModel->Box(4.4, 2.8, 3.8, 4.8, 3.26, 4.1, gsGreen)->Keep();
	pcModel->Box(5.4, .6, 2.6, 6.6, 2.6, 2.8, gsSteel, FK_LinePrinter);
	AddPapers(pcModel, 5.4, 1, 2.8, 4, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWaterCooler(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("water cooler");
	pcModel->Box(0, 0, 0, 2.6, 2.6, 4.6, [](const SPoint& p, const SPoint& n)
	{
		return ((n.y > .5) && ((.5 < p.x) && (p.x < 2.1)) && ((3 < p.z) && (p.z < 4))) ? Rgb(62, 74, 76) : gsHomesEnamel;
	}, FK_Fridge);
	pcModel->Cylinder(2, 1.3, 1.3, 1, 4.9, 7.4, Rgb(112, 172, 186), FK_Water);
	pcModel->Cylinder(2, 1.3, 1.3, .5, 4.6, 4.9, Rgb(112, 172, 186));
	pcModel->Box(.8, 2.6, 3.4, 1.1, 2.9, 3.7, Rgb(96, 150, 200));
	pcModel->Box(1.5, 2.6, 3.4, 1.8, 2.9, 3.7, Rgb(206, 84, 62));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallClock(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wall clock");
	pcModel->Cylinder(1, 1.6, 6.8, 1.5, 0, .5, [](const SPoint& p, const SPoint& n) { return (PyHypot(p.x - 1.6, p.z - 6.8) > 1.2) ? Rgb(62, 66, 64) : Rgb(210, 206, 184); }, FK_TimeClock);
	pcModel->ThinWire(SPoint(1.6, .55, 6.8), SPoint(1.6, .55, 7.8), gsBlack);
	pcModel->ThinWire(SPoint(1.6, .55, 6.8), SPoint(2.3, .55, 6.5), gsBlack);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTimeClock(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("time clock");
	pcModel->Box(0, 0, 3.4, 2.6, 1.6, 7, Rgb(92, 108, 104), FK_TimeClock);
	pcModel->Cylinder(1, 1.3, 6, .8, 1.6, 1.7, Rgb(210, 206, 184));
	pcModel->Box(.6, 1.6, 3.9, 2, 2.2, 4.4, gsDark);
	pcModel->Box(3.2, 0, 3.2, 6.2, .7, 7.2, [](const SPoint& p, const SPoint& n)
	{
		return ((n.y > .5) && (PyMod(p.x, 1) > .25) && (PyMod(p.z, .8) > .3)) ? Rgb(200, 190, 154) : Rgb(67, 83, 86);
	}, FK_CardIndexDrawer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBoardTable(CModels* pcModels)
{
	const float64 afX[] = {2, 7.2, 12.4};
	const struct {float64 x; float64 y;}	asRows[] = {{2, 1.2}, {6.2, 4.4}, {9.6, 1.4}, {12.6, 4.2}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;

	pcModel = pcModels->Add("board table", 2, 1, 2);
	pcModel->Box(.4, .8, 3, 15.6, 6.2, 3.5, GrainPaint(Rgb(67, 77, 75)), FK_Desk);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Box(x, 2.4, 0, x + 1.6, 4.6, 3, Rgb(72, 46, 36), FK_Desk);
	}
	for (i = 0; i < 4; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		AddPapers(pcModel, x, y, 3.5, i, 2);
	}
	pcModel->Cylinder(2, 8, 3.4, .4, 3.5, 4.8, Rgb(120, 160, 164));
	AddTelephone(pcModel, 10.8, 3, 3.5, Rgb(150, 60, 46));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMeetingTable(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("meeting table", 1, 1, 2);
	pcModel->Box(0, 0, 3, 7, 4, 3.4, GrainPaint(gsBeige), FK_Desk);
	AddLegs(pcModel, 0, 0, 7, 4, 3, gsSteel, FK_Desk, .7);
	AddPapers(pcModel, 1, .8, 3.4, 3);
	AddPapers(pcModel, 4.4, 2, 3.4, 9);
	pcModel->Cylinder(2, 3.4, 2.8, .55, 3.4, 3.55, Rgb(64, 72, 72));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOverheadProjector(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("overhead projector");
	pcModel->Room(0, 0, 0, 3, 3, 3, FK_Desk);
	AddLegs(pcModel, .1, .1, 2.9, 2.9, 2.8, gsSteel, FK_Desk);
	pcModel->Box(0, 0, 2.8, 3, 3, 3.1, gsGrey, FK_Desk);
	pcModel->Box(.4, .5, 3.1, 2.6, 2.7, 4.2, Rgb(72, 86, 90), FK_ComputerTerminalDisplay);
	pcModel->Quad(SPoint(.6, .7, 4.22), SPoint(2.4, .7, 4.22), SPoint(.6, 2.5, 4.22), Rgb(236, 236, 206))->Keep();
	pcModel->Wire(SPoint(.4, .6, 4.2), SPoint(.4, .6, 6.8), gsPale, FK_Pole, 2);
	pcModel->Box(.4, .5, 6.6, 1.9, 1.6, 7.1, gsDark, FK_ComputerTerminalDisplay);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeProjectionScreen(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("projection screen");
	pcModel->Box(0, 0, 8.4, 7, .6, 9, gsDark, FK_Pole);
	pcModel->Box(.3, .1, 3, 6.7, .3, 8.4, Rgb(196, 200, 188), FK_Poster);
	pcModel->Picture(SPoint(.8, .34, 3.6), SPoint(6.2, .34, 3.6), SPoint(.8, .34, 7.8), [](float64 u, float64 v)
	{
		if (fabs(v - .6 - u * .55 - sin(u * 2) * .4) < .22)
		{
			return Rgb(232, 122, 74);
		}
		return ((PyMod(u, 1.3) < .1) || (PyMod(v, 1.1) < .1)) ? Rgb(120, 150, 156) : Rgb(222, 224, 206);
	})->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDrinksCabinet(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("drinks cabinet");
	pcModel->Box(0, 0, .5, 5, 2.4, 3.6, DoorsPaint(Rgb(65, 73, 81), SNumbers(2.5)), FK_Shelf);
	AddLegs(pcModel, .1, .1, 4.9, 2.3, .5, gsDark);
	AddBottles(pcModel, .6, 3, .9, 3.6, 5, 1.6);
	pcModel->Cylinder(2, 4, 1.3, .55, 3.6, 4.5, Rgb(176, 180, 164));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTurnstiles(CModels* pcModels)
{
	const float64	afX[] = {0, 5.6};
	const SPoint	asB[] = {SPoint(3.4, 2.4, 3.2), SPoint(2.4, 3.4, 1.8), SPoint(2.4, 1.4, 1.8)};
	CModel*			pcModel;
	int32			i;
	float64			x;
	SPoint			sB;

	pcModel = pcModels->Add("turnstiles", 1, 1, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .4, 0, x + 1.2, 4.6, 4, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(150, 158, 148) : Rgb(92, 106, 104); }, FK_Turnstile);
		pcModel->Box(x + .3, 4.6, 3, x + .9, 4.68, 3.5, (x < 3) ? gsGreen : gsRed)->Keep();
	}
	for (i = 0; i < 3; i++)
	{
		sB = asB[i];
		pcModel->Wire(SPoint(1.2, 2.4, 3.2), sB, gsPale, FK_Air, 2);
	}
	sB = SPoint(3.8, 2.4, 3.2);
	pcModel->Wire(SPoint(5.6, 2.4, 3.2), sB, gsPale, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFloorBoard(CModels* pcModels)
{
	const float64	afNumbers[] = {3.4, 2.6, 3.8, 3, 2.2, 3.6};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("floor board");
	pcModel->Box(0, 0, 2.6, 5, .5, 8, [](const SPoint& p, const SPoint& n) { return ((p.x < .25) || (p.x > 4.75) || (p.z < 2.85) || (p.z > 7.75)) ? Rgb(112, 126, 141) : Rgb(30, 38, 42); }, FK_SplitFlapBoard);
	for (i = 0; i < 6; i++)
	{
		pcModel->Box(.6, .5, 3.4 + i * .62, .6 + afNumbers[i], .56, 3.65 + i * .62, Rgb(214, 206, 176));
	}
	for (i = 0; i < 6; i++)
	{
		pcModel->Box(4.2, .5, 3.4 + i * .62, 4.5, .56, 3.65 + i * .62, gsAmber)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGuardDesk(CModels* pcModels)
{
	const float64	afX[] = {.3, 2.5, 4.7};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("guard desk");
	pcModel->Box(0, 2.2, 0, 7, 4, 4.4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 2.3) > .15) ? Rgb(72, 88, 92) : Rgb(44, 56, 60); }, FK_Counter);
	pcModel->Box(0, 2, 4.4, 7, 4.2, 4.8, Rgb(140, 132, 108), FK_Counter);
	pcModel->Box(.2, 0, 3, 6.8, 2.2, 3.4, Rgb(92, 96, 88), FK_Desk);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Box(x, .1, 3.4, x + 2, 1.6, 5.4, gsCream, FK_MonitorBank);
		pcModel->Box(x + .2, 1.6, 3.8, x + 1.7, 1.7, 5.1, Rgb(142, 170, 166))->Keep();
	}
	AddTelephone(pcModel, 5, 2.6, 4.8, Rgb(150, 60, 46));
	pcModel->Box(.8, 4, 1.6, 4, 4.06, 2.2, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSortingTable(CModels* pcModels)
{
	const struct {float64 x; float64 y; SPaint sColour;}	asRows[] =
	{
		{.4, .5, gsHomesPaper},
		{2.2, .4, Rgb(150, 126, 88)},
		{4.2, .6, gsHomesPaper},
		{.8, 2.2, Rgb(166, 150, 110)},
		{3, 2.4, gsHomesPaper},
		{5.2, 2.2, Rgb(118, 142, 140)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	SPaint	sColour;

	pcModel = pcModels->Add("sorting table", 1, 1, 2);
	pcModel->Box(0, 0, 3, 7, 4, 3.4, Rgb(128, 116, 88), FK_Desk);
	AddLegs(pcModel, .1, .1, 6.9, 3.9, 3, gsSteel);
	pcModel->Box(0, 0, 1, 7, 4, 1.2, gsSteel, FK_Desk);
	for (i = 0; i < 6; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		sColour = asRows[i].sColour;
		pcModel->Box(x, y, 3.4, x + 1.4, y + 1, 3.7 + i % 3 * .3, sColour);
	}
	AddHomesCrate(pcModel, .6, .6, 1.2, 2.4, 2.2, 1.2);
	AddHomesCrate(pcModel, 4, .8, 1.2, 2, 2, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePostTrolley(CModels* pcModels)
{
	const float64	afX[] = {.6, 4};
	const float64	afY[] = {.2, 2.4};
	const float64	afX2[] = {.1, 4.5};
	const float64	afY2[] = {.1, 2.7};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("post trolley");
	pcModel->TakeTiesByPlace();
	pcModel->Box(0, 0, .8, 4.6, 2.8, 1.1, gsSteel, FK_Shelf);
	pcModel->Box(0, 0, 2.8, 4.6, 2.8, 3, gsSteel, FK_Shelf);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Cylinder(1, x, .4, .4, y, y + .3, gsBlack);
		}
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		for (j = 0; j < 2; j++)
		{
			y = afY2[j];
			pcModel->Wire(SPoint(x, y, .8), SPoint(x, y, 4.6), gsPale, FK_Pole);
		}
	}
	pcModel->ThinWire(SPoint(4.5, .1, 4.6), SPoint(4.5, 2.7, 4.6), gsPale, FK_Air, 2);
	AddBooks(pcModel, .4, 4.2, .5, 2.3, 3, 8, 1.4);
	AddHomesCrate(pcModel, .6, .4, 1.1, 1.8, 2, 1.2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTubeStation(CModels* pcModels)
{
	const float64	afX[] = {.9, 2.5};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("tube station");
	pcModel->Box(0, 0, 2.4, 3.4, 2, 6, Rgb(112, 124, 118), FK_PneumaticTubeStation);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 1, .6, 6, 14, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 4) < .5) ? Rgb(150, 126, 74) : Rgb(128, 146, 142); }, FK_PneumaticTubeStation);
		pcModel->Cylinder(1, x, 4.8, .5, 2, 2.3, Rgb(190, 160, 92));
	}
	pcModel->Box(.4, 2, 2.8, 3, 3, 3.2, gsSteel, FK_PneumaticTubeStation);
	pcModel->Cylinder(0, 2.5, 3.6, .35, .7, 2.1, Rgb(196, 108, 62));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMicroficheReader(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("microfiche reader");
	AddDesk(pcModel, 5, 3.2, gsOffice, 3.4);
	pcModel->Box(1, .2, 3.4, 4.2, 2, 6.8, Rgb(72, 86, 90), FK_MicroficheReader);
	pcModel->Box(1.3, 2, 4.4, 3.9, 2.1, 6.5, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .5) > .2) ? Rgb(182, 206, 190) : Rgb(120, 150, 142); })->Keep();
	pcModel->Box(1.2, 2, 3.4, 4, 2.9, 3.7, Rgb(52, 62, 66));
	AddHomesCrate(pcModel, .1, .4, 3.4, .8, 1.8, .9, Rgb(176, 160, 118));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeServingCounter(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{.4, Rgb(166, 96, 56)}, {2.6, Rgb(120, 140, 84)}, {4.8, Rgb(196, 170, 104)}};
	const float64 afX[] = {.2, 6.8};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("serving counter");
	pcModel->Box(0, .6, 0, 7, 3.6, 3.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 2.3) > .12) ? Rgb(150, 158, 148) : Rgb(92, 104, 102); }, FK_Counter);
	pcModel->Box(0, .4, 3.6, 7, 4.2, 4, gsSteel, FK_Counter);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Box(x, 1, 4, x + 1.7, 2.4, 4.15, sColour);
	}
	pcModel->Picture(SPoint(.2, 2.8, 4.2), SPoint(6.8, 2.8, 4.2), SPoint(.2, 2.4, 6), [](float64 u, float64 v) { return ((PyMod(u + v, 2.2) < .3) || (v > 1.6)) ? Rgb(150, 178, 176) : Open(); });
	pcModel->Box(0, .4, 6, 7, 2.8, 6.3, gsPale, FK_Counter);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Wire(SPoint(x, .6, 4), SPoint(x, .6, 6), gsPale, FK_Air, 2);
	}
	pcModel->Box(.4, 1.4, 5.8, 6.6, 1.8, 6, Rgb(250, 196, 112), FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTrayRack(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(176, 96, 58), Rgb(164, 88, 54)};
	const float64	afX[] = {.6, 1.6, 2.6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("tray rack");
	pcModel->Box(0, 0, 0, 3.4, 2.6, 3, [](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && (PyMod(p.z, 1) < .12)) ? Rgb(52, 62, 64) : gsGrey; }, FK_Shelf);
	for (i = 0; i < 7; i++)
	{
		pcModel->Box(.3, .3, 3 + i * .28, 3.1, 2.3, 3.2 + i * .28, asColours[i % 2]);
	}
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 3, .3, 2, 3.2, gsPale);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeEmploymentCounter(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("employment counter");
	pcModel->Box(0, 1.8, 0, 7, 3.4, 4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 3.5) > .15) ? Rgb(98, 111, 108) : Rgb(61, 67, 64); }, FK_Counter);
	pcModel->Box(0, 1.6, 4, 7, 3.6, 4.3, Rgb(150, 142, 116), FK_Counter);
	pcModel->Picture(SPoint(0, 2.6, 4.3), SPoint(7, 2.6, 4.3), SPoint(0, 2.6, 8), [](float64 u, float64 v)
	{
		if ((PyMod(u, 3.5) < .2) || (v > 3.4) || (v < .15))
		{
			return Rgb(112, 128, 126);
		}
		return (PyMod(u + v, 2.4) < .25) ? Rgb(132, 160, 158) : Open();
	}, FK_SecurityGrille);
	pcModel->Box(.2, 0, 3, 6.8, 1.8, 3.4, gsOffice, FK_Desk);
	AddTerminal(pcModel, 2, -.0, 3.4);
	pcModel->Box(2.4, 2.4, 8, 4.6, 2.9, 9, gsDark, FK_SevenSegmentLEDDisplay);
	pcModel->Box(2.7, 2.9, 8.2, 4.3, 2.98, 8.8, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .55) < .38) ? Rgb(236, 84, 60) : Rgb(60, 24, 24); })->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeJobBoard(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(196, 190, 164), Rgb(206, 176, 112), Rgb(150, 176, 164)};
	CModel*			pcModel;
	int32			i;
	int32			j;

	pcModel = pcModels->Add("job board");
	pcModel->Box(0, 0, 2.6, 7, .4, 7.8, [](const SPoint& p, const SPoint& n) { return ((p.x < .25) || (p.x > 6.75) || (p.z < 2.85) || (p.z > 7.55)) ? Rgb(120, 128, 118) : Rgb(72, 84, 78); }, FK_Poster);
	for (i = 0; i < 5; i++)
	{
		for (j = 0; j < 4; j++)
		{
			if ((i * 3 + j * 5) % 7 != 0)
			{
				pcModel->Box(.5 + i * 1.25, .4, 3.1 + j * 1.1, 1.45 + i * 1.25, .46, 3.95 + j * 1.1, asColours[(i * 2 + j) % 3]);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeQueueRail(CModels* pcModels)
{
	const float64	afX[] = {.7, 6.3};
	const float64	afX2[] = {.7, 6.3};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("queue rail", 1, 1, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 1, .6, 0, .3, gsDark, FK_Bollard);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Wire(SPoint(x, 1, .3), SPoint(x, 1, 4), Rgb(190, 160, 92), FK_Bollard, 2);
	}
	pcModel->Wire(SPoint(.7, 1, 3.8), SPoint(3.5, 1, 3.2), Rgb(150, 60, 46), FK_Air, 2);
	pcModel->Wire(SPoint(3.5, 1, 3.2), SPoint(6.3, 1, 3.8), Rgb(150, 60, 46), FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFireDrum(CModels* pcModels)
{
	const struct {float64 a; float64 b; float64 c; float64 r; SPaint sK;}	asRows[] =
	{
		{0, 0, .5, .8, Rgb(255, 196, 92)},
		{.6, -.3, .1, .5, Rgb(246, 130, 56)},
		{-.6, .3, .2, .5, Rgb(246, 130, 56)},
		{.1, .1, 1.5, .45, Rgb(255, 224, 140)},
	};
	CModel*	pcModel;
	int32	i;
	float64	a;
	float64	b;
	float64	c;
	float64	r;
	SPaint	sK;

	pcModel = pcModels->Add("fire drum", 1, 1, 1);
	pcModel->Cylinder(2, 1.8, 1.8, 1.6, 0, 4, [](const SPoint& p, const SPoint& n)
	{
		if ((PyMod(p.z, 1.6) < .5) && (PyMod(atan2(p.y - 1.8, p.x - 1.8) * 2.4, 1) < .35))
		{
			return Rgb(250, 140, 60);
		}
		return (PyMod(p.z, 1.3) > .15) ? Rgb(74, 58, 50) : Rgb(48, 40, 38);
	}, FK_FireInAnOilDrum);
	pcModel->Cylinder(2, 1.8, 1.8, 1.3, 4, 4.1, Rgb(255, 186, 84), FK_FireInAnOilDrum)->Keep();
	for (i = 0; i < 4; i++)
	{
		a = asRows[i].a;
		b = asRows[i].b;
		c = asRows[i].c;
		r = asRows[i].r;
		sK = asRows[i].sK;
		pcModel->Ball(SPoint(1.8 + a, 1.8 + b, 4.4 + c), r, sK)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTappedCables(CModels* pcModels)
{
	const struct {SPoint sB; SPaint sColour;}	asRows[] = {{SPoint(3.4, 3, .1), Rgb(190, 92, 58)}, {SPoint(.8, 3.6, .1), Rgb(196, 172, 96)}};
	CModel*	pcModel;
	int32	i;
	SPoint	sB;
	SPaint	sColour;

	pcModel = pcModels->Add("tapped cables");
	pcModel->Box(0, 0, 2.6, 2.4, 1, 6, Rgb(84, 92, 84), FK_JunctionBox);
	pcModel->Box(.3, 1, 3, 2, 1.1, 5.6, [](const SPoint& p, const SPoint& n)
	{
		const SPaint	asColours[] = {Rgb(190, 92, 58), Rgb(196, 172, 96), Rgb(84, 140, 150)};
		const SPaint	asColours2[] = {Rgb(190, 92, 58), Rgb(196, 172, 96), Rgb(84, 140, 150)};

		return (PyMod(p.z, 1.1) < .5) ? asColours2[PyRemainder((int32)(p.x * 3), 3)] : Rgb(30, 36, 38);
	});
	for (i = 0; i < 2; i++)
	{
		sB = asRows[i].sB;
		sColour = asRows[i].sColour;
		pcModel->ThinWire(SPoint(1.2, 1, 3), sB, sColour, FK_Air, 2);
	}
	pcModel->ThinWire(SPoint(3.4, 3, .1), SPoint(6, 2.2, .1), Rgb(190, 92, 58), FK_Air, 2);
	pcModel->ThinWire(SPoint(.8, 3.6, .1), SPoint(4.6, 4.4, .1), Rgb(196, 172, 96), FK_Air, 2);
	pcModel->Box(5, 1.6, 0, 6.6, 2.8, .8, gsCream, FK_CableBundle);
	pcModel->Box(5.4, 2.8, .3, 5.8, 2.86, .6, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOffices(CModels* pcModels)
{
	MakePhotocopier(pcModels);
	MakeWaterCooler(pcModels);
	MakeWallClock(pcModels);
	MakeTimeClock(pcModels);
	MakeBoardTable(pcModels);
	MakeMeetingTable(pcModels);
	MakeOverheadProjector(pcModels);
	MakeProjectionScreen(pcModels);
	MakeDrinksCabinet(pcModels);
	MakeTurnstiles(pcModels);
	MakeFloorBoard(pcModels);
	MakeGuardDesk(pcModels);
	MakeSortingTable(pcModels);
	MakePostTrolley(pcModels);
	MakeTubeStation(pcModels);
	MakeMicroficheReader(pcModels);
	MakeServingCounter(pcModels);
	MakeTrayRack(pcModels);
	MakeEmploymentCounter(pcModels);
	MakeJobBoard(pcModels);
	MakeQueueRail(pcModels);
	MakeFireDrum(pcModels);
	MakeTappedCables(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// In offices.
//
//////////////////////////////////////////////////////////////////////////
void AddOfficeModels(CModels* pcModels)
{
	MakeDesks(pcModels);
	MakeKeeping(pcModels);
	MakeMachines(pcModels);
	MakeOffices(pcModels);
}

