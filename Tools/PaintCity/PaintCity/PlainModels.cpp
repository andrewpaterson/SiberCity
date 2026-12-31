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
#include "PythonMath.h"
#include "ModelPaints.h"
#include "Models.h"


const SPaint	gsPlainDark = {40, 50, 56, false};
const SPaint	gsPlainSteel = {92, 108, 114, false};
const SPaint	gsPlainPale = {150, 166, 168, false};
const SPaint	gsPlainBody = {66, 84, 92, false};
const SPaint	gsPlainPanel = {40, 52, 60, false};
const SPaint	gsPlainCream = {190, 186, 166, false};
const SPaint	gsPlainOrange = {204, 110, 54, false};
const SPaint	gsPlainGreen = {96, 226, 120, false};
const SPaint	gsPlainAmber = {244, 176, 72, false};
const SPaint	gsPlainCyan = {84, 222, 232, false};
const SPaint	gsPlainPink = {240, 84, 160, false};
const SPaint	gsPlainLamp = {255, 226, 160, false};
const SPaint	gsPlainCloth = {58, 90, 100, false};


//What each stands on, as Props.cpp has it: only what's alike matters, not what it is.
static const SModelBox	gasChairCells[] = {{3, 6, 0, 5, 8, 2, 1}, {3, 6, 2, 5, 7, 4, 2}};
static const SModelBox	gasMainframeCells[] = {{1, 3, 0, 7, 6, 7, 1}, {2, 5, 3, 6, 6, 5, 2}, {2, 5, 5, 6, 6, 6, 3}};
static const SModelBox	gasTapeCells[] = {{1, 3, 0, 7, 6, 7, 1}, {1, 5, 3, 7, 6, 6, 2}, {1, 5, 1, 7, 6, 2, 3}};
static const SModelBox	gasLampPostCells[] = {{3, 2, 0, 5, 5, 2, 1}, {3, 3, 2, 5, 4, 20, 1}, {2, 0, 19, 6, 3, 20, 1}, {3, 0, 18, 5, 3, 19, 2}};
static const SModelBox	gasBillboardCells[] = {{1, 2, 0, 2, 3, 6, 1}, {6, 2, 0, 7, 3, 6, 1}, {0, 1, 2, 8, 2, 6, 2}};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBack(const SPoint& p, const SPoint& n)
{
	if ((fabs(n.y) > .5) && (PyMod(p.z, .75) < .14))
	{
		return Times(gsPlainCloth, .75);
	}
	return (n.z > .5) ? Times(gsPlainCloth, 1.35) : gsPlainCloth;
}


