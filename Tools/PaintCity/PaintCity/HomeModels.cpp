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


const SPaint	gsSheet = {150, 152, 138, false};
const SPaint	gsBlanket = {74, 98, 112, false};
const SPaint	gsMustard = {152, 122, 66, false};
const SPaint	gsSteeltop = {118, 134, 130, false};
const SPaint	gsTile = {112, 130, 128, false};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddLegs(CSolids* pcParts, float64 x0, float64 y0, float64 x1, float64 y1, float64 h, const SPaint& sColour, uint16 uiKind, float64 w)
{
	const float64	afX[] = {x0, x1 - w};
	const float64	afY[] = {y0, y1 - w};
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcParts->Box(x, y, 0, x + w, y + w, h, sColour, uiKind);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Sheet steel: a seam now and then, and a rivet each side of it.
//
//////////////////////////////////////////////////////////////////////////
CPaint GrainPaint(const SPaint& sColour)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	a;
		float64	b;

		if (n.z > .5)
		{
			a = p.x;
			b = p.y;
		}
		else
		{
			a = p.x + p.y;
			b = p.z;
		}
		if (PyMod(a, 3.1) < .16)
		{
			return Times(sColour, .72);
		}
		if ((n.z > .5) && (PyMod(b, 1.5) < .28) && ((PyMod(a, 3.1) < .5) || (PyMod(a, 3.1) > 2.8)))
		{
			return Times(sColour, 1.3);
		}
		return sColour;
	});
}


//////////////////////////////////////////////////////////////////////////
//
// A cupboard's front, with a gap at each of at and a knob beside it.
//
//////////////////////////////////////////////////////////////////////////
CPaint DoorsPaint(const SPaint& sColour, const SNumbers& sAt, float64 fDark, const SPaint& sKnob, float64 z0)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		if (n.y < .5)
		{
			return sColour;
		}
		if ((p.z < z0) || (sAt.Nearest(p.x) < .13))
		{
			return Times(sColour, fDark);
		}
		if (sAt.IsPast(p.x, .25, .6) && (PyMod(p.z, 4) > 3.3))
		{
			return sKnob;
		}
		return sColour;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint BlanketPaint(const SPaint& sColour, float64 y0, const SPaint& sStripe = Open())
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		if (!sStripe.bOpen && ((1.2 < p.y - y0) && (p.y - y0 < 1.7)))
		{
			return sStripe;
		}
		return (PyMod(p.x + p.y * .4, 2.3) < .3) ? Times(sColour, .85) : sColour;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddBed(CSolids* pcParts, float64 x1, const SPaint& sColour, const SPaint& sFrame, float64 h, int32 iPillows, const SPaint& sStripe)
{
	float64	w;
	int32	i;

	w = (x1 - .6) / iPillows;
	pcParts->Box(0, 0, 0, x1, .5, 4, sFrame, FK_Bunk);
	pcParts->Box(0, .5, .5, x1, 7, h, Times(sFrame, .8), FK_Bunk);
	pcParts->Box(.15, .5, h, x1 - .15, 6.9, h + .9, gsSheet, FK_Bunk);
	pcParts->Box(.05, 2.7, h + .1, x1 - .05, 7, h + 1.15, BlanketPaint(sColour, 2.7, sStripe), FK_Bunk);
	for (i = 0; i < iPillows; i++)
	{
		pcParts->Box(.4 + i * w, .7, h + .9, .1 + (i + 1) * w, 2.2, h + 1.5, Rgb(188, 188, 172), FK_Bunk);
	}
	AddLegs(pcParts, 0, 0, x1, 7, .6, gsDark, FK_Bunk);
}


