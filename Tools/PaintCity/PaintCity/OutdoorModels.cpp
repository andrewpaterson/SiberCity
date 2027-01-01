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


#define SHACK_EAVES_OUT	2		//Fine cells that a shack's roof goes past its walls.
#define CATWALK_DECK	3.5		//How high the top of a roof's is.
#define CATWALK_STEPS	4


const SPaint	gsOutdoorsEnamel = {96, 118, 120, false};
const SPaint	gsHazard = {206, 146, 72, false};
const SPaint	gsTyre = {26, 32, 36, false};
const SPaint	gsConcrete = {104, 112, 108, false};
const SPaint	gsOutdoorsChrome = {164, 176, 172, false};
const SPaint	gsWarmlamp = {255, 226, 150, false};


//////////////////////////////////////////////////////////////////////////
//
// Its axle's along y.
//
//////////////////////////////////////////////////////////////////////////
static void AddWheel(CSolids* pcParts, float64 x, float64 y, float64 r, float64 w = .8, const SPaint& sColour = gsTyre)
{
	pcParts->Cylinder(1, x, r, r, y - w / 2, y + w / 2, [=](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.y) > .5)
		{
			if (PyHypot(p.x - x, p.z - r) < r * .28)
			{
				return gsOutdoorsChrome;
			}
			return (PyHypot(p.x - x, p.z - r) < r * .58) ? Times(gsSteel, .6) : Times(sColour, 1.3);
		}
		return sColour;
	}, FK_Wheel);
}


//////////////////////////////////////////////////////////////////////////
//
// Four, at both of these places along each axle.
//
//////////////////////////////////////////////////////////////////////////
static void AddWheels(CSolids* pcParts, float64 x0, float64 y0, float64 x1, float64 y1, float64 r, float64 w)
{
	AddWheel(pcParts, x0, y0, r, w);
	AddWheel(pcParts, x0, y1, r, w);
	AddWheel(pcParts, x1, y0, r, w);
	AddWheel(pcParts, x1, y1, r, w);
}


//////////////////////////////////////////////////////////////////////////
//
// One at x0 and one at x1, from y0 and z0 up to y1 and z1.
//
//////////////////////////////////////////////////////////////////////////
static void AddLeaningLegs(CSolids* pcParts, float64 x0, float64 x1, float64 y0, float64 z0, float64 y1, float64 z1, int32 iWide)
{
	pcParts->Wire(SPoint(x0, y0, z0), SPoint(x0, y1, z1), gsSteel, FK_SteelGirder, iWide);
	pcParts->Wire(SPoint(x1, y0, z0), SPoint(x1, y1, z1), gsSteel, FK_SteelGirder, iWide);
}


//////////////////////////////////////////////////////////////////////////
//
// Its axle's along x.
//
//////////////////////////////////////////////////////////////////////////
static void AddRoadWheel(CSolids* pcParts, float64 x, float64 y, float64 r = 1.45, float64 w = 1.1, int32 iFlat = 0, const SPaint& sColour = gsTyre)
{
	pcParts->Cylinder(0, y, r - iFlat, r, x, x + w, [=](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.x) > .5)
		{
			return (PyHypot(p.y - y, p.z - r + iFlat) < r * .5) ? Rgb(112, 124, 122) : Times(sColour, 1.3);
		}
		return sColour;
	}, FK_Wheel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPanel(CSolids* pcParts, float64 x0, float64 z0, float64 w, float64 h, float64 y, const CTexture& cPaint, bool bKeep = false)
{
	pcParts->Picture(SPoint(x0, y, z0), SPoint(x0 + w, y, z0), SPoint(x0, y, z0 + h), cPaint)->Keep(bKeep);
}