//////////////////////////////////////////////////////////////////////////
//
// Its back is to the north, as every seat's is.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSwivelChair(CModels* pcModels)
{
	const float64	afArms[] = {2.9, 4.85};
	const float64	afArmPosts[] = {2.9, 4.88};
	CModel*			pcModel;
	SPoint			asFeet[5];
	int32			i;

	pcModel = pcModels->Add("swivel chair");
	pcModel->TakeCells(gasChairCells, 2);
	for (i = 0; i < 5; i++)
	{
		asFeet[i] = SPoint(4 - cos(PyRadians(18 + 72 * i)) * 1.05, 7 - sin(PyRadians(18 + 72 * i)) * 1.05, .15);
		pcModel->Wire(SPoint(4, 7, .45), asFeet[i], gsPlainSteel, FK_Air, 2);
	}
	for (i = 0; i < 5; i++)
	{
		pcModel->Ball(asFeet[i], .2, gsPlainDark);
	}
	pcModel->Cylinder(2, 4, 7, .24, .3, 1.5, gsPlainPale);
	pcModel->Box(3, 6.3, 1.45, 5, 8, 2.05, [](const SPoint& p, const SPoint& n) { return Times(gsPlainCloth, (n.z > .5) ? 1.25 : .7); });
	pcModel->Box(3.8, 6.05, 1.6, 4.2, 6.4, 2.8, gsPlainSteel);
	pcModel->Box(3.05, 6.15, 2.45, 4.95, 6.65, 4.5, PaintBack);
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(afArms[i], 6.5, 2.6, afArms[i] + .25, 7.6, 2.8, gsPlainDark);
	}
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(afArmPosts[i], 6.9, 2, afArmPosts[i] + .22, 7.1, 2.6, gsPlainSteel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of a cabinet's end, y back from its front and z up.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCabinetEnd(float64 y, float64 z)
{
	if ((.5 < y) && (y < 2.5) && (1 < z) && (z < 2.4) && (PyMod(z, .4) < .2))
	{
		return gsPlainPanel;
	}
	return ((z > 6.7) || (fabs(y - 1.5) < .06)) ? Times(gsPlainBody, .72) : gsPlainBody;
}


//////////////////////////////////////////////////////////////////////////
//
// Three bays of steel, 6 by 3 and 7 high, with louvres behind and vents on top. What's on its front is open where it's only
// steel.
//
//////////////////////////////////////////////////////////////////////////
static void AddCabinet(CSolids* pcParts, const CTexture& cFront)
{
	pcParts->Box(1, 3, 0, 7, 6, 7, [=](const SPoint& p, const SPoint& n)
	{
		float64	x;
		float64	y;
		float64	z;

		x = p.x - 1;
		y = p.y - 3;
		z = p.z;
		if (n.z > .5)
		{
			return ((.35 < PyMod(x, 2)) && (PyMod(x, 2) < 1.65) && (.6 < y) && (y < 2.4) && (PyMod(y, .5) < .24)) ? gsPlainPanel : Times(gsPlainBody, 1.2);
		}
		if (z < .4)
		{
			return gsPlainDark;
		}
		if (fabs(n.x) > .5)
		{
			return PaintCabinetEnd(y, z);
		}
		if ((PyMod(x, 2) < .09) || (PyMod(x, 2) > 1.91))
		{
			return Times(gsPlainBody, .5);
		}
		if (n.y < -.5)
		{
			return ((.4 < PyMod(x, 2)) && (PyMod(x, 2) < 1.6) && (((1 < z) && (z < 2.4)) || ((4.8 < z) && (z < 6.2))) && (PyMod(z, .4) < .2)) ? gsPlainPanel : gsPlainBody;
		}
		return Else(cFront.Get(x, z), gsPlainBody);
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawMainframeFront(float64 x, float64 z)
{
	if ((1 < x) && (x < 5))
	{
		if ((5 < z) && (z < 6))
		{
			return Rgb(14, 24, 26);
		}
		if ((3 < z) && (z < 5))
		{
			if ((PyMod(x, .4) < .2) && (.12 < PyMod(z, .66)) && (PyMod(z, .66) < .5))
			{
				return (PyMod(z, .66) < .33) ? gsPlainCream : gsPlainOrange;
			}
			return Times(gsPlainPanel, .9);
		}
	}
	if (z > 6.55)
	{
		return gsPlainPale;
	}
	if ((.8 < z) && (z < 2.4) && (.3 < PyMod(x, 2)) && (PyMod(x, 2) < 1.7))
	{
		return (PyMod(z, .4) < .2) ? gsPlainPanel : Open();
	}
	if (((x < 1) || (x > 5)) && (3 < z) && (z < 6) && (.3 < PyMod(x, 2)) && (PyMod(x, 2) < 1.7))
	{
		return (PyMod(z, 1) < .8) ? Times(gsPlainSteel, 1.1) : gsPlainPanel;
	}
	return Open();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawMainframeLamps(float64 u, float64 v)
{
	const SPaint	asLamps[] = {gsPlainAmber, gsPlainGreen, gsPlainGreen, Open(), gsPlainGreen, gsPlainCyan, Open()};

	if ((PyMod(u, .4) > .24) || (PyMod(v, .33) > .2))
	{
		return Open();
	}
	return asLamps[PyRemainder((int32)(u / .4) * 5 + (int32)(v / .33) * 3, 7)];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMainframe(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("mainframe");
	pcModel->TakeCells(gasMainframeCells, 3);
	AddCabinet(pcModel, DrawMainframeFront);
	pcModel->Picture(SPoint(2, 6.03, 5), SPoint(6, 6.03, 5), SPoint(2, 6.03, 6), DrawMainframeLamps)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// A pair of reels over their heads, u across a drive.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawReels(float64 u, float64 z)
{
	const float64	afMiddles[] = {.85, 2.15};
	float64			r;
	int32			i;

	for (i = 0; i < 2; i++)
	{
		r = PyHypot(u - afMiddles[i], z - 5.35);
		if (r < .6)
		{
			if (r < .13)
			{
				return gsPlainDark;
			}
			return (r < .27) ? gsPlainPale : ((i == 0) ? gsPlainOrange : gsPlainCream);
		}
		if (r < .66)
		{
			return gsPlainDark;
		}
	}
	if ((3.1 < z) && (z < 4.4))
	{
		if (((.4 < u) && (u < 1.2)) || ((1.8 < u) && (u < 2.6)))
		{
			return Rgb(18, 28, 34);
		}
		return (fabs(u - 1.5) < .2) ? gsPlainSteel : Rgb(120, 134, 134);
	}
	return Rgb(120, 134, 134);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawTapeFront(float64 x, float64 z)
{
	float64	u;

	u = PyMod(x, 3);
	if (z > 6.55)
	{
		return gsPlainPale;
	}
	if ((2.9 < z) && (z < 6.3) && (.2 < u) && (u < 2.8))
	{
		return DrawReels(u, z);
	}
	if ((1 < z) && (z < 2) && (.2 < u) && (u < 2.8))
	{
		if ((PyMod(z, 1) < .15) || (PyMod(z, 1) > .85))
		{
			return gsPlainDark;
		}
		return ((u > 2.2) && (.4 < PyMod(z, 1)) && (PyMod(z, 1) < .65)) ? Rgb(206, 190, 140) : gsPlainSteel;
	}
	return Open();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawTapeLamps(float64 u, float64 v)
{
	if ((v > .16) || (PyMod(u, .3) > .18))
	{
		return Open();
	}
	return (PyRemainder((int32)(u / .3), 3) == 1) ? gsPlainAmber : gsPlainGreen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTapeDrive(CModels* pcModels)
{
	const float64	afDrives[] = {.4, 3.4};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("tape drive");
	pcModel->TakeCells(gasTapeCells, 3);
	AddCabinet(pcModel, DrawTapeFront);
	for (i = 0; i < 2; i++)
	{
		pcModel->Picture(SPoint(1 + afDrives[i], 6.03, 2.4), SPoint(2 + afDrives[i], 6.03, 2.4), SPoint(1 + afDrives[i], 6.03, 2.6), DrawTapeLamps)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's on the board, 8 by 4, from its left: a pink sun behind a dark city, lit cyan along the water.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawAdvert(float64 x, float64 z)
{
	const float64	afRoofs[] = {1.5, 2.1, 1.2, 1.8, 2.6, 1.6, 1.0, 1.9, 1.4, 2.3, 1.1};
	float64			r;

	if ((x < .22) || (x > 7.78) || (z < .22) || (z > 3.78))
	{
		return Open();
	}
	if (z < .75)
	{
		if (z > .6)
		{
			return gsPlainCyan;
		}
		return (PyMod(x * 3 + z * 7, 2) < .9) ? Rgb(40, 120, 140) : Rgb(20, 48, 66);
	}
	if (z < afRoofs[(int32)(x / .73) % 11])
	{
		return ((PyMod(PyMod(x, .73), .3) < .13) && (PyMod(z, .4) < .16) && (((int32)(x / .3) + (int32)(z / .4) * 3) % 4 == 0)) ? gsPlainAmber : Rgb(16, 24, 38);
	}
	r = PyHypot(x - 4.6, z - 2.1);
	if (r < 1.35)
	{
		return ((PyMod(z, .4) > .1) || (z > 2.7)) ? gsPlainPink : Rgb(120, 48, 100);
	}
	return (z < 2.4) ? Rgb(74, 44, 92) : Rgb(44, 36, 78);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBillboard(const SPoint& p, const SPoint& n)
{
	if ((n.y < -.5) || (n.z > .5))
	{
		return gsPlainSteel;
	}
	return Times(gsPlainSteel, ((n.y > .5) && ((PyMod(p.x, 2) < .2) || (fabs(p.z - 4) < .12))) ? .55 : .8);
}


//////////////////////////////////////////////////////////////////////////
//
// It faces north, and is on two posts behind.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBillboard(CModels* pcModels)
{
	const float64	afPosts[] = {1.2, 6.2};
	const float64	afStays[] = {1.5, 6.5};
	const float64	afLamps[] = {1, 3.55, 6.1};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("billboard");
	pcModel->TakeCells(gasBillboardCells, 3);
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(afPosts[i], 2, 0, afPosts[i] + .6, 2.6, 6, gsPlainDark);
	}
	for (i = 0; i < 2; i++)
	{
		pcModel->Wire(SPoint(afStays[i], 2.3, 1.8), SPoint(8 - afStays[i], 2.3, .4), gsPlainSteel);
	}
	pcModel->Box(0, 1.1, 2, 8, 2, 6, PaintBillboard);
	pcModel->Picture(SPoint(8, 1.07, 2), SPoint(0, 1.07, 2), SPoint(8, 1.07, 6), DrawAdvert)->Keep();
	pcModel->Box(0, .5, 1.75, 8, 1.1, 1.95, gsPlainDark);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(afLamps[i], .5, 1.95, afLamps[i] + .9, .8, 2.15, Rgb(236, 246, 236))->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tapered steel column with a round lantern on an arm out over the road, which is to the north.
//
//////////////////////////////////////////////////////////////////////////
static void MakeLampPost(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("lamp post");
	pcModel->TakeCells(gasLampPostCells, sizeof(gasLampPostCells) / sizeof(SModelBox));
	pcModel->Box(3, 2.5, 0, 5, 4.3, 1.5, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Times(gsPlainDark, 1.5) : gsPlainDark; });
	pcModel->Cone(2, 4, 3.4, .62, .4, 1.5, 19, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, 6) < .3) ? Times(gsPlainBody, .55) : gsPlainBody; });
	pcModel->Cylinder(2, 4, 3.4, .75, 4.6, 5.2, gsPlainSteel);
	pcModel->Cylinder(2, 4, 3.4, .6, 13, 13.4, gsPlainSteel);
	pcModel->Box(3.7, 1.5, 19.1, 4.3, 3.9, 19.6, gsPlainSteel);
	pcModel->Cone(2, 4, 1.5, 1.48, .5, 19, 19.9, [](const SPoint& p, const SPoint& n) { return Times(gsPlainBody, (n.z > .5) ? 1.5 : 1.15); });
	pcModel->Cylinder(2, 4, 1.5, 1.5, 18.8, 19.1, gsPlainDark);
	pcModel->Cylinder(2, 4, 1.5, 1.05, 18.2, 18.8, gsPlainLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// The oldest props, whose cells are in SiberCityLib's Props.cpp and not PropBoxes.cpp: smooth models standing exactly where
// those do.
//
//////////////////////////////////////////////////////////////////////////
void AddPlainModels(CModels* pcModels)
{
	MakeLampPost(pcModels);
	MakeSwivelChair(pcModels);
	MakeMainframe(pcModels);
	MakeTapeDrive(pcModels);
	MakeBillboard(pcModels);
}

