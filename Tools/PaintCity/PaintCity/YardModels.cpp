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


const SPaint	gsCloth = {96, 74, 78, false};
const SPaint	gsBlue = {62, 82, 100, false};
const SPaint	gsTarp = {66, 84, 86, false};
const SPaint	gsTorchBrass = {186, 150, 84, false};
const SPaint	gsTorchGrip = {150, 62, 44, false};
const SPaint	gsYardsWood = {83, 95, 93, false};
const SPaint	gsYardsPaper = {156, 150, 128, false};
const SPaints	gsGrass(Rgb(74, 96, 66), Rgb(92, 108, 70), Rgb(60, 84, 66), Rgb(112, 114, 74));
const SPaints	gsStraw(Rgb(118, 108, 76), Rgb(104, 94, 68), Rgb(92, 88, 66));


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddBag(CSolids* pcParts, float64 x, float64 y, float64 r, const SPaint& sColour)
{
	pcParts->Ball(SPoint(x, y, r * .75), r, sColour, FK_Rubbish);
	pcParts->Cone(2, x, y, .3, .5, r * 1.6, r * 1.6 + .6, Times(sColour, 1.3));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddCloth(CSolids* pcParts, float64 x, float64 w, int32 y, float64 z, float64 h, const SPaint& sColour)
{
	pcParts->Picture(SPoint(x, y, z - h), SPoint(x + w, y, z - h), SPoint(x, y, z), [=](float64 u, float64 v) { return Times(sColour, (PyMod(u, 1.1) < .3) ? .86 : 1); }, FK_CardboardBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint StripesPaint(const SPaint& sA, const SPaint& sB, float64 w = 1.2)
{
	return CPaint([=](const SPoint& p, const SPoint& n) { return (PyMod((p.x + p.y + p.z) / w, 2) < 1) ? sA : sB; });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddStool(CSolids* pcParts, float64 x, float64 y)
{
	AddPole(pcParts, x, y, 0, 2.4, .2, gsSteel, FK_BarStool);
	pcParts->Cylinder(2, x, y, .75, 2.4, 2.9, Rgb(150, 74, 62), FK_BarStool);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintVend(const SPoint& p, const SPoint& n)
{
	float64	x;
	float64	z;

	if (n.y > .5)
	{
		x = p.x;
		z = p.z;
		if (((1.9 < x) && (x < 4.9)) && ((3 < z) && (z < 8.4)))
		{
			return Open();
		}
		if (((5.2 < x) && (x < 6)) && ((4 < z) && (z < 6.6)))
		{
			return Rgb(28, 36, 40);
		}
		if (((2 < x) && (x < 5)) && ((.9 < z) && (z < 1.9)))
		{
			return Rgb(22, 28, 32);
		}
	}
	return (fabs(n.z) < .5) ? Rgb(66, 86, 92) : Rgb(84, 104, 106);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCab(const SPoint& p, const SPoint& n)
{
	if (n.y > .5)
	{
		if ((fabs(p.x - 4) < .12) || (p.z < .6))
		{
			return gsDark;
		}
		if (((1.6 < p.x) && (p.x < 3.4)) && ((3.6 < p.z) && (p.z < 5)))
		{
			return (PyMod(p.z, .5) < .25) ? Rgb(46, 58, 58) : Rgb(92, 108, 100);
		}
		if (((4.6 < p.x) && (p.x < 5.8)) && ((3.4 < p.z) && (p.z < 4.6)))
		{
			return Rgb(190, 146, 72);
		}
	}
	return Rgb(92, 108, 100);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawHole(float64 u, float64 v)
{
	if ((u < .5) || (u > 7.1) || (v < .5) || (v > 6.1))
	{
		return Rgb(112, 118, 104);
	}
	if (fabs(v - 2 - .3 * sin(u)) < .3)
	{
		return Rgb(176, 112, 60);
	}
	if (fabs(v - 3.4 + .3 * sin(u * .8)) < .3)
	{
		return Rgb(64, 112, 116);
	}
	return (fabs(v - 4.6) < .35) ? Rgb(96, 100, 96) : Rgb(12, 16, 18);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddCone(CSolids* pcParts, float64 x, float64 y)
{
	pcParts->Box(x - .8, y - .8, 0, x + .8, y + .8, .3, Rgb(30, 34, 38));
	pcParts->Cone(2, x, y, .6, .15, .3, 2.6, [](const SPoint& p, const SPoint& n) { return ((1.1 < p.z) && (p.z < 1.6)) ? Rgb(226, 210, 180) : Rgb(206, 104, 60); }, FK_Bollard);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawGlass(float64 u, float64 v)
{
	if ((PyMod(u, 5) < .25) || (v < .3) || (v > 8.4))
	{
		return Rgb(118, 140, 138);
	}
	return (PyMod(u + v, 5) > .6) ? Rgb(46, 66, 72) : Rgb(84, 110, 114);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintKiosk(const SPoint& p, const SPoint& n)
{
	if ((n.y > .5) && ((.9 < p.x) && (p.x < 7.1)) && ((4 < p.z) && (p.z < 8.2)))
	{
		return Open();
	}
	return PanelPaint(Rgb(74, 90, 84), 4).Get(p, n);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawNoren(float64 u, float64 v)
{
	if (PyMod(u, 2.4) < .3)
	{
		return Open();
	}
	if (((.9 < PyMod(u, 2.4)) && (PyMod(u, 2.4) < 1.8)) && ((.5 < v) && (v < 1.4)))
	{
		return Rgb(180, 156, 116);
	}
	return Rgb(112, 58, 54);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintSkip(const SPoint& p, const SPoint& n)
{
	float64	q;

	if (fabs(n.z) > .5)
	{
		return Rgb(52, 68, 66);
	}
	q = (fabs(n.y) > .5) ? p.x : p.y;
	return ((PyMod(q, 1.9) < .3) || (p.z < .8)) ? Rgb(40, 54, 54) : Rgb(70, 90, 84);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddCrate(CSolids* pcParts, float64 x, float64 y, float64 z, float64 s, const SPaint& sColour)
{
	pcParts->Box(x, y, z, x + s, y + s, z + s, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.z - z, 1.3) < .25) ? Times(sColour, .7) : sColour; }, FK_CardboardBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintSlats(const SPoint& p, const SPoint& n)
{
	if ((n.z > .5) && (PyMod(p.x, 1.5) < .3))
	{
		return Rgb(44, 54, 58);
	}
	return ((fabs(n.z) < .5) && (PyMod(p.z, 1) < .4)) ? Rgb(36, 44, 48) : Rgb(92, 106, 108);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawTarp(float64 u, float64 v)
{
	return ((PyMod(u, 2.6) < .25) || (PyMod(v, 3.4) < .2)) ? Times(gsTarp, .82) : gsTarp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTyre(CSolids* pcParts, float64 x, float64 y, int32 z, const SPaint& sColour = Rgb(34, 40, 44))
{
	pcParts->Cylinder(2, x, y, 1.8, z, z + .95, [=](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return (PyHypot(p.x - x, p.y - y) < .95) ? Rgb(10, 13, 15) : Times(sColour, 1.25);
		}
		return (p.z - z < .16) ? Times(sColour, .7) : sColour;
	}, FK_Wheel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBoard(const SPoint& p, const SPoint& n)
{
	if (n.y > .5)
	{
		if (((2.2 < p.x) && (p.x < 5.8)) && ((10.6 < p.z) && (p.z < 13.2)) && !(((2.6 < p.x) && (p.x < 5.4)) && ((11 < p.z) && (p.z < 12.8))))
		{
			return Rgb(196, 104, 66);
		}
		return Rgb(138, 142, 126);
	}
	return Rgb(84, 92, 86);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintGuard(const SPoint& p, const SPoint& n)
{
	float64	q;

	if (fabs(n.z) > .5)
	{
		return Rgb(74, 90, 90);
	}
	q = (fabs(n.y) > .5) ? p.x : p.y;
	if (((5 < p.z) && (p.z < 8.4)) && ((1.2 < q) && (q < 6.8)) && (fabs(q - 4) > .2))
	{
		return Rgb(232, 172, 96);
	}
	if ((n.y > .5) && (p.z < 1.6))
	{
		return StripesPaint(Rgb(190, 140, 70), Rgb(32, 36, 40)).Get(p, n);
	}
	return Rgb(94, 108, 102);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCash(const SPoint& p, const SPoint& n)
{
	float64	x;
	float64	z;

	if (n.y > .5)
	{
		x = p.x;
		z = p.z;
		if (((2.2 < x) && (x < 5)) && ((5 < z) && (z < 7.2)))
		{
			return ((PyMod(z * 2.2, 1) > .35) || (x < 2.6)) ? Rgb(232, 160, 72) : Rgb(120, 78, 40);
		}
		if (((2.2 < x) && (x < 5)) && ((3.4 < z) && (z < 4.6)))
		{
			return ((PyMod(x * 2, 1) < .5) || (PyMod(z * 2.4, 1) < .5)) ? Rgb(28, 34, 38) : Rgb(150, 152, 134);
		}
		if (((5.4 < x) && (x < 6.2)) && ((3.4 < z) && (z < 6.8)))
		{
			return Rgb(30, 36, 40);
		}
	}
	return Rgb(88, 100, 94);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintExch(const SPoint& p, const SPoint& n)
{
	if ((n.y > .5) && ((4 < p.x) && (p.x < 7)) && ((1 < p.z) && (p.z < 8)))
	{
		if (PyMod(p.x * 2.3 + p.z * .5, 1) < .3)
		{
			return Rgb(170, 110, 62);
		}
		if (PyMod(p.x * 1.7 - p.z * .8, 1) < .25)
		{
			return Rgb(92, 150, 150);
		}
		return (PyMod(p.z, 1.2) < .25) ? Rgb(160, 160, 140) : Rgb(26, 32, 36);
	}
	return PanelPaint(Rgb(104, 114, 102), 4).Get(p, n);
}


//////////////////////////////////////////////////////////////////////////
//
// Wire netting on posts so far apart, under a rail that's fTop up.
//
//////////////////////////////////////////////////////////////////////////
static CTexture LinkTexture(const SPaint& sPost, const SPaint& sWire, float64 fTop, float64 fApart, float64 fPost)
{
	return CTexture([=](float64 u, float64 v)
	{
		if ((v > fTop) || (v < .25) || (PyMod(u, fApart) < fPost))
		{
			return sPost;
		}
		return ((PyMod(u + v, 1) < .2) || (PyMod(u - v, 1) < .2)) ? sWire : Open();
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintFins(const SPoint& p, const SPoint& n)
{
	return ((fabs(n.z) < .5) && (PyMod(p.x + p.y, .9) < .4)) ? Rgb(50, 64, 66) : Rgb(98, 112, 104);
}


//////////////////////////////////////////////////////////////////////////
//
// What's on a poster: a line of writing along its foot, and a disc, stripes or a band.
//
//////////////////////////////////////////////////////////////////////////
static CTexture PosterTexture(const SPaint& sColour, const SPaint& sOther, float64 w, float64 h, int32 iDesign)
{
	return CTexture([=](float64 u, float64 v)
	{
		bool	bOther;

		if ((v < h * .3) && (PyMod(v, .5) < .22) && (PyMod(u, 1.3) < 1))
		{
			return Rgb(24, 30, 34);
		}
		if (iDesign == 0)
		{
			bOther = PyHypot(u - w / 2, v - h * .62) < w * .3;
		}
		else if (iDesign == 1)
		{
			bOther = PyMod(u + v, 1.6) < .7;
		}
		else
		{
			bOther = (h * .45 < v) && (v < h * .8);
		}
		return bOther ? sOther : sColour;
	});
}


//////////////////////////////////////////////////////////////////////////
//
// Five of them beside one another, or those from iFrom to before iTo.
//
//////////////////////////////////////////////////////////////////////////
static void AddPoster(CSolids* pcParts, const SPaints& sColours, int32 iSeed, int32 iFrom = 0, int32 iTo = 5)
{
	const struct {float64 x; float64 z; float64 w; float64 h;}	asPlaces[] =
	{
		{.5, 4.2, 2.6, 3.6},
		{3.4, 4.6, 2.2, 3},
		{.8, .8, 2.2, 3},
		{3.4, .6, 2.8, 3.6},
		{5.9, 3.6, 1.8, 2.8},
	};
	CPythonRandom	cRandom;
	SPaint			sColour;
	SPaint			sOther;
	float64			x;
	float64			z;
	int32			iDesign;
	int32			i;

	cRandom.Init((uint32)iSeed);
	for (i = 0; i < 5; i++)
	{
		sColour = Choice(&cRandom, sColours);
		sOther = Choice(&cRandom, sColours);
		iDesign = cRandom.Below(3);
		if ((iFrom <= i) && (i < iTo))
		{
			x = asPlaces[i].x;
			z = asPlaces[i].z;
			pcParts->Picture(SPoint(x, .15, z), SPoint(x + asPlaces[i].w, .15, z), SPoint(x, .15, z + asPlaces[i].h), PosterTexture(sColour, sOther, asPlaces[i].w, asPlaces[i].h, iDesign), FK_Poster);
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Grass and stalks, each a line from the ground.
//
//////////////////////////////////////////////////////////////////////////
static void AddBlades(CSolids* pcParts, int32 iSeed, int32 iNum, float64 x0, float64 y0, float64 x1, float64 y1, float64 fLow, float64 fHigh, const SPaints& sColours, float64 fLean = 1.2, int32 iThick = 1)
{
	CPythonRandom	cRandom;
	int32			i;
	float64			x;
	float64			y;
	float64			h;
	float64			a;
	float64			b;
	SPaint			sRandom;
	float64			fRandom;
	SPaint			sColour;
	SPoint			sP;
	SPoint			sQ;

	cRandom.Init((uint32)iSeed);
	for (i = 0; i < iNum; i++)
	{
		x = cRandom.Uniform(x0, x1);
		y = cRandom.Uniform(y0, y1);
		h = cRandom.Uniform(fLow, fHigh);
		a = cRandom.Uniform(-fLean, fLean);
		b = cRandom.Uniform(-fLean, fLean);
		sRandom = Choice(&cRandom, sColours);
		fRandom = cRandom.Uniform(.8, 1.15);
		sColour = Times(sRandom, fRandom);
		sP = SPoint(x + a * .35, y + b * .35, h * .6);
		sQ = SPoint(x + a, y + b, h * cRandom.Uniform(.82, 1));
		pcParts->Wire(SPoint(x, y, 0), sP, Times(sColour, .72), FK_Air, iThick);
		pcParts->Wire(sP, sQ, sColour);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddLeaf(CSolids* pcParts, float64 x, float64 y, float64 z, float64 r, const SPaint& sColour)
{
	pcParts->Ball(SPoint(x, y, z), r, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.x * 3.1 + p.y * 2.3 + p.z * 4.1, 1.7) < .6) ? Times(sColour, .7) : sColour; });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBarb(CSolids* pcParts, const SNumbers& sA, const SNumbers& sB)
{
	const float64	afZ[] = {8.6, 9.3};
	int32			i;
	float64			z;

	for (i = 0; i < 2; i++)
	{
		z = afZ[i];
		pcParts->ThinWire(SPoint(sA.af[0], sA.af[1], z), SPoint(sB.af[0], sB.af[1], z), Rgb(112, 128, 122));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSide(CSolids* pcParts, const SNumbers& sA, const SNumbers& sB)
{
	pcParts->Picture(SPoint(sA.af[0], sA.af[1], 0), SPoint(sB.af[0], sB.af[1], 0), SPoint(sA.af[0], sA.af[1], 8), LinkTexture(Rgb(118, 136, 128), Rgb(82, 100, 98), 7.7, 3.96, .28), FK_SubstationFence);
	AddBarb(pcParts, sA, sB);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPost(CSolids* pcParts, float64 x, float64 y)
{
	AddPole(pcParts, x, y, 0, 9.6, .25, Rgb(104, 120, 114), FK_SubstationFence);
}


//////////////////////////////////////////////////////////////////////////
//
// Canvas in wide stripes that have faded, with a seam between them.  It sags a little between its poles.
//
//////////////////////////////////////////////////////////////////////////
#define CANVAS_STRIPE	1.3
static SPaint DrawCanvas(float64 u, float64 v)
{
	SPaint	sColour;

	sColour = (PyMod(u, 2 * CANVAS_STRIPE) < CANVAS_STRIPE) ? Rgb(150, 143, 121) : Rgb(68, 94, 106);
	sColour = (PyMod(u, CANVAS_STRIPE) < .12) ? Times(sColour, .86) : sColour;
	return Times(sColour, 1 - .1 * sin(v * 1.1));
}


//////////////////////////////////////////////////////////////////////////
//
// Its front edge, that hangs down in a scallop to a stripe.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawDrape(float64 u, float64 v)
{
	if (v < .55 * fabs(PyMod(u, CANVAS_STRIPE) - CANVAS_STRIPE / 2) * 2)
	{
		return Open();
	}
	return Times(DrawCanvas(u, 0), (v > 1.25) ? .7 : .84);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetRibs(const SPaint& sColour, float64 u)
{
	return Times(sColour, (PyMod(u, .9) < .35) ? .74 : 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawTin(float64 u, float64 v)
{
	return GetRibs((((9 < u) && (u < 12)) && (v > 3)) ? Rgb(112, 88, 68) : Rgb(96, 104, 98), u);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBox(const SPoint& p, const SPoint& n)
{
	if ((n.y > .5) && ((p.z < 11.3) || (p.z > 13.7) || (fabs(p.x - 3.7) < .15)))
	{
		return Rgb(46, 60, 62);
	}
	return Rgb(94, 108, 102);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintUnits(const SPoint& p, const SPoint& n)
{
	float64	x;
	float64	z;

	if (n.y > .5)
	{
		x = p.x;
		z = p.z;
		if (((.9 < x) && (x < 3.4)) && ((5.4 < z) && (z < 7.6)))
		{
			return (PyHypot(x - 2.15, z - 6.5) < 1) ? Rgb(24, 32, 36) : Rgb(120, 124, 108);
		}
		if (((4.2 < x) && (x < 7)) && ((5.4 < z) && (z < 7.6)))
		{
			return (PyMod(z, .7) < .35) ? Rgb(28, 38, 42) : Rgb(84, 98, 94);
		}
		if (((.9 < x) && (x < 7)) && ((1 < z) && (z < 4.4)))
		{
			return ((PyMod(x, 2) < .25) || (z < 1.2) || (z > 4.2)) ? Rgb(40, 52, 54) : Rgb(122, 120, 100);
		}
	}
	return Rgb(104, 108, 94);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawRail(float64 u, float64 v)
{
	if ((v > 3.4) || (v < .4) || (PyMod(u, 2.4) < .3))
	{
		return Rgb(142, 150, 134);
	}
	return (v < 1.6) ? Rgb(64, 78, 78) : Open();
}


//////////////////////////////////////////////////////////////////////////
//
// A counter of goods under a striped awning.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFoodStall(CModels* pcModels)
{
	const SPaints	sGoods(Rgb(168, 96, 62), Rgb(182, 148, 82), Rgb(108, 128, 84), Rgb(150, 70, 58));
	const CTexture	cAwning([](float64 u, float64 v) { return (PyMod(u, 2.6) < 1.3) ? Rgb(150, 122, 74) : Rgb(62, 72, 70); });
	CPythonRandom	cRandom;
	CModel*			pcModel;
	float64			fHigh;
	int32			x;
	int32			y;
	int32			i;
	int32			j;

	pcModel = pcModels->Add("food stall", 2, 1, 4);
	pcModel->Box(.6, 3.4, 0, 15.4, 5.8, 4.2, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && (PyMod(p.x, 3) < .3))
		{
			return Rgb(52, 64, 64);
		}
		return (n.z > .5) ? Rgb(112, 104, 82) : Rgb(74, 84, 78);
	}, FK_Counter);
	cRandom.Init("food stall");
	for (i = 0; i < 10; i++)
	{
		for (j = 0; j < 2; j++)
		{
			fHigh = 4.5 + cRandom.Random() * .5;
			pcModel->Box(1.2 + i * 1.35, 3.8 + j * 1.0, 4.2, 2.2 + i * 1.35, 4.6 + j * 1.0, fHigh, Choice(&cRandom, sGoods));
		}
	}
	cRandom.Kill();
	for (i = 0; i < 4; i++)
	{
		x = (i / 2 == 0) ? 1 : 15;
		y = (i % 2 == 0) ? 1 : 6;
		AddPole(pcModel, x, y, 0, (y < 3) ? 10 : 8.6, .25, gsMid, FK_Pole);
	}
	pcModel->Box(1, .8, 0, 15, 1.2, 8, Rgb(46, 58, 60), FK_CorrugatedSteel);
	pcModel->Picture(SPoint(.2, 7.4, 8.4), SPoint(15.8, 7.4, 8.4), SPoint(.2, .6, 10.6), cAwning, FK_PatchedSheet);
	pcModel->Picture(SPoint(.2, 7.4, 7.5), SPoint(15.8, 7.4, 7.5), SPoint(.2, 7.4, 8.4), cAwning);
	pcModel->Box(1.4, 1.25, 6.6, 14.6, 1.6, 7.2, Rgb(255, 226, 150), FK_FluorescentTube)->Keep();
	pcModel->Ball(SPoint(3, 7, 6.6), .8, Rgb(244, 150, 74), FK_StreetLamp)->Keep();
	pcModel->Ball(SPoint(13, 7, 6.6), .8, Rgb(244, 150, 74), FK_StreetLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeVendingMachine(CModels* pcModels, CPythonRandom* pcRandom)
{
	CModel*	pcModel;
	int32	i;
	int32	j;

	pcModel = pcModels->Add("vending machine");
	pcModel->Box(1.4, .6, 0, 6.6, 4.6, 9.2, PaintVend, FK_VendingMachine);
	pcModel->Box(1.8, 4.0, 2.8, 5, 4.4, 8.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 1.8) > .5) ? Rgb(118, 212, 216) : Rgb(46, 74, 80); })->Keep();
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 3; j++)
		{
			pcModel->Box(2.1 + i * .72, 4.3, 3.6 + j * 1.8, 2.55 + i * .72, 4.55, 4.7 + j * 1.8, Choice(pcRandom, SPaints(Rgb(206, 144, 82), Rgb(190, 84, 72), Rgb(228, 226, 190), Rgb(70, 110, 120))))->Keep();
		}
	}
	pcModel->Box(5.4, 4.6, 5.6, 5.8, 4.7, 6.2, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// The outside of a phone booth's back wall: a steel panel in a frame, with a
// vent, a seam and a stripe.  It's 5.2 across, and u is from an edge.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBoothBack(float64 u, float64 z)
{
	if ((u < .4) || (u > 4.8) || (z < 1) || (z > 9.5))
	{
		return Rgb(92, 110, 108);
	}
	if ((z > 7.9) && (z < 8.6))
	{
		return Rgb(196, 140, 74);
	}
	if ((fabs(z - 5) < .12) || (u < .62) || (z > 9.3))
	{
		return Rgb(34, 44, 48);
	}
	if ((z > 1.6) && (z < 3.6) && (u > 1.4) && (u < 3.8))
	{
		return (PyMod(z, .7) < .35) ? Rgb(26, 34, 38) : Rgb(74, 90, 90);
	}
	return ((u + z * .5 > 5.2) && (u + z * .5 < 6.2)) ? Rgb(78, 95, 96) : Rgb(62, 78, 80);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePhoneBooth(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("phone booth");
	pcModel->Box(1.2, .8, 0, 6.8, 6.4, .5, gsDark, FK_PhoneBooth);
	pcModel->Picture(SPoint(1.4, 6.2, .5), SPoint(6.6, 6.2, .5), SPoint(1.4, 6.2, 10), [](float64 u, float64 v)
	{
		return (((.35 <= u) && (u <= 4.85)) && ((.35 < v) && (v < 9.2)) && (fabs(v - 3.4) > .2)) ? Open() : Rgb(86, 104, 102);
	});
	pcModel->Picture(SPoint(6.6, 6.2, .5), SPoint(6.6, 1, .5), SPoint(6.6, 6.2, 10), [](float64 u, float64 v)
	{
		if (((.35 <= u) && (u <= 4.85)) && ((.35 < v) && (v < 9.2)) && (fabs(v - 3.4) > .2))
		{
			return Rgb(120, 88, 54);
		}
		return Rgb(86, 104, 102);
	}, FK_PhoneBooth);
	pcModel->Box(1.4, 1, .5, 6.6, 1.3, 10, [](const SPoint& p, const SPoint& n) { return (n.y < -.5) ? PaintBoothBack(p.x - 1.4, p.z) : Rgb(212, 158, 92); }, FK_PhoneBooth)->Keep();
	pcModel->Box(1.4, 1, .5, 1.7, 6.2, 10, Rgb(170, 122, 72), FK_PhoneBooth);
	pcModel->Box(3, 1.3, 4, 5, 2.2, 7, Rgb(30, 38, 42), FK_Payphone);
	pcModel->Box(5.2, 1.3, 4.2, 5.6, 2, 6.4, Rgb(150, 60, 52));
	pcModel->Box(1.1, .7, 10, 6.9, 6.5, 11, [](const SPoint& p, const SPoint& n) { return ((fabs(n.z) < .5) && ((10.25 < p.z) && (p.z < 10.8))) ? Rgb(240, 196, 120) : Rgb(78, 96, 94); }, FK_PhoneBooth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeJunctionBox(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("junction box");
	pcModel->Box(1, .8, 0, 7, 3.8, 6, PaintCab, FK_JunctionBox);
	pcModel->Box(.8, .6, 6, 7.2, 4, 6.4, gsMid, FK_JunctionBox);
	pcModel->Cylinder(2, 6.4, 1.6, .4, 6.4, 9, gsCopper, FK_Conduit);
	pcModel->Wire(SPoint(1.4, 3.8, .8), SPoint(.4, 6, .1), gsBlack, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBagPile(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("bag pile", 1, 1, 1);
	AddBag(pcModel, 2.6, 2.6, 1.9);
	AddBag(pcModel, 5.4, 2.4, 1.7, Rgb(40, 48, 52));
	AddBag(pcModel, 3.9, 4.8, 1.8, Rgb(36, 42, 46));
	AddBag(pcModel, 6.4, 4.9, 1.3);
	AddBag(pcModel, 1.6, 5.4, 1.2, Rgb(46, 54, 56));
	pcModel->Ball(SPoint(4, 3, 3), 1.6, Rgb(34, 40, 44), FK_Rubbish);
	pcModel->Box(5.6, 6, 0, 7.2, 7.2, 1.1, gsYardsWood, FK_CardboardBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoadBarrier(CModels* pcModels)
{
	const int32	aiX[] = {1, 7};
	const int32	aiX2[] = {1, 7};
	CModel*		pcModel;
	int32		i;
	int32		x;

	pcModel = pcModels->Add("road barrier", 1, 1, 2);
	pcModel->Box(.2, 3.4, 3, 7.8, 4, 4.8, StripesPaint(Rgb(206, 146, 72), Rgb(30, 34, 38)), FK_ConcreteBarrier);
	pcModel->Box(.4, 3.5, 1.4, 7.6, 3.9, 2.2, StripesPaint(Rgb(206, 146, 72), Rgb(30, 34, 38)), FK_ConcreteBarrier);
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		pcModel->Wire(SPoint(x, 2.2, 0), SPoint(x, 3.7, 4.6), gsPale, FK_Pole, 2);
		pcModel->Wire(SPoint(x, 5.2, 0), SPoint(x, 3.7, 4.6), gsPale, FK_Pole, 2);
	}
	for (i = 0; i < 2; i++)
	{
		x = aiX2[i];
		pcModel->Ball(SPoint(x, 3.7, 5.4), .6, Rgb(250, 176, 76), FK_WarningBeacon)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCableTrench(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("cable trench", 1, 1, 2);
	pcModel->Picture(SPoint(.2, .6, .3), SPoint(7.8, .6, .3), SPoint(.2, 7.2, .3), DrawHole, FK_CableTrenchCover);
	pcModel->Box(.2, .6, 0, 7.8, 7.2, .28, Rgb(90, 96, 88), FK_CableTrenchCover);
	AddCone(pcModel, 1.2, 6.6);
	AddCone(pcModel, 6.8, 1.4);
	pcModel->Box(4.6, .4, .3, 7.6, 2.2, 1.0, Rgb(92, 84, 70), FK_Earth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBusShelter(CModels* pcModels)
{
	const float64	afX[] = {.8, 15.2};
	const float64	afY[] = {1, 5.8};
	const float64	afX2[] = {2, 7.4};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("bus shelter", 2);
	pcModel->Picture(SPoint(.6, 1, 1), SPoint(15.4, 1, 1), SPoint(.6, 1, 9.8), DrawGlass, FK_BusShelter);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			AddPole(pcModel, x, y, 0, 10, .3, gsSteel, FK_BusShelter);
		}
	}
	pcModel->Box(0, .4, 10, 16, 7.2, 10.8, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && ((10.2 < p.z) && (p.z < 10.6))) ? Rgb(110, 206, 210) : Rgb(68, 86, 88); }, FK_BusShelter);
	pcModel->Box(1.4, 1.8, 2.2, 8.4, 3.6, 2.7, gsYardsWood, FK_Bench);
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x, 2, 0, x + .4, 3.4, 2.2, gsDark, FK_Bench);
	}
	pcModel->Box(9.4, 1.2, 1.2, 12.4, 1.7, 8.4, [](const SPoint& p, const SPoint& n) { return (p.z > 4.6) ? Rgb(236, 176, 104) : Rgb(190, 116, 92); }, FK_BacklitSignBox)->Keep();
	pcModel->Box(13, 1.6, 0, 14.8, 3.4, 6, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((4 < p.z) && (p.z < 5.2)) && ((13.3 < p.x) && (p.x < 14.5)))
		{
			return Rgb(120, 214, 160);
		}
		return Rgb(96, 108, 98);
	}, FK_TicketMachine);
	pcModel->Box(1.6, 5, 8.6, 6.4, 5.4, 9.8, Rgb(250, 224, 160), FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNewsstand(CModels* pcModels)
{
	const SPaint	asColours[] = {gsYardsPaper, Rgb(128, 86, 78), gsYardsPaper, Rgb(84, 108, 112), Rgb(160, 140, 92), gsYardsPaper};
	const SPaint	asColours2[] = {gsYardsPaper, Rgb(150, 124, 84), Rgb(110, 124, 122), gsYardsPaper};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;

	pcModel = pcModels->Add("newsstand");
	pcModel->Box(.4, .4, 0, 7.6, 5, 9.4, PaintKiosk, FK_PublicTerminalBooth);
	pcModel->Box(.8, 3, 4, 7.2, 3.4, 8.3, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 1.4) > .3) ? Rgb(240, 186, 104) : Rgb(58, 72, 75); }, FK_LitGlassPane)->Keep();
	pcModel->Box(.2, 5, 3.4, 7.8, 6.6, 3.9, Rgb(112, 98, 72), FK_Counter);
	for (i = 0; i < 6; i++)
	{
		pcModel->Box(.6 + i * 1.15, 5.2, 3.9, 1.5 + i * 1.15, 6.3, 4.2, asColours[i]);
	}
	for (i = 0; i < 4; i++)
	{
		sColour = asColours2[i];
		pcModel->Picture(SPoint(.5 + i * 1.8, 5.1, .6), SPoint(2 + i * 1.8, 5.1, .6), SPoint(.5 + i * 1.8, 5.1, 2.9), [=](float64 u, float64 v) { return (PyMod(v, 1.2) > .3) ? sColour : Rgb(40, 48, 50); });
	}
	pcModel->Box(0, 0, 9.4, 8, 6.8, 10, Rgb(60, 76, 78), FK_CorrugatedSteel);
	pcModel->Box(1, 4.9, 8.4, 7, 5.3, 9.3, Rgb(111, 208, 212), FK_BacklitSignBox)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeNoodleBar(CModels* pcModels)
{
	const int32		aiX[] = {4, 7, 11};
	const float64	afX[] = {3.4, 8, 12};
	const float64	afX2[] = {3, 6, 9.6, 12.8};
	CModel*			pcModel;
	int32			i;
	int32			x;
	float64			x2;

	pcModel = pcModels->Add("noodle bar", 2);
	pcModel->Box(.4, .4, 0, 15.6, 1, 10, Rgb(58, 70, 70), FK_CorrugatedSteel);
	pcModel->Box(.4, .4, 0, 1, 4.4, 10, Rgb(68, 82, 80), FK_CorrugatedSteel);
	pcModel->Box(15, .4, 0, 15.6, 4.4, 10, Rgb(68, 82, 80), FK_CorrugatedSteel);
	pcModel->Box(1, 1, 3.6, 15, 1.4, 9.4, [](const SPoint& p, const SPoint& n) { return (p.z > 5) ? Rgb(246, 178, 92) : Rgb(178, 112, 62); }, FK_LitGlassPane)->Keep();
	for (i = 0; i < 3; i++)
	{
		x = aiX[i];
		pcModel->Cylinder(2, x, 2.4, .9, 4, 5.4, Rgb(120, 128, 118), FK_NoodleStandHotplate);
	}
	pcModel->Box(.4, 3.6, 0, 15.6, 5.2, 4, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(122, 98, 70);
		}
		return (PyMod(p.x, 2) < .25) ? Rgb(58, 48, 42) : Rgb(88, 70, 54);
	}, FK_Counter);
	for (i = 0; i < 3; i++)
	{
		x2 = afX[i];
		pcModel->Cone(2, x2, 4.4, .35, .6, 4, 4.6, Rgb(196, 188, 160));
	}
	pcModel->Picture(SPoint(1, 5, 7.4), SPoint(15, 5, 7.4), SPoint(1, 5, 9.8), DrawNoren, FK_Poster);
	pcModel->Box(0, 0, 10, 16, 6.4, 10.8, Rgb(62, 76, 78), FK_CorrugatedSteel);
	pcModel->Box(5.6, 3, 10.8, 10.4, 3.6, 12.8, Rgb(56, 40, 36), FK_BacklitSignBox);
	pcModel->Picture(SPoint(6, 3.7, 11.1), SPoint(10, 3.7, 11.1), SPoint(6, 3.7, 12.6), LettersTexture("bdf", Rgb(250, 170, 84), 4, 1.5, .3))->Keep();
	for (i = 0; i < 4; i++)
	{
		x2 = afX2[i];
		AddStool(pcModel, x2, 6.8);
	}
	pcModel->Cylinder(2, 13.6, 1.8, .6, 10.8, 13.4, gsSteel, FK_SteamPipe);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTaxiPost(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("taxi post");
	pcModel->Box(3.2, .8, 0, 4.8, 2.4, .5, gsDark, FK_Pole);
	AddPole(pcModel, 4, 1.6, .5, 9, .3, gsSteel);
	pcModel->Box(2.4, 1.1, 9, 5.6, 2.1, 11.4, [](const SPoint& p, const SPoint& n) { return (((9.5 < p.z) && (p.z < 10)) && (PyMod(p.x, .9) < .45)) ? Rgb(30, 32, 34) : Rgb(244, 190, 92); }, FK_BacklitSignBox)->Keep();
	pcModel->Box(3.3, 1.9, 4.4, 4.7, 2.7, 6.4, Rgb(150, 116, 60), FK_Phone);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLampsAcross(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("lamps across", 1, 1, 2);
	for (i = 0; i < 8; i++)
	{
		pcModel->Wire(SPoint(i, 4, 2.6 - .5 * (1 - PySquare((i - 4) / 4.0))), SPoint(i + 1, 4, 2.6 - .5 * (1 - PySquare((i - 3) / 4.0))), Rgb(14, 18, 22), FK_OverheadCable);
	}
	for (i = 0; i < 8; i++)
	{
		pcModel->ThinWire(SPoint(i, 4.6, 3 - .4 * (1 - PySquare((i - 4) / 4.0))), SPoint(i + 1, 4.6, 3 - .4 * (1 - PySquare((i - 3) / 4.0))), Rgb(48, 62, 66));
	}
	pcModel->Cone(2, 4, 4, 1.3, .4, 1.2, 1.9, Rgb(70, 88, 88), FK_StreetLamp);
	pcModel->Ball(SPoint(4, 4, 1), .8, Rgb(255, 224, 150), FK_StreetLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSkip(CModels* pcModels)
{
	const float64	afX[] = {.8, 6.7};
	const float64	afY[] = {1.6, 5.4};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("skip");
	pcModel->Box(.4, 1, .5, 7.6, 6, 5.4, PaintSkip, FK_Bin);
	pcModel->Quad(SPoint(.4, 6, 5.5), SPoint(3.9, 6, 5.5), SPoint(.4, 1, 6.4), Rgb(44, 56, 58), FK_Bin);
	pcModel->Quad(SPoint(4.1, 6, 5.5), SPoint(7.6, 6, 5.5), SPoint(4.1, 1, 6.4), Rgb(50, 62, 64), FK_Bin);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Cylinder(0, y, .5, .5, x, x + .5, gsBlack);
		}
	}
	AddBag(pcModel, 5.6, 7, 1);
	pcModel->Box(.8, 6.3, 0, 2.6, 7.6, 1.3, gsYardsWood, FK_CardboardBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCrateStack(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("crate stack", 1, 1, 1);
	AddCrate(pcModel, .6, .8, 0, 3.4, gsYardsWood);
	AddCrate(pcModel, 4.2, .6, 0, 3, Rgb(96, 92, 74));
	AddCrate(pcModel, 1, 1, 3.4, 3, Rgb(75, 93, 97));
	AddCrate(pcModel, 4.4, 4, 0, 2.6, Rgb(84, 92, 88));
	AddCrate(pcModel, 1.2, 4.6, 0, 2.4, gsYardsWood);
	AddCrate(pcModel, 4.3, .8, 3, 2.6, Rgb(74, 81, 85));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePallets(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("pallets", 1, 1, 2);
	pcModel->Box(.8, 1, 0, 7.2, 6.8, 2.9, PaintSlats, FK_WoodenFloor);
	pcModel->Picture(SPoint(1, 7.6, 0), SPoint(6.4, 7.6, 0), SPoint(1.4, 7, 5.6), [](float64 u, float64 v) { return (PyMod(v, 1.4) < .5) ? Open() : Rgb(73, 90, 93); }, FK_WoodenFloor);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTarpShelter(CModels* pcModels)
{
	const struct {float64 x; float64 h;}	asRows[] = {{.5, 3.5}, {7.5, 4}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	h;

	pcModel = pcModels->Add("tarp shelter");
	pcModel->Picture(SPoint(.2, 6.6, 3.4), SPoint(7.8, 6.6, 4), SPoint(.2, .6, 7), DrawTarp, FK_PatchedSheet);
	pcModel->Quad(SPoint(.2, 6.6, 3.4), SPoint(.2, .6, 7), SPoint(.2, 6.6, 0), Rgb(50, 66, 70), FK_PatchedSheet);
	pcModel->Box(.4, .6, 0, 7.6, 1, 6.6, Rgb(54, 62, 58), FK_CardboardBox);
	for (i = 0; i < 2; i++)
	{
		x = asRows[i].x;
		h = asRows[i].h;
		AddPole(pcModel, x, 6.4, 0, h, .2, gsYardsWood);
	}
	pcModel->Box(1, 1.8, 0, 6, 4.6, .9, Rgb(110, 104, 88), FK_Bunk);
	pcModel->Box(1, 1.8, .9, 2.4, 4.6, 1.4, Rgb(140, 136, 118));
	pcModel->Ball(SPoint(6.6, 5.4, .8), .7, Rgb(250, 176, 90), FK_StreetLamp)->Keep();
	AddCrate(pcModel, 5.4, 6.6, 0, 1.4, gsYardsWood);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTyreStack(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("tyre stack", 1, 1, 1);
	for (i = 0; i < 5; i++)
	{
		AddTyre(pcModel, 2.2 + .1 * (i % 2), 2.4, i);
	}
	for (i = 0; i < 3; i++)
	{
		AddTyre(pcModel, 5.8, 2.6 - .1 * (i % 2), i, Rgb(42, 48, 50));
	}
	for (i = 0; i < 2; i++)
	{
		AddTyre(pcModel, 3.8, 5.8, i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeEngineHoist(CModels* pcModels)
{
	const struct {SPoint sA; SPoint sB;}	asRows[] =
	{
		{SPoint(1, 1.4, .3), SPoint(1, 6.6, .3)},
		{SPoint(6.4, 1.4, .3), SPoint(6.4, 6.6, .3)},
		{SPoint(1, 1.4, .3), SPoint(6.4, 1.4, .3)},
		{SPoint(3.7, 1.4, .3), SPoint(3.7, 1.4, 8)},
		{SPoint(3.7, 1.4, 8), SPoint(3.7, 6.2, 9)},
		{SPoint(3.7, 1.4, 4), SPoint(3.7, 4, 8.4)},
	};
	CModel*	pcModel;
	int32	i;
	SPoint	sA;
	SPoint	sB;

	pcModel = pcModels->Add("engine hoist");
	for (i = 0; i < 6; i++)
	{
		sA = asRows[i].sA;
		sB = asRows[i].sB;
		pcModel->Wire(sA, sB, Rgb(176, 128, 66), FK_SteelGirder, 2);
	}
	pcModel->Wire(SPoint(3.7, 6, 8.9), SPoint(3.7, 6, 5.2), gsPale);
	pcModel->Box(2.4, 5, 3.2, 5.1, 7, 5.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, .8) < .3) ? Rgb(52, 60, 60) : Rgb(108, 116, 108); }, FK_Generator);
	pcModel->Cylinder(1, 2.6, 3.4, .5, 4.6, 7.2, gsCopper);
	pcModel->Quad(SPoint(2, 4.4, .06), SPoint(5.6, 4.4, .06), SPoint(2, 7.6, .06), Rgb(22, 26, 28));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWeldingBench(CModels* pcModels)
{
	const float64	afX[] = {.8, 6.7};
	const float64	afY[] = {1.6, 3.9};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			j;
	float64			y;

	pcModel = pcModels->Add("welding bench");
	pcModel->TakeTiesByPlace();
	pcModel->Box(.6, 1.4, 3.2, 7.4, 4.6, 3.8, Rgb(96, 100, 92), FK_Desk);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			pcModel->Box(x, y, 0, x + .5, y + .5, 3.2, gsDark, FK_Desk);
		}
	}
	pcModel->Box(1, 1.8, .4, 7, 4.2, .8, gsMid, FK_Desk);
	pcModel->Box(1.2, 2, 3.8, 3, 3.4, 5, Rgb(120, 72, 58), FK_FuseBox);
	pcModel->Cylinder(2, 6.2, 5.8, .75, 0, 5.4, Rgb(72, 104, 106), FK_HalonCylinder);
	pcModel->Cylinder(2, 4.6, 6, .75, 0, 5, Rgb(150, 100, 60), FK_HalonCylinder);
	pcModel->Box(4.2, 2.4, 3.8, 5.6, 3.2, 4.4, gsSteel, FK_ValveWheel);
	pcModel->Ball(SPoint(5.9, 3, 4.2), .45, Rgb(190, 236, 255), FK_PilotLight)->Keep();	//Its arc, which the game puts out.
	pcModel->Wire(SPoint(6.1, 3.1, 4.5), SPoint(6.5, 3.5, 5.1), gsTorchBrass, FK_Air, 2);
	pcModel->Wire(SPoint(6.5, 3.5, 5.1), SPoint(6.9, 4, 5.3), gsTorchGrip, FK_Air, 3);
	pcModel->Wire(SPoint(6.9, 4, 5.3), SPoint(6.5, 5.2, 4.9), gsBlack, FK_Air);
	pcModel->Wire(SPoint(3, 3, 4.4), SPoint(4.8, 3, 4.5), gsBlack);
	pcModel->Box(1, .9, .4, 7, 1.2, 6.6, Rgb(62, 74, 74), FK_CorrugatedSteel);
}


//////////////////////////////////////////////////////////////////////////
//
// A striped cloth from two poles behind a table to two in front of it, with its front edge hanging down.
//
//////////////////////////////////////////////////////////////////////////
static void AddMarketAwning(CModel* pcModel, const SPaint& sStripe, const SPaint& sBetween)
{
	const CTexture	cStripes([=](float64 u, float64 v) { return (PyMod(u, 2.2) < 1.1) ? sStripe : sBetween; });

	AddPole(pcModel, .6, 1.2, 9, 10.2, .2, gsSteel)->LeaveUnpainted();
	AddPole(pcModel, 7.4, 1.2, 9, 10.2, .2, gsSteel)->LeaveUnpainted();
	AddPole(pcModel, .6, 6.8, 0, 8.6, .2, gsSteel, FK_Pole)->LeaveUnpainted();
	AddPole(pcModel, 7.4, 6.8, 0, 8.6, .2, gsSteel, FK_Pole)->LeaveUnpainted();
	pcModel->Picture(SPoint(.1, 7.2, 8.6), SPoint(7.9, 7.2, 8.6), SPoint(.1, .8, 10.6), cStripes, FK_PatchedSheet)->LeaveUnpainted();
	pcModel->Picture(SPoint(.1, 7.25, 7.7), SPoint(7.9, 7.25, 7.7), SPoint(.1, 7.25, 8.6), cStripes)->LeaveUnpainted();
}


//////////////////////////////////////////////////////////////////////////
//
// Those out in the open have an awning.  A market hall's has none.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMarketTables(CModels* pcModels)
{
	const struct {const char* szName; const char* szGoods; SPaints sColours; SPaint sColour; bool bAwning; SPaint sStripe; SPaint sBetween;}	asRows[] =
	{
		{"market table", "market table", SPaints(Rgb(150, 86, 60), Rgb(176, 142, 80), Rgb(104, 122, 78), Rgb(134, 74, 70)), Rgb(118, 92, 70), true, Rgb(136, 72, 56), Rgb(168, 154, 124)},
		{"market electronics", "market electronics", SPaints(Rgb(84, 108, 112), Rgb(146, 144, 124), Rgb(60, 72, 76), Rgb(110, 120, 108)), Rgb(62, 80, 88), false, gsSteel, gsSteel},
		{"market electronics stall", "market electronics", SPaints(Rgb(84, 108, 112), Rgb(146, 144, 124), Rgb(60, 72, 76), Rgb(110, 120, 108)), Rgb(62, 80, 88), true, Rgb(58, 92, 100), Rgb(146, 148, 132)},
	};
	const float64 afX[] = {.6, 7.4};
	CModel*			pcModel;
	int32			k;
	const char*		szName;
	SPaint			sColour;
	CPythonRandom	cRandom;
	int32			i;
	int32			j;
	float64			fRandom;
	SPaint			sRandom;
	float64			x;

	for (k = 0; k < 3; k++)
	{
		szName = asRows[k].szName;
		sColour = asRows[k].sColour;
		cRandom.Init(asRows[k].szGoods);
		pcModel = pcModels->Add(szName);
		pcModel->Box(.4, 1.4, 2.6, 7.6, 5.6, 3.2, Rgb(104, 90, 68), FK_Counter);
		pcModel->Box(.5, 1.5, .8, 7.5, 5.5, 2.6, [=](const SPoint& p, const SPoint& n) { return (PyMod(p.x + p.y, 1.6) < .5) ? Times(sColour, .8) : sColour; }, FK_Counter);
		for (i = 0; i < 6; i++)
		{
			for (j = 0; j < 3; j++)
			{
				fRandom = cRandom.Random();
				sRandom = Choice(&cRandom, asRows[k].sColours);
				pcModel->Box(.8 + i * 1.12, 1.8 + j * 1.25, 3.2, 1.7 + i * 1.12, 2.8 + j * 1.25, 3.5 + fRandom * .9, sRandom, FK_CardboardBox);
			}
		}
		for (i = 0; i < 2; i++)
		{
			x = afX[i];
			AddPole(pcModel, x, 1.2, 0, 9, .2, gsSteel);
		}
		pcModel->Wire(SPoint(.6, 1.2, 9), SPoint(7.4, 1.2, 9), gsSteel, FK_Pole);
		pcModel->Wire(SPoint(4, 1.2, 9), SPoint(4, 3, 8.2), gsBlack);
		pcModel->Ball(SPoint(4, 3, 7.8), .75, Rgb(255, 222, 146), FK_StreetLamp)->Keep();
		if (asRows[k].bAwning)
		{
			AddMarketAwning(pcModel, asRows[k].sStripe, asRows[k].sBetween);
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeScrapClimber(CModels* pcModels)
{
	const int32 aiX[] = {2, 8};
	const int32 aiY[] = {3, 9};
	const int32 aiY2[] = {3, 9};
	const int32 aiZ[] = {3, 6, 9};
	const int32 aiX2[] = {2, 8};
	const int32 aiZ2[] = {3, 6, 9};
	const int32 aiX3[] = {3, 6};
	const struct {SPoint sA; SPoint sB;}	asRows[] =
	{
		{SPoint(11, 10, 0), SPoint(11, 12, 8)},
		{SPoint(11, 14, 0), SPoint(11, 12, 8)},
		{SPoint(11, 12, 8), SPoint(15.4, 12, 8)},
		{SPoint(15.4, 10, 0), SPoint(15.4, 12, 8)},
		{SPoint(15.4, 14, 0), SPoint(15.4, 12, 8)},
	};
	CModel*	pcModel;
	int32	i;
	int32	x;
	int32	j;
	int32	y;
	SPoint	sA;
	SPoint	sB;
	SPaint	sColour;
	int32	z;

	pcModel = pcModels->Add("scrap climber", 2, 2, 1);
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		for (j = 0; j < 2; j++)
		{
			y = aiY[j];
			sA = SPoint(x, y, 0);
			sB = SPoint(x, y, 9);
			sColour = gsSteel;
			pcModel->Wire(sA, sB, sColour, FK_Railing, 2);
		}
	}
	for (i = 0; i < 2; i++)
	{
		y = aiY2[i];
		for (j = 0; j < 3; j++)
		{
			z = aiZ[j];
			sA = SPoint(2, y, z);
			sB = SPoint(8, y, z);
			sColour = Rgb(150, 108, 64);
			pcModel->Wire(sA, sB, sColour, FK_Railing, 2);
		}
	}
	for (i = 0; i < 2; i++)
	{
		x = aiX2[i];
		for (j = 0; j < 3; j++)
		{
			z = aiZ2[j];
			sA = SPoint(x, 3, z);
			sB = SPoint(x, 9, z);
			sColour = Rgb(96, 142, 144);
			pcModel->Wire(sA, sB, sColour, FK_Railing, 2);
		}
	}
	pcModel->Box(2, 3, 5.6, 8, 9, 6, Rgb(92, 84, 68), FK_CatwalkGrating);
	pcModel->Picture(SPoint(8, 4, 6), SPoint(8, 7, 6), SPoint(14.6, 4, .4), [](float64 u, float64 v) { return ((.3 < u) && (u < 2.7)) ? Rgb(150, 160, 148) : Rgb(92, 108, 104); }, FK_CorrugatedSteel);
	for (i = 0; i < 6; i++)
	{
		pcModel->Wire(SPoint(3 + .001, 9 + i * .4, 6 - i), SPoint(6, 9 + i * .4, 6 - i), gsPale, FK_LadderRung);
	}
	for (i = 0; i < 2; i++)
	{
		x = aiX3[i];
		pcModel->Wire(SPoint(x, 9, 6), SPoint(x, 11.4, 0), gsPale, FK_LadderRung);
	}
	for (i = 0; i < 5; i++)
	{
		sA = asRows[i].sA;
		sB = asRows[i].sB;
		pcModel->Wire(sA, sB, Rgb(176, 128, 66), FK_Railing, 2);
	}
	pcModel->Wire(SPoint(13.2, 12, 8), SPoint(13.2, 12, 3), gsBlack);
	pcModel->Cylinder(2, 13.2, 12, 1.5, 1.9, 2.8, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyHypot(p.x - 13.2, p.y - 12) < .8)) ? Rgb(12, 14, 16) : Rgb(44, 50, 54); }, FK_Wheel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBasketballHoop(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;
	float64	a;

	pcModel = pcModels->Add("basketball hoop");
	AddPole(pcModel, 4, 1, 0, 12, .35, gsSteel);
	pcModel->Box(3, .4, 0, 5, 1.8, .6, gsDark, FK_Concrete);
	pcModel->Wire(SPoint(4, 1, 11), SPoint(4, 2.6, 12), gsSteel, FK_Air, 2);
	pcModel->Box(.6, 2.6, 9.8, 7.4, 3, 14.4, PaintBoard, FK_Poster);
	pcModel->Ring(SPoint(4, 4.7, 10.6), 1.4, Rgb(222, 116, 66), FK_Railing);
	for (i = 0; i < 8; i++)
	{
		a = i * .8;
		pcModel->ThinWire(SPoint(4 + 1.4 * cos(a), 4.7 + 1.4 * sin(a), 10.6), SPoint(4 + .8 * cos(a + .5), 4.7 + .8 * sin(a + .5), 8.6), Rgb(170, 172, 156));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWashingLine(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("washing line", 1, 1, 2);
	pcModel->Wire(SPoint(.5, 4.5, 0), SPoint(.5, 4.5, 9), gsSteel, FK_Pole, 2);
	pcModel->Wire(SPoint(7.5, 4.5, 0), SPoint(7.5, 4.5, 9), gsSteel, FK_Pole, 2);
	pcModel->Wire(SPoint(.4, 4, 8.8), SPoint(7.6, 4, 8.8), Rgb(150, 156, 144), FK_Pole);
	AddCloth(pcModel, 1, 1.8, 4, 8.7, 3.6, Rgb(128, 126, 112));
	AddCloth(pcModel, 3, 1.2, 4, 8.7, 2.6, gsCloth);
	AddCloth(pcModel, 4.4, 2, 4, 8.7, 4.4, Rgb(78, 100, 108));
	AddCloth(pcModel, 6.6, .8, 4, 8.7, 2.2, Rgb(150, 120, 78));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShrine(CModels* pcModels)
{
	const float64	afX[] = {1.6, 2.6, 5.4, 6.4};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("shrine");
	pcModel->Box(1, 1, 0, 7, 5.6, 1.2, Rgb(84, 92, 86), FK_Concrete);
	pcModel->Box(1.8, 1.4, 1.2, 6.2, 4, 6, [](const SPoint& p, const SPoint& n)
	{
		return ((n.y > .5) && ((2.4 < p.x) && (p.x < 5.6)) && ((1.8 < p.z) && (p.z < 5.4))) ? Open() : Rgb(96, 62, 56);
	}, FK_Concrete);
	pcModel->Box(2.4, 1.6, 1.8, 5.6, 2, 5.4, Rgb(236, 160, 84), FK_LitGlassPane)->Keep();
	pcModel->Ball(SPoint(4, 2.6, 3.2), .8, Rgb(120, 116, 96), FK_Concrete);
	pcModel->Cone(2, 4, 2.6, 1, .5, 1.4, 2.8, Rgb(110, 106, 90));
	pcModel->Quad(SPoint(.6, 5, 5.8), SPoint(7.4, 5, 5.8), SPoint(.6, 2.6, 8), Rgb(74, 90, 92), FK_CorrugatedSteel);
	pcModel->Quad(SPoint(.6, .6, 5.8), SPoint(7.4, .6, 5.8), SPoint(.6, 2.6, 8), Rgb(74, 90, 92), FK_CorrugatedSteel);
	for (i = 0; i < 4; i++)
	{
		x = afX[i];
		pcModel->Box(x - .25, 4.7, 1.2, x + .25, 5.1, 2, Rgb(196, 188, 160));
		pcModel->Ball(SPoint(x, 4.9, 2.4), .35, Rgb(255, 214, 120), FK_PilotLight)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGuardBooth(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("guard booth");
	pcModel->Box(.6, .6, 0, 7.4, 7.4, 9.4, PaintGuard, FK_GuardBooth);
	pcModel->Box(0, 0, 9.4, 8, 8, 10.2, Rgb(56, 70, 72), FK_GuardBooth);
	pcModel->Ball(SPoint(4, 4, 10.8), .7, Rgb(250, 170, 80), FK_WarningBeacon)->Keep();
	pcModel->Box(6.4, 6.8, 7, 7.8, 7.8, 7.8, Rgb(128, 142, 132), FK_CCTVCamera);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBollards(CModels* pcModels)
{
	const float64	afX[] = {1.4, 4, 6.6};
	const float64	afA[] = {1.4, 4};
	CModel*			pcModel;
	int32			i;
	float64			x;
	float64			a;

	pcModel = pcModels->Add("bollards", 1, 1, 2);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 1.6, .65, 0, 3.8, [](const SPoint& p, const SPoint& n) { return ((2.6 < p.z) && (p.z < 3.2)) ? Rgb(206, 150, 76) : Rgb(84, 98, 96); }, FK_Bollard);
		pcModel->Ball(SPoint(x, 1.6, 3.8), .65, Rgb(96, 112, 108));
	}
	for (i = 0; i < 2; i++)
	{
		a = afA[i];
		pcModel->Wire(SPoint(a, 1.6, 2.4), SPoint(a + 2.6, 1.6, 2.4), Rgb(40, 50, 54));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCameraPole(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("camera pole");
	pcModel->TakeTiesByPlace();
	pcModel->Box(3, .8, 0, 5, 2.4, .6, gsDark, FK_Pole);
	AddPole(pcModel, 4, 1.6, .6, 15, .3, gsSteel);
	pcModel->Wire(SPoint(4, 1.6, 14.6), SPoint(4, 4.2, 15), gsSteel, FK_Pole);
	pcModel->Box(3.4, 3.6, 13.6, 4.6, 6.4, 14.6, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? Rgb(24, 30, 34) : Rgb(140, 152, 142); }, FK_CCTVCamera);
	pcModel->Box(6, 1.1, 12.4, 7.8, 2.1, 13.3, Rgb(140, 152, 142), FK_CCTVCamera);
	pcModel->Wire(SPoint(4, 1.6, 13), SPoint(6, 1.6, 13), gsSteel);
	AddLamp(pcModel, 4, 5.2, 14.8, .28);
	pcModel->Box(3.2, 1.8, 4, 4.8, 2.6, 6.6, Rgb(90, 104, 98), FK_JunctionBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint HornPaint(int32 iAxis)
{
	return CPaint([=](const SPoint& p, const SPoint& n) { return (fabs(GetAxis(n, iAxis)) > .9) ? Rgb(30, 36, 40) : Rgb(134, 142, 128); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLoudspeakers(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("loudspeakers");
	pcModel->Box(3, .8, 0, 5, 2.4, .6, gsDark, FK_Pole);
	AddPole(pcModel, 4, 1.6, .6, 15, .3, gsSteel);
	pcModel->Cone(1, 4, 13.6, .4, 1.5, 1.8, 4.8, HornPaint(1), FK_LoudspeakerHorn);
	pcModel->Cone(0, 1.6, 11.8, .4, 1.4, 4.4, 7.4, HornPaint(0), FK_LoudspeakerHorn);
	pcModel->Box(3.4, 1.2, 9.6, 4.6, 2.2, 10.6, gsMid, FK_JunctionBox);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCashMachine(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("cash machine");
	pcModel->Box(1.2, .6, 0, 6.8, 4.4, 8.4, PaintCash, FK_CashMachine);
	pcModel->Box(1, .4, 8.4, 7, 5.2, 9.6, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && ((8.7 < p.z) && (p.z < 9.3))) ? Rgb(240, 182, 92) : Rgb(56, 70, 72); }, FK_CashMachine);
	pcModel->Box(5.5, 4.4, 6, 6.1, 4.6, 6.4, gsGreen)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeExchangeCabinet(CModels* pcModels)
{
	const struct {float64 x; SPaint sColour;}	asRows[] = {{4.4, Rgb(170, 110, 62)}, {5.2, Rgb(92, 150, 150)}, {5.8, gsBlack}};
	CModel*	pcModel;
	int32	i;
	float64	x;
	SPaint	sColour;

	pcModel = pcModels->Add("exchange cabinet");
	pcModel->Box(.8, .6, 0, 7.2, 4.2, 9, PaintExch, FK_PatchPanel);
	pcModel->Box(.6, .4, 9, 7.4, 4.4, 9.5, gsMid, FK_JunctionBox);
	pcModel->Quad(SPoint(7, 4.2, .6), SPoint(7.8, 7, .6), SPoint(7, 4.2, 8.4), Rgb(92, 104, 94), FK_JunctionBox);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		pcModel->Wire(SPoint(x, 4.3, 2 + x * .3), SPoint(x + 1, 6.6, .1), sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSubstation(CModels* pcModels)
{
	const float64	afX[] = {4, 5.5, 7};
	const CTexture	cLink(LinkTexture(Rgb(112, 130, 124), Rgb(70, 88, 88), 7.6, 5.2, .3));
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("substation", 2, 2, 1);
	pcModel->Box(.4, .4, 0, 15.6, 15.6, .6, Rgb(72, 80, 76), FK_Concrete);
	pcModel->Box(3, 4, .6, 8, 11, 7, PaintFins, FK_Transformer);
	pcModel->Box(10, 4, .6, 13, 8, 5.6, PaintCab, FK_FuseBox);
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Cylinder(2, x, 6, .4, 7, 9.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .8) < .5) ? Rgb(106, 117, 122) : Rgb(64, 70, 74); }, FK_Insulator);
		pcModel->Wire(SPoint(x, 6, 9.6), SPoint(11.4, 6, 5.8 + (x - 4) * .2), gsBlack);
	}
	pcModel->Picture(SPoint(.4, 15.4, .6), SPoint(15.6, 15.4, .6), SPoint(.4, 15.4, 8.6), cLink, FK_SubstationFence);
	pcModel->Picture(SPoint(15.4, .6, .6), SPoint(15.4, 15.4, .6), SPoint(15.4, .6, 8.6), cLink, FK_SubstationFence);
	pcModel->Picture(SPoint(.6, .6, .6), SPoint(15.4, .6, .6), SPoint(.6, .6, 8.6), cLink, FK_SubstationFence);
	pcModel->Picture(SPoint(.6, .6, .6), SPoint(.6, 15.4, .6), SPoint(.6, .6, 8.6), cLink, FK_SubstationFence);
	pcModel->Box(6.8, 15.45, 4, 9.2, 15.6, 6, [](const SPoint& p, const SPoint& n) { return (fabs(p.x - 8) + fabs(p.z - 5) < .6) ? Rgb(32, 34, 36) : Rgb(226, 172, 72); });
	pcModel->Wire(SPoint(10, 9, .8), SPoint(8, 9, 3), gsBlack, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreet(CModels* pcModels)
{
	CPythonRandom	cRandom;

	MakeFoodStall(pcModels);
	cRandom.Init(3);
	MakeVendingMachine(pcModels, &cRandom);
	MakePhoneBooth(pcModels);
	MakeJunctionBox(pcModels);
	MakeBagPile(pcModels);
	MakeRoadBarrier(pcModels);
	MakeCableTrench(pcModels);
	MakeBusShelter(pcModels);
	MakeNewsstand(pcModels);
	MakeNoodleBar(pcModels);
	MakeTaxiPost(pcModels);
	MakeLampsAcross(pcModels);
	MakeSkip(pcModels);
	MakeCrateStack(pcModels);
	MakePallets(pcModels);
	MakeTarpShelter(pcModels);
	MakeTyreStack(pcModels);
	MakeEngineHoist(pcModels);
	MakeWeldingBench(pcModels);
	MakeMarketTables(pcModels);
	MakeScrapClimber(pcModels);
	MakeBasketballHoop(pcModels);
	MakeWashingLine(pcModels);
	MakeShrine(pcModels);
	MakeGuardBooth(pcModels);
	MakeBollards(pcModels);
	MakeCameraPole(pcModels);
	MakeLoudspeakers(pcModels);
	MakeCashMachine(pcModels);
	MakeExchangeCabinet(pcModels);
	MakeSubstation(pcModels);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWeeds(CModels* pcModels)
{
	const SPoint	asQ[] = {SPoint(2.2, 2, 3), SPoint(4.8, 5.4, 2.7), SPoint(6.2, 4.6, 2.2)};
	CModel*			pcModel;
	int32			i;
	SPoint			sQ;

	pcModel = pcModels->Add("weeds");
	pcModel->Room(1, 1, 0, 5, 4, 2, FK_Weed);
	pcModel->Room(4, 4, 0, 7, 7, 2, FK_Weed);
	AddBlades(pcModel, 5, 34, .8, .8, 5, 4.2, 1.2, 3, gsGrass);
	AddBlades(pcModel, 6, 26, 3.6, 3.8, 7.2, 7.2, 1, 2.6, gsGrass);
	AddBlades(pcModel, 7, 6, 2, 2, 6, 6, 2.6, 4, gsStraw, .8);
	AddLeaf(pcModel, 2.4, 5.6, .3, .9, Rgb(72, 96, 70));
	AddLeaf(pcModel, 5.8, 2.4, .3, .8, Rgb(84, 100, 66));
	for (i = 0; i < 3; i++)
	{
		sQ = asQ[i];
		pcModel->Ball(sQ, .22, Rgb(138, 126, 84));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTallWeeds(CModels* pcModels)
{
	const SPoint	asQ[] = {SPoint(2.6, 1.8, 7.2), SPoint(4.2, 2.6, 7.8), SPoint(3.4, 3.6, 6.6)};
	CModel*			pcModel;
	int32			i;
	SPoint			sQ;

	pcModel = pcModels->Add("tall weeds");
	pcModel->Room(1, 1, 0, 6, 5, 4, FK_Weed);
	pcModel->Room(2, 1, 4, 5, 4, 7, FK_Weed);
	pcModel->Room(4, 5, 0, 7, 7, 3, FK_Weed);
	AddBlades(pcModel, 15, 44, .8, .8, 6.4, 5, 2, 5.4, gsGrass, 1.6);
	AddBlades(pcModel, 16, 14, 1.4, 1, 5.6, 4.4, 5, 8.4, gsStraw, 1.8);
	AddBlades(pcModel, 17, 22, 3.4, 4.6, 7.2, 7.2, 1.4, 3.6, gsGrass);
	AddLeaf(pcModel, 3, 2.4, 1, 1.5, Rgb(62, 86, 66));
	AddLeaf(pcModel, 4.9, 3.4, .8, 1.3, Rgb(74, 92, 64));
	pcModel->Box(5.4, 5.4, 0, 7, 6.4, .7, Rgb(104, 96, 78));
	for (i = 0; i < 3; i++)
	{
		sQ = asQ[i];
		pcModel->Ball(sQ, .3, Rgb(128, 112, 78));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWild(CModels* pcModels)
{
	MakeWeeds(pcModels);
	MakeTallWeeds(pcModels);
}


#define WIRE_HIGH		18.6	//How high each of a street's wires is where it's tied to its pole.
#define WIRE_MIDDLE		17.0
#define WIRE_LOW		15.2
#define WIRE_APART		56		//Fine cells from a pole to the next.


//////////////////////////////////////////////////////////////////////////
//
// How far below its ends a wire is that's n long.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetSag(float64 x, float64 n, float64 fDeep)
{
	return -fDeep * 4 * (x / n) * (1 - x / n);
}


//////////////////////////////////////////////////////////////////////////
//
// The wires from iFrom to iTo along the street, and then moved by iBy.
//
//////////////////////////////////////////////////////////////////////////
static void AddOverheadWires(CSolids* pcParts, int32 iFrom, int32 iTo, int32 iBy)
{
	const struct {float64 y; float64 z; float64 fDeep; SPaint sColour; int32 iWide;}	asWires[] =
	{
		{.5, WIRE_HIGH + .5, 1.5, Rgb(18, 24, 28), 1},
		{.6, WIRE_MIDDLE + .5, 1.9, Rgb(98, 116, 116), 1},
		{.5, WIRE_LOW, 1.7, Rgb(18, 24, 28), 2},
	};
	int32	iAlong;
	int32	x;
	int32	i;

	for (i = 0; i < 3; i++)
	{
		for (x = iFrom; x < iTo; x += 2)
		{
			iAlong = (x + 4) % WIRE_APART;
			pcParts->Wire(SPoint(x + iBy, asWires[i].y, asWires[i].z + GetSag(iAlong, WIRE_APART, asWires[i].fDeep)), SPoint(x + 2 + iBy, asWires[i].y, asWires[i].z + GetSag(iAlong + 2, WIRE_APART, asWires[i].fDeep)), asWires[i].sColour, FK_OverheadCable, asWires[i].iWide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pole by the kerb, that's to its north.
//
//////////////////////////////////////////////////////////////////////////
static void AddWirePole(CSolids* pcParts)
{
	const float64	afArms[] = {WIRE_HIGH, WIRE_MIDDLE};
	float64			a;
	float64			z;
	int32			i;

	z = 15.4;
	pcParts->Box(3.2, .2, 0, 4.8, 1.8, .7, gsDark, FK_Pole);
	AddPole(pcParts, 4, 1, .7, 21, .42, Rgb(76, 94, 94));
	for (i = 4; i <= 12; i += 4)
	{
		pcParts->Cylinder(2, 4, 1, .55, i, i + .35, Rgb(52, 68, 70));
	}
	for (i = 0; i < 2; i++)
	{
		pcParts->Box(3.7, .1, afArms[i] - .5, 4.3, 3.2, afArms[i] - .1, gsSteel, FK_Pole);
	}
	for (i = 0; i < 4; i++)
	{
		pcParts->Cylinder(2, 4, (i % 2 == 0) ? .5 : 2.8, .3, afArms[i / 2] - .1, afArms[i / 2] + .7, Rgb(158, 134, 108));
	}
	pcParts->Cylinder(2, 4, 2.6, 1.15, 9.8, 13.4, [](const SPoint& p, const SPoint& n) { return ((n.z < .5) && (PyMod(p.z, 1.2) < .3)) ? Rgb(62, 78, 78) : Rgb(108, 122, 114); }, FK_Transformer);
	pcParts->Cylinder(2, 4, 2.6, .3, 13.4, 14.3, Rgb(158, 104, 74));
	pcParts->Wire(SPoint(4, 2.6, 14.3), SPoint(4, 2.8, WIRE_MIDDLE), gsBlack);
	pcParts->Box(3.1, 1.3, 4.6, 4.9, 2.3, 7, [](const SPoint& p, const SPoint& n) { return ((n.y > .5) && (PyMod(p.z, .6) < .2) && (p.z > 5.6)) ? Rgb(46, 58, 60) : Rgb(92, 106, 98); }, FK_JunctionBox);
	pcParts->Ball(SPoint(3.5, 2.35, 5), .22, gsCyan)->Keep();
	for (i = 0; i < 13; i++)
	{
		a = i * .5;
		pcParts->ThinWire(SPoint(4 + 1.3 * cos(a), 1.7, z + 1.3 * sin(a)), SPoint(4 + 1.3 * cos(a + .5), 1.7, z + 1.3 * sin(a + .5)), Rgb(20, 26, 30), FK_Air, 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of a street, and at each of its ends.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWirePoles(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wire pole");
	AddWirePole(pcModel);
	AddOverheadWires(pcModel, -4, 0, 8);
	AddOverheadWires(pcModel, 48, 52, -48);

	pcModel = pcModels->Add("wire pole first");
	AddWirePole(pcModel);
	AddOverheadWires(pcModel, -4, 0, 8);

	pcModel = pcModels->Add("wire pole last");
	AddWirePole(pcModel);
	AddOverheadWires(pcModel, 48, 52, -48);
}


//////////////////////////////////////////////////////////////////////////
//
// From a pole to the next: six game cells.
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetWires(CModels* pcModels)
{
	CModel*	pcModel;
	float64	fLow;
	int32	x;

	pcModel = pcModels->Add("street wires", 6, 1);
	AddOverheadWires(pcModel, 0, 48, 0);
	for (x = 0; x < 48; x += 8)		//A piece turned right round is another shape, or it'd be given the same picture.
	{
		fLow = WIRE_LOW + GetSag(x + 4, WIRE_APART, 1.7);
		pcModel->Room(x, 1, (int32)fLow, x + 1, 2, (int32)fLow + 1, FK_OverheadCable);
	}
	for (x = 5; x < 48; x += 9)
	{
		fLow = WIRE_LOW + GetSag(x + 4, WIRE_APART, 1.7);
		pcModel->Box(x, .3, fLow - .3, x + .5, .8, fLow + .4, Rgb(128, 116, 92));
	}
	fLow = WIRE_LOW + GetSag(31 + 4, WIRE_APART, 1.7);
	pcModel->Box(30, .2, fLow - .7, 32.2, .95, fLow + .5, Rgb(92, 108, 102), FK_OverheadCable);
}


//////////////////////////////////////////////////////////////////////////
//
// A pole by the kerb, that's to its north, and the wires from one to the next: six game cells.
//
//////////////////////////////////////////////////////////////////////////
static void MakeOverhead(CModels* pcModels)
{
	MakeWirePoles(pcModels);
	MakeStreetWires(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWireFence(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wire fence");
	AddSide(pcModel, SNumbers(0, .5), SNumbers(8, .5));
	AddPost(pcModel, 4, .5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWireFenceCorner(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wire fence corner");
	AddSide(pcModel, SNumbers(0, .5), SNumbers(8, .5));
	AddSide(pcModel, SNumbers(.5, 0), SNumbers(.5, 8));
	AddPost(pcModel, .5, .5);
	AddPost(pcModel, 4, .5);
	AddPost(pcModel, .5, 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWireFenceGate(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wire fence gate");
	pcModel->Picture(SPoint(.2, .5, .2), SPoint(7.8, .5, .2), SPoint(.2, .5, 7.4), [](float64 u, float64 v)
	{
		if ((u < .35) || (u > 7.25) || (v < .35) || (v > 6.9) || (fabs(u - 3.8) < .3) || (fabs(v - 3.6) < .15))
		{
			return Rgb(132, 146, 136);
		}
		return ((PyMod(u + v, 1) < .2) || (PyMod(u - v, 1) < .2)) ? Rgb(82, 100, 98) : Open();
	}, FK_SubstationFence);
	AddPole(pcModel, .3, .5, 0, 9.6, .35, gsSteel, FK_SubstationFence);
	AddPole(pcModel, 7.7, .5, 0, 9.6, .35, gsSteel, FK_SubstationFence);
	pcModel->Box(3.4, .5, 3, 4.6, 1, 4.2, Rgb(60, 74, 74));
	pcModel->Box(2.4, .55, 3.6, 5.6, .75, 6.2, [](const SPoint& p, const SPoint& n)
	{
		if (((fabs(p.x - 4) < .35) && ((4.2 < p.z) && (p.z < 5.8))) || (p.z < 3.8) || (p.z > 6))
		{
			return Rgb(30, 34, 38);
		}
		return Rgb(206, 150, 76);
	}, FK_SubstationFence);
	pcModel->Ball(SPoint(7.7, .5, 9.9), .4, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// Of wire, along the north side of its game cell; the corner has its west side too.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFences(CModels* pcModels)
{
	MakeWireFence(pcModels);
	MakeWireFenceCorner(pcModels);
	MakeWireFenceGate(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFishStall(CModels* pcModels, CPythonRandom* pcRandom)
{
	const int32		aiX[] = {1, 15};
	const float64	afY[] = {1, 6.2};
	CModel*			pcModel;
	int32			i;
	int32			j;
	int32			x;
	float64			y;

	pcModel = pcModels->Add("fish stall", 2);
	pcModel->Box(.6, 3.4, 0, 15.4, 5.9, 3.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 5) < .3) ? Rgb(54, 68, 70) : Rgb(90, 106, 104); }, FK_Counter);
	pcModel->Box(.8, 3.6, 3.6, 15.2, 5.8, 4.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x * 3 + p.y * 5, 1.3) < .9) ? Rgb(176, 194, 192) : Rgb(140, 162, 164); }, FK_Counter);
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Box(1.3 + i * 1.7, 3.9 + j * 1.0, 4.2, 2.7 + i * 1.7, 4.35 + j * 1.0, 4.65, Choice(pcRandom, SPaints(Rgb(128, 146, 150), Rgb(104, 126, 134), Rgb(150, 112, 98), Rgb(92, 110, 116))));
		}
	}
	for (i = 0; i < 2; i++)
	{
		x = aiX[i];
		for (j = 0; j < 2; j++)
		{
			y = afY[j];
			AddPole(pcModel, x, y, 0, (y < 3) ? 10 : 9, .22, gsMid, FK_Pole);
		}
	}
	pcModel->Box(1, .8, 0, 15, 1.1, 9, Rgb(40, 54, 56), FK_CorrugatedSteel);
	pcModel->Picture(SPoint(.2, 7.2, 9), SPoint(15.8, 7.2, 9), SPoint(.2, .6, 11), DrawCanvas, FK_PatchedSheet)->LeaveUnpainted();
	pcModel->Picture(SPoint(.2, 7.25, 7.6), SPoint(15.8, 7.25, 7.6), SPoint(.2, 7.25, 9), DrawDrape)->LeaveUnpainted();
	pcModel->Box(2, 2.6, 7.2, 14, 3, 7.7, Rgb(176, 236, 238), FK_FluorescentTube)->Keep();
	pcModel->Box(12.6, 6.4, 0, 15.2, 7.8, 1.6, Rgb(120, 132, 128), FK_CardboardBox);
	pcModel->Box(12.8, 6.6, 1.6, 15, 7.6, 1.7, Rgb(186, 202, 200));
	pcModel->Picture(SPoint(4.4, 1.2, 4.8), SPoint(9.8, 1.2, 4.8), SPoint(4.4, 1.2, 7), LettersTexture("ce", Rgb(111, 208, 212), 5.4, 2.2, .5))->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePartsStall(CModels* pcModels, CPythonRandom* pcRandom)
{
	const float64 afZ[] = {4.6, 6.9};
	const float64 afZ2[] = {4.6, 6.9};
	const SPaint asColours[] = {gsRed, gsGreen, gsAmber, gsCyan, gsRed};
	const float64 afX[] = {.7, 15.3};
	const struct {float64 x; SPaint sColour;}	asRows[] = {{2.4, Rgb(24, 30, 34)}, {4.4, Rgb(124, 84, 58)}, {11.6, Rgb(24, 30, 34)}, {13.6, Rgb(70, 112, 114)}};
	CModel*	pcModel;
	int32	i;
	float64	z;
	int32	j;
	float64	fRandom;
	SPaint	sRandom;
	SPaint	sColour;
	float64	x;
	int32	k;
	float64	a;

	pcModel = pcModels->Add("parts stall", 2);
	pcModel->Box(.6, 1, 0, 15.4, 1.5, 9.4, Rgb(56, 68, 68), FK_CorrugatedSteel);
	for (i = 0; i < 2; i++)
	{
		z = afZ[i];
		pcModel->Box(.8, 1.5, z - .25, 14.6, 2.7, z, Rgb(84, 78, 64));
	}
	for (i = 0; i < 9; i++)
	{
		for (j = 0; j < 2; j++)
		{
			z = afZ2[j];
			fRandom = pcRandom->Uniform(.8, 1.7);
			sRandom = Choice(pcRandom, SPaints(Rgb(104, 114, 104), Rgb(72, 84, 86), Rgb(128, 120, 96), Rgb(86, 74, 62), Rgb(54, 66, 70)));
			pcModel->Box(1 + i * 1.45, 1.5, z, 2.1 + i * 1.45, 2.5, z + fRandom, sRandom, FK_Shelf);
		}
	}
	for (i = 0; i < 5; i++)
	{
		sColour = asColours[i];
		pcModel->Box(1.3 + i * 2.9, 2.5, 5, 1.6 + i * 2.9, 2.56, 5.3, sColour)->Keep();
	}
	pcModel->Box(.6, 4, 0, 11, 6, 3.8, [](const SPoint& p, const SPoint& n) { return ((PyMod(p.z, 1.2) < .25) && (n.z < .5)) ? Rgb(64, 60, 52) : Rgb(106, 96, 76); }, FK_Counter);
	for (i = 0; i < 6; i++)
	{
		fRandom = pcRandom->Random();
		sRandom = Choice(pcRandom, SPaints(Rgb(120, 128, 114), Rgb(70, 84, 88), Rgb(140, 106, 72), Rgb(92, 104, 98)));
		pcModel->Box(1 + i * 1.6, 4.3 + i % 2 * .5, 3.8, 2.2 + i * 1.6, 5.3 + i % 2 * .4, 4.3 + fRandom * .9, sRandom);
	}
	pcModel->Box(11.6, 4.4, 0, 14.8, 6.8, 4.6, Rgb(124, 120, 100), FK_Generator);
	pcModel->Picture(SPoint(12.3, 6.83, 2.2), SPoint(14.1, 6.83, 2.2), SPoint(12.3, 6.83, 3.8), [](float64 u, float64 v) { return ((PyMod(v, .5) < .25) && (u < 1.5)) ? Rgb(110, 206, 150) : Rgb(34, 66, 58); })->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		AddPole(pcModel, x, 6.8, 0, 9, .25, Rgb(92, 104, 98), FK_Pole);
	}
	pcModel->Picture(SPoint(0, 7.6, 8.8), SPoint(16, 7.6, 8.8), SPoint(0, .6, 10.8), DrawTin, FK_CorrugatedSteel);
	pcModel->Box(0, 7.4, 8.5, 16, 7.7, 8.9, Rgb(66, 78, 76));
	for (i = 0; i < 4; i++)
	{
		x = asRows[i].x;
		sColour = asRows[i].sColour;
		for (k = 0; k < 11; k++)
		{
			a = k * .6;
			pcModel->ThinWire(SPoint(x + .8 * cos(a), 6.6, 7.4 + .9 * sin(a)), SPoint(x + .8 * cos(a + .6), 6.6, 7.4 + .9 * sin(a + .6)), sColour, FK_Air, 2);
		}
	}
	pcModel->Ball(SPoint(8, 6.2, 7.4), .6, Rgb(255, 214, 130), FK_StreetLamp)->Keep();
	pcModel->Wire(SPoint(8, 6.2, 8), SPoint(8, 6.2, 9.2), gsBlack);
}


//////////////////////////////////////////////////////////////////////////
//
// Tea from an urn on a cart, under an umbrella.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTeaCart(CModels* pcModels)
{
	const float64	afX[] = {2.2, 5.8};
	const SPaint	asColours[] = {Rgb(176, 160, 122), Rgb(92, 132, 134), Rgb(176, 160, 122)};
	CModel*			pcModel;
	int32			i;
	float64			x;
	SPaint			sColour;

	pcModel = pcModels->Add("tea cart");
	pcModel->Box(1.2, 2.6, 1.6, 6.8, 5.6, 4, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((2.2 < p.z) && (p.z < 3.2)) && ((1.8 < p.x) && (p.x < 6.2)))
		{
			return Rgb(106, 121, 118);
		}
		return (n.z > .5) ? Rgb(118, 124, 110) : Rgb(70, 86, 84);
	}, FK_Counter);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Cylinder(1, x, 1, 1, 5.6, 5.9, [=](const SPoint& p, const SPoint& n) { return (PyHypot(p.x - x, p.z - 1) < .45) ? Rgb(90, 100, 96) : Rgb(26, 30, 34); }, FK_Wheel);
	}
	pcModel->Cylinder(2, 2.6, 4, 1, 4, 6.2, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .9) < .2) ? Rgb(88, 104, 100) : Rgb(150, 158, 146); }, FK_NoodleStandHotplate);
	pcModel->Cone(2, 2.6, 4, .8, .3, 6.2, 6.7, Rgb(120, 132, 122));
	for (i = 0; i < 3; i++)
	{
		sColour = asColours[i];
		pcModel->Cylinder(2, 4.4 + i * .8, 4.9, .3, 4, 4.6, sColour);
	}
	AddPole(pcModel, 4.6, 3.6, 4, 10.4, .2, Rgb(112, 104, 82), FK_Pole);
	pcModel->Cone(2, 4, 4, 3.9, .5, 9, 10.6, [](const SPoint& p, const SPoint& n) { return (PyMod(atan2(p.y - 4, p.x - 4) / (PI_MODEL / 4), 2) < 1) ? Rgb(92, 64, 78) : Rgb(128, 116, 96); }, FK_PatchedSheet);
	pcModel->Ball(SPoint(6.2, 5.4, 7.6), .6, Rgb(250, 190, 104), FK_StreetLamp)->Keep();
	pcModel->Wire(SPoint(6.2, 5.4, 8.2), SPoint(6.2, 5.4, 9.2), gsBlack);
	AddStool(pcModel, 1.4, 6.9);
	AddStool(pcModel, 6.4, 6.9);
	pcModel->Wire(SPoint(6.8, 3, 3.6), SPoint(7.8, 3, 4.2), gsSteel, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Half a drum of sheet steel.
//
//////////////////////////////////////////////////////////////////////////
static void AddHood(CSolids* pcParts)
{
	SPoint	as[2];
	float64	a;
	int32	i;
	int32	k;

	for (k = 0; k < 8; k++)
	{
		for (i = 0; i < 2; i++)
		{
			a = (k + i) * PI_MODEL / 8;
			as[i] = SPoint(.3, 3.6 + 3.4 * cos(a), 9 + 3 * sin(a));
		}
		pcParts->Picture(as[0], SPoint(15.7, as[0].y, as[0].z), as[1], [](float64 u, float64 v) { return Times(Rgb(80, 96, 96), (PyMod(u, 1.6) < .3) ? .74 : 1); }, FK_CorrugatedSteel);
	}
	for (i = 0; i < 2; i++)
	{
		a = (i == 0) ? .4 : 15.3;
		pcParts->Cylinder(0, 3.6, 9, 3.1, a, a + .3, [](const SPoint& p, const SPoint& n) { return (p.z > 9) ? Rgb(52, 66, 68) : Open(); }, FK_CorrugatedSteel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSteamers(CSolids* pcParts)
{
	const struct {float64 x; int32 iHigh;}	asStacks[] = {{3, 3}, {5, 2}, {11.4, 4}, {13.2, 2}};
	int32	i;
	int32	k;

	for (i = 0; i < 4; i++)
	{
		for (k = 0; k < asStacks[i].iHigh; k++)
		{
			pcParts->Cylinder(2, asStacks[i].x, 4.6, .8, 4 + k * .75, 4.65 + k * .75, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(120, 98, 66) : Rgb(158, 134, 94); }, FK_NoodleStandHotplate);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What hangs over its counter.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawBarNoren(float64 u, float64 v)
{
	if (PyMod(u, 2.7) < .3)
	{
		return Open();
	}
	return ((.9 < PyMod(u, 2.7)) && (PyMod(u, 2.7) < 2) && (.7 < v) && (v < 1.5)) ? Rgb(150, 172, 160) : Rgb(46, 78, 82);
}


//////////////////////////////////////////////////////////////////////////
//
// Dumplings, with stacks of steamers.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDumplingBar(CModels* pcModels)
{
	const float64	afStools[] = {2.6, 5.4, 8.6, 12};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("dumpling bar", 2, 1);
	pcModel->TakeTiesByPlace();
	pcModel->Box(.4, .4, 0, 15.6, .9, 9, Rgb(52, 64, 66), FK_CorrugatedSteel);
	pcModel->Box(1, .9, 3.8, 15, 1.2, 8.8, [](const SPoint& p, const SPoint& n) { return ((p.z > 5.2) || (PyMod(p.x, 3) < 2.6)) ? Rgb(240, 172, 92) : Rgb(120, 78, 50); }, FK_LitGlassPane)->Keep();
	AddHood(pcModel);
	AddPole(pcModel, .7, 6.6, 0, 9, .25, gsMid, FK_Pole);
	AddPole(pcModel, 15.3, 6.6, 0, 9, .25, gsMid, FK_Pole);
	pcModel->Box(.5, 3.6, 0, 15.5, 5.6, 4, [](const SPoint& p, const SPoint& n)
	{
		if (n.z > .5)
		{
			return Rgb(116, 120, 104);
		}
		return (PyMod(p.x, 2.4) < .3) ? Rgb(44, 60, 62) : Rgb(66, 86, 86);
	}, FK_Counter);
	AddSteamers(pcModel);
	pcModel->Picture(SPoint(1, 6.6, 7.2), SPoint(15, 6.6, 7.2), SPoint(1, 6.6, 9), DrawBarNoren, FK_Poster);
	pcModel->Box(6, 6.6, 9.4, 10, 7.2, 11.6, Rgb(30, 44, 48), FK_BacklitSignBox);
	pcModel->Picture(SPoint(6.3, 7.25, 9.7), SPoint(9.7, 7.25, 9.7), SPoint(6.3, 7.25, 11.3), LettersTexture("fa", Rgb(111, 208, 212), 3.4, 1.6, .3))->Keep();
	for (i = 0; i < 4; i++)
	{
		AddStool(pcModel, afStools[i], 7);
	}
	pcModel->Ball(SPoint(1.6, 6, 7.4), .5, Rgb(250, 180, 96), FK_StreetLamp)->Keep();
	pcModel->Ball(SPoint(14.4, 6, 7.4), .5, Rgb(250, 180, 96), FK_StreetLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStalls(CModels* pcModels)
{
	CPythonRandom	cRandom;

	cRandom.Init(12);
	MakeFishStall(pcModels, &cRandom);
	MakePartsStall(pcModels, &cRandom);
	MakeTeaCart(pcModels);
	MakeDumplingBar(pcModels);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintTread(const SPoint& p, const SPoint& n)
{
	if (n.z > .5)
	{
		return (PyMod(p.x * 2, 1) > .3) ? Rgb(128, 134, 118) : Rgb(74, 88, 86);
	}
	if ((n.y > .5) && (PyMod(p.z, 1) > .72))		//A worn yellow edge to each.
	{
		return Rgb(196, 158, 70);
	}
	return Rgb(52, 64, 66);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddStepRail(CSolids* pcParts, float64 x, int32 iHigh, float64 fOut)
{
	pcParts->Wire(SPoint(x, .3, iHigh + 3.6), SPoint(x, fOut, 4.6), Rgb(150, 156, 138), FK_Railing, 2);
	pcParts->Wire(SPoint(x, .3, iHigh), SPoint(x, .3, iHigh + 3.6), Rgb(112, 122, 114), FK_Air, 2);
	pcParts->Wire(SPoint(x, fOut, 1), SPoint(x, fOut, 4.6), Rgb(112, 122, 114), FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Up to a door over the ground outside, as many fine cells as each is named for. The higher have a rail each side.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSteps(CModels* pcModels, const char* szName, int32 iHigh)
{
	CModel*	pcModel;
	float64	fRun;
	int32	i;
	bool	bHigh;

	bHigh = iHigh > 4;
	fRun = 7.6 / Greater(iHigh, 5);
	pcModel = pcModels->Add(szName);
	for (i = 0; i < iHigh; i++)
	{
		pcModel->Box(1.6, 0, bHigh ? i : 0, 6.4, 7.8 - fRun * i, i + 1, PaintTread, FK_StairStep);
	}
	if (bHigh)
	{
		pcModel->Box(1.6, 0, 0, 1.6 + .3, 1, iHigh - 1, Rgb(66, 80, 80), FK_SteelGirder);
		pcModel->Box(6.1, 0, 0, 6.1 + .3, 1, iHigh - 1, Rgb(66, 80, 80), FK_SteelGirder);
		AddStepRail(pcModel, 1.5, iHigh, 7.8 - fRun * 0 - .4);
	}
	AddStepRail(pcModel, 6.5, iHigh, 7.8 - fRun * 0 - .4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSteps(CModels* pcModels)
{
	MakeSteps(pcModels, "steps two", 2);
	MakeSteps(pcModels, "steps four", 4);
	MakeSteps(pcModels, "steps six", 6);
	MakeSteps(pcModels, "steps eight", 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePosters(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("posters", 1, 1, 2);
	AddPoster(pcModel, SPaints(Rgb(132, 124, 100), Rgb(88, 108, 108), Rgb(124, 78, 66), Rgb(150, 118, 72)), 4);
	pcModel->Box(.4, 0, .6, 7.8, .1, 7.8, Rgb(40, 52, 54), FK_Poster);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePostersTorn(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("posters torn", 1, 1, 2);
	AddPoster(pcModel, SPaints(Rgb(112, 112, 96), Rgb(74, 90, 96), Rgb(120, 92, 110)), 9, 1, 4);
	pcModel->Box(.6, 0, .6, 7.2, .1, 7.4, [](const SPoint& p, const SPoint& n) { return (sin(p.x * 3.1) + sin(p.z * 2.3) > 1) ? Rgb(120, 118, 100) : Rgb(46, 58, 60); }, FK_Poster);
}


//////////////////////////////////////////////////////////////////////////
//
// Letters with an edge round them in another colour.
//
//////////////////////////////////////////////////////////////////////////
static void AddGraffiti(CModels* pcModels, const char* szName, const char* szText, const SPaint& sColour, const SPaint& sEdge)
{
	const CTexture	cLetters(LettersTexture(szText, Rgb(1, 1, 1), 6.6, 4));
	CModel*			pcModel;

	pcModel = pcModels->Add(szName, 1, 1, 2);
	pcModel->Picture(SPoint(.6, .12, 1.4), SPoint(7.2, .12, 1.4), SPoint(.6, .12, 5.4), [=](float64 u, float64 v)
	{
		int32	i;

		if (!cLetters.Get(u, v).bOpen)
		{
			return sColour;
		}
		for (i = 0; i < 4; i++)
		{
			if (!cLetters.Get(u + ((i / 2 == 0) ? -.35 : .35), v + ((i % 2 == 0) ? -.35 : .35)).bOpen)
			{
				return sEdge;
			}
		}
		return Open();
	}, FK_Graffiti);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGraffiti(CModels* pcModels)
{
	AddGraffiti(pcModels, "graffiti one", "bd", Rgb(118, 176, 178), Rgb(36, 60, 66));
	AddGraffiti(pcModels, "graffiti two", "ace", Rgb(178, 128, 172), Rgb(58, 40, 62));
}


//////////////////////////////////////////////////////////////////////////
//
// On a wall, that's behind them at y = 0.
//
//////////////////////////////////////////////////////////////////////////
static void MakeHung(CModels* pcModels)
{
	MakePosters(pcModels);
	MakePostersTorn(pcModels);
	MakeGraffiti(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAwningRound(CModels* pcModels)
{
	CModel*	pcModel;
	SPoint	as[2];
	float64	a;
	int32	i;
	int32	k;

	pcModel = pcModels->Add("awning round", 1, 1, 2);
	for (k = 0; k < 5; k++)
	{
		for (i = 0; i < 2; i++)
		{
			a = (k + i) * PI_MODEL / 10;
			as[i] = SPoint(0, .05 + 3.85 * cos(a), 1.9 * sin(a));
		}
		pcModel->Picture(as[0], SPoint(8, as[0].y, as[0].z), as[1], [](float64 u, float64 v) { return (PyMod(u, 4) < .3) ? Rgb(62, 48, 62) : Rgb(92, 70, 88); }, FK_Leaves);
	}
	pcModel->Quad(SPoint(0, 3.92, 0), SPoint(8, 3.92, 0), SPoint(0, 3.92, .6), Rgb(116, 92, 108));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAwningLit(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("awning lit", 1, 1, 2);
	pcModel->Box(0, 0, 1.1, 8, 4.4, 1.9, [](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) && (PyMod(p.x, 4) < .25))
		{
			return Rgb(52, 66, 68);
		}
		return (n.y > .5) ? Rgb(106, 122, 116) : Rgb(74, 92, 90);
	}, FK_CorrugatedSteel);
	pcModel->Box(.5, 3.9, .7, 7.5, 4.45, 1.1, Rgb(180, 238, 236), FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAwningSlats(CModels* pcModels)
{
	const float64	afY[] = {0, .95, 1.9, 2.85};
	const float64	afX[] = {.3, 4, 7.6};
	CModel*			pcModel;
	int32			i;
	float64			y;
	float64			x;

	pcModel = pcModels->Add("awning slats", 1, 1, 2);
	for (i = 0; i < 4; i++)
	{
		y = afY[i];
		pcModel->Picture(SPoint(0, y + .75, 1.75 - y * .4), SPoint(8, y + .75, 1.75 - y * .4), SPoint(0, y, 2.0 - y * .4), [](float64 u, float64 v) { return (PyMod(u, 2) > .15) ? Rgb(89, 101, 99) : Rgb(57, 65, 63); }, FK_CorrugatedSteel);
	}
	for (i = 0; i < 3; i++)
	{
		x = afX[i];
		pcModel->Wire(SPoint(x, .05, 1.9), SPoint(x, 3.8, .3), Rgb(50, 48, 42), FK_Air, 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallRiser(CModels* pcModels)
{
	const struct {float64 x; float64 r; SPaint sColour;}	asRows[] = {{2.4, .5, Rgb(110, 122, 114)}, {3.8, .65, Rgb(72, 90, 90)}, {5.2, .4, Rgb(78, 87, 82)}};
	const int32 aiZ[] = {2, 9};
	CModel*	pcModel;
	int32	i;
	float64	x;
	float64	r;
	SPaint	sColour;
	int32	z;

	pcModel = pcModels->Add("wall riser", 1, 1, 2);
	for (i = 0; i < 3; i++)
	{
		x = asRows[i].x;
		r = asRows[i].r;
		sColour = asRows[i].sColour;
		pcModel->Cylinder(2, x, .7, r, 0, 16, sColour, FK_Conduit);
	}
	for (i = 0; i < 2; i++)
	{
		z = aiZ[i];
		pcModel->Box(1.6, 0, z, 6, .9, z + .5, Rgb(44, 58, 60));
	}
	pcModel->Box(1.5, .1, 11, 5.9, 1.6, 14, PaintBox, FK_JunctionBox);
	pcModel->Ball(SPoint(5.2, 1.65, 13.2), .22, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallLouvres(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wall louvres", 1, 1, 2);
	pcModel->Box(.8, 0, 0, 7.2, 1, 7, [](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && ((1.4 < p.x) && (p.x < 6.6)) && ((.6 < p.z) && (p.z < 6.4)) && (PyMod(p.z, 1) < .5))
		{
			return Rgb(26, 34, 38);
		}
		return Rgb(98, 112, 106);
	}, FK_VentGrille);
	pcModel->Box(.5, 0, 7, 7.5, 1.6, 7.4, Rgb(72, 88, 88), FK_VentGrille);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallMachine(CModels* pcModels)
{
	const SPaint	asColours[] = {gsRed, gsAmber, gsGreen, gsCyan};
	const float64	afX[] = {1, 6.4};
	CModel*			pcModel;
	int32			i;
	SPaint			sColour;
	float64			x;

	pcModel = pcModels->Add("wall machine", 1, 1, 2);
	pcModel->Box(.4, 0, .4, 7.6, 2.4, 8.4, PaintUnits, FK_JunctionBox);
	pcModel->Box(.2, 0, 8.4, 7.8, 2.8, 8.8, Rgb(64, 78, 78), FK_JunctionBox);
	for (i = 0; i < 4; i++)
	{
		sColour = asColours[i];
		pcModel->Box(4.4 + i * .7, 2.4, 3, 4.7 + i * .7, 2.45, 3.4, sColour)->Keep();
	}
	pcModel->Box(.9, 2.4, 2.6, 3, 2.45, 3.8, Rgb(232, 170, 92))->Keep();
	pcModel->Cylinder(2, 6.6, 1.2, .5, 8.8, 12, Rgb(74, 90, 88), FK_Conduit);
	pcModel->Cylinder(2, 1.6, 1.2, .35, 8.8, 12, gsCopper, FK_Conduit);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + .5, 2, .4, gsMid);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallLamp(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("wall lamp", 1, 1, 2);
	pcModel->Box(3.2, 0, .6, 4.8, .6, 2.6, Rgb(70, 86, 86), FK_LampPost);
	pcModel->Wire(SPoint(4, .5, 2.2), SPoint(4, 2.2, 2.6), gsSteel, FK_Air, 2);
	pcModel->Cone(2, 4, 2.4, 1.2, .4, 1.6, 2.6, Rgb(84, 100, 98), FK_LampPost);
	pcModel->Ball(SPoint(4, 2.4, 1.4), .75, Rgb(255, 224, 150), FK_StreetLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallCradle(CModels* pcModels)
{
	const float64	afX[] = {.8, 7.2};
	const float64	afX2[] = {.3, 6.7};
	const int32		aiX[] = {1, 6};
	CModel*			pcModel;
	int32			i;
	float64			x;
	int32			x2;

	pcModel = pcModels->Add("wall cradle", 1, 1, 2);
	pcModel->Box(.3, .6, 0, 7.7, 3, .4, Rgb(96, 104, 94), FK_CatwalkGrating);
	pcModel->Picture(SPoint(.3, 3, .2), SPoint(7.7, 3, .2), SPoint(.3, 3, 4), DrawRail, FK_Railing);
	pcModel->Picture(SPoint(7.7, .6, .2), SPoint(7.7, 3, .2), SPoint(7.7, .6, 4), DrawRail, FK_Railing);
	pcModel->Picture(SPoint(.3, .6, .2), SPoint(.3, 3, .2), SPoint(.3, .6, 4), DrawRail, FK_Railing);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Wire(SPoint(x, 1.8, 0), SPoint(x, 1.8, 21.6), Rgb(24, 30, 34), FK_OverheadCable, 2);
	}
	for (i = 0; i < 2; i++)
	{
		x = afX2[i];
		pcModel->Box(x, 1.2, 3.6, x + 1, 2.6, 5, Rgb(190, 138, 68), FK_Generator);
	}
	pcModel->Cylinder(2, 3, 1.8, .7, .4, 1.8, Rgb(84, 112, 114));
	pcModel->Box(4.4, 1.2, .4, 6, 2.4, 1.6, Rgb(120, 104, 76));
	for (i = 0; i < 2; i++)
	{
		x2 = aiX[i];
		pcModel->Box(x2, 0, 1, x2 + 1, 1, 2, Rgb(30, 36, 40), FK_Wheel);
	}
	pcModel->Ball(SPoint(4, 3.1, 4.2), .35, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// Awnings as deep as the hand made ones, and what's on the walls of what isn't homes.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMoreHung(CModels* pcModels)
{
	MakeAwningRound(pcModels);
	MakeAwningLit(pcModels);
	MakeAwningSlats(pcModels);
	MakeWallRiser(pcModels);
	MakeWallLouvres(pcModels);
	MakeWallMachine(pcModels);
	MakeWallLamp(pcModels);
	MakeWallCradle(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// In the streets and yards.
//
//////////////////////////////////////////////////////////////////////////
void AddYardModels(CModels* pcModels)
{
	MakeStreet(pcModels);
	MakeWild(pcModels);
	MakeOverhead(pcModels);
	MakeFences(pcModels);
	MakeStalls(pcModels);
	AddSteps(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// On the walls outside, over the street.
//
//////////////////////////////////////////////////////////////////////////
void AddHungModels(CModels* pcModels)
{
	MakeHung(pcModels);
	MakeMoreHung(pcModels);
}

