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
#include "ModelParts.h"
#include "NeonModels.h"
#include "Models.h"


#define PLINTH_MIDDLE	12.0		//Down its length, across it.
#define PLINTH_JOIN		16.0		//Where its halves meet.
#define PLINTH_ROUND	9.1			//Its end's round from there.
#define PLINTH_RADIUS	6.8
#define PLINTH_LAMPS	9.0			//Degrees from one to the next, round its ends,
#define PLINTH_STEP		1.15		//and how far along its sides.


const SPaint	gsDealerSteel = {122, 138, 146, false};
const SPaint	gsDealerChrome = {178, 196, 204, false};
const SPaint	gsDealerDark = {40, 52, 60, false};
const SPaint	gsDealerTeal = {48, 82, 92, false};
const SPaint	gsDealerLamp = {255, 206, 120, false};


//////////////////////////////////////////////////////////////////////////
//
// Half of an oval: straight as far as the join, and round at its end.
//
//////////////////////////////////////////////////////////////////////////
static void AddHalfOval(CModel* pcModel, float64 fRadius, float64 fFrom, float64 fTo, const CPaint& cPaint, bool bLit = false)
{
	pcModel->Box(PLINTH_ROUND, PLINTH_MIDDLE - fRadius, fFrom, PLINTH_JOIN, PLINTH_MIDDLE + fRadius, fTo, cPaint, FK_TreadPlate)->Keep(bLit);
	pcModel->Cylinder(2, PLINTH_ROUND, PLINTH_MIDDLE, fRadius, fFrom, fTo, cPaint, FK_TreadPlate)->Keep(bLit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetPlinthLamps(const SPoint& p, const SPoint& n)
{
	float64	fAlong;

	if ((n.x > .5) && (p.x > PLINTH_JOIN - .1))
	{
		return gsDealerDark;			//Up against the other half.
	}
	if (p.x > PLINTH_ROUND)
	{
		fAlong = PyMod(PLINTH_JOIN - p.x + PLINTH_STEP / 4, PLINTH_STEP) / PLINTH_STEP;
	}
	else
	{
		fAlong = PyMod(atan2(p.y - PLINTH_MIDDLE, p.x - PLINTH_ROUND) * 180 / PI_MODEL, PLINTH_LAMPS) / PLINTH_LAMPS;
	}
	return (fAlong < .55) ? gsDealerLamp : Times(gsDealerLamp, .42);
}


//////////////////////////////////////////////////////////////////////////
//
// Grooves round it, and light lying across it that's the same from either half.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetPlinthTop(const SPoint& p, const SPoint& n)
{
	float64	fOut;
	float64	fAcross;
	float64	fShade;

	if (n.z < .5)
	{
		return Times(gsDealerChrome, 1 + .2 * n.y - .15 * n.x);
	}
	fOut = PyHypot(p.x - PyGreater(PLINTH_ROUND, p.x), p.y - PLINTH_MIDDLE);
	if (fOut > PLINTH_RADIUS - .45)
	{
		return Times(gsDealerChrome, 1.2);
	}
	fAcross = fabs(p.x - PLINTH_JOIN - (p.y - PLINTH_MIDDLE) * .35);
	fShade = ((fAcross > 7.2) && (fAcross < 9.4)) ? 1.24 : (((fAcross > 10) && (fAcross < 10.7)) ? 1.16 : .95);
	return Times(gsDealerSteel, (PyMod(fOut, 1.6) < .25) ? fShade * .78 : fShade);
}


//////////////////////////////////////////////////////////////////////////
//
// Half of what a car for sale stands on.  Two make a whole, the second turned round, with the car over the middle two of
// their twelve game cells: it hangs past the ends of those.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCarPlinth(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("car plinth", 2, 3);
	AddHalfOval(pcModel, PLINTH_RADIUS, 0, .35, MetalPaint(gsDealerDark));
	AddHalfOval(pcModel, PLINTH_RADIUS - .2, .35, .75, GetPlinthLamps, true);
	AddHalfOval(pcModel, PLINTH_RADIUS, .75, 1.1, GetPlinthTop);
}


//////////////////////////////////////////////////////////////////////////
//
// As long as a hand, for a buyer to turn over.
//
//////////////////////////////////////////////////////////////////////////
static void AddModelCar(CModel* pcModel, float64 x, float64 y, float64 z)
{
	pcModel->Box(x, y, z, x + 2, y + 1, z + .15, gsDealerChrome);
	pcModel->Box(x + .1, y + .1, z + .15, x + 1.9, y + .9, z + .6, gsRed2);
	pcModel->Box(x + .5, y + .15, z + .6, x + 1.4, y + .85, z + 1, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? gsRed2 : gsInk; });
}


//////////////////////////////////////////////////////////////////////////
//
// Where a car's sold: steel, with a telephone, a ledger and a model of what's for sale.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSalesDesk(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("sales desk");
	pcModel->Box(.6, .8, 0, 6.8, 3.4, .3, gsDealerDark, FK_Desk);
	pcModel->Box(.4, .6, .3, 7, 3.6, 3.2, [](const SPoint& p, const SPoint& n)
	{
		if (n.y > .5)
		{
			return ((p.z > 1.5) && (p.z < 1.95)) ? gsDealerChrome : ((PyMod(p.x - .4, 2.2) < .2) ? Times(gsDealerTeal, .55) : gsDealerTeal);
		}
		if (n.y < -.5)
		{
			return ((p.x < 2.6) || (p.x > 4.8)) ? ((PyMod(p.z - .3, 1) < .18) ? Times(gsDealerTeal, .5) : Times(gsDealerTeal, 1.1)) : Times(gsDealerTeal, .4);
		}
		return Times(gsDealerTeal, .85);
	}, FK_Desk);
	pcModel->Box(0, .2, 3.2, 7.4, 4, 3.6, MetalPaint(gsDealerSteel), FK_Desk);
	pcModel->Box(.4, .7, 3.6, 1.7, 1.8, 4.2, gsVinyl, FK_Phone);
	pcModel->Box(.3, .9, 4.3, 1.8, 1.3, 4.6, Times(gsVinyl, 1.4), FK_Phone);
	pcModel->Box(2.3, .8, 3.6, 4.5, 2.4, 3.8, [](const SPoint& p, const SPoint& n)
	{
		if (n.z < .5)
		{
			return gsInk;
		}
		return (fabs(p.x - 3.4) < .1) ? Times(gsHomesPaper, .6) : ((PyMod(p.y, .5) < .16) ? Times(gsHomesPaper, .8) : Times(gsHomesPaper, 1.15));
	}, FK_Desk);
	AddModelCar(pcModel, 5, 1.9, 3.6);
}


//////////////////////////////////////////////////////////////////////////
//
// Where cars are sold.
//
//////////////////////////////////////////////////////////////////////////
void AddDealerModels(CModels* pcModels)
{
	MakeCarPlinth(pcModels);
	MakeSalesDesk(pcModels);
	AddCarSigns(pcModels);
}