//////////////////////////////////////////////////////////////////////////
//
// A set in a wooden case, its screen lit.
//
//////////////////////////////////////////////////////////////////////////
void AddTv(CSolids* pcParts, float64 x0, float64 y0, float64 z, float64 w, float64 h, float64 d, const SPaint& sCase, const SPaint& sGlow)
{
	const CPaint	cPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	u;
		float64	v;

		if (n.y < .5)
		{
			return (n.y < -.5) ? Rgb(44, 40, 38) : sCase;
		}
		u = p.x - x0;
		v = p.z - z;
		if (u > w - 1.1)
		{
			return ((PyMod(v, 1) < .45) && (u < w - .3)) ? Rgb(196, 178, 128) : Times(sCase, .7);
		}
		return sCase;
	});
	const CPaint	cGlow([=](const SPoint& p, const SPoint& n) { return Times(sGlow, (PyMod(p.z, .7) < .28) ? .78 : 1); });
	pcParts->Box(x0, y0, z, x0 + w, y0 + d, z + h, cPaint, FK_CRTTelevision);
	pcParts->Box(x0 + .35, y0 + d, z + .4, x0 + w - 1.3, y0 + d + .15, z + h - .4, cGlow)->Keep();
	pcParts->ThinWire(SPoint(x0 + w * .4, y0 + .6, z + h), SPoint(x0 + w * .15, y0 + .5, z + h + 1.8), gsPale);
	pcParts->ThinWire(SPoint(x0 + w * .45, y0 + .6, z + h), SPoint(x0 + w * .75, y0 + .5, z + h + 1.7), gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddHomesCrate(CSolids* pcParts, float64 x, float64 y, float64 z, float64 w, float64 d, float64 h, const SPaint& sColour)
{
	pcParts->Box(x, y, z, x + w, y + d, z + h, [=](const SPoint& p, const SPoint& n)
	{
		if ((fabs(n.z) < .5) && (PyMod(p.z - z, 1.1) < .25))
		{
			return Times(sColour, .62);
		}
		return ((n.z > .5) && (PyMod(p.x, 1.1) < .2)) ? Times(sColour, .85) : sColour;
	}, FK_CardboardBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddChair(CSolids* pcParts, int32 x, int32 y, const SPaint& sColour, int32 iSeat, float64 fBack, int32 w)
{
	pcParts->Room(x, y, 0, x + w, y + w, iSeat, FK_SwivelChair);
	pcParts->Room(x, y, iSeat, x + w, y + 1, 5, FK_SwivelChair);
	AddLegs(pcParts, x, y, x + w, y + w, iSeat, Times(sColour, .6), FK_SwivelChair, .35);
	pcParts->Box(x, y, iSeat, x + w, y + w, iSeat + .45, sColour, FK_SwivelChair);
	pcParts->Box(x, y, iSeat + .4, x + w, y + .4, fBack, Times(sColour, .9), FK_SwivelChair);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddSofa(CSolids* pcParts, float64 x1, float64 d, const SPaint& sColour, int32 iSeats, float64 h, float64 fArm)
{
	const float64	afX[] = {0, x1 - fArm};
	float64			w;
	int32			i;
	float64			x;

	w = (x1 - 2 * fArm) / iSeats;
	pcParts->Box(0, 0, 0, x1, d, 1.2, Times(sColour, .6), FK_BoothSeat);
	pcParts->Box(0, 0, 1, x1, 1.2, h, sColour, FK_BoothSeat);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcParts->Box(x, .4, 1, x + fArm, d, 3, Times(sColour, .92), FK_BoothSeat);
	}
	for (i = 0; i < iSeats; i++)
	{
		pcParts->Box(fArm + i * w + .06, 1.1, 1.2, fArm + (i + 1) * w - .06, d + .1, 2.2, Times(sColour, 1.14), FK_BoothSeat);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPlant(CSolids* pcParts, float64 x, float64 y, float64 h, const SPaint& sPot = Rgb(150, 92, 66), const SPaint& sLeaf = Rgb(74, 118, 82), int32 iSeed = 1)
{
	CPythonRandom	cRandom;
	int32			i;
	float64			fRandom;
	float64			fRandom2;
	float64			fRandom3;
	float64			fRandom4;
	float64			fRandom5;

	cRandom.Init((uint32)iSeed);
	pcParts->Cone(2, x, y, .7, .95, 0, 1.5, sPot, FK_PottedPlant);
	for (i = 0; i < (int32)(h * 2.4); i++)
	{
		fRandom = cRandom.Uniform(-.8, .8);
		fRandom2 = cRandom.Uniform(-.8, .8);
		fRandom3 = cRandom.Random();
		fRandom4 = cRandom.Uniform(.5, .85);
		fRandom5 = cRandom.Uniform(.8, 1.25);
		pcParts->Ball(SPoint(x + fRandom, y + fRandom2, 1.7 + fRandom3 * (h - 2.2)), fRandom4, Times(sLeaf, fRandom5), FK_PottedPlant);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddDesk(CSolids* pcParts, float64 x1, float64 d, const SPaint& sColour, float64 h)
{
	pcParts->Box(0, 0, h - .5, x1, d, h, GrainPaint(sColour), FK_Desk);
	pcParts->Box(x1 - 2, .3, .2, x1 - .2, d - .3, h - .5, [=](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.z, 1.05) < .2)) ? Times(sColour, .55) : Times(sColour, .86); }, FK_Desk);
	AddLegs(pcParts, .1, .2, 1, d - .2, h - .5, gsDark);
	pcParts->Box(.3, .2, .4, x1 - 2, .45, h - .5, Times(sColour, .7), FK_Desk);
}


//////////////////////////////////////////////////////////////////////////
//
// A screen and keyboard all of a piece, in cream plastic.
//
//////////////////////////////////////////////////////////////////////////
void AddTerminal(CSolids* pcParts, float64 x, float64 y, float64 z, const SPaint& sGlow)
{
	const CPaint	cPaint([=](const SPoint& p, const SPoint& n) { return ((fabs(n.z) > .5) || (p.z - z > .5)) ? gsCream : Times(gsCream, .75); });
	pcParts->Box(x, y, z, x + 3, y + 2, z + 2.7, cPaint, FK_ComputerTerminalDisplay);
	pcParts->Box(x + .35, y + 2, z + .7, x + 2.65, y + 2.12, z + 2.35, [=](const SPoint& p, const SPoint& n)
	{
		return ((PyMod(p.z - z, .5) > .2) && (PyMod(p.x * 1.7 + (int32)(p.z / .5) * .9, 2.6) > .5)) ? sGlow : Rgb(22, 46, 38);
	})->Keep();
	pcParts->Box(x - .1, y + 2.1, z, x + 3.1, y + 3.2, z + .5, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyMod(p.x, .5) < .3) && (PyMod(p.y, .45) < .28)) ? Rgb(62, 66, 62) : gsCream; }, FK_Keyboard);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddBooks(CSolids* pcParts, float64 x0, float64 x1, float64 y0, float64 y1, float64 z, int32 iSeed, float64 h)
{
	CPythonRandom	cRandom;
	float64			x;
	float64			w;
	float64			fRandom;
	SPaint			sRandom;

	cRandom.Init((uint32)iSeed);
	x = x0;
	while (x < x1 - .3)
	{
		w = cRandom.Uniform(.25, .6);
		if (cRandom.Random() < .86)
		{
			fRandom = cRandom.Uniform(.65, 1);
			sRandom = Choice(&cRandom, SPaints(Rgb(126, 76, 62), Rgb(86, 104, 108), Rgb(152, 136, 98), Rgb(70, 82, 84), Rgb(112, 116, 96), Rgb(146, 108, 62)));
			pcParts->Box(x, y0, z, PyLesser(x1, x + w), y1, z + h * fRandom, sRandom, FK_Shelf);
		}
		x += w + .04;
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddShelves(CSolids* pcParts, int32 x1, float64 d, float64 h, int32 iNum, const SPaint& sColour, int32 iSeed, LoadShelf Load)
{
	const float64	afX[] = {0, x1 - .3};
	float64			s;
	int32			i;
	float64			x;

	s = h / iNum;
	pcParts->Box(0, 0, 0, x1, .25, h, Times(sColour, .55), FK_Shelf);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcParts->Box(x, 0, 0, x + .3, d, h, sColour, FK_Shelf);
	}
	for (i = 0; i < iNum + 1; i++)
	{
		pcParts->Box(0, 0, i * s, x1, d, i * s + .28, sColour, FK_Shelf);
	}
	for (i = 0; i < iNum; i++)
	{
		Load(pcParts, .35, x1 - .35, .3, d - .25, i * s + .28, iSeed * 10 + i, s - .5);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddBottles(CSolids* pcParts, float64 x0, float64 x1, float64 y, float64 z, int32 iSeed, float64 h)
{
	CPythonRandom	cRandom;
	float64			x;
	float64			fRandom;
	SPaint			sRandom;

	cRandom.Init((uint32)iSeed);
	x = x0;
	while (x < x1)
	{
		fRandom = cRandom.Uniform(.6, 1);
		sRandom = Choice(&cRandom, SPaints(Rgb(96, 150, 104), Rgb(176, 120, 62), Rgb(120, 170, 176), Rgb(170, 80, 66), Rgb(190, 180, 140)));
		pcParts->Cylinder(2, x, y, .2, z, z + h * fRandom, sRandom);
		x += cRandom.Uniform(.5, .9);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddCounter(CSolids* pcParts, int32 x1, const SPaint& sColour, int32 h = 4, const SPaint& sTop = gsSteeltop, const SNumbers& sAt = SNumbers(2.3, 4.6))
{
	pcParts->Box(0, 0, 0, x1, 2.8, h - .4, DoorsPaint(sColour, sAt), FK_Counter);
	pcParts->Box(0, 0, h - .4, x1, 3, h, sTop, FK_Counter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddTap(CSolids* pcParts, float64 x, float64 y, float64 z)
{
	pcParts->ThinWire(SPoint(x, y, z), SPoint(x, y, z + 1.1), gsPale, FK_Air, 2);
	pcParts->ThinWire(SPoint(x, y, z + 1.1), SPoint(x, y + .8, z + 1.1), gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddBasin(CSolids* pcParts, float64 x, float64 y, float64 z, float64 w, float64 d)
{
	pcParts->Picture(SPoint(x, y, z + .03), SPoint(x + w, y, z + .03), SPoint(x, y + d, z + .03), [=](float64 u, float64 v) { return ((u < .15) || (v < .15) || (u > w - .15) || (v > d - .15)) ? gsPale : Rgb(46, 60, 64); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddRingtop(CSolids* pcParts, float64 x, float64 y, float64 z, float64 r = .6, bool bLit = false)
{
	pcParts->Cylinder(2, x, y, r, z, z + .12, bLit ? Rgb(232, 108, 62) : Rgb(32, 36, 38))->Keep(bLit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTier(CSolids* pcParts, float64 z, const SPaint& sColour)
{
	pcParts->Box(0, .2, z, 4, 7, z + .4, gsSteel, FK_Bunk);
	pcParts->Box(.2, .3, z + .4, 3.8, 6.9, z + 1.2, Times(gsSheet, .9), FK_Bunk);
	pcParts->Box(.1, 2.6, z + .5, 3.9, 7, z + 1.4, BlanketPaint(sColour, 2.6), FK_Bunk);
	pcParts->Box(.6, .5, z + 1.2, 3.4, 1.8, z + 1.7, Rgb(178, 176, 158), FK_Bunk);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintPod(const SPoint& p, const SPoint& n)
{
	float64	z;

	if (n.y < .5)
	{
		if (n.z > .5)
		{
			return Rgb(112, 122, 114);
		}
		return (PyMod(p.y, 2.4) > .2) ? Rgb(86, 98, 94) : Rgb(60, 72, 70);
	}
	z = PyMod(p.z, 5.6);
	if (((.9 < p.x) && (p.x < 6.1)) && ((1 < z) && (z < 4.8)))
	{
		return Open();
	}
	return (((.5 < p.x) && (p.x < 6.5)) && ((.6 < z) && (z < 5.2))) ? Rgb(196, 186, 148) : Rgb(124, 132, 122);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddInside(CSolids* pcParts, float64 z, const SPaint& sColour, bool bShut)
{
	pcParts->Box(.9, !bShut ? 1 : 6.6, z + 1, 6.1, !bShut ? 1.2 : 6.8, z + 4.8, bShut ? CPaint([=](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.1) < .35) ? Times(sColour, .75) : sColour; }) : CPaint([=](const SPoint& p, const SPoint& n) { return (p.z - z > 2.3) ? Rgb(246, 196, 116) : Rgb(176, 170, 150); }))->Keep(!bShut);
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
static void AddPlate(CSolids* pcParts, float64 x, float64 y, float64 z)
{
	pcParts->Cylinder(2, x, y, .55, z, z + .1, Rgb(184, 182, 164));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintLock(const SPoint& p, const SPoint& n)
{
	const SPaint	asColours[] = {Rgb(102, 126, 122), Rgb(102, 126, 122), Rgb(112, 134, 126), Rgb(134, 92, 68)};
	const SPaint	asColours2[] = {Rgb(102, 126, 122), Rgb(102, 126, 122), Rgb(112, 134, 126), Rgb(134, 92, 68)};
	float64			u;

	if (n.y < .5)
	{
		return Rgb(84, 104, 104);
	}
	u = PyMod(p.x, 1.75);
	if ((u < .14) || (p.z < .3))
	{
		return Rgb(40, 52, 54);
	}
	if (((.5 < u) && (u < 1.35)) && ((6 < p.z) && (p.z < 7)) && (PyMod(p.z, .4) < .2))
	{
		return Rgb(44, 58, 60);
	}
	if (((1.3 < u) && (u < 1.55)) && ((3.8 < p.z) && (p.z < 4.3)))
	{
		return Rgb(196, 158, 86);
	}
	return asColours2[PyRemainder((int32)(p.x / 1.75), 4)];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddShoes(CSolids* pcParts, float64 x0, float64 x1, float64 y0, float64 y1, float64 z, int32 iSeed, float64 h)
{
	CPythonRandom	cRandom;
	int32			i;

	cRandom.Init((uint32)iSeed);
	for (i = 0; i < (int32)((x1 - x0) / .95); i++)
	{
		if (cRandom.Random() < .8)
		{
			pcParts->Box(x0 + i * .95, y0 + .2, z, x0 + i * .95 + .65, y1, z + .55, Choice(&cRandom, SPaints(Rgb(52, 48, 48), Rgb(120, 84, 60), Rgb(150, 146, 128), Rgb(76, 92, 98))));
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawGlass(float64 u, float64 v)
{
	return ((.3 < u) && (PyMod(u + v, 1.9) > .35) && (v < 8.6)) ? Open() : Rgb(134, 164, 162);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintWash(const SPoint& p, const SPoint& n)
{
	float64	r;

	if (n.y < .5)
	{
		return (n.z < .5) ? gsHomesEnamel : Times(gsHomesEnamel, 1.08);
	}
	r = PyHypot(p.x - 1.7, p.z - 1.8);
	if (r < .8)
	{
		return Rgb(58, 82, 90);
	}
	if (r < 1.1)
	{
		return gsPale;
	}
	if ((p.z > 3.3) && (p.x < 1.8))
	{
		return Rgb(60, 68, 66);
	}
	return ((p.z > 3.4) && (p.x > 2.6) && (p.x < 2.9)) ? Rgb(214, 150, 80) : gsHomesEnamel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint FrPaint(float64 fSplit)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		if (n.y < .5)
		{
			return Times(gsHomesEnamel, .96);
		}
		if ((fabs(p.z - fSplit) < .13) || (p.z < .4))
		{
			return Rgb(66, 76, 74);
		}
		if (((2.5 < p.x) && (p.x < 2.8)) && (((fSplit + .4 < p.z) && (p.z < fSplit + 1.4)) || ((fSplit - 1.8 < p.z) && (p.z < fSplit - .4))))
		{
			return Rgb(70, 84, 84);
		}
		return gsHomesEnamel;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintRack(const SPoint& p, const SPoint& n)
{
	float64	z;

	if (n.y < .5)
	{
		return Rgb(70, 62, 54);
	}
	z = PyMod(p.z, 1.5);
	if (z < .15)
	{
		return Rgb(24, 26, 28);
	}
	return ((PyMod(p.x, .7) < .3) && ((.5 < z) && (z < .9))) ? Rgb(200, 190, 158) : Rgb(92, 98, 94);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMattress(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("mattress");
	pcModel->Box(0, .2, 0, 4, 7, 1, [](const SPoint& p, const SPoint& n)
	{
		return ((n.z > .5) && ((PyMod(p.x, 1.3) < .15) || (PyMod(p.y, 1.4) < .15))) ? Times(gsSheet, .7) : Times(gsSheet, .8);
	}, FK_Bunk);
	pcModel->Box(.5, .5, 1, 3.5, 1.8, 1.5, Rgb(152, 146, 124), FK_Bunk);
	pcModel->Picture(SPoint(-.0, 3.2, 1.12), SPoint(4, 2.8, 1.12), SPoint(.3, 6.6, 1.12), [](float64 u, float64 v) { return Times(gsRustCloth, (PyMod(u + v, 1.6) < .3) ? .82 : 1); });
	pcModel->Box(.4, 3.4, 1, 3.6, 6.4, 1.5, BlanketPaint(gsRustCloth, 3.4), FK_Bunk);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSingleBed(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("single bed");
	AddBed(pcModel, 4, gsBlanket, Rgb(92, 104, 100), 1.5, 1, Rgb(168, 168, 146));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDoubleBed(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("double bed");
	AddBed(pcModel, 6.6, gsRustCloth, gsWalnut, 1.5, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBigBed(CModels* pcModels)
{
	const float64	afX[] = {.8, 3.7};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("big bed");
	pcModel->Box(0, 0, 0, 7, 7, 1.2, Rgb(44, 50, 54), FK_Bunk);
	pcModel->Box(0, 0, 0, 7, .7, 5, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.4) > .12) ? Rgb(62, 50, 74) : Rgb(40, 34, 50); }, FK_Bunk);
	pcModel->Box(.4, .7, 1.2, 6.6, 6.8, 2.5, Rgb(92, 74, 112), FK_Bunk);
	pcModel->Box(.4, .7, 2.5, 6.6, 2.7, 2.7, Rgb(176, 172, 180));
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .9, 2.6, x + 2.5, 2.2, 3.2, Rgb(196, 192, 196), FK_Bunk);
	}
	pcModel->Quad(SPoint(.05, 7.02, .2), SPoint(6.95, 7.02, .2), SPoint(.05, 7.02, .7), gsPink)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCot(CModels* pcModels)
{
	const float64 afX[] = {.1, 2.9};
	const float64 afY[] = {.1, 4.9};
	const float64 afX2[] = {.1, 2.9};
	const struct {SPoint sA; SPoint sB;}	asRows[] =
	{
		{SPoint(.1, .1, 3.7), SPoint(2.9, .1, 3.7)},
		{SPoint(.1, 4.9, 3.7), SPoint(2.9, 4.9, 3.7)},
		{SPoint(.1, .1, 3.7), SPoint(.1, 4.9, 3.7)},
		{SPoint(2.9, .1, 3.7), SPoint(2.9, 4.9, 3.7)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	int32	j;
	float64	y;
	SPoint	sA;
	SPoint	sB;

	pcModel = pcModels->Add("cot");
	pcModel->Box(0, 0, .8, 3, 5, 1.8, Rgb(166, 162, 140), FK_Bunk);
	pcModel->Box(.2, 2.2, 1.8, 2.8, 4.8, 2.1, Rgb(120, 146, 142), FK_Bunk);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Wire(SPoint(x, y, 0), SPoint(x, y, 3.8), gsCream, FK_Bunk, 2);
		}
	}
	for (j = 0; j < 2; j++)
	{
		x = afX2[j];
		for (i = 0; i < 7; i++)
		{
			pcModel->ThinWire(SPoint(x, .1 + i * .8, 1.6), SPoint(x, .1 + i * .8, 3.7), gsCream);
		}
	}
	for (i = 0; i < 4; i++)
	{
		sA = asRows[i].sA;
		sB = asRows[i].sB;
		pcModel->Wire(sA, sB, gsCream, FK_Bunk);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBunkBed(CModels* pcModels)
{
	const float64	afX[] = {0, 3.6};
	const float64	afY[] = {.1, 6.7};
	const float64	afZ[] = {1.6, 2.8, 4, 5.2};
	const float64	afX2[] = {1.1, 2.9};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;
	float64			z;

	pcModel = pcModels->Add("bunk bed");
	pcModel->Room(0, 0, 0, 4, 7, 9, FK_Bunk);
	AddTier(pcModel, 1.2, Rgb(96, 96, 78));
	AddTier(pcModel, 5.6, Rgb(76, 92, 104));
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 0, x + .4, y + .4, 8, gsSteel, FK_Bunk);
		}
	}
	for (i = 0; i < 4; i++)
	{
		z = afZ[i];
		pcModel->ThinWire(SPoint(1.1, 7.1, z), SPoint(2.9, 7.1, z), gsPale);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->ThinWire(SPoint(x, 7.1, 0), SPoint(x, 7.1, 7.4), gsPale);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSleepingPods(CModels* pcModels)
{
	const struct {float64 z; SPaint sColour;}	asRows[] = {{0, gsAmber}, {5.6, gsCyan}};
	const float64 afZ[] = {1.4, 2.8, 4.2, 5.6};
	CModel*	pcModel;
	int32	i;
	float64	z;
	SPaint	sColour;

	pcModel = pcModels->Add("sleeping pods");
	pcModel->Box(0, 0, 0, 7, 7, 11.2, PaintPod, FK_CapsuleShell);
	AddInside(pcModel, 0, Rgb(110, 86, 78), false);
	pcModel->Box(.9, 1.2, 1, 6.1, 6.9, 1.7, Rgb(150, 150, 140));
	AddInside(pcModel, 5.6, Rgb(92, 118, 122), true);
	for (i = 0; i < 2; i++)
	{
		z = asRows[i].z;
		sColour = asRows[i].sColour;
		pcModel->Box(6.3, 7, z + 2, 6.6, 7.12, z + 2.5, sColour)->Keep();
	}
	for (i = 0; i < 4; i++)
	{
		z = afZ[i];
		pcModel->ThinWire(SPoint(.35, 7.1, z), SPoint(.85, 7.1, z), gsPale, FK_Air, 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSleeping(CModels* pcModels)
{
	MakeMattress(pcModels);
	MakeSingleBed(pcModels);
	MakeDoubleBed(pcModels);
	MakeBigBed(pcModels);
	MakeCot(pcModels);
	MakeBunkBed(pcModels);
	MakeSleepingPods(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenStool(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen stool", 1, 1, 1);
	pcModel->Room(0, 0, 0, 2, 2, 3, FK_BarStool);
	AddLegs(pcModel, 0, 0, 2, 2, 2.2, gsSteel, FK_BarStool, .3);
	pcModel->Cylinder(2, 1, 1, 1, 2.1, 2.6, Rgb(156, 84, 62), FK_BarStool);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenChair(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen chair");
	AddChair(pcModel, 0, 0, Rgb(109, 124, 121));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSteelChair(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("steel chair");
	AddChair(pcModel, 0, 0, Rgb(104, 124, 128));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArmchair(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("armchair");
	AddSofa(pcModel, 3.8, 3.6, gsMustard, 1, 4.2, .8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSofa(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("sofa");
	AddSofa(pcModel, 7, 3.4, gsRustCloth, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSunkenSofa(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("sunken sofa");
	AddSofa(pcModel, 7, 3.2, Rgb(104, 84, 124), 3, 3.4);
	pcModel->Box(0, 3, 0, 2.4, 7, 2.2, Rgb(104, 84, 124), FK_BoothSeat);
	pcModel->Box(0, 3, 1, .9, 7, 3.4, Rgb(92, 74, 112), FK_BoothSeat);
	pcModel->Box(5, 1.2, 2.2, 6, 1.9, 3.1, gsPink);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLounger(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("lounger");
	pcModel->Room(0, 0, 0, 3, 7, 1, FK_Bench);
	pcModel->Room(0, 0, 1, 3, 2, 4, FK_Bench);
	pcModel->Box(0, 1.6, .9, 2.8, 7, 1.4, Rgb(138, 146, 134), FK_Bench);
	pcModel->Picture(SPoint(0, 1.6, 1.4), SPoint(2.8, 1.6, 1.4), SPoint(0, 0, 3.6), [](float64 u, float64 v) { return (PyMod(u, .9) < .45) ? Rgb(92, 120, 122) : Rgb(150, 154, 138); }, FK_Bench);
	pcModel->Picture(SPoint(0, 1.6, 1.42), SPoint(2.8, 1.6, 1.42), SPoint(0, 7, 1.42), [](float64 u, float64 v) { return (PyMod(u, .9) < .45) ? Rgb(92, 120, 122) : Rgb(150, 154, 138); });
	AddLegs(pcModel, 0, 1.6, 2.8, 7, .9, gsPale, FK_Bench, .35);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSitting(CModels* pcModels)
{
	MakeKitchenStool(pcModels);
	MakeKitchenChair(pcModels);
	MakeSteelChair(pcModels);
	MakeArmchair(pcModels);
	MakeSofa(pcModels);
	MakeSunkenSofa(pcModels);
	MakeLounger(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLowTable(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("low table", 1, 1, 2);
	pcModel->Box(0, 0, 1.4, 5, 3, 1.8, GrainPaint(gsWalnut), FK_Desk);
	AddLegs(pcModel, .1, .1, 4.9, 2.9, 1.4, Times(gsWalnut, .6));
	AddMug(pcModel, 1.4, 1, 1.8);
	pcModel->Box(2.6, .8, 1.8, 4.2, 2, 1.95, Rgb(164, 156, 130));
	pcModel->Cylinder(2, 3.8, 2.3, .4, 1.8, 2, Rgb(80, 96, 98));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenTable(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen table", 1, 1, 1);
	pcModel->Box(0, 0, 3, 4, 4, 3.4, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(150, 158, 142) : Rgb(112, 122, 114); }, FK_Desk);
	AddLegs(pcModel, .1, .1, 3.9, 3.9, 3, gsSteel);
	AddPlate(pcModel, 1.2, 1.4, 3.4);
	AddMug(pcModel, 2.8, 1.1, 3.4, Rgb(196, 120, 78));
	AddMug(pcModel, 2.4, 2.8, 3.4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDiningTable(CModels* pcModels)
{
	const float64	afX[] = {1.6, 5.2};
	const float64	afY[] = {.9, 3.1};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("dining table", 1, 1, 2);
	pcModel->Room(0, 0, 0, 7, 4, 1, FK_Desk);
	pcModel->Box(0, 0, 3, 7, 4, 3.5, GrainPaint(gsHomesWood), FK_Desk);
	AddLegs(pcModel, .2, .2, 6.8, 3.8, 3, Times(gsHomesWood, .6), FK_Desk, .6);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			AddPlate(pcModel, x, y, 3.5);
		}
	}
	pcModel->Cylinder(2, 3.4, 2, .5, 3.5, 4.3, Rgb(110, 138, 132));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLongTable(CModels* pcModels)
{
	const float64 afX[] = {1, 7.4, 14};
	const struct {float64 x; int32 y;}	asRows[] = {{2.6, 2}, {5.8, 4}, {12.2, 2}};
	const struct {float64 x; float64 y; SPaint sColour;}	asRows2[] = {{4, 2.2, gsCream}, {9, 3.8, Rgb(190, 112, 72)}, {13.2, 3.6, gsCream}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	int32	y;
	float64	y2;
	SPaint	sColour;

	pcModel = pcModels->Add("long table", 2, 1, 2);
	pcModel->Box(.6, 1, 3, 15.4, 5, 3.4, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyMod(p.x, 5) > .15)) ? Rgb(126, 132, 118) : Rgb(92, 100, 92); }, FK_Desk);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		AddLegs(pcModel, x, 1.2, x + .8, 4.8, 3, gsDark);
	}
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		AddPlate(pcModel, x, y, 3.4);
	}
	for (i = 0; i < 3; i++)
	{
		x = asRows2[i].x;
		y2 = asRows2[i].y;
		sColour = asRows2[i].sColour;
		AddMug(pcModel, x, y2, 3.4, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCrateTable(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("crate table", 1, 1, 1);
	AddHomesCrate(pcModel, 0, 0, 0, 3, 3, 2.6);
	AddMug(pcModel, 1, 1, 2.6);
	pcModel->Cylinder(2, 2.1, 1.9, .3, 2.6, 3.8, Rgb(104, 156, 108));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStudyDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("study desk");
	AddDesk(pcModel, 6, 3, gsHomesWood);
	pcModel->Box(1, .5, 3.5, 2.8, 1.8, 3.8, Rgb(154, 148, 124));
	pcModel->ThinWire(SPoint(4.8, .6, 3.5), SPoint(4.6, .8, 5.6), gsPale, FK_Air, 2);
	pcModel->ThinWire(SPoint(4.6, .8, 5.6), SPoint(3.8, 1.4, 5.7), gsPale);
	pcModel->Ball(SPoint(3.6, 1.5, 5.4), .5, Rgb(252, 208, 130))->Keep();
	AddBooks(pcModel, .4, 1.8, .2, .9, 3.5, 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHomeTerminal(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("home terminal");
	AddDesk(pcModel, 6.6, 3.8, Rgb(112, 108, 92));
	AddTerminal(pcModel, 1, .2, 3.5);
	pcModel->Box(4.7, .5, 3.5, 6.3, 2, 4.4, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.x, .5) < .25)) ? Rgb(40, 46, 48) : gsCream; }, FK_AcousticCoupler);
	AddMug(pcModel, 5.4, 2.9, 3.5, Rgb(188, 104, 70));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDressingTable(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("dressing table");
	AddDesk(pcModel, 5, 2.6, Rgb(95, 108, 106), 3.2);
	pcModel->Box(.8, 0, 3.2, 4.2, .3, 6.6, gsWalnut, FK_Desk);
	pcModel->Picture(SPoint(1.1, .32, 3.5), SPoint(3.9, .32, 3.5), SPoint(1.1, .32, 6.3), [](float64 u, float64 v) { return (PyMod(u + v, 3) > .8) ? Rgb(138, 164, 166) : Rgb(174, 194, 190); })->Keep();
	AddBottles(pcModel, .5, 1.4, 1.4, 3.2, 3, .8);
	AddBottles(pcModel, 3.8, 4.7, 1.5, 3.2, 5, .8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTables(CModels* pcModels)
{
	MakeLowTable(pcModels);
	MakeKitchenTable(pcModels);
	MakeDiningTable(pcModels);
	MakeLongTable(pcModels);
	MakeCrateTable(pcModels);
	MakeStudyDesk(pcModels);
	MakeHomeTerminal(pcModels);
	MakeDressingTable(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWardrobe(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wardrobe");
	pcModel->Box(0, 0, 0, 5.4, 2.8, 8.6, DoorsPaint(gsWalnut, SNumbers(2.7)), FK_Locker);
	pcModel->Box(-.0, 0, 8.6, 5.6, 3, 9, Times(gsWalnut, 1.2), FK_Locker);
	AddHomesCrate(pcModel, 1, .5, 9, 2.6, 1.8, 1.2, Rgb(90, 111, 115));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBookshelf(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("bookshelf");
	AddShelves(pcModel, 5, 1.9, 7.6, 4, Rgb(75, 83, 93), 3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSideboard(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("sideboard");
	pcModel->Box(0, 0, .6, 7, 2.4, 3.6, DoorsPaint(Rgb(81, 92, 89), SNumbers(1.75, 3.5, 5.25)), FK_Shelf);
	AddLegs(pcModel, .2, .2, 6.8, 2.2, .6, gsDark);
	pcModel->Cone(2, 1.4, 1.1, .35, .55, 3.6, 4.7, Rgb(92, 138, 134));
	pcModel->Box(3, .7, 3.6, 4.6, 1, 4.8, Rgb(168, 156, 120));
	pcModel->Ball(SPoint(6, 1.2, 4.3), .7, Rgb(250, 198, 118))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLockers(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("lockers");
	pcModel->Box(0, 0, 0, 7, 2.4, 8, PaintLock, FK_Locker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShoeRack(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("shoe rack");
	AddShelves(pcModel, 5, 1.8, 3.4, 3, Rgb(76, 94, 98), 5, AddShoes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoatHooks(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{.3, Rgb(78, 92, 100)}, {1.9, Rgb(134, 110, 66)}, {3.5, Rgb(92, 64, 62)}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("coat hooks");
	pcModel->Box(0, 0, 6.4, 5, .4, 7, gsWalnut, FK_Shelf);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Box(x, .3, 3, x + 1.2, 1.1, 6.6, sColour, FK_Shelf);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCupboard(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("cupboard");
	pcModel->Box(0, 0, 0, 4, 2.4, 7, DoorsPaint(Rgb(116, 122, 104), SNumbers(2)), FK_Shelf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKeyBoard(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("key board");
	pcModel->Box(0, 0, 3.6, 5, .4, 7, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.x, .8) < .3) && (PyMod(p.z, .9) < .5)) ? Rgb(212, 178, 96) : Rgb(73, 81, 84); }, FK_Shelf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMovingBoxes(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("moving boxes", 1, 1, 2);
	AddHomesCrate(pcModel, 0, 0, 0, 3.2, 2.8, 2.4, Rgb(140, 116, 82));
	AddHomesCrate(pcModel, 3.4, .3, 0, 2.6, 2.4, 2, Rgb(128, 106, 76));
	AddHomesCrate(pcModel, .4, .3, 2.4, 2.4, 2.2, 1.8, Rgb(148, 124, 88));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBottles(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("bottles", 1, 1, 1);
	AddBottles(pcModel, .3, 2.6, .5, 0, 2, 1.3);
	AddBottles(pcModel, .5, 2.8, 1.3, 0, 7, 1.2);
	pcModel->Box(0, 0, 0, 3, 2, 1, Rgb(74, 84, 82), FK_CardboardBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStoring(CModels* pcModels)
{
	MakeWardrobe(pcModels);
	MakeBookshelf(pcModels);
	MakeSideboard(pcModels);
	MakeLockers(pcModels);
	MakeShoeRack(pcModels);
	MakeCoatHooks(pcModels);
	MakeCupboard(pcModels);
	MakeKeyBoard(pcModels);
	MakeMovingBoxes(pcModels);
	MakeBottles(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeToilet(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("toilet");
	pcModel->Box(.3, 0, 2, 2.7, 1.1, 4.2, gsHomesEnamel, FK_Toilet);
	pcModel->Cone(2, 1.5, 2.2, .8, 1.2, 0, 1.9, gsHomesEnamel, FK_Toilet);
	pcModel->Cylinder(2, 1.5, 2.2, 1.25, 1.9, 2.15, [](const SPoint& p, const SPoint& n) { return (PyHypot(p.x - 1.5, p.y - 2.2) < .75) ? Rgb(54, 66, 70) : Rgb(86, 106, 110); }, FK_Toilet);
	pcModel->Box(1.2, .3, 4.2, 1.8, .8, 4.4, gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWashBasin(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wash basin");
	pcModel->Room(0, 0, 0, 3, 2, 1, FK_Sink);
	pcModel->Room(0, 0, 8, 3, 1, 9, FK_Sink);
	pcModel->Cylinder(2, 1.6, 1, .45, 0, 3, Times(gsHomesEnamel, .85), FK_Sink);
	pcModel->Box(0, 0, 3, 3.2, 2.2, 3.8, gsHomesEnamel, FK_Sink);
	AddBasin(pcModel, .5, .6, 3.8, 2.2, 1.3);
	AddTap(pcModel, 1.6, .3, 3.8);
	pcModel->Picture(SPoint(.4, .1, 5), SPoint(2.8, .1, 5), SPoint(.4, .1, 8), [](float64 u, float64 v) { return (PyMod(u + v, 2.6) > .6) ? Rgb(142, 166, 168) : Rgb(178, 196, 192); }, FK_MirroredGlass);
	pcModel->Box(.4, .1, 8, 2.8, .5, 8.4, Rgb(252, 236, 190), FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShower(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("shower");
	pcModel->Box(0, 0, 0, 4, 4, .7, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyHypot(p.x - 2, p.y - 2) < .4)) ? Rgb(52, 64, 66) : gsHomesEnamel; }, FK_ShowerTray);
	pcModel->Box(0, 0, .7, 4, .25, 9, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.x, 1) < .12) || (PyMod(p.z, 1) < .12)) ? Times(gsTile, .8) : gsTile; }, FK_ShowerTray);
	pcModel->Box(0, .2, .7, .25, 4, 9, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.y, 1) < .12) || (PyMod(p.z, 1) < .12)) ? Times(gsTile, .8) : gsTile; }, FK_ShowerTray);
	pcModel->Picture(SPoint(0, 4, .7), SPoint(4, 4, .7), SPoint(0, 4, 9), DrawGlass);
	pcModel->Picture(SPoint(4, 4, .7), SPoint(4, 0, .7), SPoint(4, 4, 9), DrawGlass);
	pcModel->ThinWire(SPoint(2, .4, 3), SPoint(2, .4, 8), gsPale, FK_Air, 2);
	pcModel->ThinWire(SPoint(2, .4, 8), SPoint(2, 1.6, 8.2), gsPale, FK_Air, 2);
	pcModel->Cylinder(2, 2, 1.7, .5, 7.8, 8.1, gsPale);
	pcModel->Wire(SPoint(4, 4, .7), SPoint(4, 4, 9), gsPale, FK_ShowerTray, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBath(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("bath");
	pcModel->Box(0, 0, 0, 3.6, 7, 2.6, [](const SPoint& p, const SPoint& n)
	{
		return ((n.z > .5) && ((.5 < p.x) && (p.x < 3.1)) && ((.5 < p.y) && (p.y < 6.5))) ? Rgb(92, 124, 130) : gsHomesEnamel;
	}, FK_ShowerTray);
	pcModel->Picture(SPoint(.5, .5, 2.62), SPoint(3.1, .5, 2.62), SPoint(.5, 6.5, 2.62), [](float64 u, float64 v) { return (PyMod(u * 2 + v, 2.7) < .4) ? Rgb(122, 164, 168) : Rgb(72, 108, 116); });
	AddTap(pcModel, 1.8, .2, 2.6);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWashingMachine(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("washing machine");
	pcModel->Box(0, 0, 0, 3.4, 3, 4, PaintWash, FK_Sink);
	pcModel->Box(.6, .5, 4, 2, 1.6, 4.9, Rgb(106, 138, 148));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWaterHeater(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("water heater");
	pcModel->Cylinder(2, 1.5, 1.4, 1.35, 1.2, 7.6, Rgb(158, 150, 122), FK_CoolingPipe);
	AddLegs(pcModel, .4, .3, 2.6, 2.5, 1.2, gsDark, FK_CoolingPipe);
	pcModel->ThinWire(SPoint(1.5, 1.2, 7.6), SPoint(1.5, .3, 9.4), gsCopper, FK_Air, 2);
	pcModel->Box(1, 2.6, 1.8, 2, 2.9, 2.6, gsDark);
	pcModel->Box(1.3, 2.9, 2, 1.7, 3, 2.3, Rgb(242, 122, 62))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWaterDrum(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("water drum");
	pcModel->Cylinder(2, 1.7, 1.7, 1.6, 0, 4.4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 1.5) < .2) ? Times(Rgb(72, 108, 128), .75) : Rgb(72, 108, 128); }, FK_Water);
	pcModel->Cylinder(2, 1.7, 1.7, 1.2, 4.4, 4.45, Rgb(44, 66, 78));
	pcModel->ThinWire(SPoint(1.7, 3.3, 1), SPoint(1.7, 3.9, 1), gsPale, FK_Air, 2);
	pcModel->Box(1.1, 3.4, 0, 2.3, 4.4, .8, Rgb(101, 111, 116));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRowOfBasins(CModels* pcModels)
{
	const float64	afX[] = {.4, 2.65, 4.9};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("row of basins");
	pcModel->Room(0, 0, 0, 7, 2, 1, FK_Sink);
	pcModel->Room(0, 0, 8, 7, 1, 9, FK_Sink);
	pcModel->Box(0, 0, 2.8, 7, 2.2, 3.7, gsHomesEnamel, FK_Sink);
	AddLegs(pcModel, .2, .4, 6.8, 2, 2.8, gsSteel, FK_Sink);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		AddBasin(pcModel, x, .5, 3.7, 1.7, 1.3);
		AddTap(pcModel, x + .85, .2, 3.7);
	}
	pcModel->Picture(SPoint(.3, .1, 4.9), SPoint(6.7, .1, 4.9), SPoint(.3, .1, 7.6), [](float64 u, float64 v) { return (PyMod(u + v, 3) > .6) ? Rgb(142, 166, 168) : Rgb(178, 196, 192); }, FK_MirroredGlass);
	pcModel->Box(.3, .1, 7.7, 6.7, .5, 8.1, Rgb(252, 236, 190), FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWater(CModels* pcModels)
{
	MakeToilet(pcModels);
	MakeWashBasin(pcModels);
	MakeShower(pcModels);
	MakeBath(pcModels);
	MakeWashingMachine(pcModels);
	MakeWaterHeater(pcModels);
	MakeWaterDrum(pcModels);
	MakeRowOfBasins(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenSink(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen sink");
	AddCounter(pcModel, 5, Rgb(126, 134, 112), 4, gsSteeltop, SNumbers(1.7, 3.4));
	AddBasin(pcModel, .6, .7, 4, 2, 1.7);
	AddTap(pcModel, 1.6, .4, 4);
	pcModel->Box(3.1, .7, 4, 4.6, 2.2, 4.4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .5) < .3) ? Rgb(182, 180, 162) : Rgb(96, 110, 108); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCooker(CModels* pcModels)
{
	const struct {float64 x; float64 y;}	asRows[] = {{.9, .9}, {2.3, 2.1}, {.9, 2.1}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	y;

	pcModel = pcModels->Add("cooker");
	pcModel->Box(0, 0, 0, 3.2, 2.9, 4, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((.5 < p.x) && (p.x < 2.7)) && ((.8 < p.z) && (p.z < 2.8)))
		{
			return Rgb(36, 40, 42);
		}
		return ((n.y > .5) && ((3.2 < p.z) && (p.z < 3.6)) && (PyMod(p.x, .7) < .3)) ? Rgb(206, 190, 150) : gsHomesEnamel;
	}, FK_NoodleStandHotplate);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		y = asRows[i].y;
		AddRingtop(pcModel, x, y, 4);
	}
	AddRingtop(pcModel, 2.3, .9, 4, .6, true);
	pcModel->Cylinder(2, .9, .9, .65, 4.1, 5.1, Rgb(142, 74, 58));
	pcModel->Box(0, 0, 4, 3.2, .2, 5, gsHomesEnamel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenCounter(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen counter");
	AddCounter(pcModel, 5, Rgb(126, 134, 112), 4, gsSteeltop, SNumbers(1.7, 3.4));
	pcModel->Cylinder(2, 1.2, 1.2, .75, 4, 5.2, Rgb(176, 170, 146));
	pcModel->Box(2.6, .6, 4, 4.4, 1.8, 4.2, Rgb(142, 112, 76));
	pcModel->Box(0, 0, 6.6, 5, 1.6, 9, DoorsPaint(Rgb(126, 134, 112), SNumbers(1.7, 3.4)), FK_Shelf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenette(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchenette");
	AddCounter(pcModel, 7, Rgb(98, 112, 109), 4, gsSteeltop, SNumbers(2.3, 4.6));
	AddBasin(pcModel, .5, .7, 4, 1.8, 1.6);
	AddTap(pcModel, 1.4, .4, 4);
	pcModel->Box(3, .7, 4, 5, 2.3, 4.5, gsDark, FK_NoodleStandHotplate);
	AddRingtop(pcModel, 3.6, 1.5, 4.5, .45);
	AddRingtop(pcModel, 4.5, 1.5, 4.5, .45, true);
	pcModel->Cylinder(2, 6.1, 1.3, .7, 4, 5.1, Rgb(186, 182, 162));
	pcModel->Box(0, 0, 6.8, 7, 1.4, 7.1, gsWalnut, FK_Shelf);
	AddBottles(pcModel, .6, 4, .7, 7.1, 11, 1);
	pcModel->Box(4.6, .2, 7.1, 6.2, 1.1, 8, Rgb(150, 84, 62));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHotPlate(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("hot plate");
	AddHomesCrate(pcModel, 0, 0, 0, 3.2, 2.4, 2.4, Rgb(83, 92, 96));
	pcModel->Box(.4, .4, 2.4, 2.8, 2, 2.9, Rgb(58, 66, 66), FK_NoodleStandHotplate);
	AddRingtop(pcModel, 1.6, 1.2, 2.9, .65, true);
	pcModel->Cylinder(2, 1.6, 1.2, .55, 3, 3.9, Rgb(112, 122, 116));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFridge(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("fridge");
	pcModel->Box(0, 0, 0, 3.2, 3, 7.2, FrPaint(4.9), FK_Fridge);
	pcModel->Box(.6, .5, 7.2, 2.4, 2, 7.9, Rgb(158, 98, 66));
	pcModel->Box(.7, 3, 5.6, 1.4, 3.08, 6.3, gsAmber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSmallFridge(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("small fridge");
	pcModel->Box(0, 0, 0, 2.8, 2.7, 3.8, FrPaint(2.9), FK_Fridge);
	pcModel->Cylinder(2, 1.4, 1.3, .75, 3.8, 4.8, Rgb(186, 180, 158));
	pcModel->Cylinder(2, 1.4, 1.3, .4, 4.8, 5, gsDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeKitchenIsland(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("kitchen island");
	pcModel->Box(.3, .3, 0, 6.7, 3.7, 3.6, DoorsPaint(Rgb(72, 88, 94), SNumbers(2.4, 4.6)), FK_Counter);
	pcModel->Box(0, 0, 3.6, 7, 4, 4, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(166, 160, 138) : Rgb(128, 122, 104); }, FK_Counter);
	AddBasin(pcModel, .8, .9, 4, 1.9, 1.7);
	AddTap(pcModel, 1.7, .6, 4);
	pcModel->Box(4, 1.2, 4, 5.8, 2.6, 4.2, Rgb(106, 117, 122));
	pcModel->Cylinder(2, 6.2, 1, .35, 4, 5.4, Rgb(104, 156, 108));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCooking(CModels* pcModels)
{
	MakeKitchenSink(pcModels);
	MakeCooker(pcModels);
	MakeKitchenCounter(pcModels);
	MakeKitchenette(pcModels);
	MakeHotPlate(pcModels);
	MakeFridge(pcModels);
	MakeSmallFridge(pcModels);
	MakeKitchenIsland(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTelevision(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("television");
	pcModel->Box(0, .1, .8, 4.6, 2.3, 1.4, gsWalnut, FK_Shelf);
	AddLegs(pcModel, .1, .2, 4.5, 2.2, .8, gsDark, FK_Shelf);
	AddTv(pcModel, .2, 0, 1.4, 4.2, 3, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTelevisionCrate(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("television crate");
	AddHomesCrate(pcModel, 0, 0, 0, 3.4, 2.4, 2, Rgb(81, 92, 90));
	AddTv(pcModel, .2, .1, 2, 3, 2.3, 1.8, Rgb(112, 112, 98));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBigTelevision(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("big television");
	pcModel->Box(0, 0, 0, 7, 2.6, 1, gsWalnut, FK_Shelf);
	AddTv(pcModel, .2, 0, 1, 6.6, 4.4, 2.3, Rgb(56, 70, 72), Rgb(134, 196, 224));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHiFi(CModels* pcModels)
{
	const float64	afX[] = {0, 5.1};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("hi fi");
	pcModel->Box(2.2, .2, 0, 4.8, 2.2, 4.5, PaintRack, FK_ReelTapeRecorder);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, .2, 0, x + 1.9, 2.1, 4.6, gsWalnut, FK_LoudspeakerHorn);
		pcModel->Cylinder(1, x + .95, 1.5, .75, 2.1, 2.2, Rgb(38, 40, 42));
		pcModel->Cylinder(1, x + .95, 3.5, .4, 2.1, 2.2, Rgb(38, 40, 42));
	}
	pcModel->Box(2.6, 2.2, 3.3, 4.4, 2.3, 3.9, Rgb(246, 186, 98))->Keep();
	pcModel->Box(2.4, .4, 4.5, 4.6, 2, 5, Rgb(54, 58, 60));
	pcModel->Cylinder(2, 3.4, 1.2, .7, 5, 5.12, Rgb(22, 24, 26));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRadio(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("radio");
	AddHomesCrate(pcModel, 0, 0, 0, 2.8, 2.2, 2.4, Rgb(82, 92, 103));
	pcModel->Box(.3, .4, 2.4, 2.5, 1.4, 3.8, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (p.x < 1.4) && (PyMod(p.x, .4) < .2)) ? Rgb(54, 46, 42) : Rgb(156, 98, 62); }, FK_RadioSet);
	pcModel->Box(1.5, 1.4, 3, 2.3, 1.5, 3.5, Rgb(250, 204, 118))->Keep();
	pcModel->ThinWire(SPoint(2.3, .8, 3.8), SPoint(2.9, .4, 6), gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTelephoneTable(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("telephone table");
	pcModel->Box(0, 0, 2.6, 2.6, 2.2, 3, gsWalnut, FK_Shelf);
	AddLegs(pcModel, .1, .1, 2.5, 2.1, 2.6, Times(gsWalnut, .7), FK_Shelf);
	pcModel->Box(.5, .6, 3, 2.1, 1.7, 3.7, Rgb(166, 82, 62), FK_Phone);
	pcModel->Box(.3, .7, 3.8, 2.3, 1.1, 4.2, Rgb(138, 64, 50), FK_Phone);
	pcModel->Box(.2, .2, 1, 2.4, 1.6, 1.4, Rgb(150, 144, 118));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallTelephone(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wall telephone");
	pcModel->Box(0, 0, 4.6, 1.6, .8, 7, Rgb(150, 144, 116), FK_Phone);
	pcModel->Box(.2, .8, 6.2, 1.4, 1.2, 6.7, Rgb(52, 54, 54));
	pcModel->Cylinder(1, .8, 5.4, .4, .8, .9, Rgb(62, 64, 62));
	pcModel->ThinWire(SPoint(.2, 1, 6.2), SPoint(.4, .9, 4), Rgb(52, 54, 54));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallOfScreens(CModels* pcModels)
{
	const SPaint	asColours[] =
	{
		Rgb(118, 214, 206),
		Rgb(240, 170, 92),
		Rgb(120, 150, 214),
		Rgb(207, 144, 200),
		Rgb(118, 214, 206),
		Rgb(112, 214, 132),
		Rgb(120, 150, 214),
		Rgb(118, 214, 206),
		Rgb(240, 170, 92),
	};
	CModel*			pcModel;
	int32			i;
	int32			j;

	pcModel = pcModels->Add("wall of screens");
	pcModel->Box(0, 0, 0, 7, 2.2, 8.4, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 2.8) > .2) ? Rgb(52, 62, 66) : Rgb(30, 38, 42); }, FK_WallOfCRTs);
	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
		{
			pcModel->Box(.3 + i * 2.25, 2.2, .5 + j * 2.75, 2.2 + i * 2.25, 2.32, 2.5 + j * 2.75, [=](const SPoint& p, const SPoint& n) { return Times(asColours[i + j * 3], (PyMod(p.z, .6) < .22) ? .72 : .95); })->Keep();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCaretakerMonitors(CModels* pcModels)
{
	const struct {float64 x; float64 z;}	asRows[] = {{.2, 3.5}, {2.4, 3.5}, {4.4, 3.5}, {1.2, 5.4}, {3.4, 5.4}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	z;

	pcModel = pcModels->Add("caretaker monitors");
	AddDesk(pcModel, 6.6, 3.2, Rgb(94, 104, 98));
	for (i = 0; i < 5; i++)
	{
		x = asRows[i].x;
		z = asRows[i].z;
		pcModel->Box(x, .2, z, x + 2.1, 1.8, z + 1.9, Rgb(112, 116, 104), FK_MonitorBank);
		pcModel->Box(x + .25, 1.8, z + .3, x + 1.6, 1.92, z + 1.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .5) > .2) ? Rgb(150, 172, 164) : Rgb(92, 112, 108); })->Keep();
	}
	pcModel->Box(4.6, 2.2, 3.5, 6, 3, 3.8, Rgb(164, 158, 130));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStandingFan(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("standing fan");
	pcModel->Room(0, 0, 0, 3, 3, 1, FK_DeskFan);
	pcModel->Room(0, 1, 4, 3, 2, 8, FK_DeskFan);
	pcModel->Cylinder(2, 1.4, 1.4, 1, 0, .4, gsDark, FK_DeskFan);
	pcModel->Wire(SPoint(1.4, 1.4, .4), SPoint(1.4, 1.4, 4.8), gsPale, FK_DeskFan, 2);
	pcModel->Cylinder(1, 1.4, 5.8, 1.35, 1.6, 2, [](const SPoint& p, const SPoint& n)
	{
		if (PyHypot(p.x - 1.4, p.z - 5.8) < 1.1)
		{
			return (PyMod(atan2(p.z - 5.8, p.x - 1.4) * 1.6, 2) < 1) ? Rgb(92, 128, 132) : Rgb(40, 54, 58);
		}
		return gsPale;
	}, FK_DeskFan);
	pcModel->Cylinder(1, 1.4, 5.8, .4, .8, 1.6, gsSteel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFloorLamp(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("floor lamp", 1, 1, 1);
	pcModel->Cylinder(2, 1, 1, .7, 0, .3, gsDark, FK_LampPost);
	pcModel->Wire(SPoint(1, 1, .3), SPoint(1, 1, 6), Rgb(150, 140, 110), FK_LampPost, 2);
	pcModel->Cone(2, 1, 1, 1, .6, 6, 7.4, Rgb(250, 202, 124), FK_StreetLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBareBulb(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("bare bulb", 1, 1, 1);
	pcModel->Wire(SPoint(.8, .8, 0), SPoint(.8, .8, 5.6), gsHomesWood, FK_LampPost, 2);
	pcModel->ThinWire(SPoint(.8, .8, 5.6), SPoint(1.6, 1.4, 5.4), gsHomesWood);
	pcModel->ThinWire(SPoint(1.6, 1.4, 5.4), SPoint(1.6, 1.4, 4.7), gsBlack);
	pcModel->Ball(SPoint(1.6, 1.4, 4.4), .42, Rgb(255, 226, 150), FK_StreetLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeElectrics(CModels* pcModels)
{
	MakeTelevision(pcModels);
	MakeTelevisionCrate(pcModels);
	MakeBigTelevision(pcModels);
	MakeHiFi(pcModels);
	MakeRadio(pcModels);
	MakeTelephoneTable(pcModels);
	MakeWallTelephone(pcModels);
	MakeWallOfScreens(pcModels);
	MakeCaretakerMonitors(pcModels);
	MakeStandingFan(pcModels);
	MakeFloorLamp(pcModels);
	MakeBareBulb(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePotPlant(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("pot plant", 1, 1, 1);
	AddPlant(pcModel, 1.5, 1.5, 4.6, Rgb(150, 92, 66), Rgb(74, 118, 82), 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBigPlant(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("big plant", 1, 1, 1);
	AddPlant(pcModel, 1.8, 1.8, 7.4, Rgb(96, 106, 104), Rgb(64, 112, 88), 9);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDrinksBar(CModels* pcModels)
{
	const float64	afZ[] = {3.4, 5.2};
	CModel*			pcModel;
	int32			i;
	float64			z;

	pcModel = pcModels->Add("drinks bar");
	pcModel->Box(0, 3.6, 0, 7, 5.2, 4.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.4) > .2) ? Rgb(90, 60, 48) : Rgb(56, 40, 36); }, FK_Counter);
	pcModel->Box(0, 3.4, 4.2, 7, 5.6, 4.6, Rgb(105, 117, 131), FK_Counter);
	pcModel->Box(0, 0, 0, 7, 1.2, 7.6, Rgb(58, 50, 56), FK_Shelf);
	for (i = 0; i < 2; i++)
	{
		z = afZ[i];
		pcModel->Box(.2, 1, z, 6.8, 1.6, z + .2, gsWalnut, FK_Shelf);
		AddBottles(pcModel, .6, 6.6, 1.3, z + .2, (int32)z, 1.3);
	}
	pcModel->Box(.3, 1.2, 7.2, 6.7, 1.4, 7.5, gsPink, FK_NeonTube)->Keep();
	AddBottles(pcModel, 4.6, 6, 4.4, 4.6, 8, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFrontDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("front desk");
	pcModel->Box(0, 2, 0, 7, 3.8, 4.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1.75) > .15) ? Rgb(70, 98, 100) : Rgb(44, 62, 66); }, FK_Counter);
	pcModel->Box(0, 1.8, 4.6, 7, 4, 5, Rgb(156, 146, 116), FK_Counter);
	pcModel->Box(.2, 0, 3, 6.8, 2, 3.4, Rgb(112, 108, 90), FK_Desk);
	AddTerminal(pcModel, .8, .1, 3.4);
	pcModel->Box(4.8, 2.4, 5, 6.2, 3.4, 5.5, Rgb(150, 74, 58), FK_Phone);
	pcModel->Box(1, 3.8, 3, 6, 3.95, 3.6, gsCyan, FK_BlueNeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNoticeBoard(CModels* pcModels)
{
	const struct {float64 x; float64 z; float64 w; float64 h; SPaint sColour;}	asRows[] =
	{
		{.6, 5.6, 1.2, 1.4, gsHomesPaper},
		{2.2, 5.2, 1.4, 1.8, Rgb(110, 126, 123)},
		{4, 5.7, 1.4, 1.2, gsHomesPaper},
		{.7, 4.1, 1.5, 1.1, Rgb(108, 142, 138)},
		{2.7, 4, 1, .9, gsHomesPaper},
		{4.2, 4.1, 1.1, 1.2, Rgb(164, 96, 78)},
	};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	z;
	float64	w;
	float64	h;
	SPaint	sColour;

	pcModel = pcModels->Add("notice board");
	pcModel->Box(0, 0, 3.6, 6, .4, 7.6, [](const SPoint& p, const SPoint& n) { return ((p.x < .25) || (p.x > 5.75) || (p.z < 3.85) || (p.z > 7.35)) ? Rgb(71, 80, 78) : Rgb(100, 110, 115); }, FK_Poster);
	for (i = 0; i < 6; i++)
	{
		x = asRows[i].x;
		z = asRows[i].z;
		w = asRows[i].w;
		h = asRows[i].h;
		sColour = asRows[i].sColour;
		pcModel->Box(x, .4, z, x + w, .46, z + h, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLetterboxes(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("letterboxes");
	pcModel->Box(0, 0, 2.6, 7, 1.4, 7.4, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((PyMod(p.x, 1.4) < .12) || (PyMod(p.z, 1.2) < .12)))
		{
			return Rgb(52, 64, 66);
		}
		if ((n.y > .5) && ((.3 < PyMod(p.x, 1.4)) && (PyMod(p.x, 1.4) < 1.1)) && ((.75 < PyMod(p.z, 1.2)) && (PyMod(p.z, 1.2) < .92)))
		{
			return Rgb(26, 34, 36);
		}
		return Rgb(128, 134, 120);
	}, FK_PostBox);
	pcModel->Box(3.2, 1.4, 5.2, 3.9, 1.6, 5.9, gsHomesPaper);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFireHose(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("fire hose");
	pcModel->Box(0, 0, 3.4, 2.8, .8, 6.4, Rgb(156, 62, 48), FK_FireHydrant);
	pcModel->Cylinder(1, 1.4, 4.9, 1, .8, 1, [](const SPoint& p, const SPoint& n)
	{
		return (PyRemainder((int32)(PyHypot(p.x - 1.4, p.z - 4.9) * 4), 2) != 0) ? Rgb(190, 170, 128) : Rgb(113, 124, 130);
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeClothesRack(CModels* pcModels)
{
	const struct {SPoint sA; SPoint sB;}	asRows[] =
	{
		{SPoint(.4, 0, 0), SPoint(.4, 2.6, 4.6)},
		{SPoint(.4, 2.6, 0), SPoint(.4, 0, 4.6)},
		{SPoint(5.6, 0, 0), SPoint(5.6, 2.6, 4.6)},
		{SPoint(5.6, 2.6, 0), SPoint(5.6, 0, 4.6)},
		{SPoint(.4, 0, 4.6), SPoint(5.6, 0, 4.6)},
		{SPoint(.4, 2.6, 4.6), SPoint(5.6, 2.6, 4.6)},
	};
	const struct {float64 x; float64 y; SPaint sColour;}	asRows2[] =
	{
		{.7, 2.6, Rgb(152, 96, 72)},
		{2.4, 2.6, Rgb(162, 160, 144)},
		{4.1, 2.6, Rgb(90, 122, 134)},
		{1.4, 0, Rgb(146, 128, 84)},
		{3.4, 0, Rgb(128, 142, 134)},
	};
	CModel*	pcModel;
	int32	i;
	SPoint	sA;
	SPoint	sB;
	float64	x;
	float64	y;
	SPaint	sColour;

	pcModel = pcModels->Add("clothes rack", 1, 1, 2);
	for (i = 0; i < 6; i++)
	{
		sA = asRows[i].sA;
		sB = asRows[i].sB;
		pcModel->Wire(sA, sB, gsPale, FK_Pole);
	}
	for (i = 0; i < 5; i++)
	{
		x = asRows2[i].x;
		y = asRows2[i].y;
		sColour = asRows2[i].sColour;
		pcModel->Quad(SPoint(x, y, 2), SPoint(x + 1.3, y, 2), SPoint(x, y, 4.6), sColour, FK_Poster);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBoiler(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("boiler");
	pcModel->Cylinder(2, 3.4, 3.2, 3, .8, 9, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(64, 79, 82);
		}
		return (PyMod(p.z, 2.6) < .25) ? Rgb(84, 56, 46) : Rgb(75, 92, 96);
	}, FK_SteamPipe);
	pcModel->Box(1, 1, 0, 5.8, 5.4, .8, gsDark, FK_SteamPipe);
	pcModel->Box(2.2, 5.6, 1.4, 4.6, 6.6, 3.6, Rgb(52, 54, 52), FK_Generator);
	pcModel->Box(2.7, 6.6, 1.9, 4.1, 6.7, 2.8, Rgb(250, 132, 58))->Keep();
	pcModel->Cylinder(2, 3.4, 2.4, .7, 9, 13, gsSteel, FK_SteamPipe);
	pcModel->Cylinder(1, 3.4, 6, .6, 6, 6.4, Rgb(190, 190, 168));
	pcModel->Wire(SPoint(5.9, 4.6, 5), SPoint(6.8, 4.6, 5), gsCopper, FK_SteamPipe, 2);
	pcModel->Wire(SPoint(6.8, 4.6, 5), SPoint(6.8, 4.6, 0), gsCopper, FK_SteamPipe, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGenerator(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("generator");
	pcModel->Box(0, .4, .5, 5.6, 3.8, 3.8, [](const SPoint& p, const SPoint& n)
	{
		if ((fabs(n.z) < .5) && ((1 < p.x) && (p.x < 3.4)) && (PyMod(p.z, .7) < .35))
		{
			return Rgb(52, 60, 56);
		}
		return Rgb(116, 129, 122);
	}, FK_Generator);
	pcModel->Box(0, .2, 0, 5.6, 4, .5, gsDark, FK_Generator);
	pcModel->Cylinder(2, 1, 1.2, .35, 3.8, 6.2, Rgb(75, 83, 86), FK_Conduit);
	pcModel->Box(4, 3.8, 2, 5.2, 3.95, 3.2, Rgb(62, 72, 70));
	pcModel->Box(4.3, 3.95, 2.6, 4.7, 4.05, 2.9, Rgb(222, 78, 62))->Keep();
	pcModel->ThinWire(SPoint(5.2, 3.9, 2.2), SPoint(6.4, 5, .1), gsBlack);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWorkbench(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("workbench");
	AddDesk(pcModel, 7, 3, Rgb(95, 104, 109), 4);
	pcModel->Box(0, 0, 4, 7, .3, 7.4, Rgb(66, 80, 80), FK_Shelf);
	for (i = 0; i < 6; i++)
	{
		pcModel->Box(.6 + i * 1.1, .3, 5 + i % 2 * .4, .9 + i * 1.1, .5, 6.8, (i % 2 != 0) ? Rgb(150, 156, 144) : Rgb(168, 96, 62));
	}
	pcModel->Box(1, .9, 4, 2.4, 2, 5, Rgb(92, 118, 122), FK_ValveWheel);
	pcModel->Box(3.6, 1, 4, 5.4, 2.4, 4.8, Rgb(152, 64, 50), FK_FuseBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGasBottle(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("gas bottle", 1, 1, 1);
	pcModel->Cylinder(2, 1, 1, .95, 0, 3.4, Rgb(170, 94, 58), FK_HalonCylinder);
	pcModel->Cylinder(2, 1, 1, .4, 3.4, 4, gsPale, FK_HalonCylinder);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetBins(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{0, Rgb(74, 96, 84)}, {3.6, Rgb(88, 92, 88)}};
	const struct {float64 x; SPaint sColour;}	asRows2[] = {{0, Rgb(92, 118, 102)}, {3.6, Rgb(108, 112, 104)}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("street bins");
	for (i = 0; i < 2; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Box(x, .2, .3, x + 3.1, 3.2, 5, [=](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && (p.z > 4.5)) ? Times(sColour, .7) : sColour; }, FK_Bin);
	}
	for (i = 0; i < 2; i++)
	{
		x = asRows2[i].x;
		sColour = asRows2[i].sColour;
		pcModel->Box(x, 0, 5, x + 3.1, 3.4, 5.4, sColour, FK_Bin);
	}
	pcModel->Ball(SPoint(3.4, 4.2, .8), 1.1, Rgb(32, 38, 42), FK_Rubbish);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShared(CModels* pcModels)
{
	MakePotPlant(pcModels);
	MakeBigPlant(pcModels);
	MakeDrinksBar(pcModels);
	MakeFrontDesk(pcModels);
	MakeNoticeBoard(pcModels);
	MakeLetterboxes(pcModels);
	MakeFireHose(pcModels);
	MakeClothesRack(pcModels);
	MakeBoiler(pcModels);
	MakeGenerator(pcModels);
	MakeWorkbench(pcModels);
	MakeGasBottle(pcModels);
	MakeStreetBins(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// In people's homes.
//
//////////////////////////////////////////////////////////////////////////
void AddHomeModels(CModels* pcModels)
{
	MakeSleeping(pcModels);
	MakeSitting(pcModels);
	MakeTables(pcModels);
	MakeStoring(pcModels);
	MakeWater(pcModels);
	MakeCooking(pcModels);
	MakeElectrics(pcModels);
	MakeShared(pcModels);
}

