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


const SPaint	gsGold = {222, 176, 84, false};
const SPaint	gsBrass = {190, 148, 78, false};
const SPaint	gsTreasuresChrome = {176, 194, 204, false};
const SPaint	gsSilver = {190, 200, 206, false};
const SPaint	gsLacquer = {120, 34, 40, false};
const SPaint	gsJade = {74, 168, 122, false};
const SPaint	gsPlinth = {58, 70, 80, false};
const SPaint	gsPlinth2 = {84, 100, 112, false};
const SPaint	gsLit = {120, 226, 232, false};
const SPaint	gsTreasuresWarm = {250, 206, 130, false};
const SPaint	gsTreasuresPink = {246, 92, 170, false};
const SPaint	gsBlacked = {26, 30, 36, false};
const SPaint	gsGlass = {150, 214, 224, false};


//////////////////////////////////////////////////////////////////////////
//
// Metal: light from above, dark under it.
//
//////////////////////////////////////////////////////////////////////////
static CPaint ShinyPaint(const SPaint& sColour, float64 up = 1.45, float64 fDown = .55)
{
	return CPaint([=](const SPoint& p, const SPoint& n) { return Times(sColour, (n.z > .55) ? up : ((n.z < -.2) ? fDown : 1 + .35 * n.y - .25 * n.x)); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPlinth(CSolids* pcParts, float64 w, float64 d, float64 h, const SPaint& sLit = gsLit)
{
	pcParts->Box(0, 0, 0, w, d, .5, Times(gsPlinth, .7), FK_Counter);
	pcParts->Box(.25, .25, .5, w - .25, d - .25, h - .4, [](const SPoint& p, const SPoint& n) { return (fabs(n.x) > .5) ? Times(gsPlinth, .8) : gsPlinth; }, FK_Counter);
	pcParts->Box(0, 0, h - .4, w, d, h, gsPlinth2, FK_Counter);
	pcParts->Box(.25, d - .25, h - .75, w - .25, d - .2, h - .5, sLit)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// A glass case: only its edges, with some light along them.
//
//////////////////////////////////////////////////////////////////////////
static void AddCase(CSolids* pcParts, float64 x0, float64 y0, float64 z0, float64 x1, float64 y1, float64 z1, const SPaint& sColour = Rgb(150, 176, 184))
{
	const float64	afX[] = {x0, x1, x1, x0};
	const float64	afY[] = {y0, y0, y1, y1};
	int32			iNext;
	int32			i;

	for (i = 0; i < 4; i++)
	{
		pcParts->ThinWire(SPoint(afX[i], afY[i], z0), SPoint(afX[i], afY[i], z1), sColour);
	}
	for (i = 0; i < 4; i++)
	{
		iNext = (i + 1) % 4;
		pcParts->ThinWire(SPoint(afX[i], afY[i], z0), SPoint(afX[iNext], afY[iNext], z0), sColour);
	}
	for (i = 0; i < 4; i++)
	{
		iNext = (i + 1) % 4;
		pcParts->ThinWire(SPoint(afX[i], afY[i], z1), SPoint(afX[iNext], afY[iNext], z1), gsGlass);
	}
	pcParts->Room(x0, y0, z0, x1, y1, z1, FK_Shelf);
}


//////////////////////////////////////////////////////////////////////////
//
// A ring that leans: fTip degrees from level, towards fWay.
//
//////////////////////////////////////////////////////////////////////////
static void AddTilted(CSolids* pcParts, const SPoint& sMiddle, float64 fRadius, float64 fTip, float64 fWay, const SPaint& sColour, int32 iWires = 18, int32 iWide = 1, bool bKeep = false)
{
	SPoint	sFrom;
	SPoint	sTo;
	float64	a;
	float64	b;
	float64	t;
	float64	x;
	float64	y;
	float64	z;
	int32	i;

	a = PyRadians(fTip);
	b = PyRadians(fWay);
	for (i = 0; i <= iWires; i++)
	{
		t = i * 2 * PI_MODEL / iWires;
		x = fRadius * cos(t);
		y = fRadius * sin(t);
		z = x * sin(a);
		x = x * cos(a);
		sTo = SPoint(sMiddle.x + x * cos(b) - y * sin(b), sMiddle.y + x * sin(b) + y * cos(b), sMiddle.z + z);
		if (i > 0)
		{
			pcParts->Wire(sFrom, sTo, sColour, FK_Air, iWide)->Keep(bKeep);
		}
		sFrom = sTo;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintGlow(const SPoint& p, const SPoint& n)
{
	if (sin(p.x * 5 + p.z * 7) + cos(p.y * 6 - p.z * 3) > .7)
	{
		return Rgb(150, 250, 190);
	}
	return (n.z > .2) ? Rgb(70, 190, 140) : Rgb(40, 128, 108);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintTank(const SPoint& p, const SPoint& n)
{
	const struct {float64 x; float64 y;}	asRows[] = {{-1.2, 8.3}, {.4, 6.2}, {2.2, 9}, {1.4, 4}, {3.6, 7.2}, {-.4, 3.2}, {4.6, 4.6}, {2.7, 2.6}};
	const SPaint asColours[] = {gsTreasuresPink, Rgb(250, 170, 220), Rgb(170, 250, 250)};
	float64	a;
	float64	z;
	int32	i;
	float64	x;
	float64	y;
	float64	u;
	float64	v;
	SPaint	sColour;

	a = atan2(n.y, n.x) * 1.9;
	z = p.z;
	for (i = 0; i < 8; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		u = a - x;
		v = z - y;
		sColour = asColours[i % 3];
		if (((0 <= v) && (v < .75)) && (u * u + PySquare(v * 1.1) < .5))
		{
			return sColour;
		}
		if (((-1.5 < v) && (v < 0)) && (fabs(u) < .55) && (PyMod(u * 4 + sin(v * 5), 1.5) < .45))
		{
			return Times(sColour, .7);
		}
	}
	return (PyMod(z * 1.7 + a, 2.4) > .5) ? Rgb(24, 78, 128) : Rgb(30, 96, 146);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintOrchids(const SPoint& p, const SPoint& n)
{
	const struct {float64 a; float64 b;}	asRows[] = {{1, 6.6}, {2.1, 5.6}, {3.2, 6.9}, {4.1, 5.8}, {1.4, 4.9}, {3, 4.7}};
	const SPaint asColours[] = {gsTreasuresPink, Rgb(240, 236, 250), Rgb(196, 120, 250)};
	float64	x;
	float64	z;
	int32	i;
	float64	a;
	float64	b;
	float64	q;

	x = p.x;
	z = p.z;
	if (n.y < .5)
	{
		return Times(gsPlinth, .8);
	}
	if ((x < .25) || (x > 4.75) || (z < 3) || (z > 7.7))
	{
		return gsPlinth2;
	}
	for (i = 0; i < 6; i++)
	{
		a = asRows[i].a;
		b = asRows[i].b;
		q = PyHypot(x - a, (z - b) * 1.15);
		if (q < .16)
		{
			return Rgb(255, 226, 120);
		}
		if (q < .52)
		{
			return asColours[i % 3];
		}
		if ((fabs(x - a - (z - b) * .1) < .09) && (z < b))
		{
			return Rgb(74, 158, 96);
		}
	}
	if (z < 3.7 + .4 * sin(x * 5))
	{
		return Rgb(52, 110, 82);
	}
	return (PyMod(x + z, 1.6) > .3) ? Rgb(38, 58, 80) : Rgb(48, 72, 94);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintMoss(const SPoint& p, const SPoint& n)
{
	float64	x;
	float64	z;
	float64	h;

	x = p.x;
	z = p.z;
	if ((n.y < .5) || (x < .3) || (x > 6.3) || (z < 4.3) || (z > 8.5))
	{
		return gsBlacked;
	}
	h = sin(x * 1.9 + 1) * 1.1 + z - 6.6;
	if (h > .5)
	{
		return Rgb(84, 176, 104);
	}
	if (h > -.1)
	{
		return Rgb(196, 206, 96);
	}
	return (cos(x * 1.3) + z - 5.4 > 0) ? Rgb(54, 132, 112) : Rgb(38, 88, 98);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintPaint(const SPoint& p, const SPoint& n)
{
	float64	x;
	float64	z;

	x = p.x;
	z = p.z;
	if ((n.y < .5) || (x < .22) || (x > 6.78) || (z < 3.4) || (z > 10.2))
	{
		return gsBlacked;
	}
	if (PyHypot(x - 4.9, z - 8.2) < 1.15)
	{
		return Rgb(236, 96, 70);
	}
	if (fabs(z - 5.2 - .55 * x) < .28)
	{
		return Rgb(240, 214, 140);
	}
	if (z < 4.8 + .4 * sin(x * 1.4))
	{
		return Rgb(30, 44, 62);
	}
	if ((x < 2.2) && (z > 6.8))
	{
		return Rgb(54, 160, 168);
	}
	if (((2 < x) && (x < 3.6)) && ((4.9 < z) && (z < 7.4)))
	{
		return Rgb(224, 176, 70);
	}
	return (x > 3) ? Rgb(188, 180, 160) : Rgb(92, 112, 140);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintStone(const SPoint& p, const SPoint& n)
{
	return Times(Rgb(126, 134, 128), ((n.z > .4) ? 1.2 : 1) * ((sin(p.x * 9) + cos(p.z * 8 + p.y * 5) > 1.2) ? .82 : 1));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint ScalePaint(const SPaint& sA, const SPaint& sB)
{
	return CPaint([=](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .62) < .4) ? sA : sB; });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSword(CSolids* pcParts, float64 z, const SPaint& sColour)
{
	pcParts->Wire(SPoint(.3, 1.5, z), SPoint(4.4, 1.5, z + .35), sColour, FK_Pole, 2);
	pcParts->Wire(SPoint(4.4, 1.5, z + .35), SPoint(6.5, 1.5, z + .1), Rgb(220, 190, 120), FK_Air, 2);
	pcParts->Box(4.2, 1.3, z, 4.5, 1.8, z + .7, gsGold);
	pcParts->ThinWire(SPoint(.3, 1.6, z + .3), SPoint(3.9, 1.6, z + .6), Rgb(236, 240, 244));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPoint GetArm(int32 a, float64 q, float64 z)
{
	return SPoint(2.2 + q * cos(PyRadians(a)), 2.2 + q * sin(PyRadians(a)), z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddS(CSolids* pcParts)
{
	AddPlinth(pcParts, 2.4, 2.4, 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintFace(const SPoint& p, const SPoint& n)
{
	if (n.y > .5)
	{
		return (PyHypot(p.x - 1.2, p.z - 5.6) < .5) ? Rgb(240, 234, 214) : gsGold;
	}
	return Times(gsGold, 1.2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBlue(const SPoint& p, const SPoint& n)
{
	if ((sin(atan2(n.y, n.x) * 3 + p.z * 2.4) < .35) && (PyMod(p.z, 1.3) > .16))
	{
		return Rgb(236, 238, 234);
	}
	return Rgb(44, 84, 176);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintRock(const SPoint& p, const SPoint& n)
{
	if (n.z > .4)
	{
		return Rgb(130, 122, 132);
	}
	return (sin(p.x * 11) * cos(p.z * 9) > .72) ? Rgb(240, 140, 70) : Rgb(66, 62, 74);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGlowingBonsai(CModels* pcModels)
{
	const struct {SPoint sA; SPoint sB;}	asRows[] =
	{
		{SPoint(1.8, 1.6, 3.9), SPoint(1.4, 1.6, 4.8)},
		{SPoint(1.4, 1.6, 4.8), SPoint(2.1, 1.6, 5.6)},
		{SPoint(2.1, 1.6, 5.6), SPoint(1.9, 1.6, 6.5)},
		{SPoint(1.7, 1.6, 5.1), SPoint(.9, 1.6, 5.5)},
	};
	const struct {SPoint sC; float64 q;}	asRows2[] = {{SPoint(.95, 1.6, 5.9), .6}, {SPoint(2.6, 1.7, 6.1), .62}, {SPoint(1.8, 1.5, 6.9), .75}};
	CModel*	pcModel;
	int32	i;
	SPoint	sA;
	SPoint	sB;
	SPoint	sC;
	float64	q;

	pcModel = pcModels->Add("glowing bonsai", 1, 1, 1);
	AddPlinth(pcModel, 3.6, 3.2, 3.2);
	pcModel->Box(.7, .7, 3.2, 2.9, 2.5, 3.9, Rgb(52, 74, 92), FK_PottedPlant);
	for (i = 0; i < 4; i++)
	{
		sA = asRows[i].sA;
		sB = asRows[i].sB;
		pcModel->Wire(sA, sB, Rgb(120, 96, 84), FK_PottedPlant, 2);
	}
	for (i = 0; i < 3; i++)
	{
		sC = asRows2[i].sC;
		q = asRows2[i].q;
		pcModel->Ball(sC, q, PaintGlow, FK_PottedPlant)->Keep();
	}
	AddCase(pcModel, .2, .2, 3.2, 3.4, 3, 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeJellyfishColumn(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("jellyfish column", 1, 1, 1);
	pcModel->Cylinder(2, 1.9, 1.9, 1.85, 0, 1, gsPlinth, FK_Counter);
	pcModel->Cylinder(2, 1.9, 1.9, 1.9, 1, 1.25, gsLit)->Keep();
	pcModel->Cylinder(2, 1.9, 1.9, 1.6, 1.2, 10.2, PaintTank, FK_Counter)->Keep();
	pcModel->Cylinder(2, 1.9, 1.9, 1.85, 10.2, 11, ShinyPaint(gsPlinth2), FK_Counter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOrchidCase(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("orchid case");
	pcModel->Box(0, 0, 0, 5, 2.4, 2.8, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && ((PyMod(p.x, 2.5) < .12) || (p.z < .4))) ? Times(gsPlinth, .75) : gsPlinth; }, FK_Counter);
	pcModel->Box(0, 0, 2.8, 5, 2.4, 7.9, PaintOrchids, FK_Counter)->Keep();
	pcModel->Box(0, 0, 7.9, 5, 2.4, 8.3, gsPlinth2, FK_Counter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMossPicture(CModels* pcModels)
{
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	float64			fRandom;
	float64			fRandom2;
	SPaint			sRandom;

	cRandom.Init(5);
	pcModel = pcModels->Add("moss picture");
	pcModel->Box(0, 0, 4, 6.6, .5, 8.8, PaintMoss, FK_Poster);
	for (i = 0; i < 14; i++)
	{
		fRandom = cRandom.Random();
		fRandom2 = cRandom.Random();
		sRandom = Choice(&cRandom, SPaints(Rgb(120, 200, 110), Rgb(70, 160, 120), Rgb(210, 214, 110)));
		pcModel->Ball(SPoint(.6 + fRandom * 5.4, .5, 4.6 + fRandom2 * 3.6), .28, sRandom);
	}
	pcModel->Wire(SPoint(.4, .7, 9.1), SPoint(6.2, .7, 9.1), gsLit, FK_Air, 2)->Keep();
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLiving(CModels* pcModels)
{
	MakeGlowingBonsai(pcModels);
	MakeJellyfishColumn(pcModels);
	MakeOrchidCase(pcModels);
	MakeMossPicture(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChromeFigure(CModels* pcModels)
{
	const struct {SPoint sA; SPoint sB;}	asRows[] =
	{
		{SPoint(.8, 1.4, 6.8), SPoint(.2, 1.6, 8.2)},
		{SPoint(.2, 1.6, 8.2), SPoint(.7, 1.6, 9.4)},
		{SPoint(2.2, 1.4, 6.8), SPoint(2.8, 1.7, 8)},
		{SPoint(2.8, 1.7, 8), SPoint(2.2, 1.7, 9.4)},
	};
	CModel*	pcModel;
	int32	i;
	SPoint	sA;
	SPoint	sB;

	const CPaint	cC(ShinyPaint(gsTreasuresChrome, 1.35, .45));
	pcModel = pcModels->Add("chrome figure");
	pcModel->Room(1, 2, 7, 2, 3, 8, FK_LampPost);
	AddPlinth(pcModel, 3, 3, 1.6);
	pcModel->Cone(2, 1.2, 1.5, .3, .42, 1.6, 4, cC, FK_LampPost);
	pcModel->Cone(2, 1.9, 1.4, .25, .4, 1.6, 4, cC, FK_LampPost);
	pcModel->Ball(SPoint(1.5, 1.45, 4.5), .72, cC, FK_LampPost);
	pcModel->Cone(2, 1.5, 1.45, .45, .8, 4.6, 6.6, cC, FK_LampPost);
	pcModel->Ball(SPoint(1.5, 1.45, 6.6), .78, cC);
	pcModel->Ball(SPoint(1.6, 1.5, 7.9), .52, cC, FK_LampPost);
	for (i = 0; i < 4; i++)
	{
		sA = asRows[i].sA;
		sB = asRows[i].sB;
		pcModel->Wire(sA, sB, gsTreasuresChrome, FK_LampPost, 2);
	}
	AddTilted(pcModel, SPoint(1.45, 1.6, 9.5), .75, 20, 30, Rgb(230, 240, 244), 12);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNeonSculpture(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("neon sculpture");
	AddPlinth(pcModel, 3.8, 3.4, 1.4, gsTreasuresPink);
	pcModel->Wire(SPoint(1.2, 1.7, 1.4), SPoint(1.2, 1.7, 2.4), gsTreasuresChrome, FK_LampPost);
	pcModel->Wire(SPoint(2.6, 1.7, 1.4), SPoint(2.6, 1.7, 2.4), gsTreasuresChrome, FK_LampPost);
	AddTilted(pcModel, SPoint(1.9, 1.7, 4.6), 1.9, 78, 0, gsTreasuresPink, 18, 2, true);
	AddTilted(pcModel, SPoint(1.9, 1.7, 5.4), 1.6, 62, 50, Rgb(110, 240, 250), 18, 2, true);
	AddTilted(pcModel, SPoint(1.9, 1.7, 6.4), 1.1, 84, 100, Rgb(250, 226, 120), 18, 2, true);
	pcModel->Room(1, 1, 2, 3, 3, 8, FK_StreetLamp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CModel* AddRingStand(CModels* pcModels, const char* szName)
{
	CModel*	pcModel;

	pcModel = pcModels->Add(szName);
	AddPlinth(pcModel, 3.6, 3.6, 1.6, gsTreasuresWarm);
	pcModel->Cone(2, 1.8, 1.8, .7, .25, 1.6, 2.6, ShinyPaint(gsBrass), FK_LampPost);
	pcModel->Ball(SPoint(1.8, 1.8, 4.9), .62, ShinyPaint(gsGold), FK_LampPost);
	pcModel->Room(1, 1, 2, 3, 3, 7, FK_LampPost);
	return pcModel;
}


//////////////////////////////////////////////////////////////////////////
//
// Only what the rings go round: they're drawn over it, from Pictures/Turning.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBrassRings(CModels* pcModels)
{
	AddRingStand(pcModels, "brass rings");
}


//////////////////////////////////////////////////////////////////////////
//
// The outer one is upright, so half a turn brings it back to where it was.
// The middle one goes the other way.
//
//////////////////////////////////////////////////////////////////////////
void AddRingModels(CModels* pcModels, int32 iWays)
{
	CModel*	pcModel;
	CChars	szName;
	float64	fDegrees;
	size	uiFirst;
	size	ui;
	int32	i;

	for (i = 0; i < iWays; i++)
	{
		fDegrees = 360.0 * i / iWays;
		szName.Init("brass rings ");
		szName.Append(i);
		pcModel = AddRingStand(pcModels, szName.Text());
		szName.Kill();
		uiFirst = pcModel->NumSolids();
		AddTilted(pcModel, SPoint(1.8, 1.8, 4.9), 2.1, 90, 20 + fDegrees / 2, gsBrass, 18, 2);
		AddTilted(pcModel, SPoint(1.8, 1.8, 4.9), 1.75, 55, 70 - fDegrees, gsGold, 18, 2);
		AddTilted(pcModel, SPoint(1.8, 1.8, 4.9), 1.4, 20, 130 + fDegrees, Rgb(240, 206, 130), 18, 2);
		for (ui = uiFirst; ui < pcModel->NumSolids(); ui++)
		{
			pcModel->GetSolid(ui)->Turn(0, 1.8, 1.8);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBigPainting(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("big painting");
	pcModel->Room(0, 0, 11, 1, 1, 12, FK_Poster);
	pcModel->Box(0, 0, 3.2, 7, .5, 10.4, PaintPaint, FK_Poster);
	pcModel->Wire(SPoint(1.6, .9, 10.9), SPoint(5.4, .9, 10.9), Rgb(250, 226, 170), FK_Air, 2)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStoneHead(CModels* pcModels)
{
	const float64	afX[] = {1, 2.45};
	const float64	afX2[] = {.5, 3.2};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("stone head");
	AddPlinth(pcModel, 4, 4, 1.8, gsTreasuresWarm);
	pcModel->Box(.8, .8, 1.8, 3.2, 3, 5, PaintStone, FK_Counter);
	pcModel->Ball(SPoint(2, 1.9, 5.3), 1.42, PaintStone, FK_Counter);
	pcModel->Box(1.7, 3, 3.5, 2.3, 3.55, 4.9, PaintStone);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 3, 4.6, x + .55, 3.06, 5, Rgb(52, 60, 60));
	}
	pcModel->Box(.85, 2.98, 5, 3.15, 3.35, 5.35, PaintStone);
	pcModel->Box(1.35, 3, 2.7, 2.65, 3.08, 2.95, Rgb(62, 70, 68));
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x, 1.4, 3, x + .3, 2.4, 5, PaintStone);
	}
	pcModel->ThinWire(SPoint(2.6, 3.1, 6.2), SPoint(3, 3.1, 4.9), Rgb(70, 78, 76));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArt(CModels* pcModels)
{
	MakeChromeFigure(pcModels);
	MakeNeonSculpture(pcModels);
	MakeBrassRings(pcModels);
	MakeBigPainting(pcModels);
	MakeStoneHead(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSamuraiArmour(CModels* pcModels)
{
	const float64 afX[] = {1.2, 2.6};
	const float64 afX2[] = {.8, 1.85, 2.9};
	const float64 afX3[] = {.15, 3.6};
	const struct {SPoint sA; SPoint sB;}	asRows[] = {{SPoint(2.1, 2.2, 8.6), SPoint(1.2, 2.2, 9.8)}, {SPoint(2.5, 2.2, 8.6), SPoint(3.4, 2.2, 9.8)}};
	const float64 afX4[] = {1.8, 2.55};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPoint	sA;
	SPoint	sB;

	const CPaint	cGlow(ShinyPaint(gsGold));
	pcModel = pcModels->Add("samurai armour");
	pcModel->Box(.3, .3, 0, 4.3, 3, 1.6, [](const SPoint& p, const SPoint& n) { return ((p.z > 1.3) || (p.z < .25)) ? gsGold : gsLacquer; }, FK_Counter);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 1, 1.6, x + .8, 2, 3.4, ScalePaint(gsGold, gsLacquer), FK_LampPost);
	}
	for (i = 0; i < 3; i++)
	{
		x = afX2[i];
		pcModel->Box(x, .7, 3, x + .9, 2.4, 4.5, ScalePaint(gsGold, gsLacquer), FK_LampPost);
	}
	pcModel->Box(1.1, .8, 4.4, 3.5, 2.2, 6.9, ScalePaint(gsGold, Rgb(70, 26, 34)), FK_LampPost);
	for (i = 0; i < 2; i++)
	{
		x = afX3[i];
		pcModel->Box(x, .8, 5, x + .85, 2.2, 7, ScalePaint(gsGold, gsLacquer), FK_LampPost);
	}
	pcModel->Ball(SPoint(2.3, 1.5, 8), .85, [=](const SPoint& p, const SPoint& n)
	{
		if (p.z > 7.8)
		{
			return cGlow.Get(p, n);
		}
		return (n.y > .3) ? gsBlacked : gsLacquer;
	}, FK_LampPost);
	pcModel->Box(1.2, .7, 7.6, 3.4, 2.1, 7.9, gsLacquer);
	for (i = 0; i < 2; i++)
	{
		sA = asRows[i].sA;
		sB = asRows[i].sB;
		pcModel->Wire(sA, sB, Rgb(250, 214, 120), FK_Air, 2);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX4[i];
		pcModel->Box(x, 2.3, 7.75, x + .25, 2.4, 7.95, Rgb(255, 96, 70))->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeOldSwords(CModels* pcModels)
{
	const float64	afX[] = {1.3, 4.9};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("old swords");
	pcModel->Box(.2, .2, 0, 6.4, 2.2, 3.4, [](const SPoint& p, const SPoint& n)
	{
		if ((p.z > 3.1) || ((n.y > .5) && (PyMod(p.x, 2.1) < .12)))
		{
			return gsGold;
		}
		return (n.y > .5) ? gsLacquer : Times(gsLacquer, .7);
	}, FK_Counter);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .7, 3.4, x + .4, 1.6, 6.6, gsBlacked, FK_Pole);
	}
	AddSword(pcModel, 4.3, Rgb(60, 70, 96));
	AddSword(pcModel, 5.8, Rgb(128, 40, 44));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintInk(const SPoint& p, const SPoint& n)
{
	return (n.z > .5) ? Rgb(62, 74, 92) : gsBlacked;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGrandPiano(CModels* pcModels)
{
	const float64	afX[] = {.7, 6.3, 3};
	const float64	afY[] = {5.8, 5.8, 1.2};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("grand piano");
	pcModel->Room(0, 0, 0, 7, 7, 1, FK_Counter);
	pcModel->Box(.1, 2.9, 2.6, 6.9, 5.4, 3.9, PaintInk, FK_Counter);
	pcModel->Box(.1, .6, 2.6, 4.6, 2.9, 3.9, PaintInk, FK_Counter);
	pcModel->Cylinder(2, 4.4, 2.9, 2.4, 2.6, 3.9, PaintInk);
	pcModel->Box(.1, 5.4, 2.6, 6.9, 6.6, 3.2, gsBlacked, FK_Counter);
	pcModel->Box(.4, 5.45, 3.2, 6.6, 6.5, 3.3, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyMod(p.x, .42) < .16) && (p.y < 6.1)) ? gsBlacked : Rgb(232, 228, 214); });
	pcModel->Box(.4, .9, 3.9, 4.4, 4.8, 3.95, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .5) < .2) ? gsGold : Rgb(120, 84, 50); });
	pcModel->Picture(SPoint(.1, .6, 4), SPoint(.1, 5, 4), SPoint(3.4, .6, 7.6), [](float64 u, float64 v) { return ((u < .3) || (v > 4.6)) ? Rgb(78, 94, 116) : Rgb(40, 48, 60); });
	pcModel->ThinWire(SPoint(4.4, 3.4, 3.9), SPoint(2.4, 3.4, 6.3), gsTreasuresChrome);
	for (i = 0; i < 3; i++)
	{
		pcModel->Cylinder(2, afX[i], afY[i], .3, 0, 2.6, ShinyPaint(Rgb(70, 82, 98)), FK_LampPost);
	}
	pcModel->ThinWire(SPoint(3.5, 5.6, 2.6), SPoint(3.5, 5.6, .4), gsGold, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddCrystals(CSolids* pcParts)
{
	const struct {float64 fOut; float64 z; int32 iNum;}	asRings[] = {{2.7, 10.7, 14}, {1.9, 10, 10}, {1.1, 9.3, 6}, {.2, 8.8, 1}, {1.6, 12, 8}};
	float64	a;
	int32	i;
	int32	k;

	for (i = 0; i < 5; i++)
	{
		for (k = 0; k < asRings[i].iNum; k++)
		{
			a = k * 2 * PI_MODEL / asRings[i].iNum;
			pcParts->Ball(SPoint(3.5 + asRings[i].fOut * cos(a), 3.5 + asRings[i].fOut * sin(a), asRings[i].z), .27, (k % 2 != 0) ? Rgb(250, 246, 220) : Rgb(170, 226, 250))->Keep();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCrystalChandelier(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("crystal chandelier", 1, 1, 1);
	pcModel->Wire(SPoint(3.5, 3.5, 12), SPoint(3.5, 3.5, 14), gsGold, FK_Air, 2);
	pcModel->Cone(2, 3.5, 3.5, .3, .7, 10.4, 12.4, ShinyPaint(gsGold));
	pcModel->Ring(SPoint(3.5, 3.5, 11.1), 2.7, gsGold, FK_Air, 16, false, 2);
	pcModel->Ring(SPoint(3.5, 3.5, 12.3), 1.6, gsGold);
	AddCrystals(pcModel);
	pcModel->Room(1, 1, 10, 6, 6, 12, FK_StreetLamp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBrassPlanetarium(CModels* pcModels)
{
	const struct {int32 a; float64 q; float64 z; float64 s; SPaint sColour;}	asRows[] =
	{
		{20, 1.5, 4.3, .3, Rgb(190, 120, 80)},
		{110, 1.9, 4, .38, Rgb(90, 160, 200)},
		{200, 1.7, 4.6, .34, Rgb(206, 100, 70)},
		{300, 1.9, 3.7, .5, Rgb(226, 196, 140)},
	};
	CModel*	pcModel;
	int32	i;
	int32	a;
	float64	q;
	float64	z;
	float64	s;
	SPaint	sColour;

	pcModel = pcModels->Add("brass planetarium", 1, 1, 2);
	pcModel->Cone(2, 2.2, 2.2, 1.9, 1.5, 0, .8, ShinyPaint(gsPlinth2), FK_Counter);
	pcModel->Cylinder(2, 2.2, 2.2, 1.2, .8, 2.4, [](const SPoint& p, const SPoint& n) { return (PyMod(atan2(n.y, n.x) * 4, 1) < .6) ? gsBrass : Times(gsBrass, .5); }, FK_LampPost);
	pcModel->Cylinder(2, 2.2, 2.2, .3, 2.4, 5, ShinyPaint(gsBrass), FK_LampPost);
	pcModel->Ball(SPoint(2.2, 2.2, 5.6), .8, Rgb(255, 214, 110), FK_StreetLamp)->Keep();
	pcModel->Ring(SPoint(2.2, 2.2, 4.4), 2, gsBrass);
	for (i = 0; i < 4; i++)
	{
		a = asRows[i].a;
		q = asRows[i].q;
		z = asRows[i].z;
		s = asRows[i].s;
		sColour = asRows[i].sColour;
		pcModel->ThinWire(SPoint(2.2, 2.2, z), GetArm(a, q, z), gsGold);
		pcModel->ThinWire(GetArm(a, q, z), GetArm(a, q, z + .8), gsGold);
		pcModel->Ball(GetArm(a, q, z + 1.1), s, sColour);
	}
	pcModel->Ring(GetArm(300, 1.9, 4.8), .8, Rgb(246, 226, 170), FK_Air, 10);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShowpieces(CModels* pcModels)
{
	MakeSamuraiArmour(pcModels);
	MakeOldSwords(pcModels);
	MakeGrandPiano(pcModels);
	MakeCrystalChandelier(pcModels);
	MakeBrassPlanetarium(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeJewelledEgg(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("jewelled egg", 1, 1, 1);
	AddS(pcModel);
	pcModel->Cone(2, 1.2, 1.2, .5, .2, 4, 4.5, ShinyPaint(gsGold), FK_Shelf);
	pcModel->Ball(SPoint(1.2, 1.2, 5.15), .68, [](const SPoint& p, const SPoint& n)
	{
		if ((fabs(p.z - 5.15) < .1) || (PyMod(atan2(n.y, n.x) * 2, 1) < .14))
		{
			return gsGold;
		}
		return (PyMod(p.z * 3 + atan2(n.y, n.x) * 2, 1) < .25) ? Rgb(255, 120, 150) : Rgb(56, 92, 196);
	}, FK_Shelf);
	pcModel->Ball(SPoint(1.2, 1.2, 5.75), .42, Rgb(74, 112, 214));
	pcModel->Ball(SPoint(1.2, 1.2, 6.2), .14, Rgb(255, 240, 200))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGoldClock(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("gold clock");
	AddS(pcModel);
	pcModel->Box(.35, .7, 4, 2.05, 1.7, 4.4, ShinyPaint(gsGold), FK_Shelf);
	pcModel->Box(.55, .8, 4.4, 1.85, 1.6, 5.4, ShinyPaint(gsGold), FK_Shelf);
	pcModel->Cylinder(1, 1.2, 5.6, .72, .8, 1.65, PaintFace, FK_Shelf);
	pcModel->ThinWire(SPoint(1.2, 1.7, 5.6), SPoint(1.2, 1.7, 6), gsBlacked);
	pcModel->ThinWire(SPoint(1.2, 1.7, 5.6), SPoint(1.5, 1.7, 5.5), gsBlacked);
	pcModel->Ball(SPoint(1.2, 1.2, 6.5), .22, Rgb(255, 220, 130));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintJade(const SPoint& p, const SPoint& n)
{
	if (n.z > .3)
	{
		return Times(gsJade, 1.35);
	}
	return Times(gsJade, (PyMod(p.x + p.z, .4) < .14) ? .8 : 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Coiled on its stand.
//
//////////////////////////////////////////////////////////////////////////
static void MakeJadeDragon(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("jade dragon");
	AddPlinth(pcModel, 2.4, 2.4, 4);
	for (i = 0; i < 15; i++)
	{
		pcModel->Ball(SPoint(1.2 + (.85 - i * .035) * cos(i * .75), 1.2 + (.8 - i * .035) * sin(i * .75), 4.3 + i * .13), .36 - i * .008, PaintJade, FK_Shelf);
	}
	pcModel->Ball(SPoint(1.35, 1.7, 6.35), .42, Times(gsJade, 1.25), FK_Shelf);
	pcModel->Box(1.2, 2, 6.1, 1.6, 2.4, 6.35, Times(gsJade, 1.1));
	pcModel->ThinWire(SPoint(1.2, 1.6, 6.6), SPoint(1.2 - .25, 1.1, 7.1), gsGold);
	pcModel->ThinWire(SPoint(1.6, 1.6, 6.6), SPoint(1.6 - .25, 1.1, 7.1), gsGold);
	pcModel->Box(1.45, 2, 6.45, 1.6, 2.1, 6.6, Rgb(255, 90, 70))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePorcelainVase(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("porcelain vase", 1, 1, 1);
	AddS(pcModel);
	pcModel->Cone(2, 1.2, 1.2, .45, .85, 4, 5.2, PaintBlue, FK_PottedPlant);
	pcModel->Cone(2, 1.2, 1.2, .85, .4, 5.2, 6.2, PaintBlue, FK_PottedPlant);
	pcModel->Cone(2, 1.2, 1.2, .35, .55, 6.2, 6.9, PaintBlue, FK_PottedPlant);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTeaPot(CSolids* pcParts, float64 x, float64 y, float64 q)
{
	pcParts->Cone(2, x, y, q, q * .8, 3.6, 3.6 + q * 1.5, ShinyPaint(gsSilver), FK_Shelf);
	pcParts->Ball(SPoint(x, y, 3.6 + q * 1.6), q * .3, Rgb(236, 242, 246));
	pcParts->ThinWire(SPoint(x + q, y, 3.7 + q * .3), SPoint(x + q * 1.7, y, 3.7 + q * 1.3), gsSilver, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintTray(const SPoint& p, const SPoint& n)
{
	return (PyLesser(PyLesser(p.x - .5, 3.5 - p.x), PyLesser(p.y - .4, 2.3 - p.y)) < .2) ? Rgb(228, 236, 240) : Rgb(140, 154, 164);
}


//////////////////////////////////////////////////////////////////////////
//
// On a tray, on a table of its own.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSilverTeaSet(CModels* pcModels)
{
	const float64	afLegsX[] = {.2, 3.4};
	const float64	afLegsY[] = {.2, 2.05};
	const float64	afCupsX[] = {2.3, 3, .9};
	const float64	afCupsY[] = {1.9, 1.8, 2};
	CModel*			pcModel;
	int32			i;
	int32			j;

	pcModel = pcModels->Add("silver tea set");
	pcModel->Room(0, 0, 0, 4, 3, 1, FK_Desk);
	pcModel->Box(.1, .1, 3, 3.9, 2.5, 3.3, Rgb(72, 88, 100), FK_Desk);
	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Box(afLegsX[i], afLegsY[j], 0, afLegsX[i] + .42, afLegsY[j] + .42, 3, Rgb(96, 112, 124), FK_Desk);
		}
	}
	pcModel->Box(.5, .4, 3.3, 3.5, 2.3, 3.5, PaintTray);
	AddTeaPot(pcModel, 1.4, 1.1, .72);
	AddTeaPot(pcModel, 2.8, .9, .42);
	for (i = 0; i < 3; i++)
	{
		pcModel->Cone(2, afCupsX[i], afCupsY[i], .16, .26, 3.5, 3.9, Rgb(236, 242, 246));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMeteoriteCase(CModels* pcModels)
{
	CModel*			pcModel;
	CPythonRandom	cRandom;
	int32			i;
	float64			fRandom;
	float64			fRandom2;
	float64			fRandom3;
	float64			fRandom4;

	cRandom.Init(8);
	pcModel = pcModels->Add("meteorite case", 1, 1, 1);
	AddS(pcModel);
	AddCase(pcModel, .15, .15, 4, 2.25, 2.25, 6.6);
	pcModel->Cylinder(2, 1.2, 1.2, .7, 4, 4.15, Rgb(150, 250, 190))->Keep();
	for (i = 0; i < 5; i++)
	{
		fRandom = cRandom.Uniform(-.3, .3);
		fRandom2 = cRandom.Uniform(-.3, .3);
		fRandom3 = cRandom.Uniform(-.25, .35);
		fRandom4 = cRandom.Uniform(.38, .55);
		pcModel->Ball(SPoint(1.2 + fRandom, 1.2 + fRandom2, 4.9 + fRandom3), fRandom4, PaintRock, FK_Shelf);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSmall(CModels* pcModels)
{
	MakeJewelledEgg(pcModels);
	MakeGoldClock(pcModels);
	MakeJadeDragon(pcModels);
	MakePorcelainVase(pcModels);
	MakeSilverTeaSet(pcModels);
	MakeMeteoriteCase(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// The ornaments of the rich. They're always last, as the city numbers props in this order.
//
//////////////////////////////////////////////////////////////////////////
void AddTreasureModels(CModels* pcModels)
{
	MakeLiving(pcModels);
	MakeArt(pcModels);
	MakeShowpieces(pcModels);
	MakeSmall(pcModels);
}