//////////////////////////////////////////////////////////////////////////
//
// Lines of writing too small to read.
//
//////////////////////////////////////////////////////////////////////////
static CTexture ScrawlTexture(const SPaint& sColour, const SPaint& sBack, int32 iSeed = 1, float64 fStep = .55)
{
	struct SInk
	{
		bool	ab[40][40];
	};
	SInk			sInk;
	CPythonRandom	cRandom;
	int32			i;
	int32			j;

	cRandom.Init((uint32)iSeed);
	for (j = 0; j < 40; j++)
	{
		for (i = 0; i < 40; i++)
		{
			sInk.ab[j][i] = cRandom.Random() < .72;
		}
	}
	cRandom.Kill();
	return CTexture([=](float64 u, float64 v)
	{
		return ((PyMod(v, fStep) > fStep * .45) && sInk.ab[PyRemainder((int32)(v / fStep), 40)][PyRemainder((int32)(u / .4), 40)]) ? sColour : sBack;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintRibs(const SPoint& p, const SPoint& n)
{
	return (PyMod((fabs(n.y) > .5) ? p.x : p.y, 1.2) < .3) ? Rgb(46, 58, 62) : Rgb(82, 98, 98);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBurnt(const SPoint& p, const SPoint& n)
{
	return (sin(p.x * 1.7 + p.y * .9) + sin(p.z * 2.1 - p.y * 1.3) > .5) ? Rgb(54, 48, 46) : Rgb(34, 36, 38);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintSheet(const SPoint& p, const SPoint& n)
{
	SPaint	sColour;

	sColour = Rgb(84, 98, 94);
	if (((n.z < .5) && (PyMod(p.x + p.y + sin(p.z * 1.3) * .5, 2.3) < .35)) || ((n.z > .5) && (PyMod(p.x * .3 + p.y, 4.7) < .25)))
	{
		return Times(sColour, .82);
	}
	return (n.z > .5) ? Times(sColour, 1.12) : sColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintVan(const SPoint& p, const SPoint& n)
{
	if ((fabs(n.x) > .5) && ((fabs(p.y - 11) < .13) || (fabs(p.z - 2.8) < .13)))
	{
		return Rgb(52, 66, 70);
	}
	return (p.z > 2.8) ? Rgb(104, 122, 118) : Rgb(84, 72, 58);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawSheetUv(float64 u, float64 v)
{
	return Times(Rgb(84, 98, 94), (PyMod(u + v * .3, 3.1) < .3) ? .84 : 1.02);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPost(CSolids* pcParts, int32 h)
{
	pcParts->Box(3.3, .8, 0, 4.7, 2.2, .4, gsDark, FK_Pole);
	AddPole(pcParts, 4, 1.5, .4, h, .28, gsSteel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawTriangle(float64 u, float64 v)
{
	float64	w;
	float64	d;

	w = 2.4 * (1 - v / 4.2);
	d = fabs(u - 2.4);
	if (d > w)
	{
		return Open();
	}
	if ((d > w - .62) || (v < .5))
	{
		return Rgb(206, 70, 58);
	}
	return ((d < .3) && (((1 < v) && (v < 1.4)) || ((1.7 < v) && (v < 2.6)))) ? Rgb(30, 34, 38) : Rgb(226, 218, 186);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawDisc(float64 u, float64 v)
{
	float64	q;

	q = PyHypot(u - 2.2, v - 2.2);
	if (q > 2.2)
	{
		return Open();
	}
	return ((q > 1.65) || (fabs(u - v) < .3)) ? Rgb(206, 70, 58) : Rgb(62, 92, 140);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddCone(CSolids* pcParts, float64 x, float64 y, const SPaint& sColour = Rgb(214, 106, 60))
{
	pcParts->Box(x - .8, y - .8, 0, x + .8, y + .8, .3, Rgb(30, 34, 38));
	pcParts->Cone(2, x, y, .6, .15, .3, 2.7, [=](const SPoint& p, const SPoint& n) { return ((1.1 < p.z) && (p.z < 1.7)) ? Rgb(232, 220, 190) : sColour; }, FK_Bollard);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintHull(const SPoint& p, const SPoint& n)
{
	if ((3 < p.z) && (p.z < 3.5))
	{
		return Rgb(150, 144, 116);
	}
	return (PyMod(p.x, 4) < .25) ? Rgb(50, 62, 66) : Rgb(64, 80, 84);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCabin(const SPoint& p, const SPoint& n)
{
	if (fabs(n.y) > .5)
	{
		if (((1.4 < PyMod(p.x, 5.2)) && (PyMod(p.x, 5.2) < 3.8)) && ((6 < p.z) && (p.z < 7.8)))
		{
			return Rgb(255, 196, 112);
		}
		return (PyMod(p.z, 1.1) < .2) ? Rgb(66, 92, 94) : Rgb(92, 122, 120);
	}
	return Rgb(92, 122, 120);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawStripesUv(float64 u, float64 v)
{
	return (PyMod(u + v, 1.4) < .7) ? gsHazard : Rgb(36, 42, 46);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddCoil(CSolids* pcParts, float64 x, const SPaint& sColour)
{
	pcParts->Cylinder(0, 3.8, 2.9, 2.9, x, x + 3.6, [=](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.x) > .5)
		{
			if (PyHypot(p.y - 3.8, p.z - 2.9) < 1.05)
			{
				return Rgb(16, 20, 24);
			}
			return (PyMod(PyHypot(p.y - 3.8, p.z - 2.9), .55) < .25) ? Times(sColour, 1.3) : sColour;
		}
		return ((fabs(p.x - x - 1.2) < .15) || (fabs(p.x - x - 2.6) < .15)) ? Times(sColour, .6) : Times(sColour, 1.15);
	}, FK_RivetedPlate);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawBelt(float64 u, float64 v)
{
	return (PyMod(v, 1.5) > .16) ? Rgb(24, 30, 34) : Rgb(58, 66, 68);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTruss(CSolids* pcParts, int32 x0, int32 x1)
{
	const int32	aiY[] = {3, 5};
	const int32	aiZ[] = {17, 20};
	int32		i;
	int32		y;
	int32		j;
	int32		z;

	for (i = 0; i < 2; i++)
	{
		y = aiY[i];
		for (j = 0; j < 2; j++)
		{
			z = aiZ[j];
			pcParts->Wire(SPoint(x0, y, z), SPoint(x1, y, z), Rgb(112, 128, 126), FK_SteelGirder, 2);
		}
	}
	for (i = 0; i < (int32)((x1 - x0) / 2.0); i++)
	{
		pcParts->ThinWire(SPoint(x0 + i * 2, 5, (i % 2 != 0) ? 17 : 20), SPoint(x0 + i * 2 + 2, 5, (i % 2 != 0) ? 20 : 17), Rgb(92, 108, 106));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddOnRoofsBed(CSolids* pcParts, CPythonRandom* pcRandom, float64 y)
{
	int32	i;
	float64	fRandom;
	float64	fRandom2;
	float64	fRandom3;
	SPaint	sRandom;

	pcParts->Box(.6, y, 0, 7.4, y + 1.8, 1.7, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(52, 46, 42);
		}
		return (PyMod(p.x, 1.6) < .2) ? Rgb(58, 74, 76) : Rgb(92, 108, 104);
	}, FK_PlanterBox);
	for (i = 0; i < 7; i++)
	{
		fRandom = pcRandom->Uniform(-.2, .2);
		fRandom2 = pcRandom->Random();
		fRandom3 = pcRandom->Uniform(.5, .8);
		sRandom = Choice(pcRandom, SPaints(Rgb(66, 104, 74), Rgb(84, 122, 80), Rgb(58, 92, 72), Rgb(104, 128, 74)));
		pcParts->Ball(SPoint(1.2 + i * .95, y + .9 + fRandom, 2.2 + fRandom2 * .6), fRandom3, sRandom, FK_Leaves);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintDish(const SPoint& p, const SPoint& n)
{
	return (PyMod(atan2(p.z - 12, p.x - 8), .785) < .1) ? Rgb(92, 106, 106) : Rgb(150, 162, 154);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CTexture DownTexture(float64 fNum, const SPaint& sColour)
{
	return CTexture([=](float64 u, float64 v)
	{
		if (u > fNum * .94)
		{
			return Rgb(9, 12, 15);
		}
		if (PyMod(u, .9) > .22)
		{
			return Times(sColour, PyGreater(.12, 1 - u / fNum * .95));
		}
		return Times(sColour, PyGreater(.06, .5 - u / fNum * .5));
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBagin(CSolids* pcParts, float64 x, float64 y, const SPaint& sColour = gsBag)
{
	pcParts->Ball(SPoint(x, y, 3.6), 1.2, sColour, FK_Rubbish);
}


//////////////////////////////////////////////////////////////////////////
//
// Lamp posts, with the kerb and the road to the north: a hooded one that leans out over the road from a ribbed steel post, and a concrete one
// with a pair of tubes.
//
//////////////////////////////////////////////////////////////////////////
static void MakeLampPost2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("lamp post 2");
	pcModel->Box(3, 2.6, 0, 5, 4.2, 2.4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .7) < .2) ? Rgb(44, 56, 60) : Rgb(70, 86, 88); }, FK_LampPost);
	AddPole(pcModel, 4, 3.4, 2.4, 19, .4, Rgb(84, 102, 102), FK_LampPost);
	pcModel->Cylinder(2, 4, 3.4, .62, 8, 8.7, gsHazard, FK_LampPost);
	pcModel->Wire(SPoint(4, 3.4, 19), SPoint(4, 2.6, 20.6), Rgb(84, 102, 102), FK_LampPost, 3);
	pcModel->Wire(SPoint(4, 2.6, 20.6), SPoint(4, 1.4, 20.8), Rgb(84, 102, 102), FK_LampPost, 3);
	pcModel->Box(3, 0, 19.8, 5, 2.6, 20.9, Rgb(62, 78, 80), FK_LampPost);
	pcModel->Box(3.2, .2, 19.3, 4.8, 2.3, 19.9, gsWarmlamp, FK_StreetLamp)->Keep();
	pcModel->Box(4.3, 2.9, 4, 5.4, 3.9, 6, Rgb(56, 70, 74), FK_LampPost);
	pcModel->Box(4.6, 3.9, 4.8, 4.9, 4, 5.1, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLampPost3(CModels* pcModels)
{
	const float64	afX[] = {1, 6.1};
	const float64	afX2[] = {1, 6.1};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("lamp post 3");
	pcModel->Box(3.1, 1, 0, 4.9, 2.6, 1.2, gsConcrete, FK_LampPost);
	pcModel->Cone(2, 4, 1.8, .75, .45, 1.2, 17, [](const SPoint& p, const SPoint& n) { return Times(gsConcrete, (PyMod(p.z, 4) > .3) ? 1.15 : .7); }, FK_LampPost);
	pcModel->Box(.8, 1.3, 17, 7.2, 2.3, 17.7, Rgb(78, 92, 92), FK_LampPost);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 1, 15.3, x + .9, 2.6, 17, Rgb(232, 246, 240), FK_StreetLamp)->Keep();
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x - .1, .9, 14.9, x + 1, 2.7, 15.3, Rgb(62, 76, 78), FK_LampPost);
	}
	pcModel->Box(3.3, 2.3, 7, 4.7, 2.7, 10, Rgb(118, 62, 56), FK_Poster);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeBin2(CModels* pcModels, const char* szName)
{
	CModel*	pcModel;

	pcModel = pcModels->Add(szName);
	pcModel->Cylinder(2, 4, 3, 1.35, .3, 3.9, [](const SPoint& p, const SPoint& n) { return (PyMod(atan2(p.y - 3, p.x - 4), .5) < .2) ? Times(gsOutdoorsEnamel, .62) : gsOutdoorsEnamel; }, FK_Bin);
	pcModel->Cone(2, 4, 3, 1.45, .7, 3.9, 5, Rgb(66, 82, 84), FK_Bin);
	pcModel->Box(3.2, 4.1, 3, 4.8, 4.5, 3.7, gsInk);
	pcModel->Cylinder(2, 4, 3, 1.05, 0, .3, gsDark);
	pcModel->Box(3.4, 4.2, 1.6, 4.6, 4.45, 2.3, gsHazard);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeBin3(CModels* pcModels, const char* szName)
{
	const float64	afX[] = {2.6, 5};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add(szName);
	pcModel->Box(2.4, 1.8, .4, 5.6, 4, 4.4, [](const SPoint& p, const SPoint& n)
	{
		if (n.y > .5)
		{
			if (((3.1 < p.z) && (p.z < 4)) && (fabs(PyMod(p.x, 1.6) - .8) < .6))
			{
				return Rgb(20, 26, 30);
			}
			return (p.x < 4) ? Rgb(74, 106, 96) : Rgb(112, 82, 62);
		}
		return Rgb(74, 90, 90);
	}, FK_Bin);
	pcModel->Box(2.2, 1.6, 4.4, 5.8, 4.3, 4.8, Rgb(92, 108, 106), FK_Bin);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 2.4, 0, x + .4, 3.4, .4, gsDark);
	}
	pcModel->Box(6, 4.4, 0, 6.7, 5, .6, Rgb(150, 142, 116));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetBench2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("street bench 2");
	pcModel->Box(.6, 2.2, 0, 1.6, 4.4, 1.9, gsConcrete, FK_SteelGirder);
	pcModel->Box(6.4, 2.2, 0, 7.4, 4.4, 1.9, gsConcrete, FK_SteelGirder);
	pcModel->Box(.4, 2, 1.9, 7.6, 4.6, 2.5, [](const SPoint& p, const SPoint& n) { return (PyMod(p.y, .7) < .2) ? Rgb(62, 78, 82) : Rgb(96, 116, 116); }, FK_Bench);
	pcModel->Box(3.8, 2, 2.5, 4.2, 4.6, 3.6, gsSteel, FK_Bench);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetBench3(CModels* pcModels)
{
	const float64	afX[] = {1.2, 6.3};
	const SPaint	asColours[] = {Rgb(150, 88, 54), Rgb(150, 88, 54), Rgb(70, 82, 84)};
	const SPaint	asColours2[] = {Rgb(170, 102, 62), Rgb(170, 102, 62), Rgb(82, 96, 98)};
	CModel*			pcModel;
	int32			i;
	float64			x;
	SPaint			sColour;

	pcModel = pcModels->Add("street bench 3");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 2.4, 0, x + .5, 4, 1.8, gsDark, FK_SteelGirder);
	}
	for (i = 0; i < 3; i++)
	{
		sColour = asColours[i];
		pcModel->Box(.5 + i * 2.4, 2.2, 1.8, 2.6 + i * 2.4, 4.4, 2.4, sColour, FK_Bench);
	}
	for (i = 0; i < 3; i++)
	{
		sColour = asColours2[i];
		pcModel->Box(.5 + i * 2.4, 2, 2.4, 2.6 + i * 2.4, 2.5, 4.4, sColour, FK_Bench);
	}
	pcModel->Wire(SPoint(.5, 2.4, 1.8), SPoint(7.4, 2.4, 1.8), gsSteel, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBusShelter2(CModels* pcModels)
{
	const float64 afX[] = {.7, 15.3};
	const CTexture cScrawl(ScrawlTexture(Rgb(52, 66, 70), Rgb(196, 204, 178)));
	CModel*	pcModel;
	int32	i;
	float64	x;

	pcModel = pcModels->Add("bus shelter 2", 2);
	pcModel->Box(.4, .5, 0, 15.6, 1.1, 9.6, PaintRibs, FK_BusShelter);
	pcModel->Box(.4, .5, 0, 1, 5.4, 9.6, PaintRibs, FK_BusShelter);
	pcModel->Picture(SPoint(0, 7.6, 9.2), SPoint(16, 7.6, 9.2), SPoint(0, .3, 11), [](float64 u, float64 v) { return Times(Rgb(86, 102, 102), (PyMod(u, 1.4) < .3) ? .75 : 1); }, FK_BusShelter);
	pcModel->Picture(SPoint(0, 7.6, 8.5), SPoint(16, 7.6, 8.5), SPoint(0, 7.6, 9.2), [](float64 u, float64 v) { return ((.15 < v) && (v < .5)) ? gsGlowpink : Rgb(52, 64, 68); })->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		AddPole(pcModel, x, 6.4, 0, 9.2, .3, gsHazard, FK_BusShelter);
	}
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(2 + i * 2, 1.4, 1.9, 3.7 + i * 2, 3.2, 2.5, Rgb(70, 122, 124), FK_Bench);
	}
	pcModel->Box(2, 1.8, 0, 9.7, 2.4, .5, gsDark);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(2.6 + i * 2, 1.8, .5, 3 + i * 2, 2.4, 1.9, gsDark);
	}
	pcModel->Box(11, 1.1, 2.4, 14.6, 1.6, 7.6, [=](const SPoint& p, const SPoint& n)
	{
		if (PyLesser(PyLesser(PyLesser(p.x - 11, 14.6 - p.x), p.z - 2.4), 7.6 - p.z) < .3)
		{
			return Rgb(40, 52, 56);
		}
		return (p.z > 5.6) ? Rgb(236, 214, 150) : cScrawl.Get(p.x, p.z);
	}, FK_BacklitSignBox)->Keep();
	pcModel->Box(3, 1.2, 8, 10, 1.7, 8.5, Rgb(232, 246, 236), FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// Food from a steel trailer with its side let down.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFoodStall2(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{3, gsRed2}, {4.4, Rgb(196, 160, 70)}, {8.6, gsBone}};
	const float64 afX[] = {6, 8.6};
	const float64 afX2[] = {6, 8.6};
	const CTexture cScrawl(ScrawlTexture(Rgb(236, 214, 160), Rgb(42, 56, 60), 4));
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("food stall 2", 2);
	pcModel->Box(.8, .8, 1.6, 14.6, 4.8, 9.4, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((2 < p.x) && (p.x < 10.6)) && ((4.4 < p.z) && (p.z < 8.4)))
		{
			return Open();
		}
		return (PyMod((fabs(n.y) > .5) ? p.x : p.y, 1) < .25) ? Rgb(64, 78, 82) : Rgb(120, 136, 134);
	}, FK_Counter);
	pcModel->Box(1.4, 1, 4, 11, 1.4, 8.8, [](const SPoint& p, const SPoint& n) { return (p.z > 6.4) ? Rgb(255, 206, 120) : Rgb(188, 122, 68); })->Keep();
	pcModel->Box(1.8, 4.8, 3.8, 10.8, 6.2, 4.3, gsOutdoorsChrome, FK_Counter);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, 5.4, .45, 4.3, 5, sColour);
	}
	pcModel->Picture(SPoint(1.8, 7.8, 8.2), SPoint(10.8, 7.8, 8.2), SPoint(1.8, 4.8, 8.8), [](float64 u, float64 v) { return (PyMod(u, 2) < 1) ? Rgb(150, 74, 58) : Rgb(150, 156, 138); }, FK_PatchedSheet);
	pcModel->Box(1.4, .9, 9.4, 14, 1.6, 11.6, Rgb(50, 60, 64), FK_BacklitSignBox);
	AddPanel(pcModel, 2.2, 9.7, 11, 1.7, 1.65, LettersTexture("fdbe", gsGlowcyan, 11, 1.7, .4), true);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(1, x, 1.1, 1.1, 1, 1.8, gsTyre, FK_Wheel);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Cylinder(1, x, 1.1, 1.1, 4.2, 4.95, gsTyre, FK_Wheel);
	}
	pcModel->Box(1.4, 4, 0, 1.8, 4.4, 1.6, gsDark);
	pcModel->Box(11.4, 4.8, 3.4, 13.8, 5, 8, [=](const SPoint& p, const SPoint& n) { return cScrawl.Get(p.x, p.z); })->Keep();
	pcModel->Cylinder(2, 12.6, 2.6, .7, 9.4, 11.4, gsSteel, FK_SteamPipe);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeVendingMachine2(CModels* pcModels)
{
	const SPaint	asColours[] = {gsGlowamber, gsGlowamber, Rgb(90, 60, 40), gsGlowamber};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("vending machine 2");
	pcModel->TakeCellsOf(pcModels->Get("vending machine"));
	pcModel->Box(1.2, .6, 0, 6.8, 4.4, 9, [](const SPoint& p, const SPoint& n) { return (fabs(n.z) < .5) ? Rgb(138, 58, 52) : Rgb(160, 78, 66); }, FK_VendingMachine);
	pcModel->Box(1.7, 4.4, 5.4, 6.3, 4.7, 8.6, Rgb(255, 232, 180), FK_VendingMachine)->Keep();
	AddPanel(pcModel, 2, 6, 4, 2, 4.75, LettersTexture("ca", Rgb(196, 62, 58), 4, 2, .4), true);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(1.9 + i * 1.1, 4.4, 4.2, 2.7 + i * 1.1, 4.6, 4.7, asColours[i])->Keep();
	}
	pcModel->Box(2, 4.4, 1, 6, 4.55, 2.2, gsInk);
	pcModel->Box(1.6, 4.4, 2.8, 6.4, 4.55, 3.1, gsOutdoorsChrome);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeVendingMachine3(CModels* pcModels)
{
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	int32			j;

	cRandom.Init(12);
	pcModel = pcModels->Add("vending machine 3");
	pcModel->TakeCellsOf(pcModels->Get("vending machine"));
	pcModel->Box(1, .6, 0, 7, 4.6, 8.6, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.z, 2) < .2)) ? Rgb(40, 50, 56) : gsIndoorsGun; }, FK_VendingMachine);
	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 4; j++)
		{
			pcModel->Box(1.5 + i * 1.3, 4.6, 2.4 + j * 1.5, 2.5 + i * 1.3, 4.8, 3.6 + j * 1.5, Choice(&cRandom, SPaints(Rgb(86, 190, 170), Rgb(60, 120, 122), Rgb(190, 150, 80), Rgb(44, 74, 82))))->Keep();
		}
	}
	pcModel->Box(5.5, 4.6, 3, 6.7, 4.9, 7.6, Rgb(92, 108, 108));
	pcModel->Box(5.7, 4.9, 6.2, 6.5, 5, 7, gsLime)->Keep();
	AddKnobs(pcModel, 5.6, 6.6, 5, 4.9, 2);
	pcModel->Box(1.4, 4.6, .6, 5, 4.75, 1.7, gsInk);
	pcModel->Box(1, 4.6, 8.1, 7, 4.8, 8.5, gsGlowcyan)->Keep();
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSkip2(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 q; SPaint sColour;}	asRows[] =
	{
		{2.2, 2.6, 1.1, Rgb(96, 104, 100)},
		{4.2, 3.8, 1.4, Rgb(70, 80, 82)},
		{5.8, 2.6, 1, Rgb(120, 116, 98)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	q;
	SPaint	sColour;

	pcModel = pcModels->Add("skip 2");
	pcModel->Quad(SPoint(.3, 6.4, 5), SPoint(7.7, 6.4, 5), SPoint(1.4, 6.4, .4), Rgb(112, 88, 54));
	pcModel->Box(1, 1.2, .3, 7, 6.2, 4.4, [](const SPoint& p, const SPoint& n) { return (PyMod((fabs(n.y) > .5) ? p.x : p.y, 1.7) < .3) ? Times(gsHazard, .55) : Times(gsHazard, .78); }, FK_Bin);
	pcModel->Box(.6, .8, 4.2, 7.4, 6.6, 4.8, Times(gsHazard, .95), FK_Bin);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		q = asRows[i].q;
		sColour = asRows[i].sColour;
		pcModel->Ball(SPoint(x, y, 4.9), q, sColour, FK_Rubbish);
	}
	pcModel->Box(2.6, 1.6, 5, 3.1, 5.4, 6.6, Rgb(84, 100, 98));
	pcModel->Wire(SPoint(5, 2, 5), SPoint(6.6, 5.6, 7.6), gsCopper, FK_Rubbish, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBagPile2(CModels* pcModels)
{
	const SPaint	asColours[] = {gsRed2, gsTeal, gsCopper};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;

	pcModel = pcModels->Add("bag pile 2", 1, 1, 1);
	pcModel->TakeCellsOf(pcModels->Get("bag pile"));
	AddBag(pcModel, 2, 2.4, 1.6, Rgb(58, 68, 72));
	AddBag(pcModel, 4.4, 2.2, 1.9, Rgb(32, 40, 44));
	pcModel->Box(5.4, .8, 0, 7.4, 2.8, 2.6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((5.7 < p.x) && (p.x < 7.1)) && ((.6 < p.z) && (p.z < 2.2)))
		{
			return Rgb(26, 34, 38);
		}
		return Rgb(112, 110, 96);
	}, FK_CRTTelevision);
	pcModel->Box(1, 4.2, 0, 3.6, 5.8, 1.3, Rgb(110, 100, 80), FK_CardboardBox);
	pcModel->Box(1.4, 4.3, 1.3, 3.2, 5.5, 2.1, Rgb(92, 86, 70), FK_CardboardBox);
	AddBag(pcModel, 5.2, 4.7, 1.4, Rgb(46, 54, 58));
	for (i = 0; i < 3; i++)
	{
		sColour = asColours[i];
		pcModel->ThinWire(SPoint(3.8, 5.6, .2), SPoint(4.6 + i * .3, 6.6, .1), sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a street has all along it instead of the first.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDesigns(CModels* pcModels)
{
	MakeLampPost2(pcModels);
	MakeLampPost3(pcModels);
	MakeBin2(pcModels, "bin 2");
	MakeBin3(pcModels, "bin 3");
	MakeStreetBench2(pcModels);
	MakeStreetBench3(pcModels);
	MakeBusShelter2(pcModels);
	MakeFoodStall2(pcModels);
	MakeVendingMachine2(pcModels);
	MakeVendingMachine3(pcModels);
	MakeSkip2(pcModels);
	MakeBagPile2(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDeliveryCart(CModels* pcModels)
{
	const float64	afY[] = {2.2, 4.8};
	CModel*			pcModel;
	int32			i;
	float64			y;

	pcModel = pcModels->Add("delivery cart");
	AddWheels(pcModel, 1.8, 2, 6, 5, .7, .5);
	pcModel->Box(1, 1.6, 1.4, 6.6, 5.4, 1.9, gsSteel, FK_SteelGirder);
	pcModel->Box(1.2, 1.8, 1.9, 4, 5, 4.4, Rgb(118, 104, 78), FK_CardboardBox);
	pcModel->Box(4.1, 1.9, 1.9, 6.3, 4.4, 3.6, Rgb(74, 98, 104), FK_CardboardBox);
	pcModel->Box(1.6, 2, 4.4, 3.4, 4, 5.8, Rgb(96, 106, 102), FK_CardboardBox);
	pcModel->Box(2.4, 1.75, 1.9, 2.8, 5.05, 4.45, gsHazard);
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		pcModel->Wire(SPoint(6.6, y, 1.6), SPoint(7.5, y, 5), gsPale, FK_SteelGirder, 2);
	}
	pcModel->Wire(SPoint(7.5, 2.2, 5), SPoint(7.5, 4.8, 5), gsPale, FK_SteelGirder, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBurntCar(CModels* pcModels)
{
	const float64	afX[] = {1.2, 6.4};
	const float64	afY[] = {3.8, 6.6, 9.6};
	const float64	afX2[] = {.6, 6.6};
	const float64	afY2[] = {3.4, 12.6};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("burnt car", 1, 2);
	pcModel->Box(.8, .8, .5, 7.2, 15.2, 3.3, [=](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (p.y > 10.4) && (sin(p.x * 2 + p.y) > .6)) ? Rgb(92, 66, 52) : PaintBurnt(p, n); }, FK_CarBody);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 3; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 3.3, x + .4, y + .4, 5.2, Rgb(30, 32, 34), FK_CarBody);
		}
	}
	pcModel->Box(1.2, 3.8, 5, 6.8, 10, 5.4, PaintBurnt, FK_CarBody);
	pcModel->Box(1.7, 4.4, 3.3, 6.3, 5.4, 4.7, Rgb(24, 26, 28));
	pcModel->Box(1.7, 8, 3.3, 3.6, 8.6, 4.5, Rgb(24, 26, 28));
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		for (j = 0; j < 2; j++)
		{
			y = afY2[j];
			pcModel->Cylinder(0, y, .7, .9, x, x + .8, Rgb(70, 74, 74), FK_Wheel);
		}
	}
	pcModel->Quad(SPoint(1, 10.4, 3.4), SPoint(7, 10.4, 3.4), SPoint(1, 14.6, 5), Rgb(44, 42, 42), FK_CarBody);
}


//////////////////////////////////////////////////////////////////////////
//
// A boxy saloon of the 70s, without its wheels.
//
//////////////////////////////////////////////////////////////////////////
static void AddCar(CSolids* pcParts, const SPaint& sBody, const SPaint& sGlass, float64 z = 1)
{
	pcParts->Box(.8, .8, z, 7.2, 15.2, z + 2.9, [=](const SPoint& p, const SPoint& n)
	{
		if ((fabs(n.x) > .5) && ((fabs(p.y - 5.2) < .12) || (fabs(p.y - 9) < .12)))
		{
			return Times(sBody, .6);
		}
		return (p.z > z + 2.3) ? Times(sBody, 1.15) : sBody;
	}, FK_CarBody);
	pcParts->Box(1.2, 3.6, z + 2.9, 6.8, 10, z + 4.9, [=](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Times(sBody, 1.05);
		}
		return (((fabs(p.y - 6.6) < .25) && (fabs(n.x) > .5)) || (p.z > z + 4.6)) ? Times(sBody, .8) : sGlass;
	}, FK_CarBody);
	pcParts->Box(.7, 15, z + .2, 7.3, 15.6, z + 1, Times(gsOutdoorsChrome, .7), FK_CarBody);
	pcParts->Box(.7, .4, z + .2, 7.3, 1, z + 1, Times(gsOutdoorsChrome, .7), FK_CarBody);
}


//////////////////////////////////////////////////////////////////////////
//
// A boxy saloon of the 70s with its wheels gone.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCarOnBlocks(CModels* pcModels)
{
	CModel*	pcModel;
	float64	x;
	float64	y;
	int32	i;

	pcModel = pcModels->Add("car on blocks", 1, 2, 4);
	AddCar(pcModel, Rgb(92, 112, 104), Rgb(30, 40, 46), 1.6);
	for (i = 0; i < 4; i++)
	{
		x = (i / 2 == 0) ? 1 : 5.6;
		y = (i % 2 == 0) ? 2.6 : 11.8;
		pcModel->Box(x, y, 0, x + 1.4, y + 1.8, 1.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .8) < .2) ? Times(gsConcrete, .7) : gsConcrete; }, FK_CinderBlock);
	}
	pcModel->Box(1.6, 11, 4.5, 6.4, 14.4, 4.7, Rgb(24, 30, 34));
	AddPanel(pcModel, 1.4, 2.6, 5.2, .8, 15.25, [](float64 u, float64 v) { return ((1 < u) && (u < 4.2)) ? Rgb(62, 72, 74) : Rgb(112, 118, 104); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoveredCar(CModels* pcModels)
{
	const float64	afX[] = {.8, 6.5};
	const float64	afY[] = {2.8, 12};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("covered car", 1, 2);
	pcModel->Box(.6, .6, .3, 7.4, 15.4, 3.6, PaintSheet, FK_PatchedSheet);
	pcModel->Box(1, 3.4, 3.6, 7, 10.4, 5.6, PaintSheet, FK_PatchedSheet);
	pcModel->Picture(SPoint(1, 10.4, 5.6), SPoint(7, 10.4, 5.6), SPoint(1, 12.4, 3.6), DrawSheetUv, FK_PatchedSheet);
	pcModel->Picture(SPoint(1, 3.4, 5.6), SPoint(7, 3.4, 5.6), SPoint(1, 1.6, 3.6), DrawSheetUv, FK_PatchedSheet);
	pcModel->Wire(SPoint(.5, 6.8, 2), SPoint(7.5, 6.8, 5.7), Rgb(170, 146, 88), FK_Air, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 0, x + .7, y + 1.2, .3, gsTyre);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeClampedVan(CModels* pcModels)
{
	const float64	afX[] = {.4, 6.5};
	const float64	afY[] = {3.2, 12.4};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("clamped van", 1, 2);
	pcModel->Box(.7, .5, 1, 7.3, 12.6, 8, PaintVan, FK_CarBody);
	pcModel->Box(.7, 12.6, 1, 7.3, 15.4, 4.4, PaintVan, FK_CarBody);
	pcModel->Quad(SPoint(.9, 15, 4.4), SPoint(7.1, 15, 4.4), SPoint(.9, 12.6, 8), Rgb(40, 54, 60), FK_Windscreen);
	pcModel->Quad(SPoint(7.31, 12.4, 4.6), SPoint(7.31, 9.6, 4.6), SPoint(7.31, 12.4, 7.2), Rgb(40, 54, 60));
	pcModel->Picture(SPoint(7.32, 8.6, 3.6), SPoint(7.32, 2, 3.6), SPoint(7.32, 8.6, 6.8), LettersTexture("bad", Rgb(176, 104, 66), 6.6, 3.2, .4));
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			AddRoadWheel(pcModel, x, y);
		}
	}
	pcModel->Box(6.6, 11.2, .2, 8, 13.6, 2.4, Rgb(236, 188, 60), FK_Wheel);
	pcModel->Box(7.4, 12, 2.4, 7.9, 12.8, 3.3, Rgb(236, 188, 60));
	AddPanel(pcModel, 2, 5, 3, 1.4, 15.02, ScrawlTexture(Rgb(60, 50, 40), Rgb(238, 214, 120), 3), true);
}


//////////////////////////////////////////////////////////////////////////
//
// Two game cells long, with the bonnet to the south.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDeadVehicles(CModels* pcModels)
{
	MakeBurntCar(pcModels);
	MakeCarOnBlocks(pcModels);
	MakeCoveredCar(pcModels);
	MakeClampedVan(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCableDrum(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("cable drum");
	pcModel->Cylinder(0, 3.4, 3.2, 3.2, 1.4, 2, [](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.x) > .5)
		{
			return (PyMod(atan2(p.y - 3.4, p.z - 3.2), .52) > .1) ? Rgb(110, 108, 88) : Rgb(62, 66, 60);
		}
		return Rgb(84, 84, 72);
	}, FK_CableBundle);
	pcModel->Cylinder(0, 3.4, 3.2, 3.2, 6, 6.6, [](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.x) > .5)
		{
			if (PyHypot(p.y - 3.4, p.z - 3.2) < .7)
			{
				return Rgb(112, 126, 124);
			}
			return (PyMod(atan2(p.y - 3.4, p.z - 3.2), .52) > .1) ? Rgb(110, 108, 88) : Rgb(62, 66, 60);
		}
		return Rgb(84, 84, 72);
	}, FK_CableBundle);
	pcModel->Cylinder(0, 3.4, 3.2, 2.3, 2, 6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .5) < .24) ? Rgb(22, 28, 32) : Rgb(46, 56, 60); }, FK_CableBundle);
	pcModel->Wire(SPoint(4, 5.7, 3), SPoint(5.4, 7.4, .1), Rgb(46, 56, 60), FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLightMast(CModels* pcModels)
{
	const float64	afX[] = {2.2, 5.6};
	const float64	afX2[] = {1.6, 4};
	const int32		aiZ[] = {16, 18};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	int32			z;

	pcModel = pcModels->Add("light mast");
	pcModel->Box(1, 1.4, 1, 6.6, 4.8, 4.2, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && ((1.6 < p.x) && (p.x < 4.2)) && (PyMod(p.z, .6) < .3)) ? Rgb(36, 46, 50) : gsHazard; }, FK_Generator);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		AddWheel(pcModel, x, 5, .9, .6);
	}
	pcModel->Box(4.8, 4.8, 2, 6.2, 5, 3.6, gsIndoorsGun);
	pcModel->Box(5, 5, 3, 5.3, 5.1, 3.3, gsGreen)->Keep();
	AddPole(pcModel, 3.8, 2.6, 4.2, 17, .3, gsSteel);
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		for (j = 0; j < 2; j++)
		{
			z = aiZ[j];
			pcModel->Box(x, 2.2, z, x + 2, 3.4, z + 1.5, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? Rgb(255, 246, 206) : Rgb(66, 78, 80); }, FK_Searchlight)->Keep();
		}
	}
	pcModel->ThinWire(SPoint(3.8, 2.8, 15), SPoint(3.8, 2.8, 5), gsInk);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetFan(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("street fan");
	pcModel->Box(1, 1, 0, 7, 4.4, 1, gsDark, FK_VentGrille);
	pcModel->Box(.8, 1.2, 1, 7.2, 4.2, 7.4, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyHypot(p.x - 4, p.z - 4.2) < 2.7)) ? Open() : gsOutdoorsEnamel; }, FK_VentGrille);
	pcModel->Cylinder(1, 4, 4.2, 2.7, 3.2, 3.5, [](const SPoint& p, const SPoint& n)
	{
		if (PyHypot(p.x - 4, p.z - 4.2) < .6)
		{
			return gsPale;
		}
		if (PyMod(atan2(p.z - 4.2, p.x - 4) + PyHypot(p.x - 4, p.z - 4.2) * .3, 1.257) < .7)
		{
			return Rgb(104, 122, 122);
		}
		return Rgb(22, 30, 34);
	});
	pcModel->ThinWire(SPoint(1.4, 4.3, 4.2), SPoint(6.6, 4.3, 4.2), gsOutdoorsChrome);
	pcModel->ThinWire(SPoint(4, 4.3, 1.6), SPoint(4, 4.3, 6.8), gsOutdoorsChrome);
	pcModel->Box(6.2, 4.2, 6.6, 6.7, 4.4, 7, gsRed)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSitePump(CModels* pcModels)
{
	const float64 afX[] = {2, 4.6};
	const struct {SPoint sA; SPoint sB;}	asRows[] =
	{
		{SPoint(6.2, 4, 1.8), SPoint(6.6, 5.4, .4)},
		{SPoint(6.6, 5.4, .4), SPoint(4.6, 6.8, .3)},
		{SPoint(4.6, 6.8, .3), SPoint(2.4, 6, .3)},
		{SPoint(2.4, 6, .3), SPoint(.6, 7.4, .3)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPoint	sA;
	SPoint	sB;

	pcModel = pcModels->Add("site pump");
	pcModel->Box(1, 1.4, .8, 5.4, 4.2, 3.6, [](const SPoint& p, const SPoint& n) { return (p.z > 1.4) ? Rgb(110, 66, 52) : gsDark; }, FK_Generator);
	pcModel->Cylinder(0, 2.8, 2.2, 1.3, 5.4, 6.8, Rgb(72, 98, 102), FK_ValveWheel);
	pcModel->Cylinder(2, 6.2, 2.8, .5, 3.4, 4.6, gsSteel);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		AddWheel(pcModel, x, 4.4, .8, .5);
	}
	pcModel->Cylinder(2, 2.2, 2.4, .3, 3.6, 5.2, gsSteel, FK_SteamPipe);
	for (i = 0; i < 4; i++)
	{
		sA = asRows[i].sA;
		sB = asRows[i].sB;
		pcModel->Wire(sA, sB, Rgb(62, 96, 100), FK_Conduit, 3);
	}
	pcModel->Quad(SPoint(.3, 6.6, .06), SPoint(3, 6.6, .06), SPoint(.3, 7.9, .06), Rgb(44, 70, 78));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSteamBridge(CModels* pcModels)
{
	const float64	afX[] = {.4, 14.2};
	const float64	afX2[] = {1.1, 14.9};
	const float64	afY[] = {2.8, 5.2};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("steam bridge", 2, 1, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 2.6, 0, x + 1.4, 5.4, .7, gsConcrete, FK_Concrete);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Wire(SPoint(x, y, .7), SPoint(x, 4, 13), gsSteel, FK_SteelGirder, 2);
		}
	}
	pcModel->Cylinder(0, 3.2, 14, .95, 0, 16, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 4) < .4) ? gsPale : Rgb(104, 118, 114); }, FK_SteamPipe);
	pcModel->Cylinder(0, 4.9, 13.8, .7, 0, 16, [](const SPoint& p, const SPoint& n) { return Times(gsCopper, (PyMod(p.x, 5) < .4) ? 1.3 : .9); }, FK_SteamPipe);
	pcModel->Cylinder(1, 8, 15.6, .8, 3, 3.4, gsRed2, FK_ValveWheel);
	pcModel->Wire(SPoint(8, 3.2, 14.6), SPoint(8, 3.2, 15.6), gsSteel, FK_Air, 2);
	pcModel->Box(10.6, 5.6, 12.6, 12, 5.8, 14, gsHazard);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetMachines(CModels* pcModels)
{
	MakeCableDrum(pcModels);
	MakeLightMast(pcModels);
	MakeStreetFan(pcModels);
	MakeSitePump(pcModels);
	MakeSteamBridge(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoadSign(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("road sign");
	AddPost(pcModel, 12);
	pcModel->Picture(SPoint(1.6, 1.85, 8), SPoint(6.4, 1.85, 8), SPoint(1.6, 1.85, 12.2), DrawTriangle, FK_TrafficStopSign);
	pcModel->Picture(SPoint(2, 1.85, 6.2), SPoint(6, 1.85, 6.2), SPoint(2, 1.85, 7.6), ScrawlTexture(Rgb(40, 48, 52), Rgb(218, 210, 178), 5));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoadSign2(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("road sign 2");
	AddPost(pcModel, 12);
	pcModel->Picture(SPoint(1.8, 1.85, 7.8), SPoint(6.2, 1.85, 7.8), SPoint(1.8, 1.85, 12.2), DrawDisc, FK_TrafficStopSign);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoadSign3(CModels* pcModels)
{
	const CTexture cScrawl(ScrawlTexture(Rgb(36, 42, 46), gsHazard, 9));
	CModel*	pcModel;

	pcModel = pcModels->Add("road sign 3");
	AddPost(pcModel, 10);
	pcModel->Box(.8, 1.6, 8, 7.2, 2, 11, [](const SPoint& p, const SPoint& n)
	{
		if (n.y > .5)
		{
			if ((((1.4 < p.x) && (p.x < 5)) && ((9.2 < p.z) && (p.z < 9.8))) || ((fabs(p.x - 6.2) + fabs(p.z - 9.5) * 1 < 1.1 - PyGreater(0, p.x - 6.4)) && (p.x > 4.8)))
			{
				return Rgb(224, 218, 186);
			}
			return Rgb(58, 98, 92);
		}
		return gsSteel;
	}, FK_TrafficStopSign);
	pcModel->Box(1.2, 1.6, 6, 6.8, 2, 7.6, [=](const SPoint& p, const SPoint& n) { return (n.y > .5) ? cScrawl.Get(p.x, p.z) : gsSteel; }, FK_TrafficStopSign);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNamePost(CModels* pcModels)
{
	const CTexture cScrawl(ScrawlTexture(Rgb(230, 224, 190), Rgb(46, 68, 76), 7, .9));
	CModel*	pcModel;

	pcModel = pcModels->Add("name post");
	AddPost(pcModel, 11);
	pcModel->Box(.6, 1.2, 9, 7.4, 1.8, 10.4, [=](const SPoint& p, const SPoint& n) { return (n.y > .5) ? cScrawl.Get(p.x, p.z - 9) : Rgb(46, 68, 76); }, FK_StreetNameSign);
	pcModel->Box(3.7, 0, 7.4, 4.3, 6.4, 8.6, Rgb(46, 68, 76), FK_StreetNameSign);
	pcModel->Ball(SPoint(4, 1.5, 11.3), .5, Rgb(250, 214, 136), FK_StreetLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTotem(CModels* pcModels, const char* szName, const SPaint& sColour, const char* const* aszLetters, const SPaint& sBack)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add(szName);
	pcModel->Box(1.8, .8, 0, 6.2, 3.4, .8, gsConcrete, FK_Concrete);
	pcModel->Box(2.2, 1.2, .8, 5.8, 3, 17, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 4) < .2) ? Times(sBack, .7) : sBack; }, FK_NeonSign);
	for (i = 0; i < 4; i++)
	{
		AddPanel(pcModel, 2.5, 1.6 + i * 3.8, 3, 3.2, 3.05, LettersTexture(aszLetters[i], sColour, 3, 3.2, .4), true);
	}
	pcModel->Box(1.9, 2.8, .9, 1.9 + .3, 3.2, 17.3, sColour, FK_NeonTube)->Keep();
	pcModel->Box(5.8, 2.8, .9, 5.8 + .3, 3.2, 17.3, sColour, FK_NeonTube)->Keep();
	pcModel->Box(1.9, 2.8, 17, 6.1, 3.2, 17.4, sColour, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNeonTotems(CModels* pcModels)
{
	const char* const	aszFirst[] = {"d", "a", "b", "e"};
	const char* const	aszSecond[] = {"f", "c", "a", "d"};

	MakeTotem(pcModels, "neon totem", gsGlowpink, aszFirst, Rgb(42, 50, 58));
	MakeTotem(pcModels, "neon totem 2", gsGlowcyan, aszSecond, Rgb(40, 48, 50));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSandwichBoard(CModels* pcModels)
{
	const CTexture cScrawl(ScrawlTexture(Rgb(226, 216, 170), Rgb(34, 46, 50), 2, .7));
	CModel*	pcModel;

	pcModel = pcModels->Add("sandwich board");
	pcModel->Picture(SPoint(2, 4.6, 0), SPoint(6, 4.6, 0), SPoint(2, 3.4, 5), [=](float64 u, float64 v)
	{
		if ((u < .3) || (u > 3.7) || (v < .6) || (v > 4.8))
		{
			return Rgb(110, 118, 110);
		}
		return (v > 3.7) ? Rgb(226, 120, 84) : cScrawl.Get(u, v);
	}, FK_Poster);
	pcModel->Quad(SPoint(2, 1.8, 0), SPoint(6, 1.8, 0), SPoint(2, 3.2, 5), Rgb(62, 74, 76), FK_Poster);
	pcModel->ThinWire(SPoint(2.2, 2.6, 2.4), SPoint(2.2, 4, 2.4), gsSteel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMapStand(CModels* pcModels)
{
	const int32	aiX[] = {1, 7};
	CModel*		pcModel;
	int32		i;
	int32		x;

	pcModel = pcModels->Add("map stand");
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		AddPole(pcModel, x, 1.8, 0, 9.4, .3, gsSteel);
	}
	pcModel->Box(.8, 1.4, 3, 7.2, 2, 8.6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y < .5) || (PyLesser(PyLesser(PyLesser(p.x - .8, 7.2 - p.x), p.z - 3), 8.6 - p.z) < .35))
		{
			return Rgb(54, 68, 72);
		}
		if (PyHypot(p.x - 4.6, p.z - 5.4) < .35)
		{
			return Rgb(232, 110, 74);
		}
		if (fabs(p.z - 4.6 - p.x * .25) < .22)
		{
			return Rgb(96, 168, 180);
		}
		return ((PyMod(p.x, 1.3) < .24) || (PyMod(p.z, 1.1) < .24)) ? Rgb(112, 124, 104) : Rgb(206, 212, 180);
	}, FK_BacklitSignBox)->Keep();
	pcModel->Box(.6, 1.2, 9.2, 7.4, 3, 9.7, Rgb(70, 86, 88), FK_CorrugatedSteel);
	pcModel->Box(1.4, 2.4, 8.9, 6.6, 2.7, 9.2, gsWarmlamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNewsTicker(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("news ticker");
	pcModel->Box(2.8, .8, 0, 5.2, 3, 1.4, gsDark, FK_Pole);
	pcModel->Box(3.4, 1.4, 1.4, 4.6, 2.4, 10, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 2) < .3) ? Times(gsIndoorsGun, .8) : gsIndoorsGun; }, FK_Pole);
	pcModel->Box(0, .9, 10, 8, 2.9, 13.4, Rgb(44, 54, 58), FK_DotBulbScrollingSign);
	AddPanel(pcModel, .4, 10.4, 7.2, 2.6, 2.95, [](float64 u, float64 v)
	{
		if ((sin(u * 5.1) + sin(u * 2.3 + (int32)(v / .5) * 1.9) > .3) && ((.5 < v) && (v < 2.1)))
		{
			return gsGlowamber;
		}
		return Rgb(54, 38, 26);
	}, true);
	pcModel->Cylinder(1, 4, 8.4, .7, 2.4, 3, gsOutdoorsChrome, FK_LoudspeakerHorn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSigns(CModels* pcModels)
{
	MakeRoadSign(pcModels);
	MakeRoadSign2(pcModels);
	MakeRoadSign3(pcModels);
	MakeNamePost(pcModels);
	MakeNeonTotems(pcModels);
	MakeSandwichBoard(pcModels);
	MakeMapStand(pcModels);
	MakeNewsTicker(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCones(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("cones");
	AddCone(pcModel, 1.6, 1.8);
	AddCone(pcModel, 6.2, 2.2);
	pcModel->Cylinder(1, 3.8, .6, .6, 4.6, 7, [](const SPoint& p, const SPoint& n) { return ((5.4 < p.y) && (p.y < 6)) ? Rgb(232, 220, 190) : Rgb(214, 106, 60); }, FK_Bollard);
	pcModel->Picture(SPoint(1.6, 1.8, 2.1), SPoint(6.2, 2.2, 2.1), SPoint(1.6, 1.8, 2.5), [](float64 u, float64 v) { return (PyMod(u, 1) < .5) ? Rgb(220, 176, 70) : Rgb(34, 38, 42); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLadderHole(CModels* pcModels)
{
	const int32		aiX[] = {3, 5};
	const float64	afX[] = {.8, 7.2};
	const float64	afY[] = {.8, 7.2};
	const float64	afZ[] = {2.4, 4.2};
	CModel*			pcModel;
	int32			i;
	int32			x;
	float64			x2;
	int32			j;
	float64			y;
	float64			z;
	SPoint			sA;
	SPoint			sB;

	pcModel = pcModels->Add("ladder hole");
	pcModel->Box(.4, .4, 0, 7.6, 7.6, .3, Rgb(74, 80, 78), FK_CableTrenchCover);
	pcModel->Picture(SPoint(1.4, 1.4, .32), SPoint(6.6, 1.4, .32), SPoint(1.4, 6.6, .32), [](float64 u, float64 v) { return (((.5 < u) && (u < 4.7)) && ((.5 < v) && (v < 4.7))) ? Rgb(8, 11, 13) : Rgb(56, 62, 62); });
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		pcModel->Wire(SPoint(x, 2.6, .3), SPoint(x, 1.7, 5.4), gsHazard, FK_LadderRung, 2);
	}
	for (i = 0; i < 4; i++)
	{
		pcModel->Wire(SPoint(3, 2.5 - i * .2, .9 + i * 1.1), SPoint(5, 2.5 - i * .2, .9 + i * 1.1), gsHazard, FK_LadderRung);
	}
	for (i = 0; i < 2; i++)
	{
		x2 = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			AddPole(pcModel, x2, y, 0, 4.4, .22, gsPale, FK_Railing);
		}
	}
	for (i = 0; i < 2; i++)
	{
		z = afZ[i];
		const struct {SPoint sA; SPoint sB;}	asRows[] =
		{
			{SPoint(.8, .8, z), SPoint(7.2, .8, z)},
			{SPoint(.8, .8, z), SPoint(.8, 7.2, z)},
			{SPoint(7.2, .8, z), SPoint(7.2, 7.2, z)},
		};

		for (j = 0; j < 3; j++)
		{
			sA = asRows[j].sA;
			sB = asRows[j].sB;
			pcModel->Wire(sA, sB, Rgb(206, 90, 62), FK_Railing, 2);
		}
	}
	AddLamp(pcModel, .8, 7.2, 4.8, .5, gsAmber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCementMixer(CModels* pcModels)
{
	const float64 afX[] = {1.6, 5.4};
	const struct {SPoint sA; SPoint sB;}	asRows[] =
	{
		{SPoint(1.4, 1.6, 0), SPoint(2, 3.2, 3.4)},
		{SPoint(5.6, 1.6, 0), SPoint(5, 3.2, 3.4)},
		{SPoint(1.6, 4.8, .9), SPoint(2, 3.2, 3.4)},
		{SPoint(5.4, 4.8, .9), SPoint(5, 3.2, 3.4)},
		{SPoint(1.6, 4.8, .9), SPoint(5.4, 4.8, .9)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPoint	sA;
	SPoint	sB;

	pcModel = pcModels->Add("cement mixer");
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		AddWheel(pcModel, x, 4.8, .9, .5);
	}
	for (i = 0; i < 5; i++)
	{
		sA = asRows[i].sA;
		sB = asRows[i].sB;
		pcModel->Wire(sA, sB, gsHazard, FK_SteelGirder, 2);
	}
	pcModel->Cone(1, 3.5, 4.6, 1.7, 2, 1.2, 3.4, Rgb(116, 128, 122), FK_Generator);
	pcModel->Cone(1, 3.5, 4.6, 2, 1.1, 3.4, 5.4, [](const SPoint& p, const SPoint& n) { return (n.y > .7) ? Rgb(18, 22, 26) : Rgb(142, 152, 142); }, FK_Generator);
	pcModel->Box(5.7, 2, 2.4, 7, 3.8, 4.2, Rgb(64, 84, 88), FK_Generator);
	pcModel->Box(.6, 6, 0, 3, 7.4, .8, Rgb(112, 116, 104), FK_CardboardBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeScaffolding(CModels* pcModels)
{
	const float64 afX[] = {.6, 8, 15.4};
	const float64 afY[] = {.7, 5};
	const int32 aiZ[] = {8, 16};
	const struct {float64 x; int32 z;}	asRows[] = {{.6, 1}, {8, 9}};
	const int32 aiZ2[] = {11, 13, 19};
	const int32 aiI[] = {0, 1};
	CModel*	pcModel;
	int32	i;
	float64	x;
	int32	j;
	float64	y;
	int32	z;

	pcModel = pcModels->Add("scaffolding", 2);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			AddPole(pcModel, x, y, 0, 21, .25, gsPale, FK_SteelGirder);
		}
	}
	for (i = 0; i < 2; i++)
	{
		z = aiZ[i];
		pcModel->Box(.2, .5, z, 15.8, 5.2, z + .5, [](const SPoint& p, const SPoint& n) { return (PyMod(p.y, 1.2) < .15) ? Rgb(74, 80, 74) : Rgb(112, 112, 94); }, FK_CatwalkGrating);
	}
	for (i = 0; i < 2; i++)
	{
		x = asRows[i].x;
		z = asRows[i].z;
		pcModel->Wire(SPoint(x, 5.1, z), SPoint(x + 7.4, 5.1, z + 7), gsHazard, FK_SteelGirder, 2);
	}
	for (i = 0; i < 3; i++)
	{
		z = aiZ2[i];
		pcModel->Wire(SPoint(.6, 5.1, z), SPoint(15.4, 5.1, z), gsPale, FK_Railing);
	}
	pcModel->Picture(SPoint(8.2, 5.25, 9), SPoint(15.2, 5.25, 9), SPoint(8.2, 5.25, 15.6), [](float64 u, float64 v) { return (PyMod(u + v, .5) < .2) ? Open() : Rgb(64, 98, 100); }, FK_PatchedSheet);
	for (j = 0; j < 2; j++)
	{
		i = aiI[j];
		pcModel->Wire(SPoint(1.6 + i * 1.4, 4.4, 0), SPoint(1.6 + i * 1.4, 2.6, 8), gsHazard, FK_LadderRung);
	}
	for (i = 0; i < 6; i++)
	{
		pcModel->ThinWire(SPoint(1.6, 4.2 - i * .3, 1 + i * 1.3), SPoint(3, 4.2 - i * .3, 1 + i * 1.3), gsHazard);
	}
	pcModel->Box(4.6, 1.4, 8.5, 6.4, 3, 10, Rgb(106, 100, 84), FK_CardboardBox);
	pcModel->Ball(SPoint(12, 5.4, 7.4), .55, gsWarmlamp, FK_StreetLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTrestleLamp(CModels* pcModels)
{
	const struct {float64 x; float64 y;}	asRows[] = {{1.4, 1.6}, {6.6, 1.6}, {4, 6}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;

	pcModel = pcModels->Add("trestle lamp");
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		pcModel->Wire(SPoint(x, y, 0), SPoint(4, 3, 7), gsHazard, FK_SteelGirder, 2);
	}
	pcModel->Box(1.6, 2.4, 7, 6.4, 3.8, 9.4, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.x, 2.4) > .3)) ? Rgb(255, 246, 210) : Rgb(60, 72, 76); }, FK_Searchlight)->Keep();
	pcModel->ThinWire(SPoint(4, 2.6, 7), SPoint(6.8, 2, .1), gsInk);
	pcModel->Box(6, 1.2, 0, 7.4, 2.6, 1.1, Rgb(150, 74, 56), FK_JunctionBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoadWorks(CModels* pcModels)
{
	MakeCones(pcModels);
	MakeLadderHole(pcModels);
	MakeCementMixer(pcModels);
	MakeScaffolding(pcModels);
	MakeTrestleLamp(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBandstandRails(CModel* pcModel, const SPoint* asCorners)
{
	int32	iNext;
	int32	i;
	int32	j;

	for (j = 0; j < 2; j++)
	{
		for (i = 0; i < 8; i++)
		{
			if (i != 1)
			{
				iNext = (i + 1) % 8;
				pcModel->Wire(SPoint(asCorners[i].x, asCorners[i].y, (j == 0) ? 3 : 4.4), SPoint(asCorners[iNext].x, asCorners[iNext].y, (j == 0) ? 3 : 4.4), Rgb(92, 112, 112), FK_Railing);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Eight sided, with its steps to the south.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBandstand(CModels* pcModels)
{
	CModel*	pcModel;
	SPoint	asCorners[8];
	int32	i;

	pcModel = pcModels->Add("bandstand", 2, 2, 4);
	pcModel->Cylinder(2, 8, 8, 7.7, 0, 1.6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z < .5) && (p.z > 1.2))
		{
			return Rgb(76, 88, 88);
		}
		return ((n.z < .5) || (PyMod(p.x + p.y, 1.6) > .2)) ? Rgb(98, 106, 98) : Rgb(72, 82, 78);
	}, FK_Concrete);
	for (i = 0; i < 8; i++)
	{
		asCorners[i] = SPoint(8 + 7 * cos(PI_MODEL / 8 + i * PI_MODEL / 4), 8 + 7 * sin(PI_MODEL / 8 + i * PI_MODEL / 4), 0);
		AddPole(pcModel, asCorners[i].x, asCorners[i].y, 1.6, 11.4, .35, Rgb(110, 128, 126), FK_Pole);
	}
	AddBandstandRails(pcModel, asCorners);
	pcModel->Cone(2, 8, 8, 8, 1.2, 11.4, 15, [](const SPoint& p, const SPoint& n) { return (PyMod(atan2(p.y - 8, p.x - 8), .785) < .1) ? Rgb(56, 88, 88) : Rgb(78, 116, 112); }, FK_CorrugatedSteel);
	pcModel->Cylinder(2, 8, 8, 7.9, 11, 11.4, [](const SPoint& p, const SPoint& n) { return (PyMod(atan2(p.y - 8, p.x - 8), .39) < .16) ? gsWarmlamp : Rgb(60, 74, 76); }, FK_FluorescentTube)->Keep();
	pcModel->Ball(SPoint(8, 8, 15.4), .8, Rgb(180, 150, 90));
	pcModel->Box(5, 13.8, 0, 9, 15.6, .8, Rgb(98, 106, 98), FK_StairStep);
	pcModel->Box(6.4, 6, 1.6, 7, 6.6, 5, gsSteel);
	pcModel->Ball(SPoint(6.7, 6.3, 5.4), .4, gsInk);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStatue(CModels* pcModels)
{
	const CTexture cScrawl(ScrawlTexture(Rgb(190, 168, 110), Rgb(90, 98, 94), 8));
	CModel*	pcModel;
	SPaint	sBronze;

	sBronze = Rgb(104, 122, 104);
	pcModel = pcModels->Add("statue");
	pcModel->Box(1.4, 1.4, 0, 6.6, 6.6, 1, gsConcrete, FK_Concrete);
	pcModel->Box(2.2, 2.2, 1, 5.8, 5.8, 5.4, [=](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((2.4 < p.z) && (p.z < 4.4)) && ((2.8 < p.x) && (p.x < 5.2)))
		{
			return cScrawl.Get(p.x, p.z);
		}
		return Rgb(112, 120, 114);
	}, FK_Concrete);
	pcModel->Box(3, 3.4, 5.4, 3.8, 4.4, 9, sBronze, FK_RivetedPlate);
	pcModel->Box(4.2, 3.4, 5.4, 5, 4.6, 9, sBronze, FK_RivetedPlate);
	pcModel->Box(2.8, 3.2, 9, 5.2, 4.8, 12.4, Times(sBronze, 1.1), FK_RivetedPlate);
	pcModel->Box(3.4, 3.4, 12.4, 4.6, 4.6, 14, Times(sBronze, 1.25), FK_RivetedPlate);
	pcModel->Wire(SPoint(5.2, 4, 12), SPoint(6.8, 4.4, 14.6), Times(sBronze, 1.2), FK_RivetedPlate, 3);
	pcModel->Wire(SPoint(2.8, 4, 12), SPoint(2, 4.4, 9.4), Times(sBronze, .95), FK_RivetedPlate, 3);
	pcModel->Ball(SPoint(6.9, 4.4, 15.2), .6, Rgb(150, 214, 210))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePicnicTable(CModels* pcModels)
{
	const float64	afY[] = {.6, 6.2};
	CModel*			pcModel;
	int32			i;
	float64			y;

	pcModel = pcModels->Add("picnic table", 1, 1, 2);
	pcModel->Box(.6, 2.6, 3, 7.4, 5.4, 3.5, [](const SPoint& p, const SPoint& n) { return (PyMod(p.y, .9) < .15) ? Rgb(60, 72, 74) : Rgb(110, 122, 116); }, FK_Bench);
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		pcModel->Box(.6, y, 1.7, 7.4, y + 1.2, 2.2, Rgb(92, 104, 100), FK_Bench);
	}
	AddLeaningLegs(pcModel, 1.4, 6.6, .9, 0, 4.6, 3, 2);
	AddLeaningLegs(pcModel, 1.4, 6.6, 7.1, 0, 3.4, 3, 2);
	pcModel->Cylinder(2, 3, 4, .4, 3.5, 4.5, gsRed2);
	pcModel->Box(4.6, 3.4, 3.5, 5.8, 4.4, 3.8, gsBone);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChessTable(CModels* pcModels)
{
	const float64 afX[] = {.95, 7.05};
	const struct {float64 x; float64 y; float64 z; SPaint sColour;}	asRows[] =
	{
		{2.8, 3.2, 4.6, gsBone},
		{3.3, 4.7, 4.3, gsBone},
		{5.2, 3.3, 4.6, gsInk},
		{4.8, 4.8, 4.3, gsInk},
		{3.8, 3.8, 4.3, gsInk},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	float64	z;
	SPaint	sColour;

	pcModel = pcModels->Add("chess table", 1, 1, 2);
	pcModel->Cylinder(2, 4, 4, .7, 0, 3, gsConcrete, FK_Concrete);
	pcModel->Box(2, 2, 3, 6, 6, 3.6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) && ((2.4 < p.x) && (p.x < 5.6)) && ((2.4 < p.y) && (p.y < 5.6)))
		{
			return (PyRemainder((int32)(p.x * 2) + (int32)(p.y * 2), 2) != 0) ? Rgb(190, 188, 160) : Rgb(44, 54, 58);
		}
		return gsConcrete;
	}, FK_Concrete);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 4, .9, 0, 2, Times(gsConcrete, .9), FK_Bench);
	}
	for (i = 0; i < 5; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		z = asRows[i].z;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, y, .22, 3.6, z, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSwings(CModels* pcModels)
{
	const int32 aiX[] = {1, 15};
	const float64 afY[] = {1.4, 6.6};
	const struct {float64 x; float64 z; float64 y;}	asRows[] = {{3.4, 2, 4}, {7, 2.3, 4.8}, {10.6, 2, 4}};
	CModel*	pcModel;
	int32	i;
	int32	x;
	int32	j;
	float64	y;
	float64	x2;
	float64	z;

	pcModel = pcModels->Add("swings", 2, 1, 2);
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Wire(SPoint(x, y, 0), SPoint(x, 4, 10), Rgb(96, 142, 144), FK_Railing, 2);
		}
	}
	pcModel->Wire(SPoint(1, 4, 10), SPoint(15, 4, 10), Rgb(96, 142, 144), FK_Railing, 3);
	for (i = 0; i < 3; i++)
	{
		x2 = asRows[i].x;
		z = asRows[i].z;
		y = asRows[i].y;
		pcModel->ThinWire(SPoint(x2, 4, 10), SPoint(x2, y, z), gsOutdoorsChrome);
		pcModel->ThinWire(SPoint(x2 + 1.8, 4, 10), SPoint(x2 + 1.8, y, z), gsOutdoorsChrome);
		pcModel->Box(x2 - .1, y - .6, z - .4, x2 + 1.9, y + .6, z, Rgb(150, 74, 56), FK_Wheel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSlide(CModels* pcModels)
{
	const int32		aiX[] = {1, 4};
	const float64	afY[] = {2.4, 5.6};
	const float64	afY2[] = {2.8, 5.2};
	const int32		aiY[] = {3, 5};
	const float64	afY3[] = {2.4, 5.6};
	CModel*			pcModel;
	int32			i;
	int32			x;
	int32			j;
	float64			y;
	int32			y2;

	pcModel = pcModels->Add("slide", 2);
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			AddPole(pcModel, x, y, 0, (x < 3) ? 9.6 : 7, .25, gsHazard, FK_Railing);
		}
	}
	pcModel->Box(.8, 2.2, 6.4, 4.4, 5.8, 6.9, Rgb(84, 98, 98), FK_CatwalkGrating);
	pcModel->Picture(SPoint(4.4, 2.8, 6.9), SPoint(4.4, 5.2, 6.9), SPoint(14.6, 2.8, .6), [](float64 u, float64 v) { return ((u < .3) || (u > 2.1)) ? Rgb(90, 106, 106) : Rgb(172, 184, 178); }, FK_CorrugatedSteel);
	for (i = 0; i < 2; i++)
	{
		y = afY2[i];
		pcModel->Wire(SPoint(4.4, y, 7.6), SPoint(14.6, y, 1.3), Rgb(160, 84, 58), FK_Railing, 2);
	}
	for (i = 0; i < 2; i++)
	{
		y2 = aiY[i];
		pcModel->Wire(SPoint(.2 - 0, y2, 0), SPoint(1, y2, 6.6), gsPale, FK_LadderRung);
	}
	for (i = 0; i < 5; i++)
	{
		pcModel->ThinWire(SPoint(.2 + i * .15, 3, 1.2 + i * 1.2), SPoint(.2 + i * .15, 5, 1.2 + i * 1.2), gsPale);
	}
	for (i = 0; i < 2; i++)
	{
		y = afY3[i];
		pcModel->Wire(SPoint(1, y, 9.4), SPoint(4, y, 9.4), gsHazard, FK_Air, 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How high the top of a foot bridge is, from the bank: up over the first game cell and level from there.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetBridgeTop(float64 x) { return 1.2 + 2.8 * sin(PI_MODEL / 2 * ((x < 8) ? x / 8 : 1)); }


//////////////////////////////////////////////////////////////////////////
//
// A game cell of it that's so far from the bank.  The posts are four fine cells apart.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFootBridge(CModel* pcModel, float64 fFrom)
{
	const float64	afY[] = {1.4, 6.6};
	const int32		aiRails[] = {2, 4};
	float64			fTop;
	float64			fNext;
	int32			i;
	int32			j;
	int32			k;

	for (i = 0; i < 4; i++)
	{
		fTop = GetBridgeTop(fFrom + i * 2 + 1);
		pcModel->Box(i * 2, 1.2, fTop - .8, i * 2 + 2, 6.8, fTop, [](const SPoint& p, const SPoint& n)
		{
			if ((n.z > .5) && (PyMod(p.x, 1) < .2))
			{
				return Rgb(84, 92, 88);
			}
			return (n.z > .5) ? Rgb(118, 126, 116) : Rgb(70, 86, 88);
		}, FK_CatwalkGrating);
	}
	for (j = 0; j < 2; j++)
	{
		for (i = 0; i < 2; i++)
		{
			fTop = GetBridgeTop(fFrom + i * 4);
			fNext = GetBridgeTop(fFrom + i * 4 + 4);
			pcModel->Wire(SPoint(i * 4, afY[j], fTop), SPoint(i * 4, afY[j], fTop + 4), Rgb(92, 112, 112), FK_Railing, 2);
			for (k = 0; k < 2; k++)
			{
				pcModel->Wire(SPoint(i * 4, afY[j], fTop + aiRails[k]), SPoint(i * 4 + 4, afY[j], fNext + aiRails[k]), Rgb(120, 138, 134), FK_Railing, 2);
			}
		}
		pcModel->Box(6.4, afY[j] - .3, 0, 7.2, afY[j] + .3, GetBridgeTop(fFrom + 7) - .8, Rgb(70, 86, 88), FK_Pole);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As long as it has to be: an end from each bank and as many of the other as there are between.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFootBridges(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("foot bridge end");
	MakeFootBridge(pcModel, 0);
	for (i = 0; i < 2; i++)
	{
		pcModel->Ball(SPoint(.4, (i == 0) ? 1.4 : 6.6, GetBridgeTop(.4) + 4.6), .5, gsWarmlamp, FK_StreetLamp)->Keep();
	}
	MakeFootBridge(pcModels->Add("foot bridge middle"), 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeParks(CModels* pcModels)
{
	MakeBandstand(pcModels);
	MakeStatue(pcModels);
	MakePicnicTable(pcModels);
	MakeChessTable(pcModels);
	MakeSwings(pcModels);
	MakeSlide(pcModels);
	MakeFootBridges(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRowingBoat(CModels* pcModels)
{
	const float64	afY[] = {3.6, 7.6};
	CModel*			pcModel;
	int32			i;
	float64			y;

	pcModel = pcModels->Add("rowing boat", 1, 2);
	pcModel->Box(1.8, 1.4, 0, 6.2, 11.6, 1.8, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) && ((2.3 < p.x) && (p.x < 5.7)) && ((1.9 < p.y) && (p.y < 11.6)))
		{
			return Open();
		}
		return (p.z > 1.2) ? Rgb(72, 104, 108) : Rgb(150, 146, 122);
	}, FK_RivetedPlate);
	pcModel->Box(2.3, 1.9, .3, 5.7, 11.6, .6, Rgb(92, 82, 66));
	pcModel->Quad(SPoint(1.8, 11.6, 0), SPoint(4, 15, .6), SPoint(1.8, 11.6, 1.8), Rgb(72, 104, 108), FK_RivetedPlate);
	pcModel->Quad(SPoint(6.2, 11.6, 0), SPoint(4, 15, .6), SPoint(6.2, 11.6, 1.8), Rgb(62, 92, 96), FK_RivetedPlate);
	pcModel->Quad(SPoint(2, 11.6, 1.7), SPoint(6, 11.6, 1.7), SPoint(4, 14.6, 1.8), Rgb(110, 102, 80));
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		pcModel->Box(2, y, 1.1, 6, y + 1, 1.5, Rgb(122, 110, 84), FK_Bench);
	}
	pcModel->Wire(SPoint(2.8, 2.4, 1.9), SPoint(3.4, 10.8, 1.9), Rgb(150, 134, 98), FK_Air, 2);
	pcModel->Ball(SPoint(4.6, 5.8, 1), .5, gsRed2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMooringPost(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("mooring post");
	pcModel->Cylinder(2, 4, 2, .95, 0, 2.6, Rgb(70, 84, 86), FK_Bollard);
	pcModel->Cylinder(2, 4, 2, 1.3, 2.6, 3.3, Rgb(92, 108, 106), FK_Bollard);
	for (i = 0; i < 3; i++)
	{
		pcModel->Cylinder(2, 4, 2, 1.15, .8 + i * .5, 1.1 + i * .5, Rgb(166, 150, 108));
	}
	pcModel->Wire(SPoint(4, 1.2, 1.4), SPoint(5.4, 0, .4), Rgb(166, 150, 108), FK_Air, 2);
	pcModel->Ring(SPoint(5.8, 4.6, .15), 1, Rgb(150, 136, 98), FK_Air, 16, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeQuayLadder(CModels* pcModels)
{
	const int32	aiX[] = {3, 5};
	const int32	aiX2[] = {3, 5};
	CModel*		pcModel;
	int32		i;
	int32		x;

	pcModel = pcModels->Add("quay ladder");
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		pcModel->Wire(SPoint(x, 1, 0), SPoint(x, 1, 4.6), gsHazard, FK_LadderRung, 2);
	}
	for (i = 0; i < 2; i++)
	{
		x = aiX2[i];
		pcModel->Wire(SPoint(x, 1, 4.6), SPoint(x, 0, 5), gsHazard, FK_LadderRung, 2);
	}
	pcModel->Picture(SPoint(2, .4, .1), SPoint(6, .4, .1), SPoint(2, 2.4, .1), DrawStripesUv);
	pcModel->Box(2.6, .6, 0, 3.3, 1.4, .6, gsDark, FK_LadderRung);
	pcModel->Box(4.7, .6, 0, 5.4, 1.4, .6, gsDark, FK_LadderRung);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLifeRing(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("life ring");
	AddPole(pcModel, 4, 1.6, 0, 7, .3, gsSteel);
	pcModel->Box(2, 1.2, 3.4, 6, 1.8, 7.8, Rgb(62, 78, 82), FK_Pole);
	pcModel->Cylinder(1, 4, 5.6, 1.75, 1.8, 2.4, [](const SPoint& p, const SPoint& n)
	{
		if (PyHypot(p.x - 4, p.z - 5.6) < .85)
		{
			return Open();
		}
		return (PyMod(atan2(p.z - 5.6, p.x - 4), 1.571) < .4) ? Rgb(226, 218, 196) : Rgb(214, 92, 58);
	}, FK_BacklitSignBox);
	pcModel->Box(2.8, 1.8, 8, 5.2, 2.1, 8.8, Rgb(206, 80, 62));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLockGate(CModels* pcModels)
{
	const float64	afX[] = {.4, 5.4, 10.6, 15.6};
	const float64	afZ[] = {11.4, 13.4};
	CModel*			pcModel;
	int32			i;
	float64			x;
	float64			z;

	pcModel = pcModels->Add("lock gate", 2);
	pcModel->Box(0, 2.6, 0, 16, 5, 9, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(110, 124, 118);
		}
		return ((PyMod(p.x, 2.6) < .35) || (PyMod(p.z, 3) < .3)) ? Rgb(40, 52, 54) : Rgb(62, 78, 76);
	}, FK_RivetedPlate);
	pcModel->Box(0, 1.2, 9, 16, 5.4, 9.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .7) < .25) ? Rgb(54, 66, 68) : Rgb(100, 114, 112); }, FK_CatwalkGrating);
	for (i = 0; i < 4; i++)
	{
		x = afX[i];
		AddPole(pcModel, x, 1.5, 9.6, 13.4, .2, gsPale, FK_Railing);
	}
	for (i = 0; i < 2; i++)
	{
		z = afZ[i];
		pcModel->Wire(SPoint(0, 1.5, z), SPoint(16, 1.5, z), gsPale, FK_Railing);
	}
	pcModel->Cylinder(2, 8, 4, .4, 9.6, 12.4, gsSteel, FK_ValveWheel);
	pcModel->Cylinder(2, 8, 4, 1.1, 12.4, 12.8, gsRed2, FK_ValveWheel);
	AddLamp(pcModel, 2, 4.6, 10.4, .5, gsAmber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFloatingRubbish(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(44, 54, 58), Rgb(150, 146, 126), Rgb(92, 112, 104), Rgb(120, 92, 66), Rgb(60, 74, 76)};
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	SPaint			sColour;
	float64			fRandom;
	float64			fRandom2;
	float64			fRandom3;
	float64			fRandom4;

	cRandom.Init(5);
	pcModel = pcModels->Add("floating rubbish", 1, 1, 1);
	for (i = 0; i < 5; i++)
	{
		sColour = asColours[i];
		fRandom = cRandom.Uniform(1, 7);
		fRandom2 = cRandom.Uniform(1, 7);
		fRandom3 = cRandom.Uniform(.4, .8);
		pcModel->Ball(SPoint(fRandom, fRandom2, .1), fRandom3, sColour, FK_Rubbish);
	}
	pcModel->Cylinder(0, 4.4, .4, .6, 2.4, 4.2, Rgb(150, 84, 58), FK_Rubbish);
	pcModel->Box(4.6, 2, 0, 6.6, 3.4, .6, Rgb(122, 110, 86), FK_Rubbish);
	for (i = 0; i < 5; i++)
	{
		fRandom = cRandom.Uniform(1, 6);
		fRandom2 = cRandom.Uniform(1, 7);
		fRandom3 = cRandom.Uniform(1, 7);
		fRandom4 = cRandom.Uniform(1, 7);
		pcModel->ThinWire(SPoint(fRandom, fRandom2, .15), SPoint(fRandom3, fRandom4, .15), Rgb(86, 124, 120));
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHouseboatCabin(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(66, 104, 74), Rgb(84, 122, 80), Rgb(58, 92, 72)};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;

	pcModel = pcModels->Add("houseboat cabin", 2, 2);
	pcModel->Box(0, 1, 0, 16, 15, 4, PaintHull, FK_RivetedPlate);
	pcModel->Box(0, 3, 4, 16, 13, 9, PaintCabin, FK_RivetedPlate);
	pcModel->Box(0, 2.6, 9, 16, 13.4, 9.5, Rgb(74, 90, 90), FK_CorrugatedSteel);
	pcModel->Cylinder(2, 3, 5, .6, 9.5, 12.6, gsSteel, FK_SteamPipe);
	pcModel->Box(8, 5, 9.5, 13, 7, 10.8, Rgb(98, 104, 92), FK_PlanterBox);
	for (i = 0; i < 3; i++)
	{
		sColour = asColours[i];
		pcModel->Ball(SPoint(8.8 + i * 1.2, 6, 11), .8, sColour, FK_Leaves);
	}
	pcModel->Wire(SPoint(1, 12, 9.5), SPoint(1, 12, 14), gsPale, FK_Pole, 2);
	pcModel->Wire(SPoint(15, 12, 9.5), SPoint(15, 12, 14), gsPale, FK_Pole, 2);
	pcModel->Wire(SPoint(1, 12, 13.6), SPoint(15, 12, 13.6), gsPale);
	AddCloth(pcModel, 3, 1.8, 12, 13.5, 2.8, Rgb(148, 90, 66));
	AddCloth(pcModel, 6, 2, 12, 13.5, 2.2, Rgb(120, 126, 116));
	AddCloth(pcModel, 10, 1.4, 12, 13.5, 3, Rgb(74, 104, 114));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCanal(CModels* pcModels)
{
	MakeRowingBoat(pcModels);
	MakeMooringPost(pcModels);
	MakeQuayLadder(pcModels);
	MakeLifeRing(pcModels);
	MakeLockGate(pcModels);
	MakeFloatingRubbish(pcModels);
	MakeHouseboatCabin(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSteelPipes(CModels* pcModels)
{
	const struct {float64 y; float64 z;}	asRows[] = {{1.8, 1.5}, {3.8, 1.5}, {5.8, 1.5}, {2.8, 3.2}, {4.8, 3.2}, {3.8, 4.9}};
	const int32 aiX[] = {3, 12};
	const float64 afX[] = {3.1, 12.1};
	const float64 afY[] = {.5, 6.7};
	CModel*	pcModel;
	int32	i;
	float64	y;
	float64	z;
	int32	x;
	float64	x2;
	int32	j;

	pcModel = pcModels->Add("steel pipes", 2, 1, 2);
	for (i = 0; i < 6; i++)
	{
		y = asRows[i].y;
		z = asRows[i].z;
		pcModel->Cylinder(0, y, z, .95, .4, 15.6, [=](const SPoint& p, const SPoint& n)
		{
			if (fabs(n.x) > .5)
			{
				return (PyHypot(p.y - y, p.z - z) < .65) ? Rgb(14, 18, 22) : gsOutdoorsChrome;
			}
			return ((.8 < p.x) && (p.x < 1.4)) ? Rgb(150, 92, 60) : Rgb(96, 114, 116);
		}, FK_CoolingPipe);
	}
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		pcModel->Box(x, .6, 0, x + .8, 7, .5, Rgb(84, 84, 72), FK_SteelGirder);
	}
	for (i = 0; i < 2; i++)
	{
		x2 = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x2, y, .5, x2 + .5, y + .5, 4.4, gsHazard, FK_SteelGirder);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSteelCoils(CModels* pcModels)
{
	const float64	afY[] = {1.6, 5.2};
	CModel*			pcModel;
	int32			i;
	float64			y;

	pcModel = pcModels->Add("steel coils", 2, 1, 2);
	AddCoil(pcModel, .6, Rgb(104, 118, 122));
	AddCoil(pcModel, 5.9, Rgb(92, 104, 106));
	AddCoil(pcModel, 11.2, Rgb(110, 120, 116));
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		pcModel->Box(.4, y, 0, 15.4, y + .7, .6, Rgb(84, 84, 72));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGantryCrane(CModels* pcModels)
{
	const float64	afX[] = {1.4, 22.6};
	const float64	afY[] = {2.4, 13.6};
	const float64	afX2[] = {1.4, 22.6};
	const float64	afX3[] = {1.4, 22.6};
	const int32		aiX[] = {5, 9};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;
	int32			x2;

	pcModel = pcModels->Add("gantry crane", 3, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Wire(SPoint(x, y, .6), SPoint(x, 8, 17), gsHazard, FK_SteelGirder, 3);
		}
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x - .8, 1.4, 0, x + .8, 14.6, 1.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.y, 2) < .4) ? Rgb(52, 62, 64) : Rgb(92, 104, 100); }, FK_SteelGirder);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX3[i];
		pcModel->Wire(SPoint(x, 4.8, 8), SPoint(x, 11.2, 8), gsHazard, FK_SteelGirder, 2);
	}
	pcModel->Box(.4, 7, 17, 23.6, 9, 19.6, [](const SPoint& p, const SPoint& n) { return ((fabs(n.y) > .5) && (PyMod(p.x + p.z, 2.4) < .5)) ? Rgb(40, 46, 48) : gsHazard; }, FK_SteelGirder);
	pcModel->Box(13, 6.4, 19.6, 17, 9.6, 21.6, Rgb(74, 92, 94), FK_Generator);
	pcModel->Wire(SPoint(15, 8.8, 17), SPoint(15, 8.8, 9.4), gsOutdoorsChrome, FK_Conduit, 2);
	pcModel->Box(14.2, 8, 8.2, 15.8, 9.6, 9.4, Rgb(48, 56, 58), FK_SteelGirder);
	pcModel->Wire(SPoint(15, 8.8, 8.2), SPoint(15, 8.8, 7.2), gsOutdoorsChrome, FK_Air, 2);
	pcModel->Box(20.6, 8.8, 11.6, 23.4, 11.4, 15, [](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && ((12.8 < p.z) && (p.z < 14.4))) ? Rgb(250, 196, 110) : Rgb(74, 92, 94); }, FK_GuardBooth);
	for (i = 0; i < 2; i++)
	{
		x2 = aiX[i];
		pcModel->Box(x2, 9, 16.6, x2 + 1.4, 9.4, 17, gsWarmlamp, FK_FluorescentTube)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoalConveyor(CModels* pcModels)
{
	const float64 afY[] = {1.6, 5.6};
	const float64 afY2[] = {1.6, 5.6};
	const int32 aiX[] = {1, 9, 19};
	const float64 afY3[] = {1.6, 5.6};
	const struct {int32 x; SPaint sColour;}	asRows[] = {{4, Rgb(70, 66, 62)}, {6, Rgb(52, 54, 56)}, {10, Rgb(74, 70, 64)}, {13, Rgb(56, 58, 60)}, {17, Rgb(70, 66, 62)}};
	CModel*	pcModel;
	int32	i;
	float64	y;
	int32	x;
	int32	j;
	SPaint	sColour;

	pcModel = pcModels->Add("coal conveyor", 3);
	pcModel->Picture(SPoint(.4, 1.8, 2.4), SPoint(.4, 5.4, 2.4), SPoint(22, 1.8, 14), [=](float64 u, float64 v) { return DrawBelt(v, v); }, FK_SteelGirder);
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		pcModel->Wire(SPoint(.4, y, 2.2), SPoint(22, y, 13.8), gsHazard, FK_SteelGirder, 3);
	}
	for (i = 0; i < 2; i++)
	{
		y = afY2[i];
		pcModel->Wire(SPoint(.4, y, 1), SPoint(22, y, 12.6), Times(gsHazard, .6), FK_Air, 2);
	}
	for (i = 0; i < 3; i++)
	{
		x = aiX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY3[j];
			pcModel->Wire(SPoint(x, y, 0), SPoint(x, y, 2 + x * .535), gsSteel, FK_SteelGirder, 2);
		}
	}
	pcModel->ThinWire(SPoint(9, 1.6, 0), SPoint(19, 1.6, 9), gsSteel);
	pcModel->ThinWire(SPoint(9, 5.6, 0), SPoint(19, 5.6, 9), gsSteel);
	for (i = 0; i < 5; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Ball(SPoint(x, 3.6, 3.4 + x * .535), .8, sColour, FK_Rubbish);
	}
	pcModel->Box(20.6, 1.2, 12.6, 23.4, 6, 15.4, gsIndoorsGun, FK_Generator);
	AddLamp(pcModel, 22, 3.6, 16, .5, gsAmber);
	pcModel->Cone(2, 21.6, 3.8, 2.3, .3, 0, 2.6, Rgb(62, 62, 60), FK_Rubbish);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSilo(CModels* pcModels)
{
	const int32		aiX[] = {3, 13};
	const int32		aiY[] = {3, 13};
	const float64	afX[] = {10, 11.4};
	CModel*			pcModel;
	int32			i;
	int32			x;
	int32			j;
	int32			y;
	float64			x2;

	pcModel = pcModels->Add("silo", 2, 2);
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		for (j = 0; j < 2; j++)
		{
			y = aiY[j];
			pcModel->Wire(SPoint(x, y, 0), SPoint(x, y, 7), gsSteel, FK_SteelGirder, 3);
		}
	}
	pcModel->ThinWire(SPoint(3, 13, .4), SPoint(13, 13, 6.4), gsSteel);
	pcModel->ThinWire(SPoint(13, 13, .4), SPoint(13, 3, 6.4), gsSteel);
	pcModel->Cone(2, 8, 8, 1, 6.4, 2.4, 7, Rgb(84, 98, 98), FK_RivetedPlate);
	pcModel->Cylinder(2, 8, 8, 6.6, 7, 19, [](const SPoint& p, const SPoint& n)
	{
		if ((PyMod(p.z, 2.4) < .25) || (PyMod(atan2(p.y - 8, p.x - 8), .785) < .06))
		{
			return Times(Rgb(120, 134, 130), .65);
		}
		return Rgb(120, 134, 130);
	}, FK_RivetedPlate);
	pcModel->Cone(2, 8, 8, 6.6, 1.4, 19, 21.6, Rgb(142, 154, 146), FK_RivetedPlate);
	for (i = 0; i < 2; i++)
	{
		x2 = afX[i];
		pcModel->Wire(SPoint(x2, 14.8, 0), SPoint(x2, 14.8, 19), gsHazard, FK_LadderRung);
	}
	for (i = 0; i < 12; i++)
	{
		pcModel->ThinWire(SPoint(10, 14.8, 1 + i * 1.5), SPoint(11.4, 14.8, 1 + i * 1.5), gsHazard);
	}
	pcModel->Picture(SPoint(4.6, 14.35, 12), SPoint(7.6, 14.75, 12), SPoint(4.6, 14.35, 15), LettersTexture("d", Rgb(206, 112, 66), 3, 3, .3));
	AddLamp(pcModel, 8, 8, 21.8, .5, gsRed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGasCylinders(CModels* pcModels)
{
	const struct {float64 x; float64 y; SPaint sColour;}	asRows[] =
	{
		{1.6, 2, Rgb(150, 82, 56)},
		{3.6, 2, Rgb(72, 108, 112)},
		{5.6, 2, Rgb(150, 82, 56)},
		{2.6, 3.8, Rgb(112, 116, 100)},
		{4.6, 3.8, Rgb(72, 108, 112)},
	};
	const struct {float64 x; float64 y;}	asRows2[] = {{1.6, 2}, {3.6, 2}, {5.6, 2}, {2.6, 3.8}, {4.6, 3.8}};
	const float64 afZ[] = {2, 4.4};
	const float64 afX[] = {.4, 7.2};
	const float64 afY[] = {.6, 5.2};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;
	SPaint	sColour;
	float64	z;
	int32	j;

	pcModel = pcModels->Add("gas cylinders");
	for (i = 0; i < 5; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, y, .85, 0, 6, sColour, FK_HalonCylinder);
	}
	for (i = 0; i < 5; i++)
	{
		x = asRows2[i].x;
		y = asRows2[i].y;
		pcModel->Cylinder(2, x, y, .4, 6, 6.8, gsOutdoorsChrome);
	}
	for (i = 0; i < 2; i++)
	{
		z = afZ[i];
		pcModel->Wire(SPoint(.4, 5.2, z), SPoint(7.2, 5.2, z), gsPale, FK_Railing);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			AddPole(pcModel, x, y, 0, 5, .2, gsPale, FK_Railing);
		}
	}
	pcModel->Box(5.8, 5.3, 2.6, 7, 5.45, 3.8, gsRed2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWeighbridge(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("weighbridge", 2);
	pcModel->Box(0, .6, 0, 16, 7.4, .5, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			if ((p.x < .9) || (p.x > 15.1))
			{
				return DrawStripesUv(p.x, p.y);
			}
			return ((PyMod(p.x * 1.4 + p.y, 1) < .3) || (PyMod(p.x * 1.4 - p.y, 1) < .3)) ? Rgb(66, 80, 82) : Rgb(96, 110, 108);
		}
		return gsDark;
	}, FK_SteelRoadPlate);
	pcModel->Box(7, 0, 0, 9.4, .6, 7, gsIndoorsGun, FK_TicketMachine);
	AddPanel(pcModel, 7.2, 5, 2, 1.4, .65, [](float64 u, float64 v) { return ((PyMod(u, .6) < .4) && ((.3 < v) && (v < 1.1))) ? Rgb(255, 96, 70) : Rgb(42, 24, 24); }, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWorksYards(CModels* pcModels)
{
	MakeSteelPipes(pcModels);
	MakeSteelCoils(pcModels);
	MakeGantryCrane(pcModels);
	MakeCoalConveyor(pcModels);
	MakeSilo(pcModels);
	MakeGasCylinders(pcModels);
	MakeWeighbridge(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRailSignal(CModels* pcModels)
{
	const SPaint	asColours[] = {Rgb(255, 74, 56), Rgb(60, 46, 26), Rgb(26, 56, 40)};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;

	pcModel = pcModels->Add("rail signal");
	pcModel->Box(3.6, 0, 0, 4.4, .9, 11, gsSteel, FK_Pole);
	pcModel->Box(2.9, 0, 11, 5.1, 1, 16, Rgb(34, 42, 46), FK_TrafficLight);
	for (i = 0; i < 3; i++)
	{
		sColour = asColours[i];
		pcModel->Box(3.5, 1, 11.6 + i * 1.5, 4.5, 1.2, 12.5 + i * 1.5, sColour, (i == 0) ? FK_LitTrafficLight : FK_Air)->Keep();
	}
	pcModel->Box(3.1, .9, 7, 4.9, 1.1, 8.6, Rgb(206, 200, 170));
	pcModel->ThinWire(SPoint(3.2, .4, 0), SPoint(3.2, .4, 10), gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRelayCabinet(CModels* pcModels)
{
	const float64	afX[] = {2.4, 4.6, 6.8};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("relay cabinet");
	pcModel->Box(.6, .8, 0, 7.4, 3.6, 6.6, [](const SPoint& p, const SPoint& n)
	{
		if (n.y > .5)
		{
			if (PyLesser(fabs(p.x - 2.9), fabs(p.x - 5.1)) < .12)
			{
				return Rgb(54, 66, 70);
			}
			return ((p.z > 5.4) && (PyMod(p.z, .4) < .2)) ? Rgb(40, 50, 54) : Rgb(120, 132, 126);
		}
		return Rgb(120, 132, 126);
	}, FK_JunctionBox);
	pcModel->Box(.4, .6, 6.6, 7.6, 3.8, 7.1, Rgb(84, 98, 98), FK_JunctionBox);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Box(x, 3.6, 3, x + .3, 3.75, 3.9, gsInk);
	}
	pcModel->Box(1.1, 3.6, 3.6, 2.2, 3.75, 4.6, gsHazard);
	pcModel->Box(6.6, 1, 7.1, 7.2, 1.6, 9.6, gsSteel, FK_Conduit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBufferStop(CModels* pcModels)
{
	const float64	afX[] = {1.8, 6.2};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("buffer stop");
	AddLeaningLegs(pcModel, 1.8, 6.2, 1, .2, 5, 4.6, 3);
	AddLeaningLegs(pcModel, 1.8, 6.2, 7.4, .2, 5, 4.6, 3);
	pcModel->Box(.4, 5, 3.8, 7.6, 6, 5.4, [](const SPoint& p, const SPoint& n) { return ((2.4 < p.x) && (p.x < 5.6)) ? Rgb(206, 64, 52) : Rgb(212, 204, 176); }, FK_ConcreteBarrier);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(1, x, 4.6, .7, 6, 6.6, gsInk, FK_SteelGirder);
	}
	pcModel->Box(1.5, .4, 0, 2.1, 7.8, .5, gsOutdoorsChrome, FK_TramRail);
	pcModel->Box(5.9, .4, 0, 6.5, 7.8, .5, gsOutdoorsChrome, FK_TramRail);
	pcModel->Box(3.6, 5, 5.4, 4.4, 5.8, 6.2, Rgb(255, 74, 56), FK_WarningBeacon)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGantryLeg(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("gantry leg");
	pcModel->Box(0, 3, 0, 1, 5, 21, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 2.4) < .3) ? Rgb(62, 76, 78) : Rgb(112, 128, 126); }, FK_SteelGirder);
	AddTruss(pcModel, 1, 8);
	AddLamp(pcModel, .5, 4, 21.5, .45, gsRed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGantrySign(CModels* pcModels)
{
	const CTexture cScrawl(ScrawlTexture(Rgb(1, 1, 1), Open(), 6, 1.5));
	const int32 aiX[] = {2, 10};
	CModel*	pcModel;
	int32	i;
	int32	x;

	pcModel = pcModels->Add("gantry sign", 2);
	AddTruss(pcModel, 0, 16);
	pcModel->Box(.8, 5, 15.4, 15.2, 5.6, 21.4, [=](const SPoint& p, const SPoint& n)
	{
		if (n.y > .5)
		{
			if ((PyLesser(PyLesser(PyLesser(p.x - .8, 15.2 - p.x), p.z - 15.4), 21.4 - p.z) < .3) || (((2 < p.x) && (p.x < 9.6)) && !cScrawl.Get(p.x, p.z).bOpen && ((17 < p.z) && (p.z < 20.6))) || ((fabs(p.x - 12.4) < .4) && ((16.6 < p.z) && (p.z < 19.6))) || ((fabs(p.x - 12.4) < 1.3 - (p.z - 19.2) * .9) && (p.z > 19.2)))
			{
				return Rgb(214, 218, 194);
			}
			return Rgb(42, 92, 96);
		}
		return gsSteel;
	}, FK_BacklitSignBox)->Keep();
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		pcModel->Box(x, 5.8, 14.8, x + 3, 6.2, 15.2, gsWarmlamp)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCrashBarrels(CModels* pcModels)
{
	const float64	afX[] = {1.4, 4, 6.6};
	const float64	afX2[] = {1.4, 4, 6.6};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("crash barrels");
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 1.9, 1.2, 0, 3.8, [](const SPoint& p, const SPoint& n) { return ((1.4 < p.z) && (p.z < 2.4)) ? Rgb(230, 220, 190) : Rgb(206, 100, 58); }, FK_ConcreteBarrier);
	}
	for (i = 0; i < 3; i++)
	{
		x = afX2[i];
		pcModel->Cylinder(2, x, 1.9, 1, 3.8, 4, Rgb(40, 46, 50));
	}
	AddLamp(pcModel, 4, 1.9, 4.5, .5, gsAmber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeEmergencyPhone(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("emergency phone");
	pcModel->Box(3, .2, 0, 5, 1.6, 4, gsIndoorsGun, FK_Pole);
	pcModel->Box(2.4, .2, 4, 5.6, 2, 8, [](const SPoint& p, const SPoint& n)
	{
		if (n.y > .5)
		{
			if (p.z > 7)
			{
				return Rgb(255, 206, 120);
			}
			return (((3.2 < p.x) && (p.x < 4.8)) && ((4.6 < p.z) && (p.z < 6.6))) ? Rgb(26, 32, 36) : Rgb(214, 106, 60);
		}
		return Rgb(214, 106, 60);
	}, FK_Phone);
	pcModel->Box(2.6, .4, 8, 5.4, 1.8, 8.8, gsGlowamber, FK_BacklitSignBox)->Keep();
	pcModel->Box(3.8, 2, 4.8, 4.2, 2.3, 6.4, gsInk);
}


//////////////////////////////////////////////////////////////////////////
//
// By the railway and the motorway. A signal and what's at the motorway's sides take up no more than the edge.
//
//////////////////////////////////////////////////////////////////////////
static void MakeLines(CModels* pcModels)
{
	MakeRailSignal(pcModels);
	MakeRelayCabinet(pcModels);
	MakeBufferStop(pcModels);
	MakeGantryLeg(pcModels);
	MakeGantrySign(pcModels);
	MakeCrashBarrels(pcModels);
	MakeEmergencyPhone(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoofGarden(CModels* pcModels)
{
	const float64 afX[] = {1.4, 4, 6.6};
	const struct {float64 q; float64 z; SPaint sColour;}	asRows[] = {{2, 3.8, Rgb(196, 82, 58)}, {3.6, 4.4, Rgb(196, 82, 58)}, {5.4, 3.6, Rgb(206, 150, 70)}};
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	float64			x;
	float64			q;
	float64			z;
	SPaint			sColour;

	cRandom.Init(8);
	pcModel = pcModels->Add("roof garden", 1, 1, 2);
	AddOnRoofsBed(pcModel, &cRandom, .6);
	AddOnRoofsBed(pcModel, &cRandom, 4.4);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->ThinWire(SPoint(x, 1.5, 1.7), SPoint(x, 1.5, 6), gsPale);
	}
	pcModel->ThinWire(SPoint(1.4, 1.5, 5.8), SPoint(6.6, 1.5, 5.8), gsPale);
	for (i = 0; i < 3; i++)
	{
		q = asRows[i].q;
		z = asRows[i].z;
		sColour = asRows[i].sColour;
		pcModel->Ball(SPoint(q, 1.5, z), .35, sColour);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShackAerial(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("shack aerial");
	pcModel->Box(3.2, 1, 0, 4.8, 2.6, .6, Rgb(80, 76, 66), FK_CinderBlock);
	pcModel->Wire(SPoint(4, 1.8, .6), SPoint(4, 1.8, 7.4), gsPale, FK_Aerial, 2);
	pcModel->Wire(SPoint(2.1, 1.8, 6.6), SPoint(5.9, 1.8, 6.6), gsPale, FK_Aerial);
	pcModel->Wire(SPoint(2.4, 1.8, 5.2), SPoint(5.6, 1.8, 5.2), gsPale, FK_Aerial);
}


//////////////////////////////////////////////////////////////////////////
//
// The edge of a shack's roof: the same sheets as the rest of it, fAcross across the ribs and fOut past the wall, and darker where they end.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintShackEdge(const SPoint& n, float64 fAcross, float64 fOut, bool bRusted)
{
	SPaint	sSheet;
	float64	fRib;

	fRib = PyMod(fAcross, 1);
	sSheet = Times(bRusted ? Rgb(112, 60, 44) : Rgb(88, 106, 104), (fRib < .3) ? .68 : ((fRib < .6) ? 1.16 : 1));
	if (n.z < .5)
	{
		return Times(sSheet, .6);
	}
	return ((fOut > 1.3) && (fAcross > 5) && (fAcross < 6)) ? Times(Rgb(124, 72, 50), (fRib < .3) ? .68 : 1) : sSheet;		//Rust where the rain drips.
}


//////////////////////////////////////////////////////////////////////////
//
// What of a shack's roof sticks out past its walls: along its low side and its high one, along those it slopes past, to the left or the
// right as they're looked at, and round its corners, where the sheets go out from the wall or along it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeShackEaves(CModels* pcModels)
{
	const char*	aszSloping[] = {"shack eaves left", "shack eaves right"};
	CModel*		pcModel;
	float64		fLow;		//From where its lower step is, and its upper.
	float64		fHigh;
	int32		i;

	pcModel = pcModels->Add("shack eaves");
	pcModel->Box(0, 0, 0, 8, SHACK_EAVES_OUT, .98, [](const SPoint& p, const SPoint& n) { return PaintShackEdge(n, p.x, p.y, false); }, FK_ShackRoof);
	pcModel = pcModels->Add("shack eaves rusted");
	pcModel->Box(0, 0, 0, 8, SHACK_EAVES_OUT, .98, [](const SPoint& p, const SPoint& n) { return PaintShackEdge(n, p.x, p.y, true); }, FK_ShackRoof);
	for (i = 0; i < 2; i++)
	{
		fLow = (i == 0) ? 0 : 4;
		fHigh = 4 - fLow;
		pcModel = pcModels->Add(aszSloping[i]);
		pcModel->Box(fLow, 0, 0, fLow + 4, SHACK_EAVES_OUT, .98, [](const SPoint& p, const SPoint& n) { return PaintShackEdge(n, p.y, 0, false); }, FK_ShackRoof);
		pcModel->Box(fHigh, 0, 1, fHigh + 4, SHACK_EAVES_OUT, 1.98, [](const SPoint& p, const SPoint& n) { return PaintShackEdge(n, p.y, 0, false); }, FK_ShackRoof);
	}
	pcModel = pcModels->Add("shack eaves corner");
	pcModel->Box(0, 0, 0, SHACK_EAVES_OUT, SHACK_EAVES_OUT, .98, [](const SPoint& p, const SPoint& n) { return PaintShackEdge(n, p.x, p.y, false); }, FK_ShackRoof);
	pcModel = pcModels->Add("shack eaves corner across");
	pcModel->Box(0, 0, 0, SHACK_EAVES_OUT, SHACK_EAVES_OUT, .98, [](const SPoint& p, const SPoint& n) { return PaintShackEdge(n, p.y, p.x, false); }, FK_ShackRoof);
}


//////////////////////////////////////////////////////////////////////////
//
// A string of bare lamps under the edge of a shack's roof.
//
//////////////////////////////////////////////////////////////////////////
static void MakeShackLamps(CModels* pcModels)
{
	CModel*	pcModel;
	SPoint	sFrom;
	SPoint	sTo;
	int32	i;

	pcModel = pcModels->Add("shack lamps");
	pcModel->Room(0, 0, 0, 8, 1, 3, FK_Pole);
	for (i = 0; i < 4; i++)
	{
		sFrom = SPoint(i * 2, .5, 2.8 - 1.3 * sin(i * PI_MODEL / 4));
		sTo = SPoint((i + 1) * 2, .5, 2.8 - 1.3 * sin((i + 1) * PI_MODEL / 4));
		pcModel->Wire(sFrom, sTo, gsInk);
		if (i > 0)
		{
			pcModel->Ball(SPoint(sFrom.x, .6, sFrom.z - .4), .4, Rgb(250, 212, 130))->Keep(true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoofLounge(CModels* pcModels)
{
	const float64	afX[] = {.4, 6.5};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("roof lounge");
	pcModel->Box(.4, .6, .6, 7.4, 1.6, 4.2, Rgb(118, 76, 56), FK_BoothSeat);
	pcModel->Box(.4, 1.6, .6, 7.4, 3.6, 2, [](const SPoint& p, const SPoint& n) { return (fabs(p.x - 3.9) < .15) ? Rgb(92, 58, 46) : Rgb(132, 86, 62); }, FK_BoothSeat);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .6, .6, x + .9, 3.6, 3, Rgb(118, 76, 56), FK_BoothSeat);
	}
	x = 2.4;
	pcModel->Cylinder(2, x, 6, .9, 0, 2, Rgb(70, 82, 84), FK_Bin);
	pcModel->Box(4.6, 5.2, 0, 6.6, 7, 1.8, Rgb(74, 98, 104), FK_CardboardBox);
	pcModel->Cylinder(2, 5.6, 6, .3, 1.8, 2.7, Rgb(150, 162, 120));
	AddLamp(pcModel, 2.4, 6, 2.5, .5, gsGlowamber, FK_StreetLamp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTankPlatform(CModels* pcModels)
{
	const float64 afX[] = {1.2, 14.8};
	const float64 afY[] = {1.2, 14.8};
	const struct {float64 x; SPaint sColour;}	asRows[] = {{4.2, Rgb(104, 122, 118)}, {11.4, Rgb(86, 112, 116)}};
	const float64 afZ[] = {7.4, 9.4};
	const struct {float64 x; float64 y;}	asRows2[] = {{.8, 15.2}, {8, 15.2}, {15.2, 15.2}, {15.2, 8}, {15.2, .8}};
	const float64 afX2[] = {3, 4.6};
	CModel*	pcModel;
	int32	i;
	float64	x;
	int32	j;
	float64	y;
	SPaint	sColour;
	float64	z;
	SPoint	sA;
	SPoint	sB;

	pcModel = pcModels->Add("tank platform", 2, 2);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			AddPole(pcModel, x, y, 0, 5, .4, gsSteel, FK_SteelGirder);
		}
	}
	pcModel->Wire(SPoint(1.2, 14.8, .4), SPoint(14.8, 14.8, 4.8), gsMid);
	pcModel->Wire(SPoint(14.8, 14.8, .4), SPoint(14.8, 1.2, 4.8), gsMid);
	pcModel->Wire(SPoint(14.8, 14.8, .4), SPoint(1.2, 14.8, 4.8), gsMid);
	pcModel->Box(.6, .6, 5, 15.4, 15.4, 5.6, PaintGrate, FK_CatwalkGrating);
	for (i = 0; i < 2; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, 6, 3, 5.6, 13.6, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 2.6) < .25) ? Times(sColour, .7) : sColour; }, FK_RivetedPlate);
		pcModel->Cone(2, x, 6, 3, .8, 13.6, 14.8, Times(sColour, 1.15), FK_RivetedPlate);
	}
	pcModel->Cylinder(0, 6, 7.4, .45, 7, 9, gsCopper, FK_CoolingPipe);
	for (i = 0; i < 2; i++)
	{
		z = afZ[i];
		const struct {SPoint sA; SPoint sB;}	asRows2[] = {{SPoint(.8, 15.2, z), SPoint(15.2, 15.2, z)}, {SPoint(15.2, .8, z), SPoint(15.2, 15.2, z)}};

		for (j = 0; j < 2; j++)
		{
			sA = asRows2[j].sA;
			sB = asRows2[j].sB;
			pcModel->Wire(sA, sB, gsHazard, FK_Railing);
		}
	}
	for (i = 0; i < 5; i++)
	{
		x = asRows2[i].x;
		y = asRows2[i].y;
		AddPole(pcModel, x, y, 5.6, 9.4, .18, gsHazard, FK_Railing);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Wire(SPoint(x, 15.6, 0), SPoint(x, 15.6, 8), gsPale, FK_LadderRung);
	}
	for (i = 0; i < 6; i++)
	{
		pcModel->ThinWire(SPoint(3, 15.6, .8 + i * 1.2), SPoint(4.6, 15.6, .8 + i * 1.2), gsPale);
	}
	AddLamp(pcModel, 11.4, 6, 15.2, .5, gsRed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoofCatwalk(CModels* pcModels)
{
	const float64	afX[] = {1.4, 7.8, 14.2};
	const float64	afY[] = {2.1, 5.4};
	const float64	afY2[] = {2.2, 5.8};
	const float64	afZ[] = {5.2, 7};
	const float64	afX2[] = {.4, 5.4, 10.6, 15.6};
	const float64	afY3[] = {2.2, 5.8};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;
	float64			z;

	pcModel = pcModels->Add("roof catwalk", 2, 1, 2);
	pcModel->Box(0, 2, 3, 16, 6, CATWALK_DECK, PaintGrate, FK_CatwalkGrating);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 0, x + .5, y + .5, 3, gsSteel, FK_SteelGirder);
		}
	}
	for (i = 0; i < 2; i++)
	{
		y = afY2[i];
		for (j = 0; j < 2; j++)
		{
			z = afZ[j];
			pcModel->Wire(SPoint(0, y, z), SPoint(16, y, z), gsPale, FK_Railing);
		}
	}
	for (i = 0; i < 4; i++)
	{
		x = afX2[i];
		for (j = 0; j < 2; j++)
		{
			y = afY3[j];
			AddPole(pcModel, x, y, 3.5, 7, .18, gsPale, FK_Railing);
		}
	}
	pcModel->Cylinder(0, 4, 2.2, .5, 0, 16, gsCopper, FK_CoolingPipe);
}


//////////////////////////////////////////////////////////////////////////
//
// Up from the roof at the north to the end of a catwalk.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCatwalkSteps(CModels* pcModels)
{
	const float64	afX[] = {2.2, 5.8};
	CModel*			pcModel;
	float64			z;
	int32			i;

	pcModel = pcModels->Add("catwalk steps");
	for (i = 0; i < CATWALK_STEPS; i++)
	{
		z = CATWALK_DECK * (i + 1) / CATWALK_STEPS;
		pcModel->Box(2, i * 2, z - .5, 6, Lesser(i * 2 + 2.2, 8.0), z, PaintGrate, FK_CatwalkGrating);
	}
	for (i = 0; i < 2; i++)
	{
		pcModel->Wire(SPoint(afX[i], 0, .5), SPoint(afX[i], 8, 3), gsSteel, FK_SteelGirder, 2);
		pcModel->Box(afX[i] - .2, 6.8, 0, afX[i] + .3, 7.3, 3, gsSteel, FK_SteelGirder);
		pcModel->Wire(SPoint(afX[i], .5, 4.4), SPoint(afX[i], 8, 7), gsPale, FK_Railing);
		AddPole(pcModel, afX[i], .5, .8, 4.4, .22, gsPale, FK_Railing);
		AddPole(pcModel, afX[i], 4.2, 2, 5.7, .18, gsPale, FK_Railing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTrackingDish(CModels* pcModels)
{
	const float64 afX[] = {4.2, 10.8};
	const struct {float64 x; float64 z;}	asRows[] = {{-3.6, 0}, {3.6, 0}, {0, 4.6}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	z;

	pcModel = pcModels->Add("tracking dish", 2, 2);
	pcModel->Box(3, 3, 0, 13, 13, 1, gsConcrete, FK_Concrete);
	pcModel->Cylinder(2, 8, 8, 3, 1, 3.4, gsIndoorsGun, FK_Generator);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 3.6, 3.4, x + 1, 5.8, 11, gsHazard, FK_SteelGirder);
	}
	pcModel->Cylinder(0, 5, 10.6, .8, 4.2, 11.8, gsSteel, FK_SteelGirder);
	pcModel->Dish(SPoint(8, 13.2, 14.4), 7.4, SPoint(0, -1, -.45), 52, PaintDish, FK_MicrowaveDish);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		z = asRows[i].z;
		pcModel->Wire(SPoint(8 + x, 9.6 + z * .2, 11.4 + z), SPoint(8, 13.6, 13.6), gsPale, FK_SteelGirder);
	}
	pcModel->Ball(SPoint(8, 13.8, 13.8), .7, Rgb(206, 80, 62), FK_WarningBeacon)->Keep();
	pcModel->Box(12, 11.6, 1, 14.6, 13.4, 4.6, Rgb(92, 108, 106), FK_JunctionBox);
	pcModel->Box(12.4, 13.4, 3.4, 13, 13.5, 3.9, gsGlowcyan)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOnRoofs(CModels* pcModels)
{
	MakeRoofGarden(pcModels);
	MakeShackAerial(pcModels);
	MakeShackEaves(pcModels);
	MakeShackLamps(pcModels);
	MakeRoofLounge(pcModels);
	MakeTankPlatform(pcModels);
	MakeRoofCatwalk(pcModels);
	MakeCatwalkSteps(pcModels);
	MakeTrackingDish(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAlleyMattress(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("alley mattress");
	pcModel->Box(.6, .8, 0, 7.4, 4.4, .5, Rgb(112, 98, 72), FK_CardboardBox);
	pcModel->Box(.8, 1, .5, 7.2, 4.2, 1.4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x * 1.1, 1.4) < .2) ? Rgb(104, 112, 108) : Rgb(150, 150, 134); }, FK_Bunk);
	pcModel->Box(3, .9, 1.4, 7.3, 4.3, 1.8, Rgb(72, 86, 74), FK_Bunk);
	pcModel->Box(1, 1.4, 1.4, 2.4, 3.6, 2, Rgb(134, 120, 98));
	pcModel->Box(.8, 5, 0, 2.2, 6.2, 1.2, Rgb(84, 98, 98), FK_CardboardBox);
	pcModel->Ball(SPoint(1.5, 5.6, 1.6), .35, gsGlowamber, FK_PilotLight)->Keep();
	pcModel->Cylinder(2, 3.4, 5.4, .3, 0, 1.2, Rgb(88, 128, 100));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShoppingTrolley(CModels* pcModels)
{
	const float64	afX[] = {1.8, 5.6};
	const float64	afY[] = {2.2, 4.6};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("shopping trolley");
	AddWheels(pcModel, 1.8, 2.2, 5.6, 4.6, .4, .4);
	pcModel->Picture(SPoint(1.6, 4.9, 2), SPoint(6.4, 4.9, 2), SPoint(1.2, 5.1, 4.4), [](float64 u, float64 v) { return ((PyMod(u, .7) < .22) || (PyMod(v, .7) < .22)) ? gsOutdoorsChrome : Open(); }, FK_BikeRack);
	pcModel->Picture(SPoint(6.4, 4.9, 2), SPoint(6.4, 2, 2), SPoint(6.8, 5.1, 4.4), [](float64 u, float64 v) { return ((PyMod(u, .7) < .22) || (PyMod(v, .7) < .22)) ? gsOutdoorsChrome : Open(); }, FK_BikeRack);
	pcModel->Picture(SPoint(1.6, 2, 2), SPoint(6.4, 2, 2), SPoint(1.2, 1.8, 4.4), [](float64 u, float64 v) { return ((PyMod(u, .7) < .22) || (PyMod(v, .7) < .22)) ? gsOutdoorsChrome : Rgb(44, 52, 54); }, FK_BikeRack);
	pcModel->Box(1.6, 2, 1.7, 6.4, 4.9, 2, gsSteel, FK_BikeRack);
	pcModel->Wire(SPoint(1.2, 1.8, 4.6), SPoint(1.2, 5.1, 4.6), gsRed2, FK_Air, 2);
	AddBagin(pcModel, 3, 3.4);
	AddBagin(pcModel, 4.8, 3.3, Rgb(112, 92, 66));
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Wire(SPoint(x, y, .6), SPoint(x, y, 1.8), gsOutdoorsChrome);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBuskerKit(CModels* pcModels)
{
	const struct {float64 x; float64 y;}	asRows[] = {{2.4, 5}, {3.2, 5.6}, {4.4, 5.2}, {5, 5.8}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;

	pcModel = pcModels->Add("busker kit");
	pcModel->Box(1, 1, 0, 4, 2.8, 4.2, [](const SPoint& p, const SPoint& n)
	{
		if (n.y > .5)
		{
			return (PyHypot(p.x - 2.5, p.z - 1.7) < 1.2) ? Rgb(30, 36, 40) : Rgb(62, 72, 74);
		}
		return gsInk;
	}, FK_ReelTapeRecorder);
	AddKnobs(pcModel, 1.2, 3.8, 3.6, 2.8, 4);
	pcModel->Box(1.3, 2.8, 3.1, 1.6, 2.9, 3.3, gsRed)->Keep();
	AddPole(pcModel, 5.6, 2, 0, 6.6, .18, gsOutdoorsChrome);
	pcModel->Ball(SPoint(5.6, 2.3, 6.8), .4, gsInk);
	pcModel->Quad(SPoint(1.2, 4.6, .1), SPoint(6.2, 4.2, .1), SPoint(1.4, 6.6, .1), Rgb(104, 60, 66));
	pcModel->Box(1.2, 4.4, 0, 6.2, 6.4, .5, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(118, 58, 64) : gsInk; }, FK_CardboardBox);
	for (i = 0; i < 4; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		pcModel->Cylinder(2, x, y, .16, .5, .6, Rgb(220, 190, 100));
	}
	pcModel->ThinWire(SPoint(4.2, 1.6, 1), SPoint(5.6, 2, .3), gsInk);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBasementSteps(CModels* pcModels)
{
	const float64	afX[] = {.4, 4, 7.6};
	const float64	afZ[] = {2.4, 4.2};
	const float64	afZ2[] = {2.4, 4.2};
	CModel*			pcModel;
	int32			i;
	float64			x;
	float64			z;

	pcModel = pcModels->Add("basement steps");
	pcModel->Box(.2, .4, 0, 7.8, 4.8, .3, gsConcrete, FK_Concrete);
	pcModel->Picture(SPoint(.7, .8, .32), SPoint(7.4, .8, .32), SPoint(.7, 4.3, .32), DownTexture(6.7, Rgb(126, 134, 126)));
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		AddPole(pcModel, x, 4.6, .3, 4.2, .2, gsPale, FK_Railing);
	}
	AddPole(pcModel, 7.6, .7, .3, 4.2, .2, gsPale, FK_Railing);
	for (i = 0; i < 2; i++)
	{
		z = afZ[i];
		pcModel->Wire(SPoint(.4, 4.6, z), SPoint(7.6, 4.6, z), gsPale, FK_Railing);
	}
	for (i = 0; i < 2; i++)
	{
		z = afZ2[i];
		pcModel->Wire(SPoint(7.6, .7, z), SPoint(7.6, 4.6, z), gsPale, FK_Railing);
	}
	pcModel->Box(6.2, .3, 3, 7.2, .7, 5.4, gsGlowpink, FK_NeonSign)->Keep();
	pcModel->Box(1, .5, .3, 6, .7, .6, gsGlowamber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSubwayEntrance(CModels* pcModels)
{
	const float64 afY[] = {.8, 6};
	const CTexture cScrawl(ScrawlTexture(Rgb(1, 1, 1), Open(), 11, 1.1));
	const int32 aiX[] = {3, 7, 11};
	CModel*	pcModel;
	int32	i;
	float64	y;
	int32	x;

	pcModel = pcModels->Add("subway entrance", 2);
	pcModel->Box(0, .4, 0, 16, 6.4, .4, gsConcrete, FK_Concrete);
	pcModel->Picture(SPoint(1, 1, .42), SPoint(15, 1, .42), SPoint(1, 5.8, .42), DownTexture(14, Rgb(132, 142, 138)));
	pcModel->Box(0, .4, .4, 16, 1, 3.6, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.x, 2) < .2) || (p.z > 3.2)) ? Rgb(44, 58, 62) : Rgb(92, 116, 118); }, FK_Railing);
	pcModel->Box(0, 5.8, .4, 16, 6.4, 3.6, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.x, 2) < .2) || (p.z > 3.2)) ? Rgb(44, 58, 62) : Rgb(92, 116, 118); }, FK_Railing);
	pcModel->Box(15.4, .4, .4, 16, 6.4, 3.6, Rgb(92, 116, 118), FK_Railing);
	for (i = 0; i < 2; i++)
	{
		y = afY[i];
		AddPole(pcModel, .6, y, .4, 11, .3, gsSteel);
	}
	pcModel->Box(.2, .6, 9, 1, 6.2, 11.4, [=](const SPoint& p, const SPoint& n)
	{
		if ((fabs(n.x) > .5) && ((1.4 < p.y) && (p.y < 5.4)) && !cScrawl.Get(p.y, p.z).bOpen)
		{
			return Rgb(236, 226, 180);
		}
		return Rgb(54, 104, 116);
	}, FK_BacklitSignBox)->Keep();
	pcModel->Box(0, .5, 11.4, 1.2, 6.3, 11.8, gsGlowcyan, FK_NeonTube)->Keep();
	pcModel->Box(.4, 6.2, 9.2, .8, 6.5, 11.2, gsGlowcyan)->Keep();
	for (i = 0; i < 3; i++)
	{
		x = aiX[i];
		pcModel->Box(x, 1, 2.6, x + 1.6, 1.2, 3, gsWarmlamp, FK_FluorescentTube)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBarrelTable(CModels* pcModels)
{
	const struct {int32 x; float64 y;}	asRows[] = {{1, 2.2}, {7, 2.2}, {4, 6.8}};
	CModel*	pcModel;
	int32	i;
	int32	x;
	float64	y;

	pcModel = pcModels->Add("barrel table", 1, 1, 1);
	pcModel->Cylinder(2, 4, 3.6, 1.3, 0, 3.9, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 1.3) < .22) ? Times(gsTeal, .8) : Times(gsTeal, 1.25); }, FK_Bin);
	pcModel->Cylinder(2, 4, 3.6, 1.9, 3.9, 4.3, Rgb(124, 132, 122), FK_Counter);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		pcModel->Cylinder(2, x, y, .75, 2.1, 2.5, Rgb(150, 74, 56), FK_BarStool);
		AddPole(pcModel, x, y, 0, 2.1, .2, gsSteel, FK_BarStool);
	}
	pcModel->Cylinder(2, 3.4, 3.2, .28, 4.3, 5.2, Rgb(182, 146, 74));
	pcModel->Cylinder(2, 4.6, 3.8, .28, 4.3, 5.2, Rgb(182, 146, 74));
	pcModel->Box(3.9, 3, 4.3, 4.3, 3.4, 4.8, gsGlowamber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// A pole with eight panels of cloth held out from its top, in two colours.
//
//////////////////////////////////////////////////////////////////////////
static void AddUmbrella(CModel* pcModel, float64 fRadius, const SPaint& sPanel, const SPaint& sBetween)
{
	AddPole(pcModel, 4, 4, 0, 11.2, .2, Rgb(126, 110, 82), FK_Pole);
	pcModel->Cone(2, 4, 4, fRadius, .3, 9.2, 10.9, [=](const SPoint& p, const SPoint& n) { return (PyMod(atan2(p.y - 4, p.x - 4) / (PI_MODEL / 4), 2) < 1) ? sPanel : sBetween; }, FK_PatchedSheet);
}


//////////////////////////////////////////////////////////////////////////
//
// A small round table with a chair on each side of it, both facing the street.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCafeUmbrella(CModels* pcModels)
{
	const float64 afX[] = {1.25, 6.75};
	CModel*	pcModel;
	int32	i;
	float64	x;

	pcModel = pcModels->Add("cafe umbrella");
	pcModel->Cylinder(2, 4, 4, .9, 0, .3, gsSteel);
	pcModel->Room(3, 3, 0, 5, 5, 1, FK_Pole);
	pcModel->Cylinder(2, 4, 4, 1.5, 3.3, 3.6, Rgb(132, 134, 120), FK_Counter);
	pcModel->Cylinder(2, 3.3, 4.7, .3, 3.6, 4.3, Rgb(182, 146, 74));
	pcModel->Cylinder(2, 4.8, 3.9, .3, 3.6, 4.2, gsBone);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		AddPole(pcModel, x - .6, 3.5, 0, 2, .15, gsSteel);
		AddPole(pcModel, x + .6, 3.5, 0, 2, .15, gsSteel);
		AddPole(pcModel, x - .6, 4.9, 0, 2, .15, gsSteel);
		AddPole(pcModel, x + .6, 4.9, 0, 2, .15, gsSteel);
		pcModel->Box(x - .8, 3.3, 2, x + .8, 5.1, 2.3, Rgb(122, 74, 54), FK_BarStool)->Soften();
		pcModel->Box(x - .8, 3.1, 2.3, x + .8, 3.4, 4.4, Rgb(122, 74, 54), FK_BarStool);
	}
	AddUmbrella(pcModel, 3.8, Rgb(146, 70, 56), Rgb(172, 158, 128));
}


//////////////////////////////////////////////////////////////////////////
//
// Boxes of fruit and vegetables on two steps, in the shade.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMarketUmbrella(CModels* pcModels)
{
	const SPaints sGoods(Rgb(166, 84, 50), Rgb(182, 146, 70), Rgb(98, 124, 70), Rgb(140, 62, 62), Rgb(150, 116, 66));
	CModel*			pcModel;
	CPythonRandom	cRandom;
	SPaint			sColour;
	float64			fTop;
	int32			i;
	int32			j;

	cRandom.Init("market umbrella");
	pcModel = pcModels->Add("market umbrella");
	pcModel->Box(.6, 1.6, 0, 7.4, 3.6, 2.8, Rgb(112, 90, 64), FK_CardboardBox);
	pcModel->Box(.6, 4.4, 0, 7.4, 6.6, 1.6, Rgb(104, 82, 58), FK_CardboardBox);
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 2; j++)
		{
			sColour = Choice(&cRandom, sGoods);
			fTop = (j == 0) ? 2.8 : 1.6;
			pcModel->Box(.75 + i * 1.7, 1.75 + j * 2.8, fTop, 2.2 + i * 1.7, 3.45 + j * 2.95, fTop + .8, [=](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyMod(p.x * 3 + p.y * 5, 1.5) < .4)) ? Times(sColour, .72) : sColour; }, FK_CardboardBox);
		}
	}
	AddUmbrella(pcModel, 3.9, Rgb(82, 104, 76), Rgb(166, 158, 126));
	cRandom.Kill();
}


static const SPaint	gsTicketLight = {250, 150, 54, false};		//As strong as they're painted, or that would be taken for rust.
static const SPaint	gsTicketSign = {255, 150, 0, false};


//////////////////////////////////////////////////////////////////////////
//
// The steel under a ticket booth's windows and behind it: panels with a rib between them and a stripe.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintTicketSteel(const SPoint& p, const SPoint& n)
{
	float64	q;

	if (fabs(n.z) > .5)
	{
		return Rgb(58, 72, 74);
	}
	q = (fabs(n.y) > .5) ? p.x : p.y;
	if ((p.z < .5) || (fabs(q - 4) < .15))
	{
		return Rgb(34, 44, 48);
	}
	if ((2.5 < p.z) && (p.z < 2.9))
	{
		return Rgb(206, 146, 72);
	}
	return Rgb(92, 108, 106);
}


//////////////////////////////////////////////////////////////////////////
//
// A sign's lit band with a ticket on it, notched at both ends and with a line to tear it by.  u is from its middle.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintTicketSign(float64 u, float64 v)
{
	if ((v < .2) || (v > 1.4))
	{
		return Rgb(60, 72, 74);
	}
	if ((fabs(u) < 1.9) && (fabs(v - .8) < .48))
	{
		return ((fabs(u - .8) < .12) || ((fabs(u) > 1.6) && (fabs(v - .8) < .2))) ? gsTicketSign : Rgb(58, 40, 30);
	}
	return gsTicketSign;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever sells tickets stands in the middle of it, and is seen through its windows.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTicketBooth(CModels* pcModels)
{
	const float64	afX[] = {.6, 7};
	CModel*			pcModel;
	int32			i;
	int32			j;

	pcModel = pcModels->Add("ticket booth");
	pcModel->Box(.6, .6, 0, 7.4, 7.4, 3.4, PaintTicketSteel, FK_GuardBooth);
	pcModel->Box(.6, .6, 3.4, 7.4, .9, 10.8, PaintTicketSteel, FK_GuardBooth);
	pcModel->Box(.8, .8, 3.4, 7.2, 7.2, 10.8, gsTicketLight);		//The glass.  It has no cells, so it's as near as the middle, and whoever's there is in front of it.
	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Box(afX[i], afX[j], 3.4, afX[i] + .4, afX[j] + .4, 10.8, Rgb(98, 114, 112), FK_GuardBooth);
		}
	}
	pcModel->Box(.4, 7.2, 3.3, 7.6, 8, 3.7, Rgb(140, 154, 148), FK_GuardBooth);
	pcModel->Box(0, 0, 10.8, 8, 8, 12.4, [](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.z) > .5)
		{
			return Rgb(70, 86, 86);
		}
		return ((n.y > .5) || (fabs(n.x) > .5)) ? PaintTicketSign(((n.y > .5) ? p.x : p.y) - 4, p.z - 10.8) : Rgb(60, 72, 74);
	}, FK_GuardBooth);
	pcModel->ThinWire(SPoint(6.6, 1.2, 12.4), SPoint(6.6, 1.2, 14.6), Rgb(130, 144, 140));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetLife(CModels* pcModels)
{
	MakeAlleyMattress(pcModels);
	MakeShoppingTrolley(pcModels);
	MakeBuskerKit(pcModels);
	MakeBasementSteps(pcModels);
	MakeSubwayEntrance(pcModels);
	MakeBarrelTable(pcModels);
	MakeCafeUmbrella(pcModels);
	MakeMarketUmbrella(pcModels);
	MakeTicketBooth(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// What's anywhere outside, and other designs of some of the others.
//
//////////////////////////////////////////////////////////////////////////
void AddOutdoorModels(CModels* pcModels)
{
	MakeDesigns(pcModels);
	MakeDeliveryCart(pcModels);
	MakeDeadVehicles(pcModels);
	MakeStreetMachines(pcModels);
	MakeSigns(pcModels);
	MakeRoadWorks(pcModels);
	MakeParks(pcModels);
	MakeCanal(pcModels);
	MakeWorksYards(pcModels);
	MakeLines(pcModels);
	MakeOnRoofs(pcModels);
	MakeStreetLife(pcModels);
}

